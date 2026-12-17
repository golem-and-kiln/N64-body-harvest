/* Third-person, vehicle, and boss-arena camera tracking, collision avoidance, easing, and world-grid sync. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_ops.h"

STATIC_ASSERT(sizeof(BhWaveVec3f) == 0x0C, "BhWaveVec3f must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhWaveVec3s) == 0x06, "BhWaveVec3s must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhWaveContPad) == 0x04, "BhWaveContPad must be 0x04 bytes");
STATIC_ASSERT(sizeof(BhWavePlayerActor) == 0x1C, "BhWavePlayerActor must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhWaveRiderState) == 0x38, "BhWaveRiderState must be 0x38 bytes");
STATIC_ASSERT(sizeof(BhWaveVehicleStats) == 0x70, "BhWaveVehicleStats must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWaveCameraRig) == 0x70, "BhWaveCameraRig must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWaveCameraView) == 0x40, "BhWaveCameraView must be 0x40 bytes");

/* Converts a 32-bit guest virtual address into a generic pointer without pointer casts. */
static void *BhWaveOps_AddrToPtr(u32 addr) {
    BhWaveOpsPtrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a 16-bit fixed-point binary angle to a normalized [-1.0, 1.0] cosine. */
static f64 BhWaveOps_CosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_WAVE_TRIG_SCALE;
}

/* Converts a 16-bit fixed-point binary angle to a normalized [-1.0, 1.0] sine. */
static f64 BhWaveOps_SinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_WAVE_TRIG_SCALE;
}

/* Invokes a camera-rig subroutine whose bh_prototypes.h declaration omits its f32 * parameter. */
static void BhWaveOps_InvokeCamOp(void *fn_ptr, f32 *cam_words) {
    BhWaveCamOpFn fn = fn_ptr;

    fn(cam_words);
}

/* Resets all four camera interpolation accumulators and sets their blend step rates. */
static void BhWaveOps_ResetInterpRates(f32 step_rate) {
    gBhConstFlt_0155 = 0.0f;
    gBhConstFlt_0156 = 0.0f;
    gBhConstFlt_0157 = 0.0f;
    gBhConstFlt_0158 = 0.0f;
    gBhConstFlt_0159 = step_rate;
    gBhConstFlt_0160 = step_rate;
    gBhConstFlt_0161 = step_rate;
    gBhConstFlt_0162 = step_rate;
}

/* Initiates an active follow-yaw camera turn toward target_yaw with initial speed and acceleration. */
static void BhWaveOps_StartFollowTurn(BhWaveCameraRig *cam, s16 target_yaw, s16 speed_cur, s16 accel) {
    gArenaWork_0767 = target_yaw;
    cam->turn_active = 1;
    gArenaWork_0775 = 0;
    cam->turn_speed_cur = speed_cur;
    cam->turn_accel = accel;
}

/* Computes the minimum safe terrain clearance height at a candidate probe position. */
static s32 BhWaveOps_GetGroundClearance(const BhWaveVec3f *probe_pos, s16 base_height) {
    s16 probe_x = (s16)(s32)probe_pos->x;
    s16 probe_z = (s16)(s32)probe_pos->z;

    return (base_height - (base_height >> 2)) + (PlayerControl_012(probe_x, probe_z) >> 8);
}

/* Returns nonzero when a candidate camera probe position clips geometry or drops below clearance. */
static s32 BhWaveOps_IsProbeBlocked(BhWaveCameraRig *cam, const BhWaveVec3f *probe_pos, s16 base_height) {
    s32 hit_x = (s32)cam->goal_look.x;
    s32 hit_y = (s32)cam->goal_look.y;
    s32 hit_z = (s32)cam->goal_look.z;
    s32 clearance = BhWaveOps_GetGroundClearance(probe_pos, base_height);

    if (WeaponsAnd_062(
            (s16)(s32)probe_pos->x,
            (s16)(s32)probe_pos->y,
            (s16)(s32)probe_pos->z,
            &hit_x,
            &hit_y,
            &hit_z,
            0,
            BH_WAVE_CAM_COLLIDE_PROBE_MASK
        ) == 1) {
        return TRUE;
    }
    return ((probe_pos->y - (f32)clearance) < BH_WAVE_CAM_CLEARANCE_MIN) ? TRUE : FALSE;
}

