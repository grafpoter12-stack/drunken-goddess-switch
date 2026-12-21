#include "ui_screens.h"
#include <math.h>
#include <stdio.h>

static void draw_bar_background(DgsRenderer *r, float t, float intox_ratio) {
    /* Deep crimson-violet Pandemonium bar atmosphere */
    dgs_renderer_rect_fill(r, 0, 0, 1280, 420, dgs_rgba(24, 12, 22, 255));
    dgs_renderer_rect_fill(r, 0, 420, 1280, 300, dgs_rgba(44, 22, 18, 255));
    dgs_renderer_rect_fill(r, 0, 412, 1280, 12, dgs_rgba(92, 48, 30, 255));

    /* Wall panels & warm ambient glow */
    for (int i = 0; i < 6; ++i) {
        int px = 60 + i * 200;
        dgs_renderer_rect_fill(r, px, 80, 140, 300, dgs_rgba(32, 16, 28, 255));
        dgs_renderer_rect_outline(r, px, 80, 140, 300, 2, dgs_rgba(78, 42, 40, 255));
    }

    /* Flickering ambient halos */
    int flick = (int)(sinf(t * 7.5f) * 6.0f + cosf(t * 13.0f) * 3.0f);
    dgs_renderer_circle_fill(r, 180, 160, 72 + flick, dgs_rgba(180, 72, 34, 24));
    dgs_renderer_circle_fill(r, 1100, 160, 72 - flick, dgs_rgba(180, 72, 34, 24));

    /* Subtle crimson haze as intoxication rises */
    if (intox_ratio > 0.25f) {
        uint8_t alpha = (uint8_t)((intox_ratio - 0.25f) * 90.0f);
        if (alpha > 80) alpha = 80;
        dgs_renderer_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(140, 14, 30, alpha));
    }
}

static void draw_gauge(DgsRenderer *r, int x, int y, int w, int h, int val, int limit, DgsColor fill, const char *label) {
    char buf[64];
    float ratio = limit > 0 ? (float)val / (float)limit : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    dgs_renderer_rect_fill(r, x, y, w, h, dgs_rgba(18, 10, 16, 230));
    dgs_renderer_rect_fill(r, x + 3, y + 3, (int)((w - 6) * ratio), h - 6, fill);
    dgs_renderer_rect_outline(r, x, y, w, h, 2, dgs_rgba(210, 175, 130, 255));
    snprintf(buf, sizeof(buf), "%s: %d / %d", label, val, limit);
    dgs_renderer_text(r, x + 10, y + (h - 16) / 2, 2, dgs_rgba(248, 240, 224, 255), buf);
}

static void draw_candle(DgsRenderer *r, int x, int y, bool lit, float t) {
    dgs_renderer_rect_fill(r, x, y, 16, 36, lit ? dgs_rgba(235, 220, 190, 255) : dgs_rgba(70, 62, 58, 255));
    if (lit) {
        int sway = (int)(sinf(t * 10.0f + (float)x) * 2.0f);
        dgs_renderer_circle_fill(r, x + 8 + sway, y - 10, 10, dgs_rgba(255, 170, 48, 110));
        dgs_renderer_circle_fill(r, x + 8 + sway, y - 8, 5, dgs_rgba(255, 232, 120, 255));
    }
}

