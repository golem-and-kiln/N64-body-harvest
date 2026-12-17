#ifndef AI_ALIEN_HARVESTERS_EVENTS_H
#define AI_ALIEN_HARVESTERS_EVENTS_H

#include "common.h"

/* Era identifiers checked during vehicle spawn setup and special event overrides. */
typedef enum BhEventEraId {
    BH_EVENT_ERA_1 = 1,
    BH_EVENT_ERA_2 = 2,
    BH_EVENT_ERA_3 = 3,
    BH_EVENT_ERA_5 = 5
} BhEventEraId;

/* Cardinal yaw orientations in BhEventVehicleStartInfo.yaw controlling patrol direction bits. */
typedef enum BhEventPatrolYaw {
    BH_EVENT_YAW_NORTH = 0x0000U,
    BH_EVENT_YAW_EAST  = 0x4000U,
    BH_EVENT_YAW_SOUTH = 0x8000U
} BhEventPatrolYaw;

/* Event mode tags stored at offset 0x58 in BhEventVehicleType (gArenaWork_0017). */
typedef enum BhEventTriggerMode {
    BH_EVENT_MODE_START_1 = 1U,
    BH_EVENT_MODE_STOP_2  = 2U,
    BH_EVENT_MODE_START_3 = 3U,
    BH_EVENT_MODE_STOP_4  = 4U,
    BH_EVENT_MODE_START_5 = 5U,
    BH_EVENT_MODE_START_7 = 7U,
    BH_EVENT_MODE_STOP_8  = 8U
} BhEventTriggerMode;

/* Patrol direction flags written to BhEventVehicle.dir_mask_44. */
#define BH_EVENT_DIR_1                   1
#define BH_EVENT_DIR_2                   2
#define BH_EVENT_DIR_4                   4
#define BH_EVENT_DIR_8                   8

/* Level init sentinel, table counts, and vehicle slot bounds. */
#define BH_EVENT_LEVEL_READY_MAGIC       0x3039U
#define BH_EVENT_VEHICLE_TYPE_COUNT      20
#define BH_EVENT_VEHICLE_TYPE_SKIP_IDX   0x0D
#define BH_EVENT_TRIPLET_COUNT           50
#define BH_EVENT_VEHICLE_SLOT_COUNT      128
#define BH_EVENT_ERA2_SPECIAL_TYPE_IDX   7
#define BH_EVENT_ERA2_SPECIAL_OFFSET     (-0xFB4)

/* Vehicle spawn coordinate, flag, and stat scaling constants. */
#define BH_EVENT_CELL_SHIFT              8
#define BH_EVENT_CELL_CENTER             0x80
#define BH_EVENT_ANGLE_QUARTER           0x4000
#define BH_EVENT_TYPE_MASK               0xFFU
#define BH_EVENT_SLOT_BITS_MASK          0x3FU
#define BH_EVENT_SLOT_HIGH_MASK          0xC0U
#define BH_EVENT_PATROL_TIMER_INIT       0x0A
#define BH_EVENT_PERCENT_SCALE           0.01
#define BH_EVENT_GROUND_NONE             (-1)
#define BH_EVENT_TYPE_0D                 0x0DU
#define BH_EVENT_TYPE_12                 0x12U
#define BH_EVENT_SHAPE_PLANAR            1U
#define BH_EVENT_SPAWN_FLAG_PATROL       0x0400

/* Vehicle status flags in BhEventVehicle.flags_20 and world flag in gArenaWork_0031. */
#define BH_EVENT_VEHICLE_FLAG_ACTIVE_2   0x0002U
#define BH_EVENT_VEHICLE_FLAG_PATROL     0x0400U
#define BH_EVENT_VEHICLE_FLAG_SURFACE    0x0800U
#define BH_EVENT_VEHICLE_FLAG_CLEAR_15   0x7FFFU
#define BH_EVENT_VEHICLE_FLAG_ACTIVE     0x8001U
#define BH_EVENT_ARENA_FLAG_ERA5         0x20000

/* Default arena initialization values applied in AlienHarvesters_122. */
#define BH_EVENT_INIT_DEFAULT_607        0x7D0
#define BH_EVENT_INIT_DEFAULT_628        0x6E
#define BH_EVENT_INIT_DEFAULT_593        0x125C
#define BH_EVENT_INIT_DEFAULT_594        0x38
#define BH_EVENT_INIT_DEFAULT_622        0x4B0
#define BH_EVENT_INIT_DEFAULT_239        0x186A0
#define BH_EVENT_INIT_DEFAULT_412        6
#define BH_EVENT_INIT_DEFAULT_413        0x258
#define BH_EVENT_INIT_DEFAULT_414        0x4B0

/* Per-frame event callback ramp limits and animation timing constants. */
#define BH_EVENT_ACCEL_STEP_FAST         2
#define BH_EVENT_LIMIT_FAST              0x261A
#define BH_EVENT_CLAMP_FAST              0x2619
#define BH_EVENT_ACCEL_STEP_SLOW         1
#define BH_EVENT_LIMIT_SLOW              0x1195
#define BH_EVENT_CLAMP_SLOW              0x1194
#define BH_EVENT_TIMER_LIMIT_16          0x10
#define BH_EVENT_TIMER_LIMIT_21          0x15
#define BH_EVENT_RENDER_END_VAL          0x6E
#define BH_EVENT_RENDER_STEP_MUL         0xBA2
#define BH_EVENT_PROGRESS_MASK           0xFFFF

