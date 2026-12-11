#ifndef WORLD_TERRAIN_COLLISION_STATE_H
#define WORLD_TERRAIN_COLLISION_STATE_H

#include "common.h"

/* Trigger pool bounds, coordinate packing, and timer assertion constants. */
#define BH_TRIGGER_MAX_COUNT              0xD0
#define BH_TRIGGER_INVALID_INDEX          (-1)
#define BH_TRIGGER_INDEX_BYTE_MASK        0xFF
#define BH_TRIGGER_TILE_SHIFT             8
#define BH_TRIGGER_TIMER_TILE_MIN_DELAY   0x3DU
#define BH_TRIGGER_STAGE_CLEAR_DELAY      0x12C
#define BH_TRIGGER_BITMASK_SKIP           0xFFU
#define BH_TRIGGER_ERA_STAGE_STRIDE       10
#define BH_TRIGGER_WAVE_SLOT_UNSET        (-1)
#define BH_TRIGGER_ASSERT_LINE_042        0x6D
#define BH_TRIGGER_ASSERT_LINE_044        0x8F

/* Actor proximity chase thresholds, speeds, state values, and flag masks. */
#define BH_TRIGGER_CHASE_FAR_DIST         0x190
#define BH_TRIGGER_CHASE_MID_DIST         0x96
#define BH_TRIGGER_CHASE_NEAR_DIST        0x28
#define BH_TRIGGER_CHASE_SPEED_CAP        0x140
#define BH_TRIGGER_CHASE_ACCEL            0x20
#define BH_TRIGGER_CHASE_MID_SPEED        0x1C0
#define BH_TRIGGER_CHASE_NEAR_SPEED       0x280
#define BH_TRIGGER_CHASE_DECEL            8
#define BH_TRIGGER_CHASE_TURN_STEP        0x222
#define BH_TRIGGER_ACTOR_CHASE_FLAGS      0x00000060U
#define BH_TRIGGER_ACTOR_DEAD_MASK        0x00300000U
#define BH_TRIGGER_ACTOR_HIT_MASK         0x80000000U
#define BH_TRIGGER_ACTOR_STATE_IDLE       0U
#define BH_TRIGGER_ACTOR_STATE_CONVERT    3U
#define BH_TRIGGER_ACTOR_STATE_ALT        0x1DU
#define BH_TRIGGER_BLDG_INTACT_SHIFT      12U

/* Era, area, game-state, and objective progression constants. */
#define BH_TRIGGER_ERA_GREECE             4
#define BH_TRIGGER_ERA_COMET              5
#define BH_TRIGGER_AREA_3                 3
#define BH_TRIGGER_GAME_STATE_10          0x0A
#define BH_TRIGGER_OBJ_2                  2U
#define BH_TRIGGER_OBJ_4                  4U
#define BH_TRIGGER_OBJ_5                  5U
#define BH_TRIGGER_OBJ_6                  6U
#define BH_TRIGGER_OBJ_7                  7U
#define BH_TRIGGER_OBJ_9                  9U
#define BH_TRIGGER_OBJ_A                  0x0AU
#define BH_TRIGGER_OBJ_B                  0x0BU
#define BH_TRIGGER_OBJ_D                  0x0DU
#define BH_TRIGGER_OBJ_10                 0x10U

/* Trigger dispatch kinds stored in BhTriggerEntry.kind. */
typedef enum BhTriggerKind {
    BH_TRIGGER_KIND_INACTIVE           = 0,
    BH_TRIGGER_KIND_PLAYER_PROXIMITY   = 1,
    BH_TRIGGER_KIND_TIMER              = 2,
    BH_TRIGGER_KIND_ACTOR_DEACTIVATING = 3,
    BH_TRIGGER_KIND_VEHICLE_DESTROYED  = 4,
    BH_TRIGGER_KIND_ARENA_TARGET       = 5,
    BH_TRIGGER_KIND_BUILDING_DESTROYED = 6,
    BH_TRIGGER_KIND_ACTOR_HIT          = 7,
    BH_TRIGGER_KIND_BUILDING_ENTERED   = 8,
    BH_TRIGGER_KIND_GATED_TIMER        = 9,
    BH_TRIGGER_KIND_WAVE_CLEARED       = 10
} BhTriggerKind;

/* Composite ((era * 10) + area - 10) keys mapping area clear events to objective IDs. */
typedef enum BhTriggerEraAreaKey {
    BH_TRIGGER_KEY_ERA1_AREA0 = 0,
    BH_TRIGGER_KEY_ERA1_AREA1 = 1,
    BH_TRIGGER_KEY_ERA1_AREA2 = 2,
    BH_TRIGGER_KEY_ERA2_AREA0 = 10,
    BH_TRIGGER_KEY_ERA2_AREA1 = 11,
    BH_TRIGGER_KEY_ERA2_AREA2 = 12,
    BH_TRIGGER_KEY_ERA2_AREA3 = 13,
    BH_TRIGGER_KEY_ERA3_AREA0 = 20,
    BH_TRIGGER_KEY_ERA3_AREA1 = 21,
    BH_TRIGGER_KEY_ERA3_AREA2 = 22,
    BH_TRIGGER_KEY_ERA4_AREA0 = 30,
    BH_TRIGGER_KEY_ERA4_AREA1 = 31,
    BH_TRIGGER_KEY_ERA4_AREA2 = 32,
    BH_TRIGGER_KEY_ERA4_AREA3 = 33
} BhTriggerEraAreaKey;

