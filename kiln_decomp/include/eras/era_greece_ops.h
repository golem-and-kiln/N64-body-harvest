#ifndef ERAS_ERA_GREECE_OPS_H
#define ERAS_ERA_GREECE_OPS_H

#include "common.h"

/* Actor state bitflags tested and updated by Greece era enemy/boss tasks (offset 0x20). */
#define BH_GREECE_FLAG_BIT_08           0x00000100U
#define BH_GREECE_FLAG_ACTIVE_MASK      0x00000600U
#define BH_GREECE_FLAG_BIT_11           0x00000800U
#define BH_GREECE_FLAG_BIT_12           0x00001000U
#define BH_GREECE_FLAG_BIT_13           0x00002000U
#define BH_GREECE_FLAG_BIT_14           0x00004000U
#define BH_GREECE_FLAG_BIT_15           0x00008000U
#define BH_GREECE_FLAG_BIT_20           0x00100000U
#define BH_GREECE_FLAG_BIT_26           0x04000000U
#define BH_GREECE_FLAG_BIT_30           0x40000000U
#define BH_GREECE_FLAG_BIT_31           0x80000000U
#define BH_GREECE_FLAG_MASK_12_15       (BH_GREECE_FLAG_BIT_12 | BH_GREECE_FLAG_BIT_15)
#define BH_GREECE_FLAG_MASK_12_13_15    (BH_GREECE_FLAG_BIT_12 | BH_GREECE_FLAG_BIT_13 | BH_GREECE_FLAG_BIT_15)
#define BH_GREECE_FLAG_MASK_12_30       (BH_GREECE_FLAG_BIT_12 | BH_GREECE_FLAG_BIT_30)

/* Actor slot_47 byte bitmasks and sentinel constants. */
#define BH_GREECE_SLOT47_BIT_0          0x01U
#define BH_GREECE_SLOT47_BIT_1          0x02U
#define BH_GREECE_SLOT47_BIT_2          0x04U
#define BH_GREECE_SLOT47_BIT_3          0x08U
#define BH_GREECE_INDEX_MASK_U8         0xFFU
#define BH_GREECE_SLOT_INVALID_U8       0xFFU
#define BH_GREECE_ACTOR_TYPE_26         0x1AU
#define BH_GREECE_EFFECT_DISABLED       0xFCU
#define BH_GREECE_SLOT_MASK_3C          0x3CU
#define BH_GREECE_SLOT_MASK_3F          0x3FU
#define BH_GREECE_ENTRY_SHIFT           12U
#define BH_GREECE_ENTRY_MASK_LOW        0x01U
#define BH_GREECE_ENTRY_MASK_4          0x04U
#define BH_GREECE_ENTRY_MASK_10         0x10U

/* Display list, world-grid sequence, and gameplay thresholds for Greece tasks. */
#define BH_GREECE_GFX_DL_CMD            0x06000000U
#define BH_GREECE_ERA_MODE_1            1
#define BH_GREECE_SEQ_DONE_2            2
#define BH_GREECE_QUARTER_TURN          0x4000
#define BH_GREECE_ATTACK_DIST_MAX       0x7D0
#define BH_GREECE_LUNGE_GAP_MAX         0x8C
#define BH_GREECE_SHOCKWAVE_RADIUS      0x12C
#define BH_GREECE_DEBRIS_RADIUS_SCALE   1.5

/* Function-pointer adapters for callees whose bh_prototypes.h stubs return void. */
typedef s32 (*BhGreeceAttackStartFn)(u8 actor_idx, s32 mode, u32 flags);
typedef s16 (*BhGreeceSlopeSampleFn)(u8 actor_idx, s16 angle);

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhGreeceAddrConv {
    uintptr_t addr;
    void *ptr;
} BhGreeceAddrConv;

/* 8-byte F3DEX display list command record. */
typedef struct EraGreeceOpsBhGreeceGfxCmd {
    u32 w0;                     /* 0x00: F3DEX command word 0 */
    u32 w1;                     /* 0x04: F3DEX command word 1 */
} EraGreeceOpsBhGreeceGfxCmd;

