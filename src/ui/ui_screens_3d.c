#include "ui_screens_3d.h"
#include "../animation/animation_director.h"
#include <math.h>
#include <stdio.h>

#ifndef DGS_GIT_SHA
#define DGS_GIT_SHA "dev"
#endif

static const DgsColor COL_BG_CLEAR = { 0, 8, 5, 14, 255 };
static const DgsColor COL_WHITE    = { 0, 255, 255, 255, 255 };
static const DgsColor COL_DIM_TEXT = { 0, 145, 138, 158, 220 };
static const DgsColor COL_GOLD     = { 0, 242, 198, 96, 255 };
static const DgsColor COL_CREAM    = { 0, 245, 238, 224, 255 };
static const DgsColor COL_CRIMSON  = { 0, 232, 54, 92, 255 };
static const DgsColor COL_CYAN     = { 0, 96, 216, 240, 255 };
static const DgsColor COL_GREEN    = { 0, 108, 214, 138, 255 };

static const char *tr(const DgsLocBank *loc, const DgsApp *app, const char *key, const char *ru, const char *en) {
    Language lang = app->game.save.settings.language;
    const char *fb = (lang == LANG_RU) ? ru : en;
    if (loc && key) {
        const char *got = dgs_loc_get(loc, lang, key, fb);
        if (got && got[0]) return got;
    }
    return fb;
}

static void draw_ue5_gauge(DgsRenderer3D *r, int x, int y, int w, int h, int val, int max_val, bool crimson_style) {
    dgs_r3d_draw_sprite(r, "EXPbar_Negative", x, y, w, h, COL_WHITE);
    int clamped = val < 0 ? 0 : (val > max_val ? max_val : val);
    int fw = (max_val > 0) ? (w * clamped) / max_val : 0;
    if (fw > 2) {
        DgsColor tint = crimson_style ? dgs_rgba(255, 120, 150, 255) : COL_WHITE;
        dgs_r3d_draw_sprite(r, "EXPbar_Positive", x, y, fw, h, tint);
    }
}

static void draw_ue5_button(DgsRenderer3D *r, int x, int y, int w, int h, bool selected, const char *tex_norm, const char *tex_hov, const char *label, int text_scale) {
    dgs_r3d_draw_sprite(r, selected ? tex_hov : tex_norm, x, y, w, h, COL_WHITE);
    int ty = y + (h / 2) - (text_scale >= 2 ? 13 : 9);
    dgs_r3d_text_center(r, x + w / 2, ty, text_scale, selected ? COL_WHITE : COL_CREAM, label);
}

static void render_3d_bar_camera(const DgsApp *app, DgsRenderer3D *r, DgsVideoPlayer *vp_femme, bool is_search) {
    float p_ratio = (float)app->game.player_intox / (float)(app->game.player_limit > 0 ? app->game.player_limit : 100);
    if (p_ratio > 1.0f) p_ratio = 1.0f;
    float t = app->state_time;

    if (is_search) {
        dgs_r3d_set_camera(r,
                           app->explore_pos[0], app->explore_pos[1], app->explore_pos[2],
                           app->explore_yaw, app->explore_pitch, 72.0f, p_ratio * 0.6f);
        dgs_r3d_draw_world(r, 2, t);
        dgs_r3d_draw_interact_beacons(r, &app->world, app->explore_nearest_spot, t);
        if (vp_femme && dgs_video_has_frame(vp_femme)) {
            /* Exact SearchMode / MainGame BP_BT0000_C_1 placement behind bar counter */
            dgs_r3d_draw_femme_billboard(r, vp_femme, 0.0f, 0.91f, -2.00f, 2.816f, 1.584f, t);
        }
        return;
    }

    /* Authentic UE5 BP_Drinker_Player_C Duel Camera (0, 1.70, -0.20), FOV ~62..68 */
    float cx = 0.0f;
    float cy = 1.70f;
    float cz = -0.20f;
    float yaw = -90.0f + sinf(t * 0.60f) * (1.0f + p_ratio * 2.5f);
    float pitch = -9.5f + cosf(t * 0.45f) * (0.5f + p_ratio * 1.5f);
    float fov = 62.0f;

    if (app->turn_phase == TURN_ANIM_PLAYER) {
        cy = 1.60f;
        cz = -0.52f;
        pitch = (app->last_card_used >= 0) ? -7.5f : -16.5f;
        fov = 58.0f;
    } else if (app->turn_phase == TURN_ANIM_FEMME || app->turn_phase == TURN_ANIM_OUTCOME) {
        cy = 1.68f;
        cz = -0.70f;
        pitch = -4.0f;
        fov = 52.0f;
    }

    dgs_r3d_set_camera(r, cx, cy, cz, yaw, pitch, fov, p_ratio);
    dgs_r3d_draw_world(r, 1, t);

    if (app->state == APP_STATE_GAMEPLAY) {
        float lift = (app->turn_phase == TURN_ANIM_PLAYER && app->last_card_used < 0) ? 1.0f : 0.0f;
        dgs_r3d_draw_counter_glasses(r, app->game.glasses, app->game.glass_count,
                                     app->game.selected_glass,
                                     app->turn_phase == TURN_ANIM_IDLE && app->game.player_turn,
                                     lift, t);
    }

    /* Persistent Femme Soule 3D plane (16:9 2.816x1.584m at BP_BT0000_C_1 Z=-2.00m) */
    if (vp_femme && dgs_video_has_frame(vp_femme)) {
        dgs_r3d_draw_femme_billboard(r, vp_femme, 0.0f, 0.91f, -2.00f, 2.816f, 1.584f, t);
    }
}

