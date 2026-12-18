#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_DISPATCH_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_DISPATCH_H

#include "common.h"

/* Fixed-point binary angle constants and trigonometric scale. */
#define BH_VEH_DISP_TRIG_SCALE_D            32768.0
#define BH_VEH_DISP_ANGLE_QUARTER_TURN      0x4000
#define BH_VEH_DISP_ANGLE_HALF_TURN         0x8000
#define BH_VEH_DISP_ANGLE_U16_MASK          0xFFFFU
#define BH_VEH_DISP_BYTE_MASK               0xFFU

/* Entity pool sizes, vehicle type IDs, and special surface tags. */
#define BH_VEH_DISP_ENTITY_POOL_LAST        0x7F
#define BH_VEH_DISP_TYPE_ON_FOOT            0U
#define BH_VEH_DISP_TYPE_ID_2               2U
#define BH_VEH_DISP_TYPE_ID_3               3U
#define BH_VEH_DISP_TYPE_CARRIER_5          5U
#define BH_VEH_DISP_TYPE_SPECIAL_E          0x0EU
#define BH_VEH_DISP_TYPE_ID_10              0x10U
#define BH_VEH_DISP_TYPE_ID_11              0x11U
#define BH_VEH_DISP_TYPE_ID_13              0x13U
#define BH_VEH_DISP_SURFACE_HAZARD_TAG      0x1F5
#define BH_VEH_DISP_HAZARD_SPARK_SIZE       0x10U
#define BH_VEH_DISP_HAZARD_SPARK_DUR        2U
#define BH_VEH_DISP_HAZARD_SPARK_R          0xFFU
#define BH_VEH_DISP_HAZARD_SPARK_G          0xEEU
#define BH_VEH_DISP_HAZARD_SPARK_B          0U
#define BH_VEH_DISP_TICK_INTERVAL_3         3U

/* Era and game-mode IDs referenced during vehicle physics dispatch. */
#define BH_VEH_DISP_ERA_1                   1
#define BH_VEH_DISP_ERA_2                   2
#define BH_VEH_DISP_ERA_3                   3
#define BH_VEH_DISP_ERA_4                   4
#define BH_VEH_DISP_ERA_5                   5
#define BH_VEH_DISP_STATE_B                 0x0B
#define BH_VEH_DISP_STATE_6                 6

/* Vehicle slot status flags at BhVehDispEntity.flags_20. */
#define BH_VEH_DISP_FLAG_GROUND_ACTIVE      0x0001U
#define BH_VEH_DISP_FLAG_AIRBORNE           0x0002U
#define BH_VEH_DISP_FLAG_SURFACE_MASK       0x0003U
#define BH_VEH_DISP_FLAG_LOCKED_4           0x0004U
#define BH_VEH_DISP_FLAG_LOCKED_8           0x0008U
#define BH_VEH_DISP_FLAG_LOCKED_10          0x0010U
#define BH_VEH_DISP_FLAG_DISABLE_DRIVE      0x0400U
#define BH_VEH_DISP_FLAG_SPECIAL_SURF       0x0800U
#define BH_VEH_DISP_FLAG_DEPLOY_MASK        0x8042U

/* Vehicle archetype capability bitmasks at BhVehDispVehicleType.flags_4C. */
#define BH_VEH_DISP_VTYPE_FLAG_BUOYANT      0x00000100U
#define BH_VEH_DISP_VTYPE_FLAG_ALT_PHYSICS  0x00020000U
#define BH_VEH_DISP_VTYPE_FLAG_HYDRO_PITCH  0x00200000U
#define BH_VEH_DISP_VTYPE_FLAG_TANK_STEER   0x00400000U
#define BH_VEH_DISP_VTYPE_FLAG_LAND_VEHICLE 0x10000000U
#define BH_VEH_DISP_VTYPE_FLAG_HEAVY_LAND   0x20000000U
#define BH_VEH_DISP_VTYPE_FLAG_WATER_CRAFT  0x40000000U
#define BH_VEH_DISP_VTYPE_FLAG_PITCH_CLAMP  0x80000000U

/* Global arena and input flag bitmasks. */
#define BH_VEH_DISP_ARENA_FLAG_ALT_CAM      0x00000002
#define BH_VEH_DISP_ARENA_FLAG_400000       0x00400000
#define BH_VEH_DISP_ARENA_FLAG_TETHER_PULL  0x00800000
#define BH_VEH_DISP_ARENA_FLAG_PROBE_MASK   0x01800000
#define BH_VEH_DISP_ARENA_FLAG_HANDBRAKE    0x04000000
#define BH_VEH_DISP_PAD_EXIT_BTN            0x0004U
#define BH_VEH_DISP_WORLD_TEST_BIT_B        0x0B
#define BH_VEH_DISP_WORLD_TEST_BIT_C        0x0C

