/* Frontend menu window state toggles, stick/D-pad navigation, numeric width layout, and gadget icon display list rendering. */
#include "game_api.h"
#include "frontend/frontend_flow_helpers.h"

STATIC_ASSERT(sizeof(FrontendFlowHelpersBhFeWindow) == 0x2A, "BhFeWindow must be 0x2A bytes");
STATIC_ASSERT(offsetof(FrontendFlowHelpersBhFeWindow, state) == 0x1C, "BhFeWindow.state must be at 0x1C");
STATIC_ASSERT(offsetof(FrontendFlowHelpersBhFeWindow, nav_left) == 0x22, "BhFeWindow.nav_left must be at 0x22");
STATIC_ASSERT(offsetof(FrontendFlowHelpersBhFeWindow, window_id) == 0x26, "BhFeWindow.window_id must be at 0x26");
STATIC_ASSERT(offsetof(FrontendFlowHelpersBhFeWindow, timer) == 0x28, "BhFeWindow.timer must be at 0x28");
STATIC_ASSERT(sizeof(BhFeEraItemRow) == 0x68, "BhFeEraItemRow must be 0x68 bytes");

/* Converts a 32-bit guest/segment address into a generic pointer without pointer casts. */
static void *Fe_AddrToPtr(u32 addr) {
    BhFeAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit address word without pointer casts. */
static u32 Fe_PtrToAddr(void *ptr) {
    BhFeAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    BhFeGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Returns the base pointer to the frontend window template table. */
static FrontendFlowHelpersBhFeWindow *Fe_GetWindowTemplates(void) {
    void *templates_raw = &gFeData_0001;

    return templates_raw;
}

/* Returns the pointer to the last slot in the active frontend window array. */
static FrontendFlowHelpersBhFeWindow *Fe_GetLastActiveWindow(void) {
    void *active_raw = &gFeData_0188;

    return active_raw;
}

/* Updates state (and optionally clears timer) for active windows whose ID is in [min_id, max_id]. */
static s32 Fe_UpdateWindowStateRange(
    s16 min_id,
    s16 max_id,
    u8 target_state,
    s32 require_disabled,
    s32 clear_timer
) {
    FrontendFlowHelpersBhFeWindow *templates = Fe_GetWindowTemplates();
    FrontendFlowHelpersBhFeWindow *active_win = Fe_GetLastActiveWindow();
    s32 idx;

    for (idx = BH_FE_WINDOW_LAST_IDX; idx >= 0; idx--) {
        u8 slot_id = active_win->window_id;

        if (((s32)slot_id >= (s32)min_id) && ((s32)slot_id <= (s32)max_id)) {
            if ((require_disabled == 0) || (active_win->state == BH_FE_WIN_STATE_DISABLED)) {
                templates[slot_id].state = target_state;
                active_win->state = target_state;
                if (clear_timer != 0) {
                    active_win->timer = 0;
                }
            }
        }
        active_win--;
    }

    return 0;
}

/* Checks whether an analog axis + D-pad pair is neutral and resets its repeat gate if so. */
static void Fe_ResetNeutralGate(s8 stick_axis, s32 dpad_mask, u32 *ready_flag, u32 *repeat_timer) {
    if ((stick_axis < BH_FE_STICK_THRESHOLD) &&
        (stick_axis >= -BH_FE_STICK_DEADZONE) &&
        (Core_Routine_031(0, dpad_mask) == 0)) {
        *ready_flag = 1U;
        *repeat_timer = BH_FE_REPEAT_INITIAL_DELAY;
    }
}

/* Returns non-zero if the axis repeat gate is ready or its countdown just hit zero. */
static s32 Fe_ConsumeRepeatGate(u32 *ready_flag, u32 *repeat_timer) {
    s16 next_timer;

    if (*ready_flag != 0U) {
        return 1;
    }

    next_timer = (s16)((s16)*repeat_timer - 1);
    *repeat_timer = (u32)(s32)next_timer;
    return (next_timer == 0) ? 1 : 0;
}

/* Clears a repeat gate's ready flag and enforces the minimum hold repeat interval. */
static void Fe_ArmHoldRepeat(u32 *ready_flag, u32 *repeat_timer) {
    *ready_flag = 0U;
    if ((s16)*repeat_timer < BH_FE_REPEAT_HOLD_DELAY) {
        *repeat_timer = BH_FE_REPEAT_HOLD_DELAY;
    }
}

/* Follows a window's directional neighbor link, skipping any disabled windows. */
static s16 Fe_FollowNavLink(const FrontendFlowHelpersBhFeWindow *templates, s16 start_id, u32 dir_offset) {
    s16 next_id = start_id;

    do {
        const FrontendFlowHelpersBhFeWindow *win = &templates[next_id];

        switch (dir_offset) {
        case 0U:
            next_id = (s16)win->nav_left;
            break;
        case 1U:
            next_id = (s16)win->nav_right;
            break;
        case 2U:
            next_id = (s16)win->nav_up;
            break;
        default:
            next_id = (s16)win->nav_down;
            break;
        }
    } while ((next_id != 0) && (templates[next_id].state == BH_FE_WIN_STATE_DISABLED));

    return next_id;
}

/* Cycles the selected era weapon slot horizontally in the given direction (-1 = left, +1 = right). */
static void Fe_CycleWeaponSlot(s32 dir) {
    void *weapons_raw = &gFeData_0172;
    const u8 *weapons_unlocked = weapons_raw;
    void *era_table_raw = &gFeData_0018;
    const BhFeEraItemRow *era_rows = era_table_raw;
    const BhFeEraItemEntry *era_entries = era_rows[gBhState_0004 - 1].entries;
    s16 attempts = BH_FE_WEAPON_SLOT_MAX;

    do {
        if (dir < 0) {
            if (gFeData_0194 <= 0) {
                gFeData_0194 = BH_FE_WEAPON_SLOT_MAX;
            } else {
                gFeData_0194 -= 1;
            }
        } else {
            if (gFeData_0194 >= BH_FE_WEAPON_SLOT_MAX) {
                gFeData_0194 = 0;
            } else {
                gFeData_0194 += 1;
            }
        }

        if ((weapons_unlocked[gFeData_0194] != 0U) &&
            (era_entries[gFeData_0194].item_ref != 0)) {
            break;
        }
        attempts -= 1;
    } while (attempts >= 0);

    if (gFeData_0194 != 0) {
        void *win_raw = Fe_Task_003(BH_FE_WIN_WEAPON_SELECT);
        FrontendFlowHelpersBhFeWindow *win = win_raw;

        win->timer = BH_FE_SELECT_FLASH_TIMER;
        Audio_Routine_059(BH_FE_SFX_ITEM_CYCLE);
    }
}

/* Cycles the selected gadget/artifact slot horizontally in the given direction (-1 = left, +1 = right). */
static void Fe_CycleGadgetSlot(s32 dir) {
    void *gadgets_raw = &gBhState_0172;
    const u8 *gadgets_unlocked = gadgets_raw;
    s16 attempts = BH_FE_GADGET_SLOT_COUNT;

    do {
        if (dir < 0) {
            if (gFeData_0195 >= BH_FE_GADGET_SLOT_COUNT) {
                gFeData_0195 = 0;
            } else {
                gFeData_0195 += 1;
            }
        } else {
            if (gFeData_0195 <= 0) {
                gFeData_0195 = BH_FE_GADGET_SLOT_COUNT - 1;
            } else {
                gFeData_0195 -= 1;
            }
        }
        attempts -= 1;
    } while ((gadgets_unlocked[gFeData_0195] == 0U) && (attempts >= 0));

    {
        void *win_raw = Fe_Task_003(BH_FE_WIN_GADGET_SELECT);
        FrontendFlowHelpersBhFeWindow *win = win_raw;

        win->timer = BH_FE_SELECT_FLASH_TIMER;
        Audio_Routine_059(BH_FE_SFX_ITEM_CYCLE);
    }
}

/* Emits RSP/RDP display list commands to draw a 24x24 CI8 gadget icon centered at (center_x, center_y). */
static void Fe_DrawGadgetIcon(u8 gadget_id, s16 center_x, s16 center_y, f32 scale_x, f32 scale_y) {
    void *sprite_table_raw = &gBhConst_0190;
    const s32 *sprite_table = sprite_table_raw;
    s32 sprite_idx = sprite_table[gadget_id];
    u32 tlut_addr = Fe_PtrToAddr(&gArenaWork_0108);
    u32 tex_addr = (Fe_PtrToAddr(&gArenaWork_0107) + ((u32)sprite_idx * BH_FE_GADGET_TEX_STRIDE_BYTES)) & BH_FE_PHYS_ADDR_MASK;
    s32 half_w = (s32)(BH_FE_GADGET_ICON_HALF_PX * scale_x);
    s32 half_h = (s32)(BH_FE_GADGET_ICON_HALF_PX * scale_y);
    u32 xh = (u32)((center_x + half_w + BH_FE_GADGET_ICON_OFFSET_PX) * 4) & 0xFFFU;
    u32 yh = (u32)((center_y + half_h + BH_FE_GADGET_ICON_OFFSET_PX) * 4) & 0xFFFU;
    u32 xl = (u32)(((center_x - half_w) + BH_FE_GADGET_ICON_OFFSET_PX) * 4) & 0xFFFU;
    u32 yl = (u32)(((center_y - half_h) + BH_FE_GADGET_ICON_OFFSET_PX) * 4) & 0xFFFU;
    u32 dsdx = (u32)(s32)((1.0f / scale_x) * 1024.0f);
    u32 dtdy = (u32)(s32)((1.0f / scale_y) * 1024.0f);

    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_LUT, BH_FE_GFX_LUT_ENABLE);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_FILT, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTIMG_TLUT, tlut_addr);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_LOAD_7, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_TLUT, BH_FE_GFX_TILE7_BASE);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_LOADTLUT, BH_FE_GFX_LOADTLUT_256);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(
        BH_FE_GFX_SETPRIMCOLOR,
        (gadget_id != 0U) ? BH_FE_GFX_COLOR_UNLOCKED : BH_FE_GFX_COLOR_LOCKED
    );
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_PIPE, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, BH_FE_GFX_RENDERMODE_XLU);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_ICON, BH_FE_GFX_SETCOMBINE_ICON_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTIMG_CI8, tex_addr);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_CI8_LOAD, BH_FE_GFX_TILE7_BASE);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPLOADSYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_LOADBLOCK, BH_FE_GFX_LOADBLOCK_24X24);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILE_CI8_DRAW, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_SETTILESIZE, BH_FE_GFX_TILESIZE_24X24);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_TEXRECT | (xh << 12) | yh, (xl << 12) | yl);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPHALF_1, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_RDPHALF_2, (dsdx << 16) | (dtdy & 0xFFFFU));
    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
}

