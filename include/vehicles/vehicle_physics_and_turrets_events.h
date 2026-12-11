#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_EVENTS_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_EVENTS_H

#include "common.h"

/* Building rotation quadrants (90-degree steps stored in low 2 bits of building flags). */
typedef enum BhVeRotQuadrant {
    BH_VE_ROT_0   = 0,
    BH_VE_ROT_90  = 1,
    BH_VE_ROT_180 = 2,
    BH_VE_ROT_270 = 3
} BhVeRotQuadrant;

/* Table capacities, index bounds, and sentinel values. */
#define BH_VE_BUILDING_COUNT           255
#define BH_VE_BUILDING_LAST_IDX        254
#define BH_VE_BUILDING_TYPE_COUNT      32
#define BH_VE_DOOR_ENTRY_COUNT         32
#define BH_VE_PROP_ENTRY_COUNT         110
#define BH_VE_SPECIAL_ENTRY_COUNT      15
#define BH_VE_EXTRA_TYPE_COUNT         29
#define BH_VE_DOOR_SLOT_COUNT          3
#define BH_VE_RECENT_LIST_COUNT        8
#define BH_VE_ACTOR_COUNT              255
#define BH_VE_GRID_DIM                 256
#define BH_VE_VIEW_WINDOW_TILES        16
#define BH_VE_VIEW_ORIGIN_OFFSET       0x0780
#define BH_VE_TILE_SHIFT               8
#define BH_VE_TILE_CENTER_OFFSET       0x80
#define BH_VE_TILE_MASK_HI             0xFF00
#define BH_VE_TERRAIN_INIT_PARAM       0x0800
#define BH_VE_INDEX_NONE               0xFFU
#define BH_VE_SENTINEL_1000            0x03E8
#define BH_VE_SENTINEL_7FFF            0x7FFF
#define BH_VE_NEG_65536                (-0x10000)
#define BH_VE_DIST_INF                 0x000F423F
#define BH_VE_BSEARCH_INIT_MID         0x7F
#define BH_VE_BSEARCH_INIT_STEP        0x40

/* Era identifiers and era-specific configuration constants. */
#define BH_VE_ERA_1                    1
#define BH_VE_ERA_2                    2
#define BH_VE_ERA_3                    3
#define BH_VE_ERA_4                    4
#define BH_VE_ERA_5                    5
#define BH_VE_ERA1_DOOR_KEY_A          0x40
#define BH_VE_ERA1_DOOR_KEY_B          0x42
#define BH_VE_ERA1_DOOR_KEY_C          0x43
#define BH_VE_ERA1_DOOR_PARAM          (-0x1C)
#define BH_VE_ERA1_SPECIAL_SLOT_IDX    3
#define BH_VE_CUTSCENE_MODE_3          3U

/* Building flags, building-type capability flags, and vehicle/actor bitmasks. */
#define BH_VE_BLD_TYPE_HIDDEN_PAIR     0x1FU
#define BH_VE_BLD_TYPE_LAST_SLOT       31
#define BH_VE_BLD_FLAG_ROT_MASK        3U
#define BH_VE_BLD_FLAG_ACTIVE          0x00001000U
#define BH_VE_BLD_FLAG_BIT15           0x00008000U
#define BH_VE_BLD_FLAG_BIT24           0x01000000U
#define BH_VE_BLD_FLAG_BIT27           0x08000000U
#define BH_VE_BLD_SUBTYPE_LSHIFT       26
#define BH_VE_BLD_SUBTYPE_RSHIFT       28
#define BH_VE_BLD_SUBTYPE_ALL          0x0FU
#define BH_VE_BTYPE_FLAG_COLLIDE       0x04U
#define BH_VE_BTYPE_FLAG_SPECIAL       0x08U
#define BH_VE_BTYPE_DEFAULT_EXTENT     0x80
#define BH_VE_BTYPE_DEFAULT_HP         0x1FU
#define BH_VE_BTYPE_LAST_Z_EXTENT      0x1000
#define BH_VE_VEH_FLAG_SPAWNED         0x8049U
#define BH_VE_ACTOR_MIN_TYPE           3
#define BH_VE_ACTOR_SKIP_TYPE          0x20U
#define BH_VE_ACTOR_FLAG_IGNORE        0x00100000U

