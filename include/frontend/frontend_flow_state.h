#ifndef FRONTEND_FRONTEND_FLOW_STATE_H
#define FRONTEND_FRONTEND_FLOW_STATE_H

#include "common.h"

/* Screen/menu flow states and return codes */
#define BH_FE_STATE_DEFAULT             3U
#define BH_FE_STATE_CREDITS             6U
#define BH_FE_FLOW_CANCEL               0
#define BH_FE_FLOW_RUNNING              1
#define BH_FE_FLOW_CONFIRM              2
#define BH_FE_FLOW_TIMEOUT              3

/* Save slot cache dimensions and empty-slot marker ('m' at index 1 of "empty") */
#define BH_FE_SAVE_SLOT_COUNT           3
#define BH_FE_SAVE_NAME_STRIDE          7
#define BH_FE_SAVE_NAME_STACK_SIZE      8
#define BH_FE_SLOT_WIN_OFFSET           2
#define BH_FE_EMPTY_SLOT_TAG_CHAR       0x6DU

/* Window pool and coordinate constants */
#define BH_FE_COORD_SCALE               4
#define BH_FE_WINDOW_INSTANT_CLOSE      4U
#define BH_FE_FOCUS_NONE                0U
#define BH_FE_FOCUS_ACTIVE              1U
#define BH_FE_HIGHLIGHT_NONE            (-1)
#define BH_FE_ANIM_CLOSE_SPEED          0x400

/* Window IDs used across frontend menu flow screens */
#define BH_FE_WIN_SLOT_PANEL            1
#define BH_FE_WIN_SLOT_0                2
#define BH_FE_WIN_SLOT_1                3
#define BH_FE_WIN_SLOT_2                4
#define BH_FE_WIN_SLOT_ERASE            5
#define BH_FE_WIN_SLOT_COPY             6
#define BH_FE_WIN_MAIN_BASE             7
#define BH_FE_WIN_MAIN_FIRST            8
#define BH_FE_WIN_CONFIRM_BASE          0x33
#define BH_FE_WIN_COPY_SRC_PROMPT       0x34
#define BH_FE_WIN_COPY_DST_PROMPT       0x35
#define BH_FE_WIN_YESNO_BASE            0x36
#define BH_FE_WIN_YESNO_DEFAULT         0x37
#define BH_FE_WIN_YESNO_YES             0x38
#define BH_FE_WIN_SLOT_ACTION_BASE      0x39
#define BH_FE_WIN_SLOT_ACTION_SUB_0     0x3A
#define BH_FE_WIN_SLOT_ACTION_SUB_1     0x3B
#define BH_FE_WIN_SLOT_ACTION_SUB_2     0x3C
#define BH_FE_WIN_SLOT_ACTION_SUB_3     0x3D
#define BH_FE_WIN_SLOT_ACTION_SUB_4     0x3E
#define BH_FE_WIN_INTRO_SPLASH          0x3F
#define BH_FE_WIN_OPTIONS_BASE          0x58
#define BH_FE_WIN_OPTIONS_DEFAULT       0x5A

/* Menu timing, input, fade, and audio SFX constants */
#define BH_FE_ANIM_TICK_CAP             0x3E8U
#define BH_FE_SPLASH_TIMEOUT_TICKS      0x640U
#define BH_FE_SPLASH_INPUT_DELAY        0x11U
#define BH_FE_SUBMENU_INPUT_DELAY       0x21U
#define BH_FE_SLOT_INPUT_DELAY          0x29U
#define BH_FE_LONG_INPUT_DELAY          0x41U
#define BH_FE_BTN_ACCEPT_MASK           0x9000
#define BH_FE_BTN_CANCEL_MASK           0x4000
#define BH_FE_FADE_OUT_START            0xA0
#define BH_FE_FADE_OUT_STEP             8
#define BH_FE_FADE_IN_LIMIT             0xBE
#define BH_FE_FADE_IN_MAX               0xAA
#define BH_FE_FADE_IN_STEP              0x0A
#define BH_FE_SFX_CONFIRM               0xC8
#define BH_FE_SFX_SELECT_SUB            0xCB
#define BH_FE_SLOT_EXIT_Y               (-0x20)
#define BH_FE_OPTION_FLAG_BIT           0x80U

/* EEPROM command codes written to gBhState_0127 */
#define BH_FE_SAVE_CMD_WRITE            1
#define BH_FE_SAVE_CMD_ERASE            3
#define BH_FE_SAVE_CMD_COPY             5

/* Credits / attract screen constants */
#define BH_FE_CREDITS_CUE_A_COUNT       11
#define BH_FE_CREDITS_CUE_B_COUNT       8
#define BH_FE_CREDITS_TEXT_RGB          0xE6
#define BH_FE_CREDITS_TEXT_ALPHA        0xFF
#define BH_FE_CREDITS_FADE_STEPS        0x10
#define BH_FE_MESG_BLOCK                1

