#include "../../app/app.h"
#include "../../audio/audio.h"
#include "../../input/input.h"
#include "../../renderer/renderer.h"
#include "../../ui/ui_screens.h"
#include "../../video/clip_director.h"
#include "../../video/video_player.h"

#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef __SWITCH__
#include <switch.h>
#define DGS_DATA_DIR "sdmc:/switch/drunken-goddess-switch"
#else
#define DGS_DATA_DIR "."
#endif

typedef struct {
    DgsAudioEngine *synth;
    DgsVideoPlayer *video;
    volatile bool use_video_audio;
} DgsAudioMixCtx;

static char g_data_dir[256] = DGS_DATA_DIR;
static char g_debug_banner[384] = "";

static bool file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static void log_diag(const char *msg) {
    char lp[320];
    snprintf(lp, sizeof(lp), "%s/debug.log", g_data_dir);
    FILE *f = fopen(lp, "a");
    if (f) {
        fprintf(f, "%s\n", msg);
        fclose(f);
    }
    snprintf(g_debug_banner, sizeof(g_debug_banner), "%s", msg);
}

static void resolve_data_dir(const char *argv0) {
    const char *candidates[4];
    char argv_dir[256] = "";
    int n = 0;

    if (argv0 && argv0[0]) {
        const char *slash = strrchr(argv0, '/');
        if (slash && slash > argv0 && (size_t)(slash - argv0) < sizeof(argv_dir) - 1) {
            size_t len = (size_t)(slash - argv0);
            memcpy(argv_dir, argv0, len);
            argv_dir[len] = '\0';
            candidates[n++] = argv_dir;
        }
    }
    candidates[n++] = "sdmc:/switch/drunken-goddess-switch";
    candidates[n++] = "sdmc:/switch";
    candidates[n++] = ".";

    for (int i = 0; i < n; ++i) {
        char probe[320];
        snprintf(probe, sizeof(probe), "%s/movies/T_PRERENDER_TITLE.mp4", candidates[i]);
        if (file_exists(probe)) {
            snprintf(g_data_dir, sizeof(g_data_dir), "%s", candidates[i]);
            return;
        }
    }
    if (argv_dir[0]) {
        snprintf(g_data_dir, sizeof(g_data_dir), "%s", argv_dir);
    }
}

static void trigger_popup(DgsFxState *fx, const char *text, DgsColor color, float shake_amp, DgsColor flash) {
    snprintf(fx->popup_text, sizeof(fx->popup_text), "%s", text);
    fx->popup_color = color;
    fx->popup_time = 1.25f;
    if (shake_amp > 0.0f) {
        fx->shake_time = 0.28f;
        fx->shake_amp = shake_amp;
    }
    if (flash.a > 0) {
        fx->flash_color = flash;
        fx->flash_alpha = 0.65f;
    }
}

static bool play_clip(DgsVideoPlayer *vp, DgsRng *rng, DgsClipEvent ev, float femme_ratio, bool loop, DgsFxState *fx) {
    if (!vp) return false;
    const char *fn = dgs_clip_filename(ev, femme_ratio, rng);
    if (!fn) return false;
    char path[512];
    snprintf(path, sizeof(path), "%s/movies/%s", g_data_dir, fn);
    if (!file_exists(path)) {
        char msg[384];
        snprintf(msg, sizeof(msg), "MISSING: %s", fn);
        log_diag(msg);
        return false;
    }
    bool ok = dgs_video_open(vp, path, loop);
    if (!ok) {
        char msg[384];
        snprintf(msg, sizeof(msg), "FFMPEG ERR (%s): %s", fn, dgs_video_last_error(vp));
        log_diag(msg);
    } else {
        g_debug_banner[0] = '\0';
        if (fx) fx->dip_alpha = 0.50f;
    }
    return ok;
}

static DgsClipEvent pick_standby(float femme_ratio) {
    if (femme_ratio >= 0.70f) return CLIP_FEMME_STANDBY_C;
    if (femme_ratio >= 0.35f) return CLIP_FEMME_STANDBY_B;
    return CLIP_FEMME_STANDBY_A;
}

/* Single unified audio callback for Switch audout:
 * NEVER closes/reopens the SDL audio device mid-game! */
