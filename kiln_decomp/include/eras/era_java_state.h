#ifndef ERAS_ERA_JAVA_STATE_H
#define ERAS_ERA_JAVA_STATE_H

#include "common.h"

/* Lava pool, cutscene, and lightning/storm constants (Java_Task_036..038). */
#define BH_JAVA_MUSIC_TRACK_5            5
#define BH_JAVA_CUTSCENE_MODE_0B         0x0B
#define BH_JAVA_LAVA_POOL_COUNT          14
#define BH_JAVA_LAVA_POOL_INACTIVE       (-3)
#define BH_JAVA_WEATHER_MODE_2           2
#define BH_JAVA_WEATHER_MODE_3           3
#define BH_JAVA_DESTRUCTIBLE_PARAM_1F4   0x1F4
#define BH_JAVA_WAVE_FX_TYPE_18C         0x18C
#define BH_JAVA_LIGHTNING_HEIGHT_HIGH    0x3C01
#define BH_JAVA_LIGHTNING_HEIGHT_MID     0x2301
#define BH_JAVA_LIGHTNING_HEIGHT_LOW     0x0A01
#define BH_JAVA_LIGHTNING_HEIGHT_REF     0x3C00
#define BH_JAVA_LIGHTNING_SCALE          3.0f
#define BH_JAVA_LIGHTNING_DMG_VEHICLE    0xC8
#define BH_JAVA_LIGHTNING_DMG_ON_FOOT    0x4B
#define BH_JAVA_STORM_TICK_400           400U
#define BH_JAVA_STORM_TICK_401           401U
#define BH_JAVA_STORM_TICK_100           100U
#define BH_JAVA_STORM_TICK_10            10U
#define BH_JAVA_STORM_VOL_BASE           0.325
#define BH_JAVA_STORM_VOL_HIGH           0.4f
#define BH_JAVA_STORM_VOL_RANGE          0.075
#define BH_JAVA_FOG_HEIGHT_DIVISOR       15.0f
#define BH_JAVA_STORM_HEIGHT_SPAN        12800.0f
#define BH_JAVA_STORM_ALT_HIGH           0x5DC
#define BH_JAVA_STORM_ALT_LOW            0xFA0
#define BH_JAVA_STORM_OFFSET_BASE        0x400

/* Objective progression stages checked in Java_Task_041. */
typedef enum BhJavaObjectiveStage {
    BH_JAVA_OBJ_STAGE_0  = 0,
    BH_JAVA_OBJ_STAGE_1  = 1,
    BH_JAVA_OBJ_STAGE_2  = 2,
    BH_JAVA_OBJ_STAGE_3  = 3,
    BH_JAVA_OBJ_STAGE_4  = 4,
    BH_JAVA_OBJ_STAGE_5  = 5,
    BH_JAVA_OBJ_STAGE_6  = 6,
    BH_JAVA_OBJ_STAGE_7  = 7,
    BH_JAVA_OBJ_STAGE_9  = 9,
    BH_JAVA_OBJ_STAGE_10 = 10,
    BH_JAVA_OBJ_STAGE_11 = 11,
    BH_JAVA_OBJ_STAGE_12 = 12,
    BH_JAVA_OBJ_STAGE_13 = 13
} BhJavaObjectiveStage;

/* Grid sequence return codes from WorldGrid_075. */
typedef enum BhJavaGridStep {
    BH_JAVA_GRID_STEP_DONE = 2
} BhJavaGridStep;

/* Actor state bitflags tested and updated by Java enemy tasks (offset 0x20). */
#define BH_JAVA_FLAG_ACTIVE_MASK         0x00000600U
#define BH_JAVA_FLAG_BIT_11              0x00000800U
#define BH_JAVA_FLAG_BIT_12              0x00001000U
#define BH_JAVA_FLAG_BIT_13              0x00002000U
#define BH_JAVA_FLAG_BIT_15              0x00008000U
#define BH_JAVA_FLAG_BIT_20              0x00100000U
#define BH_JAVA_FLAG_BIT_26              0x04000000U
#define BH_JAVA_FLAG_BIT_27              0x08000000U
#define BH_JAVA_FLAG_BIT_30              0x40000000U
#define BH_JAVA_FLAG_BIT_31              0x80000000U
#define BH_JAVA_FLAG_MASK_12_15          (BH_JAVA_FLAG_BIT_12 | BH_JAVA_FLAG_BIT_15)
#define BH_JAVA_FLAG_MASK_12_13_15       (BH_JAVA_FLAG_BIT_12 | BH_JAVA_FLAG_BIT_13 | BH_JAVA_FLAG_BIT_15)
#define BH_JAVA_FLAG_MASK_12_30          (BH_JAVA_FLAG_BIT_12 | BH_JAVA_FLAG_BIT_30)

