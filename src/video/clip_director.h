#ifndef DGS_CLIP_DIRECTOR_H
#define DGS_CLIP_DIRECTOR_H

#include "../core/types.h"
#include "../core/rng.h"

/* Maps every game state, intoxication tier, trick, reaction, and ending
 * to the real extracted MP4 clips in <data_dir>/movies/. */
typedef enum {
    CLIP_NONE = 0,
    CLIP_OPENING_EN,
    CLIP_OPENING_JP,
    CLIP_TITLE_LOOP,
    CLIP_FEMME_STANDBY_A,
    CLIP_FEMME_STANDBY_B,
    CLIP_FEMME_STANDBY_C,
    CLIP_FEMME_CHEERS,
    CLIP_FEMME_SUGGEST,
    CLIP_FEMME_YES,
    CLIP_FEMME_BOW,
    CLIP_FEMME_SHUFFLE,
    CLIP_FEMME_RULE_CUTIN,
    CLIP_FEMME_DRINK,
    CLIP_FEMME_DRINK_KEY,
    CLIP_FEMME_PUKE,
    CLIP_FEMME_RESULT,
    CLIP_FEMME_WIN,
    CLIP_PLAYER_CHECK,
    CLIP_PLAYER_BLESSING,
    CLIP_PLAYER_SWAP,
    CLIP_PLAYER_COOL_OFF,
    CLIP_PLAYER_RULE_SHIFT,
    CLIP_PLAYER_BUY_SOUL,
    CLIP_PLAYER_PAINTING,
    CLIP_PLAYER_DRINK,
    CLIP_PLAYER_OVERKILL,
    CLIP_HUB_CORRIDOR,
    CLIP_LOSS_TOILET_STAIRS,
    CLIP_LOSS_DEATH,
    CLIP_ENDING_DOOR,
    CLIP_ENDING_PUNISHMENT,
    CLIP_ENDING_CRIME,
    CLIP_ENDING_SPECIAL_ART
} DgsClipEvent;

const char *dgs_clip_filename(DgsClipEvent ev, float femme_intox_ratio, DgsRng *rng);

#endif
