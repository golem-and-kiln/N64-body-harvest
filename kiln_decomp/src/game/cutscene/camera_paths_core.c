/* Indoor cutscene/room camera orbit, smooth interpolation, yaw alignment, and collision clamping. */
#include "game_api.h"
#include "cutscene/camera_paths_core.h"

STATIC_ASSERT(sizeof(BhCsControllerState) == 6, "BhCsControllerState must match 6-byte OSContPad layout");
STATIC_ASSERT(offsetof(BhCsPlayerInside, yaw) == 0x0E, "BhCsPlayerInside.yaw must be at 0x0E");
STATIC_ASSERT(offsetof(BhCsPlayerInside, real_x) == 0x4C, "BhCsPlayerInside.real_x must be at 0x4C");
STATIC_ASSERT(offsetof(BhCsPlayerInside, real_z) == 0x54, "BhCsPlayerInside.real_z must be at 0x54");
STATIC_ASSERT(offsetof(CameraPathsCoreBhCsRoomHeader, cam_height_packed) == 0x2E, "BhCsRoomHeader.cam_height_packed must be at 0x2E");
STATIC_ASSERT(sizeof(BhCsRayHitResult) == 0x20, "BhCsRayHitResult must be 0x20 bytes");

static void *Cs_AddrToPtr(u32 addr) {
    BhCsPtrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

void Cs_Task_119(u16 target_x, u16 target_z, s16 target_y) {
    gCsData_0217 = target_x;
    gCsData_0218 = target_z;
    gCsData_0219 = target_y;
}

void Cs_Task_120(void *out_pos_ptr, f32 *target_pos_ptr, s16 yaw, u16 pitch, f32 distance) {
    void *target_raw = target_pos_ptr;
    void *player_raw = &gCsData_0193;
    Vec3f *out_pos = out_pos_ptr;
    Vec3f *target_pos = target_raw;
    BhCsPlayerInside *player = player_raw;
    f32 prev_x = out_pos->x;
    f32 sin_yaw = (f32)((f64)(f32)sins((u16)yaw) / BH_CS_TRIG_SCALE);
    f32 cos_yaw = (f32)((f64)(f32)coss((u16)yaw) / BH_CS_TRIG_SCALE);
    f32 sin_pitch = (f32)((f64)(f32)sins(pitch) / BH_CS_TRIG_SCALE);
    f32 cos_pitch = (f32)((f64)(f32)coss(pitch) / BH_CS_TRIG_SCALE);
    f32 neg_dist;
    s32 wall_hit;

    out_pos->x = cos_pitch * sin_yaw;
    out_pos->y = -sin_pitch;
    out_pos->z = cos_pitch * cos_yaw;

    if (distance == 0.0f) {
        distance = BH_CS_CAM_MIN_NONZERO_DIST;
    }

    neg_dist = -distance;
    out_pos->x = (out_pos->x * neg_dist) + target_pos->x;
    out_pos->y = (out_pos->y * neg_dist) + target_pos->y;
    out_pos->z = (out_pos->z * neg_dist) + target_pos->z;

    if (gCsData_0067 == 0) {
        return;
    }

    wall_hit = FALSE;
    if ((prev_x < out_pos->x) &&
        (Cs_Task_094((s32)(player->real_x + BH_CS_CELL_SIZE), (s32)player->real_z) != 0)) {
        wall_hit = TRUE;
    } else if ((out_pos->x < prev_x) &&
               (Cs_Task_094((s32)(gCsFlt_0016 - BH_CS_CELL_SIZE), (s32)gCsFlt_0017) != 0)) {
        wall_hit = TRUE;
    }

    if (wall_hit) {
        if (gCsData_0206 == 0) {
            gCsData_0227 = gCsFlt_0024;
        } else {
            gCsFlt_0024 = gCsData_0227;
        }
        gCsData_0206 = 1;
        out_pos->x = prev_x;
        return;
    }

    if (gCsData_0206 != 0) {
        f32 target_x = out_pos->x;
        f32 delta_target;
        f32 delta_cam;

        gCsData_0227 += (gCsFlt_0024 - gCsData_0227) / BH_CS_CAM_SMOOTH_DIV;
        prev_x += (target_x - prev_x) / BH_CS_CAM_SMOOTH_DIV;

        delta_target = (gCsData_0227 <= gCsFlt_0024)
            ? (gCsFlt_0024 - gCsData_0227)
            : (gCsData_0227 - gCsFlt_0024);
        if (delta_target < BH_CS_CAM_SNAP_EPSILON) {
            delta_cam = (target_x <= prev_x)
                ? (prev_x - target_x)
                : (target_x - prev_x);
            if (delta_cam < BH_CS_CAM_SNAP_EPSILON) {
                gCsData_0206 = 0;
            }
        }

        gCsFlt_0024 = gCsData_0227;
        out_pos->x = prev_x;
    }
}

void Cs_Task_121(void) {
    CameraPathsCoreBhCsRoomHeader *room = Cs_AddrToPtr(gCsData_0207);
    void *interp_start_raw = &gCsData_0214;
    void *player_raw = &gCsData_0193;
    Vec3f *interp_start = interp_start_raw;
    BhCsPlayerInside *player = player_raw;
    f32 target_x = (f32)(((f64)room->cam_grid_x - BH_CS_CAM_DIST_CHANGE_EPS) * BH_CS_CELL_SIZE_D);
    f32 target_y = (f32)(((room->cam_height_packed >> 1) & BH_CS_CAM_HEIGHT_MASK) + BH_CS_CAM_LOOK_HEIGHT_BASE);
    f32 target_z = (f32)(((f64)room->cam_grid_z - BH_CS_CAM_DIST_CHANGE_EPS) * BH_CS_CELL_SIZE_D);

    if ((f64)gCsFlt_0022 < (f64)BH_CS_CAM_LERP_DONE) {
        gCsFlt_0006 = ((target_x - interp_start->x) * gCsFlt_0022) + interp_start->x;
        gCsFlt_0007 = ((target_y - interp_start->y) * gCsFlt_0022) + interp_start->y;
        gCsFlt_0008 = ((target_z - interp_start->z) * gCsFlt_0022) + interp_start->z;
        gCsFlt_0022 += BH_CS_CAM_LERP_STEP;
    } else {
        gCsFlt_0006 = target_x;
        gCsFlt_0007 = target_y;
        gCsFlt_0008 = target_z;
        gCsFlt_0022 = BH_CS_CAM_LERP_DONE;
    }

    gCsFlt_0011 = (f32)(((f64)((f32)gCsData_0217 + player->real_x) * BH_CS_CAM_DIST_CHANGE_EPS) - BH_CS_CELL_SIZE_D);
    gCsFlt_0012 = BH_CS_CAM_LOOK_HEIGHT;
    gCsFlt_0013 = (f32)(((f64)((f32)gCsData_0218 + player->real_z) * BH_CS_CAM_DIST_CHANGE_EPS) - BH_CS_CELL_SIZE_D);
}

void Cs_Task_122(void) {
    void *player_raw = &gCsData_0193;
    BhCsPlayerInside *player = player_raw;
    f32 look_x = player->real_x - BH_CS_CELL_SIZE;

    gCsFlt_0006 = look_x - BH_CS_CELL_SIZE;
    gCsFlt_0007 = BH_CS_CAM_FIXED_HEIGHT;
    gCsFlt_0008 = (player->real_z + BH_CS_CAM_SIDE_Z_OFFSET) - BH_CS_CELL_SIZE;
    gCsFlt_0011 = look_x;
    gCsFlt_0012 = BH_CS_CAM_LOOK_HEIGHT;
    gCsFlt_0013 = player->real_z - BH_CS_CELL_SIZE;
}

void Cs_Task_123(void) {
    void *player_raw = &gCsData_0193;
    BhCsPlayerInside *player = player_raw;
    u16 angle = (u16)(player->yaw + BH_CS_CAM_ANGLE_45);

    gCsFlt_0011 = player->real_x - BH_CS_CELL_SIZE;
    gCsFlt_0012 = BH_CS_CAM_LOOK_HEIGHT;
    gCsFlt_0013 = player->real_z - BH_CS_CELL_SIZE;
    gCsFlt_0006 = (f32)(((f64)player->real_x - (((f64)(f32)coss(angle) / BH_CS_TRIG_SCALE) * BH_CS_CAM_ORBIT_RADIUS)) - BH_CS_CELL_SIZE_D);
    gCsFlt_0007 = BH_CS_CAM_FIXED_HEIGHT;
    gCsFlt_0008 = (f32)(((f64)player->real_z - (((f64)(f32)sins(angle) / BH_CS_TRIG_SCALE) * BH_CS_CAM_ORBIT_RADIUS)) - BH_CS_CELL_SIZE_D);
}

void Cs_Task_124(void) {
    gCsData_0221 = BH_CS_CAM_MODE_FIXED_ANGLE;
}

void Cs_Task_125(void) {
    gCsData_0221 = gBhState_0392;
}

void Cs_Task_126(void) {
    void *player_raw = &gCsData_0193;
    void *target_raw = &gCsFlt_0024;
    void *vel_raw = &gCsData_0224;
    void *cam_pos_raw = &gCsData_0225;
    BhCsPlayerInside *player = player_raw;
    Vec3f *target_pos = target_raw;
    Vec3f *cam_vel = vel_raw;
    Vec3f *cam_pos = cam_pos_raw;

    gCsData_0222 = (s16)(BH_CS_CAM_ANGLE_270 - gCsData_0194);
    gCsFlt_0023 = BH_CS_CAM_INIT_DIST;
    gCsData_0223 = BH_CS_CAM_INIT_PITCH;
    gCsData_0223 = Core_Routine_033(BH_CS_CAM_HEIGHT_OFFSET / gCsFlt_0023);

    target_pos->x = player->real_x - BH_CS_CELL_SIZE;
    target_pos->z = player->real_z - BH_CS_CELL_SIZE;
    target_pos->y = BH_CS_CAM_HEIGHT_OFFSET;
    osSyncPrintf("PlayerInside.RealXpos=%f\n", (f64)player->real_x);

    cam_vel->x = 0.0f;
    cam_vel->y = 0.0f;
    cam_vel->z = 0.0f;

    if (gCsData_0067 != 0) {
        gCsData_0067 = 0;
        Cs_Task_120(cam_pos, &gCsFlt_0024, gCsData_0222, (u16)gCsData_0223, gCsFlt_0023);
        gCsData_0067 = 1;
    } else {
        Cs_Task_120(cam_pos, &gCsFlt_0024, gCsData_0222, (u16)gCsData_0223, gCsFlt_0023);
    }

    gCsData_0192 = (s16)(BH_CS_CAM_ANGLE_90 - gCsData_0222);
}

void Cs_Task_127(void) {
    void *target_raw = &gCsFlt_0024;
    void *cam_pos_raw = &gCsData_0225;
    Vec3f *target_pos = target_raw;
    Vec3f *cam_pos = cam_pos_raw;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 dist_diff;

    if (gCsData_0206 == 0) {
        target_pos->x = gCsFlt_0016 - BH_CS_CELL_SIZE;
    }
    target_pos->y = BH_CS_CAM_HEIGHT_OFFSET;
    target_pos->z = gCsFlt_0017 - BH_CS_CELL_SIZE;

    dx = target_pos->x - cam_pos->x;
    dy = target_pos->y - cam_pos->y;
    dz = target_pos->z - cam_pos->z;
    dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));

    if (gCsData_0067 != 0) {
        gCsFlt_0010 = BH_CS_CAM_MAX_DIST;
    } else {
        gCsFlt_0010 = BH_CS_CAM_HEIGHT_OFFSET;
    }

    dist_diff = (gCsFlt_0023 <= dist) ? (dist - gCsFlt_0023) : (gCsFlt_0023 - dist);
    if ((f64)dist_diff > BH_CS_CAM_DIST_CHANGE_EPS) {
        gCsFlt_0023 = dist;
    }

    if (gCsFlt_0023 > BH_CS_CAM_MAX_DIST) {
        gCsFlt_0023 = BH_CS_CAM_MAX_DIST;
    } else if (gCsFlt_0023 < BH_CS_CAM_MIN_DIST) {
        gCsFlt_0023 = BH_CS_CAM_MIN_DIST;
    }

    if ((Core_Routine_031(0, BH_CS_INPUT_UNLOCK_FRAMES) != 0) && !(gCsData_0116 & BH_CS_INPUT_LOCK_BIT)) {
        gCsData_0067 = (gCsData_0067 != 0) ? 0 : 1;
    }

    if (gCsData_0067 != 0) {
        if (gCsData_0209 == gCsData_0210) {
            gCsData_0211 = gCsData_0209;
        }
        gCsData_0222 = (s16)gCsData_0209;
    } else {
        gCsData_0212 = 0;
        gCsData_0222 = Core_Routine_035(dz, dx);
    }

    gCsData_0223 = Core_Routine_033(BH_CS_CAM_HEIGHT_OFFSET / gCsFlt_0023);
    if (gCsData_0239 == 0) {
        Cs_Task_129();
    }

    if (((gCsData_0067 == 0) && (gBhState_0387 < 0)) || (gCsData_0239 != 0)) {
        Cs_Task_141();
    }

    target_pos->x = gCsFlt_0016 - BH_CS_CELL_SIZE;
    Cs_Task_120(cam_pos, &gCsFlt_0024, gCsData_0222, (u16)gCsData_0223, gCsFlt_0023);
    if (gCsData_0067 == 0) {
        (void)Cs_Task_130();
    }

    cam_pos->y = target_pos->y + BH_CS_CAM_HEIGHT_OFFSET;
    gCsFlt_0006 = cam_pos->x;
    gCsFlt_0007 = cam_pos->y;
    gCsFlt_0008 = cam_pos->z;
    gCsFlt_0011 = target_pos->x;
    gCsFlt_0012 = target_pos->y;
    gCsFlt_0013 = target_pos->z;
}

