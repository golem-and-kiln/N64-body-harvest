#ifndef RENDER_SCENE_AND_MODELS_HANDLERS_H
#define RENDER_SCENE_AND_MODELS_HANDLERS_H

#include "common.h"

/* Slot counts, sentinels, and bitmasks for pickup and actor scene handlers. */
#define BH_SCENE_HANDLERS_PICKUP_COUNT     0x0F
#define BH_SCENE_HANDLERS_SLOT_EMPTY       (-1)
#define BH_SCENE_HANDLERS_UNIT_ALLOC_FAIL  (-3)
#define BH_SCENE_HANDLERS_INV_SLOT_COUNT   7
#define BH_SCENE_HANDLERS_CLUSTER_SIZE     4
#define BH_SCENE_HANDLERS_MASK_U8          0xFFU
#define BH_SCENE_HANDLERS_MASK_U16         0xFFFFU
#define BH_SCENE_HANDLERS_ERA_GREECE       4
#define BH_SCENE_HANDLERS_STAGE_ALT_WATER  2
#define BH_SCENE_HANDLERS_STAGE_ZERO       0

/* Pickup motion, terrain bounce, magnet pull, and display constants. */
#define BH_SCENE_HANDLERS_RAND_NIBBLE      0x0F
#define BH_SCENE_HANDLERS_RAND_VEL_BIAS    8
#define BH_SCENE_HANDLERS_SLOPE_STEP       0x1E
#define BH_SCENE_HANDLERS_VEL_LIMIT        0x1E
#define BH_SCENE_HANDLERS_GRAVITY_STEP     3
#define BH_SCENE_HANDLERS_MAGNET_ON_FOOT   0x96
#define BH_SCENE_HANDLERS_MAGNET_VEHICLE   0x12C
#define BH_SCENE_HANDLERS_ALPHA_DEFAULT    0x40U
#define BH_SCENE_HANDLERS_FADE_TICKS       0x10
#define BH_SCENE_HANDLERS_BLINK_TICKS      0x64
#define BH_SCENE_HANDLERS_BLINK_DIV        50
#define BH_SCENE_HANDLERS_SHIELD_OBJ_KIND  2
#define BH_SCENE_HANDLERS_SHIELD_DURATION  0x258

/* Pickup spawn randomization offsets and lifetimes. */
#define BH_SCENE_HANDLERS_SPAWN_POS_MOD    128
#define BH_SCENE_HANDLERS_SPAWN_POS_BIAS   0x40
#define BH_SCENE_HANDLERS_SPAWN_VEL_Y_MOD  16
#define BH_SCENE_HANDLERS_SPAWN_VEL_Y_BASE 0x14
#define BH_SCENE_HANDLERS_SPAWN_VEL_XZ_MOD 64
#define BH_SCENE_HANDLERS_SPAWN_VEL_XZ_MAX 0x20
#define BH_SCENE_HANDLERS_SPAWN_LIFE_MASK  0x7F
#define BH_SCENE_HANDLERS_SPAWN_LIFE_BASE  0x1F4
#define BH_SCENE_HANDLERS_SPAWN_UNDERWATER (-2)

/* Drop table roll thresholds and inventory item IDs mapped in SceneAnd_075. */
#define BH_SCENE_HANDLERS_DROP_ROLL_MOD    100
#define BH_SCENE_HANDLERS_DROP_INV_THRESH  0x1E
#define BH_SCENE_HANDLERS_DROP_HEAL_THRESH 0x4B
#define BH_SCENE_HANDLERS_DROP_FULL_THRESH 0x61
#define BH_SCENE_HANDLERS_INV_ITEM_3       3
#define BH_SCENE_HANDLERS_INV_ITEM_4       4
#define BH_SCENE_HANDLERS_INV_ITEM_5       5
#define BH_SCENE_HANDLERS_INV_ITEM_6       6
#define BH_SCENE_HANDLERS_INV_ITEM_10      0x0A

