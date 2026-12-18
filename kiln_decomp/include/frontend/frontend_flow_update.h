#ifndef FRONTEND_FRONTEND_FLOW_UPDATE_H
#define FRONTEND_FRONTEND_FLOW_UPDATE_H

#include "common.h"

/* Era-select menu window IDs (windows 0x0E..0x14). */
#define BH_FE_WIN_ERA_MENU_BASE         0x0E
#define BH_FE_WIN_ERA_FIRST             0x0F
#define BH_FE_WIN_ERA_LAST              0x13
#define BH_FE_WIN_ERA_ALT_OPTION        0x14
#define BH_FE_WIN_ERA_UNLOCK_OFFSET     0x10
#define BH_FE_ERA_MENU_WINDOW_COUNT     7

/* Timing thresholds for opening the era-select windows. */
#define BH_FE_ERA_INPUT_ENABLE_TICK     0x41U
#define BH_FE_ERA_OPEN_TICK_LIMIT       0x3E8U

/* Controller button masks passed to Core_Routine_031. */
#define BH_FE_BTN_CONFIRM_MASK          0x9000
#define BH_FE_BTN_CANCEL_MASK           0x4000

/* Sound effect ID played on era selection or exit. */
#define BH_FE_SFX_MENU_SELECT           0xC8

/* Progress bitfield masks (gBhState_0167) and era thresholds (gBhState_0161) unlocking window 0x14. */
#define BH_FE_ERA0_PROGRESS_MASK        0x0007
#define BH_FE_ERA1_PROGRESS_MASK        0x0038
#define BH_FE_ERA2_PROGRESS_MASK        0x01C0
#define BH_FE_ERA3_PROGRESS_MASK        0x0E00
#define BH_FE_ERA_THRESH_2              2
#define BH_FE_ERA_THRESH_3              3
#define BH_FE_ERA_THRESH_4              4

/* Return codes for Fe_Task_049 and confirmation prompt Fe_Task_042. */
typedef enum BhFeEraFlowResult {
    BH_FE_ERA_FLOW_CANCELLED  = 0,
    BH_FE_ERA_FLOW_ACTIVE     = 1,
    BH_FE_ERA_FLOW_CONFIRMED  = 2,
    BH_FE_ERA_FLOW_ALT_OPTION = 3
} BhFeEraFlowResult;

#endif /* FRONTEND_FRONTEND_FLOW_UPDATE_H */