static void draw_femme_silhouette(DgsRenderer *r, int cx, int cy, float femme_ratio, float t) {
    float sway = sinf(t * (1.8f + femme_ratio * 4.0f)) * (4.0f + femme_ratio * 14.0f);
    int x = cx + (int)sway;
    /* Aura */
    dgs_renderer_circle_fill(r, x, cy - 30, 92, dgs_rgba(160, 28, 72, 48));
    /* Horns */
    dgs_renderer_line(r, x - 34, cy - 92, x - 58, cy - 134, dgs_rgba(220, 180, 195, 255));
    dgs_renderer_line(r, x + 34, cy - 92, x + 58, cy - 134, dgs_rgba(220, 180, 195, 255));
    /* Head & shoulders */
    dgs_renderer_circle_fill(r, x, cy - 60, 40, dgs_rgba(48, 18, 34, 255));
    dgs_renderer_rect_fill(r, x - 62, cy - 18, 124, 118, dgs_rgba(38, 14, 28, 255));
    /* Glowing eyes */
    DgsColor eye = femme_ratio >= 0.7f ? dgs_rgba(255, 96, 120, 255) : dgs_rgba(255, 210, 90, 255);
    dgs_renderer_circle_fill(r, x - 14, cy - 62, 5, eye);
    dgs_renderer_circle_fill(r, x + 14, cy - 62, 5, eye);
}

static void draw_shot_glass(DgsRenderer *r, int x, int y, const ShotGlass *gl, int idx, bool selected, Language lang, float t) {
    if (gl->consumed) {
        dgs_renderer_rect_outline(r, x + 16, y + 70, 72, 58, 2, dgs_rgba(90, 70, 70, 140));
        dgs_renderer_text_center(r, x + 52, y + 92, 2, dgs_rgba(120, 95, 95, 180), lang == LANG_RU ? "ПУСТО" : "EMPTY");
        return;
    }

    int bob = selected ? (int)(sinf(t * 6.0f) * 6.0f) : 0;
    int gy = y + bob;

    if (selected) {
        dgs_renderer_rect_fill(r, x + 6, gy - 8, 92, 148, dgs_rgba(255, 204, 88, 38));
        dgs_renderer_rect_outline(r, x + 6, gy - 8, 92, 148, 3, dgs_rgba(255, 212, 102, 255));
    }

    /* Glass body */
    dgs_renderer_rect_fill(r, x + 16, gy + 18, 72, 106, dgs_rgba(180, 210, 235, 58));
    /* Liquid color (only distinct once revealed!) */
    DgsColor liq = dgs_rgba(170, 70, 95, 195);
    if (gl->revealed) {
        if (gl->abv == 0) liq = dgs_rgba(90, 185, 240, 220);
        else if (gl->abv <= 25) liq = dgs_rgba(235, 190, 80, 220);
        else if (gl->abv <= 40) liq = dgs_rgba(235, 118, 52, 230);
        else liq = dgs_rgba(220, 32, 72, 240);
    }
    dgs_renderer_rect_fill(r, x + 20, gy + 50, 64, 70, liq);
    dgs_renderer_rect_outline(r, x + 16, gy + 18, 72, 106, 2, dgs_rgba(225, 235, 245, 220));

    char num[16];
    snprintf(num, sizeof(num), "#%d", idx + 1);
    dgs_renderer_text_center(r, x + 52, gy + 2, 2, dgs_rgba(245, 230, 200, 255), num);

    if (gl->revealed) {
        char abv[16];
        snprintf(abv, sizeof(abv), "%d%%", gl->abv);
        dgs_renderer_text_center(r, x + 52, gy + 78, 2, dgs_rgba(255, 255, 255, 255), abv);
    } else {
        dgs_renderer_text_center(r, x + 52, gy + 72, 3, dgs_rgba(255, 235, 220, 220), "?");
    }
}

static void render_boot_or_loading(DgsRenderer *r, const DgsApp *app) {
    dgs_renderer_text_center(r, 640, 220, 4, dgs_rgba(245, 188, 92, 255), "DRUNKEN GODDESS");
    dgs_renderer_text_center(r, 640, 275, 2, dgs_rgba(220, 140, 150, 255), "SWITCH HOMEBREW PROTOTYPE v" DGS_APP_VERSION);
    dgs_renderer_text_center(r, 640, 355, 2, dgs_rgba(225, 220, 210, 255),
        app->state == APP_STATE_BOOT ? "Booting clean-room runtime..." : app->resources.status_msg);
    dgs_renderer_text_center(r, 640, 420, 2, dgs_rgba(160, 145, 140, 255),
        "Ref target: UE5.8 (Bacchus / 85 MP4). Procedural runtime.");
}

