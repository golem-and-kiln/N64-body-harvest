#ifndef ERAS_ERA_JAVA_UPDATE_H
#define ERAS_ERA_JAVA_UPDATE_H

#include "common.h"

/* Actor state bitmasks in BhJavaActor.flags (gBhState_0030). */
#define BH_JAVA_FLAG_RANGE_NEAR          0x00000040U /* Close-range engagement flag */
#define BH_JAVA_FLAG_RANGE_FAR           0x00000100U /* Long-range / grounded mode flag */
#define BH_JAVA_FLAG_MODE_0140           0x00000140U /* Combined close-range + far bitmask */
#define BH_JAVA_FLAG_ACTIVE_MASK         0x00000600U /* Active/alive bitmask checked on death/burst */
#define BH_JAVA_FLAG_RANGE_MID           0x00000800U /* Mid-range flight mode flag */
#define BH_JAVA_FLAG_MODE_0840           0x00000840U /* Combined mid + close mode mask */
#define BH_JAVA_FLAG_BIT_1000            0x00001000U /* Active attack / leap / animation phase bit */
#define BH_JAVA_FLAG_BIT_2000            0x00002000U /* Secondary attack / lethal impact bit */
#define BH_JAVA_FLAG_BIT_4000            0x00004000U /* Alternate limb attack bit */
#define BH_JAVA_FLAG_BIT_6000            0x00006000U /* Combined 0x2000 | 0x4000 limb attack mask */
#define BH_JAVA_FLAG_BIT_8000            0x00008000U /* Active melee / strike sequence bit */
#define BH_JAVA_FLAG_BIT_C000            0x0000C000U /* Combined 0x4000 | 0x8000 strike guard mask */
#define BH_JAVA_FLAG_INITIALIZED         0x00100000U /* Death/spawn initialization complete bit */
#define BH_JAVA_FLAG_WATER_ALT           0x08000000U /* Selects alternate dive / limb attack behavior */
#define BH_JAVA_FLAG_AIRBORNE            0x40000000U /* Airborne / elevated / active flight bit */

/* Actor status bitmasks in BhJavaActor.status_flags (offset 0x47). */
#define BH_JAVA_STATUS_GROUNDED          0x01U       /* Actor is grounded / using alternate grid path */
#define BH_JAVA_STATUS_BIT_08            0x08U       /* Instant detonation bit in Java_Task_048 */

/* Fixed-point trig scale, angle constants, and actor sentinels. */
#define BH_JAVA_FIXED16_SCALE            32768.0
#define BH_JAVA_ANGLE_OCTANT             0x2000
#define BH_JAVA_ANGLE_QUARTER            0x4000
#define BH_JAVA_ANGLE_THREE_OCTANTS      0x6000
#define BH_JAVA_ACTOR_NONE               0xFFU
#define BH_JAVA_PART_NONE                (-1)
#define BH_JAVA_TYPE_PARENT_26           0x1AU

/* Java actor thresholds, radii, and timer constants. */
#define BH_JAVA_WATER_DEPTH_OFFSET       0x14
#define BH_JAVA_WATER_SPLASH_OFFSET      5
#define BH_JAVA_HOP_MIN_SPEED            0x81
#define BH_JAVA_HOP_CHANCE_MAX           0x3E8
#define BH_JAVA_HOP_TERRAIN_MASK         0x1000U
#define BH_JAVA_RANGE_FAR_SQ             0x225511
#define BH_JAVA_RANGE_MID_SQ             0x0F4241
#define BH_JAVA_STRIKE_DIST_SQ           0x01D4C0
#define BH_JAVA_FLY_FLAP_MAX             0x20U
#define BH_JAVA_FLY_FLAP_CAP             0x21U
#define BH_JAVA_MELEE_RANGE              0x64
#define BH_JAVA_CHASE_RANGE_MIN          0x73
#define BH_JAVA_CHASE_RANGE_MAX          0x79
#define BH_JAVA_WING_SWING_AMPLITUDE     4000.0
#define BH_JAVA_WING_SWING_RATE          0x7D0U
#define BH_JAVA_BURST_OFFSET_RADIUS      6.0
#define BH_JAVA_LIMB_REACH_A             120.0
#define BH_JAVA_LIMB_REACH_B             188.0
#define BH_JAVA_DEBRIS_TILT_SCALE        15.0

/* Kinematic step codes returned by WorldGrid_075 / WorldGrid_076. */
typedef enum BhJavaGridStep {
    BH_JAVA_GRID_STEP_2  = 2,
    BH_JAVA_GRID_STEP_3  = 3,
    BH_JAVA_GRID_STEP_5  = 5,
    BH_JAVA_GRID_STEP_8  = 8,
    BH_JAVA_GRID_STEP_10 = 10
} BhJavaGridStep;

/* Typed function-pointer adapters for shared functions whose bh_prototypes.h types omit args/return. */
typedef s32 (*BhJavaCameraQueryFn)(u8 actor_idx, s16 part_idx, s32 angle_range);
typedef s32 (*BhJavaMoveQueryFn)(u8 actor_idx, s32 dir, u32 speed);
typedef void *(*BhJavaFindNodePtrFn)(u8 actor_idx, s16 part_idx);
typedef void (*BhJavaCameraModeFn)(u8 actor_idx, s32 param_a, s32 param_b, s32 param_c, s32 param_d);
typedef void (*BhJavaSpawnBeamFn)(s16 pos_x, s16 pos_y, s16 pos_z, s32 param_a, s32 param_b);
typedef s8 (*BhJavaWorldGridStep76Fn)(s32 actor_idx, u8 part_count, s32 end_frame, s16 *part_indices, const void *anim_table);