s32 Cs_Task_128(s16 from_angle, s16 to_angle) {
    s32 angle_a = from_angle;
    s32 angle_b = to_angle;
    s32 diff;

    if (angle_a < 0) {
        angle_a += BH_CS_CAM_ANGLE_FULL;
    }
    if (angle_b < 0) {
        angle_b += BH_CS_CAM_ANGLE_FULL;
    }
    if (angle_a >= BH_CS_CAM_ANGLE_180) {
        angle_a -= BH_CS_CAM_ANGLE_FULL;
    }
    if (angle_b >= BH_CS_CAM_ANGLE_180) {
        angle_b -= BH_CS_CAM_ANGLE_FULL;
    }

    diff = angle_b - angle_a;
    while (diff < -BH_CS_CAM_ANGLE_180) {
        diff += BH_CS_CAM_ANGLE_FULL;
    }
    while (diff >= BH_CS_CAM_ANGLE_180) {
        diff -= BH_CS_CAM_ANGLE_FULL;
    }

    return diff;
}

void Cs_Task_129(void) {
    void *pad_raw = &gBhState_0025;
    BhCsControllerState *pad = pad_raw;

    gCsData_0241 = BH_CS_TURN_CW;
    if ((gCsData_0067 == 0) && (pad->stick_x == 0) && (pad->stick_y == 0)) {
        s16 target_yaw = (s16)(BH_CS_CAM_ANGLE_90 - gCsData_0194);
        u8 turn_dir = Cs_Task_132(gCsData_0222, target_yaw, gCsFlt_0023);

        gCsData_0241 = turn_dir;
        if (turn_dir != 0) {
            s32 yaw_diff = Cs_Task_128(target_yaw, gCsData_0222);
            s32 abs_diff = (yaw_diff >= 0) ? yaw_diff : -yaw_diff;
            s16 next_yaw = target_yaw;

            if ((f64)abs_diff > BH_CS_HALF_DEGREE_UNITS) {
                if (gCsData_0241 == BH_CS_TURN_CW) {
                    next_yaw = (s16)(s32)(((f64)abs_diff / BH_CS_TURN_RATE_DIV) + (f64)gCsData_0222);
                } else {
                    next_yaw = (s16)(s32)((f64)gCsData_0222 - ((f64)abs_diff / BH_CS_TURN_RATE_DIV));
                }
            }
            gCsData_0222 = next_yaw;
        }
    }
}

