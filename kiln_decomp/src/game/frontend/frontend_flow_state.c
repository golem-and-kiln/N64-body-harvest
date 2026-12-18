/* Frontend menu flow state machines: main menu, save-slot select/copy/erase, splash transition, and credits playback. */
#include "game_api.h"
#include "frontend/frontend_flow_state.h"

STATIC_ASSERT(sizeof(BhFeFlowWindow) == 0x2A, "BhFeFlowWindow must be 0x2A bytes");
STATIC_ASSERT(offsetof(BhFeFlowWindow, nav_down) == 0x25, "BhFeFlowWindow.nav_down must be at 0x25");
STATIC_ASSERT(sizeof(BhFeSaveSlotName) == 7, "BhFeSaveSlotName must be 7 bytes");
STATIC_ASSERT(sizeof(BhFeFrameBufferPair) == 8, "BhFeFrameBufferPair must be 8 bytes");

/* Converts a 32-bit guest address into a generic pointer without a pointer cast. */
static void *Fe_AddrToPtr(u32 addr) {
    BhFeFlowAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Packs a small integer argument into void * for fixed-signature Render_Routine_057 calls. */
static void *Fe_PackArg(s32 value) {
    BhFeFlowAddrConv conv = { 0 };

    conv.addr = (uintptr_t)value;
    return conv.ptr;
}

/* Converts a string literal to u8 * via void * without a pointer cast. */
static u8 *Fe_TextArg(void *str) {
    return str;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    BhFeFlowGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeFlowGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Returns the base pointer to the frontend window template table. */
static BhFeFlowWindow *Fe_GetWindowTemplates(void) {
    void *templates_raw = &gFeData_0001;

    return templates_raw;
}

/* Refreshes the cached level, score, and player name for a single save slot. */
static void Fe_LoadSaveSlotCache(s32 slot_idx) {
    void *levels_raw = &gFeData_0178;
    u8 *slot_levels = levels_raw;
    void *scores_raw = &gFeData_0181;
    s32 *slot_scores = scores_raw;
    void *names_raw = &gFeData_0184;
    BhFeSaveSlotName *slot_names = names_raw;

    slot_levels[slot_idx] = (u8)Core_Routine_016(slot_idx);
    slot_scores[slot_idx] = Core_Routine_018(slot_idx);
    Core_Routine_017(slot_idx, &slot_names[slot_idx]);
}

s32 Fe_Task_036(void) {
    Fe_Task_057(Fe_Task_001(), 0);
    Fe_Task_072();
    Audio_Routine_035();
    Fe_Task_070();
    gBhState_0039 = BH_FE_STATE_DEFAULT;
    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    Fe_Task_009();
    return BH_FE_FLOW_CONFIRM;
}

s32 Fe_Task_037(void) {
    u32 cue_table_a[BH_FE_CREDITS_CUE_A_COUNT];
    u32 cue_table_b[BH_FE_CREDITS_CUE_B_COUNT];
    void *cue_src_a_raw = &gFeData_0041;
    const u32 *cue_src_a = cue_src_a_raw;
    void *cue_src_b_raw = &gFeData_0042;
    const u32 *cue_src_b = cue_src_b_raw;
    s32 result = BH_FE_FLOW_RUNNING;
    s32 i;

    for (i = 0; i < BH_FE_CREDITS_CUE_A_COUNT; i++) {
        cue_table_a[i] = cue_src_a[i];
    }
    for (i = 0; i < BH_FE_CREDITS_CUE_B_COUNT; i++) {
        cue_table_b[i] = cue_src_b[i];
    }

    gBhState_0039 = BH_FE_STATE_CREDITS;
    gBhState_0139 = 0xFF;
    gBhState_0140 = 0x40;
    gBhState_0141 = 0;
    gBhState_0143 = 0U;
    gBhState_0144 = 0U;
    gBhState_0142 = 0U;
    gFeData_0193 = 0;
    gFeData_0177 = 1;

    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_4, BH_FE_GFX_MODE_VAL_20);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_6, BH_FE_GFX_MODE_VAL_40);

    Render_Routine_057(
        Fe_TextArg("%C"),
        Fe_PackArg(BH_FE_CREDITS_TEXT_RGB),
        BH_FE_CREDITS_TEXT_RGB,
        Fe_PackArg(BH_FE_CREDITS_TEXT_RGB)
    );
    Render_Routine_057(Fe_TextArg("%a"), Fe_PackArg(BH_FE_CREDITS_TEXT_ALPHA), 0, NULL);

    Fe_Task_075();
    Fe_Task_069();

    do {
        s32 credits_finished;
        s16 cue_idx_a;
        s16 cue_idx_b;

        Fe_Task_055(1);
        Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_4, 0U);
        credits_finished = Fe_Task_076(0);
        Render_Routine_059();
        Fe_EmitGfxCmd(BH_FE_GFX_RDPFULLSYNC, 0U);
        Fe_EmitGfxCmd(BH_FE_GFX_ENDDL, 0U);
        osSendMesg(&gBhState_0317, &gBhConst_0035, BH_FE_MESG_BLOCK);

        cue_idx_a = (s16)gFeData_0044;
        if (gFeData_0043 == cue_table_a[gFeData_0044]) {
            gFeData_0044 += 1U;
            Audio_Routine_023(cue_idx_a);
            gBhConst_0189 += 1;
        }

        cue_idx_b = (s16)gFeData_0045;
        if (gFeData_0043 == cue_table_b[gFeData_0045]) {
            gFeData_0045 += 1U;
            Audio_Routine_022(cue_idx_b);
            gBhConst_0188 += 1;
        }

        gFeData_0043 += 1U;
        if ((Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) || (credits_finished != 0)) {
            result = BH_FE_FLOW_CONFIRM;
            Render_Routine_035(0U, 0U, 0U, BH_FE_CREDITS_FADE_STEPS);
        }
    } while (Render_Routine_036() == 0);

    gBhConst_0187 += 1;
    gFeData_0043 = 0U;
    gBhState_0039 = BH_FE_STATE_DEFAULT;
    gFeData_0045 = 0U;
    gFeData_0044 = 0U;
    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    Fe_Task_009();
    return result;
}

