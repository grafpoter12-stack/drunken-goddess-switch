#include "ui_screens_3d.h"
#include <math.h>
#include <stdio.h>

static const DgsColor COL_BG_CLEAR = { 0, 12, 8, 18, 255 };
static const DgsColor COL_PANEL    = { 0, 16, 12, 24, 212 };
static const DgsColor COL_PANEL_HI = { 0, 56, 30, 74, 232 };
static const DgsColor COL_GOLD     = { 0, 242, 198, 96, 255 };
static const DgsColor COL_CREAM    = { 0, 245, 238, 224, 255 };
static const DgsColor COL_MUTED    = { 0, 172, 160, 184, 255 };
static const DgsColor COL_CRIMSON  = { 0, 220, 62, 86, 255 };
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

static void draw_bar(DgsRenderer3D *r, int x, int y, int w, int h, int val, int max_val, DgsColor fill) {
    DgsColor track = dgs_rgba(28, 22, 38, 220);
    dgs_r3d_rect_fill(r, x, y, w, h, track);
    int clamped = val < 0 ? 0 : (val > max_val ? max_val : val);
    int fw = (max_val > 0) ? (w * clamped) / max_val : 0;
    if (fw > 0) dgs_r3d_rect_fill(r, x, y, fw, h, fill);
    dgs_r3d_rect_outline(r, x, y, w, h, 2, COL_GOLD);
}

static void render_3d_bar_camera(const DgsApp *app, DgsRenderer3D *r, DgsVideoPlayer *vp, bool is_search) {
    float p_ratio = (float)app->game.player_intox / (float)(app->game.player_limit > 0 ? app->game.player_limit : 100);
    if (p_ratio > 1.0f) p_ratio = 1.0f;
    float t = app->state_time;

    if (is_search) {
        dgs_r3d_set_camera(r,
                           app->explore_pos[0], app->explore_pos[1], app->explore_pos[2],
                           app->explore_yaw, app->explore_pitch, 66.0f, p_ratio * 0.6f);
        dgs_r3d_draw_world(r, 2, t);
        dgs_r3d_draw_interact_beacons(r, &app->world, app->explore_nearest_spot, t);
        if (vp && dgs_video_has_frame(vp)) {
            dgs_r3d_draw_femme_billboard(r, vp, 0.0f, 0.72f, -2.44f, 1.85f, 1.25f, t);
        }
        return;
    }

    /* Duel bar camera: smoothly shifts on player drink vs Femme reaction */
    float cx = 0.0f;
    float cy = 1.72f;
    float cz = -0.22f;
    float yaw = -90.0f + sinf(t * 0.65f) * (1.2f + p_ratio * 2.8f);
    float pitch = -10.5f + cosf(t * 0.5f) * (0.6f + p_ratio * 1.8f);
    float fov = 60.0f;

    if (app->state == APP_STATE_MAIN_MENU || app->state == APP_STATE_SETTINGS) {
        yaw = -90.0f + sinf(t * 0.25f) * 8.0f;
        pitch = -6.0f;
        cz = -0.15f;
    } else if (app->turn_phase == TURN_ANIM_PLAYER) {
        cy = 1.58f;
        cz = -0.62f;
        pitch = -18.0f;
        fov = 55.0f;
    } else if (app->turn_phase == TURN_ANIM_FEMME || app->turn_phase == TURN_ANIM_OUTCOME) {
        cy = 1.66f;
        cz = -0.78f;
        pitch = -4.5f;
        fov = 52.0f;
    }

    dgs_r3d_set_camera(r, cx, cy, cz, yaw, pitch, fov, p_ratio);
    dgs_r3d_draw_world(r, 1, t);

    if (app->state == APP_STATE_GAMEPLAY) {
        float lift = (app->turn_phase == TURN_ANIM_PLAYER) ? 1.0f : 0.0f;
        dgs_r3d_draw_counter_glasses(r, app->game.glasses, app->game.glass_count,
                                     app->game.selected_glass,
                                     app->turn_phase == TURN_ANIM_IDLE && app->game.player_turn,
                                     lift, t);
    }

    /* Draw Femme Soule in 3D space behind counter! */
    if (vp && dgs_video_has_frame(vp)) {
        dgs_r3d_draw_femme_billboard(r, vp, 0.0f, 0.72f, -2.44f, 1.85f, 1.25f, t);
    }
}

