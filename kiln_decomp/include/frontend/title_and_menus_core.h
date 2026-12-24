#ifndef FRONTEND_TITLE_AND_MENUS_CORE_H
#define FRONTEND_TITLE_AND_MENUS_CORE_H

#include "common.h"

/* Common screen, timing, input, and SFX constants. */
#define BH_FE_SCREEN_W                  320
#define BH_FE_SCREEN_H                  240
#define BH_FE_NAME_MAX_LEN              6
#define BH_FE_HIGH_SCORE_COUNT          5
#define BH_FE_ERA_COUNT                 6
#define BH_FE_TITLE_ICON_COUNT          8
#define BH_FE_ANIM_TICK_CAP             0x3E8U
#define BH_FE_INPUT_READY_TICKS         0x41U
#define BH_FE_HIGH_SCORE_FADE_CAP       0x7D0
#define BH_FE_HIGH_SCORE_AUTO_EXIT_TICK 0x640
#define BH_FE_HIGH_SCORE_ROW_SPAN       250
#define BH_FE_HIGH_SCORE_ROW_VISIBLE    270
#define BH_FE_HIGH_SCORE_ROW_DELAY      20
#define BH_FE_HIGH_SCORE_SLIDE_LIMIT    300
#define BH_FE_HIGH_SCORE_SCROLL_LIMIT   640
#define BH_FE_TITLE_EMBLEM_TIMEOUT      0x1F4
#define BH_FE_TITLE_EMBLEM_FADE_LIMIT   0x7F
#define BH_FE_HIGHLIGHT_FRAMES          100
#define BH_FE_MTX_SIZE_BYTES            0x40
#define BH_FE_PHYS_ADDR_MASK            0x1FFFFFFFU
#define BH_FE_MESG_BLOCK                1

/* Controller button masks passed to Core_Routine_031. */
#define BH_FE_BTN_ACCEPT_MASK           0x9000
#define BH_FE_BTN_CANCEL_MASK           0x4000
#define BH_FE_BTN_SKIP_MASK             0xD000

/* Audio SFX IDs. */
#define BH_FE_SFX_CONFIRM               0xC8
#define BH_FE_SFX_KEY_PRESS             0xCB

/* Era completion bitmasks in gBhState_0167 for cheat/stage select (Fe_Task_050). */
#define BH_FE_ERA0_MASK                 0x0007
#define BH_FE_ERA1_MASK                 0x0038
#define BH_FE_ERA2_MASK                 0x01C0
#define BH_FE_ERA3_MASK                 0x0E00
#define BH_FE_ERAS_0_1_2_MASK           (BH_FE_ERA0_MASK | BH_FE_ERA1_MASK | BH_FE_ERA2_MASK)
#define BH_FE_ERAS_0_3_MASK             (BH_FE_ERA0_MASK | BH_FE_ERA3_MASK)
#define BH_FE_ALL_ERAS_MASK             0x0FFF
#define BH_FE_ERA_SELECT_MIN_STAGE      4

/* Stage select and name entry window IDs. */
#define BH_FE_WIN_STAGE_BASE            0x50
#define BH_FE_WIN_STAGE_OPT0            0x50
#define BH_FE_WIN_STAGE_OPT1            0x51
#define BH_FE_WIN_STAGE_OPT2            0x52
#define BH_FE_WIN_STAGE_OPT3            0x53
#define BH_FE_WIN_STAGE_OPT4            0x54
#define BH_FE_STAGE_SELECT_TITLE_WIN    0x4F
#define BH_FE_STAGE_SELECT_TITLE_COUNT  6
#define BH_FE_STAGE_INDEX_OFFSET        0x4F

#define BH_FE_WIN_NAME_PANEL            0x15
#define BH_FE_WIN_NAME_CHAR_FIRST       0x16
#define BH_FE_WIN_NAME_CHAR_LAST        0x2F
#define BH_FE_WIN_NAME_PREVIEW          0x32
#define BH_FE_NAME_ASCII_OFFSET         0x2B
#define BH_FE_NAME_PREVIEW_WIDTH_PAD    0x30
#define BH_FE_NAME_PREVIEW_CENTER_X     0xA0
#define BH_FE_NAME_SPACE_CHAR           0x20U

/* Name-entry action window IDs. */
typedef enum BhFeNameEntryKey {
    BH_FE_NAME_KEY_BACKSPACE = 0x30,
    BH_FE_NAME_KEY_CONFIRM   = 0x31
} BhFeNameEntryKey;

/* Window lifecycle and focus states. */
#define BH_FE_WINDOW_FREE               0U
#define BH_FE_FOCUS_ACTIVE              1U
#define BH_FE_HIGHLIGHT_NONE            (-1)

/* Frontend flow return codes. */
typedef enum BhFeMenuResult {
    BH_FE_RESULT_CANCEL  = 0,
    BH_FE_RESULT_RUNNING = 1,
    BH_FE_RESULT_CONFIRM = 2,
    BH_FE_RESULT_ALT_0   = 3,
    BH_FE_RESULT_ALT_1   = 4,
    BH_FE_RESULT_ALT_2   = 5,
    BH_FE_RESULT_ALT_3   = 6,
    BH_FE_RESULT_ALT_4   = 7
} BhFeMenuResult;

