#ifndef BH_PORT_MENU_MOUSE_H
#define BH_PORT_MENU_MOUSE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Golem Universal 4:3-in-Widescreen Virtual UI Coordinate Projection (320x240 base) */
static inline void BhMenuMouse_WindowToN64(
    float mx,
    float my,
    int win_w,
    int win_h,
    bool widescreen,
    float *out_nx,
    float *out_ny)
{
    (void)widescreen;
    float nx = 160.0f;
    float ny = 120.0f;
    if (win_w > 0 && win_h > 0) {
        const float fw = (float)win_w;
        const float fh = (float)win_h;
        const float aspect = fw / fh;
        const float base_aspect = 4.0f / 3.0f;
        if (aspect > (base_aspect + 0.001f)) {
            const float box_w = fh * base_aspect;
            const float box_x = (fw - box_w) * 0.5f;
            nx = ((mx - box_x) / box_w) * 320.0f;
            ny = (my / fh) * 240.0f;
        } else if (aspect < (base_aspect - 0.001f)) {
            const float box_h = fw / base_aspect;
            const float box_y = (fh - box_h) * 0.5f;
            nx = (mx / fw) * 320.0f;
            ny = ((my - box_y) / box_h) * 240.0f;
        } else {
            nx = (mx / fw) * 320.0f;
            ny = (my / fh) * 240.0f;
        }
    }
    if (out_nx) *out_nx = nx;
    if (out_ny) *out_ny = ny;
}

static inline int BhMenuMouse_ScancodeToKbKey(int sdl_scancode)
{
    if (sdl_scancode >= 4 && sdl_scancode <= 29) {
        return 10 + (sdl_scancode - 4);
    }
    if (sdl_scancode >= 30 && sdl_scancode <= 38) {
        return sdl_scancode - 30;
    }
    if (sdl_scancode >= 89 && sdl_scancode <= 97) {
        return sdl_scancode - 89;
    }
    if (sdl_scancode == 39 || sdl_scancode == 98) return 9;
    if (sdl_scancode == 45 || sdl_scancode == 86) return 36;
    if (sdl_scancode == 44) return 37;
    if (sdl_scancode == 55 || sdl_scancode == 99) return 38;
    if (sdl_scancode == 42) return 39;
    if (sdl_scancode == 40 || sdl_scancode == 88) return 40;
    if (sdl_scancode == 41) return -2;
    return -1;
}

void BhMenuMouse_Init(void);
void BhMenuMouse_OnMotion(float mx, float my, int win_w, int win_h);
void BhMenuMouse_OnButton(int sdl_button, bool down, float mx, float my, int win_w, int win_h);
void BhMenuMouse_OnWheel(int wheel_y);
void BhMenuMouse_OnKey(int sdl_scancode, bool shift_down);
bool BhMenuMouse_IsIntroSkipScancode(int sdl_scancode);
void BhMenuMouse_FeedIntroKey(int sdl_scancode, bool is_repeat);
void BhMenuMouse_ClearInput(void);
bool BhMenuMouse_IsInMenu(const uint8_t *rdram);
bool BhMenuMouse_IsInGameplay(const uint8_t *rdram);
bool BhMenuMouse_IsTypingMode(const uint8_t *rdram);
void BhMenuMouse_ApplyToPad(const uint8_t *rdram,
                             bool widescreen,
                             bool overlay_open,
                             uint16_t *inout_buttons,
                             float *inout_x,
                             float *inout_y);

#ifdef __cplusplus
}
#endif

#endif /* BH_PORT_MENU_MOUSE_H */
