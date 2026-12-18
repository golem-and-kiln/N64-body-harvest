/* HUD countdown timer glyphs, radar direction marker, HUD panel slide controls, and status meter bars. */
#include "game_api.h"
#include "render/scene_and_models_helpers.h"

STATIC_ASSERT(sizeof(BhSceneHelperGfxCmd) == 8, "BhSceneHelperGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhSceneHelperVtx) == 0x10, "BhSceneHelperVtx must be 16 bytes");
STATIC_ASSERT(offsetof(BhSceneHelperEntityView, pos_z) == 0x04, "BhSceneHelperEntityView.pos_z must be at 0x04");
STATIC_ASSERT(offsetof(BhSceneHelperEntityView, kind_id) == 0x1A, "BhSceneHelperEntityView.kind_id must be at 0x1A");

/* Converts a 32-bit guest virtual address integer into a host void pointer without casts. */
static void *SceneAnd_AddrToPtr(u32 addr) {
    BhSceneHelperAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address word without casts. */
static u32 SceneAnd_PtrToAddr(const void *ptr) {
    BhSceneHelperAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the global display list cursor at gBhState_0023. */
static void SceneAnd_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = SceneAnd_AddrToPtr(gBhState_0023);
    BhSceneHelperGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhSceneHelperGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Allocates four 16-byte RSP vertices from the global vertex buffer cursor at gBhState_0040. */
static BhSceneHelperVtx *SceneAnd_AllocQuadVtx(void) {
    void *vtx_raw = SceneAnd_AddrToPtr(gBhState_0040);

    gBhState_0040 += BH_SH_VTX_QUAD_BYTES;
    return vtx_raw;
}

/* Clamps a scaled flash intensity level to an 8-bit unsigned color byte. */
static u8 SceneAnd_ClampFlashByte(s32 flash_level) {
    s32 scaled = flash_level << BH_SH_FLASH_SHIFT;

    if (scaled >= BH_SH_COLOR_OVERFLOW) {
        return BH_SH_COLOR_MAX_U8;
    }
    return (u8)scaled;
}

/* Clamps a double-precision color calculation to an 8-bit unsigned color byte. */
static u8 SceneAnd_ClampColorByte(f64 value) {
    s32 rounded;

    if (value > BH_SH_COLOR_MAX_F64) {
        value = BH_SH_COLOR_MAX_F64;
    }
    rounded = (s32)value;
    if (rounded < 0) {
        return BH_SH_COLOR_MAX_U8;
    }
    return (u8)rounded;
}

/* Emits display list commands to load and draw a 16x16 4-bit HUD glyph from gRspSegment_0023. */
static void SceneAnd_EmitGlyphTexrect(s32 x_pos, s32 y_pos, s32 box_size, u8 glyph_idx, u32 tex_scale) {
    s32 x_clamped = x_pos & (s32)BH_SH_BYTE_MASK;
    u32 tex_addr = (SceneAnd_PtrToAddr(gRspSegment_0023) +
                    (((u32)glyph_idx & BH_SH_BYTE_MASK) << BH_SH_GLYPH_STRIDE_SHIFT)) &
                   BH_SH_K0_PHYS_MASK;
    u32 xh = (u32)((x_clamped + box_size) * 4) & BH_SH_HALFWORD_MASK;
    u32 yh = (u32)((y_pos + box_size) * 4) & BH_SH_HALFWORD_MASK;
    u32 xl = (u32)(x_clamped * 4) & BH_SH_HALFWORD_MASK;
    u32 yl = (u32)(y_pos * 4) & BH_SH_HALFWORD_MASK;

    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTIMG_I4, tex_addr);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILE_GLYPH_L, BH_SH_GFX_TILE_GLYPH_LOAD_W1);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_LOADSYNC, 0U);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_LOADBLOCK, BH_SH_GFX_BLOCK_GLYPH_16X16);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILE_GLYPH_D, BH_SH_GFX_TILE_GLYPH_DRAW_W1);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILESIZE, BH_SH_GFX_SIZE_GLYPH_16X16);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_TEXRECT | (xh << 12) | yh, (xl << 12) | yl);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_RDPHALF_1, 0U);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_RDPHALF_2, tex_scale);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
}