/* Main frontend state machine states stored in gFeData_0020. */
typedef enum BhFeMenuState {
    BH_FE_STATE_CREDITS         = 0,
    BH_FE_STATE_SAVE_SLOTS      = 1,
    BH_FE_STATE_NAME_ENTRY      = 3,
    BH_FE_STATE_SLOT_ACTIONS    = 4,
    BH_FE_STATE_LOAD_GAME       = 7,
    BH_FE_STATE_OPTIONS_MENU    = 8,
    BH_FE_STATE_NEW_GAME        = 9,
    BH_FE_STATE_PAUSE_A         = 10,
    BH_FE_STATE_PAUSE_B         = 11,
    BH_FE_STATE_PAUSE_C         = 12,
    BH_FE_STATE_TOGGLE_RUMBLE   = 13,
    BH_FE_STATE_CYCLE_LANGUAGE  = 14,
    BH_FE_STATE_MAIN_SUBMENU    = 15,
    BH_FE_STATE_HIGH_SCORES     = 16,
    BH_FE_STATE_CYCLE_AUDIO     = 17,
    BH_FE_STATE_CYCLE_CONTROL   = 18,
    BH_FE_STATE_COPY_SLOT       = 19,
    BH_FE_STATE_ERASE_SLOT      = 20,
    BH_FE_STATE_TITLE_SPLASH    = 21,
    BH_FE_STATE_STAGE_SELECT    = 23,
    BH_FE_STATE_LANGUAGE_BOOT   = 24
} BhFeMenuState;

/* Language selector IDs stored in gBhConst_0029. */
typedef enum BhFeLanguage {
    BH_FE_LANG_ENGLISH = 0,
    BH_FE_LANG_FRENCH  = 1,
    BH_FE_LANG_GERMAN  = 2
} BhFeLanguage;

/* Background modes passed to Fe_Task_055. */
typedef enum BhFeBgMode {
    BH_FE_BG_STANDARD    = 0,
    BH_FE_BG_SOLID_BLACK = 1,
    BH_FE_BG_TITLE_ART   = 2,
    BH_FE_BG_EMBLEM_3D   = 3
} BhFeBgMode;

/* Option bitmasks inside gBhConst_0001. */
#define BH_FE_OPT_CTRL_MASK             0x03
#define BH_FE_OPT_RUMBLE_BIT            0x04
#define BH_FE_OPT_COMMS_MASK            0x18
#define BH_FE_OPT_COMMS_SHIFT           3
#define BH_FE_OPT_AUDIO_MASK            0x60
#define BH_FE_OPT_AUDIO_SHIFT           5
#define BH_FE_OPT_MAX_VAL               3

/* Options cursor index values passed to Fe_Task_047. */
#define BH_FE_OPT_CURSOR_NONE           0
#define BH_FE_OPT_CURSOR_AUDIO          3
#define BH_FE_OPT_CURSOR_COMMS          4
#define BH_FE_OPT_CURSOR_RUMBLE         5
#define BH_FE_OPT_CURSOR_LANG           6

/* Special stage/debug seed constants. */
#define BH_FE_DEBUG_STAGE_INDEX         5
#define BH_FE_NEW_GAME_SEED             0xFACADEU

/* Display list RSP/RDP command words used by title/menu routines. */
#define BH_FE_GFX_DL                    0x06000000U
#define BH_FE_GFX_ENDDL                 0xB8000000U
#define BH_FE_GFX_POPMTX                0xBD000000U
#define BH_FE_GFX_SP_PERSPNORM          0xBC00000EU
#define BH_FE_GFX_MTX_MODEL_LOAD        0x01000040U
#define BH_FE_GFX_MTX_MV_LOAD           0x01010040U
#define BH_FE_GFX_MTX_PROJ_LOAD         0x01020040U
#define BH_FE_GFX_MTX_LOOKAT_LOAD       0x01030040U
#define BH_FE_GFX_MTX_MODEL_PUSH        0x01040040U
#define BH_FE_GFX_MOVEMEM_LOOKATX       0x03820010U
#define BH_FE_GFX_MOVEMEM_LOOKATY       0x03840010U
#define BH_FE_GFX_CLEAR_GEOM            0xB6000000U
#define BH_FE_GFX_SET_GEOM              0xB7000000U
#define BH_FE_GFX_SETOTHERMODE_L_PIPE   0xB9000002U
#define BH_FE_GFX_SETOTHERMODE_L_MODE   0xB900031DU
#define BH_FE_GFX_SETOTHERMODE_H_4      0xBA000402U
#define BH_FE_GFX_SETOTHERMODE_H_6      0xBA000602U
#define BH_FE_GFX_SETOTHERMODE_H_E      0xBA000E02U
#define BH_FE_GFX_SETOTHERMODE_H_13     0xBA001301U
#define BH_FE_GFX_RDPPIPESYNC           0xE7000000U
#define BH_FE_GFX_RDPFULLSYNC           0xE9000000U
#define BH_FE_GFX_FILLRECT_FULLSCREEN   0xF65003C0U
#define BH_FE_GFX_SETPRIMCOLOR          0xFA000000U
#define BH_FE_GFX_SETCOMBINE_WHITE_HI   0xFCFFFFFFU
#define BH_FE_GFX_SETCOMBINE_LIT_LO     0xFFFE793CU
#define BH_FE_GFX_SETCOMBINE_FADE_LO    0xFFFDF6FBU
#define BH_FE_GFX_SETTIMG_FRAMEBUF      0xFF10013FU

