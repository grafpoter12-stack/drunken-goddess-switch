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
    int overlay_clip;       /* DgsClipEvent or -1 if no overlay video */
    bool overlay_loop;
    bool overlay_chromakey; /* true for T_PLAYER_* #00FF00 frames over 3D world */

    int femme_clip;         /* DgsClipEvent or -1 if Femme billboard hidden */
    bool femme_loop;

    DgsAnimWatchTrack watch_track;
    DgsAnimVoiceCue voice_cue;
} DgsAnimDirective;

/* Pure state -> dual-layer presentation planner (zero clip overlap, deterministic). */
void dgs_anim_plan(const DgsApp *app, DgsAnimDirective *out);

#endif
