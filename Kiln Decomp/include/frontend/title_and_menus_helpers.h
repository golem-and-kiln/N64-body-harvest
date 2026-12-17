#ifndef FRONTEND_TITLE_AND_MENUS_HELPERS_H
#define FRONTEND_TITLE_AND_MENUS_HELPERS_H

#include "common.h"

/* Screen, timing, and display list constants for frontend helper screens. */
#define BH_FE_HELPERS_SCREEN_W           320
#define BH_FE_HELPERS_SCREEN_H           240
#define BH_FE_HELPERS_ERA_COUNT          6
#define BH_FE_HELPERS_ERA_FINAL_IDX      4
#define BH_FE_HELPERS_MTX_SIZE_BYTES     0x40
#define BH_FE_HELPERS_PHYS_ADDR_MASK     0x1FFFFFFFU
#define BH_FE_HELPERS_TRIG_SCALE         32768.0
#define BH_FE_HELPERS_MS_PER_SEC         1000U
#define BH_FE_HELPERS_SEC_PER_MIN        60U

/* Controller masks and analog deadzone thresholds. */
#define BH_FE_HELPERS_BTN_START          0x1000
#define BH_FE_HELPERS_BTN_CANCEL         0x4000
#define BH_FE_HELPERS_BTN_ACCEPT         0x9000
#define BH_FE_HELPERS_STICK_LEFT_THRESH  (-10)
#define BH_FE_HELPERS_STICK_RIGHT_THRESH 11

/* Audio SFX IDs. */
#define BH_FE_HELPERS_SFX_CONFIRM        0xC8

/* Timing and animation thresholds across helper screens. */
#define BH_FE_HELPERS_CLEAR_PULSE_MOD    64
#define BH_FE_HELPERS_LEGAL_HOLD_FRAMES  0x78
#define BH_FE_HELPERS_LOGO_HOLD_FRAMES   0x64
#define BH_FE_HELPERS_CREDITS_SCAN_LEN   0x400U
#define BH_FE_HELPERS_CREDITS_MAX_LINES  100
#define BH_FE_HELPERS_CREDITS_LINE_BUF   58
#define BH_FE_HELPERS_CREDITS_FADE_INIT  0x4FU
#define BH_FE_HELPERS_CREDITS_START_ROW  4
#define BH_FE_HELPERS_CREDITS_END_ROW    0x23
#define BH_FE_HELPERS_CREDITS_SCROLL_MAX 0x59
#define BH_FE_HELPERS_CREDITS_END_TICKS  0x12C
#define BH_FE_HELPERS_DEV_END_TICKS      0x190
#define BH_FE_HELPERS_FADE_ALPHA_WINDOW  20
#define BH_FE_HELPERS_ENDING_FADE_IN     10
#define BH_FE_HELPERS_ENDING_SKIP_TICK   0x258
#define BH_FE_HELPERS_ENDING_MAX_TICK    0x7D0

/* Pause menu window IDs and timing thresholds (Fe_Task_073). */
#define BH_FE_HELPERS_PAUSE_MODE         4
#define BH_FE_HELPERS_PAUSE_WIN_BASE     0x40
#define BH_FE_HELPERS_PAUSE_WIN_OPT0     0x40
#define BH_FE_HELPERS_PAUSE_WIN_OPT1     0x41
#define BH_FE_HELPERS_PAUSE_WIN_OPT2     0x42
#define BH_FE_HELPERS_PAUSE_WIN_OPT3     0x43
#define BH_FE_HELPERS_PAUSE_WIN_OPT4     0x44
#define BH_FE_HELPERS_PAUSE_WIN_OPT5     0x45
#define BH_FE_HELPERS_PAUSE_WIN_QUIT     0x46
#define BH_FE_HELPERS_PAUSE_TITLE_WIN    0x3F
#define BH_FE_HELPERS_PAUSE_TITLE_COUNT  7
#define BH_FE_HELPERS_PAUSE_SEL_OFFSET   0x42
#define BH_FE_HELPERS_PAUSE_SEL_QUIT     1
#define BH_FE_HELPERS_PAUSE_SEL_CANCEL   2
#define BH_FE_HELPERS_PAUSE_SEL_ALT      3
#define BH_FE_HELPERS_PAUSE_INIT_FOCUS   0x44
#define BH_FE_HELPERS_PAUSE_READY_TICKS  0x41U
#define BH_FE_HELPERS_PAUSE_INPUT_TICKS  0x81U
#define BH_FE_HELPERS_PAUSE_FADE_TICKS   0x55U
#define BH_FE_HELPERS_PAUSE_MAX_TICKS    0x3E8U
#define BH_FE_HELPERS_PAUSE_EXIT_SHORT   0x10
#define BH_FE_HELPERS_PAUSE_EXIT_QUIT    0x50
#define BH_FE_HELPERS_PAUSE_NONE         (-1)

