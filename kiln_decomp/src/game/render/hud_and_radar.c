/* HUD panel tiling, pause/menu framebuffer transitions, and formatted bitmap text renderer. */
#include "game_api.h"
#include "render/hud_and_radar.h"

/* Converts a 32-bit guest/segment address to a generic pointer without a pointer cast. */
static void *Hud_AddrToPtr(u32 addr) {
    BhHudAddrConv conv;

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer to a 32-bit address word without a pointer cast. */
static u32 Hud_PtrToAddr(void *ptr) {
    BhHudAddrConv conv;

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Hud_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Hud_AddrToPtr(gBhState_0023);
    HudAndRadarBhHudGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(HudAndRadarBhHudGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Returns the pointer to the HUD text state block anchored at gBhState_0221. */
static BhHudTextState *Hud_GetTextState(void) {
    void *state_raw = &gBhState_0221;

    return state_raw;
}

/* Returns the signed advance width for the font space glyph at gBhConst_0045. */
static s8 Hud_GetSpaceAdvance(void) {
    void *adv_raw = &gBhConst_0045;
    const s8 *adv_ptr = adv_raw;

    return *adv_ptr;
}

/* Copies the active framebuffer to the inactive framebuffer using the shared copy helper. */
static void Hud_CopyActiveFramebuffer(void) {
    void *fb_raw = &gBhState_0269;
    BhHudFrameBufferPair *fb_pair = fb_raw;
    u32 active_idx = gBhConst_0050;
    BhHudFnBridge bridge;

    bridge.void_fn = BhMemory_CopyFramebufferWords;
    bridge.copy_fb_fn(
        Hud_AddrToPtr(fb_pair->buffers[active_idx]),
        Hud_AddrToPtr(fb_pair->buffers[1U - active_idx])
    );
}

/* Emits one 16-bit or 8-bit panel quadrant texture load and scaled texrect primitive. */
static void Hud_EmitPanelTile(
    void *tex_ptr,
    u32 timg_cmd,
    u32 load_tile_cmd,
    u32 load_block_words,
    u32 draw_tile_cmd,
    u32 rect_word0,
    u32 rect_word1,
    u32 st_word1,
    u32 step_word1
) {
    Hud_EmitGfxCmd(timg_cmd, Hud_PtrToAddr(tex_ptr));
    Hud_EmitGfxCmd(load_tile_cmd, BH_HUD_GFX_TMEM_ADDR_LOAD);
    Hud_EmitGfxCmd(BH_HUD_GFX_LOAD_SYNC, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_LOAD_BLOCK, load_block_words);
    Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
    Hud_EmitGfxCmd(draw_tile_cmd, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_TILE_SIZE, BH_HUD_GFX_TILE_SIZE_16X16);
    Hud_EmitGfxCmd(rect_word0, rect_word1);
    Hud_EmitGfxCmd(BH_HUD_GFX_RDPHALF_1, st_word1);
    Hud_EmitGfxCmd(BH_HUD_GFX_RDPHALF_2, step_word1);
}

/* Reads the next 4-byte aligned s32 argument from the variadic argument cursor. */
static s32 Hud_NextArgS32(BhHudVaCursor *cursor) {
    BhHudAddrConv conv;
    s32 *val_ptr;
    s32 val;

    conv.ptr = cursor->ptr;
    conv.addr = (conv.addr + 3U) & ~(uintptr_t)3U;
    val_ptr = conv.ptr;
    val = *val_ptr;
    conv.ptr = val_ptr + 1;
    cursor->ptr = conv.ptr;
    return val;
}

/* Reads the next 4-byte aligned pointer argument from the variadic argument cursor. */
static u8 *Hud_NextArgStr(BhHudVaCursor *cursor) {
    BhHudAddrConv conv;
    u8 **ptr_slot;
    u8 *val;

    conv.ptr = cursor->ptr;
    conv.addr = (conv.addr + 3U) & ~(uintptr_t)3U;
    ptr_slot = conv.ptr;
    val = *ptr_slot;
    conv.ptr = ptr_slot + 1;
    cursor->ptr = conv.ptr;
    return val;
}

/* Reads the next 8-byte aligned f64 argument from the variadic argument cursor. */
static f64 Hud_NextArgF64(BhHudVaCursor *cursor) {
    BhHudAddrConv conv;
    f64 *val_ptr;
    f64 val;

    conv.ptr = cursor->ptr;
    conv.addr = (conv.addr + 7U) & ~(uintptr_t)7U;
    val_ptr = conv.ptr;
    val = *val_ptr;
    conv.ptr = val_ptr + 1;
    cursor->ptr = conv.ptr;
    return val;
}

/* Emits the decimal digits of a non-negative integer into the formatted text buffer. */
static u8 *Hud_AppendDecimalDigits(u8 *out, s32 value) {
    s32 divisor = BH_HUD_DEC_DIVISOR_INIT;

    while ((((value / divisor) % 10) == 0) && (divisor >= 2)) {
        divisor /= 10;
    }

    while (divisor != 0) {
        *out = (u8)(((value / divisor) % 10) + '0');
        out += 1;
        divisor /= 10;
    }

    return out;
}

/* Maps an inline '%0'..'%'5' color tag digit to its control code byte, or 0 if invalid. */
static u8 Hud_MapInlineColorTag(u8 tag) {
    switch (tag) {
    case BH_HUD_FMT_COLOR_0:
        return BH_HUD_CTRL_COLOR_1;
    case BH_HUD_FMT_COLOR_1:
        return BH_HUD_CTRL_COLOR_2;
    case BH_HUD_FMT_COLOR_2:
        return BH_HUD_CTRL_COLOR_3;
    case BH_HUD_FMT_COLOR_3:
        return BH_HUD_CTRL_COLOR_4;
    case BH_HUD_FMT_COLOR_4:
        return BH_HUD_CTRL_COLOR_5;
    case BH_HUD_FMT_COLOR_5:
        return BH_HUD_CTRL_COLOR_6;
    default:
        return 0U;
    }
}

/* Emits a primitive RGBA color command into the display list. */
static void Hud_EmitPrimColor(u8 r, u8 g, u8 b, u8 a) {
    u32 rgba = ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | (u32)a;

    Hud_EmitGfxCmd(BH_HUD_GFX_SET_PRIM_COLOR, rgba);
}

/* Interpolates a single 8-bit color channel during text color fade. */
static u8 Hud_LerpColorChannel(s16 start_val, s16 end_val, f64 t) {
    return (u8)(s32)((f64)end_val - ((f64)(f32)(end_val - start_val) * t));
}

/* Packs a screen coordinate into a 12-bit fixed-point texrect word pair. */
static u32 Hud_PackCoordPair(s32 x, s32 y) {
    return (((u32)x & 0xFFFU) << 12) | ((u32)y & 0xFFFU);
}

void Render_Routine_050(s32 x0, s32 y0, s32 x1, s32 y1, u8 mode) {
    u8 *base_tex;
    u8 *overlay_tex;
    u32 height;
    s32 s_span = 0;
    s32 t_span = 0;
    s32 dsdx = 0;
    s32 dtdy = 0;
    s32 mid_x;
    s32 mid_y;
    u32 rect0_w0;
    u32 rect0_w1;
    u32 rect1_w0;
    u32 rect1_w1;
    u32 rect2_w0;
    u32 rect2_w1;
    u32 rect3_w0;
    u32 rect3_w1;
    u32 st0;
    u32 st1;
    u32 st2;
    u32 st3;
    u32 step0;
    u32 step1;
    u32 step2;
    u32 step3;

    height = (u32)(y1 - y0);
    switch (mode) {
    case BH_HUD_PANEL_MODE_0:
        base_tex = gRspSegment_0016;
        s_span = (x1 - x0) * 4;
        t_span = (s32)height * 4;
        dsdx = BH_HUD_PANEL_DSDX_DEFAULT;
        dtdy = BH_HUD_PANEL_DSDX_DEFAULT;
        break;
    case BH_HUD_PANEL_MODE_1:
    case BH_HUD_PANEL_MODE_2:
        base_tex = gRspSegment_0015;
        s_span = (x1 - x0) * 4;
        t_span = (s32)height * 4;
        dsdx = BH_HUD_PANEL_DSDX_DEFAULT;
        dtdy = BH_HUD_PANEL_DSDX_DEFAULT;
        break;
    case BH_HUD_PANEL_MODE_3:
        base_tex = gRspSegment_0016;
        s_span = (x1 - x0) * 8;
        t_span = (s32)height * 8;
        dsdx = BH_HUD_PANEL_DSDX_ZOOMED;
        dtdy = BH_HUD_PANEL_DSDX_ZOOMED;
        break;
    default:
        base_tex = gRspSegment_0016;
        break;
    }

    if (height >= BH_HUD_PANEL_HEIGHT_THRESH) {
        base_tex = gRspSegment_0016;
    }

    mid_x = (s32)((u32)(x0 + x1) >> 1);
    mid_y = (s32)((u32)(y0 + y1) >> 1);

    rect0_w0 = BH_HUD_GFX_TEXRECT_HI | Hud_PackCoordPair(mid_x, mid_y);
    rect0_w1 = Hud_PackCoordPair(x0, y0);
    rect1_w0 = BH_HUD_GFX_TEXRECT_HI | Hud_PackCoordPair(x1, mid_y);
    rect1_w1 = Hud_PackCoordPair(mid_x, y0);
    rect2_w0 = BH_HUD_GFX_TEXRECT_HI | Hud_PackCoordPair(mid_x, y1);
    rect2_w1 = Hud_PackCoordPair(x0, mid_y);
    rect3_w0 = BH_HUD_GFX_TEXRECT_HI | Hud_PackCoordPair(x1, y1);
    rect3_w1 = Hud_PackCoordPair(mid_x, mid_y);

    st0 = 0U;
    st1 = (u32)s_span << 16;
    st2 = (u32)t_span & 0xFFFFU;
    st3 = st1 | st2;

    step0 = ((u32)dsdx << 16) | ((u32)dtdy & 0xFFFFU);
    step1 = ((u32)(-dsdx) << 16) | ((u32)dtdy & 0xFFFFU);
    step2 = ((u32)dsdx << 16) | ((u32)(-dtdy) & 0xFFFFU);
    step3 = ((u32)(-dsdx) << 16) | ((u32)(-dtdy) & 0xFFFFU);

    Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_L, BH_HUD_GFX_MODE_OPA_HUD);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_COMBINE, BH_HUD_GFX_COMB_DECAL_PANEL);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_H, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_COMB_KEY, 0U);

    Hud_EmitPanelTile(
        base_tex,
        BH_HUD_GFX_SET_TIMG_16B, BH_HUD_GFX_SET_TILE_LOAD_16, BH_HUD_GFX_LOAD_BLK_PANEL,
        BH_HUD_GFX_SET_TILE_DRAW_16, rect0_w0, rect0_w1, st0, step0
    );
    Hud_EmitPanelTile(
        base_tex + (1U * BH_HUD_PANEL_TILE_STRIDE),
        BH_HUD_GFX_SET_TIMG_16B, BH_HUD_GFX_SET_TILE_LOAD_16, BH_HUD_GFX_LOAD_BLK_PANEL,
        BH_HUD_GFX_SET_TILE_DRAW_16, rect1_w0, rect1_w1, st1, step1
    );
    Hud_EmitPanelTile(
        base_tex + (2U * BH_HUD_PANEL_TILE_STRIDE),
        BH_HUD_GFX_SET_TIMG_16B, BH_HUD_GFX_SET_TILE_LOAD_16, BH_HUD_GFX_LOAD_BLK_PANEL,
        BH_HUD_GFX_SET_TILE_DRAW_16, rect2_w0, rect2_w1, st2, step2
    );
    Hud_EmitPanelTile(
        base_tex + (3U * BH_HUD_PANEL_TILE_STRIDE),
        BH_HUD_GFX_SET_TIMG_16B, BH_HUD_GFX_SET_TILE_LOAD_16, BH_HUD_GFX_LOAD_BLK_PANEL,
        BH_HUD_GFX_SET_TILE_DRAW_16, rect3_w0, rect3_w1, st3, step3
    );
    Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);

    if ((mode == BH_HUD_PANEL_MODE_2) || (mode == BH_HUD_PANEL_MODE_0) || (mode == BH_HUD_PANEL_MODE_3)) {
        Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_L, BH_HUD_GFX_MODE_XLU_OVERLAY);
        Hud_EmitGfxCmd(BH_HUD_GFX_COMB_PANEL_OVL, BH_HUD_GFX_COMB_PANEL_OVL_L);

        if ((mode == BH_HUD_PANEL_MODE_0) || (height >= BH_HUD_PANEL_HEIGHT_THRESH)) {
            overlay_tex = gRspSegment_0018;
        } else {
            overlay_tex = gRspSegment_0017;
        }

        Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_H, 0U);
        Hud_EmitPanelTile(
            overlay_tex,
            BH_HUD_GFX_SET_TIMG_8B, BH_HUD_GFX_SET_TILE_LOAD_8, BH_HUD_GFX_LOAD_BLK_OVL,
            BH_HUD_GFX_SET_TILE_DRAW_8, rect0_w0, rect0_w1, st0, step0
        );
        Hud_EmitPanelTile(
            overlay_tex + (1U * BH_HUD_PANEL_OVERLAY_STRIDE),
            BH_HUD_GFX_SET_TIMG_8B, BH_HUD_GFX_SET_TILE_LOAD_8, BH_HUD_GFX_LOAD_BLK_OVL,
            BH_HUD_GFX_SET_TILE_DRAW_8, rect1_w0, rect1_w1, st1, step1
        );
        Hud_EmitPanelTile(
            overlay_tex + (2U * BH_HUD_PANEL_OVERLAY_STRIDE),
            BH_HUD_GFX_SET_TIMG_8B, BH_HUD_GFX_SET_TILE_LOAD_8, BH_HUD_GFX_LOAD_BLK_OVL,
            BH_HUD_GFX_SET_TILE_DRAW_8, rect2_w0, rect2_w1, st2, step2
        );
        Hud_EmitPanelTile(
            overlay_tex + (3U * BH_HUD_PANEL_OVERLAY_STRIDE),
            BH_HUD_GFX_SET_TIMG_8B, BH_HUD_GFX_SET_TILE_LOAD_8, BH_HUD_GFX_LOAD_BLK_OVL,
            BH_HUD_GFX_SET_TILE_DRAW_8, rect3_w0, rect3_w1, st3, step3
        );
        Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
    }
}

