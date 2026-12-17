#ifndef WORLD_WORLD_GRID_AND_SECTORS_HELPERS_H
#define WORLD_WORLD_GRID_AND_SECTORS_HELPERS_H

#include "common.h"

/* Fixed-point trig, prop falling probe, and slope computation constants for WorldGrid_013. */
#define BH_GRID_TRIG_SCALE              32768.0
#define BH_GRID_PROBE_DIST_D            100.0
#define BH_GRID_PROBE_DIST_F            100.0f
#define BH_GRID_ANGLE_QUARTER_TURN      0x4000
#define BH_GRID_TERRAIN_Y_SHIFT         8
#define BH_GRID_PROP_ANIM_FALL_KIND     3

/* Actor pool capacities, sentinels, and era/type identifiers. */
#define BH_GRID_ACTOR_POOL_LIMIT        0xFFU
#define BH_GRID_ACTOR_PAIR_RESERVE      0xFEU
#define BH_GRID_ACTOR_INVALID           0xFFU
#define BH_GRID_ZONE_NONE               0xFFU
#define BH_GRID_SLOT_NONE               0xFFU
#define BH_GRID_WAVE_NONE               0xFFU
#define BH_GRID_SURFACE_NONE            0xFFU
#define BH_GRID_LINKED_DEFAULT_HEALTH   0x32
#define BH_GRID_PART_POOL_CAPACITY      0x78
#define BH_GRID_PART_NONE               (-1)
#define BH_GRID_HARVESTER_NONE          (-1)

#define BH_GRID_ERA_SPACE_STATION       3
#define BH_GRID_ERA_JAVA                4
#define BH_GRID_ERA_COMET               5

#define BH_GRID_GAME_SUBSTATE_PAUSE     2U

#define BH_GRID_ACTOR_TYPE_PLAYER       1U
#define BH_GRID_ACTOR_TYPE_MIN_WAVE     3U
#define BH_GRID_ACTOR_TYPE_ERA4_EXEMPT  7U
#define BH_GRID_ACTOR_TYPE_ERA3_A       8U
#define BH_GRID_ACTOR_TYPE_ERA3_B       9U
#define BH_GRID_ACTOR_TYPE_WALKER_D     0x0DU
#define BH_GRID_ACTOR_TYPE_NPC_12       0x12U
#define BH_GRID_ACTOR_TYPE_SPAWN_20     0x14U
#define BH_GRID_ACTOR_TYPE_PAIR_A       0x19U
#define BH_GRID_ACTOR_TYPE_PAIR_B       0x1BU
#define BH_GRID_ACTOR_TYPE_SPECIAL_20   0x20U

/* Actor subtypes and linked-timer presets used in WorldGrid_018, 022, and 023. */
#define BH_GRID_SUBTYPE_1               1U
#define BH_GRID_SUBTYPE_RANGE_LO        5U
#define BH_GRID_SUBTYPE_RANGE_HI        0x0FU
#define BH_GRID_SUBTYPE_NPC_SKIP_Y      5U
#define BH_GRID_SUBTYPE_ALT_A           0x0FU
#define BH_GRID_SUBTYPE_ALT_B           0x10U
#define BH_GRID_SUBTYPE_ALT_C           0x13U
#define BH_GRID_SUBTYPE_ALT_D           0x1DU
#define BH_GRID_TIMER_PRESET_DEFAULT    0x40
#define BH_GRID_TIMER_PRESET_LONG       0xA0

/* Debris burst lookup table bounds and nibble extraction masks for WorldGrid_017. */
#define BH_GRID_DEBRIS_GROUP_MAX        0x19
#define BH_GRID_DEBRIS_NIBBLE_COUNT     4
#define BH_GRID_DEBRIS_NIBBLE_SHIFT     4
#define BH_GRID_DEBRIS_NIBBLE_MASK      0x0FU