s32 Fe_Task_012(s16 window_id) {
    return Fe_UpdateWindowStateRange(window_id, window_id, BH_FE_WIN_STATE_DISABLED, 0, 0);
}

s32 Fe_Task_013(s16 min_id, s16 max_id) {
    return Fe_UpdateWindowStateRange(min_id, max_id, BH_FE_WIN_STATE_DISABLED, 0, 0);
}

s32 Fe_Task_014(s16 window_id) {
    return Fe_UpdateWindowStateRange(window_id, window_id, BH_FE_WIN_STATE_NORMAL, 1, 1);
}

s32 Fe_Task_015(s16 min_id, s16 max_id) {
    return Fe_UpdateWindowStateRange(min_id, max_id, BH_FE_WIN_STATE_NORMAL, 1, 1);
}

void Fe_Task_016(s16 base_id, s16 count, s16 tick) {
    if ((tick & 7) == 0) {
        s32 step_idx = tick >> 3;

        if (step_idx < (s32)count) {
            Fe_Task_005((s16)(step_idx + (s32)base_id));
        }
    }
}

void Fe_Task_017(void) {
    const FrontendFlowHelpersBhFeWindow *templates = Fe_GetWindowTemplates();
    const FrontendFlowHelpersBhFeWindow *cur_win;
    s32 moved_up = 0;
    s16 next_id;

    Fe_ResetNeutralGate(gBhState_0091, BH_FE_BTN_DPAD_X_MASK, &gFeData_0026, &gFeData_0028);
    Fe_ResetNeutralGate(gBhState_0387, BH_FE_BTN_DPAD_Y_MASK, &gFeData_0027, &gFeData_0029);

    next_id = gFeData_0190;
    cur_win = &templates[next_id];

    if (Fe_ConsumeRepeatGate(&gFeData_0026, &gFeData_0028) != 0) {
        if (((gBhState_0091 < -BH_FE_STICK_DEADZONE) || (Core_Routine_031(0, BH_FE_BTN_DPAD_LEFT) != 0)) &&
            (cur_win->nav_left != 0U)) {
            next_id = Fe_FollowNavLink(templates, next_id, 0U);
        } else if (((gBhState_0091 >= BH_FE_STICK_THRESHOLD) || (Core_Routine_031(0, BH_FE_BTN_DPAD_RIGHT) != 0)) &&
                   (cur_win->nav_right != 0U)) {
            next_id = Fe_FollowNavLink(templates, next_id, 1U);
        }
    }

    if ((next_id != gFeData_0190) && (next_id != 0)) {
        gFeData_0190 = next_id;
        Fe_ArmHoldRepeat(&gFeData_0026, &gFeData_0028);
        Audio_Routine_059(BH_FE_SFX_NAV_MOVE);
        return;
    }

    if (Fe_ConsumeRepeatGate(&gFeData_0027, &gFeData_0029) != 0) {
        if (((gBhState_0387 >= BH_FE_STICK_THRESHOLD) || (Core_Routine_031(0, BH_FE_BTN_DPAD_UP) != 0)) &&
            (cur_win->nav_up != 0U)) {
            next_id = Fe_FollowNavLink(templates, next_id, 2U);
            moved_up = 1;
        } else if (((gBhState_0387 < -BH_FE_STICK_DEADZONE) || (Core_Routine_031(0, BH_FE_BTN_DPAD_DOWN) != 0)) &&
                   (cur_win->nav_down != 0U)) {
            next_id = Fe_FollowNavLink(templates, next_id, 3U);
        }
    }

    if ((next_id != gFeData_0190) && (next_id != 0)) {
        gFeData_0190 = next_id;
        Fe_ArmHoldRepeat(&gFeData_0027, &gFeData_0029);
        Audio_Routine_059((moved_up != 0) ? BH_FE_SFX_NAV_UP : BH_FE_SFX_NAV_MOVE);
    }
}

