#ifndef ERAS_ERA_SIBERIA_CORE_H
#define ERAS_ERA_SIBERIA_CORE_H

#include "common.h"

/* Script dispatch table size and named opcodes for Siberia_DispatchScriptOp. */
#define BH_SIBERIA_OP_TABLE_COUNT         0x14

typedef enum BhSiberiaScriptOp {
    BH_SIBERIA_OP_CUTSCENE_HARVESTERS_A = 0x14,
    BH_SIBERIA_OP_CUTSCENE_HARVESTERS_B = 0x15,
    BH_SIBERIA_OP_CUTSCENE_TASK_30      = 0x1E,
    BH_SIBERIA_OP_ADVANCE_OBJECTIVE     = 0x44,
    BH_SIBERIA_OP_UPDATE_OBJECTIVE      = 0x45
} BhSiberiaScriptOp;

/* Mission objective stage values checked in Siberia_Task_001. */
typedef enum BhSiberiaObjectiveStage {
    BH_SIBERIA_OBJ_STAGE_0 = 0,
    BH_SIBERIA_OBJ_STAGE_2 = 2,
    BH_SIBERIA_OBJ_STAGE_3 = 3,
    BH_SIBERIA_OBJ_STAGE_4 = 4,
    BH_SIBERIA_OBJ_STAGE_6 = 6,
    BH_SIBERIA_OBJ_STAGE_7 = 7,
    BH_SIBERIA_OBJ_STAGE_8 = 8
} BhSiberiaObjectiveStage;

/* Cutscene phase values managed by Siberia_Task_008. */
typedef enum BhSiberiaCutsceneStage {
    BH_SIBERIA_CUTSCENE_SPAWN      = 0,
    BH_SIBERIA_CUTSCENE_WAIT_INTRO = 1,
    BH_SIBERIA_CUTSCENE_WAIT_STEP  = 2,
    BH_SIBERIA_CUTSCENE_WAIT_EXIT  = 3,
    BH_SIBERIA_CUTSCENE_FINISH     = 4
} BhSiberiaCutsceneStage;

/* Objective trigger tile coordinates and ranges used in Siberia_Task_001. */
#define BH_SIBERIA_STAGE2_TILE_X          0x1D
#define BH_SIBERIA_STAGE2_TILE_Z          0x29
#define BH_SIBERIA_STAGE2_RANGE           3
#define BH_SIBERIA_STAGE4_TILE_X          (-0x59)
#define BH_SIBERIA_STAGE4_TILE_Z          0x1A
#define BH_SIBERIA_STAGE4_RANGE           3
#define BH_SIBERIA_STAGE6_TILE_X          (-0x32)
#define BH_SIBERIA_STAGE6_TILE_Z          (-0x0F)
#define BH_SIBERIA_STAGE6_RANGE           3

/* World bitmask indices and cutscene/objective parameters. */
#define BH_SIBERIA_FLAG_TRAIN_ACTIVE      0x02
#define BH_SIBERIA_FLAG_START_STAGE       0x03
#define BH_SIBERIA_FLAG_LOCK_GROUP        0x0B
#define BH_SIBERIA_FLAG_SNOW_LOCK         0x0C
#define BH_SIBERIA_FLAG_BUILDING_RESET    0x0D
#define BH_SIBERIA_FLAG_BUILDING_150      0x14
#define BH_SIBERIA_FLAG_TRAIN_FLAG_18     0x18
#define BH_SIBERIA_FLAG_SNOW_CLEAR_A      0x1A
#define BH_SIBERIA_FLAG_SNOW_TRIGGER      0x1B
#define BH_SIBERIA_FLAG_STAGE_8_DONE      0x1C
#define BH_SIBERIA_FLAG_SNOW_CLEAR_B      0x20
#define BH_SIBERIA_FLAG_STAGE_3_ALT       0x25
#define BH_SIBERIA_FLAG_COUNTDOWN_DONE    0x28
#define BH_SIBERIA_FLAG_STAGE_7_DONE      0x30

