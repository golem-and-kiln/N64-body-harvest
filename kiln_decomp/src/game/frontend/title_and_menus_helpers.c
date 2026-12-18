/* Frontend helper screens: 3D emblem animation, legal/error prompts, credits roll, ending tally, and pause menu. */
#include "game_api.h"
#include "frontend/title_and_menus_helpers.h"

STATIC_ASSERT(sizeof(BhFeHelpersGfxCmd) == 8, "BhFeHelpersGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeHelpersEraSummary) == 8, "BhFeHelpersEraSummary must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeHelpersControllerState) == 6, "BhFeHelpersControllerState must be 6 bytes");

/* Converts a 32-bit guest address into a generic pointer without a pointer cast. */
static void *Fe_HelpersAddrToPtr(u32 addr) {
    BhFeHelpersValConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit guest address word without a pointer cast. */
static u32 Fe_HelpersPtrToAddr(void *ptr) {
    BhFeHelpersValConv conv = { 0 };

    conv.ptr = ptr;
    return conv.u32_val;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_HelpersEmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_HelpersAddrToPtr(gBhState_0023);
    BhFeHelpersGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeHelpersGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits the standard end-of-frame RDP sync and ENDDL commands and submits the frame list. */
static void Fe_HelpersFinishFrame(void) {
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_RDPFULLSYNC, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_ENDDL, 0U);
    BhDisplay_FinishFrameList();
}

void Fe_Task_062(s32 skip_counter_inc) {
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;
    BhFeHelpersFnBridge sdk_bridge;
    u16 persp_norm = 0U;
    s32 anim_idle = 0;
    s16 pos_x = 0;
    s16 pos_y = 0x154;
    s16 rot_x = 0;
    s16 rot_y = 0;
    s16 rot_z = 0;
    s16 scale_xz = 0x50;
    s16 scale_y = 0x2A8;
    s16 logo_scale = 0x1E0;

    gBhState_0017 += 1U;

    switch ((BhFeTitleEmblemPhase)gFeData_0200) {
    case BH_FE_EMBLEM_PHASE_GROW:
        logo_scale = (s16)((s32)(gFeData_0199 * 0x1E0) / 120);
        gFeData_0199 += 1;
        if (gFeData_0199 >= 0x79) {
            gFeData_0200 += 1;
            gFeData_0199 = 0;
        }
        break;

    case BH_FE_EMBLEM_PHASE_HOLD:
        gFeData_0199 += 1;
        if (gFeData_0199 >= 0x47) {
            gFeData_0199 = 0;
            gFeData_0200 += 1;
        }
        break;

    case BH_FE_EMBLEM_PHASE_SPIN_IN:
        rot_z = (s16)(gFeData_0199 * -0x64);
        gFeData_0199 += 1;
        if (gFeData_0199 >= 0x65) {
            gFeData_0199 = 0;
            gFeData_0200 += 1;
        }
        break;

    case BH_FE_EMBLEM_PHASE_ZOOM_IN: {
        f64 tick_f = (f64)gFeData_0199;
        s32 stay = gFeData_0199 < 0x15;

        rot_z = (s16)((gFeData_0199 * 0x1F4) - 0x2710);
        pos_y = (s16)(s32)(340.0 - (tick_f * 19.25));
        gFeData_0199 += 1;
        scale_xz = (s16)(s32)((tick_f * 8.5) + 80.0);
        scale_y = (s16)(s32)(680.0 - (tick_f * 28.5));
        if (stay == 0) {
            gFeData_0199 = 0;
            gFeData_0200 += 1;
        }
        break;
    }

    case BH_FE_EMBLEM_PHASE_TURN: {
        s32 stay = gFeData_0199 < 0x33;

        rot_y = (s16)(gFeData_0199 * -0x12C);
        scale_y = (s16)(s32)(((f64)gFeData_0199 * 1.8) + 110.0);
        pos_y = -0x2D;
        scale_xz = (s16)(0xFA - gFeData_0199);
        gFeData_0199 += 1;
        if (stay == 0) {
            gFeData_0199 = 0;
            gFeData_0200 += 1;
        }
        break;
    }

    case BH_FE_EMBLEM_PHASE_IDLE:
        anim_idle = 1;
        pos_y = -0x2D;
        rot_y = -0x3A98;
        pos_x = (s16)(gFeData_0199 * -3);
        scale_xz = 0xC8;
        scale_y = 0xC8;
        gFeData_0199 += 1;
        if (gFeData_0199 >= 0x12D) {
            gFeData_0200 += 1;
            gFeData_0199 = 0;
        }
        break;

    default:
        scale_xz = 0xC8;
        scale_y = 0xC8;
        pos_y = -0x2D;
        pos_x = -0x1F4;
        rot_y = -0x3A98;
        break;
    }

    /* bh_sdk.h swaps guRotate/guPerspective relative to the binary's guPerspective/guLookAt. */
    sdk_bridge.sdk_rotate_fn = guRotate;
    sdk_bridge.persp_fn(Fe_HelpersAddrToPtr((u32)gBhState_0024), &persp_norm, 73.0f, 1.25f, 150.0f, 1500.0f, 1.0f);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SP_PERSPNORM, (u32)persp_norm);
    Fe_HelpersEmitGfxCmd(
        BH_FE_HELPERS_GFX_MTX_LOOKAT_LOAD,
        (u32)gBhState_0024 & BH_FE_HELPERS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_FE_HELPERS_MTX_SIZE_BYTES;

    sdk_bridge.sdk_persp_fn = guPerspective;
    sdk_bridge.lookat_fn(
        Fe_HelpersAddrToPtr((u32)gBhState_0024),
        0.0f, 120.0f, 300.0f,
        0.0f, 85.0f, 0.0f,
        0.0f, 1.0f, 0.0f
    );
    Fe_HelpersEmitGfxCmd(
        BH_FE_HELPERS_GFX_MTX_MV_LOAD,
        (u32)gBhState_0024 & BH_FE_HELPERS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_FE_HELPERS_MTX_SIZE_BYTES;

    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_RDPPIPESYNC, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_H_14, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_L_M, 0x00552078U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_CLEAR_GEOM, 0xFFFFFFFFU);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SET_GEOM, 0x00020205U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SP_MOVEWORD_1, 4U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SP_MOVEWORD_2, 4U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SP_MOVEWORD_3, 0x0000FFFCU);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SP_MOVEWORD_4, 0x0000FFFCU);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_RDPPIPESYNC, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_H_6, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_H_13, 0x00080000U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_H_E, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_L_0, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SET_TEXTURE, BH_FE_HELPERS_TEXTURE_DEFAULT);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETCOMBINE_HI, BH_FE_HELPERS_GFX_SETCOMBINE_LIT);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_RDPPIPESYNC, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_RDPPIPESYNC, 0U);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SP_MOVEWORD_0, BH_FE_HELPERS_NUMLIGHTS_1);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_MOVEMEM_LIGHT_0, Fe_HelpersPtrToAddr(&gFeData_0015));
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_MOVEMEM_LIGHT_1, Fe_HelpersPtrToAddr(&gFeData_0014));
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_CLEAR_GEOM, 0xFFFFFFFFU);
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SET_GEOM, 0x00020205U);

    pos->x = pos_x;
    if (anim_idle == 1) {
        pos->y = (s16)(s32)(
            (((f64)(f32)coss((u16)(gBhState_0017 * 0x7D0U)) / BH_FE_HELPERS_TRIG_SCALE) * 8.0) + 40.0
        );
    } else {
        pos->y = 0x28;
    }
    pos->z = 0;
    rot->x = (s16)(-0x898 - (rot_y / 3));
    rot->y = rot_y;
    rot->z = 0x3DB8;
    scale->x = logo_scale;
    scale->y = logo_scale;
    scale->z = logo_scale;
    Render_Routine_003(&pos->x, rot, &scale->x, Fe_HelpersAddrToPtr((u32)gBhState_0024));
    Fe_HelpersEmitGfxCmd(
        BH_FE_HELPERS_GFX_MTX_PROJ_LOAD,
        (u32)gBhState_0024 & BH_FE_HELPERS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_FE_HELPERS_MTX_SIZE_BYTES;

    if (anim_idle == 1) {
        rot->x = (s16)(s32)(
            ((f64)(f32)coss((u16)(gBhState_0017 * 0x3E8U)) / BH_FE_HELPERS_TRIG_SCALE) * 1200.0
        );
    } else {
        rot->x = 0;
    }
    rot->y = 0;
    rot->z = (s16)(rot_z / 5);
    pos->x = 0;
    pos->y = 0;
    pos->z = 0;
    Render_Routine_003(&pos->x, rot, NULL, Fe_HelpersAddrToPtr((u32)gBhState_0024));
    Fe_HelpersEmitGfxCmd(
        BH_FE_HELPERS_GFX_MTX_MODEL_PUSH,
        (u32)gBhState_0024 & BH_FE_HELPERS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_FE_HELPERS_MTX_SIZE_BYTES;
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_DL, Fe_HelpersPtrToAddr(gRspSegment_0049));

    pos->x = 0;
    pos->y = 0x30;
    pos->z = 0;
    if (anim_idle == 1) {
        rot_x = (s16)(s32)(
            ((f64)(f32)coss((u16)(gBhState_0017 * 0x7D0U)) / BH_FE_HELPERS_TRIG_SCALE) * 2000.0
        );
        rot_z = (s16)(s32)(
            ((f64)(f32)sins((u16)(gBhState_0017 * 0x3E8U)) / BH_FE_HELPERS_TRIG_SCALE) * 1000.0
        );
    }
    rot->x = rot_x;
    rot->y = 0;
    rot->z = rot_z;
    Render_Routine_003(&pos->x, rot, NULL, Fe_HelpersAddrToPtr((u32)gBhState_0024));
    Fe_HelpersEmitGfxCmd(
        BH_FE_HELPERS_GFX_MTX_MODEL_LOAD,
        (u32)gBhState_0024 & BH_FE_HELPERS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_FE_HELPERS_MTX_SIZE_BYTES;
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_POPMTX, 0U);

    pos->x = 0;
    pos->y = -8;
    pos->z = 0;
    rot->y = 0;
    rot->z = 0;
    if (anim_idle == 1) {
        rot->x = (s16)(s32)(
            ((f64)(f32)coss((u16)(gBhState_0017 * 0x7D0U)) / BH_FE_HELPERS_TRIG_SCALE) * 2000.0
        );
    } else {
        rot->x = 0;
    }
    Render_Routine_003(&pos->x, rot, NULL, Fe_HelpersAddrToPtr((u32)gBhState_0024));
    Fe_HelpersEmitGfxCmd(
        BH_FE_HELPERS_GFX_MTX_MODEL_LOAD,
        (u32)gBhState_0024 & BH_FE_HELPERS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_FE_HELPERS_MTX_SIZE_BYTES;

    pos->x = pos_x;
    pos->y = pos_y;
    pos->z = 0;
    if (anim_idle == 1) {
        f64 wing_wave = ((f64)(f32)sins((u16)(gBhState_0017 * 0x7D0U)) / BH_FE_HELPERS_TRIG_SCALE) * 20.0;

        scale->x = (s16)(s32)(200.0 - wing_wave);
        scale->y = (s16)(s32)(wing_wave + 200.0);
        scale->z = (s16)(s32)(200.0 - wing_wave);
    } else {
        scale->x = scale_xz;
        scale->y = scale_y;
        scale->z = scale_xz;
    }
    Render_Routine_003(&pos->x, NULL, &scale->x, Fe_HelpersAddrToPtr((u32)gBhState_0024));
    Fe_HelpersEmitGfxCmd(
        BH_FE_HELPERS_GFX_MTX_PROJ_LOAD,
        (u32)gBhState_0024 & BH_FE_HELPERS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_FE_HELPERS_MTX_SIZE_BYTES;
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_DL, Fe_HelpersPtrToAddr(gRspSegment_0050));
    Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_RDPPIPESYNC, 0U);

    if (skip_counter_inc == 0) {
        gFeData_0047 += 1U;
    }
}