static void render_main_menu(DgsRenderer *r, const DgsApp *app) {
    Language lang = app->game.save.settings.language;
    const char *items_ru[6] = {
        "Новая игра",
        "Продолжить",
        "Бар Pandemonium",
        "99 Поединков в Аду",
        "Настройки",
        "Выход"
    };
    const char *items_en[6] = {
        "New Game",
        "Continue",
        "Pandemonium Bar Hub",
        "99 Showdowns in Hell",
        "Settings",
        "Exit"
    };

    draw_femme_silhouette(r, 980, 310, 0.25f, app->state_time);
    dgs_renderer_text(r, 110, 100, 4, dgs_rgba(248, 192, 92, 255),
        lang == LANG_RU ? "ПЬЯНАЯ БОГИНЯ" : "DRUNKEN GODDESS");
    dgs_renderer_text(r, 114, 150, 2, dgs_rgba(218, 128, 145, 255),
        "Reflux / Clean-Room Switch Port v" DGS_APP_VERSION);

    for (int i = 0; i < 6; ++i) {
        bool sel = (i == app->menu_cursor);
        int y = 230 + i * 62;
        if (sel) {
            dgs_renderer_rect_fill(r, 104, y - 8, 470, 46, dgs_rgba(165, 42, 68, 220));
            dgs_renderer_rect_outline(r, 104, y - 8, 470, 46, 2, dgs_rgba(255, 212, 112, 255));
        } else {
            dgs_renderer_rect_fill(r, 104, y - 8, 470, 46, dgs_rgba(32, 16, 26, 175));
        }
        dgs_renderer_text(r, 128, y + 6, 2,
            sel ? dgs_rgba(255, 248, 225, 255) : dgs_rgba(210, 196, 188, 255),
            lang == LANG_RU ? items_ru[i] : items_en[i]);
    }

    char info[128];
    snprintf(info, sizeof(info),
        lang == LANG_RU ? "Ур.%d | Монеты:%d | Концовки:%d/11" : "Lv.%d | Coins:%d | Endings:%d/11",
        app->game.save.player_level, app->game.save.coins, dgs_game_unlocked_ending_count(&app->game));
    dgs_renderer_text(r, 110, 620, 2, dgs_rgba(235, 210, 165, 255), info);
    dgs_renderer_text(r, 110, 665, 2, dgs_rgba(180, 165, 160, 255),
        lang == LANG_RU ? "A:Выбор  X:RU/EN  Y:Звук  +:Выход" : "A:Select  X:RU/EN  Y:Mute  +:Quit");
}

