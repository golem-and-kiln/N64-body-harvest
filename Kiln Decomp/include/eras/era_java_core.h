#ifndef ERAS_ERA_JAVA_CORE_H
#define ERAS_ERA_JAVA_CORE_H

#include "common.h"

/* Script dispatch table size and named opcodes for Java_DispatchScriptOp. */
#define BH_JAVA_OP_TABLE_COUNT             0x14
#define BH_JAVA_OP_TABLE_SKY_RESET         0x0C

typedef enum BhJavaScriptOp {
    BH_JAVA_OP_KILL_LAVA_AND_CUTSCENE = 0x14,
    BH_JAVA_OP_CUTSCENE_HARVESTERS    = 0x15,
    BH_JAVA_OP_ADVANCE_OBJECTIVE      = 0x44,
    BH_JAVA_OP_UPDATE_OBJECTIVE       = 0x45
} BhJavaScriptOp;

/* Cutscene modes and music tracks used in Java dispatch and volcano trigger. */
#define BH_JAVA_CUTSCENE_MODE_8            8
#define BH_JAVA_CUTSCENE_MODE_9            9
#define BH_JAVA_CUTSCENE_MODE_C            0x0C
#define BH_JAVA_MUSIC_TRACK_VOLCANO        6

/* Paired-effect slot parameters for Java_Task_001 and Java_Task_002. */
#define BH_JAVA_EFFECT_INVALID             (-3)
#define BH_JAVA_EFFECT_CATEGORY            0x0DU
#define BH_JAVA_EFFECT_PARAM               1

/* Harvester, building, palette, and vehicle constants for Java_Task_003. */
#define BH_JAVA_HARVESTER_VEHICLE_IDX      8
#define BH_JAVA_VOLCANO_VEHICLE_IDX        58
#define BH_JAVA_HARVESTER_TARGET_Y         675.0f
#define BH_JAVA_VEHICLE_FLAG_03            0x0003U
#define BH_JAVA_VEHICLE_FLAG_80            0x0080U
#define BH_JAVA_VEHICLE_GROUP_31           0x31
#define BH_JAVA_VEHICLE_GROUP_32           0x32
#define BH_JAVA_TEMPLE_BUILDING_IDX        38
#define BH_JAVA_BUILDING_FLAG_28           0x10000000U
#define BH_JAVA_PALETTE_COLOR_COUNT        0x100

/* World bitmask indices used across Java era tasks. */
#define BH_JAVA_FLAG_CABLE_CAR_FREE        0x0B
#define BH_JAVA_FLAG_BATTERY_BLOB          0x0C
#define BH_JAVA_FLAG_VOLCANO_BRIDGE        0x11
#define BH_JAVA_FLAG_PALETTE_OR_SKY        0x1E
#define BH_JAVA_FLAG_BLADAM_ALIVE          0x2C

/* Actor spawn kinds, coordinates, and collision event parameters (Java_Task_005..009). */
#define BH_JAVA_ACTOR_INVALID              0xFFU
#define BH_JAVA_ACTOR_KIND_BLADAM          0x12U
#define BH_JAVA_ACTOR_KIND_BATTERY_BLOB    0x24U
#define BH_JAVA_ACTOR_KIND_CABLE_CAR_ALIEN 0x25U

#define BH_JAVA_SCRIPT_STATE_6F            0x6F
#define BH_JAVA_CAM_MODE_2                 2
#define BH_JAVA_BLADAM_SPAWN_X             (-0x5954)
#define BH_JAVA_BLADAM_SPAWN_Z             (-0x2258)
#define BH_JAVA_BLADAM_Y_OFFSET            0x0A
#define BH_JAVA_ACTOR_STATE_4              4U
#define BH_JAVA_ACTOR_SUBSTATE_3           3U
#define BH_JAVA_EVENT_KIND_3               3U

#define BH_JAVA_CABLE_ALIEN_X              (-0x109A)
#define BH_JAVA_CABLE_ALIEN_Y              0x046B
#define BH_JAVA_CABLE_ALIEN_Z              0x43E0
#define BH_JAVA_CABLE_ALIEN_YAW            0x4000

#define BH_JAVA_BATTERY_BLOB_X             (-0x14D8)
#define BH_JAVA_BATTERY_BLOB_Z             0x2900

