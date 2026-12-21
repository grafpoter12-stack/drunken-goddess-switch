#include "../../app/app.h"
#include "../../audio/audio.h"
#include "../../input/input.h"
#include "../../renderer/renderer.h"
#include "../../ui/ui_screens.h"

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

static void sdl_audio_callback(void *userdata, Uint8 *stream, int len) {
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
    (void)argc;
    (void)argv;

#ifdef __SWITCH__
    mkdir("sdmc:/switch", 0777);
    mkdir(DGS_DATA_DIR, 0777);
#endif

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS) != 0) {
        return 1;
    }

    DgsRenderer *renderer = dgs_renderer_create_sdl2(DGS_APP_NAME);
    if (!renderer) {
        SDL_Quit();
        return 2;
    }

    DgsApp app;
    char save_path[256];
    char manifest_path[256];
    snprintf(save_path, sizeof(save_path), "%s/save.dat", DGS_DATA_DIR);
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", DGS_DATA_DIR);

    uint32_t seed = (uint32_t)SDL_GetPerformanceCounter() ^ 0x51F3A9C7u;
    dgs_app_init(&app, save_path, manifest_path, seed);

    /* Open stereo S16 48kHz audio device */
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = DGS_AUDIO_SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = sdl_audio_callback;
    want.userdata = &app.audio;
    SDL_AudioDeviceID audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (audio_dev != 0) {
        SDL_PauseAudioDevice(audio_dev, 0);
    }

    DgsInput input;
    dgs_input_init(&input);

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

        if (audio_dev != 0) SDL_LockAudioDevice(audio_dev);
        dgs_app_update(&app, &input, dt);
        if (audio_dev != 0) SDL_UnlockAudioDevice(audio_dev);

        dgs_ui_render(renderer, &app);
    }

    dgs_app_save_now(&app);
    if (audio_dev != 0) SDL_CloseAudioDevice(audio_dev);
    dgs_renderer_destroy(renderer);
    SDL_Quit();
    return 0;
}
