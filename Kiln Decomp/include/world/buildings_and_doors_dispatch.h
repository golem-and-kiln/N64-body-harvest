#ifndef WORLD_BUILDINGS_AND_DOORS_DISPATCH_H
#define WORLD_BUILDINGS_AND_DOORS_DISPATCH_H

#include "common.h"

/* Actor state bitflags tested and updated by world/buildings_and_doors_dispatch (offset 0x20). */
#define BH_BLD_FLAG_BIT_11             0x00000800U
#define BH_BLD_FLAG_BIT_12             0x00001000U
#define BH_BLD_FLAG_BIT_13             0x00002000U
#define BH_BLD_FLAG_BIT_14             0x00004000U
#define BH_BLD_FLAG_BIT_15             0x00008000U
#define BH_BLD_FLAG_BIT_26             0x04000000U
#define BH_BLD_FLAG_BIT_27             0x08000000U
#define BH_BLD_FLAG_BIT_30             0x40000000U
#define BH_BLD_FLAG_BIT_31             0x80000000U
#define BH_BLD_FLAG_MASK_12_14         (BH_BLD_FLAG_BIT_12 | BH_BLD_FLAG_BIT_14)
#define BH_BLD_FLAG_MASK_12_30         (BH_BLD_FLAG_BIT_12 | BH_BLD_FLAG_BIT_30)
#define BH_BLD_FLAG_MASK_13_14         (BH_BLD_FLAG_BIT_13 | BH_BLD_FLAG_BIT_14)

/* Actor slot_47 ground/collision status bitmasks. */
#define BH_BLD_SLOT47_BIT_0            0x01U
#define BH_BLD_SLOT47_BIT_2            0x04U
#define BH_BLD_SLOT47_BIT_3            0x08U
#define BH_BLD_SLOT47_MASK_1_TO_3      0x0EU

/* Sentinel, index, angle, and gameplay threshold constants. */
#define BH_BLD_INDEX_MASK_U8           0xFFU
#define BH_BLD_SLOT_INVALID            0xFF
#define BH_BLD_SOUND_HANDLE_NONE       0xFFU
#define BH_BLD_TICK_PHASE_MASK         0x3FU
#define BH_BLD_QUARTER_TURN            0x4000
#define BH_BLD_JOINT_ANGLE_LIMIT       0x2000
#define BH_BLD_JOINT_YAW_CLAMP         0x1000
#define BH_BLD_FIXED16_SCALE           32768.0
#define BH_BLD_SLOPE_PROBE_DIST        30.0
#define BH_BLD_SLOPE_SAMPLE_BASE       100.0f
#define BH_BLD_LEAP_EFFECT_OFFSET      120.0f

/* Movement, distance, and timer constants. */
#define BH_BLD_PROXIMITY_STOP_DIST     0xC00
#define BH_BLD_DIST_CLAMP_BASE         0xFA
#define BH_BLD_DIST_CLOSE_64           0x64
#define BH_BLD_DIST_RANGE_C9           0xC9
#define BH_BLD_DIST_NEAR_1F4           0x1F4
#define BH_BLD_DIST_MID_3E8            0x3E8
#define BH_BLD_DIST_FAR_5DC            0x5DC
#define BH_BLD_ROT_STEP_7D0            0x7D0
#define BH_BLD_ROT_WRAP_7D1            0x7D1
#define BH_BLD_JOINT_STEP_320          0x320
#define BH_BLD_JOINT_TOLERANCE_321     0x321
#define BH_BLD_SLOT10_MAX              0x400
#define BH_BLD_SLOT10_CLAMP_LIMIT      0x401
#define BH_BLD_LAND_DAMAGE_500         0x1F4
#define BH_BLD_WAVE_RING_SMALL         2.0f
#define BH_BLD_WAVE_RING_LARGE         3.0f
#define BH_BLD_COOLDOWN_BASE_45        0x2D
#define BH_BLD_COOLDOWN_ERA_STEP       5

/* Scripted joint-sequence status codes returned by BuildingsAnd_021 / WorldGrid_075. */
#define BH_BLD_SEQ_TRIGGER             2
#define BH_BLD_SEQ_DONE                3

/* Era IDs switched on via gBhState_0004 during attack timing selection. */
typedef enum BhBldEraId {
    BH_BLD_ERA_GREECE  = 1,
    BH_BLD_ERA_JAVA    = 2,
    BH_BLD_ERA_AMERICA = 3
} BhBldEraId;

/* Typed callback adapters for callees whose bh_prototypes.h stubs return void. */
typedef s8 (*BhBldStepSeqFn)(u8 actor_idx, s16 part_a, s16 part_b);
typedef s32 (*BhBldPartCheckFn)(u8 actor_idx, s16 part_idx, s32 threshold);
typedef s32 (*BhBldMoveQueryFn)(u8 actor_idx, s32 mode, u32 flags);

/* Union for converting a 32-bit guest virtual address into a host pointer without casts. */
typedef union BhBldAddrConv {
    uintptr_t addr;
    void *ptr;
} BhBldAddrConv;

