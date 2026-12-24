#ifndef ERAS_ERA_AMERICA_OPS_H
#define ERAS_ERA_AMERICA_OPS_H

#include "common.h"

/* Actor state bitflags tested and updated by America era boss/enemy tasks (offset 0x20). */
#define BH_AMERICA_FLAG_BIT_04          0x00000010
#define BH_AMERICA_FLAG_BIT_08          0x00000100
#define BH_AMERICA_FLAG_BIT_12          0x00001000
#define BH_AMERICA_FLAG_BIT_13          0x00002000
#define BH_AMERICA_FLAG_BIT_14          0x00004000
#define BH_AMERICA_FLAG_BIT_15          0x00008000
#define BH_AMERICA_FLAG_BIT_22          0x00400000
#define BH_AMERICA_FLAG_BIT_26          0x04000000
#define BH_AMERICA_FLAG_BIT_27          0x08000000
#define BH_AMERICA_FLAG_BITS_12_13      (BH_AMERICA_FLAG_BIT_12 | BH_AMERICA_FLAG_BIT_13)
#define BH_AMERICA_FLAG_BITS_12_14      (BH_AMERICA_FLAG_BIT_12 | BH_AMERICA_FLAG_BIT_14)
#define BH_AMERICA_FLAG_BITS_13_14      (BH_AMERICA_FLAG_BIT_13 | BH_AMERICA_FLAG_BIT_14)
#define BH_AMERICA_FLAG_BITS_13_15      (BH_AMERICA_FLAG_BIT_13 | BH_AMERICA_FLAG_BIT_15)
#define BH_AMERICA_FLAG_BITS_12_15      (BH_AMERICA_FLAG_BIT_12 | BH_AMERICA_FLAG_BIT_15)
#define BH_AMERICA_FLAG_BITS_14_15      (BH_AMERICA_FLAG_BIT_14 | BH_AMERICA_FLAG_BIT_15)
#define BH_AMERICA_FLAG_BITS_12_13_15   (BH_AMERICA_FLAG_BIT_12 | BH_AMERICA_FLAG_BIT_13 | BH_AMERICA_FLAG_BIT_15)
#define BH_AMERICA_FLAG_BITS_12_TO_15   (BH_AMERICA_FLAG_BIT_12 | BH_AMERICA_FLAG_BIT_13 | BH_AMERICA_FLAG_BIT_14 | BH_AMERICA_FLAG_BIT_15)

/* Era IDs and bitmasks used in America actor state updates. */
#define BH_AMERICA_ERA_ID_ALT           2
#define BH_AMERICA_ERA_ID_MAIN          3
#define BH_AMERICA_TRIG_SCALE           32768.0
#define BH_AMERICA_SCENE_SCALE_BITS     0x3D4CCCCD
#define BH_AMERICA_PLAYER_FLAGS_BIT_01  0x0002U
#define BH_AMERICA_SLOT_INVALID_U8      0xFFU
#define BH_AMERICA_PART_NONE            (-1)
#define BH_AMERICA_SLOT_INDEX_MASK      0x3FU
#define BH_AMERICA_ANGLE_MASK           0xFFFF
#define BH_AMERICA_ENTRY_SHIFT          12U
#define BH_AMERICA_ENTRY_MASK_LOW       0x01U
#define BH_AMERICA_ENTRY_MASK_HIGH      0x10U
#define BH_AMERICA_BODY_PART_FLAG_BIT0  0x01U

/* Scripted joint-sequence status codes returned by WorldGrid_075. */
#define BH_AMERICA_SEQ_TRIGGER_A        2
#define BH_AMERICA_SEQ_DONE_3           3
#define BH_AMERICA_SEQ_TRIGGER_B        4
#define BH_AMERICA_SEQ_DONE_5           5

/* Distance-squared thresholds and timer constants for America era entities. */
#define BH_AMERICA_DIST_SQ_120K         0x1D4C0
#define BH_AMERICA_DIST_SQ_100K         0x186A0
#define BH_AMERICA_DIST_SQ_200K         0x30D40
#define BH_AMERICA_DIST_SQ_300K         0x493E0
#define BH_AMERICA_DIST_SQ_360K         0x57E40
#define BH_AMERICA_DIST_NEAR_MAX        0x2EE
#define BH_AMERICA_RAND_THRESHOLD       0x2EE0
#define BH_AMERICA_RAND_MODULO_MASK     0x07
#define BH_AMERICA_RAND_PERIOD          120

/* Callback signature for CameraAnd_045 when reading its $v0 status return. */
typedef s32 (*BhAmericaAttackStartFn)(u8 actor_idx, s32 mode, u32 flags);

/* Union for converting a 32-bit N64 virtual address into a pointer without casts. */
typedef union BhAmericaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhAmericaAddrConv;

