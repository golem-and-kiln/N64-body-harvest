#ifndef WORLD_BUILDINGS_AND_DOORS_OPS_H
#define WORLD_BUILDINGS_AND_DOORS_OPS_H

#include "common.h"

/* Probe sweep side selected per frame modulo 3 in BuildingsAnd_025. */
typedef enum BhBldProbeSweepSide {
    BH_BLD_PROBE_LEFT   = 0,
    BH_BLD_PROBE_CENTER = 1,
    BH_BLD_PROBE_RIGHT  = 2
} BhBldProbeSweepSide;

/* Actor index masks, sentinels, and general fixed-point constants. */
#define BH_BLD_ACTOR_INDEX_MASK        0xFFU
#define BH_BLD_INDEX_NONE              0xFFU
#define BH_BLD_NEARBY_ACTOR_LIMIT      0xFF
#define BH_BLD_ZONE_NONE               (-1)
#define BH_BLD_PART_STATE_IDLE         0
#define BH_BLD_PHASE_TOGGLE_MASK       1U
#define BH_BLD_QUARTER_TURN            0x4000
#define BH_BLD_ANGLE_MASK              0xFFFFU
#define BH_BLD_TILE_COORD_SHIFT        8
#define BH_BLD_TRIG_SCALE              32768.0
#define BH_BLD_PROBE_STEP_DIST         256.0
#define BH_BLD_PROBE_WING_MULT         2.0
#define BH_BLD_PROBE_SWEEP_MOD         3U

/* Altitude tracking, pitch damping, and vertical velocity bounds. */
#define BH_BLD_PLAYER_FLAG_BIT1        2U
#define BH_BLD_PITCH_STEP              0x1F4
#define BH_BLD_PITCH_DAMPING           0.9
#define BH_BLD_MIN_SPEED_FAST          0x300
#define BH_BLD_MIN_SPEED_FAST_THRESH   0x301
#define BH_BLD_MIN_SPEED_SLOW          0x100
#define BH_BLD_MIN_SPEED_SLOW_THRESH   0x101
#define BH_BLD_SUBMERGED_OFFSET        0x64
#define BH_BLD_PLAYER_HEIGHT_OFFSET    0xC8
#define BH_BLD_PITCH_DIST_DIV          160
#define BH_BLD_PITCH_RATIO_MAX         1.0

/* Actor status bitflags (BhBldActor.flags at offset 0x20). */
#define BH_BLD_ACTOR_FLAG_BIT5         0x00000020
#define BH_BLD_ACTOR_FLAG_BIT8         0x00000100
#define BH_BLD_ACTOR_FLAG_BIT9         0x00000200
#define BH_BLD_ACTOR_FLAG_BIT10        0x00000400
#define BH_BLD_ACTOR_FLAG_BIT11        0x00000800
#define BH_BLD_ACTOR_FLAG_BIT12        0x00001000
#define BH_BLD_ACTOR_FLAG_BIT13        0x00002000
#define BH_BLD_ACTOR_FLAG_BIT14        0x00004000
#define BH_BLD_ACTOR_FLAG_BIT15        0x00008000
#define BH_BLD_ACTOR_FLAG_BIT16        0x00010000
#define BH_BLD_ACTOR_FLAG_BIT27        0x08000000
#define BH_BLD_ACTOR_FLAG_BIT31        ((s32)0x80000000U)
#define BH_BLD_ACTOR_FLAGS_MASK_120    (BH_BLD_ACTOR_FLAG_BIT5 | BH_BLD_ACTOR_FLAG_BIT8)
#define BH_BLD_ACTOR_FLAGS_MASK_600    (BH_BLD_ACTOR_FLAG_BIT9 | BH_BLD_ACTOR_FLAG_BIT10)
#define BH_BLD_ACTOR_FLAGS_MASK_2020   (BH_BLD_ACTOR_FLAG_BIT5 | BH_BLD_ACTOR_FLAG_BIT13)
#define BH_BLD_ACTOR_FLAGS_MASK_2800   (BH_BLD_ACTOR_FLAG_BIT11 | BH_BLD_ACTOR_FLAG_BIT13)
#define BH_BLD_ACTOR_FLAGS_MASK_4020   (BH_BLD_ACTOR_FLAG_BIT5 | BH_BLD_ACTOR_FLAG_BIT14)
#define BH_BLD_ACTOR_FLAGS_MASK_6000   (BH_BLD_ACTOR_FLAG_BIT13 | BH_BLD_ACTOR_FLAG_BIT14)
#define BH_BLD_ACTOR_FLAGS_MASK_10800  (BH_BLD_ACTOR_FLAG_BIT11 | BH_BLD_ACTOR_FLAG_BIT16)
#define BH_BLD_ACTOR_FLAGS_MASK_8004000 (BH_BLD_ACTOR_FLAG_BIT14 | BH_BLD_ACTOR_FLAG_BIT27)

