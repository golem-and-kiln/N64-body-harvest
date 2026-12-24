/* Sliding terrain ring-buffer streaming, dynamic vertex grid generation, road quad bucketing, and heightmap interpolation. */
#include "game_api.h"
#include "player/player_control_and_combat_core.h"

STATIC_ASSERT(sizeof(PlayerControlAndBhGfxCmd) == 8, "BhGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhTerrainVtx) == 16, "BhTerrainVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhTerrainCell) == 6, "BhTerrainCell must be 6 bytes");
STATIC_ASSERT(sizeof(BhTerrainRing) == 0x968, "BhTerrainRing must be 0x968 bytes");
STATIC_ASSERT(sizeof(BhTerrainLightDelta) == 3, "BhTerrainLightDelta must be 3 bytes");
STATIC_ASSERT(sizeof(BhSparkleCoord) == 2, "BhSparkleCoord must be 2 bytes");
STATIC_ASSERT(sizeof(BhRoadEntry) == 8, "BhRoadEntry must be 8 bytes");

static void *PlayerControl_AddrToPtr(u32 addr) {
    BhPlayerAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 PlayerControl_PtrToAddr(const void *ptr) {
    BhPlayerAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

static u32 PlayerControl_K0PhysAddr(const void *ptr) {
    return PlayerControl_PtrToAddr(ptr) & BH_PC_K0_PHYS_MASK;
}

static void PlayerControl_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = PlayerControl_AddrToPtr(gBhState_0023);
    PlayerControlAndBhGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(PlayerControlAndBhGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

static BhTerrainRing *PlayerControl_GetRing(void) {
    void *ring_raw = &gArenaWork_0332;

    return ring_raw;
}

static BhSparkleCoord *PlayerControl_GetSparkles(void) {
    void *sparkles_raw = &gArenaWork_0328;

    return sparkles_raw;
}

static BhRoadEntry *PlayerControl_GetRoadEntries(void) {
    void *road_raw = &gArenaWork_0323;

    return road_raw;
}

/* Samples tile lighting, checks active sparkle coordinates, and writes one ring cell. */
static void PlayerControl_SampleTerrainCell(const u16 *heightmap, s32 tile_x, s32 tile_z, BhTerrainCell *out_cell) {
    BhSparkleCoord *sparkles = PlayerControl_GetSparkles();
    u16 map_idx = (u16)(tile_x + (tile_z << 8));
    const u16 *tile_ptr = &heightmap[map_idx];
    u8 neighbor_heights[5];
    u8 rgb[3];
    u8 surface_hint;
    s32 sparkle_idx;

    neighbor_heights[0] = (u8)(tile_ptr[-BH_PC_MAP_STRIDE] & BH_PC_TILE_HEIGHT_MASK);
    neighbor_heights[1] = (u8)(tile_ptr[-1] & BH_PC_TILE_HEIGHT_MASK);
    neighbor_heights[2] = (u8)(tile_ptr[0] & BH_PC_TILE_HEIGHT_MASK);
    neighbor_heights[3] = (u8)(tile_ptr[1] & BH_PC_TILE_HEIGHT_MASK);
    neighbor_heights[4] = (u8)(tile_ptr[BH_PC_MAP_STRIDE] & BH_PC_TILE_HEIGHT_MASK);

    TerrainCollision_109((u8)tile_z, (u8)tile_x, &surface_hint);
    TerrainCollision_114(neighbor_heights, &surface_hint, rgb);

    for (sparkle_idx = 0; sparkle_idx < BH_PC_SPARKLE_COUNT; sparkle_idx++) {
        if ((tile_x == sparkles[sparkle_idx].tile_x) && (tile_z == sparkles[sparkle_idx].tile_z)) {
            s32 rnd = (s32)((u8)(Core_Routine_037() % BH_PC_SPARKLE_MOD));
            s32 r_val = rnd + BH_PC_SPARKLE_R_BIAS;
            s32 g_val = rnd - BH_PC_SPARKLE_G_BIAS;
            s32 b_val = rnd - BH_PC_SPARKLE_B_BIAS;

            rgb[0] = (r_val < 0) ? 0U : (u8)r_val;
            rgb[1] = (g_val < 0) ? 0U : (u8)g_val;
            rgb[2] = (b_val < 0) ? 0U : (u8)b_val;
        }
    }

    out_cell->tile = tile_ptr[0];
    if ((tile_ptr[-1] & BH_PC_TILE_DIM_FLAG) != 0U) {
        out_cell->r = (u8)(((s32)rgb[0] / 4) * 3);
        out_cell->g = (u8)(((s32)rgb[1] / 4) * 3);
        out_cell->b = (u8)(((s32)rgb[2] / 4) * 3);
    } else {
        out_cell->r = rgb[0];
        out_cell->g = rgb[1];
        out_cell->b = rgb[2];
    }
}

/* Computes the wrapped sub-tile interpolation fraction in [0, 255] for negative or positive coordinates. */
static s16 PlayerControl_WrapTileFraction(s16 coord) {
    if (coord < 0) {
        s32 neg_off = -1 - (s32)coord;
        s32 pos_off = (s32)coord + 1;
        s32 mag = (neg_off < pos_off) ? pos_off : neg_off;

        return (s16)(0xFF - (mag % 256));
    }
    return (s16)(coord % 256);
}

/* Adds a clamped 8-bit light delta to a base color channel. */
static u8 PlayerControl_AddClampedColor(u8 base, u8 delta) {
    u16 sum = (u16)(base + delta);

    return (sum >= 0x100U) ? (u8)BH_PC_LIGHT_CLAMP_MAX : (u8)sum;
}

/* Emits the common RDP/RSP CI4 texture load sequence for a terrain or road bucket. */
static void PlayerControl_EmitCi4TextureLoad(u32 dram_addr, u32 tlut_dram_addr) {
    (void)tlut_dram_addr;
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTIMG_CI4, dram_addr);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTILE_LOAD_CI4, BH_PC_GFX_TILE7_FMT);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADSYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADBLOCK_TILE7, BH_PC_GFX_DP_LOADBLOCK_32X32);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_PIPESYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTILE_DRAW_BASE, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTILESIZE, BH_PC_GFX_DP_SETTILESIZE_32X32);
}

