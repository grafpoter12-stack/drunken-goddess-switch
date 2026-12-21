#include "../src/app/app.h"
#include "../src/audio/audio.h"
#include "../src/core/crc32.h"
#include "../src/core/rng.h"
#include "../src/core/types.h"
#include "../src/core/utf8.h"
#include "../src/gameplay/game_state.h"
#include "../src/input/input.h"
#include "../src/resources/resources.h"
#include "../src/save/save.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

static void test_core_primitives(void) {
    const char *s = "DGS1";
    uint32_t c1 = dgs_crc32(s, 4);
    uint32_t c2 = dgs_crc32("DGS2", 4);
    CHECK(c1 != c2, "crc32 differs for different payloads");
    CHECK(c1 == dgs_crc32(s, 4), "crc32 deterministic");

    const char *utf = "AПя%";
    CHECK(dgs_utf8_next(&utf) == 'A', "utf8 ASCII A");
    CHECK(dgs_utf8_next(&utf) == 0x041Fu, "utf8 Cyrillic П");
    CHECK(dgs_utf8_next(&utf) == 0x044Fu, "utf8 Cyrillic я");
    CHECK(dgs_utf8_next(&utf) == '%', "utf8 ASCII %");
    CHECK(dgs_utf8_next(&utf) == 0, "utf8 terminator");

    DgsRng rng;
    dgs_rng_seed(&rng, 42u);
    for (int i = 0; i < 200; ++i) {
        int v = dgs_rng_range(&rng, 3, 7);
        CHECK(v >= 3 && v <= 7, "rng range within bounds");
    }
}

static void test_save_atomic_and_recovery(void) {
    const char *path = "/tmp/dgs_test_save.dat";
    const char *bak = "/tmp/dgs_test_save.dat.bak";
    remove(path);
    remove(bak);

    GameSaveData s1, loaded;
    dgs_save_defaults(&s1);
    s1.coins = 77;
    s1.player_level = 5;
    s1.settings.language = LANG_EN;
    CHECK(dgs_save_write_atomic(path, &s1), "first atomic write succeeds");

    /* Second write creates .bak containing first save */
    GameSaveData s2 = s1;
    s2.coins = 123;
    CHECK(dgs_save_write_atomic(path, &s2), "second atomic write succeeds");
    CHECK(dgs_save_load(path, &loaded) == SAVE_LOAD_OK, "load valid primary save");
    CHECK(loaded.coins == 123 && loaded.settings.language == LANG_EN, "loaded save preserves fields");

    /* Corrupt primary file and verify backup recovery */
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL, "open primary for corruption test");
    if (f) { fputs("CORRUPT_DATA_XYZ", f); fclose(f); }
    SaveLoadResult rr = dgs_save_load(path, &loaded);
    CHECK(rr == SAVE_LOAD_RECOVERED_BACKUP, "recovered from .bak after primary corruption");
    CHECK(loaded.coins == 77, "recovered backup payload matches previous valid write");

    /* Corrupt both primary and backup -> clean reset */
    f = fopen(path, "wb"); if (f) { fputs("BAD", f); fclose(f); }
    f = fopen(bak, "wb");  if (f) { fputs("BAD", f); fclose(f); }
    CHECK(dgs_save_load(path, &loaded) == SAVE_LOAD_CORRUPT_RESET, "corrupt primary+bak resets safely");
    CHECK(loaded.player_level == 1 && loaded.coins == 20, "reset restores defaults");

    dgs_save_delete(path);
    CHECK(dgs_save_load(path, &loaded) == SAVE_LOAD_DEFAULT_NEW, "deleted save yields default new");
}

static void test_resource_manifest(void) {
    DgsResourceManifest m;
    CHECK(!dgs_resources_load_manifest(&m, "/tmp/dgs_nonexistent_manifest.json"), "missing manifest fails gracefully");
    CHECK(!m.using_external_assets, "missing manifest keeps procedural fallback");

    const char *mp = "/tmp/dgs_test_manifest.json";
    FILE *f = fopen(mp, "wb");
    CHECK(f != NULL, "create temp manifest");
    if (f) {
        fputs("{\"manifest_version\": 1, \"mode\": \"external_assets\", \"asset_count\": 4, \"engine_hint\": \"unreal_engine\"}\n", f);
        fclose(f);
    }
    CHECK(dgs_resources_load_manifest(&m, mp), "valid manifest parses");
    CHECK(m.using_external_assets && m.asset_count == 4, "manifest external asset fields parsed");
    CHECK(strcmp(m.engine_hint, "unreal_engine") == 0, "manifest engine_hint parsed");
    remove(mp);
}

