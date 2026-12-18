/* Cutscene and indoor camera path helpers, keyframe interpolation, debug camera control, and wall collision avoidance. */
#include "game_api.h"
#include "cutscene/camera_paths_helpers.h"

STATIC_ASSERT(sizeof(BhCsGridOffset) == 2, "BhCsGridOffset must be 2 bytes");
STATIC_ASSERT(sizeof(BhCsCameraKeyframe) == 0x14, "BhCsCameraKeyframe must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhCsInsidePlayerState) == 0x58, "BhCsInsidePlayerState must be 0x58 bytes");
STATIC_ASSERT(sizeof(BhCsWallRayHit) == 0x20, "BhCsWallRayHit must be 0x20 bytes");

/* Converts a 32-bit guest address into a generic pointer without pointer casts. */
static void *Cs_GuestAddrToPtr(uintptr_t addr) {
    BhCsPtrConv conv = { 0 };

    conv.addr = addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit guest address without pointer casts. */
static u32 Cs_PtrToGuestAddr(void *ptr) {
    BhCsPtrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Copies a 3D float vector without raw struct-word aliasing. */
static void Cs_CopyVec3f(Vec3f *dst, const Vec3f *src) {
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

/* Updates the active camera eye and look-at globals from the indoor camera rig. */
static void Cs_SyncCameraOutputs(const Vec3f *eye, const Vec3f *look_at, f32 eye_y_scale) {
    gCsFlt_0006 = eye->x;
    gCsFlt_0007 = eye->y * eye_y_scale;
    gCsFlt_0008 = eye->z;
    gCsFlt_0011 = look_at->x;
    gCsFlt_0012 = look_at->y;
    gCsFlt_0013 = look_at->z;
}

/* Returns true if an indoor collision grid cell coordinate is out of bounds or solid. */
static s32 Cs_IsGridCellBlocked(s16 cell_x, s16 cell_z, s32 stride, const u8 *grid) {
    if ((cell_x <= 0) || (gCsData_0110 < cell_x)) {
        return TRUE;
    }
    if ((cell_z <= 0) || (gCsData_0111 < cell_z)) {
        return TRUE;
    }
    return grid[(stride * cell_z) + cell_x] != BH_CS_CELL_OPEN;
}

/* Selects a wall-avoidance yaw for left/right face hits using adjacent cells or Z ordering. */
static s16 Cs_PickAvoidYawLeftRight(s16 check_x, s16 tile_z, s32 stride, const u8 *grid,
                                    f32 eye_z, f32 look_z, s16 yaw_if_eye_gt, s16 yaw_if_eye_le) {
    if (grid[(stride * (s16)(tile_z + 1)) + check_x] != BH_CS_CELL_OPEN) {
        return 0;
    }
    if (grid[(stride * (s16)(tile_z - 1)) + check_x] != BH_CS_CELL_OPEN) {
        return BH_CS_YAW_HALF_TURN;
    }
    return (look_z < eye_z) ? yaw_if_eye_gt : yaw_if_eye_le;
}

/* Selects a wall-avoidance yaw for front/back face hits using adjacent cells or X ordering. */
static s16 Cs_PickAvoidYawFrontBack(s16 tile_x, s16 check_z, s32 stride, const u8 *grid,
                                    f32 eye_x, f32 look_x, s16 yaw_if_eye_gt, s16 yaw_if_eye_le) {
    if (grid[(stride * check_z) + (s16)(tile_x - 1)] != BH_CS_CELL_OPEN) {
        return -BH_CS_YAW_QUARTER_TURN;
    }
    if (grid[(stride * check_z) + (s16)(tile_x + 1)] != BH_CS_CELL_OPEN) {
        return BH_CS_YAW_QUARTER_TURN;
    }
    return (look_x < eye_x) ? yaw_if_eye_gt : yaw_if_eye_le;
}

/* Plots a single marker character into the 200x200 debug minimap if coordinates are valid. */
static void Cs_PlotMinimapCell(u8 (*minimap)[BH_CS_MINIMAP_DIM], s16 cell_x, s16 cell_z, u8 marker) {
    if ((cell_x >= 0) && (cell_z >= 0) && (cell_x < BH_CS_MINIMAP_DIM) && (cell_z < BH_CS_MINIMAP_DIM)) {
        minimap[cell_z][cell_x] = marker;
    }
}

u8 Cs_Task_131(s16 yaw, s32 use_twelve_sectors) {
    f32 deg = (f32)((f64)yaw / BH_CS_DEG_TO_ANGLE16);
    f32 shifted;
    s32 sector;

    if (use_twelve_sectors != 0) {
        shifted = deg + BH_CS_SECTOR12_HALF_DEG;
        if (shifted < 0.0f) {
            shifted += BH_CS_FULL_CIRCLE_DEG;
        }
        sector = (s32)(shifted / BH_CS_SECTOR12_STEP_DEG);
    } else {
        shifted = (f32)((f64)deg + BH_CS_SECTOR8_HALF_DEG);
        if (shifted < 0.0f) {
            shifted += BH_CS_FULL_CIRCLE_DEG;
        }
        sector = (s32)(shifted / BH_CS_SECTOR8_STEP_DEG);
    }

    if (sector < 0) {
        return BH_CS_SECTOR_INVALID;
    }
    return (u8)(sector & 0xFF);
}

u8 Cs_Task_132(s16 cam_yaw, s16 target_yaw, f32 view_dist) {
    void *player_raw = &gCsData_0193;
    const BhCsInsidePlayerState *player = player_raw;
    void *grid_raw = &gCsData_0112;
    const u8 *grid = grid_raw;
    void *offsets_raw;
    const BhCsGridOffset *offsets;
    s32 use_twelve;
    s32 sector_count;
    s32 prefer_cw;
    u8 start_sector;
    u8 end_sector;
    s16 player_cell_x;
    s16 player_cell_z;
    s32 stride;
    s32 cw_clear;
    s32 ccw_clear;
    s8 sector;

    if (view_dist > BH_CS_DIST_HIGH_THRESH) {
        use_twelve = 1;
        sector_count = BH_CS_SECTOR12_COUNT;
        offsets_raw = &gCsData_0072;
    } else {
        use_twelve = 0;
        sector_count = BH_CS_SECTOR8_COUNT;
        offsets_raw = &gCsData_0073;
    }
    offsets = offsets_raw;

    prefer_cw = (Cs_Task_128(target_yaw, cam_yaw) < 0) ? 1 : 0;
    start_sector = Cs_Task_131(cam_yaw, use_twelve);
    end_sector = Cs_Task_131(target_yaw, use_twelve);

    player_cell_x = (s16)(s32)(player->pos_x_4C / BH_CS_TILE_WORLD_SIZE);
    player_cell_z = (s16)(s32)(player->pos_z_54 / BH_CS_TILE_WORLD_SIZE);
    stride = gCsData_0110 + 2;

    cw_clear = 1;
    sector = (s8)start_sector;
    for (;;) {
        s16 cell_x = (s16)(offsets[sector].dx + player_cell_x);
        s16 cell_z = (s16)(offsets[sector].dz + player_cell_z);

        if (Cs_IsGridCellBlocked(cell_x, cell_z, stride, grid)) {
            cw_clear = 0;
            break;
        }
        if ((s32)sector == (s32)end_sector) {
            break;
        }
        sector = (s8)(((s32)sector + 1) % sector_count);
    }

    ccw_clear = 1;
    sector = (s8)start_sector;
    for (;;) {
        s16 cell_x = (s16)(offsets[sector].dx + player_cell_x);
        s16 cell_z = (s16)(offsets[sector].dz + player_cell_z);

        if (Cs_IsGridCellBlocked(cell_x, cell_z, stride, grid)) {
            ccw_clear = 0;
            break;
        }
        if ((s32)sector == (s32)end_sector) {
            break;
        }
        if (sector == 0) {
            sector = (s8)sector_count;
        }
        sector = (s8)(((s32)sector - 1) % sector_count);
    }

    if ((cw_clear != 0) && (ccw_clear != 0)) {
        return (prefer_cw != 0) ? BH_CS_TURN_CW : BH_CS_TURN_CCW;
    }
    if (cw_clear != 0) {
        return BH_CS_TURN_CW;
    }
    if (ccw_clear != 0) {
        return BH_CS_TURN_CCW;
    }
    return BH_CS_TURN_BLOCKED;
}

void Cs_Task_133(void) {
    void *look_raw = &gCsFlt_0024;
    Vec3f *look_at = look_raw;
    void *eye_raw = &gCsData_0225;
    Vec3f *eye = eye_raw;
    u16 buttons = gBhState_0092;

    if ((buttons & BH_CS_DBG_BTN_Z_MOD) != 0U) {
        if ((buttons & BH_CS_DBG_BTN_YZ_POS) != 0U) {
            look_at->z += 1.0f;
        }
        if ((buttons & BH_CS_DBG_BTN_YZ_NEG) != 0U) {
            look_at->z -= 1.0f;
        }
    } else {
        if ((buttons & BH_CS_DBG_BTN_YZ_POS) != 0U) {
            look_at->y += 1.0f;
        }
        if ((buttons & BH_CS_DBG_BTN_YZ_NEG) != 0U) {
            look_at->y -= 1.0f;
        }
    }

    if ((buttons & BH_CS_DBG_BTN_X_POS) != 0U) {
        look_at->x += 1.0f;
    }
    if ((buttons & BH_CS_DBG_BTN_X_NEG) != 0U) {
        look_at->x -= 1.0f;
    }
    if ((buttons & BH_CS_DBG_BTN_YAW_NEG) != 0U) {
        gCsData_0222 = (s16)(gCsData_0222 - BH_CS_YAW_STEP_FINE);
    }
    if ((buttons & BH_CS_DBG_BTN_YAW_POS) != 0U) {
        gCsData_0222 = (s16)(gCsData_0222 + BH_CS_YAW_STEP_FINE);
    }
    if ((buttons & BH_CS_DBG_BTN_PITCH_POS) != 0U) {
        gCsData_0223 = (s16)(gCsData_0223 + BH_CS_YAW_STEP_FINE);
    }
    if ((buttons & BH_CS_DBG_BTN_PITCH_NEG) != 0U) {
        gCsData_0223 = (s16)(gCsData_0223 - BH_CS_YAW_STEP_FINE);
    }
    if ((buttons & BH_CS_DBG_BTN_DIST_POS) != 0U) {
        gCsFlt_0023 += 1.0f;
    }
    if ((buttons & BH_CS_DBG_BTN_DIST_NEG) != 0U) {
        gCsFlt_0023 -= 1.0f;
    }

    Core_Routine_029(0x20, 1);

    if ((gBhState_0092 & BH_CS_DBG_BTN_PRINT) != 0U) {
        osSyncPrintf("\n\n");
        osSyncPrintf("lookAt, cameraYaw, cameraPitch, cameraViewDistance\n");
        osSyncPrintf("%f, %f, %f, %d, %d, %f,\n",
                     (f64)look_at->x, (f64)look_at->y, (f64)look_at->z,
                     (s32)gCsData_0222, (s32)gCsData_0223, (f64)gCsFlt_0023);
        osSyncPrintf("\n\n");
    }

    Cs_Task_120(&gCsData_0225, &gCsFlt_0024, gCsData_0222, (u16)gCsData_0223, gCsFlt_0023);
    Cs_SyncCameraOutputs(eye, look_at, 2.0f);
}

void Cs_Task_134(s32 path_table_ptr) {
    gCsData_0242 = path_table_ptr;
}

void Cs_Task_135(void) {
    void *look_raw = &gCsFlt_0024;
    const Vec3f *look_at = look_raw;
    void *saved_raw = &gCsData_0227;
    Vec3f *saved_look_at = saved_raw;

    gCsData_0221 = BH_CS_CAM_MODE_DEBUG;
    Cs_CopyVec3f(saved_look_at, look_at);
    gCsData_0228 = gCsData_0222;
    gCsData_0229 = gCsData_0223;
    gCsData_0230 = (s16)(s32)gCsFlt_0023;
    gCsFlt_0026 = 1.0f;
}

void Cs_Task_136(void) {
    void *look_raw = &gCsFlt_0024;
    Vec3f *look_at = look_raw;
    void *saved_raw = &gCsData_0227;
    const Vec3f *saved_look_at = saved_raw;

    gCsData_0221 = gBhState_0392;
    Cs_CopyVec3f(look_at, saved_look_at);
    gCsData_0222 = gCsData_0228;
    gCsData_0223 = gCsData_0229;
    gCsFlt_0023 = (f32)gCsData_0230;
    Cs_Task_120(&gCsData_0225, &gCsFlt_0024, gCsData_0222, (u16)gCsData_0223, gCsFlt_0023);
}

void Cs_Task_137(f32 unused_a, f32 unused_b) {
    void *look_raw = &gCsFlt_0024;
    Vec3f *look_at = look_raw;
    void *start_raw = &gCsData_0215;
    const Vec3f *start_look_at = start_raw;
    void *end_raw = &gCsData_0231;
    const Vec3f *end_look_at = end_raw;
    void *eye_raw = &gCsData_0225;
    const Vec3f *eye = eye_raw;
    f32 t = gCsFlt_0026;

    (void)unused_a;
    (void)unused_b;

    if ((f64)t < 1.0) {
        s32 interp_yaw;

        look_at->x = start_look_at->x + ((end_look_at->x - start_look_at->x) * t);
        look_at->y = start_look_at->y + ((end_look_at->y - start_look_at->y) * t);
        look_at->z = start_look_at->z + ((end_look_at->z - start_look_at->z) * t);

        interp_yaw = (s32)((f32)gCsData_0235 + ((f32)(gCsData_0232 - gCsData_0235) * t));
        if (interp_yaw > BH_CS_YAW_SIGNED_MAX) {
            gCsData_0222 = (s16)(interp_yaw - BH_CS_YAW_WRAP_PERIOD);
        } else if (interp_yaw < -BH_CS_YAW_SIGNED_MAX) {
            gCsData_0222 = (s16)(interp_yaw + BH_CS_YAW_WRAP_PERIOD);
        } else {
            gCsData_0222 = (s16)interp_yaw;
        }

        gCsData_0223 = (s16)(s32)((f32)gCsData_0236 + ((f32)(gCsData_0233 - gCsData_0236) * t));
        gCsFlt_0023 = (f32)gCsData_0237 + ((f32)(gCsData_0234 - gCsData_0237) * t);
        gCsFlt_0026 = t + gCsFlt_0027;
    } else if ((f64)gCsFlt_0027 == 1.0) {
        Cs_CopyVec3f(look_at, end_look_at);
        gCsData_0222 = (s16)gCsData_0232;
        gCsData_0223 = gCsData_0233;
        gCsFlt_0023 = (f32)gCsData_0234;
        gCsFlt_0027 = 0.0f;
    }

    Cs_Task_120(&gCsData_0225, &gCsFlt_0024, gCsData_0222, (u16)gCsData_0223, gCsFlt_0023);
    Cs_SyncCameraOutputs(eye, look_at, 1.0f);
}

void Cs_Task_138(s16 keyframe_idx) {
    void *keyframes_raw = Cs_GuestAddrToPtr((uintptr_t)(u32)gCsData_0242);
    const BhCsCameraKeyframe *keyframes = keyframes_raw;
    const BhCsCameraKeyframe *kf = &keyframes[keyframe_idx];
    void *look_raw = &gCsFlt_0024;
    Vec3f *look_at = look_raw;

    Cs_CopyVec3f(look_at, &kf->look_at);
    gCsData_0222 = (s16)kf->yaw;
    gCsData_0223 = kf->pitch;
    gCsFlt_0023 = (f32)kf->dist;
    gCsFlt_0026 = 1.0f;
}

void Cs_Task_139(s16 start_idx, s16 end_idx, s16 duration) {
    void *keyframes_raw = Cs_GuestAddrToPtr((uintptr_t)(u32)gCsData_0242);
    const BhCsCameraKeyframe *keyframes = keyframes_raw;
    const BhCsCameraKeyframe *kf_start = &keyframes[start_idx];
    const BhCsCameraKeyframe *kf_end = &keyframes[end_idx];
    void *start_raw = &gCsData_0215;
    Vec3f *start_look_at = start_raw;
    void *end_raw = &gCsData_0231;
    Vec3f *end_look_at = end_raw;

    gCsFlt_0026 = 0.0f;
    gCsFlt_0027 = (f32)(1.0 / (f64)(f32)duration);

    Cs_CopyVec3f(start_look_at, &kf_start->look_at);
    gCsData_0235 = kf_start->yaw;
    gCsData_0236 = kf_start->pitch;
    gCsData_0237 = kf_start->dist;

    Cs_CopyVec3f(end_look_at, &kf_end->look_at);
    gCsData_0232 = kf_end->yaw;
    gCsData_0233 = kf_end->pitch;
    gCsData_0234 = kf_end->dist;
}

void Cs_Task_140(void) {
    u8 minimap[BH_CS_MINIMAP_DIM][BH_CS_MINIMAP_DIM];
    void *player_raw = &gCsData_0193;
    const BhCsInsidePlayerState *player = player_raw;
    void *grid_raw = &gCsData_0112;
    const u8 *grid = grid_raw;
    s32 height = gCsData_0111 + 2;
    s32 width = gCsData_0110 + 2;
    s16 player_x;
    s16 player_z;
    s16 target_yaw;
    s32 row;
    s32 col;
    s32 i;

    for (row = 0; row < height; row++) {
        for (col = 0; col < width; col++) {
            u8 cell = grid[(width * row) + col];
            u8 glyph;

            if (cell == BH_CS_CELL_OPEN) {
                glyph = '_';
            } else if (cell == BH_CS_CELL_WALL) {
                glyph = '1';
            } else {
                glyph = '.';
            }
            if ((row < BH_CS_MINIMAP_DIM) && (col < BH_CS_MINIMAP_DIM)) {
                minimap[row][col] = glyph;
            }
        }
    }

    player_x = (s16)(s32)(player->pos_x_4C / BH_CS_TILE_WORLD_SIZE);
    player_z = (s16)(s32)(player->pos_z_54 / BH_CS_TILE_WORLD_SIZE);
    Cs_PlotMinimapCell(minimap, player_x, player_z, 'P');

    target_yaw = (s16)(BH_CS_YAW_QUARTER_TURN - player->yaw_0E);
    if (gCsFlt_0023 > BH_CS_DIST_HIGH_THRESH) {
        void *offsets_raw = &gCsData_0072;
        const BhCsGridOffset *offsets = offsets_raw;
        u8 cam_sector = Cs_Task_131(gCsData_0222, 1);
        u8 target_sector = Cs_Task_131(target_yaw, 1);

        for (i = 0; i < BH_CS_SECTOR12_COUNT; i++) {
            Cs_PlotMinimapCell(minimap, (s16)(offsets[i].dx + player_x), (s16)(offsets[i].dz + player_z), 'O');
        }
        Cs_PlotMinimapCell(minimap, (s16)(offsets[cam_sector].dx + player_x),
                           (s16)(offsets[cam_sector].dz + player_z), '^');
        Cs_PlotMinimapCell(minimap, (s16)(offsets[target_sector].dx + player_x),
                           (s16)(offsets[target_sector].dz + player_z), '!');
    } else {
        void *offsets_raw = &gCsData_0073;
        const BhCsGridOffset *offsets = offsets_raw;
        u8 cam_sector = Cs_Task_131(gCsData_0222, 0);
        u8 target_sector = Cs_Task_131(target_yaw, 0);

        for (i = 0; i < BH_CS_SECTOR8_COUNT; i++) {
            Cs_PlotMinimapCell(minimap, (s16)(offsets[i].dx + player_x), (s16)(offsets[i].dz + player_z), '*');
        }
        Cs_PlotMinimapCell(minimap, (s16)(offsets[cam_sector].dx + player_x),
                           (s16)(offsets[cam_sector].dz + player_z), '^');
        Cs_PlotMinimapCell(minimap, (s16)(offsets[target_sector].dx + player_x),
                           (s16)(offsets[target_sector].dz + player_z), '!');
    }

    osSyncPrintf("--MAP\n");
    for (row = 0; row < height; row++) {
        for (col = 0; col < width; col++) {
            osSyncPrintf("%d ", (s32)grid[(row * gCsData_0111) + col]);
        }
        osSyncPrintf("\n");
    }
}

void Cs_Task_141(void) {
    void *player_raw = &gCsData_0193;
    const BhCsInsidePlayerState *player = player_raw;
    void *eye_raw = &gCsData_0225;
    const Vec3f *eye = eye_raw;
    void *look_raw = &gCsFlt_0024;
    const Vec3f *look_at = look_raw;
    void *grid_raw = &gCsData_0112;
    const u8 *grid = grid_raw;
    Vec3f ray_origin = { 0 };
    Vec3f ray_delta = { 0 };
    BhCsWallRayHit hit = { 0 };

    if (gCsData_0239 != 0) {
        s32 yaw_diff = Cs_Task_128(gCsData_0240, gCsData_0222);
        s32 abs_diff = (yaw_diff >= 0) ? yaw_diff : -yaw_diff;

        if (abs_diff < BH_CS_YAW_STEP_FINE) {
            gCsData_0239 = 0;
            gCsData_0222 = (gCsData_0067 == 0U) ? gCsData_0240 : (s16)gCsData_0209;
        } else if (gCsData_0067 == 0U) {
            gCsData_0222 = (s16)(gCsData_0222 - (yaw_diff / 8));
        } else {
            gCsData_0222 = (s16)gCsData_0209;
        }
        return;
    }

    ray_origin.x = player->pos_x_4C;
    ray_origin.z = player->pos_z_54;
    ray_delta.x = (eye->x + BH_CS_TILE_WORLD_SIZE) - player->pos_x_4C;
    ray_delta.z = (eye->z + BH_CS_TILE_WORLD_SIZE) - player->pos_z_54;

    Cs_Task_086(&ray_origin, &ray_delta.x, BH_CS_RAY_STEP_DIST, hit.data_00);

    if (hit.hit_flag != 0) {
        s16 tile_x = (s16)hit.tile_x;
        s16 tile_z = (s16)hit.tile_z;
        s32 stride = gCsData_0110 + 2;

        osSyncPrintf("Camera Collision Occured x: %d z: %d\n", (s32)hit.tile_x, (s32)hit.tile_z);

        switch (hit.hit_face) {
        case BH_CS_WALL_FACE_LEFT:
            gCsData_0239 = 1;
            gCsData_0240 = Cs_PickAvoidYawLeftRight((s16)(tile_x + 1), tile_z, stride, grid,
                                                    eye->z, look_at->z, 0, BH_CS_YAW_HALF_TURN);
            osSyncPrintf("Left Face Hit\n");
            return;

        case BH_CS_WALL_FACE_RIGHT:
            gCsData_0239 = 1;
            gCsData_0240 = Cs_PickAvoidYawLeftRight((s16)(tile_x - 1), tile_z, stride, grid,
                                                    eye->z, look_at->z, BH_CS_YAW_HALF_TURN, 0);
            osSyncPrintf("Right Face Hit\n");
            return;

        case BH_CS_WALL_FACE_FRONT:
            gCsData_0239 = 1;
            gCsData_0240 = Cs_PickAvoidYawFrontBack(tile_x, (s16)(tile_z - 1), stride, grid,
                                                    eye->x, look_at->x, BH_CS_YAW_QUARTER_TURN, -BH_CS_YAW_QUARTER_TURN);
            osSyncPrintf("Front Face Hit\n");
            return;

        case BH_CS_WALL_FACE_BACK:
            gCsData_0239 = 1;
            gCsData_0240 = Cs_PickAvoidYawFrontBack(tile_x, (s16)(tile_z + 1), stride, grid,
                                                    eye->x, look_at->x, -BH_CS_YAW_QUARTER_TURN, BH_CS_YAW_QUARTER_TURN);
            osSyncPrintf("Back Face Hit\n");
            return;

        case BH_CS_WALL_FACE_NONE:
            osSyncPrintf("ERROR: NO FACES HIT\n");
            return;

        default:
            return;
        }
    }

    if ((gCsData_0240 == gCsData_0222) && (Cs_Task_094((s32)eye->x, (s32)eye->z) != 0)) {
        gCsData_0239 = 1;
        gCsData_0240 = (s16)(((s32)gCsData_0222 + BH_CS_YAW_QUARTER_TURN) % BH_CS_YAW_WRAP_PERIOD);
        osSyncPrintf("CAMERA IS OUTSIDE ROOM,  RESETTING YAW inWallYaw=%d, cameraYaw=%d\n",
                     (s32)gCsData_0240, (s32)gCsData_0222);
    }
}

void Cs_Task_142(void) {
    Comms_Routine_015();
    gBhConst_0117 = Cs_PtrToGuestAddr(&gCsData_0243);
    gBhConst_0119 = Cs_PtrToGuestAddr(&gCsData_0245);
    gBhConst_0121 = Cs_PtrToGuestAddr(&gCsData_0247);
    gBhState_0357 = Cs_PtrToGuestAddr(&gCsData_0244);
    gBhState_0212 = 0;
}