/* Advances an eased 16-bit angle or distance channel toward target_val with end-of-curve deceleration. */
static void BhWaveOps_StepEasedValue(
    s16 *cur_val,
    s16 target_val,
    s16 start_val,
    f32 *blend_t,
    f32 *blend_step,
    s32 *ease_flag
) {
    if ((f64)(*blend_t) < 1.0) {
        *cur_val = (s16)(s32)((f32)start_val + ((*blend_t) * (f32)(target_val - start_val)));
        if (*ease_flag != 0) {
            f64 t = (f64)(*blend_t);

            if (t > BH_WAVE_EASE_DECEL_START) {
                f64 decel_step = (1.0 - t) * BH_WAVE_EASE_DECEL_SCALE;
                f64 cur_step = (f64)(*blend_step);

                if (decel_step < cur_step) {
                    *blend_step = (f32)decel_step;
                }
                if ((f64)(*blend_step) < BH_WAVE_EASE_MIN_STEP) {
                    *blend_step = (f32)BH_WAVE_EASE_MIN_STEP;
                }
            }
        }
        *blend_t += *blend_step;
    } else {
        *cur_val = target_val;
        *blend_t = 1.0f;
        *ease_flag = 0;
    }
}

/* Updates world grid tile streaming coordinates and camera directional cosines. */
static void BhWaveOps_UpdateCameraGrid(BhWaveCameraRig *cam, BhWaveCameraView *view) {
    f32 grid_x_f;
    f32 grid_z_f;
    s16 prev_tile_x;
    s16 prev_tile_z;
    s16 target_tile_x;
    s16 target_tile_z;
    s32 base_tile_x;
    s32 base_tile_z;

    if ((cam == NULL) || (view == NULL)) {
        return;
    }

    gBhState_0416 = Core_Routine_035(cam->look_at.z - cam->eye_pos.z, cam->look_at.x - cam->eye_pos.x);
    prev_tile_x = (s16)(view->grid_x >> BH_WAVE_VIEW_TILE_SHIFT);
    prev_tile_z = (s16)(view->grid_z >> BH_WAVE_VIEW_TILE_SHIFT);

    grid_x_f = (f32)((BhWaveOps_SinNorm((u16)gBhState_0416) * (f64)gArenaWork_0130) +
                     (f64)cam->look_at.x + BH_WAVE_VIEW_TILE_OFFSET);
    grid_z_f = (f32)((BhWaveOps_CosNorm((u16)gBhState_0416) * (f64)gArenaWork_0130) +
                     (f64)cam->look_at.z + BH_WAVE_VIEW_TILE_OFFSET);

    if (grid_x_f > BH_WAVE_VIEW_COORD_MAX) {
        grid_x_f = BH_WAVE_VIEW_COORD_MAX;
    }
    if (grid_x_f < BH_WAVE_VIEW_COORD_MIN) {
        grid_x_f = BH_WAVE_VIEW_COORD_MIN;
    }
    if (grid_z_f > BH_WAVE_VIEW_COORD_MAX) {
        grid_z_f = BH_WAVE_VIEW_COORD_MAX;
    }
    if (grid_z_f < BH_WAVE_VIEW_COORD_MIN) {
        grid_z_f = BH_WAVE_VIEW_COORD_MIN;
    }

    view->grid_x = (s16)(s32)grid_x_f;
    view->grid_z = (s16)(s32)grid_z_f;
    target_tile_x = (s16)(view->grid_x >> BH_WAVE_VIEW_TILE_SHIFT);
    target_tile_z = (s16)(view->grid_z >> BH_WAVE_VIEW_TILE_SHIFT);

    while (prev_tile_x < target_tile_x) {
        PlayerControl_004(0);
        prev_tile_x += 1;
    }
    while (target_tile_x < prev_tile_x) {
        PlayerControl_005(0);
        prev_tile_x -= 1;
    }
    while (prev_tile_z < target_tile_z) {
        PlayerControl_006(0);
        prev_tile_z += 1;
    }
    while (target_tile_z < prev_tile_z) {
        PlayerControl_007(0);
        prev_tile_z -= 1;
    }

    gBhConstFlt_0045 = (f32)BhWaveOps_SinNorm((u16)(gBhState_0416 + BH_WAVE_ANGLE_QUARTER_TURN));
    gBhConstFlt_0046 = (f32)BhWaveOps_CosNorm((u16)(gBhState_0416 + BH_WAVE_ANGLE_QUARTER_TURN));
    base_tile_x = (s32)(view->grid_x - BH_WAVE_VIEW_TILE_HALF_SPAN) >> BH_WAVE_VIEW_TILE_SHIFT;
    gArenaWork_0137 = base_tile_x;
    gArenaWork_0136 = base_tile_x + BH_WAVE_VIEW_TILE_COUNT;
    base_tile_z = (s32)(view->grid_z - BH_WAVE_VIEW_TILE_HALF_SPAN) >> BH_WAVE_VIEW_TILE_SHIFT;
    gArenaWork_0139 = base_tile_z;
    gArenaWork_0138 = base_tile_z + BH_WAVE_VIEW_TILE_COUNT;
    gArenaWork_0133 = base_tile_x << BH_WAVE_VIEW_TILE_SHIFT;
    gArenaWork_0135 = base_tile_z << BH_WAVE_VIEW_TILE_SHIFT;
    gArenaWork_0132 = gArenaWork_0136 << BH_WAVE_VIEW_TILE_SHIFT;
    gArenaWork_0134 = gArenaWork_0138 << BH_WAVE_VIEW_TILE_SHIFT;
}