static void test_gameplay_rules_and_endings(void) {
    GameSession g;
    dgs_game_init(&g, NULL, 12345u);
    dgs_game_new_campaign(&g);
    CHECK(g.glass_count >= 3 && g.glass_count <= DGS_MAX_GLASSES, "valid glass count");

    /* Check card reveals glass */
    g.active_rule = RULE_STANDARD;
    CHECK(dgs_game_use_card(&g, CARD_CHECK), "Check card works in Standard rule");
    CHECK(g.glasses[g.selected_glass].revealed, "Check reveals selected glass");

    /* Blind Pour blocks Check */
    g.active_rule = RULE_BLIND_POUR;
    CHECK(!dgs_game_use_card(&g, CARD_CHECK), "Blind Pour blocks Check");

    /* Demon's Blessing doubles ABV */
    g.active_rule = RULE_STANDARD;
    g.blessing_active = false;
    CHECK(dgs_game_use_card(&g, CARD_BLESSING), "Blessing activates");
    CHECK(dgs_game_calc_effective_abv(&g, 25) == 50, "Blessing doubles ABV");

    /* Cool Off 3 times before glass pick -> Self-Pollution ending */
    dgs_game_start_round(&g, false);
    CHECK(dgs_game_use_card(&g, CARD_COOL_OFF), "Cool off 1");
    CHECK(dgs_game_use_card(&g, CARD_COOL_OFF), "Cool off 2");
    CHECK(dgs_game_use_card(&g, CARD_COOL_OFF), "Cool off 3");
    CHECK(g.triggered_ending == ENDING_SELF_POLLUTION, "3 Cool Offs trigger Self-Pollution ending");

    /* Lose with candles > 0 vs candles == 0 */
    dgs_game_start_round(&g, false);
    g.max_candles = 2; g.candles = 2;
    g.glasses[0].abv = 120; g.glasses[0].consumed = false; g.selected_glass = 0;
    CHECK(dgs_game_drink_selected(&g), "Drink fatal shot with 2 candles");
    CHECK(g.candles == 1 && g.triggered_ending == ENDING_NONE, "Candle decremented without Game Over");

    dgs_game_start_round(&g, false);
    g.candles = 1;
    g.glasses[0].abv = 120; g.glasses[0].consumed = false; g.selected_glass = 0;
    CHECK(dgs_game_drink_selected(&g), "Drink fatal shot with last candle");
    CHECK(g.candles == 0 && g.triggered_ending == ENDING_PERDITION, "Last candle triggers Perdition");

    /* Overkill + Story Level key progression */
    dgs_game_new_campaign(&g);
    g.save.story_level = 1;
    g.player_turn = false;
    g.femme_intox = g.femme_limit - 5;
    for (int i = 0; i < g.glass_count; ++i) { g.glasses[i].abv = 40; g.glasses[i].consumed = false; }
    CHECK(dgs_game_femme_take_turn(&g), "Femme takes fatal overkill turn");
    CHECK(g.last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL, "Overkill detected");
    CHECK(g.save.has_silver_key == 1 && g.save.story_level == 2, "Story 1 win grants Silver Key");

    /* Rule shift cost */
    g.save.coins = 10;
    dgs_game_start_round(&g, false);
    CHECK(!dgs_game_use_card(&g, CARD_RULE_SHIFT), "Rule Shift blocked without 15 coins");
    g.save.coins = 20;
    CHECK(dgs_game_use_card(&g, CARD_RULE_SHIFT), "Rule Shift works with 20 coins");
    CHECK(g.save.coins == 5, "Rule Shift deducts 15 coins");

    /* BarHub endings: Riveder le Stelle, Goddess Regained, Paradise Lost, Pandora's Box, Hell Within */
    dgs_game_new_campaign(&g);
    g.save.has_silver_key = 1; g.save.has_golden_key = 1; g.save.story3_wins = 3;
    CHECK(dgs_game_enter_femme_room(&g) == ENDING_RIVEDER_LE_STELLE, "Riveder le Stelle ending");

    g.save.painting_progress = 3;
    CHECK(dgs_game_enter_femme_room(&g) == ENDING_GODDESS_REGAINED, "Goddess Regained true ending");

    g.save.golden_souls = 1;
    CHECK(dgs_game_enter_femme_room(&g) == ENDING_PARADISE_LOST, "Paradise Lost happy ending");
    CHECK(g.save.showdowns_99_unlocked == 1, "Paradise Lost unlocks 99 Showdowns");

    /* 99 Showdowns completion -> A Toast to Hell */
    dgs_game_start_round(&g, true);
    g.showdown_99_progress = DGS_SHOWDOWN_99_TARGET - 1;
    g.player_turn = false;
    g.femme_intox = g.femme_limit - 1;
    for (int i = 0; i < g.glass_count; ++i) { g.glasses[i].abv = 25; g.glasses[i].consumed = false; }
    CHECK(dgs_game_femme_take_turn(&g), "99th showdown win");
    CHECK(g.triggered_ending == ENDING_TOAST_TO_HELL, "99 Showdowns unlock A Toast to Hell");

    /* Pandora's Box */
    dgs_game_new_campaign(&g);
    g.save.cursed_souls = 1;
    g.save.painting_progress = 0;
    CHECK(dgs_game_inspect_painting(&g, 2), "Wrong painting order with Cursed Soul");
    CHECK(g.triggered_ending == ENDING_PANDORAS_BOX, "Pandora's Box triggered");

    /* Hell Within */
    g.save.cursed_souls = 3;
    CHECK(dgs_game_enter_femme_room(&g) == ENDING_HELL_WITHIN, "Hell Within triggered with 3 cursed souls");
}

