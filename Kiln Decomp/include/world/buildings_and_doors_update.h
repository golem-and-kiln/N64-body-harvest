#ifndef WORLD_BUILDINGS_AND_DOORS_UPDATE_H
#define WORLD_BUILDINGS_AND_DOORS_UPDATE_H

#include "common.h"

/* Actor state bitmask flags stored in BhBdActorSlot.flags (offset 0x20). */
#define BH_BD_FLAG_ACTIVE_PATROL    0x00000100U
#define BH_BD_FLAG_CHASE_A          0x00000200U
#define BH_BD_FLAG_CHASE_B          0x00000400U
#define BH_BD_FLAG_CHASE_MASK       (BH_BD_FLAG_CHASE_A | BH_BD_FLAG_CHASE_B)
#define BH_BD_FLAG_APPROACHING      0x00000800U
#define BH_BD_FLAG_ENGAGED          0x00001000U
#define BH_BD_FLAG_RECOIL_ACTIVE    0x00002000U
#define BH_BD_FLAG_WAYPOINT_PATH    0x00004000U
#define BH_BD_FLAG_ALERT_SUBSTATE   0x00010000U
#define BH_BD_FLAG_NEAR_PLAYER      0x08000000U
#define BH_BD_FLAG_BREACH_STARTED   0x40000000U

#define BH_BD_FLAG_NEAR_ACTIVE_MASK (BH_BD_FLAG_NEAR_PLAYER | BH_BD_FLAG_ACTIVE_PATROL)
#define BH_BD_FLAG_ENGAGE_ACTIVE    (BH_BD_FLAG_ENGAGED | BH_BD_FLAG_ACTIVE_PATROL)
#define BH_BD_FLAG_ALERT_APPROACH   (BH_BD_FLAG_ALERT_SUBSTATE | BH_BD_FLAG_APPROACHING)
#define BH_BD_FLAG_BREACH_SET_MASK  (BH_BD_FLAG_BREACH_STARTED | BH_BD_FLAG_ENGAGED | BH_BD_FLAG_ACTIVE_PATROL)

/* Secondary actor status bits stored in BhBdActorSlot.status_flags (offset 0x47). */
#define BH_BD_STATUS_COLLIDED       0x01U
#define BH_BD_STATUS_RAM_IMPACT     0x04U
#define BH_BD_STATUS_VEHICLE_HIT    0x08U
#define BH_BD_STATUS_CLEAR_RAM_MASK ((u8)~(BH_BD_STATUS_RAM_IMPACT | BH_BD_STATUS_COLLIDED))
#define BH_BD_STATUS_CLEAR_VEH_MASK ((u8)~(BH_BD_STATUS_VEHICLE_HIT | BH_BD_STATUS_COLLIDED))

/* Trigger / building slot flag bits shifted >> 12 in BuildingsAnd_054. */
#define BH_BD_TRIGGER_SHIFT         12U
#define BH_BD_TRIGGER_BLOCKED_MASK  0x100CU

/* Terrain, distance, speed, and spawn constants. */
#define BH_BD_TILE_SHIFT            8
#define BH_BD_TILE_CENTER_OFFSET    0x80
#define BH_BD_INVALID_INDEX         0xFFU
#define BH_BD_SPAWN_KIND_DEFAULT    0x0AU
#define BH_BD_SPAWN_PARAM_DEFAULT   0x10
#define BH_BD_DEFAULT_GRID_TARGET   0x2F
#define BH_BD_TERRAIN_MASK          0x800U
#define BH_BD_ENGAGE_HOME_DIST      0x400
#define BH_BD_PATROL_WAYPOINT_DIST  0x100
#define BH_BD_APPROACH_ENTER_DIST   0x1F4
#define BH_BD_APPROACH_EXIT_DIST    0x321
#define BH_BD_BREACH_DIST           0xC8
#define BH_BD_PLAYER_ACTOR_MASK     0x1CU
#define BH_BD_FRAME_MOD_MASK        0x0FU
#define BH_BD_RECOIL_TIMER_INIT     0x64
#define BH_BD_RECOIL_TIMER_DEC      4
#define BH_BD_BREACH_TIMER_INIT     0x14
#define BH_BD_BREACH_AUX_TIMER      0xA0
#define BH_BD_SPEED_ENGAGED         0x1000
#define BH_BD_SPEED_SPECIAL_ENGAGED 0x200
#define BH_BD_SPEED_RECOIL_BACK     (-0x80)
#define BH_BD_SPEED_ACCEL_MULT      4

