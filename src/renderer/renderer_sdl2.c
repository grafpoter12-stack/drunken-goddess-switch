#include "renderer.h"
#include "font_8x8.h"
#include "../core/utf8.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DGS_TTF_CACHE_CAP 64

typedef struct {
    bool used;
    int font_idx;
    uint32_t color_key;
    uint32_t last_used;
    char text[160];
    SDL_Texture *tex;
    int w;
    int h;
} TtfCacheEntry;

struct DgsRenderer {
    SDL_Window *window;
    SDL_Renderer *sdl;
    TTF_Font *fonts[4]; /* scale 1->18, 2->23, 3->34, 4->50 */
    bool ttf_ready;
    TtfCacheEntry cache[DGS_TTF_CACHE_CAP];
    uint32_t cache_tick;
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
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    return r;
}

bool dgs_renderer_load_ttf(DgsRenderer *r, const char *ttf_path) {
    if (!r || !ttf_path || !ttf_path[0]) return false;
    if (TTF_WasInit() == 0 && TTF_Init() != 0) return false;

    static const int sizes[4] = {18, 23, 34, 50};
    bool ok = true;
    for (int i = 0; i < 4; ++i) {
        if (r->fonts[i]) { TTF_CloseFont(r->fonts[i]); r->fonts[i] = NULL; }
        r->fonts[i] = TTF_OpenFont(ttf_path, sizes[i]);
        if (!r->fonts[i]) ok = false;
    }
    r->ttf_ready = ok;
    if (!ok) {
        for (int i = 0; i < 4; ++i) {
            if (r->fonts[i]) { TTF_CloseFont(r->fonts[i]); r->fonts[i] = NULL; }
        }
    }
    return ok;
}

bool dgs_renderer_has_ttf(const DgsRenderer *r) {
    return r && r->ttf_ready;
}

SDL_Renderer *dgs_renderer_get_sdl(DgsRenderer *r) {
    return r ? r->sdl : NULL;
}

static void clear_ttf_cache(DgsRenderer *r) {
    for (int i = 0; i < DGS_TTF_CACHE_CAP; ++i) {
        if (r->cache[i].tex) {
            SDL_DestroyTexture(r->cache[i].tex);
            r->cache[i].tex = NULL;
        }
        r->cache[i].used = false;
    }
}

