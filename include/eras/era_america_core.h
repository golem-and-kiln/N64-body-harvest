#ifndef ERAS_ERA_AMERICA_CORE_H
#define ERAS_ERA_AMERICA_CORE_H

#include "common.h"

/* Script dispatch table size and named opcodes for America_DispatchScriptOp. */
#define BH_AMERICA_OP_TABLE_COUNT         0x14
#define BH_AMERICA_OP_FINISH_HARVESTERS   0x13

typedef enum BhAmericaScriptOp {
    BH_AMERICA_OP_CUTSCENE_HARVESTERS_A = 0x14,
    BH_AMERICA_OP_CUTSCENE_HARVESTERS_B = 0x15,
    BH_AMERICA_OP_CUTSCENE_TASK_19      = 0x1A,
    BH_AMERICA_OP_START_CHURCH_SEQUENCE = 0x1C,
    BH_AMERICA_OP_ADVANCE_OBJECTIVE     = 0x44,
    BH_AMERICA_OP_UPDATE_OBJECTIVE      = 0x45
} BhAmericaScriptOp;

/* World objective stage values used by America_Task_002 and America_Task_003. */
typedef enum BhAmericaObjectiveStage {
    BH_AMERICA_OBJ_STAGE_1 = 1,
    BH_AMERICA_OBJ_STAGE_2 = 2,
    BH_AMERICA_OBJ_STAGE_3 = 3,
    BH_AMERICA_OBJ_STAGE_4 = 4,
    BH_AMERICA_OBJ_STAGE_5 = 5,
    BH_AMERICA_OBJ_STAGE_6 = 6,
    BH_AMERICA_OBJ_STAGE_7 = 7,
    BH_AMERICA_OBJ_STAGE_8 = 8
} BhAmericaObjectiveStage;

/* Harvester vehicle slots and flags updated in America_Task_001. */
#define BH_AMERICA_HARVESTER_SLOT_0       80
#define BH_AMERICA_HARVESTER_SLOT_1       81
#define BH_AMERICA_HARVESTER_SLOT_2       82
#define BH_AMERICA_HARVESTER_TARGET_Y     1970.0f
#define BH_AMERICA_VEHICLE_FLAG_03        0x0003U

/* World bitmask indices and cutscene/music constants used in America tasks. */
#define BH_AMERICA_FLAG_PLAYER_SPECIAL    0x04
#define BH_AMERICA_FLAG_CHURCH_LOCK       0x1E
#define BH_AMERICA_FLAG_HARVESTER_TRIGGER 0x26
#define BH_AMERICA_FLAG_BRIDGE_TRIGGER    0x2C
#define BH_AMERICA_FLAG_CHURCH_ACTIVE     0x2D
#define BH_AMERICA_FLAG_CHURCH_COMPLETE   0x2E
#define BH_AMERICA_FLAG_CHURCH_AREA       0x36

#define BH_AMERICA_CUTSCENE_MODE_10       0x10
#define BH_AMERICA_CUTSCENE_MODE_12       0x12
#define BH_AMERICA_CUTSCENE_MODE_13       0x13
#define BH_AMERICA_CUTSCENE_MODE_14       0x14
#define BH_AMERICA_MUSIC_TRACK_CHURCH     0x10
#define BH_AMERICA_CHURCH_INTRO_DELAY     0x96

/* Church building and kid-count thresholds checked in America_Task_004 and America_Task_008. */
#define BH_AMERICA_CHURCH_BUILDING_IDX    62
#define BH_AMERICA_CHURCH_GATE_IDX        100
#define BH_AMERICA_CHURCH_REQUIRED_KIDS   7
#define BH_AMERICA_BUILDING_FLAG_17       0x00020000U

/* Objective trigger tile coordinates and thresholds in America_Task_002. */
#define BH_AMERICA_STAGE2_TILE_X          (-0x37)
#define BH_AMERICA_STAGE2_TILE_Z          (-0x33)
#define BH_AMERICA_STAGE2_RANGE           3
#define BH_AMERICA_STAGE3_TILE_X          0x15
#define BH_AMERICA_STAGE3_TILE_Z          (-0x3E)
#define BH_AMERICA_STAGE3_RANGE           3
#define BH_AMERICA_STAGE4_TILE_X          0x54
#define BH_AMERICA_STAGE4_TILE_Z          (-0x3E)
#define BH_AMERICA_STAGE4_RANGE           2
#define BH_AMERICA_STAGE5_TILE_X          0x56
#define BH_AMERICA_STAGE5_TILE_Z          (-0x2E)
#define BH_AMERICA_STAGE5_RANGE           3
#define BH_AMERICA_STAGE6_TILE_X          0x60
#define BH_AMERICA_STAGE6_TILE_Z          0x25
#define BH_AMERICA_STAGE6_RANGE           2
#define BH_AMERICA_STAGE7_TILE_X          0x41
#define BH_AMERICA_STAGE7_TILE_Z          0x55
#define BH_AMERICA_STAGE7_RANGE           2