void Fe_Task_063(void) {
    void *pad_raw = &gBhState_0025;
    const BhFeHelpersControllerState *pad = pad_raw;
    BhFeHelpersFnBridge text_fn;
    s32 confirm_clear = 0;
    s32 start_released = 0;
    u8 pulse_phase = 0U;

    text_fn.raw_render_fn = Render_Routine_057;
    Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
    Fe_HelpersFinishFrame();

    if (Core_Routine_031(0, BH_FE_HELPERS_BTN_START) != 0) {
        do {
            Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
            pulse_phase = (u8)(((s32)pulse_phase + 2) % BH_FE_HELPERS_CLEAR_PULSE_MOD);

            text_fn.fmt_text_fn("%C", 0x82U, 0xF0, 0x64);
            text_fn.fmt_text_fn("%@Clear Save Data", 0x80U, 0);
            text_fn.fmt_text_fn("%C", 0x64U, 0xB4, 0x3C);
            text_fn.fmt_text_fn("%@Are you sure you want", 0x80U, 3);
            text_fn.fmt_text_fn("%@to clear ALL of the save data?", 0x80U, 4);

            if (confirm_clear == 1) {
                text_fn.fmt_text_fn("%C", ((s32)pulse_phase * 2) + 0x7F, 0x32, 0x32);
            } else {
                text_fn.fmt_text_fn("%C", 0x5AU, 0x5A, 0x32);
            }
            text_fn.fmt_text_fn("%@Yes", 0xAU, 7);

            if (confirm_clear == 0) {
                text_fn.fmt_text_fn("%C", ((s32)pulse_phase * 2) + 0x7F, 0x32, 0x32);
            } else {
                text_fn.fmt_text_fn("%C", 0x5AU, 0x5A, 0x32);
            }
            text_fn.fmt_text_fn("%@No", 0x1AU, 7);

            if ((confirm_clear == 0) && (pad->stick_x < BH_FE_HELPERS_STICK_LEFT_THRESH)) {
                confirm_clear = 1;
            }
            if ((confirm_clear == 1) && (pad->stick_x >= BH_FE_HELPERS_STICK_RIGHT_THRESH)) {
                confirm_clear = 0;
            }
            if (Core_Routine_031(0, BH_FE_HELPERS_BTN_START) == 0) {
                start_released = 1;
            }
            if ((Core_Routine_031(0, BH_FE_HELPERS_BTN_ACCEPT) != 0) && (start_released == 1)) {
                Render_Routine_035(0U, 0U, 0U, 0x40);
            }

            Render_Routine_059();
            Render_Routine_037();
            Fe_HelpersFinishFrame();
        } while (Render_Routine_036() == 0);

        if (confirm_clear == 1) {
            gBhState_0127 = 4;
        }
    }
}

