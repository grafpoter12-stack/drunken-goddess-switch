#ifndef DGS_UI_SCREENS_3D_H
#define DGS_UI_SCREENS_3D_H

#include "../app/app.h"
#include "../renderer/renderer_gles3.h"
#include "../resources/loc_loader.h"
#include "../video/video_player.h"

void dgs_ui3d_render(const DgsApp *app, DgsRenderer3D *r, DgsVideoPlayer *vp, const DgsLocBank *loc);

#endif
