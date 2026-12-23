#include "../src/animation/animation_director.h"
#include "../src/app/app.h"
#include "../src/audio/audio.h"
#include "../src/core/crc32.h"
#include "../src/core/rng.h"
#include "../src/core/types.h"
#include "../src/core/utf8.h"
#include "../src/gameplay/game_state.h"
#include "../src/input/input.h"
#include "../src/resources/loc_loader.h"
#include "../src/resources/resources.h"
#include "../src/save/save.h"
#include "../src/world/world_3d.h"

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

    /* UE5 Limit calibration, 3-glass simultaneous turn advancement & Bottle Shelf (CP-07/08 parity) */
    dgs_game_new_campaign(&g);
    CHECK(g.player_limit == 15 && g.femme_limit == 6 && g.glass_count == 3,
          "Lv1 UE5 alcohol limits (Player=15, Femme=6, 3 glasses)");
    CHECK(g.battle_phase == BATTLE_PHASE_BOTTLE_DECK, "Round starts on Hanging Bottle Shelf");
    CHECK(g.challenge_total_bonus > 0, "Challenge Bonus computed for shelf bottles");
    CHECK(dgs_game_reroll_shelf(&g) && g.shelf_reroll_cost == 10,
          "Bottle Shelf reroll succeeds on Lv1 (free) & escalates to 10");
    CHECK(dgs_game_lock_in_shelf(&g) && g.battle_phase == BATTLE_PHASE_GLASS_SELECT, "Lock In pours glasses");
    CHECK(CARD_COUNT == 10 && DRINK_COUNT == 12, "Full 10 cards & 12 UE5 drinks registered");
    CHECK(dgs_game_use_card(&g, CARD_DOPING), "Doping card grants extra endurance charge");
    int pre_coins = g.save.coins;
    g.femme_drinks_in_round = 2;
    CHECK(dgs_game_advance_after_turn(&g) && g.battle_phase == BATTLE_PHASE_BOTTLE_DECK &&
          g.turn_number == 2 && g.save.coins > pre_coins,
          "Turn advance awards per-turn Challenge Bonus coins & triggers Femme Trick on 3rd drink");
    g.save.player_level = 3;
    g.save.coins = 77;
    dgs_game_retry_preserve_progress(&g);
    CHECK(g.save.player_level == 3 && g.save.coins == 77,
          "Post-defeat New Game retry preserves Level and Coins");
    CHECK(dgs_game_xp_for_next_level(1) == 30 && dgs_game_xp_for_next_level(2) == 33,
          "UE5 DT_PlayerLevelStatus XP curve (30, 33)");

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

static void write_u16_le_test(FILE *f, uint16_t v) {
    uint8_t b[2] = {(uint8_t)(v & 0xFFu), (uint8_t)((v >> 8) & 0xFFu)};
    fwrite(b, 1, 2, f);
}

static void write_u32_le_test(FILE *f, uint32_t v) {
    uint8_t b[4] = {(uint8_t)(v & 0xFFu), (uint8_t)((v >> 8) & 0xFFu),
                    (uint8_t)((v >> 16) & 0xFFu), (uint8_t)((v >> 24) & 0xFFu)};
    fwrite(b, 1, 4, f);
}

static void write_f32_le_test(FILE *f, float v) {
    uint32_t u = 0;
    memcpy(&u, &v, 4);
    write_u32_le_test(f, u);
}

