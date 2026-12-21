#include "game_state.h"
#include "../save/save.h"
#include <stdio.h>
#include <string.h>

static void set_msg(GameSession *g, const char *ru, const char *en) {
    const char *src = (g->save.settings.language == LANG_RU) ? ru : en;
    snprintf(g->status_msg, sizeof(g->status_msg), "%s", src);
}

static void unlock_ending(GameSession *g, EndingId e) {
    if ((int)e >= 0 && e < DGS_MAX_ENDINGS) {
        g->save.unlocked_endings_mask |= (uint16_t)(1u << (unsigned)e);
        if (e == ENDING_PARADISE_LOST) {
            g->save.showdowns_99_unlocked = 1;
        }
    }
    g->triggered_ending = e;
}

int dgs_game_calc_player_limit(const GameSession *g) {
    int base = 100 + (g->save.player_level - 1) * 3;
    if (g->active_rule == RULE_HIGH_STAKES) base -= 15;
    if (base < 60) base = 60;
    return base;
}

int dgs_game_calc_max_candles(const GameSession *g) {
    if (g->save.player_level >= 10) return 3;
    if (g->save.player_level >= 4) return 2;
    return 1;
}

int dgs_game_calc_effective_abv(const GameSession *g, int raw_abv) {
    int eff = raw_abv;
    if (g->active_rule == RULE_DOUBLE_DOWN) {
        eff = (eff * 3 + 1) / 2;
    }
    if (g->blessing_active) {
        eff *= 2;
    }
    return eff;
}

int dgs_game_remaining_glasses(const GameSession *g) {
    int cnt = 0;
    for (int i = 0; i < g->glass_count; ++i) {
        if (!g->glasses[i].consumed) cnt++;
    }
    return cnt;
}

int dgs_game_unlocked_ending_count(const GameSession *g) {
    int cnt = 0;
    for (int i = 0; i < DGS_MAX_ENDINGS; ++i) {
        if (g->save.unlocked_endings_mask & (1u << (unsigned)i)) cnt++;
    }
    return cnt;
}

static void add_xp(GameSession *g, int xp) {
    g->save.player_xp += xp;
    while (g->save.player_level < DGS_MAX_PLAYER_LEVEL &&
           g->save.player_xp >= g->save.player_level * 40) {
        g->save.player_xp -= g->save.player_level * 40;
        g->save.player_level++;
    }
}

static void deal_glasses(GameSession *g) {
    static const int abv_table[6] = {0, 12, 25, 40, 60, 80};
    int count = 4 + (g->round_number % 3); /* 4..6 */
    if (count > DGS_MAX_GLASSES) count = DGS_MAX_GLASSES;
    if (count < 3) count = 3;
    g->glass_count = count;

    for (int i = 0; i < count; ++i) {
        DrinkType dt;
        if (i == 0) {
            dt = DRINK_WATER; /* Always guarantee at least 1 safe glass */
        } else if (i == count - 1 && g->save.story_level >= 2) {
            dt = (DrinkType)dgs_rng_range(&g->rng, DRINK_ABSINTHE, DRINK_SPIRIT);
        } else {
            dt = (DrinkType)dgs_rng_range(&g->rng, DRINK_WATER, DRINK_ABSINTHE);
        }
        g->glasses[i].type = dt;
        g->glasses[i].abv = abv_table[(int)dt];
        g->glasses[i].consumed = false;
        g->glasses[i].revealed = false;
    }

    /* Fisher-Yates shuffle */
    for (int i = count - 1; i > 0; --i) {
        int j = dgs_rng_range(&g->rng, 0, i);
        ShotGlass tmp = g->glasses[i];
        g->glasses[i] = g->glasses[j];
        g->glasses[j] = tmp;
    }
    g->selected_glass = 0;
}

static void ensure_valid_glass_selection(GameSession *g) {
    if (g->glass_count <= 0) return;
    if (g->selected_glass < 0 || g->selected_glass >= g->glass_count) g->selected_glass = 0;
    if (!g->glasses[g->selected_glass].consumed) return;
    for (int i = 0; i < g->glass_count; ++i) {
        if (!g->glasses[i].consumed) {
            g->selected_glass = i;
            return;
        }
    }
}