/* Copies the active camera eye/look-at coordinates and angles into the camera view snapshot. */
static void BhWaveOps_SyncCameraSnapshot(const BhWaveCameraRig *cam, BhWaveCameraView *view) {
    if ((cam == NULL) || (view == NULL)) {
        return;
    }

    view->eye_pos.x = cam->eye_pos.x;
    view->eye_pos.y = cam->eye_pos.y;
    view->eye_pos.z = cam->eye_pos.z;
    view->look_at.x = cam->look_at.x;
    view->look_at.y = cam->look_at.y;
    view->look_at.z = cam->look_at.z;
    view->look_x_int = (s16)(s32)cam->look_at.x;
    view->look_z_int = (s16)(s32)cam->look_at.z;
    view->cur_dist = cam->cur_dist;
    view->cur_pitch = cam->cur_pitch;
    view->fov_scale = gArenaWork_0153;
}

void WaveAnd_025(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *player_raw = BhWaveOps_AddrToPtr(gBhState_0019);
    const BhWavePlayerActor *player = player_raw;
    BhWaveVec3f focus_pos;

    if (gArenaWork_0757 == 0) {
        BhWaveOps_ResetInterpRates(BH_WAVE_CAM_BLEND_STEP_DEFAULT);
        cam->orbit_yaw = player->yaw;
    }
    if ((gBhState_0025 & BH_WAVE_CAM_RECENTER_FLAG) != 0U) {
        gArenaWork_0785 = 1;
        gGameData_0330 = 0U;
    }
    if (gArenaWork_0785 == 1) {
        s16 yaw_diff = WaveAnd_019(player->yaw, cam->orbit_yaw);
        s32 abs_diff = ABS((s32)yaw_diff);

        if (yaw_diff < 0) {
            cam->orbit_yaw = (s16)(cam->orbit_yaw - (yaw_diff / BH_WAVE_CAM_FOLLOW_DIVISOR));
        } else {
            cam->orbit_yaw = (s16)(cam->orbit_yaw + (yaw_diff / BH_WAVE_CAM_FOLLOW_DIVISOR));
        }
        if (abs_diff >= BH_WAVE_CAM_FOLLOW_SNAP_MIN) {
            gGameData_0330 = 1U;
        }
        if ((abs_diff < BH_WAVE_CAM_FOLLOW_SNAP_DONE) && (gGameData_0330 == 1U)) {
            cam->orbit_yaw = player->yaw;
            gArenaWork_0785 = 0;
            gGameData_0330 = 0U;
        }
    }
    if (gArenaWork_0431 != 0) {
        if (gArenaWork_0453 == 0) {
            if (WaveAnd_019(player->yaw, cam->orbit_yaw) < 0) {
                cam->orbit_yaw = (s16)(cam->orbit_yaw + BH_WAVE_CAM_ORBIT_STEP);
            } else {
                cam->orbit_yaw = (s16)(cam->orbit_yaw - BH_WAVE_CAM_ORBIT_STEP);
            }
        } else {
            cam->orbit_yaw = (s16)(cam->orbit_yaw + gArenaWork_0453);
        }
    }
    gArenaWork_0434 = cam->orbit_yaw;
    cam->target_dist = BH_WAVE_CAM_FOLLOW_DIST_DEFAULT;
    focus_pos.x = (f32)((f64)player->pos_x - (BhWaveOps_CosNorm((u16)cam->orbit_yaw) * BH_WAVE_CAM_FOLLOW_RADIUS));
    focus_pos.y = (f32)(player->pos_y + BH_WAVE_CAM_FOLLOW_HEIGHT);
    focus_pos.z = (f32)((f64)player->pos_z - (BhWaveOps_SinNorm((u16)cam->orbit_yaw) * BH_WAVE_CAM_FOLLOW_RADIUS));
    WaveAnd_026(cam_words, &focus_pos.x);
}

