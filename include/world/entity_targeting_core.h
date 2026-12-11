#ifndef WORLD_ENTITY_TARGETING_CORE_H
#define WORLD_ENTITY_TARGETING_CORE_H

#include "common.h"

/* World loop substates checked before rendering overlay elements. */
#define BH_WORLD_STATE_IDLE              0
#define BH_WORLD_STATE_ALT_10            0x10

/* Bitmask and era-completion constants for the 64-bit world key/flag pair. */
#define BH_WORLD_KEY_ERA_COMPLETE        0x41
#define BH_WORLD_WARP_ERA_COMPLETE       5
#define BH_WORLD_GAME_INFO_ERA_CLEARED   0x01U
#define BH_WORLD_TICKS_PER_SEC           1000U
#define BH_WORLD_BITMASK_SHIFT_MASK      0x3FU
#define BH_WORLD_BITMASK_U32_BITS        32U

/* Overlay hook table capacity and world state initialization defaults. */
#define BH_WORLD_HOOK_COUNT              4
#define BH_WORLD_INVENTORY_COUNT         7
#define BH_WORLD_DEFAULT_FIRST_ITEM      2
#define BH_WORLD_ARTEFACT_ERA_SHIFT_ADD  0x1D
#define BH_WORLD_ARTEFACT_SHIFT_MASK     0x1FU
#define BH_WORLD_TILE_COORD_SHIFT        8U

/* Prompt IDs passed to Comms_Routine_041 on objective and era updates. */
#define BH_WORLD_PROMPT_OBJECTIVE_UPDATE 1
#define BH_WORLD_PROMPT_ERA_COMPLETE     2

/* Target reference kinds resolved by World_Routine_008. */
typedef enum BhWorldTargetKind {
    BH_WORLD_TARGET_PLAYER     = 0x98,
    BH_WORLD_TARGET_BUILDING   = 0x99,
    BH_WORLD_TARGET_VEHICLE    = 0x9A,
    BH_WORLD_TARGET_CHARACTER  = 0x9B,
    BH_WORLD_TARGET_LOCATION   = 0xAD,
    BH_WORLD_TARGET_RANDOM_OBJ = 0xAF
} BhWorldTargetKind;

/* Callback signature for always-active world overlay hooks. */
typedef void (*BhWorldHookFn)(void);

/* Union for converting between 32-bit N64 virtual addresses, pointers, and hook callbacks without casts. */
typedef union BhWorldAddrConv {
    uintptr_t addr;
    void *ptr;
    BhWorldHookFn fn;
} BhWorldAddrConv;

/* 64-bit world bitmask stored as big-endian high/low 32-bit halves in RAM. */
typedef struct BhWorldBitmaskPair {
    u32 hi_bits;                 /* 0x00: Upper 32 bits (bit indices 32..63) */
    u32 lo_bits;                 /* 0x04: Lower 32 bits (bit indices 0..31) */
} BhWorldBitmaskPair;

/* Per-era completion record stored at gBhState_0207 (8 bytes per era). */
typedef struct BhWorldEraProgress {
    s32 score;                   /* 0x00: Era score snapshot */
    u16 time;                    /* 0x04: Elapsed time in seconds */
    u16 people_saved;            /* 0x06: Saved human count */
} BhWorldEraProgress;

/* Minimal view of the active player record referenced by gBhState_0214 up to score at offset 0x30. */
typedef struct BhWorldPlayerScoreView {
    u32 header_words[12];        /* 0x00..0x2F: Preceding player runtime fields */
    s32 score;                   /* 0x30: Current player score */
} BhWorldPlayerScoreView;

/* 3-byte target reference descriptor passed to World_Routine_008 and stored in gBhState_0186. */
typedef struct BhWorldTargetRef {
    u8 kind;                     /* 0x00: BhWorldTargetKind selector */
    u8 index;                    /* 0x01: Entity slot index or tile X */
    u8 extra;                    /* 0x02: Tile Z or auxiliary parameter */
} BhWorldTargetRef;

/* Leading world position coordinates of the active player/vehicle struct at gBhState_0019. */
typedef struct BhWorldPlayerPosView {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
} BhWorldPlayerPosView;

/* 0x5C-byte vehicle table entry at gBhState_0011 with leading world position. */
typedef struct BhWorldVehiclePosView {
    s16 pos_x;                   /* 0x00: Vehicle world X coordinate */
    s16 pos_y;                   /* 0x02: Vehicle world Y coordinate */
    s16 pos_z;                   /* 0x04: Vehicle world Z coordinate */
    u8 trailing_06[0x56];        /* 0x06..0x5B: Remaining vehicle runtime fields */
} BhWorldVehiclePosView;

/* 2-byte character slot descriptor at gBhState_0184 mapping slot index to actor index. */
typedef struct BhWorldCharSlot {
    u8 slot_kind;                /* 0x00: Character slot kind byte */
    u8 actor_index;              /* 0x01: Index into the actor table at gBhState_0007 */
} BhWorldCharSlot;

/* 0x50-byte actor table entry at gBhState_0007 with leading world position. */
typedef struct BhWorldActorPosView {
    s16 pos_x;                   /* 0x00: Actor world X coordinate */
    s16 pos_y;                   /* 0x02: Actor world Y coordinate */
    s16 pos_z;                   /* 0x04: Actor world Z coordinate */
    u8 trailing_06[0x4A];        /* 0x06..0x4F: Remaining actor runtime fields */
} BhWorldActorPosView;

/* 0x18-byte building table entry at gBhState_0015 with leading world position. */
typedef struct BhWorldBuildingPosView {
    s16 pos_x;                   /* 0x00: Building world X coordinate */
    s16 pos_y;                   /* 0x02: Building world Y coordinate */
    s16 pos_z;                   /* 0x04: Building world Z coordinate */
    u8 trailing_06[0x12];        /* 0x06..0x17: Remaining building runtime fields */
} BhWorldBuildingPosView;

#endif /* WORLD_ENTITY_TARGETING_CORE_H */