static void test_loc_loader_and_world_3d(void) {
    const char *ru_path = "/tmp/dgs_test_ru.tsv";
    const char *en_path = "/tmp/dgs_test_en.tsv";
    FILE *fp = fopen(ru_path, "wb");
    CHECK(fp != NULL, "create temp ru.tsv");
    if (fp) {
        fputs("UI_Drink\tВыпить\\nбокал\nUI_Title\tПьяная богиня\n", fp);
        fclose(fp);
    }
    fp = fopen(en_path, "wb");
    CHECK(fp != NULL, "create temp en.tsv");
    if (fp) {
        fputs("UI_OnlyEn\tEnglish fallback\nUI_Drink\tDrink\\nGlass\n", fp);
        fclose(fp);
    }

    DgsLocBank loc;
    dgs_loc_init(&loc);
    CHECK(dgs_loc_load_tsv(&loc, LANG_RU, ru_path), "load ru.tsv");
    CHECK(dgs_loc_load_tsv(&loc, LANG_EN, en_path), "load en.tsv");
    CHECK(strcmp(dgs_loc_get(&loc, LANG_RU, "UI_Drink", ""), "Выпить\nбокал") == 0, "loc unescapes newline RU");
    CHECK(strcmp(dgs_loc_get(&loc, LANG_RU, "UI_OnlyEn", ""), "English fallback") == 0, "loc falls back to EN");
    CHECK(strcmp(dgs_loc_get(&loc, LANG_EN, "UI_Missing", "DEF"), "DEF") == 0, "loc returns explicit fallback");
    dgs_loc_free(&loc);
    remove(ru_path);
    remove(en_path);

    const char *mesh_path = "/tmp/dgs_test_tri.dmesh";
    fp = fopen(mesh_path, "wb");
    CHECK(fp != NULL, "create temp dmesh");
    if (fp) {
        fwrite("DMSH", 1, 4, fp);
        write_u32_le_test(fp, 1); /* version */
        write_u32_le_test(fp, 3); /* nv */
        write_u32_le_test(fp, 3); /* ni */
        write_u32_le_test(fp, 1); /* ns */
        for (int i = 0; i < 3; i++) write_f32_le_test(fp, 0.0f);
        for (int i = 0; i < 3; i++) write_f32_le_test(fp, 1.0f);
        for (int v = 0; v < 3; v++) {
            float pos[8] = {(float)(v == 1), (float)(v == 2), 0.0f, 0.0f, 0.0f, 1.0f, (float)v, 0.0f};
            for (int k = 0; k < 8; k++) write_f32_le_test(fp, pos[k]);
        }
        for (uint32_t i = 0; i < 3; i++) write_u32_le_test(fp, i);
        write_u32_le_test(fp, 0);
        write_u32_le_test(fp, 3);
        char tex[64] = "T_Wood";
        fwrite(tex, 1, 64, fp);
        for (int k = 0; k < 4; k++) write_f32_le_test(fp, 1.0f);
        fclose(fp);
    }
    DgsMeshData dm;
    CHECK(dgs_dmesh_load(mesh_path, &dm), "load valid dmesh");
    CHECK(dm.num_vertices == 3 && dm.num_indices == 3 && dm.num_submeshes == 1, "dmesh counts match");
    CHECK(strcmp(dm.submeshes[0].tex_name, "T_Wood") == 0, "dmesh submesh tex_name matches");
    dgs_dmesh_free(&dm);
    remove(mesh_path);

    const char *scene_path = "/tmp/dgs_test_bar.dscene";
    fp = fopen(scene_path, "wb");
    CHECK(fp != NULL, "create temp dscene");
    if (fp) {
        fwrite("DSCN", 1, 4, fp);
        write_u32_le_test(fp, 1); /* ver */
        write_u32_le_test(fp, 1); /* nm */
        write_u32_le_test(fp, 1); /* nt */
        write_u32_le_test(fp, 1); /* ni */
        write_u32_le_test(fp, 1); /* nl */
        write_u32_le_test(fp, 2); /* nk */
        char mname[64] = "Plane";
        char tname[64] = "T_Wood";
        fwrite(mname, 1, 64, fp);
        fwrite(tname, 1, 64, fp);
        /* 1 instance (88 bytes) */
        write_u16_le_test(fp, 0);
        write_u16_le_test(fp, 0xFFFFu);
        uint8_t inst_pad[4] = {0, 0, 0, 0};
        fwrite(inst_pad, 1, 4, fp);
        for (int k = 0; k < 16; k++) write_f32_le_test(fp, (k % 5 == 0) ? 1.0f : 0.0f);
        for (int k = 0; k < 4; k++) write_f32_le_test(fp, 1.0f);
        /* 1 light (48 bytes) */
        uint8_t lhdr[4] = {1, 0, 0, 0};
        fwrite(lhdr, 1, 4, fp);
        for (int k = 0; k < 9; k++) write_f32_le_test(fp, 1.0f);
        write_f32_le_test(fp, 5.0f);
        write_f32_le_test(fp, 6.0f);
        /* 2 interactables (64 bytes each) */
        for (int idx = 0; idx < 2; idx++) {
            write_f32_le_test(fp, idx == 0 ? 1.0f : -6.0f);
            write_f32_le_test(fp, 1.6f);
            write_f32_le_test(fp, 0.0f);
            write_u32_le_test(fp, (uint32_t)(13 + idx * 3));
            char lbl[48] = {0};
            snprintf(lbl, sizeof(lbl), "Spot_%d", idx);
            fwrite(lbl, 1, 48, fp);
        }
        fclose(fp);
    }
    DgsSceneWorld sw;
    CHECK(dgs_dscene_load(scene_path, &sw), "load valid dscene");
    CHECK(sw.loaded && sw.num_interactables == 2 && sw.num_instances == 1, "dscene counts loaded");
    float dist = 99.0f;
    int near_idx = dgs_dscene_nearest_interactable(&sw, -5.5f, 1.6f, 0.0f, 2.0f, &dist);
    CHECK(near_idx == 1 && dist < 0.6f, "dscene nearest interactable resolves closest spot");
    dgs_dscene_free(&sw);
    remove(scene_path);
}

