#ifndef WORLD_TERRAIN_COLLISION_RENDER_H
#define WORLD_TERRAIN_COLLISION_RENDER_H

#include "common.h"

/* Era IDs and game state values referenced by boss spawn and defeat sequences. */
#define BH_BOSS_ERA_GREECE             1
#define BH_BOSS_ERA_COMET              5
#define BH_BOSS_GAME_STATE_WARP_OUT    0x0A
#define BH_BOSS_FLAG_SKIP_CUTSCENE     0x10U
#define BH_BOSS_ERA_SWITCH_OP          0x14
#define BH_BOSS_ASSET_BANK_SHARED      6U

/* Boss spawn table bounds, slot sentinels, and component bitmask constants. */
#define BH_BOSS_SLOT_INVALID           0xFFU
#define BH_BOSS_PART_COUNT             5
#define BH_BOSS_LINK_SLOT_COUNT        4
#define BH_BOSS_PART_FLAG_SHIFT        0x0B
#define BH_BOSS_YAW_DEFAULT            0x4000
#define BH_BOSS_TILE_SHIFT             8
#define BH_BOSS_TILE_CENTER_BIAS       0x80

/* Shockwave ring, fade timing, and render transition constants. */
#define BH_BOSS_RING_RADIUS_WARP       (-0x64)
#define BH_BOSS_RING_COLOR_R           0xA0U
#define BH_BOSS_RING_COLOR_G           0xFFU
#define BH_BOSS_RING_COLOR_B           0U
#define BH_BOSS_RING_MODE_SHRINK       1U
#define BH_BOSS_RING_MODE_EXPAND       0U
#define BH_BOSS_RENDER_PARAM_SHORT     0x50
#define BH_BOSS_RENDER_PARAM_LONG      0x96
#define BH_BOSS_RENDER_MODE_ALT        1
#define BH_BOSS_RENDER_MODE_DEFAULT    2
#define BH_BOSS_DELAY_SPAWN            0x12
#define BH_BOSS_DELAY_RING_FADEOUT     0x20
#define BH_BOSS_DELAY_RING_STOP        0x23
#define BH_BOSS_DELAY_POST_SFX         0x3C
#define BH_BOSS_DELAY_WARP_START       0x50
#define BH_BOSS_DELAY_RING_START       0xC8
#define BH_BOSS_DELAY_DEFEAT_OTHER     0x10E
#define BH_BOSS_DELAY_DEFEAT_ERA1      0x172

/* Trigger event types and wave pruning selectors. */
#define BH_BOSS_TRIGGER_KIND_NONE      0U
#define BH_BOSS_TRIGGER_KIND_TIMER     2U
#define BH_BOSS_TRIGGER_KIND_DEACT     3U
#define BH_BOSS_WAVE_TYPE_PRUNE        0x1F

/* Callback signatures for player unmount and trigger events. */
typedef void (*BhBossUnmountFn)(void *player_stats, s32 mode);
typedef void (*BhBossTriggerArgCbFn)(s32 arg);
typedef void (*BhBossTriggerPtrCbFn)(void *trigger);

/* Union converting between 32-bit guest addresses, host pointers, and callbacks without casts. */
typedef union BhBossAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*void_fn)(void);
    BhBossUnmountFn unmount_fn;
    BhBossTriggerArgCbFn arg_cb;
    BhBossTriggerPtrCbFn ptr_cb;
} BhBossAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhBossActor {
    s16 pos_x;                 /* 0x00: World X coordinate */
    s16 pos_y;                 /* 0x02: World Y coordinate */
    s16 pos_z;                 /* 0x04: World Z coordinate */
    s16 yaw;                   /* 0x06: Facing yaw angle */
    u8 data_08[6];             /* 0x08..0x0D: Orientation and part link bytes */
    s16 move_yaw;              /* 0x0E: Movement yaw angle */
    u8 data_10[0x0B];          /* 0x10..0x1A: Velocity and archetype bytes */
    u8 terrain_type_1B;        /* 0x1B: Ground surface type from TerrainCollision_106 */
    u8 data_1C[4];             /* 0x1C..0x1F: Health and sub-state halfwords */
    u32 flags;                 /* 0x20: Actor state and destroyed-part bitmask */
    u8 phase_24;               /* 0x24: Current behavior phase byte */
    u8 partner_idx;            /* 0x25: Linked parent or link-table actor slot index */
    u8 data_26[6];             /* 0x26..0x2B: Auxiliary state bytes */
    s16 timer_2C;              /* 0x2C: Phase countdown timer */
    u8 data_2E[0x22];          /* 0x2E..0x4F: Trailing actor fields */
} BhBossActor;