void dgs_renderer_destroy(DgsRenderer *r) {
    if (!r) return;
    clear_ttf_cache(r);
    for (int i = 0; i < 4; ++i) {
        if (r->fonts[i]) TTF_CloseFont(r->fonts[i]);
    }
    if (TTF_WasInit()) TTF_Quit();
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
    SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, c.a);
    if (thickness <= 1) {
        SDL_Rect rc = {x, y, w, h};
        SDL_RenderDrawRect(r->sdl, &rc);
        return;
    }
    for (int i = 0; i < thickness; ++i) {
        SDL_Rect rc = {x + i, y + i, w - i * 2, h - i * 2};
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

void dgs_renderer_vignette_bottom(DgsRenderer *r, int y_start, int height, uint8_t max_alpha) {
    int bands = 16;
    int bh = height / bands + 1;
    for (int i = 0; i < bands; ++i) {
        uint8_t a = (uint8_t)((max_alpha * (i + 1)) / bands);
        dgs_renderer_rect_fill(r, 0, y_start + i * (height / bands), DGS_LOGICAL_W, bh, dgs_rgba(8, 3, 8, a));
    }
}

static TTF_Font *pick_font(const DgsRenderer *r, int scale) {
    if (!r || !r->ttf_ready) return NULL;
    int idx = scale - 1;
    if (idx < 0) idx = 0;
    if (idx > 3) idx = 3;
    return r->fonts[idx];
}

int dgs_renderer_text_width(const DgsRenderer *r, int scale, const char *utf8) {
    if (!utf8 || !utf8[0] || scale <= 0) return 0;
    TTF_Font *f = pick_font(r, scale);
    if (f) {
        int w = 0, h = 0;
        if (TTF_SizeUTF8(f, utf8, &w, &h) == 0) return w;
    }
    int chars = 0;
    const char *p = utf8;
    while (dgs_utf8_next(&p) != 0) chars++;
    return chars * 8 * scale;
}

static void draw_ttf_line(DgsRenderer *r, int font_idx, TTF_Font *f, int x, int y, DgsColor c, const char *utf8) {
    if (!utf8 || !utf8[0]) return;
    uint32_t ckey = ((uint32_t)c.r << 24) | ((uint32_t)c.g << 16) | ((uint32_t)c.b << 8) | (uint32_t)c.a;
    r->cache_tick++;

    /* Fast path: reuse cached blended shadow+text texture */
    if (strlen(utf8) < sizeof(r->cache[0].text)) {
        for (int i = 0; i < DGS_TTF_CACHE_CAP; ++i) {
            TtfCacheEntry *e = &r->cache[i];
            if (e->used && e->font_idx == font_idx && e->color_key == ckey && strcmp(e->text, utf8) == 0) {
                e->last_used = r->cache_tick;
                SDL_Rect dst = {x, y, e->w, e->h};
                SDL_RenderCopy(r->sdl, e->tex, NULL, &dst);
                return;
            }
        }
    }

    SDL_Color sh = {0, 0, 0, 210};
    SDL_Color sc = {c.r, c.g, c.b, c.a};
    SDL_Surface *s_fg = TTF_RenderUTF8_Blended(f, utf8, sc);
    if (!s_fg) return;
    SDL_Surface *s_sh = TTF_RenderUTF8_Blended(f, utf8, sh);

    int out_w = s_fg->w + 2;
    int out_h = s_fg->h + 2;
    SDL_Surface *combo = SDL_CreateRGBSurfaceWithFormat(0, out_w, out_h, 32, SDL_PIXELFORMAT_ABGR8888);
    if (combo) {
        SDL_FillRect(combo, NULL, 0);
        if (s_sh) {
            SDL_SetSurfaceBlendMode(s_sh, SDL_BLENDMODE_BLEND);
            SDL_Rect sh_dst = {2, 2, s_sh->w, s_sh->h};
            SDL_BlitSurface(s_sh, NULL, combo, &sh_dst);
        }
        SDL_SetSurfaceBlendMode(s_fg, SDL_BLENDMODE_BLEND);
        SDL_Rect fg_dst = {0, 0, s_fg->w, s_fg->h};
        SDL_BlitSurface(s_fg, NULL, combo, &fg_dst);
    }
    if (s_sh) SDL_FreeSurface(s_sh);
    SDL_FreeSurface(s_fg);
    if (!combo) return;

    SDL_Texture *tex = SDL_CreateTextureFromSurface(r->sdl, combo);
    SDL_FreeSurface(combo);
    if (!tex) return;
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);

    SDL_Rect dst = {x, y, out_w, out_h};
    SDL_RenderCopy(r->sdl, tex, NULL, &dst);

    if (strlen(utf8) < sizeof(r->cache[0].text)) {
        int slot = 0;
        uint32_t oldest = r->cache_tick + 1;
        for (int i = 0; i < DGS_TTF_CACHE_CAP; ++i) {
            if (!r->cache[i].used) { slot = i; break; }
            if (r->cache[i].last_used < oldest) { oldest = r->cache[i].last_used; slot = i; }
        }
        if (r->cache[slot].tex) SDL_DestroyTexture(r->cache[slot].tex);
        r->cache[slot].used = true;
        r->cache[slot].font_idx = font_idx;
        r->cache[slot].color_key = ckey;
        r->cache[slot].last_used = r->cache_tick;
        r->cache[slot].tex = tex;
        r->cache[slot].w = out_w;
        r->cache[slot].h = out_h;
        snprintf(r->cache[slot].text, sizeof(r->cache[slot].text), "%s", utf8);
    } else {
        SDL_DestroyTexture(tex);
    }
}

void dgs_renderer_text(DgsRenderer *r, int x, int y, int scale, DgsColor c, const char *utf8) {
    if (!r || !utf8 || !utf8[0] || scale <= 0) return;
    int font_idx = scale - 1;
    if (font_idx < 0) font_idx = 0;
    if (font_idx > 3) font_idx = 3;
    TTF_Font *f = pick_font(r, scale);
    if (f) {
        draw_ttf_line(r, font_idx, f, x, y, c, utf8);
        return;
    }

    /* Fallback 8x8 pixel font */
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
    int w = dgs_renderer_text_width(r, scale, utf8);
    dgs_renderer_text(r, cx - w / 2, y, scale, c, utf8);
}