/* Emits palette/shift tile state and one 2-triangle quad for a terrain cell. */
static void PlayerControl_EmitTerrainQuad(u16 tile_word, s16 vtx_idx, s32 row_vtx_stride, s32 swap_first_tri) {
    s32 pal_idx = ((s32)(tile_word & BH_PC_TILE_TEX_MASK) >> BH_PC_TILE_TEX_SHIFT) & 0xFF;
    u32 shift_t = (u32)(((s32)(tile_word & BH_PC_TILE_SHIFT_T_MASK) >> BH_PC_TILE_SHIFT_T_SHIFT) & 3);
    u32 shift_s = (u32)(((s32)(tile_word & BH_PC_TILE_SHIFT_S_MASK) >> BH_PC_TILE_SHIFT_S_SHIFT) & 3);
    s32 v_base = ((s32)vtx_idx + BH_PC_SECTOR_VTX_BASE_IDX) * 2;
    u32 v_tl = (u32)(v_base & 0xFF);
    u32 v_tr = (u32)((v_base + 2) & 0xFF);
    u32 v_bl = (u32)((v_base + (row_vtx_stride * 2)) & 0xFF);
    u32 v_br = (u32)((v_base + (row_vtx_stride * 2) + 2) & 0xFF);

    PlayerControl_EmitGfxCmd(
        BH_PC_GFX_DP_SETTILE_DRAW_BASE | (u32)(((pal_idx % 2) << 7) & 0x1FF),
        (shift_t << 18) | 0x14000U | (shift_s << 8) | 0x50U);

    if (swap_first_tri != 0) {
        PlayerControl_EmitGfxCmd(BH_PC_GFX_SP_2TRIS | (v_tl << 16) | (v_bl << 8) | v_tr,
                                 (v_tr << 16) | (v_bl << 8) | v_br);
    } else {
        PlayerControl_EmitGfxCmd(BH_PC_GFX_SP_2TRIS | (v_tr << 16) | (v_tl << 8) | v_bl,
                                 (v_tr << 16) | (v_bl << 8) | v_br);
    }
}

/* Copies a rectangular sub-grid of vertices from an 18-wide sector vertex array into gBhState_0040. */
static u32 PlayerControl_CopySectorVertices(const BhTerrainVtx *src_grid, s32 vtx_rows, s32 vtx_cols) {
    u32 start_addr = gBhState_0040;
    s32 row;
    s32 col;

    for (row = 0; row < vtx_rows; row++) {
        void *dst_raw = PlayerControl_AddrToPtr(gBhState_0040);
        BhTerrainVtx *dst = dst_raw;
        const BhTerrainVtx *src_row = &src_grid[row * BH_PC_SECTOR_VTX_STRIDE];

        for (col = 0; col < vtx_cols; col++) {
            dst[col] = src_row[col];
        }
        gBhState_0040 += (u32)(vtx_cols * (s32)sizeof(BhTerrainVtx));
    }

    return start_addr;
}

/* Emits batched 4-vertex road quads for one bucketed list of road entry indices. */
static void PlayerControl_DrawRoadBucket(const s16 *entry_indices, s16 last_idx, u32 tex_dram_addr) {
    BhRoadEntry *road_entries = PlayerControl_GetRoadEntries();
    s16 remaining = (s16)(last_idx + 1);
    s16 offset = 0;

    PlayerControl_EmitCi4TextureLoad(tex_dram_addr, 0U);

    while (remaining > 0) {
        s16 batch_count = (remaining >= (BH_PC_ROAD_BATCH_MAX + 1)) ? BH_PC_ROAD_BATCH_MAX : remaining;
        u32 batch_vtx_addr = gBhState_0040;
        s32 i;

        for (i = 0; i < batch_count; i++) {
            const BhRoadEntry *entry = &road_entries[entry_indices[offset + i]];
            void *src_raw = PlayerControl_AddrToPtr(entry->vtx_addr);
            const BhTerrainVtx *quad_vtx = src_raw;
            void *dst_raw = PlayerControl_AddrToPtr(gBhState_0040);
            BhTerrainVtx *dst = dst_raw;

            dst[0] = quad_vtx[0];
            dst[1] = quad_vtx[1];
            dst[2] = quad_vtx[BH_PC_SECTOR_VTX_STRIDE];
            dst[3] = quad_vtx[BH_PC_SECTOR_VTX_STRIDE + 1];
            gBhState_0040 += (u32)(4 * (s32)sizeof(BhTerrainVtx));
        }

        {
            s32 total_vtx = (s32)batch_count * 4;
            u32 cmd_len = (u32)(((total_vtx << 10) | ((total_vtx * (s32)sizeof(BhTerrainVtx)) - 1)) & 0xFFFF);

            PlayerControl_EmitGfxCmd(BH_PC_GFX_SP_VTX_BASE | cmd_len, batch_vtx_addr);
        }

        for (i = 0; i < batch_count; i++) {
            const BhRoadEntry *entry = &road_entries[entry_indices[offset + i]];
            u32 v_base = (u32)(i * 8);
            u32 v0 = v_base & 0xFFU;
            u32 v1 = (v_base + 4U) & 0xFFU;
            u32 v2 = (v_base + 2U) & 0xFFU;
            u32 v3 = (v_base + 6U) & 0xFFU;
            s32 tex_slot = (s32)entry->tex_slot;
            u32 shift_s = (u32)(entry->shift_s & 3U);
            u32 shift_t = (u32)(entry->shift_t & 3U);

            PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_TILESYNC, 0U);
            PlayerControl_EmitGfxCmd(
                BH_PC_GFX_DP_SETTILE_DRAW_BASE | (u32)(((tex_slot % 2) << 7) & 0x1FF),
                (shift_s << 8) | (shift_t << 18) | 0x14000U | 0x50U);
            PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_PIPESYNC, 0U);
            PlayerControl_EmitGfxCmd(
                BH_PC_GFX_SP_2TRIS | (v0 << 16) | (v1 << 8) | v2,
                (v2 << 16) | (v1 << 8) | v3);
        }

        remaining = (s16)(remaining - batch_count);
        offset = (s16)(offset + batch_count);
    }
}

