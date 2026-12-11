#include "port/cursor.h"
#include "port/controls.h"

#include <SDL.h>
#include <cstdint>
#include <cstdio>

namespace {

constexpr int kCursorGridW = 12;
constexpr int kCursorGridH = 19;
constexpr Uint32 kIdleHideMs = 1000u;

/* Golem canonical retro pixel-art arrow: '#' = black outline, '.' = white fill, ' ' = transparent. */
constexpr const char *kCursorBitmap[kCursorGridH] = {
    "#           ",
    "##          ",
    "#.#         ",
    "#..#        ",
    "#...#       ",
    "#....#      ",
    "#.....#     ",
    "#......#    ",
    "#.......#   ",
    "#........#  ",
    "#.........# ",
    "#..........#",
    "#......#####",
    "#...#..#    ",
    "#..# #..#   ",
    "#.#  #..#   ",
    "##    #..#  ",
    "      #..#  ",
    "       ##   ",
};

SDL_Cursor *g_cursor = nullptr;
bool g_relative_active = false;
bool g_has_activity = false;
Uint32 g_last_activity_ticks = 0u;
int g_last_poll_mx = -99999;
int g_last_poll_my = -99999;
Uint32 g_last_poll_mbtn = 0u;

} // namespace

void BhCursor_Init(int desktop_h) {
    BhCursor_Shutdown();

    const int block_px = (desktop_h > 1200) ? 3 : 2;
    const int w = kCursorGridW * block_px;
    const int h = kCursorGridH * block_px;
    /* Pad to square power-of-two dimensions (32x32 or 64x64) so Windows DWM keeps the hardware cursor active. */
    const int surf_dim = (w <= 32 && h <= 32) ? 32 : 64;

    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, surf_dim, surf_dim, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surf) {
        std::fprintf(stderr, "[Cursor] SDL_CreateRGBSurfaceWithFormat failed: %s\n", SDL_GetError());
        SDL_ShowCursor(SDL_DISABLE);
        return;
    }

    const Uint32 black = SDL_MapRGBA(surf->format, 0, 0, 0, 255);
    const Uint32 white = SDL_MapRGBA(surf->format, 255, 255, 255, 255);
    const Uint32 clear = SDL_MapRGBA(surf->format, 0, 0, 0, 0);

    if (SDL_MUSTLOCK(surf)) {
        SDL_LockSurface(surf);
    }

    auto *base = static_cast<uint8_t *>(surf->pixels);
    for (int py = 0; py < surf_dim; ++py) {
        auto *row_dst = reinterpret_cast<Uint32 *>(base + py * surf->pitch);
        for (int px = 0; px < surf_dim; ++px) {
            row_dst[px] = clear;
        }
    }
    for (int gy = 0; gy < kCursorGridH; ++gy) {
        const char *row = kCursorBitmap[gy];
        for (int gx = 0; gx < kCursorGridW; ++gx) {
            const char ch = row[gx];
            const Uint32 color = (ch == '#') ? black : (ch == '.') ? white : clear;
            for (int sy = 0; sy < block_px; ++sy) {
                auto *dst = reinterpret_cast<Uint32 *>(base + (gy * block_px + sy) * surf->pitch);
                for (int sx = 0; sx < block_px; ++sx) {
                    dst[gx * block_px + sx] = color;
                }
            }
        }
    }

    if (SDL_MUSTLOCK(surf)) {
        SDL_UnlockSurface(surf);
    }

    g_cursor = SDL_CreateColorCursor(surf, 0, 0);
    SDL_FreeSurface(surf);
    if (!g_cursor) {
        std::fprintf(stderr, "[Cursor] SDL_CreateColorCursor failed: %s\n", SDL_GetError());
        SDL_ShowCursor(SDL_DISABLE);
        return;
    }

    SDL_SetCursor(g_cursor);
    g_relative_active = false;
    g_has_activity = false;
    g_last_activity_ticks = 0u;
    g_last_poll_mx = -99999;
    g_last_poll_my = -99999;
    g_last_poll_mbtn = 0u;
    SDL_ShowCursor(SDL_DISABLE);
}

void BhCursor_NoteActivity(void) {
    g_last_activity_ticks = SDL_GetTicks();
    g_has_activity = true;
}

void BhCursor_Reapply(void) {
    if (g_cursor && SDL_ShowCursor(SDL_QUERY) == SDL_ENABLE) {
        SDL_SetCursor(g_cursor);
    }
}

void BhCursor_Update(void *sdl_window, bool mouse_aim_profile, bool overlay_open, bool in_menu) {
    SDL_Window *win = static_cast<SDL_Window *>(sdl_window);
    if (!win) return;

    const Uint32 flags = SDL_GetWindowFlags(win);
    const bool has_focus = (flags & (SDL_WINDOW_INPUT_FOCUS | SDL_WINDOW_MOUSE_FOCUS)) != 0;
    const bool want_relative = mouse_aim_profile && !overlay_open && !in_menu && has_focus;

    if (want_relative != g_relative_active) {
        SDL_SetRelativeMouseMode(want_relative ? SDL_TRUE : SDL_FALSE);
        g_relative_active = want_relative;
        if (want_relative) {
            BhControls_FlushMouseDelta();
            SDL_ShowCursor(SDL_DISABLE);
        } else {
            BhCursor_NoteActivity();
        }
    }

    if (g_relative_active) {
        if (SDL_ShowCursor(SDL_QUERY) != SDL_DISABLE) {
            SDL_ShowCursor(SDL_DISABLE);
        }
        return;
    }

    int mx = 0;
    int my = 0;
    const Uint32 btn = SDL_GetMouseState(&mx, &my);
    if (g_last_poll_mx == -99999) {
        g_last_poll_mx = mx;
        g_last_poll_my = my;
        g_last_poll_mbtn = btn;
    } else if (mx != g_last_poll_mx || my != g_last_poll_my || btn != g_last_poll_mbtn) {
        g_last_poll_mx = mx;
        g_last_poll_my = my;
        g_last_poll_mbtn = btn;
        BhCursor_NoteActivity();
    }

    const Uint32 now = SDL_GetTicks();
    const bool idle_hidden = !g_has_activity || ((now - g_last_activity_ticks) >= kIdleHideMs);
    const int want = idle_hidden ? SDL_DISABLE : SDL_ENABLE;
    if (SDL_ShowCursor(SDL_QUERY) != want) {
        if (want == SDL_ENABLE && g_cursor) {
            SDL_SetCursor(g_cursor);
        }
        SDL_ShowCursor(want);
    }
}

void BhCursor_Shutdown(void) {
    if (g_relative_active) {
        SDL_SetRelativeMouseMode(SDL_FALSE);
        g_relative_active = false;
    }
    if (g_cursor) {
        SDL_SetCursor(SDL_GetDefaultCursor());
        SDL_FreeCursor(g_cursor);
        g_cursor = nullptr;
    }
    SDL_ShowCursor(SDL_ENABLE);
    g_has_activity = false;
    g_last_activity_ticks = 0u;
    g_last_poll_mx = -99999;
    g_last_poll_my = -99999;
    g_last_poll_mbtn = 0u;
}
