#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_HANDLERS_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_HANDLERS_H

#include "common.h"

/* Vehicle OBB collision cache, ray-vs-OBB / circle-vs-OBB intersection, and obstacle pushback constants. */

#define BH_VEHPT_CORNER_COUNT           4
#define BH_VEHPT_TRIG_SCALE             32768.0
#define BH_VEHPT_RADIAL_HULL_CLASS      1U
#define BH_VEHPT_SHIELD_QUERY_KIND      2
#define BH_VEHPT_DEFAULT_RADIUS         14.0f
#define BH_VEHPT_RADIUS_SCALE           1.2
#define BH_VEHPT_ANGLE_TOLERANCE        0x64
#define BH_VEHPT_ANGLE_90               0x4000
#define BH_VEHPT_ANGLE_180              0x8000
#define BH_VEHPT_MIN_SLOPE_SPAN         5.0f
#define BH_VEHPT_INVALID_COORD          (-0x7FFF)
#define BH_VEHPT_COORD_MAX              32767.0
#define BH_VEHPT_COORD_MIN              (-32768.0)
#define BH_VEHPT_MAX_DIST_SQ_SENTINEL   0x7FFFFFFF
#define BH_VEHPT_TILE_SHIFT             8
#define BH_VEHPT_TILE_CENTER_OFFSET     0x80
#define BH_VEHPT_BUILDING_RADIUS        0x12
#define BH_VEHPT_VEHICLE_RADIUS_DIV     12
#define BH_VEHPT_PUSH_SCALE             0.0625
#define BH_VEHPT_RAY_BROADPHASE_MARGIN  0x200
#define BH_VEHPT_AXIS_MIN_LEN           1.0

/* Cached OBB collision test modes stored in gArenaWork_0660 / gArenaWork_0661. */
typedef enum BhVehPtObbMode {
    BH_VEHPT_OBB_MODE_SWAP_AXES    = 0,
    BH_VEHPT_OBB_MODE_AXIS_ALIGNED = 1,
    BH_VEHPT_OBB_MODE_CIRCLE       = 2,
    BH_VEHPT_OBB_MODE_ROTATED      = 3
} BhVehPtObbMode;

/* Obstacle entry kinds in gArenaWork_0339 checked by VehiclePhysics_081. */
typedef enum BhVehPtObstacleKind {
    BH_VEHPT_OBS_BUILDING_OR_VEHICLE = 1,
    BH_VEHPT_OBS_VEHICLE_ONLY        = 2
} BhVehPtObstacleKind;

/* Union for converting between 32-bit guest virtual addresses / integer ABI slots and host pointers without plain casts. */
typedef union BhVehPtAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhVehPtAddrConv;

/* 0x5C-byte active vehicle/entity slot in gBhState_0011. */
typedef struct BhVehPtEntity {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw;                /* 0x06: Facing yaw angle */
    u8 data_08[0x12];       /* 0x08..0x19: Rotation, velocity, and status fields */
    u8 type_id;             /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 data_1B[0x31];       /* 0x1B..0x4B: Intermediate runtime state */
    f32 world_x;            /* 0x4C: World X coordinate (float) */
    f32 world_y;            /* 0x50: World Y coordinate (float) */
    f32 world_z;            /* 0x54: World Z coordinate (float) */
    f32 forward_speed;      /* 0x58: Forward speed magnitude */
} BhVehPtEntity;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhVehPtVehicleType {
    u8 data_00[0x0C];       /* 0x00..0x0B: Leading archetype fields */
    s16 radius_0C;          /* 0x0C: Bounding radius */
    u8 data_0E[0x08];       /* 0x0E..0x15: Intermediate archetype fields */
    u8 hull_class_16;       /* 0x16: Hull collision class (1 = radial/axis-aligned) */
    u8 data_17[0x1D];       /* 0x17..0x33: Intermediate archetype fields */
    s16 wheelbase_34;       /* 0x34: Longitudinal wheelbase span */
    s16 half_width_36;      /* 0x36: Lateral half-width span */
    u8 data_38[0x38];       /* 0x38..0x6F: Trailing archetype fields */
} BhVehPtVehicleType;

/* 0x68-byte actor/enemy archetype entry in gArenaWork_0010. */
typedef struct BhVehPtActorType {
    u8 data_00[0x08];       /* 0x00..0x07: Leading archetype fields */
    s32 radius_sq_08;       /* 0x08: Squared horizontal collision radius */
    s16 extent_0C;          /* 0x0C: Probe extent radius */
    u8 data_0E[0x5A];       /* 0x0E..0x67: Remaining archetype fields */
} BhVehPtActorType;

/* 0x18-byte building/prop tile entry in gBhState_0015. */
typedef struct BhVehPtBuilding {
    s16 tile_x;             /* 0x00: Grid tile X index */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 tile_z;             /* 0x04: Grid tile Z index */
    u8 data_06[0x12];       /* 0x06..0x17: Remaining building entry fields */
} BhVehPtBuilding;

/* 0x03-byte active obstacle entry in gArenaWork_0339. */
typedef struct BhVehPtObstacleRef {
    u8 slot_idx;            /* 0x00: Entity/building slot index */
    u8 kind;                /* 0x01: Obstacle check kind (BhVehPtObstacleKind) */
    u8 data_02;             /* 0x02: Trailing metadata byte */
} BhVehPtObstacleRef;

/* Descriptor binding pointers to either the primary or secondary OBB collision cache globals. */
typedef struct BhVehPtObbCache {
    u32 *entity_addr;       /* Pointer to cached entity guest address global */
    u32 *archetype_addr;    /* Pointer to cached vehicle archetype guest address global */
    s32 *mode;              /* Pointer to cached BhVehPtObbMode global */
    f32 *slope_z;           /* Pointer to rotated OBB Z-band slope */
    f32 *slope_x;           /* Pointer to rotated OBB X-band slope */
    f32 *band_w;            /* Pointer to rotated OBB half-width Z-intercept */
    f32 *band_l;            /* Pointer to rotated OBB half-length Z-intercept */
    f32 *half_x_x;          /* Pointer to local half-width X vector X component */
    f32 *half_x_z;          /* Pointer to local half-width X vector Z component */
    f32 *half_z_x;          /* Pointer to local half-length Z vector X component */
    f32 *half_z_z;          /* Pointer to local half-length Z vector Z component */
    f32 *radius_sq;         /* Pointer to squared radial collision bound */
    f32 *corners_x;         /* Pointer to 4-element corner X offset array */
    f32 *corners_z;         /* Pointer to 4-element corner Z offset array */
} BhVehPtObbCache;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_HANDLERS_H */