static void render_gameplay_hud(const DgsApp *app, DgsRenderer3D *r, const DgsLocBank *loc) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    float p_ratio = (float)g->player_intox / (float)(g->player_limit > 0 ? g->player_limit : 100);
    dgs_r3d_vignette_intox(r, p_ratio > 1.0f ? 1.0f : p_ratio, app->state_time);

    /* WB_MainGame: Top-left GameMenuOpenButton (POSEMENU) + CurrentFamRule badge */
    dgs_r3d_draw_sprite(r, "POSEMENU", 26, 16, 62, 38, COL_WHITE);
    dgs_r3d_text(r, 94, 24, 1, COL_CREAM, "[+]");

    /* Rule Plaque (left top under Pause icon) */
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_09_BOARDlayout_02_rule01", 26, 64, 132, 130, COL_WHITE);
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-02_Fam_Obi", 20, 198, 224, 30, COL_WHITE);
    dgs_r3d_text(r, 34, 203, 1, COL_WHITE, dgs_rule_name(g->active_rule, lang));

    /* WB_MainGame: Left-middle WB_Coin ribbon */
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_08_Money_Money_obi", -12, 238, 244, 62, COL_WHITE);
    char coins_txt[32];
    snprintf(coins_txt, sizeof(coins_txt), "%d", g->save.coins);
    dgs_r3d_text(r, 42, 256, 2, COL_GOLD, coins_txt);

    /* Top-center / Top-right: Player & Femme Alcohol Gauges + Round Obi */
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox", 256, 10, 340, 68, dgs_rgba(255, 255, 255, 228));
    char plbl[64];
    snprintf(plbl, sizeof(plbl), "%s: %d/%d%%  (%d/%d)",
             (lang == LANG_RU) ? "Игрок" : "Player",
             g->player_intox, g->player_limit, g->candles, g->max_candles);
    dgs_r3d_text(r, 276, 20, 1, COL_CREAM, plbl);
    draw_ue5_gauge(r, 276, 46, 300, 18, g->player_intox, g->player_limit, false);

    dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox", 684, 10, 340, 68, dgs_rgba(255, 255, 255, 228));
    char flbl[64];
    snprintf(flbl, sizeof(flbl), "Femme: %d/%d%%",
             g->femme_intox, g->femme_limit);
    dgs_r3d_text(r, 704, 20, 1, COL_CRIMSON, flbl);
    draw_ue5_gauge(r, 704, 46, 300, 18, g->femme_intox, g->femme_limit, true);

    /* Top-right RoundTurnCount ribbon */
    dgs_r3d_draw_sprite(r, "T_MainGame_BeforeStart_V2_Obi", 1044, 16, 220, 36, COL_WHITE);
    char rbuf[48];
    snprintf(rbuf, sizeof(rbuf), "%s %d  Lv.%d",
             (lang == LANG_RU) ? "Раунд" : "Round", g->round_number, g->save.story_level);
    dgs_r3d_text_center(r, 1154, 24, 1, COL_WHITE, rbuf);

    /* Glass selection strip (SelectGlassGuide) using original torn button ribbons */
    int n = g->glass_count;
    int gw = 114;
    int gx0 = 640 - (n * gw) / 2;
    for (int i = 0; i < n; i++) {
        int bx = gx0 + i * gw + 4;
        int by = 450;
        bool sel = (i == g->selected_glass && g->player_turn && app->turn_phase == TURN_ANIM_IDLE);
        if (g->glasses[i].consumed) {
            dgs_r3d_draw_sprite(r, "Base_Button_Normal_", bx, by, gw - 8, 36, dgs_rgba(110, 110, 120, 110));
            dgs_r3d_text_center(r, bx + (gw - 8) / 2, by + 9, 1, COL_DIM_TEXT, "---");
        } else if (g->glasses[i].revealed) {
            char lbuf[32];
            snprintf(lbuf, sizeof(lbuf), "%s %d%%", dgs_drink_name(g->glasses[i].type, lang), g->glasses[i].abv);
            DgsColor lc = (g->glasses[i].abv == 0) ? COL_CYAN : (g->glasses[i].abv >= 60 ? COL_CRIMSON : COL_GOLD);
            dgs_r3d_draw_sprite(r, sel ? "title03_Button_Hovered_" : "title03_Button_Normal_", bx, by, gw - 8, 36, COL_WHITE);
            dgs_r3d_text_center(r, bx + (gw - 8) / 2, by + 9, 1, lc, lbuf);
        } else {
            char lbuf[16];
            snprintf(lbuf, sizeof(lbuf), "#%d ?", i + 1);
            dgs_r3d_draw_sprite(r, sel ? "title03_Button_Hovered_" : "title03_Button_Normal_", bx, by, gw - 8, 36, COL_WHITE);
            dgs_r3d_text_center(r, bx + (gw - 8) / 2, by + 9, 1, sel ? COL_WHITE : COL_CREAM, lbuf);
        }
    }

    /* Authentic Dialogue Box ribbon (WB_MainGame_DialogueText) */
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox", 250, 498, 780, 74, dgs_rgba(255, 255, 255, 235));
    const char *speaker = (app->turn_phase == TURN_ANIM_PLAYER)
        ? ((lang == LANG_RU) ? "ИГРОК" : "PLAYER")
        : "FEMME SOULE";
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-02_Fam_Obi", 268, 488, 190, 26, COL_WHITE);
    dgs_r3d_text_center(r, 363, 492, 1, COL_WHITE, speaker);

    const char *phase_msg = g->status_msg;
    if (app->turn_phase == TURN_ANIM_PLAYER && app->last_card_used >= 0) {
        phase_msg = dgs_card_name((CardId)app->last_card_used, lang);
    } else if (app->turn_phase == TURN_ANIM_FEMME) {
        phase_msg = (lang == LANG_RU) ? "Фамме поднимает бокал..." : "Femme raises her glass...";
    } else if (app->turn_phase == TURN_ANIM_OUTCOME) {
        bool won = (g->last_outcome == ROUND_OUTCOME_PLAYER_WIN || g->last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
        phase_msg = won ? ((lang == LANG_RU) ? "Фамме на пределе!" : "Femme is at her limit!")
                        : ((lang == LANG_RU) ? "Сознание гаснет..." : "Consciousness fades...");
    }
    dgs_r3d_text_center(r, 640, 526, 1, COL_CREAM, phase_msg);

    /* Bottom Trick Card Strip — portrait 452x800 UE5 card aspect ratio (64x112) */
    static const char *card_icons[CARD_COUNT] = {
        "T_CARD_I_00_Check_010_LEVEL1",
        "T_CARD_I_01_Demonblessing_090_LEVEL1",
        "T_CARD_I_01_Resetshot_100_LEVEL1",
        "T_CARD_I_01_Cooldown_030_LEVEL1",
        "T_CARD_I_01_Madnessbell_060_LEVEL1"
    };
    static const char *card_btns[CARD_COUNT] = { "X", "Y", "L", "R", "ZR" };
    int cw = 180;
    int cx0 = 640 - (CARD_COUNT * cw) / 2;
    for (int i = 0; i < CARD_COUNT; i++) {
        int px = cx0 + i * cw + 6;
        int py = 584;
        int avail = g->card_charges[i];
        DgsColor c_tint = avail > 0 ? COL_WHITE : dgs_rgba(120, 115, 130, 150);
        dgs_r3d_draw_sprite(r, card_icons[i], px + 4, py + 4, 62, 110, c_tint);
        dgs_r3d_draw_sprite(r, avail > 0 ? "title03_Button_Normal_" : "Base_Button_Normal_",
                            px + 70, py + 14, 102, 42, c_tint);
        char ctop[24];
        snprintf(ctop, sizeof(ctop), "[%s] x%d", card_btns[i], avail);
        dgs_r3d_text_center(r, px + 121, py + 25, 1, avail > 0 ? COL_GOLD : COL_DIM_TEXT, ctop);
        dgs_r3d_text(r, px + 72, py + 66, 1, avail > 0 ? COL_CREAM : COL_DIM_TEXT, dgs_card_name((CardId)i, lang));
    }
    (void)loc;
}