s16 Fe_Task_038(void) {
    BhFeFlowWindow *templates = Fe_GetWindowTemplates();
    void *names_raw = &gFeData_0184;
    BhFeSaveSlotName *slot_names = names_raw;
    u32 ticks = 0U;
    s16 result = BH_FE_FLOW_RUNNING;
    s32 has_nonempty_slot = 0;
    s32 slot;
    s32 selected_slot;

    gFeData_0191 = (s16)(gBhState_0157 + BH_FE_SLOT_WIN_OFFSET);
    gFeData_0190 = gFeData_0191;
    Fe_Task_019();

    templates[BH_FE_WIN_SLOT_0].focus_state = BH_FE_FOCUS_NONE;
    templates[BH_FE_WIN_SLOT_1].focus_state = BH_FE_FOCUS_NONE;
    templates[BH_FE_WIN_SLOT_2].focus_state = BH_FE_FOCUS_NONE;
    templates[gFeData_0190].focus_state = BH_FE_FOCUS_ACTIVE;

    for (slot = BH_FE_SAVE_SLOT_COUNT - 1; slot >= 0; slot--) {
        Fe_LoadSaveSlotCache(slot);
        if (slot_names[slot].chars[1] != BH_FE_EMPTY_SLOT_TAG_CHAR) {
            has_nonempty_slot = 1;
        }
    }

    templates[BH_FE_WIN_SLOT_2].nav_down = BH_FE_WIN_SLOT_ERASE;

    do {
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            Fe_Task_016(BH_FE_WIN_SLOT_PANEL, BH_FE_WIN_SLOT_COPY, (s16)ticks);
        }

        if (has_nonempty_slot == 0) {
            Fe_Task_012(BH_FE_WIN_SLOT_ERASE);
            Fe_Task_012(BH_FE_WIN_SLOT_COPY);
        } else {
            Fe_Task_014(BH_FE_WIN_SLOT_ERASE);
            Fe_Task_014(BH_FE_WIN_SLOT_COPY);
        }

        if (ticks >= BH_FE_LONG_INPUT_DELAY) {
            Fe_Task_017();
            Fe_Task_019();
            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                result = gFeData_0190;
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_FLOW_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_FLOW_RUNNING);

    selected_slot = (s32)gFeData_0190 - BH_FE_SLOT_WIN_OFFSET;
    if (selected_slot < BH_FE_SAVE_SLOT_COUNT) {
        gBhState_0157 = selected_slot;
    }

    Audio_Routine_059(BH_FE_SFX_CONFIRM);

    if (result == BH_FE_FLOW_CANCEL) {
        s16 fade;

        Fe_Task_011();
        for (fade = BH_FE_FADE_OUT_START; fade >= 0; fade = (s16)(fade - BH_FE_FADE_OUT_STEP)) {
            Fe_Task_033(0);
            Fe_Task_031(fade);
            Fe_Task_029();
            Render_Routine_059();
            BhDisplay_FinishFrameList();
        }
        return result;
    }

    if (((s32)gFeData_0190 - 1) >= 4) {
        return result;
    }

    if (gBhState_0157 < BH_FE_SAVE_SLOT_COUNT) {
        u8 slot_name[BH_FE_SAVE_NAME_STACK_SIZE];

        Save_ReadSlotData(gBhState_0157);
        Core_Routine_017(gBhState_0157, slot_name);
        osSyncPrintf("slot name: %s\n", slot_name);
        if (slot_name[1] == BH_FE_EMPTY_SLOT_TAG_CHAR) {
            result = BH_FE_FLOW_RUNNING;
            osSyncPrintf("empty slot!!!!!!!!!!!!!!!!!!!!!!!!!\n");
        }
        if (result < BH_FE_WIN_SLOT_ERASE) {
            gFeData_0193 = 0;
            Fe_Task_011();
        }
        Render_Routine_058();
    }

    return result;
}

