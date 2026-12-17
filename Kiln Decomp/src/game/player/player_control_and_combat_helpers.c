/* Terrain crater deformation, visibility frustum culling, and land-ring effect pool helpers for Body Harvest. */
#include "game_api.h"
#include "player/player_control_and_combat_helpers.h"

STATIC_ASSERT(sizeof(BhPlayerCtrlTerrainNoise) == 0x10, "BhPlayerCtrlTerrainNoise must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhPlayerCtrlVehicleSlot) == 0x5C, "BhPlayerCtrlVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhPlayerCtrlLandRing) == 0x12, "BhPlayerCtrlLandRing must be 0x12 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhPlayerCtrl_AddrToPtr(u32 addr) {
    BhPlayerCtrlAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 256x256 tile map buffer backed by gArenaWork_0088. */
static u16 *BhPlayerCtrl_GetTileMapBase(void) {
    void *raw = &gArenaWork_0088;

    return raw;
}

/* Computes jittered terrain height at (pos_x, pos_z) using surface noise parameters. */
s32 PlayerControl_013(s16 pos_x, s16 pos_z) {
    void *noise_table_raw = &gBhConst_0216;
    const BhPlayerCtrlTerrainNoise *noise_table = noise_table_raw;
    u8 surface_type = Render_Routine_032(pos_x, pos_z);
    const BhPlayerCtrlTerrainNoise *noise_entry = &noise_table[surface_type];
    s32 base_height = PlayerControl_012(pos_x, pos_z);
    /* Shift count (((pos_z >> 4) << 16) + 4) in MIPS srav masks to 4 (& 0x1F). */
    s32 seed = (s32)pos_x >> BH_TERRAIN_JITTER_COORD_SHIFT;
    u32 lcg = ((u32)seed * BH_TERRAIN_JITTER_LCG_MUL) + BH_TERRAIN_JITTER_LCG_ADD;
    s32 jitter = ((s32)lcg >> BH_TERRAIN_JITTER_SHIFT_HI) % (s32)noise_entry->mod_range_08;

    return (base_height + jitter) - (s32)noise_entry->bias_0A;
}

/* Returns the minimum masked corner height across the 2x2 tile cell at (tile_x, tile_z). */
s16 PlayerControl_014(s8 tile_x, s8 tile_z) {
    void *grid_raw = BhPlayerCtrl_AddrToPtr(gArenaWork_0322);
    const u16 *tile_grid = grid_raw;
    s16 col = (s16)(tile_x + BH_TILE_GRID_HALF);
    s16 row = (s16)(tile_z + BH_TILE_GRID_HALF);
    s32 base_idx = ((s32)row * BH_TILE_GRID_COLS) + (s32)col;
    s16 top_left = (s16)(tile_grid[base_idx] & BH_TILE_HEIGHT_MASK);
    s16 top_right = (s16)(tile_grid[base_idx + 1] & BH_TILE_HEIGHT_MASK);
    s16 bot_left = (s16)(tile_grid[base_idx + BH_TILE_GRID_COLS] & BH_TILE_HEIGHT_MASK);
    s16 bot_right = (s16)(tile_grid[base_idx + BH_TILE_GRID_COLS + 1] & BH_TILE_HEIGHT_MASK);
    s16 min_top = (top_left < top_right) ? top_left : top_right;
    s16 min_bot = (bot_left < bot_right) ? bot_left : bot_right;

    return (min_top < min_bot) ? min_top : min_bot;
}

