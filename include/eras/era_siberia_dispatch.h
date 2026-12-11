#ifndef ERAS_ERA_SIBERIA_DISPATCH_H
#define ERAS_ERA_SIBERIA_DISPATCH_H

#include "common.h"

/* Table strides and sentinel values for Siberia era actor and part tasks. */
#define BH_SIBERIA_ACTOR_STRIDE          0x50U
#define BH_SIBERIA_PART_STRIDE           0x10U
#define BH_SIBERIA_ENEMY_DEF_STRIDE      0x68U
#define BH_SIBERIA_PALETTE_STRIDE        3U
#define BH_SIBERIA_PART_CHAIN_MAX        12U
#define BH_SIBERIA_COUNTER_DISABLED      (-5)

/* Actor state bitmasks in BhSiberiaActor.flags. */
#define BH_SIBERIA_FLAG_STOP_ALIGN       0x00000010U
#define BH_SIBERIA_FLAG_ACTIVE_MASK      0x00000600U
#define BH_SIBERIA_FLAG_ATTACK_1000      0x00001000U
#define BH_SIBERIA_FLAG_ATTACK_2000      0x00002000U
#define BH_SIBERIA_FLAG_ATTACK_MASK      0x00003000U
#define BH_SIBERIA_FLAG_INIT_DONE        0x00100000U
#define BH_SIBERIA_FLAG_ALT_ATTACK       0x04000000U
#define BH_SIBERIA_FLAG_EMIT_SPARK       0x80000000U

/* Archetype capability flag in BhSiberiaEnemyDef.flags_54. */
#define BH_SIBERIA_DEF_FLAG_CLEAR_HUD    0x02000000U

/* Shared fixed-point angle, trig, and spatial thresholds. */
#define BH_SIBERIA_FULL_ANGLE_MASK       0xFFFFU
#define BH_SIBERIA_QUARTER_TURN          0x4000
#define BH_SIBERIA_HALF_TURN             0x8000
#define BH_SIBERIA_TRIG_SCALE            32768.0
#define BH_SIBERIA_PITCH_LIMIT           0x2000
#define BH_SIBERIA_PITCH_RATE            0x400
#define BH_SIBERIA_TILT_STEP             0x190
#define BH_SIBERIA_SIGHT_RANGE_1000      0x1000U
#define BH_SIBERIA_SIGHT_RANGE_2000      0x2000U
#define BH_SIBERIA_ENGAGE_DIST_MAX       0x7D0
#define BH_SIBERIA_MELEE_DIST_MAX        0x258
#define BH_SIBERIA_CLOSE_DIST_LIMIT      0x320
#define BH_SIBERIA_FAR_DIST_LIMIT        0x3E9
#define BH_SIBERIA_PLAYER_PROXIMITY      0x5DC
#define BH_SIBERIA_HOVER_ALTITUDE_BASE   0x12C
#define BH_SIBERIA_TURRET_ALTITUDE_BASE  0x96
#define BH_SIBERIA_SPARK_Y_OFFSET        0x80
#define BH_SIBERIA_DEBRIS_Y_OFFSET       0x28
#define BH_SIBERIA_DEATH_WAIT_TIMER      0x50
#define BH_SIBERIA_PARTS_READY_TIMER     0x28
#define BH_SIBERIA_TRAIL_OFFSET_DIST     250.0f
#define BH_SIBERIA_TRAIL_Y_OFFSET        0x32
#define BH_SIBERIA_LIFT_DAMPING          0.9
#define BH_SIBERIA_DEBRIS_VEL_SCALE      15.0
#define BH_SIBERIA_PUSH_VEL_SCALE        127.0f
#define BH_SIBERIA_PUSH_SPEED_FOOT       100.0f
#define BH_SIBERIA_PUSH_SPEED_VEHICLE    60.0f
#define BH_SIBERIA_WAVE_DEFAULT_DAMPING  0.1f

/* Steering modes passed to Siberia_Task_063. */
typedef enum BhSiberiaSteerMode {
    BH_SIBERIA_STEER_LEVEL      = 0,
    BH_SIBERIA_STEER_PITCH_UP   = 1,
    BH_SIBERIA_STEER_PITCH_DOWN = 2,
    BH_SIBERIA_STEER_BANK_ROLL  = 3
} BhSiberiaSteerMode;

/* Step completion values returned by WorldGrid_075. */
typedef enum BhSiberiaGridStep {
    BH_SIBERIA_GRID_STEP_1 = 1,
    BH_SIBERIA_GRID_STEP_2 = 2,
    BH_SIBERIA_GRID_STEP_4 = 4
} BhSiberiaGridStep;

/* Function-pointer adapters for shared helpers whose bh_prototypes.h return differs. */
typedef s16 (*BhSiberiaCalcAimPitchFn)(s16 pos_x, s16 pos_y, s16 pos_z);
typedef void *(*BhSiberiaFindNodePtrFn)(u8 actor_idx, s16 part_idx);

/* Union for converting a 32-bit guest pointer integer to a pointer without casts. */
typedef union BhSiberiaHandleConv {
    uintptr_t addr;
    void *ptr;
} BhSiberiaHandleConv;