void dgs_game_init(GameSession *g, const GameSaveData *save, uint32_t seed) {
    memset(g, 0, sizeof(*g));
    dgs_rng_seed(&g->rng, seed);
    if (save) g->save = *save;
    else dgs_save_defaults(&g->save);
    g->max_candles = dgs_game_calc_max_candles(g);
    g->candles = g->max_candles;
    g->triggered_ending = ENDING_NONE;
    g->active_rule = RULE_STANDARD;
    g->player_limit = dgs_game_calc_player_limit(g);
    g->femme_limit = 100;
    g->player_turn = true;
    set_msg(g, "Добро пожаловать в Пандемониум", "Welcome to Pandemonium");
}

void dgs_game_new_campaign(GameSession *g) {
    UserSettings keep_settings = g->save.settings;
    uint16_t keep_endings = g->save.unlocked_endings_mask;
    uint8_t keep_99 = g->save.showdowns_99_unlocked;
    uint8_t keep_99_wins = g->save.showdowns_99_wins;
    uint32_t keep_rounds = g->save.total_rounds_played;
    uint32_t keep_wins = g->save.total_wins;
    dgs_save_defaults(&g->save);
    g->save.settings = keep_settings;
    g->save.unlocked_endings_mask = keep_endings;
    g->save.showdowns_99_unlocked = keep_99;
    g->save.showdowns_99_wins = keep_99_wins;
    g->save.total_rounds_played = keep_rounds;
    g->save.total_wins = keep_wins;
    g->round_number = 0;
    g->showdown_99_progress = 0;
    g->max_candles = dgs_game_calc_max_candles(g);
    g->candles = g->max_candles;
    g->triggered_ending = ENDING_NONE;
    dgs_game_start_round(g, false);
}

void dgs_game_start_round(GameSession *g, bool is_99_mode) {
    g->mode_99_showdowns = is_99_mode;
    g->round_number++;
    g->player_intox = 0;
    g->femme_intox = 0;
    g->blessing_active = false;
    g->cool_off_uses_before_pick = 0;
    g->cool_off_total_in_match = 0;
    g->last_outcome = ROUND_OUTCOME_NONE;
    g->last_reward_coins = 0;
    g->last_abv_drunk = 0;
    g->last_was_femme_drink = false;
    g->triggered_ending = ENDING_NONE;
    g->player_turn = true;

    /* Femme rotates rules periodically */
    if (g->round_number == 1) {
        g->active_rule = RULE_STANDARD;
    } else if (g->round_number % 2 == 0) {
        g->active_rule = (RuleId)dgs_rng_range(&g->rng, 0, RULE_COUNT - 1);
    }

    g->max_candles = dgs_game_calc_max_candles(g);
    if (g->candles <= 0 || g->candles > g->max_candles) {
        g->candles = g->max_candles;
    }

    g->player_limit = dgs_game_calc_player_limit(g);
    g->femme_limit = is_99_mode
        ? 85 + (g->showdown_99_progress / 10) * 8
        : 90 + (g->save.story_level - 1) * 15;

    g->card_charges[CARD_CHECK] = 2;
    g->card_charges[CARD_BLESSING] = 1;
    g->card_charges[CARD_SWAP] = 1;
    g->card_charges[CARD_COOL_OFF] = 3;
    g->card_charges[CARD_RULE_SHIFT] = 1;

    deal_glasses(g);
    g->save.total_rounds_played++;
    set_msg(g, "Выберите бокал (A) или карту (X/Y/L/R)", "Pick a glass (A) or card (X/Y/L/R)");
}

bool dgs_game_select_glass_step(GameSession *g, int delta) {
    if (g->glass_count <= 0 || dgs_game_remaining_glasses(g) == 0) return false;
    int dir = delta >= 0 ? 1 : -1;
    int idx = g->selected_glass;
    for (int step = 0; step < g->glass_count; ++step) {
        idx = (idx + dir + g->glass_count) % g->glass_count;
        if (!g->glasses[idx].consumed) {
            g->selected_glass = idx;
            return true;
        }
    }
    return false;
}