/* Draws one large countdown-timer digit or colon glyph at screen X. */
void SceneAnd_013(s32 x_pos, u8 digit_idx) {
    SceneAnd_EmitGlyphTexrect(
        x_pos,
        BH_SH_TIMER_GLYPH_Y,
        BH_SH_TIMER_GLYPH_SIZE,
        digit_idx,
        BH_SH_GFX_SCALE_TIMER_GLYPH
    );
}

/* Renders the MM:SS mission countdown timer in the top-left HUD. */
void SceneAnd_014(u16 seconds_total) {
    u8 minutes = (u8)((s32)seconds_total / BH_SH_SECONDS_PER_MIN);
    u16 rem_secs = (u16)((s32)seconds_total % BH_SH_SECONDS_PER_MIN);
    u8 ones;

    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_CLEAR_GEOM, 1U);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_TEXTURE_ON, BH_SH_TEX_SCALE_FULL);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OM_H_COMBKEY, 0U);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OTHERMODE_L, BH_SH_OM_L_TIMER);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OM_H_FILTER, 0U);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETCOMBINE_TMR, BH_SH_COMBINE_TIMER_W1);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETPRIMCOLOR, BH_SH_PRIM_COLOR_TIMER);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);

    SceneAnd_013(BH_SH_TIMER_MIN_X, minutes);
    if ((gBhState_0017 % BH_SH_TIMER_BLINK_PERIOD) < BH_SH_TIMER_BLINK_ON) {
        SceneAnd_013(BH_SH_TIMER_COLON_X, BH_SH_TIMER_COLON_GLYPH);
    }

    ones = (u8)((s32)rem_secs % BH_SH_DECIMAL_BASE);
    if ((s32)rem_secs < BH_SH_DECIMAL_BASE) {
        SceneAnd_013(BH_SH_TIMER_SEC_TENS_X, 0U);
    } else {
        SceneAnd_013(BH_SH_TIMER_SEC_TENS_X, (u8)(((s32)rem_secs - (s32)ones) / BH_SH_DECIMAL_BASE));
    }
    SceneAnd_013(BH_SH_TIMER_SEC_ONES_X, ones);
}

/* Draws a clamped screen-edge radar/compass marker toward (target_x, target_z). */
void SceneAnd_015(s16 target_x, s16 target_z, s32 has_arrow) {
    void *player_raw = SceneAnd_AddrToPtr(gBhState_0019);
    const BhSceneHelperEntityView *player = player_raw;
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    void *scale_raw = &gGameData_0111;
    s16 *scale = scale_raw;
    s16 rel_angle = (s16)(Core_Routine_035((f32)(player->pos_z - target_z), (f32)(player->pos_x - target_x)) -
                          gBhState_0416);
    u16 angle_u16 = (u16)rel_angle;
    s16 screen_x = (s16)(s32)((((f64)(f32)sins(angle_u16) / BH_SH_TRIG_SCALE_F64) * BH_SH_RADAR_RADIUS_F64) +
                              (f64)(gBhState_0308 >> 1));
    s16 screen_y = (s16)(s32)((((f64)(f32)coss(angle_u16) / BH_SH_TRIG_SCALE_F64) * BH_SH_RADAR_RADIUS_F64) +
                              (f64)(gBhState_0309 >> 1));
    void *rot_arg = NULL;

    if (screen_x >= BH_SH_RADAR_LIMIT_X) {
        screen_x = BH_SH_RADAR_MAX_X;
    }
    if (screen_x < BH_SH_RADAR_MIN_X) {
        screen_x = BH_SH_RADAR_MIN_X;
    }
    if (screen_y < BH_SH_RADAR_MIN_Y) {
        screen_y = BH_SH_RADAR_MIN_Y;
    }
    if (screen_y >= BH_SH_RADAR_LIMIT_Y) {
        screen_y = BH_SH_RADAR_MAX_Y;
    }

    pos->x = screen_x;
    pos->y = screen_y;
    pos->z = -1;
    if (has_arrow != 0) {
        rot->x = 0;
        rot->z = 0;
        rot->y = (s16)(BH_SH_ANGLE_HALF_TURN - rel_angle);
        rot_arg = rot;
    }

    Render_Routine_003(&pos->x, rot_arg, scale, SceneAnd_AddrToPtr((u32)gBhState_0024));
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_MTX_HUD, (u32)gBhState_0024 & BH_SH_K0_PHYS_MASK);
    gBhState_0024 += (s32)BH_SH_MTX_BYTES;
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_VTX_4, SceneAnd_PtrToAddr(&gGameData_0126) & BH_SH_K0_PHYS_MASK);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_2TRIS_RADAR, BH_SH_GFX_2TRIS_RADAR_W1);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_POP_MTX, 0U);
}

