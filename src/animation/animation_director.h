#ifndef DGS_ANIMATION_DIRECTOR_H
#define DGS_ANIMATION_DIRECTOR_H

#include "../app/app.h"
#include "../video/clip_director.h"
#include <stdbool.h>

typedef enum {
    ANIM_WATCH_NONE = 0,
    ANIM_WATCH_OVERLAY,
    ANIM_WATCH_FEMME
} DgsAnimWatchTrack;

typedef enum {
    ANIM_VOICE_NONE = 0,
    ANIM_VOICE_ROUND_START,
    ANIM_VOICE_FEMME_CHEERS,
    ANIM_VOICE_FEMME_DRINK_HIGH,
    ANIM_VOICE_FEMME_DRINK_LOW,
    ANIM_VOICE_FEMME_PUKE,
    ANIM_VOICE_FEMME_WIN,
    ANIM_VOICE_BAR_GREET
} DgsAnimVoiceCue;

typedef struct {
    int video_clip;        /* DgsClipEvent or -1 if static/comic image slide */
    bool video_chromakey;
    bool wait_video_end;
    float duration_sec;
    const char *comic_tex; /* Texture stem in textures dir or NULL */
    const char *inset_tex; /* Optional item/key overlay sprite or NULL */
    const char *bgm_rel;   /* Audio rel path e.g. "BGM/bgm160.ogg" or NULL */
    const char *se_rel;    /* Audio rel path e.g. "SE/Kiss.ogg" or NULL */
    const char *caption;   /* Localized caption or "" */
} DgsCutsceneStep;

typedef struct {
    int overlay_clip;       /* DgsClipEvent or -1 if no overlay video */
    bool overlay_loop;
    bool overlay_chromakey; /* true for T_PLAYER_* / T_FAM_RULE_CUTIN over 3D bar */

    int femme_clip;         /* DgsClipEvent or -1 if Femme billboard hidden */
    bool femme_loop;

    const char *bgm_override; /* Optional BGM track (e.g. "BGM/opening_en.ogg") */
    const char *se_cue;       /* Optional one-shot SE track on step entry */
    const char *comic_tex;    /* Optional fullscreen comic texture (Cutscene) */
    const char *inset_tex;    /* Optional item/key texture overlay */
    const char *caption;      /* Optional subtitle banner text */

    DgsAnimWatchTrack watch_track;
    DgsAnimVoiceCue voice_cue;
} DgsAnimDirective;

/* Pure state -> dual-layer presentation planner (zero clip overlap, deterministic). */
void dgs_anim_plan(const DgsApp *app, DgsAnimDirective *out);

/* Returns true if step exists for given cutscene & ending; false when sequence finished. */
bool dgs_cutscene_get_step(CutsceneKind kind, EndingId ending, int step, Language lang, DgsCutsceneStep *out);

#endif
