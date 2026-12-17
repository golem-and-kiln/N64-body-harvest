/* Land-ring particles, terrain sector & water/barrier rendering, hazard tile detonations, and aura/portal updates. */
#include "game_api.h"
#include "player/player_control_and_combat_ops.h"

STATIC_ASSERT(sizeof(BhPcOpsGfxCmd) == 8, "BhPcOpsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhPcOpsVtx) == 16, "BhPcOpsVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhPcOpsLandRing) == 0x12, "BhPcOpsLandRing must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhPcOpsTerrainRingView) == 0x968, "BhPcOpsTerrainRingView must be 0x968 bytes");
STATIC_ASSERT(sizeof(BhPcOpsCamTargetSlot) == 0x44, "BhPcOpsCamTargetSlot must be 0x44 bytes");
STATIC_ASSERT(sizeof(BhPcOpsWaterColorEntry) == 6, "BhPcOpsWaterColorEntry must be 6 bytes");
STATIC_ASSERT(sizeof(BhPcOpsPlayerVehicle) == 0x5C, "BhPcOpsPlayerVehicle must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhPcOpsWallPoint) == 4, "BhPcOpsWallPoint must be 4 bytes");
STATIC_ASSERT(sizeof(BhPcOpsWallSegment) == 2, "BhPcOpsWallSegment must be 2 bytes");
STATIC_ASSERT(sizeof(BhPcOpsActor) == 0x50, "BhPcOpsActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhPcOpsActorTypeInfo) == 0x68, "BhPcOpsActorTypeInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhPcOpsPortalEntry) == 0x0A, "BhPcOpsPortalEntry must be 0x0A bytes");

static void *BhPcOps_ResolveGuestAddr(u32 addr) {
    BhPcOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 BhPcOps_GetGuestAddr(const void *ptr) {
    BhPcOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

static u32 BhPcOps_GetPhysAddr(const void *ptr) {
    return BhPcOps_GetGuestAddr(ptr) & BH_PC_OPS_K0_PHYS_MASK;
}

static void BhPcOps_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhPcOps_ResolveGuestAddr(gBhState_0023);
    BhPcOpsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhPcOpsGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

static void BhPcOps_EmitWaterLodAlpha(s32 phase_step) {
    s32 wave_delta = BH_PC_OPS_WATER_LOD_HALF - (phase_step & 0x7F);
    s32 lod = (BH_PC_OPS_WATER_LOD_BASE + ABS(wave_delta)) & 0xFF;

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETPRIMDEPTH, (u32)lod | 0x8000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETBLENDCOLOR,
                       ((u32)lod << 16) | 0x80008000U | (u32)lod);
}

static s8 BhPcOps_CalcWaterAlpha(f32 vx, f32 vz, s32 max_alpha) {
    if ((gBhState_0068 == BH_PC_OPS_WATER_SUBSTATE_CAM_B) ||
        (gBhState_0068 == BH_PC_OPS_WATER_SUBSTATE_CAM_A)) {
        void *rig_raw = &gArenaWork_0485;
        const BhPcOpsCamPos *rig = rig_raw;

        return PlayerControl_029((s16)(s32)(vx - rig->pos_x), (s16)(s32)(vz - rig->pos_z), 0, max_alpha);
    } else {
        void *cam_raw = BhPcOps_ResolveGuestAddr(gBhState_0214);
        const BhPcOpsCamPos *cam = cam_raw;

        return PlayerControl_029((s16)(s32)(vx - cam->pos_x), (s16)(s32)(vz - cam->pos_z), 0, max_alpha);
    }
}

static void BhPcOps_WriteVtx(BhPcOpsVtx *dst, s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
    dst->x = x;
    dst->y = y;
    dst->z = z;
    dst->flag = 0;
    dst->s = s;
    dst->t = t;
    dst->r = r;
    dst->g = g;
    dst->b = b;
    dst->a = a;
}

static void BhPcOps_BuildAuraRingVertices(BhPcOpsVtx *dst, s32 radius, f64 wobble_amp, s16 z_val,
                                         s32 alpha_base, s32 alternate_colors) {
    s32 seg;
    u8 alpha = (u8)((gBhState_0490 < alpha_base) ? (gBhState_0490 & 0xFF) : (alpha_base & 0xFF));

    for (seg = 0; seg < BH_PC_OPS_AURA_RING_SEGMENTS; seg++) {
        s32 seg_angle = (seg << 16) / BH_PC_OPS_AURA_RING_SEGMENTS;
        s32 wob_angle = (seg << 16) / 3;
        u16 base_ang = (u16)(((s32)(gBhState_0017 * 100U) + seg_angle) & 0xFFFF);
        u16 wob_ang = (u16)((wob_angle + (s32)(gBhState_0017 * 1800U)) & 0xFFFF);
        s16 bx = (s16)(s32)(((f64)(f32)coss(base_ang) / BH_PC_OPS_WATER_TRIG_SCALE) * (f64)radius);
        s16 by = (s16)(s32)(((f64)(f32)sins(base_ang) / BH_PC_OPS_WATER_TRIG_SCALE) * (f64)radius);
        s16 vx = (s16)(s32)((((f64)(f32)coss(wob_ang) / BH_PC_OPS_WATER_TRIG_SCALE) * wobble_amp) + (f64)bx);
        s16 vy = (s16)(s32)((((f64)(f32)sins(wob_ang) / BH_PC_OPS_WATER_TRIG_SCALE) * wobble_amp) + (f64)by);

        if (alternate_colors != 0) {
            if ((seg & 1) == 0) {
                BhPcOps_WriteVtx(&dst[seg], vx, vy, z_val, 0, 0, 0x47U, 0x0AU, 0xD4U, alpha);
            } else {
                BhPcOps_WriteVtx(&dst[seg], vx, vy, z_val, 0, 0, 0x62U, 0xEFU, 0xFFU, alpha);
            }
        } else {
            BhPcOps_WriteVtx(&dst[seg], vx, vy, z_val, 0, 0, 0xDCU, 0xE6U, 0xFFU, alpha);
        }
    }
}

static void BhPcOps_EmitAuraPassDisplayList(u32 vtx_dram_addr) {
    s32 seg;

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_VTX_21, vtx_dram_addr);

    for (seg = 1; seg < BH_PC_OPS_AURA_RING_SEGMENTS; seg++) {
        u32 v_cur = (u32)(seg * 2) & 0xFFU;
        u32 v_next = (u32)((seg * 2) + 2) & 0xFFU;

        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, (v_cur << 8) | v_next);
    }
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, 0x1402U);

    for (seg = 1; seg < BH_PC_OPS_AURA_RING_SEGMENTS; seg++) {
        u32 v_base = (u32)(seg * 2);
        u32 v_cur = v_base & 0xFFU;
        u32 v_next = (v_base + 2U) & 0xFFU;
        u32 v_outer_cur = (v_base + 0x14U) & 0xFFU;
        u32 v_outer_next = (v_base + 0x16U) & 0xFFU;

        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_2TRIS | (v_next << 16) | (v_cur << 8) | v_outer_cur,
                           (v_outer_cur << 16) | (v_outer_next << 8) | v_next);
    }
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_2TRIS | 0x00021428U, 0x00281602U);
}