/* Powerup/pickup reward dispatch parameters and actor/grid constants. */
#define BH_SCENE_HANDLERS_AMMO_UNLIMITED   (-0x8000)
#define BH_SCENE_HANDLERS_CRYSTAL_GOAL     3
#define BH_SCENE_HANDLERS_CRYSTAL_COMMS_ID 0x15
#define BH_SCENE_HANDLERS_ACTOR_FLAG_DEAD  0x00100000U
#define BH_SCENE_HANDLERS_TRIG_SCALE       32768.0
#define BH_SCENE_HANDLERS_GRID_PART_COUNT  4U
#define BH_SCENE_HANDLERS_GRID_END_STEP    3

/* Pickup and powerup type IDs handled by SceneAnd_073..SceneAnd_076. */
typedef enum BhSceneHandlersPickupKind {
    BH_SCENE_PICKUP_WPN_9_UNLIM    = 0,
    BH_SCENE_PICKUP_HEALTH_QUARTER = 1,
    BH_SCENE_PICKUP_WPN_1_UNLIM    = 2,
    BH_SCENE_PICKUP_WPN_2_UNLIM    = 3,
    BH_SCENE_PICKUP_WPN_3_ERA      = 4,
    BH_SCENE_PICKUP_WPN_4_10       = 5,
    BH_SCENE_PICKUP_WPN_5_100      = 6,
    BH_SCENE_PICKUP_WPN_6_5        = 7,
    BH_SCENE_PICKUP_WPN_7_3        = 8,
    BH_SCENE_PICKUP_PERSISTENT     = 9,
    BH_SCENE_PICKUP_SHIELD         = 10,
    BH_SCENE_PICKUP_WPN_3_5        = 11,
    BH_SCENE_PICKUP_WPN_3_20       = 12,
    BH_SCENE_PICKUP_WPN_6_3        = 13,
    BH_SCENE_PICKUP_WPN_6_10       = 14,
    BH_SCENE_PICKUP_WPN_10_25      = 15,
    BH_SCENE_PICKUP_HEALTH_FULL    = 16,
    BH_SCENE_PICKUP_WPN_5_50       = 17,
    BH_SCENE_PICKUP_WPN_4_20       = 18,
    BH_SCENE_PICKUP_CRYSTAL_TRIO   = 19,
    BH_SCENE_PICKUP_BONUS_TICK     = 20,
    BH_SCENE_PICKUP_WPN_14_20      = 21,
    BH_SCENE_PICKUP_WPN_14_10      = 22,
    BH_SCENE_PICKUP_WPN_16_3       = 23,
    BH_SCENE_PICKUP_WPN_17_5       = 24,
    BH_SCENE_PICKUP_WPN_15_30      = 25,
    BH_SCENE_PICKUP_WPN_15_15      = 26,
    BH_SCENE_PICKUP_WPN_3_2        = 27
} BhSceneHandlersPickupKind;

/* Union converting 32-bit guest virtual addresses to host pointers without plain casts. */
typedef union BhSceneHandlersAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSceneHandlersAddrConv;

/* 0x12-byte pickup/debris slot scanned backwards from gArenaWork_0290 (reserved slot at gArenaWork_0289). */
typedef struct BhSceneHandlersPickupSlot {
    s16 pos_x;                  /* 0x00: World X position (fixed << 2) */
    s16 pos_y;                  /* 0x02: World Y position (fixed << 2) */
    s16 pos_z;                  /* 0x04: World Z position (fixed << 2) */
    s16 vel_x;                  /* 0x06: X velocity */
    s16 vel_y;                  /* 0x08: Y velocity */
    s16 vel_z;                  /* 0x0A: Z velocity */
    s16 kind_0C;                /* 0x0C: Pickup kind (-1 when free, 9 when persistent) */
    s16 timer_0E;               /* 0x0E: Remaining lifetime ticks */
    s16 unit_idx_10;            /* 0x10: Linked HUD marker unit index */
} BhSceneHandlersPickupSlot;

