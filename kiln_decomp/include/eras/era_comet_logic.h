#ifndef ERAS_ERA_COMET_LOGIC_H
#define ERAS_ERA_COMET_LOGIC_H

#include "common.h"
#include "types/bh_structs.h"

/* Actor, part, and archetype table strides. */
#define BH_COMET_ACTOR_STRIDE             0x50U
#define BH_COMET_PART_STRIDE              0x10U
#define BH_COMET_TYPE_STRIDE              0x68U

/* Sentinel indices and bitmasks. */
#define BH_COMET_ACTOR_NONE               0xFFU
#define BH_COMET_INDEX_MASK_U8            0xFFU
#define BH_COMET_ANGLE_MASK_U16           0xFFFFU

/* Actor state bitflags in BhCometActor.flags (offset 0x20). */
#define BH_COMET_FLAG_BIT_1000            0x00001000U /* Primary attack sequence active */
#define BH_COMET_FLAG_BIT_2000            0x00002000U /* Left-arm primary attack active */
#define BH_COMET_FLAG_BIT_4000            0x00004000U /* Right-arm primary or secondary-ready flag */
#define BH_COMET_FLAG_BIT_8000            0x00008000U /* Left-arm secondary attack active */
#define BH_COMET_FLAG_BIT_10000           0x00010000U /* Right-arm secondary attack active */
#define BH_COMET_FLAG_ATTACK_MASK         0x0001F000U /* Combined active attack mask (0x1000..0x10000) */
#define BH_COMET_FLAG_BARRAGE_ACTIVE      0x00040000U /* Radial barrage phase active on parent */
#define BH_COMET_FLAG_BUSY_MASK           0x0005E000U /* Combined arm/barrage busy mask */
#define BH_COMET_FLAG_HEAD_LASER          0x00080000U /* Head laser sequence active on parent */
#define BH_COMET_FLAG_LEAP_PENDING        0x00400000U /* Linked part/actor busy or leap pending */

/* Actor status_flags bits (offset 0x47). */
#define BH_COMET_STATUS_PATH_ALT          0x01U /* Boundary redirect triggered */
#define BH_COMET_STATUS_FORCE_LEAP        0x08U /* Forces leap trigger check */

/* Linked arm actor type IDs checked in Comet_Task_101 and Comet_Task_102. */
#define BH_COMET_TYPE_LEFT_ARM_A          0x1DU
#define BH_COMET_TYPE_RIGHT_ARM_A         0x1EU
#define BH_COMET_TYPE_LEFT_ARM_B          0x1FU
#define BH_COMET_TYPE_RIGHT_ARM_B         0x22U

/* Kinematic, trig, timer, and SFX constants. */
#define BH_COMET_FIXED16_SCALE            32768.0
#define BH_COMET_BARRAGE_RADIUS           800.0
#define BH_COMET_ANGLE_OCTANT             0x2000
#define BH_COMET_ANGLE_HALF               0x8000
#define BH_COMET_RING_ANGLE_STEP          0x2AAA
#define BH_COMET_BARRAGE_TRIPLE_COUNT     3
#define BH_COMET_BARRAGE_RING_COUNT       6
#define BH_COMET_SPEED_RECOIL             0x280
#define BH_COMET_TIMER_MOD_60             60U
#define BH_COMET_COOLDOWN_20              0x14
#define BH_COMET_COOLDOWN_100             0x64
#define BH_COMET_BARRAGE_COOLDOWN_BASE    0x64
#define BH_COMET_BARRAGE_COOLDOWN_MOD     100
#define BH_COMET_LEAP_COOLDOWN            0x3CU
#define BH_COMET_LEAP_RAND_MOD            50
#define BH_COMET_AIM_PITCH_THRESHOLD      3
#define BH_COMET_AIM_PITCH_STEP           2
#define BH_COMET_AIM_PITCH_CLAMP          2
#define BH_COMET_SIGHT_RANGE              0x800U
#define BH_COMET_LEAP_SIGHT_RANGE         0x2000U
#define BH_COMET_DIST_CHASE_LIMIT         0x7D1
#define BH_COMET_ARENA_WORK_41_IDLE       0x300
#define BH_COMET_ACTIVE_SCENE_READY       0x100
#define BH_COMET_SCENE_FLAG_1000          0x1000
#define BH_COMET_CAM_TRACK_SPEED          0x3000
#define BH_COMET_CAM_AIM_RATE             0x71C
#define BH_COMET_CAM_AIM_MIN              (-0x1555)
#define BH_COMET_CAM_AIM_MAX              0x100
#define BH_COMET_MOVE_CHASE_MIN           0x320
#define BH_COMET_MOVE_CHASE_MAX           0x3E8
#define BH_COMET_MOVE_PATROL_MAX          0x578
#define BH_COMET_CAM_LOOK_PARAM_A         0x80
#define BH_COMET_CAM_LOOK_PARAM_B         0x20U
#define BH_COMET_UNIT_SCALE_F32           1.0f

