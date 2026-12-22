#ifndef DGS_TYPES_H
#define DGS_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DGS_APP_NAME "Drunken Goddess Switch"
#define DGS_APP_VERSION "1.0.0-3d-ue5"
#define DGS_LOGICAL_W 1280
#define DGS_LOGICAL_H 720
#define DGS_MAX_GLASSES 6
#define DGS_MAX_ENDINGS 11
#define DGS_MAX_STORY_LEVEL 3
#define DGS_MAX_PLAYER_LEVEL 20
#define DGS_MAX_CANDLES 3
#define DGS_RULE_SHIFT_COST 15
#define DGS_SOUL_COST 25
#define DGS_OVERKILL_MARGIN 10
#define DGS_SHOWDOWN_99_TARGET 99

typedef enum {
    APP_STATE_BOOT = 0,
    APP_STATE_LOADING,
    APP_STATE_MAIN_MENU,
    APP_STATE_SETTINGS,
    APP_STATE_GAMEPLAY,
    APP_STATE_BAR_HUB,
    APP_STATE_PAUSE,
    APP_STATE_RESULT,
    APP_STATE_ENDING,
    APP_STATE_ERROR,
    APP_STATE_EXIT
} AppState;

typedef enum {
    LANG_RU = 0,
    LANG_EN = 1
} Language;

typedef enum {
    DRINK_WATER = 0,     /* 0% */
    DRINK_LIGHT = 1,     /* 12% */
    DRINK_MEDIUM = 2,    /* 25% */
    DRINK_STRONG = 3,    /* 40% */
    DRINK_ABSINTHE = 4,  /* 60% */
    DRINK_SPIRIT = 5     /* 80% */
} DrinkType;

typedef enum {
    RULE_STANDARD = 0,
    RULE_DOUBLE_DOWN,
    RULE_BLIND_POUR,
    RULE_MIRROR_TOAST,
    RULE_HIGH_STAKES,
    RULE_COUNT
} RuleId;

typedef enum {
    CARD_CHECK = 0,
    CARD_BLESSING,
    CARD_SWAP,
    CARD_COOL_OFF,
    CARD_RULE_SHIFT,
    CARD_COUNT
} CardId;

typedef enum {
    ENDING_NONE = -1,
    ENDING_PERDITION = 0,
    ENDING_LUSSURIA,
    ENDING_RIVEDER_LE_STELLE,
    ENDING_COCYTUS,
    ENDING_DARLING_DIED,
    ENDING_SELF_POLLUTION,
    ENDING_PANDORAS_BOX,
    ENDING_HELL_WITHIN,
    ENDING_GODDESS_REGAINED,
    ENDING_PARADISE_LOST,
    ENDING_TOAST_TO_HELL
} EndingId;

typedef enum {
    ROUND_OUTCOME_NONE = 0,
    ROUND_OUTCOME_PLAYER_WIN,
    ROUND_OUTCOME_PLAYER_OVERKILL,
    ROUND_OUTCOME_PLAYER_LOSE,
    ROUND_OUTCOME_EXACT_LIMIT_LOSS
} RoundOutcome;

typedef struct {
    DrinkType type;
    int abv;
    bool consumed;
    bool revealed;
} ShotGlass;

typedef struct {
    int bgm_volume;   /* 0..100 */
    int sfx_volume;   /* 0..100 */
    bool muted;
    Language language;
} UserSettings;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t crc32;
    UserSettings settings;
    int player_level;
    int player_xp;
    int coins;
    int story_level;
    int story3_wins;
    int femme_nights;
    int silver_souls;
    int golden_souls;
    int cursed_souls;
    int painting_progress; /* 0..3 correct order hits */
    uint8_t has_silver_key;
    uint8_t has_golden_key;
    uint8_t showdowns_99_unlocked;
    uint8_t showdowns_99_wins;
    uint16_t unlocked_endings_mask;
    uint32_t total_rounds_played;
    uint32_t total_wins;
    uint32_t reserved;
} GameSaveData;

typedef struct {
    uint32_t flags;
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} DgsColor;

static inline DgsColor dgs_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    DgsColor c;
    c.flags = 0;
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
    return c;
}

const char *dgs_state_name(AppState st);
const char *dgs_rule_name(RuleId r, Language lang);
const char *dgs_card_name(CardId c, Language lang);
const char *dgs_ending_title(EndingId e, Language lang);
const char *dgs_ending_kind(EndingId e, Language lang);
const char *dgs_ending_epilogue(EndingId e, Language lang);
const char *dgs_drink_name(DrinkType d, Language lang);

#endif
