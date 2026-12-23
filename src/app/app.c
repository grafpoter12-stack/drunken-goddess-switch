#include "app.h"
#include "../animation/animation_director.h"
#include "../save/save.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void start_cutscene(DgsApp *app, CutsceneKind kind) {
    if (!app || !app->wait_for_external_clips || kind == CUTSCENE_NONE) return;
    app->active_cutscene = kind;
    app->cutscene_step = 0;
    app->cutscene_timer = 0.0f;
    app->cutscene_seq_id++;
    app->current_clip_finished = false;
}

void dgs_app_reset_explore_pose(DgsApp *app) {
    if (!app) return;
    /* Standing behind the bar stool looking toward Femme & the bottle shelves */
    app->explore_pos[0] = 0.0f;
    app->explore_pos[1] = 1.72f;
    app->explore_pos[2] = -0.35f;
    app->explore_yaw = -90.0f;
    app->explore_pitch = -4.0f;
    app->explore_nearest_spot = -1;
}

void dgs_app_save_now(DgsApp *app) {
    if (!app->save_path[0]) return;
    if (!dgs_save_write_atomic(app->save_path, &app->game.save)) {
        dgs_diag_log(&app->diag, "save failed: %s", app->save_path);
    }
}

void dgs_app_transition(DgsApp *app, AppState next) {
    if (app->state == next) return;
    dgs_diag_log(&app->diag, "state: %s -> %s", dgs_state_name(app->state), dgs_state_name(next));
    app->prev_state = app->state;
    app->state = next;
    app->state_time = 0.0f;
    app->current_clip_finished = false;
    if (next != APP_STATE_PAUSE && next != APP_STATE_SETTINGS) {
        app->active_cutscene = CUTSCENE_NONE;
        app->cutscene_step = 0;
        app->cutscene_timer = 0.0f;
    }

    if (next == APP_STATE_GAMEPLAY) {
        app->turn_phase = TURN_ANIM_IDLE;
        app->turn_phase_timer = 0.0f;
        app->last_card_used = -1;
        if (app->prev_state == APP_STATE_MAIN_MENU && app->menu_cursor == 0 &&
            app->game.round_number == 1 && app->game.save.story_level == 1) {
            start_cutscene(app, CUTSCENE_PROLOGUE);
        } else if (app->prev_state != APP_STATE_PAUSE && !app->game.mode_99_showdowns) {
            start_cutscene(app, CUTSCENE_ROUND_INTRO);
        }
    } else if (next == APP_STATE_BAR_HUB) {
        dgs_app_reset_explore_pose(app);
        if (app->prev_state == APP_STATE_RESULT &&
            (app->game.last_outcome == ROUND_OUTCOME_PLAYER_LOSE ||
             app->game.last_outcome == ROUND_OUTCOME_EXACT_LIMIT_LOSS)) {
            start_cutscene(app, CUTSCENE_TOILET_STAIRS);
        } else if (app->prev_state != APP_STATE_PAUSE) {
            start_cutscene(app, CUTSCENE_BAR_CORRIDOR);
        }
    } else if (next == APP_STATE_ENDING) {
        start_cutscene(app, CUTSCENE_ENDING_STORY);
    }

    dgs_audio_set_paused(&app->audio, next == APP_STATE_PAUSE);
    if (next == APP_STATE_EXIT) {
        dgs_app_save_now(app);
        app->should_exit = true;
    } else if (next == APP_STATE_RESULT || next == APP_STATE_BAR_HUB || next == APP_STATE_ENDING) {
        dgs_app_save_now(app);
    }
}

void dgs_app_init(DgsApp *app, const char *save_path, const char *manifest_path, uint32_t seed) {
    memset(app, 0, sizeof(*app));
    app->state = APP_STATE_BOOT;
    app->prev_state = APP_STATE_BOOT;
    app->last_card_used = -1;
    app->explore_nearest_spot = -1;
    dgs_app_reset_explore_pose(app);
    if (save_path) snprintf(app->save_path, sizeof(app->save_path), "%s", save_path);

    dgs_diag_init(&app->diag);
    dgs_audio_init(&app->audio);
    dgs_resources_load_manifest(&app->resources, manifest_path);

    GameSaveData loaded;
    SaveLoadResult sr = dgs_save_load(app->save_path, &loaded);
    dgs_game_init(&app->game, &loaded, seed);
    app->prev_silver_key = app->game.save.has_silver_key;
    app->prev_golden_key = app->game.save.has_golden_key;
    dgs_audio_set_settings(&app->audio,
                           loaded.settings.bgm_volume,
                           loaded.settings.sfx_volume,
                           loaded.settings.muted);

    dgs_diag_log(&app->diag, "boot v%s save=%d res=%s",
                 DGS_APP_VERSION, (int)sr, app->resources.mode);
}