/* Projectile kinds and wave/audio IDs. */
#define BH_COMET_PROJ_KIND_TRIPLE         9U
#define BH_COMET_PROJ_KIND_RING           0x0AU
#define BH_COMET_PROJ_KIND_PAIR           0x0CU
#define BH_COMET_WAVE_BARRAGE             0x11
#define BH_COMET_WAVE_BEAM_FIRE           0x262
#define BH_COMET_WAVE_IDLE_A              0x25D
#define BH_COMET_WAVE_IDLE_B              0x270
#define BH_COMET_WAVE_MOVE_A              0x25E
#define BH_COMET_WAVE_MOVE_B              0x269

/* One-time vehicle physics setup IDs invoked when gCometData_0001 == 0. */
#define BH_COMET_VEH_INIT_A               0x71
#define BH_COMET_VEH_INIT_B               0x7A
#define BH_COMET_VEH_INIT_C               0x91
#define BH_COMET_VEH_INIT_D               0x9A

/* Fixed local offsets passed to SceneAnd_081 by Comet_Task_104 and Comet_Task_107. */
#define BH_COMET_TASK104_OFF_X            (-0x3B)
#define BH_COMET_TASK104_OFF_Y            0x117
#define BH_COMET_TASK104_OFF_Z            0xA9
#define BH_COMET_TASK107_OFF_X            (-0x96)
#define BH_COMET_TASK107_OFF_Y            (-0x25)
#define BH_COMET_TASK107_OFF_Z            0xD4

/* WorldGrid_075 / WorldGrid_076 animation step return codes. */
typedef enum BhCometGridStep {
    BH_COMET_GRID_STEP_1 = 1,
    BH_COMET_GRID_STEP_2 = 2,
    BH_COMET_GRID_STEP_3 = 3,
    BH_COMET_GRID_STEP_4 = 4,
    BH_COMET_GRID_STEP_5 = 5,
    BH_COMET_GRID_STEP_8 = 8
} BhCometGridStep;

/* Barrage pattern phases switched in Comet_Task_101. */
typedef enum BhCometBarragePhase {
    BH_COMET_BARRAGE_PAIR   = 0,
    BH_COMET_BARRAGE_TRIPLE = 1,
    BH_COMET_BARRAGE_RING   = 2
} BhCometBarragePhase;

/* Typed function-pointer adapters for callees whose bh_prototypes.h signature differs from ABI. */
typedef s8 (*BhCometWorldGridStep76Fn)(s32 actor_idx, u8 part_count, s32 end_frame, s16 *part_indices, const void *anim_table);
typedef s16 (*BhCometAimPitchFn)(s16 x0, s16 y0, s16 z0, s16 x1, s16 y1, s16 z1);