void WaveAnd_026(f32 *cam_words, f32 *focus_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *focus_raw = focus_words;
    const BhWaveVec3f *focus_pos = focus_raw;
    void *aim_raw = BhWaveOps_AddrToPtr(gArenaWork_0552);
    const BhWaveVec3s *aim_pos = aim_raw;
    f32 dx = (f32)aim_pos->x - focus_pos->x;
    f32 dy = (f32)aim_pos->y - focus_pos->y;
    f32 dz = (f32)aim_pos->z - focus_pos->z;
    f32 horiz_dist = sqrtf((dx * dx) + (dz * dz));
    s16 yaw_diff;
    s16 orbit_yaw;

    if ((gArenaWork_0757 == 0) || (gGameData_0331 != 0U)) {
        cam->aim_pitch = (s16)-Core_Routine_035(horiz_dist, dy);
        cam->aim_yaw = gArenaWork_0638;
        if (gGameData_0331 != 0U) {
            gGameData_0331 -= 1U;
        } else {
            gGameData_0331 = 1U;
        }
    }
    yaw_diff = WaveAnd_019(gArenaWork_0638, cam->aim_yaw);
    if (yaw_diff < BH_WAVE_CAM_YAW_CLAMP_NEG) {
        s32 step = MIN(-BH_WAVE_CAM_YAW_LIMIT - (s32)yaw_diff, BH_WAVE_CAM_ORBIT_STEP);

        cam->aim_yaw = (s16)(cam->aim_yaw + step);
        cam->aim_pitch = (s16)(cam->aim_pitch - step);
    }
    if (yaw_diff >= BH_WAVE_CAM_YAW_CLAMP_POS) {
        s32 step = MIN((s32)yaw_diff - BH_WAVE_CAM_YAW_LIMIT, BH_WAVE_CAM_ORBIT_STEP);

        cam->aim_yaw = (s16)(cam->aim_yaw - step);
        cam->aim_pitch = (s16)(cam->aim_pitch + step);
    }
    orbit_yaw = cam->orbit_yaw;
    cam->target_roll = 0;
    cam->target_yaw = (s16)(BH_WAVE_ANGLE_QUARTER_TURN - orbit_yaw);
    cam->target_pitch = cam->aim_pitch;
    cam->goal_eye.x = (f32)((BhWaveOps_CosNorm((u16)orbit_yaw) * BH_WAVE_CAM_EYE_DIST) + (f64)focus_pos->x);
    cam->goal_eye.y = (f32)((BhWaveOps_SinNorm((u16)(-cam->aim_pitch)) * BH_WAVE_CAM_EYE_DIST) + (f64)focus_pos->y);
    cam->goal_eye.z = (f32)((BhWaveOps_SinNorm((u16)orbit_yaw) * BH_WAVE_CAM_EYE_DIST) + (f64)focus_pos->z);
}

void WaveAnd_027(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *player_raw = BhWaveOps_AddrToPtr(gBhState_0019);
    const BhWavePlayerActor *player = player_raw;
    void *stats_raw = &gArenaWork_0018;
    const BhWaveVehicleStats *stats = stats_raw;

    if (gArenaWork_0141 != 0) {
        WaveAnd_028(cam_words);
        return;
    }
    if (gArenaWork_0757 != 0) {
        if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_MODE_1) {
            cam->target_pitch = BH_WAVE_CAM_VEHICLE_PITCH_LO;
            cam->target_dist = (s16)(stats[player->type_id].pitch_primary << BH_WAVE_CAM_VEHICLE_DIST_SHIFT);
        } else {
            cam->target_pitch = BH_WAVE_CAM_VEHICLE_PITCH_HI;
            cam->target_dist = (s16)(stats[player->type_id].pitch_alt << BH_WAVE_CAM_VEHICLE_DIST_SHIFT);
        }
        gBhConstFlt_0155 = 0.0f;
        gBhConstFlt_0156 = 0.0f;
        gBhConstFlt_0157 = 0.0f;
        gBhConstFlt_0158 = 0.0f;
        cam->vel.x = 0.0f;
        cam->vel.y = 0.0f;
        cam->vel.z = 0.0f;
    }
    BhWaveOps_InvokeCamOp(WaveAnd_041, cam_words);
    BhWaveOps_InvokeCamOp(WaveAnd_039, cam_words);
    WaveAnd_040(cam_words);
    WaveAnd_042(cam_words);
    WaveAnd_033(cam_words);
}

