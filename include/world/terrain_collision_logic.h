#ifndef WORLD_TERRAIN_COLLISION_LOGIC_H
#define WORLD_TERRAIN_COLLISION_LOGIC_H

#include "common.h"

/* Wave trigger deletion and template filtering constants (TerrainCollision_097). */
#define BH_LOGIC_TRIGGER_INACTIVE         0U
#define BH_LOGIC_WAVE_SPECIAL_ACTOR_TYPE  0x18U
#define BH_LOGIC_WAVE_TEMPLATE_SLOTS      12

/* Terrain tile grid and steep-slope bitmask constants (TerrainCollision_100..102). */
#define BH_LOGIC_TILE_GRID_DIM            256
#define BH_LOGIC_TILE_GRID_HALF           128
#define BH_LOGIC_TILE_HEIGHT_MASK         0x3FU
#define BH_LOGIC_STEEP_HEIGHT_DIFF_MIN    10
#define BH_LOGIC_STEEP_MASK_ROW_BYTES     32
#define BH_LOGIC_STEEP_MASK_ROW_SHIFT     5
#define BH_LOGIC_STEEP_MASK_BYTE_SHIFT    3
#define BH_LOGIC_STEEP_MASK_BIT_MASK      7

/* Shield-wall containment, push-out yaw angles, and stage bounds constants (TerrainCollision_103..107). */
#define BH_LOGIC_ENGINE_STATE_BYPASS      2
#define BH_LOGIC_STAGES_PER_ERA           6
#define BH_LOGIC_CUTOUT_BOX_COUNT         2
#define BH_LOGIC_SHIELD_BOX_COUNT         3
#define BH_LOGIC_STAGE_NOT_FOUND          0xFF
#define BH_LOGIC_STAGE_INDEX_MASK         0xFF
#define BH_LOGIC_WALL_HIT_NONE            0
#define BH_LOGIC_WALL_HIT_OUTER           1
#define BH_LOGIC_WALL_HIT_CUTOUT_BASE     2

#define BH_LOGIC_YAW_POS_Z                0
#define BH_LOGIC_YAW_POS_X                0x4000
#define BH_LOGIC_YAW_NEG_X                (-0x4000)
#define BH_LOGIC_YAW_NEG_Z                (-32768)

#define BH_LOGIC_CLIP_AXIS_Z              0U
#define BH_LOGIC_CLIP_AXIS_X              1U
#define BH_LOGIC_CLIP_INSIDE_CUTOUT       0xFFU

/* 64x64 fog/radar sector visibility constants (TerrainCollision_108). */
#define BH_LOGIC_SECTOR_WORLD_SHIFT       10
#define BH_LOGIC_SECTOR_GRID_BIAS         32
#define BH_LOGIC_SECTOR_ROW_SHIFT         6
#define BH_LOGIC_SECTOR_REVEAL_MASK       0xF0U

/* Union converting between 32-bit guest addresses, pointers, callbacks, and raw f32 bits without casts. */
typedef union BhLogicAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*trigger_fn)(void *);
    f32 f32_val;
    u32 u32_val;
} BhLogicAddrConv;

/* 0x10-byte level trigger entry in gArenaWork_0094. */
typedef struct BhLogicTriggerEntry {
    u8 kind;                    /* 0x00: Trigger type (0 = inactive) */
    s8 tile_x;                  /* 0x01: Coarse grid X coordinate */
    s8 tile_z;                  /* 0x02: Coarse grid Z coordinate */
    u8 radius;                  /* 0x03: Trigger half-extent in tiles */
    u32 timer_tick;             /* 0x04: Expiration tick */
    u8 target_id;               /* 0x08: Target entity/building/area index */
    u8 wave_idx;                /* 0x09: Wave slot index into gArenaWork_0096 */
    u8 data_0A[2];              /* 0x0A..0x0B: Reserved trigger bytes */
    u32 callback_addr;          /* 0x0C: 32-bit guest callback address */
} BhLogicTriggerEntry;

/* 0x14-byte level wave record in gArenaWork_0096. */
typedef struct BhLogicWaveSlot {
    s8 wave_type;               /* 0x00: Index into 0x60-byte wave template table gBhConst_0211 */
    u8 data_01;                 /* 0x01: Reserved wave header byte */
    s16 pos_x;                  /* 0x02: Anchor world X coordinate */
    s16 pos_z;                  /* 0x04: Anchor world Z coordinate */
    u8 data_06[12];             /* 0x06..0x11: Wave spawn parameters and active counters */
    u8 area_id;                 /* 0x12: Containing stage/area index (0..5 or 0xFF) */
    s8 slot_13;                 /* 0x13: Auxiliary wave state byte */
} BhLogicWaveSlot;

/* 0x08-byte spawn descriptor inside a 0x60-byte wave template entry. */
typedef struct BhLogicWaveSpawnDesc {
    s16 offset_x;               /* 0x00: Spawn X offset relative to wave anchor */
    s16 offset_z;               /* 0x02: Spawn Z offset relative to wave anchor */
    s16 yaw;                    /* 0x04: Initial facing angle */
    u8 actor_type;              /* 0x06: Actor archetype ID (0 ends list; 0x18 skips area deletion) */
    u8 data_07;                 /* 0x07: Trailing descriptor byte */
} BhLogicWaveSpawnDesc;

/* 0x60-byte wave template entry in gBhConst_0211 (12 spawn descriptors). */
typedef struct BhLogicWaveTemplate {
    BhLogicWaveSpawnDesc spawns[BH_LOGIC_WAVE_TEMPLATE_SLOTS]; /* 0x00..0x5F: Spawn list */
} BhLogicWaveTemplate;

/* 0x08-byte 2D axis-aligned bounding box in world coordinates. */
typedef struct BhLogicShieldBox {
    s16 min_x;                  /* 0x00: Minimum world X coordinate */
    s16 min_z;                  /* 0x02: Minimum world Z coordinate */
    s16 max_x;                  /* 0x04: Maximum world X coordinate */
    s16 max_z;                  /* 0x06: Maximum world Z coordinate */
} BhLogicShieldBox;

/* 0x18-byte stage bounding descriptor: outer arena wall box + 2 inner cutout boxes. */
typedef struct BhLogicStageBounds {
    BhLogicShieldBox boxes[BH_LOGIC_SHIELD_BOX_COUNT]; /* 0x00..0x17: [0] outer, [1..2] cutouts */
} BhLogicStageBounds;

/* 0x90-byte per-era table of 6 stage bounds descriptors at gGameData_0370. */
typedef struct BhLogicEraStageTable {
    BhLogicStageBounds stages[BH_LOGIC_STAGES_PER_ERA]; /* 0x00..0x8F: Per-stage shield bounds */
} BhLogicEraStageTable;

#endif /* WORLD_TERRAIN_COLLISION_LOGIC_H */