static void render_bar_hub_hud(const DgsApp *app, DgsRenderer3D *r, const DgsLocBank *loc) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;

    dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox", 20, 12, 1240, 56, dgs_rgba(255, 255, 255, 230));
    char hdr[256];
    snprintf(hdr, sizeof(hdr), "%s   |   Lv.%d   |   %s: %d   |   %s: %d/3   |   %s%s",
             (lang == LANG_RU) ? "ТАВЕРНА ПАНДЕМОНИУМ (L-стик ход, R-стик обзор)"
                               : "TAVERN PANDEMONIUM (L-Stick Move, R-Stick Look)",
             g->save.player_level,
             (lang == LANG_RU) ? "Монеты" : "Coins", g->save.coins,
             (lang == LANG_RU) ? "Картины" : "Paintings", g->save.painting_progress,
             g->save.has_silver_key ? "S" : "-",
             g->save.has_golden_key ? "G" : "-");
    dgs_r3d_text(r, 42, 29, 2, COL_GOLD, hdr);

    const char *items_ru[7] = {
        "Сесть за бар (Раунд)",
        "Серебряная душа (15)",
        "Золотая душа (35)",
        "Проклятая душа (25)",
        "Осмотреть картину",
        "Комната Фамме",
        "В главное меню"
    };
    const char *items_en[7] = {
        "Sit at Bar (Round)",
        "Silver Soul (15)",
        "Golden Soul (35)",
        "Cursed Soul (25)",
        "Inspect Painting",
        "Femme's Room",
        "Main Menu"
    };

    dgs_r3d_draw_sprite(r, "Bacchus_GUI_02_DaialogueSUB_DialogueBox_sub", 18, 82, 344, 340, dgs_rgba(255, 255, 255, 225));
    for (int i = 0; i < 7; i++) {
        int iy = 96 + i * 44;
        bool sel = (i == app->hub_cursor);
        draw_ue5_button(r, 34, iy, 312, 40, sel, "zabuton_Normal", "zabuton_Hover",
                        (lang == LANG_RU) ? items_ru[i] : items_en[i], 1);
    }

    if (app->explore_nearest_spot >= 0 && app->world.loaded) {
        char prompt[96];
        snprintf(prompt, sizeof(prompt), "[A] %s", app->world.interactables[app->explore_nearest_spot].label);
        draw_ue5_button(r, 380, 594, 520, 56, true, "Base_Button_Normal_", "Base_Button_Hovered_", prompt, 2);
    } else if (g->status_msg[0]) {
        dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox", 260, 636, 760, 56, dgs_rgba(255, 255, 255, 220));
        dgs_r3d_text_center(r, 640, 654, 1, COL_CREAM, g->status_msg);
    }
    (void)loc;
}