void PlayerControl_001(u8 origin_x, u8 origin_z, u16 *heightmap, u8 extra_flag) {
    BhTerrainRing *ring = PlayerControl_GetRing();
    u8 x0 = origin_x;
    u8 z0 = origin_z;
    s32 row;
    s32 col;

    gArenaWork_0322 = PlayerControl_PtrToAddr(heightmap);
    ring->origin_x = x0;
    ring->origin_z = z0;
    gArenaWork_0320 = x0;
    gArenaWork_0321 = z0;

    for (row = 0; row < BH_PC_GRID_DIM; row++) {
        for (col = 0; col < BH_PC_GRID_DIM; col++) {
            u16 map_idx = (u16)(x0 + col + ((z0 + row) << 8));
            ring->cells[row][col].tile = heightmap[map_idx];
        }
    }

    ring->ring_row = 0;
    ring->ring_col = 0;
    TerrainCollision_120(origin_x, origin_z, heightmap, extra_flag);
}

void PlayerControl_002(s16 world_x, s16 world_z) {
    BhSparkleCoord *sparkles = PlayerControl_GetSparkles();
    u16 idx = gArenaWork_0329;

    sparkles[idx].tile_x = (u8)(world_x + BH_PC_TILE_WORLD_OFFSET);
    sparkles[idx].tile_z = (u8)(world_z + BH_PC_TILE_WORLD_OFFSET);
    gArenaWork_0329 = (u16)(((s32)idx + 1) % BH_PC_SPARKLE_COUNT);
}

void PlayerControl_003(s32 origin_x, u8 origin_z, u16 *heightmap, u8 extra_flag) {
    BhSparkleCoord *sparkles = PlayerControl_GetSparkles();
    s16 idx;

    TerrainCollision_103();
    TerrainCollision_118(heightmap);
    PlayerControl_001((u8)origin_x, origin_z, heightmap, extra_flag);
    TerrainCollision_101();

    gArenaWork_0329 = 0U;
    for (idx = 0; idx < BH_PC_SPARKLE_COUNT; idx++) {
        sparkles[idx].tile_x = 0U;
    }

    gArenaWork_0307 = 0;
    if (gBhState_0004 != BH_PC_ERA_COMET) {
        for (idx = 0; idx < (s16)gBhState_0026; idx++) {
            TerrainCollision_108(idx);
        }
    }
}

s8 PlayerControl_004(s32 unused_arg) {
    BhTerrainRing *ring = PlayerControl_GetRing();
    void *map_raw = PlayerControl_AddrToPtr(gArenaWork_0322);
    const u16 *heightmap = map_raw;
    u8 old_x = ring->origin_x;
    u8 ring_r;
    s32 row_off;

    (void)unused_arg;
    ring->origin_x = (u8)(old_x + 1U);
    gArenaWork_0320 = (u8)(old_x + 1U);
    gArenaWork_0321 = ring->origin_z;
    gArenaWork_0318 = ring->ring_col;
    gArenaWork_0317 = ring->ring_row;

    ring_r = (u8)gArenaWork_0317;
    for (row_off = 0; row_off < BH_PC_GRID_DIM; row_off++) {
        PlayerControl_SampleTerrainCell(
            heightmap,
            (s32)gArenaWork_0320 + BH_PC_RING_LAST_IDX,
            (s32)gArenaWork_0321 + row_off,
            &ring->cells[ring_r][(u8)gArenaWork_0318]);
        ring_r = (u8)(((s32)ring_r + 1) % BH_PC_GRID_DIM);
    }

    gArenaWork_0318 = (s8)(((s32)gArenaWork_0318 + 1) % BH_PC_GRID_DIM);
    ring->ring_col = gArenaWork_0318;
    return (s8)row_off;
}

