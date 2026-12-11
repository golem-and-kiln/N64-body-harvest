#include "port/controls.h"
#include "port/menu_mouse.h"

#include <ultramodern/input.hpp>

#include <atomic>
#include <cstring>

namespace {
std::atomic<bool> g_rumble_allowed{true};
std::atomic<uint8_t *> g_runtime_rdram{nullptr};
std::atomic<bool> g_runtime_widescreen{true};
std::atomic<bool> g_runtime_overlay_open{false};
BhControlConfig g_active_cfg;
bool g_cfg_initialized = false;
} // namespace

void BhInputBridge_SetConfig(const BhControlConfig *cfg) {
    if (cfg) {
        g_active_cfg = *cfg;
        g_cfg_initialized = true;
        g_rumble_allowed.store(cfg->rumble_enabled);
    }
}

void BhInputBridge_SetRuntimeState(uint8_t *rdram, bool widescreen, bool overlay_open) {
    g_runtime_rdram.store(rdram, std::memory_order_release);
    g_runtime_widescreen.store(widescreen, std::memory_order_release);
    g_runtime_overlay_open.store(overlay_open, std::memory_order_release);
}

static void bridge_poll_input(void) {
    if (!g_cfg_initialized) {
        BhControls_InitDefaultConfig(&g_active_cfg);
        g_cfg_initialized = true;
    }
    BhControls_Poll(&g_active_cfg);
}

static bool bridge_get_input(int controller_num, uint16_t *buttons, float *x, float *y) {
    if (controller_num < 0 || controller_num >= BH_MAX_PADS) {
        return false;
    }
    const bool ovl_open = g_runtime_overlay_open.load(std::memory_order_acquire);
    if (ovl_open) {
        if (buttons) *buttons = 0;
        if (x) *x = 0.0f;
        if (y) *y = 0.0f;
        return true;
    }
    BhN64Pad pad{};
    BhControls_GetN64Pad(controller_num, &pad);
    if (pad.errnum != 0) {
        return false;
    }
    uint16_t out_btns = pad.buttons;
    float out_x = static_cast<float>(pad.stick_x) / static_cast<float>(BH_N64_STICK_MAX);
    float out_y = static_cast<float>(pad.stick_y) / static_cast<float>(BH_N64_STICK_MAX);

    if (controller_num == 0) {
        BhMenuMouse_ApplyToPad(
            g_runtime_rdram.load(std::memory_order_acquire),
            g_runtime_widescreen.load(std::memory_order_acquire),
            g_runtime_overlay_open.load(std::memory_order_acquire),
            &out_btns,
            &out_x,
            &out_y);
    }

    if (buttons) *buttons = out_btns;
    if (x) *x = out_x;
    if (y) *y = out_y;
    return true;
}

static void bridge_set_rumble(int controller_num, bool rumble) {
    if (!g_rumble_allowed.load() || g_runtime_overlay_open.load(std::memory_order_acquire)) {
        BhControls_SetRumble(controller_num, 0.0f, 0.0f, 0);
        return;
    }
    if (rumble) {
        BhControls_SetRumble(controller_num, 0.55f, 0.70f, 150);
    } else {
        BhControls_SetRumble(controller_num, 0.0f, 0.0f, 0);
    }
}

static ultramodern::input::connected_device_info_t bridge_get_connected_device_info(int controller_num) {
    ultramodern::input::connected_device_info_t info{};
    if (controller_num == 0) {
        info.connected_device = ultramodern::input::Device::Controller;
        info.connected_pak = ultramodern::input::Pak::ControllerAndRumblePak;
    } else {
        BhN64Pad pad{};
        BhControls_GetN64Pad(controller_num, &pad);
        if (pad.errnum == 0) {
            info.connected_device = ultramodern::input::Device::Controller;
            info.connected_pak = ultramodern::input::Pak::ControllerAndRumblePak;
        } else {
            info.connected_device = ultramodern::input::Device::None;
            info.connected_pak = ultramodern::input::Pak::None;
        }
    }
    return info;
}

extern "C" void BhInputBridge_PollNow(void) {
    bridge_poll_input();
}

ultramodern::input::callbacks_t bh_get_input_callbacks(void) {
    ultramodern::input::callbacks_t cb{};
    cb.poll_input = bridge_poll_input;
    cb.get_input = bridge_get_input;
    cb.set_rumble = bridge_set_rumble;
    cb.get_connected_device_info = bridge_get_connected_device_info;
    return cb;
}
