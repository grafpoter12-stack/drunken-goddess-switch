#include "video_player.h"

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct DgsVideoPlayer {
    SDL_Renderer *sdl;
    SDL_AudioDeviceID audio_dev;
    SDL_Texture *texture;
    int tex_w;
    int tex_h;

    AVFormatContext *fmt_ctx;
    AVIOContext *avio_ctx;
    uint8_t *avio_buf;
    FILE *fp;
    AVCodecContext *vdec_ctx;
    AVCodecContext *adec_ctx;
    SwrContext *swr_ctx;
    struct SwsContext *sws_ctx;
    AVPacket *pkt;
    AVFrame *vframe;
    AVFrame *aframe;
    uint8_t *rgba_buf;
    int rgba_stride;
    bool use_rgba_fallback;
    uint32_t frames_decoded;

    int vstream_idx;
    int astream_idx;
    double v_time_base;
    double frame_duration;
    double clock_sec;
    double next_frame_pts;

    bool playing;
    bool finished;
    bool loop;
    bool paused;
    bool has_frame;
    bool eof_reached;

    int volume; /* 0..100 */
    bool muted;
    char current_path[512];
    char last_error[160];

    uint8_t *audio_buf;
    int audio_buf_cap;
};

static int dgs_avio_read(void *opaque, uint8_t *buf, int buf_size) {
    FILE *f = (FILE *)opaque;
    if (!f) return AVERROR_EOF;
    size_t n = fread(buf, 1, (size_t)buf_size, f);
    if (n == 0) return AVERROR_EOF;
    return (int)n;
}

static int64_t dgs_avio_seek(void *opaque, int64_t offset, int whence) {
    FILE *f = (FILE *)opaque;
    if (!f) return -1;
    if (whence == AVSEEK_SIZE) {
        long cur = ftell(f);
        if (fseek(f, 0, SEEK_END) != 0) return -1;
        long sz = ftell(f);
        fseek(f, cur, SEEK_SET);
        return (int64_t)sz;
    }
    int w = whence & ~AVSEEK_FORCE;
    if (fseek(f, (long)offset, w) != 0) return -1;
    return (int64_t)ftell(f);
}

static void close_media(DgsVideoPlayer *vp) {
    if (vp->sws_ctx) {
        sws_freeContext(vp->sws_ctx);
        vp->sws_ctx = NULL;
    }
    if (vp->swr_ctx) {
        swr_free(&vp->swr_ctx);
        vp->swr_ctx = NULL;
    }
    if (vp->vdec_ctx) {
        avcodec_free_context(&vp->vdec_ctx);
        vp->vdec_ctx = NULL;
    }
    if (vp->adec_ctx) {
        avcodec_free_context(&vp->adec_ctx);
        vp->adec_ctx = NULL;
    }
    if (vp->fmt_ctx) {
        avformat_close_input(&vp->fmt_ctx);
        vp->fmt_ctx = NULL;
    }
    if (vp->avio_ctx) {
        av_freep(&vp->avio_ctx->buffer);
        avio_context_free(&vp->avio_ctx);
        vp->avio_ctx = NULL;
        vp->avio_buf = NULL;
    }
    if (vp->fp) {
        fclose(vp->fp);
        vp->fp = NULL;
    }
    vp->vstream_idx = -1;
    vp->astream_idx = -1;
    vp->eof_reached = false;
    vp->clock_sec = 0.0;
    vp->next_frame_pts = 0.0;
}

DgsVideoPlayer *dgs_video_create(SDL_Renderer *sdl_renderer, SDL_AudioDeviceID audio_dev) {
    DgsVideoPlayer *vp = (DgsVideoPlayer *)calloc(1, sizeof(*vp));
    if (!vp) return NULL;
    vp->sdl = sdl_renderer;
    vp->audio_dev = audio_dev;
    vp->vstream_idx = -1;
    vp->astream_idx = -1;
    vp->volume = 85;
    vp->pkt = av_packet_alloc();
    vp->vframe = av_frame_alloc();
    vp->aframe = av_frame_alloc();
    vp->audio_buf_cap = 48000 * 4;
    vp->audio_buf = (uint8_t *)malloc((size_t)vp->audio_buf_cap);
    if (!vp->pkt || !vp->vframe || !vp->aframe || !vp->audio_buf) {
        dgs_video_destroy(vp);
        return NULL;
    }
    return vp;
}