void Fe_Task_018(s32 base_window_id, s16 mode) {
    s16 prev_selected;

    gFeData_0192 = (s16)((gFeData_0190 - base_window_id) - 1);
    prev_selected = gFeData_0190;

    Fe_ResetNeutralGate(gBhState_0091, BH_FE_BTN_DPAD_X_MASK, &gFeData_0030, &gFeData_0032);
    Fe_ResetNeutralGate(gBhState_0387, BH_FE_BTN_DPAD_Y_MASK, &gFeData_0031, &gFeData_0033);

    if (Fe_ConsumeRepeatGate(&gFeData_0030, &gFeData_0032) != 0) {
        if ((gBhState_0091 < -BH_FE_STICK_DEADZONE) || (Core_Routine_031(0, BH_FE_BTN_DPAD_LEFT) != 0)) {
            switch (mode) {
            case BH_FE_NAV_MODE_GADGET:
                Fe_CycleGadgetSlot(-1);
                break;
            case BH_FE_NAV_MODE_WEAPON:
                Fe_CycleWeaponSlot(-1);
                break;
            default:
                Audio_Routine_059(BH_FE_SFX_NAV_MOVE);
                gFeData_0190 = BH_FE_WIN_SUBMENU_LEFT;
                break;
            }
            Fe_ArmHoldRepeat(&gFeData_0030, &gFeData_0032);
        }

        if ((gBhState_0091 >= BH_FE_STICK_THRESHOLD) || (Core_Routine_031(0, BH_FE_BTN_DPAD_RIGHT) != 0)) {
            switch (mode) {
            case BH_FE_NAV_MODE_GADGET:
                Fe_CycleGadgetSlot(1);
                break;
            case BH_FE_NAV_MODE_WEAPON:
                Fe_CycleWeaponSlot(1);
                break;
            default:
                gFeData_0190 = BH_FE_WIN_SUBMENU_RIGHT;
                Audio_Routine_059(BH_FE_SFX_NAV_MOVE);
                break;
            }
            Fe_ArmHoldRepeat(&gFeData_0030, &gFeData_0032);
        }
    }

    if (Fe_ConsumeRepeatGate(&gFeData_0031, &gFeData_0033) != 0) {
        if ((gBhState_0387 >= BH_FE_STICK_THRESHOLD) || (Core_Routine_031(0, BH_FE_BTN_DPAD_UP) != 0)) {
            if (mode == BH_FE_NAV_MODE_DEFAULT) {
                gFeData_0190 = BH_FE_WIN_SUBMENU_LEFT;
            }
            Fe_ArmHoldRepeat(&gFeData_0031, &gFeData_0033);
            if (prev_selected != gFeData_0190) {
                Audio_Routine_059(BH_FE_SFX_NAV_UP);
            }
        }

        if ((gBhState_0387 < -BH_FE_STICK_DEADZONE) || (Core_Routine_031(0, BH_FE_BTN_DPAD_DOWN) != 0)) {
            if (mode == BH_FE_NAV_MODE_DEFAULT) {
                gFeData_0190 = BH_FE_WIN_SUBMENU_DOWN;
            }
            Fe_ArmHoldRepeat(&gFeData_0031, &gFeData_0033);
            if (prev_selected != gFeData_0190) {
                Audio_Routine_059(BH_FE_SFX_NAV_MOVE);
            }
        }
    }
}