/* Actor instance flags in BhGridActorSlot.flags_20. */
#define BH_GRID_ACTOR_FLAG_HARVESTER_ID_MASK 0x00000007U
#define BH_GRID_ACTOR_FLAG_TYPE_BIT_8        0x00000100U
#define BH_GRID_ACTOR_FLAG_SPAWN_PAIR_MASK   0x00000600U
#define BH_GRID_ACTOR_FLAG_SPAWN_BIT_9       0x00000200U
#define BH_GRID_ACTOR_FLAG_LOCKED_1000       0x00001000U
#define BH_GRID_ACTOR_FLAG_TYPE_BIT_18       0x00040000U
#define BH_GRID_ACTOR_FLAG_WALKER_ACTIVE     0x00080000U
#define BH_GRID_ACTOR_FLAG_DEBRIS_ON_FREE    0x00100000U
#define BH_GRID_ACTOR_FLAG_NO_DEBRIS         0x00200000U
#define BH_GRID_ACTOR_FLAG_TYPE_BIT_22       0x00400000U
#define BH_GRID_ACTOR_FLAG_SKIP_GROUND       0x01000000U
#define BH_GRID_ACTOR_FLAG_TYPE_BIT_27       0x08000000U

/* Actor archetype capability flags in BhGridActorType.flags_54. */
#define BH_GRID_TYPE_FLAG_GROUND_CLAMP   0x00000001U
#define BH_GRID_TYPE_FLAG_SURFACE_DROP   0x00000010U
#define BH_GRID_TYPE_FLAG_NO_RAISE_Y     0x00000040U
#define BH_GRID_TYPE_FLAG_WATER_CLAMP    0x00000080U
#define BH_GRID_TYPE_FLAG_INIT_FLAG_A    0x00000400U
#define BH_GRID_TYPE_FLAG_SNAP_LOCK      0x00000800U
#define BH_GRID_TYPE_FLAG_INIT_FLAG_B    0x00002000U
#define BH_GRID_TYPE_FLAG_INIT_FLAG_C    0x00800000U
#define BH_GRID_TYPE_FLAG_SURFACE_SNAP   0x80000000U

#define BH_GRID_SURFACE_DROP_MARGIN      0x32

/* Nibble positions within each 2-byte BhGridDebrisPack entry in WorldGrid_017. */
typedef enum BhGridDebrisNibbleSlot {
    BH_GRID_DEBRIS_NIBBLE_0 = 0,
    BH_GRID_DEBRIS_NIBBLE_1 = 1,
    BH_GRID_DEBRIS_NIBBLE_2 = 2,
    BH_GRID_DEBRIS_NIBBLE_3 = 3
} BhGridDebrisNibbleSlot;

/* Typed function-pointer bridge for WorldGrid_056 whose binary ABI takes a single u8 actor index. */
typedef void (*BhGridActorUpdateFn)(u8 actor_idx);

/* Union for converting 32-bit guest virtual addresses into host pointers without casts. */
typedef union BhGridAddrConv {
    uintptr_t addr;
    void *ptr;
} BhGridAddrConv;

/* 16-byte vertex record embedded in BhGridPropSlot.vtx[4]. */
typedef struct BhGridPropVtx {
    s16 x;                      /* 0x00: World/local X coordinate */
    s16 y;                      /* 0x02: World/local Y coordinate */
    s16 z;                      /* 0x04: World/local Z coordinate */
    s16 flag;                   /* 0x06: Vertex flag */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Red shade */
    u8 g;                       /* 0x0D: Green shade */
    u8 b;                       /* 0x0E: Blue shade */
    u8 a;                       /* 0x0F: Alpha shade */
} BhGridPropVtx;

/* 0x50-byte prop pool slot stored in gArenaWork_0851. */
typedef struct BhGridPropSlot {
    s8 type_id;                 /* 0x00: Prop archetype ID */
    s8 cell_idx;                /* 0x01: 4x4 sub-cell index within sector */
    s8 sector_slot;             /* 0x02: Active 5x5 sector slot, or -1 if free */
    s8 sub_idx;                 /* 0x03: Sub-prop index within cell */
    s16 pos_x;                  /* 0x04: World X coordinate */
    s16 pos_z;                  /* 0x06: World Z coordinate */
    u32 gfx_addr;               /* 0x08: Segmented display list or texture address */
    u32 slot_0C;                /* 0x0C: Trailing header word */
    BhGridPropVtx vtx[4];       /* 0x10..0x4F: Quad vertices (vtx[1] at 0x20, vtx[3] at 0x40) */
} BhGridPropSlot;

