#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_LOGIC_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_LOGIC_H

#include "common.h"

/* Era IDs, vehicle type IDs, and special actor/obstacle thresholds. */
typedef enum BhVehLogicEraId {
    BH_VEH_LOGIC_ERA_1 = 1,
    BH_VEH_LOGIC_ERA_2 = 2,
    BH_VEH_LOGIC_ERA_3 = 3,
    BH_VEH_LOGIC_ERA_4 = 4
} BhVehLogicEraId;

/* Collision probe return status codes encoded into s16 * for VehiclePhysics_097..101. */
typedef enum BhVehLogicHitCode {
    BH_VEH_LOGIC_HIT_NONE      = 0,
    BH_VEH_LOGIC_HIT_PROP_3    = 3,
    BH_VEH_LOGIC_HIT_CEILING_5 = 5,
    BH_VEH_LOGIC_HIT_SOLID_6   = 6,
    BH_VEH_LOGIC_HIT_MOUNT_7   = 7,
    BH_VEH_LOGIC_HIT_OBSTACLE_8 = 8,
    BH_VEH_LOGIC_HIT_IMPACT_9  = 9,
    BH_VEH_LOGIC_HIT_BOUND_10  = 10
} BhVehLogicHitCode;

/* Deferred collision response command IDs passed to VehiclePhysics_094. */
typedef enum BhVehLogicCmdId {
    BH_VEH_LOGIC_CMD_ENTITY_BOUNCE  = 1,
    BH_VEH_LOGIC_CMD_CLEAR_FLAGS    = 2,
    BH_VEH_LOGIC_CMD_SET_FLAGS      = 3,
    BH_VEH_LOGIC_CMD_LAND_SECTOR    = 4,
    BH_VEH_LOGIC_CMD_CLEAR_SUBMERGE = 5,
    BH_VEH_LOGIC_CMD_SNAP_TOP_Y     = 6,
    BH_VEH_LOGIC_CMD_PROP_IMPACT    = 10,
    BH_VEH_LOGIC_CMD_BOX_IMPACT     = 11,
    BH_VEH_LOGIC_CMD_GRID_IMPACT    = 12
} BhVehLogicCmdId;

/* Pool sizes, grid strides, and alignment constants. */
#define BH_VEH_LOGIC_VEHICLE_SLOTS          128
#define BH_VEH_LOGIC_PICKUP_COUNT           16
#define BH_VEH_LOGIC_FORCE_BOX_COUNT        25
#define BH_VEH_LOGIC_BEAM_TARGET_COUNT      8
#define BH_VEH_LOGIC_OBSTACLE_COUNT         150
#define BH_VEH_LOGIC_PROP_LIMIT             0xFF
#define BH_VEH_LOGIC_CORNER_COUNT           4
#define BH_VEH_LOGIC_ERA_PROP_STRIDE        16
#define BH_VEH_LOGIC_PROP_Z_MARGIN          0x400
#define BH_VEH_LOGIC_CELL_MASK              (~0x7F)
#define BH_VEH_LOGIC_CELL_CENTER            0x40
#define BH_VEH_LOGIC_CELL_STEP              0x80
#define BH_VEH_LOGIC_SENTINEL_MIN           (-0x8000)
#define BH_VEH_LOGIC_SENTINEL_MAX           0x7FFF

/* Vehicle type IDs and lock/obstacle constants. */
#define BH_VEH_LOGIC_TYPE_ON_FOOT           0U
#define BH_VEH_LOGIC_TYPE_BOAT              0x02U
#define BH_VEH_LOGIC_TYPE_HOVER             0x05U
#define BH_VEH_LOGIC_TYPE_0D                0x0DU
#define BH_VEH_LOGIC_TYPE_10                0x10U
#define BH_VEH_LOGIC_TYPE_11                0x11U
#define BH_VEH_LOGIC_TYPE_12                0x12U
#define BH_VEH_LOGIC_TYPE_13                0x13U
#define BH_VEH_LOGIC_START_INDEX_MASK       0x3FU
#define BH_VEH_LOGIC_LOCK_TYPE_3            3U
#define BH_VEH_LOGIC_PICKUP_INACTIVE        (-1)
#define BH_VEH_LOGIC_PICKUP_RADIUS          0x14
#define BH_VEH_LOGIC_PICKUP_Y_PAD           0x0A
#define BH_VEH_LOGIC_PICKUP_SFX             0xC5
#define BH_VEH_LOGIC_FORCE_MIN_TYPE         4U
#define BH_VEH_LOGIC_OBSTACLE_MIN_KIND      0x0E
#define BH_VEH_LOGIC_PROP_AREA_FREE         0x10000
#define BH_VEH_LOGIC_PROP_DESTROY_SPEED_02  0x0B
#define BH_VEH_LOGIC_PROP_DESTROY_SPEED_11  0x10
#define BH_VEH_LOGIC_SHIELD_OBJ_KIND        2

