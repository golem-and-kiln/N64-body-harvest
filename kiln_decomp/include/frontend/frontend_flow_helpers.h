#ifndef BH_FRONTEND_FLOW_HELPERS_H
#define BH_FRONTEND_FLOW_HELPERS_H

#include "common.h"

/* Window array bounds and layout dimensions */
#define BH_FE_WINDOW_COUNT              42
#define BH_FE_WINDOW_LAST_IDX           (BH_FE_WINDOW_COUNT - 1)
#define BH_FE_GADGET_SLOT_COUNT         8
#define BH_FE_WEAPON_SLOT_MAX           13
#define BH_FE_ERA_ITEM_ROW_LEN          13

/* Window state values */
#define BH_FE_WIN_STATE_NORMAL          0U
#define BH_FE_WIN_STATE_SELECTED        1U
#define BH_FE_WIN_STATE_DISABLED        3U

/* Special window type IDs */
#define BH_FE_WIN_TYPE_INACTIVE         0U
#define BH_FE_WIN_TYPE_MODAL            4U

/* Specific frontend window IDs */
#define BH_FE_WIN_SUBMENU_LEFT          0x48
#define BH_FE_WIN_SUBMENU_RIGHT         0x49
#define BH_FE_WIN_SUBMENU_DOWN          0x4A
#define BH_FE_WIN_GADGET_SELECT         0x4D
#define BH_FE_WIN_WEAPON_SELECT         0x4E

/* Animation and timer constants */
#define BH_FE_ANIM_PROGRESS_LIMIT       0x4001
#define BH_FE_ANIM_PROGRESS_MAX         0x4000U
#define BH_FE_ANIM_STEP_OPEN            0x0400
#define BH_FE_SELECT_FLASH_TIMER        100

/* Analog stick / D-pad input repeat thresholds and delays */
#define BH_FE_STICK_DEADZONE            20
#define BH_FE_STICK_THRESHOLD           21
#define BH_FE_REPEAT_INITIAL_DELAY      30
#define BH_FE_REPEAT_HOLD_DELAY         8

/* Controller button masks passed to Core_Routine_031 */
#define BH_FE_BTN_DPAD_RIGHT            0x0100
#define BH_FE_BTN_DPAD_LEFT             0x0200
#define BH_FE_BTN_DPAD_X_MASK           0x0300
#define BH_FE_BTN_DPAD_DOWN             0x0400
#define BH_FE_BTN_DPAD_UP               0x0800
#define BH_FE_BTN_DPAD_Y_MASK           0x0C00

/* Frontend navigation modes for Fe_Task_018 */
typedef enum BhFeNavMode {
    BH_FE_NAV_MODE_DEFAULT = 0,
    BH_FE_NAV_MODE_GADGET  = 1,
    BH_FE_NAV_MODE_WEAPON  = 2
} BhFeNavMode;

/* Frontend sound effect IDs */
#define BH_FE_SFX_NAV_MOVE              0xC9
#define BH_FE_SFX_NAV_UP                0xCA
#define BH_FE_SFX_ITEM_CYCLE            0xCB

/* Decimal glyph layout constants for Fe_Task_021 */
#define BH_FE_MAX_SCORE_DIGITS          7
#define BH_FE_GLYPH_WIDTH_SCALE         4
#define BH_FE_SCORE_MAX_WIDTH_SCALE     (BH_FE_MAX_SCORE_DIGITS * BH_FE_GLYPH_WIDTH_SCALE)

/* Gadget grid icon rendering constants for Fe_Task_022 / Fe_Task_023 */
#define BH_FE_GADGET_GRID_COLS          3
#define BH_FE_GADGET_GRID_STEP_PX       32.0
#define BH_FE_GADGET_GRID_SPAN_PX       64.0f
#define BH_FE_GADGET_ICON_HALF_PX       12.0f
#define BH_FE_GADGET_ICON_OFFSET_PX     12
#define BH_FE_GADGET_TEX_STRIDE_BYTES   0x0240U
#define BH_FE_PHYS_ADDR_MASK            0x1FFFFFFFU