/* Vehicle archetype tuning constants in America_Task_009. */
#define BH_AMERICA_VEHICLE_TYPE_0A        0x0A
#define BH_AMERICA_SPEED_THRESHOLD        45.0
#define BH_AMERICA_STAT_3E_FAST           0x42U
#define BH_AMERICA_STAT_40_FAST           0x82
#define BH_AMERICA_STAT_3E_NORMAL         0x21U
#define BH_AMERICA_STAT_40_NORMAL         0x44
#define BH_AMERICA_TRAIL_TICK_MOD         12U
#define BH_AMERICA_TRAIL_EFFECT_PARAM     0x32U

/* Actor spawn and collision event parameters in America_Task_011. */
#define BH_AMERICA_ACTOR_KIND_12          0x12U
#define BH_AMERICA_ACTOR_INVALID          0xFFU
#define BH_AMERICA_SCRIPT_STATE_5D        0x5D
#define BH_AMERICA_CAM_MODE_2             2
#define BH_AMERICA_SPAWN_X                (-0xF28)
#define BH_AMERICA_SPAWN_Z                (-0x6300)
#define BH_AMERICA_SPAWN_Y_OFFSET         0x0A
#define BH_AMERICA_ACTOR_STATE_4          4
#define BH_AMERICA_EVENT_KIND_3           3

/* Function-pointer types for script dispatch, overlay hooks, cutscenes, and event callbacks. */
typedef void (*BhAmericaVoidFn)(void);
typedef s32 (*BhAmericaCutsceneCallbackFn)(void);
typedef void (*BhAmericaStartCutsceneFn)(BhAmericaCutsceneCallbackFn callback, s16 mode, s32 flag);
typedef s32 (*BhAmericaBitmaskTestFn)(s32 high_word, s32 bit_index);
typedef s8 (*BhAmericaRegisterHookFn)(BhAmericaVoidFn hook_fn);
typedef s32 (*BhAmericaUnregisterHookFn)(BhAmericaVoidFn hook_fn);
typedef void (*BhAmericaEventCallbackFn)(s32 event_arg);

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhAmericaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhAmericaAddrConv;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct BhAmericaVehicleSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x1A];
    u16 flags_20;
    u8 data_22[0x3A];
} BhAmericaVehicleSlot;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhAmericaBuildingSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 type_id;
    u8 count_07;
    u32 flags_08;
    u8 data_0C[3];
    s8 health;
    u32 flags_10;
    u32 data_14;
} BhAmericaBuildingSlot;

/* 0x20-byte building archetype record in gArenaWork_0019. */
typedef struct BhAmericaBuildingTypeInfo {
    s8 max_health;
    u8 data_01[0x1F];
} BhAmericaBuildingTypeInfo;

/* Slice of the active player/vehicle dynamic work struct referenced by gBhState_0019. */
typedef struct BhAmericaPlayerView {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x14];
    u8 type_id;
    u8 data_1B[0x3D];
    f32 speed_metric;
} BhAmericaPlayerView;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhAmericaVehicleTypeInfo {
    u8 data_00[0x3E];
    u8 stat_3E;
    u8 data_3F;
    s16 stat_40;
    u8 data_42[0x2E];
} BhAmericaVehicleTypeInfo;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhAmericaActorSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x1E];
    u8 state_24;
    u8 data_25[0x2B];
} BhAmericaActorSlot;

/* 16-byte terrain/world event descriptor passed to TerrainCollision_044. */
typedef struct BhAmericaCollisionEvent {
    u8 kind;
    u8 data_01[3];
    u32 timer_04;
    u8 actor_index;
    u8 data_09[3];
    BhAmericaEventCallbackFn callback;
} BhAmericaCollisionEvent;

#endif /* ERAS_ERA_AMERICA_CORE_H */
