/* Terrain color palette sampling, dynamic radial/line lighting, water-tile flagging, and ring-buffer shading updates. */
#include "game_api.h"
#include "world/terrain_collision_tables.h"

STATIC_ASSERT(sizeof(BhTerrainPaletteColor) == 4, "BhTerrainPaletteColor must be 4 bytes");
STATIC_ASSERT(sizeof(BhTerrainTableLightDelta) == 3, "BhTerrainTableLightDelta must be 3 bytes");
STATIC_ASSERT(sizeof(BhTerrainTableLightGrid) == (19 * 19 * 3), "BhTerrainTableLightGrid must be 1083 bytes");
STATIC_ASSERT(sizeof(BhTerrainTableCell) == 6, "BhTerrainTableCell must be 6 bytes");
STATIC_ASSERT(sizeof(BhTerrainTableRing) == 0x968, "BhTerrainTableRing must be 0x968 bytes");
STATIC_ASSERT(sizeof(BhTerrainTableSparkle) == 2, "BhTerrainTableSparkle must be 2 bytes");
STATIC_ASSERT(sizeof(BhTerrainRgbF) == 12, "BhTerrainRgbF must be 12 bytes");
STATIC_ASSERT(sizeof(BhTerrainShadeRampPair) == 0x78, "BhTerrainShadeRampPair must be 0x78 bytes");

