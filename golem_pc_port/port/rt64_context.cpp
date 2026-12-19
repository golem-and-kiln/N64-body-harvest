#ifdef _WIN32
#include <windows.h>
#include <unknwn.h>
#include <objidl.h>
#endif

#include "rt64_context.hpp"

#include "gbi/rt64_gbi_f3d.h"
#include "gbi/rt64_gbi_f3dex.h"
#include "gbi/rt64_gbi_rdp.h"
#include "hle/rt64_application.h"
#include "librecomp/game.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <unordered_map>

namespace {
std::mutex g_vs_mutex;
BhVideoSettings g_vs{};
bool g_vs_set = false;
std::string g_rt64_data_dir = "userdata/rt64";
std::atomic<uint64_t> g_dl_count{0};
std::atomic<uint64_t> g_frame_count{0};
std::atomic<uint32_t> g_screen_updates{0};
std::atomic<uint32_t> g_screen_fb{0};
std::atomic<int> g_chosen_api_enum{0}; /* 0=Vulkan, 1=D3D12, 2=Auto */
std::atomic<float> g_user_fov{60.0f};
std::unordered_map<RT64::GBI *, RT64::GBIFunction> g_orig_mtx_map;
RT64::GBI *g_active_gbi = nullptr;
HWND g_active_hwnd = nullptr;

static void bh_fov_scale_mtx(RT64::State *state, RT64::DisplayList **dl, uint8_t opcode) {
    auto it = g_orig_mtx_map.find(g_active_gbi);
    if (it == g_orig_mtx_map.end() || !it->second) return;
    RT64::GBIFunction orig_fn = it->second;

    const float user_fov = g_user_fov.load(std::memory_order_relaxed);
    const bool is_proj = (opcode == 0xDAu)
        ? (((*dl)->p0(0, 8) & 0x04u) != 0u)
        : (((*dl)->p0(16, 8) & 0x01u) != 0u);
    if (!is_proj || std::fabs(user_fov - 60.0f) < 0.05f || !state->RDRAM) {
        orig_fn(state, dl);
        return;
    }

    const uint32_t addr = state->rsp->fromSegmentedMasked((*dl)->w1);
    if (addr > 0x00800000u - sizeof(RT64::FixedMatrix)) {
        orig_fn(state, dl);
        return;
    }

    auto *fm = reinterpret_cast<RT64::FixedMatrix *>(state->fromRDRAM(addr));
    auto read_m = [fm](int i, int j) -> float {
        const int xj = j ^ 1;
        const uint32_t w = (uint32_t(uint16_t(fm->integer[i][xj])) << 16) | fm->frac[i][xj];
        return int32_t(w) / 65536.0f;
    };
    const float m00 = read_m(0, 0);
    const float m11 = read_m(1, 1);
    const float m23 = read_m(2, 3);
    const float m33 = read_m(3, 3);
    if (std::fabs(m33) >= 0.05f || m23 >= -0.25f || m00 <= 0.05f || m11 <= 0.05f) {
        orig_fn(state, dl);
        return;
    }

    constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
    const float k = std::tan(30.0f * kDegToRad) / std::tan(user_fov * 0.5f * kDegToRad);
    RT64::FixedMatrix backup = *fm;
    auto write_m = [fm](int i, int j, float v) {
        const int xj = j ^ 1;
        const int32_t fx = static_cast<int32_t>(std::lround(v * 65536.0f));
        fm->integer[i][xj] = static_cast<int16_t>((fx >> 16) & 0xFFFF);
        fm->frac[i][xj] = static_cast<uint16_t>(fx & 0xFFFF);
    };
    write_m(0, 0, m00 * k);
    write_m(1, 1, m11 * k);
    orig_fn(state, dl);
    *fm = backup;
}

static void bh_fov_mtx_f3d(RT64::State *state, RT64::DisplayList **dl) {
    bh_fov_scale_mtx(state, dl, 0x01u);
}

static void bh_fov_mtx_f3dex2(RT64::State *state, RT64::DisplayList **dl) {
    bh_fov_scale_mtx(state, dl, 0xDAu);
}

static void bh_install_fov_hook(RT64::GBI *gbi) {
    g_active_gbi = gbi;
    if (!gbi) return;
    if (gbi->ucode == RT64::GBIUCode::F3DEX2) {
        if (gbi->map[0xDA] && gbi->map[0xDA] != &bh_fov_mtx_f3dex2) {
            g_orig_mtx_map[gbi] = gbi->map[0xDA];
            gbi->map[0xDA] = &bh_fov_mtx_f3dex2;
        }
    } else if (gbi->map[0x01] && gbi->map[0x01] != &bh_fov_mtx_f3d) {
        g_orig_mtx_map[gbi] = gbi->map[0x01];
        gbi->map[0x01] = &bh_fov_mtx_f3d;
    }
}

static uint8_t s_dmem[0x1000]{};
static uint8_t s_imem[0x1000]{};
static uint8_t s_header[0x40]{};
static uint32_t s_mi_intr = 0;
static uint32_t s_dpc_regs[8]{};

static void dummy_check_interrupts(void) {}

static void bh_l3dex_line3d(RT64::State *, RT64::DisplayList **) {
    /* L3DEX 1.21 G_LINE3D (0xB5): RT64 HLE does not rasterize 3D lines yet;
       safe no-op so mid-DL F3DEX <-> L3DEX switches and G_ENDDL work cleanly. */
}

static void apply_video_to_rt64(const BhVideoSettings &vs, RT64::UserConfiguration &uc, bool developer_mode) {
    if (strcmp(vs.graphics_api, "d3d12") == 0) {
        uc.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::D3D12;
    } else if (strcmp(vs.graphics_api, "auto") == 0) {
        uc.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Automatic;
    } else {
        uc.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
    }

    int scale = vs.internal_scale;
    if (scale < 1) scale = 1;
    if (scale > 4) scale = 4;

    if (vs.native_res || vs.width <= 0 || vs.height <= 0) {
        uc.resolution = RT64::UserConfiguration::Resolution::WindowIntegerScale;
        uc.resolutionMultiplier = 1.0;
    } else {
        uc.resolution = RT64::UserConfiguration::Resolution::Manual;
        uc.resolutionMultiplier = static_cast<double>(scale);
    }

    uc.downsampleMultiplier = 1;
    uc.displayBuffering = RT64::UserConfiguration::DisplayBuffering::Triple;
    uc.presentWait = RT64::UserConfiguration::PresentWait::Automatic;

    if (vs.msaa == 2) uc.antialiasing = RT64::UserConfiguration::Antialiasing::MSAA2X;
    else if (vs.msaa == 4) uc.antialiasing = RT64::UserConfiguration::Antialiasing::MSAA4X;
    else if (vs.msaa == 8) uc.antialiasing = RT64::UserConfiguration::Antialiasing::MSAA8X;
    else uc.antialiasing = RT64::UserConfiguration::Antialiasing::None;

    uc.filtering = (vs.texture_filter == 1) ? RT64::UserConfiguration::Filtering::Nearest
                                            : RT64::UserConfiguration::Filtering::AntiAliasedPixelScaling;
    uc.aspectRatio = vs.widescreen ? RT64::UserConfiguration::AspectRatio::Expand
                                   : RT64::UserConfiguration::AspectRatio::Original;
    uc.extAspectRatio = uc.aspectRatio;
    uc.upscale2D = RT64::UserConfiguration::Upscale2D::ScaledOnly;
    uc.threePointFiltering = true;

    if (vs.fps_cap == 0) {
        uc.refreshRate = RT64::UserConfiguration::RefreshRate::Display;
        uc.refreshRateTarget = 60;
    } else if (vs.fps_cap > 60) {
        uc.refreshRate = RT64::UserConfiguration::RefreshRate::Manual;
        uc.refreshRateTarget = std::clamp(vs.fps_cap, 60, 240);
    } else {
        uc.refreshRate = RT64::UserConfiguration::RefreshRate::Original;
        uc.refreshRateTarget = 60;
    }

    uc.internalColorFormat = vs.enhanced_visuals
        ? RT64::UserConfiguration::InternalColorFormat::High
        : RT64::UserConfiguration::InternalColorFormat::Standard;
    uc.hardwareResolve = RT64::UserConfiguration::HardwareResolve::Automatic;
    uc.developerMode = developer_mode;
    uc.validate();
}

static ultramodern::renderer::SetupResult map_setup_result(RT64::Application::SetupResult res) {
    using RS = RT64::Application::SetupResult;
    using US = ultramodern::renderer::SetupResult;
    switch (res) {
    case RS::Success:                  return US::Success;
    case RS::DynamicLibrariesNotFound: return US::DynamicLibrariesNotFound;
    case RS::InvalidGraphicsAPI:       return US::InvalidGraphicsAPI;
    case RS::GraphicsAPINotFound:      return US::GraphicsAPINotFound;
    case RS::GraphicsDeviceNotFound:
    default:                           return US::GraphicsDeviceNotFound;
    }
}

class BhRt64Context final : public ultramodern::renderer::RendererContext {
public:
    BhRt64Context(uint8_t *rdram, ultramodern::renderer::WindowHandle window_handle, bool developer_mode)
        : rdram_(rdram), dev_mode_(developer_mode) {
        g_active_hwnd = window_handle.window;

        std::span<const uint8_t> rom = recomp::get_rom();
        if (rom.size() >= sizeof(s_header)) {
            memcpy(s_header, rom.data(), sizeof(s_header));
        }

        ultramodern::renderer::ViRegs *vi = ultramodern::renderer::get_vi_regs();

        RT64::Application::Core core{};
        core.window = window_handle.window;
        core.HEADER = s_header;
        core.RDRAM = rdram;
        core.DMEM = s_dmem;
        core.IMEM = s_imem;
        core.MI_INTR_REG = &s_mi_intr;
        core.DPC_START_REG = &s_dpc_regs[0];
        core.DPC_END_REG = &s_dpc_regs[1];
        core.DPC_CURRENT_REG = &s_dpc_regs[2];
        core.DPC_STATUS_REG = &s_dpc_regs[3];
        core.DPC_CLOCK_REG = &s_dpc_regs[4];
        core.DPC_BUFBUSY_REG = &s_dpc_regs[5];
        core.DPC_PIPEBUSY_REG = &s_dpc_regs[6];
        core.DPC_TMEM_REG = &s_dpc_regs[7];
        core.VI_STATUS_REG = &vi->VI_STATUS_REG;
        core.VI_ORIGIN_REG = &vi->VI_ORIGIN_REG;
        core.VI_WIDTH_REG = &vi->VI_WIDTH_REG;
        core.VI_INTR_REG = &vi->VI_INTR_REG;
        core.VI_V_CURRENT_LINE_REG = &vi->VI_V_CURRENT_LINE_REG;
        core.VI_TIMING_REG = &vi->VI_TIMING_REG;
        core.VI_V_SYNC_REG = &vi->VI_V_SYNC_REG;
        core.VI_H_SYNC_REG = &vi->VI_H_SYNC_REG;
        core.VI_LEAP_REG = &vi->VI_LEAP_REG;
        core.VI_H_START_REG = &vi->VI_H_START_REG;
        core.VI_V_START_REG = &vi->VI_V_START_REG;
        core.VI_V_BURST_REG = &vi->VI_V_BURST_REG;
        core.VI_X_SCALE_REG = &vi->VI_X_SCALE_REG;
        core.VI_Y_SCALE_REG = &vi->VI_Y_SCALE_REG;
        core.checkInterrupts = dummy_check_interrupts;

        std::string data_dir;
        {
            std::lock_guard<std::mutex> lock(g_vs_mutex);
            data_dir = g_rt64_data_dir;
        }
        std::error_code ec;
        std::filesystem::create_directories(data_dir, ec);

        RT64::ApplicationConfiguration app_cfg{};
        app_cfg.appId = "bh_port";
        app_cfg.dataPath = data_dir;
        app_cfg.detectDataPath = false;
        app_cfg.useConfigurationFile = false;

        app_ = std::make_unique<RT64::Application>(core, app_cfg);
        app_->emulatorConfig.framebuffer.renderToRAM = false;
        app_->emulatorConfig.framebuffer.copyWithGPU = true;
        app_->enhancementConfig.textureLOD.scale = false;
        {
            std::lock_guard<std::mutex> lock(g_vs_mutex);
            if (!g_vs_set) {
                BhPortSettings def{};
                port_settings_default(&def);
                g_vs = def.video;
                g_vs_set = true;
            }
            apply_video_to_rt64(g_vs, app_->userConfig, dev_mode_);
        }

        const uint32_t tid = (window_handle.thread_id != static_cast<DWORD>(-1))
            ? static_cast<uint32_t>(window_handle.thread_id)
            : static_cast<uint32_t>(GetCurrentThreadId());

        RT64::Application::SetupResult sr = app_->setup(tid);
        setup_result = map_setup_result(sr);
        valid_ = (sr == RT64::Application::SetupResult::Success);
        if (!valid_) {
            fprintf(stderr, "[RT64] setup failed (%d, api=%d)\n",
                    static_cast<int>(sr), static_cast<int>(app_->chosenGraphicsAPI));
        }

        if (app_->chosenGraphicsAPI == RT64::UserConfiguration::GraphicsAPI::D3D12) {
            chosen_api = ultramodern::renderer::GraphicsApi::D3D12;
            g_chosen_api_enum.store(1);
        } else {
            chosen_api = ultramodern::renderer::GraphicsApi::Vulkan;
            g_chosen_api_enum.store(0);
        }

        if (valid_) {
            app_->updateUserConfig(false);
            app_->updateEnhancementConfig();
            app_->updateEmulatorConfig();
        }
        if (valid_ && app_->interpreter) {
            RT64::GBI &l3dex_gbi =
                app_->interpreter->gbiManager.gbiCache[static_cast<uint32_t>(RT64::GBIUCode::Unknown)];
            l3dex_gbi.ucode = RT64::GBIUCode::F3DEX;
            RT64::GBI_RDP::setup(&l3dex_gbi, true);
            RT64::GBI_F3DEX::setup(&l3dex_gbi);
            l3dex_gbi.map[F3D_G_QUAD] = &bh_l3dex_line3d;
        }
    }