void dgs_app_notify_clip_finished(DgsApp *app) {
    if (app) app->current_clip_finished = true;
}

static void handle_menu(DgsApp *app, const DgsInput *in) {
    const int item_count = 6;
    if (dgs_input_pressed(in, ACT_UP)) {
        app->menu_cursor = (app->menu_cursor + item_count - 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_DOWN)) {
        app->menu_cursor = (app->menu_cursor + 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_TRICK_CHECK)) {
        app->game.save.settings.language =
            (app->game.save.settings.language == LANG_RU) ? LANG_EN : LANG_RU;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
        dgs_app_save_now(app);
    }
    if (dgs_input_pressed(in, ACT_TRICK_BLESS)) {
        app->game.save.settings.muted = !app->game.save.settings.muted;
        dgs_audio_set_settings(&app->audio, app->game.save.settings.bgm_volume,
                               app->game.save.settings.sfx_volume, app->game.save.settings.muted);
        dgs_app_save_now(app);
    }
    if (dgs_input_pressed(in, ACT_PAUSE)) {
        dgs_app_transition(app, APP_STATE_EXIT);
        return;
    }
    if (dgs_input_pressed(in, ACT_CONFIRM)) {
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_CONFIRM);
        switch (app->menu_cursor) {
            case 0:
                dgs_game_new_campaign(&app->game);
                dgs_app_transition(app, APP_STATE_GAMEPLAY);
                break;
            case 1:
                dgs_game_start_round(&app->game, false);
                dgs_app_transition(app, APP_STATE_GAMEPLAY);
                break;
            case 2:
                dgs_app_transition(app, APP_STATE_BAR_HUB);
                break;
            case 3:
                dgs_game_start_round(&app->game, true);
                dgs_app_transition(app, APP_STATE_GAMEPLAY);
                break;
            case 4:
                app->reset_confirm_armed = false;
                dgs_app_transition(app, APP_STATE_SETTINGS);
                break;
            case 5:
                dgs_app_transition(app, APP_STATE_EXIT);
                break;
            default:
                break;
        }
    }
}

static void handle_settings(DgsApp *app, const DgsInput *in) {
    const int item_count = 6;
    if (dgs_input_pressed(in, ACT_UP)) {
        app->settings_cursor = (app->settings_cursor + item_count - 1) % item_count;
        app->reset_confirm_armed = false;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_DOWN)) {
        app->settings_cursor = (app->settings_cursor + 1) % item_count;
        app->reset_confirm_armed = false;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    int dir = 0;
    if (dgs_input_pressed(in, ACT_LEFT)) dir = -1;
    if (dgs_input_pressed(in, ACT_RIGHT)) dir = 1;

    if (dir != 0) {
        if (app->settings_cursor == 0) {
            app->game.save.settings.language =
                (app->game.save.settings.language == LANG_RU) ? LANG_EN : LANG_RU;
        } else if (app->settings_cursor == 1) {
            int v = app->game.save.settings.bgm_volume + dir * 10;
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            app->game.save.settings.bgm_volume = v;
        } else if (app->settings_cursor == 2) {
            int v = app->game.save.settings.sfx_volume + dir * 10;
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            app->game.save.settings.sfx_volume = v;
        } else if (app->settings_cursor == 3) {
            app->game.save.settings.muted = !app->game.save.settings.muted;
        }
        dgs_audio_set_settings(&app->audio, app->game.save.settings.bgm_volume,
                               app->game.save.settings.sfx_volume, app->game.save.settings.muted);
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
        dgs_app_save_now(app);
    }

    if (dgs_input_pressed(in, ACT_CONFIRM)) {
        if (app->settings_cursor == 0 || app->settings_cursor == 3) {
            if (app->settings_cursor == 0) {
                app->game.save.settings.language =
                    (app->game.save.settings.language == LANG_RU) ? LANG_EN : LANG_RU;
            } else {
                app->game.save.settings.muted = !app->game.save.settings.muted;
            }
            dgs_audio_set_settings(&app->audio, app->game.save.settings.bgm_volume,
                                   app->game.save.settings.sfx_volume, app->game.save.settings.muted);
            dgs_app_save_now(app);
            dgs_audio_trigger_sfx(&app->audio, SFX_UI_CONFIRM);
        } else if (app->settings_cursor == 4) {
            if (!app->reset_confirm_armed) {
                app->reset_confirm_armed = true;
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
            } else {
                dgs_save_delete(app->save_path);
                dgs_game_new_campaign(&app->game);
                app->reset_confirm_armed = false;
                dgs_app_save_now(app);
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
            }
        } else if (app->settings_cursor == 5) {
            dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
            dgs_app_transition(app, app->prev_state == APP_STATE_PAUSE ? APP_STATE_PAUSE : APP_STATE_MAIN_MENU);
        }
    }

    if (dgs_input_pressed(in, ACT_CANCEL)) {
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
        dgs_app_transition(app, app->prev_state == APP_STATE_PAUSE ? APP_STATE_PAUSE : APP_STATE_MAIN_MENU);
    }
}

