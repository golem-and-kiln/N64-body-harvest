#ifndef ERAS_ERA_JAVA_LOGIC_H
#define ERAS_ERA_JAVA_LOGIC_H

#include "common.h"

/* Actor index masking and bitmasks in BhJavaActor.flags. */
#define BH_JAVA_ACTOR_INDEX_MASK        0xFFU
#define BH_JAVA_FLAG_CLOSE_RANGE        0x00000040U
#define BH_JAVA_FLAG_ACTIVE_1000        0x00001000U
#define BH_JAVA_FLAG_LIMB_A             0x00002000U
#define BH_JAVA_FLAG_LIMB_B             0x00004000U
#define BH_JAVA_FLAG_INITIALIZED        0x00100000U
#define BH_JAVA_FLAG_LINKED_CHILD       0x00400000U
#define BH_JAVA_FLAG_WATER_ALT          0x08000000U
#define BH_JAVA_FLAG_AIRBORNE           0x40000000U
#define BH_JAVA_FLAG_ALT_CLOSE          (BH_JAVA_FLAG_WATER_ALT | BH_JAVA_FLAG_CLOSE_RANGE)

/* Archetype flag bitmask in BhJavaActorType.flags_54. */
#define BH_JAVA_TYPE_FLAG_0004          0x00000004U

/* Airborne scatter and ground clearance constants for Java_Task_096. */
#define BH_JAVA_AIRBORNE_LANE_MOD       7
#define BH_JAVA_AIRBORNE_YAW_STEP       0xC8
#define BH_JAVA_AIRBORNE_YAW_BIAS       0x276
#define BH_JAVA_AIRBORNE_ROLL_STEP      0xFA
#define BH_JAVA_AIRBORNE_ROLL_BIAS      0x64
#define BH_JAVA_PARENT_TIMER_SET_ALT    0xA0
#define BH_JAVA_PARENT_TIMER_CLR_CLOSE  0x0A
#define BH_JAVA_PARENT_TIMER_GRID_MAX   0xA0
#define BH_JAVA_SCENE_RANGE_MIN         0x0190
#define BH_JAVA_SCENE_RANGE_MAX         0x1F40
#define BH_JAVA_BUILDING_RADIUS         0xFA
#define BH_JAVA_FLOOR_CLEARANCE         0xC8
#define BH_JAVA_CAM_RANGE_LIMIT         0x0800U
#define BH_JAVA_CAM_EFFECT_PARAM        0x10U
#define BH_JAVA_COOLDOWN_RELOAD         5

/* Wave/SFX IDs and state timer targets for Java_Task_097..102. */
#define BH_JAVA_WAVE_000F               0x0F
#define BH_JAVA_WAVE_0011               0x11
#define BH_JAVA_TIMER_STAGE_1           1
#define BH_JAVA_TIMER_STAGE_2           2
#define BH_JAVA_TIMER_STAGE_STEP        4
#define BH_JAVA_TIMER_BURST_DELAY       0xAA
#define BH_JAVA_TYPE_WORK14_VALUE       0x0400

/* Camera, HUD, and destructible effect parameters for Java_Task_097..102. */
#define BH_JAVA_CAM_DIST_20             0x14
#define BH_JAVA_CAM_MODE_3              3
#define BH_JAVA_CAM_PARAM_7             7
#define BH_JAVA_CAM_FLAG_1              1
#define BH_JAVA_GRID_MODE_2             2U
#define BH_JAVA_DEBRIS_KIND_8           8U
#define BH_JAVA_DEBRIS_KIND_0           0U
#define BH_JAVA_HUD_SPREAD_POS          0x7F
#define BH_JAVA_HUD_SPREAD_NEG          (-0x7F)
#define BH_JAVA_HUD_SCALE_100           0x64U
#define BH_JAVA_HUD_LIFE_255            0xFFU
#define BH_JAVA_HUD_COUNT_20            0x14U
#define BH_JAVA_HUD_SPEED_10            0x0AU
#define BH_JAVA_HUD_COLOR_255           0xFFU
#define BH_JAVA_HUD70_RADIUS            0x012C
#define BH_JAVA_HUD70_R                 0x8CU
#define BH_JAVA_HUD70_G                 0x8CU
#define BH_JAVA_HUD70_B                 0xC8U