void Fe_Task_064(void) {
    BhFeHelpersFnBridge text_fn;
    s32 hold_timer = BH_FE_HELPERS_LEGAL_HOLD_FRAMES;

    text_fn.raw_render_fn = Render_Routine_057;
    Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
    Fe_HelpersFinishFrame();

    do {
        Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
        text_fn.fmt_text_fn("%C", 0xF0U, 0xF0, 0xF0);
        text_fn.fmt_text_fn("%@Body Harvest %c and %c 1998", 0x80U, 0, 0x5C, 0x5B);
        text_fn.fmt_text_fn("%@Gremlin Interactive Ltd.", 0x80U, 1);
        text_fn.fmt_text_fn("%@All rights reserved.", 0x80U, 2);
        text_fn.fmt_text_fn("%@Developed by DMA Design Ltd.", 0x80U, 3);
        text_fn.fmt_text_fn("%Y%@MIDWAY is a registered", 0x30U, 0x80, 4);
        text_fn.fmt_text_fn("%@trademark of Midway Games Inc.", 0x80U, 5);
        text_fn.fmt_text_fn("%@Distributed by Midway Home", 0x80U, 6);
        text_fn.fmt_text_fn("%@Entertainment Inc. under license.", 0x80U, 7);
        text_fn.fmt_text_fn("%Y%@LICENSED BY NINTENDO", 0U, 0x80, 9);

        if (hold_timer == 0) {
            Render_Routine_035(0U, 0U, 0U, 0x40);
        }
        hold_timer = (hold_timer - 1) & 0xFFFF;

        Render_Routine_059();
        Render_Routine_037();
        Fe_HelpersFinishFrame();
    } while (Render_Routine_036() == 0);
}

