#include "animation_director.h"
#include <stddef.h>
#include <string.h>

static DgsClipEvent pick_standby_clip(float f_ratio) {
    if (f_ratio >= 0.70f) return CLIP_FEMME_STANDBY_C;
    if (f_ratio >= 0.35f) return CLIP_FEMME_STANDBY_B;
    return CLIP_FEMME_STANDBY_A;
}

static DgsClipEvent map_card_clip(int card_id) {
    switch (card_id) {
        case CARD_CHECK:        return CLIP_PLAYER_CHECK;
        case CARD_BLESSING:     return CLIP_PLAYER_BLESSING;
        case CARD_SWAP:         return CLIP_PLAYER_SWAP;
        case CARD_COOL_OFF:     return CLIP_PLAYER_COOL_OFF;
        case CARD_RULE_SHIFT:   return CLIP_PLAYER_RULE_SHIFT;
        case CARD_DOUBLE_FIST:  return CLIP_PLAYER_DRINK;
        case CARD_BREAKTHROUGH: return CLIP_PLAYER_CHECK;
        case CARD_DOPING:       return CLIP_PLAYER_COOL_OFF;
        case CARD_HEAVEN_HELL:  return CLIP_PLAYER_BLESSING;
        case CARD_PUKEY_KISS:   return CLIP_PLAYER_SWAP;
        default:                return CLIP_PLAYER_DRINK;
    }
}

typedef struct {
    int video_clip;
    bool video_chromakey;
    bool wait_video_end;
    float duration_sec;
    const char *comic_tex;
    const char *inset_tex;
    const char *bgm_rel;
    const char *se_rel;
    const char *cap_ru;
    const char *cap_en;
} RawStep;

static bool pick_raw_step(const RawStep *arr, int count, int step, Language lang, DgsCutsceneStep *out) {
    if (!arr || step < 0 || step >= count || !out) return false;
    const RawStep *s = &arr[step];
    out->video_clip = s->video_clip;
    out->video_chromakey = s->video_chromakey;
    out->wait_video_end = s->wait_video_end;
    out->duration_sec = s->duration_sec;
    out->comic_tex = s->comic_tex;
    out->inset_tex = s->inset_tex;
    out->bgm_rel = s->bgm_rel;
    out->se_rel = s->se_rel;
    out->caption = (lang == LANG_RU) ? (s->cap_ru ? s->cap_ru : "") : (s->cap_en ? s->cap_en : "");
    return true;
}