static u16 *BhPcOps_FindHazardTile(s16 world_x, s16 world_z) {
    void *grid_raw = BhPcOps_ResolveGuestAddr(gArenaWork_0322);
    u16 *tile_grid = grid_raw;
    void *sector_raw = &gArenaWork_0089;
    const u8 *sector_map = sector_raw;
    s16 tile_z = (s16)((world_z >> 8) + 0x80);
    s16 tile_x = (s16)((world_x >> 8) + 0x80);
    u16 *tile_ptr = &tile_grid[((s32)tile_z << 8) + (s32)tile_x];
    u16 tile_word = *tile_ptr;
    u32 tile_type = ((u32)tile_word << 22) >> 28;
    u8 sector_val = (u8)(sector_map[(((s32)tile_z / 4) << 6) + ((s32)tile_x / 4)] & 0x0FU);

    if (((s32)tile_type >= BH_PC_OPS_HAZARD_TYPE_MIN) &&
        ((s32)tile_type < BH_PC_OPS_HAZARD_TYPE_MAX) &&
        (sector_val == BH_PC_OPS_HAZARD_SECTOR_ID) &&
        ((tile_word >> 15) != 1U)) {
        return tile_ptr;
    }
    return NULL;
}

/* Advances active land-ring particle effects and retires expired rings. */
void PlayerControl_025(void) {
    void *count_raw = &gGameData_0187;
    const u8 *ring_count = count_raw;
    void *rings_raw = &gArenaWork_0335;
    BhPcOpsLandRing *rings = rings_raw;
    s32 i;

    if (*ring_count == 0U) {
        return;
    }

    for (i = 0; i < BH_PC_OPS_LAND_RING_MAX; i++) {
        BhPcOpsLandRing *ring = &rings[i];

        if (ring->state_08 == 0U) {
            continue;
        }

        if (ring->flags_10 > 0U) {
            ring->flags_10 = (u16)(ring->flags_10 - 1U);
            continue;
        }

        {
            u8 scaled_rgb[3];
            s16 next_state;

            scaled_rgb[0] = (u8)(((s32)ring->state_08 * (s32)ring->color_r) >> 8);
            scaled_rgb[1] = (u8)(((s32)ring->state_08 * (s32)ring->color_g) >> 8);
            scaled_rgb[2] = (u8)(((s32)ring->state_08 * (s32)ring->color_b) >> 8);
            TerrainCollision_113(ring, scaled_rgb, ring->param_04, ring->param_06);

            next_state = (s16)((s32)ring->state_08 - (s32)ring->param_0E);
            if ((next_state <= 0) || (next_state >= 0x100)) {
                PlayerControl_023(i & 0xFF);
            } else {
                ring->state_08 = (u8)next_state;
            }

            ring->param_04 = (s16)(ring->param_04 + ring->param_0C);
            if (ring->param_04 <= 0) {
                ring->param_04 = 1;
            }
        }
    }
}

/* Spawns five staggered land-ring pulse effects centered on the player position. */
void PlayerControl_026(void) {
    const void *color_ptrs[BH_PC_OPS_RING_SPAWN_COUNT] = {
        &gGameData_0189,
        &gGameData_0190,
        &gGameData_0191,
        &gGameData_0192,
        &gGameData_0193,
    };
    void *player_raw = BhPcOps_ResolveGuestAddr(gBhState_0019);
    const BhPcOpsPlayerVehicle *player = player_raw;
    s16 pos_xz[2];
    s32 i;

    pos_xz[0] = player->pos_x;
    pos_xz[1] = player->pos_z;

    for (i = 0; i < BH_PC_OPS_RING_SPAWN_COUNT; i++) {
        const u8 *src_rgb = color_ptrs[i];
        u8 ring_rgb[3];

        ring_rgb[0] = src_rgb[0];
        ring_rgb[1] = src_rgb[1];
        ring_rgb[2] = src_rgb[2];
        PlayerControl_024(pos_xz, BH_PC_OPS_RING_PARAM_A, BH_PC_OPS_RING_PARAM_B, BH_PC_OPS_RING_STATE_INIT,
                          ring_rgb, BH_PC_OPS_RING_STEP_A, BH_PC_OPS_RING_STEP_B,
                          (u16)((u32)i * BH_PC_OPS_RING_DELAY_STEP));
    }
}