static void sdl_unified_audio_callback(void *userdata, Uint8 *stream, int len) {
    DgsAudioMixCtx *ctx = (DgsAudioMixCtx *)userdata;
    int frames = len / (int)(sizeof(int16_t) * 2);
    int16_t *out = (int16_t *)stream;
    memset(out, 0, (size_t)len);

    if (ctx->use_video_audio && ctx->video) {
        int got = dgs_video_pull_audio_s16(ctx->video, out, frames);
        if (got < frames && ctx->synth) {
            /* Gentle silence if opening ring buffer momentarily underruns */
            memset(out + got * 2, 0, (size_t)(frames - got) * 4u);
        }
    } else if (ctx->synth) {
        dgs_audio_mix_stereo_s16(ctx->synth, out, frames);
    }
}

static uint32_t read_platform_buttons(bool *connected) {
    uint32_t mask = 0u;
#ifdef __SWITCH__
    static PadState pad;
    static bool pad_ready = false;
    if (!pad_ready) {
        padConfigureInput(1, HidNpadStyleSet_NpadStandard);
        padInitializeDefault(&pad);
        pad_ready = true;
    }
    padUpdate(&pad);
    u64 k = padGetButtons(&pad);
    HidAnalogStickState ls = padGetStickPos(&pad, 0);
    *connected = padIsConnected(&pad);

    if ((k & HidNpadButton_Up)    || (k & HidNpadButton_AnyUp)    || ls.y >  16000) mask |= ACT_UP;
    if ((k & HidNpadButton_Down)  || (k & HidNpadButton_AnyDown)  || ls.y < -16000) mask |= ACT_DOWN;
    if ((k & HidNpadButton_Left)  || (k & HidNpadButton_AnyLeft)  || ls.x < -16000) mask |= ACT_LEFT;
    if ((k & HidNpadButton_Right) || (k & HidNpadButton_AnyRight) || ls.x >  16000) mask |= ACT_RIGHT;
    if (k & HidNpadButton_A)     mask |= ACT_CONFIRM;
    if (k & HidNpadButton_B)     mask |= ACT_CANCEL;
    if (k & HidNpadButton_X)     mask |= ACT_TRICK_CHECK;
    if (k & HidNpadButton_Y)     mask |= ACT_TRICK_BLESS;
    if (k & HidNpadButton_L)     mask |= ACT_TRICK_SWAP;
    if (k & HidNpadButton_R)     mask |= ACT_TRICK_COOL;
    if ((k & HidNpadButton_ZR) || (k & HidNpadButton_ZL)) mask |= ACT_TRICK_RULE;
    if (k & HidNpadButton_Plus)  mask |= ACT_PAUSE;
    if (k & HidNpadButton_Minus) mask |= ACT_MINUS;
#else
    *connected = true;
    const Uint8 *kb = SDL_GetKeyboardState(NULL);
    if (kb[SDL_SCANCODE_UP]    || kb[SDL_SCANCODE_W]) mask |= ACT_UP;
    if (kb[SDL_SCANCODE_DOWN]  || kb[SDL_SCANCODE_S]) mask |= ACT_DOWN;
    if (kb[SDL_SCANCODE_LEFT]  || kb[SDL_SCANCODE_A]) mask |= ACT_LEFT;
    if (kb[SDL_SCANCODE_RIGHT] || kb[SDL_SCANCODE_D]) mask |= ACT_RIGHT;
    if (kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_SPACE] || kb[SDL_SCANCODE_Z]) mask |= ACT_CONFIRM;
    if (kb[SDL_SCANCODE_ESCAPE] || kb[SDL_SCANCODE_X]) mask |= ACT_CANCEL;
    if (kb[SDL_SCANCODE_1]) mask |= ACT_TRICK_CHECK;
    if (kb[SDL_SCANCODE_2]) mask |= ACT_TRICK_BLESS;
    if (kb[SDL_SCANCODE_3]) mask |= ACT_TRICK_SWAP;
    if (kb[SDL_SCANCODE_4]) mask |= ACT_TRICK_COOL;
    if (kb[SDL_SCANCODE_5]) mask |= ACT_TRICK_RULE;
    if (kb[SDL_SCANCODE_P]) mask |= ACT_PAUSE;
    if (kb[SDL_SCANCODE_M]) mask |= ACT_MINUS;