bool dgs_cutscene_get_step(CutsceneKind kind, EndingId ending, int step, Language lang, DgsCutsceneStep *out) {
    if (out) memset(out, 0, sizeof(*out));
    if (step < 0) return false;

    static const RawStep prologue[] = {
        {-1, false, false, 3.4f, "T_EVENT_000_020", NULL, "BGM/bgm070.ogg", "SE/CloseBarDoor.ogg",
         "Дверь таверны «Пандемониум» захлопывается за спиной...",
         "The door of Tavern Pandemonium slams shut behind you..."},
        {-1, false, false, 3.2f, "T_EVENT_000_040", NULL, "BGM/bgm070.ogg", "SE/JustLocked.ogg",
         "Замок щёлкает — выбраться наружу можно лишь победив хозяйку.",
         "The lock clicks—the only way out is to defeat the mistress."},
        {-1, false, false, 3.2f, "T_EVENT_000_080", NULL, "BGM/bgm150_2.ogg", "SE/LightOn.ogg",
         "В глубине бара вспыхивает свечной полумрак.",
         "Candlelight flickers deep inside the dimly lit tavern."},
        {CLIP_EVENT_010_090, false, true, 2.5f, NULL, NULL, "BGM/bgm150_2.ogg", "SE/SitDown.ogg",
         "", ""},
        {-1, false, false, 3.0f, "T_EVENT_000_100", NULL, "BGM/bgm150_2.ogg", "SE/PutGlass.ogg",
         "Фамме Соул выставляет рюмки на стойку...",
         "Femme Soule lines up the shot glasses on the counter..."},
        {-1, false, false, 3.0f, "T_EVENT_000_120", NULL, "BGM/bgm150_2.ogg", "SE/Drinking.ogg",
         "Смертельная игра в шоты начинается!",
         "The deadly shot trick duel begins!"}
    };

    static const RawStep rule_intro[] = {
        {CLIP_FEMME_RULE_CUTIN, true, true, 3.2f, NULL, NULL, NULL, "SE/FemmeTrick_Rule.ogg",
         "Фамме объявляет особое правило раунда!",
         "Femme announces the special round rule!"}
    };

    static const RawStep corridor[] = {
        {CLIP_HUB_CORRIDOR, false, true, 4.5f, NULL, NULL, "BGM/bgm070.ogg", "SE/OpenBarDoor_Entrance.ogg",
         "Выход в коридоры таверны «Пандемониум».",
         "Stepping out into the halls of Tavern Pandemonium."}
    };

    static const RawStep toilet_stairs[] = {
        {CLIP_LOSS_TOILET_STAIRS, false, true, 6.0f, NULL, NULL, NULL, "SE/TOILET_STAIRS.ogg",
         "Сознание плывёт... Вы спускаетесь вниз в уборную.",
         "Consciousness fades... Stumbling downstairs to the restroom."},
        {-1, false, false, 2.4f, "T_EVENT_020_001", NULL, NULL, "SE/PlayerVomit_Toilet.ogg",
         "Алкоголь переполняет организм...",
         "The alcohol overwhelms you..."},
        {-1, false, false, 2.4f, "T_EVENT_020_003", NULL, NULL, NULL,
         "Удаётся прийти в себя. В запасе ещё теплится свеча.",
         "You recover slightly—another candle keeps you in the game."}
    };

    static const RawStep key_unlock[] = {
        {CLIP_FEMME_DRINK_KEY, true, true, 4.2f, NULL, NULL, NULL, "SE/KeyReveal.ogg",
         "Фамме проглотила заветный ключ! Добейте её в дуэли!",
         "Femme swallowed the coveted key! Push her over the limit!"}
    };

    /* Ending story sequences mapped directly from CS_EVENT_END* */
    static const RawStep end_0_perdition[] = {
        {CLIP_ENDING_PUNISHMENT, false, true, 7.0f, NULL, NULL, "BGM/bgm200.ogg", "SE/T_PRERENDER_PUNISHMENT.ogg",
         "Поражение без свечей... Наказание «Пандемониума».",
         "Defeated with no candles left... Pandemonium's punishment."},
        {CLIP_ENDING_PAINFUL, false, true, 6.0f, NULL, NULL, "BGM/bgm200.ogg", "SE/T_PRERENDER_PAINFUL.ogg",
         "", ""},
        {-1, false, false, 3.2f, "T_SPECIALART_010", NULL, "BGM/bgm200.ogg", NULL,
         "Концовка: Проклятие таверны.",
         "Ending: Curse of the Tavern."}
    };
    static const RawStep end_1_lussuria[] = {
        {-1, false, false, 2.8f, "T_EVENT_040_010", NULL, "BGM/bgm110.ogg", "SE/OpenFamDoor.ogg",
         "Дверь личной комнаты Фамме открывается...",
         "The door to Femme's private chamber opens..."},
        {-1, false, false, 2.8f, "T_EVENT_040_020", NULL, "BGM/bgm110.ogg", NULL, "", ""},
        {-1, false, false, 2.8f, "T_EVENT_040_030", NULL, "BGM/bgm110.ogg", "SE/Kiss.ogg",
         "Шёпот и поцелуй опьянённой богини...",
         "A whisper and a kiss from the intoxicated goddess..."},
        {-1, false, false, 2.8f, "T_EVENT_040_040", NULL, "BGM/bgm110.ogg", NULL, "", ""},
        {-1, false, false, 3.0f, "T_EVENT_040_050", NULL, "BGM/bgm200.ogg", NULL,
         "Ночь с Фамме завершает путь похоти.",
         "A night with Femme seals the path of lust."}
    };
    static const RawStep end_2_riveder[] = {
        {-1, false, false, 2.6f, "T_EVENT_010_050", NULL, "BGM/bgm160.ogg", "SE/UnlockBarDoor.ogg",
         "Серебряный и золотой ключи поворачиваются в замке выхода.",
         "The silver and golden keys turn inside the exit lock."},
        {CLIP_HUB_CORRIDOR, false, true, 4.5f, NULL, NULL, "BGM/bgm160.ogg", "SE/OpenBarDoor_Entrance.ogg",
         "", ""},
        {-1, false, false, 2.5f, "T_EVENT_030_000", NULL, "BGM/bgm160.ogg", NULL, "", ""},
        {CLIP_EVENT_030_030, false, true, 3.0f, NULL, NULL, "BGM/bgm160.ogg", NULL, "", ""},
        {-1, false, false, 2.8f, "T_EVENT_030_040", NULL, "BGM/bgm160.ogg", NULL, "", ""},
        {-1, false, false, 3.0f, "T_EVENT_030_060", NULL, "BGM/bgm160.ogg", NULL,
         "Дверь распахнута — ночное звёздное небо снова над головой!",
         "The bar doors open—you behold the starry night sky once more!"}
    };
    static const RawStep end_3_cocytus[] = {
        {-1, false, false, 2.8f, "T_EVENT_030_020", NULL, "BGM/bgm200.ogg", "SE/KeyPuke.ogg",
         "Слишком поздно... Яд прожигает грудь.",
         "Too late... The liquor burns from within."},
        {CLIP_PLAYER_BLOODVOMIT, false, true, 3.5f, NULL, NULL, "BGM/bgm200.ogg", "SE/PlayerVomit.ogg", "", ""},
        {CLIP_ENDING_PUKEY_CORRIDO, false, true, 6.0f, NULL, NULL, "BGM/bgm200.ogg", "SE/T_PRERENDER_PUKEY_CORRIDO.ogg",
         "Ледяная бездна Коцита.",
         "Frozen depths of Cocytus."}
    };
    static const RawStep end_4_darling_died[] = {
        {CLIP_LOSS_DEATH, false, true, 6.5f, NULL, NULL, "BGM/bgm200.ogg", "SE/T_PRERENDER_TOILET_STAIRS_DEATH.ogg",
         "Срыв на лестнице в темноте...",
         "Collapse down the dark stairs..."},
        {-1, false, false, 3.0f, "T_EVENT_020_025", NULL, "BGM/bgm200.ogg", "SE/Blackout.ogg",
         "Сердце замирает внизу у порога.",
         "Everything goes dark at the foot of the stairs."}
    };
    static const RawStep end_5_self_pollution[] = {
        {CLIP_ENDING_CRIME, false, true, 6.8f, NULL, NULL, "BGM/bgm200.ogg", "SE/Trick_IcePick.ogg",
         "Осколок льда и кровавая тишина.",
         "Ice pick and crimson silence."},
        {-1, false, false, 3.2f, "T_SPECIALART_020", NULL, "BGM/bgm200.ogg", NULL, "", ""}
    };
    static const RawStep end_6_pandoras_box[] = {
        {CLIP_SPECIALART_000, false, true, 7.0f, NULL, NULL, "BGM/bgm200.ogg", NULL,
         "Три картины шепчут запретное имя богини...",
         "Three paintings whisper the forbidden name..."},
        {CLIP_SPECIALART_030, false, true, 10.5f, NULL, NULL, "BGM/bgm200.ogg", NULL, "", ""},
        {-1, false, false, 3.2f, "T_SPECIALART_000", NULL, "BGM/bgm200.ogg", NULL,
         "Ящик Пандоры открыт навсегда.",
         "Pandora's Box is opened forever."}
    };
    static const RawStep end_7_hell_within[] = {
        {-1, false, false, 2.8f, "T_EVENT_020_010", NULL, "BGM/bgm200.ogg", "ME/me004.ogg",
         "Ровный предел 100% — разум заперт внутри собственного ада.",
         "Exact 100% limit—your mind is trapped in a hell within."},
        {-1, false, false, 2.8f, "T_EVENT_020_020", NULL, "BGM/bgm200.ogg", NULL, "", ""},
        {-1, false, false, 2.8f, "T_EVENT_020_025", NULL, "BGM/bgm200.ogg", NULL, "", ""}
    };
    static const RawStep end_8_goddess_regained[] = {
        {-1, false, false, 2.6f, "T_EVENT_050_030", NULL, "BGM/bgm160.ogg", "SE/SealFemme.ogg",
         "Ключи богини собираются воедино!",
         "The keys of the goddess resonate together!"},
        {-1, false, false, 2.5f, "T_EVENT_050_040", "T_KEY_I_00_SilverKey", "BGM/bgm160.ogg", "SE/EVE_END09_SE_KEY1.ogg", "", ""},
        {-1, false, false, 2.5f, "T_EVENT_050_060", "T_KEY_I_01_GoldKey", "BGM/bgm160.ogg", "SE/EVE_END09_SE_KEY2.ogg", "", ""},
        {-1, false, false, 2.5f, "T_EVENT_050_070", "T_KEY_I_02_GoddessKey", "BGM/bgm160.ogg", "SE/EVE_END09_SE_KEY3.ogg", "", ""},
        {-1, false, false, 3.0f, "T_EVENT_050_080", NULL, "BGM/bgm160.ogg", NULL,
         "Пьяная Богиня возвращает своё истинное величие.",
         "The Drunken Goddess reclaims her true divinity."}
    };
    static const RawStep end_9_paradise_lost[] = {
        {CLIP_ENDING_DOOR, false, true, 3.5f, NULL, NULL, "BGM/bgm170.ogg", NULL, "", ""},
        {-1, false, false, 2.5f, "T_EVENT_060_010", NULL, "BGM/bgm170.ogg", NULL, "", ""},
        {-1, false, false, 2.5f, "T_EVENT_060_020", NULL, "BGM/bgm170.ogg", NULL, "", ""},
        {-1, false, false, 2.5f, "T_EVENT_060_030", NULL, "BGM/bgm210.ogg", NULL, "", ""},
        {-1, false, false, 3.2f, "T_EVENT_060_040", NULL, "BGM/bgm210.ogg", NULL,
         "Потерянный рай.", "Paradise Lost."}
    };
    static const RawStep end_10_toast_to_hell[] = {
        {CLIP_ENDING_PUKEY, false, true, 6.5f, NULL, NULL, "BGM/bgm170.ogg", "SE/T_PRERENDER_PUKEY.ogg",
         "99 поединков пройдены до дна!",
         "All 99 showdowns conquered!"},
        {-1, false, false, 3.2f, "T_SPECIALART_010", NULL, "BGM/bgm170.ogg", "SE/LEVEL4_OVERKILL_PUKE_SE.ogg",
         "Тост за ад.", "Toast to Hell."}
    };

    switch (kind) {
        case CUTSCENE_PROLOGUE:
            return pick_raw_step(prologue, (int)(sizeof(prologue) / sizeof(prologue[0])), step, lang, out);
        case CUTSCENE_ROUND_INTRO:
            return pick_raw_step(rule_intro, 1, step, lang, out);
        case CUTSCENE_BAR_CORRIDOR:
            return pick_raw_step(corridor, 1, step, lang, out);
        case CUTSCENE_TOILET_STAIRS:
            return pick_raw_step(toilet_stairs, (int)(sizeof(toilet_stairs) / sizeof(toilet_stairs[0])), step, lang, out);
        case CUTSCENE_KEY_UNLOCK:
            return pick_raw_step(key_unlock, 1, step, lang, out);
        case CUTSCENE_ENDING_STORY:
            switch (ending) {
                case ENDING_PERDITION:        return pick_raw_step(end_0_perdition, 3, step, lang, out);
                case ENDING_LUSSURIA:         return pick_raw_step(end_1_lussuria, 5, step, lang, out);
                case ENDING_RIVEDER_LE_STELLE:return pick_raw_step(end_2_riveder, 6, step, lang, out);
                case ENDING_COCYTUS:          return pick_raw_step(end_3_cocytus, 3, step, lang, out);
                case ENDING_DARLING_DIED:     return pick_raw_step(end_4_darling_died, 2, step, lang, out);
                case ENDING_SELF_POLLUTION:   return pick_raw_step(end_5_self_pollution, 2, step, lang, out);
                case ENDING_PANDORAS_BOX:     return pick_raw_step(end_6_pandoras_box, 3, step, lang, out);
                case ENDING_HELL_WITHIN:      return pick_raw_step(end_7_hell_within, 3, step, lang, out);
                case ENDING_GODDESS_REGAINED: return pick_raw_step(end_8_goddess_regained, 5, step, lang, out);
                case ENDING_PARADISE_LOST:    return pick_raw_step(end_9_paradise_lost, 5, step, lang, out);
                case ENDING_TOAST_TO_HELL:    return pick_raw_step(end_10_toast_to_hell, 2, step, lang, out);
                default:                      return false;
            }
        default:
            return false;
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

    /* Active Story / Cutscene / Ending sequence takes presentation priority */
    if (app->active_cutscene != CUTSCENE_NONE) {
        DgsCutsceneStep st;
        if (dgs_cutscene_get_step(app->active_cutscene, app->game.triggered_ending,
                                  app->cutscene_step, app->game.save.settings.language, &st)) {
            out->overlay_clip = st.video_clip;
            out->overlay_loop = false;
            out->overlay_chromakey = st.video_chromakey;
            out->comic_tex = st.comic_tex;
            out->inset_tex = st.inset_tex;
            out->bgm_override = st.bgm_rel;
            out->se_cue = st.se_rel;
            out->caption = st.caption;
            if (st.video_chromakey) {
                out->femme_clip = standby;
                out->femme_loop = true;
            }
            if (st.video_clip >= 0 && st.wait_video_end) {
                out->watch_track = ANIM_WATCH_OVERLAY;
            }
            return;
        }
    }

    switch (app->state) {
        case APP_STATE_BOOT:
            out->overlay_clip = CLIP_OPENING_EN;
            out->overlay_loop = false;
            out->overlay_chromakey = false;
            out->bgm_override = "BGM/opening_en.ogg";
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
                out->voice_cue = (app->game.last_abv_drunk >= 5)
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
            /* After ending cutscene completes, show WB_Ending thumbnail & epilogue */
            out->femme_clip = -1;
            out->overlay_clip = -1;
            break;

        default:
            break;
    }
}