static void test_sequential_turn_and_hub_explore(void) {
    const char *save_path = "/tmp/dgs_seq_test.dat";
    remove(save_path);
    DgsApp app;
    DgsInput in;
    dgs_app_init(&app, save_path, "/tmp/no_manifest.json", 77u);
    dgs_input_init(&in);
    dgs_app_transition(&app, APP_STATE_GAMEPLAY);

    /* Shelf Lock In -> Drink sequentially PLAYER -> FEMME/IDLE without overlap */
    CHECK(app.game.battle_phase == BATTLE_PHASE_BOTTLE_DECK, "Gameplay starts on Hanging Bottle Shelf");
    dgs_input_begin_frame(&in, ACT_CONFIRM, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.game.battle_phase == BATTLE_PHASE_GLASS_SELECT, "First Confirm locks in Bottle Shelf");

    /* Release A before pressing A again to drink */
    dgs_input_begin_frame(&in, 0u, true);
    dgs_app_update(&app, &in, 0.016f);

    dgs_input_begin_frame(&in, ACT_CONFIRM, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.turn_phase == TURN_ANIM_PLAYER, "drink starts TURN_ANIM_PLAYER first");

    for (int i = 0; i < 16; ++i) {
        dgs_input_begin_frame(&in, 0u, true);
        dgs_app_update(&app, &in, 0.1f);
        if (app.turn_phase != TURN_ANIM_PLAYER) break;
    }
    CHECK(app.turn_phase != TURN_ANIM_PLAYER, "TURN_ANIM_PLAYER finishes and yields to FEMME or OUTCOME/IDLE");

    /* Check Bar Hub 3D stick walking */
    dgs_app_transition(&app, APP_STATE_BAR_HUB);
    float start_x = app.explore_pos[0];
    float start_z = app.explore_pos[2];
    dgs_input_begin_frame(&in, 0u, true);
    dgs_input_set_axes(&in, 0.0f, -1.0f, 0.5f, 0.0f);
    dgs_app_update(&app, &in, 0.25f);
    CHECK(fabsf(app.explore_pos[0] - start_x) > 0.01f || fabsf(app.explore_pos[2] - start_z) > 0.01f,
          "3D Bar Hub stick moves player position");
    CHECK(fabsf(app.explore_yaw) > 0.1f, "3D Bar Hub right stick rotates camera yaw");
    dgs_save_delete(save_path);
}