/* Articulated demolition / ramming animation and VFX constants. */
#define BH_BD_QUARTER_TURN          0x4000
#define BH_BD_TRIG_SCALE_F64        32768.0
#define BH_BD_DIR_BYTE_SCALE_F32    127.0f
#define BH_BD_IMPACT_DIVISOR        6400
#define BH_BD_ARMOR_CLAMP_MAX       0x2710U
#define BH_BD_ARMOR_CLAMP_LIMIT     0x2711U
#define BH_BD_ARMOR_DIVISOR_F32     12000.0f
#define BH_BD_SPEED_NORM_F32        512.0f
#define BH_BD_KNOCKBACK_A_F64       1000.0
#define BH_BD_KNOCKBACK_B_F64       1500.0
#define BH_BD_SWING_PHASE_SPLIT     0x46
#define BH_BD_SWING_ANGLE_STEP      0x17E8
#define BH_BD_SWING_AMP_F64         50.0
#define BH_BD_SWING_PERIOD_RAD_F64  9.424777962
#define BH_BD_SWING_PERIOD_DIV_F64  30.0
#define BH_BD_SWING_TORQUE_MULT     0x32
#define BH_BD_SWING_PEAK_SKIP_FRAME 0x63
#define BH_BD_CAM_NEAR_DIST         0xC8
#define BH_BD_CAM_VIS_MASK          0x400U
#define BH_BD_SLAM_DAMAGE           0x64
#define BH_BD_SMOKE_INTERVAL_MOD    10
#define BH_BD_SMOKE_INTERVAL_PHASE  5
#define BH_BD_AMBIENT_RAND_MOD      20
#define BH_BD_AMBIENT_RAND_BASE     10U

/* Sound effect IDs passed to WaveAnd_062 and blast radius for WaveAnd_046. */
#define BH_BD_SFX_SLAM_NEAR         2
#define BH_BD_SFX_IMPACT_BREACH     8
#define BH_BD_SFX_BREACH_WARN       0x13
#define BH_BD_SFX_SWING_WHOOSH      0x22
#define BH_BD_SFX_VEHICLE_CRUSH     0x135
#define BH_BD_WAVE_BLAST_RADIUS_F32 3.0f

/* WorldGrid / BuildingsAnd part timer constants. */
#define BH_BD_PART_TIMER_CHILD      0x5DCU
#define BH_BD_PART_TIMER_ROOT       0x7D0U
#define BH_BD_OFFSET_Y_ADJUST       0x16
#define BH_BD_OFFSET_Z_ADJUST       0x32
#define BH_BD_MUZZLE_Z_OFFSET       0x1E

/* Particle and destructible effect parameters. */
#define BH_BD_DESTRUCT_DEBRIS_PARAM 0xFFU
#define BH_BD_DESTRUCT_CRATER_Y_ADD 5
#define BH_BD_DESTRUCT_CRATER_RAD   0x78
#define BH_BD_DESTRUCT_CRATER_DEPTH 0x10
#define BH_BD_BLAST_FX_ARG          0x96
#define BH_BD_BLAST_FX_COUNT_A      8
#define BH_BD_BLAST_FX_COUNT_B      6
#define BH_BD_BLAST_FX_PARAM_C      0x28U
#define BH_BD_BLAST_FX_PARAM_D      0xC8U
#define BH_BD_BLAST_FX_RGB          0x1EU

#define BH_BD_HUD_FX_VEL_Y          0x50
#define BH_BD_HUD_FX_SIZE_A         0x3CU
#define BH_BD_HUD_FX_ALPHA_FULL     0xFFU
#define BH_BD_HUD_FX_ALPHA_HALF     0x80U
#define BH_BD_HUD_FX_LIFE_A         0x50U
#define BH_BD_HUD_FX_GRAV_A         0x28U
#define BH_BD_HUD_FX_LIFE_B         0x14U
#define BH_BD_HUD_FX_COLOR_BLUE     0xC8U
#define BH_BD_HUD_FX_SCALE_SWING    0x28U
#define BH_BD_HUD_FX_SCALE_IDLE     0x0AU
#define BH_BD_HUD_FX_KIND_PUFF      3U
#define BH_BD_HUD_FX_LIFE_SWING     0x0CU
#define BH_BD_HUD_FX_LIFE_IDLE      6U
#define BH_BD_HUD_FX_COLOR_G        0xAAU
#define BH_BD_HUD_FX_ALPHA_PUFF     0x8CU