bool dgs_game_use_card(GameSession *g, CardId card) {
    if (!g->player_turn || g->last_outcome != ROUND_OUTCOME_NONE) return false;
    if ((int)card < 0 || card >= CARD_COUNT) return false;

    if (card == CARD_RULE_SHIFT) {
        if (g->save.coins < DGS_RULE_SHIFT_COST) {
            set_msg(g, "Нужно 15 монет для смены правила", "Need 15 coins to shift rule");
            return false;
        }
        g->save.coins -= DGS_RULE_SHIFT_COST;
        g->active_rule = (RuleId)((g->active_rule + 1) % RULE_COUNT);
        g->player_limit = dgs_game_calc_player_limit(g);
        set_msg(g, "Правило изменено!", "Rule shifted!");
        return true;
    }

    if (g->card_charges[card] <= 0) {
        set_msg(g, "Заряд карты исчерпан", "No card charges left");
        return false;
    }

    switch (card) {
        case CARD_CHECK:
            if (g->active_rule == RULE_BLIND_POUR) {
                set_msg(g, "Слепой налив: Проверка запрещена!", "Blind Pour blocks Check!");
                return false;
            }
            ensure_valid_glass_selection(g);
            g->glasses[g->selected_glass].revealed = true;
            g->card_charges[CARD_CHECK]--;
            snprintf(g->status_msg, sizeof(g->status_msg),
                     g->save.settings.language == LANG_RU
                         ? "Бокал #%d: %d%% (%s)"
                         : "Glass #%d: %d%% (%s)",
                     g->selected_glass + 1,
                     g->glasses[g->selected_glass].abv,
                     dgs_drink_name(g->glasses[g->selected_glass].type, g->save.settings.language));
            return true;

        case CARD_BLESSING:
            if (g->blessing_active) {
                set_msg(g, "Благословение уже активно", "Blessing already active");
                return false;
            }
            g->blessing_active = true;
            g->card_charges[CARD_BLESSING]--;
            set_msg(g, "Благословение демона: след. глоток x2!", "Demon's Blessing: next drink x2!");
            return true;

        case CARD_SWAP:
            /* Pass turn to Femme so she drinks! */
            g->card_charges[CARD_SWAP]--;
            g->player_turn = false;
            set_msg(g, "Ход передан Фемме!", "Turn swapped to Femme!");
            return true;

        case CARD_COOL_OFF:
            g->card_charges[CARD_COOL_OFF]--;
            g->cool_off_uses_before_pick++;
            g->cool_off_total_in_match++;
            g->player_intox -= g->player_limit / 5;
            if (g->player_intox < 0) g->player_intox = 0;
            if (g->cool_off_uses_before_pick >= 3) {
                /* Documented Self-Pollution bad ending */
                g->last_outcome = ROUND_OUTCOME_PLAYER_LOSE;
                unlock_ending(g, ENDING_SELF_POLLUTION);
                set_msg(g, "3 охлаждения подряд! Самоотравление.", "3 Cool Offs in a row! Self-Pollution.");
                return true;
            }
            set_msg(g, "Вы освежились (-20% опьянения)", "Cooled off (-20% intox)");
            return true;

        default:
            return false;
    }
}

static void finish_player_win(GameSession *g, bool overkill) {
    g->last_outcome = overkill ? ROUND_OUTCOME_PLAYER_OVERKILL : ROUND_OUTCOME_PLAYER_WIN;
    int reward = overkill ? 35 : 20;
    if (g->active_rule == RULE_HIGH_STAKES) reward *= 2;
    g->save.coins += reward;
    g->last_reward_coins = reward;
    g->save.total_wins++;
    add_xp(g, overkill ? 65 : 40);

    if (g->mode_99_showdowns) {
        g->showdown_99_progress++;
        if (g->showdown_99_progress > g->save.showdowns_99_wins) {
            g->save.showdowns_99_wins = (uint8_t)g->showdown_99_progress;
        }
        if (g->showdown_99_progress >= DGS_SHOWDOWN_99_TARGET) {
            unlock_ending(g, ENDING_TOAST_TO_HELL);
        }
        set_msg(g, overkill ? "OVERKILL! Поединок выигран!" : "Победа в поединке!",
                   overkill ? "OVERKILL! Showdown won!" : "Showdown won!");
        return;
    }

    /* Story progression */
    if (g->save.story_level == 1) {
        g->save.has_silver_key = 1;
        g->save.story_level = 2;
    } else if (g->save.story_level == 2) {
        g->save.has_golden_key = 1;
        g->save.story_level = 3;
    } else if (g->save.story_level == 3) {
        g->save.story3_wins++;
        if (g->save.cursed_souls >= 3) {
            unlock_ending(g, ENDING_HELL_WITHIN);
        } else if (overkill && g->save.femme_nights >= 3) {
            unlock_ending(g, ENDING_LUSSURIA);
        }
    }

    if (overkill) {
        set_msg(g, "OVERKILL! Фемме пролила душу! +Бонус", "OVERKILL! Femme spilled her soul!");
    } else {
        set_msg(g, "Победа! Фемме сдалась!", "Victory! Femme gave in!");
    }
}