s32 Fe_Task_039(void) {
    return BH_FE_FLOW_TIMEOUT;
}

void Fe_Task_040(s32 *src_fb, void *dst_tiles) {
    s32 *dst = dst_tiles;
    s32 tile_y;

    for (tile_y = 0; tile_y < BH_FE_TILE_ROWS; tile_y++) {
        s32 tile_x;

        for (tile_x = 0; tile_x < BH_FE_TILE_COLS; tile_x++) {
            s32 row;

            for (row = 0; row < BH_FE_TILE_HEIGHT; row++) {
                const s32 *src_row = &src_fb[((tile_y * BH_FE_TILE_HEIGHT) + row) * BH_FE_FB_STRIDE_WORDS +
                                             (tile_x * BH_FE_TILE_WIDTH_WORDS)];
                s32 word;

                for (word = 0; word < BH_FE_TILE_WIDTH_WORDS; word++) {
                    *dst++ = src_row[word];
                }
            }
        }
    }
}

s32 Fe_Task_041(void) {
    u32 ticks = 0U;
    s32 result = BH_FE_FLOW_RUNNING;

    Fe_Task_011();
    gFeData_0191 = BH_FE_WIN_INTRO_SPLASH;
    gFeData_0190 = gFeData_0191;

    do {
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            Fe_Task_016(BH_FE_WIN_INTRO_SPLASH, 1, (s16)ticks);
        }
        if (ticks >= BH_FE_SPLASH_INPUT_DELAY) {
            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                result = BH_FE_FLOW_CONFIRM;
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_FLOW_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        ticks += 1U;
        if (ticks >= BH_FE_SPLASH_TIMEOUT_TICKS) {
            result = BH_FE_FLOW_TIMEOUT;
        }
    } while (result == BH_FE_FLOW_RUNNING);

    Audio_Routine_059(BH_FE_SFX_CONFIRM);

    if (result == BH_FE_FLOW_CONFIRM) {
        void *fb_pair_raw = &gBhState_0269;
        const BhFeFrameBufferPair *fb_pair = fb_pair_raw;
        void *src_fb_raw = Fe_AddrToPtr(fb_pair->buffers[gBhConst_0050 ^ 1U]);
        s32 *src_fb = src_fb_raw;
        s16 fade;

        Fe_Task_011();
        for (fade = 0; fade != BH_FE_FADE_IN_LIMIT; fade = (s16)(fade + BH_FE_FADE_IN_STEP)) {
            s16 clamped_fade = (fade >= (BH_FE_FADE_IN_MAX + 1)) ? BH_FE_FADE_IN_MAX : fade;

            Fe_Task_033((fade < BH_FE_FADE_IN_MAX) ? 0 : 1);
            Fe_Task_031(clamped_fade);
            Fe_Task_029();
            Render_Routine_059();
            BhDisplay_FinishFrameList();
        }
        Fe_Task_040(src_fb, &gFeData_0173);
    }

    Render_Routine_058();
    Fe_Task_011();
    gFeData_0177 = 1;
    return result;
}

