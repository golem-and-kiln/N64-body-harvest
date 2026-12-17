/* Tiled 2D texture-rectangle rendering, sine-eased interpolation helpers, sky/horizon rendering, and main era/frontend loop control. */
#include "game_api.h"
#include "render/viewport_and_gfx_helpers.h"

STATIC_ASSERT(sizeof(BhViewportGfxCmd) == 8, "BhViewportGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhViewportSkyRgb) == 4, "BhViewportSkyRgb must be 4 bytes");
STATIC_ASSERT(sizeof(BhEraFogColorEntry) == 4, "BhEraFogColorEntry size mismatch");
STATIC_ASSERT(sizeof(BhEraFogRangeEntry) == 4, "BhEraFogRangeEntry size mismatch");
STATIC_ASSERT(offsetof(BhViewportCameraState, horizon_height) == 0x10, "BhViewportCameraState.horizon_height offset mismatch");
STATIC_ASSERT(offsetof(BhFrontendTransitionState, state_40) == 0x40, "BhFrontendTransitionState.state_40 offset mismatch");
STATIC_ASSERT(offsetof(BhPlayerRunStats, score) == 0x30, "BhPlayerRunStats.score offset mismatch");
STATIC_ASSERT(sizeof(BhViewportEraProgress) == 8, "BhViewportEraProgress size mismatch");

/* Converts a 32-bit virtual address integer into an opaque pointer without plain casts. */
static void *Render_AddrToPtr(u32 addr) {
    BhViewportAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Extracts a 32-bit virtual address integer from an opaque pointer without plain casts. */
static u32 Render_PtrToAddr(void *ptr) {
    BhViewportAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 8-byte F3DEX display list command to the global display list cursor. */
static void Render_EmitGfxCmd(u32 w0, u32 w1) {
    void *dl_raw = Render_AddrToPtr(gBhState_0023);
    BhViewportGfxCmd *cmd = dl_raw;

    gBhState_0023 += (u32)sizeof(BhViewportGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Loads a 16-color or 256-color RGBA16 TLUT into TMEM if tlut_data is non-NULL. */
static void Render_LoadTlut(void *tlut_data, s32 bpp) {
    if (tlut_data == NULL) {
        return;
    }

    Render_EmitGfxCmd(BH_GFX_DP_SETOTHERMODE_LUT, BH_GFX_DP_TEXLUT_RGBA16);
    Render_EmitGfxCmd(BH_GFX_DP_SETTIMG_RGBA16_HI, Render_PtrToAddr(tlut_data));
    Render_EmitGfxCmd(BH_GFX_DP_TILESYNC, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_SETTILE_LOAD_HI, BH_GFX_DP_SETTILE_LOAD_TILE7);
    Render_EmitGfxCmd(BH_GFX_DP_LOADSYNC, 0U);
    if (bpp == 8) {
        Render_EmitGfxCmd(BH_GFX_DP_LOADTLUT_HI, BH_GFX_DP_LOADTLUT_256_LO);
    } else {
        Render_EmitGfxCmd(BH_GFX_DP_LOADTLUT_HI, BH_GFX_DP_LOADTLUT_16_LO);
    }
    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC, 0U);
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 Render_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhViewportBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Computes sine-based easing factor in [0, 2] or [0, 1] from an unpacked 16-bit angle. */
static f64 Render_SinNormalized(s32 angle) {
    return (f64)(f32)sins((u16)(angle & (s32)BH_LERP_PROGRESS_MASK)) / BH_TRIG_UNIT_D;
}

/* Polls the level loader thread while pumping display frames until loading finishes. */
static void Render_WaitForLoader(void) {
    while (Loader_PollCancelMessage() == 0) {
        Render_Routine_028();
        BhDisplay_FinishFrameList();
    }
}

void Render_Routine_038(u8 *tex_data, s32 fmt, s32 siz, s32 bpp,
                        s32 screen_x, s32 screen_y, s32 width, s32 height,
                        f32 scale_x, f32 scale_y, void *tlut_data) {
    f32 tile_w = BH_TILE_SIZE_F * scale_x;
    f32 tile_h = BH_TILE_SIZE_F * scale_y;
    s32 cols = ((width - 1) / BH_TILE_SIZE_PX) + 1;
    s32 rows = ((height - 1) / BH_TILE_SIZE_PX) + 1;
    BhViewportSdkBridge sdk_bridge;
    s32 row;

    /* Binary 0x8001DB44 (named guLookAt in bh_sdk.h) is guOrtho in libgu. */
    sdk_bridge.sdk_lookat_fn = guLookAt;
    sdk_bridge.ortho_fn(Render_AddrToPtr((u32)gBhState_0024),
                        0.0f, 160.0f, 120.0f, 0.0f, -10000.0f, 10000.0f, 1.0f);
    Render_EmitGfxCmd(BH_GFX_SP_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_K0_TO_PHYS_MASK);
    gBhState_0024 += (s32)BH_GFX_MTX_SIZE;

    /* Binary 0x8001E074 (named guOrtho in bh_sdk.h) is guRotate in libgu. */
    sdk_bridge.sdk_ortho_fn = guOrtho;
    sdk_bridge.rotate_fn(Render_AddrToPtr((u32)gBhState_0024), 0.0f, 1.0f, 0.0f, 0.0f);
    Render_EmitGfxCmd(BH_GFX_SP_MTX_MV_LOAD, (u32)gBhState_0024 + BH_RDRAM_KSEG0_BASE);
    gBhState_0024 += (s32)BH_GFX_MTX_SIZE;

    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC, 0U);
    Render_LoadTlut(tlut_data, bpp);

    Render_EmitGfxCmd(BH_GFX_DP_LOADSYNC, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_SETOTHERMODE_CYC, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_SETOTHERMODE_PERSP, BH_GFX_DP_TP_NONE);
    Render_EmitGfxCmd(BH_GFX_SP_TEXTURE_ON, BH_GFX_SP_TEXTURE_SCALE);
    Render_EmitGfxCmd(BH_GFX_DP_SETCOMBINE_HI, BH_GFX_DP_SETCOMBINE_TILE_LO);

    for (row = 0; row < rows; row++) {
        f32 y0 = (f32)screen_y + ((f32)row * tile_h);
        f32 y1 = y0 + tile_h;
        s32 col;

        for (col = 0; col < cols; col++) {
            f32 x0 = (f32)screen_x + ((f32)col * tile_w);
            f32 x1 = x0 + tile_w;

            if ((x1 > 0.0f) && (y1 > 0.0f) &&
                (x0 <= BH_SCREEN_CLIP_MAX) && (y0 <= BH_SCREEN_CLIP_MAX)) {
                u32 fmt_bits = ((u32)fmt & 7U) << 21;
                u32 siz_bits = ((u32)siz & 3U) << 19;
                u32 timg_hi = fmt_bits | siz_bits | BH_GFX_DP_SETTIMG_HI;
                u32 tile_hi = fmt_bits | siz_bits | BH_GFX_DP_SETTILE_HI;
                s32 tile_bytes = (bpp << 10) / 8;
                u32 tile_addr = Render_PtrToAddr(tex_data + (((row * cols) + col) * tile_bytes));
                u32 line_words = (u32)((((bpp << 5) / 8) + 7) >> 3) & 0x1FFU;
                f32 draw_x0 = x0;
                f32 draw_x1 = x1;
                f32 draw_y0 = y0;
                f32 draw_y1 = y1;
                s32 tex_s = 0;
                s32 tex_t = 0;
                u32 rect_hi;
                u32 rect_lo;
                s32 dsdx;
                s32 dtdy;

                Render_EmitGfxCmd(timg_hi, tile_addr);
                Render_EmitGfxCmd(BH_GFX_DP_TILESYNC, 0U);
                Render_EmitGfxCmd(tile_hi, 0U);
                Render_EmitGfxCmd(BH_GFX_DP_LOADSYNC, 0U);
                Render_EmitGfxCmd(BH_GFX_DP_LOADBLOCK_HI,
                                  ((u32)(0x1000 / bpp) & 0xFFFU) | BH_GFX_DP_LOADBLOCK_T7_BASE);
                Render_EmitGfxCmd(BH_GFX_DP_TILESYNC, 0U);
                Render_EmitGfxCmd(tile_hi | (line_words << 9), 0U);
                Render_EmitGfxCmd(BH_GFX_DP_SETTILESIZE_HI, BH_GFX_DP_SETTILESIZE_32X32);

                if (x0 < 0.0f) {
                    draw_x0 = 0.0f;
                    tex_s = (s32)(-x0 / scale_x) << 5;
                }
                if (x1 > BH_SCREEN_CLIP_MAX) {
                    draw_x1 = BH_SCREEN_CLIP_MAX;
                }
                if (y0 < 0.0f) {
                    draw_y0 = 0.0f;
                    tex_t = (s32)(-y0 / scale_y) << 5;
                }
                if (y1 > BH_SCREEN_CLIP_MAX) {
                    draw_y1 = BH_SCREEN_CLIP_MAX;
                }

                rect_hi = BH_GFX_DP_TEXRECT_HI |
                          ((((u32)(s32)draw_x1 * 4U) & 0xFFFU) << 12) |
                          (((u32)(s32)draw_y1 * 4U) & 0xFFFU);
                rect_lo = ((((u32)(s32)draw_x0 * 4U) & 0xFFFU) << 12) |
                          (((u32)(s32)draw_y0 * 4U) & 0xFFFU);
                Render_EmitGfxCmd(rect_hi, rect_lo);
                Render_EmitGfxCmd(BH_GFX_DP_TEXRECT_RDH,
                                  ((u32)tex_s << 16) | ((u32)tex_t & 0xFFFFU));

                dsdx = (s32)((1.0f / (tile_w / BH_TILE_SIZE_F)) * BH_GFX_TEXRECT_SCALE_UNIT);
                dtdy = (s32)((1.0f / (tile_h / BH_TILE_SIZE_F)) * BH_GFX_TEXRECT_SCALE_UNIT);
                Render_EmitGfxCmd(BH_GFX_DP_TEXRECT_RDH_DSDX,
                                  ((u32)dsdx << 16) | ((u32)dtdy & 0xFFFFU));
            }
        }
    }

    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_SETOTHERMODE_CYC, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_SETOTHERMODE_PERSP, BH_GFX_DP_TP_PERSP);
    Render_EmitGfxCmd(BH_GFX_SP_TEXTURE_OFF, BH_GFX_SP_TEXTURE_SCALE);
    Render_EmitGfxCmd(BH_GFX_DP_SETCOMBINE_HI, BH_GFX_DP_SETCOMBINE_END_LO);
}

s16 Render_Routine_039(s16 start_val, s16 end_val, s32 progress) {
    f64 t_norm = (f64)((u32)progress & BH_LERP_PROGRESS_MASK) / BH_LERP_PROGRESS_MAX_D;

    return (s16)(s32)((f32)start_val + ((f32)(end_val - start_val) * (f32)t_norm));
}

s16 Render_Routine_040(s16 start_val, s16 end_val, s32 progress) {
    s32 angle = ((s32)((u32)progress & BH_LERP_PROGRESS_MASK) >> 1) - BH_TRIG_QUARTER_TURN;
    f32 t_eased = (f32)((Render_SinNormalized(angle) * 0.5) + 0.5);

    return (s16)(s32)((f32)start_val + ((f32)(end_val - start_val) * t_eased));
}

s16 Render_Routine_041(s16 start_val, s16 end_val, s32 progress) {
    s32 prog_u16 = (s32)((u32)progress & BH_LERP_PROGRESS_MASK);
    f32 t_eased = (f32)(Render_SinNormalized((prog_u16 >> 1) - BH_TRIG_QUARTER_TURN) + 1.0);

    if (prog_u16 >= BH_TRIG_HALF_TURN) {
        return end_val;
    }
    return (s16)(s32)((f32)start_val + ((f32)(end_val - start_val) * t_eased));
}

s16 Render_Routine_042(s16 start_val, s16 end_val, s32 progress) {
    s32 angle = ((s32)((u32)progress & BH_LERP_PROGRESS_MASK) >> 2) + BH_TRIG_THREE_QUARTER_TURN;
    f32 t_eased = (f32)(Render_SinNormalized(angle) + 1.0);

    return (s16)(s32)((f32)start_val + ((f32)(end_val - start_val) * t_eased));
}

s32 Render_Routine_043(s16 start_val, s16 end_val, s32 progress, s16 freq, s16 amplitude) {
    s32 prog_u16 = (s32)((u32)progress & BH_LERP_PROGRESS_MASK);

    if (prog_u16 <= BH_TRIG_QUARTER_TURN) {
        f32 delta = (f32)(end_val - start_val);
        f32 t_eased = (f32)(Render_SinNormalized(prog_u16 - BH_TRIG_QUARTER_TURN) + 1.0);

        return (s32)(s16)(s32)((f32)start_val + (delta * t_eased));
    } else {
        f64 decay_angle_d = ((f64)(prog_u16 - BH_TRIG_QUARTER_TURN) * BH_OSC_DECAY_SCALE_D) -
                            BH_OSC_DECAY_OFFSET_D;
        u32 decay_angle_u16;
        f32 envelope;
        s32 osc_angle;

        if ((decay_angle_d < 0.0) || (decay_angle_d >= BH_U32_OVERFLOW_D)) {
            decay_angle_u16 = BH_LERP_PROGRESS_MASK;
        } else {
            decay_angle_u16 = (u32)decay_angle_d & BH_LERP_PROGRESS_MASK;
        }

        envelope = (f32)((Render_SinNormalized((s32)decay_angle_u16) + 1.0) * 0.5);
        osc_angle = (prog_u16 * (s32)freq) & (s32)BH_LERP_PROGRESS_MASK;
        return (s32)(s16)(s32)((Render_SinNormalized(osc_angle) * (f64)envelope * (f64)amplitude) +
                               (f64)end_val);
    }
}

void Render_Routine_044(void) {
    void *bot_raw = &gBhState_0145;
    const BhViewportSkyRgb *bot_color = bot_raw;
    void *top_raw = &gBhState_0146;
    const BhViewportSkyRgb *top_color = top_raw;
    s32 scroll_x;
    f32 player_y;
    s32 horizon_y;
    f32 bottom_start;
    s32 max_y;

    if ((gBhState_0004 == BH_SKY_SOLID_ERA) && (Render_TestBitmaskPair(0, BH_SKY_SOLID_BIT) == 0)) {
        Render_Routine_026(bot_color->r, bot_color->g, bot_color->b, 0, gBhState_0309 - 1);
        return;
    }

    scroll_x = (((s32)(((u32)(u16)gBhState_0150 * 2U) & BH_LERP_PROGRESS_MASK) >> 2) *
                BH_SKY_BAND_WIDTH) / BH_SKY_ANGLE_SCALE;

    if (gBhState_0019 != 0U) {
        void *player_raw = Render_AddrToPtr(gBhState_0019);
        const BhViewportPlayerPos *player = player_raw;

        player_y = (f32)player->pos_y;
    } else {
        player_y = 0.0f;
    }

    horizon_y = (s32)((f32)(((s16)gBhState_0149 / BH_SKY_PITCH_DIVISOR) + (s32)gBhConst_0041) +
                      (player_y / BH_SKY_PLAYER_Y_DIVISOR));
    if (horizon_y >= BH_SKY_MIN_TOP_Y) {
        Render_Routine_026(top_color->r, top_color->g, top_color->b, 0, horizon_y - 1);
    }

    max_y = gBhState_0309 - 1;
    bottom_start = (f32)horizon_y + ((f32)BH_SKY_BAND_HEIGHT * BH_SKY_BAND_SCALE_Y);
    if (bottom_start < (f32)max_y) {
        Render_Routine_026(bot_color->r, bot_color->g, bot_color->b, (s32)bottom_start, max_y);
    }

    Render_Routine_038(&gArenaWork_0065, 2, 1, 8, scroll_x, horizon_y,
                       BH_SKY_BAND_WIDTH, BH_SKY_BAND_HEIGHT,
                       BH_SKY_BAND_SCALE_X, BH_SKY_BAND_SCALE_Y, &gBhState_0148);
    Render_Routine_038(&gArenaWork_0065, 2, 1, 8, scroll_x - BH_SKY_BAND_WRAP_OFFSET, horizon_y,
                       BH_SKY_BAND_WIDTH, BH_SKY_BAND_HEIGHT,
                       BH_SKY_BAND_SCALE_X, BH_SKY_BAND_SCALE_Y, NULL);
}

void Render_Routine_045(void) {
    u32 rect_xl = (u32)(gBhState_0308 - 1) & 0x3FFU;
    u32 rect_yl_bottom = (u32)(gBhState_0309 - 1) & 0x3FFU;
    u32 rect_yh_bottom = (u32)(gBhState_0309 - BH_GFX_RECT_BORDER_BOTTOM) & 0x3FFU;

    Render_EmitGfxCmd(BH_GFX_DP_SETOTHERMODE_CYC, BH_GFX_DP_CYC_FILL_VAL);
    Render_EmitGfxCmd(BH_GFX_DP_SETFILLCOLOR, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_FILLRECT_TOP_HI | (rect_xl << 14), 0U);
    Render_EmitGfxCmd(BH_GFX_DP_FILLRECT_HI | (rect_xl << 14) | (rect_yl_bottom * 4U),
                      rect_yh_bottom * 4U);
    Render_EmitGfxCmd(BH_GFX_DP_PIPESYNC, 0U);
    Render_EmitGfxCmd(BH_GFX_DP_SETOTHERMODE_CYC, 0U);
}

void Render_Routine_046(void) {
    Boot_Routine_012(BH_SCREEN_WIDTH_LORES);
    Boot_Routine_013(BH_SCREEN_HEIGHT_LORES);
}

void Render_Routine_047(void) {
    Boot_Routine_012(BH_SCREEN_WIDTH_OVERSCAN);
    Boot_Routine_013(BH_SCREEN_HEIGHT_OVERSCAN);
}

void Render_Routine_048(s32 exit_param, s16 exit_mode) {
    if (gBhState_0067 != 0) {
        gBhState_0211 = exit_param;
        gBhState_0067 = 0;
        gBhState_0208 = exit_mode;
    }
}

void Render_Routine_049(void) {
    void *sky_table_raw = &gBhConst_0013;
    const BhEraFogColorEntry *sky_table = sky_table_raw;
    void *fog_table_raw = &gBhConst_0009;
    const BhEraFogRangeEntry *fog_table = fog_table_raw;
    void *cam_raw = &gBhState_0416;
    BhViewportCameraState *cam_state = cam_raw;
    void *frontend_raw = &gBhState_0213;
    BhFrontendTransitionState *frontend = frontend_raw;
    void *era_table_raw = &gBhState_0207;
    BhViewportEraProgress *era_table = era_table_raw;
    void *fog_g_raw = &gBhState_0058;
    u8 *fog_g_byte = fog_g_raw;
    void *fog_param_raw = &gBhConst_0032;
    u8 *fog_param_byte = fog_param_raw;
    s32 done = 0;

    gBhState_0039 = BH_MAIN_MODE_LOADING;
    gBhState_0068 = BH_SUBSTATE_LOADING;
    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    Boot_Routine_005();
    Render_WaitForLoader();

    do {
        s32 era_idx = gBhState_0004 - 1;
        const BhEraFogColorEntry *sky_cfg = &sky_table[era_idx];
        const BhEraFogRangeEntry *fog_cfg = &fog_table[era_idx];

        gBhState_0039 = BH_MAIN_MODE_GAMEPLAY;
        gBhConst_0010 = (s8)sky_cfg->r;
        gBhState_0057 = (s8)sky_cfg->r;
        gBhConst_0011 = (s8)sky_cfg->g;
        *fog_g_byte = sky_cfg->g;
        gBhConst_0012 = (s8)sky_cfg->b;
        gBhState_0147 = sky_cfg->b;
        *fog_param_byte = sky_cfg->fog_param;
        gBhConst_0007 = fog_cfg->near_dist;
        gBhConst_0003 = fog_cfg->far_dist;
        gBhState_0150 = BH_SKY_DEFAULT_HORIZON_X;
        gBhState_0149 = BH_SKY_DEFAULT_HORIZON_Y;
        cam_state->horizon_height = BH_SKY_DEFAULT_CAM_HEIGHT;

        Render_Routine_047();
        BhOverlay_InvokeActiveEntry(BH_OVL_STATE_GAMEPLAY);
        gBhConst_0027 = 0U;
        Loader_ResetSegmentPtr();

        switch (gBhState_0208) {
        case BH_STAGE_EXIT_QUIT:
            done = 1;
            BhDisplay_ClearDefaultTask();
            BhDisplay_ClearDefaultTask();
            Core_Routine_052();
            Loader_LoadFrontendOverlay();
            Render_Routine_046();
            frontend->state_30 = 0;
            frontend->state_40 = BH_FRONTEND_RETURN_STATE;
            break;

        case BH_STAGE_EXIT_CLEAR: {
            void *player_stats_raw = Render_AddrToPtr(gBhState_0214);
            const BhPlayerRunStats *player_stats = player_stats_raw;
            BhViewportEraProgress *era_stats = &era_table[gBhState_0004 - 1];

            if (gBhState_0004 == BH_FINAL_ERA_ID) {
                Comms_Routine_010(BH_COMMS_ENDING_MODE);
                BhDisplay_ClearDefaultTask();
                BhDisplay_ClearDefaultTask();
            } else {
                Render_Routine_031(0xFFU, 0xFFU, 0xFFU);
                Render_Routine_031(0xFFU, 0xFFU, 0xFFU);
            }

            Core_Routine_052();
            Loader_LoadFrontendOverlay();
            Render_Routine_047();

            era_stats->score = player_stats->score;
            era_stats->people_saved = (u16)gBhState_0180;
            era_stats->time = (u16)(gBhState_0206 / BH_MS_PER_SECOND);
            if (gBhState_0161 < gBhState_0004) {
                gBhState_0161 = gBhState_0004;
            }

            if (gBhState_0004 == BH_FINAL_ERA_ID) {
                gBhState_0127 = 1;
                done = 1;
                Render_Routine_046();
                BhOverlay_InvokeActiveEntry(BH_OVL_STATE_ENDING);
            } else {
                gBhState_0004 += 1;
                World_Routine_005();
                gBhState_0127 = 1;
                BhOverlay_InvokeActiveEntry(BH_OVL_STATE_ERA_TRANSITION);
                Render_Routine_031(0xFFU, 0xFFU, 0xFFU);
                Render_Routine_031(0xFFU, 0xFFU, 0xFFU);
                Boot_Routine_005();
                Render_WaitForLoader();
            }
            break;
        }

        case BH_STAGE_EXIT_FAIL:
            done = 1;
            Render_Routine_028();
            BhDisplay_FinishFrameList();
            Render_Routine_028();
            BhDisplay_FinishFrameList();
            Core_Routine_052();
            Loader_LoadFrontendOverlay();
            if (gBhState_0170 != 1) {
                BhOverlay_InvokeActiveEntry(BH_OVL_STATE_GAME_OVER_A);
                Render_Routine_046();
                BhOverlay_InvokeActiveEntry(BH_OVL_STATE_GAME_OVER_B);
            }
            Render_Routine_046();
            frontend->state_30 = 0;
            frontend->state_40 = BH_FRONTEND_RETURN_STATE;
            break;

        default:
            break;
        }
    } while (done == 0);

    gBhState_0307 = BH_EXIT_TARGET_FRONTEND;
}
