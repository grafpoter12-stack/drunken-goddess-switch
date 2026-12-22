#include "audio_mixer.h"

#include <SDL2/SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_CACHED_CHUNKS 96

typedef struct {
    char key[96];
    Mix_Chunk *chunk;
} DgsChunkSlot;

struct DgsOggAudio {
    bool ok;
    char data_dir[256];
    Mix_Music *bgm;
    char current_bgm[128];
    int last_bgm_vol;
    int last_sfx_vol;
    bool last_muted;
    bool last_paused;
    DgsChunkSlot chunks[MAX_CACHED_CHUNKS];
    int chunk_count;

    DgsOggAudioDiag diag;
};

static bool file_nonempty(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && st.st_size > 0;
}

static int clamp_mix_vol(int vol_0_100, bool muted) {
    if (muted || vol_0_100 <= 0) return 0;
    if (vol_0_100 >= 100) return MIX_MAX_VOLUME;
    return (vol_0_100 * MIX_MAX_VOLUME) / 100;
}

DgsOggAudio *dgs_ogg_audio_create(const char *data_dir) {
    DgsOggAudio *oa = (DgsOggAudio *)calloc(1, sizeof(DgsOggAudio));
    if (!oa) return NULL;
    if (data_dir) snprintf(oa->data_dir, sizeof(oa->data_dir), "%s", data_dir);

    int initted = Mix_Init(MIX_INIT_OGG);
    if ((initted & MIX_INIT_OGG) == 0) {
        snprintf(oa->diag.last_error, sizeof(oa->diag.last_error), "Mix_Init(OGG): %s", Mix_GetError());
        fprintf(stderr, "[audio] WARN: %s\n", oa->diag.last_error);
    }
    if (Mix_OpenAudio(48000, AUDIO_S16SYS, 2, 2048) != 0) {
        snprintf(oa->diag.last_error, sizeof(oa->diag.last_error), "Mix_OpenAudio: %s", Mix_GetError());
        fprintf(stderr, "[audio] ERROR: %s\n", oa->diag.last_error);
        oa->ok = false;
        oa->diag.ok = false;
        return oa;
    }
    Mix_AllocateChannels(16);
    oa->ok = true;
    oa->diag.ok = true;
    oa->last_bgm_vol = -1;
    oa->last_sfx_vol = -1;

    /* Startup mandatory audio presence check (never silent failure) */
    static const char *mandatory[3] = {
        "BGM/bgm010.ogg", "SE/ClickButton.ogg", "Voice/BATTLE_DRAW_000.ogg"
    };
    for (int i = 0; i < 3; i++) {
        char probe[512];
        snprintf(probe, sizeof(probe), "%s/audio/%s", oa->data_dir, mandatory[i]);
        if (!file_nonempty(probe)) {
            oa->diag.missing_mandatory++;
            snprintf(oa->diag.last_error, sizeof(oa->diag.last_error), "missing: %s", mandatory[i]);
            fprintf(stderr, "[audio] WARN missing asset: %s\n", probe);
        }
    }
    return oa;
}

void dgs_ogg_audio_destroy(DgsOggAudio *oa) {
    if (!oa) return;
    if (oa->bgm) {
        Mix_HaltMusic();
        Mix_FreeMusic(oa->bgm);
        oa->bgm = NULL;
    }
    Mix_HaltChannel(-1);
    for (int i = 0; i < oa->chunk_count; i++) {
        if (oa->chunks[i].chunk) Mix_FreeChunk(oa->chunks[i].chunk);
    }
    if (oa->ok) {
        Mix_CloseAudio();
        Mix_Quit();
    }
    free(oa);
}

void dgs_ogg_audio_get_diag(const DgsOggAudio *oa, DgsOggAudioDiag *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!oa) {
        snprintf(out->last_error, sizeof(out->last_error), "audio not created");
        return;
    }
    *out = oa->diag;
}

void dgs_ogg_audio_apply_settings(DgsOggAudio *oa, int bgm_vol, int sfx_vol, bool muted, bool paused) {
    if (!oa || !oa->ok) return;
    if (bgm_vol != oa->last_bgm_vol || muted != oa->last_muted) {
        Mix_VolumeMusic(clamp_mix_vol(bgm_vol, muted));
        oa->last_bgm_vol = bgm_vol;
    }
    if (sfx_vol != oa->last_sfx_vol || muted != oa->last_muted) {
        Mix_Volume(-1, clamp_mix_vol(sfx_vol, muted));
        oa->last_sfx_vol = sfx_vol;
    }
    oa->last_muted = muted;

    if (paused != oa->last_paused) {
        if (paused) Mix_PauseMusic();
        else Mix_ResumeMusic();
        oa->last_paused = paused;
    }
}

