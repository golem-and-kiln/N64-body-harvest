#ifndef FRONTEND_FRONTEND_FLOW_CORE_H
#define FRONTEND_FRONTEND_FLOW_CORE_H

#include "common.h"

/* Window pool geometry, animation timing, and era table dimensions. */
#define BH_FE_ERA_COUNT                 6
#define BH_FE_MS_PER_SECOND             1000U
#define BH_FE_WINDOW_COUNT              42
#define BH_FE_COORD_SCALE               4
#define BH_FE_ANIM_PROGRESS_FULL        0xFFFFU
#define BH_FE_ANIM_CLOSE_CAP            0x4000U
#define BH_FE_ANIM_CLOSE_SPEED          (-0x400)
#define BH_FE_MENU_INITIAL_TIMER        0x15U
#define BH_FE_HIGHLIGHT_NONE            (-1)

/* Window pool allocation and lifecycle states stored in BhFeWindow.state. */
#define BH_FE_WINDOW_FREE               0U
#define BH_FE_WINDOW_INSTANT_CLOSE      4U

/* Window focus and highlight states stored in BhFeWindow.focus_state. */
#define BH_FE_FOCUS_NONE                0U
#define BH_FE_FOCUS_ACTIVE              1U
#define BH_FE_FOCUS_LOCKED              3U

/* Frontend overlay dispatch actions accepted by Fe_OverlayEntry. */
typedef enum BhFeOverlayAction {
    BH_FE_ACTION_MAIN_MENU       = 1,
    BH_FE_ACTION_ERA_TRANSITION  = 2,
    BH_FE_ACTION_GAME_OVER_ALT   = 3,
    BH_FE_ACTION_HIGH_SCORES     = 4,
    BH_FE_ACTION_GAME_OVER_SCORE = 5,
    BH_FE_ACTION_ENDING          = 6,
    BH_FE_ACTION_PAUSE_ALT       = 9,
    BH_FE_ACTION_INVENTORY_PAUSE = 11,
    BH_FE_ACTION_MENU_DELAYED    = 12,
    BH_FE_ACTION_SECONDARY_FLOW  = 13,
    BH_FE_ACTION_PAUSE_MAIN      = 14
} BhFeOverlayAction;

/* Language setting values in gBhConst_0029 selecting per-language text X offsets. */
typedef enum BhFeLanguageMode {
    BH_FE_LANG_DEFAULT = 0,
    BH_FE_LANG_ALT1    = 1,
    BH_FE_LANG_ALT2    = 2
} BhFeLanguageMode;

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhFeAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeAddrConv;

/* Per-era completion summary stored at gBhState_0207 (8 bytes per era). */
typedef struct BhFeEraProgress {
    s32 score;                  /* 0x00: Era score snapshot */
    u16 time;                   /* 0x04: Elapsed era time in seconds */
    u16 people_saved;           /* 0x06: Saved humans count */
} BhFeEraProgress;

/* Minimal view of the active player run-stats block at gBhState_0214. */
typedef struct BhFePlayerRunStats {
    u32 header_words[12];       /* 0x00..0x2F: Preceding player runtime fields */
    s32 score;                  /* 0x30: Current player run score */
} BhFePlayerRunStats;

/* Frontend UI window slot / template descriptor (0x2A bytes). */
typedef struct BhFeWindow {
    s16 start_x;                /* 0x00: Initial X coordinate (4x scaled on spawn) */
    s16 end_x;                  /* 0x02: Target X coordinate (4x scaled on spawn) */
    s16 start_y;                /* 0x04: Initial Y coordinate (4x scaled on spawn) */
    s16 end_y;                  /* 0x06: Target Y coordinate (4x scaled on spawn) */
    s16 label_id;               /* 0x08: Window label / content mode ID */
    s16 start_w;                /* 0x0A: Initial width (4x scaled on spawn) */
    s16 end_w;                  /* 0x0C: Target width (4x scaled on spawn) */
    s16 start_h;                /* 0x0E: Initial height (4x scaled on spawn) */
    s16 end_h;                  /* 0x10: Target height (4x scaled on spawn) */
    u16 anim_progress;          /* 0x12: Interpolation progress (0..0xFFFF) */
    s16 anim_speed;             /* 0x14: Interpolation speed per tick */
    u8 state;                   /* 0x16: Allocation/lifecycle state (0 = free) */
    u8 reserved_17;             /* 0x17: Alignment slot before text_offset_x_alt2 */
    s16 text_offset_x_alt2;     /* 0x18: Text X offset for language mode 2 */
    s16 text_offset_x_alt1;     /* 0x1A: Text X offset for language mode 1 */
    u8 focus_state;             /* 0x1C: Selection/focus state (0=none, 1=active, 3=locked) */
    u8 reserved_1D;             /* 0x1D: Alignment slot before text_offset_x */
    s16 text_offset_x;          /* 0x1E: Active text X offset */
    s16 text_offset_y;          /* 0x20: Text Y offset */
    u8 nav_left;                /* 0x22: Window ID to focus on left input */
    u8 nav_right;               /* 0x23: Window ID to focus on right input */
    u8 nav_up;                  /* 0x24: Window ID to focus on up input */
    u8 nav_down;                /* 0x25: Window ID to focus on down input */
    u8 window_id;               /* 0x26: Template/window identifier */
    u8 reserved_27;             /* 0x27: Alignment slot before highlight_timer */
    s16 highlight_timer;        /* 0x28: Highlight pulse countdown (-1 = inactive) */
} BhFeWindow;

#endif /* FRONTEND_FRONTEND_FLOW_CORE_H */
