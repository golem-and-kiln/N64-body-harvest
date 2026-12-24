/* Frontend title menu state machine, stage select, name entry, high-score table, and title emblem sequence. */
#include "game_api.h"
#include "frontend/title_and_menus_core.h"

STATIC_ASSERT(sizeof(BhFeTitleWindow) == 0x2A, "BhFeTitleWindow must be 0x2A bytes");
STATIC_ASSERT(sizeof(BhFeHighScoreEntry) == 0x14, "BhFeHighScoreEntry must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhFeEraSummary) == 8, "BhFeEraSummary must be 8 bytes");
STATIC_ASSERT(sizeof(TitleAndMenusBhFeFrameBufferPair) == 8, "BhFeFrameBufferPair must be 8 bytes");

/* Converts a 32-bit guest address into a generic pointer without a pointer cast. */
static void *Fe_TitleAddrToPtr(u32 addr) {
    BhFeTitleValConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit guest address word without a pointer cast. */
static u32 Fe_TitlePtrToAddr(void *ptr) {
    BhFeTitleValConv conv = { 0 };

    conv.ptr = ptr;
    return conv.u32_val;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_TitleEmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_TitleAddrToPtr(gBhState_0023);
    BhFeTitleGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeTitleGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Copies the active framebuffer to the complementary buffer via BhMemory_CopyFramebufferWords. */
static void Fe_TitleCopyFramebuffer(void) {
    void *fb_raw = &gBhState_0269;
    const TitleAndMenusBhFeFrameBufferPair *fb_pair = fb_raw;
    BhFeTitleFnBridge bridge;

    bridge.void_fn = BhMemory_CopyFramebufferWords;
    bridge.copy_fb_fn(
        Fe_TitleAddrToPtr(fb_pair->buffers[gBhConst_0050]),
        Fe_TitleAddrToPtr(fb_pair->buffers[gBhConst_0050 ^ 1U])
    );
}

/* Clamps a sliding high-score row coordinate into [0, limit]. */
static s32 Fe_TitleClampSlide(s32 value, s32 limit) {
    if (value < 0) {
        return 0;
    }
    if (value > limit) {
        return limit;
    }
    return value;
}

s32 Fe_Task_050(void) {
    void *templates_raw = &gFeData_0001;
    BhFeTitleWindow *templates = templates_raw;
    u32 ticks = 0U;
    s32 result = BH_FE_RESULT_RUNNING;
    s32 era0_incomplete;

    if (((gBhState_0167 & BH_FE_ERAS_0_3_MASK) == BH_FE_ERAS_0_3_MASK) &&
        ((gBhState_0167 & BH_FE_ERA1_MASK) != BH_FE_ERA1_MASK) &&
        ((gBhState_0167 & BH_FE_ERA2_MASK) != BH_FE_ERA2_MASK)) {
        templates[BH_FE_WIN_STAGE_OPT0].nav_down = BH_FE_WIN_STAGE_OPT3;
        templates[BH_FE_WIN_STAGE_OPT3].nav_up = BH_FE_WIN_STAGE_OPT0;
    } else {
        templates[BH_FE_WIN_STAGE_OPT0].nav_down = BH_FE_WIN_STAGE_OPT2;
        templates[BH_FE_WIN_STAGE_OPT3].nav_up = BH_FE_WIN_STAGE_OPT1;
    }

    era0_incomplete = gBhState_0167 & BH_FE_ERA0_MASK;
    if (((gBhState_0167 & (BH_FE_ERA1_MASK | BH_FE_ERA2_MASK)) == (BH_FE_ERA1_MASK | BH_FE_ERA2_MASK)) &&
        (era0_incomplete != BH_FE_ERA0_MASK) &&
        (((gBhState_0167 & BH_FE_ERA3_MASK) != BH_FE_ERA3_MASK) || (gBhState_0161 < BH_FE_ERA_SELECT_MIN_STAGE))) {
        templates[BH_FE_WIN_STAGE_OPT1].nav_down = BH_FE_WIN_STAGE_OPT2;
        templates[BH_FE_WIN_STAGE_OPT2].nav_up = BH_FE_WIN_STAGE_OPT1;
    } else {
        templates[BH_FE_WIN_STAGE_OPT1].nav_down = BH_FE_WIN_STAGE_OPT3;
        templates[BH_FE_WIN_STAGE_OPT2].nav_up = BH_FE_WIN_STAGE_OPT0;
    }

    gFeData_0190 = BH_FE_WIN_STAGE_OPT0;
    if (era0_incomplete != BH_FE_ERA0_MASK) {
        gFeData_0190 += 1;
        if ((gBhState_0167 & BH_FE_ERA1_MASK) != BH_FE_ERA1_MASK) {
            gFeData_0190 += 1;
            if ((gBhState_0167 & BH_FE_ERA2_MASK) != BH_FE_ERA2_MASK) {
                gFeData_0190 += 1;
            }
        }
    }

    gFeData_0191 = gFeData_0190;
    templates[gFeData_0190].focus_state = BH_FE_FOCUS_ACTIVE;

    do {
        s16 unlocked_mask;

        if (ticks < BH_FE_ANIM_TICK_CAP) {
            Fe_Task_016(BH_FE_STAGE_SELECT_TITLE_WIN, BH_FE_STAGE_SELECT_TITLE_COUNT, (s16)ticks);
        }

        Fe_Task_015(BH_FE_WIN_STAGE_OPT0, BH_FE_WIN_STAGE_OPT4);
        Fe_Task_013((s16)(gBhState_0161 + BH_FE_WIN_STAGE_BASE), BH_FE_WIN_STAGE_OPT4);

        unlocked_mask = gBhState_0167;
        if ((unlocked_mask & BH_FE_ERA0_MASK) != BH_FE_ERA0_MASK) {
            Fe_Task_013(BH_FE_WIN_STAGE_OPT0, BH_FE_WIN_STAGE_OPT0);
        }
        if ((unlocked_mask & BH_FE_ERA1_MASK) != BH_FE_ERA1_MASK) {
            Fe_Task_013(BH_FE_WIN_STAGE_OPT1, BH_FE_WIN_STAGE_OPT1);
        }
        if ((unlocked_mask & BH_FE_ERA2_MASK) != BH_FE_ERA2_MASK) {
            Fe_Task_013(BH_FE_WIN_STAGE_OPT2, BH_FE_WIN_STAGE_OPT2);
        }
        if ((unlocked_mask & BH_FE_ERA3_MASK) != BH_FE_ERA3_MASK) {
            Fe_Task_013(BH_FE_WIN_STAGE_OPT3, BH_FE_WIN_STAGE_OPT3);
        }
        if ((unlocked_mask & BH_FE_ALL_ERAS_MASK) != BH_FE_ALL_ERAS_MASK) {
            Fe_Task_013(BH_FE_WIN_STAGE_OPT4, BH_FE_WIN_STAGE_OPT4);
        }

        if (ticks >= BH_FE_INPUT_READY_TICKS) {
            Fe_Task_017();
            Fe_Task_019();
            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                gBhState_0005 = 0U;
                result = BH_FE_RESULT_CONFIRM;
                gBhState_0004 = gFeData_0190 - BH_FE_STAGE_INDEX_OFFSET;
            }
            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                result = BH_FE_RESULT_CANCEL;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();

        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_RESULT_RUNNING);

    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    Render_Routine_058();
    Fe_Task_011();
    return result;
}

s32 Fe_Task_051(void) {
    void *templates_raw = &gFeData_0001;
    BhFeTitleWindow *templates = templates_raw;
    u8 *name_buf = &gBhState_0162;
    u32 ticks = 0U;
    s32 result = BH_FE_RESULT_RUNNING;
    s16 name_len = 0;
    s32 i;

    gFeData_0191 = BH_FE_WIN_NAME_CHAR_FIRST;
    gFeData_0190 = gFeData_0191;

    for (i = BH_FE_NAME_MAX_LEN - 1; i > 0; i--) {
        name_buf[i] = BH_FE_NAME_SPACE_CHAR;
    }

    Fe_Task_005(BH_FE_WIN_NAME_PANEL);

    templates[BH_FE_WIN_NAME_PREVIEW].end_x = 0x88;
    templates[BH_FE_WIN_NAME_PREVIEW].start_x = BH_FE_NAME_PREVIEW_CENTER_X;
    templates[BH_FE_WIN_NAME_PREVIEW].end_y = 0xC2;
    templates[BH_FE_WIN_NAME_PREVIEW].start_y = 0xD2;
    templates[BH_FE_WIN_NAME_PREVIEW].end_w = 0x30;
    templates[BH_FE_WIN_NAME_PREVIEW].start_w = 0;
    templates[BH_FE_WIN_NAME_PREVIEW].end_h = 0x23;
    templates[BH_FE_WIN_NAME_PREVIEW].start_h = 0;

    Fe_Task_005(BH_FE_WIN_NAME_PREVIEW);
    Fe_Task_015(BH_FE_WIN_NAME_CHAR_FIRST, BH_FE_WIN_NAME_CHAR_LAST);
    Fe_Task_013(BH_FE_NAME_KEY_BACKSPACE, BH_FE_NAME_KEY_CONFIRM);
    templates[BH_FE_WIN_NAME_CHAR_FIRST].focus_state = BH_FE_FOCUS_ACTIVE;

    do {
        s32 name_changed = 0;

        if ((ticks < 0x1CU) && ((ticks & 3U) == 0U)) {
            s16 step = (s16)(ticks >> 2);

            Fe_Task_005((s16)(step + 0x16));
            Fe_Task_005((s16)(0x23 - step));
            Fe_Task_005((s16)(step + 0x24));
            Fe_Task_005((s16)(0x31 - step));
        }

        if (name_len == 0) {
            Fe_Task_013(BH_FE_NAME_KEY_BACKSPACE, BH_FE_NAME_KEY_CONFIRM);
        }

        if (ticks >= BH_FE_INPUT_READY_TICKS) {
            Fe_Task_017();
            Fe_Task_019();

            if (Core_Routine_031(0, BH_FE_BTN_ACCEPT_MASK) != 0) {
                switch ((BhFeNameEntryKey)gFeData_0190) {
                case BH_FE_NAME_KEY_BACKSPACE: {
                    void *key_win_raw;
                    BhFeTitleWindow *key_win;

                    if (name_len > 0) {
                        name_len -= 1;
                        name_buf[name_len] = BH_FE_NAME_SPACE_CHAR;
                        name_changed = 1;
                    }
                    if (name_len == 0) {
                        Fe_Task_013(BH_FE_NAME_KEY_BACKSPACE, BH_FE_NAME_KEY_CONFIRM);
                        gFeData_0190 = BH_FE_WIN_NAME_CHAR_FIRST;
                    }
                    if (name_len == (BH_FE_NAME_MAX_LEN - 1)) {
                        Fe_Task_015(BH_FE_WIN_NAME_CHAR_FIRST, BH_FE_WIN_NAME_CHAR_LAST);
                    }
                    key_win_raw = Fe_Task_003(BH_FE_NAME_KEY_BACKSPACE);
                    key_win = key_win_raw;
                    key_win->anim_progress = 0x36B0U;
                    key_win->anim_speed = 0x100;
                    Audio_Routine_059(BH_FE_SFX_KEY_PRESS);
                    break;
                }

                case BH_FE_NAME_KEY_CONFIRM: {
                    if (name_len > 0) {
                        void *preview_raw = Fe_Task_003(BH_FE_WIN_NAME_PREVIEW);
                        BhFeTitleWindow *preview = preview_raw;

                        result = BH_FE_RESULT_CONFIRM;
                        preview->start_w = 0;
                        preview->start_h = 0;
                        preview->start_y = 0x308;
                        preview->start_x = 0x280;
                    }
                    break;
                }

                default: {
                    void *key_win_raw;
                    BhFeTitleWindow *key_win;

                    if (name_len < BH_FE_NAME_MAX_LEN) {
                        name_buf[name_len] = (u8)(gFeData_0190 + BH_FE_NAME_ASCII_OFFSET);
                        name_len += 1;
                        name_changed = 1;
                    }
                    if (name_len == 1) {
                        Fe_Task_015(BH_FE_NAME_KEY_BACKSPACE, BH_FE_NAME_KEY_CONFIRM);
                    }
                    if (name_len == BH_FE_NAME_MAX_LEN) {
                        gFeData_0190 = BH_FE_NAME_KEY_CONFIRM;
                        Fe_Task_013(BH_FE_WIN_NAME_CHAR_FIRST, BH_FE_WIN_NAME_CHAR_LAST);
                    }
                    key_win_raw = Fe_Task_003(gFeData_0190);
                    key_win = key_win_raw;
                    key_win->anim_progress = 0x36B0U;
                    key_win->anim_speed = 0x100;
                    Audio_Routine_059(BH_FE_SFX_KEY_PRESS);
                    break;
                }
                }
            }

            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                void *preview_raw = Fe_Task_003(BH_FE_WIN_NAME_PREVIEW);
                BhFeTitleWindow *preview = preview_raw;

                gBhState_0127 = 3;
                result = BH_FE_RESULT_CANCEL;
                preview->start_w = 0;
                preview->start_h = 0;
                preview->start_y = 0x308;
                preview->start_x = 0x280;
            }
        }

        if (name_changed != 0) {
            u8 display_name[BH_FE_NAME_MAX_LEN + 1];
            s32 copy_len = 0;
            s16 text_w;
            s16 prev_x;
            s16 prev_w;
            void *preview_raw;
            BhFeTitleWindow *preview;

            while ((copy_len < BH_FE_NAME_MAX_LEN) && (name_buf[copy_len] != BH_FE_NAME_SPACE_CHAR)) {
                display_name[copy_len] = name_buf[copy_len];
                copy_len += 1;
            }
            display_name[copy_len] = '\0';

            text_w = (s16)(Render_Routine_054(display_name, 0) + BH_FE_NAME_PREVIEW_WIDTH_PAD);
            prev_x = templates[BH_FE_WIN_NAME_PREVIEW].end_x;
            prev_w = templates[BH_FE_WIN_NAME_PREVIEW].end_w;
            templates[BH_FE_WIN_NAME_PREVIEW].end_x = (s16)(BH_FE_NAME_PREVIEW_CENTER_X - (text_w >> 1));
            templates[BH_FE_WIN_NAME_PREVIEW].end_w = text_w;
            templates[BH_FE_WIN_NAME_PREVIEW].start_x = prev_x;
            templates[BH_FE_WIN_NAME_PREVIEW].start_y = templates[BH_FE_WIN_NAME_PREVIEW].end_y;
            templates[BH_FE_WIN_NAME_PREVIEW].start_w = prev_w;
            templates[BH_FE_WIN_NAME_PREVIEW].start_h = templates[BH_FE_WIN_NAME_PREVIEW].end_h;

            preview_raw = Fe_Task_003(BH_FE_WIN_NAME_PREVIEW);
            preview = preview_raw;
            preview->state = BH_FE_WINDOW_FREE;
            Fe_Task_005(BH_FE_WIN_NAME_PREVIEW);
            preview_raw = Fe_Task_003(BH_FE_WIN_NAME_PREVIEW);
            preview = preview_raw;
            preview->highlight_timer = BH_FE_HIGHLIGHT_FRAMES;
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();

        if (ticks < BH_FE_ANIM_TICK_CAP) {
            ticks += 1U;
        }
    } while (result == BH_FE_RESULT_RUNNING);

    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    if (result != BH_FE_RESULT_CANCEL) {
        if (Fe_Task_043() == BH_FE_RESULT_CONFIRM) {
            gBhState_0127 = 1;
        } else {
            gBhState_0127 = 3;
            result = Fe_Task_051();
        }
    }

    Render_Routine_058();
    Fe_Task_011();
    Fe_Task_034();
    return result;
}

void Fe_Task_052(void) {
    gBhState_0004 = 1;
    Render_Routine_028();
    Fe_TitleCopyFramebuffer();
    BhDisplay_FinishFrameList();
    gBhState_0170 = 0;
    gBhConst_0027 = 1U;
    Render_Routine_049();
    gBhConst_0027 = 0U;
    Core_Routine_052();
}

void Fe_Task_053(void) {
    Render_Routine_028();
    Fe_TitleCopyFramebuffer();
    BhDisplay_FinishFrameList();
    gBhConst_0027 = 1U;
    Render_Routine_049();
    gBhConst_0027 = 0U;
    Core_Routine_052();
    Fe_Task_009();
}

void Fe_Task_054(void) {
    void *era_table_raw = &gBhConst_0195;
    const s16 *era_table = era_table_raw;
    s16 options_cursor = BH_FE_OPT_CURSOR_NONE;
    s16 attract_cycle = 0;

    gBhState_0039 = 3U;
    gBhState_0068 = 0xD;
    Core_Routine_040(gBhState_0308, gBhState_0309);
    Fe_Task_020();
    gFeData_0174 = 0x30;
    gFeData_0175 = (s8)(u8)0xB9U;
    gFeData_0176 = 0x20;
    Render_Routine_058();
    gFeData_0190 = BH_FE_HIGHLIGHT_NONE;
    gFeData_0191 = BH_FE_HIGHLIGHT_NONE;
    gBhState_0157 = 0;
    Core_Routine_052();
    Loader_LoadCommonModels();

    Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_4, 0x20U);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_6, 0x40U);
    Render_Routine_046();

    if ((u16)gFeData_0020 != BH_FE_STATE_TITLE_SPLASH) {
        if (gOsBootInfo_0001 == 0) {
            Fe_Task_067();
        }
        if (gBhState_0090 == 0) {
            Fe_Task_066();
        }
        Fe_Task_063();
        Fe_Task_064();
        Fe_Task_065();
        Fe_Task_068();
    }

    for (;;) {
        Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_6, 0xC0U);
        gBhState_0056 = 1;

        switch ((BhFeMenuState)(u16)gFeData_0020) {
        case BH_FE_STATE_CREDITS: {
            s32 status = Fe_Task_037();

            if (status == BH_FE_RESULT_RUNNING) {
                gFeData_0020 = BH_FE_STATE_CREDITS;
            } else if (status == BH_FE_RESULT_CONFIRM) {
                gFeData_0020 = BH_FE_STATE_TITLE_SPLASH;
            }
            break;
        }

        case BH_FE_STATE_TITLE_SPLASH: {
            s32 status = Fe_Task_041();

            switch ((BhFeMenuResult)status) {
            case BH_FE_RESULT_CONFIRM:
                gBhState_0004 = 1;
                gFeData_0020 = BH_FE_STATE_SAVE_SLOTS;
                gBhState_0167 = 0;
                gBhState_0168 = 0;
                break;

            case BH_FE_RESULT_CANCEL:
                gFeData_0020 = BH_FE_STATE_CREDITS;
                break;

            case BH_FE_RESULT_ALT_0:
                attract_cycle = (s16)((attract_cycle + 1) % 3);
                if (attract_cycle == 0) {
                    gFeData_0020 = BH_FE_STATE_CREDITS;
                }
                if (attract_cycle == 1) {
                    gFeData_0020 = BH_FE_STATE_NEW_GAME;
                }
                if (attract_cycle == 2) {
                    gFeData_0020 = BH_FE_STATE_HIGH_SCORES;
                }
                break;

            default:
                break;
            }
            break;
        }

        case BH_FE_STATE_SAVE_SLOTS: {
            s16 status = Fe_Task_038();

            switch ((BhFeMenuResult)status) {
            case BH_FE_RESULT_RUNNING:
                gFeData_0020 = BH_FE_STATE_NAME_ENTRY;
                break;

            case BH_FE_RESULT_CANCEL:
                gFeData_0020 = BH_FE_STATE_TITLE_SPLASH;
                break;

            case BH_FE_RESULT_CONFIRM:
            case BH_FE_RESULT_ALT_0:
            case BH_FE_RESULT_ALT_1:
                gFeData_0020 = BH_FE_STATE_SLOT_ACTIONS;
                break;

            case BH_FE_RESULT_ALT_2:
                gFeData_0020 = BH_FE_STATE_COPY_SLOT;
                break;

            case BH_FE_RESULT_ALT_3:
                gFeData_0020 = BH_FE_STATE_ERASE_SLOT;
                break;

            default:
                break;
            }
            break;
        }

        case BH_FE_STATE_NAME_ENTRY: {
            s32 status = Fe_Task_051();

            if (status == BH_FE_RESULT_CANCEL) {
                gFeData_0020 = BH_FE_STATE_SAVE_SLOTS;
            } else if (status == BH_FE_RESULT_CONFIRM) {
                gFeData_0020 = BH_FE_STATE_SLOT_ACTIONS;
            }
            break;
        }

        case BH_FE_STATE_SLOT_ACTIONS: {
            s32 status;

            options_cursor = BH_FE_OPT_CURSOR_NONE;
            status = Fe_Task_046();
            switch ((BhFeMenuResult)status) {
            case BH_FE_RESULT_CONFIRM:
                gFeData_0020 = BH_FE_STATE_OPTIONS_MENU;
                break;

            case BH_FE_RESULT_ALT_0:
                gFeData_0020 = BH_FE_STATE_LOAD_GAME;
                break;

            case BH_FE_RESULT_ALT_1:
                gFeData_0020 = BH_FE_STATE_NEW_GAME;
                break;

            case BH_FE_RESULT_CANCEL:
                gFeData_0020 = BH_FE_STATE_SAVE_SLOTS;
                break;

            default:
                break;
            }
            break;
        }

        case BH_FE_STATE_LOAD_GAME:
            gBhState_0170 = 0;
            Fe_Task_053();
            gFeData_0020 = BH_FE_STATE_TITLE_SPLASH;
            break;

        case BH_FE_STATE_OPTIONS_MENU: {
            u32 status = Fe_Task_047(options_cursor);

            switch ((BhFeMenuResult)status) {
            case BH_FE_RESULT_CONFIRM:
                gFeData_0020 = BH_FE_STATE_MAIN_SUBMENU;
                break;

            case BH_FE_RESULT_ALT_0:
                gFeData_0020 = BH_FE_STATE_HIGH_SCORES;
                break;

            case BH_FE_RESULT_ALT_1:
                gFeData_0020 = BH_FE_STATE_CYCLE_AUDIO;
                break;

            case BH_FE_RESULT_ALT_2:
                gFeData_0020 = BH_FE_STATE_CYCLE_CONTROL;
                break;

            case BH_FE_RESULT_ALT_3:
                gFeData_0020 = BH_FE_STATE_TOGGLE_RUMBLE;
                break;

            case BH_FE_RESULT_ALT_4:
                gFeData_0020 = BH_FE_STATE_CYCLE_LANGUAGE;
                break;

            case BH_FE_RESULT_CANCEL:
                gFeData_0020 = BH_FE_STATE_SLOT_ACTIONS;
                break;

            default:
                break;
            }
            break;
        }

        case BH_FE_STATE_NEW_GAME:
            gBhState_0170 = 1;
            gBhState_0004 = 1;
            World_Routine_005();
            gBhState_0051 = 0;
            gBhState_0172 = 2U;
            gBhState_0027 = 0;
            gBhState_0193 = 0;
            gBhState_0194 = 0;
            gBhState_0400 = 0;
            gBhState_0399 = 0;
            gBhState_0210 = 0U;
            gBhState_0182 = 0U;
            gBhState_0181 = 0;
            gBhState_0183 = 0U;
            Core_Routine_036(BH_FE_NEW_GAME_SEED);
            Fe_Task_053();
            gFeData_0020 = BH_FE_STATE_TITLE_SPLASH;
            break;

        case BH_FE_STATE_PAUSE_A:
        case BH_FE_STATE_PAUSE_B:
        case BH_FE_STATE_PAUSE_C:
            Fe_Task_052();
            break;

        case BH_FE_STATE_MAIN_SUBMENU: {
            s32 status;

            options_cursor = BH_FE_OPT_CURSOR_NONE;
            status = Fe_Task_049();
            switch ((BhFeMenuResult)status) {
            case BH_FE_RESULT_CONFIRM:
                World_Routine_005();
                gFeData_0020 = BH_FE_STATE_LOAD_GAME;
                break;

            case BH_FE_RESULT_ALT_0:
                gFeData_0020 = BH_FE_STATE_STAGE_SELECT;
                break;

            case BH_FE_RESULT_CANCEL:
                gFeData_0020 = BH_FE_STATE_OPTIONS_MENU;
                break;

            default:
                break;
            }
            break;
        }

        case BH_FE_STATE_STAGE_SELECT: {
            s32 status;

            options_cursor = BH_FE_OPT_CURSOR_NONE;
            status = Fe_Task_050();
            if (status == BH_FE_RESULT_CANCEL) {
                gFeData_0020 = BH_FE_STATE_MAIN_SUBMENU;
            } else if (status == BH_FE_RESULT_CONFIRM) {
                s16 stage_seed;

                World_Routine_005();
                stage_seed = era_table[gBhState_0004];
                gBhState_0027 = 5;
                gBhState_0026 = (s32)stage_seed;
                gBhState_0051 = (s32)stage_seed;
                if (gBhState_0004 == BH_FE_DEBUG_STAGE_INDEX) {
                    BhFeTitleFnBridge bitmask_bridge;

                    bitmask_bridge.raw_bitmask_fn = BhWorld_TestBitmaskPair;
                    bitmask_bridge.clear_bitmask_fn(0, 0x1F);
                }
                gFeData_0020 = BH_FE_STATE_LOAD_GAME;
                gBhState_0210 |= 0x11U;
            }
            break;
        }

        case BH_FE_STATE_TOGGLE_RUMBLE:
            options_cursor = BH_FE_OPT_CURSOR_RUMBLE;
            if ((gBhConst_0001 & BH_FE_OPT_RUMBLE_BIT) != 0) {
                gBhConst_0001 &= ~BH_FE_OPT_RUMBLE_BIT;
            } else {
                gBhConst_0001 |= BH_FE_OPT_RUMBLE_BIT;
            }
            gFeData_0020 = BH_FE_STATE_OPTIONS_MENU;
            break;

        case BH_FE_STATE_CYCLE_AUDIO: {
            s16 audio_mode = (s16)(((u32)(gBhConst_0001 & BH_FE_OPT_AUDIO_MASK) >> BH_FE_OPT_AUDIO_SHIFT) - 1U);

            options_cursor = BH_FE_OPT_CURSOR_AUDIO;
            if (audio_mode < 0) {
                audio_mode = BH_FE_OPT_MAX_VAL;
            }
            gBhConst_0001 = (gBhConst_0001 & ~BH_FE_OPT_AUDIO_MASK) | ((s32)audio_mode << BH_FE_OPT_AUDIO_SHIFT);
            Audio_Routine_083(audio_mode);
            gFeData_0020 = BH_FE_STATE_OPTIONS_MENU;
            break;
        }

        case BH_FE_STATE_CYCLE_CONTROL: {
            s16 ctrl_mode = (s16)(((u32)(gBhConst_0001 & BH_FE_OPT_COMMS_MASK) >> BH_FE_OPT_COMMS_SHIFT) - 1U);

            options_cursor = BH_FE_OPT_CURSOR_COMMS;
            if (ctrl_mode < 0) {
                ctrl_mode = BH_FE_OPT_MAX_VAL;
            }
            gBhConst_0001 = (gBhConst_0001 & ~BH_FE_OPT_COMMS_MASK) | ((s32)ctrl_mode << BH_FE_OPT_COMMS_SHIFT);
            Comms_Routine_010(ctrl_mode);
            gFeData_0020 = BH_FE_STATE_OPTIONS_MENU;
            break;
        }

        case BH_FE_STATE_HIGH_SCORES:
            options_cursor = BH_FE_OPT_CURSOR_NONE;
            Fe_Task_058(0);
            gFeData_0020 = BH_FE_STATE_TITLE_SPLASH;
            break;

        case BH_FE_STATE_CYCLE_LANGUAGE: {
            s32 lang_bits = (gBhConst_0001 & BH_FE_OPT_CTRL_MASK) - 1;

            options_cursor = BH_FE_OPT_CURSOR_LANG;
            if (lang_bits < 0) {
                lang_bits = BH_FE_OPT_MAX_VAL;
                if (gBhConst_0029 == BH_FE_LANG_GERMAN) {
                    lang_bits = 1;
                }
            }
            if (lang_bits == 2) {
                lang_bits = 1;
            }
            gBhConst_0001 = (gBhConst_0001 & ~BH_FE_OPT_CTRL_MASK) | lang_bits;
            gFeData_0020 = BH_FE_STATE_OPTIONS_MENU;
            break;
        }

        case BH_FE_STATE_COPY_SLOT:
            Fe_Task_044();
            gFeData_0020 = BH_FE_STATE_SAVE_SLOTS;
            break;

        case BH_FE_STATE_ERASE_SLOT:
            Fe_Task_045();
            gFeData_0020 = BH_FE_STATE_SAVE_SLOTS;
            break;

        case BH_FE_STATE_LANGUAGE_BOOT: {
            s32 status;

            options_cursor = BH_FE_OPT_CURSOR_NONE;
            status = Fe_Task_039();
            switch ((BhFeMenuResult)status) {
            case BH_FE_RESULT_CONFIRM:
                gBhConst_0029 = BH_FE_LANG_GERMAN;
                gFeData_0020 = BH_FE_STATE_CREDITS;
                break;

            case BH_FE_RESULT_CANCEL:
            case BH_FE_RESULT_ALT_0:
                gBhConst_0029 = BH_FE_LANG_ENGLISH;
                gFeData_0020 = BH_FE_STATE_CREDITS;
                break;

            case BH_FE_RESULT_ALT_1:
                gBhConst_0029 = BH_FE_LANG_FRENCH;
                gFeData_0020 = BH_FE_STATE_CREDITS;
                break;

            default:
                break;
            }
            gBhState_0127 = 6;
            break;
        }

        default:
            break;
        }
    }
}

