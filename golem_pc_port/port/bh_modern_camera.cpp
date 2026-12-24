#include "port/modern_camera.h"
#include "port/controls.h"
#include "port/menu_mouse.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>

namespace {

constexpr uint32_t kRdramStart = 0x80000000u;
constexpr uint32_t kRdramSize  = 0x00800000u;

constexpr float kTwoPi    = 6.28318530717958647692f;
constexpr float kRadToS16 = 65536.0f / kTwoPi;

/* Calibrated 1:1 mouse sensitivity (modern-movement.md §3.2) */
constexpr float kMouseYawRadPerPx   = (2.4f / 3.0f) / 651.89862f;
constexpr float kMousePitchRadPerPx = (0.0022f / 3.0f) * 1.57079632679f;

/* Verified Body Harvest .main / ovl_game RDRAM addresses */
constexpr uint32_t kAddrPad0Buttons   = 0x80047588u; /* u16 */
constexpr uint32_t kAddrPad0StickX    = 0x8004758Au; /* s8 */
constexpr uint32_t kAddrPad0StickY    = 0x8004758Bu; /* s8 */
constexpr uint32_t kAddrPlayerPtr     = 0x80052B34u; /* gBhState_0019 (BhVehEntity *) */
constexpr uint32_t kAddrRiderPtr      = 0x80052B2Cu; /* gBhState_0214 (BhLoopPlayerState *) */
constexpr uint32_t kAddrVtypeTable    = 0x80257A00u; /* gArenaWork_0017 (stride 0x70) */

constexpr uint32_t kAddrAimCamActive  = 0x801493D0u; /* gArenaWork_0141 (s32) */
constexpr uint32_t kAddrCamStatusMode = 0x80157590u; /* gArenaWork_0444 (s16: 0=normal) */
constexpr uint32_t kAddrCutsceneTimer = 0x80157F68u; /* gArenaWork_0495 (s16: >0 cutscene) */
constexpr uint32_t kAddrMoveCamYawRef = 0x80157A40u; /* gArenaWork_0473 (s16: 0xC000 - follow_yaw) */
constexpr uint32_t kAddrAimYawDelta   = 0x801575CCu; /* gArenaWork_0453 (s32) */
constexpr uint32_t kAddrSavedAimYaw   = 0x80157578u; /* gArenaWork_0434 (s16) */
constexpr uint32_t kAddrWeaponPitch   = 0x80159318u; /* gArenaWork_0638 (s16: + = up) */

/* BhWaveCameraRig (gArenaWork_0756 @ 0x80160080) */
constexpr uint32_t kAddrCamRig        = 0x80160080u;
constexpr uint32_t kCamGoalEyeX       = 0x24u;
constexpr uint32_t kCamGoalEyeY       = 0x28u;
constexpr uint32_t kCamGoalEyeZ       = 0x2Cu;
constexpr uint32_t kCamCurYaw         = 0x48u; /* s16 */
constexpr uint32_t kCamCurPitch       = 0x4Au; /* s16 */
constexpr uint32_t kCamTargetYaw      = 0x50u; /* s16 */
constexpr uint32_t kCamTargetPitch    = 0x52u; /* s16 */
constexpr uint32_t kCamOrbitYaw       = 0x58u; /* s16 */
constexpr uint32_t kCamAimYaw         = 0x5Au; /* s16 */
constexpr uint32_t kCamAimPitch       = 0x5Cu; /* s16 */
constexpr uint32_t kCamFollowYaw      = 0x5Eu; /* s16 (on-foot follow yaw) */
constexpr uint32_t kCamVehicleYaw     = 0x60u; /* s16 (vehicle tracked yaw) */
constexpr uint32_t kCamTurnActive     = 0x68u; /* s32 */
constexpr uint32_t kCamZoomMode       = 0x6Cu; /* u8 */

constexpr uint32_t kAddrCamEaseYaw    = 0x80160120u; /* gBhConstFlt_0156 */
constexpr uint32_t kAddrCamEasePitch  = 0x80160124u; /* gBhConstFlt_0157 */
constexpr uint32_t kAddrCamFollowTgt  = 0x80160146u; /* gArenaWork_0767 (s16) */
constexpr uint32_t kAddrCamManualStep = 0x80160148u; /* gArenaWork_0768 (s16) */
constexpr uint32_t kAddrCamOctant     = 0x8016014Au; /* gArenaWork_0769 (s8) */
constexpr uint32_t kAddrCamManualFlag = 0x8016018Cu; /* gArenaWork_0784 (s32) */
constexpr uint32_t kAddrCamRecenter   = 0x80160190u; /* gArenaWork_0785 (s32) */

/* Interior (ovl_cutscene) RDRAM addresses */
constexpr uint32_t kAddrCsFixedCam    = 0x800A0964u; /* gCsData_0067 (s32: 0=follow orbit) */
constexpr uint32_t kAddrCsMoveYawRef  = 0x800E6A74u; /* gCsData_0192 (s16) */
constexpr uint32_t kAddrCsPlayer      = 0x800E6A78u; /* gCsData_0193 (yaw at +0x0E) */
constexpr uint32_t kAddrCsCamMode     = 0x800E73DFu; /* gCsData_0221 (u8: 4=orbit) */
constexpr uint32_t kAddrCsCamYaw      = 0x800E73E0u; /* gCsData_0222 (s16) */
constexpr uint32_t kAddrCsCamPitch    = 0x800E73E4u; /* gCsData_0223 (s16) */

/* Verified WaveAnd_025 / WaveAnd_026 constants */
constexpr float kFollowRadius    = 30.0f;
constexpr float kFollowHeight    = 75.0f;
constexpr float kAimEyeDist      = 100.0f;
constexpr int16_t kDefaultPitch  = 0x071C; /* ~10 deg */
constexpr int16_t kFarPitch      = 0x1555; /* ~30 deg */
constexpr int16_t kMinPitch      = -0x0A00;
constexpr int16_t kVehMinPitch   = -0x0600;
constexpr int16_t kMaxPitch      = 0x2C00;
constexpr int16_t kAimPitchLimit = 0x1F40;

std::mutex g_cfg_mutex;
BhControlConfig g_cfg{};
bool g_cfg_init = false;
std::atomic<bool> g_overlay_open{false};
std::atomic<bool> g_relative_mouse_active{false};

/* Exterior camera state (recomp thread) */
bool g_ext_valid = false;
bool g_was_aiming = false;
bool g_was_vehicle = false;
uint8_t g_last_veh_type = 0u;
int16_t g_follow_yaw = 0;
int16_t g_user_pitch = kDefaultPitch;
int16_t g_veh_yaw_offset = 0;
int g_veh_orbit_cooldown = 0;
BhTwinStickCamState g_ext_stick_state{};

/* Interior camera state (recomp thread) */
bool g_int_valid = false;
int16_t g_int_yaw = 0;
BhTwinStickCamState g_int_stick_state{};

std::chrono::steady_clock::time_point g_last_cam_tick{};
bool g_cam_tick_valid = false;

inline bool is_valid_va(uint32_t va, uint32_t size) {
    if (va < kRdramStart) return false;
    const uint32_t off = va - kRdramStart;
    return off <= (kRdramSize - size);
}

inline uint8_t rdram_u8(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 1u)) return 0u;
    return rdram[(va - kRdramStart) ^ 3u];
}