#define BH_SIBERIA_CUTSCENE_MODE_15       0x15
#define BH_SIBERIA_CUTSCENE_MODE_1A       0x1A
#define BH_SIBERIA_CUTSCENE_MODE_1B       0x1B
#define BH_SIBERIA_CUTSCENE_MODE_1C       0x1C
#define BH_SIBERIA_CUTSCENE_MODE_1E       0x1E

/* Sky colormap, fog, and snowstorm transition constants (Siberia_Task_002..004). */
#define BH_SIBERIA_SNOW_FOG_NEAR          0x03B6
#define BH_SIBERIA_SNOW_FOG_R             0x2F
#define BH_SIBERIA_SNOW_FOG_G             0x7B
#define BH_SIBERIA_SNOW_FOG_B             0x2E
#define BH_SIBERIA_SKY_CMAP_COUNT         0x26
#define BH_SIBERIA_SKY_R_DELTA            0x0C
#define BH_SIBERIA_SKY_G_DELTA            3
#define BH_SIBERIA_SKY_B_DELTA            0x0C
#define BH_SIBERIA_RGBA5551_R_MASK        0xF800U
#define BH_SIBERIA_RGBA5551_G_MASK        0x07C0U
#define BH_SIBERIA_RGBA5551_B_MASK        0x003EU
#define BH_SIBERIA_RGBA5551_R_SHIFT       11
#define BH_SIBERIA_RGBA5551_G_SHIFT       6
#define BH_SIBERIA_RGBA5551_B_SHIFT       1
#define BH_SIBERIA_SKY_DARKEN_RB          (-12.0f)
#define BH_SIBERIA_SKY_DARKEN_G           (-3.0f)

#define BH_SIBERIA_SNOW_BLEND_NONE        (-1.0f)
#define BH_SIBERIA_SNOW_BLEND_Z_MIN       0x2879
#define BH_SIBERIA_SNOW_BLEND_Z_MAX       0x3C00
#define BH_SIBERIA_SNOW_BLEND_Z_FULL      0x3C01
#define BH_SIBERIA_SNOW_BLEND_SPAN_F      5000.0f
#define BH_SIBERIA_WEATHER_DENSITY_BASE   0xC8
#define BH_SIBERIA_FOG_NEAR_SCALE_D       0.3
#define BH_SIBERIA_FOG_NEAR_OFFSET_D      920.0
#define BH_SIBERIA_FOG_ACTIVE_SCALE_D     0.2
#define BH_SIBERIA_FOG_ACTIVE_OFFSET_D    940.0
#define BH_SIBERIA_SUBSTATE_RESET         6

#define BH_SIBERIA_SNOW_PARTICLE_MIN      0x0A
#define BH_SIBERIA_SNOW_STATE_2           2
#define BH_SIBERIA_SNOW_INTENSITY_400     0x0400
#define BH_SIBERIA_SNOW_INTENSITY_C0      0x00C0
#define BH_SIBERIA_SNOW_COUNT_4B0         0x04B0
#define BH_SIBERIA_SNOW_COUNT_8           8

/* Train, boss vehicle, hitbox, and building setup constants (Siberia_Task_004..009). */
#define BH_SIBERIA_TRAIN_ESCORT_IDX       29
#define BH_SIBERIA_TRAIN_VEHICLE_IDX      30
#define BH_SIBERIA_AUX_VEHICLE_IDX        36
#define BH_SIBERIA_BOSS_VEHICLE_IDX       54
#define BH_SIBERIA_VEHICLE_FLAG_80        0x0080U
#define BH_SIBERIA_VEHICLE_FLAG_10        0x0010U
#define BH_SIBERIA_VEHICLE_GROUP_103      0x67

#define BH_SIBERIA_TRAIN_HITBOX_KIND      5
#define BH_SIBERIA_TRAIN_HITBOX_ID        0x0FFF
#define BH_SIBERIA_TRAIN_HITBOX_OFF_X     0xB4
#define BH_SIBERIA_TRAIN_HITBOX_OFF_Y     0x4C
#define BH_SIBERIA_TRAIN_HITBOX_HALF_X    0x01C2
#define BH_SIBERIA_TRAIN_HITBOX_HALF_Y    0x0046
#define BH_SIBERIA_TRAIN_HITBOX_HALF_Z    0x0055