/* Builds terrain vertices and emits sector-culled F3DEX display lists for the visible 5x5 terrain sectors. */
void PlayerControl_027(s32 terrain_arg) {
    void *vtx_cursor_raw = &gBhState_0040;
    s16 *vtx_cursor_arg = vtx_cursor_raw;
    void *ring_raw = &gArenaWork_0332;
    const BhPcOpsTerrainRingView *ring = ring_raw;
    void *sector_raw = &gArenaWork_0089;
    u8 *sector_map = sector_raw;
    u32 base_tlut_phys = BhPcOps_GetPhysAddr(&gArenaWork_0099);
    u32 vtx_base_addr;
    u32 row_vtx_addr;
    u32 cell_vtx_addr;
    s16 origin_x;
    s16 origin_z;
    s32 sector_row_base;
    s32 sector_col_base;
    s32 row_idx;

    PlayerControl_025();
    if (gArenaWork_0307 != 0) {
        PlayerControl_015();
    }

    vtx_base_addr = gBhState_0040;
    PlayerControl_008(vtx_cursor_arg, terrain_arg & 0xFF);

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000C02U, 0x00002000U);
    gArenaWork_0319 = 0U;
    gArenaWork_0324 = BH_PC_OPS_ROAD_BACK_CAP;

    origin_x = (s16)ring->origin_x;
    origin_z = (s16)ring->origin_z;
    row_vtx_addr = vtx_base_addr;
    cell_vtx_addr = vtx_base_addr;

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_L, 0xC8112230U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0x00080000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_TEXTURE_ON, 0x80008000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0x00008000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SET_GEOM, 0x00022200U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTIMG_TLUT, base_tlut_phys);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_TILESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILE | 0x00000100U, 0x07000000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADSYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADTLUT, 0x073FC000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADSYNC, 0U);

    {
        u32 diffuse_addr = BhPcOps_GetGuestAddr((gArenaWork_0140 != 0) ? &gGameData_0167 : &gGameData_0166);

        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_NUMLIGHTS_2, BH_PC_OPS_NUMLIGHTS_2_ARG);
        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_MOVEMEM_L1, diffuse_addr);
        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_MOVEMEM_L2, diffuse_addr - BH_PC_OPS_LIGHT_STRUCT_BACK_OFF);
    }

    sector_row_base = (s32)origin_z / BH_PC_OPS_SECTOR_TILE_DIM;
    sector_col_base = (s32)origin_x / BH_PC_OPS_SECTOR_TILE_DIM;

    for (row_idx = 0; row_idx < BH_PC_OPS_SECTOR_DIM; row_idx++) {
        s32 sector_z = (sector_row_base + row_idx) & 0xFF;
        u8 *sector_row_ptr = &sector_map[sector_z << BH_PC_OPS_SECTOR_ROW_STRIDE];
        s16 box_z = (s16)((sector_z << 10) + BH_PC_OPS_SECTOR_BOX_OFFSET);
        s16 z0 = (row_idx == 0) ? (s16)(origin_z % BH_PC_OPS_SECTOR_TILE_DIM) : 0;
        s16 z1 = (row_idx == (BH_PC_OPS_SECTOR_DIM - 1))
                     ? (s16)((origin_z % BH_PC_OPS_SECTOR_TILE_DIM) + 1)
                     : BH_PC_OPS_SECTOR_TILE_DIM;
        s32 col_idx;

        for (col_idx = 0; col_idx < BH_PC_OPS_SECTOR_DIM; col_idx++) {
            s16 x0 = (col_idx == 0) ? (s16)(origin_x % BH_PC_OPS_SECTOR_TILE_DIM) : 0;
            s16 x1 = (col_idx == (BH_PC_OPS_SECTOR_DIM - 1))
                         ? (s16)((origin_x % BH_PC_OPS_SECTOR_TILE_DIM) + 1)
                         : BH_PC_OPS_SECTOR_TILE_DIM;
            s32 sector_x = (sector_col_base + col_idx) & 0xFF;
            u8 *sector_cell = &sector_row_ptr[sector_x];
            s32 pal_idx = (s32)(*sector_cell & 0x0FU);
            u8 cell_val;

            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTIMG_TLUT, base_tlut_phys + ((u32)pal_idx << 9));
            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_TILESYNC, 0U);
            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILE | 0x00000100U, 0x07000000U);
            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADSYNC, 0U);
            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADTLUT, 0x073FC000U);
            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADSYNC, 0U);

            cell_val = *sector_cell;
            if ((cell_val & BH_PC_OPS_SECTOR_NIBBLE_MAX) != BH_PC_OPS_SECTOR_NIBBLE_MAX) {
                *sector_cell = (u8)(cell_val + BH_PC_OPS_SECTOR_NIBBLE_STEP);
            }

            BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_CLEAR_GEOM, 0x00020000U);

            if (PlayerControl_022((s16)((sector_x << 10) + BH_PC_OPS_SECTOR_BOX_OFFSET), box_z,
                                  BH_PC_OPS_SECTOR_CULL_EXTENT, BH_PC_OPS_SECTOR_CULL_EXTENT) != 0) {
                void *vtx_ptr_raw = BhPcOps_ResolveGuestAddr(cell_vtx_addr);
                s16 *vtx_ptr = vtx_ptr_raw;
                u16 tile_base_idx = (u16)((((sector_x * BH_PC_OPS_SECTOR_TILE_DIM) + (sector_z << 10) +
                                            ((s32)z0 << 8)) & 0xFFFF) + (s32)x0);

                PlayerControl_010(vtx_ptr, x0, z0, x1, z1, tile_base_idx, (u8)pal_idx);
            }

            cell_vtx_addr += (u32)((BH_PC_OPS_SECTOR_TILE_DIM - (s32)x0) * BH_PC_OPS_SECTOR_VTX_BYTES);
        }

        row_vtx_addr += (u32)((BH_PC_OPS_SECTOR_TILE_DIM - (s32)z0) * BH_PC_OPS_SECTOR_ROW_BYTES);
        cell_vtx_addr = row_vtx_addr;
    }

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETCOMBINE | 0x00127FFFU, (u32)(-0x7C8));
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0x00008000U);
    PlayerControl_011();
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0U);
}

/* Clamps a signed 16-bit value to the inclusive range [min_val, max_val]. */
s16 PlayerControl_028(s16 val, s16 min_val, s16 max_val) {
    if (val < min_val) {
        return min_val;
    }
    if (max_val < val) {
        return max_val;
    }
    return val;
}

/* Computes radial distance-attenuated alpha clamped to [min_alpha, max_alpha]. */
s8 PlayerControl_029(s16 dx, s16 dz, s32 min_alpha, s32 max_alpha) {
    s32 lo = min_alpha & 0xFF;
    s32 hi = max_alpha & 0xFF;
    s32 alpha = BH_PC_OPS_ALPHA_BASE -
                (((s32)dx * (s32)dx) + ((s32)dz * (s32)dz)) / BH_PC_OPS_ALPHA_DIST_DIV;

    if (hi < alpha) {
        alpha = hi;
    }
    if (alpha < lo) {
        alpha = lo;
    }
    return (s8)alpha;
}

