#ifndef DGS_RENDERER_H
#define DGS_RENDERER_H

#include "../core/types.h"
#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct DgsRenderer DgsRenderer;

DgsRenderer *dgs_renderer_create_sdl2(const char *title);
void dgs_renderer_destroy(DgsRenderer *r);
SDL_Renderer *dgs_renderer_get_sdl(DgsRenderer *r);
bool dgs_renderer_load_ttf(DgsRenderer *r, const char *ttf_path);
bool dgs_renderer_has_ttf(const DgsRenderer *r);

void dgs_renderer_begin(DgsRenderer *r, DgsColor bg);
void dgs_renderer_end(DgsRenderer *r);
void dgs_renderer_rect_fill(DgsRenderer *r, int x, int y, int w, int h, DgsColor c);
void dgs_renderer_rect_outline(DgsRenderer *r, int x, int y, int w, int h, int thickness, DgsColor c);
void dgs_renderer_line(DgsRenderer *r, int x0, int y0, int x1, int y1, DgsColor c);
void dgs_renderer_circle_fill(DgsRenderer *r, int cx, int cy, int radius, DgsColor c);
void dgs_renderer_vignette_bottom(DgsRenderer *r, int y_start, int height, uint8_t max_alpha);
void dgs_renderer_text(DgsRenderer *r, int x, int y, int scale, DgsColor c, const char *utf8);
void dgs_renderer_text_center(DgsRenderer *r, int cx, int y, int scale, DgsColor c, const char *utf8);
int dgs_renderer_text_width(const DgsRenderer *r, int scale, const char *utf8);

#endif
