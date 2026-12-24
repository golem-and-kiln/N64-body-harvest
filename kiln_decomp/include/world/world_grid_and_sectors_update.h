#ifndef WORLD_WORLD_GRID_AND_SECTORS_UPDATE_H
#define WORLD_WORLD_GRID_AND_SECTORS_UPDATE_H

#include "common.h"

/* Actor pool limits, grid shifts, and sentinel values. */
#define BH_WGU_ACTOR_POOL_LIMIT             0xFFU
#define BH_WGU_ACTOR_INDEX_MASK             0xFFU
#define BH_WGU_CELL_SHIFT                   8
#define BH_WGU_SECTOR_NONE                  (-1)

/* Actor archetype IDs tested during sector placement and floor clamping. */
#define BH_WGU_ACTOR_TYPE_NONE              0U
#define BH_WGU_ACTOR_TYPE_PLAYER            1U
#define BH_WGU_ACTOR_TYPE_FLOATER           2U
#define BH_WGU_ACTOR_TYPE_MIN_REGULAR       3
#define BH_WGU_ACTOR_TYPE_NPC_12            0x12U

/* Game substate and era identifiers tested by actor update routines. */
#define BH_WGU_GAME_SUBSTATE_PAUSE          2U
#define BH_WGU_ERA_MODE_7                   7

/* Secondary actor status flags in BhWgActorSlot.status_47. */
#define BH_WGU_STATUS_TIMER_ACTIVE          0x01U
#define BH_WGU_STATUS_UPDATE_BITS           0x0EU
#define BH_WGU_STATUS_SECTOR_UPDATED        0x04U
#define BH_WGU_STATUS_FORCE_DELETE          0x80U

/* Primary actor runtime flags in BhWgActorSlot.flags_20. */
#define BH_WGU_FLAG_HARVESTER_ID_MASK       0x00000007U
#define BH_WGU_FLAG_NO_TURN                 0x00000010U
#define BH_WGU_FLAG_SECTOR_WAIT_MASK        0x00000600U
#define BH_WGU_FLAG_CHASE_YAW_ACTIVE        0x00040000U
#define BH_WGU_FLAG_HARVESTER_ACTIVE        0x00080000U
#define BH_WGU_FLAG_OFFSCREEN_DELETE_EXEMPT 0x00100000U
#define BH_WGU_FLAG_PLAYER_TERRAIN_HEIGHT   0x02000000U
#define BH_WGU_FLAG_VERTICAL_PITCH_MASK     0x60000000U

/* Actor archetype capability flags in BhWgActorType.flags_54. */
#define BH_WGU_TYPE_FLAG_STATIC_SECTOR      0x00000001U
#define BH_WGU_TYPE_FLAG_PRIMARY_PROBE_A    0x00000002U
#define BH_WGU_TYPE_FLAG_UPDATE_MASK        0x0000003EU
#define BH_WGU_TYPE_FLAG_PITCH_SEEK_Y       0x00000040U
#define BH_WGU_TYPE_FLAG_PITCH_STEP_MASK    0x00000841U
#define BH_WGU_TYPE_FLAG_KEEP_CHASE_YAW     0x00002000U
#define BH_WGU_TYPE_FLAG_FALLBACK_SHIFT     19
#define BH_WGU_TYPE_FLAG_FALLBACK_MASK      0x00180000U
#define BH_WGU_TYPE_FALLBACK_LIMIT          3U
#define BH_WGU_TYPE_FLAG_PRIMARY_PROBE_B    0x10000080U
#define BH_WGU_TYPE_FLAG_NO_FALLBACK_PROBE  0x20000000U

/* Sector wait thresholds before camera/offscreen relocation (WorldGrid_050). */
#define BH_WGU_SECTOR_WAIT_PLAYER_MAX       0x201
#define BH_WGU_SECTOR_WAIT_NPC_MAX          0x33