void Fe_Task_055(s32 bg_mode) {
    void *fb_raw = &gBhState_0269;
    const TitleAndMenusBhFeFrameBufferPair *fb_pair = fb_raw;
    void *dl_start_raw = &gBhConst_0180;
    void *dl_end_raw = &gBhConst_0181;

    osRecvMesg(&gBhState_0319, &gBhState_0302, BH_FE_MESG_BLOCK);
    Core_Routine_054(0U);
    Render_Routine_024();
    Render_Routine_025();

    Fe_TitleEmitGfxCmd(BH_FE_GFX_DL, Fe_TitlePtrToAddr(dl_start_raw) & BH_FE_PHYS_ADDR_MASK);
    Render_Routine_027();
    Fe_TitleEmitGfxCmd(BH_FE_GFX_SETTIMG_FRAMEBUF, fb_pair->buffers[gBhConst_0050] & BH_FE_PHYS_ADDR_MASK);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);

    if ((BhFeBgMode)bg_mode == BH_FE_BG_EMBLEM_3D) {
        Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_E, 0U);
        Fe_Task_030();
    } else if (((BhFeBgMode)bg_mode == BH_FE_BG_STANDARD) || ((BhFeBgMode)bg_mode == BH_FE_BG_TITLE_ART)) {
        Render_Routine_038(gRspSegment_0047, 2, 1, 8, 0, 0, BH_FE_SCREEN_W, BH_FE_SCREEN_H, 1.0f, 1.0f, gRspSegment_0048);
        if ((BhFeBgMode)bg_mode == BH_FE_BG_TITLE_ART) {
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, 0x0C087008U);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_PIPE, 1U);
            Render_Routine_038(gRspSegment_0045, 2, 1, 8, 0, 0xB0, BH_FE_SCREEN_W, 0x40, 1.0f, 1.0f, gRspSegment_0046);
            Render_Routine_038(gRspSegment_0051, 2, 1, 8, 0x18, 0xC, 0x60, 0x40, 1.0f, 1.0f, gRspSegment_0052);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_PIPE, 0U);
        }
    } else {
        Render_Routine_026(0U, 0U, 0U, 0, 0xEF);
    }

    Fe_TitleEmitGfxCmd(BH_FE_GFX_DL, Fe_TitlePtrToAddr(dl_end_raw) & BH_FE_PHYS_ADDR_MASK);
}

