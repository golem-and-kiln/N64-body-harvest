#ifndef COMMS_SIGNPOSTS_AND_PROMPTS_CORE_H
#define COMMS_SIGNPOSTS_AND_PROMPTS_CORE_H

#include "common.h"

/* Comms dialogue box geometry and animation constants. */
#define BH_COMMS_BOX_OPEN_HEIGHT     0x18
#define BH_COMMS_BOX_STEP            4
#define BH_COMMS_OPEN_DELAY_FRAMES   10
#define BH_COMMS_ACTIVE_HUD_MODE     9
#define BH_COMMS_OPEN_SFX_ID         0x156
#define BH_COMMS_ALT_MSG_BASE        0xCDU
#define BH_COMMS_MAIL_MAX_ID         0x26U
#define BH_COMMS_MSG_NONE            (-1)
#define BH_COMMS_STATE_NONE          0xFFFFU

/* Special control prefix bytes at the start of dialogue strings. */
typedef enum BhCommsCmdPrefix {
    BH_COMMS_CMD_WAYPOINT = '$',
    BH_COMMS_CMD_MAIL     = '%',
    BH_COMMS_CMD_RADIO    = '&',
    BH_COMMS_CMD_PROMPT   = '^'
} BhCommsCmdPrefix;

/* Portrait IDs that load textures from the dynamic portrait buffer. */
typedef enum BhCommsPortraitId {
    BH_PORTRAIT_DYNAMIC_0 = 0x00,
    BH_PORTRAIT_DAISY_0   = 0x33,
    BH_PORTRAIT_DAISY_1   = 0x34,
    BH_PORTRAIT_DAISY_2   = 0x35,
    BH_PORTRAIT_DAISY_3   = 0x36
} BhCommsPortraitId;

/* Mouth animation frame modes passed to Comms_Routine_028. */
typedef enum BhCommsMouthFrame {
    BH_MOUTH_CLOSED = 0,
    BH_MOUTH_OPEN_1 = 1,
    BH_MOUTH_OPEN_2 = 2
} BhCommsMouthFrame;

/* Portrait texture stride and mail icon sprite dimensions. */
#define BH_PORTRAIT_TEX_STRIDE       0x1600U
#define BH_PORTRAIT_TLUT_OFFSET      0x1400U
#define BH_PORTRAIT_HALF_OFFSET      0x0800U
#define BH_MAIL_ICON_FRAME_COUNT     6
#define BH_MAIL_ICON_FRAME_BYTES     0x240U
#define BH_PHYS_ADDR_MASK            0x1FFFFFFFU

/* Raw 64-bit RSP/RDP display list command pair. */
typedef struct SignpostsAndPromptsBhGfxCmd {
    u32 w0;                     /* 0x00: Upper 32-bit GBI command word */
    u32 w1;                     /* 0x04: Lower 32-bit GBI data/address word */
} SignpostsAndPromptsBhGfxCmd;

/* Per-portrait facial overlay and mouth sprite offsets (8 bytes). */
typedef struct BhPortraitOverlayInfo {
    u16 overlay_x;              /* 0x00: X offset for 32x16 eye/visor overlay (0 = unused) */
    u16 overlay_y;              /* 0x02: Y offset for 32x16 eye/visor overlay (0 = unused) */
    u16 mouth_x;                /* 0x04: X offset for 16x16 animated mouth overlay (0 = unused) */
    u16 mouth_y;                /* 0x06: Y offset for 16x16 animated mouth overlay (0 = unused) */
} BhPortraitOverlayInfo;

/* Union for converting between u32/uintptr_t addresses and typed pointers without casts. */
typedef union BhCommsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCommsAddrConv;

#endif /* COMMS_SIGNPOSTS_AND_PROMPTS_CORE_H */