/* Repulsion grid, physics damping, steering, and collision tuning constants. */
#define BH_VEH_DISP_REPEL_GRID_STEP         30
#define BH_VEH_DISP_INV_256                 0.00390625
#define BH_VEH_DISP_INV_255                 255.0
#define BH_VEH_DISP_NONPLAYER_VEL_DAMP      0.9
#define BH_VEH_DISP_ZONE_WIDTH_SCALE        0.33
#define BH_VEH_DISP_TANK_WATER_DRAG         0.98f
#define BH_VEH_DISP_ONFOOT_VEL_DRAG         0.78
#define BH_VEH_DISP_HANDBRAKE_ANGLE_SCALE   6384.0f
#define BH_VEH_DISP_HANDBRAKE_ANGLE_BASE    10000.0f
#define BH_VEH_DISP_HANDBRAKE_VEL_DRAG      0.96
#define BH_VEH_DISP_LAT_GRIP_SCALE          0.31
#define BH_VEH_DISP_WATER_BASE_DRAG         0.93f
#define BH_VEH_DISP_ALT_DRAG_OFFSET         0.2
#define BH_VEH_DISP_SLIP_DRAG_GAIN          0.1
#define BH_VEH_DISP_HYDRO_ROLL_SCALE        (-32)
#define BH_VEH_DISP_HYDRO_ROLL_CLAMP        0x3E80
#define BH_VEH_DISP_HYDRO_ROLL_DIV          7
#define BH_VEH_DISP_ROLL_ACCEL_SCALE        0.25
#define BH_VEH_DISP_MIN_TRACK_SPEED         5.0
#define BH_VEH_DISP_ANG_ERR_CLAMP           0x0E38
#define BH_VEH_DISP_PITCH_GAIN_MULT         20
#define BH_VEH_DISP_WAKE_PROFILE_ID         5U
#define BH_VEH_DISP_WAKE_SFX_ID             4
#define BH_VEH_DISP_GRID_ALIGN_MASK         (~0x0F)
#define BH_VEH_DISP_MOMENTUM_ERA_SCALE      300
#define BH_VEH_DISP_COLLISION_FLIP_MIN_YAW  0x4000

/* Rail/carrier shuttle traversal constants (VehiclePhysics_066). */
#define BH_VEH_DISP_RAIL_TILE_A             0x4D
#define BH_VEH_DISP_RAIL_TILE_B             0x42
#define BH_VEH_DISP_RAIL_X_OFFSET           0x0C
#define BH_VEH_DISP_RAIL_Z_END_OFFSET       0x204
#define BH_VEH_DISP_RAIL_Z_START_OFFSET     0x202
#define BH_VEH_DISP_RAIL_Y_OFFSET           0x84
#define BH_VEH_DISP_RAIL_DIST_MIN           15.0f
#define BH_VEH_DISP_RAIL_DIST_MAX           117.0f
#define BH_VEH_DISP_RAIL_SFX_MOVE           0x32
#define BH_VEH_DISP_RAIL_SFX_END            0xD1
#define BH_VEH_DISP_RAIL_ACCEL_SCALE        0.001
#define BH_VEH_DISP_RAIL_ROLL_KICK          10000.0
#define BH_VEH_DISP_RAIL_ARC_SCALE          16384.0f
#define BH_VEH_DISP_RAIL_ARC_BASE           40960.0f
#define BH_VEH_DISP_RAIL_ARC_BIAS           0.70710678
#define BH_VEH_DISP_RAIL_ARC_HEIGHT         (-737.0f)
#define BH_VEH_DISP_RAIL_PITCH_SCALE        15.0
#define BH_VEH_DISP_RAIL_SWAY_SCALE         (-1400.0)
#define BH_VEH_DISP_RAIL_SPEED_EPS          0.0003
#define BH_VEH_DISP_CARRIER_SWAY_Z_SCALE    0.845
#define BH_VEH_DISP_CARRIER_SWAY_Y_SCALE    418.0f