static void handle_gameplay(DgsApp *app, const DgsInput *in, float dt_sec) {
    if (dgs_input_pressed(in, ACT_PAUSE)) {
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_CONFIRM);
        dgs_app_transition(app, APP_STATE_PAUSE);
        return;
    }
    if (dgs_input_pressed(in, ACT_MINUS)) {
        app->show_diagnostics = !app->show_diagnostics;
    }

    /* Update audio tension from max intoxication ratio */
    float p_ratio = (float)app->game.player_intox / (float)(app->game.player_limit > 0 ? app->game.player_limit : 100);
    float f_ratio = (float)app->game.femme_intox / (float)(app->game.femme_limit > 0 ? app->game.femme_limit : 100);
    dgs_audio_set_tension(&app->audio, p_ratio > f_ratio ? p_ratio : f_ratio);

    /* Outcome animation beat so Femme's puke/win reaction plays in full */
    if (app->turn_phase == TURN_ANIM_OUTCOME) {
        app->turn_phase_timer += dt_sec;
        bool done = app->wait_for_external_clips
            ? (app->current_clip_finished || app->turn_phase_timer >= 6.5f)
            : (app->turn_phase_timer >= 1.85f);
        if (done) {
            app->turn_phase = TURN_ANIM_IDLE;
            app->turn_phase_timer = 0.0f;
            app->current_clip_finished = false;
            bool newly_unlocked_key = (!app->prev_silver_key && app->game.save.has_silver_key) ||
                                      (!app->prev_golden_key && app->game.save.has_golden_key);
            app->prev_silver_key = app->game.save.has_silver_key;
            app->prev_golden_key = app->game.save.has_golden_key;
            if (app->game.triggered_ending != ENDING_NONE) {
                dgs_audio_trigger_sfx(&app->audio, SFX_ENDING_CHIME);
                dgs_app_transition(app, APP_STATE_ENDING);
            } else {
                bool won = (app->game.last_outcome == ROUND_OUTCOME_PLAYER_WIN ||
                            app->game.last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
                dgs_audio_trigger_sfx(&app->audio, won ? SFX_WIN_STING : SFX_LOSE_STING);
                dgs_app_transition(app, APP_STATE_RESULT);
                if (newly_unlocked_key) {
                    start_cutscene(app, CUTSCENE_KEY_UNLOCK);
                }
            }
        }
        return;
    }

    /* Player action clip plays first on foreground layer; Femme waits until player clip ends */
    if (app->turn_phase == TURN_ANIM_PLAYER) {
        app->turn_phase_timer += dt_sec;
        bool done = app->wait_for_external_clips
            ? (app->current_clip_finished || app->turn_phase_timer >= 7.0f)
            : (app->turn_phase_timer >= 1.45f);
        if (done) {
            app->turn_phase_timer = 0.0f;
            app->current_clip_finished = false;
            if (app->game.last_outcome != ROUND_OUTCOME_NONE) {
                app->turn_phase = TURN_ANIM_OUTCOME;
                return;
            }
            if (!app->game.player_turn) {
                if (dgs_game_femme_take_turn(&app->game)) {
                    dgs_audio_trigger_sfx(&app->audio, SFX_GLASS_POUR);
                }
                app->turn_phase = TURN_ANIM_FEMME;
            } else {
                app->turn_phase = TURN_ANIM_IDLE;
            }
        }
        return;
    }

    /* Femme's full drink clip plays on her 3D quad after she draws & drinks */
    if (app->turn_phase == TURN_ANIM_FEMME) {
        app->turn_phase_timer += dt_sec;
        bool done = app->wait_for_external_clips
            ? (app->current_clip_finished || app->turn_phase_timer >= 4.5f)
            : (app->turn_phase_timer >= 1.65f);
        if (done) {
            app->turn_phase_timer = 0.0f;
            app->current_clip_finished = false;
            if (app->game.last_outcome != ROUND_OUTCOME_NONE) {
                app->turn_phase = TURN_ANIM_OUTCOME;
            } else {
                app->turn_phase = TURN_ANIM_IDLE;
                if (dgs_game_advance_after_turn(&app->game)) {
                    start_cutscene(app, CUTSCENE_ROUND_INTRO);
                }
            }
        }
        return;
    }

    /* Idle: wait for player or execute immediate Femme turn if player_turn=false externally */
    if (!app->game.player_turn && app->game.last_outcome == ROUND_OUTCOME_NONE) {
        if (dgs_game_femme_take_turn(&app->game)) {
            dgs_audio_trigger_sfx(&app->audio, SFX_GLASS_POUR);
        }
        app->turn_phase = TURN_ANIM_FEMME;
        app->turn_phase_timer = 0.0f;
        return;
    }

    app->femme_turn_timer = 0.0f;

    /* Hand View overlay toggle (View Hand button from CP-07) */
    if (app->game.battle_phase == BATTLE_PHASE_HAND_VIEW) {
        if (dgs_input_pressed(in, ACT_CANCEL) || dgs_input_pressed(in, ACT_CONFIRM) ||
            dgs_input_pressed(in, ACT_L1)) {
            app->game.battle_phase = app->game.prev_battle_phase;
            dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
        }
        return;
    }

    if (dgs_input_pressed(in, ACT_L1)) {
        app->game.prev_battle_phase = app->game.battle_phase;
        app->game.battle_phase = BATTLE_PHASE_HAND_VIEW;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
        return;
    }

    /* Pre-Glass Bottle Shelf Lock-In & Reroll (CP-07 / CP-08 PC flow) */
    if (app->game.battle_phase == BATTLE_PHASE_BOTTLE_DECK) {
        if (in->touch_just_pressed && in->touch_y >= 540 && in->touch_x <= 260) {
            if (dgs_game_reroll_shelf(&app->game)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
            }
            return;
        }
        if (in->touch_just_pressed && in->touch_y >= 540 && in->touch_x >= 1020) {
            if (dgs_game_lock_in_shelf(&app->game)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_GLASS_POUR);
            }
            return;
        }
        if (dgs_input_pressed(in, ACT_TRICK_BLESS)) {
            if (dgs_game_reroll_shelf(&app->game)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
            }
            return;
        }
        if (dgs_input_pressed(in, ACT_CONFIRM)) {
            if (dgs_game_lock_in_shelf(&app->game)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_GLASS_POUR);
            }
            return;
        }
    }

    if (dgs_input_pressed(in, ACT_R1)) {
        app->trick_page = (app->trick_page + 1) & 1;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }

    if (dgs_input_pressed(in, ACT_LEFT)) {
        dgs_game_select_glass_step(&app->game, -1);
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_RIGHT)) {
        dgs_game_select_glass_step(&app->game, 1);
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (in->touch_just_pressed && in->touch_y >= 420 && in->touch_y <= 540 && app->game.glass_count > 0) {
        int total_w = app->game.glass_count * 116;
        int start_x = 640 - total_w / 2;
        int idx = (in->touch_x - start_x) / 116;
        if (idx >= 0 && idx < app->game.glass_count && !app->game.glasses[idx].consumed) {
            app->game.selected_glass = idx;
            if (dgs_game_drink_selected(&app->game)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_GLASS_CLINK);
                app->last_card_used = -1;
                app->turn_phase = TURN_ANIM_PLAYER;
                app->turn_phase_timer = 0.0f;
            }
        }
    }
    {
        int offset = app->trick_page ? 5 : 0;
        const DgsAction card_acts[5] = {
            ACT_TRICK_CHECK, ACT_TRICK_BLESS, ACT_TRICK_SWAP, ACT_TRICK_COOL, ACT_TRICK_RULE
        };
        for (int s = 0; s < 5; ++s) {
            if (dgs_input_pressed(in, card_acts[s])) {
                CardId cid = (CardId)(offset + s);
                if (dgs_game_use_card(&app->game, cid)) {
                    dgs_audio_trigger_sfx(&app->audio, SFX_CARD_USE);
                    app->last_card_used = (int)cid;
                    app->turn_phase = TURN_ANIM_PLAYER;
                    app->turn_phase_timer = 0.0f;
                }
                break;
            }
        }
    }
    if (dgs_input_pressed(in, ACT_CONFIRM)) {
        if (dgs_game_drink_selected(&app->game)) {
            dgs_audio_trigger_sfx(&app->audio, SFX_GLASS_CLINK);
            app->last_card_used = -1;
            app->turn_phase = TURN_ANIM_PLAYER;
            app->turn_phase_timer = 0.0f;
        }
    }

    if (app->game.last_outcome != ROUND_OUTCOME_NONE && app->turn_phase == TURN_ANIM_IDLE) {
        app->turn_phase = TURN_ANIM_OUTCOME;
        app->turn_phase_timer = 0.0f;
    }
}

