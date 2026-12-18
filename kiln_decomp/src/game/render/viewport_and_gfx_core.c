/* Display list frame sync/completion, fullscreen quad & fade overlays, rainbow text color cycling, and terrain surface lookup. */
#include "game_api.h"
#include "render/viewport_and_gfx_core.h"

STATIC_ASSERT(sizeof(BhViewportCmd) == 8, "BhViewportCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhViewportVtx) == 16, "BhViewportVtx must be 16 bytes");

static void *BhViewport_ResolveAddr(u32 addr) {
    BhViewportAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 BhViewport_ExtractAddr(void *ptr) {
    BhViewportAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

static u32 BhViewport_K0PhysAddr(void *ptr) {
    return BhViewport_ExtractAddr(ptr) & BH_VP_K0_PHYS_MASK;
}

static void *BhViewport_PackIntArg(s32 value) {
    BhViewportAddrConv conv = { 0 };

    conv.addr = (uintptr_t)value;
    return conv.ptr;
}

static u8 *BhViewport_TextArg(void *str) {
    return str;
}

static void BhViewport_EmitCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhViewport_ResolveAddr(gBhState_0023);
    BhViewportCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhViewportCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

static void BhViewport_DrawFadeAndAudio(void) {
    u8 fade_alpha = (u8)(gBhState_0139 & BH_VP_FADE_ALPHA_MAX);

    Render_Routine_034(gBhState_0142, gBhState_0143, gBhState_0144, fade_alpha);
    Audio_Routine_068((BH_VP_FADE_ALPHA_MAX - gBhState_0139) << BH_VP_FADE_AUDIO_VOL_SHIFT);
}

void BhDisplay_FinishFrameList(void) {
    BhViewport_EmitCmd(BH_VP_GFX_DP_FULLSYNC, 0U);
    BhViewport_EmitCmd(BH_VP_GFX_SP_ENDDL, 0U);
    osSendMesg(&gBhState_0317, &gBhConst_0035, BH_VP_MESG_BLOCK);
}

void Render_Routine_028(void) {
    osRecvMesg(&gBhState_0319, &gBhState_0302, BH_VP_MESG_BLOCK);
    Core_Routine_054(gBhState_0160);
    Render_Routine_024();
    Render_Routine_025();
}

void Render_Routine_029(s16 width, s16 height, s8 red, s8 green, u8 blue) {
    void *vtx_raw = BhViewport_ResolveAddr(gBhState_0040);
    BhViewportVtx *vtx = vtx_raw;
    void *tc_raw = &gBhConst_0031;
    const s16 *tc_base_ptr = tc_raw;
    s16 tc_base = *tc_base_ptr;
    s16 x_min = (s16)((-(s32)width) / 2);
    s16 x_max = (s16)((s32)width / 2);
    s16 y_min = (s16)((-(s32)height) / 2);
    s16 y_max = (s16)((s32)height / 2);
    s16 tc_min = (s16)(tc_base + BH_VP_QUAD_TC_MIN_OFFSET);
    s16 tc_max = (s16)(tc_base + BH_VP_QUAD_TC_MAX_OFFSET);
    BhViewportQuadCorner corners[BH_VP_QUAD_VTX_COUNT];
    s32 idx;

    corners[0].x = x_min;
    corners[0].y = y_min;
    corners[0].s = tc_min;
    corners[0].t = tc_min;

    corners[1].x = x_max;
    corners[1].y = y_min;
    corners[1].s = tc_max;
    corners[1].t = tc_min;

    corners[2].x = x_min;
    corners[2].y = y_max;
    corners[2].s = tc_min;
    corners[2].t = tc_max;

    corners[3].x = x_max;
    corners[3].y = y_max;
    corners[3].s = tc_max;
    corners[3].t = tc_max;

    for (idx = 0; idx < BH_VP_QUAD_VTX_COUNT; idx++) {
        vtx[idx].x = corners[idx].x;
        vtx[idx].y = corners[idx].y;
        vtx[idx].z = 0;
        vtx[idx].flag = 0U;
        vtx[idx].s = corners[idx].s;
        vtx[idx].t = corners[idx].t;
        vtx[idx].r = (u8)red;
        vtx[idx].g = (u8)green;
        vtx[idx].b = blue;
        vtx[idx].a = BH_VP_QUAD_ALPHA_OPAQUE;
    }

    BhViewport_EmitCmd(BH_VP_GFX_SP_VTX_4, gBhState_0040 - BH_VP_KSEG0_BASE);
    BhViewport_EmitCmd(BH_VP_GFX_SP_2TRIS, BH_VP_GFX_SP_2TRIS_IDX);
    gBhState_0040 += (u32)(sizeof(BhViewportVtx) * BH_VP_QUAD_VTX_COUNT);
}

void Render_Routine_030(s16 pos_x, s16 pos_y, u16 scale_x, u16 scale_y, u8 alpha) {
    void *def_pos_raw = &gBhConst_0037;
    const Vec3s *def_pos = def_pos_raw;
    void *def_scale_raw = &gBhConst_0038;
    const Vec3s *def_scale = def_scale_raw;
    Vec3s pos = *def_pos;
    Vec3s scale = *def_scale;
    u32 prim_color;

    pos.x = pos_x;
    pos.y = pos_y;
    scale.x = (s16)scale_x;
    scale.y = (s16)scale_y;

    guOrtho(BhViewport_ResolveAddr((u32)gBhState_0024),
            0.0f, BH_VP_OVERLAY_SCREEN_W, BH_VP_OVERLAY_SCREEN_H, 0.0f,
            BH_VP_OVERLAY_NEAR_Z, BH_VP_OVERLAY_FAR_Z, 1.0f);
    BhViewport_EmitCmd(BH_VP_GFX_SP_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_VP_K0_PHYS_MASK);
    gBhState_0024 += BH_VP_MTX_SIZE_BYTES;

    BhViewport_EmitCmd(BH_VP_GFX_SP_CLEAR_GEOM, BH_VP_GFX_GEOM_OVERLAY);
    BhViewport_EmitCmd(BH_VP_GFX_DP_PIPESYNC, 0U);
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETCYCLE, 0U);
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETOTHERMODE_H, 0U);
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETCOMBINE_HI, BH_VP_GFX_DP_COMB_PRIM_LO);

    prim_color = (((u32)alpha * 2U) & 0xFFU) | BH_VP_OVERLAY_PRIM_RGB;
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETPRIMCOLOR, prim_color);
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETOTHERMODE_L, BH_VP_GFX_MODE_XLU_SURF);
    BhViewport_EmitCmd(BH_VP_GFX_DP_PIPESYNC, 0U);

    Render_Routine_003(&pos.x, NULL, &scale.x, BhViewport_ResolveAddr((u32)gBhState_0024));
    BhViewport_EmitCmd(BH_VP_GFX_SP_MTX_MV_LOAD, (u32)gBhState_0024 & BH_VP_K0_PHYS_MASK);
    gBhState_0024 += BH_VP_MTX_SIZE_BYTES;

    Render_Routine_029(BH_VP_OVERLAY_QUAD_W, BH_VP_OVERLAY_QUAD_H,
                       BH_VP_OVERLAY_SHADE_RGB, BH_VP_OVERLAY_SHADE_RGB, BH_VP_OVERLAY_SHADE_RGB);
    BhViewport_EmitCmd(BH_VP_GFX_DP_PIPESYNC, 0U);
}