/* Launch/drop-pod sequence constants (VehiclePhysics_072). */
#define BH_VEH_DISP_LAUNCH_WAIT_FRAMES      0x0A
#define BH_VEH_DISP_LAUNCH_ANGLE_STEP       0x2C8
#define BH_VEH_DISP_LAUNCH_ANGLE_FULL       0x10000
#define BH_VEH_DISP_LAUNCH_ASCENT_LIMIT     0x1A9
#define BH_VEH_DISP_LAUNCH_OPEN_TARGET      (-0x1B58)
#define BH_VEH_DISP_LAUNCH_BLAST_OFFSET_Y   0x64
#define BH_VEH_DISP_LAUNCH_BLAST_OFFSET_Z   (-0xD8)
#define BH_VEH_DISP_LAUNCH_BLAST_RADIUS     0x46U
#define BH_VEH_DISP_LAUNCH_SPAWN_SPEED      30.0f
#define BH_VEH_DISP_LAUNCH_HEALTH_VALUE     0xC8

/* Rail/carrier shuttle drive direction states in gArenaWork_0597. */
typedef enum BhVehDispRailDriveState {
    BH_VEH_DISP_RAIL_MOVE_BACK = -1,
    BH_VEH_DISP_RAIL_IDLE      = 0,
    BH_VEH_DISP_RAIL_MOVE_FWD  = 1
} BhVehDispRailDriveState;

/* Drop-pod / carrier launch sequence states in gGameData_0278. */
typedef enum BhVehDispLaunchPhase {
    BH_VEH_DISP_LAUNCH_INIT   = 0,
    BH_VEH_DISP_LAUNCH_ROTATE = 1,
    BH_VEH_DISP_LAUNCH_WAIT   = 2,
    BH_VEH_DISP_LAUNCH_ASCEND = 3,
    BH_VEH_DISP_LAUNCH_DEPLOY = 4
} BhVehDispLaunchPhase;

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhVehDispAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhVehDispAddrConv;

/* Union for calling functions whose bh_prototypes.h declaration omits return or argument types. */
typedef union BhVehDispFnBridge {
    void (*speed_void_fn)(s16 *entity_words);
    f32 (*speed_f32_fn)(s16 *entity_words);
    void (*bitmask_void_fn)(void);
    s32 (*bitmask_s32_fn)(s32 high_word, s32 bit_index);
    void (*unmount_void_fn)(void);
    void (*unmount_args_fn)(void *player_stats, s32 mode);
} BhVehDispFnBridge;

/* 0x5C-byte dynamic vehicle/player slot entry in gBhState_0011..gBhState_0462. */
typedef struct BhVehDispEntity {
    s16 pos_x;                  /* 0x00: Integer world X coordinate */
    s16 pos_y;                  /* 0x02: Integer world Y coordinate */
    s16 pos_z;                  /* 0x04: Integer world Z coordinate */
    s16 yaw;                    /* 0x06: Current heading yaw angle */
    s16 roll_08;                /* 0x08: Current roll angle */
    s16 pitch_0A;               /* 0x0A: Current pitch angle */
    s16 mode_tag_0C;            /* 0x0C: Entity mode/tether selector tag */
    s16 move_yaw;               /* 0x0E: Movement velocity heading yaw */
    s16 move_pitch_10;          /* 0x10: Movement velocity pitch angle */
    s16 speed_fixed_12;         /* 0x12: Signed fixed-point forward speed */
    s16 slot_14;                /* 0x14: Auxiliary motion halfword */
    s16 tilt_16;                /* 0x16: Banking/steering yaw tilt offset */
    s16 slot_18;                /* 0x18: Auxiliary motion halfword */
    u8 type_id;                 /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 slot_1B;                 /* 0x1B: Reserved slot byte */
    s16 health_1C;              /* 0x1C: Current hull/health points */
    s16 slot_1E;                /* 0x1E: Auxiliary state halfword */
    u16 flags_20;               /* 0x20: Active, airborne, and surface bitflags */
    s16 yaw_rate_22;            /* 0x22: Yaw angular velocity */
    s16 pitch_vel_24;           /* 0x24: Pitch/roll-axis angular velocity */
    s16 roll_vel_26;            /* 0x26: Roll/pitch-axis angular velocity */
    s16 roll_target_28;         /* 0x28: Target roll angle */
    s16 pitch_target_2A;        /* 0x2A: Target pitch angle */
    s16 slot_2C;                /* 0x2C: Auxiliary timer/counter halfword */
    s16 slot_2E;                /* 0x2E: Submersion/clearance height offset */
    f32 vel_x;                  /* 0x30: Linear world X velocity */
    f32 vel_y;                  /* 0x34: Linear world Y velocity */
    f32 vel_z;                  /* 0x38: Linear world Z velocity */
    u8 data_3C[0x10];           /* 0x3C..0x4B: Auxiliary state fields */
    f32 world_x;                /* 0x4C: Floating-point world X position */
    f32 world_y;                /* 0x50: Floating-point world Y position */
    f32 world_z;                /* 0x54: Floating-point world Z position */
    f32 forward_speed;          /* 0x58: Floating-point forward speed magnitude */
} BhVehDispEntity;