/* 0x50-byte dynamic actor slot entry in gBhState_0007 and template gGameData_0044. */
typedef struct BhGridActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    s32 slot_08;                /* 0x08: Cleared word on linked-actor reset */
    s16 root_part_idx;          /* 0x0C: Root index in gArenaWork_0002 part pool, or -1 */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 pitch_10;               /* 0x10: Vertical velocity / pitch offset */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    s32 slot_14;                /* 0x14: Cleared word on linked-actor reset */
    u8 data_18[2];              /* 0x18..0x19: Target / aux bytes */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010, or 0 if free */
    u8 era_zone_1B;             /* 0x1B: Active era zone filter, or 0xFF */
    s16 health;                 /* 0x1C: Current hit points */
    u8 slot_1E;                 /* 0x1E: Linked reset byte set to 0xFF */
    u8 data_1F;                 /* 0x1F: Padding/aux byte */
    u32 flags_20;               /* 0x20: Actor status bitmask */
    u8 subtype_24;              /* 0x24: Subtype or behavior mode */
    u8 linked_idx_25;           /* 0x25: Linked child/partner actor slot index */
    u8 data_26[0x18];           /* 0x26..0x3D: Navigation and state fields */
    u8 wave_idx_3E;             /* 0x3E: Spawn wave index in gArenaWork_0096, or 0xFF */
    u8 data_3F[9];              /* 0x3F..0x47: Knockback and state bytes */
    s16 timer_48;               /* 0x48: Subtype preset / walker phase timer */
    s16 slot_4A;                /* 0x4A: Trailing state halfword */
    s32 slot_4C;                /* 0x4C: Trailing state word */
} BhGridActorSlot;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct BhGridActorType {
    u8 data_00[0x3A];           /* 0x00..0x39: Model, collision, and score fields */
    u16 initial_health_3A;      /* 0x3A: Default starting health assigned on spawn */
    u8 data_3C[8];              /* 0x3C..0x43: Intermediate archetype fields */
    u32 part_tree_addr_44;      /* 0x44: Guest pointer to articulated part template tree */
    u8 data_48[8];              /* 0x48..0x4F: Intermediate archetype fields */
    s8 harvester_slot_50;       /* 0x50: Harvester attachment slot ID, or -1 if none */
    u8 data_51[3];              /* 0x51..0x53: Trailing alignment bytes */
    u32 flags_54;               /* 0x54: Archetype capability and placement bitmask */
    s16 ground_offset_58;       /* 0x58: Vertical ground offset added to terrain height */
    u8 data_5A[6];              /* 0x5A..0x5F: Intermediate archetype fields */
    u8 debris_group_60;         /* 0x60: Debris burst group index passed to WorldGrid_017 */
    u8 data_61[7];              /* 0x61..0x67: Trailing archetype fields */
} BhGridActorType;

/* 0x14-byte level wave descriptor anchored at gArenaWork_0096. */
typedef struct BhGridWaveEntry {
    u8 data_00[0x10];           /* 0x00..0x0F: Wave spawn coordinates and gating */
    u8 remaining_10;            /* 0x10: Remaining alive actors belonging to this wave */
    u8 data_11[3];              /* 0x11..0x13: Trailing wave flags */
} BhGridWaveEntry;

/* 2-byte packed 4-nibble debris burst descriptor in gGameData_0043. */
typedef struct BhGridDebrisPack {
    u8 pair_0;                  /* 0x00: Nibbles 0 (hi) and 1 (lo) */
    u8 pair_1;                  /* 0x01: Nibbles 2 (hi) and 3 (lo) */
} BhGridDebrisPack;

/* 0x10-byte articulated part node in gArenaWork_0002 and part template trees. */
typedef struct BhGridPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    s16 rot_x;                  /* 0x06: Local X rotation */
    s16 rot_y;                  /* 0x08: Local Y rotation */
    s16 rot_z;                  /* 0x0A: Local Z rotation */
    s8 child_idx;               /* 0x0C: First child part index, or -1 */
    s8 sibling_idx;             /* 0x0D: Next sibling part index, or -1 */
    s16 anim_active_0E;         /* 0x0E: Active animation flag */
} BhGridPartNode;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_HELPERS_H */
