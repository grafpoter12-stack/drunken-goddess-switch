#ifndef DGS_UI_SCREENS_H
#define DGS_UI_SCREENS_H

#include "../app/app.h"
#include "../renderer/renderer.h"
#include <stdbool.h>

void dgs_ui_render(DgsRenderer *r, const DgsApp *app, bool video_active, bool show_opening);

#endif