void PlayerControl_005(s32 unused_arg) {
    BhTerrainRing *ring = PlayerControl_GetRing();
    void *map_raw = PlayerControl_AddrToPtr(gArenaWork_0322);
    const u16 *heightmap = map_raw;
    u8 new_x = (u8)(ring->origin_x - 1U);
    u8 ring_r;
    s32 row_off;

    (void)unused_arg;
    gArenaWork_0318 = (s8)(((s32)ring->ring_col + BH_PC_RING_LAST_IDX) % BH_PC_GRID_DIM);
    gArenaWork_0317 = ring->ring_row;
    ring->origin_x = new_x;
    gArenaWork_0320 = new_x;
    gArenaWork_0321 = ring->origin_z;

    ring_r = (u8)gArenaWork_0317;
    for (row_off = 0; row_off < BH_PC_GRID_DIM; row_off++) {
        PlayerControl_SampleTerrainCell(
            heightmap,
            (s32)gArenaWork_0320,
            (s32)gArenaWork_0321 + row_off,
            &ring->cells[ring_r][(u8)gArenaWork_0318]);
        ring_r = (u8)(((s32)ring_r + 1) % BH_PC_GRID_DIM);
    }

    ring->ring_col = gArenaWork_0318;
}

s8 PlayerControl_006(s32 unused_arg) {
    BhTerrainRing *ring = PlayerControl_GetRing();
    void *map_raw = PlayerControl_AddrToPtr(gArenaWork_0322);
    const u16 *heightmap = map_raw;
    u8 old_z = ring->origin_z;
    u8 ring_c;
    s32 col_off;

    (void)unused_arg;
    ring->origin_z = (u8)(old_z + 1U);
    gArenaWork_0321 = (u8)(old_z + 1U);
    gArenaWork_0320 = ring->origin_x;
    gArenaWork_0318 = ring->ring_col;
    gArenaWork_0317 = ring->ring_row;

    ring_c = (u8)gArenaWork_0318;
    for (col_off = 0; col_off < BH_PC_GRID_DIM; col_off++) {
        PlayerControl_SampleTerrainCell(
            heightmap,
            (s32)gArenaWork_0320 + col_off,
            (s32)gArenaWork_0321 + BH_PC_RING_LAST_IDX,
            &ring->cells[(u8)gArenaWork_0317][ring_c]);
        ring_c = (u8)(((s32)ring_c + 1) % BH_PC_GRID_DIM);
    }

    gArenaWork_0317 = (s8)(((s32)gArenaWork_0317 + 1) % BH_PC_GRID_DIM);
    ring->ring_row = gArenaWork_0317;
    return (s8)col_off;
}

void PlayerControl_007(s32 unused_arg) {
    BhTerrainRing *ring = PlayerControl_GetRing();
    void *map_raw = PlayerControl_AddrToPtr(gArenaWork_0322);
    const u16 *heightmap = map_raw;
    u8 new_z = (u8)(ring->origin_z - 1U);
    u8 ring_c;
    s32 col_off;

    (void)unused_arg;
    gArenaWork_0317 = (s8)(((s32)ring->ring_row + BH_PC_RING_LAST_IDX) % BH_PC_GRID_DIM);
    gArenaWork_0318 = ring->ring_col;
    ring->origin_z = new_z;
    gArenaWork_0321 = new_z;
    gArenaWork_0320 = ring->origin_x;

    ring_c = (u8)gArenaWork_0318;
    for (col_off = 0; col_off < BH_PC_GRID_DIM; col_off++) {
        PlayerControl_SampleTerrainCell(
            heightmap,
            (s32)gArenaWork_0320 + col_off,
            (s32)gArenaWork_0321,
            &ring->cells[(u8)gArenaWork_0317][ring_c]);
        ring_c = (u8)(((s32)ring_c + 1) % BH_PC_GRID_DIM);
    }

    ring->ring_row = gArenaWork_0317;
}