#endif
    return mask;
}

int main(int argc, char **argv) {
    resolve_data_dir(argc > 0 ? argv[0] : NULL);

#ifdef __SWITCH__
    mkdir("sdmc:/switch", 0777);
    mkdir(g_data_dir, 0777);
#endif

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS) != 0) {
        return 1;
    }

    DgsRenderer *renderer = dgs_renderer_create_sdl2(DGS_APP_NAME);
    if (!renderer) {
        SDL_Quit();
        return 2;
    }

    char font_path[320];
    snprintf(font_path, sizeof(font_path), "%s/fonts/LiberationSerif-Bold.ttf", g_data_dir);
    bool ttf_ok = dgs_renderer_load_ttf(renderer, font_path);

    char title_probe[320];
    snprintf(title_probe, sizeof(title_probe), "%s/movies/T_PRERENDER_TITLE.mp4", g_data_dir);
    bool has_movies = file_exists(title_probe);

    DgsApp app;
    char save_path[320];
    char manifest_path[320];
    snprintf(save_path, sizeof(save_path), "%s/save.dat", g_data_dir);
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", g_data_dir);

    uint32_t seed = (uint32_t)SDL_GetPerformanceCounter() ^ 0x51F3A9C7u;
    dgs_app_init(&app, save_path, manifest_path, seed);

    DgsFxState fx;
    memset(&fx, 0, sizeof(fx));

    /* Open ONE single SDL audio device for the entire lifetime of the app! */
    DgsAudioMixCtx mix_ctx;
    memset(&mix_ctx, 0, sizeof(mix_ctx));
    mix_ctx.synth = &app.audio;
    mix_ctx.use_video_audio = false;

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = DGS_AUDIO_SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = sdl_unified_audio_callback;
    want.userdata = &mix_ctx;
    SDL_AudioDeviceID audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (audio_dev != 0) {
        SDL_PauseAudioDevice(audio_dev, 0);
    }

    DgsVideoPlayer *vp = has_movies ? dgs_video_create(dgs_renderer_get_sdl(renderer), audio_dev) : NULL;
    mix_ctx.video = vp;

    bool playing_opening = false;
    bool one_shot_active = false;
    float one_shot_elapsed = 0.0f;
    bool queued_standby_on_finish = true;

    {
        char boot_msg[384];
        snprintf(boot_msg, sizeof(boot_msg), "BOOT v%s dir=%s movies=%d ttf=%d adev=%u",
                 DGS_APP_VERSION, g_data_dir, has_movies ? 1 : 0, ttf_ok ? 1 : 0, (unsigned)audio_dev);
        log_diag(boot_msg);
        if (!has_movies) {
            snprintf(g_debug_banner, sizeof(g_debug_banner), "NO MOVIES: put movies/ in %s/", g_data_dir);
        } else if (audio_dev == 0) {
            snprintf(g_debug_banner, sizeof(g_debug_banner), "AUDIO ERR: %s", SDL_GetError());
        } else {
            g_debug_banner[0] = '\0';
        }
    }

    if (vp) {
        dgs_video_set_volume(vp, app.game.save.settings.bgm_volume, app.game.save.settings.muted);
        if (play_clip(vp, &app.game.rng, CLIP_OPENING_EN, 0.0f, false, &fx)) {
            playing_opening = true;
            mix_ctx.use_video_audio = true;
            dgs_app_transition(&app, APP_STATE_MAIN_MENU);
        } else {
            mix_ctx.use_video_audio = false;
            (void)play_clip(vp, &app.game.rng, CLIP_TITLE_LOOP, 0.0f, true, &fx);
        }
    }

    DgsInput input;
    dgs_input_init(&input);

    AppState last_state = app.state;
    RuleId last_rule = app.game.active_rule;
    int last_round = app.game.round_number;
    int last_check = app.game.card_charges[CARD_CHECK];
    int last_bless = app.game.card_charges[CARD_BLESSING];
    int last_swap  = app.game.card_charges[CARD_SWAP];
    int last_cool  = app.game.card_charges[CARD_COOL_OFF];
    int last_coins = app.game.save.coins;
    int last_souls = app.game.save.silver_souls + app.game.save.golden_souls + app.game.save.cursed_souls;
    int last_paint = app.game.save.painting_progress;
    int last_p_intox = app.game.player_intox;
    int last_f_intox = app.game.femme_intox;

    Uint64 prev_ticks = SDL_GetPerformanceCounter();
    double freq = (double)SDL_GetPerformanceFrequency();
    bool running = true;