static void render_gameplay_hud(const DgsApp *app, DgsRenderer3D *r, const DgsLocBank *loc) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    float p_ratio = (float)g->player_intox / (float)(g->player_limit > 0 ? g->player_limit : 100);
    dgs_r3d_vignette_intox(r, p_ratio > 1.0f ? 1.0f : p_ratio, app->state_time);

    /* Top HUD: Player Bar (Left), Round/Rule/Coins (Center), Femme Bar (Right) */
    dgs_r3d_rect_fill(r, 24, 18, 350, 74, COL_PANEL);
    dgs_r3d_rect_outline(r, 24, 18, 350, 74, 2, COL_GOLD);
    char pbuf[96];
    snprintf(pbuf, sizeof(pbuf), "%s  %d / %d%%",
             (lang == LANG_RU) ? "ВЫ" : "YOU", g->player_intox, g->player_limit);
    dgs_r3d_text(r, 36, 24, 2, COL_CREAM, pbuf);
    draw_bar(r, 36, 56, 240, 14, g->player_intox, g->player_limit, COL_CYAN);
    char cnd[32];
    snprintf(cnd, sizeof(cnd), "%s %d/%d", (lang == LANG_RU) ? "Св:" : "Cnd:", g->candles, g->max_candles);
    dgs_r3d_text(r, 286, 52, 1, COL_GOLD, cnd);

    /* Center Status Plaque */
    dgs_r3d_rect_fill(r, 420, 18, 440, 74, COL_PANEL);
    dgs_r3d_rect_outline(r, 420, 18, 440, 74, 2, COL_GOLD);
    char rbuf[96];
    if (g->mode_99_showdowns) {
        snprintf(rbuf, sizeof(rbuf), "99 #%d/99  |  %s", g->showdown_99_progress + 1, dgs_rule_name(g->active_rule, lang));
    } else {
        snprintf(rbuf, sizeof(rbuf), "%s %d  R%d  |  %s",
                 (lang == LANG_RU) ? "Гл." : "Ch.", g->save.story_level, g->round_number,
                 dgs_rule_name(g->active_rule, lang));
    }
    dgs_r3d_text_center(r, 640, 24, 2, COL_GOLD, rbuf);
    char coins_buf[64];
    snprintf(coins_buf, sizeof(coins_buf), "%s: %d   %s",
             (lang == LANG_RU) ? "Монеты" : "Coins", g->save.coins,
             g->blessing_active ? ((lang == LANG_RU) ? "[x2 БЛАГ.]" : "[x2 BLESS]") : "");
    dgs_r3d_text_center(r, 640, 56, 1, COL_MUTED, coins_buf);

    /* Femme Right Plaque */
    dgs_r3d_rect_fill(r, 906, 18, 350, 74, COL_PANEL);
    dgs_r3d_rect_outline(r, 906, 18, 350, 74, 2, COL_CRIMSON);
    char fbuf[96];
    snprintf(fbuf, sizeof(fbuf), "%s  %d / %d%%",
             tr(loc, app, "SYS_05CH_FAM_00", "ФАММ СУЛЬ", "FEMME SOULE"),
             g->femme_intox, g->femme_limit);
    dgs_r3d_text(r, 918, 24, 2, COL_CREAM, fbuf);
    draw_bar(r, 918, 56, 326, 14, g->femme_intox, g->femme_limit, COL_CRIMSON);

    /* Glass labels along bottom of counter (matches 3D shot glasses!) */
    int n = g->glass_count;
    int gw = 112;
    int gx0 = 640 - (n * gw) / 2;
    for (int i = 0; i < n; i++) {
        int bx = gx0 + i * gw + 4;
        int by = 492;
        bool sel = (i == g->selected_glass && g->player_turn && app->turn_phase == TURN_ANIM_IDLE);
        if (g->glasses[i].consumed) {
            dgs_r3d_rect_fill(r, bx, by, gw - 8, 42, dgs_rgba(20, 16, 26, 140));
            dgs_r3d_text_center(r, bx + (gw - 8) / 2, by + 12, 1, COL_MUTED, "---");
        } else {
            DgsColor bg = sel ? COL_PANEL_HI : COL_PANEL;
            DgsColor bd = sel ? COL_GOLD : dgs_rgba(110, 90, 130, 200);
            dgs_r3d_rect_fill(r, bx, by, gw - 8, 42, bg);
            dgs_r3d_rect_outline(r, bx, by, gw - 8, 42, sel ? 3 : 1, bd);
            if (g->glasses[i].revealed) {
                char lbuf[32];
                snprintf(lbuf, sizeof(lbuf), "%s %d%%", dgs_drink_name(g->glasses[i].type, lang), g->glasses[i].abv);
                DgsColor lc = (g->glasses[i].abv == 0) ? COL_CYAN : (g->glasses[i].abv >= 60 ? COL_CRIMSON : COL_GOLD);
                dgs_r3d_text_center(r, bx + (gw - 8) / 2, by + 12, 1, lc, lbuf);
            } else {
                char lbuf[16];
                snprintf(lbuf, sizeof(lbuf), "#%d ?", i + 1);
                dgs_r3d_text_center(r, bx + (gw - 8) / 2, by + 12, 1, sel ? COL_GOLD : COL_CREAM, lbuf);
            }
        }
    }

    /* Turn Phase Banner / Dialogue Subtitle */
    dgs_r3d_rect_fill(r, 260, 548, 760, 34, dgs_rgba(14, 10, 20, 210));
    const char *phase_msg = g->status_msg;
    if (app->turn_phase == TURN_ANIM_FEMME) {
        phase_msg = (lang == LANG_RU) ? "Фамме поднимает бокал..." : "Femme raises her glass...";
    } else if (app->turn_phase == TURN_ANIM_OUTCOME) {
        bool won = (g->last_outcome == ROUND_OUTCOME_PLAYER_WIN || g->last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
        phase_msg = won ? ((lang == LANG_RU) ? "Фамме на пределе!" : "Femme is at her limit!")
                        : ((lang == LANG_RU) ? "Сознание гаснет..." : "Consciousness fades...");
    }
    dgs_r3d_text_center(r, 640, 555, 1, COL_CREAM, phase_msg);

    /* Bottom Trick Card Strip with REAL UE5 Card Icons */
    static const char *card_icons[CARD_COUNT] = {
        "T_CARD_I_00_Check_010_LEVEL1",
        "T_CARD_I_01_Demonblessing_090_LEVEL1",
        "T_CARD_I_01_Resetshot_100_LEVEL1",
        "T_CARD_I_01_Cooldown_030_LEVEL1",
        "T_CARD_I_01_Madnessbell_060_LEVEL1"
    };
    static const char *card_btns[CARD_COUNT] = { "X", "Y", "L", "R", "ZR" };
    int cw = 186;
    int cx0 = 640 - (CARD_COUNT * cw) / 2;
    for (int i = 0; i < CARD_COUNT; i++) {
        int px = cx0 + i * cw + 4;
        int py = 594;
        int avail = g->card_charges[i];
        dgs_r3d_rect_fill(r, px, py, cw - 8, 108, avail > 0 ? COL_PANEL : dgs_rgba(18, 14, 24, 150));
        dgs_r3d_rect_outline(r, px, py, cw - 8, 108, 2, avail > 0 ? COL_GOLD : dgs_rgba(70, 60, 80, 180));
        dgs_r3d_draw_sprite(r, card_icons[i], px + 8, py + 12, 64, 84, avail > 0 ? COL_CREAM : COL_MUTED);
        char ctop[24];
        snprintf(ctop, sizeof(ctop), "[%s] x%d", card_btns[i], avail);
        dgs_r3d_text(r, px + 78, py + 18, 1, avail > 0 ? COL_GOLD : COL_MUTED, ctop);
        dgs_r3d_text(r, px + 78, py + 50, 1, COL_CREAM, dgs_card_name((CardId)i, lang));
    }
}