    ~BhRt64Context() override {
        shutdown();
    }

    bool valid() override { return valid_; }

    bool update_config(const ultramodern::renderer::GraphicsConfig &old_config,
                       const ultramodern::renderer::GraphicsConfig &new_config) override {
        (void)old_config;
        (void)new_config;
        if (!app_ || !valid_) return false;
        {
            std::lock_guard<std::mutex> lock(g_vs_mutex);
            apply_video_to_rt64(g_vs, app_->userConfig, dev_mode_);
        }
        app_->updateUserConfig(true);
        app_->updateMultisampling();
        app_->updateEnhancementConfig();
        return true;
    }

    void enable_instant_present() override {
        if (!app_ || !valid_) return;
        app_->userConfig.presentWait = RT64::UserConfiguration::PresentWait::Disabled;
        app_->updateUserConfig(false);
    }

    void send_dl(const OSTask *task) override {
        if (!app_ || !valid_ || !task || !app_->interpreter) return;
        const uint32_t ucode_addr = static_cast<uint32_t>(task->t.ucode) & 0x00FFFFFFu;
        const uint32_t ucode_data_addr = static_cast<uint32_t>(task->t.ucode_data) & 0x00FFFFFFu;
        app_->interpreter->loadUCodeGBI(ucode_addr, ucode_data_addr, true);
        if (!app_->interpreter->hleGBI) {
            return;
        }
        bh_install_fov_hook(app_->interpreter->hleGBI);
        g_dl_count.fetch_add(1);
        const uint32_t dl_addr = static_cast<uint32_t>(task->t.data_ptr) & 0x00FFFFFFu;
        app_->processDisplayLists(rdram_, dl_addr, 0u, true);
    }

