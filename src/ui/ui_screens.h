#ifndef DGS_UI_SCREENS_H
#define DGS_UI_SCREENS_H

#include "../app/app.h"
#include "../renderer/renderer.h"
#include <stdbool.h>

typedef struct {
    float dip_alpha;      /* 0..1 smooth fade between video clips */
    float flash_alpha;    /* 0..1 brief impact flash */
    DgsColor flash_color;
    float shake_time;     /* >0 screen shake remaining */
    float shake_amp;      /* pixels */
    float popup_time;     /* >0 floating text remaining */
    char popup_text[64];
    DgsColor popup_color;
} DgsFxState;

void dgs_ui_render(DgsRenderer *r, const DgsApp *app, const DgsFxState *fx, bool video_active, bool show_opening);

#endif