/* Starts sliding both left and right HUD panels off-screen. */
void SceneAnd_016(void) {
    gArenaWork_0267 = BH_SH_HUD_SLIDE_STEP_OUT;
    gArenaWork_0268 = BH_SH_HUD_SLIDE_STEP_OUT;
}

/* Starts sliding the left HUD on-screen and the right HUD on-screen if in a vehicle. */
void SceneAnd_017(void) {
    void *player_raw = SceneAnd_AddrToPtr(gBhState_0019);
    const BhSceneHelperEntityView *player = player_raw;

    if (player->kind_id != 0U) {
        gArenaWork_0267 = BH_SH_HUD_SLIDE_STEP_IN;
    }
    gArenaWork_0268 = BH_SH_HUD_SLIDE_STEP_IN;
}

/* Starts sliding the right-side vehicle HUD panel off-screen. */
void SceneAnd_018(void) {
    gArenaWork_0267 = BH_SH_HUD_SLIDE_STEP_OUT;
}

/* Starts sliding the right-side vehicle HUD panel on-screen if the player is in a vehicle. */
void SceneAnd_019(void) {
    void *player_raw = SceneAnd_AddrToPtr(gBhState_0019);
    const BhSceneHelperEntityView *player = player_raw;

    if (player->kind_id != 0U) {
        gArenaWork_0267 = BH_SH_HUD_SLIDE_STEP_IN;
    }
}

/* Starts sliding the left-side player HUD panel off-screen. */
void SceneAnd_020(void) {
    gArenaWork_0268 = BH_SH_HUD_SLIDE_STEP_OUT;
}

/* Starts sliding the left-side player HUD panel on-screen. */
void SceneAnd_021(void) {
    gArenaWork_0268 = BH_SH_HUD_SLIDE_STEP_IN;
}

/* Draws a small HUD glyph near the bottom of the screen at horizontal offset x_pos. */
void SceneAnd_022(s32 x_pos, s32 glyph_idx) {
    SceneAnd_EmitGlyphTexrect(
        x_pos,
        gBhState_0309 - BH_SH_MINI_GLYPH_Y_OFF,
        BH_SH_MINI_GLYPH_SIZE,
        (u8)((u32)glyph_idx & BH_SH_BYTE_MASK),
        BH_SH_GFX_SCALE_MINI_GLYPH
    );
}