static void test_audio_engine(void) {
    DgsAudioEngine ae;
    int16_t buf[2048];
    dgs_audio_init(&ae);
    dgs_audio_trigger_sfx(&ae, SFX_GLASS_CLINK);
    dgs_audio_mix_stereo_s16(&ae, buf, 1024);

    int max_abs = 0;
    for (int i = 0; i < 2048; ++i) {
        int a = abs((int)buf[i]);
        if (a > max_abs) max_abs = a;
    }
    CHECK(max_abs > 100, "audio mixer outputs non-zero PCM signal");
    CHECK(max_abs < 32767, "audio mixer avoids hard clipping");

    dgs_audio_set_settings(&ae, 65, 80, true);
    dgs_audio_trigger_sfx(&ae, SFX_WIN_STING);
    dgs_audio_mix_stereo_s16(&ae, buf, 1024);
    int mute_peak = 0;
    for (int i = 0; i < 2048; ++i) {
        int a = abs((int)buf[i]);
        if (a > mute_peak) mute_peak = a;
    }
    CHECK(mute_peak == 0, "muted audio outputs exact silence");
}

static void test_app_state_flow_and_stress(void) {
    const char *save_path = "/tmp/dgs_app_stress.dat";
    remove(save_path);
    remove("/tmp/dgs_app_stress.dat.bak");

    DgsApp app;
    DgsInput in;
    dgs_app_init(&app, save_path, "/tmp/no_manifest.json", 999u);
    dgs_input_init(&in);

    /* Boot -> Loading -> MainMenu */
    for (int i = 0; i < 25; ++i) dgs_app_update(&app, &in, 0.05f);
    CHECK(app.state == APP_STATE_MAIN_MENU, "Boot/Loading transitions to MainMenu");

    /* Press Confirm -> Gameplay */
    dgs_input_begin_frame(&in, ACT_CONFIRM, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.state == APP_STATE_GAMEPLAY, "MainMenu Confirm starts Gameplay");

    /* Pause & Resume */
    dgs_input_begin_frame(&in, ACT_PAUSE, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.state == APP_STATE_PAUSE, "Pause opens from Gameplay");
    dgs_input_begin_frame(&in, ACT_CANCEL, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.state == APP_STATE_GAMEPLAY, "Cancel resumes Gameplay from Pause");

    /* Simulated long stress loop (~30 min equivalent at 10Hz ticks = 18000 updates) */
    for (int step = 0; step < 18000; ++step) {
        uint32_t act = 0u;
        if (app.state == APP_STATE_GAMEPLAY && app.game.player_turn) {
            act = (step % 7 == 0) ? ACT_RIGHT : ACT_CONFIRM;
        } else if (app.state == APP_STATE_RESULT || app.state == APP_STATE_ENDING) {
            act = ACT_CONFIRM;
        } else if (app.state == APP_STATE_MAIN_MENU) {
            act = ACT_CONFIRM;
        }
        dgs_input_begin_frame(&in, act, true);
        dgs_app_update(&app, &in, 0.1f);
        dgs_input_begin_frame(&in, 0u, true);
        dgs_app_update(&app, &in, 0.1f);
    }
    CHECK(app.game.save.total_rounds_played > 20, "30-min equivalent stress loop completed many rounds");
    CHECK(app.diag.fps_avg > 1.0f && isfinite(app.diag.fps_avg), "diagnostics FPS stayed finite");
    dgs_save_delete(save_path);
}

int main(void) {
    test_core_primitives();
    test_save_atomic_and_recovery();
    test_resource_manifest();
    test_gameplay_rules_and_endings();
    test_audio_engine();
    test_app_state_flow_and_stress();

    printf("TEST SUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