static void render_bar_hub_hud(const DgsApp *app, DgsRenderer3D *r, const DgsLocBank *loc) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;

    /* Top Explore Compass & Stats */
    dgs_r3d_rect_fill(r, 24, 18, 1232, 56, COL_PANEL);
    dgs_r3d_rect_outline(r, 24, 18, 1232, 56, 2, COL_GOLD);
    char hdr[256];
    snprintf(hdr, sizeof(hdr), "%s   |   Lv.%d   |   %s: %d   |   %s: %d/3   |   Keys: %s%s",
             (lang == LANG_RU) ? "ТАВЕРНА ПАНДЕМОНИУМ (Свободный обзор: L-стик ход, R-стик камера)"
                               : "TAVERN PANDEMONIUM (Explore: L-Stick Move, R-Stick Look)",
             g->save.player_level,
             (lang == LANG_RU) ? "Монеты" : "Coins", g->save.coins,
             (lang == LANG_RU) ? "Картины" : "Paintings", g->save.painting_progress,
             g->save.has_silver_key ? "S" : "-",
             g->save.has_golden_key ? "G" : "-");
    dgs_r3d_text(r, 40, 34, 2, COL_GOLD, hdr);

    /* Side Quick Action Drawer (L/R or D-Pad) */
    const char *items_ru[7] = {
        "Сесть за бар (Следующий раунд)",
        "Серебряная душа (15 мон.)",
        "Золотая душа (35 мон.)",
        "Проклятая душа (25 мон.)",
        "Осмотреть картину",
        "Войти в комнату Фамме",
        "Выйти в главное меню"
    };
    const char *items_en[7] = {
        "Sit at Bar (Next Round)",
        "Silver Soul (15 coins)",
        "Golden Soul (35 coins)",
        "Cursed Soul (25 coins)",
        "Inspect Painting",
        "Enter Femme's Room",
        "Return to Main Menu"
    };

    dgs_r3d_rect_fill(r, 24, 92, 410, 340, COL_PANEL);
    dgs_r3d_rect_outline(r, 24, 92, 410, 340, 2, COL_GOLD);
    for (int i = 0; i < 7; i++) {
        int iy = 108 + i * 44;
        bool sel = (i == app->hub_cursor);
        if (sel) dgs_r3d_rect_fill(r, 34, iy - 4, 390, 38, COL_PANEL_HI);
        const char *txt = (lang == LANG_RU) ? items_ru[i] : items_en[i];
        dgs_r3d_text(r, 46, iy + 4, 2, sel ? COL_GOLD : COL_CREAM, txt);
    }

    /* Nearest 3D Interactable Beacon Prompt! */
    if (app->explore_nearest_spot >= 0 && app->world.loaded) {
        dgs_r3d_rect_fill(r, 380, 588, 520, 52, COL_PANEL_HI);
        dgs_r3d_rect_outline(r, 380, 588, 520, 52, 2, COL_GOLD);
        char prompt[96];
        snprintf(prompt, sizeof(prompt), "[A] %s", app->world.interactables[app->explore_nearest_spot].label);
        dgs_r3d_text_center(r, 640, 602, 2, COL_GOLD, prompt);
    } else if (g->status_msg[0]) {
        dgs_r3d_rect_fill(r, 260, 648, 760, 42, COL_PANEL);
        dgs_r3d_text_center(r, 640, 658, 1, COL_CREAM, g->status_msg);
    }
    (void)loc;
}

