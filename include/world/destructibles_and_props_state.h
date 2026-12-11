#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_STATE_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_STATE_H

#include "common.h"

/* Pool capacities and sentinel values for special-effects state initialization. */
#define BH_DESTRUCT_DYN_SLOT_COUNT      30
#define BH_DESTRUCT_PERM_SLOT_COUNT     22
#define BH_DESTRUCT_UNIT_POOL_COUNT     400
#define BH_DESTRUCT_GROUND_SLOT_COUNT   64
#define BH_DESTRUCT_SLOT_UNUSED         0xFAU
#define BH_DESTRUCT_UNIT_UNASSIGNED     0xFFU
#define BH_DESTRUCT_UNIT_LIST_EMPTY     (-6)
#define BH_DESTRUCT_SLOT_IDX_MASK       0xFF

/* Default ambient/tint RGB constants and color limits. */
#define BH_DESTRUCT_DEFAULT_FOG_GRAY    0x28U
#define BH_DESTRUCT_COLOR_MAX           0xFFU
#define BH_DESTRUCT_PALETTE_ROWS        4
#define BH_DESTRUCT_PALETTE_CHANNELS    3
#define BH_DESTRUCT_PALETTE_BYTES       (BH_DESTRUCT_PALETTE_ROWS * BH_DESTRUCT_PALETTE_CHANNELS)
#define BH_DESTRUCT_PALETTE_JITTER_MOD  120
#define BH_DESTRUCT_PALETTE_JITTER_BIAS 0x3C

/* Explosion, burst, puff, and damage-spark effect constants. */
#define BH_DESTRUCT_BURST_WAVE_ID       0xE8
#define BH_DESTRUCT_BURST_WAVE_POWER    10.0f
#define BH_DESTRUCT_BURST_SUB_POWER     0.6f
#define BH_DESTRUCT_FRAME_MASK_2BIT     3
#define BH_DESTRUCT_ERA_1               1
#define BH_DESTRUCT_ERA_2               2
#define BH_DESTRUCT_SPARK_INTENSITY_DIV 16
#define BH_DESTRUCT_SPARK_SCALE_MIN     1
#define BH_DESTRUCT_SPARK_SCALE_MAX     15
#define BH_DESTRUCT_SPARK_VEL_MOD       120
#define BH_DESTRUCT_SPARK_VEL_BIAS      0x3C
#define BH_DESTRUCT_SPARK_Y_VEL         0x7F
#define BH_DESTRUCT_SPARK_SIZE_BIAS     0x0F
#define BH_DESTRUCT_SPARK_LIFE_MOD      90
#define BH_DESTRUCT_SPARK_LIFE_BIAS     0x28
#define BH_DESTRUCT_PLAYER_Y_MOD        20
#define BH_DESTRUCT_PLAYER_Y_BIAS       0x1E
#define BH_DESTRUCT_PUFF_VEL_MOD        10
#define BH_DESTRUCT_PUFF_VEL_BIAS       0x14

/* Union for converting a 32-bit guest address in gBhState_0019 into a host pointer without casts. */
typedef union BhDestructAddrConv {
    uintptr_t addr;
    void *ptr;
} BhDestructAddrConv;

/* 3-byte RGB color triplet used by explosion palettes and era color tables. */
typedef struct BhDestructRgbColor {
    u8 r;
    u8 g;
    u8 b;
} BhDestructRgbColor;

/* 0x0C-byte dynamic or permanent effect slot header in gArenaWork_0364 / gArenaWork_0370. */
typedef struct BhDestructEffectSlot {
    u8 effect_type;    /* 0x00: Effect archetype ID (0xFA when unused) */
    u8 flags;          /* 0x01: Active/permanent flags */
    u16 reserved_02;   /* 0x02..0x03: Unused header halfword */
    u8 unit_count;     /* 0x04: Active units linked in this slot */
    u8 reserved_05;    /* 0x05: Alignment/header byte */
    s16 head_unit;     /* 0x06: First unit index (-6 when empty) */
    s16 tail_unit;     /* 0x08: Last unit index (-6 when empty) */
    s16 anchor_unit;   /* 0x0A: Anchor/emitter unit index */
} BhDestructEffectSlot;

/* 0x1C-byte shared effect unit record in gArenaWork_0024. */
typedef struct BhDestructEffectUnit {
    u8 flags;          /* 0x00: Bit 0 = active */
    u8 effect_id;      /* 0x01: Owning effect slot index (0xFF when unassigned) */
    u8 data_02[0x1A];  /* 0x02..0x1B: Scale, links, and effect payload */
} BhDestructEffectUnit;

/* 0x18-byte ground/scorch mark pool entry in gArenaWork_0340. */
typedef struct BhDestructGroundEntry {
    s16 state;         /* 0x00: Entry state (0 = inactive) */
    s16 timer;         /* 0x02: Remaining lifetime ticks */
    u8 data_04[0x14];  /* 0x04..0x17: Entry coordinates and metadata */
} BhDestructGroundEntry;

/* Leading world position of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhDestructPlayerEntity {
    s16 pos_x;         /* 0x00: World X coordinate */
    s16 pos_y;         /* 0x02: World Y coordinate */
    s16 pos_z;         /* 0x04: World Z coordinate */
} BhDestructPlayerEntity;

/* Static initializer entry pairing a permanent effect slot index with its archetype ID. */
typedef struct BhDestructPermSlotInit {
    s8 effect_type;
    s32 slot_idx;
} BhDestructPermSlotInit;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_STATE_H */