#define BH_SIBERIA_BUILDING_SCAN_COUNT    0xFF
#define BH_SIBERIA_BUILDING_HIGH_Y        0x2711
#define BH_SIBERIA_BUILDING_65            65
#define BH_SIBERIA_BUILDING_69            69
#define BH_SIBERIA_BUILDING_80            80
#define BH_SIBERIA_BUILDING_86            86
#define BH_SIBERIA_BUILDING_150           150
#define BH_SIBERIA_BUILDING_150_STATE     0x6EU

/* Train movement, particle FX, cutscene actor, and countdown constants (Siberia_Task_007..011). */
#define BH_SIBERIA_TRAIN_AUDIO_A          1
#define BH_SIBERIA_TRAIN_AUDIO_B          2
#define BH_SIBERIA_TRAIN_AUDIO_PITCH      2.5f
#define BH_SIBERIA_TRAIN_COUNTER_MOD      12U
#define BH_SIBERIA_TRAIN_COUNTER_MAX      5
#define BH_SIBERIA_TRAIN_CRASH_X          0x1940
#define BH_SIBERIA_TRAIN_CUTSCENE_X       0x1C60
#define BH_SIBERIA_PARTICLE_SPREAD        25
#define BH_SIBERIA_PARTICLE_OFF_X         0x50
#define BH_SIBERIA_PARTICLE_OFF_Y         0x64
#define BH_SIBERIA_PARTICLE_OFF_Z         0x14
#define BH_SIBERIA_PARTICLE_SCALE_80      0x0050
#define BH_SIBERIA_PARTICLE_SCALE_400     0x0190
#define BH_SIBERIA_PARTICLE_ALPHA_240     0xF0U
#define BH_SIBERIA_PARTICLE_ALPHA_255     0xFFU

#define BH_SIBERIA_ACTOR_INVALID          0xFFU
#define BH_SIBERIA_CUTSCENE_ACTOR_KIND    0x12U
#define BH_SIBERIA_ACTOR_MASK_CLEAR       0x080001A0U
#define BH_SIBERIA_ACTOR_FLAG_100         0x00000100U
#define BH_SIBERIA_ACTOR_SPAWN_X          0x6700
#define BH_SIBERIA_ACTOR_SPAWN_Z          (-0x6680)
#define BH_SIBERIA_ACTOR_TARGET_X         0x6700
#define BH_SIBERIA_ACTOR_TARGET_Z         (-0x6280)
#define BH_SIBERIA_ACTOR_YAW_90           0x4000
#define BH_SIBERIA_ACTOR_STATE_2          2U

#define BH_SIBERIA_CAM_DIST_200           200.0f
#define BH_SIBERIA_CAM_DIST_400           400.0f
#define BH_SIBERIA_CAM_DIST_100           100.0f
#define BH_SIBERIA_CAM_PITCH_0            0.0f
#define BH_SIBERIA_CAM_PITCH_NEG2         (-2.0f)
#define BH_SIBERIA_CUTSCENE_INTRO_TICKS   0x28
#define BH_SIBERIA_CUTSCENE_EXIT_TICKS    0x14
#define BH_SIBERIA_TASK_DELAY_TICKS       0x4B
#define BH_SIBERIA_COUNTDOWN_BASE         0x28

/* Function-pointer types for script dispatch, overlay hooks, cutscenes, and hitboxes. */
typedef void (*BhSiberiaVoidFn)(void);
typedef void (*BhSiberiaScriptOpFn)(s32 op_id);
typedef s32 (*BhSiberiaCutsceneCallbackFn)(void);
typedef void (*BhSiberiaStartCutsceneFn)(BhSiberiaCutsceneCallbackFn callback, s16 mode, s32 flag);
typedef s32 (*BhSiberiaBitmaskTestFn)(s32 group_idx, s32 bit_index);
typedef s8 (*BhSiberiaRegisterHookFn)(BhSiberiaVoidFn hook_fn);
typedef s32 (*BhSiberiaUnregisterHookFn)(BhSiberiaVoidFn hook_fn);
typedef void (*BhSiberiaActorGridFn)(u8 actor_idx);
typedef void (*BhSiberiaActorTickFn)(u8 actor_idx);
typedef s32 (*BhSiberiaRegisterHitboxFn)(
    s32 kind,
    s32 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 rot_x,
    s32 rot_y,
    s32 rot_z,
    s32 half_x,
    s32 half_y,
    s32 half_z,
    void *param_11,
    void *callback
);