s32 Render_Routine_051(s32 use_alt_entry) {
    s32 result;

    BhDisplay_FinishFrameList();
    Render_Routine_028();
    Hud_CopyActiveFramebuffer();
    BhDisplay_FinishFrameList();
    Render_Routine_028();
    Core_Routine_040(gBhState_0308, gBhState_0309);
    Core_Routine_041(1);
    BhDisplay_FinishFrameList();
    Render_Routine_046();
    Core_Routine_052();
    Loader_LoadFrontendOverlay();

    if (use_alt_entry != 0) {
        result = BhOverlay_InvokeActiveEntry(BH_HUD_FRONTEND_STATE_9);
    } else {
        result = BhOverlay_InvokeActiveEntry(BH_HUD_FRONTEND_STATE_E);
    }

    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    Render_Routine_047();
    Loader_LoadGameOverlay();
    Loader_VerifyModelBudget(gBhState_0160);
    gBhState_0068 = 1;
    Render_Routine_028();

    return result;
}

s32 Render_Routine_052(void) {
    s32 result;

    BhDisplay_FinishFrameList();
    Render_Routine_028();
    Hud_CopyActiveFramebuffer();
    Render_Routine_058();
    BhDisplay_FinishFrameList();
    Render_Routine_028();
    Core_Routine_040(gBhState_0308, gBhState_0309);
    Core_Routine_041(1);
    BhDisplay_FinishFrameList();
    Core_Routine_052();
    Loader_LoadFrontendOverlay();
    Render_Routine_046();

    result = BhOverlay_InvokeActiveEntry(BH_HUD_FRONTEND_STATE_B);

    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    Render_Routine_047();
    Loader_LoadGameOverlay();

    if ((gBhState_0039 == BH_HUD_GAME_MODE_2) && (gBhState_0004 != BH_HUD_GAME_SUBSTATE_5)) {
        Loader_VerifyModelBudget(BH_HUD_MODEL_BUDGET_6);
    } else {
        Loader_VerifyModelBudget(gBhState_0160);
    }

    gBhState_0068 = 1;
    Render_Routine_028();
    Audio_Routine_026();

    return result;
}