static void render_gameplay(DgsRenderer *r, const DgsApp *app) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    char hdr[160];

    /* Top HUD panel */
    dgs_renderer_rect_fill(r, 24, 18, 1232, 72, dgs_rgba(18, 9, 16, 220));
    dgs_renderer_rect_outline(r, 24, 18, 1232, 72, 2, dgs_rgba(155, 98, 72, 255));
    if (g->mode_99_showdowns) {
        snprintf(hdr, sizeof(hdr),
            lang == LANG_RU ? "99 ПОЕДИНКОВ: %d/99 | Раунд %d | Монеты: %d | Правило: %s"
                            : "99 SHOWDOWNS: %d/99 | Round %d | Coins: %d | Rule: %s",
            g->showdown_99_progress, g->round_number, g->save.coins, dgs_rule_name(g->active_rule, lang));
    } else {
        snprintf(hdr, sizeof(hdr),
            lang == LANG_RU ? "Сюжет Ур.%d | Раунд %d | Игрок Ур.%d | Монеты: %d | Правило: %s"
                            : "Story Lv.%d | Round %d | Player Lv.%d | Coins: %d | Rule: %s",
            g->save.story_level, g->round_number, g->save.player_level, g->save.coins,
            dgs_rule_name(g->active_rule, lang));
    }
    dgs_renderer_text(r, 42, 32, 2, dgs_rgba(248, 228, 185, 255), hdr);

    /* Candles (lives) */
    for (int i = 0; i < g->max_candles; ++i) {
        draw_candle(r, 1140 + i * 32, 36, i < g->candles, app->state_time);
    }

    /* Gauges */
    float p_ratio = g->player_limit > 0 ? (float)g->player_intox / (float)g->player_limit : 0.0f;
    float f_ratio = g->femme_limit > 0 ? (float)g->femme_intox / (float)g->femme_limit : 0.0f;
    draw_gauge(r, 40, 110, 420, 42, g->player_intox, g->player_limit,
        p_ratio > 0.7f ? dgs_rgba(225, 58, 52, 255) : dgs_rgba(78, 178, 110, 255),
        lang == LANG_RU ? "Игрок" : "Player");
    draw_gauge(r, 820, 110, 420, 42, g->femme_intox, g->femme_limit,
        dgs_rgba(205, 58, 118, 255), "Femme");

    if (g->blessing_active) {
        dgs_renderer_text_center(r, 640, 120, 2, dgs_rgba(255, 212, 82, 255),
            lang == LANG_RU ? "[БЛАГОСЛОВЕНИЕ x2]" : "[BLESSING x2]");
    }

    /* Femme portrait center-top */
    draw_femme_silhouette(r, 640, 260, f_ratio, app->state_time);

    /* Shot glasses */
    int total_w = g->glass_count * 130;
    int start_x = 640 - total_w / 2;
    for (int i = 0; i < g->glass_count; ++i) {
        draw_shot_glass(r, start_x + i * 130, 325, &g->glasses[i], i,
            g->player_turn && i == g->selected_glass, lang, app->state_time);
    }

    /* Status line */
    dgs_renderer_rect_fill(r, 80, 502, 1120, 44, dgs_rgba(14, 8, 14, 215));
    dgs_renderer_text_center(r, 640, 516, 2, dgs_rgba(255, 240, 210, 255), g->status_msg);

    /* Card bar */
    const char *keys[CARD_COUNT] = {"X", "Y", "L", "R", "ZR"};
    for (int i = 0; i < CARD_COUNT; ++i) {
        int cx = 60 + i * 236;
        int cy = 566;
        bool avail = (i == CARD_RULE_SHIFT) ? (g->save.coins >= DGS_RULE_SHIFT_COST) : (g->card_charges[i] > 0);
        dgs_renderer_rect_fill(r, cx, cy, 220, 74, avail ? dgs_rgba(52, 24, 38, 235) : dgs_rgba(24, 18, 22, 190));
        dgs_renderer_rect_outline(r, cx, cy, 220, 74, 2,
            avail ? dgs_rgba(220, 172, 108, 255) : dgs_rgba(90, 78, 82, 180));
        char line1[64];
        snprintf(line1, sizeof(line1), "[%s] %s", keys[i], dgs_card_name((CardId)i, lang));
        dgs_renderer_text(r, cx + 10, cy + 14, 2,
            avail ? dgs_rgba(252, 238, 205, 255) : dgs_rgba(130, 120, 120, 200), line1);
        char line2[48];
        if (i == CARD_RULE_SHIFT) snprintf(line2, sizeof(line2), "%d %s", DGS_RULE_SHIFT_COST, lang == LANG_RU ? "мон." : "coins");
        else snprintf(line2, sizeof(line2), "x%d", g->card_charges[i]);
        dgs_renderer_text(r, cx + 10, cy + 44, 2, dgs_rgba(210, 185, 130, 255), line2);
    }

    dgs_renderer_text_center(r, 640, 672, 2, dgs_rgba(200, 185, 175, 255),
        lang == LANG_RU ? "<-/->:Бокал  A:Пить  +:Пауза  -:Звук" : "<-/->:Glass  A:Drink  +:Pause  -:Mute");
}

