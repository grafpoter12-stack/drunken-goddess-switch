#include "../../app/app.h"
#include "../../audio/audio.h"
#include "../../input/input.h"
#include "../../renderer/renderer.h"
#include "../../ui/ui_screens.h"
#include "../../video/clip_director.h"
#include "../../video/video_player.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef __SWITCH__
#include <switch.h>
#define DGS_DATA_DIR "sdmc:/switch/drunken-goddess-switch"
#else
#define DGS_DATA_DIR "."
#endif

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

static bool play_clip(DgsVideoPlayer *vp, DgsRng *rng, DgsClipEvent ev, float femme_ratio, bool loop) {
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
    }
    return ok;
}

static DgsClipEvent pick_standby(float femme_ratio) {
    if (femme_ratio >= 0.70f) return CLIP_FEMME_STANDBY_C;
    if (femme_ratio >= 0.35f) return CLIP_FEMME_STANDBY_B;
    return CLIP_FEMME_STANDBY_A;
}

static void sdl_synth_callback(void *userdata, Uint8 *stream, int len) {
    DgsAudioEngine *ae = (DgsAudioEngine *)userdata;
    int frames = len / (int)(sizeof(int16_t) * 2);
    dgs_audio_mix_stereo_s16(ae, (int16_t *)stream, frames);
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

    /* Load crisp OFL serif TTF font with Cyrillic + Latin if present on SD */
    char font_path[320];
    snprintf(font_path, sizeof(font_path), "%s/fonts/LiberationSerif-Bold.ttf", g_data_dir);
    bool ttf_ok = dgs_renderer_load_ttf(renderer, font_path);

    /* Detect whether the local video pack exists on SD */
    char title_probe[320];
    snprintf(title_probe, sizeof(title_probe), "%s/movies/T_PRERENDER_TITLE.mp4", g_data_dir);
    bool has_movies = file_exists(title_probe);
    {
        char boot_msg[384];
        snprintf(boot_msg, sizeof(boot_msg), "BOOT dir=%s movies=%d ttf=%d", g_data_dir, has_movies ? 1 : 0, ttf_ok ? 1 : 0);
        log_diag(boot_msg);
        if (!has_movies) {
            snprintf(g_debug_banner, sizeof(g_debug_banner),
                     "NO MOVIES: put movies/ in %s/", g_data_dir);
        } else {
            g_debug_banner[0] = '\0';
        }
    }

    DgsApp app;
    char save_path[320];
    char manifest_path[320];
    snprintf(save_path, sizeof(save_path), "%s/save.dat", g_data_dir);
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", g_data_dir);

    uint32_t seed = (uint32_t)SDL_GetPerformanceCounter() ^ 0x51F3A9C7u;
    dgs_app_init(&app, save_path, manifest_path, seed);

    /* Open audio device: queued mode for real embedded MP4 AAC audio, OR synth callback fallback */
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = DGS_AUDIO_SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    if (!has_movies) {
        want.callback = sdl_synth_callback;
        want.userdata = &app.audio;
    }
    SDL_AudioDeviceID audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (audio_dev != 0) {
        SDL_PauseAudioDevice(audio_dev, 0);
    }

    DgsVideoPlayer *vp = has_movies ? dgs_video_create(dgs_renderer_get_sdl(renderer), audio_dev) : NULL;
    bool playing_opening = false;
    bool one_shot_active = false;

    if (vp) {
        dgs_video_set_volume(vp, app.game.save.settings.bgm_volume, app.game.save.settings.muted);
        if (play_clip(vp, &app.game.rng, CLIP_OPENING_EN, 0.0f, false)) {
            playing_opening = true;
            dgs_app_transition(&app, APP_STATE_MAIN_MENU);
        } else {
            (void)play_clip(vp, &app.game.rng, CLIP_TITLE_LOOP, 0.0f, true);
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

        if (playing_opening && vp) {
            if (dgs_input_pressed(&input, ACT_CONFIRM) ||
                dgs_input_pressed(&input, ACT_CANCEL) ||
                dgs_input_pressed(&input, ACT_PAUSE) ||
                dgs_video_has_finished(vp)) {
                playing_opening = false;
                (void)play_clip(vp, &app.game.rng, CLIP_TITLE_LOOP, 0.0f, true);
            }
            dgs_video_update(vp, dt);
            const char *verr = dgs_video_last_error(vp);
            if (verr && verr[0]) snprintf(g_debug_banner, sizeof(g_debug_banner), "%s", verr);
            dgs_renderer_begin(renderer, dgs_rgba(6, 2, 6, 255));
            dgs_video_render(vp, dgs_renderer_get_sdl(renderer));
            dgs_ui_render(renderer, &app, dgs_video_has_frame(vp), true);
            if (g_debug_banner[0]) {
                dgs_renderer_rect_fill(renderer, 16, 16, 1248, 34, dgs_rgba(120, 18, 28, 225));
                dgs_renderer_text(renderer, 28, 22, 1, dgs_rgba(255, 240, 200, 255), g_debug_banner);
            }
            {
                char stat_line[384];
                snprintf(stat_line, sizeof(stat_line), "v%s | mov=%d | ttf=%d | fr=%u | %s",
                         DGS_APP_VERSION, has_movies ? 1 : 0, ttf_ok ? 1 : 0,
                         dgs_video_frames_decoded(vp), g_data_dir);
                dgs_renderer_text(renderer, 16, 690, 1, dgs_rgba(220, 210, 195, 200), stat_line);
            }
            dgs_renderer_end(renderer);
            continue;
        }

        if (!has_movies && audio_dev != 0) SDL_LockAudioDevice(audio_dev);
        dgs_app_update(&app, &input, dt);
        if (!has_movies && audio_dev != 0) SDL_UnlockAudioDevice(audio_dev);

        if (vp) {
            dgs_video_set_volume(vp, app.game.save.settings.bgm_volume, app.game.save.settings.muted);
            dgs_video_set_paused(vp, app.state == APP_STATE_PAUSE);

            float f_ratio = app.game.femme_limit > 0
                ? (float)app.game.femme_intox / (float)app.game.femme_limit
                : 0.0f;

            /* Trigger real game videos on state/event changes */
            if (app.state != last_state) {
                one_shot_active = false;
                if (app.state == APP_STATE_MAIN_MENU || app.state == APP_STATE_SETTINGS) {
                    (void)play_clip(vp, &app.game.rng, CLIP_TITLE_LOOP, 0.0f, true);
                } else if (app.state == APP_STATE_BAR_HUB) {
                    (void)play_clip(vp, &app.game.rng, CLIP_HUB_CORRIDOR, 0.0f, true);
                } else if (app.state == APP_STATE_GAMEPLAY) {
                    if (last_state == APP_STATE_MAIN_MENU || last_state == APP_STATE_BAR_HUB || last_state == APP_STATE_RESULT) {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_CHEERS, f_ratio, false);
                        if (!one_shot_active) (void)play_clip(vp, &app.game.rng, pick_standby(f_ratio), f_ratio, true);
                    }
                } else if (app.state == APP_STATE_RESULT) {
                    if (app.game.last_outcome == ROUND_OUTCOME_PLAYER_OVERKILL) {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_PUKE, f_ratio, false);
                    } else if (app.game.last_outcome == ROUND_OUTCOME_PLAYER_WIN) {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_RESULT, f_ratio, false);
                    } else {
                        one_shot_active = play_clip(vp, &app.game.rng, CLIP_LOSS_TOILET_STAIRS, f_ratio, false);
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
                    one_shot_active = play_clip(vp, &app.game.rng, ev_clip, f_ratio, false);
                }
                last_state = app.state;
            } else if (app.state == APP_STATE_GAMEPLAY) {
                /* Player trick / turn reaction videos */
                if (app.game.round_number != last_round) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_SHUFFLE, f_ratio, false);
                } else if (app.game.active_rule != last_rule && app.game.save.coins < last_coins) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_RULE_SHIFT, f_ratio, false);
                } else if (app.game.active_rule != last_rule) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_RULE_CUTIN, f_ratio, false);
                } else if (app.game.card_charges[CARD_CHECK] < last_check) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_CHECK, f_ratio, false);
                } else if (app.game.card_charges[CARD_BLESSING] < last_bless) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_BLESSING, f_ratio, false);
                } else if (app.game.card_charges[CARD_SWAP] < last_swap) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_SWAP, f_ratio, false);
                } else if (app.game.card_charges[CARD_COOL_OFF] < last_cool) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_COOL_OFF, f_ratio, false);
                } else if (app.game.femme_intox > last_f_intox) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_FEMME_DRINK, f_ratio, false);
                } else if (app.game.player_intox > last_p_intox) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_DRINK, f_ratio, false);
                } else if (one_shot_active && dgs_video_has_finished(vp)) {
                    one_shot_active = false;
                    (void)play_clip(vp, &app.game.rng, pick_standby(f_ratio), f_ratio, true);
                }
            } else if (app.state == APP_STATE_BAR_HUB) {
                int souls_now = app.game.save.silver_souls + app.game.save.golden_souls + app.game.save.cursed_souls;
                if (souls_now > last_souls) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_BUY_SOUL, f_ratio, false);
                } else if (app.game.save.painting_progress != last_paint) {
                    one_shot_active = play_clip(vp, &app.game.rng, CLIP_PLAYER_PAINTING, f_ratio, false);
                } else if (one_shot_active && dgs_video_has_finished(vp)) {
                    one_shot_active = false;
                    (void)play_clip(vp, &app.game.rng, CLIP_HUB_CORRIDOR, 0.0f, true);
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
        if (vp && dgs_video_has_frame(vp)) {
            dgs_video_render(vp, dgs_renderer_get_sdl(renderer));
        }
        dgs_ui_render(renderer, &app, vp && dgs_video_has_frame(vp), false);
        if (g_debug_banner[0]) {
            dgs_renderer_rect_fill(renderer, 16, 16, 1248, 34, dgs_rgba(120, 18, 28, 225));
            dgs_renderer_text(renderer, 28, 22, 1, dgs_rgba(255, 240, 200, 255), g_debug_banner);
        }
        {
            char stat_line[384];
            snprintf(stat_line, sizeof(stat_line), "v%s | mov=%d | ttf=%d | fr=%u | %s",
                     DGS_APP_VERSION, has_movies ? 1 : 0, ttf_ok ? 1 : 0,
                     vp ? dgs_video_frames_decoded(vp) : 0u, g_data_dir);
            dgs_renderer_text(renderer, 16, 690, 1, dgs_rgba(220, 210, 195, 200), stat_line);
        }
        dgs_renderer_end(renderer);
    }

    dgs_app_save_now(&app);
    if (vp) dgs_video_destroy(vp);
    if (audio_dev != 0) SDL_CloseAudioDevice(audio_dev);
    dgs_renderer_destroy(renderer);
    SDL_Quit();
    return 0;
}