/* 0x50-byte actor table entry at gBhState_0007. */
typedef struct BhBldActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    s16 yaw;                     /* 0x06: Facing yaw angle */
    s16 roll_08;                 /* 0x08: Lateral terrain slope angle */
    s16 pitch_0A;                /* 0x0A: Longitudinal terrain slope angle */
    s16 root_part_idx;           /* 0x0C: Root index in gArenaWork_0002 part table */
    s16 base_yaw;                /* 0x0E: Base heading / target yaw */
    s16 slot_10;                 /* 0x10: Vertical velocity / jump impulse */
    s16 speed_12;                /* 0x12: Forward speed */
    s16 home_x;                  /* 0x14: Home/origin world X coordinate */
    u8 data_16[2];               /* 0x16..0x17: Intermediate actor bytes */
    s16 home_z;                  /* 0x18: Home/origin world Z coordinate */
    u8 aux_idx;                  /* 0x1A: Index into 0x68-byte gArenaWork_0010 table */
    u8 slot_1B;                  /* 0x1B: Unidentified actor byte */
    s16 slot_1C;                 /* 0x1C: Health/hit counter compared against aux slot_3A / 4 */
    s16 cooldown;                /* 0x1E: Frame countdown timer */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 data_24[8];               /* 0x24..0x2B: Intermediate actor bytes */
    s16 age_counter;             /* 0x2C: Sequence / countdown timer */
    u8 data_2E[2];               /* 0x2E..0x2F: Intermediate actor bytes */
    s16 slot_30;                 /* 0x30: Grounded reference Y coordinate */
    u8 data_32[2];               /* 0x32..0x33: Intermediate actor bytes */
    s16 slot_34;                 /* 0x34: Ground contact counter */
    u8 anim_step;                /* 0x36: Animation sequence step */
    u8 data_37[3];               /* 0x37..0x39: Intermediate actor bytes */
    s16 slot_3A;                 /* 0x3A: Secondary frame countdown */
    u8 slot_3C;                  /* 0x3C: Leap impact pending flag */
    u8 data_3D[2];               /* 0x3D..0x3E: Intermediate actor bytes */
    u8 slot_3F;                  /* 0x3F: Audio/loop handle (0xFF when none) */
    u8 data_40[7];               /* 0x40..0x46: Intermediate actor bytes */
    u8 slot_47;                  /* 0x47: Ground / collision status bitfield */
    u8 data_48[3];               /* 0x48..0x4A: Intermediate actor bytes */
    s8 slot_4B;                  /* 0x4B: Cleared when sequence starts */
    u8 data_4C[2];               /* 0x4C..0x4D: Intermediate actor bytes */
    s8 target_valid;             /* 0x4E: Non-zero when target is in line/range */
    u8 slot_4F;                  /* 0x4F: Trailing actor byte */
} BhBldActor;

/* 0x10-byte articulated part entry at gArenaWork_0002. */
typedef struct BhBldPart {
    s16 pos_x;                   /* 0x00: Part local X position */
    s16 pos_y;                   /* 0x02: Part local Y position */
    s16 pos_z;                   /* 0x04: Part local Z position */
    s16 angle_06;                /* 0x06: Primary joint pitch/turn angle */
    u16 rot_08;                  /* 0x08: Secondary roll/rotation angle */
    u16 yaw_0A;                  /* 0x0A: Joint yaw/pitch angle */
    s8 child_c;                  /* 0x0C: Linked child part index C (gArenaWork_0005) */
    s8 child_d;                  /* 0x0D: Linked child part index D */
    s16 state_0E;                /* 0x0E: Part state flag */
} BhBldPart;

/* 0x68-byte auxiliary actor archetype entry at gArenaWork_0010. */
typedef struct BhBldAuxWork {
    u8 data_00[0x0C];            /* 0x00..0x0B: Leading archetype bytes */
    s16 slot_0C;                 /* 0x0C: Height clearance / debris radius (gArenaWork_0011) */
    u8 data_0E[0x2C];            /* 0x0E..0x39: Intermediate archetype bytes */
    u16 slot_3A;                 /* 0x3A: Max value / 4 smoke threshold */
    u8 data_3C[4];               /* 0x3C..0x3F: Intermediate archetype bytes */
    s16 slot_40;                 /* 0x40: Max forward speed (gArenaWork_0057) */
    s16 slot_42;                 /* 0x42: Joint angle margin subtracted from 0x2000 */
    u8 data_44[0x24];            /* 0x44..0x67: Trailing archetype bytes */
} BhBldAuxWork;

/* View of the active player/vehicle record referenced by gBhState_0019. */
typedef struct BhBldPlayerTarget {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    u8 data_06[0x14];            /* 0x06..0x19: Intermediate player fields */
    u8 vehicle_flag;             /* 0x1A: Non-zero when inside a vehicle */
    u8 data_1B[5];               /* 0x1B..0x1F: Trailing player fields */
} BhBldPlayerTarget;

#endif /* WORLD_BUILDINGS_AND_DOORS_DISPATCH_H */