void Fe_Task_019(void) {
    void *cur_raw = Fe_Task_003(gFeData_0190);
    void *prev_raw = Fe_Task_003(gFeData_0191);
    FrontendFlowHelpersBhFeWindow *cur_win = cur_raw;
    FrontendFlowHelpersBhFeWindow *prev_win = prev_raw;

    if ((cur_win != NULL) && (cur_win != prev_win) && (cur_win->state != BH_FE_WIN_STATE_DISABLED)) {
        gFeData_0191 = gFeData_0190;
        if ((prev_win != NULL) && (prev_win->window_type == BH_FE_WIN_TYPE_MODAL)) {
            (void)Fe_Task_010(prev_win, 1);
        }
        (void)Fe_Task_004();
        cur_win->state = BH_FE_WIN_STATE_SELECTED;
        cur_win->timer = 0;
        if ((s32)cur_win->anim_progress >= BH_FE_ANIM_PROGRESS_LIMIT) {
            cur_win->anim_progress = BH_FE_ANIM_PROGRESS_MAX;
            cur_win->anim_delta = BH_FE_ANIM_STEP_OPEN;
        }
    }
}

s32 Fe_Task_020(void) {
    FrontendFlowHelpersBhFeWindow *active_win = Fe_GetLastActiveWindow();
    s32 idx;

    for (idx = BH_FE_WINDOW_LAST_IDX; idx >= 0; idx--) {
        active_win->window_type = BH_FE_WIN_TYPE_INACTIVE;
        active_win--;
    }

    return 0;
}