/* Union for converting a 32-bit guest virtual address into a host pointer without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraCometLogicBhCometActor {
    s16 pos_x;             /* 0x00: World X coordinate */
    s16 pos_y;             /* 0x02: World Y coordinate */
    s16 pos_z;             /* 0x04: World Z coordinate */
    s16 yaw;               /* 0x06: Facing yaw angle */
    s16 slot_08;           /* 0x08: Lateral/roll field */
    s16 pitch;             /* 0x0A: Pitch/tilt angle */
    s16 root_part_idx;     /* 0x0C: Root index in gArenaWork_0002 part table */
    s16 base_yaw;          /* 0x0E: Target/base yaw passed to WorldGrid_060 */
    s16 slot_10;           /* 0x10: Reserved actor halfword */
    s16 speed;             /* 0x12: Forward speed / recoil velocity */
    u8 slot_14[6];         /* 0x14..0x19: Intermediate actor bytes */
    u8 type_id;            /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1B;            /* 0x1B: Reserved actor byte */
    s16 health_1C;         /* 0x1C: Health/damage metric clamped to gArenaWork_0040 */
    s16 cooldown;          /* 0x1E: General action cooldown timer */
    u32 flags;             /* 0x20: Actor state bitmask */
    u8 leap_cooldown;      /* 0x24: Leap trigger cooldown timer */
    u8 parent_idx;         /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 attack_step;        /* 0x26: Active attack/barrage step counter */
    u8 slot_27[5];         /* 0x27..0x2B: Intermediate actor bytes */
    s16 phase_timer;       /* 0x2C: Phase / barrage delay timer */
    u8 slot_2E[8];         /* 0x2E..0x35: Intermediate actor bytes */
    u8 phase_substate;     /* 0x36: Substate index */
    u8 slot_37[3];         /* 0x37..0x39: Intermediate actor bytes */
    s16 aim_pitch;         /* 0x3A: Aiming/sequence state counter */
    s8 barrage_phase;      /* 0x3C: Barrage pattern phase (BhCometBarragePhase) */
    u8 slot_3D[10];        /* 0x3D..0x46: Intermediate actor bytes */
    u8 status_flags;       /* 0x47: Behavior status bitmask */
    u8 slot_48[3];         /* 0x48..0x4A: Intermediate actor bytes */
    u8 burst_step;         /* 0x4B: Secondary burst counter */
    u8 slot_4C[4];         /* 0x4C..0x4F: Trailing actor bytes */
} EraCometLogicBhCometActor;

/* 0x50-byte linked-slot view of gBhState_0007 storing child actor indices at 0x00..0x02. */
typedef struct EraCometLogicBhCometLinkedActor {
    u8 link_0;             /* 0x00: First linked child actor index */
    u8 link_1;             /* 0x01: Second linked child actor index (0xFF when absent) */
    u8 link_2;             /* 0x02: Third linked child actor index (0xFF when absent) */
    u8 slot_03[0x1D];      /* 0x03..0x1F: Intermediate actor bytes */
    u32 flags;             /* 0x20: Parent/controller state bitmask */
    u8 slot_24[0x2C];      /* 0x24..0x4F: Trailing actor bytes */
} EraCometLogicBhCometLinkedActor;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct EraCometLogicBhCometPartNode {
    s16 pos_x;             /* 0x00: Local X offset */
    s16 pos_y;             /* 0x02: Local Y offset */
    s16 pos_z;             /* 0x04: Local Z offset */
    u16 rot_z;             /* 0x06: Local Z rotation angle */
    s16 rot_x;             /* 0x08: Local X rotation angle */
    s16 rot_y;             /* 0x0A: Local Y rotation angle */
    s8 child_idx;          /* 0x0C: Child part index */
    s8 sibling_idx;        /* 0x0D: Sibling part index */
    u16 slot_0E;           /* 0x0E: Trailing part halfword */
} EraCometLogicBhCometPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct EraCometLogicBhCometActorTypeInfo {
    u8 slot_00[0x20];      /* 0x00..0x1F: Leading archetype fields */
    Vec3s target_offset;   /* 0x20..0x25: Transformed primary joint offset */
    u8 slot_26[6];         /* 0x26..0x2B: Intermediate archetype fields */
    Vec3s probe_offset;    /* 0x2C..0x31: Transformed secondary joint offset */
    u8 slot_32[0x36];      /* 0x32..0x67: Trailing archetype fields */
} EraCometLogicBhCometActorTypeInfo;

/* World position header of the active player/vehicle record at gBhState_0019. */
typedef struct BhCometPlayerView {
    s16 pos_x;             /* 0x00: World X coordinate */
    s16 pos_y;             /* 0x02: World Y coordinate */
    s16 pos_z;             /* 0x04: World Z coordinate */
} BhCometPlayerView;

#endif /* ERAS_ERA_COMET_LOGIC_H */