static void render_main_menu_hud(const DgsApp *app, DgsRenderer3D *r, const DgsLocBank *loc) {
    Language lang = app->game.save.settings.language;

    /* Subtle dark atmospheric gradient veil so video door "Pandemonium" glows behind logo */
    dgs_r3d_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(8, 4, 12, 55));

    /* WB_Title: Centered official logo (1876x1056 -> 520x292 at y=28) */
    dgs_r3d_draw_sprite(r, "BACCHUS_logo_mihon_EN", 380, 26, 520, 292, COL_WHITE);

    const char *m_ru[6] = {
        "Новая игра", "Продолжить", "Обзор бара 3D",
        app->game.save.showdowns_99_unlocked ? "99 Поединков" : "99 (Закрыт)",
        "Настройки", "Выход"
    };
    const char *m_en[6] = {
        "New Game", "Continue", "Explore Bar 3D",
        app->game.save.showdowns_99_unlocked ? "99 Showdowns" : "99 (Locked)",
        "Settings", "Exit"
    };

    /* WB_Title VerticalBox_0 layout: centered button column y=332..650 */
    for (int i = 0; i < 6; i++) {
        int y = 332 + i * 52;
        bool sel = (i == app->menu_cursor);
        const char *label = (lang == LANG_RU) ? m_ru[i] : m_en[i];
        if (i == 0 && lang == LANG_EN) {
            /* Official New Game sprite already contains stylized NEW GAME text! */
            dgs_r3d_draw_sprite(r, sel ? "Bacchus_GUI_16_Title_NEWGAME_Button_Hovered"
                                       : "Bacchus_GUI_16_Title_NEWGAME_Button_Normal",
                                465, y, 350, 50, COL_WHITE);
        } else {
            draw_ue5_button(r, 465, y, 350, 50, sel, "title03_Button_Normal_", "title03_Button_Hovered_", label, 2);
        }
    }

    /* Discrete WB_Title footer: ©Alliance Arts + language/mute toggles */
    dgs_r3d_text(r, 34, 682, 1, COL_DIM_TEXT,
                 tr(loc, app, "SYS_COPYRIGHT", "©Alliance Arts Inc. / Порт Switch", "©Alliance Arts Inc. / Switch Port"));
    char rfoot[96];
    snprintf(rfoot, sizeof(rfoot), "[Y] %s   [X] %s   [-] Diag",
             (lang == LANG_RU) ? "Язык: RU" : "Lang: EN",
             app->game.save.settings.muted ? "Muted" : "Audio");
    dgs_r3d_text(r, 980, 682, 1, COL_DIM_TEXT, rfoot);
}