static void render_main_menu_hud(const DgsApp *app, DgsRenderer3D *r, const DgsLocBank *loc) {
    Language lang = app->game.save.settings.language;
    dgs_r3d_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(10, 6, 16, 115));

    /* Logo / Title Banner */
    dgs_r3d_text_center(r, 640, 56, 3, COL_GOLD,
                        tr(loc, app, "SYS_05TIT_000", "ПЬЯНАЯ БОГИНЯ: РЕФЛЮКС", "DRUNKEN GODDESS REFLUX"));
    dgs_r3d_text_center(r, 640, 108, 1, COL_MUTED,
                        (lang == LANG_RU) ? "Pukey Goddess Shot Trick — 3D Порт Nintendo Switch"
                                          : "Pukey Goddess Shot Trick — 3D Nintendo Switch Port");

    const char *m_ru[6] = {
        "Новая игра", "Продолжить", "Свободный обзор бара",
        app->game.save.showdowns_99_unlocked ? "Режим 99 Поединков" : "Режим 99 (Закрыт)",
        "Настройки", "Выход"
    };
    const char *m_en[6] = {
        "New Game", "Continue", "Explore Bar 3D",
        app->game.save.showdowns_99_unlocked ? "99 Showdowns" : "99 Showdowns (Locked)",
        "Settings", "Exit"
    };

    dgs_r3d_rect_fill(r, 410, 180, 460, 390, COL_PANEL);
    dgs_r3d_rect_outline(r, 410, 180, 460, 390, 2, COL_GOLD);
    for (int i = 0; i < 6; i++) {
        int y = 204 + i * 56;
        bool sel = (i == app->menu_cursor);
        if (sel) {
            dgs_r3d_rect_fill(r, 428, y - 6, 424, 46, COL_PANEL_HI);
            dgs_r3d_rect_outline(r, 428, y - 6, 424, 46, 2, COL_GOLD);
        }
        dgs_r3d_text_center(r, 640, y + 6, 2, sel ? COL_GOLD : COL_CREAM, (lang == LANG_RU) ? m_ru[i] : m_en[i]);
    }

    char footer[128];
    snprintf(footer, sizeof(footer), "v%s  |  %s: %d/11  |  [Y] RU/EN  [X] Mute",
             DGS_APP_VERSION, (lang == LANG_RU) ? "Концовки" : "Endings",
             dgs_game_unlocked_ending_count(&app->game));
    dgs_r3d_text_center(r, 640, 668, 1, COL_MUTED, footer);
}