/* Fixed-point trig, camera/spawn projection, and initialization tuning constants. */
#define BH_VE_ANGLE_90                 0x4000
#define BH_VE_ANGLE_180                0x8000U
#define BH_VE_ANGLE_NEG_90             (-0x4000)
#define BH_VE_ANGLE_U16_MASK           0xFFFFU
#define BH_VE_DOOR_YAW_SHIFT           14
#define BH_VE_TRIG_SCALE               32768.0
#define BH_VE_DOOR_BOX_MARGIN          0xC8
#define BH_VE_SPAWN_PROJ_ERA3          300.0
#define BH_VE_SPAWN_PROJ_DEFAULT       200.0
#define BH_VE_SPAWN_BACKUP_ERA1        157.0
#define BH_VE_SPAWN_FX_ERA3            0x0258
#define BH_VE_SPAWN_FX_DEFAULT         0x0190
#define BH_VE_CAM_TILT_DEFAULT         0.95f
#define BH_VE_CAM_PITCH_EVENT          (-0.05f)
#define BH_VE_CAM_PITCH_RESET          0.0f
#define BH_VE_INIT_WORK_VAL_691        0x0100
#define BH_VE_INIT_WORK_VAL_673        0x23F6
#define BH_VE_INIT_WORK_VAL_674        0x1E
#define BH_VE_INIT_WORK_VAL_50         0x0400
#define BH_VE_INIT_WORK_VAL_603        0x3E
#define BH_VE_DOOR_RING_CLEAR_MASK     (~7)

/* Union for converting between addresses and pointers without plain casts. */
typedef union BhVeAddrConv {
    uintptr_t addr;
    void *ptr;
} BhVeAddrConv;

/* Union for calling AlienHarvesters_035 with its full 3-argument cutscene ABI. */
typedef union BhVeFnBridge {
    void (*void_fn)(void);
    void (*start_cutscene_fn)(void *callback, u32 mode, s32 flag);
} BhVeFnBridge;

/* 0x08-byte door local-offset descriptor returned by VehiclePhysics_120. */
typedef struct BhVeDoorDef {
    s16 offset_x;           /* 0x00: Local X offset from building center */
    s16 offset_y;           /* 0x02: Local Y offset from building floor */
    s16 offset_z;           /* 0x04: Local Z offset from building center */
    s16 rot_quadrant;       /* 0x06: Door facing quadrant */
} BhVeDoorDef;

/* 0x18-byte building instance entry anchored at gBhState_0015. */
typedef struct BhVeBuilding {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 type_id;             /* 0x06: Resolved building type index */
    u8 data_07;             /* 0x07: Auxiliary building byte */
    u32 flags;              /* 0x08: Building orientation, active, and collision flags */
    u8 data_0C;             /* 0x0C: Auxiliary building byte */
    u8 data_0D;             /* 0x0D: Auxiliary building byte */
    u8 data_0E;             /* 0x0E: Linked index / state byte */
    s8 scale_0F;            /* 0x0F: Height/scale factor */
    u8 data_10;             /* 0x10: Auxiliary building byte */
    s8 zone_11;             /* 0x11: Containing era zone index */
    u8 door_rooms[3];       /* 0x12..0x14: Linked interior room IDs per door slot */
    u8 data_15[3];          /* 0x15..0x17: Trailing building entry bytes */
} BhVeBuilding;

/* 0x20-byte building archetype entry anchored at gArenaWork_0105. */
typedef struct BhVeBuildingType {
    u32 type_id;            /* 0x00: Raw building archetype identifier */
    u8 data_04[0x0C];       /* 0x04..0x0F: Intermediate archetype data */
    s16 half_extent_x;      /* 0x10: Half-extent along X axis */
    s16 half_extent_z;      /* 0x12: Half-extent along Z axis */
    s16 half_extent_y;      /* 0x14: Half-extent along Y axis */
    u8 data_16[2];          /* 0x16..0x17: Intermediate archetype bytes */
    u8 armor_18;            /* 0x18: Armor/destructibility byte */
    u8 max_hp_19;           /* 0x19: Maximum durability / HP */
    u8 flags_1A;            /* 0x1A: Archetype capability flags */
    s8 entry_1B;            /* 0x1B: Index into gGameData_0376 extra-type table (-1 if none) */
    u8 first_prop_1C;       /* 0x1C: First prop index in gBhState_0480 */
    u8 prop_count_1D;       /* 0x1D: Number of attached props */
    u8 data_1E[2];          /* 0x1E..0x1F: Trailing archetype bytes */
} BhVeBuildingType;

/* 0x14-byte door table entry anchored at gBhState_0203..gBhState_0473. */
typedef struct BhVeDoorEntry {
    u8 data_00[0x0C];       /* 0x00..0x0B: Door geometry and placement bytes */
    s32 building_type;      /* 0x0C: Raw building ID resolved to building type index */
    u8 data_10[3];          /* 0x10..0x12: Intermediate door bytes */
    u8 enabled_13;          /* 0x13: Nonzero when door entry is active */
} BhVeDoorEntry;

