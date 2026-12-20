#include "port/overlay.h"
#include "port/controls.h"
#include "port/savestate.h"

#include "golem_overlay/golem_overlay.h"
#include "golem_overlay/golem_platform_dialogs.h"

#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"

#include <SDL.h>
#include <SDL_syswm.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

enum BhOverlayMode {
    OVL_MODE_NONE = 0,
    OVL_MODE_SETTINGS = 1,
    OVL_MODE_BUG_REPORT = 2,
};

SDL_Window *g_main_window = nullptr;
SDL_Window *g_ovl_window = nullptr;
SDL_Renderer *g_ovl_renderer = nullptr;
bool g_imgui_ready = false;
BhOverlayMode g_ovl_mode = OVL_MODE_NONE;
bool g_text_input_active = false;
SDL_Texture *g_bug_thumb_tex = nullptr;
int g_bug_thumb_w = 0;
int g_bug_thumb_h = 0;

void destroy_bug_thumb_tex(void) {
    if (g_bug_thumb_tex) {
        SDL_DestroyTexture(g_bug_thumb_tex);
        g_bug_thumb_tex = nullptr;
    }
    g_bug_thumb_w = 0;
    g_bug_thumb_h = 0;
}

GolemFonts g_fonts{};
GolemOverlayState g_state{};
bool g_state_initialized = false;
uint64_t g_last_perf_counter = 0;

bool is_running_under_wine(void) {
#ifdef _WIN32
    static int s_cached = -1;
    if (s_cached < 0) {
        HMODULE ntdll = GetModuleHandleA("ntdll.dll");
        s_cached = (ntdll && GetProcAddress(ntdll, "wine_get_version") != nullptr) ? 1 : 0;
    }
    return s_cached == 1;
#else
    return false;
#endif
}

