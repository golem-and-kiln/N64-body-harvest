#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_PASS_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_PASS_H

#include "common.h"

/* Building bounding-box queries, era zone occupancy/state tracking, and actor patrol assignment. */

/* World building pool and era zone table capacities. */
#define BH_VPT_BUILDING_SLOTS        255
#define BH_VPT_ERA_ZONE_COUNT        32
#define BH_VPT_BBOX_CORNER_COUNT     4
#define BH_VPT_CORNER_DIST_SHIFT     2
#define BH_VPT_RADIUS_SQ_SHIFT       4
#define BH_VPT_TILE_TO_WORLD_SHIFT   8
#define BH_VPT_INDEX_NONE            (-1)

/* Building instance flags (flags). */
#define BH_VPT_BLD_FLAG_ROT_SWAP_XZ  0x00000001U
#define BH_VPT_BLD_FLAG_ZONE_MARKED  0x00020000U

/* Dynamic actor state/route flags and timer constants. */
#define BH_VPT_ACTOR_KIND_EVENT      1U
#define BH_VPT_ACTOR_FLAG_KILL_TRACK 0x00100000U
#define BH_VPT_ACTOR_STATE_CLEAR     0x000041E0U
#define BH_VPT_ACTOR_STATE_SET       0x00000080U
#define BH_VPT_ACTOR_ROUTE_CLEAR     0x000001E0U
#define BH_VPT_ACTOR_ROUTE_SET       0x00001100U
#define BH_VPT_ACTOR_TIMER_RESET     0xA0

/* Variadic building-list limit and deterministic coordinate hash constants. */
#define BH_VPT_MAX_PATROL_BUILDINGS  16
#define BH_VPT_HASH_MULT_A           0x4BAD
#define BH_VPT_HASH_MULT_B           0x0D
#define BH_VPT_HASH_MODULUS          6500

/* 2D integer corner point for building proximity checks. */
typedef struct BhVptPoint2i {
    s32 x;
    s32 z;
} BhVptPoint2i;

/* Union for pointer alignment arithmetic without plain pointer casts. */
typedef union BhVptAddrConv {
    uintptr_t addr;
    void *ptr;
    const s32 *s32_ptr;
} BhVptAddrConv;

/* Cursor for stepping through stacked s32 arguments in VehiclePhysics_167. */
typedef struct BhVptVaCursor {
    void *ptr;
} BhVptVaCursor;

/* 0x18-byte building instance entry anchored at gBhState_0015. */
typedef struct BhVptBuilding {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 type_id;             /* 0x06: Building archetype index into gArenaWork_0105 */
    u8 occupant_count;      /* 0x07: Assigned occupant/human count */
    u32 flags;              /* 0x08: Rotation quadrant and active/state flags */
    u8 anim_timer;          /* 0x0C: Collapse/damage animation timer */
    u8 scale_0D;            /* 0x0D: Radar/marker scale parameter */
    u8 zone_state_0E;       /* 0x0E: Zone-wide building state byte */
    s8 health;              /* 0x0F: Current structural health */
    s8 prev_health;         /* 0x10: Previous frame structural health */
    s8 zone_id;             /* 0x11: Containing era zone index, or -1 */
    u8 part_states[6];      /* 0x12..0x17: Per-attachment state bytes */
} BhVptBuilding;

/* 0x20-byte building archetype entry anchored at gArenaWork_0105. */
typedef struct BhVptBuildingType {
    u32 model_dl;           /* 0x00: Intact segmented display list */
    u32 destroyed_dl;       /* 0x04: Destroyed segmented display list */
    u8 data_08[0x08];       /* 0x08..0x0F: Intermediate archetype metadata */
    s16 half_width;         /* 0x10: Local X half-extent */
    s16 half_depth;         /* 0x12: Local Z half-extent */
    s16 height;             /* 0x14: Vertical height */
    u8 data_16[0x0A];       /* 0x16..0x1F: Trailing archetype metadata */
} BhVptBuildingType;

/* 0x10-byte era zone entry inside BhVptEraZoneTable. */
typedef struct BhVptEraZoneEntry {
    s8 center_x;            /* 0x00: Zone center X in 256-unit tiles */
    s8 center_z;            /* 0x01: Zone center Z in 256-unit tiles */
    s8 half_extent;         /* 0x02: Zone half-extent in 256-unit tiles */
    s8 inactive_03;         /* 0x03: Zero when zone bounds check is enabled */
    u8 data_04[0x04];       /* 0x04..0x07: Remaining zone header bytes */
    s16 val_08;             /* 0x08: Initial zone building occupant total */
    s16 occupant_count_0A;  /* 0x0A: Active occupant count in this zone */
    s16 kill_count_0C;      /* 0x0C: Tracked kill/spawn counter in this zone */
    u8 state_0E;            /* 0x0E: Zone state byte */
    u8 slot_0F;             /* 0x0F: Alignment byte */
} BhVptEraZoneEntry;

/* 0x200-byte per-era table of 32 zone entries anchored at gGameData_0364. */
typedef struct BhVptEraZoneTable {
    BhVptEraZoneEntry entries[BH_VPT_ERA_ZONE_COUNT];
} BhVptEraZoneTable;

/* 0x50-byte dynamic actor slot anchored at gBhState_0007. */
typedef struct BhVptActorSlot {
    u8 data_00[0x12];       /* 0x00..0x11: Transform and motion fields */
    s16 timer_12;           /* 0x12: AI / patrol timer */
    s16 target_x_14;        /* 0x14: Target doorway world X coordinate */
    s16 target_y_16;        /* 0x16: Target doorway world Y coordinate */
    s16 target_z_18;        /* 0x18: Target doorway world Z coordinate */
    u8 data_1A[0x06];       /* 0x1A..0x1F: Intermediate actor fields */
    u32 flags_20;           /* 0x20: Actor state and behavior flags */
    u8 kind_24;             /* 0x24: Actor subtype (1 skips zone quota decrement) */
    u8 data_25[0x13];       /* 0x25..0x37: Intermediate actor fields */
    s16 active_38;          /* 0x38: Assigned building index or state sentinel */
    u8 data_3A[0x03];       /* 0x3A..0x3C: Intermediate actor bytes */
    s8 zone_3D;             /* 0x3D: Assigned era zone index, or -1 */
    u8 data_3E[0x12];       /* 0x3E..0x4F: Trailing actor fields */
} BhVptActorSlot;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_PASS_H */
