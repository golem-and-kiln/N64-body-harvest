#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_HANDLERS_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_HANDLERS_H

#include "common.h"

/* Effect unit pool and dynamic/permanent effect slot limits. */
#define BH_EFFECT_UNIT_CAPACITY          0x190
#define BH_EFFECT_DYN_SLOT_COUNT         0x1E
#define BH_EFFECT_UNIT_INVALID           (-3)
#define BH_EFFECT_SLOT_NONE              0xFBU
#define BH_EFFECT_TYPE_UNUSED            0xFAU
#define BH_EFFECT_TYPE_SMOKE_TRAIL       0U
#define BH_EFFECT_UNIT_ID_UNASSIGNED     0xFFU

/* Doubly-linked list sentinels for effect unit chains. */
#define BH_EFFECT_NODE_HEAD_SENTINEL     (-4)
#define BH_EFFECT_NODE_TAIL_SENTINEL     (-5)
#define BH_EFFECT_LIST_EMPTY             (-6)

/* Effect unit and slot flags. */
#define BH_EFFECT_UNIT_FLAG_ACTIVE       0x01U
#define BH_EFFECT_SLOT_FLAG_ACTIVE       0x01U
#define BH_EFFECT_SLOT_FLAG_MIDPOINT     0x02U

/* Particle budget throttling thresholds based on gArenaWork_0410. */
#define BH_EFFECT_LOAD_MEDIUM            1U
#define BH_EFFECT_LOAD_HIGH              2U
#define BH_EFFECT_THROTTLE_MOD           9
#define BH_EFFECT_THROTTLE_MEDIUM_CUTOFF 6
#define BH_EFFECT_THROTTLE_HIGH_CUTOFF   3

/* Smoke puff spawning, update, and rendering constants. */
#define BH_SMOKE_ALPHA_KILL_THRESHOLD    0x14U
#define BH_SMOKE_ALPHA_INIT              0xFFU
#define BH_SMOKE_GRAY_RGB                0xF5U
#define BH_SMOKE_GRAY_LIFE_BASE          0x10
#define BH_SMOKE_GRAY_LIFE_MOD           12
#define BH_SMOKE_GRAY_XZ_MOD             13
#define BH_SMOKE_GRAY_XZ_BIAS            6
#define BH_SMOKE_GRAY_Y_MOD              19
#define BH_SMOKE_GRAY_Y_BIAS             9
#define BH_SMOKE_FIRE_LIFE_BASE          0x14
#define BH_SMOKE_FIRE_LIFE_MOD           20
#define BH_SMOKE_FIRE_XYZ_MOD            20
#define BH_SMOKE_FIRE_XYZ_BIAS           10
#define BH_SMOKE_FIRE_RGB_BASE           0x82
#define BH_SMOKE_FIRE_RGB_MOD            100
#define BH_SMOKE_WAVE_KIND_GRAY          4
#define BH_SMOKE_WAVE_KIND_FIRE          5

#define BH_SMOKE_FIRE_Y_MOD              3
#define BH_SMOKE_FIRE_Y_STEP             3
#define BH_SMOKE_FIRE_ALPHA_STEP         0x0FU
#define BH_SMOKE_FIRE_SCALE_MOD          2
#define BH_SMOKE_FIRE_SCALE_STEP         2
#define BH_SMOKE_GRAY_RGB_STEP           6U
#define BH_SMOKE_GRAY_ALPHA_STEP         0x19U
#define BH_SMOKE_GRAY_SCALE_MOD          5
#define BH_SMOKE_GRAY_SCALE_STEP         5