/* Actor status bitmasks and enemy task thresholds (Java_Task_042..047). */
#define BH_JAVA_SLOT47_BIT_0             0x01U
#define BH_JAVA_SLOT47_BIT_1             0x02U
#define BH_JAVA_SLOT47_BIT_2             0x04U
#define BH_JAVA_SLOT47_BIT_3             0x08U
#define BH_JAVA_INDEX_MASK_U8            0xFFU
#define BH_JAVA_EFFECT_DISABLED          0xFCU
#define BH_JAVA_QUARTER_TURN             0x4000
#define BH_JAVA_ERA_MODE_1               1
#define BH_JAVA_ATTACK_DIST_MAX          0x7D0
#define BH_JAVA_LUNGE_GAP_MAX            0x8C
#define BH_JAVA_DETECT_MASK_0418         0x0418U
#define BH_JAVA_DETECT_MASK_0830         0x0830U
#define BH_JAVA_ANCHOR_BUILDING_IDX      50
#define BH_JAVA_DEBRIS_RADIUS_SCALE      1.5
#define BH_JAVA_WORLD_FLAG_01            1
#define BH_JAVA_WORLD_FLAG_11            0x11
#define BH_JAVA_WORLD_FLAG_21            0x21
#define BH_JAVA_WORLD_FLAG_2C            0x2C
#define BH_JAVA_SPAWN_KIND_0D            0x0DU

/* Function-pointer adapters for callees whose bh_prototypes.h declarations omit arguments or return void. */
typedef void (*BhJavaVoidFn)(void);
typedef s32 (*BhJavaCutsceneCallbackFn)(void);
typedef void (*BhJavaStartCutsceneFn)(BhJavaCutsceneCallbackFn callback, s16 mode, s32 flag);
typedef s8 (*BhJavaRegisterHookFn)(BhJavaVoidFn hook_fn);
typedef s32 (*BhJavaUnregisterHookFn)(BhJavaVoidFn hook_fn);
typedef s32 (*BhJavaBitmaskTestFn)(s32 group_idx, s32 bit_idx);
typedef s32 (*BhJavaAttackStartFn)(u8 actor_idx, s32 mode, u32 flags);
typedef s16 (*BhJavaSlopeSampleFn)(u8 actor_idx, s16 angle);

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhJavaAddrConv {
    uintptr_t addr;
    void *ptr;
    s32 *raw_words;
    s16 *pos_ptr;
} BhJavaAddrConv;

/* 8-byte lava pool descriptor entry anchored at gJavaData_0003. */
typedef struct BhJavaLavaPool {
    s16 handle;                 /* 0x00: Active pool object handle (-3 when inactive) */
    s16 pos_x;                  /* 0x02: World X coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 kind;                   /* 0x06: Pool size/type parameter passed to Java_Task_001 */
} BhJavaLavaPool;

/* 4-byte per-era fog range entry anchored at gBhConst_0009. */
typedef struct BhJavaFogRangeEntry {
    s16 near_dist;              /* 0x00: Fog near clip distance */
    s16 far_dist;               /* 0x02: Fog far clip distance */
} BhJavaFogRangeEntry;

/* 0x18-byte per-era weather/fog flag entry anchored at gBhConst_0008. */
typedef struct BhJavaStageConfig {
    u8 fog_height_override;     /* 0x00: When zero in weather mode 2, scales fog near distance by height */
    u8 data_01[0x17];           /* 0x01..0x17: Remaining per-era configuration bytes */
} BhJavaStageConfig;

/* Active player/vehicle work record referenced by gBhState_0019. */
typedef struct EraJavaStateBhJavaPlayerView {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Intermediate transform and physics fields */
    u8 vehicle_type;            /* 0x1A: Active vehicle/player archetype index (0 when on foot) */
    u8 data_1B[5];              /* 0x1B..0x1F: Trailing status bytes */
} EraJavaStateBhJavaPlayerView;

/* 0x18-byte building slot entry anchored at gBhState_0015. */
typedef struct EraJavaStateBhJavaBuildingSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x12];           /* 0x06..0x17: Remaining building state fields */
} EraJavaStateBhJavaBuildingSlot;