/* Display list command words emitted in credits/splash setup */
#define BH_FE_GFX_SETOTHERMODE_H_4      0xBA000402U
#define BH_FE_GFX_SETOTHERMODE_H_6      0xBA000602U
#define BH_FE_GFX_RDPFULLSYNC           0xE9000000U
#define BH_FE_GFX_ENDDL                 0xB8000000U
#define BH_FE_GFX_MODE_VAL_20           0x20U
#define BH_FE_GFX_MODE_VAL_40           0x40U

/* Framebuffer tile copy geometry for Fe_Task_040 (8x10 grid of 32x32 16bpp tiles) */
#define BH_FE_FB_STRIDE_WORDS           160
#define BH_FE_TILE_ROWS                 8
#define BH_FE_TILE_COLS                 10
#define BH_FE_TILE_HEIGHT               32
#define BH_FE_TILE_WIDTH_WORDS          16

/* Main menu action codes returned by Fe_Task_047 */
typedef enum BhFeMainMenuAction {
    BH_FE_MAIN_CANCEL   = 0,
    BH_FE_MAIN_RUNNING  = 1,
    BH_FE_MAIN_OPTION_0 = 2,
    BH_FE_MAIN_OPTION_1 = 3,
    BH_FE_MAIN_OPTION_2 = 4,
    BH_FE_MAIN_OPTION_3 = 5,
    BH_FE_MAIN_OPTION_4 = 6,
    BH_FE_MAIN_OPTION_5 = 7
} BhFeMainMenuAction;

/* Union for cast-free conversion between 32-bit guest addresses/integers and pointers. */
typedef union BhFeFlowAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhFeFlowAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeFlowGfxCmd {
    u32 word0;
    u32 word1;
} BhFeFlowGfxCmd;

/* Double-buffered framebuffer address pair anchored at gBhState_0269. */
typedef struct BhFeFrameBufferPair {
    u32 buffers[2];
} BhFeFrameBufferPair;

/* Cached 7-byte save slot name buffer (6 characters + NUL terminator). */
typedef struct BhFeSaveSlotName {
    u8 chars[BH_FE_SAVE_NAME_STRIDE];
} BhFeSaveSlotName;

/* Frontend UI window template / active slot descriptor (0x2A bytes). */
typedef struct BhFeFlowWindow {
    s16 start_x;                /* 0x00: Initial X coordinate (4x scaled on spawn) */
    s16 end_x;                  /* 0x02: Target X coordinate (4x scaled on spawn) */
    s16 start_y;                /* 0x04: Initial Y coordinate (4x scaled on spawn) */
    s16 end_y;                  /* 0x06: Target Y coordinate (4x scaled on spawn) */
    s16 label_id;               /* 0x08: Window label / content mode ID */
    s16 start_w;                /* 0x0A: Initial width (4x scaled on spawn) */
    s16 end_w;                  /* 0x0C: Target width (4x scaled on spawn) */
    s16 start_h;                /* 0x0E: Initial height (4x scaled on spawn) */
    s16 end_h;                  /* 0x10: Target height (4x scaled on spawn) */
    u16 anim_progress;          /* 0x12: Interpolation progress */
    s16 anim_speed;             /* 0x14: Interpolation speed per tick */
    u8 state;                   /* 0x16: Allocation/lifecycle state (0 = free) */
    u8 slot_17;                 /* 0x17: Alignment byte before text_offset_x_alt2 */
    s16 text_offset_x_alt2;     /* 0x18: Text X offset for language mode 2 */
    s16 text_offset_x_alt1;     /* 0x1A: Text X offset for language mode 1 */
    u8 focus_state;             /* 0x1C: Selection/focus state (0=none, 1=active) */
    u8 slot_1D;                 /* 0x1D: Alignment byte before text_offset_x */
    s16 text_offset_x;          /* 0x1E: Active text X offset */
    s16 text_offset_y;          /* 0x20: Text Y offset */
    u8 nav_left;                /* 0x22: Window ID to focus on left input */
    u8 nav_right;               /* 0x23: Window ID to focus on right input */
    u8 nav_up;                  /* 0x24: Window ID to focus on up input */
    u8 nav_down;                /* 0x25: Window ID to focus on down input */
    u8 window_id;               /* 0x26: Template/window identifier */
    u8 slot_27;                 /* 0x27: Alignment byte before highlight_timer */
    s16 highlight_timer;        /* 0x28: Highlight pulse countdown (-1 = inactive) */
} BhFeFlowWindow;

#endif /* FRONTEND_FRONTEND_FLOW_STATE_H */