void Render_Routine_053(void) {
    BhHudTextState *text_state = Hud_GetTextState();
    f32 eye_x = (f32)gBhState_0240;
    f32 eye_y = (f32)gBhState_0241;

    gBhState_0248 = 0;
    guOrtho(
        &gBhState_0217,
        0.0f,
        (f32)BH_HUD_SCREEN_WIDTH_LORES,
        (f32)BH_HUD_SCREEN_HEIGHT_LORES,
        0.0f,
        0.0f,
        1000.0f,
        1.0f
    );
    guLookAt(&gBhState_0218, eye_x, eye_y, 1.0f, eye_x, eye_y, 0.0f, 0.0f, 1.0f, 0.0f);

    gBhState_0242 = 0;
    gBhState_0224 = 0;
    gBhState_0226 = 0xFF;
    gBhState_0228 = 0;
    gBhState_0230 = 0;
    gBhState_0231 = 0;
    gBhState_0233 = 0;
    gBhState_0235 = 0;
    gBhState_0237 = 0;
    gBhState_0222 = 0;
    gBhState_0223 = 0;
    text_state->scale_x = 1.0f;
    text_state->scale_y = 1.0f;
    gBhState_0240 = 0;
    gBhState_0241 = 0;
    gBhState_0246 = BH_HUD_DEFAULT_LEFT_MARGIN;
    gBhState_0247 = BH_HUD_DEFAULT_RIGHT_MARGIN;

    Render_Routine_058();
}