/* Function-pointer types for event callbacks and ground zone queries. */
typedef void (*BhEventCallbackFn)(void);
typedef s32 (*BhEventGroundQueryFn)(s16 pos_x, s16 pos_z, s16 *out_y);

/* Union for converting between 32-bit guest addresses, pointers, and callbacks without casts. */
typedef union BhEventAddrConv {
    uintptr_t addr;
    void *ptr;
    BhEventCallbackFn fn;
} BhEventAddrConv;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhEventVehicleType {
    u8 data_00[0x08];       /* 0x00..0x07: Leading archetype fields */
    s32 bound_sq_08;        /* 0x08: Squared bounding radius from half-extents */
    s16 bound_radius_0C;    /* 0x0C: Integer bounding radius sqrt(bound_sq_08) */
    u8 data_0E[0x08];       /* 0x0E..0x15: Intermediate archetype fields */
    u8 shape_kind_16;       /* 0x16: Shape selector (1 = 2D X/Z, else 3D X/Y/Z) */
    u8 data_17[0x1D];       /* 0x17..0x33: Intermediate archetype fields */
    s16 dim_x_34;           /* 0x34: Full X dimension */
    s16 dim_z_36;           /* 0x36: Full Z dimension */
    s16 dim_y_38;           /* 0x38: Full Y dimension */
    u16 max_health_3A;      /* 0x3A: Base maximum health */
    u8 data_3C[0x1C];       /* 0x3C..0x57: Intermediate archetype fields */
    u8 event_mode_58;       /* 0x58: Trigger/stop mode read by AlienHarvesters_131/132 */
    u8 data_59[0x08];       /* 0x59..0x60: Intermediate archetype fields */
    u8 base_fuel_61;        /* 0x61: Base fuel/energy byte scaled by 256 */
    u8 data_62[0x0E];       /* 0x62..0x6F: Trailing archetype fields */
} BhEventVehicleType;

/* 0x5C-byte vehicle instance slot in gBhState_0011. */
typedef struct BhEventVehicle {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw_06;             /* 0x06: Current facing yaw */
    u8 data_08[0x06];       /* 0x08..0x0D: Intermediate vehicle fields */
    s16 target_yaw_0E;      /* 0x0E: Target facing yaw */
    u8 data_10[0x0A];       /* 0x10..0x19: Intermediate vehicle fields */
    u8 type_id;             /* 0x1A: Index into gArenaWork_0017 vehicle types */
    u8 slot_1B;             /* 0x1B: Reserved vehicle byte */
    s16 health;             /* 0x1C: Initialized hit points */
    s16 slot_1E;            /* 0x1E: Reserved halfword */
    u16 flags_20;           /* 0x20: Vehicle status flags */
    u8 data_22[0x0C];       /* 0x22..0x2D: Intermediate vehicle fields */
    s16 event_count_2E;     /* 0x2E: Counter incremented in AlienHarvesters_130 */
    u8 data_30[0x0C];       /* 0x30..0x3B: Intermediate vehicle fields */
    s16 fuel_3C;            /* 0x3C: Remaining fuel/energy value */
    u8 data_3E[0x02];       /* 0x3E..0x3F: Intermediate vehicle fields */
    s16 patrol_x_40;        /* 0x40: Patrol anchor world X */
    s16 patrol_z_42;        /* 0x42: Patrol anchor world Z */
    s8 dir_mask_44;         /* 0x44: Initial patrol direction mask */
    s8 timer_45;            /* 0x45: Patrol countdown timer */
    u8 slot_bits_46;        /* 0x46: Low 6 bits hold vehicle slot index */
    s8 grid_x_47;           /* 0x47: Patrol anchor grid X */
    s8 grid_z_48;           /* 0x48: Patrol anchor grid Z */
    u8 data_49[0x13];       /* 0x49..0x5B: Trailing vehicle fields */
} BhEventVehicle;

/* 0x12-byte vehicle spawn table entry in gArenaWork_0106 (VehicleStartInfos). */
typedef struct BhEventVehicleStartInfo {
    s16 grid_x;             /* 0x00: Spawn grid cell X */
    s16 grid_z;             /* 0x02: Spawn grid cell Z */
    u8 data_04[0x02];       /* 0x04..0x05: Reserved start info bytes */
    s16 type_id;            /* 0x06: Vehicle archetype index (0 = empty/player slot) */
    s16 yaw;                /* 0x08: Spawn orientation yaw */
    s16 fuel_pct;           /* 0x0A: Fuel percentage (1 = force 1, else percent of base) */
    s16 spawn_flags;        /* 0x0C: Bit 0x400 enables patrol setup */
    s16 extra_0E;           /* 0x0E: Value copied to per-slot table gArenaWork_0056 */
    s16 health_pct;         /* 0x10: Health percentage of archetype max_health_3A */
} BhEventVehicleStartInfo;

/* 0x06-byte cleared entry in the 50-element table at gArenaWork_0556. */
typedef struct BhEventTriplet {
    s16 val_00;             /* 0x00: First cleared halfword */
    s16 val_02;             /* 0x02: Second cleared halfword */
    s16 val_04;             /* 0x04: Third cleared halfword */
} BhEventTriplet;

#endif /* AI_ALIEN_HARVESTERS_EVENTS_H */