s32 Fe_Task_042(void) {
    u32 ticks = 0U;
    s32 result = BH_FE_FLOW_RUNNING;

    Fe_Task_011();
    gFeData_0191 = BH_FE_WIN_YESNO_DEFAULT;
    gFeData_0190 = gFeData_0191;

    do {
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            Fe_Task_016(BH_FE_WIN_YESNO_BASE, 3, (s16)ticks);
        }
        if (ticks >= BH_FE_SUBMENU_INPUT_DELAY) {
            Fe_Task_017();
            Fe_Task_019();
            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                result = BH_FE_FLOW_CANCEL;
                if (gFeData_0190 == BH_FE_WIN_YESNO_YES) {
                    result = BH_FE_FLOW_CONFIRM;
                }
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_FLOW_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_FLOW_RUNNING);

    Render_Routine_058();
    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    Fe_Task_011();
    return result;
}

s32 Fe_Task_043(void) {
    u32 ticks = 0U;
    s32 result = BH_FE_FLOW_RUNNING;

    Fe_Task_011();
    gFeData_0191 = BH_FE_WIN_OPTIONS_DEFAULT;
    gFeData_0190 = gFeData_0191;

    do {
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            Fe_Task_016(BH_FE_WIN_OPTIONS_BASE, 3, (s16)ticks);
        }
        if (ticks >= BH_FE_SUBMENU_INPUT_DELAY) {
            Fe_Task_017();
            Fe_Task_019();
            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                result = BH_FE_FLOW_CONFIRM;
                if (gFeData_0190 == BH_FE_WIN_OPTIONS_DEFAULT) {
                    gBhState_0210 |= BH_FE_OPTION_FLAG_BIT;
                }
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_FLOW_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_FLOW_RUNNING);

    Render_Routine_058();
    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    Fe_Task_011();
    return result;
}