/* Actor archetype flags and AI target/patrol tuning parameters. */
#define BH_BLD_TYPE_FLAG_SUBMERGED     0x10000000U
#define BH_BLD_WAVE_EVENT_7            7
#define BH_BLD_ACCEL_FAST_MULT         4
#define BH_BLD_SEARCH_RANGE_DIV        15
#define BH_BLD_SEARCH_TYPE_MASK        0x100CU
#define BH_BLD_HOME_Y_OFFSET           0x64
#define BH_BLD_PARTNER_HOME_Y_OFFSET   0xC8
#define BH_BLD_APPROACH_DIST_MIN       0x23A
#define BH_BLD_APPROACH_DIST_MAX       0x259
#define BH_BLD_CRUISE_SPEED_DEFAULT    0x180
#define BH_BLD_ZONE_EXIT_MARGIN        6
#define BH_BLD_PARTNER_ARRIVE_TILES    2
#define BH_BLD_ALERT_TIMER_INIT        0xC8
#define BH_BLD_RETURN_HEIGHT_OFFSET    0x12C
#define BH_BLD_NEARBY_ACTOR_KIND       3

/* Attack sequence, cooldown, and yaw smoothing constants. */
#define BH_BLD_SEQ_PART_COUNT          2U
#define BH_BLD_SEQ_END_FRAME           3
#define BH_BLD_SEQ_STEP_FIRE           2
#define BH_BLD_SEQ_STEP_DONE           3
#define BH_BLD_ATTACK_MODE_FLAGS       0x22U
#define BH_BLD_ERA_1                   1
#define BH_BLD_COOLDOWN_ERA1           0x0F
#define BH_BLD_COOLDOWN_DEFAULT        5
#define BH_BLD_CAM_RANGE_PARAM         0x400U
#define BH_BLD_ATTACK_HEIGHT_OVERRIDE  0x12C
#define BH_BLD_ROT_X_DAMPING           0.9
#define BH_BLD_MOVE_YAW_ROT_DIV        8
#define BH_BLD_TRAIL_PROBE_STEPS       2
#define BH_BLD_FLAG47_BIT0             1U

/* Callback signature for CameraAnd_045 when reading its $v0 status return. */
typedef s32 (*BhBldAttackStartFn)(u8 actor_idx, s32 weapon_slot, u32 sweep_period);

/* Union for converting between 32-bit N64 guest addresses and pointers without casts. */
typedef union BhBldAddrConv {
    uintptr_t addr;
    void *ptr;
} BhBldAddrConv;

/* Active player/vehicle dynamic entity record pointed to by gBhState_0019. */
typedef struct BuildingsAndDoorsBhBldPlayerEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x1A];           /* 0x06..0x1F: Intermediate player fields */
    u16 flags_20;               /* 0x20: Player status bitflags */
} BuildingsAndDoorsBhBldPlayerEntity;