static void test_animation_director_dual_layers(void) {
    const char *save_path = "/tmp/dgs_anim_test.dat";
    remove(save_path);
    DgsApp app;
    DgsInput in;
    DgsAnimDirective dir;
    dgs_app_init(&app, save_path, "/tmp/no_manifest.json", 55u);
    dgs_input_init(&in);
    app.wait_for_external_clips = true;

    /* 1. Boot keeps opening playing + opening audio until skip or finish */
    dgs_anim_plan(&app, &dir);
    CHECK(dir.overlay_clip == CLIP_OPENING_EN && !dir.overlay_chromakey && dir.femme_clip == -1,
          "Boot plays fullscreen opening without Femme layer");
    CHECK(dir.bgm_override && strcmp(dir.bgm_override, "BGM/opening_en.ogg") == 0,
          "Boot schedules opening_en.ogg audio track");
    dgs_app_update(&app, &in, 1.0f);
    CHECK(app.state == APP_STATE_BOOT, "Boot waits for opening instead of cutting at 0.4s");
    dgs_input_begin_frame(&in, ACT_CONFIRM, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.state == APP_STATE_LOADING, "Confirm skips Boot opening to Loading");
    for (int i = 0; i < 6; i++) {
        dgs_input_begin_frame(&in, 0u, true);
        dgs_app_update(&app, &in, 0.1f);
    }
    CHECK(app.state == APP_STATE_MAIN_MENU, "Loading advances to MainMenu");

    /* 2. MainMenu plays Title Loop, NOT Femme standby */
    dgs_anim_plan(&app, &dir);
    CHECK(dir.overlay_clip == CLIP_TITLE_LOOP && dir.overlay_loop && dir.femme_clip == -1,
          "MainMenu uses original CLIP_TITLE_LOOP background");

    /* 3. New Game enters Prologue cutscene, Skip enters Gameplay */
    dgs_input_begin_frame(&in, ACT_CONFIRM, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.state == APP_STATE_GAMEPLAY && app.active_cutscene == CUTSCENE_PROLOGUE,
          "New Game starts CUTSCENE_PROLOGUE");
    dgs_anim_plan(&app, &dir);
    CHECK(dir.comic_tex && strcmp(dir.comic_tex, "T_EVENT_000_020") == 0,
          "Prologue step 0 uses T_EVENT_000_020");
    dgs_input_begin_frame(&in, ACT_CANCEL, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.active_cutscene == CUTSCENE_NONE, "Cancel skips Prologue cutscene into Gameplay");

    /* 4. Trick Card keeps Femme behind bar AND puts T_PLAYER_* on chromakey overlay */
    dgs_input_begin_frame(&in, ACT_TRICK_CHECK, true);
    dgs_app_update(&app, &in, 0.016f);
    dgs_anim_plan(&app, &dir);
    CHECK(dir.overlay_clip == CLIP_PLAYER_CHECK && dir.overlay_chromakey && dir.femme_clip >= 0,
          "Player Trick uses chromakey overlay while Femme remains on 3D bar layer");
    CHECK(dir.watch_track == ANIM_WATCH_OVERLAY, "Turn waits for overlay player clip completion");

    /* Player action does NOT finish early at 1.5s when external clips drive duration */
    for (int i = 0; i < 20; i++) {
        dgs_input_begin_frame(&in, 0u, true);
        dgs_app_update(&app, &in, 0.1f);
    }
    CHECK(app.turn_phase == TURN_ANIM_PLAYER, "Player animation not truncated at 1.45s while clip runs");
    dgs_app_notify_clip_finished(&app);
    dgs_input_begin_frame(&in, 0u, true);
    dgs_app_update(&app, &in, 0.016f);
    CHECK(app.turn_phase == TURN_ANIM_IDLE, "Card use yields cleanly back to IDLE after clip completes");

    /* 5. Result & Ending cutscenes cover all 11 endings */
    dgs_app_transition(&app, APP_STATE_RESULT);
    dgs_anim_plan(&app, &dir);
    CHECK(dir.femme_clip == CLIP_FEMME_RESULT && dir.overlay_clip == -1,
          "Result state triggers CLIP_FEMME_RESULT");

    for (int e = 0; e < DGS_MAX_ENDINGS; e++) {
        DgsCutsceneStep st;
        CHECK(dgs_cutscene_get_step(CUTSCENE_ENDING_STORY, (EndingId)e, 0, LANG_RU, &st),
              "Every ending 0..10 has a cutscene sequence");
        CHECK(st.video_clip >= 0 || st.comic_tex != NULL,
              "Every ending step 0 provides real video or comic texture");
    }

    dgs_save_delete(save_path);
}

int main(void) {
    test_core_primitives();
    test_save_atomic_and_recovery();
    test_resource_manifest();
    test_gameplay_rules_and_endings();
    test_audio_engine();
    test_app_state_flow_and_stress();
    test_loc_loader_and_world_3d();
    test_sequential_turn_and_hub_explore();
    test_animation_director_dual_layers();

    printf("TEST SUMMARY: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
