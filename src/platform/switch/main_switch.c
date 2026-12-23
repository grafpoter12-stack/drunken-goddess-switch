#include "../../animation/animation_director.h"
#include "../../app/app.h"
#include "../../audio/audio.h"
#include "../../audio/audio_mixer.h"
#include "../../input/input.h"
#include "../../renderer/renderer_gles3.h"
#include "../../resources/loc_loader.h"
#include "../../ui/ui_screens_3d.h"
#include "../../video/clip_director.h"
#include "../../video/video_player.h"
#include "../../world/world_3d.h"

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

static char g_data_dir[256] = DGS_DATA_DIR;

static bool file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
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
        snprintf(probe, sizeof(probe), "%s/scenes/bar_world.dscene", candidates[i]);
        if (file_exists(probe)) {
            snprintf(g_data_dir, sizeof(g_data_dir), "%s", candidates[i]);
            return;
        }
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
        fprintf(stderr, "[video] WARN missing clip: %s\n", path);
        return false;
    }
    return dgs_video_open(vp, path, loop);
}

static DgsVoiceCue to_mixer_voice(DgsAnimVoiceCue cue) {
    switch (cue) {
        case ANIM_VOICE_ROUND_START:      return VO_ROUND_START;
        case ANIM_VOICE_FEMME_CHEERS:     return VO_FEMME_CHEERS;
        case ANIM_VOICE_FEMME_DRINK_HIGH: return VO_FEMME_DRINK_HIGH;
        case ANIM_VOICE_FEMME_DRINK_LOW:  return VO_FEMME_DRINK_LOW;
        case ANIM_VOICE_FEMME_PUKE:       return VO_FEMME_PUKE;
        case ANIM_VOICE_FEMME_WIN:        return VO_FEMME_WIN;
        case ANIM_VOICE_BAR_GREET:        return VO_BAR_GREET;
        default:                          return VO_NONE;
    }
}

static float apply_deadzone(float v, float dz) {
    if (v > -dz && v < dz) return 0.0f;
    float sign = (v < 0.0f) ? -1.0f : 1.0f;
    return sign * ((fabsf(v) - dz) / (1.0f - dz));
}