static void render_settings_hud(const DgsApp *app, DgsRenderer3D *r) {
    Language lang = app->game.save.settings.language;
    dgs_r3d_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(8, 5, 14, 150));
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_02_DaialogueSUB_DialogueBox_sub", 240, 86, 800, 540, COL_WHITE);
    dgs_r3d_text_center(r, 640, 120, 3, COL_GOLD, (lang == LANG_RU) ? "НАСТРОЙКИ" : "SETTINGS");

    char rows[6][96];
    snprintf(rows[0], sizeof(rows[0]), "%s: %s", (lang == LANG_RU) ? "Язык" : "Language",
             (lang == LANG_RU) ? "Русский" : "English");
    snprintf(rows[1], sizeof(rows[1]), "%s: %d%%", (lang == LANG_RU) ? "Громкость музыки" : "BGM Volume",
             app->game.save.settings.bgm_volume);
    snprintf(rows[2], sizeof(rows[2]), "%s: %d%%", (lang == LANG_RU) ? "Громкость эффектов" : "SFX Volume",
             app->game.save.settings.sfx_volume);
    snprintf(rows[3], sizeof(rows[3]), "%s: %s", (lang == LANG_RU) ? "Без звука" : "Muted",
             app->game.save.settings.muted ? "ON" : "OFF");
    snprintf(rows[4], sizeof(rows[4]), "%s",
             app->reset_confirm_armed ? ((lang == LANG_RU) ? "НАЖМИТЕ A ЕЩЁ РАЗ ДЛЯ СБРОСА!" : "PRESS A AGAIN TO RESET!")
                                      : ((lang == LANG_RU) ? "Сброс сохранения" : "Reset Save Data"));
    snprintf(rows[5], sizeof(rows[5]), "%s", (lang == LANG_RU) ? "Назад" : "Back");

    for (int i = 0; i < 6; i++) {
        int y = 192 + i * 62;
        bool sel = (i == app->settings_cursor);
        draw_ue5_button(r, 310, y, 660, 52, sel, "zabuton_Normal", "zabuton_Hover", rows[i], 2);
        if (i == 3) {
            dgs_r3d_draw_sprite(r, "checkbox_box", 910, y + 10, 32, 32,
                                app->game.save.settings.muted ? COL_CRIMSON : COL_CREAM);
        }
    }
}

