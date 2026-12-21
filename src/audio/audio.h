#ifndef DGS_AUDIO_H
#define DGS_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

#define DGS_AUDIO_SAMPLE_RATE 48000

typedef enum {
    SFX_NONE = 0,
    SFX_UI_MOVE,
    SFX_UI_CONFIRM,
    SFX_UI_CANCEL,
    SFX_GLASS_POUR,
    SFX_GLASS_CLINK,
    SFX_CARD_USE,
    SFX_WIN_STING,
    SFX_LOSE_STING,
    SFX_ENDING_CHIME
} DgsSfxId;

typedef struct {
    int bgm_volume;   /* 0..100 */
    int sfx_volume;   /* 0..100 */
    bool muted;
    bool paused;
    float bgm_fade;   /* 0..1 */
    float bgm_target_fade;
    float intox_tension; /* 0..1 */
    double phase_a;
    double phase_b;
    double phase_c;
    double lfo_phase;
    DgsSfxId active_sfx;
    float sfx_time;
    float sfx_duration;
    double sfx_phase;
    uint32_t sfx_trigger_count;
} DgsAudioEngine;

void dgs_audio_init(DgsAudioEngine *ae);
void dgs_audio_set_settings(DgsAudioEngine *ae, int bgm_vol, int sfx_vol, bool muted);
void dgs_audio_set_paused(DgsAudioEngine *ae, bool paused);
void dgs_audio_set_tension(DgsAudioEngine *ae, float tension_0_to_1);
void dgs_audio_trigger_sfx(DgsAudioEngine *ae, DgsSfxId sfx);
/* Fills interleaved stereo int16 samples (frames * 2 samples). */
void dgs_audio_mix_stereo_s16(DgsAudioEngine *ae, int16_t *out, int frames);

#endif
