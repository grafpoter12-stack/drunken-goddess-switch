#include "ui_screens.h"
#include <math.h>
#include <stdio.h>

static void draw_gothic_panel(DgsRenderer *r, int x, int y, int w, int h, bool accent) {
    dgs_renderer_rect_fill(r, x, y, w, h, dgs_rgba(12, 6, 12, 195));
    dgs_renderer_rect_outline(r, x, y, w, h, 2,
        accent ? dgs_rgba(228, 178, 96, 255) : dgs_rgba(148, 86, 86, 210));
}

static void draw_fallback_bg(DgsRenderer *r, float t) {
    dgs_renderer_rect_fill(r, 0, 0, 1280, 440, dgs_rgba(22, 10, 20, 255));
    dgs_renderer_rect_fill(r, 0, 440, 1280, 280, dgs_rgba(36, 16, 16, 255));
    int flick = (int)(sinf(t * 7.5f) * 6.0f);
    dgs_renderer_circle_fill(r, 180, 160, 76 + flick, dgs_rgba(180, 62, 34, 28));
    dgs_renderer_circle_fill(r, 1100, 160, 76 - flick, dgs_rgba(180, 62, 34, 28));
}

static void draw_gauge(DgsRenderer *r, int x, int y, int w, int h, int val, int limit, DgsColor fill, const char *label) {
    char buf[64];
    float ratio = limit > 0 ? (float)val / (float)limit : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    dgs_renderer_rect_fill(r, x, y, w, h, dgs_rgba(10, 5, 10, 210));
    dgs_renderer_rect_fill(r, x + 3, y + 3, (int)((w - 6) * ratio), h - 6, fill);
    dgs_renderer_rect_outline(r, x, y, w, h, 2, dgs_rgba(218, 174, 110, 235));
    snprintf(buf, sizeof(buf), "%s: %d / %d", label, val, limit);
    dgs_renderer_text(r, x + 12, y + 5, 1, dgs_rgba(250, 242, 228, 255), buf);
}

static void draw_candle(DgsRenderer *r, int x, int y, bool lit, float t) {
    dgs_renderer_rect_fill(r, x, y, 14, 30, lit ? dgs_rgba(235, 220, 190, 255) : dgs_rgba(68, 58, 56, 200));
    if (lit) {
        int sway = (int)(sinf(t * 9.5f + (float)x) * 2.0f);
        dgs_renderer_circle_fill(r, x + 7 + sway, y - 9, 10, dgs_rgba(255, 162, 42, 110));
        dgs_renderer_circle_fill(r, x + 7 + sway, y - 7, 4, dgs_rgba(255, 238, 140, 255));
    }
}

static void draw_shot_glass(DgsRenderer *r, int x, int y, const ShotGlass *gl, int idx, bool selected, Language lang, float t) {
    if (gl->consumed) {
        dgs_renderer_rect_outline(r, x + 18, y + 54, 62, 46, 1, dgs_rgba(120, 90, 90, 120));
        dgs_renderer_text_center(r, x + 49, y + 66, 1, dgs_rgba(145, 120, 120, 170),
            lang == LANG_RU ? "пусто" : "empty");
        return;
    }

    int bob = selected ? (int)(sinf(t * 6.5f) * 5.0f) : 0;
    int gy = y + bob;

    if (selected) {
        dgs_renderer_rect_fill(r, x + 6, gy - 6, 86, 112, dgs_rgba(248, 194, 88, 52));
        dgs_renderer_rect_outline(r, x + 6, gy - 6, 86, 112, 2, dgs_rgba(255, 218, 116, 255));
    }

    /* Sleek translucent glass over real bar foreground */
    dgs_renderer_rect_fill(r, x + 16, gy + 14, 66, 82, dgs_rgba(20, 16, 24, 150));
    DgsColor liq = dgs_rgba(175, 58, 86, 205);
    if (gl->revealed) {
        if (gl->abv == 0) liq = dgs_rgba(78, 180, 238, 225);
        else if (gl->abv <= 25) liq = dgs_rgba(232, 184, 72, 225);
        else if (gl->abv <= 40) liq = dgs_rgba(232, 108, 48, 235);
        else liq = dgs_rgba(220, 26, 68, 245);
    }
    dgs_renderer_rect_fill(r, x + 20, gy + 38, 58, 54, liq);
    dgs_renderer_rect_outline(r, x + 16, gy + 14, 66, 82, 2, dgs_rgba(238, 228, 215, 230));

    char num[16];
    snprintf(num, sizeof(num), "#%d", idx + 1);
    dgs_renderer_text_center(r, x + 49, gy - 2, 1, dgs_rgba(248, 232, 200, 255), num);

    if (gl->revealed) {
        char abv[16];
        snprintf(abv, sizeof(abv), "%d%%", gl->abv);
        dgs_renderer_text_center(r, x + 49, gy + 54, 2, dgs_rgba(255, 255, 255, 255), abv);
    } else {
        dgs_renderer_text_center(r, x + 49, gy + 48, 2, dgs_rgba(255, 238, 224, 230), "?");
    }
}