/* Populates the 4-vertex quad for a filled HUD status meter bar in vertical or horizontal mode. */
static void SceneAnd_BuildMeterBarQuad(
    BhSceneHelperVtx *vtx,
    s16 anchor_x,
    s16 pos_y,
    f32 fill_ratio,
    s32 align_right,
    u32 bar_mode,
    s32 flash_level,
    s16 bar_width
) {
    u8 flash_byte = SceneAnd_ClampFlashByte(flash_level);
    s32 i;

    for (i = 0; i < 4; i++) {
        vtx[i].z = -1;
    }

    if (bar_mode == BH_SH_BAR_MODE_VERTICAL) {
        s16 left_x = (s16)(anchor_x - BH_SH_VERT_BAR_LEFT_OFF);
        s16 right_x = (s16)(anchor_x - BH_SH_VERT_BAR_RIGHT_OFF);
        s16 bot_y = (s16)(pos_y - BH_SH_VERT_BAR_BOT_OFF);
        s16 top_y = (s16)(s32)(((f32)(pos_y - BH_SH_VERT_BAR_TOP_OFF) - ((f32)bar_width * fill_ratio)) - 1.0f);
        u8 grad_g = SceneAnd_ClampColorByte(((f64)fill_ratio * BH_SH_COLOR_MAX_F64) +
                                            (f64)(flash_level << BH_SH_FLASH_SHIFT));
        s16 s_end = (s16)(s32)((f32)(bar_width * gBhState_0001 * BH_SH_VERT_TEX_STEP) * fill_ratio);

        vtx[0].x = left_x;
        vtx[3].x = left_x;
        vtx[1].x = right_x;
        vtx[2].x = right_x;
        vtx[0].y = bot_y;
        vtx[1].y = bot_y;
        vtx[2].y = top_y;
        vtx[3].y = top_y;

        vtx[0].r = BH_SH_COLOR_MAX_U8;
        vtx[1].r = BH_SH_COLOR_MAX_U8;
        vtx[2].r = BH_SH_COLOR_MAX_U8;
        vtx[3].r = BH_SH_COLOR_MAX_U8;
        vtx[0].g = flash_byte;
        vtx[1].g = flash_byte;
        vtx[2].g = grad_g;
        vtx[3].g = grad_g;
        vtx[0].b = flash_byte;
        vtx[1].b = flash_byte;
        vtx[2].b = flash_byte;
        vtx[3].b = flash_byte;

        vtx[0].s = s_end;
        vtx[1].s = s_end;
        vtx[2].s = 0;
        vtx[3].s = 0;
        vtx[1].t = 0;
        vtx[2].t = 0;
        vtx[0].t = BH_SH_BAR_TEX_T_MAX;
        vtx[3].t = BH_SH_BAR_TEX_T_MAX;
        return;
    }

    {
        s16 right_x;
        s16 left_x;
        s16 s_end = (s16)(s32)((f64)bar_width * BH_SH_BAR_TEX_SCALE_F64 * (f64)fill_ratio);

        if (align_right != 0) {
            right_x = (s16)(anchor_x - 1);
            left_x = (s16)(s32)(((f32)anchor_x - ((f32)bar_width * fill_ratio)) - 1.0f);
        } else {
            right_x = (s16)(anchor_x - BH_SH_BAR_LEFT_PAD);
            left_x = (s16)(s32)((f32)(anchor_x - BH_SH_BAR_LEFT_BASE) + ((f32)bar_width * fill_ratio) + 1.0f);
        }

        vtx[0].x = right_x;
        vtx[3].x = right_x;
        vtx[1].x = left_x;
        vtx[2].x = left_x;
        vtx[0].y = BH_SH_BAR_TOP_Y;
        vtx[1].y = BH_SH_BAR_TOP_Y;
        vtx[2].y = BH_SH_BAR_BOT_Y;
        vtx[3].y = BH_SH_BAR_BOT_Y;

        if (bar_mode == BH_SH_BAR_MODE_RADIATION) {
            u8 grad_g = (gGameData_0124 != 0U)
                            ? flash_byte
                            : SceneAnd_ClampColorByte(((f64)(1.0f - fill_ratio) * BH_SH_COLOR_MAX_F64) +
                                                      (f64)(flash_level << BH_SH_FLASH_SHIFT));

            for (i = 0; i < 4; i++) {
                vtx[i].r = BH_SH_COLOR_MAX_U8;
                vtx[i].g = grad_g;
                vtx[i].b = flash_byte;
            }
        } else if (bar_mode == BH_SH_BAR_MODE_SHIELD) {
            u8 grad_rg = SceneAnd_ClampColorByte(((f64)fill_ratio * BH_SH_COLOR_MAX_F64) +
                                                 (f64)(flash_level << BH_SH_FLASH_SHIFT));

            vtx[0].r = flash_byte;
            vtx[3].r = flash_byte;
            vtx[0].g = flash_byte;
            vtx[3].g = flash_byte;
            vtx[1].r = grad_rg;
            vtx[2].r = grad_rg;
            vtx[1].g = grad_rg;
            vtx[2].g = grad_rg;
            for (i = 0; i < 4; i++) {
                vtx[i].b = BH_SH_COLOR_MAX_U8;
            }
        } else {
            u8 grad_g = SceneAnd_ClampColorByte(((f64)fill_ratio * BH_SH_COLOR_MAX_F64) +
                                                (f64)(flash_level << BH_SH_FLASH_SHIFT));

            for (i = 0; i < 4; i++) {
                vtx[i].r = BH_SH_COLOR_MAX_U8;
                vtx[i].b = flash_byte;
            }
            vtx[0].g = flash_byte;
            vtx[3].g = flash_byte;
            vtx[1].g = grad_g;
            vtx[2].g = grad_g;
        }

        vtx[0].s = 0;
        vtx[3].s = 0;
        vtx[0].t = 0;
        vtx[1].t = 0;
        vtx[1].s = s_end;
        vtx[2].s = s_end;
        vtx[2].t = BH_SH_BAR_TEX_T_MAX;
        vtx[3].t = BH_SH_BAR_TEX_T_MAX;
    }
}