void WaveAnd_028(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *player_raw = BhWaveOps_AddrToPtr(gBhState_0019);
    const BhWavePlayerActor *player = player_raw;
    void *rider_raw = BhWaveOps_AddrToPtr(gBhState_0214);
    const BhWaveRiderState *rider = rider_raw;
    void *stats_raw = &gArenaWork_0018;
    const BhWaveVehicleStats *stats = stats_raw;
    s16 yaw_diff;
    f32 follow_dist;
    BhWaveVec3f focus_pos;

    if (gArenaWork_0757 == 0) {
        BhWaveOps_ResetInterpRates(BH_WAVE_CAM_BLEND_STEP_DEFAULT);
        cam->orbit_yaw = player->prev_yaw;
    }
    yaw_diff = WaveAnd_019((s16)(player->prev_yaw - rider->yaw_offset), cam->orbit_yaw);
    if (yaw_diff >= BH_WAVE_CAM_YAW_CLAMP_POS) {
        s16 step = (s16)(yaw_diff - BH_WAVE_CAM_YAW_LIMIT);

        if (gArenaWork_0622 < step) {
            step = gArenaWork_0622;
        }
        cam->orbit_yaw = (s16)(cam->orbit_yaw - step);
    }
    if (yaw_diff < BH_WAVE_CAM_YAW_CLAMP_NEG) {
        s16 step = (s16)(-BH_WAVE_CAM_YAW_LIMIT - yaw_diff);

        if (gArenaWork_0622 < step) {
            step = gArenaWork_0622;
        }
        cam->orbit_yaw = (s16)(cam->orbit_yaw + step);
    }
    cam->target_dist = BH_WAVE_CAM_RIDER_DIST_DEFAULT;
    follow_dist = (f32)(stats[player->type_id].follow_dist_half * 2);
    focus_pos.x = (f32)((f64)player->pos_x - (BhWaveOps_CosNorm((u16)cam->orbit_yaw) * (f64)follow_dist));
    focus_pos.y = (f32)(stats[player->type_id].height_offset + player->pos_y + BH_WAVE_CAM_RIDER_HEIGHT_PAD);
    focus_pos.z = (f32)((f64)player->pos_z - (BhWaveOps_SinNorm((u16)cam->orbit_yaw) * (f64)follow_dist));
    WaveAnd_026(cam_words, &focus_pos.x);
}

void WaveAnd_029(f32 *out_pos_words, f32 *origin_words, f32 *scratch_words, s16 yaw, u16 pitch, s16 dist) {
    void *out_raw = out_pos_words;
    BhWaveVec3f *out_pos = out_raw;
    void *origin_raw = origin_words;
    const BhWaveVec3f *origin = origin_raw;
    f32 sin_yaw = (f32)BhWaveOps_SinNorm((u16)yaw);
    f32 cos_yaw = (f32)BhWaveOps_CosNorm((u16)yaw);
    f32 sin_pitch = (f32)BhWaveOps_SinNorm(pitch);
    f32 cos_pitch = (f32)BhWaveOps_CosNorm(pitch);
    f32 rot_x;
    f32 rot_y;
    f32 rot_z;
    f32 neg_dist;

    (void)scratch_words;

    out_pos->x = 0.0f;
    out_pos->y = 0.0f;
    out_pos->z = 1.0f;

    rot_x = out_pos->x;
    rot_y = (out_pos->y * cos_pitch) - (out_pos->z * sin_pitch);
    rot_z = (out_pos->y * sin_pitch) + (out_pos->z * cos_pitch);

    out_pos->x = (rot_z * sin_yaw) + (rot_x * cos_yaw);
    out_pos->y = rot_y;
    out_pos->z = (rot_z * cos_yaw) - (rot_x * sin_yaw);

    neg_dist = (f32)(-dist);
    out_pos->x *= neg_dist;
    out_pos->y *= neg_dist;
    out_pos->z *= neg_dist;

    out_pos->x += origin->x;
    out_pos->y += origin->y;
    out_pos->z += origin->z;
}

void WaveAnd_030(s32 height_offset) {
    if (height_offset >= BH_WAVE_CAM_MIN_WATER_HEIGHT) {
        gArenaWork_0783 = height_offset;
        return;
    }
    gArenaWork_0783 = BH_WAVE_CAM_MIN_WATER_HEIGHT;
}