static uint32_t read_platform_input(bool is_explore_mode, DgsInput *in, bool *connected) {
    uint32_t mask = 0u;
    float lx = 0.0f, ly = 0.0f, rx = 0.0f, ry = 0.0f;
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
    HidAnalogStickState rs = padGetStickPos(&pad, 1);
    *connected = padIsConnected(&pad);

    lx = apply_deadzone((float)ls.x / 32767.0f, 0.14f);
    ly = apply_deadzone(-(float)ls.y / 32767.0f, 0.14f);
    rx = apply_deadzone((float)rs.x / 32767.0f, 0.14f);
    ry = apply_deadzone(-(float)rs.y / 32767.0f, 0.14f);

    if ((k & HidNpadButton_Up)    || (!is_explore_mode && ((k & HidNpadButton_AnyUp) || ls.y >  16000))) mask |= ACT_UP;
    if ((k & HidNpadButton_Down)  || (!is_explore_mode && ((k & HidNpadButton_AnyDown) || ls.y < -16000))) mask |= ACT_DOWN;
    if ((k & HidNpadButton_Left)  || (!is_explore_mode && ((k & HidNpadButton_AnyLeft) || ls.x < -16000))) mask |= ACT_LEFT;
    if ((k & HidNpadButton_Right) || (!is_explore_mode && ((k & HidNpadButton_AnyRight) || ls.x >  16000))) mask |= ACT_RIGHT;
    if (k & HidNpadButton_A)     mask |= ACT_CONFIRM;
    if (k & HidNpadButton_B)     mask |= ACT_CANCEL;
    if (k & HidNpadButton_X)     mask |= ACT_TRICK_CHECK;
    if (k & HidNpadButton_Y)     mask |= ACT_TRICK_BLESS;
    if (k & HidNpadButton_L)     mask |= (ACT_TRICK_SWAP | ACT_L1);
    if (k & HidNpadButton_R)     mask |= (ACT_TRICK_COOL | ACT_R1);
    if ((k & HidNpadButton_ZR) || (k & HidNpadButton_ZL)) mask |= ACT_TRICK_RULE;
    if (k & HidNpadButton_Plus)  mask |= ACT_PAUSE;
    if (k & HidNpadButton_Minus) mask |= ACT_MINUS;

    static bool touch_ready = false;
    if (!touch_ready) {
        hidInitializeTouchScreen();
        touch_ready = true;
    }
    HidTouchScreenState ts;
    if (hidGetTouchScreenStates(&ts, 1) > 0 && ts.count > 0) {
        dgs_input_set_touch(in, true, (int)ts.touches[0].x, (int)ts.touches[0].y);
    } else {
        dgs_input_set_touch(in, false, 0, 0);
    }
#else
    *connected = true;
    const Uint8 *kb = SDL_GetKeyboardState(NULL);
    if (kb[SDL_SCANCODE_UP] || (!is_explore_mode && kb[SDL_SCANCODE_W])) mask |= ACT_UP;
    if (kb[SDL_SCANCODE_DOWN] || (!is_explore_mode && kb[SDL_SCANCODE_S])) mask |= ACT_DOWN;
    if (kb[SDL_SCANCODE_LEFT] || (!is_explore_mode && kb[SDL_SCANCODE_A])) mask |= ACT_LEFT;
    if (kb[SDL_SCANCODE_RIGHT] || (!is_explore_mode && kb[SDL_SCANCODE_D])) mask |= ACT_RIGHT;
    if (kb[SDL_SCANCODE_W]) ly = -1.0f;
    if (kb[SDL_SCANCODE_S]) ly =  1.0f;
    if (kb[SDL_SCANCODE_A]) lx = -1.0f;
    if (kb[SDL_SCANCODE_D]) lx =  1.0f;
    if (kb[SDL_SCANCODE_Q]) rx = -1.0f;
    if (kb[SDL_SCANCODE_E]) rx =  1.0f;
    if (kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_SPACE]) mask |= ACT_CONFIRM;
    if (kb[SDL_SCANCODE_ESCAPE] || kb[SDL_SCANCODE_BACKSPACE]) mask |= ACT_CANCEL;
    if (kb[SDL_SCANCODE_1]) mask |= ACT_TRICK_CHECK;
    if (kb[SDL_SCANCODE_2]) mask |= ACT_TRICK_BLESS;
    if (kb[SDL_SCANCODE_3]) mask |= ACT_TRICK_SWAP;
    if (kb[SDL_SCANCODE_4]) mask |= ACT_TRICK_COOL;
    if (kb[SDL_SCANCODE_5]) mask |= ACT_TRICK_RULE;
    if (kb[SDL_SCANCODE_P]) mask |= ACT_PAUSE;
    if (kb[SDL_SCANCODE_M]) mask |= ACT_MINUS;
#endif
    dgs_input_set_axes(in, lx, ly, rx, ry);
    return mask;
}

