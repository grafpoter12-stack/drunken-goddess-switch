#ifndef DGS_VIDEO_PLAYER_H
#define DGS_VIDEO_PLAYER_H

#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct DgsVideoPlayer DgsVideoPlayer;

DgsVideoPlayer *dgs_video_create(SDL_Renderer *sdl_renderer, SDL_AudioDeviceID audio_dev);
void dgs_video_destroy(DgsVideoPlayer *vp);

/* Opens and starts playing an MP4 file. Replaces any currently playing clip. */
bool dgs_video_open(DgsVideoPlayer *vp, const char *path, bool loop);
void dgs_video_stop(DgsVideoPlayer *vp);
void dgs_video_set_volume(DgsVideoPlayer *vp, int volume_0_100, bool muted);
void dgs_video_set_paused(DgsVideoPlayer *vp, bool paused);
/* Pulls interleaved stereo S16 48kHz samples decoded from current MP4 (returns frames copied). */
int dgs_video_pull_audio_s16(DgsVideoPlayer *vp, int16_t *out, int max_frames);

/* Advances decoding & audio queueing based on elapsed time. Returns true if a new frame was uploaded. */
bool dgs_video_update(DgsVideoPlayer *vp, float dt_sec);

/* Draws current/last decoded frame to fill logical 1280x720 keeping aspect ratio. */
void dgs_video_render(DgsVideoPlayer *vp, SDL_Renderer *sdl_renderer);

/* Exposes raw YUV420p planes for GPU shader upload & chroma-keying (zero CPU RGB conversion). */
bool dgs_video_lock_yuv(DgsVideoPlayer *vp, const uint8_t **y, const uint8_t **u, const uint8_t **v,
                        int *w, int *h, bool *dirty);
void dgs_video_clear_frame(DgsVideoPlayer *vp);

bool dgs_video_is_playing(const DgsVideoPlayer *vp);
bool dgs_video_has_finished(const DgsVideoPlayer *vp);
bool dgs_video_has_frame(const DgsVideoPlayer *vp);
double dgs_video_duration_sec(const DgsVideoPlayer *vp);
double dgs_video_position_sec(const DgsVideoPlayer *vp);
uint32_t dgs_video_frames_decoded(const DgsVideoPlayer *vp);
const char *dgs_video_current_path(const DgsVideoPlayer *vp);
const char *dgs_video_last_error(const DgsVideoPlayer *vp);

#endif
