/* Radar minimap terrain texture generation, color-buffer fill commands, and radar triangle marker rendering. */
#include "game_api.h"
#include "world/buildings_and_doors_render.h"

STATIC_ASSERT(sizeof(BhBldRenderGfxCmd) == 0x08, "BhBldRenderGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhBldRenderVtx) == 0x10, "BhBldRenderVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhBldRenderStageBounds) == 0x18, "BhBldRenderStageBounds must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhBldRenderEraStageTable) == 0x90, "BhBldRenderEraStageTable must be 0x90 bytes");

/* Converts a 32-bit guest virtual address into a host pointer without casts. */
static void *BhBldRender_AddrToPtr(u32 addr) {
    BhBldRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Appends one 8-byte display-list command to gBhState_0023. */
static void BhBldRender_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhBldRender_AddrToPtr(gBhState_0023);
    BhBldRenderGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhBldRenderGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

void BuildingsAnd_085(void) {
}

s32 BuildingsAnd_086(s32 red, s32 green, s32 blue) {
    u32 r = (u32)red & BH_BLD_RENDER_COLOR_U16_MASK;
    u32 g = (u32)green & BH_BLD_RENDER_COLOR_U16_MASK;
    u32 b = (u32)blue & BH_BLD_RENDER_COLOR_U16_MASK;

    if (r > BH_BLD_RENDER_COLOR_MAX_5BIT) {
        r = BH_BLD_RENDER_COLOR_MAX_5BIT;
    }
    if (g > BH_BLD_RENDER_COLOR_MAX_5BIT) {
        g = BH_BLD_RENDER_COLOR_MAX_5BIT;
    }
    if (b > BH_BLD_RENDER_COLOR_MAX_6BIT) {
        b = BH_BLD_RENDER_COLOR_MAX_6BIT;
    }

    return (s32)(((r << BH_BLD_RENDER_COLOR_R_SHIFT) + (g << BH_BLD_RENDER_COLOR_G_SHIFT) + b) &
                 BH_BLD_RENDER_COLOR_U16_MASK);
}

s16 BuildingsAnd_087(s16 tile_x, s16 tile_z, u16 base_height) {
    void *grid_raw = BhBldRender_AddrToPtr((u32)gBhState_0018);
    const u16 *tile_grid = grid_raw;
    s32 dist_sq = ((s32)tile_x * (s32)tile_x) + ((s32)tile_z * (s32)tile_z);
    s32 dist = (s32)sqrtf((f32)dist_sq);

    if (dist < BH_BLD_RENDER_SLOPE_MIN_DIST) {
        return 0;
    }

    {
        f32 fx = (f32)tile_x;
        f32 fz = (f32)tile_z;
        f32 step_scale = (f32)(BH_BLD_RENDER_SLOPE_STEP_SCALE / (f64)dist);
        s16 sample_x = (s16)(s32)(fx + (fx * step_scale));
        s16 sample_z = (s16)(s32)(fz + (fz * step_scale));
        u16 sample_tile;

        if (sample_x < BH_BLD_RENDER_GRID_MIN) {
            sample_x = BH_BLD_RENDER_GRID_MIN;
        }
        if (sample_z < BH_BLD_RENDER_GRID_MIN) {
            sample_z = BH_BLD_RENDER_GRID_MIN;
        }
        if (sample_x > BH_BLD_RENDER_GRID_MAX) {
            sample_x = BH_BLD_RENDER_GRID_MAX;
        }
        if (sample_z > BH_BLD_RENDER_GRID_MAX) {
            sample_z = BH_BLD_RENDER_GRID_MAX;
        }

        sample_tile = tile_grid[((s32)sample_z << BH_BLD_RENDER_TILE_ROW_SHIFT) + (s32)sample_x];
        return (s16)((s32)(sample_tile & BH_BLD_RENDER_TILE_HEIGHT_MASK) - (s32)base_height);
    }
}

void BuildingsAnd_088(s32 img_addr, s32 red, s32 green, s32 blue) {
    u32 packed_rgb5551 = (((u32)red << 8) & BH_BLD_RENDER_RGBA5551_R_MASK) |
                         (((u32)(green * 8)) & BH_BLD_RENDER_RGBA5551_G_MASK) |
                         ((u32)(blue >> 2) & BH_BLD_RENDER_RGBA5551_B_MASK) |
                         BH_BLD_RENDER_RGBA5551_ALPHA_BIT;
    u32 fill_rect_w0 = BH_BLD_RENDER_GFX_FILLRECT_W0 |
                       (((u32)(gBhState_0308 - 1) & BH_BLD_RENDER_GFX_FILLRECT_COORD_MASK) <<
                        BH_BLD_RENDER_GFX_FILLRECT_XH_SHIFT) |
                       (((u32)(gBhState_0309 - 1) & BH_BLD_RENDER_GFX_FILLRECT_COORD_MASK) <<
                        BH_BLD_RENDER_GFX_FILLRECT_YH_SHIFT);

    BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_RDPPIPESYNC_W0, 0U);
    BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_SETOTHERMODE_CYC_W0, BH_BLD_RENDER_GFX_CYC_FILL_W1);
    BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_SETCIMG_320_16B_W0, (u32)img_addr & BH_BLD_RENDER_PHYS_ADDR_MASK);
    BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_SETFILLCOLOR_W0, (packed_rgb5551 << 16) | packed_rgb5551);
    BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_RDPPIPESYNC_W0, 0U);
    BhBldRender_EmitGfxCmd(fill_rect_w0, 0U);
    BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_SETOTHERMODE_CYC_W0, 0U);
    BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_RDPPIPESYNC_W0, 0U);
}

