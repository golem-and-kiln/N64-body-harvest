#include "port/menu_mouse.h"
#include "port/controls.h"

#include <SDL.h>
#include <atomic>
#include <cmath>
#include <cstring>

namespace {
std::atomic<float> g_mouse_x{0.0f};
std::atomic<float> g_mouse_y{0.0f};
std::atomic<float> g_last_hover_x{-9999.0f};
std::atomic<float> g_last_hover_y{-9999.0f};
std::atomic<int> g_win_w{1280};
std::atomic<int> g_win_h{720};
std::atomic<uint32_t> g_lmb_until_ms{0};
std::atomic<uint32_t> g_rmb_until_ms{0};
std::atomic<uint32_t> g_last_click_ms{0};
std::atomic<uint32_t> g_intro_skip_until_ms{0};
std::atomic<uint32_t> g_last_intro_skip_ms{0};
std::atomic<int> g_wheel_accum{0};

static bool trigger_intro_skip(uint32_t now) {
    if (now - g_last_intro_skip_ms.load() < 200u) {
        return false;
    }
    g_last_intro_skip_ms.store(now);
    g_intro_skip_until_ms.store(now + 100u);
    return true;
}
} // namespace

void BhMenuMouse_Init(void) {
    BhMenuMouse_ClearInput();
}

void BhMenuMouse_ClearInput(void) {
    g_lmb_until_ms.store(0);
    g_rmb_until_ms.store(0);
    g_intro_skip_until_ms.store(0);
    g_wheel_accum.store(0);
}

void BhMenuMouse_OnMotion(float mx, float my, int win_w, int win_h) {
    g_mouse_x.store(mx);
    g_mouse_y.store(my);
    if (win_w > 0) g_win_w.store(win_w);
    if (win_h > 0) g_win_h.store(win_h);
}

void BhMenuMouse_OnButton(int sdl_button, bool down, float mx, float my, int win_w, int win_h) {
    BhMenuMouse_OnMotion(mx, my, win_w, win_h);
    if (!down) return;
    const uint32_t now = SDL_GetTicks();
    if (now - g_last_click_ms.load() < 120u) {
        return;
    }
    g_last_click_ms.store(now);
    if (sdl_button == SDL_BUTTON_LEFT) {
        g_lmb_until_ms.store(now + 100u);
        (void)trigger_intro_skip(now);
    } else if (sdl_button == SDL_BUTTON_RIGHT) {
        g_rmb_until_ms.store(now + 100u);
    }
}

void BhMenuMouse_OnWheel(int wheel_y) {
    g_wheel_accum.fetch_add(wheel_y);
}

void BhMenuMouse_OnKey(int sdl_scancode, bool shift_down) {
    (void)sdl_scancode;
    (void)shift_down;
}

bool BhMenuMouse_IsIntroSkipScancode(int sdl_scancode) {
    if (sdl_scancode <= 0) {
        return false;
    }
    if (sdl_scancode >= SDL_SCANCODE_LCTRL && sdl_scancode <= SDL_SCANCODE_RGUI) {
        return false;
    }
    if ((sdl_scancode >= SDL_SCANCODE_F1 && sdl_scancode <= SDL_SCANCODE_F12) ||
        (sdl_scancode >= SDL_SCANCODE_F13 && sdl_scancode <= SDL_SCANCODE_F24)) {
        return false;
    }
    return true;
}

void BhMenuMouse_FeedIntroKey(int sdl_scancode, bool is_repeat) {
    if (is_repeat || !BhMenuMouse_IsIntroSkipScancode(sdl_scancode)) {
        return;
    }
    (void)trigger_intro_skip(SDL_GetTicks());
}

extern "C" uint32_t bh_overlays_find_ram_by_rom(uint32_t rom_addr);

static bool is_in_boot_or_frontend_intro(const uint8_t *rdram) {
    if (!rdram) return false;
    /* Active during boot/logos/title/frontend/credits; never active in ovl_game (0x07F220) or ovl_cutscene (0x158330). */
    return bh_overlays_find_ram_by_rom(0x07F220u) == 0u &&
           bh_overlays_find_ram_by_rom(0x158330u) == 0u;
}

bool BhMenuMouse_IsInMenu(const uint8_t *rdram) {
    if (!rdram) return true;
    /* Enable Menu Mouse LMB=A / RMB=B while ovl_frontend (0x040720) is loaded */
    return bh_overlays_find_ram_by_rom(0x040720u) != 0u;
}

bool BhMenuMouse_IsTypingMode(const uint8_t *rdram) {
    (void)rdram;
    return false;
}

void BhMenuMouse_ApplyToPad(const uint8_t *rdram,
                            bool widescreen,
                            bool overlay_open,
                            uint16_t *inout_buttons,
                            float *inout_x,
                            float *inout_y) {
    (void)rdram;
    (void)inout_x;
    if (overlay_open) {
        return;
    }

    const float mx = g_mouse_x.load();
    const float my = g_mouse_y.load();
    const float lx = g_last_hover_x.load();
    const float ly = g_last_hover_y.load();
    const bool moved = (std::fabs(mx - lx) >= 1.0f || std::fabs(my - ly) >= 1.0f);
    if (moved) {
        g_last_hover_x.store(mx);
        g_last_hover_y.store(my);
    }

    float nx = 160.0f;
    float ny = 120.0f;
    BhMenuMouse_WindowToN64(
        mx, my,
        g_win_w.load(),
        g_win_h.load(),
        widescreen,
        &nx, &ny);
    (void)nx;
    (void)ny;

    const uint32_t now = SDL_GetTicks();
    if (inout_buttons) {
        if (now < g_intro_skip_until_ms.load() && is_in_boot_or_frontend_intro(rdram)) {
            *inout_buttons |= (BH_N64_START | BH_N64_A);
        }
        if (now < g_lmb_until_ms.load() && BhMenuMouse_IsInMenu(rdram)) {
            *inout_buttons |= BH_N64_A;
        }
        if (now < g_rmb_until_ms.load() && BhMenuMouse_IsInMenu(rdram)) {
            *inout_buttons |= BH_N64_B;
        }
        const int wy = g_wheel_accum.exchange(0);
        if (wy > 0 && inout_y) {
            *inout_y = 0.85f;
        } else if (wy < 0 && inout_y) {
            *inout_y = -0.85f;
        }
    }
}