/* Smoke trail RDP/RSP display list constants for PlayerControl_084. */
#define BH_SMOKE_TILE_DIM                0x20U
#define BH_SMOKE_K0_PHYS_MASK            0x1FFFFFFFU
#define BH_SMOKE_VTX_COUNT_STEP          4
#define BH_SMOKE_MIDPOINT_WEIGHT         0.5
#define BH_SMOKE_GFX_PIPE_SYNC           0xE7000000U
#define BH_SMOKE_GFX_LOAD_SYNC           0xE6000000U
#define BH_SMOKE_GFX_SET_COMBINE_GRAY_0  0xFC121824U
#define BH_SMOKE_GFX_SET_COMBINE_GRAY_1  0xFF33FFFFU
#define BH_SMOKE_GFX_SET_COMBINE_FIRE_0  0xFCFF99FFU
#define BH_SMOKE_GFX_SET_COMBINE_FIRE_1  0xFF327F3FU
#define BH_SMOKE_GFX_SET_TIMG_IA8        0xFD900000U
#define BH_SMOKE_GFX_SET_TILE_LOAD       0xF5900000U
#define BH_SMOKE_GFX_TILE7_PARAMS        0x07080200U
#define BH_SMOKE_GFX_LOAD_BLOCK          0xF3000000U
#define BH_SMOKE_GFX_LOAD_BLOCK_32X32    0x070FF400U
#define BH_SMOKE_GFX_SET_TILE_DRAW       0xF5800400U
#define BH_SMOKE_GFX_DRAW_TILE_PARAMS    0x00080200U
#define BH_SMOKE_GFX_SET_TILE_SIZE       0xF2000000U
#define BH_SMOKE_GFX_TILE_SIZE_32X32     0x0007C07CU

/* Unit count cases handled when removing a unit from an effect chain. */
typedef enum BhEffectUnitCountCase {
    BH_EFFECT_COUNT_EMPTY  = 0,
    BH_EFFECT_COUNT_SINGLE = 1,
    BH_EFFECT_COUNT_PAIR   = 2
} BhEffectUnitCountCase;

/* Smoke puff visual variants stored in BhEffectUnit.style. */
typedef enum BhSmokeKind {
    BH_SMOKE_KIND_GRAY = 0,
    BH_SMOKE_KIND_FIRE = 1,
    BH_SMOKE_KIND_DARK = 2
} BhSmokeKind;

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhHandlerAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHandlerAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHandlerGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / segment address */
} BhHandlerGfxCmd;

/* 0x1C-byte shared effect particle unit record in gArenaWork_0024 (400 slots). */
typedef struct PlayerControlAndBhEffectUnit {
    u8 flags;          /* 0x00: Bit 0 = active, bit 1 = secondary flag */
    u8 effect_id;      /* 0x01: Owning effect slot index (0xFF when free) */
    s16 scale_or_life; /* 0x02: Particle size/lifetime parameter */
    s16 next_idx;      /* 0x04: Next unit index in effect chain (-5 = tail) */
    s16 prev_idx;      /* 0x06: Previous unit index in effect chain (-4 = head) */
    s16 pos_x;         /* 0x08: World X coordinate */
    s16 pos_y;         /* 0x0A: World Y coordinate */
    s16 pos_z;         /* 0x0C: World Z coordinate */
    u8 color_r;        /* 0x0E: Vertex red channel (base of gArenaWork_0357) */
    u8 color_g;        /* 0x0F: Vertex green channel */
    u8 color_b;        /* 0x10: Vertex blue channel */
    u8 color_a;        /* 0x11: Vertex alpha channel */
    u8 style;          /* 0x12: Smoke puff style (BhSmokeKind) */
    u8 data_13[9];     /* 0x13..0x1B: Trailing unit fields */
} PlayerControlAndBhEffectUnit;

/* 0x0C-byte dynamic or permanent effect list header in gArenaWork_0364 / gArenaWork_0370. */
typedef struct PlayerControlAndBhEffectSlot {
    u8 type_id;          /* 0x00: Effect type (0 = smoke trail, 0xFA = unused) */
    u8 flags;            /* 0x01: Bit 0 = active, bit 1 = interpolate midpoints */
    u8 data_02[2];       /* 0x02..0x03: Trailing header bytes */
    u8 unit_count;       /* 0x04: Active units linked in this effect */
    u8 data_05;          /* 0x05: Alignment/reserved byte */
    s16 head_idx;        /* 0x06: First unit index (-6 when empty) */
    s16 tail_idx;        /* 0x08: Last unit index (-6 when empty) */
    s16 anchor_unit_idx; /* 0x0A: Anchor unit index whose death frees the effect */
} PlayerControlAndBhEffectSlot;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_HANDLERS_H */