void Fe_Task_065(void) {
    s32 hold_timer = BH_FE_HELPERS_LOGO_HOLD_FRAMES;

    Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
    Fe_HelpersFinishFrame();

    do {
        Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
        Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_H_C, 0U);
        Render_Routine_038(
            gRspSegment_0053, 2, 1, 8, 0x18, 0x50, 0x120, 0x60, 1.0f, 1.0f, gRspSegment_0054
        );

        if (hold_timer == 0) {
            Render_Routine_035(0U, 0U, 0U, 0x40);
        }
        hold_timer = (hold_timer - 1) & 0xFFFF;

        Render_Routine_059();
        Render_Routine_037();
        Fe_HelpersFinishFrame();
    } while (Render_Routine_036() == 0);
}

void Fe_Task_066(void) {
    BhFeHelpersFnBridge text_fn;

    text_fn.raw_render_fn = Render_Routine_057;
    Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
    Fe_HelpersFinishFrame();

    do {
        Fe_Task_055(BH_FE_HELPERS_BG_STANDARD);
        text_fn.fmt_text_fn("%C", 0xFAU, 0xC8, 0xC8);
        text_fn.fmt_text_fn("%@Controller is not connected.", 0x80U, 5);
        Render_Routine_059();
        Render_Routine_037();
        Fe_HelpersFinishFrame();
    } while (Render_Routine_036() == 0);
}

void Fe_Task_067(void) {
    BhFeHelpersFnBridge text_fn;

    text_fn.raw_render_fn = Render_Routine_057;
    Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
    Fe_HelpersFinishFrame();

    do {
        Fe_Task_055(BH_FE_HELPERS_BG_STANDARD);
        text_fn.fmt_text_fn("%C", 0xFAU, 0xC8, 0xC8);
        text_fn.fmt_text_fn("%@This game pak is only available", 0x80U, 4);
        text_fn.fmt_text_fn("%@for the NTSC and MPAL markets.", 0x80U, 5);
        Render_Routine_059();
        Render_Routine_037();
        Fe_HelpersFinishFrame();
    } while (Render_Routine_036() == 0);
}

void Fe_Task_068(void) {
    Audio_Routine_031();
    gFeData_0199 = 0;
    gFeData_0200 = BH_FE_EMBLEM_PHASE_GROW;

    do {
        Fe_Task_055(BH_FE_HELPERS_BG_SOLID_BLACK);
        Fe_Task_062(0);
        if ((gFeData_0200 == BH_FE_EMBLEM_PHASE_DONE) ||
            (Core_Routine_031(0, BH_FE_HELPERS_BTN_ACCEPT) != 0)) {
            Render_Routine_035(0U, 0U, 0U, 0x40);
        }
        Render_Routine_037();
        Fe_HelpersFinishFrame();
    } while (Render_Routine_036() == 0);
}