/* 0x5C-byte active vehicle/player slot anchored at gBhState_0011 and pointed to by gBhState_0019. */
typedef struct BhSceneHandlersVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Orientation and motion fields */
    u8 type_id;                 /* 0x1A: Index into 0x70-byte gArenaWork_0017 archetype table */
    u8 slot_1B;                 /* 0x1B: Reserved alignment byte */
    s16 health_1C;              /* 0x1C: Current hull/health points */
    u8 data_1E[0x3E];           /* 0x1E..0x5B: Remaining vehicle slot fields */
} BhSceneHandlersVehicleSlot;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0017 (gArenaWork_0018 at +0x0C). */
typedef struct BhSceneHandlersVehicleType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 radius_0C;              /* 0x0C: Separation / pickup attraction bounding radius */
    u8 data_0E[0x2C];           /* 0x0E..0x39: Intermediate archetype fields */
    u16 max_health_3A;          /* 0x3A: Maximum vehicle hull/health */
    u8 data_3C[0x34];           /* 0x3C..0x6F: Trailing archetype fields */
} BhSceneHandlersVehicleType;

/* Player stats slice pointed to by gBhState_0214. */
typedef struct BhSceneHandlersPlayerStats {
    u8 data_00[0x35];           /* 0x00..0x34: Preceding player stats fields */
    u8 vehicle_slot_35;         /* 0x35: Low byte of mounted vehicle index for shield lookup */
    u8 data_36[0x0E];           /* 0x36..0x43: Trailing player stats fields */
} BhSceneHandlersPlayerStats;

/* 0x50-byte dynamic actor slot anchored at gBhState_0007 (gBhState_0030 at +0x20). */
typedef struct BhSceneHandlersActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    s16 roll_08;                /* 0x08: Banking roll angle */
    s16 tilt_0A;                /* 0x0A: Pitch/tilt angle */
    s16 part_root;              /* 0x0C: Root articulated part index in gArenaWork_0002 */
    s16 move_yaw;               /* 0x0E: Movement yaw angle */
    u8 data_10[0x0A];           /* 0x10..0x19: Intermediate actor motion fields */
    u8 type_id;                 /* 0x1A: Actor archetype ID (0 when inactive) */
    u8 slot_1B;                 /* 0x1B: Reserved slot byte */
    u8 data_1C[0x04];           /* 0x1C..0x1F: Intermediate actor state */
    u32 flags_20;               /* 0x20: Actor status bitflags */
    u8 slot_24;                 /* 0x24: Substate byte */
    u8 spawner_idx_25;          /* 0x25: Parent/cluster actor slot index */
    u8 data_26[0x10];           /* 0x26..0x35: Intermediate actor fields */
    u8 anim_step_36;            /* 0x36: Articulated grid animation step */
    u8 data_37[0x19];           /* 0x37..0x4F: Trailing actor fields */
} BhSceneHandlersActor;

/* 0x50-byte linked cluster header view of gBhState_0007 storing four child actor indices. */
typedef struct BhSceneHandlersClusterSlot {
    u8 child_indices[BH_SCENE_HANDLERS_CLUSTER_SIZE]; /* 0x00..0x03: Linked actor indices */
    u8 data_04[0x4C];                                 /* 0x04..0x4F: Remaining slot bytes */
} BhSceneHandlersClusterSlot;

/* 0x10-byte articulated part node anchored at gArenaWork_0002. */
typedef struct BhSceneHandlersPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    Vec3s rot;                  /* 0x06..0x0B: Joint Euler angles */
    s8 child_idx;               /* 0x0C: First child part index, or -1 */
    s8 sibling_idx;             /* 0x0D: Next sibling part index, or -1 */
    s16 anim_active_0E;         /* 0x0E: Keyframe activity flag */
} BhSceneHandlersPartNode;

#endif /* RENDER_SCENE_AND_MODELS_HANDLERS_H */
