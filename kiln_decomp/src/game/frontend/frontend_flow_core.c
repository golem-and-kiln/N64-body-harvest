/* Frontend overlay entrypoint dispatch, era score/time aggregation, and UI window pool management. */
#include "game_api.h"
#include "frontend/frontend_flow_core.h"

STATIC_ASSERT(sizeof(BhFeEraProgress) == 8, "BhFeEraProgress must be 8 bytes");
STATIC_ASSERT(offsetof(BhFePlayerRunStats, score) == 0x30, "BhFePlayerRunStats.score must be at 0x30");
STATIC_ASSERT(sizeof(BhFeWindow) == 0x2A, "BhFeWindow must be 0x2A bytes");

static void *Fe_AddrToPtr(u32 addr) {
    BhFeAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static void Fe_ClearWindowSlot(BhFeWindow *win) {
    win->anim_progress = 0;
    win->anim_speed = 0;
    win->state = BH_FE_WINDOW_FREE;
}

static void Fe_BeginWindowClose(BhFeWindow *win) {
    if (win->anim_progress > BH_FE_ANIM_CLOSE_CAP) {
        win->anim_progress = BH_FE_ANIM_CLOSE_CAP;
    }
    win->anim_speed = BH_FE_ANIM_CLOSE_SPEED;
}

static BhFeWindow *Fe_AllocAndInitWindow(s16 window_id, s32 open_immediately) {
    void *windows_raw = &gFeData_0187;
    BhFeWindow *windows = windows_raw;
    void *templates_raw = &gFeData_0001;
    BhFeWindow *templates = templates_raw;
    BhFeWindow *src;
    BhFeWindow *dst;
    s32 slot_idx;

    for (slot_idx = BH_FE_WINDOW_COUNT - 1; slot_idx >= 0; slot_idx--) {
        if (windows[slot_idx].state == BH_FE_WINDOW_FREE) {
            break;
        }
    }
    if (slot_idx < 0) {
        osSyncPrintf("ERROR: No free windows\n");
        return NULL;
    }

    dst = &windows[slot_idx];
    src = &templates[window_id];
    dst->start_x = (s16)(src->start_x * BH_FE_COORD_SCALE);
    dst->end_x = (s16)(src->end_x * BH_FE_COORD_SCALE);
    dst->start_y = (s16)(src->start_y * BH_FE_COORD_SCALE);
    dst->end_y = (s16)(src->end_y * BH_FE_COORD_SCALE);
    dst->label_id = src->label_id;
    dst->start_w = (s16)(src->start_w * BH_FE_COORD_SCALE);
    dst->end_w = (s16)(src->end_w * BH_FE_COORD_SCALE);
    dst->start_h = (s16)(src->start_h * BH_FE_COORD_SCALE);
    dst->end_h = (s16)(src->end_h * BH_FE_COORD_SCALE);

    if (open_immediately != 0) {
        dst->anim_progress = BH_FE_ANIM_PROGRESS_FULL;
        dst->anim_speed = 0;
        dst->highlight_timer = src->highlight_timer;
    } else {
        dst->anim_progress = src->anim_progress;
        dst->anim_speed = src->anim_speed;
        dst->highlight_timer = BH_FE_HIGHLIGHT_NONE;
    }

    dst->state = src->state;
    if (src->focus_state == BH_FE_FOCUS_LOCKED) {
        src->focus_state = BH_FE_FOCUS_NONE;
        dst->focus_state = BH_FE_FOCUS_NONE;
    } else {
        dst->focus_state = src->focus_state;
    }

    dst->window_id = (u8)window_id;

    switch ((BhFeLanguageMode)gBhConst_0029) {
    case BH_FE_LANG_ALT2:
        dst->text_offset_x = src->text_offset_x_alt2;
        break;
    case BH_FE_LANG_ALT1:
        dst->text_offset_x = src->text_offset_x_alt1;
        break;
    case BH_FE_LANG_DEFAULT:
    default:
        dst->text_offset_x = src->text_offset_x;
        break;
    }

    dst->text_offset_y = src->text_offset_y;
    return dst;
}

s32 Fe_OverlayEntry(s32 action) {
    switch ((BhFeOverlayAction)action) {
    case BH_FE_ACTION_MAIN_MENU:
        Fe_Task_054();
        return 0;

    case BH_FE_ACTION_ERA_TRANSITION: {
        void *stats_raw = Fe_AddrToPtr(gBhState_0214);
        BhFePlayerRunStats *stats = stats_raw;

        gBhState_0056 = 1;
        return Fe_Task_119(gBhState_0004 - 2, &stats->score);
    }

    case BH_FE_ACTION_GAME_OVER_ALT:
        Fe_Task_060();
        return 0;

    case BH_FE_ACTION_HIGH_SCORES:
        Fe_Task_058(0);
        return 0;

    case BH_FE_ACTION_GAME_OVER_SCORE:
        Fe_Task_058(Fe_Task_001());
        return 0;

    case BH_FE_ACTION_ENDING:
        Fe_Task_035();
        return 0;

    case BH_FE_ACTION_PAUSE_ALT:
        return Fe_Task_073(1);

    case BH_FE_ACTION_INVENTORY_PAUSE:
        return Fe_Task_074();

    case BH_FE_ACTION_MENU_DELAYED:
        gFeData_0020 = BH_FE_MENU_INITIAL_TIMER;
        Fe_Task_054();
        return 0;

    case BH_FE_ACTION_SECONDARY_FLOW:
        Fe_Task_036();
        return 0;

    case BH_FE_ACTION_PAUSE_MAIN:
        return Fe_Task_073(0);

    default:
        return 0;
    }
}

s32 Fe_Task_001(void) {
    void *eras_raw = &gBhState_0207;
    BhFeEraProgress *eras = eras_raw;
    void *stats_raw = Fe_AddrToPtr(gBhState_0214);
    const BhFePlayerRunStats *stats = stats_raw;
    BhFeEraProgress *current = &eras[gBhState_0004 - 1];
    s32 total_score = 0;
    s32 i;

    current->score = stats->score;
    current->people_saved = (u16)gBhState_0180;
    current->time = (u16)(gBhState_0206 / BH_FE_MS_PER_SECOND);

    for (i = 0; i < BH_FE_ERA_COUNT; i++) {
        total_score += eras[i].score;
    }
    return total_score;
}

u32 Fe_Task_002(void) {
    void *eras_raw = &gBhState_0207;
    BhFeEraProgress *eras = eras_raw;
    u32 total_time = 0;
    s32 i;

    eras[gBhState_0004 - 1].time = (u16)(gBhState_0206 / BH_FE_MS_PER_SECOND);

    for (i = 0; i < BH_FE_ERA_COUNT; i++) {
        total_time += (u32)eras[i].time;
    }
    return total_time;
}

void *Fe_Task_003(s16 window_id) {
    void *windows_raw = &gFeData_0187;
    BhFeWindow *windows = windows_raw;
    s32 i;

    for (i = BH_FE_WINDOW_COUNT - 1; i >= 0; i--) {
        if ((s32)window_id == (s32)windows[i].window_id) {
            return &windows[i];
        }
    }
    return NULL;
}

s32 Fe_Task_004(void) {
    void *windows_raw = &gFeData_0187;
    BhFeWindow *windows = windows_raw;
    s32 i;

    for (i = BH_FE_WINDOW_COUNT - 1; i >= 0; i--) {
        if (windows[i].focus_state == BH_FE_FOCUS_ACTIVE) {
            windows[i].focus_state = BH_FE_FOCUS_NONE;
        }
    }
    return 0;
}

void Fe_Task_005(s16 window_id) {
    void *templates_raw = &gFeData_0001;
    BhFeWindow *templates = templates_raw;
    BhFeWindow *win;

    if (window_id == gFeData_0193) {
        return;
    }

    win = Fe_AllocAndInitWindow(window_id, 0);
    if ((win != NULL) && (window_id == gFeData_0190)) {
        templates[window_id].focus_state = BH_FE_FOCUS_ACTIVE;
    }
}

void *Fe_Task_006(s16 window_id) {
    BhFeWindow *win = Fe_AllocAndInitWindow(window_id, 1);

    if (win == NULL) {
        return NULL;
    }

    if (window_id == gFeData_0190) {
        Fe_Task_004();
        win->focus_state = BH_FE_FOCUS_ACTIVE;
    }
    return win;
}

void Fe_Task_007(s16 window_id) {
    void *win_raw = Fe_Task_003(window_id);
    BhFeWindow *win = win_raw;

    if (win != NULL) {
        Fe_BeginWindowClose(win);
    }
}

void Fe_Task_008(s16 window_id) {
    void *win_raw = Fe_Task_003(window_id);
    BhFeWindow *win = win_raw;

    if (win != NULL) {
        Fe_ClearWindowSlot(win);
    }
}

s32 Fe_Task_009(void) {
    void *windows_raw = &gFeData_0187;
    BhFeWindow *windows = windows_raw;
    s32 i;

    for (i = BH_FE_WINDOW_COUNT - 1; i >= 0; i--) {
        Fe_ClearWindowSlot(&windows[i]);
    }
    return 0;
}

void *Fe_Task_010(void *win_ptr, s32 reopen) {
    BhFeWindow *win = win_ptr;

    Fe_ClearWindowSlot(win);
    if (reopen != 0) {
        void *new_raw = Fe_Task_006(gFeData_0193);
        BhFeWindow *new_win = new_raw;

        if (new_win != NULL) {
            if ((gBhState_0157 + 2) != (s32)new_win->window_id) {
                new_win->focus_state = BH_FE_FOCUS_NONE;
            } else {
                new_win->focus_state = BH_FE_FOCUS_ACTIVE;
                new_win->highlight_timer = BH_FE_HIGHLIGHT_NONE;
            }
        }
        gFeData_0193 = 0;
        return new_win;
    }

    gFeData_0193 = 0;
    return NULL;
}

s32 Fe_Task_011(void) {
    void *windows_raw = &gFeData_0187;
    BhFeWindow *windows = windows_raw;
    s32 i;

    for (i = BH_FE_WINDOW_COUNT - 1; i >= 0; i--) {
        if (windows[i].state == BH_FE_WINDOW_INSTANT_CLOSE) {
            Fe_Task_010(&windows[i], 0);
        } else {
            Fe_BeginWindowClose(&windows[i]);
        }
    }
    return 0;
}
