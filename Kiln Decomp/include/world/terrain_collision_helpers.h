#ifndef WORLD_TERRAIN_COLLISION_HELPERS_H
#define WORLD_TERRAIN_COLLISION_HELPERS_H

#include "common.h"

/* Actor phase IDs dispatched by TerrainCollision_013. */
enum BhThActorPhase {
    BH_TH_PHASE_NONE          = 0,
    BH_TH_PHASE_SPURT_A       = 1,
    BH_TH_PHASE_CALL_011_A    = 3,
    BH_TH_PHASE_CALL_011_B    = 4,
    BH_TH_PHASE_CALL_010_A    = 5,
    BH_TH_PHASE_CALL_009_A    = 6,
    BH_TH_PHASE_CALL_010_B    = 7,
    BH_TH_PHASE_CALL_009_B    = 8,
    BH_TH_PHASE_CALL_010_C    = 9,
    BH_TH_PHASE_CALL_009_C    = 10,
    BH_TH_PHASE_CALL_006      = 11,
    BH_TH_PHASE_CALL_005      = 12,
    BH_TH_PHASE_CALL_010_PART = 13,
    BH_TH_PHASE_CALL_009_PART = 14,
    BH_TH_PHASE_IDLE_HOLD_A   = 15,
    BH_TH_PHASE_IDLE_HOLD_B   = 16,
    BH_TH_PHASE_DOOR_APPROACH = 20,
    BH_TH_PHASE_CALL_003      = 27,
    BH_TH_PHASE_CALL_002      = 28,
    BH_TH_PHASE_SPURT_B       = 29
};

/* Actor bitflags stored in BhThActor.flags (offset 0x20). */
#define BH_TH_FLAG_TARGET_ACTOR         0x00000020U
#define BH_TH_FLAG_CHASE_ACTIVE         0x00000040U
#define BH_TH_FLAG_CHASE_PAIR           0x00000060U
#define BH_TH_FLAG_TARGET_VEH           0x00000080U
#define BH_TH_FLAG_VEH_PAIR             0x000000C0U
#define BH_TH_FLAG_TARGET_ACTIVE        0x00000100U
#define BH_TH_FLAG_CHASE_OR_TARGET      0x00000160U
#define BH_TH_FLAG_ROUTE_MASK           0x000001A0U
#define BH_TH_FLAG_NAV_CLEAR_MASK       0x000001E0U
#define BH_TH_FLAG_PART_ACTIVE          0x00000600U
#define BH_TH_FLAG_NAV_ACTIVE           0x00001000U
#define BH_TH_FLAG_ZONE_RETURN          0x00001100U
#define BH_TH_FLAG_SPAWN_BLD            0x00002000U
#define BH_TH_FLAG_STUN_OR_WAIT         0x00004000U
#define BH_TH_FLAG_TARGET_DEAD          0x00100000U
#define BH_TH_FLAG_SKIP_BLD_EXIT        0x080000A0U
#define BH_TH_FLAG_RANGE_DONE           0x08000000U
#define BH_TH_FLAG_DISABLE_UPDATE       0x40000000U
#define BH_TH_FLAG_PROMOTE_NAV          0x80000000U

/* Vehicle status bitflags in BhThVehicle.flags_20. */
#define BH_TH_VEH_FLAG_INACTIVE         0x0002U

/* Building status bitmask in BhThBuilding.flags_08. */
#define BH_TH_BLD_FLAG_BIT27            0x08000000U