/* 0x50-byte dynamic actor slot entry in gBhState_0007. */
typedef struct BuildingsAndDoorsBhBldActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    s16 rot_x_08;               /* 0x08: Roll / bank angle passed to WorldGrid_060 */
    s16 pitch_0A;               /* 0x0A: Climb/dive pitch angle */
    s16 root_part_idx;          /* 0x0C: Root index in gArenaWork_0002 part table */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 vel_y_10;               /* 0x10: Vertical velocity component */
    s16 speed_fixed;            /* 0x12: Forward speed magnitude */
    s16 home_x;                 /* 0x14: Target/home world X coordinate */
    s16 home_y;                 /* 0x16: Target/home world Y coordinate */
    s16 home_z;                 /* 0x18: Target/home world Z coordinate */
    u8 type_id;                 /* 0x1A: Actor archetype index into gArenaWork_0010 */
    u8 slot_1B;                 /* 0x1B: Reserved actor byte */
    s16 slot_1C;                /* 0x1C: Auxiliary actor halfword */
    s16 cooldown;               /* 0x1E: Attack/action cooldown timer */
    s32 flags;                  /* 0x20: Actor state bitflags */
    u8 slot_24;                 /* 0x24: Auxiliary actor byte */
    u8 partner_idx;             /* 0x25: Linked partner actor index in gBhState_0007 */
    u8 data_26[6];              /* 0x26..0x2B: Intermediate actor fields */
    s16 age_counter_2C;         /* 0x2C: Frame countdown timer */
    s16 prev_x_2E;              /* 0x2E: Previous X coordinate for tile-change checks */
    s16 slot_30;                /* 0x30: Auxiliary actor halfword */
    s16 prev_z_32;              /* 0x32: Previous Z coordinate for tile-change checks */
    u8 data_34[2];              /* 0x34..0x35: Intermediate actor bytes */
    u8 anim_step_36;            /* 0x36: Sequence step counter */
    u8 slot_37;                 /* 0x37: Auxiliary actor byte */
    s16 target_idx_38;          /* 0x38: Target building or nearby actor slot index */
    s16 alert_timer_3A;         /* 0x3A: Alert / target lock timer */
    s8 slot_3C;                 /* 0x3C: Auxiliary actor byte */
    s8 zone_id;                 /* 0x3D: Assigned era zone index (-1 if none) */
    u8 data_3E[9];              /* 0x3E..0x46: Intermediate actor fields */
    u8 flags_47;                /* 0x47: Secondary actor status byte */
    u8 data_48[3];              /* 0x48..0x4A: Intermediate actor bytes */
    u8 anim_phase_4B;           /* 0x4B: Alternating 0/1 keyframe phase index */
    u8 data_4C[4];              /* 0x4C..0x4F: Trailing actor bytes */
} BuildingsAndDoorsBhBldActor;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct BhBldActorType {
    u8 data_00[0x34];           /* 0x00..0x33: Leading archetype fields */
    s16 wing_offset_34;         /* 0x34: Lateral terrain-probe offset */
    u8 data_36[8];              /* 0x36..0x3D: Intermediate archetype fields */
    s16 accel_3E;               /* 0x3E: Speed ramp step per tick */
    s16 cruise_speed_40;        /* 0x40: Default forward cruise speed */
    u8 data_42[0x0F];           /* 0x42..0x50: Intermediate archetype bytes */
    u8 search_range_51;         /* 0x51: Building scan radius (scaled by 1/15) */
    u8 data_52[2];              /* 0x52..0x53: Intermediate archetype bytes */
    u32 flags_54;               /* 0x54: Archetype capability flags */
    s16 hover_height_58;        /* 0x58: Default hover height above terrain */
    u8 data_5A[0x0E];           /* 0x5A..0x67: Trailing archetype bytes */
} BhBldActorType;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct BuildingsAndDoorsBhBldPart {
    u8 data_00[0x0C];           /* 0x00..0x0B: Local transform and joint angles */
    s8 child_c;                 /* 0x0C: Linked child part index C */
    s8 child_d;                 /* 0x0D: Linked child part index D */
    s16 state_0E;               /* 0x0E: Part animation state (0 when idle) */
} BuildingsAndDoorsBhBldPart;

/* 0x10-byte animation keyframe payload in gGameData_0063..gGameData_0068. */
typedef struct BhBldPartKeyframe {
    u8 data_00[0x10];           /* 0x00..0x0F: Frame payload passed to WorldGrid_072 */
} BhBldPartKeyframe;

/* 0x18-byte building slot view anchored at gBhState_0464 (building + 0x06). */
typedef struct BhBldBuildingTypeTail {
    u8 type_id;                 /* 0x00: Building archetype index into gArenaWork_0845 */
    u8 data_01[0x17];           /* 0x01..0x17: Remaining building slot bytes */
} BhBldBuildingTypeTail;

/* 0x18-byte building slot view anchored at gBhState_0465 (building + 0x11). */
typedef struct BhBldBuildingZoneTail {
    s8 zone_11;                 /* 0x00: Containing era zone index */
    u8 data_01[0x17];           /* 0x01..0x17: Remaining building slot bytes */
} BhBldBuildingZoneTail;

/* 0x20-byte building archetype entry in gArenaWork_0845. */
typedef struct BhBldBuildingTypeHeight {
    s16 height_offset;          /* 0x00: Building target vertical offset */
    u8 data_02[0x1E];           /* 0x02..0x1F: Remaining building type data */
} BhBldBuildingTypeHeight;

/* 0x10-byte era zone entry inside BhBldEraZoneTable. */
typedef struct BhBldEraZoneEntry {
    s8 center_tile_x;           /* 0x00: Zone center tile X */
    s8 center_tile_z;           /* 0x01: Zone center tile Z */
    s8 radius_tiles;            /* 0x02: Zone radius in tiles */
    u8 data_03[0x0D];           /* 0x03..0x0F: Remaining zone fields */
} BhBldEraZoneEntry;

/* 0x200-byte per-era table of 32 zone entries anchored at gGameData_0364. */
typedef struct BhBldEraZoneTable {
    BhBldEraZoneEntry entries[32];
} BhBldEraZoneTable;

#endif /* WORLD_BUILDINGS_AND_DOORS_OPS_H */