/* Builds the 9x9 animated water mesh around the active camera target and emits culled triangle strips. */
void PlayerControl_030(s32 cam_slot_idx, s32 unused_param) {
    void *cam_slots_raw = &gBhState_0213;
    const BhPcOpsCamTargetSlot *cam_slots = cam_slots_raw;
    const BhPcOpsCamTargetSlot *slot = &cam_slots[cam_slot_idx & 0xFF];
    void *water_colors_raw = BhPcOps_ResolveGuestAddr(
        BhPcOps_GetGuestAddr(&gGameData_0168) - BH_PC_OPS_WATER_ERA_STRIDE);
    const BhPcOpsWaterColorEntry *water_colors = water_colors_raw;
    const BhPcOpsWaterColorEntry *era_color = &water_colors[gBhState_0004];
    void *cam_raw = BhPcOps_ResolveGuestAddr(gBhState_0214);
    const BhPcOpsCamPos *cam = cam_raw;
    void *player_raw = BhPcOps_ResolveGuestAddr(gBhState_0019);
    const BhPcOpsPlayerVehicle *player = player_raw;
    void *prim_r_raw = &gGameData_0160;
    void *prim_g_raw = &gGameData_0161;
    void *prim_b_raw = &gGameData_0162;
    void *env_r_raw = &gGameData_0163;
    void *env_g_raw = &gGameData_0164;
    void *env_b_raw = &gGameData_0165;
    u8 *prim_r_ptr = prim_r_raw;
    u8 *prim_g_ptr = prim_g_raw;
    u8 *prim_b_ptr = prim_b_raw;
    u8 *env_r_ptr = env_r_raw;
    u8 *env_g_ptr = env_g_raw;
    u8 *env_b_ptr = env_b_raw;
    u8 cell_flags[BH_PC_OPS_WATER_GRID_DIM][BH_PC_OPS_WATER_GRID_DIM];
    s16 center_x = slot->target_x;
    s16 center_z = slot->target_z;
    s16 grid_x0;
    s16 grid_z0;
    u16 wave_phase;
    s32 tex_s_base;
    s32 tex_t_base;
    s32 visible_count = 0;
    s32 row;
    s32 col;
    s32 strip;

    (void)unused_param;

    if ((gBhState_0068 == BH_PC_OPS_WATER_SUBSTATE_CAM_B) ||
        (gBhState_0068 == BH_PC_OPS_WATER_SUBSTATE_CAM_A)) {
        center_x = gArenaWork_0486;
        center_z = gArenaWork_0487;
    }
    if (center_x < 0) {
        center_x = (s16)(center_x - BH_PC_OPS_WATER_OFFSET_STEP);
    } else if (center_x > 0) {
        center_x = (s16)(center_x + BH_PC_OPS_WATER_OFFSET_STEP);
    }
    if (center_z < 0) {
        center_z = (s16)(center_z - BH_PC_OPS_WATER_OFFSET_STEP);
    } else if (center_z > 0) {
        center_z = (s16)(center_z + BH_PC_OPS_WATER_OFFSET_STEP);
    }

    *prim_r_ptr = era_color->env_r;
    *prim_g_ptr = era_color->env_g;
    *prim_b_ptr = era_color->env_b;
    *env_r_ptr = era_color->prim_r;
    *env_g_ptr = era_color->prim_g;
    *env_b_ptr = era_color->prim_b;

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00001001U, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETENVCOLOR,
                       ((u32)*prim_r_ptr << 24) | ((u32)*prim_g_ptr << 16) | ((u32)*prim_b_ptr << 8) | 0xFFU);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETPRIMCOLOR,
                       ((u32)*env_r_ptr << 24) | ((u32)*env_g_ptr << 16) | ((u32)*env_b_ptr << 8) | 0xFFU);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0x00080000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_CLEAR_GEOM, 0x00013000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_TEXTURE_MIP, 0x80008000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00001402U, 0x00100000U);

    BhPcOps_EmitWaterLodAlpha((s32)(gBhState_0017 * 2U));

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETCOMBINE | 0x001314A0U, 0x23FD7EFCU);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_L, 0x0C1845D8U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000C02U, 0x00002000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTIMG_RGBA16, BhPcOps_GetPhysAddr(&gRspSegment_0117));
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILE | 0x00900000U, 0x07000000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADSYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADBLOCK, 0x077FF100U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILE | 0x00881000U, 0x01018060U);

    {
        u32 half_t = gBhState_0017 >> 1;
        u32 u_start = (u32)(-(s32)half_t) & 0xFFFU;
        u32 u_end = (0xFCU - half_t) & 0xFFFU;
        u32 t_start = gBhState_0017 & 0xFFFU;
        u32 t_end = (gBhState_0017 + 0xFCU) & 0xFFFU;

        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILESIZE | (u_start << 12) | 0x3CU,
                           0x01000138U | (u_end << 12));
        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILE | 0x00881000U, 0x02018060U);
        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILESIZE | (t_start << 12) | t_start,
                           0x02000000U | (t_end << 12) | t_end);
    }

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_TEXTURE_TILE1, 0x80008000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_CLEAR_GEOM, 0x00003000U);

    grid_x0 = (s16)(center_x - (center_x % BH_PC_OPS_WATER_TILE_SIZE));
    grid_z0 = (s16)(center_z - (center_z % BH_PC_OPS_WATER_TILE_SIZE));
    wave_phase = (u16)(gBhState_0017 * BH_PC_OPS_WATER_WAVE_TIME_SCALE);
    tex_s_base = (s32)(s16)((grid_x0 % BH_PC_OPS_WATER_UV_WRAP) * 4);
    tex_t_base = (s32)(s16)((grid_z0 % BH_PC_OPS_WATER_UV_WRAP) * 4);

    for (row = 0; row < BH_PC_OPS_WATER_GRID_DIM; row++) {
        s16 vz = (s16)((grid_z0 - (s16)(row << 9)) + 0x700);
        s32 vt = tex_t_base - (row << 11);

        for (col = 0; col < BH_PC_OPS_WATER_GRID_DIM; col++) {
            s16 vx = (s16)((grid_x0 + (s16)(col << 9)) - 0x900);
            s16 depth = (s16)(gArenaWork_0009 - (PlayerControl_012(vx, vz) >> 8));
            s16 wave_y = 0;
            s32 max_alpha = (gBhState_0004 == BH_PC_OPS_WATER_ERA_GREECE)
                                ? BH_PC_OPS_WATER_ALPHA_ERA1
                                : BH_PC_OPS_WATER_ALPHA_DEFAULT;
            s8 alpha;
            void *vtx_raw = BhPcOps_ResolveGuestAddr(gBhState_0040);
            BhPcOpsVtx *vtx = vtx_raw;

            cell_flags[row][col] = BH_PC_OPS_WATER_FLAG_INIT;

            if (depth > 0) {
                u16 angle = (u16)((wave_phase +
                                   (((s32)((grid_x0 / BH_PC_OPS_WATER_TILE_SIZE) + col) % 2) *
                                    BH_PC_OPS_WATER_PHASE_X) +
                                   (((s32)((grid_z0 / BH_PC_OPS_WATER_TILE_SIZE) + row + 1) % 2) *
                                    BH_PC_OPS_WATER_PHASE_Z)) &
                                  0xFFFFU);

                wave_y = (s16)(s32)(((f64)(f32)coss(angle) / BH_PC_OPS_WATER_TRIG_SCALE) *
                                    (f64)(depth / 10));
            }

            alpha = BhPcOps_CalcWaterAlpha((f32)vx, (f32)vz, max_alpha);
            BhPcOps_WriteVtx(vtx, vx, (s16)(wave_y + gArenaWork_0009), vz,
                             (s16)(tex_s_base - (col << 11)), (s16)vt, 0U, 0U, 0U, (u8)alpha);
            gBhState_0040 += (u32)sizeof(BhPcOpsVtx);

            if ((ABS(cam->pos_x - (f32)vx) < BH_PC_OPS_WATER_PROXIMITY_F) &&
                (ABS(cam->pos_z - (f32)vz) < BH_PC_OPS_WATER_PROXIMITY_F)) {
                cell_flags[row][col] = BH_PC_OPS_WATER_FLAG_VISIBLE;
            } else if ((ABS((s32)player->pos_x - (s32)vx) < BH_PC_OPS_WATER_PLAYER_RANGE) &&
                       (ABS((s32)player->pos_z - (s32)vz) < BH_PC_OPS_WATER_PLAYER_RANGE) &&
                       ((s32)player->pos_y < (gArenaWork_0009 + BH_PC_OPS_WATER_PLAYER_Y_PAD))) {
                cell_flags[row][col] = BH_PC_OPS_WATER_FLAG_VISIBLE;
            } else {
                if ((gArenaWork_0009 + BH_PC_OPS_WATER_SHALLOW_PAD) < (PlayerControl_012(vx, vz) >> 8)) {
                    cell_flags[row][col] = (u8)(cell_flags[row][col] | BH_PC_OPS_WATER_FLAG_SHALLOW);
                }
                if (PlayerControl_020(vx, vz, (s16)(s32)cam->pos_x, (s16)(s32)cam->pos_z,
                                      (s16)(0x4000 - gBhState_0416)) != 0) {
                    visible_count++;
                    cell_flags[row][col] = (u8)((cell_flags[row][col] & BH_PC_OPS_WATER_FLAG_CLR_INIT) |
                                                BH_PC_OPS_WATER_FLAG_VISIBLE);
                }
            }
        }
    }

    Audio_Routine_040(visible_count);

    for (strip = BH_PC_OPS_WATER_STRIP_COUNT - 1; strip >= 0; strip--) {
        u32 strip_vtx_phys = (gBhState_0040 - ((u32)strip * BH_PC_OPS_WATER_STRIP_BYTES)) +
                             BhPcOps_GetGuestAddr(&gRspSegment_0165);
        s32 sub_row;

        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_VTX_27, strip_vtx_phys);

        for (sub_row = 0; sub_row < 2; sub_row++) {
            s32 grid_row = (6 - (strip * 2)) + sub_row;

            for (col = 0; col < BH_PC_OPS_WATER_QUAD_DIM; col++) {
                u8 f_tl = cell_flags[grid_row][col];
                u8 f_tr = cell_flags[grid_row][col + 1];
                u8 f_bl = cell_flags[grid_row + 1][col];
                u8 f_br = cell_flags[grid_row + 1][col + 1];
                s32 all_shallow = (f_tl & BH_PC_OPS_WATER_FLAG_SHALLOW) &&
                                  (f_tr & BH_PC_OPS_WATER_FLAG_SHALLOW) &&
                                  (f_bl & BH_PC_OPS_WATER_FLAG_SHALLOW) &&
                                  (f_br & BH_PC_OPS_WATER_FLAG_SHALLOW);
                s32 all_init = (f_tl & BH_PC_OPS_WATER_FLAG_INIT) &&
                               (f_tr & BH_PC_OPS_WATER_FLAG_INIT) &&
                               (f_bl & BH_PC_OPS_WATER_FLAG_INIT) &&
                               (f_br & BH_PC_OPS_WATER_FLAG_INIT);

                if (!all_shallow && !all_init) {
                    u32 v_tl = (u32)((col + (sub_row * BH_PC_OPS_WATER_GRID_DIM)) * 2);
                    u32 v_tr = (v_tl + 2U) & 0xFFU;
                    u32 v_bl = (v_tl + 0x12U) & 0xFFU;
                    u32 v_br = (v_tl + 0x14U) & 0xFFU;
                    u32 v_tl_b = v_tl & 0xFFU;

                    if ((((col % 2) + ((s32)(grid_x0 / BH_PC_OPS_WATER_TILE_SIZE) % 2)) % 2) != 0) {
                        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, (v_tl_b << 16) | (v_tr << 8) | v_bl);
                        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, (v_tr << 16) | (v_br << 8) | v_bl);
                    } else {
                        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, (v_tl_b << 16) | (v_tr << 8) | v_br);
                        BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, (v_tl_b << 16) | (v_br << 8) | v_bl);
                    }
                }
            }

            BhPcOps_EmitWaterLodAlpha(((strip * 2) + sub_row + (s32)gBhState_0017) * 3);
        }
    }
}