static void render_opening(DgsRenderer *r, const DgsApp *app) {
    Language lang = app->game.save.settings.language;
    dgs_renderer_vignette_bottom(r, 620, 100, 180);
    dgs_renderer_text_center(r, 640, 676, 1, dgs_rgba(235, 215, 190, 220),
        lang == LANG_RU ? "[A / B / +] Пропустить заставку" : "[A / B / +] Skip Opening");
}

static void render_main_menu(DgsRenderer *r, const DgsApp *app) {
    Language lang = app->game.save.settings.language;
    const char *items_ru[6] = {
        "Новая игра",
        "Продолжить",
        "Таверна Pandemonium",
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

    dgs_renderer_vignette_bottom(r, 420, 300, 210);
    dgs_renderer_text(r, 76, 56, 4, dgs_rgba(252, 200, 108, 255),
        lang == LANG_RU ? "Пьяная Богиня" : "Drunken Goddess");
    dgs_renderer_text(r, 80, 114, 2, dgs_rgba(238, 138, 152, 240),
        "Reflux  |  Pukey Goddess Shot Trick  (Switch v" DGS_APP_VERSION ")");

    for (int i = 0; i < 6; ++i) {
        bool sel = (i == app->menu_cursor);
        int y = 200 + i * 62;
        if (sel) {
            dgs_renderer_rect_fill(r, 72, y - 6, 420, 48, dgs_rgba(148, 24, 52, 225));
            dgs_renderer_rect_outline(r, 72, y - 6, 420, 48, 2, dgs_rgba(252, 210, 114, 255));
        } else {
            dgs_renderer_rect_fill(r, 72, y - 6, 420, 48, dgs_rgba(12, 6, 12, 175));
            dgs_renderer_rect_outline(r, 72, y - 6, 420, 48, 1, dgs_rgba(130, 74, 78, 160));
        }
        dgs_renderer_text(r, 98, y + 6, 2,
            sel ? dgs_rgba(255, 248, 228, 255) : dgs_rgba(222, 208, 198, 240),
            lang == LANG_RU ? items_ru[i] : items_en[i]);
    }

    char info[128];
    snprintf(info, sizeof(info),
        lang == LANG_RU ? "Ур.%d  |  Монеты: %d  |  Концовки: %d / 11"
                        : "Lv.%d  |  Coins: %d  |  Endings: %d / 11",
        app->game.save.player_level, app->game.save.coins, dgs_game_unlocked_ending_count(&app->game));
    dgs_renderer_text(r, 76, 616, 2, dgs_rgba(240, 212, 160, 255), info);
    dgs_renderer_text(r, 76, 666, 1, dgs_rgba(205, 190, 185, 230),
        lang == LANG_RU ? "A: Выбор   X: RU/EN   Y: Звук   +: Выход"
                        : "A: Select   X: RU/EN   Y: Mute   +: Quit");
}

static void render_gameplay(DgsRenderer *r, const DgsApp *app) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    char hdr[160];

    /* Translucent bottom vignette so Femme Soule shines in the center! */
    dgs_renderer_vignette_bottom(r, 390, 330, 232);

    /* Minimal top HUD strip */
    draw_gothic_panel(r, 20, 14, 1240, 56, false);
    if (g->mode_99_showdowns) {
        snprintf(hdr, sizeof(hdr),
            lang == LANG_RU ? "99 ПОЕДИНКОВ: %d/99   |   Раунд %d   |   Монеты: %d   |   %s"
                            : "99 SHOWDOWNS: %d/99   |   Round %d   |   Coins: %d   |   %s",
            g->showdown_99_progress, g->round_number, g->save.coins, dgs_rule_name(g->active_rule, lang));
    } else {
        snprintf(hdr, sizeof(hdr),
            lang == LANG_RU ? "Сюжет %d   |   Раунд %d   |   Ур.%d   |   Монеты: %d   |   Правило: %s"
                            : "Story %d   |   Round %d   |   Lv.%d   |   Coins: %d   |   Rule: %s",
            g->save.story_level, g->round_number, g->save.player_level, g->save.coins,
            dgs_rule_name(g->active_rule, lang));
    }
    dgs_renderer_text(r, 38, 28, 2, dgs_rgba(248, 224, 174, 255), hdr);

    /* Candles (lives) top-right */
    for (int i = 0; i < g->max_candles; ++i) {
        draw_candle(r, 1148 + i * 32, 28, i < g->candles, app->state_time);
    }

    /* Compact side intoxication gauges leaving center Femme completely unobstructed! */
    float p_ratio = g->player_limit > 0 ? (float)g->player_intox / (float)g->player_limit : 0.0f;
    draw_gauge(r, 28, 82, 320, 32, g->player_intox, g->player_limit,
        p_ratio > 0.7f ? dgs_rgba(220, 46, 52, 235) : dgs_rgba(68, 172, 108, 235),
        lang == LANG_RU ? "Игрок" : "Player");
    draw_gauge(r, 932, 82, 320, 32, g->femme_intox, g->femme_limit,
        dgs_rgba(218, 52, 128, 235), "Femme");

    if (g->blessing_active) {
        dgs_renderer_text_center(r, 640, 84, 2, dgs_rgba(255, 214, 88, 255),
            lang == LANG_RU ? "★ БЛАГОСЛОВЕНИЕ x2 ★" : "★ BLESSING x2 ★");
    }

    /* Foreground shot-glass bar */
    int total_w = g->glass_count * 116;
    int start_x = 640 - total_w / 2;
    for (int i = 0; i < g->glass_count; ++i) {
        draw_shot_glass(r, start_x + i * 116, 424, &g->glasses[i], i,
            g->player_turn && i == g->selected_glass, lang, app->state_time);
    }

    /* Subtitle / status banner */
    dgs_renderer_rect_fill(r, 110, 540, 1060, 38, dgs_rgba(10, 4, 10, 210));
    dgs_renderer_rect_outline(r, 110, 540, 1060, 38, 1, dgs_rgba(180, 130, 84, 200));
    dgs_renderer_text_center(r, 640, 548, 2, dgs_rgba(255, 240, 210, 255), g->status_msg);

    /* Sleek card dock */
    const char *keys[CARD_COUNT] = {"X", "Y", "L", "R", "ZR"};
    for (int i = 0; i < CARD_COUNT; ++i) {
        int cx = 54 + i * 238;
        int cy = 592;
        bool avail = (i == CARD_RULE_SHIFT) ? (g->save.coins >= DGS_RULE_SHIFT_COST) : (g->card_charges[i] > 0);
        dgs_renderer_rect_fill(r, cx, cy, 224, 68,
            avail ? dgs_rgba(44, 16, 30, 225) : dgs_rgba(18, 12, 16, 175));
        dgs_renderer_rect_outline(r, cx, cy, 224, 68, avail ? 2 : 1,
            avail ? dgs_rgba(228, 178, 102, 240) : dgs_rgba(88, 72, 76, 150));

        char line1[64], line2[48];
        snprintf(line1, sizeof(line1), "[%s] %s", keys[i], dgs_card_name((CardId)i, lang));
        dgs_renderer_text(r, cx + 12, cy + 10, 1,
            avail ? dgs_rgba(252, 238, 205, 255) : dgs_rgba(135, 120, 120, 190), line1);
        if (i == CARD_RULE_SHIFT) snprintf(line2, sizeof(line2), "%d %s", DGS_RULE_SHIFT_COST, lang == LANG_RU ? "мон." : "coins");
        else snprintf(line2, sizeof(line2), "x%d", g->card_charges[i]);
        dgs_renderer_text(r, cx + 12, cy + 36, 1, dgs_rgba(218, 188, 132, 255), line2);
    }

    dgs_renderer_text_center(r, 640, 678, 1, dgs_rgba(205, 190, 182, 230),
        lang == LANG_RU ? "←/→: Бокал   A: Выпить   Touch: Выбрать бокал   +: Пауза   −: Звук"
                        : "←/→: Glass   A: Drink   Touch: Pick Glass   +: Pause   −: Mute");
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

    dgs_renderer_vignette_bottom(r, 200, 520, 190);
    dgs_renderer_text(r, 80, 48, 3, dgs_rgba(252, 200, 108, 255),
        lang == LANG_RU ? "Таверна Пандемониум" : "Pandemonium Tavern");

    char stats[200];
    snprintf(stats, sizeof(stats),
        lang == LANG_RU
            ? "Монеты: %d   Ключи: [%cS %cG]   Души: S:%d G:%d C:%d   Картины: %d/3   Концовки: %d/11"
            : "Coins: %d   Keys: [%cS %cG]   Souls: S:%d G:%d C:%d   Paintings: %d/3   Endings: %d/11",
        g->save.coins,
        g->save.has_silver_key ? '+' : '-',
        g->save.has_golden_key ? '+' : '-',
        g->save.silver_souls, g->save.golden_souls, g->save.cursed_souls,
        g->save.painting_progress, dgs_game_unlocked_ending_count(g));
    dgs_renderer_text(r, 80, 104, 2, dgs_rgba(240, 224, 196, 255), stats);

    for (int i = 0; i < 7; ++i) {
        bool sel = (i == app->hub_cursor);
        int y = 166 + i * 60;
        if (sel) {
            dgs_renderer_rect_fill(r, 80, y - 6, 620, 48, dgs_rgba(148, 24, 52, 225));
            dgs_renderer_rect_outline(r, 80, y - 6, 620, 48, 2, dgs_rgba(252, 210, 114, 255));
        } else {
            dgs_renderer_rect_fill(r, 80, y - 6, 620, 48, dgs_rgba(14, 7, 14, 185));
            dgs_renderer_rect_outline(r, 80, y - 6, 620, 48, 1, dgs_rgba(130, 74, 78, 150));
        }
        dgs_renderer_text(r, 106, y + 6, 2, dgs_rgba(252, 242, 226, 255), lang == LANG_RU ? ru[i] : en[i]);
    }

    draw_gothic_panel(r, 80, 608, 1120, 48, false);
    dgs_renderer_text_center(r, 640, 619, 2, dgs_rgba(255, 228, 175, 255), g->status_msg);
}