/* Frontend state ID written on mission complete summary. */
#define BH_FE_HELPERS_STATE_ENDING_FLAG  5
#define BH_FE_HELPERS_MENU_STATE_SPLASH  0x15

/* Background mode IDs passed to Fe_Task_055. */
typedef enum BhFeHelpersBgMode {
    BH_FE_HELPERS_BG_STANDARD    = 0,
    BH_FE_HELPERS_BG_SOLID_BLACK = 1
} BhFeHelpersBgMode;

/* Language selector IDs stored in gBhConst_0029. */
typedef enum BhFeHelpersLanguage {
    BH_FE_HELPERS_LANG_ENGLISH = 0,
    BH_FE_HELPERS_LANG_FRENCH  = 1,
    BH_FE_HELPERS_LANG_GERMAN  = 2
} BhFeHelpersLanguage;

/* 3D title emblem animation phases stored in gFeData_0200. */
typedef enum BhFeTitleEmblemPhase {
    BH_FE_EMBLEM_PHASE_GROW    = 5,
    BH_FE_EMBLEM_PHASE_HOLD    = 6,
    BH_FE_EMBLEM_PHASE_SPIN_IN = 7,
    BH_FE_EMBLEM_PHASE_ZOOM_IN = 8,
    BH_FE_EMBLEM_PHASE_TURN    = 9,
    BH_FE_EMBLEM_PHASE_IDLE    = 10,
    BH_FE_EMBLEM_PHASE_DONE    = 11
} BhFeTitleEmblemPhase;

/* Pause menu return codes produced by Fe_Task_073. */
typedef enum BhFePauseOutcome {
    BH_FE_PAUSE_RESUME  = 0,
    BH_FE_PAUSE_QUIT    = 1,
    BH_FE_PAUSE_RESTART = 2
} BhFePauseOutcome;