static void render_bar_hub(DgsRenderer *r, const DgsApp *app) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    const char *ru[7] = {
        "Следующий поединок",
        "Купить Серебряную душу (25 мон.)",
        "Купить Золотую душу (25 мон.)",
        "Купить Проклятую душу (25 мон.)",
        "Осмотреть картину",
        "Войти в комнату Фемме",
        "Назад в меню"
    };
    const char *en[7] = {
        "Start Next Showdown",
        "Buy Silver Soul (25 coins)",
        "Buy Golden Soul (25 coins)",
        "Buy Cursed Soul (25 coins)",
        "Inspect Painting",
        "Enter Femme's Room",
        "Back to Menu"
    };

    dgs_renderer_text(r, 90, 56, 3, dgs_rgba(248, 192, 92, 255),
        lang == LANG_RU ? "ТАВЕРНА ПАНДЕМОНИУМ" : "PANDEMONIUM TAVERN");

    char stats[200];
    snprintf(stats, sizeof(stats),
        lang == LANG_RU
            ? "Монеты:%d  Ключи:[%cS %cG]  Души:(S:%d G:%d C:%d)  Картины:%d/3  Концовки:%d/11"
            : "Coins:%d  Keys:[%cS %cG]  Souls:(S:%d G:%d C:%d)  Paintings:%d/3  Endings:%d/11",
        g->save.coins,
        g->save.has_silver_key ? '+' : '-',
        g->save.has_golden_key ? '+' : '-',
        g->save.silver_souls, g->save.golden_souls, g->save.cursed_souls,
        g->save.painting_progress, dgs_game_unlocked_ending_count(g));
    dgs_renderer_text(r, 90, 114, 2, dgs_rgba(235, 222, 195, 255), stats);

    for (int i = 0; i < 7; ++i) {
        bool sel = (i == app->hub_cursor);
        int y = 180 + i * 58;
        dgs_renderer_rect_fill(r, 90, y - 6, 680, 44, sel ? dgs_rgba(165, 42, 68, 225) : dgs_rgba(28, 14, 24, 185));
        if (sel) dgs_renderer_rect_outline(r, 90, y - 6, 680, 44, 2, dgs_rgba(255, 212, 108, 255));
        dgs_renderer_text(r, 112, y + 6, 2, dgs_rgba(250, 240, 222, 255), lang == LANG_RU ? ru[i] : en[i]);
    }

    dgs_renderer_rect_fill(r, 90, 610, 1100, 46, dgs_rgba(16, 8, 14, 220));
    dgs_renderer_text_center(r, 640, 624, 2, dgs_rgba(255, 228, 175, 255), g->status_msg);
}