inline uint16_t rdram_u16(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 2u)) return 0u;
    uint16_t val = 0u;
    std::memcpy(&val, &rdram[(va - kRdramStart) ^ 2u], sizeof(val));
    return val;
}

inline int16_t rdram_s16(const uint8_t *rdram, uint32_t va) {
    return static_cast<int16_t>(rdram_u16(rdram, va));
}

inline uint32_t rdram_u32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0u;
    uint32_t val = 0u;
    std::memcpy(&val, &rdram[va - kRdramStart], sizeof(val));
    return val;
}

inline int32_t rdram_s32(const uint8_t *rdram, uint32_t va) {
    return static_cast<int32_t>(rdram_u32(rdram, va));
}

inline float rdram_f32(const uint8_t *rdram, uint32_t va) {
    if (!rdram || !is_valid_va(va, 4u)) return 0.0f;
    float val = 0.0f;
    std::memcpy(&val, &rdram[va - kRdramStart], sizeof(val));
    return val;
}

inline void rdram_ws8(uint8_t *rdram, uint32_t va, int8_t val) {
    if (!rdram || !is_valid_va(va, 1u)) return;
    rdram[(va - kRdramStart) ^ 3u] = static_cast<uint8_t>(val);
}

inline void rdram_w16(uint8_t *rdram, uint32_t va, uint16_t val) {
    if (!rdram || !is_valid_va(va, 2u)) return;
    std::memcpy(&rdram[(va - kRdramStart) ^ 2u], &val, sizeof(val));
}