/* 0x70-byte vehicle archetype definition in gArenaWork_0017. */
typedef struct BhVehDispVehicleType {
    u8 data_00[0x32];           /* 0x00..0x31: Leading archetype fields */
    u16 mass_32;                /* 0x32: Vehicle mass for collision momentum */
    s16 wheelbase_34;           /* 0x34: Longitudinal wheelbase span */
    s16 half_width_36;          /* 0x36: Lateral width span */
    s16 height_38;              /* 0x38: Vertical height span checked against water level */
    u16 max_health_3A;          /* 0x3A: Maximum hull health points */
    u8 data_3C[0x02];           /* 0x3C..0x3D: Intermediate archetype bytes */
    u8 turn_rate_3E;            /* 0x3E: Steering / rail drive acceleration step */
    u8 slot_3F;                 /* 0x3F: Reserved archetype byte */
    s16 max_speed_40;           /* 0x40: Maximum forward speed */
    s16 min_reverse_speed_42;   /* 0x42: Minimum reverse speed threshold */
    u8 turn_inertia_44;         /* 0x44: Angular acceleration divisor */
    u8 rot_decay_45;            /* 0x45: Fixed-point 1/256 angular velocity damping */
    u8 grip_angle_46;           /* 0x46: Lateral/longitudinal grip byte */
    u8 vel_decay_47;            /* 0x47: Fixed-point 1/255 linear velocity damping */
    s16 max_tilt_48;            /* 0x48: Tilt clamp factor */
    u8 data_4A[0x02];           /* 0x4A..0x4B: Alignment bytes */
    u32 flags_4C;               /* 0x4C: Archetype capability flags (BH_VEH_DISP_VTYPE_FLAG_*) */
    u8 data_50[0x05];           /* 0x50..0x54: Intermediate archetype bytes */
    u8 mode_table_idx_55;       /* 0x55: Index into 0x0A-byte gGameData_0270 table */
    u8 data_56[0x0C];           /* 0x56..0x61: Intermediate archetype bytes */
    u8 engine_profile_62;       /* 0x62: Engine/wake profile selector */
    u8 data_63[0x0D];           /* 0x63..0x6F: Trailing archetype bytes */
} BhVehDispVehicleType;

/* 0x0A-byte vehicle handling mode entry in gGameData_0270. */
typedef struct BhVehDispModeTableEntry {
    s16 slot_00;                /* 0x00: Leading mode halfword */
    s16 pitch_speed_thresh_02;  /* 0x02: Speed threshold for pitch compensation */
    s16 splash_speed_04;        /* 0x04: Minimum speed for water wake splash */
    u8 data_06[4];              /* 0x06..0x09: Trailing mode bytes */
} BhVehDispModeTableEntry;

/* 0x10-byte surface friction/hazard descriptor pointed to by gArenaWork_0588. */
typedef struct BhVehDispSurfaceInfo {
    f32 drag_factor_00;         /* 0x00: Surface velocity drag multiplier */
    f32 grip_scale_04;          /* 0x04: Surface traction / impulse multiplier */
    s16 surface_tag_08;         /* 0x08: Surface hazard/type identifier */
    u8 data_0A[6];              /* 0x0A..0x0F: Trailing surface descriptor bytes */
} BhVehDispSurfaceInfo;

/* 0x18-byte rail/path anchor node entry starting at gBhState_0015. */
typedef struct BhVehDispAnchorNode {
    s16 pos_x;                  /* 0x00: Anchor world X coordinate */
    s16 pos_y;                  /* 0x02: Anchor world Y coordinate */
    s16 pos_z;                  /* 0x04: Anchor world Z coordinate */
    u8 data_06[0x12];           /* 0x06..0x17: Remaining anchor node bytes */
} BhVehDispAnchorNode;

/* 0x20-byte per-era collision momentum threshold row starting at gGameData_0029. */
typedef struct BhVehDispEraThresholdRow {
    s16 entries[16];            /* 0x00..0x1F: Threshold factors indexed by hit kind */
} BhVehDispEraThresholdRow;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_DISPATCH_H */