void Render_Routine_031(u8 red, u8 green, u8 blue) {
    Render_Routine_028();
    Render_Routine_026(red, green, blue, 0, gBhState_0309 - 1);
    BhDisplay_FinishFrameList();
}

void BhDisplay_ClearDefaultTask(void) {
    Render_Routine_031(0U, 0U, 0U);
}

u8 Render_Routine_032(s16 x, s16 y) {
    void *grid_raw = BhViewport_ResolveAddr((u32)gBhState_0018);
    const u16 *tile_grid = grid_raw;
    void *sector_raw = &gArenaWork_0090;
    const u8 *sector_grid = sector_raw;
    void *lut_raw = &gBhConst_0167;
    const u8 *surface_lut = lut_raw;
    s32 fine_row = (s32)y >> BH_VP_TILE_COORD_SHIFT;
    s32 fine_col = (s32)x >> BH_VP_TILE_COORD_SHIFT;
    u16 tile = tile_grid[(fine_row * BH_VP_TILE_GRID_STRIDE) + fine_col];
    s32 sector_row;
    s32 sector_col;
    u32 sector_palette;
    s32 era_palette_row;
    u32 surface_nibble;

    if ((tile >> BH_VP_TILE_VOID_SHIFT) != 0U) {
        return 0U;
    }

    sector_row = (s32)y >> BH_VP_SECTOR_COORD_SHIFT;
    sector_col = (s32)x >> BH_VP_SECTOR_COORD_SHIFT;
    sector_palette = (u32)sector_grid[(sector_row * BH_VP_SECTOR_GRID_STRIDE) + sector_col] & BH_VP_SECTOR_PALETTE_MASK;
    era_palette_row = ((s32)sector_palette + (gBhState_0004 * BH_VP_ERA_PALETTE_STRIDE)) - BH_VP_ERA_PALETTE_STRIDE;
    surface_nibble = ((u32)tile >> BH_VP_TILE_SURFACE_SHIFT) & BH_VP_TILE_SURFACE_MASK;

    return surface_lut[((u32)era_palette_row << BH_VP_SURFACE_LUT_SHIFT) | surface_nibble];
}