/* Union for converting a 32-bit N64 virtual address into a host pointer without casts. */
typedef union BhBdAddrConv {
    uintptr_t addr;
    void *ptr;
} BhBdAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhBdActorSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw;            /* 0x06: Heading yaw angle */
    u8 slot_08[4];      /* 0x08..0x0B: Intermediate actor bytes */
    s16 root_part_idx;  /* 0x0C: Root index in gArenaWork_0002 part table */
    s16 base_yaw;       /* 0x0E: Base heading passed to WorldGrid_060 */
    s16 timer_10;       /* 0x10: Auxiliary timer set on breach */
    s16 speed;          /* 0x12: Signed forward/recoil speed */
    s16 home_x;         /* 0x14: Target or home world X coordinate */
    s16 slot_16;        /* 0x16: Intermediate halfword */
    s16 home_z;         /* 0x18: Target or home world Z coordinate */
    u8 type_id;         /* 0x1A: Index into 0x68-byte gArenaWork_0010 archetype table */
    u8 slot_1B;         /* 0x1B: Reserved actor byte */
    s16 slot_1C;        /* 0x1C: Reserved actor halfword */
    s16 cooldown;       /* 0x1E: Action cooldown frame counter */
    u32 flags;          /* 0x20: Actor state bitmask (BH_BD_FLAG_*) */
    u8 slot_24;         /* 0x24: Reserved actor byte */
    u8 linked_idx;      /* 0x25: Linked partner actor index in gBhState_0007 */
    u8 path_step;       /* 0x26: Waypoint index into gGameData_0077 */
    u8 slot_27;         /* 0x27: Reserved actor byte */
    s8 hit_tile_x;      /* 0x28: Impact tile X coordinate */
    s8 hit_tile_z;      /* 0x29: Impact tile Z coordinate */
    s16 slot_2A;        /* 0x2A: Reserved actor halfword */
    s16 state_timer;    /* 0x2C: Recoil/swing sequence countdown timer */
    s16 prev_x;         /* 0x2E: Previous frame world X coordinate */
    s16 slot_30;        /* 0x30: Reserved actor halfword */
    s16 prev_z;         /* 0x32: Previous frame world Z coordinate */
    u8 slot_34[4];      /* 0x34..0x37: Intermediate actor bytes */
    s16 target_slot_38; /* 0x38: Target building/grid slot index (gBhState_0440; low byte read via WorldGrid_062) */
    s16 alert_state;    /* 0x3A: Non-zero when breach is suppressed */
    u8 slot_3C[3];      /* 0x3C..0x3E: Intermediate actor bytes */
    s8 spawn_param;     /* 0x3F: Spawn configuration byte */
    u8 slot_40[7];      /* 0x40..0x46: Intermediate actor bytes */
    u8 status_flags;    /* 0x47: Impact/collision status bits (BH_BD_STATUS_*) */
    u8 slot_48[8];      /* 0x48..0x4F: Trailing actor bytes */
} BhBdActorSlot;

/* 0x10-byte articulated part node entry in gArenaWork_0002. */
typedef struct BhBdPartNode {
    s16 pos_x;          /* 0x00: Local X offset */
    s16 pos_y;          /* 0x02: Local Y offset */
    s16 pos_z;          /* 0x04: Local Z offset */
    u16 angle_06;       /* 0x06: Joint spin/swing angle (gArenaWork_0003) */
    u16 rot_08;         /* 0x08: Secondary rotation angle */
    u16 yaw_0A;         /* 0x0A: Joint yaw angle */
    s8 child_c;         /* 0x0C: Child part index (gArenaWork_0005) */
    s8 child_d;         /* 0x0D: Sibling/linked part index (gArenaWork_0044) */
    s16 state_0E;       /* 0x0E: Part state flag */
} BhBdPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct BhBdActorType {
    u8 data_00[0x1C];   /* 0x00..0x1B: Leading archetype bytes */
    s32 weapon_idx_1C;  /* 0x1C: Index into 0x18-byte gGameData_0348 table (gArenaWork_0813) */
    u8 data_20[0x1E];   /* 0x20..0x3D: Intermediate archetype bytes */
    s16 accel_3E;       /* 0x3E: Acceleration step per frame */
    s16 move_speed_40;  /* 0x40: Nominal forward movement speed */
    u8 data_42[0x10];   /* 0x42..0x51: Intermediate archetype bytes */
    u8 impact_scale_52; /* 0x52: Ramming impact damage scale (gArenaWork_0818) */
    u8 data_53[0x15];   /* 0x53..0x67: Trailing archetype bytes */
} BhBdActorType;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhBdVehicleType {
    u8 data_00[0x32];   /* 0x00..0x31: Leading vehicle archetype bytes */
    u16 armor_32;       /* 0x32: Knockback/damage resistance divisor (gArenaWork_0829) */
    u8 data_34[0x3C];   /* 0x34..0x6F: Trailing vehicle archetype bytes */
} BhBdVehicleType;

/* 0x18-byte weapon/impact definition entry in gGameData_0348. */
typedef struct BhBdWeaponDef {
    u16 range_00;       /* 0x00: Effective range */
    s16 damage_02;      /* 0x02: Base impact damage (gGameData_0349) */
    u8 data_04[0x14];   /* 0x04..0x17: Remaining weapon definition bytes */
} BhBdWeaponDef;

/* 0x18-byte trigger/building slot entry in gBhState_0016. */
typedef struct BhBdTriggerSlot {
    u32 flags;          /* 0x00: Trigger state flags */
    u8 data_04[0x14];   /* 0x04..0x17: Remaining trigger bytes */
} BhBdTriggerSlot;

/* View of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhBdPlayerView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Orientation and state bytes */
    u8 vehicle_flag;    /* 0x1A: Non-zero vehicle type index when mounted */
} BhBdPlayerView;

/* 2-byte map tile coordinate pair in gGameData_0075 and gGameData_0077 tables. */
typedef struct BhBdTilePair {
    s8 tile_x;          /* 0x00: Map grid X coordinate */
    s8 tile_z;          /* 0x01: Map grid Z coordinate */
} BhBdTilePair;

#endif /* WORLD_BUILDINGS_AND_DOORS_UPDATE_H */
