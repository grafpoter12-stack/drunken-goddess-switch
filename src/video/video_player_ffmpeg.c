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
    uint8_t *y_buf;
    uint8_t *u_buf;
    uint8_t *v_buf;
    int yuv_w;
    int yuv_h;
    int yuv_cap_w;
    int yuv_cap_h;
    bool yuv_dirty;
    uint32_t frames_decoded;

    int vstream_idx;
    int astream_idx;
    double v_time_base;
    double frame_duration;
    double duration_sec;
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
    /* Stereo S16 ring buffer fed by decoder, drained by single SDL audio callback */
    int16_t *ring_pcm;
    uint32_t ring_cap_frames;
    volatile uint32_t ring_read;
    volatile uint32_t ring_write;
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
    vp->ring_cap_frames = 48000 * 2; /* 2s ring buffer for smooth opening AAC playback */
    vp->ring_pcm = (int16_t *)calloc((size_t)vp->ring_cap_frames * 2u, sizeof(int16_t));
    if (!vp->pkt || !vp->vframe || !vp->aframe || !vp->audio_buf || !vp->ring_pcm) {
        dgs_video_destroy(vp);
        return NULL;
    }
    return vp;
}

void dgs_video_destroy(DgsVideoPlayer *vp) {
    if (!vp) return;
    close_media(vp);
    if (vp->texture) SDL_DestroyTexture(vp->texture);
    if (vp->pkt) av_packet_free(&vp->pkt);
    if (vp->vframe) av_frame_free(&vp->vframe);
    if (vp->aframe) av_frame_free(&vp->aframe);
    free(vp->rgba_buf);
    free(vp->y_buf);
    free(vp->u_buf);
    free(vp->v_buf);
    free(vp->audio_buf);
    free(vp->ring_pcm);
    free(vp);
}

void dgs_video_set_volume(DgsVideoPlayer *vp, int volume_0_100, bool muted) {
    if (!vp) return;
    vp->volume = volume_0_100 < 0 ? 0 : (volume_0_100 > 100 ? 100 : volume_0_100);
    vp->muted = muted;
    if (muted) {
        vp->ring_read = vp->ring_write;
    }
}

void dgs_video_set_paused(DgsVideoPlayer *vp, bool paused) {
    if (!vp) return;
    vp->paused = paused;
}