/* Clips an axis-aligned 2D line segment against [box_x0..box_x1, box_z0..box_z1]; returns 1 if visible. */
s32 PlayerControl_031(s16 box_x0, s16 box_z0, s16 box_x1, s16 box_z1,
                      s16 *seg_x0, s16 *seg_z0, s16 *seg_x1, s16 *seg_z1) {
    s16 min_x = box_x0;
    s16 min_z = box_z0;
    s16 max_x = box_x1;
    s16 max_z = box_z1;
    s16 cur_x0;
    s16 cur_x1;
    s16 cur_z0;

    if (max_x < min_x) {
        s16 tmp = min_x;
        min_x = max_x;
        max_x = tmp;
    }
    if (max_z < min_z) {
        s16 tmp = min_z;
        min_z = max_z;
        max_z = tmp;
    }
    if (*seg_x1 < *seg_x0) {
        s16 tmp = *seg_x0;
        *seg_x0 = *seg_x1;
        *seg_x1 = tmp;
    }
    if (*seg_z1 < *seg_z0) {
        s16 tmp = *seg_z0;
        *seg_z0 = *seg_z1;
        *seg_z1 = tmp;
    }

    cur_x0 = *seg_x0;
    cur_x1 = *seg_x1;
    if (cur_x0 == cur_x1) {
        if ((min_x < cur_x0) && (cur_x0 < max_x)) {
            if ((max_z < *seg_z0) || (*seg_z1 < min_z)) {
                return 0;
            }
            *seg_z0 = PlayerControl_028(*seg_z0, min_z, max_z);
            *seg_z1 = PlayerControl_028(*seg_z1, min_z, max_z);
            return 1;
        }
        return 0;
    }

    cur_z0 = *seg_z0;
    if ((min_z < cur_z0) && (cur_z0 < max_z)) {
        if ((max_x < cur_x0) || (cur_x1 < min_x)) {
            return 0;
        }
        *seg_x0 = PlayerControl_028(cur_x0, min_x, max_x);
        *seg_x1 = PlayerControl_028(cur_x1, min_x, max_x);
        return 1;
    }
    return 0;
}