static void render_settings(DgsRenderer *r, const DgsApp *app) {
    const UserSettings *s = &app->game.save.settings;
    Language lang = s->language;
    char lines[6][96];
    snprintf(lines[0], sizeof(lines[0]), "%s: %s", lang == LANG_RU ? "Язык" : "Language", lang == LANG_RU ? "Русский" : "English");
    snprintf(lines[1], sizeof(lines[1]), "%s: %d%%", lang == LANG_RU ? "Музыка (BGM)" : "Music (BGM)", s->bgm_volume);
    snprintf(lines[2], sizeof(lines[2]), "%s: %d%%", lang == LANG_RU ? "Эффекты (SFX)" : "SFX Volume", s->sfx_volume);
    snprintf(lines[3], sizeof(lines[3]), "%s: %s", lang == LANG_RU ? "Без звука" : "Mute", s->muted ? "ON" : "OFF");
    snprintf(lines[4], sizeof(lines[4]), "%s",
        app->reset_confirm_armed
            ? (lang == LANG_RU ? "НАЖМИТЕ A ЕЩЁ РАЗ ДЛЯ СБРОСА!" : "PRESS A AGAIN TO CONFIRM RESET!")
            : (lang == LANG_RU ? "Сбросить сохранение" : "Reset Save Data"));
    snprintf(lines[5], sizeof(lines[5]), "%s", lang == LANG_RU ? "Назад" : "Back");

    dgs_renderer_text(r, 120, 90, 3, dgs_rgba(248, 192, 92, 255), lang == LANG_RU ? "НАСТРОЙКИ" : "SETTINGS");
    for (int i = 0; i < 6; ++i) {
        bool sel = (i == app->settings_cursor);
        int y = 190 + i * 64;
        dgs_renderer_rect_fill(r, 120, y - 8, 760, 48, sel ? dgs_rgba(165, 42, 68, 225) : dgs_rgba(30, 15, 24, 185));
        if (sel) dgs_renderer_rect_outline(r, 120, y - 8, 760, 48, 2, dgs_rgba(255, 212, 108, 255));
        dgs_renderer_text(r, 146, y + 6, 2, dgs_rgba(250, 240, 225, 255), lines[i]);
    }
    dgs_renderer_text(r, 120, 630, 2, dgs_rgba(185, 170, 165, 255),
        lang == LANG_RU ? "<-/->:Изменить  A:Подтвердить  B:Назад" : "<-/->:Adjust  A:Confirm  B:Back");
}

static void render_pause(DgsRenderer *r, const DgsApp *app) {
    Language lang = app->game.save.settings.language;
    const char *ru[4] = {"Продолжить", "Настройки", "В главное меню", "Выход"};
    const char *en[4] = {"Resume", "Settings", "Main Menu", "Exit"};
    dgs_renderer_rect_fill(r, 340, 140, 600, 420, dgs_rgba(16, 8, 16, 238));
    dgs_renderer_rect_outline(r, 340, 140, 600, 420, 3, dgs_rgba(248, 192, 92, 255));
    dgs_renderer_text_center(r, 640, 178, 3, dgs_rgba(248, 192, 92, 255), lang == LANG_RU ? "ПАУЗА" : "PAUSE");
    for (int i = 0; i < 4; ++i) {
        bool sel = (i == app->pause_cursor);
        int y = 260 + i * 64;
        if (sel) dgs_renderer_rect_fill(r, 400, y - 8, 480, 46, dgs_rgba(165, 42, 68, 230));
        dgs_renderer_text_center(r, 640, y + 6, 2, dgs_rgba(250, 240, 222, 255), lang == LANG_RU ? ru[i] : en[i]);
    }
}

static void render_result(DgsRenderer *r, const DgsApp *app) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    bool won = (g->last_outcome == ROUND_OUTCOME_PLAYER_WIN || g->last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
    dgs_renderer_rect_fill(r, 240, 150, 800, 410, dgs_rgba(18, 10, 18, 235));
    dgs_renderer_rect_outline(r, 240, 150, 800, 410, 3,
        won ? dgs_rgba(248, 200, 92, 255) : dgs_rgba(220, 68, 80, 255));

    dgs_renderer_text_center(r, 640, 200, 4,
        won ? dgs_rgba(255, 220, 105, 255) : dgs_rgba(240, 85, 98, 255),
        won ? (lang == LANG_RU ? "ПОБЕДА!" : "VICTORY!")
            : (lang == LANG_RU ? "ПОРАЖЕНИЕ" : "DEFEAT"));

    dgs_renderer_text_center(r, 640, 290, 2, dgs_rgba(248, 238, 220, 255), g->status_msg);
    char reward[96];
    snprintf(reward, sizeof(reward),
        lang == LANG_RU ? "Награда: +%d мон. | Свечи: %d/%d | Ур.%d"
                        : "Reward: +%d coins | Candles: %d/%d | Lv.%d",
        g->last_reward_coins, g->candles, g->max_candles, g->save.player_level);
    dgs_renderer_text_center(r, 640, 355, 2, dgs_rgba(225, 205, 165, 255), reward);

    dgs_renderer_text_center(r, 640, 465, 2, dgs_rgba(200, 185, 175, 255),
        lang == LANG_RU ? "A:Следующий раунд   B:Бар   +:Меню" : "A:Next Round   B:Bar Hub   +:Menu");
}