/* Union for converting between 32-bit guest addresses, pointers, and callbacks without casts. */
typedef union BhSiberiaAddrConv {
    uintptr_t addr;
    void *ptr;
    BhSiberiaActorTickFn actor_fn;
} BhSiberiaAddrConv;

/* Leading world position fields of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhSiberiaPlayerView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
} BhSiberiaPlayerView;

/* Per-era fog/sky color entry in gBhConst_0013 (4 bytes). */
typedef struct BhSiberiaEraFogColorEntry {
    u8 r;               /* 0x00: Fog/sky red component */
    u8 g;               /* 0x01: Fog/sky green component */
    u8 b;               /* 0x02: Fog/sky blue component */
    u8 fog_param;       /* 0x03: Era fog density/flag byte */
} BhSiberiaEraFogColorEntry;

/* Fog green/blue byte pair anchored at gBhState_0058 (4 bytes). */
typedef struct BhSiberiaFogGb {
    u8 g;               /* 0x00: Active fog green component */
    u8 b;               /* 0x01: Active fog blue component */
    u8 data_02[2];      /* 0x02..0x03: Trailing global bytes */
} BhSiberiaFogGb;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct BhSiberiaVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u16 rot_06;         /* 0x06: Orientation/wheel rotation angle */
    u8 data_08[0x14];   /* 0x08..0x1B: Intermediate vehicle fields */
    s16 health_1C;      /* 0x1C: Vehicle integrity / hit points */
    u8 data_1E[2];      /* 0x1E..0x1F: Intermediate halfword bytes */
    u16 flags_20;       /* 0x20: Vehicle status flags */
    u8 data_22[0x3A];   /* 0x22..0x5B: Trailing vehicle fields */
} BhSiberiaVehicleSlot;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhSiberiaBuildingSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 type_id;         /* 0x06: Building archetype index */
    u8 count_07;        /* 0x07: Building occupant/state counter */
    u8 data_08[0x0A];   /* 0x08..0x11: Intermediate building fields */
    u8 state_12;        /* 0x12: Building state/timer byte */
    u8 data_13[5];      /* 0x13..0x17: Trailing building fields */
} BhSiberiaBuildingSlot;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhSiberiaActorSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw_06;         /* 0x06: Current facing yaw */
    u8 data_08[6];      /* 0x08..0x0D: Intermediate actor fields */
    s16 rot_0E;         /* 0x0E: Target/orientation yaw */
    u8 data_10[4];      /* 0x10..0x13: Intermediate actor fields */
    s16 target_x;       /* 0x14: Target world X coordinate */
    u8 data_16[2];      /* 0x16..0x17: Actor halfword bytes */
    s16 target_z;       /* 0x18: Target world Z coordinate */
    u8 type_id;         /* 0x1A: Actor archetype index */
    u8 data_1B[5];      /* 0x1B..0x1F: Intermediate actor bytes */
    u32 flags_20;       /* 0x20: Actor state bitmask */
    u8 state_24;        /* 0x24: Actor AI/cutscene substate */
    u8 data_25[5];      /* 0x25..0x29: Intermediate actor bytes */
    s16 rot_2A;         /* 0x2A: Secondary yaw angle */
    u8 data_2C[0x24];   /* 0x2C..0x4F: Trailing actor fields */
} BhSiberiaActorSlot;

/* 0x68-byte actor archetype tick entry anchored at gArenaWork_0058. */
typedef struct BhSiberiaActorTickEntry {
    u32 tick_fn_addr;   /* 0x00: 32-bit guest address of actor tick callback */
    u8 data_04[0x64];   /* 0x04..0x67: Trailing archetype parameters */
} BhSiberiaActorTickEntry;

#endif /* ERAS_ERA_SIBERIA_CORE_H */