/* Union for converting a 32-bit guest entity address to a host pointer without pointer casts. */
typedef union BhJavaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhJavaAddrConv;

/* 0x10-byte animation keyframe entry in gJavaData_0011 / gJavaData_0012. */
typedef struct BhJavaKeyframe {
    u8 data[0x10];                  /* 0x00..0x0F: Packed keyframe payload */
} BhJavaKeyframe;

/* Runtime view of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct EraJavaUpdateBhJavaPlayerView {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    u8 slot_06[0x14];               /* 0x06..0x19: Intermediate player fields */
    u8 type_id;                     /* 0x1A: Vehicle/player archetype index */
} EraJavaUpdateBhJavaPlayerView;

/* 0x50-byte actor slot entry in gBhState_0007 (flags alias at gBhState_0030). */
typedef struct EraJavaUpdateBhJavaActor {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    s16 yaw;                        /* 0x06: Facing yaw angle */
    s16 rot_x;                      /* 0x08: Local X/pitch rotation */
    u16 rot_y;                      /* 0x0A: Local Y/roll rotation */
    s16 root_part_idx;              /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 slot_0e;                    /* 0x0E: Grid/angle threshold parameter */
    s16 vert_vel;                   /* 0x10: Vertical velocity / dive displacement */
    s16 speed;                      /* 0x12: Forward speed */
    Vec3s aux_vec;                  /* 0x14..0x19: Target/spin/saved offset vector */
    u8 type_id;                     /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b;                     /* 0x1B: Reserved actor byte */
    s16 health;                     /* 0x1C: Current actor hit points */
    s16 timer;                      /* 0x1E: General frame countdown timer */
    u32 flags;                      /* 0x20: Actor state bitmask (gBhState_0030) */
    u8 fx_slot;                     /* 0x24: Active player/FX slot index */
    u8 parent_idx;                  /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 step_index;                  /* 0x26: Sub-step / flap / active part index */
    u8 slot_27[3];                  /* 0x27..0x29: Reserved actor bytes */
    s16 angle_phase;                /* 0x2A: Signed phase / oscillation angle */
    s16 phase_timer;                /* 0x2C: Phase / sequence countdown timer */
    u8 slot_2e[6];                  /* 0x2E..0x33: Reserved actor bytes */
    s16 cooldown;                   /* 0x34: Attack cooldown timer */
    u8 anim_phase;                  /* 0x36: Keyframe animation step index */
    u8 slot_37[5];                  /* 0x37..0x3B: Reserved actor bytes */
    s8 attack_timer;                /* 0x3C: Attack sequence countdown timer */
    u8 slot_3d[0x0A];               /* 0x3D..0x46: Reserved actor bytes */
    u8 status_flags;                /* 0x47: Terrain/death status bitmask */
    s16 attack_armed;               /* 0x48: Armed attack trigger state */
    u8 slot_4a;                     /* 0x4A: Reserved actor byte */
    u8 burst_step;                  /* 0x4B: Secondary melee/burst step counter */
    u8 slot_4c[2];                  /* 0x4C..0x4D: Reserved actor bytes */
    s8 has_los;                     /* 0x4E: Line-of-sight engagement flag */
    u8 slot_4f;                     /* 0x4F: Trailing reserved byte */
} EraJavaUpdateBhJavaActor;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct BhJavaPartNode {
    s16 pos_x;                      /* 0x00: Local X offset */
    s16 pos_y;                      /* 0x02: Local Y offset */
    s16 pos_z;                      /* 0x04: Local Z offset */
    u16 rot_z;                      /* 0x06: Joint Z/spin angle (gArenaWork_0003) */
    u16 rot_x;                      /* 0x08: Joint X/roll angle */
    u16 rot_y;                      /* 0x0A: Joint Y/pitch angle */
    s8 child_idx;                   /* 0x0C: Child part index (gArenaWork_0005) */
    s8 sibling_idx;                 /* 0x0D: Sibling part index (gArenaWork_0044) */
    s16 anim_active;                /* 0x0E: Active animation flag/timer (gArenaWork_0045) */
} BhJavaPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct EraJavaUpdateBhJavaActorType {
    u8 slot_00[0x0C];               /* 0x00..0x0B: Leading archetype fields */
    u16 explosion_scale;            /* 0x0C: Explosion/blast scale (gArenaWork_0011) */
    u8 slot_0e[0x12];               /* 0x0E..0x1F: Intermediate archetype fields */
    Vec3s target_offset;            /* 0x20..0x25: Aim/strike target offset */
    u8 slot_26[6];                  /* 0x26..0x2B: Intermediate archetype fields */
    Vec3s probe_offset;             /* 0x2C..0x31: Collision/attack probe offset */
    u8 slot_32[8];                  /* 0x32..0x39: Intermediate archetype fields */
    u16 max_health;                 /* 0x3A: Maximum actor hit points */
    u8 slot_3c[4];                  /* 0x3C..0x3F: Intermediate archetype fields */
    s16 move_speed;                 /* 0x40: Chase movement speed (gArenaWork_0057) */
    u8 slot_42[0x26];               /* 0x42..0x67: Trailing archetype fields */
} EraJavaUpdateBhJavaActorType;

/* 0x70-byte player/vehicle archetype entry in gArenaWork_0018. */
typedef struct EraJavaUpdateBhJavaVehicleType {
    s16 hit_radius;                 /* 0x00: Collision radius threshold */
    u8 slot_02[0x6E];               /* 0x02..0x6F: Remaining vehicle archetype fields */
} EraJavaUpdateBhJavaVehicleType;

#endif /* ERAS_ERA_JAVA_UPDATE_H */