s16 Fe_Task_021(s32 value) {
    s32 max_width = (s32)Render_Routine_054("7", 0) * BH_FE_SCORE_MAX_WIDTH_SCALE;
    s32 total_width = 0;
    s32 remaining = value;
    s16 digit_count = 0;
    s16 digit_idx;
    u8 digit_buf[2];

    if (value > 0) {
        do {
            digit_count += 1;
            remaining = (s32)((f32)remaining / 10.0f);
        } while (remaining > 0);
    }

    digit_buf[1] = 0U;
    for (digit_idx = 0; digit_idx < digit_count; digit_idx++) {
        s32 pow10 = 1;
        s16 exp_idx;
        s32 shifted;

        for (exp_idx = 0; exp_idx < digit_idx; exp_idx++) {
            pow10 *= 10;
        }

        shifted = (s32)((f32)value / (f32)pow10);
        digit_buf[0] = (u8)((shifted - ((s32)((f32)shifted / 10.0f) * 10)) + 0x30);
        total_width += (s32)Render_Routine_054(digit_buf, 0) * BH_FE_GLYPH_WIDTH_SCALE;
    }

    if (value == 0) {
        total_width = (s32)Render_Routine_054("0", 0) * BH_FE_GLYPH_WIDTH_SCALE;
    }

    return (s16)(max_width - total_width);
}

void Fe_Task_022(s32 center_x, s32 center_y, f32 scale_x, f32 scale_y) {
    void *slots_raw = &gBhState_0172;
    const u8 *gadget_slots = slots_raw;
    s32 grid_idx = 0;
    s32 slot_idx;

    for (slot_idx = BH_FE_GADGET_SLOT_COUNT - 1; slot_idx >= 0; slot_idx--) {
        u8 gadget_id = gadget_slots[slot_idx];

        if (gadget_id != 0U) {
            s32 col = grid_idx % BH_FE_GADGET_GRID_COLS;
            s32 row = grid_idx / BH_FE_GADGET_GRID_COLS;
            s16 icon_x = (s16)((f64)(center_x - (s16)(s32)((BH_FE_GADGET_GRID_SPAN_PX * scale_x) / 2.0f)) +
                               ((f64)col * BH_FE_GADGET_GRID_STEP_PX * (f64)scale_x));
            s16 icon_y = (s16)((f64)(center_y - (s16)(s32)((BH_FE_GADGET_GRID_SPAN_PX * scale_y) / 2.0f)) +
                               ((f64)row * BH_FE_GADGET_GRID_STEP_PX * (f64)scale_y));

            grid_idx += 1;
            Fe_DrawGadgetIcon(gadget_id, icon_x, icon_y, scale_x, scale_y);
        }
    }
}

void Fe_Task_023(s16 center_x, s16 center_y, f32 scale_x, f32 scale_y) {
    void *slots_raw = &gBhState_0172;
    const u8 *gadget_slots = slots_raw;
    u8 gadget_id = gadget_slots[gFeData_0195];

    if (gadget_id != 0U) {
        Fe_DrawGadgetIcon(gadget_id, center_x, center_y, scale_x * 2.0f, scale_y * 2.0f);
    }
}