void BuildingsAnd_089(s16 world_x, s16 world_z, s32 color_r, s32 color_g, u8 color_b) {
    u8 r = (u8)((u32)color_r & 0xFFU);
    u8 g = (u8)((u32)color_g & 0xFFU);
    void *sector_raw = &gArenaWork_0089;
    const u8 *sector_map = sector_raw;
    s32 sector_x = ((world_x >> BH_BLD_RENDER_WORLD_TO_TILE_SHIFT) + BH_BLD_RENDER_GRID_BIAS) >>
                   BH_BLD_RENDER_SECTOR_SHIFT;
    s32 sector_z = ((world_z >> BH_BLD_RENDER_WORLD_TO_TILE_SHIFT) + BH_BLD_RENDER_GRID_BIAS) >>
                   BH_BLD_RENDER_SECTOR_SHIFT;

    if (((color_b == r) && (g == 0U)) ||
        ((sector_map[(sector_z << BH_BLD_RENDER_SECTOR_ROW_SHIFT) + sector_x] &
          BH_BLD_RENDER_SECTOR_REVEAL_MASK) != 0U)) {
        u32 vtx_addr = gBhState_0040;
        void *vtx_raw = BhBldRender_AddrToPtr(vtx_addr);
        BhBldRenderVtx *vtx = vtx_raw;
        s32 base_x = world_x >> BH_BLD_RENDER_MARKER_POS_SHIFT;
        s32 base_y = (BH_BLD_RENDER_MARKER_Z_BIAS - (s32)world_z) >> BH_BLD_RENDER_MARKER_POS_SHIFT;
        s16 top_y = (s16)(base_y - BH_BLD_RENDER_MARKER_HEIGHT);
        u32 i;

        gBhState_0040 += (u32)(BH_BLD_RENDER_MARKER_VTX_COUNT * sizeof(BhBldRenderVtx));

        vtx[0].x = (s16)(base_x - BH_BLD_RENDER_MARKER_HALF_WIDTH);
        vtx[0].y = top_y;
        vtx[0].s = BH_BLD_RENDER_MARKER_TEX_MAX;
        vtx[0].t = BH_BLD_RENDER_MARKER_TEX_MAX;

        vtx[1].x = (s16)(base_x + BH_BLD_RENDER_MARKER_HALF_WIDTH);
        vtx[1].y = top_y;
        vtx[1].s = BH_BLD_RENDER_MARKER_TEX_MAX;
        vtx[1].t = 0;

        vtx[2].x = (s16)base_x;
        vtx[2].y = (s16)base_y;
        vtx[2].s = 0;
        vtx[2].t = BH_BLD_RENDER_MARKER_TEX_MAX;

        for (i = 0U; i < BH_BLD_RENDER_MARKER_VTX_COUNT; i++) {
            vtx[i].z = 0;
            vtx[i].flag = 0U;
            vtx[i].r = r;
            vtx[i].g = g;
            vtx[i].b = color_b;
            vtx[i].a = (u8)BH_BLD_RENDER_MARKER_ALPHA;
        }

        BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_VTX_TRI_W0, vtx_addr & BH_BLD_RENDER_PHYS_ADDR_MASK);
        BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_TRI1_W0, BH_BLD_RENDER_GFX_TRI1_012_W1);
        BhBldRender_EmitGfxCmd(BH_BLD_RENDER_GFX_RDPPIPESYNC_W0, 0U);
    }
}

