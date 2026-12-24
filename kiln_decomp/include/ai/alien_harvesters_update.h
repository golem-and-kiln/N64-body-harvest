#ifndef AI_ALIEN_HARVESTERS_UPDATE_H
#define AI_ALIEN_HARVESTERS_UPDATE_H

#include "common.h"

/* Walker slot allocation limits and sentinels (gArenaWork_0514 / gArenaWork_0515). */
#define BH_WALKER_MAX_COUNT              8
#define BH_WALKER_MAX_LEGS               8
#define BH_WALKER_SLOTS_LIMIT_9          9U
#define BH_WALKER_CONFIG_COUNT           12
#define BH_WALKER_SLOT_ALLOCATED         (-1)
#define BH_WALKER_ALL_SLOTS              (-1)

/* Walker gait and collapse modes in BhWalker.mode_flags (gArenaWork_0518). */
#define BH_WALKER_MODE_NONE              0x00U
#define BH_WALKER_MODE_WALK_1            0x01U
#define BH_WALKER_MODE_COLLAPSE_2        0x02U
#define BH_WALKER_MODE_DETACH_4          0x04U
#define BH_WALKER_MODE_COLLAPSE_8        0x08U
#define BH_WALKER_MODE_IDLE_10           0x10U
#define BH_WALKER_FLAG_CUSTOM_FACING     0x80U

/* Walker leg states in BhWalkerLeg.leg_state (offset 0x23). */
typedef enum BhWalkerLegState {
    BH_LEG_STATE_ACTIVE    = 0,
    BH_LEG_STATE_DETACHING = 1,
    BH_LEG_STATE_DETACHED  = 2
} BhWalkerLegState;

/* Kinematic trig, speed, and collapse thresholds. */
#define BH_WALKER_TRIG_SCALE             32768.0
#define BH_WALKER_ANGLE_QUARTER          0x4000
#define BH_WALKER_SPEED_DIVISOR          8
#define BH_WALKER_MOVE_SPEED_THRESHOLD   0x0D
#define BH_WALKER_HEAVY_THRESHOLD        0x64
#define BH_WALKER_FALL_VEL_FAST          0x1E
#define BH_WALKER_FALL_VEL_SLOW          0x3C
#define BH_WALKER_STEP_METRIC_THRESH     0x33
#define BH_WALKER_STEP_SCALE_SMALL       3.0f
#define BH_WALKER_STEP_SCALE_LARGE       2.0f

/* 0x24-byte articulated leg entry inside BhWalker.legs[]. */
typedef struct AlienHarvestersUpdateBhWalkerLeg {
    s16 foot_start_x;               /* 0x00: Foot X position at start of step */
    s16 foot_cur_y;                 /* 0x02: Current foot Y elevation */
    s16 foot_start_z;               /* 0x04: Foot Z position at start of step */
    s16 foot_target_x;              /* 0x06: Target foot X position for next step */
    s16 foot_target_z;              /* 0x08: Target foot Z position for next step */
    s16 foot_cur_x;                 /* 0x0A: Current interpolated foot X position */
    s16 foot_cur_z;                 /* 0x0C: Current interpolated foot Z position */
    s16 knee_x;                     /* 0x0E: Solved IK knee joint X position */
    s16 knee_y;                     /* 0x10: Solved IK knee joint Y elevation */
    s16 knee_z;                     /* 0x12: Solved IK knee joint Z position */
    s16 hip_start_x;                /* 0x14: Hip socket X at start of step */
    s16 hip_cur_y;                  /* 0x16: Current hip socket Y elevation */
    s16 hip_start_z;                /* 0x18: Hip socket Z at start of step */
    s16 hip_target_x;               /* 0x1A: Target hip socket X position */
    s16 hip_target_z;               /* 0x1C: Target hip socket Z position */
    s16 hip_cur_x;                  /* 0x1E: Current interpolated hip socket X */
    s16 hip_cur_z;                  /* 0x20: Current interpolated hip socket Z */
    u8 debris_fx_id;                /* 0x22: Detached-leg debris effect slot */
    u8 leg_state;                   /* 0x23: Leg attachment state (BhWalkerLegState) */
} AlienHarvestersUpdateBhWalkerLeg;

