#ifndef COMMS_MESSAGES_H
#define COMMS_MESSAGES_H

#include "common.h"

/* Dialogue message formatting, audio ducking, portrait DMA loading, and box rendering constants. */
#define BH_MSG_CHANNEL_COUNT        2
#define BH_MSG_OFFSET_NONE          0xFFFFU
#define BH_MSG_PORTRAIT_NONE        0xFFU
#define BH_MSG_WORD_BUF_SIZE        32

/* Font table ASCII base index (0x130 * sizeof(BhFontGlyphMetric) = 0x260). */
#define BH_FONT_ASCII_BASE          0x130
#define BH_FONT_GLYPH_MIN           0x20
#define BH_FONT_GLYPH_MAX           0x80

/* Portrait DMA stride and buffer sizes. */
#define BH_MSG_PORTRAIT_STRIDE      0x1600U
#define BH_MSG_PORTRAIT_TEX_BYTES   0x1400U
#define BH_MSG_PORTRAIT_TLUT_BYTES  0x0200U
#define BH_MSG_PORTRAIT_ADDR_MASK   0x00FFFFFFU

/* Dialogue box timing, layout, and controller masks. */
#define BH_MSG_BOX_READY_HEIGHT     0x18U
#define BH_MSG_BTN_ADVANCE_MASK     0xC000
#define BH_MSG_BTN_CLOSE_MASK       0x0020
#define BH_MSG_AUTO_ADVANCE_PERIOD  150
#define BH_MSG_AUTO_ADVANCE_PHASE   0x81
#define BH_MSG_BLINK_PERIOD         90
#define BH_MSG_BLINK_START          0x15
#define BH_MSG_BLINK_END            0x19
#define BH_MSG_MOUTH_STEP_MOD       10U
#define BH_MSG_MOUTH_OPEN_TICKS     5
#define BH_MSG_MOUTH_LCG_MUL        0x41C64E6DU
#define BH_MSG_MOUTH_LCG_INC        0x3039U
#define BH_MSG_SCROLL_STEP          0xFA0U

/* Control bytes embedded in dialogue message strings. */
typedef enum BhMsgControlChar {
    BH_MSG_CHAR_NULL       = 0x00,
    BH_MSG_CHAR_NEWLINE    = 0x0A,
    BH_MSG_CHAR_SPACE      = 0x20,
    BH_MSG_CHAR_WAYPOINT   = 0x24,
    BH_MSG_CHAR_MAIL       = 0x25,
    BH_MSG_CHAR_RADIO      = 0x26,
    BH_MSG_CHAR_LINE_BREAK = 0x3B,
    BH_MSG_CHAR_PAGE_END   = 0x40,
    BH_MSG_CHAR_COLOR_CODE = 0x5E
} BhMsgControlChar;

/* Language IDs stored in gBhConst_0029. */
typedef enum BhMsgLanguage {
    BH_MSG_LANG_ENGLISH = 0,
    BH_MSG_LANG_FRENCH  = 1,
    BH_MSG_LANG_GERMAN  = 2
} BhMsgLanguage;

/* Mouth animation frame states used during dialogue playback. */
typedef enum BhMsgMouthFrame {
    BH_MSG_MOUTH_CLOSED = 0,
    BH_MSG_MOUTH_OPEN_1 = 1,
    BH_MSG_MOUTH_OPEN_2 = 2
} BhMsgMouthFrame;

/* Per-character glyph metric entry in the shared font table (2 bytes). */
typedef struct BhFontGlyphMetric {
    s8 y_offset;                /* 0x00: Vertical draw offset */
    s8 advance_width;           /* 0x01: Horizontal advance width in pixels */
} BhFontGlyphMetric;

/* Sequence channel fade header prefix (matches audio fade block layout). */
typedef struct BhMsgSeqChannelFade {
    s8 active[BH_MSG_CHANNEL_COUNT]; /* 0x00: Nonzero while channel fade is active */
    s8 slot_02[2];                   /* 0x02: Trailing halfword alignment bytes */
} BhMsgSeqChannelFade;

/* Global audio ducking state block (0x1C bytes). */
typedef struct BhMsgGlobalAudioFade {
    s8 active;                  /* 0x00: Active fade flag */
    s8 slot_01[3];              /* 0x01: Alignment bytes */
    f32 timer;                  /* 0x04: Fade elapsed timer */
    f32 duration;               /* 0x08: Fade total duration */
    f32 end_level;              /* 0x0C: Target volume scale */
    f32 delta_level;            /* 0x10: Per-step volume delta */
    f32 sfx_master_scale;       /* 0x14: SFX master scale factor */
    f32 seq_master_scale;       /* 0x18: Sequence master scale factor */
} BhMsgGlobalAudioFade;

/* Sequence master scale configuration table (header + per-mode float scales). */
typedef struct BhMsgSeqScaleTable {
    u32 header_00[4];           /* 0x00..0x0F: Sequence configuration header words */
    f32 mode_scales[4];         /* 0x10..0x1F: Per-mode sequence master volume scales */
} BhMsgSeqScaleTable;

/* Raw 64-bit RSP/RDP display list command pair. */
typedef struct BhMsgGfxCmd {
    u32 w0;                     /* 0x00: Upper 32-bit GBI command word */
    u32 w1;                     /* 0x04: Lower 32-bit GBI data/address word */
} BhMsgGfxCmd;

/* Unions for converting u32 globals, pointers, and const strings without pointer casts. */
typedef union BhMsgAddrConv {
    uintptr_t addr;
    void *ptr;
} BhMsgAddrConv;

typedef union BhMsgConstStrConv {
    const char *cstr;
    s32 *msg_ptr;
} BhMsgConstStrConv;

/* Typed function-pointer adapters for shared declarations with incomplete signatures. */
typedef s32 (*BhMsgChannelMetricFn)(s8 channel);
typedef void (*BhMsgSeqSetVolFn)(void *seq_player, s16 volume);
typedef void (*BhMsgSubmitDmaFn)(void *ram_dst, u32 rom_src, u32 size);
typedef void (*BhMsgFormatTextFn)(const char *fmt, ...);

#endif /* COMMS_MESSAGES_H */
