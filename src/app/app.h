#ifndef DGS_APP_H
#define DGS_APP_H

#include "../audio/audio.h"
#include "../diagnostics/diag.h"
#include "../gameplay/game_state.h"
#include "../input/input.h"
#include "../resources/resources.h"
#include "../world/world_3d.h"

typedef enum {
    TURN_ANIM_IDLE = 0,
    TURN_ANIM_PLAYER,
    TURN_ANIM_FEMME,
    TURN_ANIM_OUTCOME
} TurnAnimPhase;

typedef enum {
    CUTSCENE_NONE = 0,
    CUTSCENE_PROLOGUE,       /* New Game arrival at Pandemonium (EVENT_000) */
    CUTSCENE_ROUND_INTRO,    /* Round 1 rule cut-in (T_FAM_RULE_CUTIN) */
    CUTSCENE_BAR_CORRIDOR,   /* Entering Bar Hub corridor (T_PRERENDER_CORRIDO) */
    CUTSCENE_TOILET_STAIRS,  /* Defeat downstairs (T_PRERENDER_TOILET_STAIRS + EVENT_020) */
    CUTSCENE_KEY_UNLOCK,     /* Story key swallowed (T_FAM_DRINK_A_KEY) */
    CUTSCENE_ENDING_STORY    /* Full ending slideshow + video for EndingId 0..10 */
} CutsceneKind;

typedef struct {
    AppState state;
    AppState prev_state;
    float state_time;
    float femme_turn_timer;
    TurnAnimPhase turn_phase;
    float turn_phase_timer;
    int last_card_used;
    bool wait_for_external_clips;
    bool current_clip_finished;
    bool show_diagnostics;

    /* Story & Ending Cutscene Sequencer */
    CutsceneKind active_cutscene;
    int cutscene_step;
    float cutscene_timer;
    uint32_t cutscene_seq_id;
    uint8_t prev_silver_key;
    uint8_t prev_golden_key;
    int menu_cursor;
    int settings_cursor;
    int pause_cursor;
    int hub_cursor;
    int trick_page; /* 0 = cards 0..4, 1 = cards 5..9 */
    bool reset_confirm_armed;
    bool should_exit;
    char save_path[256];
    char error_msg[128];

    /* 3D Camera & SearchControls exploration state */
    float explore_pos[3];
    float explore_yaw;
    float explore_pitch;
    int explore_nearest_spot;

    GameSession game;
    DgsAudioEngine audio;
    DgsResourceManifest resources;
    DgsSceneWorld world;
    DgsDiag diag;
} DgsApp;

void dgs_app_init(DgsApp *app, const char *save_path, const char *manifest_path, uint32_t seed);
void dgs_app_transition(DgsApp *app, AppState next);
void dgs_app_notify_clip_finished(DgsApp *app);
void dgs_app_update(DgsApp *app, const DgsInput *in, float dt_sec);
void dgs_app_save_now(DgsApp *app);
void dgs_app_reset_explore_pose(DgsApp *app);

#endif