int main(int argc, char **argv) {
    resolve_data_dir(argc > 0 ? argv[0] : NULL);

#ifdef __SWITCH__
    romfsInit();
#endif

    char save_path[320], manifest_path[320], scene_path[320], loc_ru[320], loc_en[320], title_probe[320];
    snprintf(save_path, sizeof(save_path), "%s/save.dat", g_data_dir);
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", g_data_dir);
    snprintf(scene_path, sizeof(scene_path), "%s/scenes/bar_world.dscene", g_data_dir);
    snprintf(loc_ru, sizeof(loc_ru), "%s/loc/ru.tsv", g_data_dir);
    snprintf(loc_en, sizeof(loc_en), "%s/loc/en.tsv", g_data_dir);
    snprintf(title_probe, sizeof(title_probe), "%s/movies/T_PRERENDER_TITLE.mp4", g_data_dir);

    DgsApp app;
    dgs_app_init(&app, save_path, manifest_path, 0x51A7BEEFu);
    app.wait_for_external_clips = file_exists(title_probe);

    if (!dgs_dscene_load(scene_path, &app.world)) {
        fprintf(stderr, "[world] ERROR: failed to load %s\n", scene_path);
    }

    DgsLocBank loc;
    dgs_loc_init(&loc);
    (void)dgs_loc_load_tsv(&loc, LANG_RU, loc_ru);
    (void)dgs_loc_load_tsv(&loc, LANG_EN, loc_en);

    DgsRenderer3D *r3d = dgs_r3d_create("Drunken Goddess Switch", g_data_dir);
    if (!r3d) return 1;

    static const char *font_candidates[] = {
        "fonts/LiberationSerif-Bold.ttf",
        "fonts/DejaVuSans.ttf",
        "fonts/font.ttf"
    };
    for (int i = 0; i < 3; i++) {
        char fp[320];
        snprintf(fp, sizeof(fp), "%s/%s", g_data_dir, font_candidates[i]);
        if (dgs_r3d_load_ttf(r3d, fp)) break;
    }

    (void)dgs_r3d_load_scene(r3d, &app.world, g_data_dir);
    dgs_r3d_warmup(r3d);

    DgsOggAudio *oa = dgs_ogg_audio_create(g_data_dir);
    DgsVideoPlayer *vp_femme = dgs_video_create(NULL, 0);
    DgsVideoPlayer *vp_overlay = dgs_video_create(NULL, 0);

    DgsInput in;
    dgs_input_init(&in);

    AppState prev_state = APP_STATE_ERROR;
    TurnAnimPhase prev_phase = TURN_ANIM_IDLE;
    uint32_t prev_cutscene_seq = 0u;
    int prev_overlay_clip = -1;
    int prev_femme_clip = -1;
    bool overlay_chromakey = false;
    uint32_t prev_sfx_count = app.audio.sfx_trigger_count;
    Uint64 last_ticks = SDL_GetPerformanceCounter();
    const double freq = (double)SDL_GetPerformanceFrequency();

    bool running = true;
    while (running && !app.should_exit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
        }

        bool connected = true;
        uint32_t raw_btns = read_platform_input(app.state == APP_STATE_BAR_HUB, &in, &connected);
        dgs_input_begin_frame(&in, raw_btns, connected);

        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)((double)(now - last_ticks) / freq);
        last_ticks = now;
        if (dt <= 0.0f || dt > 0.1f) dt = 0.016f;

        dgs_app_update(&app, &in, dt);

        /* Audio synchronization (Real .ogg BGM + SFX + Voice + Diagnostics) */
        if (app.audio.sfx_trigger_count != prev_sfx_count) {
            prev_sfx_count = app.audio.sfx_trigger_count;
            dgs_ogg_audio_play_sfx(oa, app.audio.active_sfx);
        }
        dgs_ogg_audio_apply_settings(oa,
                                     app.game.save.settings.bgm_volume,
                                     app.game.save.settings.sfx_volume,
                                     app.game.save.settings.muted,
                                     app.state == APP_STATE_PAUSE);
        /* Unified Animation Director driving separate Overlay & Femme 3D video + Cutscene Audio tracks */
        DgsAnimDirective dir;
        dgs_anim_plan(&app, &dir);

        if (dir.bgm_override) {
            dgs_ogg_audio_play_bgm_file(oa, dir.bgm_override,
                (app.state == APP_STATE_BOOT && app.active_cutscene == CUTSCENE_NONE) ? 1 : -1);
        } else {
            dgs_ogg_audio_set_bgm_state(oa, app.state, app.game.save.story_level,
                                        app.audio.intox_tension, app.game.last_outcome);
        }

        float f_ratio = (float)app.game.femme_intox /
                        (float)(app.game.femme_limit > 0 ? app.game.femme_limit : 100);
        bool seq_changed = (app.state != prev_state) || (app.turn_phase != prev_phase) ||
                           (app.cutscene_seq_id != prev_cutscene_seq);

        if (seq_changed && dir.se_cue) {
            dgs_ogg_audio_play_file(oa, dir.se_cue, 0);
        }

        if (seq_changed || dir.overlay_clip != prev_overlay_clip) {
            if (dir.overlay_clip < 0) {
                if (prev_overlay_clip >= 0) {
                    dgs_video_stop(vp_overlay);
                    dgs_video_clear_frame(vp_overlay);
                }
            } else if (dir.overlay_clip != prev_overlay_clip || seq_changed) {
                bool keep_looping = dir.overlay_loop && (dir.overlay_clip == prev_overlay_clip) &&
                                    dgs_video_is_playing(vp_overlay);
                if (!keep_looping) {
                    if (!play_clip(vp_overlay, &app.game.rng, (DgsClipEvent)dir.overlay_clip, f_ratio, dir.overlay_loop)) {
                        dgs_app_notify_clip_finished(&app);
                    }
                }
            }
            overlay_chromakey = dir.overlay_chromakey;
            prev_overlay_clip = dir.overlay_clip;
        }

        if (seq_changed || dir.femme_clip != prev_femme_clip) {
            if (dir.femme_clip < 0) {
                if (prev_femme_clip >= 0) {
                    dgs_video_stop(vp_femme);
                    dgs_video_clear_frame(vp_femme);
                }
            } else if (dir.femme_clip != prev_femme_clip || seq_changed) {
                bool keep_femme = dir.femme_loop && (dir.femme_clip == prev_femme_clip) &&
                                  dgs_video_is_playing(vp_femme);
                if (!keep_femme) {
                    if (!play_clip(vp_femme, &app.game.rng, (DgsClipEvent)dir.femme_clip, f_ratio, dir.femme_loop)) {
                        dgs_app_notify_clip_finished(&app);
                    }
                }
            }
            prev_femme_clip = dir.femme_clip;
        }

        if (seq_changed && dir.voice_cue != ANIM_VOICE_NONE) {
            dgs_ogg_audio_play_voice(oa, to_mixer_voice(dir.voice_cue), app.game.save.story_level, &app.game.rng);
        }

        prev_state = app.state;
        prev_phase = app.turn_phase;
        prev_cutscene_seq = app.cutscene_seq_id;

        dgs_video_set_paused(vp_femme, app.state == APP_STATE_PAUSE);
        dgs_video_set_paused(vp_overlay, app.state == APP_STATE_PAUSE);
        dgs_video_update(vp_femme, dt);
        dgs_video_update(vp_overlay, dt);

        /* Notify game state when watched one-shot clip actually finishes! */
        if (dir.watch_track == ANIM_WATCH_OVERLAY && vp_overlay && dgs_video_has_finished(vp_overlay)) {
            dgs_app_notify_clip_finished(&app);
        } else if (dir.watch_track == ANIM_WATCH_FEMME && vp_femme && dgs_video_has_finished(vp_femme)) {
            dgs_app_notify_clip_finished(&app);
        }

        DgsOggAudioDiag adiag;
        dgs_ogg_audio_get_diag(oa, &adiag);
        dgs_ui3d_render(&app, r3d, vp_femme, vp_overlay, overlay_chromakey, &loc, &adiag);
    }

    dgs_app_save_now(&app);
    dgs_video_destroy(vp_overlay);
    dgs_video_destroy(vp_femme);
    dgs_ogg_audio_destroy(oa);
    dgs_dscene_free(&app.world);
    dgs_loc_free(&loc);
    dgs_r3d_destroy(r3d);
#ifdef __SWITCH__
    romfsExit();
#endif
    SDL_Quit();
    return 0;
}