static void render_settings(DgsRenderer *r, const DgsApp *app) {
    const UserSettings *s = &app->game.save.settings;
    Language lang = s->language;
    char lines[6][96];
    snprintf(lines[0], sizeof(lines[0]), "%s: %s", lang == LANG_RU ? "Язык" : "Language", lang == LANG_RU ? "Русский" : "English");
    snprintf(lines[1], sizeof(lines[1]), "%s: %d%%", lang == LANG_RU ? "Громкость музыки" : "Music Volume", s->bgm_volume);
    snprintf(lines[2], sizeof(lines[2]), "%s: %d%%", lang == LANG_RU ? "Громкость эффектов" : "SFX Volume", s->sfx_volume);
    snprintf(lines[3], sizeof(lines[3]), "%s: %s", lang == LANG_RU ? "Без звука (Mute)" : "Mute Audio", s->muted ? "ON" : "OFF");
    snprintf(lines[4], sizeof(lines[4]), "%s",
        app->reset_confirm_armed
            ? (lang == LANG_RU ? "НАЖМИТЕ A ЕЩЁ РАЗ ДЛЯ СБРОСА!" : "PRESS A AGAIN TO CONFIRM RESET!")
            : (lang == LANG_RU ? "Сбросить сохранение" : "Reset Save Data"));
    snprintf(lines[5], sizeof(lines[5]), "%s", lang == LANG_RU ? "Назад" : "Back");

    dgs_renderer_vignette_bottom(r, 120, 600, 175);
    dgs_renderer_text(r, 110, 74, 3, dgs_rgba(252, 200, 108, 255), lang == LANG_RU ? "Настройки" : "Settings");
    for (int i = 0; i < 6; ++i) {
        bool sel = (i == app->settings_cursor);
        int y = 176 + i * 66;
        dgs_renderer_rect_fill(r, 110, y - 6, 700, 50,
            sel ? dgs_rgba(148, 24, 52, 225) : dgs_rgba(16, 8, 16, 190));
        dgs_renderer_rect_outline(r, 110, y - 6, 700, 50, sel ? 2 : 1,
            sel ? dgs_rgba(252, 210, 114, 255) : dgs_rgba(130, 74, 78, 160));
        dgs_renderer_text(r, 138, y + 6, 2, dgs_rgba(252, 242, 228, 255), lines[i]);
    }
    dgs_renderer_text(r, 110, 636, 1, dgs_rgba(205, 190, 185, 230),
        lang == LANG_RU ? "←/→: Изменить   A: Подтвердить   B: Назад" : "←/→: Adjust   A: Confirm   B: Back");
}

