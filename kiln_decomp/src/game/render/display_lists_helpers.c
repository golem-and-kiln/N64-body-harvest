/* Player tile proximity checks, render buffer clears, sky backdrop palette management, and display list setup commands. */
#include "game_api.h"
#include "render/display_lists_helpers.h"

STATIC_ASSERT(sizeof(BhRenderQuadHalfword) == 8, "BhRenderQuadHalfword must be 8 bytes");
STATIC_ASSERT(sizeof(BhRenderQuadWord) == 16, "BhRenderQuadWord must be 16 bytes");
STATIC_ASSERT(sizeof(BhSkyRgbColor) == 4, "BhSkyRgbColor must be 4 bytes");
STATIC_ASSERT(sizeof(BhRenderGfxCmd) == 8, "BhRenderGfxCmd must be 8 bytes");

/* Converts a 32-bit virtual address integer into a pointer without plain casts. */
static void *Render_AddrToPtr(u32 addr) {
    BhRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the absolute value of a signed 32-bit integer. */
static s32 Render_AbsS32(s32 value) {
    return (value >= 0) ? value : -value;
}

/* Zeroes a contiguous range of 8-byte quad-halfword render records. */
static void Render_ClearHalfwordRange(void *start_raw, void *end_raw) {
    BhRenderQuadHalfword *cursor = start_raw;
    BhRenderQuadHalfword *end = end_raw;

    do {
        cursor->h1 = 0;
        cursor->h2 = 0;
        cursor->h3 = 0;
        cursor->h0 = 0;
        cursor++;
    } while (cursor != end);
}

/* Unpacks a 16-bit RGBA5551 color into 8-bit RGB channels. */
static void Render_UnpackRgba5551ToRgb8(u16 color, BhSkyRgbColor *out_rgb) {
    out_rgb->r = (u8)((color & BH_RGBA5551_R_MASK) >> BH_RGBA5551_R_TO_U8_SHIFT);
    out_rgb->g = (u8)((color & BH_RGBA5551_G_MASK) >> BH_RGBA5551_G_TO_U8_SHIFT);
    out_rgb->b = (u8)((color & BH_RGBA5551_B_MASK) << BH_RGBA5551_B_TO_U8_SHIFT);
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 Render_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhRenderBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Appends one 8-byte F3DEX display list command to the global display list cursor. */
static void Render_EmitGfxCmd(u32 w0, u32 w1) {
    void *dl_raw = Render_AddrToPtr(gBhState_0023);
    BhRenderGfxCmd *cmd = dl_raw;

    gBhState_0023 += (u32)sizeof(BhRenderGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

s32 Render_Routine_013(s8 tile_x, s8 tile_z, s32 range) {
    void *player_raw = Render_AddrToPtr(gBhState_0019);
    const BhPlayerPosView *player = player_raw;
    s32 max_dist = range & BH_TILE_RANGE_MASK;
    s32 player_tile_x = (s8)(player->pos_x >> BH_TILE_COORD_SHIFT);
    s32 player_tile_z = (s8)(player->pos_z >> BH_TILE_COORD_SHIFT);

    if (Render_AbsS32(player_tile_x - tile_x) < max_dist) {
        if (Render_AbsS32(player_tile_z - tile_z) < max_dist) {
            return 1;
        }
    }
    return 0;
}

void Render_Routine_014(void) {
    Render_ClearHalfwordRange(&gBhState_0151, &gBhState_0152);
}

void Render_Routine_015(void) {
    void *cur_raw = &gBhState_0154;
    void *end_raw = &gBhState_0155;
    BhRenderQuadWord *cursor = cur_raw;
    BhRenderQuadWord *end = end_raw;

    do {
        cursor->w1 = 0;
        cursor->w2 = 0;
        cursor->w3 = 0;
        cursor->w0 = 0;
        cursor++;
    } while (cursor != end);
}

void Render_Routine_016(void) {
    Render_ClearHalfwordRange(&gBhState_0153, &gBhState_0154);
}

void Render_Routine_017(void) {
    void *pal_raw = &gBhState_0148;
    const u16 *palette = pal_raw;
    void *top_raw = &gBhState_0146;
    BhSkyRgbColor *top_rgb = top_raw;
    void *bot_raw = &gBhState_0145;
    BhSkyRgbColor *bot_rgb = bot_raw;

    Render_UnpackRgba5551ToRgb8(palette[gArenaWork_0065], top_rgb);
    Render_UnpackRgba5551ToRgb8(palette[gArenaWork_0066], bot_rgb);
}

void Render_Routine_018(s32 top_color, s32 bottom_color) {
    void *top_raw = &gBhState_0146;
    BhSkyRgbColor *top_rgb = top_raw;
    void *bot_raw = &gBhState_0145;
    BhSkyRgbColor *bot_rgb = bot_raw;

    Render_UnpackRgba5551ToRgb8((u16)top_color, top_rgb);
    Render_UnpackRgba5551ToRgb8((u16)bottom_color, bot_rgb);
}

void Render_Routine_019(u8 color_idx, u8 *out_r, u8 *out_g, u8 *out_b) {
    void *cmap_raw = &gArenaWork_0067;
    const u16 *sky_cmap = cmap_raw;
    u16 color;

    if ((gBhState_0004 == BH_SKY_OVERRIDE_ERA) && (Render_TestBitmaskPair(0, BH_SKY_OVERRIDE_BIT) == 0)) {
        *out_r = BH_SKY_OVERRIDE_R;
        *out_g = BH_SKY_OVERRIDE_G;
        *out_b = BH_SKY_OVERRIDE_B;
        return;
    }

    color = sky_cmap[color_idx];
    *out_r = (u8)((color & BH_RGBA5551_R_MASK) >> BH_RGBA5551_R_SHIFT);
    *out_g = (u8)((color & BH_RGBA5551_G_MASK) >> BH_RGBA5551_G_SHIFT);
    *out_b = (u8)((color & BH_RGBA5551_B_MASK) >> BH_RGBA5551_B_SHIFT);
}

void Render_Routine_020(void) {
    void *src_cmap_raw = &gArenaWork_0067;
    const u16 *src_cmap = src_cmap_raw;
    void *work_pal_raw = &gArenaWork_0068;
    u16 *work_pal = work_pal_raw;
    void *active_pal_raw = &gBhState_0148;
    u16 *active_pal = active_pal_raw;
    s32 idx;

    if (gBhState_0004 == BH_SKY_OVERRIDE_ERA) {
        for (idx = 0; idx < BH_SKY_PALETTE_COLORS; idx++) {
            u8 r;
            u8 g;
            u8 b;
            u16 packed;

            Render_Routine_019((u8)idx, &r, &g, &b);
            packed = (u16)(((u32)r << BH_RGBA5551_R_SHIFT) |
                           ((u32)g << BH_RGBA5551_G_SHIFT) |
                           ((u32)b << BH_RGBA5551_B_SHIFT));
            work_pal[idx] = packed;
            active_pal[idx] = packed;
        }
    } else {
        for (idx = 0; idx < BH_SKY_PALETTE_COLORS; idx++) {
            u16 color = src_cmap[idx];

            work_pal[idx] = color;
            active_pal[idx] = color;
        }
    }

    Render_Routine_017();
    Render_Routine_021();
}

void Render_Routine_021(void) {
    gBhConst_0033 = 1U;
}

void Render_Routine_022(void) {
    void *work_pal_raw = &gArenaWork_0068;
    const u16 *work_pal = work_pal_raw;
    void *active_pal_raw = &gBhState_0148;
    u16 *active_pal = active_pal_raw;
    s32 idx;

    if (gBhConst_0033 != 0U) {
        for (idx = 0; idx < BH_SKY_PALETTE_COLORS; idx++) {
            active_pal[idx] = work_pal[idx];
        }
        gBhConst_0033 = 0U;
    }
}

void Render_Routine_023(void) {
    Render_EmitGfxCmd(BH_GFX_SP_MOVEWORD_SEG_HI, (u32)gBhState_0263 & BH_K0_TO_PHYS_MASK);
}

void Render_Routine_024(void) {
    Render_EmitGfxCmd(BH_GFX_SP_MOVEMEM_VP_HI, gBhState_0264 + BH_RDRAM_KSEG0_BASE);
    Render_EmitGfxCmd(BH_GFX_SP_CLEAR_GEOM_HI, BH_GFX_SP_CLEAR_GEOM_ALL);
    Render_EmitGfxCmd(BH_GFX_SP_SET_GEOM_HI, BH_GFX_SP_SET_GEOM_DEFAULT);
}