void PlayerControl_008(s16 *vtx_cursor_ptr, s32 unused_arg) {
    void *cursor_raw = vtx_cursor_ptr;
    BhTerrainVtx **vtx_cursor = cursor_raw;
    BhTerrainRing *ring = PlayerControl_GetRing();
    void *light_raw = &gArenaWork_0333;
    BhTerrainLightDelta (*light_grid)[BH_PC_GRID_DIM] = light_raw;
    s16 cam_x = gArenaWork_0159;
    s16 cam_z = gArenaWork_0160;
    s32 skirt_max_x = (s32)cam_x + BH_PC_SKIRT_POS_PAD;
    s32 skirt_max_z = (s32)cam_z + BH_PC_SKIRT_POS_PAD;
    u8 ring_r;
    u8 grid_x;
    u8 grid_z;
    u8 row_idx;

    (void)unused_arg;
    gArenaWork_0319 = 0U;
    gArenaWork_0318 = ring->ring_col;
    gArenaWork_0317 = ring->ring_row;
    gArenaWork_0320 = ring->origin_x;
    gArenaWork_0321 = ring->origin_z;

    ring_r = (u8)gArenaWork_0317;
    grid_x = gArenaWork_0320;
    grid_z = gArenaWork_0321;

    for (row_idx = 0U; row_idx < BH_PC_QUAD_DIM; row_idx++) {
        u8 ring_c = (u8)gArenaWork_0318;
        s16 base_vz = (s16)(((s32)grid_z - BH_PC_TILE_WORLD_OFFSET) << BH_PC_TILE_WORLD_SCALE_SHIFT);
        s32 z_parity = (s32)grid_z % 2;
        u8 col_idx;

        for (col_idx = 0U; col_idx < BH_PC_QUAD_DIM; col_idx++) {
            const BhTerrainCell *cell = &ring->cells[ring_r][ring_c];
            const BhTerrainCell *east = &ring->cells[ring_r][(ring_c != BH_PC_RING_LAST_IDX) ? (ring_c + 1U) : 0U];
            const BhTerrainCell *south = &ring->cells[(ring_r != BH_PC_RING_LAST_IDX) ? (ring_r + 1U) : 0U][ring_c];
            const BhTerrainCell *west = &ring->cells[ring_r][(ring_c != 0U) ? (ring_c - 1U) : BH_PC_RING_LAST_IDX];
            const BhTerrainCell *north = &ring->cells[(ring_r != 0U) ? (ring_r - 1U) : BH_PC_RING_LAST_IDX][ring_c];
            const BhTerrainLightDelta *delta = &light_grid[ring_r][ring_c];
            u8 vtx_r = cell->r;
            u8 vtx_g = cell->g;
            u8 vtx_b = cell->b;
            s32 x_parity = (s32)grid_x % 2;
            s16 vx = (s16)(((s32)grid_x - BH_PC_TILE_WORLD_OFFSET) << BH_PC_TILE_WORLD_SCALE_SHIFT);
            s16 vz = base_vz;
            s16 vy_base = (s16)((cell->tile & BH_PC_TILE_HEIGHT_MASK) << BH_PC_TILE_HEIGHT_SHIFT);
            s16 vy = vy_base;
            s16 frac_x = PlayerControl_WrapTileFraction(cam_x);
            s16 frac_z = PlayerControl_WrapTileFraction(cam_z);
            s16 u_coord = (x_parity == 1) ? (s16)gGameData_0182 : (s16)gGameData_0184;
            s16 v_coord = (z_parity == 1) ? (s16)gGameData_0183 : (s16)gGameData_0185;
            s32 water_level;
            u8 surface_type;

            if (delta->r != 0U) {
                vtx_r = PlayerControl_AddClampedColor(vtx_r, delta->r);
                vtx_g = PlayerControl_AddClampedColor(vtx_g, delta->g);
                vtx_b = PlayerControl_AddClampedColor(vtx_b, delta->b);
            }

            if ((s32)vx > skirt_max_x) {
                vx = (s16)(((s32)vx + (s32)frac_x) - 0x100);
                vy = (s16)TerrainCollision_099((s32)(west->tile & BH_PC_TILE_HEIGHT_MASK) << BH_PC_TILE_HEIGHT_SHIFT,
                                               (u8)vy_base, frac_x, 0x100);
                u_coord = (x_parity == 1) ? frac_x : (s16)(0xFF - frac_x);
            } else if ((s32)vx < ((s32)cam_x - BH_PC_SKIRT_NEG_PAD)) {
                vx = (s16)((s32)vx + (s32)frac_x);
                vy = (s16)TerrainCollision_099((s32)vy_base,
                                               (u8)((east->tile & BH_PC_TILE_HEIGHT_MASK) << BH_PC_TILE_HEIGHT_SHIFT),
                                               frac_x, 0x100);
                u_coord = (x_parity == 1) ? (s16)(0xFF - frac_x) : frac_x;
            }

            if ((s32)vz > skirt_max_z) {
                vz = (s16)(((s32)vz + (s32)frac_z) - 0x100);
                vy = (s16)TerrainCollision_099((s32)(north->tile & BH_PC_TILE_HEIGHT_MASK) << BH_PC_TILE_HEIGHT_SHIFT,
                                               (u8)vy, frac_z, 0x100);
                v_coord = (z_parity == 1) ? frac_z : (s16)(0xFF - frac_z);
            } else if ((s32)vz < ((s32)cam_z - BH_PC_SKIRT_NEG_PAD)) {
                vz = (s16)((s32)vz + (s32)frac_z);
                vy = (s16)TerrainCollision_099((s32)vy,
                                               (u8)((south->tile & BH_PC_TILE_HEIGHT_MASK) << BH_PC_TILE_HEIGHT_SHIFT),
                                               frac_z, 0x100);
                v_coord = (z_parity == 1) ? (s16)(0xFF - frac_z) : frac_z;
            }

            u_coord = (s16)((u_coord * 8) + (s16)gGameData_0186);
            v_coord = (s16)((v_coord * 8) + (s16)gGameData_0186);
            water_level = gArenaWork_0009;

            if (((s32)vy < (water_level - BH_PC_WATER_LOW_OFFSET)) && (gArenaWork_0140 == 0)) {
                s16 wave_amp = (s16)(((water_level - (s32)vy) - BH_PC_WATER_LOW_OFFSET) / 10);
                u16 wave_angle = (u16)((((s32)gBhState_0017 * BH_PC_WAVE_TIME_SCALE) +
                                        ((((s32)cam_x >> 8) + (s32)col_idx) * BH_PC_WAVE_TILE_PHASE)) & 0xFFFF);

                vy = (s16)((f64)vy - ((f64)wave_amp * ((f64)(f32)coss(wave_angle) / BH_PC_TRIG_SCALE)));
            }

            if (((water_level + BH_PC_WATER_HIGH_OFFSET) < (s32)vy) && (gArenaWork_0140 != 0)) {
                s16 wave_amp = (s16)(((water_level - (s32)vy) - BH_PC_WATER_HIGH_OFFSET) / 20);
                u16 wave_angle = (u16)((((s32)gBhState_0017 * BH_PC_WAVE_TIME_SCALE) +
                                        ((((s32)cam_x >> 8) + (s32)col_idx) * BH_PC_WAVE_TILE_PHASE)) & 0xFFFF);

                vy = (s16)((f64)vy - ((f64)wave_amp * ((f64)(f32)coss(wave_angle) / BH_PC_TRIG_SCALE)));
            }

            surface_type = Render_Routine_032(vx, vz);
            {
                s32 ripple_amp = 0;

                switch ((BhPlayerEra)gBhState_0004) {
                case BH_PC_ERA_GREECE:
                case BH_PC_ERA_AMERICA:
                case BH_PC_ERA_SIBERIA:
                    if (surface_type == BH_PC_SURFACE_WATER) {
                        ripple_amp = BH_PC_RIPPLE_AMP_DEFAULT;
                    }
                    break;
                case BH_PC_ERA_JAVA:
                    if (surface_type == BH_PC_SURFACE_JAVA_LAVA) {
                        ripple_amp = BH_PC_RIPPLE_AMP_JAVA_LAVA;
                    } else if (surface_type == BH_PC_SURFACE_WATER) {
                        ripple_amp = BH_PC_RIPPLE_AMP_DEFAULT;
                    }
                    break;
                case BH_PC_ERA_COMET:
                    if ((surface_type == BH_PC_SURFACE_WATER) || (surface_type == BH_PC_SURFACE_COMET_ALT)) {
                        ripple_amp = BH_PC_RIPPLE_AMP_COMET;
                    }
                    break;
                }

                if (ripple_amp != 0) {
                    u16 ripple_angle = (u16)((((s32)gBhState_0017 * BH_PC_WAVE_TIME_SCALE) +
                                              ((((s32)cam_x >> 8) + (s32)col_idx) * BH_PC_WAVE_TILE_PHASE)) & 0xFFFF);
                    f64 amp_f = (f64)ripple_amp;

                    u_coord = (s16)((f64)u_coord - (amp_f * ((f64)(f32)coss(ripple_angle) / BH_PC_TRIG_SCALE)));
                    v_coord = (s16)((f64)v_coord - (amp_f * ((f64)(f32)sins(ripple_angle) / BH_PC_TRIG_SCALE)));
                }
            }

            if (gArenaWork_0047 != 0) {
                vy = (s16)(vy + ((s32)(u8)gArenaWork_0047 * 4));
            }

            (*vtx_cursor)->x = vx;
            (*vtx_cursor)->y = vy;
            (*vtx_cursor)->z = vz;
            (*vtx_cursor)->flag = 0;
            (*vtx_cursor)->s = u_coord;
            (*vtx_cursor)->t = v_coord;
            (*vtx_cursor)->r = vtx_r;
            (*vtx_cursor)->g = vtx_g;
            (*vtx_cursor)->b = vtx_b;
            (*vtx_cursor)->a = (u8)BH_PC_VTX_ALPHA_OPAQUE;
            (*vtx_cursor)++;

            grid_x++;
            ring_c = (u8)(((s32)ring_c + 1) % BH_PC_GRID_DIM);
        }

        ring_r = (u8)(((s32)ring_r + 1) % BH_PC_GRID_DIM);
        grid_x = gArenaWork_0320;
        grid_z++;
    }
}

