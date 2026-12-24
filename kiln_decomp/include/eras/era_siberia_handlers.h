#ifndef ERAS_ERA_SIBERIA_HANDLERS_H
#define ERAS_ERA_SIBERIA_HANDLERS_H

#include "common.h"

/* Actor, part, and boss archetype constants for Siberia boss/enemy handlers. */
#define BH_SIBERIA_ACTOR_STRIDE             0x50U
#define BH_SIBERIA_PART_STRIDE              0x10U
#define BH_SIBERIA_ENEMY_DEF_STRIDE         0x68U
#define BH_SIBERIA_ACTOR_NONE               0xFFU
#define BH_SIBERIA_BOSS_ARCHETYPE_IDX       0x1BU
#define BH_SIBERIA_SPAWN_PROJ_ARCHETYPE     0x26U
#define BH_SIBERIA_PLAYER_VEH_MECH          0x13U

/* Actor state bitmasks in BhSiberiaActor.flags. */
#define BH_SIBERIA_FLAG_CHARGING            0x00000010U
#define BH_SIBERIA_FLAG_CLOSE_MOVE          0x00000040U
#define BH_SIBERIA_FLAG_CHASE               0x00000100U
#define BH_SIBERIA_FLAG_HOLD                0x00000800U
#define BH_SIBERIA_FLAG_ATTACK_1000         0x00001000U
#define BH_SIBERIA_FLAG_ATTACK_2000         0x00002000U
#define BH_SIBERIA_FLAG_ATTACK_MASK         0x00003000U
#define BH_SIBERIA_FLAG_DIVE_4000           0x00004000U
#define BH_SIBERIA_FLAG_AIRBORNE_8000       0x00008000U
#define BH_SIBERIA_FLAG_INACTIVE_10000      0x00010000U
#define BH_SIBERIA_FLAG_ENGAGED_40000       0x00040000U
#define BH_SIBERIA_FLAG_DEAD                0x00100000U
#define BH_SIBERIA_FLAG_AIR_FX_400000       0x00400000U
#define BH_SIBERIA_FLAG_PROJ_ACTIVE         0x01000000U
#define BH_SIBERIA_FLAG_TARGET_PLAYER       0x08000000U
#define BH_SIBERIA_FLAG_DIVE_ACTIVE         0x40000000U
#define BH_SIBERIA_FLAG_ODD_TICK_HIGH       0x80000000U
#define BH_SIBERIA_FLAG_COLOR_MASK          0x00000007U

/* Contact and archetype capability bitflags. */
#define BH_SIBERIA_CONTACT_WALL             0x01U
#define BH_SIBERIA_CONTACT_COLLIDE_MASK     0x0EU
#define BH_SIBERIA_DEF_FLAG_ACTIVE_PAIR     0x0000000CU

/* Fixed-point trig, angle, and distance constants. */
#define BH_SIBERIA_FULL_ANGLE_MASK          0xFFFFU
#define BH_SIBERIA_QUARTER_TURN             0x4000
#define BH_SIBERIA_HALF_TURN                0x8000
#define BH_SIBERIA_ANGLE_FIXED_D000         0xD000U
#define BH_SIBERIA_TRIG_SCALE               32768.0
#define BH_SIBERIA_BOB_FREQ                 0x2710U
#define BH_SIBERIA_DIVE_BOB_FREQ            0x7D0U
#define BH_SIBERIA_PART_SPIN_STEP           0x352U
#define BH_SIBERIA_WING_TURN_STEP           0x1F4U
#define BH_SIBERIA_WING_ALT_DELTA_A         0x12C
#define BH_SIBERIA_WING_ALT_DELTA_B         0x1F4
#define BH_SIBERIA_ARM_HEAT_STEP            0x7D0U