#ifdef __SWITCH__
    while (running && appletMainLoop() && !app.should_exit) {
#else
    while (running && !app.should_exit) {
#endif
        SDL_Event ev;
        bool touch_event_down = input.touch_down;
        int tx = input.touch_x;
        int ty = input.touch_y;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            } else if (ev.type == SDL_FINGERDOWN) {
                touch_event_down = true;
                tx = (int)(ev.tfinger.x * (float)DGS_LOGICAL_W);
                ty = (int)(ev.tfinger.y * (float)DGS_LOGICAL_H);
            } else if (ev.type == SDL_FINGERUP) {
                touch_event_down = false;
            }
        }

        bool connected = true;
        uint32_t held = read_platform_buttons(&connected);
        dgs_input_begin_frame(&input, held, connected);
        dgs_input_set_touch(&input, touch_event_down, tx, ty);

        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)((double)(now - prev_ticks) / (freq > 0.0 ? freq : 1.0));
        prev_ticks = now;
        if (dt > 0.1f) dt = 0.1f;

        if (fx.dip_alpha > 0.0f)   { fx.dip_alpha -= dt * 3.0f;   if (fx.dip_alpha < 0.0f) fx.dip_alpha = 0.0f; }
        if (fx.flash_alpha > 0.0f) { fx.flash_alpha -= dt * 2.6f; if (fx.flash_alpha < 0.0f) fx.flash_alpha = 0.0f; }
        if (fx.shake_time > 0.0f)  { fx.shake_time -= dt;         if (fx.shake_time < 0.0f) fx.shake_time = 0.0f; }
        if (fx.popup_time > 0.0f)  { fx.popup_time -= dt;         if (fx.popup_time < 0.0f) fx.popup_time = 0.0f; }

        if (playing_opening && vp) {
            if (dgs_input_pressed(&input, ACT_CONFIRM) ||
                dgs_input_pressed(&input, ACT_CANCEL) ||
                dgs_input_pressed(&input, ACT_PAUSE) ||
                dgs_video_has_finished(vp)) {
                playing_opening = false;
                /* Switch the SAME already-open SDL audio device seamlessly to tavern synth! */
                if (audio_dev != 0) SDL_LockAudioDevice(audio_dev);
                mix_ctx.use_video_audio = false;
                dgs_audio_set_settings(&app.audio, app.game.save.settings.bgm_volume,
                                       app.game.save.settings.sfx_volume, app.game.save.settings.muted);
                dgs_audio_set_paused(&app.audio, false);
                if (audio_dev != 0) SDL_UnlockAudioDevice(audio_dev);
                (void)play_clip(vp, &app.game.rng, CLIP_TITLE_LOOP, 0.0f, true, &fx);
            } else {
                dgs_video_set_volume(vp, app.game.save.settings.bgm_volume, app.game.save.settings.muted);
                dgs_video_update(vp, dt);
            }
            const char *verr = dgs_video_last_error(vp);
            if (verr && verr[0]) snprintf(g_debug_banner, sizeof(g_debug_banner), "%s", verr);
            dgs_renderer_begin(renderer, dgs_rgba(6, 2, 6, 255));
            dgs_video_render(vp, dgs_renderer_get_sdl(renderer));
            dgs_ui_render(renderer, &app, &fx, dgs_video_has_frame(vp), true);
            if (g_debug_banner[0]) {
                dgs_renderer_rect_fill(renderer, 16, 16, 1248, 34, dgs_rgba(120, 18, 28, 225));
                dgs_renderer_text(renderer, 28, 22, 1, dgs_rgba(255, 240, 200, 255), g_debug_banner);
            }
            dgs_renderer_end(renderer);
            continue;
        }

        /* Let EVERY player & Femme animation play in FULL (max clip is 5.97s -> safety cap 10.0s!)
         * Also allow A/B tap after 0.45s to skip a long animation if desired. */
        if (one_shot_active) {
            one_shot_elapsed += dt;
            bool skip_req = (one_shot_elapsed > 0.45f) &&
                            (dgs_input_pressed(&input, ACT_CONFIRM) || dgs_input_pressed(&input, ACT_CANCEL));
            if (vp && !dgs_video_has_finished(vp) && !skip_req && one_shot_elapsed < 10.0f) {
                app.femme_turn_timer = 0.0f;
            } else if (skip_req && vp && app.state == APP_STATE_GAMEPLAY) {
                float fr = app.game.femme_limit > 0
                    ? (float)app.game.femme_intox / (float)app.game.femme_limit : 0.0f;
                one_shot_active = false;
                one_shot_elapsed = 0.0f;
                (void)play_clip(vp, &app.game.rng, pick_standby(fr), fr, true, &fx);
            }
        } else {
            one_shot_elapsed = 0.0f;
        }

        if (audio_dev != 0) SDL_LockAudioDevice(audio_dev);
        dgs_app_update(&app, &input, dt);
        if (audio_dev != 0) SDL_UnlockAudioDevice(audio_dev);

        if (vp) {
            dgs_video_set_paused(vp, app.state == APP_STATE_PAUSE);
            float f_ratio = app.game.femme_limit > 0
                ? (float)app.game.femme_intox / (float)app.game.femme_limit
                : 0.0f;

            if (app.state != last_state) {
                one_shot_active = false;
                one_shot_elapsed = 0.0f;
                queued_standby_on_finish = true;
                if (app.state == APP_STATE_MAIN_MENU || app.state == APP_STATE_SETTINGS) {
                    (void)play_clip(vp, &app.game.rng, CLIP_TITLE_LOOP, 0.0f, true, &fx);
                } else if (app.state == APP_STATE_BAR_HUB) {
                    (void)play_clip(vp, &app.game.rng, CLIP_HUB_CORRIDOR, 0.0f, true, &fx);
                } else if (app.state == APP_STATE_GAMEPLAY) {
                    if (last_state == APP_STATE_MAIN_MENU || last_state == APP_STATE_BAR_HUB || last_state == APP_STATE_RESULT) {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_CHEERS, f_ratio, false, &fx);
                        if (!one_shot_active) (void)play_clip(vp, &app.game.rng, pick_standby(f_ratio), f_ratio, true, &fx);
                    }
                } else if (app.state == APP_STATE_RESULT) {
                    if (app.game.last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL) {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_PUKE, f_ratio, false, &fx);
                        trigger_popup(&fx, "OVERKILL!", dgs_rgba(255, 214, 92, 255), 10.0f, dgs_rgba(255, 190, 60, 120));
                    } else if (app.game.last_outcome == ROUND_OUTCOME_PLAYER_WIN) {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_RESULT, f_ratio, false, &fx);
                        trigger_popup(&fx, app.game.save.settings.language == LANG_RU ? "ПОБЕДА!" : "VICTORY!",
                                      dgs_rgba(255, 224, 112, 255), 5.0f, dgs_rgba(255, 210, 90, 90));
                    } else {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_LOSS_TOILET_STAIRS, f_ratio, false, &fx);
                        trigger_popup(&fx, app.game.save.settings.language == LANG_RU ? "-1 СВЕЧА" : "-1 CANDLE",
                                      dgs_rgba(255, 92, 102, 255), 9.0f, dgs_rgba(200, 16, 32, 140));
                    }
                } else if (app.state == APP_STATE_ENDING) {
                    EndingId e = app.game.triggered_ending;
                    DgsClipEvent ev_clip = CLIP_ENDING_SPECIAL_ART;
                    if (e == ENDING_PERDITION || e == ENDING_COCYTUS || e == ENDING_DARLING_DIED)
                        ev_clip = CLIP_LOSS_DEATH;
                    else if (e == ENDING_SELF_POLLUTION || e == ENDING_PANDORAS_BOX)
                        ev_clip = CLIP_ENDING_PUNISHMENT;
                    else if (e == ENDING_LUSSURIA || e == ENDING_HELL_WITHIN)
                        ev_clip = CLIP_ENDING_CRIME;
                    else if (e == ENDING_RIVEDER_LE_STELLE || e == ENDING_GODDESS_REGAINED || e == ENDING_PARADISE_LOST)
                        ev_clip = CLIP_ENDING_DOOR;
                    one_shot_active = play_clip(vp, &app.game.rng, ev_clip, f_ratio, false, &fx);
                    queued_standby_on_finish = false;
                    trigger_popup(&fx, dgs_ending_kind(e, app.game.save.settings.language),
                                  dgs_rgba(255, 218, 120, 255), 7.0f, dgs_rgba(255, 200, 100, 100));
                }
                last_state = app.state;
            } else if (app.state == APP_STATE_GAMEPLAY) {
                char pbuf[64];
                if (app.game.round_number != last_round) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_SHUFFLE, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                } else if (app.game.active_rule != last_rule && app.game.save.coins < last_coins) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_RULE_SHIFT, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    trigger_popup(&fx, app.game.save.settings.language == LANG_RU ? "СМЕНА ПРАВИЛ!" : "RULE SHIFT!",
                                  dgs_rgba(255, 212, 98, 255), 5.0f, dgs_rgba(255, 190, 60, 80));
                } else if (app.game.active_rule != last_rule) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_RULE_CUTIN, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    trigger_popup(&fx, dgs_rule_name(app.game.active_rule, app.game.save.settings.language),
                                  dgs_rgba(255, 110, 130, 255), 6.0f, dgs_rgba(200, 20, 48, 90));
                } else if (app.game.card_charges[CARD_CHECK] < last_check) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_CHECK, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    snprintf(pbuf, sizeof(pbuf), "CHECK: %d%%", app.game.glasses[app.game.selected_glass].abv);
                    trigger_popup(&fx, pbuf, dgs_rgba(120, 220, 255, 255), 0.0f, dgs_rgba(80, 180, 255, 65));
                } else if (app.game.card_charges[CARD_BLESSING] < last_bless) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_BLESSING, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    trigger_popup(&fx, app.game.save.settings.language == LANG_RU ? "БЛАГОСЛОВЕНИЕ x2!" : "BLESSING x2!",
                                  dgs_rgba(255, 220, 90, 255), 5.0f, dgs_rgba(255, 200, 40, 100));
                } else if (app.game.card_charges[CARD_SWAP] < last_swap) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_SWAP, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    trigger_popup(&fx, app.game.save.settings.language == LANG_RU ? "ОБМЕН ХОДА!" : "TURN SWAPPED!",
                                  dgs_rgba(220, 185, 255, 255), 3.0f, dgs_rgba(160, 80, 255, 70));
                } else if (app.game.card_charges[CARD_COOL_OFF] < last_cool) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_COOL_OFF, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    trigger_popup(&fx, "-20%", dgs_rgba(110, 232, 255, 255), 2.5f, dgs_rgba(70, 200, 255, 85));
                } else if (app.game.femme_intox > last_f_intox) {
                    int delta = app.game.femme_intox - last_f_intox;
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_DRINK, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    snprintf(pbuf, sizeof(pbuf), "FEMME +%d%%", delta);
                    trigger_popup(&fx, pbuf, dgs_rgba(255, 130, 175, 255), delta >= 40 ? 6.0f : 2.0f,
                                  dgs_rgba(220, 40, 120, delta >= 40 ? 95 : 40));
                } else if (app.game.player_intox > last_p_intox) {
                    int delta = app.game.player_intox - last_p_intox;
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_DRINK, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                    snprintf(pbuf, sizeof(pbuf), "+%d%%", delta);
                    trigger_popup(&fx, pbuf, dgs_rgba(255, 96, 96, 255), delta >= 40 ? 8.0f : 3.0f,
                                  dgs_rgba(200, 18, 30, delta >= 40 ? 120 : 50));
                } else if (one_shot_active && dgs_video_has_finished(vp)) {
                    one_shot_active = false;
                    one_shot_elapsed = 0.0f;
                    (void)play_clip(vp, &app.game.rng, pick_standby(f_ratio), f_ratio, true, &fx);
                }
            } else if (app.state == APP_STATE_RESULT) {
                if (one_shot_active && dgs_video_has_finished(vp)) {
                    one_shot_active = false;
                    one_shot_elapsed = 0.0f;
                    (void)play_clip(vp, &app.game.rng, pick_standby(f_ratio), f_ratio, true, &fx);
                }
            } else if (app.state == APP_STATE_ENDING) {
                if (one_shot_active && dgs_video_has_finished(vp)) {
                    one_shot_active = false;
                    one_shot_elapsed = 0.0f;
                    (void)play_clip(vp, &app.game.rng,
                                    queued_standby_on_finish ? pick_standby(f_ratio) : CLIP_HUB_CORRIDOR,
                                    f_ratio, true, &fx);
                }
            } else if (app.state == APP_STATE_BAR_HUB) {
                int souls_now = app.game.save.silver_souls + app.game.save.golden_souls + app.game.save.cursed_souls;
                if (souls_now > last_souls) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_BUY_SOUL, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                } else if (app.game.save.painting_progress != last_paint) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_PAINTING, f_ratio, false, &fx);
                    one_shot_elapsed = 0.0f;
                } else if (one_shot_active && dgs_video_has_finished(vp)) {
                    one_shot_active = false;
                    one_shot_elapsed = 0.0f;
                    (void)play_clip(vp, &app.game.rng, CLIP_HUB_CORRIDOR, 0.0f, true, &fx);
                }
            }

            last_rule = app.game.active_rule;
            last_round = app.game.round_number;
            last_check = app.game.card_charges[CARD_CHECK];
            last_bless = app.game.card_charges[CARD_BLESSING];
            last_swap  = app.game.card_charges[CARD_SWAP];
            last_cool  = app.game.card_charges[CARD_COOL_OFF];
            last_coins = app.game.save.coins;
            last_souls = app.game.save.silver_souls + app.game.save.golden_souls + app.game.save.cursed_souls;
            last_paint = app.game.save.painting_progress;
            last_p_intox = app.game.player_intox;
            last_f_intox = app.game.femme_intox;

            dgs_video_update(vp, dt);
            const char *verr = dgs_video_last_error(vp);
            if (verr && verr[0]) snprintf(g_debug_banner, sizeof(g_debug_banner), "%s", verr);
        }

        dgs_renderer_begin(renderer, dgs_rgba(8, 3, 8, 255));

        SDL_Rect shake_vp = {0, 0, DGS_LOGICAL_W, DGS_LOGICAL_H};
        if (fx.shake_time > 0.0f) {
            float sx = sinf(app.state_time * 75.0f) * fx.shake_amp * (fx.shake_time / 0.28f);
            float sy = cosf(app.state_time * 63.0f) * fx.shake_amp * (fx.shake_time / 0.28f);
            shake_vp.x = (int)sx;
            shake_vp.y = (int)sy;
            SDL_RenderSetViewport(dgs_renderer_get_sdl(renderer), &shake_vp);
        }

        if (vp && dgs_video_has_frame(vp)) {
            dgs_video_render(vp, dgs_renderer_get_sdl(renderer));
        }
        dgs_ui_render(renderer, &app, &fx, vp && dgs_video_has_frame(vp), false);

        if (fx.shake_time > 0.0f) {
            SDL_RenderSetViewport(dgs_renderer_get_sdl(renderer), NULL);
        }

        if (g_debug_banner[0]) {
            dgs_renderer_rect_fill(renderer, 16, 16, 1248, 34, dgs_rgba(120, 18, 28, 225));
            dgs_renderer_text(renderer, 28, 22, 1, dgs_rgba(255, 240, 200, 255), g_debug_banner);
        }
        {
            char stat_line[384];
            snprintf(stat_line, sizeof(stat_line), "v%s | adev=%u | fr=%u | %s",
                     DGS_APP_VERSION, (unsigned)audio_dev,
                     vp ? dgs_video_frames_decoded(vp) : 0u,
                     mix_ctx.use_video_audio ? "OP-AAC" : "SYNTH");
            dgs_renderer_text(renderer, 16, 690, 1, dgs_rgba(220, 210, 195, 200), stat_line);
        }
        dgs_renderer_end(renderer);
    }

    dgs_app_save_now(&app);
    if (audio_dev != 0) {
        SDL_LockAudioDevice(audio_dev);
        mix_ctx.video = NULL;
        SDL_UnlockAudioDevice(audio_dev);
    }
    if (vp) dgs_video_destroy(vp);
    if (audio_dev != 0) SDL_CloseAudioDevice(audio_dev);
    dgs_renderer_destroy(renderer);
    SDL_Quit();
    return 0;
}
