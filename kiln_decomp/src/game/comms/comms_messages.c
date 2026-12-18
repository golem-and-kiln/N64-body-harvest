/* Dialogue message line wrapping, text layout, audio ducking, portrait DMA loading, and box prompt rendering. */
#include "game_api.h"
#include "comms/comms_messages.h"

/* Resolves a 32-bit address stored in a u32 global into a pointer without a pointer cast. */
static void *Comms_ResolveGlobalPtr(u32 addr) {
    BhMsgAddrConv conv;

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic data pointer to s32 * for Comms_Routine_014 without a pointer cast. */
static s32 *Comms_PtrToMsgPtr(void *ptr) {
    return ptr;
}

/* Converts a string literal pointer to s32 * for Comms_Routine_014 without a pointer cast. */
static s32 *Comms_ConstStrToMsgPtr(const char *str) {
    BhMsgConstStrConv conv;

    conv.cstr = str;
    return conv.msg_ptr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Comms_EmitGfxCmd(u32 w0, u32 w1) {
    BhMsgAddrConv conv;
    BhMsgGfxCmd *cmd;

    conv.addr = (uintptr_t)gBhState_0023;
    cmd = conv.ptr;
    conv.ptr = cmd + 1;
    gBhState_0023 = (u32)conv.addr;
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Computes the screen-space X coordinate for centering a measured dialogue line. */
static s16 Comms_ComputeLineOriginX(s16 line_width, const u8 *portrait_ids) {
    s16 half_width = line_width / 2;

    if ((gBhConst_0127 != 0) || (portrait_ids[gBhState_0359] == BH_MSG_PORTRAIT_NONE) || (gBhConst_0124 == 1)) {
        return (s16)((half_width * -4) + 0x1C8);
    }
    return (s16)((half_width * -4) + 0x154);
}

/* Emits a line-selection control sequence positioned according to total page line count. */
static void Comms_EmitLineSetup(s32 line_index, u8 *text_ptr) {
    void *fn_raw = Render_Routine_057;
    BhMsgFormatTextFn emit_text = fn_raw;
    s32 y_offset = (Comms_Routine_012(text_ptr) == 1) ? -0x3DC : -0x40C;

    emit_text("%i%@%X%Y", 0, line_index, 0, (gBhState_0309 * 4) + y_offset);
}

/* Advances dialogue playback to the next page offset and resets mouth animation state. */
static void Comms_AdvanceToNextPage(void) {
    Render_Routine_061(0);
    gBhState_0364 = gBhState_0365;
    gBhState_0243 = gBhState_0212;
    gBhState_0373 = 0;
}

/* Emits the flashing prompt arrow texture rectangle at the bottom-right of the dialogue box. */
static void Comms_EmitPromptArrow(u8 portrait_id, u32 pulse_alpha) {
    BhMsgAddrConv palette_addr;
    BhMsgAddrConv tex_addr;
    u32 prim_rgba;
    s16 arrow_x;
    s16 arrow_y;
    u32 x0_fx;
    u32 y0_fx;
    u32 x1_fx;
    u32 y1_fx;

    Comms_EmitGfxCmd(0xB6000000U, 0x00023001U);
    Comms_EmitGfxCmd(0xE7000000U, 0U);
    Comms_EmitGfxCmd(0xB900031DU, 0x00504240U);
    Comms_EmitGfxCmd(0xBA000C02U, 0x00002000U);
    Comms_EmitGfxCmd(0xBA001301U, 0U);

    prim_rgba =
        ((u32)gBhState_0231 << 24) |
        (((u32)gBhState_0233 & 0xFFU) << 16) |
        (((u32)gBhState_0235 & 0xFFU) << 8) |
        (pulse_alpha & 0xFFU);
    Comms_EmitGfxCmd(0xFA000000U, prim_rgba);

    Comms_EmitGfxCmd(0xBB000001U, 0x80008000U);
    Comms_EmitGfxCmd(0xFC119623U, 0xFF2FFFFFU);
    Comms_EmitGfxCmd(0xBA000E02U, 0x0000C000U);

    palette_addr.ptr = &gArenaWork_0087;
    Comms_EmitGfxCmd(0xFD100000U, (u32)palette_addr.addr);
    Comms_EmitGfxCmd(0xE8000000U, 0U);
    Comms_EmitGfxCmd(0xF5000100U, 0x07000000U);
    Comms_EmitGfxCmd(0xE6000000U, 0U);
    Comms_EmitGfxCmd(0xF0000000U, 0x0703C000U);
    Comms_EmitGfxCmd(0xE7000000U, 0U);
    Comms_EmitGfxCmd(0xE8000000U, 0U);
    Comms_EmitGfxCmd(0xE7000000U, 0U);

    tex_addr.ptr = &gArenaWork_0086;
    Comms_EmitGfxCmd(0xFD500000U, (u32)tex_addr.addr);
    Comms_EmitGfxCmd(0xF5500000U, 0x07080200U);
    Comms_EmitGfxCmd(0xE6000000U, 0U);
    Comms_EmitGfxCmd(0xF3000000U, 0x0703F800U);
    Comms_EmitGfxCmd(0xE7000000U, 0U);
    Comms_EmitGfxCmd(0xF5400200U, 0x00080200U);
    Comms_EmitGfxCmd(0xF2000000U, 0x0003C03CU);

    if (portrait_id == BH_MSG_PORTRAIT_NONE) {
        arrow_x = (s16)((gBhState_0308 - 0x2D) * 4);
    } else {
        arrow_x = (s16)((gBhState_0308 - 0x6F) * 4);
    }
    arrow_y = (s16)((gBhState_0309 - 0x2A) * 4);

    x0_fx = (u32)arrow_x & 0xFFFU;
    y0_fx = (u32)arrow_y & 0xFFFU;
    x1_fx = (u32)(arrow_x + 0x40) & 0xFFFU;
    y1_fx = (u32)(arrow_y + 0x40) & 0xFFFU;

    Comms_EmitGfxCmd(0xE4000000U | (x1_fx << 12) | y1_fx, (x0_fx << 12) | y0_fx);
    Comms_EmitGfxCmd(0xB4000000U, 0x02000000U);
    Comms_EmitGfxCmd(0xB3000000U, 0xFC000400U);
    Comms_EmitGfxCmd(0xE7000000U, 0U);
    Comms_EmitGfxCmd(0xBA000E02U, 0U);
    Comms_EmitGfxCmd(0xBB000000U, 0x80008000U);
    Comms_EmitGfxCmd(0xB900031DU, 0x00552048U);
    Comms_EmitGfxCmd(0xFCFFFFFFU, 0xFFFE793CU);
    Comms_EmitGfxCmd(0xE7000000U, 0U);
}

void Comms_Routine_010(s16 mode) {
    void *scale_cfg_raw = &gBhConst_0110;
    const BhMsgSeqScaleTable *scale_cfg = scale_cfg_raw;
    void *global_fade_raw = &gBhConst_0089;
    BhMsgGlobalAudioFade *global_fade = global_fade_raw;
    void *active_raw = &gBhConst_0077;
    const s32 *channel_active = active_raw;
    void *fade_raw = &gBhConst_0088;
    const BhMsgSeqChannelFade *channel_fade = fade_raw;
    void *track_raw = &gBhConst_0086;
    const s8 *channel_tracks = track_raw;
    void *vol_raw = &gBhConst_0090;
    const s32 *track_volumes = vol_raw;
    void *players_raw = &gBhState_0338;
    void *const *seq_players = players_raw;
    void *set_vol_raw = __alSdk_80021F70;
    BhMsgSeqSetVolFn set_seq_volume = set_vol_raw;
    s16 ch;

    global_fade->seq_master_scale = scale_cfg->mode_scales[mode];
    for (ch = 0; ch < BH_MSG_CHANNEL_COUNT; ch++) {
        if ((channel_active[ch] == 1) && (channel_fade->active[ch] == 0)) {
            s16 scaled_vol = (s16)(s32)((f32)track_volumes[channel_tracks[ch]] * global_fade->seq_master_scale);

            set_seq_volume(seq_players[ch], scaled_vol);
        }
    }
}

void Comms_Routine_011(void) {
    void *pending_raw = &gBhConst_0072;
    s8 *pending_tracks = pending_raw;
    void *active_raw = &gBhConst_0077;
    const s32 *channel_active = active_raw;
    void *metric_raw = BhAudio_GetChannelMetric;
    BhMsgChannelMetricFn get_metric = metric_raw;
    s8 ch;

    for (ch = 0; ch < BH_MSG_CHANNEL_COUNT; ch++) {
        if ((pending_tracks[ch] != -1) && (channel_active[ch] == 0) && (get_metric(ch) == 0)) {
            Audio_Routine_020(pending_tracks[ch], ch);
            pending_tracks[ch] = -1;
        }
    }
}

s16 Comms_Routine_012(u8 *text) {
    const u8 *cur = text;
    u8 ch = *text;
    s16 line_breaks = 0;

    while ((ch != BH_MSG_CHAR_NEWLINE) && (ch != BH_MSG_CHAR_NULL) && (ch != BH_MSG_CHAR_PAGE_END)) {
        if ((ch == BH_MSG_CHAR_LINE_BREAK) && ((cur - text) >= 4)) {
            line_breaks += 1;
        }
        cur += 1;
        ch = *cur;
    }

    if ((gBhConst_0130 != 0) && (gBhState_0365 == BH_MSG_OFFSET_NONE) && (line_breaks == 1)) {
        line_breaks = 2;
    }
    return line_breaks;
}

s16 Comms_Routine_013(u8 *text, s16 max_len) {
    void *glyphs_raw = &gBhConst_0044;
    const BhFontGlyphMetric *glyphs = glyphs_raw;
    const u8 *cur = text;
    u8 ch = *text;
    s16 width = 0;
    s16 remaining;

    if ((ch == BH_MSG_CHAR_NEWLINE) || (ch == BH_MSG_CHAR_NULL) ||
        (ch == BH_MSG_CHAR_PAGE_END) || (ch == BH_MSG_CHAR_LINE_BREAK)) {
        return 0;
    }

    remaining = max_len - 1;
    if (remaining == 0) {
        return 0;
    }

    do {
        if (((s32)ch >= BH_FONT_GLYPH_MIN) && ((s32)ch < BH_FONT_GLYPH_MAX)) {
            if (ch == BH_MSG_CHAR_COLOR_CODE) {
                cur += 2;
                remaining -= 2;
                ch = *cur;
            }
            if ((width != 0) || (ch != BH_MSG_CHAR_SPACE) ||
                (ch != BH_MSG_CHAR_RADIO) || (ch != BH_MSG_CHAR_MAIL)) {
                width += glyphs[BH_FONT_ASCII_BASE + ch].advance_width;
            }
        }
        cur += 1;
        ch = *cur;
        if (ch == BH_MSG_CHAR_NEWLINE) {
            break;
        }
        remaining -= 1;
    } while ((ch != BH_MSG_CHAR_NULL) && (ch != BH_MSG_CHAR_PAGE_END) &&
             (ch != BH_MSG_CHAR_LINE_BREAK) && (remaining != 0));

    return width;
}

void Comms_Routine_014(s32 *msg_data) {
    void *msg_raw = msg_data;
    u8 *msg_bytes = msg_raw;
    const u16 *msg_offsets = Comms_ResolveGlobalPtr(gBhState_0357);
    const u8 *portrait_ids = Comms_ResolveGlobalPtr(gBhConst_0119);
    void *fn_raw = Render_Routine_057;
    BhMsgFormatTextFn emit_text = fn_raw;
    u8 word_buf[BH_MSG_WORD_BUF_SIZE];
    s32 word_len = 0;
    s32 page_done = 0;
    s32 line_index = 8;
    u16 msg_offset;
    u8 *cur_ptr;
    s16 line_width;
    s16 origin_x;
    u8 ch;

    gBhState_0360 = 0;
    if (gBhConst_0124 != 0) {
        msg_offset = gBhState_0364;
        cur_ptr = &msg_bytes[msg_offset];
        line_width = Comms_Routine_013(cur_ptr, 0);
    } else {
        msg_offset = msg_offsets[gBhState_0359] + gBhState_0364;
        cur_ptr = &msg_bytes[msg_offset];
        line_width = Comms_Routine_013(cur_ptr, (s16)(msg_offsets[gBhState_0359 + 1] - msg_offset));
    }

    ch = *cur_ptr;
    Comms_EmitLineSetup(7, cur_ptr);
    origin_x = Comms_ComputeLineOriginX(line_width, portrait_ids);
    emit_text("%X", (s32)origin_x);

    do {
        switch ((s32)ch) {
        case BH_MSG_CHAR_SPACE:
            gBhState_0360 += 1;
            word_buf[word_len] = '\0';
            word_len = 0;
            emit_text(" %r%s", word_buf);
            break;
        case BH_MSG_CHAR_LINE_BREAK:
        {
            u8 *next_line_ptr = cur_ptr + 1;
            s16 next_width;
            s16 next_x;

            gBhState_0360 += 1;
            word_buf[word_len] = '\0';
            word_len = 0;
            emit_text(" %r%s", word_buf);
            emit_text("%@", 0, line_index);
            line_index += 1;
            if (gBhConst_0124 != 0) {
                next_width = Comms_Routine_013(next_line_ptr, 0);
            } else {
                next_width = Comms_Routine_013(next_line_ptr, (s16)(msg_offsets[gBhState_0359 + 1] - msg_offset));
            }
            next_x = Comms_ComputeLineOriginX(next_width, portrait_ids);
            emit_text("%X", (s32)next_x);
            break;
        }
        case BH_MSG_CHAR_WAYPOINT:
        case BH_MSG_CHAR_COLOR_CODE:
            msg_offset += 2;
            cur_ptr += 2;
            break;
        case BH_MSG_CHAR_NULL:
        case BH_MSG_CHAR_PAGE_END:
            word_buf[word_len] = '\0';
            gBhState_0360 += 1;
            page_done = 1;
            word_len = 0;
            emit_text(" %r%s", word_buf);
            Comms_EmitLineSetup(line_index, cur_ptr);
            line_index += 1;
            msg_offset -= 1;
            cur_ptr -= 1;
            break;
        default:
            word_buf[word_len] = ch;
            word_len += 1;
            break;
        }

        msg_offset += 1;
        cur_ptr += 1;
        ch = *cur_ptr;
        if ((gBhConst_0124 == 0) && ((s32)msg_offset >= (s32)msg_offsets[gBhState_0359 + 1])) {
            word_buf[word_len] = '\0';
            gBhState_0360 += 1;
            page_done = 1;
            word_len = 0;
            emit_text(" %r%s", word_buf);
            Comms_EmitLineSetup(line_index, cur_ptr);
            line_index += 1;
        }
    } while (page_done == 0);

    if (ch == BH_MSG_CHAR_PAGE_END) {
        gBhState_0365 = (u16)((msg_offset - msg_offsets[gBhState_0359]) + 1);
        return;
    }
    gBhState_0365 = BH_MSG_OFFSET_NONE;
}

void Comms_Routine_015(void) {
    gBhState_0361 = 0;
    gBhState_0359 = -1;
    gBhState_0362 = BH_MSG_OFFSET_NONE;
    gBhState_0366 = 0;
    gBhState_0367 = 0;
}

void Comms_Routine_016(void) {
    gBhConst_0123 = 0;
    gBhConst_0125 = BH_MSG_OFFSET_NONE;
    gBhConst_0124 = 0;
    gBhConst_0126 = 0;
}

void Comms_Routine_017(s16 talky_index) {
    gBhState_0361 = 0;
    gBhState_0359 = talky_index;
    osSyncPrintf("--------talkyIndex=%d\n", (u8)gBhState_0359);
    gBhState_0362 = 1;
    gBhState_0364 = 0;
    gBhState_0365 = 0;
    gBhState_0366 = 0;
    gBhState_0367 = 0;
    Render_Routine_061(0);
}

u16 Comms_Routine_018(void) {
    if (gBhState_0067 != 0) {
        if ((gBhState_0362 != BH_MSG_OFFSET_NONE) &&
            ((gBhState_0068 == 1) || (gBhState_0068 == 9) || (gBhState_0068 == 0) ||
             (gBhState_0068 == 6) || (gBhState_0068 == 0xC))) {
            return gBhState_0362;
        }
        return BH_MSG_OFFSET_NONE;
    }
    return BH_MSG_OFFSET_NONE;
}

void Comms_Routine_019(s32 portrait_index) {
    void *dma_raw = BhGraphics_SubmitCommand;
    BhMsgSubmitDmaFn submit_dma = dma_raw;
    u32 offset = ((u32)portrait_index * BH_MSG_PORTRAIT_STRIDE) & 0xFFFFU;
    u32 rom_base = (u32)(uintptr_t)gRomAsset_0015;
    u32 tex_src = ((u32)(uintptr_t)gRspSegment_0019 & BH_MSG_PORTRAIT_ADDR_MASK) + offset + rom_base;
    u32 tlut_src = ((u32)(uintptr_t)gRspSegment_0020 & BH_MSG_PORTRAIT_ADDR_MASK) + offset + rom_base;

    submit_dma(&gArenaWork_0113, tex_src, BH_MSG_PORTRAIT_TEX_BYTES);
    submit_dma(&gArenaWork_0114, tlut_src, BH_MSG_PORTRAIT_TLUT_BYTES);
}

s16 Comms_Routine_020(void) {
    const u8 *portrait_ids = Comms_ResolveGlobalPtr(gBhConst_0119);
    u8 portrait_id;
    u32 mouth_duration;

    if (gBhState_0359 == -1) {
        return -1;
    }

    Comms_EmitGfxCmd(0xB900031DU, 0x0F0A4000U);
    Comms_EmitGfxCmd(0xFCFFFFFFU, 0xFFFCF279U);
    Comms_EmitGfxCmd(0xBA000E02U, 0x00008000U);
    Comms_EmitGfxCmd(0xBA001301U, 0U);

    if ((gBhConst_0124 != 0) || (gBhConst_0127 != 0)) {
        portrait_id = BH_MSG_PORTRAIT_NONE;
    } else {
        portrait_id = portrait_ids[gBhState_0359];
    }

    if (portrait_id != BH_MSG_PORTRAIT_NONE) {
        Comms_Routine_028(
            gBhState_0308 - 0x5B,
            gBhState_0309 - 0x60,
            (u16)portrait_id,
            gBhState_0366,
            gBhState_0367
        );
    }

    if (gBhState_0361 == 0) {
        gBhState_0243 = gBhState_0212;
        gBhState_0373 = 0;
    }

    if (gBhState_0364 == BH_MSG_OFFSET_NONE) {
        gBhState_0359 = -1;
        gBhState_0362 = BH_MSG_OFFSET_NONE;
        if (gBhConst_0127 != 0) {
            gBhConst_0127 = 0;
            BhRender_SyncViewportGlobals();
        }
        if (gBhConst_0124 != 0) {
            gBhConst_0124 = 0;
            if (gBhState_0137 == -1) {
                osSyncPrintf("Playing dialogue for testing\n");
                Comms_Routine_027(gBhState_0136);
                gBhConst_0125 = BH_MSG_OFFSET_NONE;
            } else if (gBhConst_0125 != BH_MSG_OFFSET_NONE) {
                Comms_Routine_027((u16)gBhConst_0125);
            } else {
                BhRender_SyncViewportGlobals();
                gBhConst_0126 = 0;
            }
        } else if (gBhConst_0126 != 0) {
            BhRender_SyncViewportGlobals();
            gBhConst_0126 = 0;
        }
    } else if (gBhConst_0124 != 0) {
        if (gBhConst_0125 == BH_MSG_OFFSET_NONE) {
            switch (gBhConst_0029) {
            case BH_MSG_LANG_GERMAN:
                Comms_Routine_014(Comms_ConstStrToMsgPtr(" ;Keine neuen Infos."));
                break;
            case BH_MSG_LANG_FRENCH:
                Comms_Routine_014(Comms_ConstStrToMsgPtr(" ;Rien de neuf."));
                break;
            case BH_MSG_LANG_ENGLISH:
            default:
                Comms_Routine_014(Comms_ConstStrToMsgPtr(" ;No new info."));
                break;
            }
        } else {
            switch (gBhConst_0029) {
            case BH_MSG_LANG_GERMAN:
                Comms_Routine_014(Comms_PtrToMsgPtr(&gBhConst_0113));
                break;
            case BH_MSG_LANG_FRENCH:
                Comms_Routine_014(Comms_PtrToMsgPtr(&gBhConst_0112));
                break;
            case BH_MSG_LANG_ENGLISH:
            default:
                Comms_Routine_014(Comms_PtrToMsgPtr(&gBhConst_0111));
                break;
            }
        }
    } else {
        Comms_Routine_014(Comms_ResolveGlobalPtr(gBhConst_0117));
    }

    if (gBhState_0362 == 1) {
        if ((gBhConst_0130 != 0) &&
            ((Render_Routine_060((s16)gBhState_0360) != 0) || (Render_Routine_062() != 0)) &&
            (gBhState_0365 == BH_MSG_OFFSET_NONE)) {
            if (gBhConst_0131 != 0) {
                s32 bit_hi = (gBhState_0371 < 0) ? -1 : 0;

                if (gBhConst_0129 != 0) {
                    if ((gBhState_0004 == 3) && (gBhState_0371 == 2)) {
                        World_ClearBitmaskPair(0, 0x3F);
                    } else {
                        World_ClearBitmaskPair(bit_hi, gBhState_0371);
                    }
                } else if ((gBhState_0004 == 3) && (gBhState_0371 == 2)) {
                    World_SetBitmaskPair(0, 0x3F);
                } else {
                    World_SetBitmaskPair(bit_hi, gBhState_0371);
                }
                gBhConst_0130 = 0;
                Comms_AdvanceToNextPage();
            } else {
                Comms_InitSignStrings();
            }
        } else if ((Core_Routine_031(0, BH_MSG_BTN_ADVANCE_MASK) != 0) && (gBhConst_0132 == BH_MSG_BOX_READY_HEIGHT)) {
            if ((Render_Routine_060((s16)gBhState_0360) != 0) || (Render_Routine_062() != 0)) {
                Comms_AdvanceToNextPage();
            } else {
                Render_Routine_061(1);
            }
        }

        if ((gBhConst_0126 != 0) &&
            (Core_Routine_031(0, BH_MSG_BTN_CLOSE_MASK) != 0) &&
            (gBhConst_0132 == BH_MSG_BOX_READY_HEIGHT)) {
            gBhConst_0126 = 0;
            gBhConst_0124 = 0;
            gBhState_0359 = -1;
            gBhState_0362 = BH_MSG_OFFSET_NONE;
            BhRender_SyncViewportGlobals();
        }
    } else if (((s32)gBhState_0361 % BH_MSG_AUTO_ADVANCE_PERIOD) == BH_MSG_AUTO_ADVANCE_PHASE) {
        Comms_AdvanceToNextPage();
    }

    mouth_duration = ((u32)gBhState_0360 * 3U) + 0xFU;
    gBhState_0366 = 0;
    gBhState_0367 = BH_MSG_MOUTH_CLOSED;
    if ((mouth_duration % BH_MSG_MOUTH_STEP_MOD) != 0) {
        mouth_duration = ((mouth_duration / BH_MSG_MOUTH_STEP_MOD) * BH_MSG_MOUTH_STEP_MOD) + BH_MSG_MOUTH_STEP_MOD;
    }

    if (Render_Routine_062() != 0) {
        gBhState_0373 = (u16)mouth_duration;
    }

    if ((u32)gBhState_0373 < mouth_duration) {
        s32 mouth_phase = (s32)gBhState_0373 % (s32)BH_MSG_MOUTH_STEP_MOD;

        if (mouth_phase < BH_MSG_MOUTH_OPEN_TICKS) {
            if (mouth_phase == 0) {
                u32 next_rng = (gBhState_0374 * BH_MSG_MOUTH_LCG_MUL) + BH_MSG_MOUTH_LCG_INC;

                gBhState_0372 = (u16)(((next_rng >> 16) & 0xFFFFU) % BH_MSG_MOUTH_STEP_MOD);
                gBhState_0374 = next_rng;
            }
            if ((s32)gBhState_0372 < BH_MSG_MOUTH_OPEN_TICKS) {
                gBhState_0367 = BH_MSG_MOUTH_OPEN_1;
            } else {
                gBhState_0367 = BH_MSG_MOUTH_OPEN_2;
            }
        }
        gBhState_0373 += 1;
    } else {
        s32 blink_phase = (s32)gBhState_0361 % BH_MSG_BLINK_PERIOD;

        if ((blink_phase >= BH_MSG_BLINK_START) && (blink_phase < BH_MSG_BLINK_END)) {
            gBhState_0366 = 1;
        }
    }

    Render_Routine_059();

    if ((gBhState_0365 != BH_MSG_OFFSET_NONE) &&
        ((Render_Routine_060((s16)gBhState_0360) != 0) || (Render_Routine_062() != 0))) {
        f64 pulse_alpha_f = 128.0 - (((f64)(f32)coss((u16)gBhConst_0134) / 32768.0) * 128.0);
        u32 pulse_alpha = (pulse_alpha_f < 0.0) ? 0xFFU : ((u32)pulse_alpha_f & 0xFFU);

        Comms_EmitPromptArrow(portrait_id, pulse_alpha);
    } else {
        gBhConst_0133 = 0;
    }

    gBhState_0361 += 1;
    gBhConst_0133 += BH_MSG_SCROLL_STEP;
    return (s16)gBhState_0362;
}