static void play_bgm_file(DgsOggAudio *oa, const char *rel_path, int loops) {
    if (!oa || !oa->ok || !rel_path) return;
    if (strcmp(oa->current_bgm, rel_path) == 0 && (loops == 1 || Mix_PlayingMusic())) return;

    char full[512];
    snprintf(full, sizeof(full), "%s/audio/%s", oa->data_dir, rel_path);

    Mix_Music *next = Mix_LoadMUS(full);
    if (!next) {
        oa->diag.failed_loads++;
        snprintf(oa->diag.last_error, sizeof(oa->diag.last_error), "BGM fail %.48s: %.60s", rel_path, Mix_GetError());
        fprintf(stderr, "[audio] %s\n", oa->diag.last_error);
        return;
    }

    if (oa->bgm) {
        Mix_HaltMusic();
        Mix_FreeMusic(oa->bgm);
    }
    oa->bgm = next;
    snprintf(oa->current_bgm, sizeof(oa->current_bgm), "%s", rel_path);
    snprintf(oa->diag.current_bgm, sizeof(oa->diag.current_bgm), "%s", rel_path);
    oa->diag.bgm_plays++;
    Mix_VolumeMusic(clamp_mix_vol(oa->last_bgm_vol < 0 ? 70 : oa->last_bgm_vol, oa->last_muted));
    if (Mix_FadeInMusic(oa->bgm, loops, 350) != 0) {
        Mix_PlayMusic(oa->bgm, loops);
    }
    if (oa->last_paused) Mix_PauseMusic();
}

void dgs_ogg_audio_play_bgm_file(DgsOggAudio *oa, const char *rel_path, int loops) {
    play_bgm_file(oa, rel_path, loops);
}

