#ifndef DGS_APP_H
#define DGS_APP_H

#include "../audio/audio.h"
#include "../diagnostics/diag.h"
#include "../gameplay/game_state.h"
#include "../input/input.h"
#include "../resources/resources.h"

typedef struct {
    AppState state;
    AppState prev_state;
    float state_time;
    float femme_turn_timer;
    int menu_cursor;
    int settings_cursor;
    int pause_cursor;
    int hub_cursor;
    bool reset_confirm_armed;
    bool should_exit;
    char save_path[256];
    char error_msg[128];

    GameSession game;
    DgsAudioEngine audio;
    DgsResourceManifest resources;
    DgsDiag diag;
} DgsApp;

void dgs_app_init(DgsApp *app, const char *save_path, const char *manifest_path, uint32_t seed);
void dgs_app_transition(DgsApp *app, AppState next);
void dgs_app_update(DgsApp *app, const DgsInput *in, float dt_sec);
void dgs_app_save_now(DgsApp *app);

#endif