static void handle_bar_hub(DgsApp *app, const DgsInput *in, float dt_sec) {
    /* Smooth 3D SearchControls exploration camera & movement */
    if (fabsf(in->stick_rx) > 0.12f) {
        app->explore_yaw += in->stick_rx * 125.0f * dt_sec;
    }
    if (fabsf(in->stick_ry) > 0.12f) {
        app->explore_pitch -= in->stick_ry * 90.0f * dt_sec;
        if (app->explore_pitch > 55.0f) app->explore_pitch = 55.0f;
        if (app->explore_pitch < -55.0f) app->explore_pitch = -55.0f;
    }
    if (fabsf(in->stick_lx) > 0.15f || fabsf(in->stick_ly) > 0.15f) {
        float yr = app->explore_yaw * (3.14159265f / 180.0f);
        float fx = cosf(yr), fz = sinf(yr);
        float rx = -fz, rz = fx;
        float spd = 3.2f * dt_sec;
        /* In SDL/Switch standard stick axes, up is negative stick_ly */
        float fwd = -in->stick_ly;
        float str = in->stick_lx;
        app->explore_pos[0] += (fx * fwd + rx * str) * spd;
        app->explore_pos[2] += (fz * fwd + rz * str) * spd;
        /* Keep inside playable tavern/corridor/restroom bounds */
        if (app->explore_pos[0] < -15.5f) app->explore_pos[0] = -15.5f;
        if (app->explore_pos[0] > 7.5f) app->explore_pos[0] = 7.5f;
        if (app->explore_pos[2] < -7.5f) app->explore_pos[2] = -7.5f;
        if (app->explore_pos[2] > 2.5f) app->explore_pos[2] = 2.5f;
    }
    app->explore_nearest_spot = dgs_dscene_nearest_interactable(
        &app->world, app->explore_pos[0], app->explore_pos[1], app->explore_pos[2], 2.2f, NULL);

    const int item_count = 9;
    if (dgs_input_pressed(in, ACT_UP)) {
        app->hub_cursor = (app->hub_cursor + item_count - 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_DOWN)) {
        app->hub_cursor = (app->hub_cursor + 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_TRICK_SWAP) || dgs_input_pressed(in, ACT_L1)) {
        app->hub_cursor = (app->hub_cursor + item_count - 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_TRICK_COOL) || dgs_input_pressed(in, ACT_R1)) {
        app->hub_cursor = (app->hub_cursor + 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_CANCEL)) {
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
        dgs_app_transition(app, APP_STATE_MAIN_MENU);
        return;
    }
    if (dgs_input_pressed(in, ACT_PAUSE)) {
        dgs_app_transition(app, APP_STATE_PAUSE);
        return;
    }
    if (dgs_input_pressed(in, ACT_CONFIRM)) {
        int action = app->hub_cursor;
        if (app->explore_nearest_spot >= 0 && app->world.loaded) {
            int sid = app->world.interactables[app->explore_nearest_spot].spot_id;
            if (sid == 13 || sid == 15) action = 0; /* Stool / Bar door -> Duel */
            else if (sid == 16) action = 1; /* Silver soul */
            else if (sid == 17) action = 2; /* Gold soul */
            else if (sid == 18) action = 3; /* Cursed soul */
            else if (sid == 31 || sid == 32 || sid == 19) action = 4; /* Paintings */
            else if (sid == 2) action = 5; /* Femme room door */
            else if (sid == 5) action = 7; /* Rabbit / Tips bonus */
        }
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_CONFIRM);
        switch (action) {
            case 0:
                dgs_game_start_round(&app->game, false);
                dgs_app_transition(app, APP_STATE_GAMEPLAY);
                break;
            case 1: (void)dgs_game_buy_soul(&app->game, 0); dgs_app_save_now(app); break;
            case 2: (void)dgs_game_buy_soul(&app->game, 1); dgs_app_save_now(app); break;
            case 3: (void)dgs_game_buy_soul(&app->game, 2); dgs_app_save_now(app); break;
            case 4:
                (void)dgs_game_inspect_painting(&app->game, app->game.save.painting_progress % 3);
                if (app->game.triggered_ending != ENDING_NONE) {
                    dgs_audio_trigger_sfx(&app->audio, SFX_ENDING_CHIME);
                    dgs_app_transition(app, APP_STATE_ENDING);
                } else {
                    dgs_app_save_now(app);
                }
                break;
            case 5: {
                EndingId e = dgs_game_enter_femme_room(&app->game);
                if (e != ENDING_NONE) {
                    dgs_audio_trigger_sfx(&app->audio, SFX_ENDING_CHIME);
                    dgs_app_transition(app, APP_STATE_ENDING);
                }
                break;
            }
            case 6:
                (void)dgs_game_drink_with_femme(&app->game);
                dgs_app_save_now(app);
                break;
            case 7:
                (void)dgs_game_collect_rabbit(&app->game);
                dgs_app_save_now(app);
                break;
            case 8:
                dgs_app_transition(app, APP_STATE_MAIN_MENU);
                break;
            default:
                break;
        }
    }
}