s32 Fe_Task_044(void) {
    BhFeFlowWindow *templates = Fe_GetWindowTemplates();
    void *names_raw = &gFeData_0184;
    BhFeSaveSlotName *slot_names = names_raw;
    u32 ticks = 0U;
    s32 result = BH_FE_FLOW_RUNNING;
    s32 found_valid = 0;
    s32 slot;

    Fe_Task_007(BH_FE_WIN_SLOT_PANEL);
    Fe_Task_007(BH_FE_WIN_SLOT_ERASE);
    Fe_Task_007(BH_FE_WIN_SLOT_COPY);
    Fe_Task_005(BH_FE_WIN_CONFIRM_BASE);
    gBhState_0157 = 0;

    for (slot = 0; slot < BH_FE_SAVE_SLOT_COUNT; slot++) {
        s16 win_id = (s16)(slot + BH_FE_SLOT_WIN_OFFSET);

        Core_Routine_017(slot, &slot_names[slot]);
        if (slot_names[slot].chars[1] == BH_FE_EMPTY_SLOT_TAG_CHAR) {
            Fe_Task_012(win_id);
        } else {
            Fe_Task_014(win_id);
            if (found_valid == 0) {
                gFeData_0190 = win_id;
                found_valid = 1;
            }
        }
    }

    Fe_Task_019();
    templates[BH_FE_WIN_SLOT_2].nav_down = 0U;

    do {
        if (ticks >= BH_FE_SLOT_INPUT_DELAY) {
            Fe_Task_017();
            Fe_Task_019();
            if ((Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) &&
                (slot_names[gFeData_0190 - BH_FE_SLOT_WIN_OFFSET].chars[1] != BH_FE_EMPTY_SLOT_TAG_CHAR)) {
                result = BH_FE_FLOW_CONFIRM;
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_FLOW_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_FLOW_RUNNING);

    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    gBhState_0157 = (s32)gFeData_0190 - BH_FE_SLOT_WIN_OFFSET;
    if ((result != BH_FE_FLOW_CANCEL) && (Fe_Task_042() == BH_FE_FLOW_CONFIRM)) {
        gBhState_0127 = BH_FE_SAVE_CMD_ERASE;
    }

    Render_Routine_058();
    Fe_Task_011();
    Fe_Task_034();
    return gBhState_0157;
}

s32 Fe_Task_045(void) {
    BhFeFlowWindow *templates = Fe_GetWindowTemplates();
    void *names_raw = &gFeData_0184;
    BhFeSaveSlotName *slot_names = names_raw;
    u32 ticks = 0U;
    s32 result = BH_FE_FLOW_RUNNING;
    s32 found_valid = 0;
    s32 slot;

    Fe_Task_007(BH_FE_WIN_SLOT_PANEL);
    Fe_Task_007(BH_FE_WIN_SLOT_ERASE);
    Fe_Task_007(BH_FE_WIN_SLOT_COPY);
    Fe_Task_005(BH_FE_WIN_COPY_SRC_PROMPT);
    gBhState_0157 = 0;

    for (slot = 0; slot < BH_FE_SAVE_SLOT_COUNT; slot++) {
        s16 win_id = (s16)(slot + BH_FE_SLOT_WIN_OFFSET);

        Core_Routine_017(slot, &slot_names[slot]);
        if (slot_names[slot].chars[1] == BH_FE_EMPTY_SLOT_TAG_CHAR) {
            Fe_Task_012(win_id);
        } else {
            Fe_Task_014(win_id);
            if (found_valid == 0) {
                gFeData_0190 = win_id;
                found_valid = 1;
            }
        }
    }

    Fe_Task_019();
    templates[BH_FE_WIN_SLOT_2].nav_down = 0U;

    do {
        if (ticks >= BH_FE_SLOT_INPUT_DELAY) {
            Fe_Task_017();
            Fe_Task_019();
            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                s32 src_slot = (s32)gFeData_0190 - BH_FE_SLOT_WIN_OFFSET;

                gBhState_0158 = src_slot;
                if (slot_names[src_slot].chars[1] != BH_FE_EMPTY_SLOT_TAG_CHAR) {
                    result = BH_FE_FLOW_CONFIRM;
                }
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_FLOW_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
        if (result == BH_FE_FLOW_CANCEL) {
            Render_Routine_058();
            Fe_Task_011();
        }
    } while (result == BH_FE_FLOW_RUNNING);

    Fe_Task_015(BH_FE_WIN_SLOT_0, BH_FE_WIN_SLOT_2);
    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    Fe_Task_012(gFeData_0190);
    gFeData_0190 = (gFeData_0190 == BH_FE_WIN_SLOT_0) ? BH_FE_WIN_SLOT_1 : BH_FE_WIN_SLOT_0;
    Fe_Task_017();

    if (result != BH_FE_FLOW_CANCEL) {
        result = BH_FE_FLOW_RUNNING;
        Fe_Task_007(BH_FE_WIN_COPY_SRC_PROMPT);
        Fe_Task_005(BH_FE_WIN_COPY_DST_PROMPT);

        do {
            if (ticks >= BH_FE_LONG_INPUT_DELAY) {
                Fe_Task_017();
                Fe_Task_019();
                if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                    s32 dst_slot = (s32)gFeData_0190 - BH_FE_SLOT_WIN_OFFSET;

                    gBhState_0159 = dst_slot;
                    if (dst_slot != gBhState_0158) {
                        result = BH_FE_FLOW_CONFIRM;
                    }
                }
                if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                    result = BH_FE_FLOW_CANCEL;
                }
            }

            Fe_Task_033(0);
            Fe_Task_029();
            Render_Routine_059();
            BhDisplay_FinishFrameList();
            ticks += 1U;
        } while (result == BH_FE_FLOW_RUNNING);

        Audio_Routine_059(BH_FE_SFX_CONFIRM);
        if ((result == BH_FE_FLOW_CONFIRM) && (Fe_Task_042() == BH_FE_FLOW_CONFIRM)) {
            gBhState_0127 = BH_FE_SAVE_CMD_COPY;
        }
        Render_Routine_058();

        if (result == BH_FE_FLOW_CONFIRM) {
            Fe_Task_034();
            Fe_Task_011();
        } else {
            Fe_Task_007(BH_FE_WIN_COPY_DST_PROMPT);
            Fe_Task_045();
        }
    }

    return result;
}

s32 Fe_Task_046(void) {
    BhFeFlowWindow *templates = Fe_GetWindowTemplates();
    void *levels_raw = &gFeData_0178;
    const u8 *slot_levels = levels_raw;
    void *scores_raw = &gFeData_0181;
    const s32 *slot_scores = scores_raw;
    s32 slot_win_idx = gBhState_0157 + BH_FE_SLOT_WIN_OFFSET;
    u32 ticks = 0U;
    s32 result = BH_FE_FLOW_RUNNING;

    Fe_Task_008((s16)slot_win_idx);
    if (gFeData_0177 != 0) {
        templates[BH_FE_WIN_SLOT_ACTION_BASE].start_y = templates[slot_win_idx].end_y;
        templates[BH_FE_WIN_SLOT_ACTION_BASE].label_id = templates[slot_win_idx].label_id;
    }

    gFeData_0191 = BH_FE_WIN_SLOT_ACTION_SUB_3;
    gFeData_0190 = gFeData_0191;
    Fe_LoadSaveSlotCache(gBhState_0157);

    do {
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            Fe_Task_016(BH_FE_WIN_SLOT_ACTION_BASE, BH_FE_WIN_SLOT_COPY, (s16)ticks);
        }

        if (ticks >= BH_FE_LONG_INPUT_DELAY) {
            Fe_Task_017();
            Fe_Task_019();

            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                void *win_raw = Fe_Task_003(BH_FE_WIN_SLOT_ACTION_BASE);
                BhFeFlowWindow *win = win_raw;

                result = (s32)gFeData_0190 - BH_FE_WIN_SLOT_ACTION_SUB_0;
                templates[BH_FE_WIN_SLOT_ACTION_BASE].start_y = BH_FE_SLOT_EXIT_Y;
                win->start_y = (s16)(templates[BH_FE_WIN_SLOT_ACTION_BASE].start_y * BH_FE_COORD_SCALE);
                gFeData_0193 = 0;
                Fe_Task_007(BH_FE_WIN_SLOT_ACTION_BASE);
                gFeData_0177 = 0;
                gBhState_0406 = slot_scores[gBhState_0157];
                gBhState_0004 = (s32)slot_levels[gBhState_0157];
            }

            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                void *win_raw = Fe_Task_003(BH_FE_WIN_SLOT_ACTION_BASE);
                BhFeFlowWindow *win = win_raw;

                result = BH_FE_FLOW_CANCEL;
                win->start_y = win->end_y;
                win->end_y = (s16)(templates[slot_win_idx].end_y * BH_FE_COORD_SCALE);
                win->state = BH_FE_WINDOW_INSTANT_CLOSE;
                win->focus_state = BH_FE_FOCUS_ACTIVE;
                win->highlight_timer = BH_FE_HIGHLIGHT_NONE;
                win->anim_progress = 0U;
                win->anim_speed = BH_FE_ANIM_CLOSE_SPEED;
                gFeData_0177 = 1;
                gFeData_0193 = (s16)(gBhState_0157 + BH_FE_SLOT_WIN_OFFSET);
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_FLOW_RUNNING);

    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    Render_Routine_058();
    Fe_Task_007(BH_FE_WIN_SLOT_ACTION_SUB_0);
    Fe_Task_007(BH_FE_WIN_SLOT_ACTION_SUB_1);
    Fe_Task_007(BH_FE_WIN_SLOT_ACTION_SUB_2);
    Fe_Task_007(BH_FE_WIN_SLOT_ACTION_SUB_3);
    Fe_Task_007(BH_FE_WIN_SLOT_ACTION_SUB_4);
    return result;
}

