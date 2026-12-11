#ifndef ERAS_ERA_COMET_DISPATCH_H
#define ERAS_ERA_COMET_DISPATCH_H

#include "common.h"

/* Table strides and boss archetype index used by Comet era dispatch tasks. */
#define BH_COMET_ACTOR_STRIDE          0x50U
#define BH_COMET_PART_STRIDE           0x10U
#define BH_COMET_ENEMY_DEF_STRIDE      0x68U
#define BH_COMET_BOSS_TYPE_INDEX       27U

/* World bounding box limits checked by Comet_Task_060. */
#define BH_COMET_ARENA_MIN_X           (-0x4800)
#define BH_COMET_ARENA_MAX_X           (-0x33FF)
#define BH_COMET_ARENA_MIN_Z           (-0x0B00)
#define BH_COMET_ARENA_MAX_Z           0x0B01

/* Actor state flag bits in BhCometActor.flags. */
#define BH_COMET_FLAG_MOVE_STEP        0x00000040U
#define BH_COMET_FLAG_CHASE_FAR        0x00000100U
#define BH_COMET_FLAG_HOLD_DIST        0x00000800U
#define BH_COMET_FLAG_ACTION_1000      0x00001000U
#define BH_COMET_FLAG_ACTION_2000      0x00002000U
#define BH_COMET_FLAG_ACTION_4000      0x00004000U
#define BH_COMET_FLAG_ACTION_MASK      (BH_COMET_FLAG_ACTION_1000 | BH_COMET_FLAG_ACTION_2000 | BH_COMET_FLAG_ACTION_4000)
#define BH_COMET_FLAG_ACTION_8000      0x00008000U
#define BH_COMET_FLAG_ACTIVE           0x00100000U
#define BH_COMET_FLAG_LOW_HP_WARNED    0x00200000U
#define BH_COMET_FLAG_ALT_BEHAVIOR     0x00400000U

/* Enemy definition flags in BhCometEnemyDef.def_flags. */
#define BH_COMET_DEF_TRACK_PLAYER      0x00002000U

/* Actor motion, angle, and timing constants. */
#define BH_COMET_ANGLE_MASK            0xFFFFU
#define BH_COMET_QUARTER_TURN          0x4000
#define BH_COMET_HALF_TURN             0x8000
#define BH_COMET_TRIG_SCALE            32768.0
#define BH_COMET_VEL_DECAY             0x0100
#define BH_COMET_VEL_CLAMP             0x1964
#define BH_COMET_PART_ROT_LIMIT        0x1194
#define BH_COMET_PART_ROT_STEP         0x0064
#define BH_COMET_POD_DETACHED          (-5)
#define BH_COMET_BOSS_TIMER_RESET      0x7D00
#define BH_COMET_BOSS_SCALE_INV        0.00390625

/* Random animation variant selected each frame in Comet_Task_061. */
typedef enum BhCometAnimRoll {
    BH_COMET_ANIM_ROLL_A = 0,
    BH_COMET_ANIM_ROLL_B = 1,
    BH_COMET_ANIM_ROLL_C = 2
} BhCometAnimRoll;

/* WorldGrid_075 step return codes handled in Comet_Task_070. */
typedef enum BhCometBossSeqStep {
    BH_COMET_BOSS_STEP_A = 3,
    BH_COMET_BOSS_STEP_B = 5,
    BH_COMET_BOSS_STEP_C = 6,
    BH_COMET_BOSS_STEP_D = 9
} BhCometBossSeqStep;

