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
    /* Calibrated to UE5 DT_PlayerLevelStatus: Lv1=15 .. Lv20=34 */
    int lv = g->save.player_level;
    if (lv < 1) lv = 1;
    if (lv > DGS_MAX_PLAYER_LEVEL) lv = DGS_MAX_PLAYER_LEVEL;
    int base = 14 + lv;
    if (g->active_rule == RULE_HIGH_STAKES) base -= 3;
    if (base < 10) base = 10;
    return base;
}

int dgs_game_calc_max_candles(const GameSession *g) {
    /* UE5 DT_PlayerLevelStatus LP extra lives: Lv1-2=0 (+1 base=1), Lv3-5=+1 (2), Lv6-9=+2 (3), Lv10+=+3 (4) */
    if (g->save.player_level >= 10) return 4;
    if (g->save.player_level >= 6) return 3;
    if (g->save.player_level >= 3) return 2;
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

int dgs_game_xp_for_next_level(int player_level) {
    /* Exact Normal XP curve from UE5 DT_PlayerLevelStatus.json (Levels 1..19 -> next) */
    static const int xp_req[20] = {
        30, 33, 37, 41, 45, 50, 54, 59, 64, 69,
        75, 80, 86, 92, 98, 105, 111, 118, 125, 125
    };
    if (player_level < 1) player_level = 1;
    if (player_level > DGS_MAX_PLAYER_LEVEL) player_level = DGS_MAX_PLAYER_LEVEL;
    return xp_req[player_level - 1];
}

static void add_xp(GameSession *g, int xp) {
    g->save.player_xp += xp;
    while (g->save.player_level < DGS_MAX_PLAYER_LEVEL) {
        int req = dgs_game_xp_for_next_level(g->save.player_level);
        if (g->save.player_xp < req) break;
        g->save.player_xp -= req;
        g->save.player_level++;
    }
}

int dgs_drink_default_alcohol(DrinkType d) {
    static const int abv[DRINK_COUNT] = {
        -3, /* DRINK_WATER (Вода) */
         1, /* DRINK_LIGHT (Хеллмот) */
         1, /* DRINK_MEDIUM (Люцифабсент) */
         5, /* DRINK_STRONG (Хеллтекила) */
         5, /* DRINK_ABSINTHE (Сатаводка) */
         9, /* DRINK_SPIRIT (Хеллспиритус) */
         1, /* DRINK_BELPHEMEAD (Бельфемёд) */
         1, /* DRINK_ASMORETTO (Асморетто) */
         5, /* DRINK_MAMMOTREAU (Мамонтро) */
         5, /* DRINK_LEVIAVIT (Левиавит) */
         5, /* DRINK_BEELZEBOURBON (Вельзебурбон) */
         1  /* DRINK_ASTAQUILA (Астакила) */
    };
    if ((int)d < 0 || d >= DRINK_COUNT) return 1;
    return abv[(int)d];
}

const char *dgs_drink_bottle_texture(DrinkType d) {
    static const char *tex[DRINK_COUNT] = {
        "T_BOTTLE_I_01_Water_030",
        "T_BOTTLE_I_00_Hellmouth_010",
        "T_BOTTLE_I_01_Lucifabsinthe_050",
        "T_BOTTLE_I_00_Hellquila_020",
        "T_BOTTLE_I_01_Satavodka_080",
        "T_BOTTLE_I_01_Hellspiritus_040",
        "T_BOTTLE_I_01_Belphemead_060",
        "T_BOTTLE_I_01_Asmoretto_070",
        "T_BOTTLE_I_01_Mamontreau_090",
        "T_BOTTLE_I_01_Leviavit_100",
        "T_BOTTLE_I_01_Beelzebourbon_110",
        "T_BOTTLE_I_01_Astarquila_120"
    };
    if ((int)d < 0 || d >= DRINK_COUNT) return tex[1];
    return tex[(int)d];
}

const char *dgs_card_texture(CardId c) {
    static const char *tex[CARD_COUNT] = {
        "T_CARD_I_00_Check_010_LEVEL1",
        "T_CARD_I_01_Demonblessing_090_LEVEL1",
        "T_CARD_I_01_Resetshot_100_LEVEL1",
        "T_CARD_I_01_Cooldown_030_LEVEL1",
        "T_CARD_I_01_Madnessbell_060_LEVEL1",
        "T_CARD_I_00_Twohand_020_LEVEL1",
        "T_CARD_I_01_Breakthrough_080_LEVEL1",
        "T_CARD_I_01_Doping_110_LEVEL1",
        "T_CARD_I_01_Heavenhell_050_LEVEL1",
        "T_CARD_I_01_Pukeykiss_070_LEVEL1"
    };
    if ((int)c < 0 || c >= CARD_COUNT) return tex[0];
    return tex[(int)c];
}

static void compute_shelf_challenge_bonus(GameSession *g) {
    int base = 0;
    int special = 0;
    int a[3];
    for (int i = 0; i < 3; ++i) {
        a[i] = dgs_drink_default_alcohol(g->shelf_bottles[i]);
        if (a[i] > 0) base += a[i];
        if (g->shelf_bottles[i] == DRINK_SPIRIT || g->shelf_bottles[i] == DRINK_WATER ||
            g->shelf_bottles[i] == DRINK_ASTAQUILA) {
            special += 2;
        }
    }
    bool all_same = (a[0] == a[1] && a[1] == a[2]);
    bool two_same = (a[0] == a[1] || a[1] == a[2] || a[0] == a[2]);
    g->challenge_base_points = base;
    g->challenge_special_bonus = special;
    g->challenge_type_mult_x10 = all_same ? 20 : (two_same ? 15 : 10);
    g->challenge_total_bonus = (base * g->challenge_type_mult_x10) / 10 + special;
}

static void deal_shelf(GameSession *g) {
    for (int i = 0; i < 3; ++i) {
        if (g->save.story_level <= 1 && i < 2) {
            g->shelf_bottles[i] = (dgs_rng_range(&g->rng, 0, 1) == 0) ? DRINK_STRONG : DRINK_LIGHT;
        } else {
            g->shelf_bottles[i] = (DrinkType)dgs_rng_range(&g->rng, 0, DRINK_COUNT - 1);
        }
    }
    compute_shelf_challenge_bonus(g);
}

static void deal_glasses(GameSession *g) {
    /* Authentic UE5 3-glass simultaneous Russian roulette poured from the 3 hanging shelf bottles */
    g->glass_count = 3;
    for (int i = 0; i < 3; ++i) {
        DrinkType dt = g->shelf_bottles[i];
        if ((int)dt < 0 || (int)dt >= DRINK_COUNT) dt = DRINK_LIGHT;
        g->glasses[i].type = dt;
        g->glasses[i].abv = dgs_drink_default_alcohol(dt);
        g->glasses[i].consumed = false;
        g->glasses[i].revealed = false;
    }

    /* Fisher-Yates shuffle */
    for (int i = 2; i > 0; --i) {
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

void dgs_game_retry_preserve_progress(GameSession *g) {
    /* UE5 SYS_05BTN_TTL_080: Level, XP, and Coins carry over after Defeat / New Game */
    int keep_lv = g->save.player_level;
    int keep_xp = g->save.player_xp;
    int keep_coins = g->save.coins;
    dgs_game_new_campaign(g);
    g->save.player_level = keep_lv;
    g->save.player_xp = keep_xp;
    g->save.coins = keep_coins;
    g->max_candles = dgs_game_calc_max_candles(g);
    g->candles = g->max_candles;
    g->player_limit = dgs_game_calc_player_limit(g);
}

void dgs_game_start_round(GameSession *g, bool is_99_mode) {
    g->mode_99_showdowns = is_99_mode;
    g->round_number++;
    g->turn_number = 1;
    g->femme_drinks_in_round = 0;
    g->player_intox = g->drink_with_femme_bonus ? 1 : 0;
    g->femme_intox = g->drink_with_femme_bonus ? 1 : 0;
    g->drink_with_femme_bonus = false;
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
    if (is_99_mode) {
        g->femme_limit = 6 + g->showdown_99_progress * 3;
    } else {
        int round_step = (g->round_number - 1) % 3;
        if (g->save.story_level <= 1)      g->femme_limit = 6 + round_step * 6;    /* 6, 12, 18 */
        else if (g->save.story_level == 2) g->femme_limit = 36 + round_step * 6;   /* 36, 42, 48 */
        else if (g->save.story_level == 3) g->femme_limit = 66 + round_step * 6;   /* 66, 72, 78 */
        else                               g->femme_limit = 108 + round_step * 30; /* 108, 138, 168 */
    }

    g->card_charges[CARD_CHECK] = 2;
    g->card_charges[CARD_BLESSING] = 1;
    g->card_charges[CARD_SWAP] = 1;
    g->card_charges[CARD_COOL_OFF] = 3;
    g->card_charges[CARD_RULE_SHIFT] = 1;
    g->card_charges[CARD_DOUBLE_FIST] = 1;
    g->card_charges[CARD_BREAKTHROUGH] = 1;
    g->card_charges[CARD_DOPING] = 1;
    g->card_charges[CARD_HEAVEN_HELL] = 1;
    g->card_charges[CARD_PUKEY_KISS] = 1;

    g->shelf_reroll_cost = (g->save.story_level <= 1 && !is_99_mode) ? 0 : 20;
    g->battle_phase = BATTLE_PHASE_BOTTLE_DECK;
    g->prev_battle_phase = BATTLE_PHASE_BOTTLE_DECK;
    deal_shelf(g);
    deal_glasses(g);
    g->save.total_rounds_played++;
    set_msg(g, "Подберите бутылки ([Y] Замена / [A] Играть)", "Check bottles ([Y] Change / [A] Lock In)");
}

bool dgs_game_reroll_shelf(GameSession *g) {
    if (!g || g->battle_phase != BATTLE_PHASE_BOTTLE_DECK || g->last_outcome != ROUND_OUTCOME_NONE) {
        return false;
    }
    if (g->save.coins < g->shelf_reroll_cost) {
        set_msg(g, "Недостаточно монет для замены", "Not enough coins to reroll");
        return false;
    }
    g->save.coins -= g->shelf_reroll_cost;
    g->shelf_reroll_cost += 10; /* Observed live PC Lv1 escalation: 0 -> 10 -> 20 -> 30 */
    deal_shelf(g);
    deal_glasses(g);
    set_msg(g, "Полка обновлена! Нажмите [A] Играть", "Shelf rerolled! Press [A] Lock In");
    return true;
}

bool dgs_game_lock_in_shelf(GameSession *g) {
    if (!g || g->last_outcome != ROUND_OUTCOME_NONE) return false;
    if (g->battle_phase == BATTLE_PHASE_GLASS_SELECT) return true;
    g->battle_phase = BATTLE_PHASE_GLASS_SELECT;
    g->prev_battle_phase = BATTLE_PHASE_GLASS_SELECT;
    set_msg(g, "Выбирай: бокал [A] или Хмельной трюк", "Choose: glass [A] or Drunken Deception");
    return true;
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
    if (g->battle_phase == BATTLE_PHASE_BOTTLE_DECK) {
        g->battle_phase = BATTLE_PHASE_GLASS_SELECT;
    }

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
            g->player_intox -= (g->player_limit >= 20 ? g->player_limit / 5 : 4);
            if (g->player_intox < 0) g->player_intox = 0;
            if (g->cool_off_uses_before_pick >= 3) {
                /* Documented Self-Pollution bad ending */
                g->last_outcome = ROUND_OUTCOME_PLAYER_LOSE;
                unlock_ending(g, ENDING_SELF_POLLUTION);
                set_msg(g, "3 охлаждения подряд! Самоотравление.", "3 Cool Offs in a row! Self-Pollution.");
                return true;
            }
            set_msg(g, "Охлаждение (-опьянение)", "Cool Off (-intox)");
            return true;

        case CARD_BREAKTHROUGH:
            ensure_valid_glass_selection(g);
            g->glasses[g->selected_glass].consumed = true;
            g->glasses[g->selected_glass].revealed = true;
            g->card_charges[CARD_BREAKTHROUGH]--;
            ensure_valid_glass_selection(g);
            set_msg(g, "Прорыв! Рюмка разбита, выбор пропущен.", "Breakthrough! Shattered a glass.");
            return true;

        case CARD_HEAVEN_HELL:
            ensure_valid_glass_selection(g);
            if (dgs_rng_range(&g->rng, 0, 1) == 0) {
                g->glasses[g->selected_glass].type = DRINK_WATER;
                g->glasses[g->selected_glass].abv = dgs_drink_default_alcohol(DRINK_WATER);
            } else {
                g->glasses[g->selected_glass].type = DRINK_SPIRIT;
                g->glasses[g->selected_glass].abv = dgs_drink_default_alcohol(DRINK_SPIRIT);
            }
            g->glasses[g->selected_glass].revealed = true;
            g->card_charges[CARD_HEAVEN_HELL]--;
            set_msg(g, "Рай и ад: монета изменила напиток!", "Heaven or Hell: coin transformed glass!");
            return true;

        case CARD_DOPING:
            g->card_charges[CARD_DOPING]--;
            g->card_charges[CARD_COOL_OFF]++;
            set_msg(g, "Допинг: +1 заряд защиты/охлаждения!", "Doping: +1 endurance charge!");
            return true;

        case CARD_DOUBLE_FIST:
            g->card_charges[CARD_DOUBLE_FIST]--;
            set_msg(g, "Две руки: выберите рюмку!", "Double-Fist ready!");
            return true;

        case CARD_PUKEY_KISS:
            g->card_charges[CARD_PUKEY_KISS]--;
            g->player_turn = false;
            set_msg(g, "Рвотный поцелуй: прирост переходит Фамм!", "Pukey Kiss: intox transfers to Femme!");
            return true;

        default:
            return false;
    }
}

static void finish_player_win(GameSession *g, bool overkill) {
    g->last_outcome = overkill ? ROUND_OUTCOME_PLAYER_OVERKILL : ROUND_OUTCOME_PLAYER_WIN;
    int bonus = g->challenge_total_bonus > 0 ? g->challenge_total_bonus : 15;
    int reward = (overkill ? bonus + 15 : bonus);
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
    if (g->player_intox < 0) g->player_intox = 0;
    g->last_abv_drunk = eff;
    g->last_was_femme_drink = false;
    add_xp(g, (eff > 0 ? eff * 2 : 3) + 5);

    if (g->player_intox >= g->player_limit) {
        finish_player_loss(g, g->player_intox == g->player_limit);
        return true;
    }

    if (dgs_game_remaining_glasses(g) == 0) {
        deal_glasses(g);
    } else {
        ensure_valid_glass_selection(g);
    }

    if (g->active_rule == RULE_MIRROR_TOAST && gl->abv <= 0) {
        set_msg(g, "Зеркальный тост: вода — ход остаётся у вас!", "Mirror Toast: water keeps your turn!");
    } else {
        g->player_turn = false;
        snprintf(g->status_msg, sizeof(g->status_msg),
                 g->save.settings.language == LANG_RU
                     ? "Вы выпили %+d. Ход Фемме!"
                     : "You drank %+d. Femme's turn!",
                 eff);
    }
    return true;
}

bool dgs_game_femme_take_turn(GameSession *g) {
    if (g->player_turn || g->last_outcome != ROUND_OUTCOME_NONE) return false;
    if (dgs_game_remaining_glasses(g) == 0) deal_glasses(g);

    /* Simple tactical AI: if a revealed glass is safe (<=1), pick it; else random unconsumed */
    int pick = -1;
    for (int i = 0; i < g->glass_count; ++i) {
        if (!g->glasses[i].consumed && g->glasses[i].revealed && g->glasses[i].abv <= 1) {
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
    if (g->femme_intox < 0) g->femme_intox = 0;
    g->last_abv_drunk = eff;
    g->last_was_femme_drink = true;

    if (g->femme_intox >= g->femme_limit) {
        finish_player_win(g, g->femme_intox >= g->femme_limit + DGS_OVERKILL_MARGIN);
        return true;
    }

    if (dgs_game_remaining_glasses(g) == 0) deal_glasses(g);
    ensure_valid_glass_selection(g);

    if (g->active_rule == RULE_MIRROR_TOAST && gl->abv <= 0) {
        snprintf(g->status_msg, sizeof(g->status_msg),
                 g->save.settings.language == LANG_RU
                     ? "Фемме выпила воду и ходит снова!"
                     : "Femme drank water and goes again!");
    } else {
        g->player_turn = true;
        snprintf(g->status_msg, sizeof(g->status_msg),
                 g->save.settings.language == LANG_RU
                     ? "Фемме выпила %+d. Ваш ход!"
                     : "Femme drank %+d. Your turn!",
                 eff);
    }
    return true;
}

bool dgs_game_advance_after_turn(GameSession *g) {
    if (!g || g->last_outcome != ROUND_OUTCOME_NONE) return false;
    /* Award per-turn Challenge Bonus coins (matching PC 100 -> 116 -> 126 -> 142 flow) */
    g->save.coins += g->challenge_total_bonus;
    g->turn_number++;
    g->femme_drinks_in_round++;

    bool rule_triggered = false;
    if (g->femme_drinks_in_round > 0 && (g->femme_drinks_in_round % 3) == 0) {
        g->active_rule = (RuleId)((g->active_rule + 1) % RULE_COUNT);
        g->player_limit = dgs_game_calc_player_limit(g);
        rule_triggered = true;
    }

    g->shelf_reroll_cost = (g->save.story_level <= 1 && !g->mode_99_showdowns) ? 0 : 20;
    g->battle_phase = BATTLE_PHASE_BOTTLE_DECK;
    g->prev_battle_phase = BATTLE_PHASE_BOTTLE_DECK;
    g->player_turn = true;
    deal_shelf(g);
    deal_glasses(g);
    set_msg(g, rule_triggered ? "Трюк Фамм! Новые правила и бутылки!" : "Новый ход: проверьте бутылки ([Y]/[A])",
               rule_triggered ? "Femme's Deception! New rule & bottles!" : "Next turn: check bottles ([Y]/[A])");
    return rule_triggered;
}

bool dgs_game_collect_rabbit(GameSession *g) {
    if (!g) return false;
    g->save.coins += 50;
    set_msg(g, "Кролик-плюш найден! +50 монет!", "Found Plushie Rabbit! +50 coins!");
    return true;
}

bool dgs_game_drink_with_femme(GameSession *g) {
    if (!g) return false;
    g->drink_with_femme_bonus = true;
    add_xp(g, 1);
    set_msg(g, "Выпили с Фамм (+1 к опьянению в след. бою)", "Drank with Femme (+1 starting intox next battle)");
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