static void handle_pause(DgsApp *app, const DgsInput *in) {
    const int item_count = 4;
    if (dgs_input_pressed(in, ACT_UP)) {
        app->pause_cursor = (app->pause_cursor + item_count - 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_DOWN)) {
        app->pause_cursor = (app->pause_cursor + 1) % item_count;
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_MOVE);
    }
    if (dgs_input_pressed(in, ACT_CANCEL) || dgs_input_pressed(in, ACT_PAUSE)) {
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
        dgs_app_transition(app, app->prev_state == APP_STATE_BAR_HUB ? APP_STATE_BAR_HUB : APP_STATE_GAMEPLAY);
        return;
    }
    if (dgs_input_pressed(in, ACT_CONFIRM)) {
        dgs_audio_trigger_sfx(&app->audio, SFX_UI_CONFIRM);
        switch (app->pause_cursor) {
            case 0:
                dgs_app_transition(app, app->prev_state == APP_STATE_BAR_HUB ? APP_STATE_BAR_HUB : APP_STATE_GAMEPLAY);
                break;
            case 1:
                app->reset_confirm_armed = false;
                dgs_app_transition(app, APP_STATE_SETTINGS);
                break;
            case 2:
                dgs_app_transition(app, APP_STATE_MAIN_MENU);
                break;
            case 3:
                dgs_app_transition(app, APP_STATE_EXIT);
                break;
            default:
                break;
        }
    }
}