void WaveAnd_031(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *player_raw = BhWaveOps_AddrToPtr(gBhState_0019);
    const BhWavePlayerActor *player = player_raw;

    cam->goal_look.x = (f32)player->pos_x;
    cam->goal_look.y = (f32)player->pos_y + (f32)gArenaWork_0783;
    cam->goal_eye.x = cam->goal_look.x;
    cam->goal_eye.y = cam->goal_look.y;
    cam->goal_look.z = (f32)player->pos_z;
    cam->goal_eye.z = cam->goal_look.z;
}

void WaveAnd_032(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *pad_raw = &gBhState_0025;
    const BhWaveContPad *pad = pad_raw;
    void *deg_raw = &gGameData_0238;
    const s16 *turn_thresh_deg = deg_raw;
    s16 desired_yaw = WaveAnd_049(cam_words);
    s16 yaw_delta = WaveAnd_019(desired_yaw, cam->follow_yaw);

    if (cam->turn_active == 0) {
        if (((pad->button & BH_WAVE_CAM_Z_TARGET_FLAG) != 0U) &&
            ((gArenaWork_0467 & BH_WAVE_CAM_AIM_LOCK_BLOCKED) == 0)) {
            if (gArenaWork_0770 == 0) {
                BhWaveOps_StartFollowTurn(
                    cam,
                    desired_yaw,
                    BH_WAVE_CAM_Z_TURN_SPEED_CUR,
                    BH_WAVE_CAM_Z_TURN_ACCEL
                );
                cam->turn_speed_max = BH_WAVE_CAM_Z_TURN_SPEED_MAX;
            } else {
                s16 z_delta = WaveAnd_019(desired_yaw, cam->follow_yaw);
                s32 abs_z_delta = ABS((s32)z_delta);

                if (abs_z_delta < BH_WAVE_CAM_Z_SNAP_THRESH) {
                    cam->follow_yaw = desired_yaw;
                } else {
                    cam->follow_yaw = (s16)(s32)((f64)cam->follow_yaw - ((f64)z_delta * BH_WAVE_CAM_FOLLOW_BLEND_FRAC));
                }
            }
        } else {
            s32 abs_delta = ABS((s32)yaw_delta);
            s32 turn_thresh_angle = ((s32)(*turn_thresh_deg) * BH_WAVE_ANGLE_FULL_RANGE) / BH_WAVE_DEGREES_FULL_CIRCLE;

            if (turn_thresh_angle < abs_delta) {
                if (pad->stick_y >= 0) {
                    BhWaveOps_StartFollowTurn(
                        cam,
                        desired_yaw,
                        BH_WAVE_CAM_TURN_SPEED_INIT,
                        BH_WAVE_CAM_TURN_SPEED_INIT
                    );
                }
            } else if ((pad->stick_y == 0) && (pad->stick_x == 0) &&
                       (yaw_delta != 0) && (gArenaWork_0768 == 0)) {
                BhWaveOps_StartFollowTurn(
                    cam,
                    desired_yaw,
                    BH_WAVE_CAM_TURN_SPEED_INIT,
                    BH_WAVE_CAM_TURN_SPEED_INIT
                );
            } else {
                gArenaWork_0767 = cam->follow_yaw;
            }
        }
    }

    WaveAnd_050(cam_words);

    if (((cam->turn_active != 0) && (gArenaWork_0784 == 0)) || (gArenaWork_0785 != 0)) {
        s16 turn_delta = WaveAnd_019(gArenaWork_0767, cam->follow_yaw);
        s32 abs_turn_delta = ABS((s32)turn_delta);
        s16 next_speed;

        if (((pad->button & BH_WAVE_CAM_Z_TARGET_FLAG) == 0U) && (gArenaWork_0785 == 0)) {
            cam->turn_speed_max = (s16)(s32)(((f32)abs_turn_delta / (f32)BH_WAVE_TRIG_SCALE) * BH_WAVE_CAM_TURN_SPEED_SCALE);
        } else {
            if (cam->turn_speed_cur < BH_WAVE_CAM_Z_TURN_SPEED_CUR) {
                cam->turn_speed_cur = BH_WAVE_CAM_Z_TURN_SPEED_CUR;
            }
            cam->turn_accel = BH_WAVE_CAM_Z_TURN_ACCEL;
            cam->turn_speed_max = BH_WAVE_CAM_Z_TURN_SPEED_MAX;
        }

        next_speed = (s16)(cam->turn_speed_cur + (ABS((s32)cam->turn_speed_max - (s32)cam->turn_speed_cur) / 2));
        if (cam->turn_speed_max < next_speed) {
            next_speed = cam->turn_speed_max;
        }
        if (next_speed < BH_WAVE_CAM_Z_SNAP_THRESH) {
            next_speed = BH_WAVE_CAM_TURN_SPEED_MIN;
        }
        cam->turn_speed_cur = next_speed;

        if (cam->turn_speed_cur >= abs_turn_delta) {
            cam->turn_active = 0;
            cam->follow_yaw = gArenaWork_0767;
            gArenaWork_0785 = 0;
            gArenaWork_0784 = 0;
        } else if (turn_delta < 0) {
            cam->follow_yaw = (s16)(cam->follow_yaw + cam->turn_speed_cur);
        } else {
            cam->follow_yaw = (s16)(cam->follow_yaw - cam->turn_speed_cur);
        }

        if ((pad->stick_y >= 0) || ((pad->button & BH_WAVE_CAM_Z_TARGET_FLAG) != 0U)) {
            gArenaWork_0767 = desired_yaw;
        }
    }

    if (gArenaWork_0768 != 0) {
        s16 manual_delta = WaveAnd_019(gArenaWork_0767, cam->follow_yaw);

        cam->turn_speed_cur = BH_WAVE_CAM_TURN_SPEED_INIT;
        if (manual_delta != 0) {
            if (gArenaWork_0768 > 0) {
                cam->follow_yaw = (s16)(cam->follow_yaw + cam->turn_speed_cur + gArenaWork_0768);
            } else {
                cam->follow_yaw = (s16)((cam->follow_yaw + gArenaWork_0768) - cam->turn_speed_cur);
            }
        } else {
            cam->follow_yaw = (s16)(cam->follow_yaw + gArenaWork_0768);
        }
    }

    cam->target_yaw = (s16)(BH_WAVE_ANGLE_QUARTER_TURN - cam->follow_yaw);
    DestructiblesAnd_113(cam->follow_yaw);
}