/* Advances the active expanding crater deformation wave, wakes nearby vehicles, and restores fog at completion. */
void PlayerControl_015(void) {
    void *vehicles_raw = &gBhState_0011;
    BhPlayerCtrlVehicleSlot *vehicles = vehicles_raw;
    void *active_raw = &gArenaWork_0535;
    const u8 *active_indices = active_raw;
    void *grid_raw = BhPlayerCtrl_AddrToPtr((u32)gBhState_0018);
    u16 *tile_grid = grid_raw;
    void *fog_raw = &gBhConst_0009;
    const BhPlayerCtrlFogRange *fog_table = fog_raw;
    void *sky_raw = &gBhConst_0013;
    const BhPlayerCtrlSkyColor *sky_table = sky_raw;
    f32 cur_radius_sq;
    s16 radius_sq_i;
    u16 *tile_ptr;
    s32 i;
    s32 row_idx;
    s32 col_idx;

    if (gBhState_0068 == BH_CRATER_SUBSTATE_PAUSED) {
        return;
    }

    if (gArenaWork_0307 == BH_CRATER_ACTIVE_WAKE_MODE) {
        gArenaWork_0009 -= gArenaWork_0009 >> 2;
    }

    for (i = (s32)gArenaWork_0543 - 1; i >= 0; i--) {
        BhPlayerCtrlVehicleSlot *veh = &vehicles[active_indices[i]];
        s32 rel_x = ((s32)veh->pos_x >> BH_TILE_COORD_SHIFT) - (s32)gArenaWork_0308;
        s32 rel_z = ((s32)veh->pos_z >> BH_TILE_COORD_SHIFT) - (s32)gArenaWork_0309;

        if ((rel_x < BH_CRATER_VEHICLE_WAKE_RANGE) && (rel_z < BH_CRATER_VEHICLE_WAKE_RANGE)) {
            veh->flags_20 = (u16)(veh->flags_20 | BH_CRATER_VEHICLE_WAKE_FLAG);
        }
    }

    cur_radius_sq = gBhConstFlt_0100;
    radius_sq_i = (s16)(s32)cur_radius_sq;
    tile_ptr = tile_grid + ((s32)gArenaWork_0309 * BH_TILE_GRID_COLS) + (s32)gArenaWork_0308;

    for (row_idx = (s32)gArenaWork_0311 - 1; row_idx >= 0; row_idx--) {
        for (col_idx = (s32)gArenaWork_0310 - 1; col_idx >= 0; col_idx--) {
            s32 local_x = (s32)gArenaWork_0313 + col_idx;
            s32 local_z = row_idx + (s32)gArenaWork_0314;
            s32 dx = local_x - BH_CRATER_PATCH_HALF;
            s32 dz = local_z - BH_CRATER_PATCH_HALF;
            s32 dist_sq = (dx * dx) + (dz * dz);

            if (dist_sq < (s32)radius_sq_i) {
                u32 updated_height;

                if (((f32)radius_sq_i - (gBhConstFlt_0101 * BH_CRATER_RING_SCALE)) < (f32)dist_sq) {
                    f32 progress = (f32)gArenaWork_0304 / (f32)gArenaWork_0305;
                    f32 target_h = (f32)gArenaWork_0306 +
                                   ((f32)(BH_TILE_HEIGHT_MAX - (s32)gArenaWork_0306) * progress);

                    updated_height = (u32)target_h;
                } else {
                    s16 hit_bld = VehiclePhysics_174((s8)local_x, (s8)local_z);
                    s32 cur_height;

                    if (hit_bld != -1) {
                        VehiclePhysics_156((s32)(hit_bld & BH_BYTE_MASK));
                    }

                    cur_height = (s32)(*tile_ptr & BH_TILE_HEIGHT_MASK);
                    updated_height = (u32)(cur_height - (cur_height >> 2));
                }

                *tile_ptr = (u16)((*tile_ptr & BH_TILE_PRESERVE_MASK) | (updated_height & BH_TILE_HEIGHT_MASK));
            }

            tile_ptr++;
        }

        tile_ptr += gArenaWork_0312;
    }

    gBhConstFlt_0100 = cur_radius_sq + gBhConstFlt_0101;
    gBhConstFlt_0101 = (f32)((f64)gBhConstFlt_0101 * BH_CRATER_GROWTH_ACCEL);
    gArenaWork_0304 = (s16)(gArenaWork_0304 + 1);

    PlayerControl_001(gArenaWork_0320, gArenaWork_0321, BhPlayerCtrl_GetTileMapBase(), 0U);
    GameLoop_086(gArenaWork_0159, gArenaWork_0160);

    if (gArenaWork_0304 >= gArenaWork_0305) {
        s32 era_idx = gBhState_0004 - 1;

        TerrainCollision_118(BhPlayerCtrl_GetTileMapBase());
        gBhConst_0007 = fog_table[era_idx].near_dist;
        gBhConst_0010 = (s8)sky_table[era_idx].r;
        gArenaWork_0307 = 0;
    }
}