/* Arena bounds, movement targets, and boss fight thresholds. */
#define BH_SIBERIA_HOME_X                   (-0xC8)
#define BH_SIBERIA_HOME_Z                   0x4A03
#define BH_SIBERIA_CHARGE_X                 (-0x129C)
#define BH_SIBERIA_TRIGGER_A_X_MIN          (-0x171C)
#define BH_SIBERIA_TRIGGER_A_X_MAX          (-0x1333)
#define BH_SIBERIA_TRIGGER_A_Z_MIN          0x526C
#define BH_SIBERIA_TRIGGER_A_Z_MAX          0x5655
#define BH_SIBERIA_TRIGGER_B_X_MIN          (-0x2BC)
#define BH_SIBERIA_TRIGGER_B_X_MAX          0x12D
#define BH_SIBERIA_TRIGGER_B_Z_MIN          0x480F
#define BH_SIBERIA_TRIGGER_B_Z_MAX          0x4BF8
#define BH_SIBERIA_TRIGGER_C_X_MIN          (-0x1C8)
#define BH_SIBERIA_TRIGGER_C_X_MAX          0x39
#define BH_SIBERIA_TRIGGER_C_Z_MIN          0x4903
#define BH_SIBERIA_TRIGGER_C_Z_MAX          0x4B04

#define BH_SIBERIA_SIGHT_RANGE_200          0x200U
#define BH_SIBERIA_SIGHT_RANGE_800          0x800U
#define BH_SIBERIA_SIGHT_RANGE_2000         0x2000U
#define BH_SIBERIA_DIST_7D0                 0x7D0
#define BH_SIBERIA_DIST_802                 0x802
#define BH_SIBERIA_DIST_5DC                 0x5DC
#define BH_SIBERIA_DIST_3E8                 0x3E8
#define BH_SIBERIA_DIST_2BC                 0x2BC
#define BH_SIBERIA_DIST_1F5                 0x1F5
#define BH_SIBERIA_DIST_190                 0x190
#define BH_SIBERIA_DIST_C8                  0xC8

#define BH_SIBERIA_PROJ_DIST_SQ_MIN_A       0x27101
#define BH_SIBERIA_PROJ_DIST_SQ_MAX_A       0x15F900
#define BH_SIBERIA_PROJ_DIST_SQ_MIN_B       0x4E201
#define BH_SIBERIA_PROJ_DIST_SQ_MAX_B       0x2BF200
#define BH_SIBERIA_AIM_PITCH_BASE           0x3000

/* Sound effect IDs, grid step counts, and timing constants. */
#define BH_SIBERIA_SFX_ROAR                 0x11
#define BH_SIBERIA_SFX_EXPLODE_25           0x25
#define BH_SIBERIA_SFX_LASER                0x19C
#define BH_SIBERIA_SFX_PUSH_258             0x258
#define BH_SIBERIA_SFX_BOSS_IDLE            0x25D
#define BH_SIBERIA_SFX_BOSS_MOVE            0x25E
#define BH_SIBERIA_PART_CHAIN_076_LEN       13
#define BH_SIBERIA_PART_CHAIN_082_LEN       3
#define BH_SIBERIA_PUSH_SPEED_FOOT          60.0f
#define BH_SIBERIA_PUSH_SPEED_MECH          7.0f
#define BH_SIBERIA_PUSH_SPEED_BEAM          20.0f
#define BH_SIBERIA_PUSH_VEL_SCALE           127.0f
#define BH_SIBERIA_DEBRIS_VEL_SCALE         15.0
#define BH_SIBERIA_PART_OFFSET_SCALE        150.0
#define BH_SIBERIA_PART_RAY_SCALE           1000.0
#define BH_SIBERIA_STAGE_QUEST_VAL          5

/* Function-pointer adapters for shared helpers with mismatched bh_prototypes.h signatures. */
typedef void *(*BhSiberiaFindNodePtrFn)(u8 actor_idx, s16 part_idx);
typedef void (*BhSiberiaShockwaveFn)(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, s32 extra_arg);

/* Union for converting a 32-bit guest pointer address into a pointer without casts. */
typedef union BhSiberiaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSiberiaAddrConv;