/* 0x50-byte actor table entry at gBhState_0007. */
typedef struct EraAmericaOpsBhAmericaActor {
    s16 pos_x;                   /* 0x00: World X position */
    s16 pos_y;                   /* 0x02: World Y position */
    s16 pos_z;                   /* 0x04: World Z position */
    s16 yaw;                     /* 0x06: Facing angle */
    u8 data_08[4];               /* 0x08..0x0B: Unidentified actor fields */
    s16 root_part_idx;           /* 0x0C: Root index in the gArenaWork_0002 part table */
    s16 base_yaw;                /* 0x0E: Base heading / target angle */
    s16 slot_10;                 /* 0x10: Unidentified s16 field */
    s16 slot_12;                 /* 0x12: Signed threshold checked against 0 */
    s16 home_x;                  /* 0x14: Reference world X coordinate */
    s16 slot_16;                 /* 0x16: Unidentified s16 field */
    s16 home_z;                  /* 0x18: Reference world Z coordinate */
    u8 aux_idx;                  /* 0x1A: Index into the 0x68-byte gArenaWork_0010 table */
    u8 slot_1B;                  /* 0x1B: Unidentified u8 field */
    s16 slot_1C;                 /* 0x1C: Value compared against aux slot_3A / 4 */
    s16 cooldown;                /* 0x1E: Frame countdown timer */
    s32 flags;                   /* 0x20: Actor state bitmask */
    u8 slot_24;                  /* 0x24: Unidentified u8 field */
    u8 slot_25;                  /* 0x25: Index/state byte checked against 0xFF */
    u8 timer_26;                 /* 0x26: Frame countdown / spin counter */
    u8 data_27[3];               /* 0x27..0x29: Unidentified bytes */
    s16 slot_2A;                 /* 0x2A: Angle/heading compared with base_yaw */
    s16 age_counter;             /* 0x2C: Frame/age counter */
    u8 data_2E[8];               /* 0x2E..0x35: Unidentified bytes */
    u8 anim_step;                /* 0x36: Sequence step counter */
    u8 slot_37;                  /* 0x37: Unidentified u8 field */
    s16 slot_38;                 /* 0x38: Index into 0x18-byte gBhState_0016 table */
    u8 data_3A[2];               /* 0x3A..0x3B: Unidentified bytes */
    s8 phase_timer;              /* 0x3C: Phase countdown timer */
    s8 init_flag;                /* 0x3D: One-time init marker (-1 before init) */
    u8 data_3E[9];               /* 0x3E..0x46: Unidentified bytes */
    u8 slot_47;                  /* 0x47: Byte bitfield (bit 0 tested) */
    s16 ready_state;             /* 0x48: Attack readiness state */
    u8 slot_4A;                  /* 0x4A: Unidentified u8 field */
    s8 slot_4B;                  /* 0x4B: Cleared on attack start */
    u8 data_4C[2];               /* 0x4C..0x4D: Unidentified bytes */
    s8 target_valid;             /* 0x4E: Non-zero when target is valid */
    u8 slot_4F;                  /* 0x4F: Unidentified u8 field */
} EraAmericaOpsBhAmericaActor;

/* 0x10-byte articulated part entry at gArenaWork_0002. */
typedef struct BhAmericaPart {
    s16 pos_x;                   /* 0x00: Part local X offset/position */
    s16 pos_y;                   /* 0x02: Part local Y offset/position */
    s16 pos_z;                   /* 0x04: Part local Z offset/position */
    u16 angle_06;                /* 0x06: Joint angle (alias gArenaWork_0003) */
    u16 rot_08;                  /* 0x08: Secondary rotation angle */
    u16 yaw_0A;                  /* 0x0A: Joint yaw angle (alias gArenaWork_0004) */
    s8 child_c;                  /* 0x0C: Linked part index C (alias gArenaWork_0005) */
    s8 child_d;                  /* 0x0D: Linked part index D */
    s16 state_0E;                /* 0x0E: Part state flag (0 when idle) */
} BhAmericaPart;

/* 0x68-byte auxiliary actor data entry at gArenaWork_0010. */
typedef struct BhAmericaAuxWork {
    u8 data_00[0x0C];            /* 0x00..0x0B: Unidentified aux bytes */
    s16 slot_0C;                 /* 0x0C: Value scaled by 0.75 (alias gArenaWork_0011) */
    u8 data_0E[0x12];            /* 0x0E..0x1F: Unidentified aux bytes */
    s16 slot_20;                 /* 0x20: Local offset X */
    s16 slot_22;                 /* 0x22: Local offset Y */
    s16 slot_24;                 /* 0x24: Local offset Z */
    u8 data_26[6];               /* 0x26..0x2B: Unidentified aux bytes */
    s16 slot_2C;                 /* 0x2C: Computed X output */
    s16 slot_2E;                 /* 0x2E: Computed Y output */
    s16 slot_30;                 /* 0x30: Computed Z output */
    u8 data_32[8];               /* 0x32..0x39: Unidentified aux bytes */
    u16 slot_3A;                 /* 0x3A: Max value / 4 threshold */
    u8 data_3C[0x1C];            /* 0x3C..0x57: Unidentified aux bytes */
    s16 slot_58;                 /* 0x58: Alternate local offset Y */
    u8 data_5A[0x0E];            /* 0x5A..0x67: Unidentified aux bytes */
} BhAmericaAuxWork;

/* 0x18-byte table entry at gBhState_0016. */
typedef struct BhAmericaTrackEntry {
    u32 flags;                   /* 0x00: Entry bitflags */
    u8 data_04[0x14];            /* 0x04..0x17: Remaining entry fields */
} BhAmericaTrackEntry;

/* View of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhAmericaPlayerTarget {
    s16 pos_x;                   /* 0x00: World X position */
    s16 pos_y;                   /* 0x02: World Y position */
    s16 pos_z;                   /* 0x04: World Z position */
    u8 data_06[0x14];            /* 0x06..0x19: Unidentified target fields */
    u8 vehicle_flag;             /* 0x1A: Non-zero when inside a vehicle */
    u8 data_1B[5];               /* 0x1B..0x1F: Unidentified target fields */
    u16 flags_20;                /* 0x20: Target status flags */
} BhAmericaPlayerTarget;

/* 0x10-byte animation frame record at gAmericaData_0002. */
typedef struct BhAmericaAnimFrame16 {
    u8 data_00[0x10];            /* 0x00..0x0F: Frame payload passed to WorldGrid_072 */
} BhAmericaAnimFrame16;

#endif /* ERAS_ERA_AMERICA_OPS_H */
