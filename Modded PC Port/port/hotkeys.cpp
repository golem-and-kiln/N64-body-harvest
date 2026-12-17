#include "port/hotkeys.h"
#include "port/overlay.h"
#include "port/savestate.h"
#include "golem_overlay/golem_overlay.h"

#include <SDL.h>
#include <cstdio>

static bool g_prev_f[13] = {false};

void BhHotkeys_Process(bool overlay_open,
                        bool *out_toggle_overlay,
                        bool *out_toggle_fast_forward,
                        bool *out_toggle_fullscreen,
                        bool *out_open_bug_report) {
    const Uint8 *keys = SDL_GetKeyboardState(nullptr);
    if (!keys) return;

    auto rising = [&](int idx, SDL_Scancode sc) -> bool {
        bool now = keys[sc] != 0;
        bool edge = now && !g_prev_f[idx];
        g_prev_f[idx] = now;
        return edge;
    };

    if (rising(1, SDL_SCANCODE_F1) && out_toggle_overlay) {
        *out_toggle_overlay = true;
    }
    if (!overlay_open) {
        if (rising(5, SDL_SCANCODE_F5)) {
            BhSaveState_RequestSave();
        }
        if (rising(9, SDL_SCANCODE_F9)) {
            BhSaveState_RequestLoad();
        }
        if (rising(8, SDL_SCANCODE_F8) && out_toggle_fast_forward) {
            *out_toggle_fast_forward = true;
        }
        if (rising(11, SDL_SCANCODE_F11) && out_toggle_fullscreen) {
            *out_toggle_fullscreen = true;
        }
        if (rising(12, SDL_SCANCODE_F12) && out_open_bug_report && GolemOverlay_IsBugReportingEnabled()) {
            *out_open_bug_report = true;
        }
    } else {
        g_prev_f[5] = keys[SDL_SCANCODE_F5] != 0;
        g_prev_f[8] = keys[SDL_SCANCODE_F8] != 0;
        g_prev_f[9] = keys[SDL_SCANCODE_F9] != 0;
        g_prev_f[11] = keys[SDL_SCANCODE_F11] != 0;
        g_prev_f[12] = keys[SDL_SCANCODE_F12] != 0;
    }
}