s16 Render_Routine_054(void *text_buf, s16 start_offset) {
    void *remap_raw = &gBhConst_0036;
    const s16 *remap_table = remap_raw;
    void *glyphs_raw = &gBhConst_0044;
    const BhHudFontGlyph *glyphs = glyphs_raw;
    u8 *buf = text_buf;
    u8 *cursor = buf + start_offset;
    u8 ch = *cursor;
    s16 width = 0;

    while ((ch != BH_HUD_CTRL_NEWLINE) && (ch != BH_HUD_CTRL_NULL)) {
        if ((s32)ch >= BH_HUD_GLYPH_MIN_CHAR) {
            if ((s32)ch < BH_HUD_GLYPH_MULTIBYTE_MIN) {
                if ((width != 0) || (ch != BH_HUD_GLYPH_MIN_CHAR)) {
                    if ((s32)ch >= BH_HUD_GLYPH_EXT_WIDTH_MIN) {
                        width += glyphs[remap_table[ch] + BH_HUD_FONT_REMAP_BASE].advance_width;
                    } else {
                        width += glyphs[ch + BH_HUD_FONT_ASCII_BASE].advance_width;
                    }
                }
            } else {
                s32 ext_idx = ((ch & 0x7F) << 8) + cursor[1];
                width += glyphs[ext_idx].advance_width;
                cursor += 1;
            }
        } else {
            switch (ch) {
            case BH_HUD_CTRL_ALPHA:
                cursor += 1;
                break;
            case BH_HUD_CTRL_POS:
            case BH_HUD_CTRL_OFFSET_Y:
            case BH_HUD_CTRL_OFFSET_X:
                cursor += 2;
                break;
            case BH_HUD_CTRL_COLOR:
                cursor += 3;
                break;
            case BH_HUD_CTRL_SCISSOR:
                cursor += 4;
                break;
            default:
                break;
            }
        }

        ch = cursor[1];
        cursor += 1;
    }

    return width;
}

void Render_Routine_055(s16 value, void *out_pair) {
    BhHudPackedCoord *pair = out_pair;
    s16 scaled = (s16)(value * 2);
    s8 hi = (s8)(scaled >> 8);
    u8 lo = (u8)(scaled & 0xFF);

    if (hi >= 0) {
        hi = (s8)(hi + 1);
    }
    lo = (u8)((lo + 1U) & 0xFFU);

    pair->hi = hi;
    pair->lo = lo;
}

s16 Render_Routine_056(void *in_pair) {
    const BhHudPackedCoord *pair = in_pair;
    s8 hi = pair->hi;
    u8 lo = pair->lo;

    if (hi > 0) {
        hi = (s8)(hi - 1);
    }
    if (lo > 0U) {
        lo = (u8)((lo - 1U) & 0xFFU);
    }

    return (s16)((s16)(((s16)hi << 8) + lo) / 2);
}