/* Volcano eruption cutscene stages and parameters used in Java_Task_010. */
typedef enum BhJavaVolcanoStage {
    BH_JAVA_VOLCANO_STAGE_0    = 0,
    BH_JAVA_VOLCANO_STAGE_1    = 1,
    BH_JAVA_VOLCANO_STAGE_2    = 2,
    BH_JAVA_VOLCANO_STAGE_3    = 3,
    BH_JAVA_VOLCANO_STAGE_4    = 4,
    BH_JAVA_VOLCANO_STAGE_DONE = 5
} BhJavaVolcanoStage;

#define BH_JAVA_VOLCANO_LIFT_START         0x10
#define BH_JAVA_VOLCANO_LIFT_STEP          0x028A
#define BH_JAVA_VOLCANO_STAGE0_LIMIT       0x29
#define BH_JAVA_VOLCANO_STAGE1_LIMIT       0x29
#define BH_JAVA_VOLCANO_STAGE2_LIMIT       0x33
#define BH_JAVA_VOLCANO_STAGE3_LIMIT       2
#define BH_JAVA_VOLCANO_STAGE4_LIMIT       0x65
#define BH_JAVA_VOLCANO_BLAST_TICK         0x0F
#define BH_JAVA_VOLCANO_BLAST_X            0x3950
#define BH_JAVA_VOLCANO_BLAST_Y            0x0640
#define BH_JAVA_VOLCANO_BLAST_Z            0x3C9C
#define BH_JAVA_VOLCANO_BLAST_RADIUS       0x0050U
#define BH_JAVA_VOLCANO_SHOCKWAVE_SCALE    3.0f
#define BH_JAVA_VOLCANO_FX_ID              0x005B

#define BH_JAVA_VOLCANO_PROJ_X             0x4500
#define BH_JAVA_VOLCANO_PROJ_Z             0x2800
#define BH_JAVA_VOLCANO_PROJ_Y_BASE        0x0190
#define BH_JAVA_VOLCANO_PROJ_Y_STEP        0x0190
#define BH_JAVA_VOLCANO_PROJ_LIFETIME      0x0064

#define BH_JAVA_VOLCANO_ACTOR_COUNT        0xFF
#define BH_JAVA_VOLCANO_TARGET_TYPE        7U
#define BH_JAVA_VOLCANO_BOX_MIN_X          0x3F25
#define BH_JAVA_VOLCANO_BOX_MAX_X          0x4ADC
#define BH_JAVA_VOLCANO_BOX_MIN_Z          0x2225
#define BH_JAVA_VOLCANO_BOX_MAX_Z          0x2DDC

/* Function-pointer types for script dispatch, overlay hooks, cutscenes, and event callbacks. */
typedef void (*BhJavaVoidFn)(void);
typedef s32 (*BhJavaCutsceneCallbackFn)(void);
typedef void (*BhJavaStartCutsceneFn)(BhJavaCutsceneCallbackFn callback, s16 mode, s32 flag);
typedef s32 (*BhJavaBitmaskTestFn)(s32 high_word, s32 bit_index);
typedef s32 (*BhJavaUnregisterHookFn)(BhJavaVoidFn hook_fn);
typedef void (*BhJavaEventCallbackFn)(s32 event_arg);

/* 0x1C-byte paired-effect slot entry in gArenaWork_0024. */
typedef struct BhJavaEffectSlot {
    u8 data_00[2];
    s16 timer_02;
    u8 data_04[4];
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_0E[0x0E];
} BhJavaEffectSlot;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct BhJavaVehicleSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    s16 rot_x;
    u8 data_08[0x18];
    u16 flags_20;
    u8 data_22[0x3A];
} BhJavaVehicleSlot;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhJavaBuildingSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[2];
    u32 flags_08;
    u8 data_0C[0x0C];
} BhJavaBuildingSlot;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhJavaActorSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[8];
    s16 rot_0E;
    u8 data_10[0x0A];
    u8 type_id;
    u8 slot_1B;
    u8 data_1C[8];
    u8 state_24;
    u8 data_25[0x2B];
} BhJavaActorSlot;

/* 0x30-byte projectile instance record returned by WeaponsAnd_048. */
typedef struct BhJavaProjectile {
    u8 data_00[0x28];
    s16 timer_28;
    u8 data_2A[6];
} BhJavaProjectile;

/* 16-byte terrain/world event descriptor passed to TerrainCollision_044. */
typedef struct BhJavaCollisionEvent {
    u8 kind;
    u8 data_01[3];
    u32 timer_04;
    u8 actor_index;
    u8 data_09[3];
    BhJavaEventCallbackFn callback;
} BhJavaCollisionEvent;

#endif /* ERAS_ERA_JAVA_CORE_H */