s32 PlayerControl_009(s32 tile_flags, s16 *vtx_base, s32 unused_row, s32 col, u8 row) {
    BhRoadEntry *road_entries = PlayerControl_GetRoadEntries();
    void *vtx_raw = vtx_base;
    const BhTerrainVtx *vtx_grid = vtx_raw;
    u32 flags = (u32)(tile_flags & 0xFFFF);
    u32 col_u = (u32)(col & 0xFF);
    u32 target_vtx_addr;
    BhRoadEntry *entry;

    (void)unused_row;
    if ((flags & BH_PC_TILE_ROAD_FLAG) == 0U) {
        return 1;
    }

    target_vtx_addr = PlayerControl_PtrToAddr(&vtx_grid[((u32)row * BH_PC_SECTOR_VTX_STRIDE) + col_u]);

    if ((flags & BH_PC_TILE_ROAD_BACK_FLAG) != 0U) {
        entry = &road_entries[gArenaWork_0324];
        entry->vtx_addr = target_vtx_addr;
        entry->tex_slot = (u8)((s32)(flags & BH_PC_TILE_TEX_MASK) >> BH_PC_TILE_TEX_SHIFT);
        entry->shift_s = (u8)((s32)(flags & BH_PC_TILE_SHIFT_S_MASK) >> BH_PC_TILE_SHIFT_S_SHIFT);
        entry->shift_t = (u8)((s32)(flags & BH_PC_TILE_SHIFT_T_MASK) >> BH_PC_TILE_SHIFT_T_SHIFT);
        gArenaWork_0324--;
        if (gArenaWork_0324 == gArenaWork_0319) {
            osSyncPrintf("Road entry overflow : Contact John W.\n", &gArenaWork_0324, col_u);
        }
        return 0;
    }

    entry = &road_entries[gArenaWork_0319];
    entry->vtx_addr = target_vtx_addr;
    entry->tex_slot = (u8)((s32)(flags & BH_PC_TILE_TEX_MASK) >> BH_PC_TILE_TEX_SHIFT);
    entry->shift_s = (u8)((s32)(flags & BH_PC_TILE_SHIFT_S_MASK) >> BH_PC_TILE_SHIFT_S_SHIFT);
    entry->shift_t = (u8)((s32)(flags & BH_PC_TILE_SHIFT_T_MASK) >> BH_PC_TILE_SHIFT_T_SHIFT);
    gArenaWork_0319++;
    if (gArenaWork_0324 == gArenaWork_0319) {
        osSyncPrintf("Road entry overflow : Contact John W.\n", &gArenaWork_0324, col_u);
    }
    return 0;
}