static void render_settings_hud(const DgsApp *app, DgsRenderer3D *r) {
    Language lang = app->game.save.settings.language;
    dgs_r3d_rect_fill(r, 310, 110, 660, 480, COL_PANEL);
    dgs_r3d_rect_outline(r, 310, 110, 660, 480, 2, COL_GOLD);
    dgs_r3d_text_center(r, 640, 134, 3, COL_GOLD, (lang == LANG_RU) ? "НАСТРОЙКИ" : "SETTINGS");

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
        int y = 212 + i * 56;
        bool sel = (i == app->settings_cursor);
        if (sel) dgs_r3d_rect_fill(r, 340, y - 6, 600, 44, COL_PANEL_HI);
        dgs_r3d_text(r, 370, y + 6, 2, sel ? COL_GOLD : COL_CREAM, rows[i]);
    }
}

static void render_result_or_ending_hud(const DgsApp *app, DgsRenderer3D *r, bool is_ending) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    dgs_r3d_rect_fill(r, 240, 140, 800, 420, COL_PANEL);
    dgs_r3d_rect_outline(r, 240, 140, 800, 420, 3, is_ending ? COL_CRIMSON : COL_GOLD);

    if (is_ending) {
        dgs_r3d_text_center(r, 640, 174, 3, COL_GOLD, dgs_ending_title(g->triggered_ending, lang));
        dgs_r3d_text_center(r, 640, 232, 2, COL_CRIMSON, dgs_ending_kind(g->triggered_ending, lang));
        dgs_r3d_text_center(r, 640, 300, 2, COL_CREAM, dgs_ending_epilogue(g->triggered_ending, lang));
        dgs_r3d_text_center(r, 640, 488, 2, COL_GOLD, (lang == LANG_RU) ? "[A] В главное меню" : "[A] Main Menu");
    } else {
        bool won = (g->last_outcome == ROUND_OUTCOME_PLAYER_WIN || g->last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
        dgs_r3d_text_center(r, 640, 176, 3, won ? COL_GREEN : COL_CRIMSON,
                            won ? ((lang == LANG_RU) ? "ПОБЕДА!" : "VICTORY!")
                                : ((lang == LANG_RU) ? "ПОРАЖЕНИЕ" : "DEFEAT"));
        char st[128];
        snprintf(st, sizeof(st), "%s +%d %s   |   Lv.%d (%d XP)",
                 (lang == LANG_RU) ? "Награда:" : "Reward:", g->last_reward_coins,
                 (lang == LANG_RU) ? "мон." : "coins", g->save.player_level, g->save.player_xp);
        dgs_r3d_text_center(r, 640, 280, 2, COL_CREAM, st);
        dgs_r3d_text_center(r, 640, 430, 2, COL_GOLD,
                            (lang == LANG_RU) ? "[A] Следующий раунд    [B] Исследовать бар" : "[A] Next Round    [B] Explore Bar");
    }
}