/* 0x50-byte actor slot entry anchored at gBhState_0007. */
typedef struct EraJavaStateBhJavaActor {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    s16 roll_08;                /* 0x08: Lateral tilt angle */
    s16 pitch_0A;               /* 0x0A: Longitudinal slope angle */
    s16 root_part_idx;          /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 base_yaw;               /* 0x0E: Base heading / target yaw */
    s16 slot_10;                /* 0x10: Vertical velocity / countdown threshold */
    s16 speed_12;               /* 0x12: Forward speed */
    s16 home_x;                 /* 0x14: Anchor X coordinate */
    s16 home_y;                 /* 0x16: Anchor Y coordinate */
    s16 home_z;                 /* 0x18: Anchor Z coordinate */
    u8 aux_idx;                 /* 0x1A: Index into 0x68-byte gArenaWork_0010 table */
    u8 slot_1B;                 /* 0x1B: Inherited actor parameter byte */
    u8 data_1C[2];              /* 0x1C..0x1D: Intermediate actor bytes */
    s16 cooldown;               /* 0x1E: Frame countdown timer */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 slot_24;                 /* 0x24: Effect slot handle */
    u8 slot_25;                 /* 0x25: Reserved actor index */
    u8 timer_26;                /* 0x26: Phase step / attack charge counter */
    u8 data_27[5];              /* 0x27..0x2B: Intermediate actor bytes */
    s16 age_counter;            /* 0x2C: Sequence / countdown timer */
    s16 spawn_x;                /* 0x2E: Spawn origin X coordinate */
    s16 spawn_y;                /* 0x30: Spawn origin Y coordinate */
    s16 spawn_z;                /* 0x32: Spawn origin Z coordinate */
    u8 data_34[2];              /* 0x34..0x35: Intermediate actor bytes */
    u8 anim_step;               /* 0x36: Animation sequence step */
    u8 data_37[3];              /* 0x37..0x39: Intermediate actor bytes */
    s16 prev_slot_10;           /* 0x3A: Previous slot_10 value */
    u8 child_actor_idx;         /* 0x3C: Spawned child actor index */
    s8 init_flag;               /* 0x3D: Initialization marker */
    u8 data_3E[9];              /* 0x3E..0x46: Intermediate actor bytes */
    u8 status_47;               /* 0x47: Ground / collision status bitfield */
    s16 ready_y;                /* 0x48: Deferred target Y / launch readiness */
    u8 data_4A[6];              /* 0x4A..0x4F: Trailing actor bytes */
} EraJavaStateBhJavaActor;

/* 0x10-byte articulated part entry anchored at gArenaWork_0002. */
typedef struct EraJavaStateBhJavaPart {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u16 angle_06;               /* 0x06: Primary joint rotation angle */
    u16 rot_08;                 /* 0x08: Secondary rotation angle */
    u16 yaw_0A;                 /* 0x0A: Joint yaw angle */
    s8 child_c;                 /* 0x0C: Linked child part index C */
    s8 child_d;                 /* 0x0D: Linked child part index D */
    s16 state_0E;               /* 0x0E: Part state flag */
} EraJavaStateBhJavaPart;

/* 0x68-byte auxiliary actor archetype entry anchored at gArenaWork_0010. */
typedef struct EraJavaStateBhJavaActorType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype bytes */
    s16 debris_id;              /* 0x0C: Base hit radius / debris scale (gArenaWork_0011) */
    u8 data_0E[0x12];           /* 0x0E..0x1F: Intermediate archetype bytes */
    s16 world_off_x;            /* 0x20: Computed world offset X */
    s16 world_off_y;            /* 0x22: Computed world offset Y */
    s16 world_off_z;            /* 0x24: Computed world offset Z */
    u8 data_26[0x1A];           /* 0x26..0x3F: Intermediate archetype bytes */
    s16 launch_speed;           /* 0x40: Launch forward speed (gArenaWork_0057) */
    u8 data_42[0x26];           /* 0x42..0x67: Trailing archetype bytes */
} EraJavaStateBhJavaActorType;

/* 0x70-byte player/vehicle archetype entry anchored at gArenaWork_0018. */
typedef struct BhJavaVehicleType {
    s16 hit_radius;             /* 0x00: Vehicle/player collision radius */
    u8 data_02[0x6E];           /* 0x02..0x6F: Remaining archetype fields */
} BhJavaVehicleType;

/* 32-bit 3D vector used for SceneAnd_080 world-space output coordinates. */
typedef struct BhJavaVec3i {
    s32 x;
    s32 y;
    s32 z;
} BhJavaVec3i;

#endif /* ERAS_ERA_JAVA_STATE_H */