static void finish_player_loss(GameSession *g, bool exact_hit) {
    g->last_outcome = exact_hit ? ROUND_OUTCOME_EXACT_LIMIT_LOSS : ROUND_OUTCOME_PLAYER_LOSE;
    if (g->candles > 0) g->candles--;

    if (g->candles == 0) {
        if (g->cool_off_total_in_match >= 2 && g->player_intox >= g->player_limit) {
            unlock_ending(g, ENDING_COCYTUS);
        } else if (g->save.story_level == 3 && g->save.story3_wins >= 2) {
            unlock_ending(g, ENDING_DARLING_DIED);
        } else {
            unlock_ending(g, ENDING_PERDITION);
        }
        set_msg(g, "Все свечи погасли... Погибель.", "All candles out... Perdition.");
    } else {
        set_msg(g, "Поражение! -1 свеча. Возврат в таверну.", "Defeat! -1 candle. Back to tavern.");
    }
}

bool dgs_game_drink_selected(GameSession *g) {
    if (!g->player_turn || g->last_outcome != ROUND_OUTCOME_NONE) return false;
    if (dgs_game_remaining_glasses(g) == 0) deal_glasses(g);
    ensure_valid_glass_selection(g);

    ShotGlass *gl = &g->glasses[g->selected_glass];
    gl->consumed = true;
    gl->revealed = true;
    g->cool_off_uses_before_pick = 0;

    int eff = dgs_game_calc_effective_abv(g, gl->abv);
    g->blessing_active = false;
    g->player_intox += eff;
    g->last_abv_drunk = eff;
    g->last_was_femme_drink = false;
    add_xp(g, eff / 4 + 5);

    if (g->player_intox >= g->player_limit) {
        finish_player_loss(g, g->player_intox == g->player_limit);
        return true;
    }

    if (dgs_game_remaining_glasses(g) == 0) {
        deal_glasses(g);
    } else {
        ensure_valid_glass_selection(g);
    }

    if (g->active_rule == RULE_MIRROR_TOAST && gl->abv == 0) {
        set_msg(g, "Зеркальный тост: вода — ход остаётся у вас!", "Mirror Toast: water keeps your turn!");
    } else {
        g->player_turn = false;
        snprintf(g->status_msg, sizeof(g->status_msg),
                 g->save.settings.language == LANG_RU
                     ? "Вы выпили +%d%%. Ход Фемме!"
                     : "You drank +%d%%. Femme's turn!",
                 eff);
    }
    return true;
}