/* Renders translucent glowing era boundary forcefield walls clipped to the local camera window. */
void PlayerControl_032(void) {
    void *counts_raw = &gBhConst_0195;
    const s16 *era_wall_counts = counts_raw;
    s32 wall_count;
    s32 era_idx;
    s32 wall_idx;

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_DL, BhPcOps_GetGuestAddr(&gBhConst_0183));
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0x00080000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_TEXTURE_ON, 0x80008000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000C02U, 0x00002000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_L, 0x004049D8U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SET_GEOM, 0x00020200U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETENVCOLOR, 0x470AD464U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETPRIMCOLOR, 0x62EFFFC8U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SETOTHERMODE_H | 0x00000C02U, 0x00002000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_TEXTURE_ON, 0x80008000U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTIMG_CI8, BhPcOps_GetPhysAddr(&gRspSegment_0014));
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILE | 0x00700000U, 0x07010040U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADSYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_LOADBLOCK, 0x0707F400U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILE | 0x00680400U, 0x00010040U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETTILESIZE, 0x0003C03CU);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_SETCOMBINE | 0x00309861U, 0x5532FF7FU);

    era_idx = gBhState_0004;
    wall_count = (s32)era_wall_counts[era_idx] * BH_PC_OPS_WALL_COUNT_PER_ENTRY;

    for (wall_idx = 0; wall_idx < wall_count; wall_idx++) {
        void *seg_raw = BhPcOps_ResolveGuestAddr(
            BhPcOps_GetGuestAddr(&gGameData_0369) + ((u32)(era_idx - 1) * BH_PC_OPS_WALL_ERA_TABLE_BYTES));
        const BhPcOpsWallSegment *segments = seg_raw;
        const BhPcOpsWallSegment *seg = &segments[wall_idx];
        void *pts_raw = BhPcOps_ResolveGuestAddr(
            BhPcOps_GetGuestAddr(&gGameData_0368) + ((u32)(era_idx - 1) * BH_PC_OPS_WALL_PTS_ERA_BYTES));
        const BhPcOpsWallPoint *pts = pts_raw;
        s16 orig_x0;
        s16 orig_z0;
        s16 clip_x0;
        s16 clip_z0;
        s16 clip_x1;
        s16 clip_z1;

        if (seg->start_idx == -1) {
            continue;
        }

        orig_x0 = (s16)(pts[seg->start_idx].tile_x << 8);
        orig_z0 = (s16)(pts[seg->start_idx].tile_z << 8);
        clip_x0 = orig_x0;
        clip_z0 = orig_z0;
        clip_x1 = (s16)(pts[seg->end_idx].tile_x << 8);
        clip_z1 = (s16)(pts[seg->end_idx].tile_z << 8);

        if (PlayerControl_031((s16)(gArenaWork_0159 - 0x800), (s16)(gArenaWork_0160 - 0x900),
                              (s16)(gArenaWork_0159 + 0x700), (s16)(gArenaWork_0160 + 0x700),
                              &clip_x0, &clip_z0, &clip_x1, &clip_z1) != 0) {
            s16 min_floor_y = BH_PC_OPS_WALL_MIN_Y_INIT;
            f32 step_x = (f32)((s32)(clip_x1 - clip_x0) / BH_PC_OPS_WALL_SUBDIVS);
            f32 step_z = (f32)((s32)(clip_z1 - clip_z0) / BH_PC_OPS_WALL_SUBDIVS);
            s32 sub;

            for (sub = 0; sub < BH_PC_OPS_WALL_SUBDIVS; sub++) {
                s16 sub_x0 = (s16)(s32)((f32)clip_x0 + (step_x * (f32)sub));
                s16 sub_z0 = (s16)(s32)((f32)clip_z0 + (step_z * (f32)sub));
                s16 sub_x1;
                s16 sub_z1;
                s16 seg_a[2];
                s16 seg_b[2];
                u8 pulse_rgb[3];
                u32 uv_scroll_s;
                u32 uv_scroll_t;
                s16 tex_s0;
                s16 tex_t0;
                s16 tex_s1;
                s16 tex_t1;
                s8 alpha0;
                s8 alpha1;
                void *vtx_raw;
                BhPcOpsVtx *vtx;
                s32 probe;

                for (probe = 0; probe < BH_PC_OPS_WALL_SUBDIV_PROBES; probe++) {
                    s16 probe_x = (s16)(s32)((f32)sub_x0 + ((step_x / 8.0f) * (f32)probe));
                    s16 probe_z = (s16)(s32)((f32)sub_z0 + ((step_z / 8.0f) * (f32)probe));
                    s16 probe_y = (s16)(PlayerControl_012(probe_x, probe_z) >> 8);

                    if (probe_y < min_floor_y) {
                        min_floor_y = probe_y;
                    }
                }

                if (sub != (BH_PC_OPS_WALL_SUBDIVS - 1)) {
                    sub_x1 = (s16)(s32)((f32)clip_x0 + (step_x * (f32)(sub + 1)));
                    sub_z1 = (s16)(s32)((f32)clip_z0 + (step_z * (f32)(sub + 1)));
                } else {
                    sub_x1 = clip_x1;
                    sub_z1 = clip_z1;
                }

                seg_a[0] = sub_x0;
                seg_a[1] = sub_z0;
                seg_b[0] = sub_x1;
                seg_b[1] = sub_z1;

                {
                    s16 pulse_a = (s16)(0x20 - (s16)(gBhState_0017 & 0x3FU));
                    s16 pulse_b = (s16)(0x80 - (s16)((gBhState_0017 * 8U) & 0xFFU));

                    pulse_rgb[0] = (u8)(0x62 - ABS(pulse_a));
                    pulse_rgb[1] = (u8)(0xEF - ABS(pulse_b));
                    pulse_rgb[2] = (u8)(0xFF - ABS(pulse_b));
                }
                TerrainCollision_111(seg_a, seg_b, pulse_rgb);

                if (sub_x0 == sub_x1) {
                    uv_scroll_t = 0U;
                    uv_scroll_s = (gBhState_0017 * 10U) % BH_PC_OPS_WALL_UV_MOD;
                } else {
                    uv_scroll_s = 0U;
                    uv_scroll_t = (gBhState_0017 * 10U) % BH_PC_OPS_WALL_UV_MOD;
                }

                alpha0 = BhPcOps_CalcWaterAlpha((f32)sub_x0, (f32)sub_z0, BH_PC_OPS_WATER_ALPHA_DEFAULT);
                alpha1 = BhPcOps_CalcWaterAlpha((f32)sub_x1, (f32)sub_z1, BH_PC_OPS_WATER_ALPHA_DEFAULT);

                tex_s0 = (s16)(((f64)(orig_x0 - sub_x0) * 0.4) + (f64)uv_scroll_s);
                tex_t0 = (s16)(((f64)(orig_z0 - sub_z0) * 0.4) + (f64)uv_scroll_t);
                tex_s1 = (s16)(((f64)(orig_x0 - sub_x1) * 0.4) + (f64)uv_scroll_s);
                tex_t1 = (s16)(((f64)(orig_z0 - sub_z1) * 0.4) + (f64)uv_scroll_t);

                vtx_raw = BhPcOps_ResolveGuestAddr(gBhState_0040);
                vtx = vtx_raw;

                BhPcOps_WriteVtx(&vtx[0], sub_x0, min_floor_y, sub_z0, tex_s0, tex_t0,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, (u8)alpha0);
                BhPcOps_WriteVtx(&vtx[1], sub_x0, BH_PC_OPS_WALL_MID_Y, sub_z0, tex_s0, tex_t0,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, (u8)alpha0);
                BhPcOps_WriteVtx(&vtx[2], sub_x1, min_floor_y, sub_z1, tex_s1, tex_t1,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, (u8)alpha1);
                BhPcOps_WriteVtx(&vtx[3], sub_x1, BH_PC_OPS_WALL_MID_Y, sub_z1, tex_s1, tex_t1,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, (u8)alpha1);
                BhPcOps_WriteVtx(&vtx[4], sub_x0, BH_PC_OPS_WALL_MID_Y, sub_z0, tex_s0, tex_t0,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, (u8)alpha0);
                BhPcOps_WriteVtx(&vtx[5], sub_x0, BH_PC_OPS_WALL_TOP_Y, sub_z0, tex_s0, tex_t0,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, 0U);
                BhPcOps_WriteVtx(&vtx[6], sub_x1, BH_PC_OPS_WALL_MID_Y, sub_z1, tex_s1, tex_t1,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, (u8)alpha1);
                BhPcOps_WriteVtx(&vtx[7], sub_x1, BH_PC_OPS_WALL_TOP_Y, sub_z1, tex_s1, tex_t1,
                                 BH_PC_OPS_WALL_RGB_R, BH_PC_OPS_WALL_RGB_G, BH_PC_OPS_WALL_RGB_B, 0U);

                BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_VTX_8, BhPcOps_GetPhysAddr(vtx));
                gBhState_0040 += BH_PC_OPS_WALL_VTX_BATCH_BYTES;
                BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, 0x00000204U);
                BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, 0x00020406U);
                BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, 0x00080A0CU);
                BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_1TRI, 0x000A0C0EU);
            }

            era_idx = gBhState_0004;
            wall_count = (s32)era_wall_counts[era_idx] * BH_PC_OPS_WALL_COUNT_PER_ENTRY;
        }
    }

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_DL, BhPcOps_GetGuestAddr(&gBhConst_0182));
}