/* Vehicle slot status flags (BhVehLogicEntity.flags_20) and archetype flags (flags_4C). */
#define BH_VEH_LOGIC_FLAG_ACTIVE            0x0001U
#define BH_VEH_LOGIC_FLAG_AIRBORNE          0x0002U
#define BH_VEH_LOGIC_FLAG_DISABLED          0x0004U
#define BH_VEH_LOGIC_FLAG_NO_STEP_UP        0x0008U
#define BH_VEH_LOGIC_FLAG_LOCKED_400        0x0400U
#define BH_VEH_LOGIC_FLAG_SUBMERGED         0x0800U
#define BH_VEH_LOGIC_FLAG_SPAWNED           0x8000U
#define BH_VEH_LOGIC_FLAG_CLEAR_SPAWNED     0x7FFFU

#define BH_VEH_LOGIC_TYPE_FLAG_GROUND_CTL   0x00000020U
#define BH_VEH_LOGIC_TYPE_FLAG_BUOYANT      0x00000100U
#define BH_VEH_LOGIC_TYPE_FLAG_ALT_WATER    0x00020000U
#define BH_VEH_LOGIC_TYPE_FLAG_NO_WATER_FX  0x10000000U
#define BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT     0x20000000U

/* Global arena and player control flags in gArenaWork_0031, gBhState_0025, and gBhState_0017. */
#define BH_VEH_LOGIC_ARENA_CLEAR_COLLIDED   0xDFFFFFFFU
#define BH_VEH_LOGIC_ARENA_SET_COLLIDED     0x20000000U
#define BH_VEH_LOGIC_ARENA_FLAG_CAM_RESET   0x00400000U
#define BH_VEH_LOGIC_PAD_FLAG_ACTION        0x0004U
#define BH_VEH_LOGIC_TICK_ODD_MASK          1U

/* Force-box collision hit bitflags returned by WeaponsAnd_089 / WeaponsAnd_090. */
#define BH_VEH_LOGIC_FBOX_HIT_SOLID         0x01
#define BH_VEH_LOGIC_FBOX_HIT_TOP           0x02
#define BH_VEH_LOGIC_FBOX_HIT_BARRIER       0x04
#define BH_VEH_LOGIC_FBOX_HIT_EXTRA         0x08

/* Prop flags shifted right by 12 bits (flags_08 >> 12) and low 2-bit orientation mask. */
#define BH_VEH_LOGIC_PROP_ROT_MASK          3
#define BH_VEH_LOGIC_PROP_FLAG_SHIFT        12U
#define BH_VEH_LOGIC_PROP_FLAG_ACTIVE       0x00001U
#define BH_VEH_LOGIC_PROP_FLAG_INDESTRUCT   0x01000U
#define BH_VEH_LOGIC_PROP_FLAG_HIDDEN       0x20000U

/* Physics, boundary pushback, spawn, and spiral-rise tuning constants. */
#define BH_VEH_LOGIC_BOUND_PUSH_STEP        50
#define BH_VEH_LOGIC_BOUND_FX_Y_OFF         0x2D
#define BH_VEH_LOGIC_BOUND_FX_TIMER         6U
#define BH_VEH_LOGIC_BOUND_FX_SCALE         0x78U
#define BH_VEH_LOGIC_ANGLE_90               0x4000
#define BH_VEH_LOGIC_ANGLE_NEG_90           (-0x4000)
#define BH_VEH_LOGIC_ANGLE_U16_MASK         0xFFFFU
#define BH_VEH_LOGIC_TRIG_SCALE             32768.0
#define BH_VEH_LOGIC_SECTOR_STEP_HEIGHT     0x20
#define BH_VEH_LOGIC_ROOF_CLEARANCE_20      0x14
#define BH_VEH_LOGIC_WATER_ENTRY_MARGIN     0x32
#define BH_VEH_LOGIC_WATER_PITCH_STEP       0x800
#define BH_VEH_LOGIC_SLOPE_STEEP_MIN        0x0A
#define BH_VEH_LOGIC_SECTOR_HEIGHT_FRAC     0.33
#define BH_VEH_LOGIC_SPARK_RGB_VAL          0xC8U
#define BH_VEH_LOGIC_MOUNT_COOLDOWN         0x18
#define BH_VEH_LOGIC_RESPAWN_COUNTDOWN      0x64
#define BH_VEH_LOGIC_RESPAWN_SPLASH_RAD     0x18
#define BH_VEH_LOGIC_RESPAWN_WAVE_SCALE     3.0f
#define BH_VEH_LOGIC_WATER_WAKE_MIN_SPEED   5.0
#define BH_VEH_LOGIC_WATER_WAKE_PARAM       1
#define BH_VEH_LOGIC_RAM_DAMAGE_SCALE       10.0f
#define BH_VEH_LOGIC_UINT16_WRAP_FIX        4294967296.0f
#define BH_VEH_LOGIC_PCT_DIV                100.0
#define BH_VEH_LOGIC_TILE_COORD_HALF        0x80
#define BH_VEH_LOGIC_SPIRAL_MAX_TICKS       0x100
#define BH_VEH_LOGIC_SPIRAL_YAW_STEP        0x3AF
#define BH_VEH_LOGIC_SPIRAL_PITCH_STEP      0x66
#define BH_VEH_LOGIC_SPIRAL_ROLL_STEP       0x51E
#define BH_VEH_LOGIC_SPIRAL_SPEED_STEP      1.1
#define BH_VEH_LOGIC_SPIRAL_PITCH_MULT      5
#define BH_VEH_LOGIC_SPAWN_FLASH_LIMIT      6

