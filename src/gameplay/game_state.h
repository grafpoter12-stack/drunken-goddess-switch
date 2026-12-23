#ifndef DGS_GAME_STATE_H
#define DGS_GAME_STATE_H

#include "../core/rng.h"
#include "../core/types.h"
#include <stdbool.h>

typedef struct {
    DgsRng rng;
    GameSaveData save;

    /* Current match / round state */
    bool mode_99_showdowns;
    int showdown_99_progress;
    int round_number;
    int turn_number;
    int femme_drinks_in_round;
    bool drink_with_femme_bonus;
    int player_intox;
    int femme_intox;
    int player_limit;
    int femme_limit;
    int candles;
    int max_candles;
    bool player_turn;
    bool blessing_active;
    int cool_off_uses_before_pick;
    int cool_off_total_in_match;
    RuleId active_rule;

    /* Cards available this round */
    int card_charges[CARD_COUNT];

    /* Hanging Bottle Shelf (pre-glass lock-in deck) + Challenge Bonus */
    BattlePhase battle_phase;
    BattlePhase prev_battle_phase;
    DrinkType shelf_bottles[3];
    int shelf_reroll_cost;
    int challenge_base_points;
    int challenge_special_bonus;
    int challenge_type_mult_x10;
    int challenge_total_bonus;

    /* Glasses on table */
    ShotGlass glasses[DGS_MAX_GLASSES];
    int glass_count;
    int selected_glass;
    int selected_card;

    /* Round result */
    RoundOutcome last_outcome;
    int last_reward_coins;
    int last_abv_drunk;
    bool last_was_femme_drink;
    EndingId triggered_ending;

    /* UI status message */
    char status_msg[128];
} GameSession;

void dgs_game_init(GameSession *g, const GameSaveData *save, uint32_t seed);
void dgs_game_new_campaign(GameSession *g);
void dgs_game_retry_preserve_progress(GameSession *g);
void dgs_game_start_round(GameSession *g, bool is_99_mode);
int dgs_game_xp_for_next_level(int player_level);

int dgs_game_calc_player_limit(const GameSession *g);
int dgs_game_calc_max_candles(const GameSession *g);
int dgs_game_calc_effective_abv(const GameSession *g, int raw_abv);
int dgs_game_remaining_glasses(const GameSession *g);
int dgs_game_unlocked_ending_count(const GameSession *g);

/* Actions during Gameplay */
bool dgs_game_reroll_shelf(GameSession *g);
bool dgs_game_lock_in_shelf(GameSession *g);
const char *dgs_drink_bottle_texture(DrinkType d);
int dgs_drink_default_alcohol(DrinkType d);
const char *dgs_card_texture(CardId c);

bool dgs_game_select_glass_step(GameSession *g, int delta);
bool dgs_game_use_card(GameSession *g, CardId card);
bool dgs_game_drink_selected(GameSession *g);
bool dgs_game_femme_take_turn(GameSession *g);
/* Advances to next turn's Bottle Shelf after simultaneous exchange (returns true if Femme Trick fires). */
bool dgs_game_advance_after_turn(GameSession *g);

/* BarHub interactions */
bool dgs_game_buy_soul(GameSession *g, int soul_kind /* 0=silver,1=golden,2=cursed */);
bool dgs_game_collect_rabbit(GameSession *g);
bool dgs_game_drink_with_femme(GameSession *g);
bool dgs_game_inspect_painting(GameSession *g, int painting_idx /* 0..2 */);
EndingId dgs_game_enter_femme_room(GameSession *g);

#endif