static void render_pause(DgsRenderer *r, const DgsApp *app) {
    Language lang = app->game.save.settings.language;
    const char *ru[4] = {"Продолжить", "Настройки", "В главное меню", "Выход"};
    const char *en[4] = {"Resume", "Settings", "Main Menu", "Exit"};
    dgs_renderer_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(6, 2, 6, 130));
    draw_gothic_panel(r, 340, 145, 600, 420, true);
    dgs_renderer_text_center(r, 640, 182, 3, dgs_rgba(252, 200, 108, 255), lang == LANG_RU ? "ПАУЗА" : "PAUSE");
    for (int i = 0; i < 4; ++i) {
        bool sel = (i == app->pause_cursor);
        int y = 264 + i * 64;
        if (sel) {
            dgs_renderer_rect_fill(r, 396, y - 6, 488, 46, dgs_rgba(148, 24, 52, 230));
            dgs_renderer_rect_outline(r, 396, y - 6, 488, 46, 2, dgs_rgba(252, 210, 114, 255));
        }
        dgs_renderer_text_center(r, 640, y + 6, 2, dgs_rgba(252, 242, 226, 255), lang == LANG_RU ? ru[i] : en[i]);
    }
}

static void render_result(DgsRenderer *r, const DgsApp *app) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    bool won = (g->last_outcome == ROUND_OUTCOME_PLAYER_WIN || g->last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL);
    dgs_renderer_vignette_bottom(r, 380, 340, 235);
    draw_gothic_panel(r, 220, 420, 840, 240, won);

    dgs_renderer_text_center(r, 640, 444, 3,
        won ? dgs_rgba(255, 220, 112, 255) : dgs_rgba(244, 82, 98, 255),
        won ? (lang == LANG_RU ? "ПОБЕДА!" : "VICTORY!") : (lang == LANG_RU ? "ПОРАЖЕНИЕ" : "DEFEAT"));
    dgs_renderer_text_center(r, 640, 504, 2, dgs_rgba(250, 240, 222, 255), g->status_msg);
    char reward[96];
    snprintf(reward, sizeof(reward),
        lang == LANG_RU ? "Награда: +%d мон.   |   Свечи: %d/%d   |   Ур.%d"
                        : "Reward: +%d coins   |   Candles: %d/%d   |   Lv.%d",
        g->last_reward_coins, g->candles, g->max_candles, g->save.player_level);
    dgs_renderer_text_center(r, 640, 550, 2, dgs_rgba(232, 208, 160, 255), reward);
    dgs_renderer_text_center(r, 640, 614, 1, dgs_rgba(210, 195, 186, 235),
        lang == LANG_RU ? "A: Следующий раунд     B: Таверна     +: Меню"
                        : "A: Next Round     B: Tavern     +: Menu");
}