/* Comms message IDs triggered when attempting to enter locked vehicles. */
#define BH_VEH_LOGIC_COMMS_LOCKED_DEFAULT   0x12
#define BH_VEH_LOGIC_COMMS_LOCKED_TYPE3     0xD6

/* Camera state IDs updated on vehicle respawn in VehiclePhysics_107. */
#define BH_VEH_LOGIC_CAM_MODE_4             4
#define BH_VEH_LOGIC_CAM_MODE_5             5
#define BH_VEH_LOGIC_CAM_MODE_6             6
#define BH_VEH_LOGIC_CAM_MODE_7             7

/* Union for converting between 32-bit guest addresses, status codes, and host pointers without plain casts. */
typedef union BhVehLogicAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    s16 *s16_ptr;
    f32 flt;
    u32 u32_val;
} BhVehLogicAddrConv;

/* Function-pointer adapters for callees whose bh_prototypes.h ABI omits args or return values. */
typedef void (*BhVehLogicSetOtherCtxFn)(s16 *other_veh);
typedef s32 (*BhVehLogicCircleBoxTestFn)(s16 pos_x, s16 pos_z, s16 radius, const void *other_type);
typedef s32 (*BhVehLogicQueryBitmaskFn)(u8 query_id);
typedef s16 (*BhVehLogicSlopeQueryFn)(s16 *veh_words, s16 heading, s32 span);
typedef s32 (*BhVehLogicZoneQueryFn)(s16 pos_x, s16 pos_z, s16 *out_y);
typedef void (*BhVehLogicUnmountFn)(void *player_state, s32 mode);