static void render_pause_hud(const DgsApp *app, DgsRenderer3D *r) {
    Language lang = app->game.save.settings.language;
    const GameSaveData *s = &app->game.save;
    dgs_r3d_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(6, 4, 10, 165));

    /* WB_GameMenu: Left character/souls status panel + Right MenuButtons column */
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_02_DaialogueSUB_DialogueBox_sub", 48, 90, 540, 520, COL_WHITE);
    char lv[64];
    snprintf(lv, sizeof(lv), "Lv.%d  |  %s: %d  |  XP: %d",
             s->player_level, (lang == LANG_RU) ? "Монеты" : "Coins", s->coins, s->player_xp);
    dgs_r3d_text(r, 92, 134, 2, COL_GOLD, lv);
    char stats[128];
    snprintf(stats, sizeof(stats), "%s: %d/3   |   %s: %d/11\nKeys: Silver=%s  Gold=%s",
             (lang == LANG_RU) ? "Картины" : "Paintings", s->painting_progress,
             (lang == LANG_RU) ? "Концовки" : "Endings", dgs_game_unlocked_ending_count(&app->game),
             s->has_silver_key ? "YES" : "NO", s->has_golden_key ? "YES" : "NO");
    dgs_r3d_text(r, 92, 200, 1, COL_CREAM, stats);

    dgs_r3d_draw_sprite(r, "Bacchus_GUI_02_DaialogueSUB_DialogueBox_sub", 620, 120, 610, 440, COL_WHITE);
    dgs_r3d_text_center(r, 925, 148, 3, COL_GOLD, (lang == LANG_RU) ? "ПАУЗА" : "PAUSE");
    const char *p_ru[4] = {"Продолжить", "Настройки", "Главное меню", "Выход"};
    const char *p_en[4] = {"Resume", "Settings", "Main Menu", "Exit"};
    for (int i = 0; i < 4; i++) {
        int y = 232 + i * 74;
        draw_ue5_button(r, 675, y, 500, 58, i == app->pause_cursor,
                        "Base_Button_Normal_", "Base_Button_Hovered_",
                        (lang == LANG_RU) ? p_ru[i] : p_en[i], 2);
    }
}

static void render_result_or_ending_hud(const DgsApp *app, DgsRenderer3D *r, bool is_ending) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;

    if (is_ending) {
        char thumb[32];
        int eid = (int)g->triggered_ending * 10;
        snprintf(thumb, sizeof(thumb), "T_ENDING_%03d", eid);
        dgs_r3d_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(6, 4, 10, 235));
        /* WB_Ending: centered full-aspect ScaleBox PictureImage + Title Band + Voice/Epilogue Band */
        dgs_r3d_draw_sprite_fit(r, thumb, 260, 70, 760, 380, COL_WHITE);
        dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox", 130, 464, 1020, 198, dgs_rgba(255, 255, 255, 240));
        dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-02_Fam_Obi", 164, 448, 420, 34, COL_WHITE);
        dgs_r3d_text_center(r, 374, 454, 1, COL_WHITE, dgs_ending_title(g->triggered_ending, lang));
        dgs_r3d_text_center(r, 640, 508, 2, COL_GOLD, dgs_ending_epilogue(g->triggered_ending, lang));
        dgs_r3d_text_center(r, 640, 614, 1, COL_CREAM,
                            (lang == LANG_RU) ? "[A] Главное меню   |   [X] Повтор кат-сцены"
                                              : "[A] Main Menu   |   [X] Replay Cutscene");
        return;
    }

    bool won = (g->last_outcome == ROUND_OUTCOME_PLAYER_WIN || g->last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
    dgs_r3d_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(8, 5, 14, 130));
    dgs_r3d_draw_sprite(r, "Bacchus_GUI_02_DaialogueSUB_DialogueBox_sub", 220, 120, 840, 460, COL_WHITE);
    dgs_r3d_draw_sprite(r, "obi_0316", 300, 152, 680, 52, COL_WHITE);
    dgs_r3d_text_center(r, 640, 164, 3, won ? COL_GREEN : COL_CRIMSON,
                        won ? ((lang == LANG_RU) ? "ПОБЕДА!" : "VICTORY!")
                            : ((lang == LANG_RU) ? "ПОРАЖЕНИЕ" : "DEFEAT"));

    char st[128];
    snprintf(st, sizeof(st), "%s +%d %s   |   Lv.%d (%d XP)",
             (lang == LANG_RU) ? "Награда:" : "Reward:", g->last_reward_coins,
             (lang == LANG_RU) ? "мон." : "coins", g->save.player_level, g->save.player_xp);
    dgs_r3d_text_center(r, 640, 270, 2, COL_CREAM, st);
    draw_ue5_gauge(r, 340, 340, 600, 28, g->save.player_xp % 100, 100, !won);
    draw_ue5_button(r, 300, 456, 320, 56, true, "Base_Button_Normal_", "Base_Button_Hovered_",
                    (lang == LANG_RU) ? "[A] Следующий раунд" : "[A] Next Round", 1);
    draw_ue5_button(r, 660, 456, 320, 56, false, "Base_Button_Normal_", "Base_Button_Hovered_",
                    (lang == LANG_RU) ? "[B] Обзор бара 3D" : "[B] Explore Bar 3D", 1);
}

