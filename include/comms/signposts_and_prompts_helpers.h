#ifndef COMMS_SIGNPOSTS_AND_PROMPTS_HELPERS_H
#define COMMS_SIGNPOSTS_AND_PROMPTS_HELPERS_H

#include "common.h"

/* Comms state and gameplay mode constants. */
#define BH_COMMS_HELPER_STATE_NONE  0xFFFFU
#define BH_COMMS_GAME_STATE_1       1
#define BH_COMMS_GAME_STATE_6       6
#define BH_COMMS_NEWLINE            0x0A

/* Yes/no signpost prompt UI and controller thresholds. */
#define BH_SIGN_STICK_POS_THRESHOLD 0x1F
#define BH_SIGN_STICK_NEG_THRESHOLD (-0x1E)
#define BH_SIGN_PROMPT_ROW_Y        8
#define BH_SIGN_DIM_COLOR_RB        0x32
#define BH_SIGN_DIM_COLOR_G         0x5A
#define BH_INPUT_CONFIRM_MASK       0x8000

/* ASCII digit bounds for two-digit key number parsing. */
#define BH_ASCII_DIGIT_ZERO         0x30
#define BH_ASCII_DIGIT_END          0x3A
#define BH_DECIMAL_RADIX            10

/* LZ decompression bitstream and backref token parameters. */
#define BH_LZ_BITS_PER_WORD         32
#define BH_LZ_HIGH_BIT_MASK         0x80000000U
#define BH_LZ_DIST_MASK             0x0FFFU
#define BH_LZ_LEN_SHIFT             12
#define BH_LZ_MIN_MATCH_LEN         3

/* Rolling prompt text ring buffer and multibyte handling constants. */
#define BH_PROMPT_LINE_LEN          40
#define BH_PROMPT_RING_COUNT        8
#define BH_PROMPT_ID_NONE           (-1)
#define BH_CHAR_MULTIBYTE_FLAG      0x80U

/* Prompt alert SFX, table thresholds, and broken-index language remapping. */
#define BH_PROMPT_SFX_ALERT         0x17B
#define BH_PROMPT_ALERT_ID_1        1
#define BH_PROMPT_ALERT_ID_23       0x17
#define BH_PROMPT_ALERT_ID_24       0x18
#define BH_PROMPT_LOCALIZED_COUNT   0x19
#define BH_PROMPT_BROKEN_INDEX      0xD6
#define BH_PROMPT_REMAP_FRENCH      0xF0
#define BH_PROMPT_REMAP_GERMAN      0xF1

/* Language IDs stored in gBhConst_0029. */
typedef enum BhSignLangId {
    BH_SIGN_LANG_ENGLISH  = 0,
    BH_SIGN_LANG_FRENCH   = 1,
    BH_SIGN_LANG_GERMAN   = 2,
    BH_SIGN_LANG_JAPANESE = 3
} BhSignLangId;

/* Union for converting between u32/uintptr_t addresses and typed pointers without casts. */
typedef union BhCommsHelperAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCommsHelperAddrConv;

/* Header of a compressed comms/level data block (0x14 bytes). */
typedef struct BhLzBlockHeader {
    u32 slot_00;            /* 0x00: Format header word 0 */
    u32 slot_04;            /* 0x04: Format header word 1 */
    s32 uncompressed_size;  /* 0x08: Output byte count */
    s32 match_offset;       /* 0x0C: Byte offset to 16-bit backref token stream */
    s32 literal_offset;     /* 0x10: Byte offset to literal byte stream */
} BhLzBlockHeader;

/* Single line slot inside the 8-entry HUD prompt ring buffer (40 bytes). */
typedef struct BhPromptLineSlot {
    u8 text[BH_PROMPT_LINE_LEN]; /* 0x00: Null-terminated prompt string */
} BhPromptLineSlot;

/* Entry in the localized prompt pointer tables (8 bytes). */
typedef struct BhPromptTableEntry {
    u8 *text;               /* 0x00: Pointer to prompt string */
    u32 slot_04;            /* 0x04: Trailing table entry metadata word */
} BhPromptTableEntry;

#endif /* COMMS_SIGNPOSTS_AND_PROMPTS_HELPERS_H */