void dgs_app_update(DgsApp *app, const DgsInput *in, float dt_sec) {
    if (dt_sec < 0.0f) dt_sec = 0.0f;
    if (dt_sec > 0.1f) dt_sec = 0.1f;
    app->state_time += dt_sec;
    dgs_diag_record_frame(&app->diag, dt_sec);

    if (app->active_cutscene != CUTSCENE_NONE) {
        DgsCutsceneStep st;
        if (!dgs_cutscene_get_step(app->active_cutscene, app->game.triggered_ending,
                                   app->cutscene_step, app->game.save.settings.language, &st)) {
            app->active_cutscene = CUTSCENE_NONE;
            app->cutscene_step = 0;
            app->cutscene_timer = 0.0f;
            app->current_clip_finished = false;
            return;
        }
        app->cutscene_timer += dt_sec;
        if (dgs_input_pressed(in, ACT_CANCEL) || dgs_input_pressed(in, ACT_PAUSE)) {
            app->active_cutscene = CUTSCENE_NONE;
            app->cutscene_step = 0;
            app->cutscene_timer = 0.0f;
            app->current_clip_finished = false;
            app->cutscene_seq_id++;
            dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
            return;
        }
        bool vid_done = st.wait_video_end &&
                        (app->current_clip_finished || app->cutscene_timer >= st.duration_sec + 1.5f);
        bool slide_done = !st.wait_video_end && (app->cutscene_timer >= st.duration_sec);
        if (dgs_input_pressed(in, ACT_CONFIRM) || vid_done || slide_done) {
            app->cutscene_step++;
            app->cutscene_timer = 0.0f;
            app->current_clip_finished = false;
            app->cutscene_seq_id++;
            if (!dgs_cutscene_get_step(app->active_cutscene, app->game.triggered_ending,
                                       app->cutscene_step, app->game.save.settings.language, &st)) {
                app->active_cutscene = CUTSCENE_NONE;
                app->cutscene_step = 0;
            }
        }
        return;
    }

    switch (app->state) {
        case APP_STATE_BOOT:
            if (app->wait_for_external_clips) {
                if (dgs_input_pressed(in, ACT_CONFIRM) || dgs_input_pressed(in, ACT_CANCEL) ||
                    dgs_input_pressed(in, ACT_PAUSE) || app->current_clip_finished ||
                    app->state_time >= 42.0f) {
                    app->current_clip_finished = false;
                    dgs_app_transition(app, APP_STATE_LOADING);
                }
            } else if (app->state_time >= 0.4f) {
                dgs_app_transition(app, APP_STATE_LOADING);
            }
            break;
        case APP_STATE_LOADING:
            if (app->state_time >= (app->wait_for_external_clips ? 0.25f : 0.4f)) {
                dgs_app_transition(app, APP_STATE_MAIN_MENU);
            }
            break;
        case APP_STATE_MAIN_MENU:
            handle_menu(app, in);
            break;
        case APP_STATE_SETTINGS:
            handle_settings(app, in);
            break;
        case APP_STATE_GAMEPLAY:
            handle_gameplay(app, in, dt_sec);
            break;
        case APP_STATE_BAR_HUB:
            handle_bar_hub(app, in, dt_sec);
            break;
        case APP_STATE_PAUSE:
            handle_pause(app, in);
            break;
        case APP_STATE_RESULT:
            if (dgs_input_pressed(in, ACT_CONFIRM)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_CONFIRM);
                dgs_game_start_round(&app->game, app->game.mode_99_showdowns);
                dgs_app_transition(app, APP_STATE_GAMEPLAY);
            } else if (dgs_input_pressed(in, ACT_CANCEL)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
                dgs_app_transition(app, APP_STATE_BAR_HUB);
            } else if (dgs_input_pressed(in, ACT_PAUSE)) {
                dgs_app_transition(app, APP_STATE_MAIN_MENU);
            }
            break;
        case APP_STATE_ENDING:
            if (dgs_input_pressed(in, ACT_TRICK_CHECK)) {
                start_cutscene(app, CUTSCENE_ENDING_STORY);
            } else if (dgs_input_pressed(in, ACT_CONFIRM)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_CONFIRM);
                dgs_game_retry_preserve_progress(&app->game);
                dgs_app_save_now(app);
                dgs_app_transition(app, APP_STATE_GAMEPLAY);
            } else if (dgs_input_pressed(in, ACT_CANCEL)) {
                dgs_audio_trigger_sfx(&app->audio, SFX_UI_CANCEL);
                dgs_app_save_now(app);
                dgs_app_transition(app, APP_STATE_MAIN_MENU);
            }
            break;
        case APP_STATE_ERROR:
            if (dgs_input_pressed(in, ACT_CONFIRM) || dgs_input_pressed(in, ACT_PAUSE)) {
                dgs_app_transition(app, APP_STATE_EXIT);
            }
            break;
        case APP_STATE_EXIT:
            app->should_exit = true;
            break;
    }
}
