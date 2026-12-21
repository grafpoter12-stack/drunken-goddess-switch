#include "renderer.h"
#include "font_8x8.h"
#include "../core/utf8.h"
#include <SDL2/SDL.h>
#include <stdlib.h>

struct DgsRenderer {
    SDL_Window *window;
    SDL_Renderer *sdl;
};

DgsRenderer *dgs_renderer_create_sdl2(const char *title) {
    DgsRenderer *r = (DgsRenderer *)calloc(1, sizeof(*r));
    if (!r) return NULL;

    r->window = SDL_CreateWindow(
        title ? title : DGS_APP_NAME,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        DGS_LOGICAL_W,
        DGS_LOGICAL_H,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    if (!r->window) {
        free(r);
        return NULL;
    }

    r->sdl = SDL_CreateRenderer(r->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!r->sdl) {
        r->sdl = SDL_CreateRenderer(r->window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!r->sdl) {
        SDL_DestroyWindow(r->window);
        free(r);
        return NULL;
    }

    SDL_SetRenderDrawBlendMode(r->sdl, SDL_BLENDMODE_BLEND);
    SDL_RenderSetLogicalSize(r->sdl, DGS_LOGICAL_W, DGS_LOGICAL_H);
    return r;
}

void dgs_renderer_destroy(DgsRenderer *r) {
    if (!r) return;
    if (r->sdl) SDL_DestroyRenderer(r->sdl);
    if (r->window) SDL_DestroyWindow(r->window);
    free(r);
}

void dgs_renderer_begin(DgsRenderer *r, DgsColor bg) {
    SDL_SetRenderDrawColor(r->sdl, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderClear(r->sdl);
}

void dgs_renderer_end(DgsRenderer *r) {
    SDL_RenderPresent(r->sdl);
}

void dgs_renderer_rect_fill(DgsRenderer *r, int x, int y, int w, int h, DgsColor c) {
    SDL_Rect rc = {x, y, w, h};
    SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(r->sdl, &rc);
}

void dgs_renderer_rect_outline(DgsRenderer *r, int x, int y, int w, int h, int thickness, DgsColor c) {
    if (thickness <= 1) {
        SDL_Rect rc = {x, y, w, h};
        SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, c.a);
        SDL_RenderDrawRect(r->sdl, &rc);
        return;
    }
    for (int i = 0; i < thickness; ++i) {
        SDL_Rect rc = {x + i, y + i, w - i * 2, h - i * 2};
        SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, c.a);
        SDL_RenderDrawRect(r->sdl, &rc);
    }
}

void dgs_renderer_line(DgsRenderer *r, int x0, int y0, int x1, int y1, DgsColor c) {
    SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, c.a);
    SDL_RenderDrawLine(r->sdl, x0, y0, x1, y1);
}

void dgs_renderer_circle_fill(DgsRenderer *r, int cx, int cy, int radius, DgsColor c) {
    SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, c.a);
    for (int dy = -radius; dy <= radius; ++dy) {
        int span = 0;
        int rr = radius * radius - dy * dy;
        while ((span + 1) * (span + 1) <= rr) span++;
        SDL_RenderDrawLine(r->sdl, cx - span, cy + dy, cx + span, cy + dy);
    }
}

int dgs_renderer_text_width(int scale, const char *utf8) {
    if (!utf8 || scale <= 0) return 0;
    int chars = 0;
    const char *p = utf8;
    while (dgs_utf8_next(&p) != 0) chars++;
    return chars * 8 * scale;
}

void dgs_renderer_text(DgsRenderer *r, int x, int y, int scale, DgsColor c, const char *utf8) {
    if (!r || !utf8 || scale <= 0) return;
    SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, c.a);
    const char *p = utf8;
    int pen_x = x;
    uint32_t cp;
    while ((cp = dgs_utf8_next(&p)) != 0) {
        if (cp == '\n') {
            pen_x = x;
            y += 10 * scale;
            continue;
        }
        const uint8_t *rows = dgs_font_glyph(cp);
        for (int ry = 0; ry < 8; ++ry) {
            uint8_t bits = rows[ry];
            if (!bits) continue;
            for (int rx = 0; rx < 8; ++rx) {
                if (bits & (0x80u >> rx)) {
                    SDL_Rect px = {pen_x + rx * scale, y + ry * scale, scale, scale};
                    SDL_RenderFillRect(r->sdl, &px);
                }
            }
        }
        pen_x += 8 * scale;
    }
}

void dgs_renderer_text_center(DgsRenderer *r, int cx, int y, int scale, DgsColor c, const char *utf8) {
    int w = dgs_renderer_text_width(scale, utf8);
    dgs_renderer_text(r, cx - w / 2, y, scale, c, utf8);
}
