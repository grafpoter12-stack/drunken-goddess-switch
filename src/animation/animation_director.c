#include "animation_director.h"
#include <string.h>

static DgsClipEvent pick_standby_clip(float f_ratio) {
    if (f_ratio >= 0.70f) return CLIP_FEMME_STANDBY_C;
    if (f_ratio >= 0.35f) return CLIP_FEMME_STANDBY_B;
    return CLIP_FEMME_STANDBY_A;
}

static DgsClipEvent map_card_clip(int card_id) {
    switch (card_id) {
        case CARD_CHECK:      return CLIP_PLAYER_CHECK;
        case CARD_BLESSING:   return CLIP_PLAYER_BLESSING;
        case CARD_SWAP:       return CLIP_PLAYER_SWAP;
        case CARD_COOL_OFF:   return CLIP_PLAYER_COOL_OFF;
        case CARD_RULE_SHIFT: return CLIP_PLAYER_RULE_SHIFT;
        default:              return CLIP_PLAYER_DRINK;
    }
}

void dgs_anim_plan(const DgsApp *app, DgsAnimDirective *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->overlay_clip = -1;
    out->femme_clip = -1;
    if (!app) return;

    float f_ratio = (float)app->game.femme_intox /
                    (float)(app->game.femme_limit > 0 ? app->game.femme_limit : 100);
    DgsClipEvent standby = pick_standby_clip(f_ratio);

    switch (app->state) {
        case APP_STATE_BOOT:
            out->overlay_clip = (app->game.save.settings.language == LANG_RU ||
                                 app->game.save.settings.language == LANG_EN)
                                ? CLIP_OPENING_EN : CLIP_OPENING_JP;
            out->overlay_loop = false;
            out->overlay_chromakey = false;
            out->watch_track = ANIM_WATCH_OVERLAY;
            break;

        case APP_STATE_LOADING:
        case APP_STATE_MAIN_MENU:
            out->overlay_clip = CLIP_TITLE_LOOP;
            out->overlay_loop = true;
            out->overlay_chromakey = false;
            break;

        case APP_STATE_SETTINGS:
            if (app->prev_state == APP_STATE_MAIN_MENU) {
                out->overlay_clip = CLIP_TITLE_LOOP;
                out->overlay_loop = true;
                out->overlay_chromakey = false;
            } else {
                out->femme_clip = standby;
                out->femme_loop = true;
            }
            break;

        case APP_STATE_BAR_HUB:
            out->femme_clip = standby;
            out->femme_loop = true;
            out->voice_cue = ANIM_VOICE_BAR_GREET;
            break;

        case APP_STATE_GAMEPLAY:
            if (app->turn_phase == TURN_ANIM_PLAYER) {
                if (app->last_card_used >= 0) {
                    /* Player skill frame has #00FF00 center -> composite over live 3D bar & standing Femme */
                    out->overlay_clip = map_card_clip(app->last_card_used);
                    out->overlay_loop = false;
                    out->overlay_chromakey = true;
                    out->femme_clip = standby;
                    out->femme_loop = true;
                    out->watch_track = ANIM_WATCH_OVERLAY;
                } else {
                    out->femme_clip = CLIP_FEMME_SUGGEST;
                    out->femme_loop = false;
                    out->watch_track = ANIM_WATCH_FEMME;
                }
            } else if (app->turn_phase == TURN_ANIM_FEMME) {
                out->femme_clip = CLIP_FEMME_DRINK;
                out->femme_loop = false;
                out->voice_cue = (app->game.last_abv_drunk >= 40)
                                 ? ANIM_VOICE_FEMME_DRINK_HIGH
                                 : ANIM_VOICE_FEMME_CHEERS;
                out->watch_track = ANIM_WATCH_FEMME;
            } else if (app->turn_phase == TURN_ANIM_OUTCOME) {
                bool won = (app->game.last_outcome == ROUND_OUTCOME_PLAYER_WIN ||
                            app->game.last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
                out->femme_clip = won ? CLIP_FEMME_PUKE : CLIP_FEMME_WIN;
                out->femme_loop = false;
                out->voice_cue = won ? ANIM_VOICE_FEMME_PUKE : ANIM_VOICE_FEMME_WIN;
                out->watch_track = ANIM_WATCH_FEMME;
            } else {
                out->femme_clip = standby;
                out->femme_loop = true;
                if (app->state_time < 0.05f && app->game.round_number == 1) {
                    out->voice_cue = ANIM_VOICE_ROUND_START;
                }
            }
            break;

        case APP_STATE_PAUSE:
            out->femme_clip = standby;
            out->femme_loop = true;
            break;

        case APP_STATE_RESULT:
            out->femme_clip = CLIP_FEMME_RESULT;
            out->femme_loop = true;
            break;

        case APP_STATE_ENDING:
            if (app->game.triggered_ending == ENDING_PERDITION ||
                app->game.triggered_ending == ENDING_LUSSURIA) {
                out->overlay_clip = CLIP_ENDING_PUNISHMENT;
            } else if (app->game.triggered_ending == ENDING_SELF_POLLUTION ||
                       app->game.triggered_ending == ENDING_PANDORAS_BOX) {
                out->overlay_clip = CLIP_ENDING_CRIME;
            } else {
                out->overlay_clip = CLIP_ENDING_DOOR;
            }
            out->overlay_loop = false;
            out->overlay_chromakey = false;
            break;

        default:
            break;
    }
}