/* 3-byte RGB color tuple used in gSiberiaData_0025. */
typedef struct BhSiberiaColorRgb {
    u8 r;                        /* 0x00: Red channel */
    u8 g;                        /* 0x01: Green channel */
    u8 b;                        /* 0x02: Blue channel */
} BhSiberiaColorRgb;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhSiberiaActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    s16 yaw;                     /* 0x06: Facing yaw angle */
    s16 slot_08;                 /* 0x08: Reserved orientation field */
    s16 slot_0a;                 /* 0x0A: Auxiliary rotation angle */
    s16 part_index;              /* 0x0C: Root index in gArenaWork_0002 */
    s16 aim_yaw;                 /* 0x0E: Saved aim yaw */
    s16 hover_offset_y;          /* 0x10: Vertical hover offset */
    s16 speed;                   /* 0x12: Forward speed */
    s16 slot_14;                 /* 0x14: Saved target X coordinate */
    s16 slot_16;                 /* 0x16: Saved target Y coordinate */
    s16 slot_18;                 /* 0x18: Saved target Z coordinate */
    u8 type_id;                  /* 0x1A: Enemy definition index in gArenaWork_0010 */
    u8 slot_1b;                  /* 0x1B: Reserved sub-type byte */
    s16 health;                  /* 0x1C: Actor hit points */
    s16 timer_1e;                /* 0x1E: Attack/cooldown countdown timer */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 slot_24;                  /* 0x24: Reserved state byte */
    u8 slot_25;                  /* 0x25: Linked actor index */
    u8 steer_mode;               /* 0x26: Active flight steering mode */
    u8 slot_27;                  /* 0x27: Alignment byte */
    u32 slot_28;                 /* 0x28: Reserved word */
    s16 timer_2c;                /* 0x2C: Primary task countdown timer */
    s16 slot_2e;                 /* 0x2E: Reserved halfword */
    u32 slot_30;                 /* 0x30: Reserved word */
    u16 slot_34;                 /* 0x34: Reserved halfword */
    u8 sub_state_36;             /* 0x36: Sub-state / attack phase byte (gBhState_0033) */
    u8 slot_37[5];               /* 0x37..0x3B: Reserved bytes */
    s8 counter_3c;               /* 0x3C: Primary HUD/weapon slot counter */
    s8 counter_3d;               /* 0x3D: Secondary HUD/weapon slot counter */
    u8 slot_3e[10];              /* 0x3E..0x47: Intermediate actor bytes */
    s16 lift_vel;                /* 0x48: Vertical flight lift velocity */
    u8 slot_4a[4];               /* 0x4A..0x4D: Intermediate actor bytes */
    s8 flight_mode_4e;           /* 0x4E: Flight maneuver gate flag */
    u8 slot_4f;                  /* 0x4F: Trailing alignment byte */
} BhSiberiaActor;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct BhSiberiaPartNode {
    s16 pos_x;                   /* 0x00: Local X offset */
    s16 pos_y;                   /* 0x02: Local Y offset */
    s16 pos_z;                   /* 0x04: Local Z offset */
    s16 rot_z;                   /* 0x06: Local Z rotation */
    s16 rot_x;                   /* 0x08: Local X/roll rotation */
    s16 rot_y;                   /* 0x0A: Local Y/pitch rotation */
    s8 child_idx;                /* 0x0C: Child part index */
    s8 sibling_idx;              /* 0x0D: Sibling part index */
    s16 state_0e;                /* 0x0E: Part animation/phase value */
} BhSiberiaPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct BhSiberiaEnemyDef {
    u8 slot_00[0x0C];            /* 0x00..0x0B: Leading archetype fields */
    s16 explosion_scale;         /* 0x0C: Explosion/debris scale (gArenaWork_0011) */
    u8 slot_0e[0x12];            /* 0x0E..0x1F: Intermediate archetype fields */
    Vec3s target_offset;         /* 0x20: Transformed aim target offset */
    u8 slot_26[0x18];            /* 0x26..0x3D: Intermediate archetype fields */
    s16 lift_accel;              /* 0x3E: Vertical lift acceleration (gArenaWork_0013) */
    u8 slot_40[0x14];            /* 0x40..0x53: Intermediate archetype fields */
    u32 flags_54;                /* 0x54: Archetype capability bitmask (gArenaWork_0038) */
    u8 trailing_58[0x10];        /* 0x58..0x67: Remaining archetype fields */
} BhSiberiaEnemyDef;

/* Runtime view of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct BhSiberiaPlayer {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    u8 slot_06[0x14];            /* 0x06..0x19: Intermediate player fields */
    u8 type_id;                  /* 0x1A: Active vehicle/form identifier */
    u8 slot_1b[5];               /* 0x1B..0x1F: Intermediate player bytes */
    u16 state_flags;             /* 0x20: Player state bitmask */
} BhSiberiaPlayer;

#endif /* ERAS_ERA_SIBERIA_DISPATCH_H */