void WaveAnd_033(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *player_raw = BhWaveOps_AddrToPtr(gBhState_0019);
    const BhWavePlayerActor *player = player_raw;
    void *stats_raw = &gArenaWork_0018;
    const BhWaveVehicleStats *stats = stats_raw;
    s16 base_height = stats[player->type_id].height_offset;
    s16 probe_pitch = cam->target_pitch;
    BhWaveVec3f probe_pos;
    BhWaveVec3f scratch_vec;
    s32 pitch_delta;
    s32 abs_delta;

    WaveAnd_029(&probe_pos.x, &cam->look_at.x, &scratch_vec.x, cam->cur_yaw, (u16)probe_pitch, cam->cur_dist);
    while ((BhWaveOps_IsProbeBlocked(cam, &probe_pos, base_height) != FALSE) &&
           (probe_pitch != BH_WAVE_CAM_MAX_PITCH)) {
        probe_pitch = (s16)(probe_pitch + BH_WAVE_CAM_PITCH_STEP);
        gArenaWork_0766 = BH_WAVE_CAM_COLLIDE_HOLD;
        if (probe_pitch >= (BH_WAVE_CAM_MAX_PITCH + 1)) {
            probe_pitch = BH_WAVE_CAM_MAX_PITCH;
        }
        WaveAnd_029(&probe_pos.x, &cam->look_at.x, &scratch_vec.x, cam->cur_yaw, (u16)probe_pitch, cam->cur_dist);
    }

    if (gArenaWork_0766 != 0) {
        gArenaWork_0766 -= 1;
    } else {
        s16 cur_target = cam->target_pitch;
        s16 lowered = (s16)(cur_target - BH_WAVE_CAM_PITCH_STEP);

        if ((cam->zoom_mode == BH_WAVE_CAM_ZOOM_MODE_1) || (cam->zoom_mode == BH_WAVE_CAM_ZOOM_MODE_0)) {
            probe_pitch = MAX(lowered, (s16)BH_WAVE_CAM_VEHICLE_PITCH_LO);
        } else {
            probe_pitch = MAX(lowered, (s16)BH_WAVE_CAM_VEHICLE_PITCH_HI);
        }
        WaveAnd_029(&probe_pos.x, &cam->look_at.x, &scratch_vec.x, cam->cur_yaw, (u16)probe_pitch, cam->cur_dist);
        if (BhWaveOps_IsProbeBlocked(cam, &probe_pos, base_height) != FALSE) {
            gArenaWork_0766 = BH_WAVE_CAM_COLLIDE_HOLD;
            probe_pitch = cam->target_pitch;
        }
    }

    pitch_delta = (s32)probe_pitch - (s32)cam->target_pitch;
    abs_delta = ABS(pitch_delta);
    if ((f64)abs_delta <= BH_WAVE_CAM_PITCH_SNAP_THRESH) {
        cam->target_pitch = probe_pitch;
        return;
    }
    cam->target_pitch = (s16)((s32)cam->target_pitch + (s32)((f64)pitch_delta / BH_WAVE_CAM_PITCH_SMOOTH_DIV));
}