/* 0x50-byte actor slot entry anchored at gBhState_0007. */
typedef struct EraSiberiaHandlersBhSiberiaActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    s16 yaw;                     /* 0x06: Current facing yaw angle */
    s16 slot_08;                 /* 0x08: Reserved orientation field */
    s16 roll_0a;                 /* 0x0A: Auxiliary pitch/roll angle */
    s16 root_part_idx;           /* 0x0C: Root index in gArenaWork_0002 */
    s16 base_yaw;                /* 0x0E: Saved heading yaw angle */
    s16 slot_10;                 /* 0x10: Reserved motion field */
    s16 speed;                   /* 0x12: Forward speed */
    s16 target_x;                /* 0x14: Target world X coordinate */
    s16 target_y;                /* 0x16: Target world Y coordinate */
    s16 target_z;                /* 0x18: Target world Z coordinate */
    u8 type_id;                  /* 0x1A: Archetype index in gArenaWork_0010 */
    u8 slot_1b;                  /* 0x1B: Subtype byte */
    s16 health;                  /* 0x1C: Current hit points */
    s16 cooldown_timer;          /* 0x1E: Action cooldown countdown */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 sub_mode_24;              /* 0x24: Phase/transition submode */
    u8 parent_idx;               /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 step_state_26;            /* 0x26: Flight/attack step counter */
    u8 slot_27;                  /* 0x27: Alignment/status byte */
    s16 slot_28;                 /* 0x28: Reserved halfword */
    s16 angle_2a;                /* 0x2A: Secondary steering yaw */
    s16 phase_timer;             /* 0x2C: Phase/sequence countdown timer */
    s16 spawn_x_2e;              /* 0x2E: Saved spawn/anchor X coordinate */
    s16 slot_30;                 /* 0x30: Reserved halfword */
    s16 spawn_z_32;              /* 0x32: Saved spawn/anchor Z coordinate */
    s16 mode_timer_34;           /* 0x34: Mode duration timer */
    u8 anim_step;                /* 0x36: Animation sequence step */
    u8 slot_37[3];               /* 0x37..0x39: Intermediate actor bytes */
    s16 burst_timer_3a;          /* 0x3A: Burst/charge countdown timer */
    s8 spawn_count_3c;           /* 0x3C: Active spawned projectile count */
    s8 hit_flag_3d;              /* 0x3D: Player melee hit flag */
    u8 slot_3e;                  /* 0x3E: Intermediate actor byte */
    u8 child_actor_3f;           /* 0x3F: Attached child actor slot index */
    u8 slot_40[7];               /* 0x40..0x46: Intermediate actor bytes */
    u8 contact_flags_47;         /* 0x47: Collision/contact bitflags */
    s16 lift_offset_48;          /* 0x48: Vertical lift/altitude offset */
    s16 slot_4a;                 /* 0x4A: Intermediate halfword */
    s16 recoil_offset_4c;        /* 0x4C: Turret/beam recoil offset */
    u8 slot_4e[2];               /* 0x4E..0x4F: Trailing alignment bytes */
} EraSiberiaHandlersBhSiberiaActor;

/* 0x50-byte parent anchor actor layout read by Siberia_Task_077 at 0x24/0x26. */
typedef struct BhSiberiaAnchorActor {
    u8 slot_00[0x20];            /* 0x00..0x1F: Leading actor fields */
    u32 flags_20;                /* 0x20: Anchor state bitmask */
    s16 anchor_x_24;             /* 0x24: Target world X coordinate */
    s16 anchor_z_26;             /* 0x26: Target world Z coordinate */
    u8 slot_28[0x28];            /* 0x28..0x4F: Trailing actor fields */
} BhSiberiaAnchorActor;

/* 0x50-byte grandparent master actor layout read by Siberia_Task_082 at 0x00/0x20. */
typedef struct BhSiberiaMasterActor {
    u8 linked_idx_00;            /* 0x00: Linked subordinate actor index */
    u8 slot_01[0x1F];            /* 0x01..0x1F: Intermediate actor bytes */
    u32 flags_20;                /* 0x20: Master actor state bitmask */
    u8 slot_24[0x2C];            /* 0x24..0x4F: Trailing actor fields */
} BhSiberiaMasterActor;