static void *BhTerrainTable_AddrToPtr(u32 addr) {
    BhTerrainTableAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 BhTerrainTable_PtrToAddr(const void *ptr) {
    BhTerrainTableAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

static BhTerrainTableLightGrid *BhTerrainTable_GetLightGrid(void) {
    void *raw = &gArenaWork_0333;

    return raw;
}

static BhTerrainTableRing *BhTerrainTable_GetRing(void) {
    void *raw = &gArenaWork_0332;

    return raw;
}

static const BhTerrainTableSparkle *BhTerrainTable_GetSparkles(void) {
    const void *raw = &gArenaWork_0328;

    return raw;
}

static void BhTerrainTable_AddLightCell(BhTerrainTableLightDelta *cell, u8 add_r, u8 add_g, u8 add_b) {
    cell->r = (u8)(add_r + cell->r);
    cell->g = (u8)((add_g + cell->g) & 0xFF);
    cell->b = (u8)((add_b + cell->b) & 0xFF);
}

static u8 BhTerrainTable_ClampAddChannel(s32 base, u8 src, s16 intensity) {
    s16 sum = (s16)(((s32)(src * intensity) >> 8) + base);

    if (sum >= BH_TC_LIGHT_CLAMP_LIMIT) {
        sum = BH_TC_LIGHT_MAX_BYTE;
    }
    return (u8)sum;
}

static u8 BhTerrainTable_ClampSetChannel(u8 src, s16 intensity) {
    s16 val = (s16)((s32)(src * intensity) >> 8);

    if (val >= BH_TC_LIGHT_CLAMP_LIMIT) {
        val = BH_TC_LIGHT_MAX_BYTE;
    }
    return (u8)val;
}

static s32 BhTerrainTable_TileSpanDist(s16 tile_off, s32 frac) {
    if (tile_off <= 0) {
        return (s16)(frac + ((s32)tile_off * -BH_TC_TILE_WORLD_SPAN));
    }
    return (s16)(((BH_TC_TILE_WORLD_SPAN - frac) + ((s32)tile_off << 8)) - BH_TC_TILE_WORLD_SPAN);
}

static void BhTerrainTable_CalcLightGridOriginBias(s16 *out_min_x, s16 *out_min_z, s16 *out_ring_off_x, s16 *out_ring_off_z) {
    s16 min_x = (s16)(gArenaWork_0320 - BH_TC_RING_ORIGIN_BIAS);
    s16 min_z = (s16)(gArenaWork_0321 - BH_TC_RING_ORIGIN_BIAS);

    *out_min_x = min_x;
    *out_min_z = min_z;
    *out_ring_off_x = (s16)(gArenaWork_0318 - min_x);
    *out_ring_off_z = (s16)(gArenaWork_0317 - min_z);
}

void TerrainCollision_109(u8 tile_z, u8 tile_x, u8 *out_rgb) {
    const void *color_map_raw = &gArenaWork_0109;
    const u8 *color_map = color_map_raw;
    const void *palette_raw = &gArenaWork_0110;
    const BhTerrainPaletteColor *palette = palette_raw;
    s32 row = ((s32)tile_z >> 1) - 1;
    s32 col = (s32)tile_x >> 1;
    u32 base_idx = ((u32)(row & 0xFF) << BH_TC_PALETTE_ROW_SHIFT) + (u32)(col & 0xFF);
    u8 pal_idx_00 = color_map[base_idx];
    u8 pal_idx_01 = color_map[base_idx + 1U];
    u8 pal_idx_10 = color_map[base_idx + BH_TC_PALETTE_ROW_BYTES];
    u8 pal_idx_11 = color_map[base_idx + BH_TC_PALETTE_ROW_BYTES + 1U];
    u16 left_r;
    u16 left_g;
    u16 left_b;
    u16 right_r;
    u16 right_g;
    u16 right_b;

    if ((tile_z & 1U) == 0U) {
        left_r = palette[pal_idx_00].r;
        left_g = palette[pal_idx_00].g;
        left_b = palette[pal_idx_00].b;
        right_r = palette[pal_idx_01].r;
        right_g = palette[pal_idx_01].g;
        right_b = palette[pal_idx_01].b;
    } else {
        left_r = (u16)((s32)(palette[pal_idx_10].r + palette[pal_idx_00].r) >> 1);
        left_g = (u16)((s32)(palette[pal_idx_10].g + palette[pal_idx_00].g) >> 1);
        left_b = (u16)((s32)(palette[pal_idx_10].b + palette[pal_idx_00].b) >> 1);
        right_r = (u16)((s32)(palette[pal_idx_11].r + palette[pal_idx_01].r) >> 1);
        right_g = (u16)((s32)(palette[pal_idx_11].g + palette[pal_idx_01].g) >> 1);
        right_b = (u16)((s32)(palette[pal_idx_11].b + palette[pal_idx_01].b) >> 1);
    }

    if ((tile_x & 1U) == 0U) {
        out_rgb[0] = (u8)left_r;
        out_rgb[1] = (u8)left_g;
        out_rgb[2] = (u8)left_b;
    } else {
        out_rgb[0] = (u8)((s32)(right_r + left_r) >> 1);
        out_rgb[1] = (u8)((s32)(right_g + left_g) >> 1);
        out_rgb[2] = (u8)((s32)(right_b + left_b) >> 1);
    }
}

void TerrainCollision_110(void) {
    BhTerrainTableLightGrid *grid = BhTerrainTable_GetLightGrid();
    s32 row;
    s32 col;

    for (row = 0; row < BH_TC_GRID_DIM; row++) {
        for (col = 0; col < BH_TC_GRID_DIM; col++) {
            grid->cells[row][col].r = 0U;
            grid->cells[row][col].g = 0U;
            grid->cells[row][col].b = 0U;
        }
    }
}

void TerrainCollision_111(s16 *start_pos, s16 *end_pos, u8 *rgb) {
    BhTerrainTableLightGrid *grid = BhTerrainTable_GetLightGrid();
    s16 min_x;
    s16 min_z;
    s16 ring_off_x;
    s16 ring_off_z;
    s16 start_x = start_pos[0];
    s16 start_z = start_pos[2];
    s16 end_x = end_pos[0];
    s16 end_z = end_pos[2];
    s8 tile_x0 = (s8)((start_x >> 8) + 1);
    s8 tile_z0 = (s8)((start_z >> 8) + 1);
    s8 tile_x1 = (s8)((end_x >> 8) + 1);
    s8 tile_z1 = (s8)((end_z >> 8) + 1);
    s8 dx;
    s8 dz;
    s8 abs_dx;
    s8 abs_dz;
    u8 q_r;
    u8 q_g;
    u8 q_b;
    s32 sign_check = 0;
    s32 step_dir = -1;

    BhTerrainTable_CalcLightGridOriginBias(&min_x, &min_z, &ring_off_x, &ring_off_z);

    if ((u32)(start_x & 0xFF) >= BH_TC_TILE_HALF_ROUND) {
        tile_x0 = (s8)(tile_x0 + 1);
    }
    if ((u32)(start_z & 0xFF) >= BH_TC_TILE_HALF_ROUND) {
        tile_z0 = (s8)(tile_z0 + 1);
    }
    if ((u32)(end_x & 0xFF) >= BH_TC_TILE_HALF_ROUND) {
        tile_x1 = (s8)(tile_x1 + 1);
    }
    if ((u32)(end_z & 0xFF) >= BH_TC_TILE_HALF_ROUND) {
        tile_z1 = (s8)(tile_z1 + 1);
    }

    dx = (s8)(tile_x1 - tile_x0);
    dz = (s8)(tile_z1 - tile_z0);
    q_r = (u8)((s32)rgb[0] >> 2);
    q_g = (u8)((s32)rgb[1] >> 2);
    q_b = (u8)((s32)rgb[2] >> 2);

    if (dx > 0) {
        sign_check = 1;
    }
    if (dz < 0) {
        sign_check = ~sign_check;
    }
    if (sign_check != 0) {
        step_dir = 1;
    }

    abs_dx = (dx >= 0) ? dx : (s8)(-dx);
    abs_dz = (dz >= 0) ? dz : (s8)(-dz);

    if (abs_dz < abs_dx) {
        s8 cur_x = (dx > 0) ? tile_x0 : tile_x1;
        s8 cur_z = (dx > 0) ? tile_z0 : tile_z1;
        s8 stop_x = (dx > 0) ? tile_x1 : tile_x0;
        s8 err_step_flat = (s8)(abs_dz * 2);
        s8 err = (s8)((abs_dz * 2) - abs_dx);

        while (cur_x <= stop_x) {
            if ((cur_x >= min_x) && (cur_x <= (s16)(min_x + BH_TC_GRID_DIM))) {
                s32 z_prev = (s32)cur_z - 1;
                s32 z_next = (s32)cur_z + 1;
                s32 grid_x = (s8)(((s32)ring_off_x + (s32)cur_x) % BH_TC_GRID_DIM);

                if ((z_prev >= min_z) && (z_prev <= (s16)(min_z + BH_TC_GRID_DIM))) {
                    s32 grid_z = (s8)((((s32)ring_off_z + (s32)cur_z) - 1) % BH_TC_GRID_DIM);

                    BhTerrainTable_AddLightCell(&grid->cells[grid_z][grid_x], q_r, q_g, q_b);
                }
                if ((cur_z >= min_z) && (cur_z <= (s16)(min_z + BH_TC_GRID_DIM))) {
                    s32 grid_z = (s8)(((s32)ring_off_z + (s32)cur_z) % BH_TC_GRID_DIM);
                    BhTerrainTableLightDelta *center_cell = &grid->cells[grid_z][grid_x];

                    center_cell->r = (u8)(q_r + center_cell->r);
                    center_cell->g = rgb[1];
                    center_cell->b = (u8)((q_b + center_cell->b) & 0xFF);
                }
                if ((z_next >= min_z) && (z_next <= (s16)(min_z + BH_TC_GRID_DIM))) {
                    s32 grid_z = (s8)((((s32)ring_off_z + (s32)cur_z) + 1) % BH_TC_GRID_DIM);

                    BhTerrainTable_AddLightCell(&grid->cells[grid_z][grid_x], q_r, q_g, q_b);
                }
            }

            cur_x = (s8)(cur_x + 1);
            if (err >= 0) {
                cur_z = (s8)(cur_z + step_dir);
                err = (s8)(err + ((abs_dz - abs_dx) * 2));
            } else {
                err = (s8)(err + err_step_flat);
            }
        }
    } else {
        s8 cur_x = (dz > 0) ? tile_x0 : tile_x1;
        s8 cur_z = (dz > 0) ? tile_z0 : tile_z1;
        s8 stop_z = (dz > 0) ? tile_z1 : tile_z0;
        s32 err_step_flat = abs_dx * 2;
        s8 err = (s8)(err_step_flat - abs_dz);

        while (cur_z <= stop_z) {
            if ((cur_z >= min_z) && (cur_z <= (s16)(min_z + BH_TC_GRID_DIM))) {
                s32 x_prev = (s32)cur_x - 1;
                s32 x_next = (s32)cur_x + 1;
                s32 grid_z = (s8)(((s32)ring_off_z + (s32)cur_z) % BH_TC_GRID_DIM);

                if ((x_prev >= min_x) && (x_next <= (s16)(min_x + BH_TC_GRID_DIM))) {
                    s32 grid_x = (s8)((((s32)ring_off_x + (s32)cur_x) - 1) % BH_TC_GRID_DIM);

                    BhTerrainTable_AddLightCell(&grid->cells[grid_z][grid_x], q_r, q_g, q_b);
                }
                if ((cur_x >= min_x) && (cur_x <= (s16)(min_x + BH_TC_GRID_DIM))) {
                    s32 grid_x = (s8)(((s32)ring_off_x + (s32)cur_x) % BH_TC_GRID_DIM);

                    BhTerrainTable_AddLightCell(&grid->cells[grid_z][grid_x], q_r, q_g, q_b);
                }
                if ((x_next >= min_x) && (x_prev <= (s16)(min_x + BH_TC_GRID_DIM))) {
                    s32 grid_x = (s8)((((s32)ring_off_x + (s32)cur_x) + 1) % BH_TC_GRID_DIM);

                    BhTerrainTable_AddLightCell(&grid->cells[grid_z][grid_x], q_r, q_g, q_b);
                }
            }

            cur_z = (s8)(cur_z + 1);
            if (err >= 0) {
                err = (s8)(err + ((abs_dx - abs_dz) * 2));
                cur_x = (s8)(cur_x + step_dir);
            } else {
                err = (s8)(err + err_step_flat);
            }
        }
    }
}

u8 TerrainCollision_112(s16 *pos_xz, u8 *rgb, s16 inner_radius, s16 falloff) {
    BhTerrainTableLightGrid *grid = BhTerrainTable_GetLightGrid();
    s16 min_x;
    s16 min_z;
    s16 ring_off_x;
    s16 ring_off_z;
    s16 pos_x = pos_xz[0];
    s16 pos_z = pos_xz[2];
    s32 tile_x0 = (pos_x >> 8) + 1;
    s32 tile_z0 = (pos_z >> 8) + 1;
    s32 frac_x = pos_x & 0xFF;
    s32 frac_z = pos_z & 0xFF;
    f32 radius_tiles_f = (f32)(inner_radius + falloff) / BH_TC_TILE_WORLD_SIZE;
    s32 radius_tiles_raw = (radius_tiles_f < 0.0f) ? -1 : (s32)(u32)radius_tiles_f;
    s32 radius_tiles = (radius_tiles_raw + 1) & 0xFF;
    s16 min_off = (s16)(1 - radius_tiles);
    s32 max_off = radius_tiles + 1;
    s16 dx_off;
    s16 dz_off;
    u8 last_written = 0U;

    BhTerrainTable_CalcLightGridOriginBias(&min_x, &min_z, &ring_off_x, &ring_off_z);
    ring_off_x = (s16)(ring_off_x + tile_x0);
    ring_off_z = (s16)(ring_off_z + tile_z0);

    for (dx_off = min_off; (s32)dx_off < max_off; dx_off++) {
        s32 span_x = BhTerrainTable_TileSpanDist(dx_off, frac_x);
        s32 span_x_sq = span_x * span_x;

        for (dz_off = min_off; (s32)dz_off < max_off; dz_off++) {
            s32 span_z = BhTerrainTable_TileSpanDist(dz_off, frac_z);
            s32 dist = (s32)sqrtf((f32)((span_z * span_z) + span_x_sq));
            s16 over = (s16)(dist - inner_radius);
            s16 intensity;

            if (over > 0) {
                intensity = (s16)(falloff - over);
                if (intensity > 0) {
                    intensity = (s16)(s32)(((f32)intensity / (f32)falloff) * BH_TC_LIGHT_MAX_F);
                    if (intensity >= BH_TC_LIGHT_CLAMP_LIMIT) {
                        intensity = BH_TC_LIGHT_MAX_BYTE;
                    }
                }
            } else {
                intensity = BH_TC_LIGHT_MAX_BYTE;
            }

            if (intensity > 0) {
                s16 gx = (s16)(dx_off + tile_x0);
                s16 gz = (s16)(dz_off + tile_z0);

                if ((gx >= min_x) && (gx <= (s16)(min_x + BH_TC_GRID_DIM)) &&
                    (gz >= min_z) && (gz <= (s16)(min_z + BH_TC_GRID_DIM))) {
                    s32 grid_z = (s32)((u16)(((s32)dz_off + ring_off_z) % BH_TC_GRID_DIM));
                    s32 grid_x = (s32)((u16)(((s32)dx_off + ring_off_x) % BH_TC_GRID_DIM));
                    BhTerrainTableLightDelta *cell = &grid->cells[grid_z][grid_x];

                    cell->r = BhTerrainTable_ClampAddChannel(cell->r, rgb[0], intensity);
                    cell->g = BhTerrainTable_ClampAddChannel(cell->g, rgb[1], intensity);
                    last_written = BhTerrainTable_ClampAddChannel(cell->b, rgb[2], intensity);
                    cell->b = last_written;
                }
            }
        }
    }

    return last_written;
}

void TerrainCollision_113(void *ring_ptr, u8 *rgb, s16 inner_radius, s16 falloff) {
    BhTerrainTableLightGrid *grid = BhTerrainTable_GetLightGrid();
    const BhTerrainLightRingPos *ring_pos = ring_ptr;
    s16 min_x;
    s16 min_z;
    s16 ring_off_x;
    s16 ring_off_z;
    s16 pos_x = ring_pos->pos_x;
    s16 pos_z = ring_pos->pos_z;
    s32 tile_x0 = (pos_x >> 8) + 1;
    s32 tile_z0 = (pos_z >> 8) + 1;
    s32 frac_x = pos_x & 0xFF;
    s32 frac_z = pos_z & 0xFF;
    f32 radius_tiles_f = (f32)(inner_radius + falloff) / BH_TC_TILE_WORLD_SIZE;
    s32 radius_tiles_raw = (radius_tiles_f < 0.0f) ? -1 : (s32)(u32)radius_tiles_f;
    s32 radius_tiles = (radius_tiles_raw + 1) & 0xFF;
    s16 min_off = (s16)(1 - radius_tiles);
    s32 max_off = radius_tiles + 1;
    s16 dx_off;
    s16 dz_off;

    BhTerrainTable_CalcLightGridOriginBias(&min_x, &min_z, &ring_off_x, &ring_off_z);
    ring_off_x = (s16)(ring_off_x + tile_x0);
    ring_off_z = (s16)(ring_off_z + tile_z0);

    for (dx_off = min_off; (s32)dx_off < max_off; dx_off++) {
        s32 span_x = BhTerrainTable_TileSpanDist(dx_off, frac_x);
        s32 span_x_sq = span_x * span_x;

        for (dz_off = min_off; (s32)dz_off < max_off; dz_off++) {
            s32 span_z = BhTerrainTable_TileSpanDist(dz_off, frac_z);
            s32 delta = (s32)sqrtf((f32)((span_z * span_z) + span_x_sq)) - inner_radius;
            s16 abs_delta = (s16)delta;
            s16 intensity_diff;

            if (abs_delta < 0) {
                abs_delta = (s16)(-abs_delta);
            }

            intensity_diff = (s16)(falloff - abs_delta);
            if (intensity_diff > 0) {
                s16 intensity = (s16)(s32)(((f32)intensity_diff / (f32)falloff) * BH_TC_LIGHT_MAX_F);
                s16 gx = (s16)(dx_off + tile_x0);
                s16 gz = (s16)(dz_off + tile_z0);

                if (intensity >= BH_TC_LIGHT_CLAMP_LIMIT) {
                    intensity = BH_TC_LIGHT_MAX_BYTE;
                }

                if ((gx >= min_x) && (gx <= (s16)(min_x + BH_TC_GRID_DIM)) &&
                    (gz >= min_z) && (gz <= (s16)(min_z + BH_TC_GRID_DIM))) {
                    s32 grid_z = (s32)((u16)(((s32)dz_off + ring_off_z) % BH_TC_GRID_DIM));
                    s32 grid_x = (s32)((u16)(((s32)dx_off + ring_off_x) % BH_TC_GRID_DIM));
                    BhTerrainTableLightDelta *cell = &grid->cells[grid_z][grid_x];

                    cell->r = BhTerrainTable_ClampSetChannel(rgb[0], intensity);
                    cell->g = BhTerrainTable_ClampSetChannel(rgb[1], intensity);
                    cell->b = BhTerrainTable_ClampSetChannel(rgb[2], intensity);
                }
            }
        }
    }
}

void TerrainCollision_114(u8 *neighbor_heights, u8 *base_rgb, u8 *out_rgb) {
    const void *light_dir_raw = &gGameData_0181;
    const BhTerrainRgbF *light_dir = light_dir_raw;
    f32 nx_raw = (f32)((neighbor_heights[3] - neighbor_heights[1]) << BH_TC_NORMAL_DELTA_SHIFT);
    f32 nz_raw = (f32)((neighbor_heights[4] - neighbor_heights[0]) << BH_TC_NORMAL_DELTA_SHIFT);
    f32 inv_len = (f32)(BH_TC_NORMAL_HALF_SCALE /
        (f64)sqrtf((nx_raw * nx_raw) + BH_TC_NORMAL_SPAN_Z_SQ + (nz_raw * nz_raw)));
    s8 nx = (s8)(s32)(inv_len * nx_raw);
    s8 ny = (s8)(s32)(inv_len * BH_TC_NORMAL_SPAN_Y);
    s8 nz = (s8)(s32)(inv_len * nz_raw);
    s32 dot = (s32)((((f32)nx * light_dir->r) + ((f32)ny * light_dir->g)) + ((f32)nz * light_dir->b));
    const BhTerrainShadeRampPair *ramps;
    const BhTerrainRgbF *dark;
    const BhTerrainRgbF *bright;
    f32 shade_t;
    f32 scale_r;
    f32 scale_g;
    f32 scale_b;

    if (dot <= 0) {
        dot = BH_TC_NORMAL_DOT_MIN;
    } else if (dot >= BH_TC_NORMAL_DOT_LIMIT) {
        dot = BH_TC_NORMAL_DOT_MAX;
    }

    shade_t = (f32)((f64)dot / BH_TC_NORMAL_HALF_SCALE);

    if ((neighbor_heights[2] << BH_TC_TILE_HEIGHT_SHIFT) < gArenaWork_0009) {
        const void *ramps_raw = &gGameData_0179;
        ramps = ramps_raw;
    } else {
        const void *ramps_raw = &gGameData_0177;
        ramps = ramps_raw;
    }

    dark = &ramps->dark[gBhState_0004 - 1];
    bright = &ramps->bright[gBhState_0004 - 1];
    scale_r = dark->r + (shade_t * (bright->r - dark->r));
    scale_g = dark->g + (shade_t * (bright->g - dark->g));
    scale_b = dark->b + (shade_t * (bright->b - dark->b));

    out_rgb[0] = (u8)(u32)((f32)base_rgb[0] * scale_r);
    out_rgb[1] = (u8)(u32)((f32)base_rgb[1] * scale_g);
    out_rgb[2] = (u8)(u32)((f32)base_rgb[2] * scale_b);
}

void TerrainCollision_115(s8 tile_x, s8 tile_z, s32 flag_mask, s32 enable) {
    void *map_raw = BhTerrainTable_AddrToPtr(gArenaWork_0322);
    u16 *tile_map = map_raw;
    s32 idx = (((s32)tile_z + BH_TC_MAP_CENTER_OFFSET) * BH_TC_MAP_STRIDE) + ((s32)tile_x + BH_TC_MAP_CENTER_OFFSET);
    u16 mask = (u16)flag_mask;

    if ((enable & 0xFF) != 0) {
        tile_map[idx] |= mask;
    } else {
        tile_map[idx] &= (u16)(~mask);
    }
}

void TerrainCollision_116(s8 tile_x, s8 tile_z) {
    void *map_raw = BhTerrainTable_AddrToPtr((u32)gBhState_0018);
    u16 *tile_map = map_raw;
    s32 idx = ((s32)tile_z * BH_TC_MAP_STRIDE) + (s32)tile_x;
    u16 tile = tile_map[idx];

    tile = (u16)((tile | BH_TC_TILE_ROAD_FLAG) & ~BH_TC_TILE_DIM_FLAG);
    tile = (u16)(tile | BH_TC_TILE_ROAD_BACK_FLAG);
    tile_map[idx] = (u16)((tile & ~BH_TC_TILE_TEX_MASK) | BH_TC_TILE_ROAD_TEX_VALUE);
}

s32 TerrainCollision_117(s8 tile_x, s8 tile_z, u16 flag_mask) {
    const void *map_raw = BhTerrainTable_AddrToPtr(gArenaWork_0322);
    const u16 *tile_map = map_raw;
    s32 idx = (((s32)tile_z + BH_TC_MAP_CENTER_OFFSET) * BH_TC_MAP_STRIDE) + ((s32)tile_x + BH_TC_MAP_CENTER_OFFSET);

    return (s32)(tile_map[idx] & flag_mask);
}

void TerrainCollision_118(u16 *tile_map) {
    s32 water_height = gArenaWork_0009 / 32;
    s32 tile_x = 0;
    s32 tile_z = 0;
    u32 idx = 0U;
    u16 *cur = tile_map;

    do {
        if (gBhState_0004 == BH_TC_ERA_SIBERIA) {
            water_height = BH_TC_SIBERIA_DEFAULT_LEVEL;
            if ((tile_x < BH_TC_SIBERIA_MAX_X) &&
                (tile_z < BH_TC_SIBERIA_MAX_Z) &&
                (tile_z >= BH_TC_SIBERIA_MIN_Z)) {
                water_height = BH_TC_SIBERIA_BASIN_LEVEL;
            }
        }

        if ((((s32)(cur[0] & BH_TC_TILE_HEIGHT_MASK)) < water_height) ||
            (((s32)(cur[1] & BH_TC_TILE_HEIGHT_MASK)) < water_height) ||
            (((s32)(cur[BH_TC_MAP_STRIDE] & BH_TC_TILE_HEIGHT_MASK)) < water_height) ||
            (((s32)(cur[BH_TC_MAP_STRIDE + 1] & BH_TC_TILE_HEIGHT_MASK)) < water_height)) {
            cur[0] |= BH_TC_TILE_SUBMERGED_FLAG;
        } else {
            cur[0] &= (u16)(~BH_TC_TILE_SUBMERGED_FLAG);
        }

        tile_x = (tile_x + 1) & 0xFF;
        if (tile_x == 0) {
            tile_z = (tile_z + 1) & 0xFF;
        }

        cur++;
        idx++;
    } while (idx != BH_TC_TILE_SCAN_LIMIT);

    tile_map[0] = 0U;
}

void TerrainCollision_119(u16 angle) {
    f32 sin_fov = sinf(BH_TC_CAM_FOV_ANGLE_RAD);
    f32 cos_fov = cosf(BH_TC_CAM_FOV_ANGLE_RAD);
    f64 cos_ratio = (f64)(f32)coss(angle) / BH_TC_TRIG_HALF_SCALE_D;
    f32 clip_arg = (f32)((f64)(cos_fov / sin_fov) / cos_ratio);

    gArenaWork_0325 = (u16)(Core_Routine_034(clip_arg) * 2);
    if ((s16)angle >= BH_TC_CLIP_ANGLE_CLAMP) {
        gArenaWork_0325 = BH_TC_CLIP_DIST_MAX;
    }
}

void TerrainCollision_120(u8 unused_a0, u8 unused_a1, u16 *tile_map, u8 unused_a3) {
    BhTerrainTableRing *ring = BhTerrainTable_GetRing();
    const BhTerrainTableSparkle *sparkles = BhTerrainTable_GetSparkles();
    const void *base_light_raw = &gGameData_0170;
    const u8 *base_light_ptr = base_light_raw;
    const void *fade_timer_raw = &gGameData_0171;
    const u8 *fade_timer_ptr = fade_timer_raw;
    s16 origin_x = (s16)gArenaWork_0320;
    u8 origin_z = gArenaWork_0321;
    s32 row;
    s32 col;

    (void)unused_a0;
    (void)unused_a1;
    (void)unused_a3;

    gArenaWork_0322 = BhTerrainTable_PtrToAddr(tile_map);

    for (row = 0; row < BH_TC_GRID_DIM; row++) {
        s32 tile_z = (s32)origin_z + row;

        for (col = 0; col < BH_TC_GRID_DIM; col++) {
            s32 tile_x = (s32)origin_x + col;
            u16 map_idx = (u16)((tile_x + (tile_z << 8)) & 0xFFFF);
            const u16 *tile_ptr = &tile_map[map_idx];
            u8 neighbor_heights[5];
            u8 base_rgb[3];
            u8 lit_rgb[3];
            u8 sky_mode;
            u8 fade_timer;
            s32 ring_z;
            s32 ring_x;

            neighbor_heights[0] = (u8)(tile_ptr[-BH_TC_MAP_STRIDE] & BH_TC_TILE_HEIGHT_MASK);
            neighbor_heights[1] = (u8)(tile_ptr[-1] & BH_TC_TILE_HEIGHT_MASK);
            neighbor_heights[2] = (u8)(tile_ptr[0] & BH_TC_TILE_HEIGHT_MASK);
            neighbor_heights[3] = (u8)(tile_ptr[1] & BH_TC_TILE_HEIGHT_MASK);
            neighbor_heights[4] = (u8)(tile_ptr[BH_TC_MAP_STRIDE] & BH_TC_TILE_HEIGHT_MASK);

            TerrainCollision_109((u8)tile_z, (u8)tile_x, base_rgb);

            sky_mode = gArenaWork_0331;
            if (sky_mode == BH_TC_SKY_MODE_HALF) {
                s16 light_param = (s16)(*base_light_ptr);
                s32 ch;

                for (ch = 0; ch < 3; ch++) {
                    base_rgb[ch] = (u8)TerrainCollision_099((s32)base_rgb[ch] / 2, base_rgb[ch], light_param, BH_TC_SKY_HALF_PARAM);
                }
            }
            if (sky_mode == BH_TC_SKY_MODE_DARK) {
                s16 light_param = (s16)(*base_light_ptr);
                s32 ch;

                for (ch = 0; ch < 3; ch++) {
                    base_rgb[ch] = (u8)TerrainCollision_099(0, (u8)((s32)base_rgb[ch] / 2), light_param, BH_TC_SKY_DARK_PARAM);
                }
            }
            if (sky_mode == BH_TC_SKY_MODE_BLACK) {
                base_rgb[0] = 0U;
                base_rgb[1] = 0U;
                base_rgb[2] = 0U;
            }

            fade_timer = *fade_timer_ptr;
            if (fade_timer != 0U) {
                f64 cos_norm;
                f32 blend;
                s32 ch;

                if (fade_timer >= BH_TC_FADE_STAGE_THRESHOLD) {
                    u16 angle = (u16)(u32)(((f32)(s16)(fade_timer - BH_TC_FADE_STAGE2_BASE) / BH_TC_FADE_STAGE2_STEPS) *
                                           BH_TC_TRIG_HALF_SCALE_F);

                    cos_norm = (f64)(f32)coss(angle) / BH_TC_TRIG_HALF_SCALE_D;
                    blend = (f32)((1.0 - cos_norm) / BH_TC_FADE_BLEND_HALF);
                } else {
                    u16 angle = (u16)(u32)(((f32)(s16)fade_timer / BH_TC_FADE_STAGE1_STEPS) *
                                           BH_TC_TRIG_HALF_SCALE_F);

                    cos_norm = (f64)(f32)coss(angle) / BH_TC_TRIG_HALF_SCALE_D;
                    blend = (f32)((cos_norm + 1.0) / BH_TC_FADE_BLEND_HALF);
                }

                for (ch = 0; ch < 3; ch++) {
                    if (gGameData_0172 != 0U) {
                        base_rgb[ch] = (u8)(u32)((((f32)base_rgb[ch] * blend) / BH_TC_FADE_HALF_F) + (f32)((s32)base_rgb[ch] >> 1));
                    } else {
                        base_rgb[ch] = (u8)(u32)(((f64)((f32)base_rgb[ch] * blend) * BH_TC_FADE_THREE_QUARTER) + (f64)((s32)base_rgb[ch] >> 2));
                    }
                }
            }

            if (gGameData_0175 != 0U) {
                base_rgb[0] = BH_TC_LIGHT_MAX_BYTE;
                base_rgb[1] = BH_TC_LIGHT_MAX_BYTE;
                base_rgb[2] = BH_TC_LIGHT_MAX_BYTE;
            }

            TerrainCollision_114(neighbor_heights, base_rgb, lit_rgb);

            ring_z = (s32)(u16)(((s32)ring->ring_row + row) % BH_TC_GRID_DIM);
            ring_x = (s32)(u16)(((s32)ring->ring_col + col) % BH_TC_GRID_DIM);
            ring->cells[ring_z][ring_x].r = lit_rgb[0];
            ring->cells[ring_z][ring_x].g = lit_rgb[1];
            ring->cells[ring_z][ring_x].b = lit_rgb[2];
        }
    }

    for (row = 0; row < BH_TC_GRID_DIM; row++) {
        for (col = 0; col < BH_TC_GRID_DIM; col++) {
            s32 sparkle_idx;

            for (sparkle_idx = 0; sparkle_idx < BH_TC_SPARKLE_COUNT; sparkle_idx++) {
                u8 sx = sparkles[sparkle_idx].tile_x;

                if (((s32)origin_x + col) == (s32)sx) {
                    u8 sz = sparkles[sparkle_idx].tile_z;

                    if (((s32)origin_z + row) == (s32)sz) {
                        s32 tint = ((s32)sz * (s32)sx) % BH_TC_SPARKLE_MOD;
                        s8 r_val = (s8)(tint + BH_TC_SPARKLE_R_BIAS);
                        s8 g_val = (s8)(tint - BH_TC_SPARKLE_G_BIAS);
                        s8 b_val = (s8)(tint - BH_TC_SPARKLE_B_BIAS);

                        ring->cells[row][col].r = (r_val < 0) ? 0U : (u8)r_val;
                        ring->cells[row][col].g = (g_val < 0) ? 0U : (u8)g_val;
                        ring->cells[row][col].b = (b_val < 0) ? 0U : (u8)b_val;
                    }
                }
            }
        }
    }
}