void Render_Routine_057(u8 *fmt, void *va_slot0, s32 va_slot1, void *va_slot2) {
    void *buf_raw = &gBhState_0219;
    u8 *buf = buf_raw;
    u8 *out = buf + gBhState_0221;
    u8 *scan = fmt;
    BhHudVaCursor cursor;

    (void)va_slot1;
    (void)va_slot2;

    cursor.ptr = &va_slot0;

    while (*scan != '\0') {
        if (*scan == '%') {
            scan += 1;
            {
                u8 mapped = Hud_MapInlineColorTag(*scan);
                if (mapped != 0U) {
                    scan[-1] = 0U;
                    scan[0] = mapped;
                    scan += 1;
                }
            }
        } else {
            scan += 1;
        }
    }

    scan = fmt;
    while (*scan != '\0') {
        s32 precision = BH_HUD_FMT_PRECISION_DEF;
        u8 ch = *scan;

        if (ch != '%') {
            *out = ch;
            out += 1;
        } else {
            u8 spec = scan[1];
            scan += 1;
            if ((spec >= '0') && (spec <= '9')) {
                precision = (s32)(spec - '0');
                spec = scan[1];
                scan += 1;
            }

            if (spec == '\0') {
                scan += 1;
                continue;
            }

            switch (spec) {
            case BH_HUD_SPEC_CHAR:
                *out = (u8)Hud_NextArgS32(&cursor);
                out += 1;
                break;

            case BH_HUD_SPEC_INT: {
                s32 val = Hud_NextArgS32(&cursor);

                if (val < 0) {
                    *out = '-';
                    out += 1;
                    val = -val;
                }
                out = Hud_AppendDecimalDigits(out, val);
                break;
            }

            case BH_HUD_SPEC_FLOAT: {
                f64 val = Hud_NextArgF64(&cursor);
                s32 int_part = 0;
                u32 frac_part = 0U;
                s32 frac_bits_raw = 0;
                u32 frac_div = 1U;
                s32 i;

                Render_Routine_006((f32)val, precision, &int_part, &frac_bits_raw);
                frac_part = (u32)frac_bits_raw;

                if (int_part < 0) {
                    *out = '-';
                    out += 1;
                    int_part = -int_part;
                }

                out = Hud_AppendDecimalDigits(out, int_part);
                *out = '.';
                out += 1;

                for (i = 1; i < precision; i++) {
                    frac_div *= 10U;
                }

                while (frac_div != 0U) {
                    *out = (u8)(((frac_part / frac_div) % 10U) + '0');
                    out += 1;
                    frac_div = (u32)((s32)frac_div / 10);
                }
                break;
            }

            case BH_HUD_SPEC_INDENT:
                *out = BH_HUD_CTRL_INDENT;
                out += 1;
                break;

            case BH_HUD_SPEC_RESET_COLOR:
                *out = BH_HUD_CTRL_FADE_COLOR;
                out += 1;
                break;

            case BH_HUD_SPEC_STR: {
                u8 *str = Hud_NextArgStr(&cursor);

                while (*str != '\0') {
                    if (*str == '%') {
                        u8 mapped = Hud_MapInlineColorTag(str[1]);
                        if (mapped != 0U) {
                            *out = mapped;
                            out += 1;
                            str += 2;
                        } else {
                            *out = '%';
                            out += 1;
                            str += 1;
                        }
                    } else {
                        *out = *str;
                        out += 1;
                        str += 1;
                    }
                }
                break;
            }

            case BH_HUD_SPEC_CURSOR_AT: {
                s32 col = Hud_NextArgS32(&cursor);
                s32 row = Hud_NextArgS32(&cursor);

                gBhState_0238 = (s16)col;
                gBhState_0245 = (s16)(((row * BH_HUD_LINE_STEP_Y) + BH_HUD_DEFAULT_CURSOR_Y) >> 2);

                if (gBhState_0238 == BH_HUD_ALIGN_CENTER) {
                    out[0] = BH_HUD_CTRL_NEWLINE;
                    out[1] = BH_HUD_CTRL_CENTER;
                    out[2] = (u8)gBhState_0245;
                    out += 3;
                } else if (gBhState_0238 == BH_HUD_ALIGN_RIGHT) {
                    out[0] = BH_HUD_CTRL_NEWLINE;
                    out[1] = BH_HUD_CTRL_RIGHT;
                    out[2] = (u8)gBhState_0245;
                    out += 3;
                } else {
                    gBhState_0244 = (s16)((Hud_GetSpaceAdvance() * gBhState_0238) + gBhState_0246);
                    out[0] = BH_HUD_CTRL_NEWLINE;
                    out[1] = BH_HUD_CTRL_POS;
                    out[2] = (u8)(gBhState_0244 >> 2);
                    out[3] = (u8)gBhState_0245;
                    out += 4;
                }
                break;
            }

            case BH_HUD_SPEC_COLOR: {
                s32 r = Hud_NextArgS32(&cursor);
                s32 g = Hud_NextArgS32(&cursor);
                s32 b = Hud_NextArgS32(&cursor);

                out[0] = BH_HUD_CTRL_COLOR;
                out[1] = (u8)r;
                out[2] = (u8)g;
                out[3] = (u8)b;
                out += 4;
                break;
            }

            case BH_HUD_SPEC_ALPHA: {
                s32 a = Hud_NextArgS32(&cursor);

                out[0] = BH_HUD_CTRL_ALPHA;
                out[1] = (u8)a;
                out += 2;
                break;
            }

            case BH_HUD_SPEC_SCISSOR: {
                s32 x0 = Hud_NextArgS32(&cursor);
                s32 y0 = Hud_NextArgS32(&cursor);
                s32 x1 = Hud_NextArgS32(&cursor);
                s32 y1 = Hud_NextArgS32(&cursor);

                out[0] = BH_HUD_CTRL_SCISSOR;
                out[1] = (u8)(x0 >> 2);
                out[2] = (u8)(y0 >> 2);
                out[3] = (u8)(x1 >> 2);
                out[4] = (u8)(y1 >> 2);
                out += 5;
                break;
            }

            case BH_HUD_SPEC_OFFSET_X: {
                s16 x = (s16)(Hud_NextArgS32(&cursor) >> 2);

                out[0] = BH_HUD_CTRL_OFFSET_X;
                Render_Routine_055(x, out + 1);
                out += 3;
                break;
            }

            case BH_HUD_SPEC_OFFSET_Y: {
                s16 y = (s16)(Hud_NextArgS32(&cursor) >> 2);

                out[0] = BH_HUD_CTRL_OFFSET_Y;
                Render_Routine_055(y, out + 1);
                out += 3;
                break;
            }

            case BH_HUD_SPEC_SCALE_X: {
                s16 scale_x = (s16)Hud_NextArgS32(&cursor);

                out[0] = BH_HUD_CTRL_SCALE_X;
                Render_Routine_055(scale_x, out + 1);
                out += 3;
                break;
            }

            case BH_HUD_SPEC_SCALE_Y: {
                s16 scale_y = (s16)Hud_NextArgS32(&cursor);

                out[0] = BH_HUD_CTRL_SCALE_Y;
                Render_Routine_055(scale_y, out + 1);
                out += 3;
                break;
            }

            default:
                *out = spec;
                out += 1;
                break;
            }
        }
        scan += 1;
    }

    *out = '\0';
    gBhState_0221 = (u16)(out - buf);
}