bool dgs_game_femme_take_turn(GameSession *g) {
    if (g->player_turn || g->last_outcome != ROUND_OUTCOME_NONE) return false;
    if (dgs_game_remaining_glasses(g) == 0) deal_glasses(g);

    /* Simple tactical AI: if a revealed glass is safe (0-12%), pick it; else random unconsumed */
    int pick = -1;
    for (int i = 0; i < g->glass_count; ++i) {
        if (!g->glasses[i].consumed && g->glasses[i].revealed && g->glasses[i].abv <= 12) {
            pick = i;
            break;
        }
    }
    if (pick < 0) {
        int tries = 0;
        while (tries++ < 32) {
            int cand = dgs_rng_range(&g->rng, 0, g->glass_count - 1);
            if (!g->glasses[cand].consumed) {
                pick = cand;
                break;
            }
        }
    }
    if (pick < 0) {
        for (int i = 0; i < g->glass_count; ++i) {
            if (!g->glasses[i].consumed) { pick = i; break; }
        }
    }
    if (pick < 0) return false;

    ShotGlass *gl = &g->glasses[pick];
    gl->consumed = true;
    gl->revealed = true;
    int eff = dgs_game_calc_effective_abv(g, gl->abv);
    g->blessing_active = false;
    g->femme_intox += eff;
    g->last_abv_drunk = eff;
    g->last_was_femme_drink = true;

    if (g->femme_intox >= g->femme_limit) {
        finish_player_win(g, g->femme_intox >= g->femme_limit + DGS_OVERKILL_MARGIN);
        return true;
    }

    if (dgs_game_remaining_glasses(g) == 0) deal_glasses(g);
    ensure_valid_glass_selection(g);

    if (g->active_rule == RULE_MIRROR_TOAST && gl->abv == 0) {
        snprintf(g->status_msg, sizeof(g->status_msg),
                 g->save.settings.language == LANG_RU
                     ? "Фемме выпила воду и ходит снова!"
                     : "Femme drank water and goes again!");
    } else {
        g->player_turn = true;
        snprintf(g->status_msg, sizeof(g->status_msg),
                 g->save.settings.language == LANG_RU
                     ? "Фемме выпила +%d%%. Ваш ход!"
                     : "Femme drank +%d%%. Your turn!",
                 eff);
    }
    return true;
}

bool dgs_game_buy_soul(GameSession *g, int soul_kind) {
    if (g->save.coins < DGS_SOUL_COST) {
        set_msg(g, "Недостаточно монет (нужно 25)", "Not enough coins (need 25)");
        return false;
    }
    g->save.coins -= DGS_SOUL_COST;
    if (soul_kind == 0) {
        g->save.silver_souls++;
        set_msg(g, "Серебряная душа поглощена", "Silver Soul swallowed");
    } else if (soul_kind == 1) {
        g->save.golden_souls++;
        set_msg(g, "Золотая душа поглощена", "Golden Soul swallowed");
    } else {
        g->save.cursed_souls++;
        g->save.femme_nights++;
        set_msg(g, "Проклятая душа поглощена...", "Cursed Soul swallowed...");
    }
    return true;
}

bool dgs_game_inspect_painting(GameSession *g, int painting_idx) {
    if (painting_idx < 0 || painting_idx > 2) return false;
    if (painting_idx == g->save.painting_progress) {
        g->save.painting_progress++;
        if (g->save.painting_progress > 3) g->save.painting_progress = 3;
        set_msg(g, "Картина откликнулась золотым светом!", "The painting hums with golden light!");
        return true;
    }
    if (g->save.cursed_souls > 0) {
        unlock_ending(g, ENDING_PANDORAS_BOX);
        set_msg(g, "Ящик Пандоры открыт!", "Pandora's Box opened!");
        return true;
    }
    g->save.painting_progress = 0;
    set_msg(g, "Неверный порядок картин. Сброс.", "Wrong painting order. Reset.");
    return false;
}

EndingId dgs_game_enter_femme_room(GameSession *g) {
    if (g->save.cursed_souls >= 3) {
        unlock_ending(g, ENDING_HELL_WITHIN);
        return ENDING_HELL_WITHIN;
    }
    if (g->save.has_silver_key && g->save.has_golden_key) {
        if (g->save.painting_progress >= 3 && g->save.cursed_souls == 0 && g->save.golden_souls > 0) {
            unlock_ending(g, ENDING_PARADISE_LOST);
            return ENDING_PARADISE_LOST;
        }
        if (g->save.painting_progress >= 3 && g->save.cursed_souls == 0) {
            unlock_ending(g, ENDING_GODDESS_REGAINED);
            return ENDING_GODDESS_REGAINED;
        }
        if (g->save.story3_wins >= 3 && g->save.cursed_souls == 0) {
            unlock_ending(g, ENDING_RIVEDER_LE_STELLE);
            return ENDING_RIVEDER_LE_STELLE;
        }
    }
    if (g->save.femme_nights >= 3) {
        unlock_ending(g, ENDING_LUSSURIA);
        return ENDING_LUSSURIA;
    }
    set_msg(g, "Комната закрыта. Нужны ключи или 3 победы Lv3.", "Room locked. Need keys or Lv3 wins.");
    return ENDING_NONE;
}