/* 0x0C-byte building prop entry anchored backwards from gBhState_0480. */
typedef struct BhVePropEntry {
    u32 building_type;      /* 0x00: Raw building ID resolved to building type index */
    u8 data_04[4];          /* 0x04..0x07: Intermediate prop bytes */
    s16 val_08;             /* 0x08: Prop start/compare value */
    s16 val_0A;             /* 0x0A: Prop end/compare value */
} BhVePropEntry;

/* 0x08-byte special building/vehicle spawn entry anchored at gGameData_0374..gGameData_0375. */
typedef struct BhVeSpecialEntry {
    s16 bldg_idx_or_x;      /* 0x00: Tile X before init; resolved building index after init */
    s16 zero_or_z;          /* 0x02: Tile Z before init; cleared to 0 when matched */
    u8 veh_type_04;         /* 0x04: Vehicle archetype ID to spawn */
    u8 veh_slot_05;         /* 0x05: Vehicle slot index in gBhState_0011 */
    u8 era_id;              /* 0x06: Era filter ID */
    u8 data_07;             /* 0x07: Trailing byte */
} BhVeSpecialEntry;

/* 0x14-byte extra building-type table entry anchored at gGameData_0376. */
typedef struct BhVeExtraTypeEntry {
    u32 type_id;            /* 0x00: Building archetype identifier */
    u8 data_04[0x10];       /* 0x04..0x13: Trailing metadata */
} BhVeExtraTypeEntry;

/* 0x10-byte era zone entry inside BhVeEraZoneTable. */
typedef struct BhVeEraZoneEntry {
    u8 data_00[8];          /* 0x00..0x07: Map coordinates, radius, name address */
    s16 val_08;             /* 0x08: Zone building/quota metric */
    s16 val_0A;             /* 0x0A: Initial/saved zone metric copy */
    s16 kill_count_0C;      /* 0x0C: Zone kill counter */
    u8 val_0E;              /* 0x0E: Zone state byte */
    u8 data_0F;             /* 0x0F: Alignment byte */
} BhVeEraZoneEntry;

/* 0x200-byte per-era table of 32 zone entries anchored at gGameData_0364. */
typedef struct BhVeEraZoneTable {
    BhVeEraZoneEntry entries[32];
} BhVeEraZoneTable;

/* 0x50-byte dynamic actor slot anchored at gBhState_0007. */
typedef struct BhVeActorSlot {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 data_06[0x14];       /* 0x06..0x19: Intermediate actor fields */
    u8 type_id;             /* 0x1A: Actor archetype ID */
    u8 data_1B[5];          /* 0x1B..0x1F: Intermediate actor fields */
    u32 flags_20;           /* 0x20: Actor state flags */
    u8 data_24[0x2C];       /* 0x24..0x4F: Trailing actor fields */
} BhVeActorSlot;

/* 0x68-byte actor archetype entry anchored at gArenaWork_0010. */
typedef struct BhVeActorType {
    u8 data_00[0x0C];       /* 0x00..0x0B: Leading archetype fields */
    s16 radius_0C;          /* 0x0C: Collision / activation radius */
    u8 data_0E[0x5A];       /* 0x0E..0x67: Trailing archetype fields */
} BhVeActorType;

/* 0x5C-byte vehicle slot anchored at gBhState_0011. */
typedef struct BhVeVehicleSlot {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw_06;             /* 0x06: Vehicle heading yaw */
    u8 data_08[0x12];       /* 0x08..0x19: Intermediate vehicle fields */
    u8 type_id;             /* 0x1A: Vehicle archetype ID */
    u8 data_1B[5];          /* 0x1B..0x1F: Intermediate vehicle fields */
    u16 flags_20;           /* 0x20: Vehicle status flags */
    u8 data_22[0x3A];       /* 0x22..0x5B: Trailing vehicle fields */
} BhVeVehicleSlot;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0017. */
typedef struct BhVeVehicleType {
    u8 data_00[0x34];       /* 0x00..0x33: Leading vehicle archetype fields */
    s16 half_width_34;      /* 0x34: Door clearance half-width */
    s16 half_length_36;     /* 0x36: Spawn offset / clearance half-length */
    u8 data_38[0x38];       /* 0x38..0x6F: Trailing vehicle archetype fields */
} BhVeVehicleType;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_EVENTS_H */