void dgs_ui3d_render(const DgsApp *app, DgsRenderer3D *r, DgsVideoPlayer *vp, const DgsLocBank *loc) {
    if (!app || !r) return;
    dgs_r3d_begin_frame(r, COL_BG_CLEAR);

    /* Boot/Ending prerender full-screen cutscenes vs Live 3D Pandemonium Tavern */
    bool fullscreen_cutscene = (app->state == APP_STATE_BOOT || app->state == APP_STATE_LOADING ||
                                (app->state == APP_STATE_ENDING && vp && dgs_video_is_playing(vp)));

    if (fullscreen_cutscene && vp && dgs_video_has_frame(vp)) {
        dgs_r3d_draw_video_fullscreen(r, vp, false);
    } else {
        render_3d_bar_camera(app, r, vp, app->state == APP_STATE_BAR_HUB);
    }

    dgs_r3d_begin_hud(r);
    switch (app->state) {
        case APP_STATE_BOOT:
        case APP_STATE_LOADING:
            dgs_r3d_text_center(r, 640, 620, 2, COL_GOLD,
                                (app->game.save.settings.language == LANG_RU) ? "Загрузка таверны Пандемониум..." : "Loading Tavern Pandemonium...");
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
        case APP_STATE_PAUSE: {
            Language lang = app->game.save.settings.language;
            dgs_r3d_rect_fill(r, 420, 180, 440, 340, COL_PANEL);
            dgs_r3d_rect_outline(r, 420, 180, 440, 340, 2, COL_GOLD);
            dgs_r3d_text_center(r, 640, 206, 3, COL_GOLD, (lang == LANG_RU) ? "ПАУЗА" : "PAUSE");
            const char *p_ru[4] = {"Продолжить", "Настройки", "В меню", "Выход"};
            const char *p_en[4] = {"Resume", "Settings", "Main Menu", "Exit"};
            for (int i = 0; i < 4; i++) {
                int y = 278 + i * 54;
                if (i == app->pause_cursor) dgs_r3d_rect_fill(r, 448, y - 6, 384, 42, COL_PANEL_HI);
                dgs_r3d_text_center(r, 640, y + 4, 2, i == app->pause_cursor ? COL_GOLD : COL_CREAM,
                                    (lang == LANG_RU) ? p_ru[i] : p_en[i]);
            }
            break;
        }
        case APP_STATE_RESULT:
            render_result_or_ending_hud(app, r, false);
            break;
        case APP_STATE_ENDING:
            render_result_or_ending_hud(app, r, true);
            break;
        case APP_STATE_ERROR:
            dgs_r3d_text_center(r, 640, 340, 2, COL_CRIMSON, app->error_msg[0] ? app->error_msg : "Error");
            break;
        default:
            break;
    }

    dgs_r3d_end_frame(r);
}
