#ifndef WORLD_BUILDINGS_AND_DOORS_STATE_H
#define WORLD_BUILDINGS_AND_DOORS_STATE_H

#include "common.h"

/* Actor slot bitflags used by building-targeting drones and turrets (offset 0x20). */
#define BH_BLDG_FLAG_BIT_05             0x00000020U
#define BH_BLDG_FLAG_BIT_06             0x00000040U
#define BH_BLDG_FLAG_BIT_08             0x00000100U
#define BH_BLDG_FLAG_BITS_9_10          0x00000600U
#define BH_BLDG_FLAG_BIT_12             0x00001000U
#define BH_BLDG_FLAG_BIT_13             0x00002000U
#define BH_BLDG_FLAG_BIT_14             0x00004000U
#define BH_BLDG_FLAG_BIT_15             0x00008000U
#define BH_BLDG_FLAG_BIT_16             0x00010000U
#define BH_BLDG_FLAG_BIT_17             0x00020000U
#define BH_BLDG_FLAG_BIT_27             0x08000000U
#define BH_BLDG_FLAG_BIT_30             0x40000000U
#define BH_BLDG_FLAG_BIT_31             0x80000000U

#define BH_BLDG_FLAGS_BITS_12_TO_15     (BH_BLDG_FLAG_BIT_12 | BH_BLDG_FLAG_BIT_13 | BH_BLDG_FLAG_BIT_14 | BH_BLDG_FLAG_BIT_15)
#define BH_BLDG_FLAGS_BITS_13_14        (BH_BLDG_FLAG_BIT_13 | BH_BLDG_FLAG_BIT_14)
#define BH_BLDG_FLAGS_BITS_13_15        (BH_BLDG_FLAG_BIT_13 | BH_BLDG_FLAG_BIT_15)
#define BH_BLDG_FLAGS_BITS_16_17        (BH_BLDG_FLAG_BIT_16 | BH_BLDG_FLAG_BIT_17)
#define BH_BLDG_FLAGS_ATTACK_CLEAR      (BH_BLDG_FLAG_BIT_06 | BH_BLDG_FLAG_BIT_08 | BH_BLDG_FLAG_BIT_15 | BH_BLDG_FLAG_BIT_27)

/* Shared building-drone thresholds, offsets, and angle constants. */
#define BH_BLDG_SLOT_INVALID_U8         0xFFU
#define BH_BLDG_TRIG_SCALE              32768.0
#define BH_BLDG_YAW_QUARTER_TURN        0x4000
#define BH_BLDG_YAW_HALF_TURN           0x8000
#define BH_BLDG_STATUS_FLAG_01          0x01U
#define BH_BLDG_TRACK_SHIFT_BITS        12U
#define BH_BLDG_TRACK_MASK_01           0x01U
#define BH_BLDG_TRACK_MASK_04           0x04U
#define BH_BLDG_ERA_ZONE_COUNT          32
#define BH_BLDG_AGE_ABORT_THRESHOLD     0x0BB9
#define BH_BLDG_SEQ_EVENT_FIRE          1
#define BH_BLDG_SEQ_DONE_3              3
#define BH_BLDG_SEQ_DONE_5              5
#define BH_BLDG_SEQ_DONE_8              8

/* Union for converting a 32-bit guest pointer in gBhState_0019 into a host pointer without casts. */
typedef union BhBldgAddrConv {
    uintptr_t addr;
    void *ptr;
} BhBldgAddrConv;

/* 0x50-byte actor slot entry at gBhState_0007. */
typedef struct BhBldgActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    u8 data_08[4];              /* 0x08..0x0B: Intermediate actor bytes */
    s16 root_part_idx;          /* 0x0C: Root index in gArenaWork_0002 */
    s16 base_yaw;               /* 0x0E: Base heading / target angle */
    s16 slot_10;                /* 0x10: Auxiliary s16 slot */
    s16 speed_12;               /* 0x12: Forward speed / movement rate */
    s16 target_x;               /* 0x14: Target world X coordinate */
    s16 target_y;               /* 0x16: Target world Y coordinate */
    s16 target_z;               /* 0x18: Target world Z coordinate */
    u8 aux_idx;                 /* 0x1A: Index into gArenaWork_0010 */
    u8 slot_1B;                 /* 0x1B: Auxiliary u8 slot */
    u8 data_1C[2];              /* 0x1C..0x1D: Intermediate actor bytes */
    s16 anim_timer_1E;          /* 0x1E: Attack animation countdown */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 stage_24;                /* 0x24: Active wave/stage counter */
    u8 parent_idx;              /* 0x25: Controller/parent slot index in gBhState_0007 */
    u8 spawn_count;             /* 0x26: Remaining spawn/charge count */
    u8 data_27[3];              /* 0x27..0x29: Intermediate actor bytes */
    s16 aim_yaw_2A;             /* 0x2A: Computed aim yaw angle */
    s16 cooldown_2C;            /* 0x2C: Cooldown timer */
    u8 data_2E[6];              /* 0x2E..0x33: Intermediate actor bytes */
    s16 lock_timer_34;          /* 0x34: Lock/phase timer */
    u8 seq_step_36;             /* 0x36: Sequence step counter */
    u8 data_37;                 /* 0x37: Intermediate actor byte */
    s16 target_idx;             /* 0x38: Target actor or building slot index */
    s16 age_3A;                 /* 0x3A: Active lifetime counter */
    u8 data_3C;                 /* 0x3C: Intermediate actor byte */
    s8 init_flag_3D;            /* 0x3D: Inherited initialization byte */
    u8 data_3E[9];              /* 0x3E..0x46: Intermediate actor bytes */
    u8 status_47;               /* 0x47: Status bitfield (bit 0 tested) */
    s16 ready_state_48;         /* 0x48: Readiness / initial timer value */
    u8 data_4A[6];              /* 0x4A..0x4F: Trailing actor bytes */
} BhBldgActor;

