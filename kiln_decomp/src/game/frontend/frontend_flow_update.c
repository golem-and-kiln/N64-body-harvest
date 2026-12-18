/* Frontend era-select menu loop, window unlock gating, and confirmation flow. */
#include "game_api.h"
#include "frontend/frontend_flow_update.h"

/* Refreshes lock states for the era-select windows based on unlocked era count and completion flags. */
static void Fe_UpdateEraWindowLocks(void) {
    Fe_Task_015(BH_FE_WIN_ERA_FIRST, BH_FE_WIN_ERA_ALT_OPTION);
    if (gBhState_0161 > 0) {
        s32 alt_unlocked =
            ((gBhState_0167 & BH_FE_ERA0_PROGRESS_MASK) == BH_FE_ERA0_PROGRESS_MASK) ||
            (((gBhState_0167 & BH_FE_ERA1_PROGRESS_MASK) == BH_FE_ERA1_PROGRESS_MASK) &&
             (gBhState_0161 >= BH_FE_ERA_THRESH_2)) ||
            (((gBhState_0167 & BH_FE_ERA2_PROGRESS_MASK) == BH_FE_ERA2_PROGRESS_MASK) &&
             (gBhState_0161 >= BH_FE_ERA_THRESH_3)) ||
            (((gBhState_0167 & BH_FE_ERA3_PROGRESS_MASK) == BH_FE_ERA3_PROGRESS_MASK) &&
             (gBhState_0161 >= BH_FE_ERA_THRESH_4));

        Fe_Task_013((s16)(gBhState_0161 + BH_FE_WIN_ERA_UNLOCK_OFFSET), BH_FE_WIN_ERA_LAST);
        if (!alt_unlocked) {
            Fe_Task_012(BH_FE_WIN_ERA_ALT_OPTION);
        }
    } else {
        Fe_Task_013((s16)(gBhState_0161 + BH_FE_WIN_ERA_UNLOCK_OFFSET), BH_FE_WIN_ERA_ALT_OPTION);
    }
}

s32 Fe_Task_048(s32 unused_a, s32 unused_b) {
    (void)unused_a;
    (void)unused_b;
    return 0;
}

s32 Fe_Task_049(void) {
    u32 open_tick = 0U;
    BhFeEraFlowResult flow_result = BH_FE_ERA_FLOW_ACTIVE;

    gFeData_0191 = BH_FE_WIN_ERA_FIRST;
    gFeData_0190 = gFeData_0191;
    osSyncPrintf("locking windows %d to %d\n", gBhState_0161 + BH_FE_WIN_ERA_UNLOCK_OFFSET, BH_FE_WIN_ERA_LAST);

    do {
        if (open_tick < BH_FE_ERA_OPEN_TICK_LIMIT) {
            Fe_Task_016(BH_FE_WIN_ERA_MENU_BASE, BH_FE_ERA_MENU_WINDOW_COUNT, (s16)open_tick);
        }

        Fe_UpdateEraWindowLocks();

        if (open_tick >= BH_FE_ERA_INPUT_ENABLE_TICK) {
            Fe_Task_017();
            Fe_Task_019();

            if (Core_Routine_031(0, BH_FE_BTN_CONFIRM_MASK) != 0) {
                s16 selected_window = gFeData_0190;

                if (selected_window == BH_FE_WIN_ERA_ALT_OPTION) {
                    flow_result = BH_FE_ERA_FLOW_ALT_OPTION;
                } else {
                    Audio_Routine_059(BH_FE_SFX_MENU_SELECT);
                    if (Fe_Task_042() == BH_FE_ERA_FLOW_CONFIRMED) {
                        gBhState_0005 = 0U;
                        gFeData_0191 = selected_window;
                        flow_result = BH_FE_ERA_FLOW_CONFIRMED;
                        gFeData_0190 = gFeData_0191;
                        gBhState_0004 = gFeData_0190 - BH_FE_WIN_ERA_MENU_BASE;
                    } else {
                        gFeData_0191 = BH_FE_WIN_ERA_FIRST;
                        open_tick = 0U;
                        gFeData_0190 = gFeData_0191;
                        Fe_Task_016(BH_FE_WIN_ERA_MENU_BASE, BH_FE_ERA_MENU_WINDOW_COUNT, 0);
                    }
                }
            }

            if (Core_Routine_031(0, BH_FE_BTN_CANCEL_MASK) != 0) {
                flow_result = BH_FE_ERA_FLOW_CANCELLED;
            }
        }

        Fe_Task_033(0);
        Fe_Task_029();
        Render_Routine_059();
        BhDisplay_FinishFrameList();

        if (open_tick < BH_FE_ERA_OPEN_TICK_LIMIT) {
            open_tick += 1U;
        }
    } while (flow_result == BH_FE_ERA_FLOW_ACTIVE);

    if (flow_result != BH_FE_ERA_FLOW_CONFIRMED) {
        Audio_Routine_059(BH_FE_SFX_MENU_SELECT);
    }
    Render_Routine_058();
    Fe_Task_011();

    return (s32)flow_result;
}