void dgs_ogg_audio_set_bgm_state(DgsOggAudio *oa, AppState state, int story_level, float tension_ratio, RoundOutcome outcome) {
    if (!oa || !oa->ok) return;

    if (story_level < 1) story_level = 1;
    if (story_level > 5) story_level = 5;

    if (state == APP_STATE_BOOT) {
        play_bgm_file(oa, "BGM/opening_en.ogg", 1);
        return;
    }

    if (state == APP_STATE_MAIN_MENU || state == APP_STATE_LOADING || state == APP_STATE_SETTINGS) {
        play_bgm_file(oa, "BGM/bgm010.ogg", -1);
        return;
    }

    if (state == APP_STATE_BAR_HUB) {
        static const char *search_bgms[5] = {
            "BGM/bgm070.ogg", "BGM/bgm080.ogg", "BGM/bgm090.ogg", "BGM/bgm100.ogg", "BGM/bgm140.ogg"
        };
        play_bgm_file(oa, search_bgms[story_level - 1], -1);
        return;
    }

    if (state == APP_STATE_RESULT) {
        bool won = (outcome == ROUND_OUTCOME_PLAYER_WIN || outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
        play_bgm_file(oa, won ? "ME/me001.ogg" : "ME/me002.ogg", 1);
        return;
    }

    if (state == APP_STATE_ENDING) {
        play_bgm_file(oa, "ME/me006.ogg", 1);
        return;
    }

    if (state == APP_STATE_GAMEPLAY) {
        int tier = (tension_ratio >= 0.72f) ? 2 : ((tension_ratio >= 0.40f) ? 1 : 0);
        static const char *battle_bgms[5][3] = {
            {"BGM/bgm020-1.ogg", "BGM/bgm020-2.ogg", "BGM/bgm020-4.ogg"},
            {"BGM/bgm030-1.ogg", "BGM/bgm030-2.ogg", "BGM/bgm030-4.ogg"},
            {"BGM/bgm040-1.ogg", "BGM/bgm040-2.ogg", "BGM/bgm040-4.ogg"},
            {"BGM/bgm050-1.ogg", "BGM/bgm050-2.ogg", "BGM/bgm050-4.ogg"},
            {"BGM/bgm060_1.ogg", "BGM/bgm060_2.ogg", "BGM/bgm060_4.ogg"}
        };
        play_bgm_file(oa, battle_bgms[story_level - 1][tier], -1);
    }
}

static Mix_Chunk *get_or_load_chunk(DgsOggAudio *oa, const char *rel_path) {
    if (!oa || !oa->ok || !rel_path) return NULL;
    for (int i = 0; i < oa->chunk_count; i++) {
        if (strcmp(oa->chunks[i].key, rel_path) == 0) {
            return oa->chunks[i].chunk;
        }
    }
    char full[512];
    snprintf(full, sizeof(full), "%s/audio/%s", oa->data_dir, rel_path);
    Mix_Chunk *ch = Mix_LoadWAV(full);
    if (!ch) {
        oa->diag.failed_loads++;
        snprintf(oa->diag.last_error, sizeof(oa->diag.last_error), "WAV fail %.48s: %.60s", rel_path, Mix_GetError());
        fprintf(stderr, "[audio] %s\n", oa->diag.last_error);
        return NULL;
    }
    if (oa->chunk_count < MAX_CACHED_CHUNKS) {
        snprintf(oa->chunks[oa->chunk_count].key, sizeof(oa->chunks[0].key), "%s", rel_path);
        oa->chunks[oa->chunk_count].chunk = ch;
        oa->chunk_count++;
    }
    return ch;
}

void dgs_ogg_audio_play_file(DgsOggAudio *oa, const char *rel_subpath, int channel_group) {
    if (!oa || !oa->ok || !rel_subpath) return;
    Mix_Chunk *ch = get_or_load_chunk(oa, rel_subpath);
    if (!ch) return;
    int chan = (channel_group == 1) ? 14 : -1;
    Mix_Volume(chan, clamp_mix_vol(oa->last_sfx_vol < 0 ? 85 : oa->last_sfx_vol, oa->last_muted));
    if (Mix_PlayChannel(chan, ch, 0) < 0) {
        oa->diag.failed_loads++;
        snprintf(oa->diag.last_error, sizeof(oa->diag.last_error), "Mix_PlayChannel: %.80s", Mix_GetError());
        return;
    }
    if (channel_group == 1) {
        oa->diag.voice_plays++;
        snprintf(oa->diag.last_voice, sizeof(oa->diag.last_voice), "%s", rel_subpath);
    } else {
        oa->diag.sfx_plays++;
        snprintf(oa->diag.last_sfx, sizeof(oa->diag.last_sfx), "%s", rel_subpath);
    }
}

void dgs_ogg_audio_play_sfx(DgsOggAudio *oa, DgsSfxId sfx) {
    const char *rel = NULL;
    switch (sfx) {
        case SFX_UI_MOVE:      rel = "SE/FocusButton.ogg"; break;
        case SFX_UI_CONFIRM:   rel = "SE/ClickButton.ogg"; break;
        case SFX_UI_CANCEL:    rel = "SE/CancelSelected.ogg"; break;
        case SFX_GLASS_POUR:   rel = "SE/PutGlass.ogg"; break;
        case SFX_GLASS_CLINK:  rel = "SE/Drinking.ogg"; break;
        case SFX_CARD_USE:     rel = "SE/TakeTrickCard.ogg"; break;
        case SFX_WIN_STING:    rel = "SE/ChallengeBonus.ogg"; break;
        case SFX_LOSE_STING:   rel = "SE/PlayerVomit.ogg"; break;
        case SFX_ENDING_CHIME: rel = "SE/SealFemme.ogg"; break;
        default: break;
    }
    if (rel) dgs_ogg_audio_play_file(oa, rel, 0);
}

void dgs_ogg_audio_play_voice(DgsOggAudio *oa, DgsVoiceCue cue, int story_level, DgsRng *rng) {
    if (!oa || !oa->ok) return;
    int idx = rng ? dgs_rng_range(rng, 0, 2) : 0;
    const char *rel = NULL;
    switch (cue) {
        case VO_ROUND_START:
            rel = (story_level >= 3) ? "Voice/BATTLE_DRAW_010.ogg" : "Voice/BATTLE_DRAW_000.ogg";
            break;
        case VO_FEMME_CHEERS:
            if (idx == 0) rel = "Voice/BATTLE_CHEERS_PHASE000_000.ogg";
            else if (idx == 1) rel = "Voice/BATTLE_CHEERS_PHASE020_000.ogg";
            else rel = "Voice/BATTLE_CHEERS_PHASE040_000.ogg";
            break;
        case VO_FEMME_DRINK_HIGH:
            rel = (idx == 0) ? "Voice/BATTLE_D-HIGH_PHASE000_000.ogg" : "Voice/BATTLE_D-HIGH_PHASE040_000.ogg";
            break;
        case VO_FEMME_DRINK_LOW:
            rel = (idx == 0) ? "Voice/BATTLE_D-LOW_PHASE000_000.ogg" : "Voice/BATTLE_D-LOW_PHASE040_000.ogg";
            break;
        case VO_FEMME_PUKE:
            rel = "SE/KeyPuke.ogg";
            break;
        case VO_FEMME_WIN:
            rel = "Voice/BAR_F_NEXTBATTLE_PHASE000_000.ogg";
            break;
        case VO_BAR_GREET:
            rel = (idx == 0) ? "Voice/BAR_F_START000_PHASE000_000.ogg" : "Voice/BAR_F_START010_PHASE000_000.ogg";
            break;
        default:
            break;
    }
    if (rel) dgs_ogg_audio_play_file(oa, rel, 1);
}