/* Draws a HUD status meter bar with an optional side icon and pulsing low-resource flash. */
void SceneAnd_023(
    s16 pos_x,
    s16 pos_y,
    f32 fill_ratio,
    s32 align_right,
    void *icon_tex,
    void *bar_mode_ptr,
    s32 icon_frame,
    s32 flash_level,
    s16 bar_width
) {
    u32 bar_mode = SceneAnd_PtrToAddr(bar_mode_ptr);
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;
    s16 slide_y;
    s16 anchor_x;

    /* Reserve 4 vertices before emitting HUD bar commands. */
    gBhState_0040 += BH_SH_VTX_QUAD_BYTES;
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETPRIMCOLOR, BH_SH_PRIM_COLOR_BAR_BG);

    if ((bar_mode == BH_SH_BAR_MODE_VERTICAL) && (bar_width >= BH_SH_VERT_BAR_MAX_CAP)) {
        bar_width = BH_SH_VERT_BAR_MAX_VAL;
    }
    if (Render_Routine_007(fill_ratio) == 0) {
        fill_ratio = 0.0f;
    }

    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OTHERMODE_L, BH_SH_OM_L_BAR_SETUP);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OM_H_TLUT, BH_SH_GEOM_Z_ENABLE);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_TEXTURE_OFF, BH_SH_TEX_SCALE_FULL);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETCOMBINE_DEF, BH_SH_COMBINE_DEF_W1);
    SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);

    slide_y = (align_right != 0) ? gArenaWork_0266 : gArenaWork_0269;
    pos->x = 0;
    pos->y = (bar_mode == BH_SH_BAR_MODE_VERTICAL) ? 0 : (s16)(pos_y + slide_y);
    pos->z = 0;
    scale->x = BH_SH_MTX_UNIT_SCALE;
    scale->y = BH_SH_MTX_UNIT_SCALE;
    scale->z = 0;

    Render_Routine_003(&pos->x, NULL, &scale->x, SceneAnd_AddrToPtr((u32)gBhState_0024));
    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_MTX_HUD, (u32)gBhState_0024 & BH_SH_K0_PHYS_MASK);
    gBhState_0024 += (s32)BH_SH_MTX_BYTES;

    if (align_right != 0) {
        s32 screen_y = (s32)pos_y + (s32)slide_y;

        anchor_x = (s16)(pos_x - BH_SH_BAR_ANCHOR_SHIFT);
        Render_Routine_050(
            ((anchor_x - bar_width) - BH_SH_BG_RIGHT_INNER_PAD) * 4,
            (screen_y - BH_SH_BG_PAD_TOP) * 4,
            (anchor_x + BH_SH_BG_RIGHT_OUTER_PAD) * 4,
            (screen_y + BH_SH_BG_PAD_BOT) * 4,
            BH_SH_BG_RECT_KIND
        );
    } else {
        anchor_x = (s16)(pos_x + BH_SH_BAR_ANCHOR_SHIFT);
        if (bar_mode == BH_SH_BAR_MODE_VERTICAL) {
            Render_Routine_050(
                (anchor_x - BH_SH_BG_VERT_LEFT_OFF) * 4,
                ((pos_y - bar_width) - BH_SH_BG_VERT_TOP_OFF) * 4,
                (anchor_x - BH_SH_BG_VERT_RIGHT_OFF) * 4,
                (pos_y - BH_SH_BG_VERT_BOT_OFF) * 4,
                BH_SH_BG_RECT_KIND
            );
        } else {
            s32 screen_y = (s32)pos_y + (s32)slide_y;

            Render_Routine_050(
                ((anchor_x - bar_width) - BH_SH_BG_LEFT_OUTER_PAD) * 4,
                (screen_y - BH_SH_BG_PAD_TOP) * 4,
                (anchor_x + BH_SH_BG_LEFT_INNER_PAD) * 4,
                (screen_y + BH_SH_BG_PAD_BOT) * 4,
                BH_SH_BG_RECT_KIND
            );
        }
    }

    if (bar_mode != BH_SH_BAR_MODE_NONE) {
        BhSceneHelperVtx *vtx = SceneAnd_AllocQuadVtx();

        SceneAnd_BuildMeterBarQuad(vtx, anchor_x, pos_y, fill_ratio, align_right, bar_mode, flash_level, bar_width);

        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_TEXTURE_ON, BH_SH_TEX_SCALE_FULL);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OTHERMODE_L, BH_SH_OM_L_BAR_DRAW);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTIMG_16B, SceneAnd_PtrToAddr(&gGameData_0109));
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILE_LOAD16, BH_SH_GFX_TILE_BAR_LOAD_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_LOADSYNC, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_LOADBLOCK, BH_SH_GFX_BLOCK_BAR_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILE_BAR_D, BH_SH_GFX_TILE_BAR_DRAW_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILESIZE, BH_SH_GFX_SIZE_BAR_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OM_H_TLUT, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETCOMBINE_DEF, BH_SH_COMBINE_BAR_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_CLEAR_GEOM, BH_SH_GEOM_Z_ENABLE);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_VTX_4, (gBhState_0040 - BH_SH_VTX_QUAD_BYTES) & BH_SH_K0_PHYS_MASK);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_2TRIS_QUAD, BH_SH_GFX_2TRIS_BAR_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OM_H_TLUT, BH_SH_GEOM_Z_ENABLE);
    }

    if (icon_tex != NULL) {
        BhSceneHelperVtx *vtx = SceneAnd_AllocQuadVtx();
        s16 tex_hi = (s16)((icon_frame * BH_SH_ICON_UV_STEP) + BH_SH_ICON_UV_SPAN);
        s16 tex_lo = (s16)(-icon_frame * BH_SH_ICON_UV_STEP);
        s16 left_x;
        s16 right_x;
        s16 top_y;
        s16 bot_y;
        s32 i;

        if (bar_mode == BH_SH_BAR_MODE_VERTICAL) {
            left_x = (s16)(anchor_x - BH_SH_ICON_VERT_LEFT_OFF);
            right_x = anchor_x;
            top_y = (s16)(pos_y - BH_SH_ICON_HALF_SIZE);
            bot_y = (s16)(pos_y + BH_SH_ICON_HALF_SIZE);
        } else {
            left_x = (s16)(anchor_x - ((align_right != 0) ? 0 : BH_SH_ICON_LEFT_INNER_OFF));
            right_x = (s16)(anchor_x - ((align_right != 0) ? BH_SH_ICON_RIGHT_OFF : BH_SH_ICON_LEFT_OUTER_OFF));
            top_y = -BH_SH_ICON_HALF_SIZE;
            bot_y = BH_SH_ICON_HALF_SIZE;
        }

        vtx[0].x = left_x;
        vtx[2].x = left_x;
        vtx[1].x = right_x;
        vtx[3].x = right_x;
        vtx[0].y = top_y;
        vtx[1].y = top_y;
        vtx[2].y = bot_y;
        vtx[3].y = bot_y;
        for (i = 0; i < 4; i++) {
            vtx[i].z = -1;
            vtx[i].r = BH_SH_ICON_COLOR_R;
            vtx[i].g = BH_SH_COLOR_MAX_U8;
            vtx[i].b = BH_SH_COLOR_MAX_U8;
        }

        vtx[0].s = tex_hi;
        vtx[2].s = tex_hi;
        vtx[2].t = tex_hi;
        vtx[3].t = tex_hi;
        vtx[1].s = tex_lo;
        vtx[3].s = tex_lo;
        vtx[0].t = tex_lo;
        vtx[1].t = tex_lo;

        if ((bar_mode == BH_SH_BAR_MODE_VERTICAL) &&
            (SceneAnd_PtrToAddr(icon_tex) == (SceneAnd_PtrToAddr(&gArenaWork_0107) + BH_SH_TARGET_ICON_OFFSET)) &&
            (gArenaWork_0548 != 0U)) {
            void *target_raw = SceneAnd_AddrToPtr(gArenaWork_0548);
            const BhSceneHelperEntityView *target = target_raw;

            if (target->kind_id == BH_SH_TARGET_KIND_OVERRIDE) {
                icon_tex = &gArenaWork_0120;
                gGameData_0125 = SceneAnd_PtrToAddr(&gArenaWork_0120);
            }
        }

        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OTHERMODE_L, BH_SH_OM_L_ICON_DRAW);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OM_H_TLUT, BH_SH_GEOM_Z_ENABLE);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_OM_H_COMBKEY, BH_SH_OM_H_COMBKEY_ICON);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_TEXTURE_ON, BH_SH_TEX_SCALE_FULL);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTIMG_16B, SceneAnd_PtrToAddr(icon_tex));
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILE_LOAD16, BH_SH_GFX_TILE_ICON_LOAD_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_LOADSYNC, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_LOADBLOCK, BH_SH_GFX_BLOCK_ICON_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILE_ICON_D, BH_SH_GFX_TILE_ICON_DRAW_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETTILESIZE, BH_SH_GFX_SIZE_ICON_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETCOMBINE_ICON, BH_SH_COMBINE_ICON_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_VTX_4, (gBhState_0040 - BH_SH_VTX_QUAD_BYTES) & BH_SH_K0_PHYS_MASK);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_2TRIS_QUAD, BH_SH_GFX_2TRIS_ICON_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_PIPESYNC, 0U);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_DP_SETCOMBINE_DEF, BH_SH_COMBINE_DEF_W1);
        SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_TEXTURE_OFF, BH_SH_TEX_SCALE_FULL);
    }

    SceneAnd_EmitGfxCmd(BH_SH_GFX_SP_POP_MTX, 0U);
}

/* Clamps a HUD bar length to at most cap and scales the fill ratio proportionally. */
void SceneAnd_024(s16 *max_val, f32 *ratio, s16 cap) {
    f32 cur = (f32)(*max_val);
    f32 scale = cur / (f32)cap;

    if ((f64)scale > 1.0) {
        *max_val = (s16)(s32)(cur / scale);
        *ratio /= scale;
    }
}