/* 0x50-byte actor table entry at gBhState_0007. */
typedef struct EraGreeceOpsBhGreeceActor {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    s16 roll_08;                /* 0x08: Lateral tilt / rotation step X */
    s16 pitch_0A;               /* 0x0A: Longitudinal slope / rotation step Y */
    s16 root_part_idx;          /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 base_yaw;               /* 0x0E: Base heading / target angle */
    s16 slot_10;                /* 0x10: Vertical velocity / countdown threshold */
    s16 speed_12;               /* 0x12: Forward speed */
    s16 home_x;                 /* 0x14: Rotational delta / home X value */
    u8 data_16[2];              /* 0x16..0x17: Intermediate actor bytes */
    s16 home_z;                 /* 0x18: Rotational delta / home Z value */
    u8 aux_idx;                 /* 0x1A: Index into 0x68-byte gArenaWork_0010 table */
    u8 slot_1B;                 /* 0x1B: Inherited actor parameter byte */
    u8 data_1C[2];              /* 0x1C..0x1D: Intermediate actor bytes */
    s16 cooldown;               /* 0x1E: Frame countdown timer */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 slot_24;                 /* 0x24: Active sub-count / effect slot handle */
    u8 slot_25;                 /* 0x25: Parent actor index (0xFF when none) */
    u8 timer_26;                /* 0x26: Phase step / attack charge counter */
    u8 data_27[5];              /* 0x27..0x2B: Intermediate actor bytes */
    s16 age_counter;            /* 0x2C: Sequence / countdown timer */
    s16 slot_2E;                /* 0x2E: Spawn origin X coordinate */
    s16 slot_30;                /* 0x30: Spawn origin Y coordinate */
    s16 slot_32;                /* 0x32: Spawn origin Z coordinate */
    u8 data_34[2];              /* 0x34..0x35: Intermediate actor bytes */
    u8 anim_step;               /* 0x36: Animation sequence step */
    u8 data_37[2];              /* 0x37..0x38: Intermediate actor bytes */
    u8 slot_39;                 /* 0x39: Index into 0x18-byte gBhState_0016 table */
    s16 slot_3A;                /* 0x3A: Previous slot_10 value */
    u8 slot_3C;                 /* 0x3C: Spawned child actor index */
    s8 init_flag;               /* 0x3D: Initialization marker */
    u8 data_3E[9];              /* 0x3E..0x46: Intermediate actor bytes */
    u8 slot_47;                 /* 0x47: Ground / collision status bitfield */
    s16 ready_state;            /* 0x48: Deferred target Y / launch readiness */
    u8 data_4A[6];              /* 0x4A..0x4F: Trailing actor bytes */
} EraGreeceOpsBhGreeceActor;

/* 0x10-byte articulated part entry at gArenaWork_0002. */
typedef struct BhGreecePart {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u16 angle_06;               /* 0x06: Primary joint rotation angle */
    u16 rot_08;                 /* 0x08: Secondary rotation angle */
    u16 yaw_0A;                 /* 0x0A: Joint yaw angle */
    s8 child_c;                 /* 0x0C: Linked child part index C */
    s8 child_d;                 /* 0x0D: Linked child part index D */
    s16 state_0E;               /* 0x0E: Part state flag */
} BhGreecePart;

/* 0x68-byte auxiliary actor archetype entry at gArenaWork_0010. */
typedef struct BhGreeceAuxWork {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype bytes */
    s16 slot_0C;                /* 0x0C: Base hit radius / debris scale (gArenaWork_0011) */
    u8 data_0E[0x12];           /* 0x0E..0x1F: Intermediate archetype bytes */
    s16 slot_20;                /* 0x20: Computed world offset X */
    s16 slot_22;                /* 0x22: Computed world offset Y */
    s16 slot_24;                /* 0x24: Computed world offset Z */
    u8 data_26[0x1A];           /* 0x26..0x3F: Intermediate archetype bytes */
    s16 slot_40;                /* 0x40: Launch forward speed (gArenaWork_0057) */
    u8 data_42[0x26];           /* 0x42..0x67: Trailing archetype bytes */
} BhGreeceAuxWork;

/* 0x70-byte player/vehicle archetype entry at gArenaWork_0018. */
typedef struct BhGreeceVehicleTypeEntry {
    s16 hit_radius;             /* 0x00: Vehicle/player collision radius */
    u8 data_02[0x6E];           /* 0x02..0x6F: Remaining archetype fields */
} BhGreeceVehicleTypeEntry;

/* 0x18-byte table entry at gBhState_0016. */
typedef struct BhGreeceTrackEntry {
    u32 flags;                  /* 0x00: Entry bitflags */
    u8 data_04[0x14];           /* 0x04..0x17: Remaining entry fields */
} BhGreeceTrackEntry;

/* View of the active player/vehicle record referenced by gBhState_0019. */
typedef struct BhGreecePlayerTarget {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
    u8 data_06[0x14];           /* 0x06..0x19: Intermediate player fields */
    u8 type_id;                 /* 0x1A: Vehicle/player archetype index */
    u8 data_1B[5];              /* 0x1B..0x1F: Trailing player fields */
} BhGreecePlayerTarget;

/* 32-bit 3D vector used for SceneAnd_080 world-space output coordinates. */
typedef struct BhGreeceVec3i {
    s32 x;
    s32 y;
    s32 z;
} BhGreeceVec3i;

#endif /* ERAS_ERA_GREECE_OPS_H */