void dgs_video_destroy(DgsVideoPlayer *vp) {
    if (!vp) return;
    close_media(vp);
    if (vp->audio_dev != 0) SDL_ClearQueuedAudio(vp->audio_dev);
    if (vp->texture) SDL_DestroyTexture(vp->texture);
    if (vp->pkt) av_packet_free(&vp->pkt);
    if (vp->vframe) av_frame_free(&vp->vframe);
    if (vp->aframe) av_frame_free(&vp->aframe);
    free(vp->rgba_buf);
    free(vp->audio_buf);
    free(vp);
}

void dgs_video_set_volume(DgsVideoPlayer *vp, int volume_0_100, bool muted) {
    if (!vp) return;
    vp->volume = volume_0_100 < 0 ? 0 : (volume_0_100 > 100 ? 100 : volume_0_100);
    vp->muted = muted;
    if (muted && vp->audio_dev != 0) {
        SDL_ClearQueuedAudio(vp->audio_dev);
    }
}

void dgs_video_set_paused(DgsVideoPlayer *vp, bool paused) {
    if (!vp) return;
    vp->paused = paused;
    if (vp->audio_dev != 0) {
        SDL_PauseAudioDevice(vp->audio_dev, paused ? 1 : 0);
    }
}

static bool ensure_texture(DgsVideoPlayer *vp, int w, int h, int pix_fmt) {
    bool want_rgba = vp->use_rgba_fallback || (pix_fmt != AV_PIX_FMT_YUV420P);
    if (vp->texture && vp->tex_w == w && vp->tex_h == h) return true;
    if (vp->texture) {
        SDL_DestroyTexture(vp->texture);
        vp->texture = NULL;
    }
    if (!want_rgba) {
        vp->texture = SDL_CreateTexture(vp->sdl, SDL_PIXELFORMAT_IYUV, SDL_TEXTUREACCESS_STREAMING, w, h);
        if (vp->texture) {
            SDL_SetTextureBlendMode(vp->texture, SDL_BLENDMODE_NONE);
            vp->tex_w = w;
            vp->tex_h = h;
            return true;
        }
        snprintf(vp->last_error, sizeof(vp->last_error), "IYUV fail: %s (trying RGBA)", SDL_GetError());
        vp->use_rgba_fallback = true;
    }
    vp->texture = SDL_CreateTexture(vp->sdl, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    if (!vp->texture) {
        snprintf(vp->last_error, sizeof(vp->last_error), "RGBA tex fail: %s", SDL_GetError());
        return false;
    }
    SDL_SetTextureBlendMode(vp->texture, SDL_BLENDMODE_NONE);
    vp->rgba_stride = w * 4;
    free(vp->rgba_buf);
    vp->rgba_buf = (uint8_t *)malloc((size_t)vp->rgba_stride * (size_t)h);
    if (!vp->rgba_buf) {
        snprintf(vp->last_error, sizeof(vp->last_error), "rgba_buf OOM");
        return false;
    }
    vp->tex_w = w;
    vp->tex_h = h;
    return true;
}

static bool upload_frame(DgsVideoPlayer *vp) {
    int w = vp->vframe->width;
    int h = vp->vframe->height;
    int fmt = vp->vframe->format;
    if (w <= 0 || h <= 0) return false;
    if (!ensure_texture(vp, w, h, fmt)) return false;

    if (!vp->use_rgba_fallback && fmt == AV_PIX_FMT_YUV420P) {
        if (SDL_UpdateYUVTexture(vp->texture, NULL,
                vp->vframe->data[0], vp->vframe->linesize[0],
                vp->vframe->data[1], vp->vframe->linesize[1],
                vp->vframe->data[2], vp->vframe->linesize[2]) == 0) {
            vp->has_frame = true;
            vp->frames_decoded++;
            return true;
        }
        snprintf(vp->last_error, sizeof(vp->last_error), "UpdateYUV fail: %s", SDL_GetError());
        vp->use_rgba_fallback = true;
        SDL_DestroyTexture(vp->texture);
        vp->texture = NULL;
        if (!ensure_texture(vp, w, h, fmt)) return false;
    }

    if (!vp->sws_ctx) {
        vp->sws_ctx = sws_getContext(w, h, (enum AVPixelFormat)fmt,
                                     w, h, AV_PIX_FMT_RGBA,
                                     SWS_FAST_BILINEAR, NULL, NULL, NULL);
        if (!vp->sws_ctx) {
            snprintf(vp->last_error, sizeof(vp->last_error), "sws_getContext fail");
            return false;
        }
    }
    uint8_t *dst_data[1] = { vp->rgba_buf };
    int dst_lines[1] = { vp->rgba_stride };
    sws_scale(vp->sws_ctx, (const uint8_t * const *)vp->vframe->data,
              vp->vframe->linesize, 0, h, dst_data, dst_lines);
    if (SDL_UpdateTexture(vp->texture, NULL, vp->rgba_buf, vp->rgba_stride) != 0) {
        snprintf(vp->last_error, sizeof(vp->last_error), "UpdateTex fail: %s", SDL_GetError());
        return false;
    }
    vp->has_frame = true;
    vp->frames_decoded++;
    return true;
}

bool dgs_video_open(DgsVideoPlayer *vp, const char *path, bool loop) {
    if (!vp || !path || !path[0]) return false;

    close_media(vp);
    if (vp->audio_dev != 0) {
        SDL_ClearQueuedAudio(vp->audio_dev);
    }
    vp->playing = false;
    vp->finished = false;
    vp->loop = loop;

    /* Open file via standard POSIX FILE* + custom AVIOContext so Switch sdmc:/ paths
     * are NEVER misinterpreted as FFmpeg URL protocol schemes! */
    vp->fp = fopen(path, "rb");
    if (!vp->fp) {
        snprintf(vp->last_error, sizeof(vp->last_error), "fopen failed: %s", path);
        return false;
    }
    const int io_buf_sz = 65536;
    vp->avio_buf = (uint8_t *)av_malloc((size_t)io_buf_sz);
    if (!vp->avio_buf) {
        snprintf(vp->last_error, sizeof(vp->last_error), "av_malloc failed");
        close_media(vp);
        return false;
    }
    vp->avio_ctx = avio_alloc_context(vp->avio_buf, io_buf_sz, 0, vp->fp,
                                      dgs_avio_read, NULL, dgs_avio_seek);
    if (!vp->avio_ctx) {
        av_freep(&vp->avio_buf);
        snprintf(vp->last_error, sizeof(vp->last_error), "avio_alloc_context failed");
        close_media(vp);
        return false;
    }
    vp->fmt_ctx = avformat_alloc_context();
    if (!vp->fmt_ctx) {
        snprintf(vp->last_error, sizeof(vp->last_error), "avformat_alloc_context failed");
        close_media(vp);
        return false;
    }
    vp->fmt_ctx->pb = vp->avio_ctx;
    vp->fmt_ctx->flags |= AVFMT_FLAG_CUSTOM_IO;

    int err = avformat_open_input(&vp->fmt_ctx, NULL, NULL, NULL);
    if (err < 0) {
        char ebuf[96];
        av_strerror(err, ebuf, sizeof(ebuf));
        snprintf(vp->last_error, sizeof(vp->last_error), "open: %s", ebuf);
        vp->fmt_ctx = NULL; /* freed by avformat_open_input on failure */
        close_media(vp);
        return false;
    }
    err = avformat_find_stream_info(vp->fmt_ctx, NULL);
    if (err < 0) {
        char ebuf[96];
        av_strerror(err, ebuf, sizeof(ebuf));
        snprintf(vp->last_error, sizeof(vp->last_error), "stream_info: %s", ebuf);
        close_media(vp);
        return false;
    }

    vp->vstream_idx = av_find_best_stream(vp->fmt_ctx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (vp->vstream_idx < 0) {
        snprintf(vp->last_error, sizeof(vp->last_error), "no video stream");
        close_media(vp);
        return false;
    }

    AVStream *vs = vp->fmt_ctx->streams[vp->vstream_idx];
    const AVCodec *vcodec = avcodec_find_decoder(vs->codecpar->codec_id);
    if (!vcodec) {
        snprintf(vp->last_error, sizeof(vp->last_error), "no decoder id=%d", (int)vs->codecpar->codec_id);
        close_media(vp);
        return false;
    }
    vp->vdec_ctx = avcodec_alloc_context3(vcodec);
    if (!vp->vdec_ctx || avcodec_parameters_to_context(vp->vdec_ctx, vs->codecpar) < 0) {
        snprintf(vp->last_error, sizeof(vp->last_error), "vdec alloc failed");
        close_media(vp);
        return false;
    }
    /* Single-threaded decode: safer on Switch libnx (zero pthread stack issues) */
    vp->vdec_ctx->thread_count = 1;
    err = avcodec_open2(vp->vdec_ctx, vcodec, NULL);
    if (err < 0) {
        char ebuf[96];
        av_strerror(err, ebuf, sizeof(ebuf));
        snprintf(vp->last_error, sizeof(vp->last_error), "avcodec_open2: %s", ebuf);
        close_media(vp);
        return false;
    }
    vp->last_error[0] = '\0';

    vp->v_time_base = av_q2d(vs->time_base);
    double fps = av_q2d(vs->avg_frame_rate);
    if (fps < 1.0 || fps > 120.0) fps = av_q2d(vs->r_frame_rate);
    if (fps < 1.0 || fps > 120.0) fps = 24.0;
    vp->frame_duration = 1.0 / fps;

    /* Optional embedded AAC/audio stream */
    vp->astream_idx = av_find_best_stream(vp->fmt_ctx, AVMEDIA_TYPE_AUDIO, -1, vp->vstream_idx, NULL, 0);
    if (vp->astream_idx >= 0 && vp->audio_dev != 0) {
        AVStream *as = vp->fmt_ctx->streams[vp->astream_idx];
        const AVCodec *acodec = avcodec_find_decoder(as->codecpar->codec_id);
        if (acodec) {
            vp->adec_ctx = avcodec_alloc_context3(acodec);
            if (vp->adec_ctx && avcodec_parameters_to_context(vp->adec_ctx, as->codecpar) >= 0 &&
                avcodec_open2(vp->adec_ctx, acodec, NULL) >= 0) {
                AVChannelLayout out_layout = AV_CHANNEL_LAYOUT_STEREO;
                if (swr_alloc_set_opts2(&vp->swr_ctx,
                        &out_layout, AV_SAMPLE_FMT_S16, 48000,
                        &vp->adec_ctx->ch_layout, vp->adec_ctx->sample_fmt, vp->adec_ctx->sample_rate,
                        0, NULL) < 0 || swr_init(vp->swr_ctx) < 0) {
                    if (vp->swr_ctx) swr_free(&vp->swr_ctx);
                }
            } else if (vp->adec_ctx) {
                avcodec_free_context(&vp->adec_ctx);
            }
        }
    }

    snprintf(vp->current_path, sizeof(vp->current_path), "%s", path);
    vp->playing = true;
    vp->finished = false;
    vp->clock_sec = 0.0;
    vp->next_frame_pts = 0.0;
    return true;
}

void dgs_video_stop(DgsVideoPlayer *vp) {
    if (!vp) return;
    close_media(vp);
    if (vp->audio_dev != 0) SDL_ClearQueuedAudio(vp->audio_dev);
    vp->playing = false;
    vp->finished = false;
    vp->current_path[0] = '\0';
}

static void queue_audio_frame(DgsVideoPlayer *vp, AVFrame *af) {
    if (!vp->swr_ctx || vp->audio_dev == 0 || vp->muted || vp->volume <= 0) return;

    int out_samples = av_rescale_rnd(
        swr_get_delay(vp->swr_ctx, vp->adec_ctx->sample_rate) + af->nb_samples,
        48000, vp->adec_ctx->sample_rate, AV_ROUND_UP);
    int needed = out_samples * 4;
    if (needed <= 0) return;
    if (needed > vp->audio_buf_cap) {
        uint8_t *nb = (uint8_t *)realloc(vp->audio_buf, (size_t)needed);
        if (!nb) return;
        vp->audio_buf = nb;
        vp->audio_buf_cap = needed;
    }

    uint8_t *out_ptrs[1] = { vp->audio_buf };
    int converted = swr_convert(vp->swr_ctx, out_ptrs, out_samples,
                                (const uint8_t **)af->data, af->nb_samples);
    if (converted <= 0) return;

    if (vp->volume < 100) {
        int16_t *pcm = (int16_t *)vp->audio_buf;
        int total_s16 = converted * 2;
        for (int i = 0; i < total_s16; ++i) {
            pcm[i] = (int16_t)((pcm[i] * vp->volume) / 100);
        }
    }

    /* Prevent runaway audio buffer growth */
    if (SDL_GetQueuedAudioSize(vp->audio_dev) < (Uint32)(48000 * 4)) {
        SDL_QueueAudio(vp->audio_dev, vp->audio_buf, (Uint32)(converted * 4));
    }
}

static bool decode_next_video_frame(DgsVideoPlayer *vp) {
    while (true) {
        int r = avcodec_receive_frame(vp->vdec_ctx, vp->vframe);
        if (r == 0) {
            return true;
        }
        if (r == AVERROR_EOF) {
            return false;
        }

        if (vp->eof_reached) {
            return false;
        }

        int rr = av_read_frame(vp->fmt_ctx, vp->pkt);
        if (rr < 0) {
            vp->eof_reached = true;
            avcodec_send_packet(vp->vdec_ctx, NULL);
            continue;
        }

        if (vp->pkt->stream_index == vp->vstream_idx) {
            avcodec_send_packet(vp->vdec_ctx, vp->pkt);
        } else if (vp->pkt->stream_index == vp->astream_idx && vp->adec_ctx) {
            if (avcodec_send_packet(vp->adec_ctx, vp->pkt) == 0) {
                while (avcodec_receive_frame(vp->adec_ctx, vp->aframe) == 0) {
                    queue_audio_frame(vp, vp->aframe);
                }
            }
        }
        av_packet_unref(vp->pkt);
    }
}

bool dgs_video_update(DgsVideoPlayer *vp, float dt_sec) {
    if (!vp || !vp->playing || vp->paused || !vp->fmt_ctx) return false;
    if (dt_sec > 0.1f) dt_sec = 0.1f;

    /* Show first frame immediately on open */
    if (vp->clock_sec == 0.0 && vp->next_frame_pts == 0.0) {
        if (decode_next_video_frame(vp)) {
            (void)upload_frame(vp);
            vp->next_frame_pts = vp->frame_duration;
            vp->clock_sec += (double)dt_sec;
            return true;
        }
    }

    vp->clock_sec += (double)dt_sec;
    bool updated = false;

    while (vp->clock_sec >= vp->next_frame_pts) {
        if (!decode_next_video_frame(vp)) {
            if (vp->loop) {
                av_seek_frame(vp->fmt_ctx, -1, 0, AVSEEK_FLAG_BACKWARD);
                avcodec_flush_buffers(vp->vdec_ctx);
                if (vp->adec_ctx) avcodec_flush_buffers(vp->adec_ctx);
                vp->eof_reached = false;
                vp->clock_sec = 0.0;
                vp->next_frame_pts = 0.0;
                if (decode_next_video_frame(vp)) {
                    updated = upload_frame(vp);
                    vp->next_frame_pts = vp->frame_duration;
                }
            } else {
                vp->playing = false;
                vp->finished = true;
            }
            break;
        }

        updated = upload_frame(vp);
        vp->next_frame_pts += vp->frame_duration;
    }

    return updated;
}

void dgs_video_render(DgsVideoPlayer *vp, SDL_Renderer *sdl_renderer) {
    if (!vp || !vp->texture || !vp->has_frame || !sdl_renderer) return;
    SDL_Rect dst = {0, 0, 1280, 720};
    if (vp->tex_w > 0 && vp->tex_h > 0) {
        float src_ar = (float)vp->tex_w / (float)vp->tex_h;
        float dst_ar = 1280.0f / 720.0f;
        if (src_ar > dst_ar) {
            dst.h = (int)(1280.0f / src_ar);
            dst.y = (720 - dst.h) / 2;
        } else {
            dst.w = (int)(720.0f * src_ar);
            dst.x = (1280 - dst.w) / 2;
        }
    }
    SDL_RenderCopy(sdl_renderer, vp->texture, NULL, &dst);
}

bool dgs_video_is_playing(const DgsVideoPlayer *vp) {
    return vp && vp->playing;
}

bool dgs_video_has_finished(const DgsVideoPlayer *vp) {
    return vp && vp->finished;
}

bool dgs_video_has_frame(const DgsVideoPlayer *vp) {
    return vp && vp->has_frame;
}

uint32_t dgs_video_frames_decoded(const DgsVideoPlayer *vp) {
    return vp ? vp->frames_decoded : 0u;
}

const char *dgs_video_current_path(const DgsVideoPlayer *vp) {
    return vp ? vp->current_path : "";
}

const char *dgs_video_last_error(const DgsVideoPlayer *vp) {
    return vp ? vp->last_error : "";
}