/* Triggers Java-era mine/hazard tile detonation beneath the player or ground vehicle when moving. */
void PlayerControl_033(s16 pos_x, s16 pos_z) {
    u16 *tile_ptr = BhPcOps_FindHazardTile(pos_x, pos_z);
    void *stick_raw = &gBhState_0025;
    const BhPcOpsInputStick *stick = stick_raw;
    void *player_raw = BhPcOps_ResolveGuestAddr(gBhState_0019);
    BhPcOpsPlayerVehicle *player = player_raw;
    s32 stick_mag;

    if (tile_ptr == NULL) {
        return;
    }

    stick_mag = (s32)ABS(stick->stick_x) + (s32)ABS(stick->stick_y);
    if ((stick_mag < BH_PC_OPS_HAZARD_STICK_MIN) ||
        ((player->flags_20 & 2U) != 0U) ||
        (gBhState_0004 != BH_PC_OPS_HAZARD_ERA_JAVA)) {
        return;
    }

    *tile_ptr = (u16)((*tile_ptr & BH_PC_OPS_HAZARD_TILE_CLEAR) | BH_PC_OPS_HAZARD_TILE_MARK);
    DestructiblesAnd_036(pos_x, (s16)((PlayerControl_012(pos_x, pos_z) >> 8) + 0x0A), pos_z, 0x78, 0U, NULL);

    if ((player->kind_1A != BH_PC_OPS_HAZARD_VEH_KIND_AIR) || !(player->vel_y_58 < 0.0f)) {
        void *player_s16_raw = player;
        s16 *player_s16 = player_s16_raw;
        s16 rnd_x = (s16)Core_Routine_037();
        s16 rnd_z = (s16)Core_Routine_037();
        f32 impulse_x = (f32)(0x10 - ((s32)((u16)rnd_x & 0xFFU) / 8));
        f32 impulse_z = (f32)(0x10 - ((s32)((u16)rnd_z & 0xFFU) / 8));

        VehiclePhysics_034(player_s16, impulse_x, 40.0f, impulse_z);
    }

    gArenaWork_0031 |= 0x800;
    player->rot_26 = (s16)(0x7FF - (Core_Routine_037() & 0xFFF));
    player->rot_22 = (s16)(0x7FF - (Core_Routine_037() & 0xFFF));
    player->rot_24 = (s16)(0x7FF - (Core_Routine_037() & 0xFFF));

    if (player->kind_1A == BH_PC_OPS_HAZARD_VEH_KIND_FOOT) {
        void *player_s16_raw = player;
        s16 *player_s16 = player_s16_raw;

        WeaponsAnd_054(pos_x, (s16)((PlayerControl_012(pos_x, pos_z) >> 8) + 0x0A), pos_z, 0x64, 0x64, NULL);
        WeaponsAnd_053(player_s16, 0x96);
    }
}