/* Cast-free union for converting guest addresses, pointers, and packed 32-bit values. */
typedef union BhFeTitleValConv {
    void *ptr;
    uintptr_t addr;
    u32 u32_val;
} BhFeTitleValConv;

/* Typed bridge for ABI-adapted libultra and shared engine helpers. */
typedef union BhFeTitleFnBridge {
    void (*void_fn)(void);
    void (*copy_fb_fn)(void *dst, void *src);
    void (*sdk_lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
    void (*sdk_rotate_rpy_fn)(void *m, f32 r, f32 p, f32 h);
    void (*lookat_reflect_fn)(void *m, void *l, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*raw_render_fn)(u8 *fmt, void *va0, s32 va1, void *va2);
    void (*fmt_text_fn)(const char *fmt, ...);
    void (*raw_bitmask_fn)(void);
    void (*clear_bitmask_fn)(s32 group_idx, s32 bit_idx);
} BhFeTitleFnBridge;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeTitleGfxCmd {
    u32 word0;
    u32 word1;
} BhFeTitleGfxCmd;

/* Framebuffer address pair stored at gBhState_0269. */
typedef struct TitleAndMenusBhFeFrameBufferPair {
    u32 buffers[2];
} TitleAndMenusBhFeFrameBufferPair;

/* LookAt buffer pair (32 bytes) populated by guLookAtReflect. */
typedef struct BhFeLookAtPair {
    u32 words[8];
} BhFeLookAtPair;

/* Per-era completion summary stored at gBhState_0207 (8 bytes per era). */
typedef struct BhFeEraSummary {
    s32 score;          /* 0x00: Era score snapshot */
    u16 time;           /* 0x04: Elapsed era time */
    u16 people_saved;   /* 0x06: Humans saved in era */
} BhFeEraSummary;

/* High-score table entry stored at gBhState_0164 (0x14 bytes per rank). */
typedef struct BhFeHighScoreEntry {
    u8 name[BH_FE_NAME_MAX_LEN]; /* 0x00: Player initials */
    u16 slot_06;                 /* 0x06: Alignment slot after name */
    s32 score;                   /* 0x08: Total score */
    s16 people_saved;            /* 0x0C: Total humans saved/killed summary */
    u16 slot_0E;                 /* 0x0E: Alignment slot after people_saved */
    u32 total_time;              /* 0x10: Total play time in frames/ticks */
} BhFeHighScoreEntry;

/* Frontend UI window slot / template descriptor (0x2A bytes). */
typedef struct BhFeTitleWindow {
    s16 start_x;            /* 0x00: Initial X coordinate */
    s16 end_x;              /* 0x02: Target X coordinate */
    s16 start_y;            /* 0x04: Initial Y coordinate */
    s16 end_y;              /* 0x06: Target Y coordinate */
    s16 label_id;           /* 0x08: Window label / content mode ID */
    s16 start_w;            /* 0x0A: Initial width */
    s16 end_w;              /* 0x0C: Target width */
    s16 start_h;            /* 0x0E: Initial height */
    s16 end_h;              /* 0x10: Target height */
    u16 anim_progress;      /* 0x12: Interpolation progress (0..0xFFFF) */
    s16 anim_speed;         /* 0x14: Interpolation speed per tick */
    u8 state;               /* 0x16: Allocation/lifecycle state (0 = free) */
    u8 slot_17;             /* 0x17: Alignment slot before text_offset_x_alt2 */
    s16 text_offset_x_alt2; /* 0x18: Text X offset for language mode 2 */
    s16 text_offset_x_alt1; /* 0x1A: Text X offset for language mode 1 */
    u8 focus_state;         /* 0x1C: Selection/focus state (0..3) */
    u8 slot_1D;             /* 0x1D: Alignment slot before text_offset_x */
    s16 text_offset_x;      /* 0x1E: Active text X offset */
    s16 text_offset_y;      /* 0x20: Text Y offset */
    u8 nav_left;            /* 0x22: Neighbor window ID on left input */
    u8 nav_right;           /* 0x23: Neighbor window ID on right input */
    u8 nav_up;              /* 0x24: Neighbor window ID on up input */
    u8 nav_down;            /* 0x25: Neighbor window ID on down input */
    u8 window_id;           /* 0x26: Template/window identifier */
    u8 slot_27;             /* 0x27: Alignment slot before highlight_timer */
    s16 highlight_timer;    /* 0x28: Highlight pulse countdown (-1 = inactive) */
} BhFeTitleWindow;

#endif /* FRONTEND_TITLE_AND_MENUS_CORE_H */
