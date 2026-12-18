#ifndef WORLD_WORLD_GRID_AND_SECTORS_RENDER_H
#define WORLD_WORLD_GRID_AND_SECTORS_RENDER_H

#include "common.h"

/* Coordinate shift, bitmasks, and sentinel constants for actor tile/clearance checks. */
#define BH_WGR_TILE_SHIFT                   8
#define BH_WGR_BYTE_MASK                    0xFF
#define BH_WGR_HEADING_NONE                 (-1)
#define BH_WGR_ZONE_NONE                    0xFFU
#define BH_WGR_NEIGHBOR_GRID_DIM            3

/* Terrain tile collision bitmasks passed to WorldGrid_082 and TerrainCollision_117. */
#define BH_WGR_TILE_FLAG_SUBMERGED          0x1000U
#define BH_WGR_TILE_FLAG_BLOCKED            0x0800U

/* Era and archetype identifiers tested during vertical clearance checks in WorldGrid_090. */
#define BH_WGR_ERA_SPACE_STATION            3
#define BH_WGR_ACTOR_TYPE_ERA3_A            8U
#define BH_WGR_ACTOR_TYPE_ERA3_B            9U

/* Actor instance flags in BhWgRenderActorSlot.flags_20. */
#define BH_WGR_ACTOR_FLAG_BYPASS_GROUND     0x60100000U

/* Actor archetype capability flags in BhWgRenderActorType.flags_54. */
#define BH_WGR_TYPE_NAV_TIER_MASK           0x00180000U
#define BH_WGR_TYPE_NAV_TIER_SHIFT          19
#define BH_WGR_TYPE_FLAG_GROUND_BYPASS_MASK 0x000000C1U
#define BH_WGR_TYPE_FLAG_CLAMP_WATER        0x20000000U
#define BH_WGR_TYPE_FLAG_HEIGHT_DIFF_EXEMPT 0x80000041U

/* 0x50-byte dynamic actor slot record anchored at gBhState_0007. */
typedef struct BhWgRenderActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Rotation, velocity, and part-link bytes */
    u8 type_id;                 /* 0x1A: Actor archetype index into gArenaWork_0010 */
    u8 data_1B[0x05];           /* 0x1B..0x1F: Zone filter, health, and reset bytes */
    u32 flags_20;               /* 0x20: Actor state and capability bitmask */
    u8 data_24[0x04];           /* 0x24..0x27: Subtype and linked-actor bytes */
    s8 target_tile_x_28;        /* 0x28: Selected neighbor tile X coordinate */
    s8 target_tile_z_29;        /* 0x29: Selected neighbor tile Z coordinate */
    u8 data_2A[0x26];           /* 0x2A..0x4F: Remaining navigation and timer fields */
} BhWgRenderActorSlot;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct BhWgRenderActorType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 clearance_0C;           /* 0x0C: Minimum vertical clearance span */
    u8 data_0E[0x2A];           /* 0x0E..0x37: Intermediate archetype fields */
    s16 height_38;              /* 0x38: Actor vertical height span (gArenaWork_0814) */
    u8 data_3A[0x1A];           /* 0x3A..0x53: Health, part tree, and harvester fields */
    u32 flags_54;               /* 0x54: Archetype capability bitmask (gArenaWork_0038) */
    s16 ground_offset_58;       /* 0x58: Vertical ground offset added to height */
    u8 data_5A[0x0E];           /* 0x5A..0x67: Trailing archetype fields */
} BhWgRenderActorType;

/* 0x10-byte terrain surface tier limit slice anchored at gBhConst_0217 (+0x0C of gBhConst_0216). */
typedef struct BhWgRenderSurfaceLimit {
    s32 tier_limit;             /* 0x00: Maximum allowed actor nav tier on this surface */
    u8 data_04[0x0C];           /* 0x04..0x0F: Stride padding to next surface entry */
} BhWgRenderSurfaceLimit;

/* 0x18-byte building/platform height zone entry anchored at gBhState_0034. */
typedef struct BhWgRenderZoneEntry {
    s16 top_y;                  /* 0x00: Upper platform Y coordinate */
    u8 data_02[0x16];           /* 0x02..0x17: Remaining zone bounds fields */
} BhWgRenderZoneEntry;

/* 6-byte row of the 3x3 neighbor heading lookup table anchored at gGameData_0055. */
typedef struct BhWgRenderHeadingRow {
    s16 headings[BH_WGR_NEIGHBOR_GRID_DIM]; /* 0x00..0x05: Neighbor heading angles */
} BhWgRenderHeadingRow;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_RENDER_H */
