#ifndef DGS_RENDERER_GLES3_H
#define DGS_RENDERER_GLES3_H

#include "../core/types.h"
#include "../world/world_3d.h"
#include "../video/video_player.h"
#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct {
    int num_gpu_meshes;
    int num_gpu_tex;
    uint32_t scene_tris;
    int failed_meshes;
    int failed_tex;
    bool warmed_up;
} DgsRendererDiag;

typedef struct DgsRenderer3D DgsRenderer3D;

DgsRenderer3D *dgs_r3d_create(const char *title, const char *data_dir);
void dgs_r3d_destroy(DgsRenderer3D *r);

bool dgs_r3d_load_ttf(DgsRenderer3D *r, const char *ttf_path);
bool dgs_r3d_has_ttf(const DgsRenderer3D *r);
bool dgs_r3d_load_scene(DgsRenderer3D *r, const DgsSceneWorld *scene, const char *data_dir);
void dgs_r3d_warmup(DgsRenderer3D *r);
void dgs_r3d_get_diag(const DgsRenderer3D *r, DgsRendererDiag *out);

/* Begins 3D+2D frame: clears color+depth and prepares matrices. */
void dgs_r3d_begin_frame(DgsRenderer3D *r, DgsColor clear_col);
void dgs_r3d_end_frame(DgsRenderer3D *r);

/* Sets perspective 3D camera (pos in meters, yaw/pitch in degrees, fov in degrees). */
void dgs_r3d_set_camera(DgsRenderer3D *r, float px, float py, float pz,
                        float yaw_deg, float pitch_deg, float fov_deg, float intox_0_1);

/* Renders the loaded Pandemonium 3D tavern world. mode=1 battle, mode=2 search. */
void dgs_r3d_draw_world(DgsRenderer3D *r, int mode_flags, float time_sec);

/* Renders interactive 3D shot glasses on the bar counter in front of Femme. */
void dgs_r3d_draw_counter_glasses(DgsRenderer3D *r, const ShotGlass *glasses, int count,
                                  int selected_idx, bool active_turn, float lift_anim, float time_sec);

/* Renders glowing 3D markers above interactables during Search exploration. */
void dgs_r3d_draw_interact_beacons(DgsRenderer3D *r, const DgsSceneWorld *scene,
                                   int nearest_idx, float time_sec);

/* Uploads latest YUV420p frame and draws Femme Soule on her 3D quad behind the bar counter! */
void dgs_r3d_draw_femme_billboard(DgsRenderer3D *r, DgsVideoPlayer *vp,
                                  float wx, float wy, float wz, float w_m, float h_m, float time_sec);

/* Draws full-screen 2D cutscene video (Opening, Corridor, Stairs, Ending). */
void dgs_r3d_draw_video_fullscreen(DgsRenderer3D *r, DgsVideoPlayer *vp, bool chromakey);

/* Switches from 3D depth pass to 2D 1280x720 ortho HUD pass. */
void dgs_r3d_begin_hud(DgsRenderer3D *r);
void dgs_r3d_rect_fill(DgsRenderer3D *r, int x, int y, int w, int h, DgsColor c);
void dgs_r3d_rect_outline(DgsRenderer3D *r, int x, int y, int w, int h, int thickness, DgsColor c);
void dgs_r3d_vignette_intox(DgsRenderer3D *r, float intox_0_1, float time_sec);
void dgs_r3d_draw_sprite(DgsRenderer3D *r, const char *tex_stem, int x, int y, int w, int h, DgsColor tint);
void dgs_r3d_draw_sprite_fit(DgsRenderer3D *r, const char *tex_stem, int bx, int by, int bw, int bh, DgsColor tint);
void dgs_r3d_text(DgsRenderer3D *r, int x, int y, int scale, DgsColor c, const char *utf8);
void dgs_r3d_text_center(DgsRenderer3D *r, int cx, int y, int scale, DgsColor c, const char *utf8);
int dgs_r3d_text_width(DgsRenderer3D *r, int scale, const char *utf8);

#endif
