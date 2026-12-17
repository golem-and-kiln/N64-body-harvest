/* Gameplay camera zoom/yaw controls, target velocity damping, and rumble/shake envelope updates. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_state.h"

STATIC_ASSERT(sizeof(BhWaveStateContPad) == 4, "BhWaveStateContPad must be 4 bytes");
STATIC_ASSERT(sizeof(BhWaveStatePlayerView) == 0x1C, "BhWaveStatePlayerView must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhWaveStatePlayerView, vehicle_id) == 0x1A, "vehicle_id must be at 0x1A");
STATIC_ASSERT(sizeof(BhWaveStateVehicleSpec) == 0x70, "BhWaveStateVehicleSpec must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhWaveStateVehicleSpec, cam_dist_near) == 0x24, "cam_dist_near must be at 0x24");
STATIC_ASSERT(sizeof(BhWaveStateCamera) == 0x70, "BhWaveStateCamera must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhWaveStateCamera, zoom_mode) == 0x6C, "zoom_mode must be at 0x6C");

/* Converts a 32-bit guest virtual address into a generic pointer without plain pointer casts. */
static void *WaveAnd_AddrToPtr(u32 addr) {
    BhWaveStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Dampens a single camera velocity axis toward zero, snapping small values to rest. */
static void WaveAnd_DampenVelocityAxis(f32 *axis) {
    f32 cur = *axis;
    f32 neg = 0.0f - cur;
    f32 abs_val = (cur <= 0.0f) ? neg : -neg;

    if ((f64)abs_val < BH_WAVE_CAM_VEL_STOP_THRESH) {
        *axis = 0.0f;
    } else {
        *axis = (f32)((f64)cur + ((f64)neg / BH_WAVE_CAM_VEL_DAMP_DIV));
    }
}

/* Reverses an active camera blend channel in progress and updates its step rate. */
static void WaveAnd_ReverseBlendChannel(f32 *blend_t, f32 *blend_step, s32 *done_flag) {
    f32 prev_t = *blend_t;

    if ((f64)prev_t == 1.0) {
        *blend_t = 0.0f;
        *blend_step = BH_WAVE_CAM_BLEND_STEP_DEFAULT;
        if (done_flag != NULL) {
            *done_flag = 1;
        }
    } else {
        *blend_t = 0.0f;
        *blend_step = (f32)(1.0 / (f64)(s16)(s32)(prev_t / *blend_step));
    }
}

/* Computes absolute scaled axis distance between a world event coordinate and the camera. */
static s32 WaveAnd_ScaledAxisDist(s16 world_coord, f32 cam_coord) {
    f32 diff = (f32)(world_coord / BH_WAVE_WORLD_TO_CAM_DIV) - cam_coord;
    f32 neg = -diff;

    return (neg < diff) ? (s32)diff : (s32)neg;
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass the global camera in $a0. */
void WaveAnd_037(void) {
    void *cam_raw = &gArenaWork_0756;
    void *pad_raw = &gBhState_0025;
    const BhWaveStateContPad *pad = pad_raw;
    u16 buttons;
    s32 z_held;

    WaveAnd_043(cam_raw, BH_WAVE_CAM_DIST_NORMAL, BH_WAVE_CAM_DIST_FAR);

    if (ABS(gArenaWork_0768) < BH_WAVE_CAM_YAW_DEADZONE) {
        gArenaWork_0768 = 0;
    }

    buttons = pad->button;
    z_held = (buttons & BH_WAVE_BTN_Z_TRIG) != 0U;

    if (!z_held) {
        if ((buttons & BH_WAVE_BTN_C_LEFT) != 0U) {
            if (gArenaWork_0768 < BH_WAVE_CAM_YAW_MIN_STEP) {
                gArenaWork_0768 = BH_WAVE_CAM_YAW_MIN_STEP;
            } else if (gArenaWork_0768 < BH_WAVE_CAM_YAW_MAX_OFFSET) {
                gArenaWork_0768 = (s16)(gArenaWork_0768 + BH_WAVE_CAM_YAW_ACCEL_STEP);
            }
            gArenaWork_0784 = 1;
        } else if ((buttons & BH_WAVE_BTN_C_RIGHT) != 0U) {
            if (gArenaWork_0768 >= (1 - BH_WAVE_CAM_YAW_MIN_STEP)) {
                gArenaWork_0768 = -BH_WAVE_CAM_YAW_MIN_STEP;
            } else if (gArenaWork_0768 >= (1 - BH_WAVE_CAM_YAW_MAX_OFFSET)) {
                gArenaWork_0768 = (s16)(gArenaWork_0768 - BH_WAVE_CAM_YAW_ACCEL_STEP);
            }
            gArenaWork_0784 = 1;
        } else if (gArenaWork_0768 != 0) {
            gArenaWork_0768 = (s16)(gArenaWork_0768 / 2);
        }
    }

    /* Original binary evaluated ABS(stick >= 11), which is equivalent to stick >= 11. */
    if ((pad->stick_x >= BH_WAVE_STICK_DEADZONE) ||
        (pad->stick_y >= BH_WAVE_STICK_DEADZONE) ||
        z_held ||
        ((buttons & BH_WAVE_BTN_R_TRIG) != 0U) ||
        ((buttons & BH_WAVE_BTN_C_DOWN) != 0U)) {
        gArenaWork_0784 = 0;
    }

    if ((z_held || ((buttons & BH_WAVE_BTN_C_DOWN) != 0U)) &&
        ((gArenaWork_0467 & BH_WAVE_LOCK_BLOCKED_FLAG) == 0)) {
        gArenaWork_0785 = 1;
    }
}

void WaveAnd_038(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveStateCamera *cam = cam_raw;

    WaveAnd_DampenVelocityAxis(&cam->velocity.x);
    WaveAnd_DampenVelocityAxis(&cam->velocity.y);
    WaveAnd_DampenVelocityAxis(&cam->velocity.z);
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass the global camera in $a0. */
void WaveAnd_039(void) {
    void *cam_raw = &gArenaWork_0756;
    BhWaveStateCamera *cam = cam_raw;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWaveStatePlayerView *player = player_raw;
    void *specs_raw = &gArenaWork_0832;
    const BhWaveStateVehicleSpec *vehicle_specs = specs_raw;
    s16 height_offset = vehicle_specs[player->vehicle_id].cam_height_offset;
    f32 lead_dist;

    cam->anchor_pos.x = (f32)player->pos_x;
    cam->anchor_pos.y = (f32)(height_offset - (height_offset >> 2)) + (f32)player->pos_y;
    cam->anchor_pos.z = (f32)player->pos_z;

    lead_dist = (cam->zoom_mode == BH_WAVE_STATE_ZOOM_FAR)
        ? BH_WAVE_CAM_LEAD_DIST_FAR
        : BH_WAVE_CAM_LEAD_DIST_NORMAL;

    cam->target_pos.y = cam->anchor_pos.y;
    cam->target_pos.x = (f32)((((f64)(f32)coss((u16)player->vehicle_yaw) / BH_WAVE_CAM_TRIG_SCALE) * (f64)lead_dist) + (f64)cam->anchor_pos.x);
    cam->target_pos.z = (f32)((((f64)(f32)sins((u16)player->vehicle_yaw) / BH_WAVE_CAM_TRIG_SCALE) * (f64)lead_dist) + (f64)cam->anchor_pos.z);
}

void WaveAnd_040(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveStateCamera *cam = cam_raw;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWaveStatePlayerView *player = player_raw;
    s16 desired_yaw = (s16)(player->vehicle_yaw + gArenaWork_0768);
    s16 yaw_diff = WaveAnd_019(desired_yaw, cam->vehicle_yaw);

    if (ABS(yaw_diff) < BH_WAVE_CAM_YAW_SNAP_THRESH) {
        cam->vehicle_yaw = desired_yaw;
    } else {
        cam->vehicle_yaw = (s16)(s32)((f64)cam->vehicle_yaw - ((f64)yaw_diff * BH_WAVE_CAM_YAW_BLEND_FRAC));
    }
    cam->target_yaw = (s16)(BH_WAVE_CAM_QUARTER_TURN - cam->vehicle_yaw);
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass the global camera in $a0. */
void WaveAnd_041(void) {
    void *cam_raw = &gArenaWork_0756;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWaveStatePlayerView *player = player_raw;
    void *specs_raw = &gArenaWork_0832;
    const BhWaveStateVehicleSpec *vehicle_specs = specs_raw;
    void *pad_raw = &gBhState_0025;
    const BhWaveStateContPad *pad = pad_raw;
    u8 vehicle_id = player->vehicle_id;

    WaveAnd_043(
        cam_raw,
        (s16)((s32)vehicle_specs[vehicle_id].cam_dist_near << BH_WAVE_CAM_VEHICLE_DIST_SHIFT),
        (s16)((s32)vehicle_specs[vehicle_id].cam_dist_far << BH_WAVE_CAM_VEHICLE_DIST_SHIFT)
    );
    Core_Routine_030(BH_WAVE_CTRL_GROUP_CAM);

    if ((pad->button & BH_WAVE_BTN_C_RIGHT) != 0U) {
        gArenaWork_0769 -= 1;
        if (gArenaWork_0769 < 0) {
            gArenaWork_0769 = BH_WAVE_CAM_OCTANT_COUNT - 1;
        }
    }
    if ((pad->button & BH_WAVE_BTN_C_LEFT) != 0U) {
        gArenaWork_0769 += 1;
        if (gArenaWork_0769 >= BH_WAVE_CAM_OCTANT_COUNT) {
            gArenaWork_0769 = 0;
        }
    }
    gArenaWork_0768 = (s16)(((s32)gArenaWork_0769 * (BH_WAVE_CAM_OCTANT_DEG * BH_WAVE_CAM_ANGLE_FULL_RANGE)) / BH_WAVE_CAM_DEG_FULL_CIRCLE);
}

void WaveAnd_042(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveStateCamera *cam = cam_raw;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWaveStatePlayerView *player = player_raw;
    void *specs_raw = &gArenaWork_0832;
    const BhWaveStateVehicleSpec *vehicle_specs = specs_raw;

    if ((gArenaWork_0771 == 0) && (gArenaWork_0569 != 0)) {
        gBhConstFlt_0157 = 0.0f;
        gBhConstFlt_0161 = BH_WAVE_CAM_BLEND_STEP_DEFAULT;
    }

    if ((gArenaWork_0771 != 0) && (gArenaWork_0569 == 0)) {
        u8 vehicle_id = player->vehicle_id;

        gBhConstFlt_0157 = 0.0f;
        gBhConstFlt_0161 = BH_WAVE_CAM_BLEND_STEP_DEFAULT;
        if (cam->zoom_mode == BH_WAVE_STATE_ZOOM_NORMAL) {
            cam->target_dist = (s16)((s32)vehicle_specs[vehicle_id].cam_dist_near << BH_WAVE_CAM_VEHICLE_DIST_SHIFT);
        } else {
            cam->target_dist = (s16)((s32)vehicle_specs[vehicle_id].cam_dist_far << BH_WAVE_CAM_VEHICLE_DIST_SHIFT);
        }
    }

    if (gArenaWork_0569 != 0) {
        cam->target_pitch = BH_WAVE_CAM_PITCH_VEHICLE_HI;
    }
}

void WaveAnd_043(void *cam_raw, s16 dist_near, s16 dist_far) {
    BhWaveStateCamera *cam = cam_raw;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWaveStatePlayerView *player = player_raw;
    void *pad_raw = &gBhState_0025;
    const BhWaveStateContPad *pad = pad_raw;

    if ((gBhState_0004 == BH_WAVE_ERA_FORCE_CAM_ID) && (player->vehicle_id == BH_WAVE_VEHICLE_FORCE_CAM_ID)) {
        cam->zoom_mode = BH_WAVE_STATE_ZOOM_NORMAL;
        cam->target_pitch = BH_WAVE_CAM_PITCH_DEFAULT;
        cam->target_dist = dist_near;
        return;
    }

    Core_Routine_029(BH_WAVE_CTRL_MASK_RECENTER, 0);

    if (((pad->button & BH_WAVE_BTN_C_UP) != 0U) && (cam->zoom_mode != BH_WAVE_STATE_ZOOM_CLOSE)) {
        if (cam->zoom_mode == BH_WAVE_STATE_ZOOM_NORMAL) {
            TerrainCollision_119(BH_WAVE_TERRAIN_ZOOM_FAR_ARG);
            cam->zoom_mode = BH_WAVE_STATE_ZOOM_FAR;
        } else {
            cam->zoom_mode = BH_WAVE_STATE_ZOOM_NORMAL;
        }

        if ((f64)gBhConstFlt_0158 >= 1.0) {
            if (gArenaWork_0774 == 0) {
                Audio_Routine_059(BH_WAVE_SFX_ZOOM_WHOOSH);
            }
            gArenaWork_0774 = 1;
            gArenaWork_0772 = 1;
            gBhConstFlt_0162 = BH_WAVE_CAM_BLEND_STEP_DEFAULT;
            gBhConstFlt_0158 = 0.0f;
            gArenaWork_0764 = 1;
        } else {
            f32 steps = gBhConstFlt_0158 / gBhConstFlt_0162;

            gBhConstFlt_0158 = 0.0f;
            gBhConstFlt_0162 = (f32)(1.0 / (f64)(s16)(s32)steps);
        }

        WaveAnd_ReverseBlendChannel(&gBhConstFlt_0157, &gBhConstFlt_0161, &gArenaWork_0765);
        WaveAnd_ReverseBlendChannel(&gBhConstFlt_0155, &gBhConstFlt_0159, NULL);

        if (cam->zoom_mode == BH_WAVE_STATE_ZOOM_NORMAL) {
            cam->target_pitch = BH_WAVE_CAM_PITCH_DEFAULT;
            cam->target_dist = dist_near;
        } else {
            cam->target_pitch = BH_WAVE_CAM_PITCH_FAR;
            cam->target_dist = dist_far;
        }
    }

    if (gArenaWork_0772 != 0) {
        f64 zoom_t = (f64)gBhConstFlt_0158;

        if (zoom_t >= 1.0) {
            Audio_Routine_066(gArenaWork_0773);
            gArenaWork_0774 = 0;
            gArenaWork_0772 = 0;
            if (cam->zoom_mode == BH_WAVE_STATE_ZOOM_NORMAL) {
                TerrainCollision_119(BH_WAVE_TERRAIN_ZOOM_NORMAL_ARG);
            }
        } else if (cam->zoom_mode == BH_WAVE_STATE_ZOOM_NORMAL) {
            Audio_Routine_051(
                gArenaWork_0773,
                (s16)(s32)((1.0 - zoom_t) * BH_WAVE_AUDIO_PITCH_RANGE),
                BH_WAVE_AUDIO_PAN_CENTER
            );
        } else if (cam->zoom_mode == BH_WAVE_STATE_ZOOM_FAR) {
            Audio_Routine_051(
                gArenaWork_0773,
                (s16)(s32)(zoom_t * BH_WAVE_AUDIO_PITCH_RANGE),
                BH_WAVE_AUDIO_PAN_CENTER
            );
        }
    }
}

void WaveAnd_044(void) {
    gArenaWork_0776 = 0;
    gBhConstFlt_0164 = 0.0f;
    gArenaWork_0777 = BH_WAVE_RUMBLE_DEFAULT_ATTACK;
    gArenaWork_0778 = BH_WAVE_RUMBLE_DEFAULT_DECAY;
    gArenaWork_0779 = BH_WAVE_RUMBLE_DEFAULT_HOLD;
    gBhConstFlt_0165 = 0.0f;
    gBhConstFlt_0166 = 0.0f;
    gBhConstFlt_0163 = 0.0f;
}

void WaveAnd_045(f32 strength, s16 attack_frames, s16 hold_frames, s16 decay_div) {
    gArenaWork_0776 = 1;
    gBhConstFlt_0164 = strength;
    gArenaWork_0777 = attack_frames;
    gArenaWork_0779 = hold_frames;
    gArenaWork_0778 = decay_div;
}

void WaveAnd_046(s16 pos_x, s16 pos_y, s16 pos_z, f32 strength) {
    if (strength != 0.0f) {
        s32 dx = WaveAnd_ScaledAxisDist(pos_x, gBhConstFlt_0062);
        s32 dy = WaveAnd_ScaledAxisDist(pos_y, gBhConstFlt_0063);
        s32 dz = WaveAnd_ScaledAxisDist(pos_z, gBhConstFlt_0064);
        f32 attenuation = (f32)((dx * dx) + (dy * dy) + (dz * dz)) / BH_WAVE_RUMBLE_DIST_ATTEN_DIV;
        f32 effective = strength - attenuation;

        if (strength < attenuation) {
            effective = 0.0f;
        } else if ((f64)effective < BH_WAVE_RUMBLE_MIN_ACTIVE) {
            effective = (f32)BH_WAVE_RUMBLE_MIN_ACTIVE;
        }

        if (gBhConstFlt_0165 < effective) {
            gBhConstFlt_0165 = effective;
        }
    }
}

void WaveAnd_047(f32 unused_param) {
    f64 impulse_level = (f64)gBhConstFlt_0165;
    f32 total_shake;

    (void)unused_param;

    if (impulse_level < BH_WAVE_RUMBLE_IMPULSE_MIN) {
        gBhConstFlt_0165 = 0.0f;
    } else {
        gBhConstFlt_0165 = (f32)(impulse_level - (impulse_level * BH_WAVE_RUMBLE_IMPULSE_DECAY));
    }

    if (gArenaWork_0776 != 0) {
        if ((gArenaWork_0779 == 0) && (gBhConstFlt_0166 == 0.0f)) {
            gArenaWork_0776 = 0;
        } else if (gArenaWork_0779 > 0) {
            if (gBhConstFlt_0164 == gBhConstFlt_0166) {
                gArenaWork_0779 -= 1;
            } else {
                f32 diff = gBhConstFlt_0164 - gBhConstFlt_0166;

                if ((f64)diff < ((f64)gBhConstFlt_0164 / BH_WAVE_RUMBLE_APPROACH_DIV)) {
                    gBhConstFlt_0166 = gBhConstFlt_0164;
                } else {
                    gBhConstFlt_0166 += diff / (f32)gArenaWork_0777;
                }
            }
        } else if ((f64)gBhConstFlt_0166 < ((f64)gBhConstFlt_0164 / BH_WAVE_RUMBLE_APPROACH_DIV)) {
            gBhConstFlt_0166 = 0.0f;
        } else {
            gBhConstFlt_0166 -= gBhConstFlt_0166 / (f32)gArenaWork_0778;
        }
    }

    total_shake = gBhConstFlt_0166 + gBhConstFlt_0165;
    if (total_shake != 0.0f) {
        f32 pak_strength = total_shake * BH_WAVE_RUMBLE_PAK_SCALE;
        u32 pak_raw;

        if (gBhConstFlt_0163 > 0.0f) {
            gBhConstFlt_0163 = -total_shake;
        } else {
            gBhConstFlt_0163 = total_shake;
        }

        pak_raw = (pak_strength >= 0.0f) ? (u32)pak_strength : 0xFFU;
        Core_Routine_005((s32)(pak_raw & 0xFFU), BH_WAVE_RUMBLE_PAK_HOLD, BH_WAVE_RUMBLE_PAK_DECAY);
    } else {
        gBhConstFlt_0163 = 0.0f;
    }
}

void WaveAnd_048(s32 lock_flag) {
    gArenaWork_0780 = lock_flag;
}