inline void rdram_ws16(uint8_t *rdram, uint32_t va, int16_t val) {
    rdram_w16(rdram, va, static_cast<uint16_t>(val));
}

inline void rdram_w32(uint8_t *rdram, uint32_t va, uint32_t val) {
    if (!rdram || !is_valid_va(va, 4u)) return;
    std::memcpy(&rdram[va - kRdramStart], &val, sizeof(val));
}

inline void rdram_ws32(uint8_t *rdram, uint32_t va, int32_t val) {
    rdram_w32(rdram, va, static_cast<uint32_t>(val));
}

inline void rdram_wf32(uint8_t *rdram, uint32_t va, float val) {
    if (!rdram || !is_valid_va(va, 4u)) return;
    std::memcpy(&rdram[va - kRdramStart], &val, sizeof(val));
}

BhControlConfig snapshot_config(void) {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    if (!g_cfg_init) {
        BhControls_InitDefaultConfig(&g_cfg);
        g_cfg_init = true;
    }
    return g_cfg;
}

bool is_modern_or_mkb(BhControlProfile prof) {
    return (prof == BH_PROFILE_MODERN) || (prof == BH_PROFILE_MKB);
}

float compute_dt_scale(void) {
    const auto now = std::chrono::steady_clock::now();
    float dt = 1.0f / 30.0f;
    if (g_cam_tick_valid) {
        const float elapsed = std::chrono::duration<float>(now - g_last_cam_tick).count();
        if (elapsed >= 0.002f && elapsed <= 0.15f) {
            dt = elapsed;
        }
    }
    g_last_cam_tick = now;
    g_cam_tick_valid = true;
    return std::clamp(dt * 30.0f, 0.25f, 2.0f);
}

void compute_look_deltas(const BhControlConfig &cfg,
                         BhControlProfile prof,
                         const BhModernInputState &mi,
                         bool aiming,
                         float dt_scale,
                         BhTwinStickCamState &stick_state,
                         int32_t *out_yaw_s16,
                         int32_t *out_pitch_s16) {
    float yaw_rad = 0.0f;
    float pitch_rad = 0.0f;
    if (prof == BH_PROFILE_MKB) {
        stick_state = {};
        if (!g_overlay_open.load(std::memory_order_acquire) &&
            g_relative_mouse_active.load(std::memory_order_acquire)) {
            const float eff = BhControls_ComputeEffectiveMouseSens(cfg.mouse_sensitivity, aiming);
            const float x_sign = cfg.invert_look_x ? -1.0f : 1.0f;
            const float y_sign = cfg.invert_look_y ? -1.0f : 1.0f;
            yaw_rad   = mi.mouse_dx * kMouseYawRadPerPx * eff * x_sign;
            pitch_rad = (-mi.mouse_dy) * kMousePitchRadPerPx * eff * y_sign;
        }
    } else if (prof == BH_PROFILE_MODERN) {
        const float rx = g_overlay_open.load(std::memory_order_acquire) ? 0.0f : mi.right_stick_x;
        const float ry = g_overlay_open.load(std::memory_order_acquire) ? 0.0f : mi.right_stick_y;
        BhControls_StepTwinStickCameraVel(
            rx, ry,
            cfg.twin_stick_sensitivity,
            aiming, 1.0f,
            cfg.invert_look_x, cfg.invert_look_y,
            dt_scale,
            &stick_state,
            &yaw_rad, &pitch_rad);
    }
    if (out_yaw_s16) *out_yaw_s16 = static_cast<int32_t>(std::lround(yaw_rad * kRadToS16));
    if (out_pitch_s16) *out_pitch_s16 = static_cast<int32_t>(std::lround(pitch_rad * kRadToS16));
}

} // namespace