static void render_ending(DgsRenderer *r, const DgsApp *app) {
    const GameSession *g = &app->game;
    Language lang = g->save.settings.language;
    EndingId e = g->triggered_ending;
    dgs_renderer_vignette_bottom(r, 340, 380, 240);
    draw_gothic_panel(r, 120, 380, 1040, 286, true);
    dgs_renderer_text_center(r, 640, 404, 1, dgs_rgba(232, 128, 146, 255), dgs_ending_kind(e, lang));
    dgs_renderer_text_center(r, 640, 434, 3, dgs_rgba(255, 214, 108, 255), dgs_ending_title(e, lang));
    dgs_renderer_text_center(r, 640, 498, 2, dgs_rgba(248, 238, 224, 255), dgs_ending_epilogue(e, lang));
    char cnt[64];
    snprintf(cnt, sizeof(cnt), lang == LANG_RU ? "Открыто концовок: %d / 11" : "Endings unlocked: %d / 11",
        dgs_game_unlocked_ending_count(g));
    dgs_renderer_text_center(r, 640, 560, 2, dgs_rgba(222, 196, 148, 255), cnt);
    dgs_renderer_text_center(r, 640, 622, 1, dgs_rgba(205, 190, 185, 230),
        lang == LANG_RU ? "Нажмите A / B для возврата в меню" : "Press A / B to return to menu");
}