/* 0x5C-byte dynamic vehicle/actor slot entry in gBhState_0011..gBhState_0462. */
typedef struct BhVehLogicEntity {
    s16 pos_x;                  /* 0x00: World X coordinate (integer) */
    s16 pos_y;                  /* 0x02: World Y coordinate (integer) */
    s16 pos_z;                  /* 0x04: World Z coordinate (integer) */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    s16 roll_08;                /* 0x08: Roll angle */
    s16 pitch_0A;               /* 0x0A: Pitch angle */
    s16 mode_tag_0C;            /* 0x0C: Mode/tether tag */
    s16 move_yaw;               /* 0x0E: Movement heading yaw */
    s16 move_pitch;             /* 0x10: Movement pitch angle */
    s16 speed_fixed;            /* 0x12: Signed integer forward speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate entity bytes */
    u8 type_id;                 /* 0x1A: Index into 0x70-byte vehicle archetype table */
    u8 slot_1B;                 /* 0x1B: Reserved slot byte */
    s16 health_1C;              /* 0x1C: Current hull/health points */
    s16 timer_1E;               /* 0x1E: Animation/cooldown counter */
    u16 flags_20;               /* 0x20: Active, airborne, submerged, and spawn bitflags */
    u8 data_22[6];              /* 0x22..0x27: Angular velocity fields */
    s16 roll_target_28;         /* 0x28: Target roll angle */
    s16 pitch_target_2A;        /* 0x2A: Target pitch angle */
    u8 data_2C[4];              /* 0x2C..0x2F: Intermediate angular/submersion fields */
    f32 vel_x;                  /* 0x30: Linear X velocity */
    f32 vel_y;                  /* 0x34: Linear Y velocity */
    f32 vel_z;                  /* 0x38: Linear Z velocity */
    s16 fuel_3C;                /* 0x3C: Remaining fuel / energy */
    u8 data_3E[8];              /* 0x3E..0x45: Intermediate AI navigation fields */
    u8 start_info_idx_46;       /* 0x46: Low 6 bits index gArenaWork_0106 spawn descriptor */
    u8 data_47[5];              /* 0x47..0x4B: Trailing tile/alignment bytes */
    f32 world_x;                /* 0x4C: World X coordinate (float) */
    f32 world_y;                /* 0x50: World Y coordinate (float) */
    f32 world_z;                /* 0x54: World Z coordinate (float) */
    f32 forward_speed;          /* 0x58: Floating-point forward speed magnitude */
} BhVehLogicEntity;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhVehLogicVehicleType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 cull_radius;            /* 0x0C: Bounding/cull radius (gArenaWork_0018) */
    u8 data_0E[0x26];           /* 0x0E..0x33: Intermediate archetype fields */
    s16 dim_34;                 /* 0x34: Lateral width span */
    s16 dim_36;                 /* 0x36: Longitudinal length span */
    s16 height_38;              /* 0x38: Vertical height span */
    u16 init_health_3A;         /* 0x3A: Base maximum hull health */
    u8 data_3C[0x10];           /* 0x3C..0x4B: Intermediate archetype fields */
    u32 flags_4C;               /* 0x4C: Capability flags (gArenaWork_0835) */
    u8 data_50[5];              /* 0x50..0x54: Intermediate archetype bytes */
    u8 mode_table_idx_55;       /* 0x55: Index into 0x0A-byte gGameData_0270 mode table */
    u8 data_56[0x0B];           /* 0x56..0x60: Intermediate archetype bytes */
    u8 fuel_init_61;            /* 0x61: Initial fuel scale byte (gArenaWork_0839) */
    u8 data_62[0x0E];           /* 0x62..0x6F: Trailing archetype bytes */
} BhVehLogicVehicleType;

/* 0x12-byte level pickup item slot (16 entries ending at gArenaWork_0290). */
typedef struct BhVehLogicPickup {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[6];              /* 0x06..0x0B: Intermediate pickup bytes */
    s16 item_id;                /* 0x0C: Pickup item ID (-1 when collected/inactive) */
    u8 data_0E[2];              /* 0x0E..0x0F: Alignment bytes */
    s16 hud_arg;                /* 0x10: HUD reward/notification parameter */
} BhVehLogicPickup;

/* 0x30-byte arena force/collision box (25 entries ending at gArenaWork_0743). */
typedef struct BhVehLogicForceBox {
    s32 pos_x_fixed;            /* 0x00: 16.16 fixed-point world X center */
    s32 pos_y_fixed;            /* 0x04: 16.16 fixed-point world Y center */
    s32 pos_z_fixed;            /* 0x08: 16.16 fixed-point world Z center */
    u8 data_0C[0x0C];           /* 0x0C..0x17: Velocity fixed-point fields */
    s16 half_x;                 /* 0x18: X half-extent */
    s16 half_z;                 /* 0x1A: Z half-extent */
    s16 half_y;                 /* 0x1C: Y half-extent */
    u8 data_1E[0x0E];           /* 0x1E..0x2B: Callbacks and allocation tick */
    u8 force_type;              /* 0x2C: Force/collision mode (< 4 ignored in box sweep) */
    u8 data_2D[3];              /* 0x2D..0x2F: Alignment bytes */
} BhVehLogicForceBox;

/* 8-byte tractor/beam target slot (8 entries ending at gArenaWork_0521). */
typedef struct BhVehLogicBeamTarget {
    s16 x;                      /* 0x00: World X coordinate */
    s16 ground_y;               /* 0x02: Ground elevation Y */
    s16 z;                      /* 0x04: World Z coordinate */
    s16 y;                      /* 0x06: Target Y (-0x8000 when inactive) */
} BhVehLogicBeamTarget;