int dgs_video_pull_audio_s16(DgsVideoPlayer *vp, int16_t *out, int max_frames) {
    if (!vp || !vp->ring_pcm || !out || max_frames <= 0 || vp->muted || vp->paused) return 0;
    uint32_t r = vp->ring_read;
    uint32_t w = vp->ring_write;
    uint32_t avail = (w >= r) ? (w - r) : (vp->ring_cap_frames - r + w);
    int take = (int)((avail < (uint32_t)max_frames) ? avail : (uint32_t)max_frames);
    for (int i = 0; i < take; ++i) {
        uint32_t idx = (r + (uint32_t)i) % vp->ring_cap_frames;
        out[i * 2 + 0] = vp->ring_pcm[idx * 2 + 0];
        out[i * 2 + 1] = vp->ring_pcm[idx * 2 + 1];
    }
    vp->ring_read = (r + (uint32_t)take) % vp->ring_cap_frames;
    return take;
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

static bool decode_next_video_frame(DgsVideoPlayer *vp);
static void copy_yuv_planes(DgsVideoPlayer *vp);
static bool upload_frame(DgsVideoPlayer *vp);

bool dgs_video_open(DgsVideoPlayer *vp, const char *path, bool loop) {
    if (!vp || !path || !path[0]) return false;

    close_media(vp);
    vp->ring_read = vp->ring_write;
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
    vp->duration_sec = 0.0;
    if (vp->fmt_ctx->duration > 0) {
        vp->duration_sec = (double)vp->fmt_ctx->duration / (double)AV_TIME_BASE;
    } else if (vs->duration > 0) {
        vp->duration_sec = (double)vs->duration * vp->v_time_base;
    }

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

    /* Immediately decode frame 0 so characters NEVER disappear during transitions */
    if (decode_next_video_frame(vp)) {
        copy_yuv_planes(vp);
        if (vp->sdl) (void)upload_frame(vp);
        else vp->frames_decoded++;
        vp->next_frame_pts = vp->frame_duration;
    }
    return true;
}

void dgs_video_stop(DgsVideoPlayer *vp) {
    if (!vp) return;
    close_media(vp);
    vp->ring_read = vp->ring_write;
    vp->playing = false;
    vp->finished = false;
    vp->current_path[0] = '\0';
}

static void queue_audio_frame(DgsVideoPlayer *vp, AVFrame *af) {
    if (!vp->swr_ctx || !vp->ring_pcm || vp->muted || vp->volume <= 0) return;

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

    int16_t *pcm = (int16_t *)vp->audio_buf;
    uint32_t w = vp->ring_write;
    uint32_t r = vp->ring_read;
    for (int i = 0; i < converted; ++i) {
        uint32_t next_w = (w + 1u) % vp->ring_cap_frames;
        if (next_w == r) break; /* drop excess if full */
        int32_t l = (pcm[i * 2 + 0] * vp->volume) / 100;
        int32_t rv = (pcm[i * 2 + 1] * vp->volume) / 100;
        vp->ring_pcm[w * 2 + 0] = (int16_t)l;
        vp->ring_pcm[w * 2 + 1] = (int16_t)rv;
        w = next_w;
    }
    vp->ring_write = w;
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

static void copy_yuv_planes(DgsVideoPlayer *vp) {
    AVFrame *f = vp->vframe;
    if (!f || f->width <= 0 || f->height <= 0) return;
    int w = f->width & ~1;
    int h = f->height & ~1;
    if (w <= 0 || h <= 0) return;

    if (w > vp->yuv_cap_w || h > vp->yuv_cap_h) {
        size_t ysz = (size_t)w * (size_t)h;
        size_t uvsz = (size_t)(w / 2) * (size_t)(h / 2);
        free(vp->y_buf);
        free(vp->u_buf);
        free(vp->v_buf);
        vp->y_buf = (uint8_t *)malloc(ysz);
        vp->u_buf = (uint8_t *)malloc(uvsz);
        vp->v_buf = (uint8_t *)malloc(uvsz);
        vp->yuv_cap_w = w;
        vp->yuv_cap_h = h;
    }
    if (!vp->y_buf || !vp->u_buf || !vp->v_buf) return;

    if (f->format == AV_PIX_FMT_YUV420P || f->format == AV_PIX_FMT_YUVJ420P) {
        for (int row = 0; row < h; row++) {
            memcpy(vp->y_buf + (size_t)row * (size_t)w, f->data[0] + (size_t)row * (size_t)f->linesize[0], (size_t)w);
        }
        for (int row = 0; row < h / 2; row++) {
            memcpy(vp->u_buf + (size_t)row * (size_t)(w / 2), f->data[1] + (size_t)row * (size_t)f->linesize[1], (size_t)(w / 2));
            memcpy(vp->v_buf + (size_t)row * (size_t)(w / 2), f->data[2] + (size_t)row * (size_t)f->linesize[2], (size_t)(w / 2));
        }
        vp->yuv_w = w;
        vp->yuv_h = h;
        vp->yuv_dirty = true;
        vp->has_frame = true;
    }
}

bool dgs_video_update(DgsVideoPlayer *vp, float dt_sec) {
    if (!vp || !vp->playing || vp->paused || !vp->fmt_ctx) return false;
    if (dt_sec > 0.1f) dt_sec = 0.1f;

    /* Show first frame immediately on open */
    if (vp->clock_sec == 0.0 && vp->next_frame_pts == 0.0) {
        if (decode_next_video_frame(vp)) {
            copy_yuv_planes(vp);
            if (vp->sdl) (void)upload_frame(vp);
            else vp->frames_decoded++;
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
                    copy_yuv_planes(vp);
                    if (vp->sdl) updated = upload_frame(vp);
                    else { updated = true; vp->frames_decoded++; }
                    vp->next_frame_pts = vp->frame_duration;
                }
            } else {
                vp->playing = false;
                vp->finished = true;
            }
            break;
        }

        copy_yuv_planes(vp);
        if (vp->sdl) updated = upload_frame(vp);
        else { updated = true; vp->frames_decoded++; }
        vp->next_frame_pts += vp->frame_duration;
    }

    return updated;
}

bool dgs_video_lock_yuv(DgsVideoPlayer *vp, const uint8_t **y, const uint8_t **u, const uint8_t **v,
                        int *w, int *h, bool *dirty) {
    if (!vp || !vp->has_frame || !vp->y_buf || vp->yuv_w <= 0 || vp->yuv_h <= 0) return false;
    if (y) *y = vp->y_buf;
    if (u) *u = vp->u_buf;
    if (v) *v = vp->v_buf;
    if (w) *w = vp->yuv_w;
    if (h) *h = vp->yuv_h;
    if (dirty) *dirty = vp->yuv_dirty;
    vp->yuv_dirty = false;
    return true;
}

void dgs_video_clear_frame(DgsVideoPlayer *vp) {
    if (!vp) return;
    vp->has_frame = false;
    vp->yuv_dirty = false;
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

double dgs_video_duration_sec(const DgsVideoPlayer *vp) {
    return vp ? vp->duration_sec : 0.0;
}

double dgs_video_position_sec(const DgsVideoPlayer *vp) {
    return vp ? vp->clock_sec : 0.0;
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
