#ifndef ERAS_ERA_COMET_STATE_H
#define ERAS_ERA_COMET_STATE_H

#include "common.h"

/* Actor flag bitmasks in BhCometActor.flags. */
#define BH_COMET_FLAG_LUNGE_COOLDOWN  0x00000010U /* Cooldown active after lunge/approach */
#define BH_COMET_FLAG_ACTIVE_MASK     0x00000600U /* Active update/explosion mask */
#define BH_COMET_FLAG_ATTACK_ACTIVE   0x00001000U /* Strike animation sequence active */
#define BH_COMET_FLAG_SWOOP_ATTACK    0x00002000U /* Diving swoop attack active */
#define BH_COMET_FLAG_DEAD            0x00100000U /* Actor destroyed / death sequence */
#define BH_COMET_FLAG_DYING_SPIN      0x40000000U /* Death spiral spin initialized */

/* Contact/collision bitmasks in BhCometActor.contact_flags. */
#define BH_COMET_CONTACT_STOP_SWOOP   0x0EU /* Bits that abort a swoop attack */
#define BH_COMET_CONTACT_IMPACT       0x08U /* Player impact hit bit */

/* Sentinel values and shared constants for Comet era actors. */
#define BH_COMET_PARENT_NONE          0xFFU
#define BH_COMET_TYPE_CARRIER_27      0x1BU
#define BH_COMET_JET_STREAM_NONE      (-5)
#define BH_COMET_TARGET_NONE          (-1)
#define BH_COMET_FIXED16_SCALE        32768.0
#define BH_COMET_ANGLE_QUARTER        0x4000U
#define BH_COMET_PITCH_STEP           0x0190
#define BH_COMET_ROLL_LIMIT           0x0BB8
#define BH_COMET_ROLL_STEP            0x01F4
#define BH_COMET_DIST_SQ_APPROACH     0x00057E40
#define BH_COMET_DIST_SQ_ENGAGE       0x0015F900

/* Kinematic grid step return codes from WorldGrid_075. */
typedef enum BhCometGridStep {
    BH_COMET_GRID_STEP_2 = 2
} BhCometGridStep;

/* Flight steering modes passed to Comet_Task_044. */
typedef enum BhCometSteerMode {
    BH_COMET_STEER_LEVEL      = 0, /* Level both pitch and roll toward zero */
    BH_COMET_STEER_PITCH_UP   = 1, /* Pitch upward toward max_pitch_up */
    BH_COMET_STEER_PITCH_DOWN = 2, /* Pitch downward toward max_pitch_down */
    BH_COMET_STEER_BANK_ROLL  = 3  /* Roll/bank toward max_roll */
} BhCometSteerMode;

/* Typed function-pointer adapters for functions declared void in bh_prototypes.h whose callers test $v0. */
typedef s32 (*BhCometAimCheckFn)(u8 actor_idx, s32 param1, s16 param2, s16 param3);
typedef s32 (*BhCometAttackQueryFn)(u8 actor_idx, s32 param1, u32 param2);

