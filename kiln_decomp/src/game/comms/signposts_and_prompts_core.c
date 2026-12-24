/* Dialogue box open/close animation, message/command parsing, portrait and mail icon rendering, and signpost state initialization. */
#include "game_api.h"
#include "comms/signposts_and_prompts_core.h"

/* Resolves a 32-bit address stored in a u32 global into a pointer without a pointer cast. */
static void *Comms_ResolveGlobalPtr(u32 addr) {
    BhCommsAddrConv conv;

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Appends one 64-bit RSP/RDP display list command to the active display list cursor. */
static void Comms_EmitGfx(u32 w0, u32 w1) {
    SignpostsAndPromptsBhGfxCmd *cmd = Comms_ResolveGlobalPtr(gBhState_0023);

    gBhState_0023 += sizeof(SignpostsAndPromptsBhGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Emits a G_TEXRECT command pair for an axis-aligned screen-space sprite rectangle. */
static void Comms_EmitTexRect(s32 x0, s32 y0, s32 x1, s32 y1, u32 st_start, u32 dsdx_dtdy) {
    u32 x0_fx = (u32)(x0 * 4) & 0xFFFU;
    u32 y0_fx = (u32)(y0 * 4) & 0xFFFU;
    u32 x1_fx = (u32)(x1 * 4) & 0xFFFU;
    u32 y1_fx = (u32)(y1 * 4) & 0xFFFU;

    Comms_EmitGfx(0xE4000000U | (x1_fx << 12) | y1_fx, (x0_fx << 12) | y0_fx);
    Comms_EmitGfx(0xB4000000U, st_start);
    Comms_EmitGfx(0xB3000000U, dsdx_dtdy);
}

/* Emits RDP commands to load an 8-bit CI palette and 64x32 texture slice into TMEM and draw it. */
static void Comms_EmitPortraitHalf(u32 tex_addr, s32 x0, s32 y0) {
    Comms_EmitGfx(0xFD500000U, tex_addr);
    Comms_EmitGfx(0xF5500000U, 0x07080200U);
    Comms_EmitGfx(0xE6000000U, 0U);
    Comms_EmitGfx(0xF3000000U, 0x073FF100U);
    Comms_EmitGfx(0xE7000000U, 0U);
    Comms_EmitGfx(0xF5481000U, 0x00080200U);
    Comms_EmitGfx(0xF2000000U, 0x000FC07CU);
    Comms_EmitTexRect(x0, y0, x0 + 0x40, y0 + 0x20, 0U, 0x04000400U);
}

/* Emits RDP commands to load a CI8 overlay tile (eyes or mouth frame) and draw it over the portrait. */
static void Comms_EmitPortraitOverlayTile(
    u32 tex_addr,
    u32 load_tile_w0,
    u32 load_tile_w1,
    u32 set_tile_w0,
    u32 tile_size_w0,
    u32 tile_size_w1,
    s32 x0,
    s32 y0,
    s32 width,
    s32 height,
    u32 st_start
) {
    Comms_EmitGfx(0xFD48003FU, tex_addr);
    Comms_EmitGfx(set_tile_w0, 0x07080200U);
    Comms_EmitGfx(0xE6000000U, 0U);
    Comms_EmitGfx(load_tile_w0, load_tile_w1);
    Comms_EmitGfx(0xE7000000U, 0U);
    Comms_EmitGfx(set_tile_w0, 0x00080200U);
    Comms_EmitGfx(tile_size_w0, tile_size_w1);
    Comms_EmitTexRect(x0, y0, x0 + width, y0 + height, st_start, 0x04000400U);
}

s32 Comms_Routine_021(void) {
    if ((gBhConst_0132 == 0) && (Comms_Routine_018() != 1)) {
        return 0;
    }
    return 1;
}

s32 Comms_Routine_022(void) {
    if (gBhConst_0132 == BH_COMMS_BOX_OPEN_HEIGHT) {
        return 1;
    }
    return 0;
}

s32 Comms_Routine_023(void) {
    if (gBhConst_0132 != 0) {
        return 1;
    }
    return 0;
}

s32 Comms_Routine_024(s32 red, s32 green, s32 blue) {
    s32 is_open = 0;
    s32 delay;
    s32 next_height;
    s32 half_height;

    if (Comms_Routine_018() == 1) {
        delay = (s32)gBhConst_0135 + 1;
        if (delay >= (BH_COMMS_OPEN_DELAY_FRAMES + 1)) {
            delay = BH_COMMS_OPEN_DELAY_FRAMES;
        }
        if (((s32)gBhState_0379 > 0) && (gBhState_0169 == 0)) {
            delay = 0;
        }
        gBhConst_0135 = (u32)delay;
        if (delay >= BH_COMMS_OPEN_DELAY_FRAMES) {
            if ((gBhConst_0132 == 0) && (gBhState_0068 != 0)) {
                gBhState_0363 = (u16)gBhState_0068;
                gBhState_0068 = BH_COMMS_ACTIVE_HUD_MODE;
                if ((gBhConst_0126 != 0) && (gBhConst_0124 == 0) && (gBhConst_0127 == 0)) {
                    Audio_Routine_059(BH_COMMS_OPEN_SFX_ID);
                }
            }
            next_height = (s32)gBhConst_0132 + BH_COMMS_BOX_STEP;
            is_open = 1;
            if (next_height >= (BH_COMMS_BOX_OPEN_HEIGHT + 1)) {
                gBhConst_0132 = BH_COMMS_BOX_OPEN_HEIGHT;
            } else {
                gBhConst_0132 = (u32)next_height;
            }
        } else {
            gBhConst_0132 = 0;
        }
    } else {
        next_height = (s32)gBhConst_0132 - BH_COMMS_BOX_STEP;
        if (gBhConst_0132 == BH_COMMS_BOX_OPEN_HEIGHT) {
            gBhState_0068 = (s32)gBhState_0363;
        }
        if (next_height < 0) {
            gBhConst_0132 = 0;
        } else {
            gBhConst_0132 = (u32)next_height;
        }
        gBhConst_0135 = 0;
    }

    if ((s32)gBhConst_0132 > 0) {
        Comms_EmitGfx(
            0xFA000000U,
            ((u32)red << 24) | (((u32)green & 0xFFU) << 16) | (((u32)blue & 0xFFU) << 8) | 0xFFU
        );
        half_height = (s32)gBhConst_0132 * 2;
        Render_Routine_050(
            0x3C,
            ((gBhState_0309 - half_height) - 0x40) * 4,
            (gBhState_0308 - 0xF) * 4,
            ((gBhState_0309 + half_height) - 0x40) * 4,
            0U
        );
    }

    return is_open;
}

void Comms_Routine_025(void) {
    gBhConst_0126 = 0;
    gBhConst_0124 = 0;
    gBhState_0359 = BH_COMMS_MSG_NONE;
    gBhState_0362 = BH_COMMS_STATE_NONE;
    BhRender_SyncViewportGlobals();
}

void Comms_Routine_026(void) {
    Comms_Routine_025();
    gBhConst_0132 = 0;
}

void Comms_Routine_027(u16 msg_id) {
    u16 *offsets;
    u8 *text_base;
    u8 *msg_ptr;
    u8 sub_id;
    u8 cmd_char;
    s32 key_num;

    gBhConst_0130 = 0;
    osSyncPrintf("PlayDialogue: %d\n", (s32)msg_id);
    if ((gBhConst_0027 & 8U) || (gBhState_0210 & 0x10U)) {
        return;
    }

    if (msg_id >= BH_COMMS_ALT_MSG_BASE) {
        Comms_Routine_032();
        sub_id = (u8)((msg_id - BH_COMMS_ALT_MSG_BASE) & 0xFFU);
        offsets = Comms_ResolveGlobalPtr(gBhState_0357);
        text_base = Comms_ResolveGlobalPtr(gBhConst_0117);
        msg_ptr = text_base + offsets[sub_id];
        cmd_char = msg_ptr[0];

        if (cmd_char == BH_COMMS_CMD_MAIL) {
            Comms_Routine_030(sub_id);
            BhRender_SyncViewportGlobals();
            return;
        }

        if (cmd_char == BH_COMMS_CMD_RADIO) {
            gBhConst_0126 = 1;
            gBhConst_0124 = 0;
            Comms_Routine_017((s16)sub_id);
            Audio_Routine_057(sub_id);
            if (sub_id < BH_COMMS_MAIL_MAX_ID) {
                gBhConst_0125 = (u16)sub_id;
            }
            gBhConst_0123 = 0;
            offsets = Comms_ResolveGlobalPtr(gBhState_0357);
            text_base = Comms_ResolveGlobalPtr(gBhConst_0117);
            msg_ptr = text_base + offsets[sub_id];
            cmd_char = msg_ptr[0];
        }

        if (cmd_char == BH_COMMS_CMD_PROMPT) {
            osSyncPrintf("----\n%c,%c,%c\n", cmd_char, msg_ptr[1], msg_ptr[2]);
            gBhState_0371 = Comms_InitMessages(msg_ptr);
            gBhConst_0130 = 1;
            gBhConst_0129 = 1;
            gBhConst_0131 = 0;
            Comms_Routine_017((s16)sub_id);
            return;
        }

        if (msg_ptr[1] == BH_COMMS_CMD_WAYPOINT) {
            gBhConst_0128 = 1;
            gBhState_0369 = msg_ptr[2];
            gBhState_0370 = msg_ptr[3];
            osSyncPrintf("\n");
            osSyncPrintf("wayPoint x: %d z: %d\n", (s8)gBhState_0369, (s8)gBhState_0370);
        }
        return;
    }

    osSyncPrintf("Index:%d\n", (s32)msg_id);
    offsets = Comms_ResolveGlobalPtr(gBhState_0357);
    text_base = Comms_ResolveGlobalPtr(gBhConst_0117);
    osSyncPrintf("Offset:%d\n", (s32)offsets[msg_id]);
    msg_ptr = text_base + offsets[msg_id];
    cmd_char = msg_ptr[0];

    if (cmd_char == BH_COMMS_CMD_PROMPT) {
        key_num = Comms_InitMessages(msg_ptr);
        gBhState_0371 = key_num;
        osSyncPrintf("keyNumber =%d\n", key_num);
        gBhConst_0131 = 0;
        gBhConst_0130 = 1;
        gBhConst_0129 = 1;
    } else if (cmd_char == BH_COMMS_CMD_WAYPOINT) {
        gBhConst_0128 = 1;
        gBhState_0369 = msg_ptr[1];
        gBhState_0370 = msg_ptr[2];
        osSyncPrintf("\n");
        osSyncPrintf("wayPoint x: %d z: %d\n", (s8)gBhState_0369, (s8)gBhState_0370);
    }
    Comms_Routine_017((s16)msg_id);
}

void Comms_Routine_028(s32 x, s32 y, u16 portrait_id, u16 show_overlay, u16 mouth_frame) {
    void *overlay_table_raw = &gBhConst_0114;
    const BhPortraitOverlayInfo *overlay_table = overlay_table_raw;
    void *era_offsets_raw = &gBhConst_0115;
    const u8 *era_offsets = era_offsets_raw;
    const BhPortraitOverlayInfo *overlay_info;
    u32 tex_addr;

    switch (portrait_id) {
    case BH_PORTRAIT_DYNAMIC_0:
        Comms_Routine_019(0);
        tex_addr = (u32)(uintptr_t)&gArenaWork_0113;
        overlay_info = &overlay_table[portrait_id];
        break;
    case BH_PORTRAIT_DAISY_0:
    case BH_PORTRAIT_DAISY_1:
    case BH_PORTRAIT_DAISY_2:
    case BH_PORTRAIT_DAISY_3:
        Comms_Routine_019((s32)(portrait_id - BH_PORTRAIT_DAISY_0) + 1);
        tex_addr = (u32)(uintptr_t)&gArenaWork_0113;
        overlay_info = &overlay_table[portrait_id];
        break;
    default:
        tex_addr = (gBhConst_0121 + ((u32)portrait_id * BH_PORTRAIT_TEX_STRIDE)) - BH_PORTRAIT_TEX_STRIDE;
        overlay_info = &overlay_table[((u32)era_offsets[gBhState_0004] + portrait_id) - 1U];
        break;
    }

    /* Load 256-entry palette and draw top and bottom 64x32 CI8 portrait halves. */
    Comms_EmitGfx(0xE7000000U, 0U);
    Comms_EmitGfx(0xFD100000U, tex_addr + BH_PORTRAIT_TLUT_OFFSET);
    Comms_EmitGfx(0xE8000000U, 0U);
    Comms_EmitGfx(0xF5000100U, 0x07000000U);
    Comms_EmitGfx(0xE6000000U, 0U);
    Comms_EmitGfx(0xF0000000U, 0x073FC000U);
    Comms_EmitGfx(0xE7000000U, 0U);

    Comms_EmitPortraitHalf(tex_addr, x, y);
    Comms_EmitPortraitHalf(tex_addr + BH_PORTRAIT_HALF_OFFSET, x, y + 0x20);

    if ((overlay_info->overlay_x != 0) && (overlay_info->overlay_y != 0) && (show_overlay != 0)) {
        Comms_EmitPortraitOverlayTile(
            tex_addr,
            0xF4000100U,
            0x07080140U,
            0xF5480A00U,
            0xF2000100U,
            0x00080140U,
            x + overlay_info->overlay_x,
            y + overlay_info->overlay_y,
            0x20,
            0x10,
            0x00000800U
        );
    }

    if ((overlay_info->mouth_x != 0) && (overlay_info->mouth_y != 0)) {
        if (mouth_frame == BH_MOUTH_OPEN_1) {
            Comms_EmitPortraitOverlayTile(
                tex_addr,
                0xF4080100U,
                0x070C0140U,
                0xF5480600U,
                0xF2080100U,
                0x000C0140U,
                x + overlay_info->mouth_x,
                y + overlay_info->mouth_y,
                0x10,
                0x10,
                0x04000800U
            );
        } else if (mouth_frame == BH_MOUTH_OPEN_2) {
            Comms_EmitPortraitOverlayTile(
                tex_addr,
                0xF40C0100U,
                0x07100140U,
                0xF5480600U,
                0xF20C0100U,
                0x00100140U,
                x + overlay_info->mouth_x,
                y + overlay_info->mouth_y,
                0x10,
                0x10,
                0x06000800U
            );
        }
    }
}

void Comms_Routine_029(s32 x, s32 y) {
    u32 palette_phys = (u32)(uintptr_t)&gArenaWork_0112 & BH_PHYS_ADDR_MASK;
    u32 frame_phys;

    Comms_EmitGfx(0xE7000000U, 0U);
    Comms_EmitGfx(0xB900031DU, 0x0F0A4000U);
    Comms_EmitGfx(0xFCFFFFFFU, 0xFFFCF279U);
    Comms_EmitGfx(0xBA001301U, 0U);
    Comms_EmitGfx(0xBA000E02U, 0x00008000U);
    Comms_EmitGfx(0xBB000001U, 0x80008000U);
    Comms_EmitGfx(0xFD100000U, palette_phys);
    Comms_EmitGfx(0xE8000000U, 0U);
    Comms_EmitGfx(0xF5000100U, 0x07000000U);
    Comms_EmitGfx(0xE6000000U, 0U);
    Comms_EmitGfx(0xF0000000U, 0x073FC000U);
    Comms_EmitGfx(0xE7000000U, 0U);

    if (gBhConst_0116 != 0) {
        Audio_Routine_059(BH_COMMS_OPEN_SFX_ID);
        gBhConst_0116 = 0;
        gBhConst_0136 = 0;
    }
    if (((s32)gBhConst_0136 % 3) == 2) {
        gBhState_0368 = (u8)(((s32)gBhState_0368 + 1) % BH_MAIL_ICON_FRAME_COUNT);
    }

    frame_phys = ((u32)(uintptr_t)&gArenaWork_0111 + ((u32)gBhState_0368 * BH_MAIL_ICON_FRAME_BYTES)) & BH_PHYS_ADDR_MASK;
    Comms_EmitGfx(0xFD500000U, frame_phys);
    Comms_EmitGfx(0xF5500000U, 0x070C0300U);
    Comms_EmitGfx(0xE6000000U, 0U);
    Comms_EmitGfx(0xF3000000U, 0x0711F2ABU);
    Comms_EmitGfx(0xE7000000U, 0U);
    Comms_EmitGfx(0xF5480600U, 0x000C0300U);
    Comms_EmitGfx(0xF2000000U, 0x0005C05CU);
    Comms_EmitTexRect(x, y, x + 0x12, y + 0x12, 0U, 0x05550555U);

    gBhConst_0136 += 1;
    Comms_EmitGfx(0xE7000000U, 0U);
    Comms_EmitGfx(0xBA001301U, 0x00080000U);
}

void Comms_Routine_030(u8 mail_index) {
    u16 idx = mail_index & 0xFFU;

    gBhConst_0123 = 1;
    gBhConst_0125 = idx;
    osSyncPrintf("3)Changing mailMessageIndex=%d\n", (s32)idx);
    gBhConst_0124 = 0;
    gBhState_0368 = 0;
    gBhConst_0116 = 1;
}

void Comms_Routine_031(void) {
    Comms_Routine_032();
    gBhConst_0126 = 1;
    gBhConst_0124 = 1;
    gBhState_0361 = 0;
    gBhState_0359 = 0;
    gBhState_0362 = 1;
    gBhState_0364 = 0;
    gBhState_0365 = 0;
    gBhState_0366 = 0;
    gBhState_0367 = 0;
    Render_Routine_061(0);
}

void Comms_Routine_032(void) {
    gBhConst_0118 = gBhConst_0117;
    gBhConst_0120 = gBhConst_0119;
    gBhConst_0122 = gBhConst_0121;
    gBhState_0358 = gBhState_0357;
    gBhConst_0117 = (u32)(uintptr_t)&gBhState_0354;
    gBhConst_0119 = (u32)(uintptr_t)&gBhState_0355;
    gBhConst_0121 = (u32)(uintptr_t)gRspSegment_0019;
    gBhState_0357 = (u32)(uintptr_t)&gBhState_0356;
    osSyncPrintf("INSIDE InitCommsMessages,  dialogue_offsets=%d\n", (s32)(uintptr_t)&gBhState_0356);
}
