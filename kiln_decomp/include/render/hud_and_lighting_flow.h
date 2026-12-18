#ifndef RENDER_HUD_AND_LIGHTING_FLOW_H
#define RENDER_HUD_AND_LIGHTING_FLOW_H

#include "common.h"

/* Group effect list sentinels, slot indices, and durations. */
#define BH_HLF_UNIT_INVALID          (-3)
#define BH_HLF_FX_SLOT_NONE          0xFB
#define BH_HLF_DURATION_RING         0x3C
#define BH_HLF_DURATION_INDEFINITE   0x7FFF
#define BH_HLF_BYTE_MASK             0xFFU

/* Group data slot indices passed to HudAnd_135. */
#define BH_HLF_SLOT_RING_HANDLE      0
#define BH_HLF_SLOT_GLOW_HANDLE      1
#define BH_HLF_SLOT_POS_X            0
#define BH_HLF_SLOT_POS_Y            1
#define BH_HLF_SLOT_POS_Z            2
#define BH_HLF_SLOT_BOLT_PASSES      3
#define BH_HLF_SLOT_ARC_LINK         4

/* Ring / glow burst parameters (HudAnd_145). */
#define BH_HLF_RING_GLOW_RADIUS      0x32U
#define BH_HLF_RING_GLOW_R           0xE5U
#define BH_HLF_RING_GLOW_G           0x96U
#define BH_HLF_RING_GLOW_B           0x63U

/* Lightning arc ray parameters (HudAnd_148). */
#define BH_HLF_ARC_RAY_LENGTH        400.0
#define BH_HLF_ARC_SEG_PARAM         1

/* Timed sparkle / ember burst parameters (HudAnd_150). */
#define BH_HLF_SPARKLE_Y_OFFSET      0x50
#define BH_HLF_SPARKLE_RATE_MUL      3
#define BH_HLF_SPARK_MOD_INTERVAL    3
#define BH_HLF_SPARK_PHASE_THRESH    0x0A
#define BH_HLF_SPARK_Y_OFFSET        0x3C
#define BH_HLF_SPARK_DIR_X           0
#define BH_HLF_SPARK_DIR_Y           0x0A
#define BH_HLF_SPARK_DIR_Z           0
#define BH_HLF_SPARK_EARLY_LIFE      0x3CU
#define BH_HLF_SPARK_EARLY_ALPHA     0xFFU
#define BH_HLF_SPARK_EARLY_PARAM8    0x28U
#define BH_HLF_SPARK_EARLY_COUNT     0x1EU
#define BH_HLF_SPARK_LATE_LIFE       0x28U
#define BH_HLF_SPARK_LATE_ALPHA      0xFFU
#define BH_HLF_SPARK_LATE_PARAM8     1U
#define BH_HLF_SPARK_LATE_COUNT      0x14U
#define BH_HLF_SPARK_COLOR_R         0xC8U
#define BH_HLF_SPARK_COLOR_G         0xC8U
#define BH_HLF_SPARK_COLOR_B         0xFFU

/* Union for converting a 32-bit guest virtual address into a host pointer without casts. */
typedef union BhHudFlowAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHudFlowAddrConv;

/* Function-pointer adapter for HudAnd_134 whose shared prototype has an empty parameter list. */
typedef union BhHudFlowFnBridge {
    void (*void_fn)(void);
    s16 (*create_group_fn)(void (*callback)(s16, s16), s16 duration, s16 pos_x, s16 pos_y, s16 pos_z);
} BhHudFlowFnBridge;

/* Leading world position of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhHudFlowEntityPos {
    s16 pos_x; /* 0x00: World X coordinate */
    s16 pos_y; /* 0x02: World Y coordinate */
    s16 pos_z; /* 0x04: World Z coordinate */
} BhHudFlowEntityPos;

/* 0x14-byte group-controller payload at offset 0x08 of BhHudFlowUnit. */
typedef struct BhHudFlowCtrlPayload {
    u32 callback_addr; /* 0x00: Guest address of per-tick group update callback (unit +0x08) */
    s16 timer;         /* 0x04: Remaining lifetime ticks (unit +0x0C, gArenaWork_0404) */
    s16 pos_x;         /* 0x06: Controller world X coordinate (unit +0x0E) */
    s16 pos_y;         /* 0x08: Controller world Y coordinate (unit +0x10) */
    s16 pos_z;         /* 0x0A: Controller world Z coordinate (unit +0x12) */
    u8 data_0C[8];     /* 0x0C..0x13: Trailing controller payload bytes */
} BhHudFlowCtrlPayload;

/* 0x14-byte position-trail data payload at offset 0x08 of BhHudFlowUnit (HudAnd_146 / HudAnd_147). */
typedef struct BhHudFlowTrailPayload {
    s16 prev_x;    /* 0x00: Previous world X coordinate */
    s16 prev_y;    /* 0x02: Previous world Y coordinate */
    s16 prev_z;    /* 0x04: Previous world Z coordinate */
    u8 data_06[6]; /* 0x06..0x0B: Intermediate payload bytes */
    u8 style;      /* 0x0C: Trail segment style byte set via HudAnd_136 (unit +0x14) */
    u8 data_0D[7]; /* 0x0D..0x13: Trailing payload bytes */
} BhHudFlowTrailPayload;

/* 0x14-byte lightning-arc data payload at offset 0x08 of BhHudFlowUnit (HudAnd_148 / HudAnd_149). */
typedef struct BhHudFlowArcPayload {
    s16 prev_x;         /* 0x00: Previous world X coordinate */
    s16 prev_y;         /* 0x02: Previous world Y coordinate */
    s16 prev_z;         /* 0x04: Previous world Z coordinate */
    u8 bolt_passes_hi;  /* 0x06: Upper byte of slot 3 halfword */
    u8 bolt_passes;     /* 0x07: Lower byte of slot 3 halfword (bolt pass count, unit +0x0F) */
    s16 reserved_slot4; /* 0x08: Slot 4 handle initialized to BH_HLF_UNIT_INVALID */
    u8 data_0A[10];     /* 0x0A..0x13: Trailing payload bytes */
} BhHudFlowArcPayload;

/* 0x14-byte player-sparkle data payload at offset 0x08 of BhHudFlowUnit (HudAnd_150). */
typedef struct BhHudFlowSparklePayload {
    s16 sprite_slot; /* 0x00: Sprite slot handle stored via HudAnd_135 (0xFB when none) */
    u8 data_02[18];  /* 0x02..0x13: Trailing payload bytes */
} BhHudFlowSparklePayload;

/* 0x14-byte overlay union for group effect unit payloads at offset 0x08. */
typedef union BhHudFlowPayload {
    BhHudFlowCtrlPayload ctrl;
    BhHudFlowTrailPayload trail;
    BhHudFlowArcPayload arc;
    BhHudFlowSparklePayload sparkle;
} BhHudFlowPayload;

/* 0x1C-byte shared effect unit slot in gArenaWork_0024. */
typedef struct BhHudFlowUnit {
    u8 flags;                 /* 0x00: Allocation and state flags */
    u8 effect_id;             /* 0x01: Owning effect slot index */
    s16 scale;                /* 0x02: Unit scale */
    s16 next_unit;            /* 0x04: Next unit index in linked list */
    s16 prev_unit;            /* 0x06: Previous unit index in linked list */
    BhHudFlowPayload payload; /* 0x08..0x1B: Group controller or data payload */
} BhHudFlowUnit;

#endif /* RENDER_HUD_AND_LIGHTING_FLOW_H */
