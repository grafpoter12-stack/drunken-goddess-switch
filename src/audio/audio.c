#include "audio.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void dgs_audio_init(DgsAudioEngine *ae) {
    memset(ae, 0, sizeof(*ae));
    ae->bgm_volume = 65;
    ae->sfx_volume = 80;
    ae->bgm_fade = 0.0f;
    ae->bgm_target_fade = 1.0f;
}

void dgs_audio_set_settings(DgsAudioEngine *ae, int bgm_vol, int sfx_vol, bool muted) {
    ae->bgm_volume = bgm_vol < 0 ? 0 : (bgm_vol > 100 ? 100 : bgm_vol);
    ae->sfx_volume = sfx_vol < 0 ? 0 : (sfx_vol > 100 ? 100 : sfx_vol);
    ae->muted = muted;
}

void dgs_audio_set_paused(DgsAudioEngine *ae, bool paused) {
    ae->paused = paused;
    ae->bgm_target_fade = paused ? 0.25f : 1.0f;
}

void dgs_audio_set_tension(DgsAudioEngine *ae, float tension_0_to_1) {
    ae->intox_tension = clampf(tension_0_to_1, 0.0f, 1.0f);
}

void dgs_audio_trigger_sfx(DgsAudioEngine *ae, DgsSfxId sfx) {
    if (sfx == SFX_NONE) return;
    ae->active_sfx = sfx;
    ae->sfx_time = 0.0f;
    ae->sfx_phase = 0.0;
    ae->sfx_trigger_count++;
    switch (sfx) {
        case SFX_UI_MOVE:      ae->sfx_duration = 0.055f; break;
        case SFX_UI_CONFIRM:   ae->sfx_duration = 0.12f;  break;
        case SFX_UI_CANCEL:    ae->sfx_duration = 0.14f;  break;
        case SFX_GLASS_POUR:   ae->sfx_duration = 0.30f;  break;
        case SFX_GLASS_CLINK:  ae->sfx_duration = 0.22f;  break;
        case SFX_CARD_USE:     ae->sfx_duration = 0.20f;  break;
        case SFX_WIN_STING:    ae->sfx_duration = 0.65f;  break;
        case SFX_LOSE_STING:   ae->sfx_duration = 0.70f;  break;
        case SFX_ENDING_CHIME: ae->sfx_duration = 1.10f;  break;
        default:               ae->sfx_duration = 0.10f;  break;
    }
}

static float synth_sfx(DgsAudioEngine *ae, float dt) {
    if (ae->active_sfx == SFX_NONE) return 0.0f;
    ae->sfx_time += dt;
    if (ae->sfx_time >= ae->sfx_duration) {
        ae->active_sfx = SFX_NONE;
        return 0.0f;
    }
    float t = ae->sfx_time / ae->sfx_duration;
    float env = (1.0f - t) * (1.0f - t);
    float freq = 440.0f;
    float s = 0.0f;

    switch (ae->active_sfx) {
        case SFX_UI_MOVE:
            freq = 520.0f;
            s = sinf((float)ae->sfx_phase) * env * 0.25f;
            break;
        case SFX_UI_CONFIRM:
            freq = t < 0.45f ? 523.25f : 659.25f;
            s = sinf((float)ae->sfx_phase) * env * 0.35f;
            break;
        case SFX_UI_CANCEL:
            freq = 330.0f - 110.0f * t;
            s = sinf((float)ae->sfx_phase) * env * 0.30f;
            break;
        case SFX_GLASS_CLINK:
            freq = 1480.0f;
            s = (sinf((float)ae->sfx_phase) + 0.4f * sinf((float)ae->sfx_phase * 2.71f)) * env * 0.28f;
            break;
        case SFX_GLASS_POUR: {
            float wobble = sinf(ae->sfx_time * 38.0f) * 0.5f + 0.5f;
            freq = 220.0f + 160.0f * wobble;
            s = sinf((float)ae->sfx_phase) * env * 0.30f;
            break;
        }
        case SFX_CARD_USE:
            freq = 400.0f + 420.0f * t;
            s = sinf((float)ae->sfx_phase) * env * 0.30f;
            break;
        case SFX_WIN_STING:
            if (t < 0.33f) freq = 392.0f;
            else if (t < 0.66f) freq = 493.88f;
            else freq = 587.33f;
            s = sinf((float)ae->sfx_phase) * (1.0f - t) * 0.38f;
            break;
        case SFX_LOSE_STING:
            if (t < 0.4f) freq = 220.0f;
            else freq = 164.81f;
            s = (sinf((float)ae->sfx_phase) + 0.25f * sinf((float)ae->sfx_phase * 1.5f)) * (1.0f - t) * 0.38f;
            break;
        case SFX_ENDING_CHIME:
            freq = t < 0.5f ? 329.63f : 440.0f;
            s = (sinf((float)ae->sfx_phase) + 0.3f * sinf((float)ae->sfx_phase * 2.0f)) * (1.0f - t) * 0.36f;
            break;
        default:
            break;
    }

    ae->sfx_phase += 2.0 * M_PI * (double)freq / (double)DGS_AUDIO_SAMPLE_RATE;
    return s;
}

void dgs_audio_mix_stereo_s16(DgsAudioEngine *ae, int16_t *out, int frames) {
    if (!ae || !out || frames <= 0) return;
    const float dt = 1.0f / (float)DGS_AUDIO_SAMPLE_RATE;
    const float bgm_gain = ae->muted ? 0.0f : ((float)ae->bgm_volume / 100.0f) * 0.18f;
    const float sfx_gain = ae->muted ? 0.0f : ((float)ae->sfx_volume / 100.0f) * 0.65f;

    /* Dark tavern D-minor drone freqs (shift subtly with tension) */
    const double f_a = 73.42;  /* D2 */
    const double f_b = 110.00; /* A2 */
    const double f_c = 174.61 - 10.0 * (double)ae->intox_tension; /* F3 -> tension */

    for (int i = 0; i < frames; ++i) {
        /* Smooth fade to eliminate clicks */
        ae->bgm_fade += (ae->bgm_target_fade - ae->bgm_fade) * 0.002f;

        float lfo = 0.72f + 0.28f * sinf((float)ae->lfo_phase);
        float drone =
            0.48f * sinf((float)ae->phase_a) +
            0.28f * sinf((float)ae->phase_b) +
            0.24f * sinf((float)ae->phase_c) * lfo;

        float pan = 0.15f * sinf((float)ae->lfo_phase * 0.5f);
        float bgm_l = drone * bgm_gain * ae->bgm_fade * (1.0f - pan);
        float bgm_r = drone * bgm_gain * ae->bgm_fade * (1.0f + pan);

        float sfx = synth_sfx(ae, dt) * sfx_gain;

        float mix_l = clampf(bgm_l + sfx, -0.95f, 0.95f);
        float mix_r = clampf(bgm_r + sfx, -0.95f, 0.95f);

        out[i * 2 + 0] = (int16_t)(mix_l * 32767.0f);
        out[i * 2 + 1] = (int16_t)(mix_r * 32767.0f);

        ae->phase_a += 2.0 * M_PI * f_a / (double)DGS_AUDIO_SAMPLE_RATE;
        ae->phase_b += 2.0 * M_PI * f_b / (double)DGS_AUDIO_SAMPLE_RATE;
        ae->phase_c += 2.0 * M_PI * f_c / (double)DGS_AUDIO_SAMPLE_RATE;
        ae->lfo_phase += 2.0 * M_PI * (0.25 + 0.65 * (double)ae->intox_tension) / (double)DGS_AUDIO_SAMPLE_RATE;
    }
}