    void send_dummy_workload(uint32_t fb_address) override {
        (void)fb_address;
    }

    void update_screen() override {
        if (!app_ || !valid_) return;
        g_frame_count.fetch_add(1);
        app_->updateScreen();
        g_screen_fb.store(app_->core.decodeVI().fbAddress() & 0x1FFFFFFFu, std::memory_order_release);
        g_screen_updates.fetch_add(1, std::memory_order_release);
    }

    void shutdown() override {
        if (app_) {
            app_->end();
            app_.reset();
        }
        valid_ = false;
    }

    uint32_t get_display_framerate() const override {
        std::lock_guard<std::mutex> lock(g_vs_mutex);
        return (g_vs.fps_cap > 0) ? static_cast<uint32_t>(g_vs.fps_cap) : 60u;
    }

    float get_resolution_scale() const override {
        if (!app_) return 1.0f;
        return static_cast<float>(app_->userConfig.resolutionMultiplier);
    }

private:
    uint8_t *rdram_ = nullptr;
    bool dev_mode_ = false;
    bool valid_ = false;
    std::unique_ptr<RT64::Application> app_;
};
} // namespace

void BhRenderer_SetVideoSettings(const BhVideoSettings *vs) {
    if (!vs) return;
    {
        std::lock_guard<std::mutex> lock(g_vs_mutex);
        g_vs = *vs;
        g_vs_set = true;
    }
    g_user_fov.store(std::clamp((vs->fov >= 45.0f && vs->fov <= 90.0f) ? vs->fov : 60.0f, 45.0f, 90.0f),
                     std::memory_order_relaxed);
}