/* Grid tile, distance, timer, and angle constants. */
#define BH_TH_TILE_SHIFT                8
#define BH_TH_TILE_CENTER_BIAS          0x80
#define BH_TH_TILE_TERRAIN_MASK_1800    0x1800U
#define BH_TH_TILE_TERRAIN_MASK_800     0x0800U
#define BH_TH_OFFSET_RAND_SHIFT         13
#define BH_TH_OFFSET_MAX_TRIES          8
#define BH_TH_Y_HEIGHT_OFFSET           0x64
#define BH_TH_GRID_RANGE_10             0x0A
#define BH_TH_GRID_RANGE_20             0x14
#define BH_TH_GRID_RANGE_80             0x50
#define BH_TH_TIMER_DECAY_STEP          1
#define BH_TH_TIMER_DECAY_FAST          4
#define BH_TH_PHASE_TIMER_BASE          0x80
#define BH_TH_PHASE_TIMER_SHIFT         6
#define BH_TH_ANIM_PHASE_COUNT          2U
#define BH_TH_WEAPON_STATE_16           0x10U
#define BH_TH_ZONE_NONE                 (-1)
#define BH_TH_ZONE_ERA_STRIDE           32
#define BH_TH_ZONE_TIMER_RESET          0xC8
#define BH_TH_TARGET_SLOT_NONE          0xFF
#define BH_TH_BLD_NONE                  (-1)
#define BH_TH_NEAR_DIST_SQ_INIT         0x3D0900
#define BH_TH_NEAR_DIST_SQ_LIMIT        0x77A10
#define BH_TH_TARGET_FAR_DIST_SQ        0x1DE841
#define BH_TH_DETECT_RANGE_DIV          20
#define BH_TH_DOOR_QUERY_TYPE_FLAG      0x102CU
#define BH_TH_ROT_RAND_SHIFT            11
#define BH_TH_ROT_RAND_DIV              65535
#define BH_TH_ROT_JITTER_BIAS_19        0x400
#define BH_TH_ROT_JITTER_BIAS_24        0x80
#define BH_TH_ROT_JITTER_SHIFT_24       8
#define BH_TH_DODGE_SPEED_SCALE         30.0f
#define BH_TH_DODGE_ZERO_SPEED          0.0f
#define BH_TH_DODGE_DIST                1000.0
#define BH_TH_FIXED16_SCALE             32768.0
#define BH_TH_ANGLE_QUARTER_TURN        0x4000
#define BH_TH_ANGLE_HALF_TURN           0x8000U
#define BH_TH_ANGLE_DIFF_MAX            0x4001
#define BH_TH_DODGE_TIMER_50            0x32
#define BH_TH_STATE_48_STOP             0
#define BH_TH_STATE_48_WALK             0x40
#define BH_TH_STATE_48_SWIM             0x60
#define BH_TH_STATE_48_RUN              0xA0
#define BH_TH_SPEED_SWIM                0x60

/* Union converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhThAddrConv {
    uintptr_t addr;
    void *ptr;
} BhThAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhThActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[8];              /* 0x06..0x0D: Intermediate actor fields */
    s16 rot_0E;                 /* 0x0E: Facing yaw angle */
    u8 data_10[2];              /* 0x10..0x11: Intermediate actor fields */
    s16 speed_12;               /* 0x12: Active movement speed */
    s16 target_x;               /* 0x14: Target world X coordinate */
    s16 target_y;               /* 0x16: Target world Y coordinate */
    s16 target_z;               /* 0x18: Target world Z coordinate */
    u8 species_id;              /* 0x1A: Actor species table index */
    u8 data_1B;                 /* 0x1B: Intermediate actor byte */
    s16 health_1C;              /* 0x1C: Actor hit points */
    s16 state_1E;               /* 0x1E: Weapon/action sub-state */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 phase_24;                /* 0x24: Current behavior phase ID */
    u8 data_25;                 /* 0x25: Intermediate actor byte */
    u8 anim_phase_26;           /* 0x26: Two-phase toggle counter */
    u8 data_27[5];              /* 0x27..0x2B: Intermediate actor bytes */
    s16 timer_2C;               /* 0x2C: Countdown timer */
    s16 prev_x_2E;              /* 0x2E: Previous frame world X */
    u8 data_30[2];              /* 0x30..0x31: Intermediate actor bytes */
    s16 prev_z_32;              /* 0x32: Previous frame world Z */
    u8 data_34[2];              /* 0x34..0x35: Intermediate actor bytes */
    u8 state_36;                /* 0x36: Sub-mode byte tested against 0x10 */
    u8 data_37;                 /* 0x37: Intermediate actor byte */
    s16 target_slot_38;         /* 0x38: Target actor/vehicle/building slot or 0xFF */
    s16 phase_timer_3A;         /* 0x3A: Timer controlling anim_phase_26 flips */
    u8 data_3C;                 /* 0x3C: Intermediate actor byte */
    s8 zone_id;                 /* 0x3D: Assigned patrol zone index (-1 if none) */
    u8 data_3E[8];              /* 0x3E..0x45: Intermediate actor bytes */
    u8 spawn_bld_idx_46;        /* 0x46: Initial building index for spawn exit */
    u8 data_47;                 /* 0x47: Intermediate actor byte */
    s16 state_48;               /* 0x48: Desired movement speed / state */
    u8 data_4A[6];              /* 0x4A..0x4F: Trailing actor bytes */
} BhThActor;