s32 Fe_Task_056(u8 *str) {
    s32 len = 0;
    u8 *cursor = str;

    while (*cursor != '\0') {
        len += 1;
        cursor += 1;
    }

    return len;
}

void Fe_Task_057(s32 new_score, s32 unused_param) {
    void *scores_raw = &gBhState_0164;
    BhFeHighScoreEntry *scores = scores_raw;
    void *eras_raw = &gBhState_0207;
    const BhFeEraSummary *eras = eras_raw;
    u8 *name_buf = &gBhState_0162;
    s32 rank;

    (void)unused_param;

    for (rank = 0; rank < BH_FE_HIGH_SCORE_COUNT; rank++) {
        if (scores[rank].score < new_score) {
            s32 shift_idx;
            s32 char_idx;
            s32 total_saved = 0;
            u32 total_time = 0U;
            s32 era_idx;

            for (shift_idx = BH_FE_HIGH_SCORE_COUNT - 1; shift_idx > rank; shift_idx--) {
                for (char_idx = 0; char_idx < BH_FE_NAME_MAX_LEN; char_idx++) {
                    scores[shift_idx].name[char_idx] = scores[shift_idx - 1].name[char_idx];
                }
                scores[shift_idx].score = scores[shift_idx - 1].score;
                scores[shift_idx].people_saved = scores[shift_idx - 1].people_saved;
                scores[shift_idx].total_time = scores[shift_idx - 1].total_time;
            }

            for (char_idx = 0; char_idx < BH_FE_NAME_MAX_LEN; char_idx++) {
                scores[rank].name[char_idx] = name_buf[char_idx];
            }

            for (era_idx = 0; era_idx < BH_FE_ERA_COUNT; era_idx++) {
                total_saved += (s32)eras[era_idx].people_saved;
                total_time += (u32)eras[era_idx].time;
            }

            scores[rank].score = new_score;
            scores[rank].people_saved = (s16)total_saved;
            scores[rank].total_time = total_time;
            break;
        }
    }
}