/* Fixed-point kinematics, collision bounce, and height clamp constants. */
#define BH_WGU_TRIG_SCALE_D                 32768.0
#define BH_WGU_MOVE_SHIFT                   5
#define BH_WGU_FAST_LOOKAHEAD_MULT          4
#define BH_WGU_FAST_STEER_MULT              4
#define BH_WGU_HARVESTER_MODE_CHASE         0x80U
#define BH_WGU_PITCH_LIMIT_MAX              0x80
#define BH_WGU_PITCH_LIMIT_MIN              (-0x7F)
#define BH_WGU_BOUNCE_YAW_POS_90            0x4000
#define BH_WGU_BOUNCE_YAW_NEG_90            (-0x4000)
#define BH_WGU_BOUNCE_YAW_180               0x8000
#define BH_WGU_WATER_FLOOR_OFFSET_NPC       0x0A
#define BH_WGU_WATER_FLOOR_OFFSET_PLAYER    0x28
#define BH_WGU_TERRAIN_HEIGHT_SHIFT         8

/* 0x50-byte dynamic actor slot entry in gBhState_0007..gBhState_0444. */
typedef struct WorldGridAndBhWgActorSlotV2 {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading yaw angle */
    u8 data_08[6];              /* 0x08..0x0D: Intermediate actor bytes */
    s16 move_yaw;               /* 0x0E: Movement heading yaw angle */
    s16 pitch_10;               /* 0x10: Vertical velocity / pitch offset */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    s16 target_x;               /* 0x14: Target world X coordinate */
    s16 target_y;               /* 0x16: Target world Y coordinate */
    s16 target_z;               /* 0x18: Target world Z coordinate */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010, or 0 if free */
    u8 data_1B[5];              /* 0x1B..0x1F: Intermediate actor bytes */
    u32 flags_20;               /* 0x20: Actor status bitmask */
    u8 data_24[6];              /* 0x24..0x29: Intermediate actor bytes */
    s16 target_yaw_2A;          /* 0x2A: Desired heading yaw compared against move_yaw */
    u8 data_2C[2];              /* 0x2C..0x2D: Intermediate actor bytes */
    s16 prev_x_2E;              /* 0x2E: Previous frame world X coordinate */
    u8 data_30[2];              /* 0x30..0x31: Intermediate actor bytes */
    s16 prev_z_32;              /* 0x32: Previous frame world Z coordinate */
    s16 timer_34;               /* 0x34: Countdown timer decremented while status_47 bit 0 is set */
    u8 data_36[0x0A];           /* 0x36..0x3F: Intermediate actor bytes */
    s16 sector_wait_40;         /* 0x40: Sector relocation wait counter */
    u8 data_42[5];              /* 0x42..0x46: Intermediate actor bytes */
    u8 status_47;               /* 0x47: Sector update and force-delete status flags */
    u8 data_48[8];              /* 0x48..0x4F: Trailing actor bytes */
} WorldGridAndBhWgActorSlotV2;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct WorldGridAndBhWgActorType {
    u8 data_00[0x0D];           /* 0x00..0x0C: Leading archetype fields */
    u8 collision_radius_0D;     /* 0x0D: Terrain collision probe radius (gArenaWork_0811) */
    u8 data_0E[0x30];           /* 0x0E..0x3D: Intermediate archetype fields */
    s16 accel_3E;               /* 0x3E: Acceleration step per frame (gArenaWork_0013) */
    s16 move_speed_40;          /* 0x40: Nominal forward cruise speed */
    s16 turn_rate_42;           /* 0x42: Yaw steering step per tick */
    u8 data_44[0x0C];           /* 0x44..0x4F: Intermediate archetype fields */
    s8 harvester_slot_50;       /* 0x50: Harvester attachment slot ID (gArenaWork_0816) */
    u8 data_51[3];              /* 0x51..0x53: Alignment bytes */
    u32 flags_54;               /* 0x54: Archetype capability bitmask (gArenaWork_0038) */
    s16 ground_offset_58;       /* 0x58: Vertical ground offset (gArenaWork_0015) */
    u8 data_5A[0x0E];           /* 0x5A..0x67: Trailing archetype fields */
} WorldGridAndBhWgActorType;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_UPDATE_H */