/* RSP/RDP display list command opcodes used in frontend helper screens. */
#define BH_FE_HELPERS_GFX_DL               0x06000000U
#define BH_FE_HELPERS_GFX_MTX_MODEL_LOAD   0x01000040U
#define BH_FE_HELPERS_GFX_MTX_MV_LOAD      0x01010040U
#define BH_FE_HELPERS_GFX_MTX_PROJ_LOAD    0x01020040U
#define BH_FE_HELPERS_GFX_MTX_LOOKAT_LOAD  0x01030040U
#define BH_FE_HELPERS_GFX_MTX_MODEL_PUSH   0x01040040U
#define BH_FE_HELPERS_GFX_MOVEMEM_LIGHT_0  0x03860010U
#define BH_FE_HELPERS_GFX_MOVEMEM_LIGHT_1  0x03880010U
#define BH_FE_HELPERS_GFX_CLEAR_GEOM       0xB6000000U
#define BH_FE_HELPERS_GFX_SET_GEOM         0xB7000000U
#define BH_FE_HELPERS_GFX_ENDDL            0xB8000000U
#define BH_FE_HELPERS_GFX_SETOTHERMODE_L_0 0xB9000002U
#define BH_FE_HELPERS_GFX_SETOTHERMODE_L_M 0xB900031DU
#define BH_FE_HELPERS_GFX_SETOTHERMODE_H_6 0xBA000602U
#define BH_FE_HELPERS_GFX_SETOTHERMODE_H_C 0xBA000C02U
#define BH_FE_HELPERS_GFX_SETOTHERMODE_H_E 0xBA000E02U
#define BH_FE_HELPERS_GFX_SETOTHERMODE_H_13 0xBA001301U
#define BH_FE_HELPERS_GFX_SETOTHERMODE_H_14 0xBA001402U
#define BH_FE_HELPERS_GFX_SET_TEXTURE      0xBB000000U
#define BH_FE_HELPERS_GFX_SP_MOVEWORD_0    0xBC000002U
#define BH_FE_HELPERS_GFX_SP_MOVEWORD_1    0xBC000404U
#define BH_FE_HELPERS_GFX_SP_MOVEWORD_2    0xBC000C04U
#define BH_FE_HELPERS_GFX_SP_MOVEWORD_3    0xBC001404U
#define BH_FE_HELPERS_GFX_SP_MOVEWORD_4    0xBC001C04U
#define BH_FE_HELPERS_GFX_SP_PERSPNORM     0xBC00000EU
#define BH_FE_HELPERS_GFX_POPMTX           0xBD000000U
#define BH_FE_HELPERS_GFX_RDPPIPESYNC      0xE7000000U
#define BH_FE_HELPERS_GFX_RDPFULLSYNC      0xE9000000U
#define BH_FE_HELPERS_GFX_SETCOMBINE_HI    0xFCFFFFFFU
#define BH_FE_HELPERS_GFX_SETCOMBINE_LIT   0xFFFE793CU
#define BH_FE_HELPERS_GFX_SETCOMBINE_PAUSE 0xFFFCF279U
#define BH_FE_HELPERS_NUMLIGHTS_1          0x80000040U
#define BH_FE_HELPERS_TEXTURE_DEFAULT      0x80008000U

/* Cast-free union for converting 32-bit guest addresses and pointers. */
typedef union BhFeHelpersValConv {
    void *ptr;
    uintptr_t addr;
    u32 u32_val;
} BhFeHelpersValConv;

/* Typed bridge for ABI-adapted libultra and variadic text routines. */
typedef union BhFeHelpersFnBridge {
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*sdk_persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*raw_render_fn)(u8 *fmt, void *va0, s32 va1, void *va2);
    void (*fmt_text_fn)(const char *fmt, ...);
} BhFeHelpersFnBridge;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeHelpersGfxCmd {
    u32 word0;
    u32 word1;
} BhFeHelpersGfxCmd;

/* 6-byte controller state entry matching N64 OSContPad at gBhState_0025. */
typedef struct BhFeHelpersControllerState {
    u16 button;      /* 0x00: Active button mask */
    s8 stick_x;      /* 0x02: Horizontal analog stick deflection */
    s8 stick_y;      /* 0x03: Vertical analog stick deflection */
    u8 err_no;       /* 0x04: Controller status error byte */
    u8 status_byte;  /* 0x05: Connection status byte */
} BhFeHelpersControllerState;

/* Per-era completion summary stored at gBhState_0207 (8 bytes per era). */
typedef struct BhFeHelpersEraSummary {
    s32 score;          /* 0x00: Era score snapshot */
    u16 time;           /* 0x04: Elapsed era time in frames/ticks */
    u16 people_saved;   /* 0x06: Saved humans count */
} BhFeHelpersEraSummary;

/* Minimal view of player run stats block referenced by gBhState_0214. */
typedef struct BhFeHelpersPlayerStats {
    u32 header_words[12]; /* 0x00..0x2F: Preceding player runtime fields */
    s32 score;            /* 0x30: Active run score */
} BhFeHelpersPlayerStats;

#endif /* FRONTEND_TITLE_AND_MENUS_HELPERS_H */