static void render_diagnostics_overlay(const DgsApp *app, DgsRenderer3D *r,
                                       DgsVideoPlayer *vp_femme, DgsVideoPlayer *vp_overlay,
                                       const DgsOggAudioDiag *audio_diag) {
    DgsRendererDiag rd;
    dgs_r3d_get_diag(r, &rd);

    /* Always show compact critical error strip if world or audio failed */
    if (!app->world.loaded || (audio_diag && (!audio_diag->ok || audio_diag->missing_mandatory > 0))) {
        dgs_r3d_rect_fill(r, 20, 684, 1240, 28, dgs_rgba(140, 16, 28, 220));
        char err[256];
        snprintf(err, sizeof(err), "WARN: world=%d (%.32s) | audio_ok=%d missing=%d err=%.64s",
                 app->world.loaded ? 1 : 0, app->resources.mode,
                 audio_diag ? (audio_diag->ok ? 1 : 0) : 0,
                 audio_diag ? audio_diag->missing_mandatory : 0,
                 audio_diag ? audio_diag->last_error : "n/a");
        dgs_r3d_text(r, 30, 688, 1, COL_WHITE, err);
    }

    if (!app->show_diagnostics) return;

    dgs_r3d_rect_fill(r, 16, 16, 760, 230, dgs_rgba(10, 8, 18, 228));
    dgs_r3d_rect_outline(r, 16, 16, 760, 230, 2, COL_GOLD);
    char l1[256], l2[256], l3[256], l4[256], l5[256];
    snprintf(l1, sizeof(l1), "BUILD: v%s (%.16s) | FPS: %.1f | State: %.24s | Phase: %d",
             DGS_APP_VERSION, DGS_GIT_SHA, app->diag.fps_avg, dgs_state_name(app->state), (int)app->turn_phase);
    snprintf(l2, sizeof(l2), "GPU GLES3: meshes=%d tex=%d tris=%u fail=(%d/%d) warm=%d",
             rd.num_gpu_meshes, rd.num_gpu_tex, rd.scene_tris, rd.failed_meshes, rd.failed_tex, rd.warmed_up ? 1 : 0);
    snprintf(l3, sizeof(l3), "AUDIO OGG: ok=%d bgm=%u sfx=%u vo=%u fail=%u | %.48s",
             audio_diag ? (audio_diag->ok ? 1 : 0) : 0,
             audio_diag ? audio_diag->bgm_plays : 0u,
             audio_diag ? audio_diag->sfx_plays : 0u,
             audio_diag ? audio_diag->voice_plays : 0u,
             audio_diag ? audio_diag->failed_loads : 0u,
             audio_diag && audio_diag->current_bgm[0] ? audio_diag->current_bgm : "-");
    snprintf(l4, sizeof(l4), "VIDEO Femme: %.1fs/%.1fs dec=%u | %.64s",
             dgs_video_position_sec(vp_femme), dgs_video_duration_sec(vp_femme),
             dgs_video_frames_decoded(vp_femme), dgs_video_current_path(vp_femme));
    snprintf(l5, sizeof(l5), "VIDEO Overlay: %.1fs/%.1fs dec=%u | err=%.64s",
             dgs_video_position_sec(vp_overlay), dgs_video_duration_sec(vp_overlay),
             dgs_video_frames_decoded(vp_overlay),
             audio_diag && audio_diag->last_error[0] ? audio_diag->last_error : "none");
    dgs_r3d_text(r, 28, 28, 1, COL_GOLD, l1);
    dgs_r3d_text(r, 28, 66, 1, COL_CREAM, l2);
    dgs_r3d_text(r, 28, 104, 1, COL_CREAM, l3);
    dgs_r3d_text(r, 28, 142, 1, COL_CYAN, l4);
    dgs_r3d_text(r, 28, 180, 1, COL_CYAN, l5);
}