s32 Render_Routine_058(void) {
    void *buf_raw = &gBhState_0219;
    u8 *buf = buf_raw;
    s32 i;

    gBhState_0222 = 0;
    gBhState_0223 = 0;
    gBhState_0221 = 0;
    gBhState_0238 = 0;
    gBhState_0239 = 0;
    gBhState_0244 = BH_HUD_DEFAULT_CURSOR_X;
    gBhState_0245 = BH_HUD_DEFAULT_CURSOR_Y;

    for (i = BH_HUD_TEXT_BUF_SIZE - 1; i > 0; i--) {
        buf[i] = 0U;
    }

    return 1;
}

void Render_Routine_059(void) {
    static const u8 kPresetRgb[6][3] = {
        { 0x96U, 0x96U, 0x96U },
        { 0xE6U, 0xE6U, 0xE6U },
        { 0x00U, 0xE6U, 0x00U },
        { 0xE6U, 0x00U, 0x00U },
        { 0xDCU, 0xDCU, 0x00U },
        { 0x00U, 0x00U, 0xDCU }
    };
    BhHudTextState *text_state = Hud_GetTextState();
    void *buf_raw = &gBhState_0219;
    u8 *text_buf = buf_raw;
    void *remap_raw = &gBhConst_0036;
    const s16 *remap_table = remap_raw;
    void *glyphs_raw = &gBhConst_0044;
    const BhHudFontGlyph *glyphs = glyphs_raw;
    s8 space_adv = Hud_GetSpaceAdvance();
    u8 alpha = 0xFFU;
    u8 r = 0xFFU;
    u8 g = 0xFFU;
    u8 b = 0xFFU;
    s16 scissor_x0 = 0;
    s16 scissor_y0 = 0;
    s16 scissor_x1;
    s16 scissor_y1;
    s16 cursor_x = 0;
    s16 cursor_y = 0;
    s32 center_mode = 0;
    s32 right_mode = 0;
    s16 idx = 0;

    gBhState_0246 = BH_HUD_DEFAULT_LEFT_MARGIN;
    gBhState_0247 = (s16)(gBhState_0308 - BH_HUD_DEFAULT_LEFT_MARGIN);
    if (gBhState_0068 == 0) {
        scissor_x1 = BH_HUD_SCREEN_WIDTH_HIRES;
        scissor_y1 = BH_HUD_SCREEN_HEIGHT_HIRES;
    } else {
        scissor_x1 = BH_HUD_SCREEN_WIDTH_LORES;
        scissor_y1 = BH_HUD_SCREEN_HEIGHT_LORES;
    }

    Hud_EmitGfxCmd(BH_HUD_GFX_SET_TEX_FILTER, BH_HUD_GFX_FILTER_CLEAR);
    Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_L, BH_HUD_GFX_MODE_OPA_HUD);
    Hud_EmitPrimColor(0xFFU, 0xFFU, 0xFFU, 0xFFU);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_TLUT_MODE, 0x2000U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_COMB_KEY, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SP_TEXTURE_ON, BH_HUD_GFX_TEXTURE_SCALE);
    Hud_EmitGfxCmd(BH_HUD_GFX_COMB_TEXT_HI, BH_HUD_GFX_COMB_TEXT_LO);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_H, 0xC000U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_TIMG_TLUT, Hud_PtrToAddr(&gArenaWork_0087));
    Hud_EmitGfxCmd(BH_HUD_GFX_TILE_SYNC, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_TILE_LOAD_TL, BH_HUD_GFX_TMEM_ADDR_LOAD);
    Hud_EmitGfxCmd(BH_HUD_GFX_LOAD_SYNC, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_LOAD_TLUT, BH_HUD_GFX_LOAD_TLUT_16);
    Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_TILE_SYNC, 0U);

    while ((s32)idx < (s32)gBhState_0221) {
        u8 ch = text_buf[idx];
        s16 glyph_idx = (s16)(ch + BH_HUD_FONT_ASCII_BASE);

        if (glyph_idx == BH_HUD_FONT_SPACE_GLYPH) {
            cursor_x = (s16)(cursor_x + space_adv);
            idx = (s16)(idx + 1);
            continue;
        }

        if ((s32)ch >= BH_HUD_GLYPH_MIN_CHAR) {
            const BhHudFontGlyph *glyph;
            s16 draw_x;
            s16 line_y;
            s16 draw_y;

            if ((s32)ch >= BH_HUD_GLYPH_EXT_BASE) {
                glyph_idx = (s16)(remap_table[ch] + BH_HUD_FONT_REMAP_BASE);
            }

            glyph = &glyphs[glyph_idx];
            draw_x = (s16)(cursor_x + gBhState_0222);
            line_y = (s16)(cursor_y + glyph->y_offset);
            draw_y = (s16)(line_y + gBhState_0223);

            if (((draw_x + BH_HUD_GLYPH_CELL_PX) >= scissor_x0) && (draw_x <= scissor_x1) &&
                ((draw_y + BH_HUD_GLYPH_CELL_PX) >= scissor_y0) && (draw_y <= scissor_y1)) {
                u8 *glyph_tex = &gArenaWork_0085 + ((s32)glyph_idx * BH_HUD_GLYPH_SIZE_BYTES);
                s32 rect_x1 = (s32)((((f32)(cursor_x + BH_HUD_GLYPH_CELL_PX) * text_state->scale_x) + (f32)gBhState_0222) * 4.0f);
                s32 rect_y1 = (s32)((((f32)(line_y + BH_HUD_GLYPH_CELL_PX) * text_state->scale_y) + (f32)gBhState_0223) * 4.0f);
                s32 rect_x0 = (s32)((((f32)cursor_x * text_state->scale_x) + (f32)gBhState_0222) * 4.0f);
                s32 rect_y0 = (s32)((((f32)line_y * text_state->scale_y) + (f32)gBhState_0223) * 4.0f);
                s32 dsdx = (s32)(BH_HUD_SCALE_UNIT / text_state->scale_x);
                s32 dtdy = (s32)(BH_HUD_SCALE_UNIT / text_state->scale_y);

                Hud_EmitGfxCmd(BH_HUD_GFX_SET_TIMG_4B, Hud_PtrToAddr(glyph_tex));
                Hud_EmitGfxCmd(BH_HUD_GFX_SET_TILE_LOAD_4, BH_HUD_GFX_TMEM_ADDR_DRAW4);
                Hud_EmitGfxCmd(BH_HUD_GFX_LOAD_SYNC, 0U);
                Hud_EmitGfxCmd(BH_HUD_GFX_LOAD_BLOCK, BH_HUD_GFX_LOAD_BLK_GLYPH);
                Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
                Hud_EmitGfxCmd(BH_HUD_GFX_SET_TILE_DRAW_4, 0x00080200U);
                Hud_EmitGfxCmd(BH_HUD_GFX_SET_TILE_SIZE, BH_HUD_GFX_TILE_SIZE_16X16);
                Hud_EmitGfxCmd(
                    BH_HUD_GFX_TEXRECT_HI | Hud_PackCoordPair(rect_x1, rect_y1),
                    Hud_PackCoordPair(rect_x0, rect_y0)
                );
                Hud_EmitGfxCmd(BH_HUD_GFX_RDPHALF_1, 0U);
                Hud_EmitGfxCmd(BH_HUD_GFX_RDPHALF_2, ((u32)dsdx << 16) | ((u32)dtdy & 0xFFFFU));
                Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
            }

            cursor_x = (s16)(cursor_x + glyph->advance_width);
            idx = (s16)(idx + 1);
            continue;
        }

        switch (ch) {
        case BH_HUD_CTRL_NEWLINE:
            if ((center_mode != 0) || (right_mode != 0)) {
                s16 line_width = Render_Routine_054(text_buf, (s16)(idx + 1));
                if (center_mode != 0) {
                    cursor_x = (s16)(gBhState_0246 + (((gBhState_0247 - gBhState_0246) - line_width) / 2));
                } else {
                    cursor_x = (s16)((gBhState_0247 - line_width) - space_adv);
                }
            } else {
                cursor_x = (s16)(space_adv + gBhState_0246);
            }
            cursor_y = (s16)(cursor_y + BH_HUD_LINE_STEP_Y);
            break;

        case BH_HUD_CTRL_CENTER: {
            s16 line_width;

            idx = (s16)(idx + 1);
            cursor_y = (s16)(text_buf[idx] * 4);
            center_mode = 1;
            line_width = Render_Routine_054(text_buf, (s16)(idx + 1));
            cursor_x = (s16)(gBhState_0246 + (((gBhState_0247 - gBhState_0246) - line_width) / 2));
            break;
        }

        case BH_HUD_CTRL_RIGHT: {
            s16 line_width;

            idx = (s16)(idx + 1);
            cursor_y = (s16)(text_buf[idx] * 4);
            right_mode = 1;
            line_width = Render_Routine_054(text_buf, (s16)(idx + 1));
            cursor_x = (s16)((gBhState_0247 - line_width) - space_adv);
            break;
        }

        case BH_HUD_CTRL_POS: {
            s8 pos_x = (s8)text_buf[idx + 1];
            s8 pos_y = (s8)text_buf[idx + 2];

            center_mode = 0;
            cursor_x = (s16)(pos_x * 4);
            cursor_y = (s16)(pos_y * 4);
            idx = (s16)(idx + 2);
            break;
        }

        case BH_HUD_CTRL_INDENT:
            gBhState_0242 = 0;
            break;

        case BH_HUD_CTRL_COLOR_1:
        case BH_HUD_CTRL_COLOR_2:
        case BH_HUD_CTRL_COLOR_3:
        case BH_HUD_CTRL_COLOR_4:
        case BH_HUD_CTRL_COLOR_5:
        case BH_HUD_CTRL_COLOR_6: {
            s32 preset_idx = (s32)ch - BH_HUD_CTRL_COLOR_1;

            r = kPresetRgb[preset_idx][0];
            g = kPresetRgb[preset_idx][1];
            b = kPresetRgb[preset_idx][2];
            Hud_EmitPrimColor(r, g, b, 0xFFU);
            break;
        }

        case BH_HUD_CTRL_FADE_COLOR: {
            s32 fade_step;

            Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
            fade_step = (gBhState_0248 != 0) ? BH_HUD_FADE_STEPS : ((gBhState_0212 - gBhState_0243) - gBhState_0242);

            if (fade_step < 0) {
                r = gBhState_0225;
                g = gBhState_0227;
                b = gBhState_0229;
                alpha = (u8)gBhState_0230;
            } else if (fade_step >= BH_HUD_FADE_STEPS) {
                r = gBhState_0232;
                g = gBhState_0234;
                b = gBhState_0236;
                alpha = (u8)gBhState_0237;
            } else {
                f64 t = (f64)(f32)((0xFF - (fade_step * BH_HUD_FADE_STEPS)) & 0xFF) / 255.0;

                r = Hud_LerpColorChannel(gBhState_0224, gBhState_0231, t);
                g = Hud_LerpColorChannel(gBhState_0226, gBhState_0233, t);
                b = Hud_LerpColorChannel(gBhState_0228, gBhState_0235, t);
                alpha = Hud_LerpColorChannel(gBhState_0230, gBhState_0237, t);
            }

            Hud_EmitPrimColor(r, g, b, alpha);
            gBhState_0242 += 4;
            break;
        }

        case BH_HUD_CTRL_COLOR:
            r = text_buf[idx + 1];
            g = text_buf[idx + 2];
            b = text_buf[idx + 3];
            idx = (s16)(idx + 3);
            Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
            Hud_EmitPrimColor(r, g, b, alpha);
            break;

        case BH_HUD_CTRL_ALPHA:
            alpha = text_buf[idx + 1];
            idx = (s16)(idx + 1);
            Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);
            Hud_EmitPrimColor(r, g, b, alpha);
            break;

        case BH_HUD_CTRL_SCISSOR: {
            s16 x0 = (s16)(text_buf[idx + 1] * 4);
            s16 y0 = (s16)(text_buf[idx + 2] * 4);
            s16 x1 = (s16)(text_buf[idx + 3] * 4);
            s16 y1 = (s16)(text_buf[idx + 4] * 4);

            idx = (s16)(idx + 4);
            Hud_EmitGfxCmd(
                BH_HUD_GFX_SET_SCISSOR | Hud_PackCoordPair((s32)((f32)x0 * 4.0f), (s32)((f32)y0 * 4.0f)),
                Hud_PackCoordPair((s32)((f32)x1 * 4.0f), (s32)((f32)y1 * 4.0f))
            );
            scissor_x0 = x0;
            scissor_y0 = y0;
            scissor_x1 = x1;
            scissor_y1 = y1;
            break;
        }

        case BH_HUD_CTRL_OFFSET_X:
            gBhState_0222 = Render_Routine_056(text_buf + idx + 1);
            idx = (s16)(idx + 2);
            break;

        case BH_HUD_CTRL_OFFSET_Y:
            gBhState_0223 = Render_Routine_056(text_buf + idx + 1);
            idx = (s16)(idx + 2);
            break;

        case BH_HUD_CTRL_SCALE_X:
            text_state->scale_x = (f32)((f64)Render_Routine_056(text_buf + idx + 1) * BH_HUD_SCALE_DIVISOR);
            if ((f64)text_state->scale_x < (f64)BH_HUD_MIN_SCALE) {
                text_state->scale_x = BH_HUD_MIN_SCALE;
            }
            idx = (s16)(idx + 2);
            break;

        case BH_HUD_CTRL_SCALE_Y:
            text_state->scale_y = (f32)((f64)Render_Routine_056(text_buf + idx + 1) * BH_HUD_SCALE_DIVISOR);
            if ((f64)text_state->scale_y < (f64)BH_HUD_MIN_SCALE) {
                text_state->scale_y = BH_HUD_MIN_SCALE;
            }
            idx = (s16)(idx + 2);
            break;

        default:
            break;
        }

        idx = (s16)(idx + 1);
    }

    Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_H, 0U);
    Hud_EmitGfxCmd(BH_HUD_GFX_SP_TEXTURE_OFF, BH_HUD_GFX_TEXTURE_SCALE);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_OTHERMODE_L, BH_HUD_GFX_MODE_RESET);
    Hud_EmitGfxCmd(BH_HUD_GFX_SET_COMBINE, BH_HUD_GFX_COMB_RESET_LO);
    Hud_EmitGfxCmd(BH_HUD_GFX_PIPE_SYNC, 0U);

    gBhState_0221 = 0U;
}