s32 BuildingsAnd_090(void) {
    void *map_raw = BhBldRender_AddrToPtr(gBhState_0328);
    u16 *out_pixel = map_raw;
    void *grid_raw = BhBldRender_AddrToPtr((u32)gBhState_0018);
    const u16 *tile_grid = grid_raw;
    void *sector_raw = &gArenaWork_0089;
    const u8 *sector_map = sector_raw;
    void *era_raw = &gGameData_0370;
    const BhBldRenderEraStageTable *era_tables = era_raw;
    s16 tile_x = BH_BLD_RENDER_GRID_MIN;
    s16 tile_z = BH_BLD_RENDER_GRID_MIN;
    s32 water_level = (s32)(((u32)(gArenaWork_0009 >> BH_BLD_RENDER_WATER_LVL_SHIFT)) &
                            BH_BLD_RENDER_COLOR_U16_MASK);
    s32 sib_min_x = 0;
    s32 sib_max_x = 0;
    s32 sib_min_z = 0;
    s32 sib_max_z = 0;
    s32 remaining;

    if (gBhState_0004 == BH_BLD_RENDER_ERA_SIBERIA) {
        const BhBldRenderStageBounds *bounds =
            &era_tables[BH_BLD_RENDER_SIBERIA_ERA_IDX].stages[BH_BLD_RENDER_SIBERIA_STAGE_IDX];

        sib_min_x = bounds->min_x >> BH_BLD_RENDER_WORLD_TO_TILE_SHIFT;
        sib_max_x = bounds->max_x >> BH_BLD_RENDER_WORLD_TO_TILE_SHIFT;
        sib_min_z = bounds->min_z >> BH_BLD_RENDER_WORLD_TO_TILE_SHIFT;
        sib_max_z = bounds->max_z >> BH_BLD_RENDER_WORLD_TO_TILE_SHIFT;
    }

    for (remaining = BH_BLD_RENDER_MAP_PIXEL_COUNT; remaining > 0; remaining--) {
        u16 tile;
        u16 pixel_color;
        s32 sector_idx;

        if (gBhState_0004 == BH_BLD_RENDER_ERA_SIBERIA) {
            water_level = BH_BLD_RENDER_SIBERIA_WATER_DEFAULT;
            if ((tile_x >= sib_min_x) && (tile_x < sib_max_x) &&
                (tile_z >= sib_min_z) && (tile_z < sib_max_z)) {
                water_level = BH_BLD_RENDER_SIBERIA_WATER_BASIN;
            }
        }

        tile = tile_grid[((s32)tile_z << BH_BLD_RENDER_TILE_ROW_SHIFT) + (s32)tile_x];
        sector_idx = (((tile_z + BH_BLD_RENDER_GRID_BIAS) >> BH_BLD_RENDER_SECTOR_SHIFT) <<
                      BH_BLD_RENDER_SECTOR_ROW_SHIFT) +
                     ((tile_x + BH_BLD_RENDER_GRID_BIAS) >> BH_BLD_RENDER_SECTOR_SHIFT);

        if ((tile & BH_BLD_RENDER_TILE_ROAD_BIT) != 0U) {
            if ((sector_map[sector_idx] & BH_BLD_RENDER_SECTOR_REVEAL_MASK) != 0U) {
                pixel_color = BH_BLD_RENDER_COLOR_ROAD_REVEALED;
            } else {
                pixel_color = 0U;
            }
        } else {
            s16 height = (s16)(tile & BH_BLD_RENDER_TILE_HEIGHT_MASK);

            if (height < water_level) {
                u32 rand_val = (u32)Core_Routine_037();
                f64 noise_num = (f64)(rand_val & 0xFFU) + BH_BLD_RENDER_WATER_NOISE_BIAS;
                f64 noise_den = (f64)((rand_val >> 8) & 0xFFU) + BH_BLD_RENDER_WATER_NOISE_BIAS;
                f32 aspect_noise = (f32)(noise_num / noise_den);
                u32 dist_sq = (u32)((f32)(tile_x * tile_x) * aspect_noise) +
                              (u32)((f32)(tile_z * tile_z) * aspect_noise);
                s16 shade;
                s32 rg_chan;
                s32 b_chan;

                if (dist_sq < BH_BLD_RENDER_WATER_CLOSE_DIST_SQ) {
                    shade = BH_BLD_RENDER_WATER_MAX_SHADE;
                } else {
                    shade = (s16)(s32)(BH_BLD_RENDER_WATER_SHADE_NUM / (f64)dist_sq);
                }
                if (shade > BH_BLD_RENDER_WATER_MAX_SHADE) {
                    shade = BH_BLD_RENDER_WATER_MAX_SHADE;
                }

                rg_chan = (((shade >> 3) * 0x10) >> 9) & (s32)BH_BLD_RENDER_COLOR_U16_MASK;
                b_chan = ((((shade >> 2) * 0x10) + (shade * 0xF0)) >> 9) &
                         (s32)BH_BLD_RENDER_COLOR_U16_MASK;
                pixel_color = (u16)BuildingsAnd_086(rg_chan, rg_chan, b_chan);
            } else if ((tile >> BH_BLD_RENDER_TILE_BLDG_SHIFT) != 0U) {
                s16 bldg_kind = (s16)((tile >> BH_BLD_RENDER_TILE_BLDG_KIND_SHIFT) &
                                      BH_BLD_RENDER_TILE_BLDG_KIND_MASK);
                u32 is_special = ((tile & BH_BLD_RENDER_TILE_BLDG_FLAG_BIT) != 0U) &&
                                 (((bldg_kind >= BH_BLD_RENDER_BLDG_KIND_RANGE_MIN) &&
                                   (bldg_kind < BH_BLD_RENDER_BLDG_KIND_RANGE_MAX)) ||
                                  (bldg_kind == BH_BLD_RENDER_BLDG_KIND_SPECIAL));

                if ((sector_map[sector_idx] & BH_BLD_RENDER_SECTOR_REVEAL_MASK) != 0U) {
                    pixel_color = (is_special != 0U) ? BH_BLD_RENDER_COLOR_BLDG_SPECIAL
                                                     : BH_BLD_RENDER_COLOR_BLDG_DEFAULT;
                } else {
                    pixel_color = 0U;
                }
            } else {
                u32 rand_val = (u32)Core_Routine_037();
                f64 noise_num = (f64)(rand_val & 0xFFU) + BH_BLD_RENDER_LAND_NOISE_BIAS;
                f64 noise_den = (f64)((rand_val >> 8) & 0xFFU) + BH_BLD_RENDER_LAND_NOISE_BIAS;
                f32 aspect_noise = (f32)(noise_num / noise_den);
                u32 term_x = (u32)(((f32)(tile_x * tile_x) * aspect_noise) +
                                   BH_BLD_RENDER_LAND_DIST_BIAS);
                u32 term_z = (u32)(((f32)(tile_z * tile_z) * aspect_noise) +
                                   BH_BLD_RENDER_LAND_DIST_BIAS);
                s16 base_shade;
                s16 shade;
                s16 fog_val;
                s32 r_chan;
                s32 g_chan;
                s32 b_chan;

                if ((term_x | term_z) != 0U) {
                    base_shade = (s16)(s32)(BH_BLD_RENDER_LAND_SHADE_NUM /
                                            (f64)(term_x + term_z));
                } else {
                    base_shade = BH_BLD_RENDER_LAND_SHADE_MAX;
                }

                shade = (s16)(base_shade + BuildingsAnd_087(tile_x, tile_z, (u16)height));
                if (shade < 0) {
                    shade = 0;
                }

                fog_val = (s16)(sector_map[sector_idx] & BH_BLD_RENDER_SECTOR_REVEAL_MASK);
                r_chan = ((s32)(shade * ((BH_BLD_RENDER_FOG_MAX - fog_val) + (fog_val >> 2))) >> 8) &
                         (s32)BH_BLD_RENDER_COLOR_U16_MASK;
                g_chan = (s32)shade & (s32)BH_BLD_RENDER_COLOR_U16_MASK;
                b_chan = ((s32)(shade * (BH_BLD_RENDER_FOG_MAX - fog_val)) >> 7) &
                         (s32)BH_BLD_RENDER_COLOR_U16_MASK;
                pixel_color = (u16)BuildingsAnd_086(r_chan, g_chan, b_chan);
            }
        }

        tile_x += 1;
        *out_pixel = pixel_color;
        out_pixel++;

        if (((tile_x + BH_BLD_RENDER_GRID_BIAS) & BH_BLD_RENDER_MAP_BLOCK_MASK) == 0) {
            tile_z += 1;
            tile_x -= BH_BLD_RENDER_MAP_BLOCK_DIM;
            if (((tile_z + BH_BLD_RENDER_GRID_BIAS) & BH_BLD_RENDER_MAP_BLOCK_MASK) == 0) {
                tile_x += BH_BLD_RENDER_MAP_BLOCK_DIM;
                tile_z -= BH_BLD_RENDER_MAP_BLOCK_DIM;
                if (tile_x >= BH_BLD_RENDER_GRID_LIMIT) {
                    tile_x = BH_BLD_RENDER_GRID_MIN;
                    tile_z += BH_BLD_RENDER_MAP_BLOCK_DIM;
                }
            }
        }
    }

    return 0;
}