void Fe_Task_069(void) {
    void *text_en_raw = &gFeData_0009;
    void *text_fr_raw = &gFeData_0010;
    void *text_de_raw = &gFeData_0011;
    const u8 *credits_text;
    BhFeHelpersFnBridge text_fn;
    s16 line_offsets[BH_FE_HELPERS_CREDITS_MAX_LINES];
    u8 line_buf[BH_FE_HELPERS_CREDITS_LINE_BUF];
    s16 line_count = 1;
    s16 scroll_row = BH_FE_HELPERS_CREDITS_START_ROW;
    s16 end_timer = 0;
    u8 fade_step = BH_FE_HELPERS_CREDITS_FADE_INIT;
    s16 scan_idx;

    text_fn.raw_render_fn = Render_Routine_057;
    line_offsets[0] = 0;

    switch ((BhFeHelpersLanguage)gBhConst_0029) {
    case BH_FE_HELPERS_LANG_FRENCH:
        credits_text = text_fr_raw;
        break;

    case BH_FE_HELPERS_LANG_GERMAN:
        credits_text = text_de_raw;
        break;

    case BH_FE_HELPERS_LANG_ENGLISH:
    default:
        credits_text = text_en_raw;
        break;
    }

    for (scan_idx = 0; (u32)scan_idx < BH_FE_HELPERS_CREDITS_SCAN_LEN; scan_idx++) {
        u8 ch = credits_text[scan_idx];

        if ((ch == '@') || (ch == ';')) {
            if (ch == '@') {
                line_offsets[line_count] = scan_idx;
                line_count += 1;
            }
            line_offsets[line_count] = (s16)(scan_idx + 1);
            line_count += 1;
        }
    }

    Audio_Routine_030();

    do {
        s32 row_base;
        s16 line_idx;

        Fe_Task_055(BH_FE_HELPERS_BG_STANDARD);
        Render_Routine_058();

        if (scroll_row >= BH_FE_HELPERS_CREDITS_END_ROW) {
            end_timer += 1;
        }

        line_idx = scroll_row;
        if ((fade_step == 0U) && (scroll_row < BH_FE_HELPERS_CREDITS_SCROLL_MAX)) {
            scroll_row += 1;
            fade_step = BH_FE_HELPERS_CREDITS_FADE_INIT;
            text_fn.fmt_text_fn("%Y", BH_FE_HELPERS_CREDITS_FADE_INIT);
            row_base = 12 - (s32)scroll_row;
        } else {
            row_base = 12 - (s32)scroll_row;
            if (scroll_row < BH_FE_HELPERS_CREDITS_SCROLL_MAX) {
                text_fn.fmt_text_fn("%Y", (u32)fade_step);
            }
        }

        while ((line_idx > 0) && ((scroll_row - 13) < line_idx)) {
            s16 row_y;

            if (line_idx < 3) {
                text_fn.fmt_text_fn("%C", 0xB4U, 0xD7, 0xFE);
            } else {
                text_fn.fmt_text_fn("%C", 0xEBU, 0xE1, 0xFE);
            }
            text_fn.fmt_text_fn("%a", 0xFFU);

            row_y = (s16)(row_base + (s32)line_idx);
            if (row_y == 8) {
                text_fn.fmt_text_fn("%a", 0xFF - ((s32)fade_step * 3));
            }
            if (row_y == 0) {
                text_fn.fmt_text_fn("%a", (s32)fade_step * 3);
            }

            if (row_y < 9) {
                const u8 *src = &credits_text[line_offsets[line_idx - 1]];
                u8 ch = *src;

                if (ch == '@') {
                    line_buf[0] = '\0';
                } else {
                    s16 out_len = 0;

                    while ((ch != '@') && (ch != ';')) {
                        line_buf[out_len] = ch;
                        src += 1;
                        ch = *src;
                        out_len += 1;
                    }
                    line_buf[out_len] = '\0';
                }
                text_fn.fmt_text_fn("%@%s", 0x80U, (s32)row_y, line_buf);
            }

            line_idx -= 1;
        }

        Render_Routine_059();
        if ((end_timer == BH_FE_HELPERS_CREDITS_END_TICKS) ||
            (Core_Routine_031(0, BH_FE_HELPERS_BTN_ACCEPT) != 0)) {
            Render_Routine_035(0U, 0U, 0U, 0x40);
        }
        fade_step = (u8)((fade_step - 1) & 0xFFFF);
        Render_Routine_037();
        Fe_HelpersFinishFrame();
    } while (Render_Routine_036() == 0);
}

void Fe_Task_070(void) {
    void *credits_raw = &gFeData_0019;
    const u32 *credits_lines = credits_raw;
    BhFeHelpersFnBridge text_fn;
    u8 fade_step = BH_FE_HELPERS_CREDITS_FADE_INIT;
    s16 end_timer = 0;
    s16 scroll_row = BH_FE_HELPERS_CREDITS_START_ROW;

    text_fn.raw_render_fn = Render_Routine_057;

    do {
        void *sentinel_raw = Fe_HelpersAddrToPtr(credits_lines[(s32)scroll_row + (s32)gBhState_0001]);
        const u8 *sentinel_str = sentinel_raw;
        s16 line_idx = scroll_row;
        s32 row_base;

        Fe_Task_055(BH_FE_HELPERS_BG_STANDARD);
        Render_Routine_058();

        if (sentinel_str[0] == '#') {
            end_timer += 1;
        }

        if ((fade_step == 0U) && (end_timer == 0)) {
            scroll_row += 1;
            fade_step = BH_FE_HELPERS_CREDITS_FADE_INIT;
            text_fn.fmt_text_fn("%Y", BH_FE_HELPERS_CREDITS_FADE_INIT);
            row_base = 12 - (s32)scroll_row;
        } else {
            row_base = 12 - (s32)scroll_row;
            text_fn.fmt_text_fn("%Y", (u32)fade_step);
        }

        while ((line_idx > 0) && ((scroll_row - 13) < line_idx)) {
            void *prev_raw = Fe_HelpersAddrToPtr(credits_lines[line_idx - 1]);
            const u8 *prev_str = prev_raw;
            s16 row_y;

            if (prev_str[0] == '\0') {
                text_fn.fmt_text_fn("%C", 0xAAU, 0xAA, 0xEB);
            } else {
                text_fn.fmt_text_fn("%C", 0x6EU, 0x6E, 0xAA);
            }
            text_fn.fmt_text_fn("%a", 0xFFU);

            row_y = (s16)(row_base + (s32)line_idx);
            if (end_timer == 0) {
                if (row_y == 8) {
                    text_fn.fmt_text_fn("%a", 0xFF - ((s32)fade_step * 3));
                }
                if (row_y == 0) {
                    text_fn.fmt_text_fn("%a", (s32)fade_step * 3);
                }
            }

            if (row_y < 9) {
                void *line_raw = Fe_HelpersAddrToPtr(credits_lines[line_idx]);

                text_fn.fmt_text_fn("%@%s", 0x80U, (s32)row_y, line_raw);
            }

            line_idx -= 1;
        }

        Render_Routine_059();
        if (end_timer == BH_FE_HELPERS_DEV_END_TICKS) {
            Render_Routine_035(0U, 0U, 0U, 0x40);
        }
        if (end_timer == 0) {
            fade_step = (u8)((fade_step - 1) & 0xFFFF);
        }
        Render_Routine_037();
        Fe_HelpersFinishFrame();
    } while (Render_Routine_036() == 0);
}