void PlayerControl_010(s16 *vtx_base, s16 x0, s16 z0, s16 x1, s16 z1, u16 tile_base_idx, u8 sector_idx) {
    void *vtx_raw = vtx_base;
    const BhTerrainVtx *vtx_grid = vtx_raw;
    void *map_raw = PlayerControl_AddrToPtr(gArenaWork_0322);
    const u16 *tile_grid = map_raw;
    void *tex_base_raw = &gArenaWork_0098;
    u32 tex_base_phys = PlayerControl_K0PhysAddr(tex_base_raw);
    s16 bucket_counts[BH_PC_TEX_BUCKET_COUNT];
    u16 bucket_tiles[BH_PC_TEX_BUCKET_COUNT][BH_PC_SECTOR_BUCKET_CAP];
    s16 bucket_vtx_idx[BH_PC_TEX_BUCKET_COUNT][BH_PC_SECTOR_BUCKET_CAP];
    s32 quad_rows;
    s32 quad_cols;
    s32 vtx_rows;
    s32 vtx_cols;
    s32 swap_first_tri = 0;
    u32 vtx_dram_addr;
    const BhTerrainVtx *staged_vtx;
    s32 cull_enabled;
    s32 row;
    s32 col;
    s32 bucket;

    for (bucket = 0; bucket < BH_PC_TEX_BUCKET_COUNT; bucket++) {
        bucket_counts[bucket] = -1;
    }

    if ((x0 == 0) && (z0 == 0) && (x1 == BH_PC_SECTOR_STD_DIM) && (z1 == BH_PC_SECTOR_STD_DIM)) {
        quad_rows = BH_PC_SECTOR_STD_DIM;
        quad_cols = BH_PC_SECTOR_STD_DIM;
        vtx_rows = BH_PC_SECTOR_STD_DIM + 1;
        vtx_cols = BH_PC_SECTOR_STD_DIM + 1;
        cull_enabled = (s32)gArenaWork_0316;
    } else {
        s16 width = (s16)(x1 - x0);
        s16 height = (s16)(z1 - z0);

        if (((s32)width * (s32)height) < BH_PC_SECTOR_SMALL_RECT_MAX) {
            quad_rows = height;
            quad_cols = width;
            vtx_rows = (s32)height + 1;
            vtx_cols = (s32)width + 1;
            cull_enabled = (s32)(u8)gArenaWork_0315;
        } else if (height == BH_PC_SECTOR_STD_DIM) {
            quad_rows = BH_PC_SECTOR_STD_DIM;
            quad_cols = BH_PC_SECTOR_STD_DIM - 1;
            vtx_rows = BH_PC_SECTOR_STD_DIM + 1;
            vtx_cols = BH_PC_SECTOR_STD_DIM;
            cull_enabled = (s32)(gArenaWork_0315 & 0xFF);
        } else {
            quad_rows = BH_PC_SECTOR_STD_DIM - 1;
            quad_cols = BH_PC_SECTOR_STD_DIM;
            vtx_rows = BH_PC_SECTOR_STD_DIM;
            vtx_cols = BH_PC_SECTOR_STD_DIM + 1;
            cull_enabled = (s32)(gArenaWork_0315 & 0xFF);
            swap_first_tri = 1;
        }
    }

    vtx_dram_addr = PlayerControl_CopySectorVertices(vtx_grid, vtx_rows, vtx_cols);
    {
        s32 total_vtx = vtx_rows * vtx_cols;
        u32 vtx_cmd_len = (u32)(((total_vtx << 10) | ((total_vtx * (s32)sizeof(BhTerrainVtx)) - 1)) & 0xFFFF);

        PlayerControl_EmitGfxCmd(BH_PC_GFX_SP_VTX_OFFSET4 | vtx_cmd_len, vtx_dram_addr);
    }

    {
        void *staged_raw = PlayerControl_AddrToPtr(vtx_dram_addr);
        staged_vtx = staged_raw;
    }

    for (row = 0; row < quad_rows; row++) {
        for (col = 0; col < quad_cols; col++) {
            u16 tile_word = tile_grid[(u32)tile_base_idx + ((u32)row << 8) + (u32)col];
            const BhTerrainVtx *corner_vtx = &staged_vtx[(row * vtx_cols) + col];

            if ((cull_enabled == 1) &&
                (PlayerControl_022(corner_vtx->x, corner_vtx->z, BH_PC_CULL_MARGIN, BH_PC_CULL_MARGIN) == 0)) {
                continue;
            }

            if (PlayerControl_009((s32)tile_word, vtx_base, row, col, (u8)row) != 0) {
                s16 tex_bucket = (s16)(((s32)(tile_word & BH_PC_TILE_TEX_MASK) >> BH_PC_TILE_TEX_SHIFT) / 2);
                s16 slot;

                bucket_counts[tex_bucket]++;
                slot = bucket_counts[tex_bucket];
                bucket_tiles[tex_bucket][slot] = tile_word;
                bucket_vtx_idx[tex_bucket][slot] = (s16)((row * vtx_cols) + col);
            }
        }
    }

    for (bucket = 0; bucket < BH_PC_TEX_BUCKET_COUNT; bucket++) {
        s16 last_idx = bucket_counts[bucket];
        s16 idx;

        if (last_idx == -1) {
            continue;
        }

        PlayerControl_EmitCi4TextureLoad(
            tex_base_phys + (((u32)((sector_idx * BH_PC_TEX_BUCKET_COUNT) + bucket)) << BH_PC_TEX_STRIDE_SHIFT),
            0U);

        for (idx = 0; idx <= last_idx; idx++) {
            if ((x0 == 0) && (z0 == 0) && (x1 == BH_PC_SECTOR_STD_DIM) && (z1 == BH_PC_SECTOR_STD_DIM)) {
                PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_TILESYNC, 0U);
            } else if (((s32)(x1 - x0) * (s32)(z1 - z0)) >= BH_PC_SECTOR_SMALL_RECT_MAX) {
                PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_TILESYNC, 0U);
            }
            PlayerControl_EmitTerrainQuad(bucket_tiles[bucket][idx], bucket_vtx_idx[bucket][idx], vtx_cols, swap_first_tri);
        }
    }
}

