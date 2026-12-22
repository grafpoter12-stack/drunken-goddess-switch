#ifndef DGS_AUDIO_MIXER_H
#define DGS_AUDIO_MIXER_H

#include "audio.h"
#include "../core/rng.h"
#include "../core/types.h"
#include <stdbool.h>

typedef struct {
    bool ok;
    int missing_mandatory;
    uint32_t bgm_plays;
    uint32_t sfx_plays;
    uint32_t voice_plays;
    uint32_t failed_loads;
    char current_bgm[96];
    char last_sfx[96];
    char last_voice[96];
    char last_error[128];
} DgsOggAudioDiag;

typedef struct DgsOggAudio DgsOggAudio;

DgsOggAudio *dgs_ogg_audio_create(const char *data_dir);
void dgs_ogg_audio_destroy(DgsOggAudio *oa);
void dgs_ogg_audio_get_diag(const DgsOggAudio *oa, DgsOggAudioDiag *out);

void dgs_ogg_audio_apply_settings(DgsOggAudio *oa, int bgm_vol, int sfx_vol, bool muted, bool paused);

/* Switches BGM track if needed (no-op if already playing the target file). */
void dgs_ogg_audio_set_bgm_state(DgsOggAudio *oa, AppState state, int story_level, float tension_ratio, RoundOutcome outcome);
void dgs_ogg_audio_play_bgm_file(DgsOggAudio *oa, const char *rel_path, int loops);

/* Plays a real SE .ogg corresponding to DgsSfxId (or specific named clip). */
void dgs_ogg_audio_play_sfx(DgsOggAudio *oa, DgsSfxId sfx);
void dgs_ogg_audio_play_file(DgsOggAudio *oa, const char *rel_subpath, int channel_group);

/* Plays a contextual Femme voice clip from the Voice folder. */
typedef enum {
    VO_NONE = 0,
    VO_ROUND_START,
    VO_FEMME_CHEERS,
    VO_FEMME_DRINK_HIGH,
    VO_FEMME_DRINK_LOW,
    VO_FEMME_PUKE,
    VO_FEMME_WIN,
    VO_BAR_GREET
} DgsVoiceCue;

void dgs_ogg_audio_play_voice(DgsOggAudio *oa, DgsVoiceCue cue, int story_level, DgsRng *rng);

#endif