static void render_ending(DgsRenderer *r, const DgsApp *app) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    EndingId e = g->triggered_ending;
    dgs_renderer_rect_fill(r, 140, 120, 1000, 480, dgs_rgba(14, 6, 14, 245));
    dgs_renderer_rect_outline(r, 140, 120, 1000, 480, 3, dgs_rgba(248, 192, 92, 255));
    dgs_renderer_text_center(r, 640, 170, 2, dgs_rgba(225, 120, 140, 255), dgs_ending_kind(e, lang));
    dgs_renderer_text_center(r, 640, 225, 3, dgs_rgba(255, 214, 108, 255), dgs_ending_title(e, lang));
    dgs_renderer_text_center(r, 640, 325, 2, dgs_rgba(245, 236, 222, 255), dgs_ending_epilogue(e, lang));
    char cnt[64];
    snprintf(cnt, sizeof(cnt), lang == LANG_RU ? "Открыто концовок: %d / 11" : "Endings unlocked: %d / 11",
        dgs_game_unlocked_ending_count(g));
    dgs_renderer_text_center(r, 640, 420, 2, dgs_rgba(215, 190, 145, 255), cnt);
    dgs_renderer_text_center(r, 640, 520, 2, dgs_rgba(195, 180, 175, 255),
        lang == LANG_RU ? "Нажмите A / B для возврата в меню" : "Press A / B to return to menu");
}

void dgs_ui_render(DgsRenderer *r, const DgsApp *app) {
    float intox_ratio = app->game.player_limit > 0
        ? (float)app->game.player_intox / (float)app->game.player_limit
        : 0.0f;

    dgs_renderer_begin(r, dgs_rgba(14, 8, 14, 255));
    draw_bar_background(r, app->state_time, app->state == APP_STATE_GAMEPLAY ? intox_ratio : 0.0f);

    switch (app->state) {
        case APP_STATE_BOOT:
        case APP_STATE_LOADING:
            render_boot_or_loading(r, app);
            break;
        case APP_STATE_MAIN_MENU:
            render_main_menu(r, app);
            break;
        case APP_STATE_GAMEPLAY:
            render_gameplay(r, app);
            break;
        case APP_STATE_BAR_HUB:
            render_bar_hub(r, app);
            break;
        case APP_STATE_SETTINGS:
            render_settings(r, app);
            break;
        case APP_STATE_PAUSE:
            render_gameplay(r, app);
            render_pause(r, app);
            break;
        case APP_STATE_RESULT:
            render_gameplay(r, app);
            render_result(r, app);
            break;
        case APP_STATE_ENDING:
            render_ending(r, app);
            break;
        case APP_STATE_ERROR:
            dgs_renderer_text_center(r, 640, 280, 3, dgs_rgba(255, 92, 92, 255), "ERROR");
            dgs_renderer_text_center(r, 640, 350, 2, dgs_rgba(245, 235, 225, 255), app->error_msg);
            dgs_renderer_text_center(r, 640, 420, 2, dgs_rgba(200, 185, 175, 255), "Press A / + to exit");
            break;
        case APP_STATE_EXIT:
            break;
    }

    /* Compact FPS diagnostic badge in top-right corner */
    char fps[32];
    snprintf(fps, sizeof(fps), "%.0f FPS", app->diag.fps_avg);
    dgs_renderer_text(r, 1180, 692, 1, dgs_rgba(165, 150, 145, 170), fps);

    dgs_renderer_end(r);
}