void dgs_ui3d_render(const DgsApp *app, DgsRenderer3D *r,
                     DgsVideoPlayer *vp_femme, DgsVideoPlayer *vp_overlay,
                     bool overlay_chromakey,
                     const DgsLocBank *loc,
                     const DgsOggAudioDiag *audio_diag) {
    if (!app || !r) return;
    dgs_r3d_begin_frame(r, COL_BG_CLEAR);

    DgsAnimDirective dir;
    dgs_anim_plan(app, &dir);

    if (app->active_cutscene != CUTSCENE_NONE) {
        if (dir.overlay_clip >= 0 && !dir.overlay_chromakey && vp_overlay && dgs_video_has_frame(vp_overlay)) {
            dgs_r3d_draw_video_fullscreen(r, vp_overlay, false);
        } else if (dir.overlay_chromakey) {
            render_3d_bar_camera(app, r, vp_femme, false);
            if (vp_overlay && dgs_video_has_frame(vp_overlay)) {
                dgs_r3d_draw_video_fullscreen(r, vp_overlay, true);
            }
        } else if (dir.comic_tex) {
            dgs_r3d_draw_sprite_fit(r, dir.comic_tex, 0, 0, 1280, 720, COL_WHITE);
            if (dir.inset_tex) {
                dgs_r3d_draw_sprite_fit(r, dir.inset_tex, 500, 120, 280, 360, COL_WHITE);
            }
        }

        dgs_r3d_begin_hud(r);
        if (dir.caption && dir.caption[0]) {
            dgs_r3d_draw_sprite(r, "Bacchus_GUI_01_DaialogueBASE-01_DialogueBox", 170, 540, 940, 118, dgs_rgba(255, 255, 255, 238));
            dgs_r3d_text_center(r, 640, 578, 2, COL_CREAM, dir.caption);
        }
        draw_ue5_button(r, 956, 658, 294, 44, true, "Base_Button_Normal_", "Base_Button_Hovered_",
                        (app->game.save.settings.language == LANG_RU) ? "[A] Далее  [B] Пропуск" : "[A] Next  [B] Skip", 1);
        render_diagnostics_overlay(app, r, vp_femme, vp_overlay, audio_diag);
        dgs_r3d_end_frame(r);
        return;
    }

    bool menu_title_bg = ((app->state == APP_STATE_MAIN_MENU ||
                           (app->state == APP_STATE_SETTINGS && app->prev_state == APP_STATE_MAIN_MENU)) &&
                          vp_overlay && dgs_video_has_frame(vp_overlay));
    bool fullscreen_opaque = (app->state == APP_STATE_BOOT || app->state == APP_STATE_LOADING || menu_title_bg);

    if (fullscreen_opaque && vp_overlay && dgs_video_has_frame(vp_overlay)) {
        dgs_r3d_draw_video_fullscreen(r, vp_overlay, false);
    } else {
        render_3d_bar_camera(app, r, vp_femme, app->state == APP_STATE_BAR_HUB);
        /* Player skill card cut-ins composite cleanly over the 3D scene & standing Femme */
        if (app->state == APP_STATE_GAMEPLAY && app->turn_phase == TURN_ANIM_PLAYER &&
            app->last_card_used >= 0 && vp_overlay && dgs_video_has_frame(vp_overlay)) {
            dgs_r3d_draw_video_fullscreen(r, vp_overlay, overlay_chromakey);
        }
    }

    dgs_r3d_begin_hud(r);
    switch (app->state) {
        case APP_STATE_BOOT:
        case APP_STATE_LOADING:
            if (!vp_overlay || !dgs_video_has_frame(vp_overlay)) {
                dgs_r3d_draw_sprite(r, "AA_logo", 350, 260, 580, 170, COL_WHITE);
            }
            draw_ue5_button(r, 980, 646, 264, 48, true, "Base_Button_Normal_", "Base_Button_Hovered_",
                            (app->game.save.settings.language == LANG_RU) ? "[A] Пропустить" : "[A] Skip", 1);
            break;
        case APP_STATE_MAIN_MENU:
            render_main_menu_hud(app, r, loc);
            break;
        case APP_STATE_SETTINGS:
            render_settings_hud(app, r);
            break;
        case APP_STATE_GAMEPLAY:
            render_gameplay_hud(app, r, loc);
            break;
        case APP_STATE_BAR_HUB:
            render_bar_hub_hud(app, r, loc);
            break;
        case APP_STATE_PAUSE:
            render_pause_hud(app, r);
            break;
        case APP_STATE_RESULT:
            render_result_or_ending_hud(app, r, false);
            break;
        case APP_STATE_ENDING:
            render_result_or_ending_hud(app, r, true);
            break;
        case APP_STATE_ERROR:
            dgs_r3d_rect_fill(r, 120, 240, 1040, 240, dgs_rgba(32, 8, 16, 235));
            dgs_r3d_text_center(r, 640, 340, 2, COL_CRIMSON, app->error_msg[0] ? app->error_msg : "Fatal Error");
            break;
        default:
            break;
    }

    render_diagnostics_overlay(app, r, vp_femme, vp_overlay, audio_diag);
    dgs_r3d_end_frame(r);
}