void WaveAnd_034(void) {
    /* bh_prototypes.h declares WaveAnd_034(void); helper preserves full grid-sync logic. */
    BhWaveOps_UpdateCameraGrid(NULL, NULL);
}

void WaveAnd_035(void) {
    /* bh_prototypes.h declares WaveAnd_035(void); helper preserves full snapshot logic. */
    BhWaveOps_SyncCameraSnapshot(NULL, NULL);
}

void WaveAnd_036(f32 *cam_words) {
    void *cam_raw = cam_words;
    BhWaveCameraRig *cam = cam_raw;
    void *orig_raw = &gArenaWork_0760;
    BhWaveVec3f *interp_origin = orig_raw;

    if (gBhConstFlt_0155 == 0.0f) {
        interp_origin->x = cam->look_at.x;
        interp_origin->y = cam->look_at.y;
        interp_origin->z = cam->look_at.z;
    }
    if (gBhConstFlt_0156 == 0.0f) {
        gArenaWork_0761 = (s32)cam->cur_yaw;
    }
    if (gBhConstFlt_0157 == 0.0f) {
        gArenaWork_0762 = cam->cur_pitch;
    }
    if (gBhConstFlt_0158 == 0.0f) {
        gArenaWork_0763 = cam->cur_dist;
    }

    if ((f64)gBhConstFlt_0155 < 1.0) {
        cam->look_at.x = ((cam->goal_eye.x - interp_origin->x) * gBhConstFlt_0155) + interp_origin->x;
        cam->look_at.y = ((cam->goal_eye.y - interp_origin->y) * gBhConstFlt_0155) + interp_origin->y;
        cam->look_at.z = ((cam->goal_eye.z - interp_origin->z) * gBhConstFlt_0155) + interp_origin->z;
        gBhConstFlt_0155 += gBhConstFlt_0159;
    } else {
        cam->look_at.x = cam->goal_eye.x;
        cam->look_at.y = cam->goal_eye.y;
        cam->look_at.z = cam->goal_eye.z;
        gBhConstFlt_0155 = 1.0f;
    }

    if ((f64)gBhConstFlt_0156 < 1.0) {
        s32 start_yaw = gArenaWork_0761;
        s32 delta_yaw = (s32)cam->target_yaw - start_yaw;

        if (delta_yaw >= BH_WAVE_ANGLE_WRAP_POS_THRESH) {
            start_yaw += BH_WAVE_ANGLE_FULL_RANGE;
            gArenaWork_0761 = start_yaw;
            delta_yaw = (s32)cam->target_yaw - start_yaw;
        } else if (delta_yaw < BH_WAVE_ANGLE_WRAP_NEG_THRESH) {
            start_yaw -= BH_WAVE_ANGLE_FULL_RANGE;
            gArenaWork_0761 = start_yaw;
            delta_yaw = (s32)cam->target_yaw - start_yaw;
        }
        cam->cur_yaw = (s16)(s32)((f32)start_yaw + (gBhConstFlt_0156 * (f32)delta_yaw));
        gBhConstFlt_0156 += gBhConstFlt_0160;
    } else {
        cam->cur_yaw = cam->target_yaw;
        gBhConstFlt_0156 = 1.0f;
    }

    BhWaveOps_StepEasedValue(
        &cam->cur_pitch,
        cam->target_pitch,
        gArenaWork_0762,
        &gBhConstFlt_0157,
        &gBhConstFlt_0161,
        &gArenaWork_0765
    );
    BhWaveOps_StepEasedValue(
        &cam->cur_dist,
        cam->target_dist,
        gArenaWork_0763,
        &gBhConstFlt_0158,
        &gBhConstFlt_0162,
        &gArenaWork_0764
    );

    cam->cur_roll = cam->target_roll;
}