/* Callback signatures for trigger handlers and bitmask queries. */
typedef void (*BhTriggerCallbackFn)(void *trigger);
typedef void (*BhTriggerArgCallbackFn)(s32 arg);

/* Union converting between 32-bit guest addresses, pointers, and ABI-adapted callbacks without casts. */
typedef union BhTriggerAddrConv {
    uintptr_t addr;
    void *ptr;
    BhTriggerCallbackFn trigger_fn;
    BhTriggerArgCallbackFn arg_fn;
    void (*void_fn)(void);
    s32 (*bitmask_test_fn)(s32, s32);
} BhTriggerAddrConv;

/* Leading world position of the active player/vehicle record referenced by gBhState_0019. */
typedef struct BhTriggerPlayerEntity {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
} BhTriggerPlayerEntity;

/* 0x50-byte dynamic actor slot in gBhState_0007. */
typedef struct BhTriggerActorSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[8];      /* 0x06..0x0D: Orientation and auxiliary actor bytes */
    s16 move_yaw;       /* 0x0E: Heading / steering yaw angle */
    s16 slot_10;        /* 0x10: Auxiliary pitch / slope value */
    s16 speed_12;       /* 0x12: Signed forward speed */
    s16 target_x;       /* 0x14: Target world X coordinate */
    s16 slot_16;        /* 0x16: Intermediate target field */
    s16 target_z;       /* 0x18: Target world Z coordinate */
    u8 data_1A[6];      /* 0x1A..0x1F: Archetype and animation state bytes */
    u32 flags;          /* 0x20: Actor state and status flags */
    u8 state_24;        /* 0x24: Active actor sub-state */
    u8 data_25[0x2B];   /* 0x25..0x4F: Remaining actor runtime fields */
} BhTriggerActorSlot;

/* 0x50-byte stride slice anchored at gBhState_0030 (actor offset +0x20). */
typedef struct BhTriggerActorFlagsSlice {
    u32 flags;          /* 0x00 (actor +0x20): Actor status bitmask */
    u8 data_04[0x4C];   /* 0x04..0x4F: Remaining stride to next actor slot */
} BhTriggerActorFlagsSlice;

/* 0x5C-byte stride slice anchored at gBhState_0202 (vehicle hull health). */
typedef struct BhTriggerVehicleHealthSlice {
    s16 health;         /* 0x00: Current vehicle hull health */
    u8 data_02[0x5A];   /* 0x02..0x5B: Remaining stride to next vehicle slot */
} BhTriggerVehicleHealthSlice;

/* 0x18-byte stride slice anchored at gBhState_0016 (building flags at +0x08). */
typedef struct BhTriggerBuildingFlagsSlice {
    u32 flags;          /* 0x00 (building +0x08): Building state flags */
    u8 data_04[0x14];   /* 0x04..0x17: Remaining stride to next building slot */
} BhTriggerBuildingFlagsSlice;

/* 0x10-byte level trigger descriptor in gArenaWork_0094..gArenaWork_0805. */
typedef struct BhTriggerEntry {
    u8 kind;            /* 0x00: BhTriggerKind selector (0 = inactive) */
    s8 tile_x;          /* 0x01: Coarse grid X coordinate (world_x >> 8) */
    s8 tile_z;          /* 0x02: Coarse grid Z coordinate (world_z >> 8) */
    u8 radius;          /* 0x03: Proximity half-extent in coarse grid tiles */
    u32 timer_tick;     /* 0x04: Activation tick compared against gArenaWork_0023 */
    u8 target_id;       /* 0x08: Target actor, vehicle, building, or area index */
    u8 wave_idx;        /* 0x09: Level wave slot index into gArenaWork_0096 */
    u8 data_0A[2];      /* 0x0A..0x0B: Reserved trigger metadata bytes */
    u32 callback_addr;  /* 0x0C: 32-bit callback address (0 defaults to TerrainCollision_078) */
} BhTriggerEntry;

/* 0x14-byte level wave record in gArenaWork_0096..gArenaWork_0097. */
typedef struct BhTriggerWaveSlot {
    u8 data_00[2];      /* 0x00..0x01: Leading wave header bytes */
    s16 pos_x;          /* 0x02: Wave anchor world X coordinate */
    s16 pos_z;          /* 0x04: Wave anchor world Z coordinate */
    u8 data_06[6];      /* 0x06..0x0B: Intermediate wave parameters */
    u8 clear_bit_0C;    /* 0x0C: World bitmask bit required clear (0xFF skips check) */
    u8 req_bit_0D;      /* 0x0D: World bitmask bit required set (0xFF skips check) */
    u8 data_0E[2];      /* 0x0E..0x0F: Intermediate wave bytes */
    u8 active_count_10; /* 0x10: Active wave entity counter */
    u8 slot_11;         /* 0x11: Wave state byte */
    u8 area_id_12;      /* 0x12: Containing area ID resolved from TerrainCollision_106 */
    s8 slot_13;         /* 0x13: Auxiliary wave byte initialized to -1 */
} BhTriggerWaveSlot;

#endif /* WORLD_TERRAIN_COLLISION_STATE_H */