/* Initializes the clipped 96x96 tile patch and wave parameters for a crater centered at (tile_x, tile_z). */
void PlayerControl_016(s16 tile_x, s16 tile_z, s16 base_height) {
    s16 center_x = (s16)(tile_x + 1);
    s16 center_z = (s16)(tile_z + 1);

    gArenaWork_0304 = 0;
    gArenaWork_0305 = BH_CRATER_DURATION_DEFAULT;
    gBhConstFlt_0100 = 0.0f;
    gBhConstFlt_0101 = BH_CRATER_GROWTH_INIT;
    gArenaWork_0306 = base_height;

    gArenaWork_0308 = (s16)(center_x - BH_CRATER_PATCH_HALF);
    gArenaWork_0309 = (s16)(center_z - BH_CRATER_PATCH_HALF);
    gArenaWork_0310 = BH_CRATER_PATCH_SPAN;
    gArenaWork_0311 = BH_CRATER_PATCH_SPAN;
    gArenaWork_0313 = 0;
    gArenaWork_0314 = 0;

    if (gArenaWork_0308 < BH_TILE_GRID_MIN_COORD) {
        gArenaWork_0308 = BH_TILE_GRID_MIN_COORD;
        gArenaWork_0310 = (s16)(center_x + BH_CRATER_PATCH_LOW_OFFSET);
    }
    if (gArenaWork_0308 >= BH_CRATER_PATCH_CLAMP_LIMIT) {
        gArenaWork_0310 = (s16)(BH_TILE_GRID_MAX_COORD - gArenaWork_0308);
        gArenaWork_0313 = (s16)(BH_CRATER_PATCH_SPAN - gArenaWork_0310);
    }

    if (gArenaWork_0309 < BH_TILE_GRID_MIN_COORD) {
        gArenaWork_0309 = BH_TILE_GRID_MIN_COORD;
        gArenaWork_0311 = (s16)(center_z + BH_CRATER_PATCH_LOW_OFFSET);
    }
    if (gArenaWork_0309 >= BH_CRATER_PATCH_CLAMP_LIMIT) {
        gArenaWork_0311 = (s16)(BH_TILE_GRID_MAX_COORD - gArenaWork_0309);
        gArenaWork_0314 = (s16)(BH_CRATER_PATCH_SPAN - gArenaWork_0311);
    }

    gArenaWork_0312 = (s16)(BH_TILE_GRID_COLS - gArenaWork_0310);
}

/* Rebuilds terrain tiles in a square tile radius around world coordinates (pos_x, pos_z). */
void PlayerControl_017(s16 pos_x, s16 pos_z, s16 radius, s32 unused_param) {
    s16 center_x = (s16)(((s32)pos_x + BH_TILE_GRID_HALF) >> BH_TILE_COORD_SHIFT);
    s16 center_z = (s16)(((s32)pos_z + BH_TILE_GRID_HALF) >> BH_TILE_COORD_SHIFT);
    s16 min_x = (s16)(center_x - radius);
    s16 max_x = (s16)(center_x + radius);
    s16 min_z = (s16)(center_z - radius);
    s16 max_z = (s16)(center_z + radius);
    s16 cur_x;
    s16 cur_z;

    (void)unused_param;

    if (min_x < BH_TILE_CLAMP_MIN) {
        min_x = BH_TILE_CLAMP_MIN;
    }
    if (max_x > BH_TILE_CLAMP_MAX) {
        max_x = BH_TILE_CLAMP_MAX;
    }
    if (min_z < BH_TILE_CLAMP_MIN) {
        min_z = BH_TILE_CLAMP_MIN;
    }
    if (max_z > BH_TILE_CLAMP_MAX) {
        max_z = BH_TILE_CLAMP_MAX;
    }

    for (cur_x = min_x; cur_x <= max_x; cur_x++) {
        for (cur_z = min_z; cur_z <= max_z; cur_z++) {
            PlayerControl_002(cur_x, cur_z);
        }
    }

    PlayerControl_001(gArenaWork_0320, gArenaWork_0321, BhPlayerCtrl_GetTileMapBase(), 0U);
}