void Render_Routine_033(void) {
    s32 next_phase = (s32)gBhConst_0039 + BH_VP_RAINBOW_STEP;
    s32 cycle;
    u8 *fmt = BhViewport_TextArg("%C");

    if (next_phase >= BH_VP_RAINBOW_PERIOD) {
        next_phase = 0;
    }
    cycle = next_phase % BH_VP_RAINBOW_PERIOD;
    gBhConst_0039 = (u32)next_phase;

    if (cycle < BH_VP_RAINBOW_SEG_1) {
        Render_Routine_057(fmt,
                           BhViewport_PackIntArg(BH_VP_RAINBOW_PEAK_1 - next_phase),
                           next_phase + BH_VP_RAINBOW_BASE_MIN,
                           BhViewport_PackIntArg(BH_VP_RAINBOW_BASE_MIN));
    } else if (cycle < BH_VP_RAINBOW_SEG_2) {
        Render_Routine_057(fmt,
                           BhViewport_PackIntArg(BH_VP_RAINBOW_BASE_MIN),
                           BH_VP_RAINBOW_PEAK_2 - next_phase,
                           BhViewport_PackIntArg(next_phase + BH_VP_RAINBOW_OFFSET_2));
    } else {
        Render_Routine_057(fmt,
                           BhViewport_PackIntArg(next_phase - BH_VP_RAINBOW_OFFSET_3),
                           BH_VP_RAINBOW_BASE_MIN,
                           BhViewport_PackIntArg(BH_VP_RAINBOW_PEAK_3 - next_phase));
    }
}

void Render_Routine_034(u8 red, u8 green, u8 blue, u8 alpha) {
    u32 rgba = ((u32)red << 24) | ((u32)green << 16) | ((u32)blue << 8) | (u32)alpha;

    guOrtho(BhViewport_ResolveAddr((u32)gBhState_0024),
            BH_VP_FADE_ORTHO_MIN, BH_VP_FADE_ORTHO_MAX,
            BH_VP_FADE_ORTHO_MIN, BH_VP_FADE_ORTHO_MAX,
            BH_VP_FADE_ORTHO_NEAR, BH_VP_FADE_ORTHO_FAR, 1.0f);
    BhViewport_EmitCmd(BH_VP_GFX_SP_MTX_PROJ_PUSH, (u32)gBhState_0024 & BH_VP_K0_PHYS_MASK);
    gBhState_0024 += BH_VP_MTX_SIZE_BYTES;

    guLookAt(BhViewport_ResolveAddr((u32)gBhState_0024),
             0.0f, 0.0f, 1.0f,
             0.0f, 0.0f, 0.0f,
             0.0f, 1.0f, 0.0f);
    BhViewport_EmitCmd(BH_VP_GFX_SP_MTX_MV_PUSH, (u32)gBhState_0024 & BH_VP_K0_PHYS_MASK);
    gBhState_0024 += BH_VP_MTX_SIZE_BYTES;

    BhViewport_EmitCmd(BH_VP_GFX_DP_PIPESYNC, 0U);
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETOTHERMODE_L, BH_VP_GFX_MODE_XLU_SURF);
    BhViewport_EmitCmd(BH_VP_GFX_SP_CLEAR_GEOM, BH_VP_GFX_GEOM_FADE);
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETCOMBINE_HI, BH_VP_GFX_DP_COMB_PRIM_LO);
    BhViewport_EmitCmd(BH_VP_GFX_DP_SETPRIMCOLOR, rgba);
    BhViewport_EmitCmd(BH_VP_GFX_SP_TEXTURE, BH_VP_GFX_TEX_SCALE_HALF);
    BhViewport_EmitCmd(BH_VP_GFX_SP_VTX_4, BhViewport_K0PhysAddr(&gBhConst_0040));
    BhViewport_EmitCmd(BH_VP_GFX_SP_1TRI, BH_VP_GFX_SP_1TRI_0_2_1);
    BhViewport_EmitCmd(BH_VP_GFX_SP_1TRI, BH_VP_GFX_SP_1TRI_1_2_3);
    BhViewport_EmitCmd(BH_VP_GFX_SP_POPMTX, BH_VP_GFX_POPMTX_PROJ);
    BhViewport_EmitCmd(BH_VP_GFX_SP_POPMTX, BH_VP_GFX_POPMTX_MODELVIEW);
}

void Render_Routine_035(u8 red, u8 green, u8 blue, s32 unused_mode) {
    (void)unused_mode;
    gBhState_0141 = 1;
    gBhState_0142 = red;
    gBhState_0143 = green;
    gBhState_0144 = blue;
    gBhState_0140 = BH_VP_FADE_STEP_RATE;
}

s32 Render_Routine_036(void) {
    if (gBhState_0141 != 0) {
        s32 next_alpha = gBhState_0139 + gBhState_0140;

        gBhState_0139 = next_alpha;
        if (next_alpha >= BH_VP_FADE_ALPHA_LIMIT) {
            gBhState_0139 = BH_VP_FADE_ALPHA_MAX;
            gBhState_0141 = 0;
            return 1;
        }
    }

    return 0;
}

void Render_Routine_037(void) {
    if (gBhState_0141 != 0) {
        BhViewport_DrawFadeAndAudio();
        return;
    }

    if (gBhState_0139 != 0) {
        BhViewport_DrawFadeAndAudio();
        gBhState_0139 -= gBhState_0140;
        if (gBhState_0139 <= 0) {
            gBhState_0139 = 0;
        }
    }
}