void Fe_Task_058(s32 score) {
    void *scores_raw = &gBhState_0164;
    BhFeHighScoreEntry *scores = scores_raw;
    void *rank_labels_raw = &gBhConst_0194;
    const u32 *rank_labels = rank_labels_raw;
    void *str_fr_humans_raw = &gFeData_0159;
    void *str_fr_time_raw = &gFeData_0160;
    BhFeTitleFnBridge text_fn;
    s16 exit_requested = 0;
    s16 frame_tick = 0;

    text_fn.raw_render_fn = Render_Routine_057;
    Fe_Task_057(score & 0xFFFF, 0);
    Audio_Routine_029();

    do {
        s16 rank_idx;

        if (frame_tick < BH_FE_HIGH_SCORE_FADE_CAP) {
            frame_tick += 1;
        }

        Fe_Task_055(BH_FE_BG_STANDARD);
        Render_Routine_058();
        text_fn.fmt_text_fn("%C", 0xFFU, 0, NULL);
        text_fn.fmt_text_fn("%a", 0xFFU);

        switch ((BhFeLanguage)gBhConst_0029) {
        case BH_FE_LANG_GERMAN:
            text_fn.fmt_text_fn("%@HIGH SCORES", 0x80U, 0);
            break;

        case BH_FE_LANG_ENGLISH:
        case BH_FE_LANG_FRENCH:
        default:
            text_fn.fmt_text_fn("%@TOP SCORES", 0x80U, 0);
            break;
        }

        text_fn.fmt_text_fn("%W", 0x14U, 0x32, 0x12C, 0xFA);

        for (rank_idx = 0; rank_idx < BH_FE_HIGH_SCORE_COUNT; rank_idx++) {
            s32 row_start = (s32)rank_idx * BH_FE_HIGH_SCORE_ROW_SPAN;

            if ((frame_tick >= (row_start + BH_FE_HIGH_SCORE_ROW_DELAY)) &&
                ((rank_idx == (BH_FE_HIGH_SCORE_COUNT - 1)) ||
                 (frame_tick < (row_start + BH_FE_HIGH_SCORE_ROW_VISIBLE)))) {
                s32 local_tick = ((s32)frame_tick - row_start) - BH_FE_HIGH_SCORE_ROW_DELAY;

                if (local_tick >= 0x1F) {
                    s32 anim_tick = local_tick - 0x32;
                    BhFeHighScoreEntry *entry = &scores[(BH_FE_HIGH_SCORE_COUNT - 1) - rank_idx];
                    s32 scroll_base = anim_tick * 0x10;
                    s32 slide_score;
                    s32 slide_saved;
                    s32 slide_time;
                    u32 total_sec;
                    u32 total_min;
                    u32 hours;
                    u32 mins;
                    u32 secs;

                    if (rank_idx != (BH_FE_HIGH_SCORE_COUNT - 1)) {
                        s32 y_slide = Fe_TitleClampSlide((anim_tick * 6) - 0x384, BH_FE_HIGH_SCORE_SLIDE_LIMIT);

                        text_fn.fmt_text_fn("%Y", (u8)y_slide);
                        text_fn.fmt_text_fn("%a", (u8)(s32)(255.0f - (((f32)y_slide / 300.0f) * 255.0f)));
                    }

                    text_fn.fmt_text_fn("%@%s", 0x80U, 2, rank_labels[-rank_idx]);

                    if (anim_tick >= 0x10) {
                        if (rank_idx == (BH_FE_HIGH_SCORE_COUNT - 1)) {
                            Render_Routine_033();
                        } else {
                            text_fn.fmt_text_fn("%C", 0U, 0xFF, NULL);
                        }
                        text_fn.fmt_text_fn("%H", 0x800U);
                        text_fn.fmt_text_fn(
                            "%@%s",
                            ((6 - Fe_Task_056(entry->name)) / 2) + 4,
                            3,
                            entry->name
                        );
                        text_fn.fmt_text_fn("%H", 0x400U);
                    }

                    slide_score = Fe_TitleClampSlide(scroll_base - 0x1E0, BH_FE_HIGH_SCORE_SCROLL_LIMIT);
                    text_fn.fmt_text_fn("%X", (u8)slide_score);
                    switch ((BhFeLanguage)gBhConst_0029) {
                    case BH_FE_LANG_GERMAN:
                        text_fn.fmt_text_fn("%@Punkte:", -0x10, 4);
                        break;

                    case BH_FE_LANG_ENGLISH:
                    case BH_FE_LANG_FRENCH:
                    default:
                        text_fn.fmt_text_fn("%@Score:", -0x10, 4);
                        break;
                    }
                    text_fn.fmt_text_fn("%X", (u8)(-slide_score));
                    text_fn.fmt_text_fn("%@%d", 0x30U, 4, entry->score);

                    slide_saved = Fe_TitleClampSlide(scroll_base - 0x2D0, BH_FE_HIGH_SCORE_SCROLL_LIMIT);
                    text_fn.fmt_text_fn("%X", (u8)slide_saved);
                    switch ((BhFeLanguage)gBhConst_0029) {
                    case BH_FE_LANG_GERMAN:
                        text_fn.fmt_text_fn("%@Opfer:", -0x10, 5);
                        break;

                    case BH_FE_LANG_FRENCH:
                        text_fn.fmt_text_fn(str_fr_humans_raw, -0x10, 5);
                        break;

                    case BH_FE_LANG_ENGLISH:
                    default:
                        text_fn.fmt_text_fn("%@Humans killed:", -0x10, 5);
                        break;
                    }
                    text_fn.fmt_text_fn("%X", (u8)(-slide_saved));
                    text_fn.fmt_text_fn("%@%d", 0x30U, 5, (s32)entry->people_saved);

                    slide_time = Fe_TitleClampSlide(scroll_base - 0x3C0, BH_FE_HIGH_SCORE_SCROLL_LIMIT);
                    total_sec = entry->total_time;
                    total_min = total_sec / 60U;
                    hours = total_min / 60U;
                    mins = total_min % 60U;
                    secs = total_sec % 60U;
                    if (hours >= 100U) {
                        hours = 99U;
                        mins = 59U;
                        secs = 59U;
                    }

                    text_fn.fmt_text_fn("%X", (u8)slide_time);
                    switch ((BhFeLanguage)gBhConst_0029) {
                    case BH_FE_LANG_GERMAN:
                        text_fn.fmt_text_fn("%@Zeit:", -0x10, 6);
                        break;

                    case BH_FE_LANG_FRENCH:
                        text_fn.fmt_text_fn(str_fr_time_raw, -0x10, 6);
                        break;

                    case BH_FE_LANG_ENGLISH:
                    default:
                        text_fn.fmt_text_fn("%@Time:", -0x10, 6);
                        break;
                    }
                    text_fn.fmt_text_fn("%X", (u8)(-slide_time));

                    if ((hours < 10U) && (mins < 10U) && (secs < 10U)) {
                        text_fn.fmt_text_fn("%@0%d:0%d:0%d", 0x30U, 6, hours, mins, secs);
                    } else if ((hours < 10U) && (mins < 10U)) {
                        text_fn.fmt_text_fn("%@0%d:0%d:%d", 0x30U, 6, hours, mins, secs);
                    } else if ((hours < 10U) && (secs < 10U)) {
                        text_fn.fmt_text_fn("%@0%d:%d:0%d", 0x30U, 6, hours, mins, secs);
                    } else if ((mins < 10U) && (secs < 10U)) {
                        text_fn.fmt_text_fn("%@%d:0%d:0%d", 0x30U, 6, hours, mins, secs);
                    } else if (hours < 10U) {
                        text_fn.fmt_text_fn("%@0%d:%d:%d", 0x30U, 6, hours, mins, secs);
                    } else if (mins < 10U) {
                        text_fn.fmt_text_fn("%@%d:0%d:%d", 0x30U, 6, hours, mins, secs);
                    } else if (secs < 10U) {
                        text_fn.fmt_text_fn("%@%d:%d:0%d", 0x30U, 6, hours, mins, secs);
                    } else {
                        text_fn.fmt_text_fn("%@%d:%d:%d", 0x30U, 6, hours, mins, secs);
                    }
                }
            }
        }

        if ((Core_Routine_031(0, BH_FE_BTN_SKIP_MASK) != 0) || (frame_tick == BH_FE_HIGH_SCORE_AUTO_EXIT_TICK)) {
            exit_requested = 1;
        }

        Render_Routine_059();
        Fe_TitleEmitGfxCmd(BH_FE_GFX_RDPFULLSYNC, 0U);
        Fe_TitleEmitGfxCmd(BH_FE_GFX_ENDDL, 0U);
        osSendMesg(&gBhState_0317, &gBhConst_0035, BH_FE_MESG_BLOCK);
    } while (exit_requested == 0);

    Audio_Routine_059(BH_FE_SFX_CONFIRM);
    text_fn.fmt_text_fn("%C", 0xFFU, 0xFF, 0xFE);
}