/* Triggers a crater effect or stamps a 2x2 crater tile at (tile_x, tile_z) if no wave is active. */
void PlayerControl_018(s16 tile_x, s16 tile_z, s32 mode) {
    s32 crater_mode;

    if (gArenaWork_0307 != 0) {
        return;
    }

    crater_mode = mode & BH_BYTE_MASK;
    /* Retail debug log stub (stripped printf in ROM). */
    osSyncPrintf("Create crater %d\n", crater_mode);

    switch (crater_mode) {
    case BH_CRATER_MODE_SMALL:
        PlayerControl_016(tile_x, tile_z, BH_CRATER_DEFAULT_DEPTH);
        gArenaWork_0305 = BH_CRATER_DURATION_SMALL;
        gBhConstFlt_0101 = BH_CRATER_GROWTH_SMALL;
        gArenaWork_0307 = BH_CRATER_STATE_SMALL;
        break;

    case BH_CRATER_MODE_TILE_STAMP:
        if ((gBhState_0004 == BH_CRATER_STAMP_ERA) &&
            (Render_Routine_032((s16)((u16)(u8)tile_x << BH_TILE_COORD_SHIFT),
                                (s16)((u16)(u8)tile_z << BH_TILE_COORD_SHIFT)) == BH_CRATER_STAMP_SURFACE_TYPE)) {
            void *grid_raw = BhPlayerCtrl_AddrToPtr((u32)gBhState_0018);
            u16 *tile_grid = grid_raw;
            u16 *tile_cell = &tile_grid[((s32)tile_z * BH_TILE_GRID_COLS) + (s32)tile_x];

            tile_cell[0] = (u16)((tile_cell[0] & (u16)~BH_TILE_SHAPE_MASK) | BH_TILE_CRATER_SHAPE);
            tile_cell[0] = (u16)(tile_cell[0] & (u16)~BH_TILE_FLAG_14);
            tile_cell[0] = (u16)(tile_cell[0] & (u16)~BH_TILE_FLAG_13);
            tile_cell[0] = (u16)(tile_cell[0] | BH_TILE_FLAG_15);
            tile_cell[0] = (u16)(tile_cell[0] & (u16)~BH_TILE_FLAG_10);

            tile_cell[0] = (u16)((tile_cell[0] & BH_TILE_PRESERVE_MASK) | BH_CRATER_STAMP_HEIGHT);
            tile_cell[1] = (u16)((tile_cell[1] & BH_TILE_PRESERVE_MASK) | BH_CRATER_STAMP_HEIGHT);
            tile_cell[BH_TILE_GRID_COLS] = (u16)((tile_cell[BH_TILE_GRID_COLS] & BH_TILE_PRESERVE_MASK) | BH_CRATER_STAMP_HEIGHT);
            tile_cell[BH_TILE_GRID_COLS + 1] = (u16)((tile_cell[BH_TILE_GRID_COLS + 1] & BH_TILE_PRESERVE_MASK) | BH_CRATER_STAMP_HEIGHT);

            PlayerControl_001(gArenaWork_0320, gArenaWork_0321, BhPlayerCtrl_GetTileMapBase(), 0U);
        }
        break;

    case BH_CRATER_MODE_PLAYER_SCALE: {
        void *player_raw = BhPlayerCtrl_AddrToPtr(gBhState_0019);
        const BhPlayerCtrlEntityPos *player = player_raw;
        s16 player_height = (s16)(PlayerControl_012(player->pos_x, player->pos_z) >> BH_TILE_COORD_SHIFT);

        PlayerControl_016(tile_x, tile_z, player_height);
        gArenaWork_0305 = BH_CRATER_DURATION_SHORT;
        gBhConstFlt_0101 = BH_CRATER_GROWTH_SHORT;
        gArenaWork_0307 = BH_CRATER_STATE_SHORT;
        break;
    }
    }
}

/* Starts a wide 70-tick crater wave at (tile_x, tile_z). */
void PlayerControl_019(s16 tile_x, s16 tile_z, s32 unused_param) {
    (void)unused_param;

    PlayerControl_016(tile_x, tile_z, BH_CRATER_DEFAULT_DEPTH);
    gBhConstFlt_0101 = BH_CRATER_GROWTH_WIDE;
    gArenaWork_0305 = BH_CRATER_DURATION_WIDE;
    gArenaWork_0307 = BH_CRATER_STATE_WIDE;
}