/* 0x50-byte link-table actor view in gBhState_0007 storing boss sub-part slot indices. */
typedef struct BhBossLinkActor {
    u8 links[BH_BOSS_LINK_SLOT_COUNT]; /* 0x00..0x03: Linked boss component actor indices */
    u8 data_04[0x20];          /* 0x04..0x23: Intermediate actor bytes */
    s16 spawn_x_24;            /* 0x24: Boss spawn world X coordinate */
    s16 spawn_z_26;            /* 0x26: Boss spawn world Z coordinate */
    u8 data_28[0x28];          /* 0x28..0x4F: Trailing actor bytes */
} BhBossLinkActor;

/* 0x08-byte boss part spawn descriptor inside BhBossDef. */
typedef struct BhBossPartDef {
    s16 offset_z;              /* 0x00: Z offset subtracted from boss spawn Z */
    s16 slot_02;               /* 0x02: Reserved descriptor halfword */
    s16 offset_x;              /* 0x04: X offset added to boss spawn X */
    u8 type_id;                /* 0x06: Actor archetype ID (0 ends part list) */
    u8 slot_07;                /* 0x07: Alignment byte */
} BhBossPartDef;

/* 0x28-byte per-era boss spawn descriptor table entry anchored at gBhConst_0213. */
typedef struct BhBossDef {
    BhBossPartDef parts[BH_BOSS_PART_COUNT]; /* 0x00..0x27: Root [0] and components [1..4] */
} BhBossDef;

/* 0x10-byte trigger descriptor entry in gArenaWork_0094. */
typedef struct BhBossTriggerEntry {
    u8 kind;                   /* 0x00: Trigger dispatch kind (0 = inactive) */
    s8 tile_x;                 /* 0x01: Coarse tile X or component part index */
    s8 tile_z;                 /* 0x02: Coarse tile Z or parent boss actor slot */
    u8 radius;                 /* 0x03: Proximity radius in coarse tiles */
    u32 timer_tick;            /* 0x04: Trigger deadline tick against gArenaWork_0023 */
    u8 target_id;              /* 0x08: Target actor, boss ID, or era stage ID */
    u8 wave_idx;               /* 0x09: Wave slot index in gArenaWork_0096 */
    u8 data_0A[2];             /* 0x0A..0x0B: Reserved trigger metadata */
    u32 callback_addr;         /* 0x0C: 32-bit callback address */
} BhBossTriggerEntry;

/* 0x14-byte level wave slot entry in gArenaWork_0096. */
typedef struct BhBossWaveSlot {
    s8 wave_kind_00;           /* 0x00: Wave kind byte (0x1F cleared by TerrainCollision_096) */
    u8 data_01[0x11];          /* 0x01..0x11: Wave coordinates and bitmask gates */
    u8 area_id_12;             /* 0x12: Containing area ID */
    s8 slot_13;                /* 0x13: Auxiliary wave state byte */
} BhBossWaveSlot;

/* Leading world position of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhBossPlayerPos {
    s16 pos_x;                 /* 0x00: World X coordinate */
    s16 pos_y;                 /* 0x02: World Y coordinate */
    s16 pos_z;                 /* 0x04: World Z coordinate */
} BhBossPlayerPos;

/* 0x68-byte actor archetype metric entry anchored at gArenaWork_0015. */
typedef struct BhBossEnemyDef {
    s16 height_offset;         /* 0x00: Ground clearance offset for spawn ring */
    u8 data_02[0x66];          /* 0x02..0x67: Remaining archetype fields */
} BhBossEnemyDef;

/* 0x04-byte per-era shockwave ring radius entry anchored at gGameData_0159. */
typedef struct BhBossRingRadiusEntry {
    s16 radius;                /* 0x00: Ring radius */
    s16 slot_02;               /* 0x02: Trailing halfword */
} BhBossRingRadiusEntry;

#endif /* WORLD_TERRAIN_COLLISION_RENDER_H */