void dgs_ui_render(DgsRenderer *r, const DgsApp *app, const DgsFxState *fx, bool video_active, bool show_opening) {
    if (!video_active) {
        draw_fallback_bg(r, app->state_time);
    }

    if (show_opening) {
        render_opening(r, app);
        if (fx && fx->dip_alpha > 0.01f) {
            dgs_renderer_rect_fill(r, 0, 0, 1280, 720, dgs_rgba(8, 3, 8, (uint8_t)(fx->dip_alpha * 255.0f)));
        }
        return;
    }

    /* Pulsing crimson intoxication vignette during gameplay */
    if (app->state == APP_STATE_GAMEPLAY && app->game.player_limit > 0) {
        float ratio = (float)app->game.player_intox / (float)app->game.player_limit;
        if (ratio > 0.40f) {
            float pulse = 0.65f + 0.35f * sinf(app->state_time * (2.5f + ratio * 6.0f));
            uint8_t edge_a = (uint8_t)((ratio - 0.40f) * 165.0f * pulse);
            if (edge_a > 120) edge_a = 120;
            dgs_renderer_rect_fill(r, 0, 0, 1280, 38, dgs_rgba(145, 10, 26, edge_a));
            dgs_renderer_rect_fill(r, 0, 682, 1280, 38, dgs_rgba(145, 10, 26, edge_a));
            dgs_renderer_rect_fill(r, 0, 0, 42, 720, dgs_rgba(145, 10, 26, edge_a));
            dgs_renderer_rect_fill(r, 1238, 0, 42, 720, dgs_rgba(145, 10, 26, edge_a));
        }
    }

    switch (app->state) {
        case APP_STATE_BOOT:
        case APP_STATE_LOADING:
            dgs_renderer_text_center(r, 640, 290, 4, dgs_rgba(252, 200, 108, 255), "Drunken Goddess");
            dgs_renderer_text_center(r, 640, 360, 2, dgs_rgba(235, 180, 165, 255), app->resources.status_msg);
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
            draw_gothic_panel(r, 240, 220, 800, 260, true);
            dgs_renderer_text_center(r, 640, 270, 3, dgs_rgba(255, 92, 92, 255), "ERROR");
            dgs_renderer_text_center(r, 640, 338, 2, dgs_rgba(245, 235, 225, 255), app->error_msg);
            dgs_renderer_text_center(r, 640, 412, 1, dgs_rgba(200, 185, 175, 255), "Press A / + to exit");
            break;
        case APP_STATE_EXIT:
            break;
    }

    /* Floating action popup (e.g. +40%, OVERKILL!, CHECK: 12%) */
    if (fx && fx->popup_time > 0.0f && fx->popup_text[0]) {
        int rise = (int)((1.2f - fx->popup_time) * 48.0f);
        if (rise < 0) rise = 0;
        uint8_t pa = fx->popup_time < 0.35f ? (uint8_t)((fx->popup_time / 0.35f) * 255.0f) : 255;
        DgsColor pc = dgs_rgba(fx->popup_color.r, fx->popup_color.g, fx->popup_color.b, pa);
        dgs_renderer_text_center(r, 640, 250 - rise, 3, pc, fx->popup_text);
    }

    /* Smooth clip transition dip & impact flash */
    if (fx && fx->flash_alpha > 0.01f) {
        dgs_renderer_rect_fill(r, 0, 0, 1280, 720,
            dgs_rgba(fx->flash_color.r, fx->flash_color.g, fx->flash_color.b, (uint8_t)(fx->flash_alpha * 185.0f)));
    }
    if (fx && fx->dip_alpha > 0.01f) {
        dgs_renderer_rect_fill(r, 0, 0, 1280, 720,
            dgs_rgba(8, 3, 8, (uint8_t)(fx->dip_alpha * 220.0f)));
    }

    char fps[32];
    snprintf(fps, sizeof(fps), "%.0f FPS", app->diag.fps_avg);
    dgs_renderer_text(r, 1188, 690, 1, dgs_rgba(195, 180, 172, 165), fps);
}