void PlayerControl_011(void) {
    void *tex_base_raw = &gArenaWork_0098;
    void *tlut_back_raw = &gArenaWork_0809;
    void *tlut_front_raw = &gArenaWork_0099;
    u32 tex_base_phys = PlayerControl_K0PhysAddr(tex_base_raw);
    BhRoadEntry *road_entries = PlayerControl_GetRoadEntries();
    s16 bucket_counts[BH_PC_TEX_BUCKET_COUNT];
    s16 bucket_entries[BH_PC_TEX_BUCKET_COUNT][BH_PC_ROAD_BUCKET_CAP];
    s32 entry_idx;
    s32 bucket;

    for (bucket = 0; bucket < BH_PC_TEX_BUCKET_COUNT; bucket++) {
        bucket_counts[bucket] = -1;
    }

    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTIMG_TLUT, PlayerControl_K0PhysAddr(tlut_back_raw));
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_TILESYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTILE_LOAD_TLUT, BH_PC_GFX_TILE7_FMT);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADSYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADTLUT_TILE7, BH_PC_GFX_DP_LOADTLUT_256);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_PIPESYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADSYNC, 0U);

    for (entry_idx = (s32)gArenaWork_0324 + 1; entry_idx < BH_PC_ROAD_ENTRY_CAP; entry_idx++) {
        s16 bucket_idx = (s16)((s32)road_entries[entry_idx].tex_slot / 2);

        bucket_counts[bucket_idx]++;
        bucket_entries[bucket_idx][bucket_counts[bucket_idx]] = (s16)entry_idx;
    }

    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_TILESYNC, 0U);
    for (bucket = 0; bucket < BH_PC_TEX_BUCKET_COUNT; bucket++) {
        if (bucket_counts[bucket] != -1) {
            PlayerControl_DrawRoadBucket(
                bucket_entries[bucket],
                bucket_counts[bucket],
                tex_base_phys + ((u32)bucket << BH_PC_TEX_STRIDE_SHIFT) + BH_PC_ROAD_FRONT_TEX_OFFSET);
        }
    }

    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_PIPESYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTIMG_TLUT, PlayerControl_K0PhysAddr(tlut_front_raw));
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_TILESYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_SETTILE_LOAD_TLUT, BH_PC_GFX_TILE7_FMT);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADSYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADTLUT_TILE7, BH_PC_GFX_DP_LOADTLUT_256);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_PIPESYNC, 0U);
    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_LOADSYNC, 0U);

    for (bucket = 0; bucket < BH_PC_TEX_BUCKET_COUNT; bucket++) {
        bucket_counts[bucket] = -1;
    }

    for (entry_idx = 0; entry_idx < (s32)gArenaWork_0319; entry_idx++) {
        s16 bucket_idx = (s16)((s32)road_entries[entry_idx].tex_slot / 2);

        bucket_counts[bucket_idx]++;
        bucket_entries[bucket_idx][bucket_counts[bucket_idx]] = (s16)entry_idx;
    }

    for (bucket = 0; bucket < BH_PC_TEX_BUCKET_COUNT; bucket++) {
        if (bucket_counts[bucket] != -1) {
            PlayerControl_DrawRoadBucket(
                bucket_entries[bucket],
                bucket_counts[bucket],
                tex_base_phys + ((u32)bucket << BH_PC_TEX_STRIDE_SHIFT));
        }
    }

    PlayerControl_EmitGfxCmd(BH_PC_GFX_DP_PIPESYNC, 0U);
}

s32 PlayerControl_012(s16 world_x, s16 world_z) {
    void *grid_raw = PlayerControl_AddrToPtr((u32)gBhState_0018);
    const u16 *tile_grid = grid_raw;
    const u16 *cell = &tile_grid[((world_z >> 8) << 8) + (world_x >> 8)];
    s32 fx = world_x & 0xFF;
    s32 fz = world_z & 0xFF;
    s32 h0;
    s32 dh_x;
    s32 dh_z;
    s32 u;
    s32 v;

    if ((u32)(fx + fz) < 0x100U) {
        u = fx;
        v = fz;
        h0 = (s32)(cell[0] & BH_PC_TILE_HEIGHT_MASK);
        dh_x = (s32)(cell[1] & BH_PC_TILE_HEIGHT_MASK) - h0;
        dh_z = (s32)(cell[BH_PC_MAP_STRIDE] & BH_PC_TILE_HEIGHT_MASK) - h0;
    } else {
        u = 0x100 - fx;
        v = 0x100 - fz;
        h0 = (s32)(cell[BH_PC_MAP_STRIDE + 1] & BH_PC_TILE_HEIGHT_MASK);
        dh_x = (s32)(cell[BH_PC_MAP_STRIDE] & BH_PC_TILE_HEIGHT_MASK) - h0;
        dh_z = (s32)(cell[1] & BH_PC_TILE_HEIGHT_MASK) - h0;
    }

    return ((h0 << 8) + (dh_x * u) + (dh_z * v)) << BH_PC_TILE_HEIGHT_SHIFT;
}
