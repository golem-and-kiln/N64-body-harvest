#ifndef WORLD_TERRAIN_COLLISION_DISPATCH_H
#define WORLD_TERRAIN_COLLISION_DISPATCH_H

#include "common.h"

/* Wave status values stored in the wave state table at gBhState_0171. */
typedef enum BhTerrainWaveState {
    BH_WAVE_STATE_PENDING   = 0,
    BH_WAVE_STATE_ACTIVE    = 1,
    BH_WAVE_STATE_SUCCEEDED = 2,
    BH_WAVE_STATE_FAILED    = 3
} BhTerrainWaveState;

/* Trigger dispatch kinds used when scheduling wave and spawn timers. */
typedef enum BhTerrainWaveTriggerKind {
    BH_WAVE_TRIG_TIMER       = 2,
    BH_WAVE_TRIG_GATED_TIMER = 9
} BhTerrainWaveTriggerKind;

/* Wave chaining sentinel, actor type/flag masks, and grid/timer constants. */
#define BH_WAVE_CHAIN_NONE            0x93U
#define BH_WAVE_KIND_NONE             (-1)
#define BH_WAVE_FLAG_ALL_NONE         0xFFU
#define BH_WAVE_TYPE_BUILDING_PART    0x19U
#define BH_WAVE_ACTOR_FLAG_REGEN      0x00004000U
#define BH_WAVE_ACTOR_FLAG_SUCCESS    0x00008000U
#define BH_WAVE_REGEN_TICKS_PER_UNIT  200
#define BH_WAVE_SPAWN_DELAY_PAD       10
#define BH_WAVE_FALLBACK_DELAY        50
#define BH_WAVE_EFFECT_DELAY          18
#define BH_WAVE_TILE_SHIFT            8
#define BH_WAVE_TILE_SIZE             256
#define BH_WAVE_TILE_CENTER_BIAS      0x80

/* Callback type for trigger handlers registered in BhTerrainWaveTrigger. */
typedef void (*BhTerrainWaveCallbackFn)(void *trigger);

/* Union converting between guest callback pointers, integer addresses, and typed pointers. */
typedef union BhTerrainWaveAddrConv {
    uintptr_t addr;
    void *ptr;
    BhTerrainWaveCallbackFn trigger_fn;
} BhTerrainWaveAddrConv;

/* 0x10-byte trigger descriptor submitted to TerrainCollision_044. */
typedef struct BhTerrainWaveTrigger {
    u8 kind;            /* 0x00: BhTerrainWaveTriggerKind value */
    s8 tile_x;          /* 0x01: Coarse grid X coordinate (world_x >> 8) */
    s8 tile_z;          /* 0x02: Coarse grid Z coordinate (world_z >> 8) */
    u8 radius;          /* 0x03: Proximity radius in coarse grid tiles */
    u32 timer_tick;     /* 0x04: Activation tick compared against gArenaWork_0023 */
    u8 target_id;       /* 0x08: Target actor slot index */
    u8 wave_idx;        /* 0x09: Wave slot index into gArenaWork_0096 */
    u8 data_0A[2];      /* 0x0A..0x0B: Reserved trigger metadata bytes */
    u32 callback_addr;  /* 0x0C: 32-bit callback address (0 defaults to TerrainCollision_078) */
} BhTerrainWaveTrigger;

/* 0x14-byte level wave record anchored at gArenaWork_0096. */
typedef struct BhTerrainWaveSlot {
    s8 kind_00;         /* 0x00: Wave spawn kind (-1 when disabled) */
    u8 data_01;         /* 0x01: Wave header byte */
    s16 pos_x;          /* 0x02: Wave anchor world X coordinate */
    s16 pos_z;          /* 0x04: Wave anchor world Z coordinate */
    u8 data_06[2];      /* 0x06..0x07: Intermediate wave parameters */
    s32 delay_08;       /* 0x08: Spawn/follow-up timer delay in ticks */
    u8 clear_bit_0C;    /* 0x0C: Required-clear world bitmask bit */
    u8 req_bit_0D;      /* 0x0D: Required-set world bitmask bit */
    u8 regen_delay_0E;  /* 0x0E: Regeneration delay units (multiplied by 200 ticks) */
    u8 data_0F[4];      /* 0x0F..0x12: Intermediate wave runtime fields */
    s8 regen_zone_13;   /* 0x13: Zone/state byte recorded when wave regenerates */
} BhTerrainWaveSlot;

/* 0x02-byte wave outcome follow-up table entry anchored at gArenaWork_0203. */
typedef struct BhTerrainWaveOutcomePair {
    u8 on_fail;         /* 0x00: Follow-up wave index triggered on failure (0x93 = none) */
    u8 on_success;      /* 0x01: Follow-up wave index triggered on success (0x93 = none) */
} BhTerrainWaveOutcomePair;

/* 0x50-byte actor slot entry anchored at gBhState_0007. */
typedef struct BhTerrainWaveActor {
    u8 data_00[0x1A];   /* 0x00..0x19: Transform and motion fields */
    u8 type_id;         /* 0x1A: Actor archetype identifier */
    u8 data_1B[5];      /* 0x1B..0x1F: Intermediate actor bytes */
    u32 flags;          /* 0x20: Actor status bitmask */
    u8 phase_24;        /* 0x24: Active behavior phase */
    u8 partner_idx;     /* 0x25: Linked partner actor slot index */
    u8 data_26[0x17];   /* 0x26..0x3C: Intermediate actor runtime bytes */
    s8 zone_id;         /* 0x3D: Assigned patrol zone index */
    u8 wave_idx;        /* 0x3E: Associated wave index */
    u8 data_3F[0x11];   /* 0x3F..0x4F: Trailing actor bytes */
} BhTerrainWaveActor;

#endif /* WORLD_TERRAIN_COLLISION_DISPATCH_H */
