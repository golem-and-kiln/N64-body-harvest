#ifndef COMMS_SIGNPOSTS_AND_PROMPTS_OPS_H
#define COMMS_SIGNPOSTS_AND_PROMPTS_OPS_H

#include "common.h"

/* Localized prompt table bounds and rolling HUD prompt ring buffer constants. */
#define BH_OPS_PROMPT_LOCALIZED_COUNT 0x19
#define BH_OPS_PROMPT_LINE_LEN        40
#define BH_OPS_PROMPT_RING_COUNT      8

/* HUD banner color presets selected by gBhState_0004. */
#define BH_OPS_BANNER_COLOR_MODE_ALT  1
#define BH_OPS_BANNER_ALT_R           0x78
#define BH_OPS_BANNER_ALT_G           0xC8
#define BH_OPS_BANNER_ALT_B           0x1E
#define BH_OPS_BANNER_DEF_R           0x1E
#define BH_OPS_BANNER_DEF_G           0x8C
#define BH_OPS_BANNER_DEF_B           0xF0
#define BH_OPS_BANNER_POS_X           0x80

/* Rolling prompt queue timing, slide animation, and text window layout. */
#define BH_OPS_PROMPT_MIN_WAIT_TICKS  9
#define BH_OPS_PROMPT_MAX_WAIT_TICKS  0x12
#define BH_OPS_PROMPT_PRE_ROLL_TICKS  8
#define BH_OPS_PROMPT_WIDTH_BIAS      0x50
#define BH_OPS_PROMPT_WIDTH_DIVISOR   3
#define BH_OPS_PROMPT_BASE_TICKS      0x10
#define BH_OPS_PROMPT_SLIDE_STEP      3
#define BH_OPS_PROMPT_FIXED_SHIFT     4
#define BH_OPS_PROMPT_POS_Y           0x4E
#define BH_OPS_PROMPT_COL_X           0x18
#define BH_OPS_PROMPT_ROW_Y           7
#define BH_OPS_PROMPT_WINDOW_LEFT     0x78
#define BH_OPS_PROMPT_WINDOW_TOP      0xB8
#define BH_OPS_PROMPT_WINDOW_RIGHT    0xBE
#define BH_OPS_PROMPT_WINDOW_BOTTOM   0xCC
#define BH_OPS_PROMPT_TEXT_RGBA       0xFF
#define BH_OPS_PROMPT_RESET_RGB       0xE6
#define BH_OPS_PROMPT_RESET_ALPHA     0xFF

/* Language IDs stored in gBhConst_0029. */
typedef enum BhOpsLangId {
    BH_OPS_LANG_ENGLISH = 0,
    BH_OPS_LANG_FRENCH  = 1,
    BH_OPS_LANG_GERMAN  = 2
} BhOpsLangId;

/* Entry in the localized prompt pointer tables (8 bytes). */
typedef struct BhOpsPromptTableEntry {
    u8 *text;       /* 0x00: Pointer to prompt string */
    u32 slot_04;    /* 0x04: Trailing table entry metadata word */
} BhOpsPromptTableEntry;

/* Single line slot inside the 8-entry HUD prompt ring buffer (40 bytes). */
typedef struct BhOpsPromptLineSlot {
    u8 text[BH_OPS_PROMPT_LINE_LEN]; /* 0x00: Null-terminated prompt string */
} BhOpsPromptLineSlot;

/* Horizontal slide state for active and outgoing rolling prompt lines (4 bytes). */
typedef struct BhOpsPromptScrollState {
    u16 slide_x;    /* 0x00: Active prompt horizontal slide offset (steps of -3) */
    u16 prev_slot;  /* 0x02: Ring slot index of the outgoing prompt line */
} BhOpsPromptScrollState;

/* Variadic adapter for calling Render_Routine_057 with arbitrary format arguments. */
typedef void (*BhOpsFormatTextFn)(const char *fmt, ...);

#endif /* COMMS_SIGNPOSTS_AND_PROMPTS_OPS_H */