extern "C" {

void BhModernCamera_SetConfig(const BhControlConfig *cfg) {
    if (!cfg) return;
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    g_cfg = *cfg;
    g_cfg_init = true;
}

void BhModernCamera_SetRuntimeState(bool overlay_open, bool relative_mouse_active) {
    g_overlay_open.store(overlay_open, std::memory_order_release);
    g_relative_mouse_active.store(relative_mouse_active, std::memory_order_release);
}

void BhModernCamera_ResetState(void) {
    g_ext_valid = false;
    g_was_aiming = false;
    g_was_vehicle = false;
    g_last_veh_type = 0u;
    g_veh_yaw_offset = 0;
    g_veh_orbit_cooldown = 0;
    g_ext_stick_state = {};
    g_int_valid = false;
    g_int_stick_state = {};
    g_cam_tick_valid = false;
    BhControls_SetVehicleDrivingMode(false);
}

void bh_hook_modern_exterior_camera(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;

    const BhControlConfig cfg = snapshot_config();
    const BhControlProfile prof = BhControls_GetEffectiveProfile(&cfg);
    if (!is_modern_or_mkb(prof)) {
        BhModernCamera_ResetState();
        return;
    }

    if (g_overlay_open.load(std::memory_order_acquire) || !BhMenuMouse_IsInGameplay(rdram)) {
        g_ext_stick_state = {};
        BhControls_SetVehicleDrivingMode(false);
        return;
    }

    if (rdram_s16(rdram, kAddrCamStatusMode) != 0 || rdram_s16(rdram, kAddrCutsceneTimer) > 0) {
        return;
    }

    const uint32_t player = rdram_u32(rdram, kAddrPlayerPtr);
    if (!is_valid_va(player, 0x5Cu)) return;

    const uint8_t type_id = rdram_u8(rdram, player + 0x1Au);
    const bool in_vehicle = (type_id != 0u);
    const bool aiming = (rdram_s32(rdram, kAddrAimCamActive) != 0);

    bool is_flyer = false;
    int16_t turret_yaw_limit = 0;
    if (in_vehicle) {
        const uint32_t vtype_va = kAddrVtypeTable + static_cast<uint32_t>(type_id) * 0x70u;
        if (is_valid_va(vtype_va, 0x70u)) {
            const uint32_t vflags = rdram_u32(rdram, vtype_va + 0x4Cu);
            is_flyer = (vflags & 0x20100000u) != 0u;
            turret_yaw_limit = rdram_s16(rdram, vtype_va + 0x3Cu);
        }
    }
    BhControls_SetVehicleDrivingMode(in_vehicle && !is_flyer && !aiming);

    const float dt_scale = compute_dt_scale();
    BhModernInputState mi{};
    BhControls_ConsumeModernInput(&mi);

    int32_t yaw_delta_s16 = 0;
    int32_t pitch_delta_s16 = 0;
    compute_look_deltas(cfg, prof, mi, aiming, dt_scale, g_ext_stick_state, &yaw_delta_s16, &pitch_delta_s16);

    const int16_t actor_yaw = rdram_s16(rdram, player + 0x0Eu);
    const int16_t veh_yaw_06 = rdram_s16(rdram, player + 0x06u);
    const uint8_t zoom_mode = rdram_u8(rdram, kAddrCamRig + kCamZoomMode);
    const int16_t default_pitch = (zoom_mode == 2u) ? kFarPitch : kDefaultPitch;
    const int16_t wave33_pitch = rdram_s16(rdram, kAddrCamRig + kCamTargetPitch);

    if (!g_ext_valid || type_id != g_last_veh_type) {
        g_ext_valid = true;
        g_last_veh_type = type_id;
        g_was_vehicle = in_vehicle;
        g_was_aiming = aiming;
        g_veh_yaw_offset = 0;
        g_veh_orbit_cooldown = 0;
        g_follow_yaw = in_vehicle ? veh_yaw_06 : rdram_s16(rdram, kAddrCamRig + kCamFollowYaw);
        g_user_pitch = std::clamp(default_pitch, kMinPitch, kMaxPitch);
    }

    if (!in_vehicle && !aiming) {
        /* Sub-mode A: On foot, free roam */
        if (g_was_aiming) {
            g_was_aiming = false;
            g_follow_yaw = rdram_s16(rdram, kAddrCamRig + kCamOrbitYaw);
        }
        if (mi.recenter_edge) {
            g_follow_yaw = actor_yaw;
            g_user_pitch = default_pitch;
        } else {
            g_follow_yaw = static_cast<int16_t>(g_follow_yaw + yaw_delta_s16);
            g_user_pitch = static_cast<int16_t>(
                std::clamp<int32_t>(static_cast<int32_t>(g_user_pitch) - pitch_delta_s16, kMinPitch, kMaxPitch));
        }

        /* Suppress WaveAnd_033 auto-leveling back to default_pitch, while preserving terrain collision lift */
        const int16_t eff_pitch = (wave33_pitch > default_pitch + 0x0100 && wave33_pitch > g_user_pitch)
            ? wave33_pitch
            : g_user_pitch;
        const int16_t tgt_yaw = static_cast<int16_t>(0x4000 - static_cast<int32_t>(g_follow_yaw));

        rdram_ws32(rdram, kAddrCamRig + kCamTurnActive, 0);
        rdram_ws32(rdram, kAddrCamRecenter, 0);
        rdram_ws32(rdram, kAddrCamManualFlag, 1);
        rdram_ws16(rdram, kAddrCamFollowTgt, g_follow_yaw);
        rdram_ws16(rdram, kAddrCamManualStep, 0);

        rdram_ws16(rdram, kAddrCamRig + kCamFollowYaw, g_follow_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamTargetYaw, tgt_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamCurYaw, tgt_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamTargetPitch, eff_pitch);
        rdram_ws16(rdram, kAddrCamRig + kCamCurPitch, eff_pitch);
        rdram_wf32(rdram, kAddrCamEaseYaw, 1.0f);
        rdram_wf32(rdram, kAddrCamEasePitch, 1.0f);
        rdram_ws16(rdram, kAddrMoveCamYawRef, static_cast<int16_t>(0xC000 - static_cast<int32_t>(g_follow_yaw)));
    } else if (!in_vehicle && aiming) {
        /* Sub-mode B: On foot, R-aim */
        int16_t orbit_yaw = g_follow_yaw;
        if (!g_was_aiming) {
            g_was_aiming = true;
            rdram_ws16(rdram, player + 0x0Eu, g_follow_yaw);
        } else {
            orbit_yaw = static_cast<int16_t>(actor_yaw + yaw_delta_s16);
            rdram_ws16(rdram, player + 0x0Eu, orbit_yaw);
        }
        g_follow_yaw = orbit_yaw;

        int32_t wpn_pitch = static_cast<int32_t>(rdram_s16(rdram, kAddrWeaponPitch)) + pitch_delta_s16;
        wpn_pitch = std::clamp<int32_t>(wpn_pitch, -kAimPitchLimit, kAimPitchLimit);
        const int16_t aim_pitch = static_cast<int16_t>(-wpn_pitch);
        const int16_t tgt_yaw = static_cast<int16_t>(0x4000 - static_cast<int32_t>(orbit_yaw));

        rdram_ws16(rdram, kAddrWeaponPitch, static_cast<int16_t>(wpn_pitch));
        rdram_ws16(rdram, kAddrCamRig + kCamOrbitYaw, orbit_yaw);
        rdram_ws16(rdram, kAddrSavedAimYaw, orbit_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamAimYaw, static_cast<int16_t>(wpn_pitch));
        rdram_ws16(rdram, kAddrCamRig + kCamAimPitch, aim_pitch);
        rdram_ws16(rdram, kAddrCamRig + kCamFollowYaw, orbit_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamTargetYaw, tgt_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamCurYaw, tgt_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamTargetPitch, aim_pitch);
        rdram_ws16(rdram, kAddrCamRig + kCamCurPitch, aim_pitch);
        rdram_wf32(rdram, kAddrCamEaseYaw, 1.0f);
        rdram_wf32(rdram, kAddrCamEasePitch, 1.0f);
        rdram_ws16(rdram, kAddrMoveCamYawRef, static_cast<int16_t>(0xC000 - static_cast<int32_t>(orbit_yaw)));

        /* Recompute goal_eye matching WaveAnd_025 / WaveAnd_026 for zero-lag aiming */
        const float px = static_cast<float>(rdram_s16(rdram, player + 0x00u));
        const float py = static_cast<float>(rdram_s16(rdram, player + 0x02u));
        const float pz = static_cast<float>(rdram_s16(rdram, player + 0x04u));
        const float oy_rad = static_cast<float>(orbit_yaw) * (kTwoPi / 65536.0f);
        const float ap_rad = static_cast<float>(-aim_pitch) * (kTwoPi / 65536.0f);
        const float cos_oy = std::cos(oy_rad);
        const float sin_oy = std::sin(oy_rad);
        const float focus_x = px - cos_oy * kFollowRadius;
        const float focus_y = py + kFollowHeight;
        const float focus_z = pz - sin_oy * kFollowRadius;
        rdram_wf32(rdram, kAddrCamRig + kCamGoalEyeX, focus_x + cos_oy * kAimEyeDist);
        rdram_wf32(rdram, kAddrCamRig + kCamGoalEyeY, focus_y + std::sin(ap_rad) * kAimEyeDist);
        rdram_wf32(rdram, kAddrCamRig + kCamGoalEyeZ, focus_z + sin_oy * kAimEyeDist);
    } else if (in_vehicle && !aiming) {
        /* Sub-mode C: Vehicle driving / flying chase orbit */
        g_was_aiming = false;
        if (mi.recenter_edge) {
            g_veh_yaw_offset = 0;
            g_user_pitch = default_pitch;
            g_veh_orbit_cooldown = 0;
        } else if (yaw_delta_s16 != 0 || pitch_delta_s16 != 0) {
            g_veh_yaw_offset = static_cast<int16_t>(g_veh_yaw_offset + yaw_delta_s16);
            g_user_pitch = static_cast<int16_t>(
                std::clamp<int32_t>(static_cast<int32_t>(g_user_pitch) - pitch_delta_s16, kVehMinPitch, kMaxPitch));
            g_veh_orbit_cooldown = 45;
        } else if (g_veh_orbit_cooldown > 0) {
            g_veh_orbit_cooldown--;
        } else {
            const float spd = std::fabs(rdram_f32(rdram, player + 0x58u));
            if (spd > 0.5f && g_veh_yaw_offset != 0) {
                g_veh_yaw_offset = static_cast<int16_t>(static_cast<float>(g_veh_yaw_offset) * 0.92f);
                if (std::abs(g_veh_yaw_offset) < 64) g_veh_yaw_offset = 0;
            }
        }

        const int16_t eff_pitch = (wave33_pitch > default_pitch + 0x0100 && wave33_pitch > g_user_pitch)
            ? wave33_pitch
            : g_user_pitch;
        const int16_t vyaw = static_cast<int16_t>(static_cast<int32_t>(veh_yaw_06) + static_cast<int32_t>(g_veh_yaw_offset));
        const int16_t tgt_yaw = static_cast<int16_t>(0x4000 - static_cast<int32_t>(vyaw));

        rdram_ws8(rdram, kAddrCamOctant, 0);
        rdram_ws16(rdram, kAddrCamManualStep, g_veh_yaw_offset);
        rdram_ws16(rdram, kAddrCamRig + kCamVehicleYaw, vyaw);
        rdram_ws16(rdram, kAddrCamRig + kCamFollowYaw, vyaw);
        rdram_ws16(rdram, kAddrCamRig + kCamTargetYaw, tgt_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamCurYaw, tgt_yaw);
        rdram_ws16(rdram, kAddrCamRig + kCamTargetPitch, eff_pitch);
        rdram_ws16(rdram, kAddrCamRig + kCamCurPitch, eff_pitch);
        rdram_wf32(rdram, kAddrCamEaseYaw, 1.0f);
        rdram_wf32(rdram, kAddrCamEasePitch, 1.0f);
    } else {
        /* Sub-mode D: Vehicle turret aim */
        g_was_aiming = true;
        const uint32_t rider = rdram_u32(rdram, kAddrRiderPtr);
        if (is_valid_va(rider, 0x40u)) {
            int32_t aim_yaw = static_cast<int32_t>(rdram_s16(rdram, rider + 0x36u)) - yaw_delta_s16;
            if (turret_yaw_limit > 0) {
                aim_yaw = std::clamp<int32_t>(aim_yaw, -turret_yaw_limit, turret_yaw_limit);
            }
            rdram_ws16(rdram, rider + 0x36u, static_cast<int16_t>(aim_yaw));

            int32_t wpn_pitch = static_cast<int32_t>(rdram_s16(rdram, kAddrWeaponPitch)) + pitch_delta_s16;
            wpn_pitch = std::clamp<int32_t>(wpn_pitch, -kAimPitchLimit, kAimPitchLimit);
            const int16_t aim_pitch = static_cast<int16_t>(-wpn_pitch);
            const int16_t orbit_yaw = static_cast<int16_t>(static_cast<int32_t>(veh_yaw_06) - aim_yaw);
            const int16_t tgt_yaw = static_cast<int16_t>(0x4000 - static_cast<int32_t>(orbit_yaw));

            rdram_ws16(rdram, kAddrWeaponPitch, static_cast<int16_t>(wpn_pitch));
            rdram_ws16(rdram, kAddrCamRig + kCamOrbitYaw, orbit_yaw);
            rdram_ws16(rdram, kAddrCamRig + kCamAimYaw, static_cast<int16_t>(wpn_pitch));
            rdram_ws16(rdram, kAddrCamRig + kCamAimPitch, aim_pitch);
            rdram_ws16(rdram, kAddrCamRig + kCamTargetYaw, tgt_yaw);
            rdram_ws16(rdram, kAddrCamRig + kCamCurYaw, tgt_yaw);
            rdram_ws16(rdram, kAddrCamRig + kCamTargetPitch, aim_pitch);
            rdram_ws16(rdram, kAddrCamRig + kCamCurPitch, aim_pitch);
            rdram_wf32(rdram, kAddrCamEaseYaw, 1.0f);
            rdram_wf32(rdram, kAddrCamEasePitch, 1.0f);
        }
    }
    g_was_vehicle = in_vehicle;
}

void bh_hook_modern_onfoot_input(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;
    const BhControlConfig cfg = snapshot_config();
    if (!is_modern_or_mkb(BhControls_GetEffectiveProfile(&cfg))) return;
    if (g_overlay_open.load(std::memory_order_acquire) || !BhMenuMouse_IsInGameplay(rdram)) return;

    uint16_t btns = rdram_u16(rdram, kAddrPad0Buttons);
    if ((btns & (BH_N64_R | BH_N64_Z)) == 0u) return;

    /* Decouple WASD / Left Stick while aiming or firing: zero stick turn & map X to C-Left/C-Right strafe */
    BhModernInputState mi{};
    BhControls_PeekModernInput(&mi);
    rdram_ws8(rdram, kAddrPad0StickX, 0);
    rdram_ws8(rdram, kAddrPad0StickY, 0);
    rdram_ws32(rdram, kAddrAimYawDelta, 0);
    btns &= static_cast<uint16_t>(~(BH_N64_C_LEFT | BH_N64_C_RIGHT));
    if (mi.move_x < -0.35f)     btns |= BH_N64_C_LEFT;
    else if (mi.move_x > 0.35f) btns |= BH_N64_C_RIGHT;
    rdram_w16(rdram, kAddrPad0Buttons, btns);
}

void bh_hook_modern_aim_input(uint8_t *rdram, recomp_context *ctx) {
    (void)ctx;
    if (!rdram) return;
    const BhControlConfig cfg = snapshot_config();
    if (!is_modern_or_mkb(BhControls_GetEffectiveProfile(&cfg))) return;
    if (g_overlay_open.load(std::memory_order_acquire) || !BhMenuMouse_IsInGameplay(rdram)) return;

    const uint16_t btns = rdram_u16(rdram, kAddrPad0Buttons);
    if ((btns & BH_N64_R) == 0u) return;

    /* Prevent Left Stick / WASD from overriding mouse/right-stick pitch & turret yaw */
    rdram_ws8(rdram, kAddrPad0StickX, 0);
    rdram_ws8(rdram, kAddrPad0StickY, 0);
}

void bh_hook_modern_interior_camera(uint8_t *rdram, recomp_context *ctx) {
    if (!rdram || !ctx) return;
    const BhControlConfig cfg = snapshot_config();
    const BhControlProfile prof = BhControls_GetEffectiveProfile(&cfg);
    if (!is_modern_or_mkb(prof)) {
        g_int_valid = false;
        g_int_stick_state = {};
        return;
    }
    if (g_overlay_open.load(std::memory_order_acquire) || !BhMenuMouse_IsInGameplay(rdram)) {
        g_int_stick_state = {};
        return;
    }
    if (rdram_u8(rdram, kAddrCsCamMode) != 4u || rdram_s32(rdram, kAddrCsFixedCam) != 0) {
        g_int_valid = false;
        return;
    }

    if (!g_int_valid) {
        g_int_valid = true;
        g_int_yaw = rdram_s16(rdram, kAddrCsCamYaw);
    }

    const float dt_scale = compute_dt_scale();
    BhModernInputState mi{};
    BhControls_ConsumeModernInput(&mi);

    int32_t yaw_delta_s16 = 0;
    int32_t pitch_delta_s16 = 0;
    compute_look_deltas(cfg, prof, mi, false, dt_scale, g_int_stick_state, &yaw_delta_s16, &pitch_delta_s16);
    (void)pitch_delta_s16;

    if (mi.recenter_edge) {
        g_int_yaw = rdram_s16(rdram, kAddrCsPlayer + 0x0Eu);
    } else {
        g_int_yaw = static_cast<int16_t>(g_int_yaw + yaw_delta_s16);
    }

    rdram_ws16(rdram, kAddrCsCamYaw, g_int_yaw);
    rdram_ws16(rdram, kAddrCsMoveYawRef, static_cast<int16_t>(0x4000 - static_cast<int32_t>(g_int_yaw)));
    ctx->r6 = static_cast<int32_t>(g_int_yaw);
}

} /* extern "C" */
