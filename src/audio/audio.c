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
    ae->bgm_volume = 70;
    ae->sfx_volume = 85;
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
        case SFX_UI_MOVE:      ae->sfx_duration = 0.07f; break;
        case SFX_UI_CONFIRM:   ae->sfx_duration = 0.16f; break;
        case SFX_UI_CANCEL:    ae->sfx_duration = 0.16f; break;
        case SFX_GLASS_POUR:   ae->sfx_duration = 0.42f; break;
        case SFX_GLASS_CLINK:  ae->sfx_duration = 0.30f; break;
        case SFX_CARD_USE:     ae->sfx_duration = 0.28f; break;
        case SFX_WIN_STING:    ae->sfx_duration = 0.85f; break;
        case SFX_LOSE_STING:   ae->sfx_duration = 0.90f; break;
        case SFX_ENDING_CHIME: ae->sfx_duration = 1.40f; break;
        default:               ae->sfx_duration = 0.12f; break;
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
            freq = 560.0f;
            s = sinf((float)ae->sfx_phase) * env * 0.32f;
            break;
        case SFX_UI_CONFIRM:
            freq = t < 0.40f ? 523.25f : 783.99f;
            s = (sinf((float)ae->sfx_phase) + 0.25f * sinf((float)ae->sfx_phase * 2.0f)) * env * 0.40f;
            break;
        case SFX_UI_CANCEL:
            freq = 330.0f - 120.0f * t;
            s = sinf((float)ae->sfx_phase) * env * 0.36f;
            break;
        case SFX_GLASS_CLINK:
            freq = 1660.0f;
            s = (sinf((float)ae->sfx_phase) + 0.45f * sinf((float)ae->sfx_phase * 2.71f)) * env * 0.38f;
            break;
        case SFX_GLASS_POUR: {
            float wobble = sinf(ae->sfx_time * 32.0f) * 0.5f + 0.5f;
            freq = 190.0f + 180.0f * wobble;
            s = (sinf((float)ae->sfx_phase) + 0.3f * sinf((float)ae->sfx_phase * 0.5f)) * env * 0.38f;
            break;
        }
        case SFX_CARD_USE:
            freq = 360.0f + 520.0f * t;
            s = (sinf((float)ae->sfx_phase) + 0.25f * sinf((float)ae->sfx_phase * 1.5f)) * env * 0.36f;
            break;
        case SFX_WIN_STING:
            if (t < 0.28f) freq = 392.0f;
            else if (t < 0.56f) freq = 493.88f;
            else freq = 587.33f;
            s = (sinf((float)ae->sfx_phase) + 0.3f * sinf((float)ae->sfx_phase * 2.0f)) * (1.0f - t) * 0.45f;
            break;
        case SFX_LOSE_STING:
            if (t < 0.35f) freq = 220.0f;
            else if (t < 0.65f) freq = 185.0f;
            else freq = 146.83f;
            s = (sinf((float)ae->sfx_phase) + 0.35f * sinf((float)ae->sfx_phase * 1.5f)) * (1.0f - t) * 0.45f;
            break;
        case SFX_ENDING_CHIME:
            freq = t < 0.45f ? 293.66f : 440.0f;
            s = (sinf((float)ae->sfx_phase) + 0.4f * sinf((float)ae->sfx_phase * 2.0f)) * (1.0f - t) * 0.44f;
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
    const float bgm_gain = ae->muted ? 0.0f : ((float)ae->bgm_volume / 100.0f) * 0.28f;
    const float sfx_gain = ae->muted ? 0.0f : ((float)ae->sfx_volume / 100.0f) * 0.72f;

    /* Warm gothic tavern chord progression: Dm -> Bb -> Gm -> A7 (4s per chord) */
    static const double chord_root[4] = { 73.42, 58.27, 98.00, 55.00 };
    static const double chord_mid[4]  = { 174.61, 146.83, 196.00, 138.59 };
    static const double chord_top[4]  = { 220.00, 233.08, 293.66, 220.00 };

    static double bar_clock = 0.0;
    static double hb_phase = 0.0;

    for (int i = 0; i < frames; ++i) {
        ae->bgm_fade += (ae->bgm_target_fade - ae->bgm_fade) * 0.002f;
        bar_clock += (double)dt;
        int chord_idx = ((int)(bar_clock / 4.0)) & 3;
        float chord_pos = (float)fmod(bar_clock, 4.0) / 4.0f;
        /* Soft breathing swell per chord bar */
        float bar_env = 0.55f + 0.45f * sinf(chord_pos * (float)M_PI);

        double f_a = chord_root[chord_idx];
        double f_b = chord_mid[chord_idx];
        double f_c = chord_top[chord_idx] - 6.0 * (double)ae->intox_tension;

        float lfo = 0.76f + 0.24f * sinf((float)ae->lfo_phase);
        float drone =
            0.46f * sinf((float)ae->phase_a) +
            0.30f * sinf((float)ae->phase_b) * bar_env +
            0.24f * sinf((float)ae->phase_c) * lfo * bar_env;

        /* Subtle bass heartbeat pulse when intoxication rises above 45% */
        float pulse = 0.0f;
        if (ae->intox_tension > 0.45f && !ae->paused) {
            float beat_hz = 1.05f + 1.15f * ae->intox_tension;
            hb_phase += (double)beat_hz * (double)dt;
            if (hb_phase >= 1.0) hb_phase -= 1.0;
            if (hb_phase < 0.14) {
                float p = (float)(hb_phase / 0.14);
                pulse = sinf(p * (float)M_PI) * sinf(p * 6.0f * (float)M_PI) * (ae->intox_tension - 0.40f) * 0.55f;
            }
        }

        float pan = 0.18f * sinf((float)ae->lfo_phase * 0.5f);
        float bgm_l = (drone + pulse) * bgm_gain * ae->bgm_fade * (1.0f - pan);
        float bgm_r = (drone + pulse) * bgm_gain * ae->bgm_fade * (1.0f + pan);

        float sfx = synth_sfx(ae, dt) * sfx_gain;

        float mix_l = clampf(bgm_l + sfx, -0.95f, 0.95f);
        float mix_r = clampf(bgm_r + sfx, -0.95f, 0.95f);

        out[i * 2 + 0] = (int16_t)(mix_l * 32767.0f);
        out[i * 2 + 1] = (int16_t)(mix_r * 32767.0f);

        ae->phase_a += 2.0 * M_PI * f_a / (double)DGS_AUDIO_SAMPLE_RATE;
        ae->phase_b += 2.0 * M_PI * f_b / (double)DGS_AUDIO_SAMPLE_RATE;
        ae->phase_c += 2.0 * M_PI * f_c / (double)DGS_AUDIO_SAMPLE_RATE;
        ae->lfo_phase += 2.0 * M_PI * (0.22 + 0.55 * (double)ae->intox_tension) / (double)DGS_AUDIO_SAMPLE_RATE;
    }
}