void BhRenderer_SetDataDir(const char *dir) {
    if (!dir || !dir[0]) return;
    std::lock_guard<std::mutex> lock(g_vs_mutex);
    g_rt64_data_dir = dir;
}

const char *BhRenderer_GetChosenApiName(void) {
    int e = g_chosen_api_enum.load();
    return (e == 1) ? "Direct3D 12" : "Vulkan";
}

uint64_t BhRenderer_GetDlCount(void) {
    return g_dl_count.load();
}

uint64_t BhRenderer_GetFrameCount(void) {
    return g_frame_count.load();
}

uint32_t BhRenderer_GetScreenUpdates(void) {
    return g_screen_updates.load(std::memory_order_acquire);
}

uint32_t BhRenderer_GetScreenFb(void) {
    return g_screen_fb.load(std::memory_order_acquire);
}

bool BhRenderer_CaptureScreenshot(std::vector<uint8_t> &out_rgba, int &out_w, int &out_h, int &out_pitch) {
#ifdef _WIN32
    HWND hwnd = g_active_hwnd;
    if (!hwnd || !IsWindow(hwnd)) return false;

    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) return false;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return false;

    HDC hdc_win = GetDC(hwnd);
    if (!hdc_win) return false;
    HDC hdc_mem = CreateCompatibleDC(hdc_win);
    HBITMAP hbm = CreateCompatibleBitmap(hdc_win, w, h);
    if (!hdc_mem || !hbm) {
        if (hbm) DeleteObject(hbm);
        if (hdc_mem) DeleteDC(hdc_mem);
        ReleaseDC(hwnd, hdc_win);
        return false;
    }

    HGDIOBJ old_obj = SelectObject(hdc_mem, hbm);
