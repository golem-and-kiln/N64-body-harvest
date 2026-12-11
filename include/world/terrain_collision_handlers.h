#ifndef WORLD_TERRAIN_COLLISION_HANDLERS_H
#define WORLD_TERRAIN_COLLISION_HANDLERS_H

#include "common.h"

/* Trigger kinds scheduled via TerrainCollision_044 / TerrainCollision_043. */
typedef enum BhTchTriggerKind {
    BH_TCH_TRIGGER_PROXIMITY   = 1U,
    BH_TCH_TRIGGER_TIMER       = 2U,
    BH_TCH_TRIGGER_ACTOR_DEAD  = 3U,
    BH_TCH_TRIGGER_WAVE_CLEAR  = 10U
} BhTchTriggerKind;

/* Actor, wave, and comms constants referenced by wave/spawn trigger handlers. */
#define BH_TCH_SLOT_NONE               0xFFU
#define BH_TCH_TILE_SHIFT              8
#define BH_TCH_TILE_CENTER_BIAS        0x80
#define BH_TCH_SPAWN_DELAY_TICKS       0x12
#define BH_TCH_BOSS_SPAWN_DELAY        0x96
#define BH_TCH_BOSS_ENTITY_TYPE        0x16U
#define BH_TCH_WAVE_TYPE_CUTSCENE      0x1C
#define BH_TCH_ACTOR_TYPE_BLD_PART     0x19U
#define BH_TCH_COMMS_WAVE_CUTSCENE     7
#define BH_TCH_COMMS_BOSS_WARNING      0x17
#define BH_TCH_COMMS_BOSS_ARRIVAL      0x18
#define BH_TCH_TRIGGER_POOL_FULL       (-1)
#define BH_TCH_OFFSET_DIST             400.0
#define BH_TCH_FIXED16_TRIG_SCALE      32768.0
#define BH_TCH_DELAY_MASK_U16          0xFFFF

/* Callback pointer typedefs matching bh_prototypes.h trigger/handler signatures. */
typedef void (*BhTchVoidPtrFn)(void *trigger_ptr);
typedef void (*BhTchU8PtrFn)(u8 *trigger_bytes);
typedef void (*BhTchS32Fn)(s32 arg);

/* Union converting between guest virtual addresses, void pointers, and typed callbacks without casts. */
typedef union BhTchAddrConv {
    uintptr_t addr;
    void *ptr;
    BhTchVoidPtrFn void_ptr_fn;
    BhTchU8PtrFn u8_ptr_fn;
    BhTchS32Fn s32_fn;
} BhTchAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007 (with rot_0E at gBhState_0438 and type_id at gBhState_0008). */
typedef struct BhTchActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 motion_06[8];            /* 0x06..0x0D: Intermediate orientation and state bytes */
    s16 rot_0E;                 /* 0x0E: Heading / yaw angle (alias gBhState_0438) */
    u8 motion_10[10];           /* 0x10..0x19: Intermediate velocity and target coordinates */
    u8 type_id;                 /* 0x1A: Actor archetype identifier (alias gBhState_0008) */
    u8 terrain_type_1B;         /* 0x1B: Ground surface type from TerrainCollision_106 */
    u8 state_1C[9];             /* 0x1C..0x24: Health, flags, and phase bytes */
    u8 partner_idx;             /* 0x25: Linked partner actor slot index (0xFF if none) */
    u8 state_26[8];             /* 0x26..0x2D: Animation and timer bytes */
    s16 prev_x_2E;              /* 0x2E: Saved previous/spawn X coordinate */
    u8 state_30[2];             /* 0x30..0x31: Intermediate state halfword */
    s16 prev_z_32;              /* 0x32: Saved previous/spawn Z coordinate */
    u8 trailing_34[0x1C];       /* 0x34..0x4F: Remaining actor runtime bytes */
} BhTchActor;

/* 0x10-byte level trigger descriptor submitted to TerrainCollision_044 / TerrainCollision_043. */
typedef struct BhTchTrigger {
    u8 kind;                    /* 0x00: BhTchTriggerKind selector */
    s8 tile_x;                  /* 0x01: Coarse grid X coordinate (world_x >> 8) */
    s8 tile_z;                  /* 0x02: Coarse grid Z coordinate (world_z >> 8) */
    u8 radius;                  /* 0x03: Proximity half-extent in coarse grid tiles */
    u32 timer_tick;             /* 0x04: Activation tick compared against gArenaWork_0023 */
    u8 target_id;               /* 0x08: Target or partner actor slot index */
    u8 wave_or_type;            /* 0x09: Wave slot index or entity archetype ID */
    u8 reserved_0A[2];          /* 0x0A..0x0B: Reserved trigger metadata bytes */
    u32 callback_addr;          /* 0x0C: 32-bit guest callback address */
} BhTchTrigger;

/* 0x14-byte level wave record in gArenaWork_0096. */
typedef struct BhTchWaveSlot {
    u8 wave_type_00;            /* 0x00: Wave template index into gBhConst_0211/gBhConst_0212 */
    u8 slot_01;                 /* 0x01: Wave header byte */
    s16 pos_x;                  /* 0x02: Wave anchor world X coordinate */
    s16 pos_z;                  /* 0x04: Wave anchor world Z coordinate */
    u8 trailing_06[0x0E];       /* 0x06..0x13: Remaining wave parameters and runtime counters */
} BhTchWaveSlot;

/* 0x60-byte stride slice anchored at gBhConst_0212 (wave template sub-entry 0 actor type at +0x06). */
typedef struct BhTchWaveLeadActorSlice {
    u8 lead_actor_type;         /* 0x00: First spawned actor archetype ID for this wave type */
    u8 stride_01[0x5F];         /* 0x01..0x5F: Remaining wave template bytes to next entry */
} BhTchWaveLeadActorSlice;

#endif /* WORLD_TERRAIN_COLLISION_HANDLERS_H */