/* Returns 1 if point (target_x, target_z) lies within the camera view wedge from (cam_x, cam_z) facing cam_yaw. */
s16 PlayerControl_020(s16 target_x, s16 target_z, s16 cam_x, s16 cam_z, s16 cam_yaw) {
    s16 half_fov = (s16)((s32)gArenaWork_0325 >> 1);
    s32 dx;
    s32 dz;
    s16 angle;
    s16 wrapped_yaw;
    s16 wrapped_angle;
    s32 abs_dx;
    s32 abs_dz;
    s32 dist_sq;
    s32 dist;

    /* Binary compares unsigned-loaded gArenaWork_0325 against signed -0x8000. */
    if ((gArenaWork_0444 != 0) || ((s32)gArenaWork_0325 == BH_CULL_FULL_FOV_SENTINEL)) {
        return 1;
    }

    dx = (s32)target_x - (s32)cam_x;
    dz = (s32)target_z - (s32)cam_z;
    angle = Core_Routine_035((f32)dx, (f32)dz);
    wrapped_yaw = cam_yaw;
    wrapped_angle = angle;

    if ((wrapped_yaw < -BH_CULL_YAW_QUADRANT_LIMIT) || (wrapped_yaw > BH_CULL_YAW_QUADRANT_LIMIT)) {
        wrapped_angle = (s16)(angle + BH_CULL_YAW_HALF_TURN);
        wrapped_yaw = (s16)(wrapped_yaw + BH_CULL_YAW_HALF_TURN);
    }

    if (((wrapped_yaw - half_fov) < wrapped_angle) && (wrapped_angle < (wrapped_yaw + half_fov))) {
        abs_dx = ABS(dx);
        abs_dz = ABS(dz);
        dist_sq = (abs_dx * abs_dx) + (abs_dz * abs_dz);
        dist = 0;
        if (dist_sq > 0) {
            dist = (s32)sqrtf((f32)dist_sq);
        }
        if (dist < BH_CULL_POINT_MAX_DIST) {
            return 1;
        }
    }

    return 0;
}

/* Returns 1 if a circle of the given radius at (target_x, target_z) intersects the camera frustum. */
s32 PlayerControl_021(s16 target_x, s16 target_z, u16 radius, s16 cam_x, s16 cam_z, s32 cam_yaw) {
    s16 dx;
    s16 dz;
    s32 dist_to_center;
    s32 rel_angle;
    s16 perp_left;
    s16 perp_right;
    s32 abs_dx;
    s32 abs_dz;
    s32 dist_sq;
    s32 dist;

    /* Binary compares unsigned-loaded gArenaWork_0325 against signed -0x8000. */
    if ((gArenaWork_0444 != 0) || ((s32)gArenaWork_0325 == BH_CULL_FULL_FOV_SENTINEL)) {
        return 1;
    }

    dx = (s16)(target_x - cam_x);
    dz = (s16)(target_z - cam_z);
    dist_to_center = (s32)sqrtf((f32)(((s32)dx * (s32)dx) + ((s32)dz * (s32)dz)));
    rel_angle = ((s32)Core_Routine_035((f32)dx, (f32)dz) - cam_yaw) + ((s32)gArenaWork_0325 / 2);

    perp_left = (s16)(s32)(((f64)(f32)sins((u16)(rel_angle & BH_CULL_HALFWORD_MASK)) / BH_CULL_TRIG_SCALE_D) *
                           (f64)dist_to_center);
    if ((s32)perp_left < -(s32)radius) {
        return 0;
    }

    perp_right = (s16)(s32)(((f64)(f32)sins((u16)((rel_angle - (s32)gArenaWork_0325) & BH_CULL_HALFWORD_MASK)) /
                             BH_CULL_TRIG_SCALE_D) * (f64)dist_to_center);
    if ((s32)radius < (s32)perp_right) {
        return 0;
    }

    abs_dx = ABS((s32)dx);
    abs_dz = ABS((s32)dz);
    dist_sq = (abs_dx * abs_dx) + (abs_dz * abs_dz);
    dist = 0;
    if (dist_sq > 0) {
        dist = (s32)sqrtf((f32)dist_sq);
    }

    return (dist < BH_CULL_SPHERE_MAX_DIST) ? 1 : 0;
}