#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002u
#endif
    BOOL ok = PrintWindow(hwnd, hdc_mem, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    if (!ok) {
        ok = BitBlt(hdc_mem, 0, 0, w, h, hdc_win, 0, 0, SRCCOPY);
    }

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h; /* top-down */
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    out_w = w;
    out_h = h;
    out_pitch = w * 4;
    out_rgba.resize(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);

    int got = ok ? GetDIBits(hdc_mem, hbm, 0, static_cast<UINT>(h), out_rgba.data(), &bmi, DIB_RGB_COLORS) : 0;

    SelectObject(hdc_mem, old_obj);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
    ReleaseDC(hwnd, hdc_win);

    if (got <= 0) {
        out_rgba.clear();
        return false;
    }

    for (size_t i = 0; i < out_rgba.size(); i += 4) {
        uint8_t b = out_rgba[i + 0];
        uint8_t r = out_rgba[i + 2];
        out_rgba[i + 0] = r;
        out_rgba[i + 2] = b;
        out_rgba[i + 3] = 255u;
    }
    return true;
#else
    (void)out_rgba; (void)out_w; (void)out_h; (void)out_pitch;
    return false;
#endif
}

static std::unique_ptr<ultramodern::renderer::RendererContext> create_bh_render_context(
    uint8_t *rdram, ultramodern::renderer::WindowHandle window_handle, bool developer_mode) {
    return std::make_unique<BhRt64Context>(rdram, window_handle, developer_mode);
}

static std::string bh_get_graphics_api_name(ultramodern::renderer::GraphicsApi api) {
    switch (api) {
    case ultramodern::renderer::GraphicsApi::D3D12:  return "Direct3D 12";
    case ultramodern::renderer::GraphicsApi::Vulkan: return "Vulkan";
    case ultramodern::renderer::GraphicsApi::Metal:  return "Metal";
    case ultramodern::renderer::GraphicsApi::Auto:
    default:                                         return "Auto";
    }
}

ultramodern::renderer::callbacks_t bh_get_renderer_callbacks(void) {
    ultramodern::renderer::callbacks_t cb{};
    cb.create_render_context = create_bh_render_context;
    cb.get_graphics_api_name = bh_get_graphics_api_name;
    return cb;
}