/* Union for converting a 32-bit guest entity address in gBhState_0019 to a host pointer without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraCometStateBhCometActor {
    s16 pos_x;             /* 0x00: World X coordinate */
    s16 pos_y;             /* 0x02: World Y coordinate */
    s16 pos_z;             /* 0x04: World Z coordinate */
    u16 yaw;               /* 0x06: Facing yaw angle (fixed 16-bit) */
    s16 pitch;             /* 0x08: Pitch angle */
    s16 roll;              /* 0x0A: Roll/bank angle */
    s16 root_part_idx;     /* 0x0C: Root part index in gArenaWork_0002 */
    s16 base_yaw;          /* 0x0E: Secondary yaw passed to WorldGrid_060 */
    s16 hover_offset_y;    /* 0x10: Vertical hover offset */
    s16 forward_speed;     /* 0x12: Forward speed */
    s16 anchor_x;          /* 0x14: Anchor X coordinate or spin direction flag */
    s16 slot_16;           /* 0x16: Reserved anchor Y field */
    s16 anchor_z;          /* 0x18: Anchor Z coordinate */
    u8 type_id;            /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1B;            /* 0x1B: Reserved subtype byte */
    s16 health;            /* 0x1C: Current hit points */
    s16 cooldown_timer;    /* 0x1E: Action cooldown countdown */
    u32 flags;             /* 0x20: Actor state bitmask */
    u8 slot_24;            /* 0x24: Reserved state byte */
    u8 parent_idx;         /* 0x25: Linked parent actor index (0xFF if none) */
    u8 anim_phase;         /* 0x26: Hover bob phase / attack counter */
    u8 slot_27[3];         /* 0x27..0x29: Reserved runtime bytes */
    s16 slot_2A;           /* 0x2A: Reserved halfword */
    s16 state_timer;       /* 0x2C: Phase countdown / height jitter target */
    u8 slot_2E[2];         /* 0x2E..0x2F: Reserved runtime bytes */
    s16 floor_y;           /* 0x30: Cached ground floor height */
    u8 slot_32[4];         /* 0x32..0x35: Reserved runtime bytes */
    u8 pulse_reset;        /* 0x36: Cleared when grid step completes */
    u8 slot_37;            /* 0x37: Reserved byte */
    s16 spin_step;         /* 0x38: Death spiral angular step */
    u8 slot_3A[2];         /* 0x3A..0x3B: Reserved runtime bytes */
    s8 jet_stream_left;    /* 0x3C: Left jet stream slot (-5 if none) */
    s8 jet_stream_right;   /* 0x3D: Right jet stream slot (-5 if none, -1 on arrival) */
    u8 slot_3E[4];         /* 0x3E..0x41: Reserved runtime bytes */
    s16 attack_angle_42;   /* 0x42: Attack/recoil angle offset */
    u8 slot_44[3];         /* 0x44..0x46: Reserved runtime bytes */
    u8 contact_flags;      /* 0x47: Collision/impact contact flags */
    s16 lift_vel;          /* 0x48: Vertical flight lift velocity */
    u8 slot_4A;            /* 0x4A: Reserved byte */
    u8 pulse_mode;         /* 0x4B: Movement/bob mode selector */
    u8 slot_4C[2];         /* 0x4C..0x4D: Reserved runtime bytes */
    s8 active_flag;        /* 0x4E: Non-zero when enemy attack logic is enabled */
    u8 slot_4F;            /* 0x4F: Reserved trailing byte */
} EraCometStateBhCometActor;

/* 0x10-byte articulated part node in gArenaWork_0002 (rot_y alias at gArenaWork_0004). */
typedef struct EraCometStateBhCometPartNode {
    s16 pos_x;             /* 0x00: Local X offset */
    s16 pos_y;             /* 0x02: Local Y offset */
    s16 pos_z;             /* 0x04: Local Z offset */
    s16 rot_z;             /* 0x06: Local Z rotation angle */
    u16 rot_x;             /* 0x08: Local X/roll rotation angle */
    u16 rot_y;             /* 0x0A: Local Y/pitch rotation angle (gArenaWork_0004) */
    s8 child_idx;          /* 0x0C: Primary child part index */
    s8 sibling_idx;        /* 0x0D: Sibling part index */
    u16 slot_0E;           /* 0x0E: Reserved trailing halfword */
} EraCometStateBhCometPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct BhCometActorType {
    u8 slot_00[0x0C];      /* 0x00..0x0B: Leading archetype fields */
    s16 explosion_scale;   /* 0x0C: Explosion radius parameter (gArenaWork_0011) */
    u8 slot_0E[0x2C];      /* 0x0E..0x39: Intermediate archetype fields */
    u16 max_health;        /* 0x3A: Maximum hit points (gArenaWork_0012) */
    u8 slot_3C[2];         /* 0x3C..0x3D: Reserved archetype bytes */
    s16 speed_accel;       /* 0x3E: Speed/lift acceleration step (gArenaWork_0013) */
    s16 max_speed;         /* 0x40: Target cruise speed */
    u8 slot_42[0x16];      /* 0x42..0x57: Intermediate archetype fields */
    s16 hover_altitude;    /* 0x58: Preferred cruise altitude / building check range (gArenaWork_0015) */
    u8 slot_5A[0x0E];      /* 0x5A..0x67: Trailing archetype fields */
} BhCometActorType;

/* Runtime view of the active player/vehicle struct pointed to by gBhState_0019. */
typedef struct EraCometStateBhCometPlayer {
    s16 pos_x;             /* 0x00: World X coordinate */
    s16 pos_y;             /* 0x02: World Y coordinate */
    s16 pos_z;             /* 0x04: World Z coordinate */
    u8 slot_06[0x14];      /* 0x06..0x19: Intermediate player fields */
    u8 type_id;            /* 0x1A: Vehicle/player archetype ID (0 = on foot) */
    u8 slot_1B;            /* 0x1B: Reserved byte */
    s16 health;            /* 0x1C: Current player/vehicle hit points */
} EraCometStateBhCometPlayer;

#endif /* ERAS_ERA_COMET_STATE_H */