s16 Cs_Task_130(void) {
    void *pad_raw = &gBhState_0025;
    void *target_raw = &gCsFlt_0024;
    void *cam_pos_raw = &gCsData_0225;
    void *player_raw = &gCsData_0193;
    BhCsControllerState *pad = pad_raw;
    Vec3f *target_pos = target_raw;
    Vec3f *cam_pos = cam_pos_raw;
    BhCsPlayerInside *player = player_raw;

    if (((pad->stick_x == 0) && (pad->stick_y == 0) && (gCsData_0239 == 0) &&
         (gCsData_0241 != 0) && ((s16)(BH_CS_CAM_ANGLE_90 - gCsData_0194) == gCsData_0222)) ||
        (gCsFlt_0023 < BH_CS_CAM_CLOSE_DIST)) {
        f32 dx = target_pos->x - cam_pos->x;
        f32 dy = target_pos->y - cam_pos->y;
        f32 dz = target_pos->z - cam_pos->z;
        f32 dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        u16 angle = (u16)Core_Routine_035(dz, dx);

        if (dist < BH_CS_CAM_MAX_DIST) {
            f32 new_x = (f32)((f64)cam_pos->x - ((f64)(f32)sins(angle) / BH_CS_TRIG_SCALE));
            f32 new_z = (f32)((f64)cam_pos->z - ((f64)(f32)coss(angle) / BH_CS_TRIG_SCALE));
            Vec3f player_pos;
            Vec3f ray_delta;
            BhCsRayHitResult hit_info;
            void *ray_raw = &ray_delta;
            f32 *ray_ptr = ray_raw;
            void *hit_raw = &hit_info;
            f32 *hit_ptr = hit_raw;

            player_pos.x = player->real_x;
            player_pos.y = 0.0f;
            player_pos.z = player->real_z;
            ray_delta.x = (new_x + BH_CS_CELL_SIZE) - player->real_x;
            ray_delta.y = 0.0f;
            ray_delta.z = (new_z + BH_CS_CELL_SIZE) - player->real_z;

            Cs_Task_086(&player_pos, ray_ptr, BH_CS_CAM_RAY_RADIUS, hit_ptr);
            if (hit_info.hit_wall == 0) {
                cam_pos->x = new_x;
                cam_pos->z = new_z;
            }
        }
    }

    return 0;
}