u32 Fe_Task_047(s16 resume_option) {
    u32 ticks = (resume_option != 0) ? BH_FE_SPLASH_INPUT_DELAY : 0U;
    u32 result = BH_FE_MAIN_RUNNING;

    gFeData_0191 = (resume_option != 0) ? (s16)(resume_option + BH_FE_WIN_MAIN_BASE) : BH_FE_WIN_MAIN_FIRST;
    gFeData_0190 = gFeData_0191;
    Fe_Task_019();

    do {
        if ((ticks < BH_FE_ANIM_TICK_CAP) && (resume_option == 0)) {
            Fe_Task_016(BH_FE_WIN_MAIN_BASE, BH_FE_WIN_MAIN_BASE, (s16)ticks);
        }

        if (ticks >= BH_FE_LONG_INPUT_DELAY) {
            Fe_Task_017();
            Fe_Task_019();
            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                result = (u32)(s32)(gFeData_0190 - (BH_FE_WIN_MAIN_FIRST - BH_FE_MAIN_OPTION_0));
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_MAIN_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();
        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_MAIN_RUNNING);

    Render_Routine_058();

    switch ((BhFeMainMenuAction)result) {
    case BH_FE_MAIN_OPTION_1:
        Audio_Routine_059(BH_FE_SFX_CONFIRM);
        Fe_Task_009();
        gBhState_0127 = BH_FE_SAVE_CMD_WRITE;
        break;

    case BH_FE_MAIN_CANCEL:
    case BH_FE_MAIN_OPTION_0:
        Audio_Routine_059(BH_FE_SFX_CONFIRM);
        Fe_Task_011();
        gBhState_0127 = BH_FE_SAVE_CMD_WRITE;
        break;

    case BH_FE_MAIN_OPTION_2:
    case BH_FE_MAIN_OPTION_3:
    case BH_FE_MAIN_OPTION_4:
    case BH_FE_MAIN_OPTION_5:
        Audio_Routine_059(BH_FE_SFX_SELECT_SUB);
        break;

    default:
        break;
    }

    return result;
}
