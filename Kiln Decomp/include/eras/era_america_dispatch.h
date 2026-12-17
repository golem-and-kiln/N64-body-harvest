#ifndef ERAS_ERA_AMERICA_DISPATCH_H
#define ERAS_ERA_AMERICA_DISPATCH_H

#include "common.h"

/* Actor table dimensions and sentinel values used by America era task routines. */
#define BH_AMERICA_ACTOR_STRIDE          0x50U
#define BH_AMERICA_PART_STRIDE           0x10U
#define BH_AMERICA_ENEMY_DEF_STRIDE      0x68U
#define BH_AMERICA_ACTOR_NONE            0xFFU

/* Actor state and movement flag bits in BhAmericaActor.flags. */
#define BH_AMERICA_FLAG_STOP_CHASE       0x00000010U
#define BH_AMERICA_FLAG_MOVE_STEP        0x00000040U
#define BH_AMERICA_FLAG_CHASE_FAR        0x00000100U
#define BH_AMERICA_FLAG_HOLD_DIST        0x00000800U
#define BH_AMERICA_FLAG_TRIGGER_1000     0x00001000U
#define BH_AMERICA_FLAG_ATTACK_2000      0x00002000U
#define BH_AMERICA_FLAG_DOUBLE_SHOT      0x00004000U
#define BH_AMERICA_FLAG_STRAFE_8000      0x00008000U
#define BH_AMERICA_FLAG_INIT_DONE        0x00100000U
#define BH_AMERICA_FLAG_GROUND_FX        0x00400000U
#define BH_AMERICA_FLAG_ORBIT_MODE       0x08000000U
#define BH_AMERICA_FLAG_AIRBORNE         0x40000000U

/* Constants for America era sub-part attacks, dust particles, and hover AI. */
#define BH_AMERICA_SPAWN_PROJ_KIND       0x1FU
#define BH_AMERICA_SPAWN_SPEED           0x600
#define BH_AMERICA_SPAWN_TIMER           0x14
#define BH_AMERICA_TIMER_INIT            0x100
#define BH_AMERICA_TIMER_STEP_16         0x10
#define BH_AMERICA_TIMER_STEP_20         0x14
#define BH_AMERICA_ATTACK_RAMP_MAX       0x14
#define BH_AMERICA_MAX_SHOTS             0xC
#define BH_AMERICA_BURST_RESET           4U
#define BH_AMERICA_BURST_COOLDOWN        0x64
#define BH_AMERICA_PART_ROT_STEP         0xC8U
#define BH_AMERICA_ROTOR_SPIN_STEP       0xFA0
#define BH_AMERICA_SIGHT_RANGE           0x2000U
#define BH_AMERICA_HIT_DIST_LIMIT        0xC8
#define BH_AMERICA_ORBIT_DIST_MIN        0x258
#define BH_AMERICA_ORBIT_DIST_SPAN       800
#define BH_AMERICA_ORBIT_HYSTERESIS      0x96
#define BH_AMERICA_BURST_TIME_BASE       0x32
#define BH_AMERICA_HOVER_TIME_BASE       0x64
#define BH_AMERICA_BURST_TIME_SPAN       100
#define BH_AMERICA_ORBIT_RESET_WAIT      0x3C
#define BH_AMERICA_BOSS_PREP_TIMER       0xD2
#define BH_AMERICA_BOSS_FIRE_TICK        0x96
#define BH_AMERICA_BOSS_WAIT_TICK        0x97
#define BH_AMERICA_TURRET_PREP_TIMER     0x28
#define BH_AMERICA_FULL_ANGLE_MASK       0xFFFFU
#define BH_AMERICA_QUARTER_TURN          0x4000
#define BH_AMERICA_TRIG_SCALE            32768.0
#define BH_AMERICA_TARGET_BACK_OFFSET    50.0
#define BH_AMERICA_RING_RADIUS_SCALE     30.0
#define BH_AMERICA_DUST_VEL_SCALE        64.0f
#define BH_AMERICA_WAVE_PULSE_SPEED      5.0f
#define BH_AMERICA_SCALE_UNIT_100        0.1f

/* WorldGrid_075 step return codes for America_Task_064. */
typedef enum BhAmericaAttackStepResult {
    BH_AMERICA_STEP_FIRE   = 3,
    BH_AMERICA_STEP_FINISH = 4
} BhAmericaAttackStepResult;

/* Union for converting a 32-bit guest address integer to a pointer without casts. */
typedef union BhAmericaHandleConv {
    uintptr_t addr;
    void *ptr;
} BhAmericaHandleConv;