/* 0x50-byte parent/controller actor view at gBhState_0007. */
typedef struct BhBldgParentActor {
    u8 data_00[0x10];           /* 0x00..0x0F: Leading controller bytes */
    s32 burst_timer_10;         /* 0x10: Active burst / attack duration timer */
    u8 data_14[7];              /* 0x14..0x1A: Intermediate controller bytes */
    u8 active_token_1B;         /* 0x1B: Linked effect/object slot (0xFF when none) */
    u8 data_1C[2];              /* 0x1C..0x1D: Intermediate controller bytes */
    u8 slot_1E;                 /* 0x1E: Linked sub-slot index (0xFF when none) */
    u8 data_1F;                 /* 0x1F: Alignment/reserved byte */
    u32 flags;                  /* 0x20: Controller state bitmask */
    u8 data_24[8];              /* 0x24..0x2B: Intermediate controller bytes */
    s16 cooldown_2C;            /* 0x2C: Controller cooldown timer */
    u8 data_2E[0x0B];           /* 0x2E..0x38: Intermediate controller bytes */
    u8 building_idx_39;         /* 0x39: Targeted building index in gBhState_0015 */
    u8 data_3A[0x16];           /* 0x3A..0x4F: Trailing controller bytes */
} BhBldgParentActor;

/* 0x10-byte articulated part node at gArenaWork_0002. */
typedef struct BhBldgPart {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u16 angle_06;               /* 0x06: Joint rotation X/pitch */
    u16 rot_08;                 /* 0x08: Joint rotation Y */
    u16 yaw_0A;                 /* 0x0A: Joint rotation yaw */
    s8 child_c;                 /* 0x0C: Linked child part index C */
    s8 child_d;                 /* 0x0D: Linked child part index D */
    s16 state_0E;               /* 0x0E: Part animation state (0 when idle) */
} BhBldgPart;

/* 0x10-byte part target pose payload passed to WorldGrid_072. */
typedef struct BhBldgPartPose {
    s16 pos_x;                  /* 0x00: Target position X */
    s16 pos_y;                  /* 0x02: Target position Y */
    s16 pos_z;                  /* 0x04: Target position Z */
    s16 angle_x;                /* 0x06: Target X angle / jitter */
    s16 angle_y;                /* 0x08: Target Y angle / jitter */
    s16 angle_z;                /* 0x0A: Target Z angle / jitter */
    s16 step_0C;                /* 0x0C: Interpolation/duration parameter C */
    s16 step_0E;                /* 0x0E: Interpolation/duration parameter E */
} BhBldgPartPose;

/* 0x68-byte actor archetype parameters at gArenaWork_0010. */
typedef struct BhBldgAuxWork {
    u8 data_00[0x3E];           /* 0x00..0x3D: Leading archetype fields */
    s16 accel_3E;               /* 0x3E: Speed ramp step (gArenaWork_0013) */
    s16 speed_40;               /* 0x40: Target cruise speed (gArenaWork_0057) */
    s16 aim_tol_42;             /* 0x42: Yaw alignment tolerance (gArenaWork_0014) */
    u8 data_44[0x0D];           /* 0x44..0x50: Intermediate archetype bytes */
    u8 range_51;                /* 0x51: Range tuning parameter (gArenaWork_0817) */
    u8 data_52[0x16];           /* 0x52..0x67: Trailing archetype fields */
} BhBldgAuxWork;

/* 0x18-byte building instance entry at gBhState_0015. */
typedef struct BhBldgSlot {
    u8 data_00[6];              /* 0x00..0x05: Coordinates and leading bytes */
    u8 type_id;                 /* 0x06: Building archetype index (gBhState_0464) */
    u8 data_07;                 /* 0x07: Auxiliary building byte */
    u32 flags;                  /* 0x08: Building state flags (gBhState_0016) */
    u8 data_0C[3];              /* 0x0C..0x0E: Intermediate building bytes */
    s8 health_0F;               /* 0x0F: Current building integrity/HP */
    u8 data_10;                 /* 0x10: Auxiliary building byte */
    u8 zone_11;                 /* 0x11: Containing era zone index (gBhState_0465) */
    u8 data_12[6];              /* 0x12..0x17: Trailing building bytes */
} BhBldgSlot;

/* 0x20-byte building archetype entry at gArenaWork_0845. */
typedef struct BhBldgTypeInfo {
    s16 height_00;              /* 0x00: Vertical hover/target offset (gArenaWork_0845) */
    u8 data_02[3];              /* 0x02..0x04: Intermediate archetype bytes */
    s8 max_health_05;           /* 0x05: Maximum building integrity/HP (gArenaWork_0019) */
    u8 data_06[0x1A];           /* 0x06..0x1F: Trailing archetype bytes */
} BhBldgTypeInfo;

/* 0x10-byte era zone descriptor entry inside BhBldgEraZoneTable. */
typedef struct BhBldgEraZoneEntry {
    u8 data_00[0x10];           /* 0x00..0x0F: Zone bounds and metadata */
} BhBldgEraZoneEntry;

/* 0x200-byte per-era zone table anchored at gGameData_0364. */
typedef struct BhBldgEraZoneTable {
    BhBldgEraZoneEntry entries[BH_BLDG_ERA_ZONE_COUNT];
} BhBldgEraZoneTable;

/* Leading world position of the active player/vehicle struct at gBhState_0019. */
typedef struct BhBldgPlayerEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
} BhBldgPlayerEntity;

#endif /* WORLD_BUILDINGS_AND_DOORS_STATE_H */