void Fe_Task_071(s32 start_tick, s32 current_tick) {
    BhFeHelpersFnBridge text_fn;
    s32 start_u16 = start_tick & 0xFFFF;
    s32 current_u16 = current_tick & 0xFFFF;

    text_fn.raw_render_fn = Render_Routine_057;

    if (current_u16 < start_u16) {
        text_fn.fmt_text_fn("%a", 0U);
        return;
    }
    if ((start_u16 + BH_FE_HELPERS_FADE_ALPHA_WINDOW) < current_u16) {
        text_fn.fmt_text_fn("%a", 0xFFU);
        return;
    }
    text_fn.fmt_text_fn("%a", (u8)(((current_u16 - start_u16) * 0xFF) / BH_FE_HELPERS_FADE_ALPHA_WINDOW));
}

void Fe_Task_072(void) {
    void *eras_raw = &gBhState_0207;
    BhFeHelpersEraSummary *eras = eras_raw;
    void *stats_raw = Fe_HelpersAddrToPtr(gBhState_0214);
    const BhFeHelpersPlayerStats *stats = stats_raw;
    void *str_fr_saved_raw = &gFeData_0161;
    void *str_fr_time_00_raw = &gFeData_0162;
    void *str_fr_time_0x_raw = &gFeData_0163;
    void *str_fr_time_x0_raw = &gFeData_0164;
    void *str_fr_time_xx_raw = &gFeData_0165;
    BhFeHelpersFnBridge text_fn;
    s32 total_score = 0;
    s32 total_lost = 0;
    u32 total_frames = 0U;
    u32 total_minutes;
    u32 hours;
    u32 mins;
    u32 secs;
    s16 era_idx;
    s32 frame_tick = 0;
    s32 timer_step = 0;

    text_fn.raw_render_fn = Render_Routine_057;
    gBhState_0161 = BH_FE_HELPERS_STATE_ENDING_FLAG;
    gFeData_0020 = BH_FE_HELPERS_MENU_STATE_SPLASH;

    eras[BH_FE_HELPERS_ERA_FINAL_IDX].people_saved = 0U;
    eras[BH_FE_HELPERS_ERA_FINAL_IDX].score = stats->score;
    eras[BH_FE_HELPERS_ERA_FINAL_IDX].time = (u16)(gBhState_0206 / BH_FE_HELPERS_MS_PER_SEC);

    for (era_idx = 0; era_idx < BH_FE_HELPERS_ERA_COUNT; era_idx++) {
        total_score += eras[era_idx].score;
        total_frames += (u32)eras[era_idx].time;
        total_lost += (s32)eras[era_idx].people_saved;
    }

    total_minutes = total_frames / BH_FE_HELPERS_SEC_PER_MIN;
    mins = total_minutes % BH_FE_HELPERS_SEC_PER_MIN;
    hours = total_minutes / BH_FE_HELPERS_SEC_PER_MIN;
    secs = total_frames % BH_FE_HELPERS_SEC_PER_MIN;

    do {
        Fe_Task_033(0);
        if (timer_step < BH_FE_HELPERS_ENDING_FADE_IN) {
            Fe_Task_031((s16)(timer_step * 0x10));
        } else {
            Fe_Task_031(0xAA);
        }

        Render_Routine_058();
        Fe_Task_071(0x19, frame_tick & 0xFFFF);
        Render_Routine_033();

        switch ((BhFeHelpersLanguage)gBhConst_0029) {
        case BH_FE_HELPERS_LANG_FRENCH:
            text_fn.fmt_text_fn("%@Beau travail, soldat!", 0x80U, 0);
            Fe_Task_071(0x3C, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%C", 0xC8U, 0xC8, 0xFE);
            text_fn.fmt_text_fn("%@Cette mission est un triomphe.", 0x80U, 1);
            Fe_Task_071(0x46, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn(str_fr_saved_raw, 0x80U, 2);
            Fe_Task_071(0x50, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Rentre chez toi, en paix.", 0x80U, 3);
            Fe_Task_071(0x78, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Score:   %d", 0x80U, 5, total_score);
            Fe_Task_071(0x8C, frame_tick & 0xFFFF);
            if ((mins < 10U) && (secs < 10U)) {
                text_fn.fmt_text_fn(str_fr_time_00_raw, 0x80U, 6, hours, mins, secs);
            } else if (mins < 10U) {
                text_fn.fmt_text_fn(str_fr_time_0x_raw, 0x80U, 6, hours, mins, secs);
            } else if (secs < 10U) {
                text_fn.fmt_text_fn(str_fr_time_x0_raw, 0x80U, 6, hours, mins, secs);
            } else {
                text_fn.fmt_text_fn(str_fr_time_xx_raw, 0x80U, 6, hours, mins, secs);
            }
            Fe_Task_071(0xA0, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%C", 0xAAU, 0xAA, 0xE0);
            text_fn.fmt_text_fn("%@Pertes humaines: %d\n", 0x80U, 7, total_lost);
            Fe_Task_071(0xB4, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Reliques: %d de 12", 0x80U, 8, (u32)gBhState_0198);
            break;

        case BH_FE_HELPERS_LANG_GERMAN:
            text_fn.fmt_text_fn("%@Gute Arbeit, Soldat!", 0x80U, 0);
            Fe_Task_071(0x3C, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%C", 0xC8U, 0xC8, 0xFE);
            text_fn.fmt_text_fn("%@Der Einsatz war erfolgreich. Du", 0x80U, 1);
            Fe_Task_071(0x46, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@hast die Menschheit vor den Aliens", 0x80U, 2);
            Fe_Task_071(0x50, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@gerettet. Zeit, nach Hause zu gehen.", 0x80U, 3);
            Fe_Task_071(0x78, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Punkte:   %d", 0x80U, 5, total_score);
            Fe_Task_071(0x8C, frame_tick & 0xFFFF);
            if ((mins < 10U) && (secs < 10U)) {
                text_fn.fmt_text_fn("%@Gesamtzeit:    %d:0%d:0%d", 0x80U, 6, hours, mins, secs);
            } else if (mins < 10U) {
                text_fn.fmt_text_fn("%@Gesamtzeit:    %d:0%d:%d", 0x80U, 6, hours, mins, secs);
            } else if (secs < 10U) {
                text_fn.fmt_text_fn("%@Gesamtzeit:    %d:%d:0%d", 0x80U, 6, hours, mins, secs);
            } else {
                text_fn.fmt_text_fn("%@Gesamtzeit:    %d:%d:%d", 0x80U, 6, hours, mins, secs);
            }
            Fe_Task_071(0xA0, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%C", 0xAAU, 0xAA, 0xE0);
            text_fn.fmt_text_fn("%@Menschl. Verluste: %d\n", 0x80U, 7, total_lost);
            Fe_Task_071(0xB4, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Artefakte: %d of 12", 0x80U, 8, (u32)gBhState_0198);
            break;

        case BH_FE_HELPERS_LANG_ENGLISH:
        default:
            text_fn.fmt_text_fn("%@Good work, soldier!", 0x80U, 0);
            Fe_Task_071(0x3C, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%C", 0xC8U, 0xC8, 0xFE);
            text_fn.fmt_text_fn("%@The mission was successful. You", 0x80U, 1);
            Fe_Task_071(0x46, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@have saved mankind from the aliens.", 0x80U, 2);
            Fe_Task_071(0x50, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Come on home.", 0x80U, 3);
            Fe_Task_071(0x78, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Score:   %d", 0x80U, 5, total_score);
            Fe_Task_071(0x8C, frame_tick & 0xFFFF);
            if ((mins < 10U) && (secs < 10U)) {
                text_fn.fmt_text_fn("%@Total Time:    %d:0%d:0%d", 0x80U, 6, hours, mins, secs);
            } else if (mins < 10U) {
                text_fn.fmt_text_fn("%@Total Time:    %d:0%d:%d", 0x80U, 6, hours, mins, secs);
            } else if (secs < 10U) {
                text_fn.fmt_text_fn("%@Total Time:    %d:%d:0%d", 0x80U, 6, hours, mins, secs);
            } else {
                text_fn.fmt_text_fn("%@Total Time:    %d:%d:%d", 0x80U, 6, hours, mins, secs);
            }
            Fe_Task_071(0xA0, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%C", 0xAAU, 0xAA, 0xE0);
            text_fn.fmt_text_fn("%@Humans lost: %d\n", 0x80U, 7, total_lost);
            Fe_Task_071(0xB4, frame_tick & 0xFFFF);
            text_fn.fmt_text_fn("%@Artifacts: %d of 12", 0x80U, 8, (u32)gBhState_0198);
            break;
        }

        Render_Routine_059();
        Fe_HelpersFinishFrame();

        if (timer_step < BH_FE_HELPERS_ENDING_SKIP_TICK) {
            timer_step = (frame_tick + 1) & 0xFFFF;
            frame_tick = timer_step;
        }
        if (((timer_step >= BH_FE_HELPERS_ENDING_SKIP_TICK) &&
             (Core_Routine_031(0, BH_FE_HELPERS_BTN_ACCEPT) != 0)) ||
            (timer_step >= BH_FE_HELPERS_ENDING_MAX_TICK)) {
            Render_Routine_035(0U, 0U, 0U, 0x40);
        }
        Render_Routine_037();
    } while (Render_Routine_036() == 0);
}

s32 Fe_Task_073(s32 hide_restart_opt) {
    s16 exit_timer = BH_FE_HELPERS_PAUSE_NONE;
    s32 selection = 0;

    gBhState_0068 = BH_FE_HELPERS_PAUSE_MODE;
    Render_Routine_058();
    Fe_Task_009();
    gFeData_0191 = BH_FE_HELPERS_PAUSE_INIT_FOCUS;
    gFeData_0190 = gFeData_0191;
    gFeData_0048 = 0U;

    do {
        Render_Routine_028();
        Core_Routine_054(0U);
        Render_Routine_026(0U, 0U, 0U, 0, 0xEF);
        Comms_Routine_009(0);

        if ((gFeData_0048 >= BH_FE_HELPERS_PAUSE_READY_TICKS) &&
            (gFeData_0048 < BH_FE_HELPERS_PAUSE_MAX_TICKS)) {
            Fe_Task_016(
                BH_FE_HELPERS_PAUSE_TITLE_WIN,
                BH_FE_HELPERS_PAUSE_TITLE_COUNT,
                (s16)(gFeData_0048 - 0x3DU)
            );
        }

        if (hide_restart_opt == 0) {
            Fe_Task_012(BH_FE_HELPERS_PAUSE_WIN_OPT5);
        }

        if ((gFeData_0048 >= BH_FE_HELPERS_PAUSE_INPUT_TICKS) &&
            (exit_timer == BH_FE_HELPERS_PAUSE_NONE)) {
            Fe_Task_017();
            Fe_Task_019();

            if (Core_Routine_031(0, BH_FE_HELPERS_BTN_ACCEPT) != 0) {
                selection = (s32)gFeData_0190 - BH_FE_HELPERS_PAUSE_SEL_OFFSET;
                Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT3);
                Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT4);
                Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT5);
                Audio_Routine_059(BH_FE_HELPERS_SFX_CONFIRM);
                exit_timer = BH_FE_HELPERS_PAUSE_EXIT_SHORT;
                if (selection == BH_FE_HELPERS_PAUSE_SEL_QUIT) {
                    exit_timer = BH_FE_HELPERS_PAUSE_EXIT_QUIT;
                    Fe_Task_016(BH_FE_HELPERS_PAUSE_WIN_QUIT, 1, 0);
                }
            }

            if (Core_Routine_031(0, BH_FE_HELPERS_BTN_CANCEL) != 0) {
                selection = BH_FE_HELPERS_PAUSE_SEL_CANCEL;
                exit_timer = BH_FE_HELPERS_PAUSE_EXIT_SHORT;
            }
        }

        if (gFeData_0048 >= BH_FE_HELPERS_PAUSE_READY_TICKS) {
            Fe_Task_029();
        }
        Render_Routine_059();

        if (gFeData_0048 < BH_FE_HELPERS_PAUSE_MAX_TICKS) {
            gFeData_0048 += 1U;
        }

        if (exit_timer == BH_FE_HELPERS_PAUSE_EXIT_SHORT) {
            Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT0);
            Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT1);
            Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT2);
            if (selection == BH_FE_HELPERS_PAUSE_SEL_QUIT) {
                Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_QUIT);
            } else {
                Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT3);
                Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT4);
                Fe_Task_007(BH_FE_HELPERS_PAUSE_WIN_OPT5);
            }
        }

        if ((exit_timer != BH_FE_HELPERS_PAUSE_NONE) && (exit_timer > 0)) {
            exit_timer -= 1;
        }

        if (gFeData_0048 < BH_FE_HELPERS_PAUSE_FADE_TICKS) {
            Fe_HelpersEmitGfxCmd(BH_FE_HELPERS_GFX_SETOTHERMODE_H_E, 0U);
            Fe_HelpersEmitGfxCmd(
                BH_FE_HELPERS_GFX_SETCOMBINE_HI,
                BH_FE_HELPERS_GFX_SETCOMBINE_PAUSE
            );
            Core_Routine_043();
        }

        BhDisplay_FinishFrameList();
    } while (exit_timer != 0);

    Render_Routine_058();
    if (selection == BH_FE_HELPERS_PAUSE_SEL_QUIT) {
        return BH_FE_PAUSE_QUIT;
    }
    if (selection == BH_FE_HELPERS_PAUSE_SEL_ALT) {
        return BH_FE_PAUSE_RESTART;
    }
    return BH_FE_PAUSE_RESUME;
}