void attach_overlay_owner_and_clamp(SDL_Window *win) {
    if (!win) return;
    int ovl_w = 1280, ovl_h = 720;
    SDL_GetWindowSize(win, &ovl_w, &ovl_h);

    int disp = SDL_GetWindowDisplayIndex(g_main_window ? g_main_window : win);
    if (disp < 0) disp = 0;
    SDL_Rect usable{0, 0, 1920, 1080};
    if (SDL_GetDisplayUsableBounds(disp, &usable) != 0 || usable.w <= 0 || usable.h <= 0) {
        SDL_DisplayMode dm{};
        if (SDL_GetCurrentDisplayMode(disp, &dm) == 0 && dm.w > 0 && dm.h > 0) {
            usable = {0, 0, dm.w, dm.h};
        }
    }

    if (is_running_under_wine() && g_main_window) {
        int mw = 0, mh = 0, mx = 0, my = 0;
        SDL_GetWindowSize(g_main_window, &mw, &mh);
        SDL_GetWindowPosition(g_main_window, &mx, &my);
        if (mw >= 320 && mh >= 240) {
            SDL_SetWindowSize(win, mw, mh);
            SDL_SetWindowPosition(win, mx, my);
        }
    } else {
        int max_w = std::max(640, usable.w - 32);
        int max_h = std::max(420, usable.h - 32);
        int nw = std::min(ovl_w, max_w);
        int nh = std::min(ovl_h, max_h);
        if (nw != ovl_w || nh != ovl_h) {
            ovl_w = nw;
            ovl_h = nh;
            SDL_SetWindowSize(win, ovl_w, ovl_h);
        }
        int cx = usable.x + (usable.w - ovl_w) / 2;
        int cy = usable.y + (usable.h - ovl_h) / 2;
        if (g_main_window) {
            int mw = 0, mh = 0, mx = 0, my = 0;
            SDL_GetWindowSize(g_main_window, &mw, &mh);
            SDL_GetWindowPosition(g_main_window, &mx, &my);
            if (mw >= 320 && mh >= 240) {
                cx = mx + (mw - ovl_w) / 2;
                cy = my + (mh - ovl_h) / 2;
            }
        }
        cx = std::clamp(cx, usable.x + 16, usable.x + usable.w - ovl_w - 16);
        cy = std::clamp(cy, usable.y + 16, usable.y + usable.h - ovl_h - 16);
        SDL_SetWindowPosition(win, cx, cy);
    }
#ifdef _WIN32
    SDL_SysWMinfo ovl_wm{};
    SDL_VERSION(&ovl_wm.version);
    if (SDL_GetWindowWMInfo(win, &ovl_wm) && ovl_wm.info.win.window) {
        HWND ovl_hwnd = ovl_wm.info.win.window;
        if (g_main_window) {
            SDL_SysWMinfo main_wm{};
            SDL_VERSION(&main_wm.version);
            if (SDL_GetWindowWMInfo(g_main_window, &main_wm) && main_wm.info.win.window) {
                HWND main_hwnd = main_wm.info.win.window;
                SetWindowLongPtrW(ovl_hwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(main_hwnd));
                SetWindowPos(main_hwnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
        }
    }
#endif
}

void raise_window_topmost(SDL_Window *win) {
    if (!win) return;
    attach_overlay_owner_and_clamp(win);
    SDL_SetWindowAlwaysOnTop(win, SDL_TRUE);
    SDL_ShowWindow(win);
    SDL_RaiseWindow(win);
    SDL_SetWindowInputFocus(win);
#ifdef _WIN32
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (SDL_GetWindowWMInfo(win, &wm) && wm.info.win.window) {
        HWND hwnd = wm.info.win.window;
        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        BringWindowToTop(hwnd);
        SetForegroundWindow(hwnd);
        SetActiveWindow(hwnd);
        SetFocus(hwnd);
    }
#endif
    if (is_running_under_wine() && g_main_window) {
        SDL_HideWindow(g_main_window);
    }
}

void restore_main_window_focus(void) {
    if (!g_main_window) return;
    SDL_RaiseWindow(g_main_window);
#ifdef _WIN32
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (SDL_GetWindowWMInfo(g_main_window, &wm) && wm.info.win.window) {
        SetForegroundWindow(wm.info.win.window);
    }
#endif
}

bool ensure_imgui_initialized(void) {
    if (g_imgui_ready) return true;
    if (!g_ovl_window) {
        int init_w = 1280, init_h = 720;
        GolemOverlay_GetRecommendedWindowSize(g_main_window, false, &init_w, &init_h);
        g_ovl_window = SDL_CreateWindow(
            "Body Harvest — Settings (F1)",
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            init_w,
            init_h,
            SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALWAYS_ON_TOP);
        if (!g_ovl_window) return false;
        if (is_running_under_wine()) {
            g_ovl_renderer = SDL_CreateRenderer(g_ovl_window, -1, SDL_RENDERER_SOFTWARE);
        } else {
            g_ovl_renderer = SDL_CreateRenderer(g_ovl_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
            if (!g_ovl_renderer) {
                g_ovl_renderer = SDL_CreateRenderer(g_ovl_window, -1, SDL_RENDERER_SOFTWARE);
            }
        }
        attach_overlay_owner_and_clamp(g_ovl_window);
        if (!g_ovl_renderer) {
            SDL_DestroyWindow(g_ovl_window);
            g_ovl_window = nullptr;
            return false;
        }
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad | ImGuiConfigFlags_NoMouseCursorChange;
    io.IniFilename = nullptr;

    if (!g_state_initialized) {
        g_state.theme.preset = GolemThemePreset::Obsidian;
        g_state_initialized = true;
    }
    GolemOverlay_InitContext(&g_fonts, g_state.theme, g_ovl_window);

    if (!ImGui_ImplSDL2_InitForSDLRenderer(g_ovl_window, g_ovl_renderer)) {
        return false;
    }
    ImGui_ImplSDL2_SetGamepadMode(ImGui_ImplSDL2_GamepadMode_Manual, nullptr, 0);
    if (!ImGui_ImplSDLRenderer2_Init(g_ovl_renderer)) {
        ImGui_ImplSDL2_Shutdown();
        return false;
    }
    SDL_StopTextInput();
    g_text_input_active = false;
    g_imgui_ready = true;
    return true;
}

void close_overlay_internal(void) {
    if (g_ovl_mode == OVL_MODE_BUG_REPORT && BhBugReport_IsActive()) {
        BhBugReport_Cancel();
    }
    destroy_bug_thumb_tex();
    g_ovl_mode = OVL_MODE_NONE;
    GolemOverlay_ResetGamepadNav(false, SDL_GetTicks());
    if (g_text_input_active) {
        SDL_StopTextInput();
        g_text_input_active = false;
    }
    if (is_running_under_wine() && g_main_window) {
        SDL_ShowWindow(g_main_window);
        restore_main_window_focus();
    }
    if (g_ovl_window) {
        SDL_HideWindow(g_ovl_window);
    }
    if (!is_running_under_wine()) {
        restore_main_window_focus();
    }
}

void sync_state_from_port(BhPortSettings *settings,
                          const BhOverlayStats *stats,
                          const char *settings_path,
                          const char *reports_dir,
                          const char *status_msg) {
    g_state.host.game_title = (stats && stats->rom_title) ? stats->rom_title : "Body Harvest";
    g_state.host.rom_id = (stats && stats->rom_id) ? stats->rom_id : "NBHE";
    g_state.host.platform = GolemPlatform::N64;
    g_state.host.renderer_name = (stats && stats->graphics_api) ? stats->graphics_api : "RT64 Vulkan";
    g_state.host.port_version = "Unified Port";
    g_state.host.allow_presentation_toggle = false;
    g_state.host.show_fast_forward_btn = false;
    g_state.host.show_bug_report_btn = true;
    g_state.host.pause_while_open = settings->pause_while_open;
    g_state.host.game_is_paused = (g_ovl_mode != OVL_MODE_NONE && settings->pause_while_open);
    g_state.host.presentation_mode = GolemPresentationMode::PopOutWindow;
    std::snprintf(g_state.status_msg, sizeof(g_state.status_msg), "%s", status_msg ? status_msg : "");

    /* Display */
    auto &d = g_state.display;
    d.graphics_api = settings->video.graphics_api;
    d.show_graphics_api = true;
    d.display_mode = settings->video.display_mode;
    d.native_res = settings->video.native_res;
    d.width = settings->video.width;
    d.height = settings->video.height;
    d.internal_scale = settings->video.internal_scale;
    d.msaa = settings->video.msaa;
    d.widescreen = settings->video.widescreen;
    d.has_widescreen_hud_option = false;
    d.fov = (settings->video.fov >= 45.0f && settings->video.fov <= 90.0f) ? settings->video.fov : 60.0f;
    d.fov_min = 45.0f;
    d.fov_max = 90.0f;
    d.fov_default = 60.0f;
    d.has_fov = true;
    d.show_hfov_calc = true;
    d.enhanced_visuals = settings->video.enhanced_visuals;
    d.enhanced_visuals_label = "Enhanced Visuals (32-bit Color / Hi-Res)";
    d.vsync = settings->video.vsync;
    d.fps_cap = settings->video.fps_cap;
    d.texture_filter = settings->video.texture_filter;
    d.sharpen = settings->video.sharpen;

    /* Audio */
    auto &a = g_state.audio;
    a.master_volume = settings->audio.master_volume;
    a.mute = settings->audio.mute;
    a.sample_rate = stats ? stats->sample_rate : 48000;
    a.queued_calls = stats ? stats->audio_calls : 0;
    a.fast_forward_speed = settings->fast_forward_speed;
    a.fast_forward_active = stats ? stats->fast_forward : false;

    /* Controls */
    auto &c = g_state.controls;
    c.smart_filter_enabled = true;
    c.classic_controls = settings->controls.classic_controls;
    c.custom_controls = settings->controls.custom_controls;
    c.profile_names = {"Classic", "Modern", "MKB", "Custom"};
    BhControlProfile cur_prof = BhControls_GetEffectiveProfile(&settings->controls);
    c.active_profile_idx = (int)cur_prof;
    c.active_mode_label = BhControls_ActiveModeDisplayName(&settings->controls);
    c.is_mouse_keyboard_profile = (cur_prof == BH_PROFILE_MKB);
    c.is_custom_profile = (cur_prof == BH_PROFILE_CUSTOM);

    char ctrl_name[128] = {};
    BhControls_GetControllerName(0, ctrl_name, sizeof(ctrl_name));
    c.active_controller_name = ctrl_name;
    c.swap_z_and_l = settings->controls.swap_z_and_l;
    c.has_swap_z_and_l = true;
    c.swap_stick_and_dpad = settings->controls.swap_left_stick_and_dpad;
    c.has_swap_stick_and_dpad = true;
    c.stick_deadzone = settings->controls.stick_deadzone;
    c.c_stick_threshold = settings->controls.c_stick_threshold;
    c.has_c_stick_threshold = true;
    c.trigger_threshold = settings->controls.trigger_threshold;
    c.rumble_enabled = settings->controls.rumble_enabled;
    c.has_twin_stick_tuning = true;
    c.twin_stick_sensitivity = settings->controls.twin_stick_sensitivity;
    c.mouse_sensitivity = settings->controls.mouse_sensitivity;
    c.ads_sensitivity_ratio = 0.80f;
    c.has_invert_look_x = true;
    c.invert_look_x = settings->controls.invert_look_x;
    c.invert_look_y = settings->controls.invert_look_y;

    c.mapping_bullets.clear();
    if (settings->controls.classic_controls) {
        c.controller_mapping_title = "Classic Controller Mapping (1:1 N64)";
        c.mapping_bullets.push_back("A -> A  |  X -> B  |  Start -> Start  |  RT -> R");
        c.mapping_bullets.push_back("Right Stick -> C-Buttons  |  Duplicates: B=C-Right, Y=C-Left, LB=C-Up, RB=C-Down");
        {
            char buf[160];
            std::snprintf(buf, sizeof(buf), "LT -> %s  |  Select -> %s",
                          settings->controls.swap_z_and_l ? "L (swapped)" : "Z",
                          settings->controls.swap_z_and_l ? "Z (swapped)" : "L");
            c.mapping_bullets.push_back(buf);
            std::snprintf(buf, sizeof(buf), "Left Stick -> %s  |  D-Pad -> %s",
                          settings->controls.swap_left_stick_and_dpad ? "N64 D-Pad (swapped)" : "N64 Analog Stick",
                          settings->controls.swap_left_stick_and_dpad ? "N64 Analog Stick (swapped)" : "N64 D-Pad");
            c.mapping_bullets.push_back(buf);
        }
    } else {
        c.controller_mapping_title = "Modern Twin-Stick Mapping";
        c.mapping_bullets.push_back("Left Stick: Decoupled Move/Strafe (Menu D-Pad)  |  Right Stick: Full 360/Pitch Camera");
        c.mapping_bullets.push_back("RT: Fire (Z)  |  LT: Manual Aim (R)  |  LB: L  |  R3: Recenter Camera");
        c.mapping_bullets.push_back("A: Action/Gas  |  B: Brake/Cancel  |  X: C-Down  |  Y: C-Up  |  D-Pad: D-Pad  |  Start: Pause");
    }
    c.mkb_mapping_bullets.clear();
    c.mkb_mapping_bullets.push_back("WASD: Move/Strafe (W/S Gas/Brake in Vehicles)  |  Mouse: 1:1 Look  |  Wheel: D-Pad Up/Down");
    c.mkb_mapping_bullets.push_back("LMB: Fire (Z)  |  RMB: Manual Aim (R)  |  F/E: Use/C-Down  |  Q: L  |  V/Tab: C-Up  |  R/MMB: Recenter");

    int cap_idx = -1;
    bool capturing = BhControls_IsCapturing(&cap_idx);
    c.custom_bindings.resize(BH_KB_COUNT);
    for (int i = 0; i < BH_KB_COUNT; i++) {
        c.custom_bindings[i].action_name = BhControls_GetN64ActionName(i);
        char bstr[64] = {};
        BhControls_FormatBinding(&settings->controls.custom_bindings[i], bstr, sizeof(bstr));
        c.custom_bindings[i].assigned_text = bstr;
        c.custom_bindings[i].is_capturing = (capturing && cap_idx == i);
    }

    BhXboxInput xb{};
    BhControls_GetLastXboxInput(0, &xb);
    GolemPadLiveState lp{};
    lp.lx = xb.lx;
    lp.ly = xb.ly;
    lp.rx = xb.rx;
    lp.ry = xb.ry;
    lp.lt = xb.lt;
    lp.rt = xb.rt;
    lp.has_right_stick = true;
    if (xb.a) lp.buttons_mask |= (1u << 0);
    if (xb.b) lp.buttons_mask |= (1u << 1);
    if (xb.x) lp.buttons_mask |= (1u << 2);
    if (xb.y) lp.buttons_mask |= (1u << 3);
    if (xb.lb) lp.buttons_mask |= (1u << 4);
    if (xb.rb) lp.buttons_mask |= (1u << 5);
    if (xb.back_select) lp.buttons_mask |= (1u << 6);
    if (xb.start) lp.buttons_mask |= (1u << 7);
    if (xb.l3) lp.buttons_mask |= (1u << 8);
    if (xb.r3) lp.buttons_mask |= (1u << 9);
    if (xb.dpad_up) lp.buttons_mask |= (1u << 10);
    if (xb.dpad_down) lp.buttons_mask |= (1u << 11);
    if (xb.dpad_left) lp.buttons_mask |= (1u << 12);
    if (xb.dpad_right) lp.buttons_mask |= (1u << 13);
    c.live_pad = lp;
    c.live_buttons_raw = stats ? stats->pad0.buttons : 0;
    c.live_stick_x = stats ? (int)stats->pad0.stick_x : 0;
    c.live_stick_y = stats ? (int)stats->pad0.stick_y : 0;

    /* Hotkeys */
    if (g_state.hotkeys.entries.empty()) {
        g_state.hotkeys.entries = {
            {"overlay",    "Settings Menu",     "Toggle F1 settings window",            "F1 / Select+Start", "F1 / Select+Start", false},
            {"quicksave",  "Quick Save",        "Save slot 0 RAM + overlay snapshot",   "F5 / Select+R1",    "F5 / Select+R1",    false},
            {"fastfwd",    "Fast-Forward",      "Toggle speed multiplier",              "F8 / Select+R3",    "F8 / Select+R3",    false},
            {"quickload",  "Quick Load",        "Restore slot 0 RAM + overlay snapshot","F9 / Select+L1",    "F9 / Select+L1",    false},
            {"fullscreen", "Toggle Fullscreen", "Switch Windowed / Borderless",         "F11", "F11", false},
        };
        if (GolemOverlay_IsBugReportingEnabled()) {
            g_state.hotkeys.entries.push_back(
                {"bugreport",  "Bug Report",        "Capture screenshot + 20s audio ZIP",   "F12", "F12", false});
        }
    }

    /* Saves */
    if (g_state.saves.slots.size() != 1) {
        g_state.saves.slots.resize(1);
    }
    g_state.saves.active_slot = 0;
    g_state.saves.slots[0].slot_index = 0;
    const char *slot_path = BhSaveState_GetPath();
    bool slot_exists = false;
    uint64_t slot_size = 0;
    if (slot_path && slot_path[0]) {
        std::error_code ec;
        if (std::filesystem::exists(slot_path, ec)) {
            slot_exists = true;
            slot_size = (uint64_t)std::filesystem::file_size(slot_path, ec);
        }
    }
    g_state.saves.slots[0].exists = slot_exists;
    g_state.saves.slots[0].size_bytes = slot_size;
    g_state.saves.slots[0].label = slot_exists ? "Quick Save Slot 0" : "";
    g_state.saves.slots[0].timestamp = slot_exists ? "Ready in userdata/savestates/" : "";

    /* System */
    g_state.system.media_label = "External Read-Only Retail ROM (.v64 / .z64 / .n64)";
    g_state.system.media_path = settings->rom_path;
    g_state.system.media_valid = std::filesystem::exists(settings->rom_path);
    g_state.system.rom_or_disc_id = (stats && stats->rom_id) ? stats->rom_id : "NBHE";
    g_state.system.settings_path = settings_path ? settings_path : "";
    if (settings_path && settings_path[0]) {
        std::filesystem::path sp(settings_path);
        g_state.system.userdata_dir = sp.parent_path().string();
        g_state.system.memcard_dir = (sp.parent_path() / "memcard").string();
    }
    if (g_state.system.about_lines.empty()) {
        g_state.system.about_lines = {
            "Body Harvest — Semantic C99 + N64Recomp + RSPRecomp",
            "RT64 Vulkan/SPIR-V Renderer + Shared Golem F1 Overlay Kit",
        };
    }

    /* Debug */
    uint64_t now_c = SDL_GetPerformanceCounter();
    uint64_t freq = SDL_GetPerformanceFrequency();
    if (g_last_perf_counter != 0 && freq > 0) {
        float dt_ms = (float)(((double)(now_c - g_last_perf_counter) * 1000.0) / (double)freq);
        g_state.debug.frame_time_ms = dt_ms;
        g_state.debug.fps = (dt_ms > 0.05f) ? (1000.0f / dt_ms) : 60.0f;
        g_state.debug.frame_times[g_state.debug.frame_time_offset] = dt_ms;
        g_state.debug.frame_time_offset = (g_state.debug.frame_time_offset + 1) % 120;
    }
    g_last_perf_counter = now_c;
    g_state.debug.dl_or_draw_calls = stats ? stats->dl_count : 0;
    g_state.debug.frame_count = stats ? stats->frame_count : 0;
    g_state.debug.audio_buffers = stats ? stats->audio_calls : 0;

    /* Bug Report */
    auto &br = g_state.bug_report;
    br.active = BhBugReport_IsActive();
    const char *rid = BhBugReport_ActiveId();
    br.report_id = rid ? rid : "";
    br.has_shot = BhBugReport_HasShot();
    br.has_audio = BhBugReport_HasAudio();
    br.has_savestate = false;
    br.shot_bytes = br.has_shot ? BhBugReport_ShotBytes() : 0;
    br.audio_bytes = br.has_audio ? BhBugReport_AudioBytes() : 0;
    br.base_bytes = BhBugReport_BaseBytes();
    br.reports_dir = reports_dir ? reports_dir : "";
    br.shot_thumb_tex_id = reinterpret_cast<ImTextureID>(g_bug_thumb_tex);
    br.shot_thumb_w = g_bug_thumb_w;
    br.shot_thumb_h = g_bug_thumb_h;
}

void sync_state_back_to_port(BhPortSettings *settings) {
    settings->pause_while_open = g_state.host.pause_while_open;
    const auto &d = g_state.display;
    std::snprintf(settings->video.graphics_api, sizeof(settings->video.graphics_api), "%s", d.graphics_api.c_str());
    settings->video.display_mode = d.display_mode;
    settings->video.native_res = d.native_res;
    settings->video.width = d.width;
    settings->video.height = d.height;
    settings->video.internal_scale = d.internal_scale;
    settings->video.msaa = d.msaa;
    settings->video.widescreen = d.widescreen;
    settings->video.enhanced_visuals = d.enhanced_visuals;
    settings->video.vsync = d.vsync;
    settings->video.fps_cap = d.fps_cap;
    settings->video.texture_filter = d.texture_filter;
    settings->video.sharpen = d.sharpen;
    settings->video.fov = (d.fov >= 45.0f && d.fov <= 90.0f) ? d.fov : 60.0f;

    const auto &a = g_state.audio;
    settings->audio.master_volume = a.master_volume;
    settings->audio.mute = a.mute;
    settings->fast_forward_speed = a.fast_forward_speed;

    const auto &c = g_state.controls;
    settings->controls.classic_controls = c.classic_controls;
    settings->controls.custom_controls = c.custom_controls;
    std::snprintf(settings->controls.profile_name, sizeof(settings->controls.profile_name), "%s",
                  c.custom_controls ? "Custom" : "Auto");
    settings->controls.swap_z_and_l = c.swap_z_and_l;
    settings->controls.swap_left_stick_and_dpad = c.swap_stick_and_dpad;
    settings->controls.stick_deadzone = c.stick_deadzone;
    settings->controls.c_stick_threshold = c.c_stick_threshold;
    settings->controls.trigger_threshold = c.trigger_threshold;
    settings->controls.rumble_enabled = c.rumble_enabled;
    settings->controls.twin_stick_sensitivity = c.twin_stick_sensitivity;
    settings->controls.mouse_sensitivity = c.mouse_sensitivity;
    settings->controls.invert_look_x = c.invert_look_x;
    settings->controls.invert_look_y = c.invert_look_y;

    std::snprintf(settings->rom_path, sizeof(settings->rom_path), "%s", g_state.system.media_path.c_str());
}

} // namespace

bool BhOverlay_Init(void) {
    return true;
}

void BhOverlay_SetMainWindow(void *sdl_window) {
    g_main_window = static_cast<SDL_Window *>(sdl_window);
}

void BhOverlay_Shutdown(void) {
    if (BhBugReport_IsActive()) {
        BhBugReport_Cancel();
    }
    if (g_text_input_active) {
        SDL_StopTextInput();
        g_text_input_active = false;
    }
    destroy_bug_thumb_tex();
    if (g_imgui_ready) {
        ImGui_ImplSDLRenderer2_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        g_imgui_ready = false;
    }
    if (g_ovl_renderer) {
        SDL_DestroyRenderer(g_ovl_renderer);
        g_ovl_renderer = nullptr;
    }
    if (g_ovl_window) {
        SDL_DestroyWindow(g_ovl_window);
        g_ovl_window = nullptr;
    }
    g_ovl_mode = OVL_MODE_NONE;
    GolemOverlay_ShutdownGamepadNav();
}

void BhOverlay_SetOpen(bool open) {
    if (open) {
        if (g_ovl_mode == OVL_MODE_BUG_REPORT && BhBugReport_IsActive()) {
            BhBugReport_Cancel();
        }
        g_ovl_mode = OVL_MODE_SETTINGS;
        g_state.active_tab = GolemOverlayTab::QuickMenu;
        GolemOverlay_ResetGamepadNav(true, SDL_GetTicks());
        if (ensure_imgui_initialized() && g_ovl_window) {
            int w = 1280, h = 720;
            GolemOverlay_GetRecommendedWindowSize(g_main_window ? (void *)g_main_window : (void *)g_ovl_window, false, &w, &h);
            SDL_SetWindowTitle(g_ovl_window, "Body Harvest — Settings (F1)");
            SDL_SetWindowSize(g_ovl_window, w, h);
            SDL_SetWindowPosition(g_ovl_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
            raise_window_topmost(g_ovl_window);
        }
    } else {
        close_overlay_internal();
    }
}

bool BhOverlay_IsOpen(void) {
    return g_ovl_mode != OVL_MODE_NONE;
}

void BhOverlay_OpenBugReportModal(void) {
    if (!GolemOverlay_IsBugReportingEnabled()) {
        return;
    }
    g_ovl_mode = OVL_MODE_BUG_REPORT;
    g_state.bug_report.note[0] = '\0';
    g_state.bug_report.include_shot = BhBugReport_HasShot();
    g_state.bug_report.include_audio = false;
    g_state.bug_report.include_savestate = false;
    g_state.bug_report.focus_note = true;
    if (ensure_imgui_initialized() && g_ovl_window) {
        int w = 1024, h = 640;
        GolemOverlay_GetRecommendedWindowSize(g_main_window ? (void *)g_main_window : (void *)g_ovl_window, true, &w, &h);
        SDL_SetWindowTitle(g_ovl_window, "Body Harvest — Report Bug (F12)");
        SDL_SetWindowSize(g_ovl_window, w, h);
        SDL_SetWindowPosition(g_ovl_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        raise_window_topmost(g_ovl_window);
    }
}

void BhOverlay_SetBugReportThumbRgba(const uint8_t *rgba, int w, int h, int pitch) {
    destroy_bug_thumb_tex();
    if (!rgba || w <= 0 || h <= 0 || pitch <= 0) return;
    if (!ensure_imgui_initialized() || !g_ovl_renderer) return;
    g_bug_thumb_tex = SDL_CreateTexture(
        g_ovl_renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!g_bug_thumb_tex) return;
    if (SDL_UpdateTexture(g_bug_thumb_tex, nullptr, rgba, pitch) != 0) {
        destroy_bug_thumb_tex();
        return;
    }
    g_bug_thumb_w = w;
    g_bug_thumb_h = h;
}

bool BhOverlay_IsBugReportOpen(void) {
    return g_ovl_mode == OVL_MODE_BUG_REPORT;
}

bool BhOverlay_IsOverlayWindowId(unsigned window_id) {
    return g_ovl_window && SDL_GetWindowID(g_ovl_window) == window_id;
}

bool BhOverlay_ProcessSdlEvent(const SDL_Event *ev) {
    if (!g_imgui_ready || !ev) return false;
    if (ev->type == SDL_CONTROLLERDEVICEADDED || ev->type == SDL_CONTROLLERDEVICEREMOVED) {
        ImGui_ImplSDL2_ProcessEvent(ev);
        return g_ovl_mode != OVL_MODE_NONE;
    }
    if (g_ovl_mode == OVL_MODE_NONE) return false;
    ImGui_ImplSDL2_ProcessEvent(ev);
    return true;
}

unsigned BhOverlay_Render(BhPortSettings *settings,
                          const BhOverlayStats *stats,
                          const char *settings_path,
                          const char *reports_dir,
                          char *status_msg,
                          size_t status_cap) {
    if (g_ovl_mode == OVL_MODE_NONE || !settings) return 0;
    if (!ensure_imgui_initialized()) return 0;

    if (is_running_under_wine()) {
        static uint32_t s_last_sw_ms = 0;
        const uint32_t tick_ms = SDL_GetTicks();
        if (s_last_sw_ms != 0 && (tick_ms - s_last_sw_ms) < 15u) {
            return 0;
        }
        s_last_sw_ms = tick_ms;
    }

    unsigned port_flags = 0;

    if (BhControls_GetEffectiveProfile(&settings->controls) == BH_PROFILE_CUSTOM) {
        if (BhControls_PollCapture(&settings->controls)) {
            port_flags |= 1u;
        }
    }

    sync_state_from_port(settings, stats, settings_path, reports_dir, status_msg);

    g_state.host.on_pause_while_open_changed = [settings, &port_flags](bool pause) {
        settings->pause_while_open = pause;
        port_flags |= 1u;
    };

    g_state.controls.on_classic_changed = [settings, &port_flags](bool classic) {
        BhControls_CancelCapture();
        settings->controls.classic_controls = classic;
        port_flags |= 1u;
    };
    g_state.controls.on_custom_changed = [settings, &port_flags](bool custom) {
        BhControls_CancelCapture();
        settings->controls.custom_controls = custom;
        std::snprintf(settings->controls.profile_name, sizeof(settings->controls.profile_name), "%s",
                      custom ? "Custom" : "Auto");
        port_flags |= 1u;
    };
    g_state.controls.on_profile_changed = [settings, &port_flags](int idx) {
        BhControls_CancelCapture();
        auto prof = (BhControlProfile)std::clamp(idx, 0, (int)BH_PROFILE_COUNT - 1);
        settings->controls.custom_controls = (prof == BH_PROFILE_CUSTOM);
        settings->controls.classic_controls = (prof == BH_PROFILE_CLASSIC);
        std::snprintf(settings->controls.profile_name, sizeof(settings->controls.profile_name), "%s",
                      BhControls_ProfileDisplayName(prof));
        port_flags |= 1u;
    };
    g_state.controls.on_begin_bind = [](int row) { BhControls_BeginCapture(row); };
    g_state.controls.on_cancel_bind = []() { BhControls_CancelCapture(); };
    g_state.controls.on_clear_bind = [settings, &port_flags](int row) {
        int cap_idx = -1;
        if (BhControls_IsCapturing(&cap_idx) && cap_idx == row) BhControls_CancelCapture();
        if (row >= 0 && row < BH_KB_COUNT) {
            settings->controls.custom_bindings[row] = BhCustomBinding{BH_BIND_NONE, 0, 0};
            port_flags |= 1u;
        }
    };
    g_state.controls.on_reset_bindings = [settings, &port_flags]() {
        BhControls_CancelCapture();
        BhControls_InitDefaultCustomBindings(settings->controls.custom_bindings);
        port_flags |= 1u;
    };
    g_state.controls.on_test_rumble = []() {
        BhControls_SetRumble(0, 0.75f, 0.85f, 350);
    };

    g_state.mods.on_open_mods_folder = []() {
        if (!g_state.system.userdata_dir.empty()) {
            std::filesystem::path mods_dir = std::filesystem::path(g_state.system.userdata_dir).parent_path() / "mods";
            GolemDialog_OpenFolder(mods_dir.string().c_str());
        }
    };

    g_state.system.on_reset_media_path = []() {
        g_state.system.media_path = port_default_rom_path();
    };

    g_state.bug_report.on_save = [status_msg, status_cap](const char *note, bool inc_shot, bool inc_audio, bool) -> bool {
        char zip_out[768] = {};
        if (BhBugReport_Save(note, inc_shot, inc_audio, zip_out, sizeof(zip_out))) {
            if (status_msg && status_cap > 0) {
                std::snprintf(status_msg, status_cap, "Bug report saved: %s", zip_out);
            }
            return true;
        }
        return false;
    };
    g_state.bug_report.on_cancel = []() { BhBugReport_Cancel(); };

    int ow = 1280, oh = 720;
    SDL_GetWindowSize(g_ovl_window, &ow, &oh);
    GolemOverlay_SyncScaleForSize(g_state.theme, (float)ow, (float)oh, true);

    bool pad_suppress = false;
    {
        int cap_idx = -1;
        pad_suppress = BhControls_IsCapturing(&cap_idx);
        for (const auto &hk : g_state.hotkeys.entries) {
            if (hk.capturing) { pad_suppress = true; break; }
        }
    }

    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    GolemOverlay_PollGamepadNav(SDL_GetTicks(), pad_suppress);
    ImGui::NewFrame();

    ImGuiIO &io = ImGui::GetIO();
    if (io.WantTextInput && !g_text_input_active) {
        SDL_StartTextInput();
        g_text_input_active = true;
    } else if (!io.WantTextInput && g_text_input_active) {
        SDL_StopTextInput();
        g_text_input_active = false;
    }

    const BhOverlayMode prev_mode = g_ovl_mode;
    unsigned golem_acts = 0;
    const uint32_t now_ms = SDL_GetTicks();
    if (g_ovl_mode == OVL_MODE_BUG_REPORT) {
        golem_acts = GolemOverlay_RenderBugReportModal(g_state, true);
    } else {
        golem_acts = GolemOverlay_RenderMain(g_state, true, now_ms);
        if (g_state.theme_inspector_open) {
            if (GolemOverlay_RenderThemeInspector(g_state, &g_state.theme_inspector_open)) {
                golem_acts |= GOLEM_ACT_THEME_CHANGED;
            }
        }
    }

    if (golem_acts & GOLEM_ACT_THEME_CHANGED) {
        GolemOverlay_ApplyTheme(g_state.theme);
    }

    sync_state_back_to_port(settings);

    if (golem_acts & GOLEM_ACT_SETTINGS_CHANGED) port_flags |= 1u;
    if (golem_acts & GOLEM_ACT_VIDEO_CHANGED)    port_flags |= 2u;
    if (golem_acts & GOLEM_ACT_ROM_APPLY)        port_flags |= 4u;
    if (golem_acts & GOLEM_ACT_SAVE_SLOT)        port_flags |= 8u;
    if (golem_acts & GOLEM_ACT_LOAD_SLOT)        port_flags |= 16u;
    if (prev_mode == OVL_MODE_SETTINGS && (golem_acts & GOLEM_ACT_BUG_REPORT)) port_flags |= 32u;
    if (golem_acts & GOLEM_ACT_RELOAD_PORT)      port_flags |= 64u;
    if (golem_acts & GOLEM_ACT_RESET_PORT)       port_flags |= 64u;
    if (golem_acts & GOLEM_ACT_QUIT_PORT)        port_flags |= 128u;

    if (golem_acts & GOLEM_ACT_CLOSE_OVERLAY) {
        close_overlay_internal();
    }

    ImGui::Render();
    SDL_SetRenderDrawColor(g_ovl_renderer, 16, 19, 25, 255);
    SDL_RenderClear(g_ovl_renderer);
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), g_ovl_renderer);
    SDL_RenderPresent(g_ovl_renderer);

    return port_flags;
}