/* 0x170-byte alien walker instance in gArenaWork_0516. */
typedef struct AlienHarvestersUpdateBhWalker {
    s32 pos_start_x;                /* 0x00: Body X at start of step cycle */
    s32 pos_start_z;                /* 0x04: Body Z at start of step cycle */
    s32 pos_target_x;               /* 0x08: Projected target body X */
    s32 pos_target_z;               /* 0x0C: Projected target body Z */
    s32 pos_cur_x;                  /* 0x10: Current interpolated body X */
    s32 pos_cur_z;                  /* 0x14: Current interpolated body Z */
    s16 move_yaw;                   /* 0x18: Movement heading angle */
    s16 facing_yaw;                 /* 0x1A: Independent body facing angle */
    s16 stride_length;              /* 0x1C: Projected stride distance */
    s16 step_tick;                  /* 0x1E: Current tick within gait cycle */
    s16 aux_param;                  /* 0x20: Auxiliary parameter (gArenaWork_0517) */
    u8 mode_flags;                  /* 0x22: Gait/collapse mode and flags (gArenaWork_0518) */
    u8 config_id;                   /* 0x23: Index into active BhWalkerConfig table */
    AlienHarvestersUpdateBhWalkerLeg legs[BH_WALKER_MAX_LEGS]; /* 0x24..0x143: Articulated leg slots */
    u8 actor_idx;                   /* 0x144: Owner actor index in gBhState_0007 */
    u8 slot_145[0x23];              /* 0x145..0x167: Reserved walker state bytes */
    u8 collapse_tick;               /* 0x168: Frame counter during collapse/detachment */
    u8 slot_169;                    /* 0x169: Reserved alignment byte before body_y */
    s16 body_y;                     /* 0x16A: Body elevation during idle/collapse */
    s16 fall_vel_y;                 /* 0x16C: Vertical velocity during collapse */
    s16 slot_16e;                   /* 0x16E: Trailing halfword in walker entry */
} AlienHarvestersUpdateBhWalker;

/* 0x16-byte walker archetype configuration in gArenaWork_0797. */
typedef struct BhWalkerConfig {
    s16 upper_leg_len;              /* 0x00: Upper leg segment length for IK */
    s16 lower_leg_len;              /* 0x02: Lower leg segment length for IK */
    s16 hip_radius;                 /* 0x04: Horizontal radius from body center to hip */
    s16 foot_radius;                /* 0x06: Horizontal radius from body center to foot */
    s16 leg_scale;                  /* 0x08: Walker leg/size scale parameter */
    s16 collapse_threshold;         /* 0x0A: Size threshold selecting collapse fall speed */
    u8 leg_count;                   /* 0x0C: Active leg count (even, up to 8) */
    u8 slot_0d;                     /* 0x0D: Reserved config byte */
    s16 base_leg_angle;             /* 0x0E: Initial angular offset of first leg pair */
    s16 leg_angle_step;             /* 0x10: Angular spacing between leg pairs */
    u8 half_cycle_ticks;            /* 0x12: Ticks per half gait cycle */
    u8 step_lift_height;            /* 0x13: Peak foot lift height during step */
    u16 render_style;               /* 0x14: Leg rendering/impact style flags */
} BhWalkerConfig;

/* 0x108-byte per-era table of 12 walker configurations in gGameData_0367. */
typedef struct BhWalkerEraTable {
    BhWalkerConfig configs[BH_WALKER_CONFIG_COUNT];
} BhWalkerEraTable;

/* 0x50-byte actor slot view in gBhState_0007. */
typedef struct BhWalkerActorView {
    s16 pos_x;                      /* 0x00: Actor world X position */
    s16 pos_y;                      /* 0x02: Actor world Y position */
    s16 pos_z;                      /* 0x04: Actor world Z position */
    u8 slot_06[6];                  /* 0x06..0x0B: Intermediate actor fields */
    s16 root_part_idx;              /* 0x0C: Root index into articulated part table */
    u8 slot_0e[0x0C];               /* 0x0E..0x19: Intermediate actor fields */
    u8 type_id;                     /* 0x1A: Actor archetype index */
    u8 slot_1b[0x35];               /* 0x1B..0x4F: Remaining actor fields */
} BhWalkerActorView;

/* 0x10-byte part node Y-offset entry starting at gArenaWork_0225. */
typedef struct BhWalkerPartY {
    s16 pos_y;                      /* 0x00: Local Y offset of articulated part */
    u8 slot_02[0x0E];               /* 0x02..0x0F: Remaining part node fields */
} BhWalkerPartY;

/* 0x68-byte actor archetype metric entry starting at gArenaWork_0015. */
typedef struct BhWalkerActorTypeStep {
    s16 step_metric;                /* 0x00: Maximum step height metric */
    u8 slot_02[0x66];               /* 0x02..0x67: Remaining archetype fields */
} BhWalkerActorTypeStep;

#endif /* AI_ALIEN_HARVESTERS_UPDATE_H */
