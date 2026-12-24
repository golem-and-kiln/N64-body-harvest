#ifndef ERAS_ERA_AMERICA_UPDATE_H
#define ERAS_ERA_AMERICA_UPDATE_H

#include "common.h"

/* Actor flag bitmasks observed in the America boss/enemy update routines. */
#define BH_AMERICA_FLAG_ACTIVE_MASK    0x00000600U /* Bitmask tested before explosion spawning */
#define BH_AMERICA_FLAG_BIT_1000       0x00001000U /* Active attack / destroyed phase bit */
#define BH_AMERICA_FLAG_BIT_2000       0x00002000U /* Sweep / approach state bit */
#define BH_AMERICA_FLAG_BIT_4000       0x00004000U /* Special attack / beam state bit */
#define BH_AMERICA_FLAG_BIT_7000       0x00007000U /* Combined 0x1000 | 0x2000 | 0x4000 state mask */
#define BH_AMERICA_FLAG_BIT_5000       0x00005000U /* Combined 0x1000 | 0x4000 state mask */
#define BH_AMERICA_FLAG_BIT_8000       0x00008000U /* Ground-slam / shockwave trigger bit */
#define BH_AMERICA_FLAG_BIT_A000       0x0000A000U /* Combined 0x2000 | 0x8000 state mask */
#define BH_AMERICA_FLAG_BIT_10000      0x00010000U /* Parent inactive/suppressed bit */
#define BH_AMERICA_FLAG_DEAD           0x00100000U /* Entity destroyed / dead flag */
#define BH_AMERICA_FLAG_BIT_400000     0x00400000U /* Collision/overlay suppression bit */
#define BH_AMERICA_FLAG_BIT_40000000   0x40000000U /* Initial slam sequence started bit */
#define BH_AMERICA_FLAG_BIT_80000000   0x80000000U /* Visual hit-flash bit */

/* Auxiliary AI mode flag stored at offset 0x18 of BhAmericaActor. */
#define BH_AMERICA_AI_MODE_APPROACH    0x01U

/* Player/vehicle entity status flag tested before applying knockback. */
#define BH_AMERICA_PLAYER_IMMUNE_FLAG  0x0002U

/* Archetype table constants for America boss/enemy update routines. */
#define BH_AMERICA_SPECIAL_TYPE_27     27
#define BH_AMERICA_MAX_BURST_STEPS     0x40U
#define BH_AMERICA_SCALE_UNIT          0x0100
#define BH_AMERICA_FIXED16_SCALE       32768.0
#define BH_AMERICA_ANGLE_90_DEG        0x4000U
#define BH_AMERICA_ANGLE_180_DEG       0x8000U
#define BH_AMERICA_PITCH_STEP          0x0190
#define BH_AMERICA_WORLD_PROBE_MAX     7

/* Steering mode selector passed to America_Task_051. */
typedef enum BhAmericaSteerMode {
    BH_AMERICA_STEER_LEVEL      = 0, /* Level both pitch and roll toward zero */
    BH_AMERICA_STEER_PITCH_UP   = 1, /* Pitch upward toward max_pitch_up */
    BH_AMERICA_STEER_PITCH_DOWN = 2, /* Pitch downward toward max_pitch_down */
    BH_AMERICA_STEER_BANK_ROLL  = 3  /* Bank/roll toward max_roll */
} BhAmericaSteerMode;

/* Union for converting 32-bit guest addresses to host pointers without pointer casts. */
typedef union BhAmericaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhAmericaAddrConv;

/* 3-byte RGB color descriptor copied from gAmericaData_0016. */
typedef struct BhAmericaColor3 {
    u8 r;                        /* 0x00: Red channel */
    u8 g;                        /* 0x01: Green channel */
    u8 b;                        /* 0x02: Blue channel */
} BhAmericaColor3;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraAmericaUpdateBhAmericaActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    u16 yaw;                     /* 0x06: Facing yaw angle */
    s16 slot_08;                 /* 0x08: Unidentified halfword field */
    s16 vel_y;                   /* 0x0A: Vertical velocity / dive rate */
    s16 root_part_idx;           /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 slot_0E;                 /* 0x0E: Unidentified halfword field */
    s16 hover_offset_y;          /* 0x10: Vertical hover displacement */
    s16 speed;                   /* 0x12: Forward speed / distance modifier */
    u8 slot_14[4];               /* 0x14..0x17: Unidentified byte fields */
    u8 ai_mode_flags;            /* 0x18: Auxiliary AI mode flags */
    u8 slot_19;                  /* 0x19: Unidentified byte field */
    u8 type_id;                  /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1B;                  /* 0x1B: Unidentified byte field */
    s16 health;                  /* 0x1C: Current actor hit points */
    s16 timer;                   /* 0x1E: General frame countdown timer */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 slot_24;                  /* 0x24: Unidentified byte field */
    u8 parent_idx;               /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 attack_step;              /* 0x26: Attack burst step counter */
    u8 slot_27[5];               /* 0x27..0x2B: Unidentified byte fields */
    s16 phase_timer;             /* 0x2C: Phase / sequence countdown timer */
    u8 slot_2E[8];               /* 0x2E..0x35: Unidentified byte fields */
    u8 phase_substate;           /* 0x36: Substate byte cleared on sweep trigger */
    u8 slot_37[0x10];            /* 0x37..0x46: Unidentified byte fields */
    u8 anim_flags;               /* 0x47: Animation trigger flags */
    s16 lift_vel;                /* 0x48: Vertical flight lift velocity */
    u8 slot_4A;                  /* 0x4A: Unidentified byte field */
    u8 burst_step;               /* 0x4B: Secondary pulse step counter */
    u8 slot_4C[4];               /* 0x4C..0x4F: Trailing unidentified bytes */
} EraAmericaUpdateBhAmericaActor;