/* 0x50-byte actor slot in gBhState_0007. */
typedef struct BhAmericaActor {
    s16 pos_x;                   /* 0x00: World X position */
    s16 pos_y;                   /* 0x02: World Y position */
    s16 pos_z;                   /* 0x04: World Z position */
    s16 yaw;                     /* 0x06: Facing yaw angle */
    s16 slot_08;                 /* 0x08: Reserved orientation/state field */
    s16 anim_yaw;                /* 0x0A: Auxiliary spinning angle */
    s16 part_index;              /* 0x0C: Root index in gArenaWork_0002 */
    s16 aim_yaw;                 /* 0x0E: Weapon/target aim yaw */
    s16 vel_y;                   /* 0x10: Vertical velocity */
    s16 speed;                   /* 0x12: Forward speed */
    s16 target_x;                /* 0x14: Saved target X position */
    s16 slot_16;                 /* 0x16: Reserved target Y position */
    s16 target_z;                /* 0x18: Saved target Z position */
    u8 type_id;                  /* 0x1A: Enemy definition index in gArenaWork_0015 */
    u8 slot_1b;                  /* 0x1B: Reserved sub-type byte */
    s16 health;                  /* 0x1C: Actor hit points */
    u16 slot_1e;                 /* 0x1E: Reserved status halfword */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 state_timer;              /* 0x24: Phase/sound trigger byte */
    u8 linked_actor;             /* 0x25: Linked parent/group actor index */
    u8 burst_count;              /* 0x26: Attack burst or AI timer counter */
    u8 slot_27;                  /* 0x27: Reserved byte */
    u32 slot_28;                 /* 0x28: Reserved word */
    s16 timer_2c;                /* 0x2C: Primary task countdown timer */
    s16 slot_2e;                 /* 0x2E: Reserved halfword */
    u32 slot_30;                 /* 0x30: Reserved word */
    u16 slot_34;                 /* 0x34: Reserved halfword */
    u8 sub_state_36;             /* 0x36: Sub-state reset byte */
    u8 slot_37;                  /* 0x37: Reserved byte */
    s16 slot_38;                 /* 0x38: Reserved halfword */
    s16 cooldown_3a;             /* 0x3A: Attack cooldown counter */
    s8 counter_3c;               /* 0x3C: Shot/patrol counter */
    u8 slot_3d[3];               /* 0x3D..0x3F: Alignment bytes */
    u32 slot_40[2];              /* 0x40..0x47: Reserved words */
    s16 orbit_dist_48;           /* 0x48: Desired orbit distance to player */
    u8 slot_4a[6];               /* 0x4A..0x4F: Trailing actor fields */
} BhAmericaActor;

/* Pair of child actor indices stored at offset 0x00 of a linked group actor. */
typedef struct BhAmericaLinkedPair {
    u8 slot_a;                   /* 0x00: First linked child actor index */
    u8 slot_b;                   /* 0x01: Second linked child actor index */
} BhAmericaLinkedPair;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct BhAmericaArenaPart {
    s16 pos_x;                   /* 0x00: Part X offset */
    s16 pos_y;                   /* 0x02: Part Y offset */
    s16 pos_z;                   /* 0x04: Part Z offset */
    s16 rot_x;                   /* 0x06: Part X rotation */
    s16 rot_y;                   /* 0x08: Part Y rotation */
    u16 rot_z;                   /* 0x0A: Part Z rotation / spin angle */
    s8 child_idx;                /* 0x0C: Child part index */
    s8 next_idx;                 /* 0x0D: Sibling part index */
    u16 slot_0e;                 /* 0x0E: Trailing part bytes */
} BhAmericaArenaPart;

/* 0x68-byte enemy definition entry in gArenaWork_0015. */
typedef struct BhAmericaEnemyDef {
    s16 height_offset;           /* 0x00: Ground clearance height offset */
    u8 trailing_02[0x66];        /* 0x02..0x67: Remaining enemy definition fields */
} BhAmericaEnemyDef;

/* Active player/vehicle work view pointed to by gBhState_0019. */
typedef struct BhAmericaPlayer {
    s16 pos_x;                   /* 0x00: Player/vehicle world X */
    s16 pos_y;                   /* 0x02: Player/vehicle world Y */
    s16 pos_z;                   /* 0x04: Player/vehicle world Z */
    u8 slot_06[0x14];            /* 0x06..0x19: Intermediate fields */
    u8 type_id;                  /* 0x1A: Active vehicle/form identifier */
} BhAmericaPlayer;

/* 6-byte initial offset descriptor stored at gAmericaData_0030. */
typedef struct BhAmericaSpawnOffset {
    s32 xy_word;                 /* 0x00: Packed initial X/Y halfwords */
    u16 z_half;                  /* 0x04: Initial Z halfword */
} BhAmericaSpawnOffset;

#endif /* ERAS_ERA_AMERICA_DISPATCH_H */
