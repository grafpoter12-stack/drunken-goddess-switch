#ifndef DGS_UI_SCREENS_3D_H
#define DGS_UI_SCREENS_3D_H

#include "../app/app.h"
#include "../audio/audio_mixer.h"
#include "../renderer/renderer_gles3.h"
#include "../resources/loc_loader.h"
#include "../video/video_player.h"

void dgs_ui3d_render(const DgsApp *app, DgsRenderer3D *r,
                     DgsVideoPlayer *vp_femme, DgsVideoPlayer *vp_overlay,
                     bool overlay_chromakey,
                     const DgsLocBank *loc,
                     const DgsOggAudioDiag *audio_diag);

#endif