/* Detonates a hazard tile beneath an actor and applies area damage; returns 1 if triggered. */
s32 PlayerControl_034(s16 actor_idx) {
    void *actors_raw = &gBhState_0007;
    const BhPcOpsActor *actors = actors_raw;
    const BhPcOpsActor *actor = &actors[actor_idx];
    void *types_raw = &gArenaWork_0011;
    const BhPcOpsActorTypeInfo *actor_types = types_raw;
    u16 *tile_ptr = BhPcOps_FindHazardTile(actor->pos_x, actor->pos_z);

    if (tile_ptr == NULL) {
        return 0;
    }

    *tile_ptr = (u16)((*tile_ptr & BH_PC_OPS_HAZARD_TILE_CLEAR) | BH_PC_OPS_HAZARD_TILE_MARK);
    DestructiblesAnd_034(actor->pos_x, (s16)((PlayerControl_012(actor->pos_x, actor->pos_z) >> 8) + 0x0A),
                         actor->pos_z, 0x78U, 0U, NULL);
    DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, actor_types[actor->type_id].radius, 0U);
    WorldGrid_018((u8)actor_idx);
    return 1;
}

/* Renders a double-sided pulsing ring aura at (pos_x, pos_y, pos_z) scaled by size and rotated by yaw. */
void PlayerControl_035(s16 pos_x, s16 pos_y, s16 pos_z, s32 size, s16 yaw) {
    s32 size_u8 = size & 0xFF;
    /* Original binary read an uninitialized stack byte at sp+0xE9 before dividing by 4. */
    s32 radial_jitter = 0;
    s32 ground_y;
    s32 inner_radius;
    s32 outer_radius;
    u32 pulse_phase;
    s32 pulse_tri;
    s16 pos[3];
    s16 rot[3];
    void *vtx_base_raw;
    BhPcOpsVtx *vtx_base;
    s32 inner_alpha_base;
    s32 outer_alpha_base;
    u32 vtx_dram_addr;

    gBhState_0490 = BH_PC_OPS_AURA_ALPHA_MAX;
    ground_y = PlayerControl_012(pos_x, pos_z) >> 8;
    if (ground_y < gArenaWork_0009) {
        ground_y = gArenaWork_0009;
    }

    if ((ground_y + 0xC8) < (s32)pos_y) {
        inner_radius = (size_u8 * 4) - (radial_jitter / 4);
        outer_radius = inner_radius + 0x3C;
    } else {
        inner_radius = (size_u8 * 2) - (radial_jitter / 4);
        outer_radius = inner_radius + 0x1E;
    }

    pulse_phase = gBhState_0017 & 0x1FU;
    if (pulse_phase >= 0x11U) {
        pulse_tri = (s32)((0x20U - pulse_phase) & 0xFFU);
    } else {
        pulse_tri = (s32)(pulse_phase & 0xFFU);
    }

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_SET_GEOM, 0x00002000U);

    pos[0] = pos_x;
    pos[1] = pos_y;
    pos[2] = pos_z;
    rot[0] = yaw;
    rot[1] = 0;
    rot[2] = 0;
    Render_Routine_003(pos, rot, NULL, BhPcOps_ResolveGuestAddr((u32)gBhState_0024));
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_MTX_PUSH_MUL, BhPcOps_GetPhysAddr(BhPcOps_ResolveGuestAddr((u32)gBhState_0024)));
    gBhState_0024 += (s32)BH_PC_OPS_AURA_MTX_BYTES;

    vtx_base_raw = BhPcOps_ResolveGuestAddr(gBhState_0040);
    vtx_base = vtx_base_raw;

    BhPcOps_WriteVtx(&vtx_base[0], 0, 0, 0x1C, 0, 0,
                     (u8)(0xFF - (pulse_tri * 7)), (u8)(0xFF - (pulse_tri * 5)), 0xFFU, 0U);

    inner_alpha_base = (pulse_tri * 4) + 0x64;
    BhPcOps_BuildAuraRingVertices(&vtx_base[1], inner_radius, 14.0, 0x1C, inner_alpha_base, 0);

    outer_alpha_base = 0xB4 - (pulse_tri * 6);
    BhPcOps_BuildAuraRingVertices(&vtx_base[11], outer_radius, 7.0, 3, outer_alpha_base, 1);

    gBhState_0040 += BH_PC_OPS_AURA_VTX_BATCH_BYTES;
    vtx_dram_addr = (gBhState_0040 - BH_PC_OPS_AURA_VTX_BATCH_BYTES) & BH_PC_OPS_K0_PHYS_MASK;

    BhPcOps_EmitAuraPassDisplayList(vtx_dram_addr);

    rot[0] = (s16)(-0x8000);
    rot[1] = 0;
    rot[2] = 0;
    Render_Routine_003(NULL, rot, NULL, BhPcOps_ResolveGuestAddr((u32)gBhState_0024));
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_MTX_PUSH_MUL, BhPcOps_GetPhysAddr(BhPcOps_ResolveGuestAddr((u32)gBhState_0024)));
    gBhState_0024 += (s32)BH_PC_OPS_AURA_MTX_BYTES;

    BhPcOps_EmitAuraPassDisplayList(vtx_dram_addr);

    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_DP_PIPESYNC, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_POPMTX, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_POPMTX, 0U);
    BhPcOps_EmitGfxCmd(BH_PC_OPS_GFX_SP_CLEAR_GEOM, 0x00002000U);
}

/* Advances activation animation states for all portals flagged in the active era bitmask table. */
void PlayerControl_036(void) {
    s32 slot_idx;

    if (gBhState_0026 <= 0) {
        return;
    }

    {
        s32 era_idx = gBhState_0004 - 1;
        void *masks_raw = BhPcOps_ResolveGuestAddr(
            BhPcOps_GetGuestAddr(&gGameData_0371) + ((u32)era_idx * BH_PC_OPS_PORTAL_WORD_STRIDE));
        const u16 *portal_masks = masks_raw;
        void *portals_raw = BhPcOps_ResolveGuestAddr(
            BhPcOps_GetGuestAddr(&gBhConst_0002) + ((u32)era_idx * BH_PC_OPS_PORTAL_ERA_STRIDE));
        BhPcOpsPortalEntry *portals = portals_raw;

        for (slot_idx = 0; slot_idx < gBhState_0026; slot_idx++) {
            u16 active_mask = portal_masks[slot_idx];
            s32 bit;

            for (bit = 0; bit < BH_PC_OPS_PORTAL_MAX_BITS; bit++) {
                if ((active_mask & (u16)(1U << bit)) != 0U) {
                    BhPcOpsPortalEntry *portal = &portals[bit];

                    if (portal->anim_state != BH_PC_OPS_PORTAL_STATE_DONE) {
                        portal->anim_state = (s8)(ABS(portal->anim_state) + 1);
                    }
                }
            }
        }
    }
}