/* Union for converting a 32-bit guest pointer integer into a void pointer without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* 0x50-byte actor slot in gBhState_0007. */
typedef struct BhCometActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    s16 yaw;                     /* 0x06: Facing yaw angle */
    s16 vel_z;                   /* 0x08: Horizontal Z velocity */
    s16 vel_x;                   /* 0x0A: Horizontal X velocity */
    s16 part_index;              /* 0x0C: Root index in gArenaWork_0002 */
    s16 aim_yaw;                 /* 0x0E: Heading/aim yaw angle */
    s16 vel_y;                   /* 0x10: Vertical velocity */
    s16 speed;                   /* 0x12: Forward speed */
    u8 data_14[6];               /* 0x14..0x19: Intermediate actor fields */
    u8 type_id;                  /* 0x1A: Index into 0x68-byte gArenaWork_0010 table */
    u8 slot_1b;                  /* 0x1B: Reserved byte */
    s16 health;                  /* 0x1C: Current hit points */
    s16 timer_1e;                /* 0x1E: Action cooldown countdown */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 data_24[2];               /* 0x24..0x25: Reserved bytes */
    u8 timer_26;                 /* 0x26: Phase countdown / mode selector */
    u8 data_27[5];               /* 0x27..0x2B: Reserved bytes */
    s16 prev_speed;              /* 0x2C: Previous speed or reset counter */
    u8 data_2e[8];               /* 0x2E..0x35: Reserved bytes */
    u8 seq_step;                 /* 0x36: Boss scripted sequence step */
    u8 data_37[3];               /* 0x37..0x39: Reserved bytes */
    s16 hover_idle_3a;           /* 0x3A: Non-zero when horizontal velocity is zero */
    s8 phase_3c;                 /* 0x3C: Patrol timer or left pod slot (-5 if detached) */
    s8 pod_slot_3d;              /* 0x3D: Right pod slot (-5 if detached) */
    u8 data_3e[9];               /* 0x3E..0x46: Reserved bytes */
    u8 anim_flags;               /* 0x47: Auxiliary motion/hit flags */
    s16 phase_48;                /* 0x48: Oscillation / wing sweep phase */
    u8 data_4a[4];               /* 0x4A..0x4D: Reserved bytes */
    s8 target_valid;             /* 0x4E: Non-zero when target is locked */
    u8 slot_4f;                  /* 0x4F: Trailing alignment byte */
} BhCometActor;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct BhCometPart {
    s16 pos_x;                   /* 0x00: Local X offset */
    s16 pos_y;                   /* 0x02: Local Y offset */
    s16 pos_z;                   /* 0x04: Local Z offset */
    s16 rot_x;                   /* 0x06: Local X rotation */
    u16 rot_y;                   /* 0x08: Local Y rotation */
    u16 rot_z;                   /* 0x0A: Local Z rotation */
    s8 child_idx;                /* 0x0C: Child part index */
    s8 next_idx;                 /* 0x0D: Sibling part index */
    u16 slot_0e;                 /* 0x0E: Trailing part field */
} BhCometPart;

/* 0x68-byte enemy/boss archetype entry in gArenaWork_0010. */
typedef struct BhCometEnemyDef {
    u8 data_00[0x08];            /* 0x00..0x07: Leading archetype fields */
    s32 hit_radius_sq;           /* 0x08: Scaled collision radius squared */
    s16 hit_radius;              /* 0x0C: Scaled collision radius (gArenaWork_0011) */
    u8 data_0e[0x0E];            /* 0x0E..0x1B: Intermediate archetype fields */
    s32 anim_state;              /* 0x1C: Selected animation state ID */
    s16 target_off_x;            /* 0x20: Local target offset X */
    s16 target_off_y;            /* 0x22: Local target offset Y */
    s16 target_off_z;            /* 0x24: Local target offset Z */
    u8 data_26[0x0E];            /* 0x26..0x33: Intermediate archetype fields */
    s16 param_34;                /* 0x34: Scaled boss parameter A */
    s16 param_36;                /* 0x36: Scaled boss parameter B */
    s16 param_38;                /* 0x38: Scaled boss parameter C */
    u16 max_health;              /* 0x3A: Maximum actor hit points */
    u8 data_3c[2];               /* 0x3C..0x3D: Reserved halfword */
    s16 decel_step;              /* 0x3E: Deceleration step (gArenaWork_0013) */
    s16 accel_denom;             /* 0x40: Acceleration divisor */
    u8 data_42[0x12];            /* 0x42..0x53: Intermediate archetype fields */
    u32 def_flags;               /* 0x54: Archetype behavior flags (gArenaWork_0038) */
    s16 height_offset;           /* 0x58: Hover height clearance (gArenaWork_0015) */
    u8 data_5a[0x0E];            /* 0x5A..0x67: Trailing archetype fields */
} BhCometEnemyDef;

/* Active player/vehicle work view pointed to by gBhState_0019. */
typedef struct BhCometPlayer {
    s16 pos_x;                   /* 0x00: Player world X */
    s16 pos_y;                   /* 0x02: Player world Y */
    s16 pos_z;                   /* 0x04: Player world Z */
} BhCometPlayer;

/* 6-byte local offset entry stored in gCometData_0025. */
typedef struct BhCometOffset3s {
    s16 x;                       /* 0x00: Local X offset */
    s16 y;                       /* 0x02: Local Y offset */
    s16 z;                       /* 0x04: Local Z offset */
} BhCometOffset3s;

#endif /* ERAS_ERA_COMET_DISPATCH_H */