/* Falling meteor / debris emitter constants for Java_Task_102. */
#define BH_JAVA_FALL_TIMER_MOD          200
#define BH_JAVA_FALL_TIMER_BASE         0x3C
#define BH_JAVA_FALL_STEP_Y             0x70
#define BH_JAVA_IMPACT_PARAM_A          0x32
#define BH_JAVA_IMPACT_PARAM_B          0x19
#define BH_JAVA_IMPACT_PARAM_C          0x5FU
#define BH_JAVA_SPARK_CHANCE_MOD        3
#define BH_JAVA_SPARK_RADIUS_MOD        150
#define BH_JAVA_SPARK_RADIUS_BASE       0x32
#define BH_JAVA_SPARK_MODE_2            2
#define BH_JAVA_FIXED16_MASK            0xFFFFU
#define BH_JAVA_FIXED16_SCALE           32768.0
#define BH_JAVA_BLAST_RADIUS            0x0190U

/* Typed function-pointer adapters for shared routines with wider binary ABIs. */
typedef void *(*BhJavaFindNodePtrFn)(u8 actor_idx, s16 part_idx);
typedef void (*BhJavaCameraModeFn)(u8 actor_idx, s32 param_a, s32 param_b, s32 param_c, s32 param_d);

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraJavaLogicBhJavaActor {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw;                /* 0x06: Facing yaw angle */
    s16 rot_x;              /* 0x08: Pitch angle */
    s16 rot_z;              /* 0x0A: Roll/tilt angle */
    s16 part_root;          /* 0x0C: Root index in gArenaWork_0002 */
    u8 slot_0e[0x0C];       /* 0x0E..0x19: Intermediate actor fields */
    u8 type_id;             /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b;             /* 0x1B: Reserved subtype byte */
    s16 health;             /* 0x1C: Current hit points */
    s16 cooldown;           /* 0x1E: Action cooldown timer */
    u32 flags;              /* 0x20: Actor state bitmask */
    u8 slot_24;             /* 0x24: Active sub-state flag */
    u8 parent_idx;          /* 0x25: Linked controller/parent slot index */
    u8 attack_counter;      /* 0x26: Attack step counter */
    u8 slot_27[5];          /* 0x27..0x2B: Intermediate actor fields */
    s16 state_timer;        /* 0x2C: Phase/sequence timer */
    u8 slot_2e[0x22];       /* 0x2E..0x4F: Trailing actor fields */
} EraJavaLogicBhJavaActor;

/* 0x50-byte group controller slot view in gBhState_0007. */
typedef struct EraJavaLogicBhJavaGroupSlot {
    u8 sub_actors[4];       /* 0x00..0x03: Linked sub-actor slot indices */
    u8 slot_04[0x4C];       /* 0x04..0x4F: Remaining group slot bytes */
} EraJavaLogicBhJavaGroupSlot;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct EraJavaLogicBhJavaPart {
    u8 slot_00[0x0C];       /* 0x00..0x0B: Offset and rotation fields */
    s8 child_idx;           /* 0x0C: Primary child part index */
    s8 sibling_idx;         /* 0x0D: Sibling part index */
    u16 slot_0e;            /* 0x0E: Trailing halfword */
} EraJavaLogicBhJavaPart;

/* 0x68-byte actor archetype descriptor in gArenaWork_0010. */
typedef struct EraJavaLogicBhJavaActorType {
    u8 slot_00[0x54];       /* 0x00..0x53: Leading archetype fields */
    u32 flags_54;           /* 0x54: Archetype runtime flag bitmask */
    u8 slot_58[0x10];       /* 0x58..0x67: Trailing archetype fields */
} EraJavaLogicBhJavaActorType;

/* 0x68-byte debris scale descriptor table at gArenaWork_0011 (+0x0C in archetype table). */
typedef struct EraJavaLogicBhJavaDebrisInfo {
    u16 debris_scale;       /* 0x00: Debris effect radius/scale */
    u8 slot_02[0x66];       /* 0x02..0x67: Remaining archetype entry bytes */
} EraJavaLogicBhJavaDebrisInfo;

/* 0x68-byte archetype auxiliary parameter table at gArenaWork_0014 (+0x42 in archetype table). */
typedef struct BhJavaTypeWork14 {
    s16 value_00;           /* 0x00: Archetype auxiliary parameter at +0x42 */
    u8 slot_02[0x66];       /* 0x02..0x67: Remaining archetype entry bytes */
} BhJavaTypeWork14;

#endif /* ERAS_ERA_JAVA_LOGIC_H */