void Fe_Task_059(s32 alpha) {
    Fe_TitleEmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, 0x10001U);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_6, 0U);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, 0x00504240U);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_FADE_LO);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_SETPRIMCOLOR, 0xFFFFFF00U | ((u32)alpha & 0xFFU));
    Fe_TitleEmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_TitleEmitGfxCmd(BH_FE_GFX_FILLRECT_FULLSCREEN, 0U);
}

void Fe_Task_060(void) {
    void *dl_table_raw = &gFeData_0046;
    const u32 *dl_table = dl_table_raw;
    u32 icon_dls[BH_FE_TITLE_ICON_COUNT];
    s32 i;

    for (i = 0; i < BH_FE_TITLE_ICON_COUNT; i++) {
        icon_dls[i] = dl_table[i];
    }

    if (gBhState_0170 == 0) {
        void *fb_raw = &gBhState_0269;
        const TitleAndMenusBhFeFrameBufferPair *fb_pair = fb_raw;
        void *src_tile_raw = &gArenaWork_0115;
        s16 *src_tile = src_tile_raw;
        void *dst_tile_raw = &gArenaWork_0117;
        u8 *dst_tile = dst_tile_raw;
        void *ident_mtx_raw = &gBhConst_0017;
        u32 ident_mtx_phys = Fe_TitlePtrToAddr(ident_mtx_raw) & BH_FE_PHYS_ADDR_MASK;
        BhFeLookAtPair lookat;
        u32 lookat_y_addr = Fe_TitlePtrToAddr(&lookat.words[0]);
        u32 lookat_x_addr = Fe_TitlePtrToAddr(&lookat.words[4]);
        BhFeTitleFnBridge sdk_bridge;
        s32 anim_step = 0;
        s32 frame_idx;

        Render_Routine_028();
        Fe_TitleCopyFramebuffer();
        Core_Routine_040(BH_FE_SCREEN_W, BH_FE_SCREEN_H);
        Render_Routine_079(src_tile, dst_tile);
        BhDisplay_FinishFrameList();
        Audio_Routine_039();

        gBhState_0209 = 1U;

        for (frame_idx = 0; frame_idx < BH_FE_TITLE_EMBLEM_TIMEOUT; frame_idx++) {
            s32 icon_idx;
            s32 icon_anim;

            anim_step += 2;
            osRecvMesg(&gBhState_0319, &gBhState_0302, BH_FE_MESG_BLOCK);
            Core_Routine_054(0U);
            Render_Routine_024();
            Render_Routine_025();
            Render_Routine_027();
            Render_Routine_026(0U, 0U, 0U, 0, 0xEF);

            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETTIMG_FRAMEBUF, fb_pair->buffers[gBhConst_0050] & BH_FE_PHYS_ADDR_MASK);
            Render_Routine_038(dst_tile, 0, 2, 0x10, 0, 0, BH_FE_SCREEN_W, 0xE0, 1.0f, 1.0f, NULL);

            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETTIMG_FRAMEBUF, fb_pair->buffers[gBhConst_0050] & BH_FE_PHYS_ADDR_MASK);
            if (anim_step < BH_FE_TITLE_EMBLEM_FADE_LIMIT) {
                Render_Routine_034(0U, 0U, 0U, (u8)((u32)(anim_step * 2) & 0xFFU));
            } else {
                Render_Routine_034(0U, 0U, 0U, 0xFFU);
            }

            Fe_TitleEmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, 0x00552078U);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_LIT_LO);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_13, 0x00080000U);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SET_GEOM, 0x00022000U);

            /* bh_sdk.h swaps guLookAt/guRotateRPY relative to binary guOrtho/guLookAtReflect. */
            sdk_bridge.sdk_lookat_fn = guLookAt;
            sdk_bridge.ortho_fn(
                Fe_TitleAddrToPtr((u32)gBhState_0024),
                -320.0f, 320.0f, -240.0f, 240.0f, -1.0f, 1000.0f, 1.0f
            );
            Fe_TitleEmitGfxCmd(BH_FE_GFX_MTX_LOOKAT_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
            gBhState_0024 += BH_FE_MTX_SIZE_BYTES;
            Fe_TitleEmitGfxCmd(BH_FE_GFX_SP_PERSPNORM, 0xFFFFU);

            sdk_bridge.sdk_rotate_rpy_fn = guRotateRPY;
            sdk_bridge.lookat_reflect_fn(
                Fe_TitleAddrToPtr((u32)gBhState_0024),
                &lookat,
                0.0f, 0.0f, 100.0f,
                0.0f, 0.0f, 0.0f,
                0.0f, 1.0f, 0.0f
            );
            Fe_TitleEmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATY, lookat_y_addr);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATX, lookat_x_addr);
            Fe_TitleEmitGfxCmd(BH_FE_GFX_MTX_MV_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
            gBhState_0024 += BH_FE_MTX_SIZE_BYTES;
            Fe_TitleEmitGfxCmd(BH_FE_GFX_MTX_PROJ_LOAD, ident_mtx_phys);

            icon_anim = anim_step;
            for (icon_idx = 0; icon_idx < BH_FE_TITLE_ICON_COUNT; icon_idx++) {
                s32 local_step = (icon_idx >= 4) ? (icon_anim - 0x20) : icon_anim;
                s16 scale_val = (s16)(local_step * 2);
                Vec3s scale_vec;
                Vec3s pos_vec;
                Vec3s rot_vec;
                s16 rot_x;

                if (scale_val < 0) {
                    scale_val = 0;
                }
                if (scale_val > 0x100) {
                    scale_val = 0x100;
                }

                scale_vec.x = scale_val;
                scale_vec.y = scale_val;
                scale_vec.z = scale_val;
                Render_Routine_003(NULL, NULL, &scale_vec.x, Fe_TitleAddrToPtr((u32)gBhState_0024));
                Fe_TitleEmitGfxCmd(BH_FE_GFX_MTX_MODEL_PUSH, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
                gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

                pos_vec.x = (s16)(((icon_idx & 3) * 0x6C) - 0xA2);
                pos_vec.y = (s16)(0x36 - ((icon_idx >> 2) * 0x6C));
                pos_vec.z = 0x32;
                Render_Routine_003(&pos_vec.x, NULL, NULL, Fe_TitleAddrToPtr((u32)gBhState_0024));
                Fe_TitleEmitGfxCmd(BH_FE_GFX_MTX_MODEL_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
                gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

                rot_x = (s16)(((u32)local_step << 10) & 0xFFFFU);
                if (scale_val == 0x100) {
                    rot_x = 0;
                }
                rot_vec.x = rot_x;
                rot_vec.y = 0;
                rot_vec.z = 0;
                Render_Routine_003(NULL, &rot_vec, NULL, Fe_TitleAddrToPtr((u32)gBhState_0024));
                Fe_TitleEmitGfxCmd(BH_FE_GFX_MTX_MODEL_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
                gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

                Fe_TitleEmitGfxCmd(BH_FE_GFX_DL, icon_dls[icon_idx]);
                Fe_TitleEmitGfxCmd(BH_FE_GFX_POPMTX, 0U);
                icon_anim -= 0x10;
            }

            BhDisplay_FinishFrameList();
            if (Core_Routine_031(0, BH_FE_BTN_SKIP_MASK) != 0) {
                break;
            }
        }

        gBhState_0209 = 0U;
        BhDisplay_ClearDefaultTask();
        BhDisplay_ClearDefaultTask();
    }
}

void Fe_Task_061(void) {
    Fe_Task_072();
}