/* Returns 1 if an axis-aligned 2D box at (box_x, box_z) overlaps the camera view frustum or contains the anchor. */
s32 PlayerControl_022(s16 box_x, s16 box_z, s32 width_raw, s32 height_raw) {
    s32 width = width_raw & BH_CULL_HALFWORD_MASK;
    s32 height = height_raw & BH_CULL_HALFWORD_MASK;
    void *anchor_raw;
    const BhPlayerCtrlCamAnchor *anchor;
    s16 cam_x;
    s16 cam_z;
    s16 cam_yaw;
    s32 probe_idx;

    /* Binary compares unsigned-loaded gArenaWork_0325 against signed -0x8000. */
    if ((gArenaWork_0444 != 0) || ((s32)gArenaWork_0325 == BH_CULL_FULL_FOV_SENTINEL)) {
        return 1;
    }

    gArenaWork_0315 = 1;
    anchor_raw = BhPlayerCtrl_AddrToPtr(gBhState_0214);
    anchor = anchor_raw;
    cam_x = (s16)(s32)anchor->pos_x;
    cam_z = (s16)(s32)anchor->pos_z;
    cam_yaw = (s16)(BH_CULL_YAW_BASE_OFFSET - gBhState_0416);

    if ((ABS(((s32)cam_x - (s32)box_x) - (width / 2)) < width) &&
        (ABS(((s32)cam_z - (s32)box_z) - (height / 2)) < height)) {
        return 1;
    }

    gArenaWork_0315 = 0;
    for (probe_idx = BH_CULL_PROBE_CENTER; probe_idx < BH_CULL_PROBE_COUNT; probe_idx++) {
        s16 visible = 0;

        switch (probe_idx) {
        case BH_CULL_PROBE_CENTER:
            visible = PlayerControl_020((s16)(box_x + (width >> 1)), (s16)(box_z + (height >> 1)),
                                        cam_x, cam_z, cam_yaw);
            break;
        case BH_CULL_PROBE_TOP_LEFT:
            visible = PlayerControl_020(box_x, box_z, cam_x, cam_z, cam_yaw);
            break;
        case BH_CULL_PROBE_TOP_RIGHT:
            visible = PlayerControl_020((s16)(box_x + width), box_z, cam_x, cam_z, cam_yaw);
            break;
        case BH_CULL_PROBE_BOTTOM_LEFT:
            visible = PlayerControl_020(box_x, (s16)(box_z + height), cam_x, cam_z, cam_yaw);
            break;
        case BH_CULL_PROBE_BOTTOM_RIGHT:
            visible = PlayerControl_020((s16)(box_x + width), (s16)(box_z + height),
                                        cam_x, cam_z, cam_yaw);
            break;
        }

        if (visible != 0) {
            gArenaWork_0315 = 1;
            break;
        }
    }

    return gArenaWork_0315;
}

/* Frees a land-ring effect slot by index and updates the next-free cursor and active count. */
void PlayerControl_023(s32 slot) {
    void *rings_raw = &gArenaWork_0335;
    BhPlayerCtrlLandRing *ring_effects = rings_raw;
    void *count_raw = &gGameData_0187;
    u8 *ring_count = count_raw;
    void *next_raw = &gGameData_0188;
    u8 *ring_next = next_raw;
    u8 slot_idx = (u8)(slot & BH_BYTE_MASK);

    ring_effects[slot_idx].state_08 = BH_LAND_RING_SLOT_FREE;
    if (slot_idx < *ring_next) {
        *ring_next = slot_idx;
    }
    *ring_count = (u8)(*ring_count - 1U);
}

/* Allocates and initializes a land-ring effect slot from the 15-entry pool at gArenaWork_0335. */
void PlayerControl_024(s16 *pos_xz, s16 param_04, s16 param_06, u8 state, u8 *color_rgb,
                       s16 param_0c, s16 param_0e, u16 flags) {
    void *rings_raw = &gArenaWork_0335;
    BhPlayerCtrlLandRing *ring_effects = rings_raw;
    void *count_raw = &gGameData_0187;
    u8 *ring_count = count_raw;
    void *next_raw = &gGameData_0188;
    u8 *ring_next = next_raw;
    BhPlayerCtrlLandRing *entry;
    u8 scan_idx;

    if (*ring_count == BH_LAND_RING_MAX_SLOTS) {
        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("WARNING : Cannot create new land ring effect - out of storage space - blame it on Westy.\n");
        return;
    }

    scan_idx = *ring_next;
    entry = &ring_effects[scan_idx];
    entry->coord_00 = pos_xz[0];
    entry->coord_02 = pos_xz[1];
    entry->param_04 = param_04;
    entry->param_06 = param_06;
    entry->state_08 = state;
    entry->color_r = color_rgb[0];
    entry->color_g = color_rgb[1];
    entry->color_b = color_rgb[2];
    entry->param_0C = param_0c;
    entry->param_0E = param_0e;
    entry->flags_10 = flags;

    *ring_count = (u8)(*ring_count + 1U);

    while (scan_idx < BH_LAND_RING_MAX_SLOTS) {
        if (ring_effects[scan_idx].state_08 == BH_LAND_RING_SLOT_FREE) {
            *ring_next = scan_idx;
            return;
        }
        scan_idx = (u8)(scan_idx + 1U);
    }
}