/* 0x10-byte articulated part entry anchored at gArenaWork_0002. */
typedef struct EraSiberiaHandlersBhSiberiaPartNode {
    s16 pos_x;                   /* 0x00: Local X offset */
    s16 pos_y;                   /* 0x02: Local Y offset */
    s16 pos_z;                   /* 0x04: Local Z offset */
    u16 rot_z;                   /* 0x06: Local Z rotation angle */
    u16 rot_x;                   /* 0x08: Local X rotation / spin parameter */
    u16 rot_y;                   /* 0x0A: Local Y rotation angle */
    s8 child_idx;                /* 0x0C: Child part index */
    s8 sibling_idx;              /* 0x0D: Sibling part index */
    s16 state_0e;                /* 0x0E: Part animation/phase state */
} EraSiberiaHandlersBhSiberiaPartNode;

/* 0x68-byte actor archetype entry anchored at gArenaWork_0010. */
typedef struct EraSiberiaHandlersBhSiberiaEnemyDef {
    u8 slot_00[0x0C];            /* 0x00..0x0B: Leading archetype fields */
    s16 explosion_scale;         /* 0x0C: Explosion radius / height offset */
    u8 slot_0e[0x12];            /* 0x0E..0x1F: Intermediate archetype bytes */
    s16 aim_off_x_20;            /* 0x20: Aim target offset X */
    s16 aim_off_y_22;            /* 0x22: Aim target offset Y */
    s16 aim_off_z_24;            /* 0x24: Aim target offset Z */
    u8 slot_26[6];               /* 0x26..0x2B: Intermediate archetype bytes */
    s16 fire_off_x_2c;           /* 0x2C: Muzzle fire offset X */
    s16 fire_off_y_2e;           /* 0x2E: Muzzle fire offset Y */
    s16 fire_off_z_30;           /* 0x30: Muzzle fire offset Z */
    u8 slot_32[8];               /* 0x32..0x39: Intermediate archetype bytes */
    u16 max_health;              /* 0x3A: Maximum archetype health */
    u8 slot_3c[2];               /* 0x3C..0x3D: Intermediate archetype bytes */
    s16 speed_step;              /* 0x3E: Speed acceleration step */
    s16 target_speed;            /* 0x40: Target forward speed */
    s16 turn_rate_42;            /* 0x42: Angular turn rate */
    u8 slot_44[0x10];            /* 0x44..0x53: Intermediate archetype bytes */
    u32 flags_54;                /* 0x54: Archetype capability bitflags */
    s16 hover_height;            /* 0x58: Base hover height offset */
    u8 slot_5a[0x0E];            /* 0x5A..0x67: Trailing archetype bytes */
} EraSiberiaHandlersBhSiberiaEnemyDef;

/* 0x70-byte player/vehicle archetype entry anchored at gArenaWork_0018. */
typedef struct BhSiberiaVehicleDef {
    s16 hit_radius;              /* 0x00: Vehicle/player collision radius */
    u8 slot_02[0x6E];            /* 0x02..0x6F: Remaining archetype fields */
} BhSiberiaVehicleDef;

/* Runtime view of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct EraSiberiaHandlersBhSiberiaPlayer {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    u8 slot_06[0x14];            /* 0x06..0x19: Intermediate player fields */
    u8 type_id;                  /* 0x1A: Vehicle/player form identifier */
    u8 slot_1b[7];               /* 0x1B..0x21: Intermediate player bytes */
    s16 shake_x_22;              /* 0x22: Camera/impact jitter X */
    s16 shake_y_24;              /* 0x24: Camera/impact jitter Y */
    s16 shake_z_26;              /* 0x26: Camera/impact jitter Z */
} EraSiberiaHandlersBhSiberiaPlayer;

#endif /* ERAS_ERA_SIBERIA_HANDLERS_H */