/* 0x5C-byte active player/vehicle slot pointed to by gBhState_0019. */
typedef struct BhThVehicle {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u16 yaw;                    /* 0x06: Heading yaw angle */
    u8 data_08[0x0A];           /* 0x08..0x11: Intermediate vehicle bytes */
    s16 state_12;               /* 0x12: Nonzero when vehicle is active/moving */
    u8 data_14[6];              /* 0x14..0x19: Intermediate vehicle bytes */
    u8 vehicle_type;            /* 0x1A: Vehicle archetype ID (0 when on foot) */
    u8 data_1B[5];              /* 0x1B..0x1F: Intermediate vehicle bytes */
    u16 flags_20;               /* 0x20: Vehicle status bitflags */
    u8 data_22[0x36];           /* 0x22..0x57: Intermediate kinematics bytes */
    f32 forward_speed_58;       /* 0x58: Forward/reverse speed scalar */
} BhThVehicle;

/* 0x5C-byte vehicle HP slice anchored at gBhState_0202 (gBhState_0011 + 0x1C). */
typedef struct BhThVehicleHpEntry {
    s16 hp_00;                  /* 0x00: Vehicle remaining hit points */
    u8 data_02[0x5A];           /* 0x02..0x5B: Remaining stride bytes */
} BhThVehicleHpEntry;

/* 0x18-byte building instance entry in gBhState_0015. */
typedef struct BhThBuilding {
    u8 data_00[8];              /* 0x00..0x07: Position and type bytes */
    u32 flags_08;               /* 0x08: Building status bitflags */
    u8 data_0C[0x0C];           /* 0x0C..0x17: Remaining building bytes */
} BhThBuilding;

/* Player camera/aim view state pointed to by gBhState_0214. */
typedef struct BhThPlayerCamView {
    u8 data_00[0x36];           /* 0x00..0x35: Leading camera view bytes */
    s16 yaw_36;                 /* 0x36: View yaw offset */
} BhThPlayerCamView;

/* 0x04-byte candidate wander offset entry in gGameData_0157. */
typedef struct BhThGridOffset {
    s16 dx;                     /* 0x00: Local X offset */
    s16 dz;                     /* 0x02: Local Z offset */
} BhThGridOffset;

/* 0x10-byte patrol zone bounds entry in gGameData_0364. */
typedef struct BhThZoneBounds {
    s8 center_tile_x;           /* 0x00: Zone center grid tile X */
    s8 center_tile_z;           /* 0x01: Zone center grid tile Z */
    s8 radius_tiles;            /* 0x02: Maximum Chebyshev tile radius */
    u8 data_03[0x0D];           /* 0x03..0x0F: Remaining zone metadata */
} BhThZoneBounds;

/* 0x68-byte species detection range slice anchored at gArenaWork_0817. */
typedef struct BhThSpeciesSight {
    u8 detect_range_00;         /* 0x00: Sight range scalar divided by 20 */
    u8 data_01[0x67];           /* 0x01..0x67: Remaining species stride bytes */
} BhThSpeciesSight;

/* 0x70-byte vehicle bounding dimension slice anchored at gArenaWork_0830 / gArenaWork_0831. */
typedef struct BhThVehicleBoxHalf {
    s16 extent_00;              /* 0x00: Full width or length before halving */
    u8 data_02[0x6E];           /* 0x02..0x6F: Remaining vehicle spec stride bytes */
} BhThVehicleBoxHalf;

#endif /* WORLD_TERRAIN_COLLISION_HELPERS_H */