/* 0x50-byte pair-link actor view in gBhState_0007 storing two child actor indices at 0x00..0x01. */
typedef struct BhAmericaPairActor {
    u8 child_a;                  /* 0x00: First linked child actor index */
    u8 child_b;                  /* 0x01: Second linked child actor index */
    u8 slot_02[0x1E];            /* 0x02..0x1F: Preceding actor slot bytes */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 slot_24[0x2C];            /* 0x24..0x4F: Trailing actor slot bytes */
} BhAmericaPairActor;

/* 0x10-byte articulated part/bone entry in gArenaWork_0002. */
typedef struct BhAmericaPartNode {
    s16 pos_x;                   /* 0x00: Local X offset */
    s16 pos_y;                   /* 0x02: Local Y offset */
    s16 pos_z;                   /* 0x04: Local Z offset */
    s16 rot_z;                   /* 0x06: Local Z/spin rotation angle */
    s16 rot_x;                   /* 0x08: Local X/roll rotation angle */
    s16 rot_y;                   /* 0x0A: Local Y/pitch rotation angle */
    s8 child_idx;                /* 0x0C: Child part index */
    s8 sibling_idx;              /* 0x0D: Sibling part index */
    u16 slot_0E;                 /* 0x0E: Alignment/trailing halfword */
} BhAmericaPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct EraAmericaUpdateBhAmericaActorTypeInfo {
    u8 slot_00[0x0C];            /* 0x00..0x0B: Leading archetype data */
    s16 explosion_scale;         /* 0x0C: Explosion radius multiplier (gArenaWork_0011) */
    u8 slot_0E[0x0E];            /* 0x0E..0x1B: Intermediate archetype fields */
    s32 anim_state;              /* 0x1C: Active animation/beam state */
    Vec3s target_offset;         /* 0x20: Transformed aim target offset */
    u8 slot_26[6];               /* 0x26..0x2B: Intermediate archetype fields */
    Vec3s probe_offset;          /* 0x2C: Transformed collision probe offset */
    u8 slot_32[2];               /* 0x32..0x33: Intermediate archetype fields */
    s16 turn_rate_x;             /* 0x34: Horizontal turn rate */
    s16 turn_rate_y;             /* 0x36: Vertical turn rate */
    u8 slot_38[2];               /* 0x38..0x39: Intermediate archetype fields */
    u16 max_health;              /* 0x3A: Maximum health (gArenaWork_0012) */
    u8 slot_3C[2];               /* 0x3C..0x3D: Intermediate archetype fields */
    s16 lift_accel;              /* 0x3E: Vertical lift step (gArenaWork_0013) */
    s16 special_param_a;         /* 0x40: Special mode parameter A (0xB38 on type 27) */
    s16 aim_clamp;               /* 0x42: Aiming clamp / special param B (gArenaWork_0014) */
    u8 slot_44[0x24];            /* 0x44..0x67: Trailing archetype fields */
} EraAmericaUpdateBhAmericaActorTypeInfo;

/* 0x70-byte player/vehicle archetype slice anchored at gArenaWork_0018. */
typedef struct BhAmericaVehicleTypeEntry {
    s16 hit_radius;              /* 0x00: Collision radius threshold */
    u8 slot_02[0x6E];            /* 0x02..0x6F: Remaining vehicle archetype fields */
} BhAmericaVehicleTypeEntry;

/* Runtime view of the active player/vehicle struct pointed to by gBhState_0019. */
typedef struct BhAmericaPlayerEntity {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    u8 slot_06[0x14];            /* 0x06..0x19: Intermediate player fields */
    u8 type_id;                  /* 0x1A: Vehicle/player archetype index */
    u8 slot_1B[5];               /* 0x1B..0x1F: Intermediate player fields */
    u16 status_flags;            /* 0x20: Knockback/immunity status flags */
    s16 jitter_x;                /* 0x22: Impact camera/body jitter X */
    s16 jitter_y;                /* 0x24: Impact camera/body jitter Y */
    s16 jitter_z;                /* 0x26: Impact camera/body jitter Z */
} BhAmericaPlayerEntity;

#endif /* ERAS_ERA_AMERICA_UPDATE_H */