/* RDP / RSP display list command words for 24x24 CI8 gadget icons */
#define BH_FE_GFX_SETOTHERMODE_H_LUT    0xBA000E02U
#define BH_FE_GFX_LUT_ENABLE            0x00008000U
#define BH_FE_GFX_SETOTHERMODE_H_FILT   0xBA001301U
#define BH_FE_GFX_SETTIMG_TLUT          0xFD100000U
#define BH_FE_GFX_SETTILE_LOAD_7        0xE8000000U
#define BH_FE_GFX_SETTILE_TLUT          0xF5000100U
#define BH_FE_GFX_TILE7_BASE            0x07000000U
#define BH_FE_GFX_RDPLOADSYNC           0xE6000000U
#define BH_FE_GFX_LOADTLUT              0xF0000000U
#define BH_FE_GFX_LOADTLUT_256          0x073FC000U
#define BH_FE_GFX_RDPPIPESYNC           0xE7000000U
#define BH_FE_GFX_SETPRIMCOLOR          0xFA000100U
#define BH_FE_GFX_COLOR_UNLOCKED        0x00AAD2FFU
#define BH_FE_GFX_COLOR_LOCKED          0x002346FFU
#define BH_FE_GFX_SETOTHERMODE_L_PIPE   0xB9000002U
#define BH_FE_GFX_SETOTHERMODE_L_MODE   0xB900031DU
#define BH_FE_GFX_RENDERMODE_XLU        0x0F0A4000U
#define BH_FE_GFX_SETCOMBINE_ICON       0xFC119623U
#define BH_FE_GFX_SETCOMBINE_ICON_LO    0xFF2FFFFFU
#define BH_FE_GFX_SETTIMG_CI8           0xFD500000U
#define BH_FE_GFX_SETTILE_CI8_LOAD      0xF5500000U
#define BH_FE_GFX_LOADBLOCK             0xF3000000U
#define BH_FE_GFX_LOADBLOCK_24X24       0x0711F2ABU
#define BH_FE_GFX_SETTILE_CI8_DRAW      0xF5480600U
#define BH_FE_GFX_SETTILESIZE           0xF2000000U
#define BH_FE_GFX_TILESIZE_24X24        0x0005C05CU
#define BH_FE_GFX_TEXRECT               0xE4000000U
#define BH_FE_GFX_RDPHALF_1             0xB4000000U
#define BH_FE_GFX_RDPHALF_2             0xB3000000U

/* Union for cast-free conversion between 32-bit guest/segment addresses and host pointers. */
typedef union BhFeAddrConv {
    void *ptr;
    uintptr_t addr;
} BhFeAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeGfxCmd {
    u32 word0;
    u32 word1;
} BhFeGfxCmd;

/* Frontend menu/button window record (0x2A bytes). */
typedef struct FrontendFlowHelpersBhFeWindow {
    s16 x;              /* 0x00: Current X position (fixed-point * 4 when active). */
    s16 y;              /* 0x02: Current Y position. */
    s16 width;          /* 0x04: Current width. */
    s16 height;         /* 0x06: Current height. */
    s16 style_08;       /* 0x08: Style/flags copied from template. */
    s16 target_x;       /* 0x0A: Target X position. */
    s16 target_y;       /* 0x0C: Target Y position. */
    s16 target_width;   /* 0x0E: Target width. */
    s16 target_height;  /* 0x10: Target height. */
    u16 anim_progress;  /* 0x12: Open/close animation progress (0..0x4000). */
    s16 anim_delta;     /* 0x14: Per-frame animation delta. */
    u8 window_type;     /* 0x16: Window type (0 = free/inactive, 4 = modal). */
    u8 slot_17;         /* 0x17: Alignment byte between window_type and lang_text_2. */
    s16 lang_text_2;    /* 0x18: Localized text ID for language 2. */
    s16 lang_text_1;    /* 0x1A: Localized text ID for language 1. */
    u8 state;           /* 0x1C: Selection state (0 = normal, 1 = selected, 3 = disabled). */
    u8 slot_1D;         /* 0x1D: Alignment byte between state and text_id. */
    s16 text_id;        /* 0x1E: Default localized text ID. */
    s16 param_20;       /* 0x20: Window callback/action parameter. */
    u8 nav_left;        /* 0x22: Neighbor window ID on left input. */
    u8 nav_right;       /* 0x23: Neighbor window ID on right input. */
    u8 nav_up;          /* 0x24: Neighbor window ID on up input. */
    u8 nav_down;        /* 0x25: Neighbor window ID on down input. */
    u8 window_id;       /* 0x26: Window identifier matching template index. */
    u8 slot_27;         /* 0x27: Alignment byte between window_id and timer. */
    s16 timer;          /* 0x28: Per-window highlight/flash timer. */
} FrontendFlowHelpersBhFeWindow;

/* Per-era weapon/item preview table entry (8 bytes). */
typedef struct BhFeEraItemEntry {
    s32 item_ref;   /* 0x00: Non-zero when item exists for the era. */
    f32 scale_04;   /* 0x04: Preview scale factor. */
} BhFeEraItemEntry;

/* Row of 13 era item entries (0x68 bytes per era). */
typedef struct BhFeEraItemRow {
    BhFeEraItemEntry entries[BH_FE_ERA_ITEM_ROW_LEN];
} BhFeEraItemRow;

#endif /* BH_FRONTEND_FLOW_HELPERS_H */