/* 0x50-byte world obstacle/barrier segment (150 entries ending at gArenaWork_0862). */
typedef struct BhVehLogicObstacle {
    s8 kind_00;                 /* 0x00: Obstacle category (>= 0x0E active) */
    u8 data_01[3];              /* 0x01..0x03: Alignment bytes */
    s16 probe_x;                /* 0x04: World-grid probe X */
    s16 probe_z;                /* 0x06: World-grid probe Z */
    u8 data_08[0x0A];           /* 0x08..0x11: Intermediate obstacle fields */
    s16 top_offset;             /* 0x12: Top height offset above probed terrain */
    u8 data_14[0x0C];           /* 0x14..0x1F: Intermediate obstacle fields */
    s16 x0;                     /* 0x20: Segment endpoint A X */
    s16 y0_offset;              /* 0x22: Endpoint A vertical base offset */
    s16 z0;                     /* 0x24: Segment endpoint A Z */
    u8 data_26[0x1A];           /* 0x26..0x3F: Intermediate obstacle fields */
    s16 x1;                     /* 0x40: Segment endpoint B X */
    s16 slot_42;                /* 0x42: Intermediate halfword */
    s16 z1;                     /* 0x44: Segment endpoint B Z */
    u8 data_46[0x0A];           /* 0x46..0x4F: Trailing obstacle bytes */
} BhVehLogicObstacle;

/* 0x18-byte placed world prop instance in gBhState_0015. */
typedef struct BhVehLogicProp {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 def_idx;                 /* 0x06: Index into 0x20-byte gArenaWork_0105 prop def table */
    u8 slot_07;                 /* 0x07: Reserved byte */
    u32 flags_08;               /* 0x08: Rotation (bits 0..1) and collision flags (>> 12) */
    u8 data_0C[0x0C];           /* 0x0C..0x17: Remaining prop state */
} BhVehLogicProp;

/* 0x20-byte world prop model descriptor in gArenaWork_0105. */
typedef struct BhVehLogicPropDef {
    u32 dl_addr;                /* 0x00: Segmented display list address */
    u8 data_04[0x0C];           /* 0x04..0x0F: Intermediate descriptor bytes */
    s16 extent_x;               /* 0x10: Footprint X extent */
    s16 extent_z;               /* 0x12: Footprint Z extent */
    u8 data_14[8];              /* 0x14..0x1B: Intermediate descriptor bytes */
    u8 sub_box_idx;             /* 0x1C: Starting index into 0x0C-byte gBhState_0205 sub-box table */
    u8 sub_box_count;           /* 0x1D: Number of collision sub-boxes */
    u8 data_1E[2];              /* 0x1E..0x1F: Trailing alignment bytes */
} BhVehLogicPropDef;

/* 0x0C-byte prop collision sub-box entry in gBhState_0205. */
typedef struct BhVehLogicPropSubBox {
    u8 data_00[4];              /* 0x00..0x03: Leading sub-box bytes */
    s16 half_x;                 /* 0x04: Local X offset/half-extent */
    s16 half_z;                 /* 0x06: Local Z offset/half-extent */
    s16 min_y;                  /* 0x08: Local minimum Y bound */
    s16 max_y;                  /* 0x0A: Local maximum Y bound */
} BhVehLogicPropSubBox;

/* 0x12-byte level vehicle spawn descriptor in gArenaWork_0106. */
typedef struct BhVehLogicStartInfo {
    s16 tile_x;                 /* 0x00: Spawn grid tile X */
    s16 tile_z;                 /* 0x02: Spawn grid tile Z */
    s16 slot_04;                /* 0x04: Intermediate spawn halfword */
    s16 veh_type;               /* 0x06: Vehicle archetype index (0 = inactive) */
    s16 yaw_offset;             /* 0x08: Spawn heading offset subtracted from 0x4000 */
    s16 fuel_pct;               /* 0x0A: Starting fuel percentage (0..100) */
    u8 data_0C[4];              /* 0x0C..0x0F: Intermediate spawn bytes */
    s16 health_pct;             /* 0x10: Starting hull health percentage (0..100) */
} BhVehLogicStartInfo;

/* 0x0A-byte vehicle water/pitch mode table entry in gGameData_0270. */
typedef struct BhVehLogicModeEntry {
    s16 slot_00;                /* 0x00: Leading mode halfword */
    s16 pitch_speed_thresh_02;  /* 0x02: Speed threshold for water pitch compensation */
    s16 slot_04;                /* 0x04: Intermediate mode halfword */
    s16 slot_06;                /* 0x06: Intermediate mode halfword */
    s16 pitch_limit_08;         /* 0x08: Maximum water-entry pitch before damage */
} BhVehLogicModeEntry;

/* 4-byte world XZ position pair anchored at gArenaWork_0529. */
typedef struct BhVehLogicMountPos {
    s16 x;                      /* 0x00: Mount effect world X */
    s16 z;                      /* 0x02: Mount effect world Z */
} BhVehLogicMountPos;

/* 3-byte RGB flash color anchored at gArenaWork_0531. */
typedef struct BhVehLogicColorRgb {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhVehLogicColorRgb;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_LOGIC_H */
