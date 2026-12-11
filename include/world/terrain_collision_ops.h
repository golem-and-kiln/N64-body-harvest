#ifndef WORLD_TERRAIN_COLLISION_OPS_H
#define WORLD_TERRAIN_COLLISION_OPS_H

#include "common.h"

/* Actor status bitmasks stored in BhTerrainOpsActor.flags (offset 0x20). */
#define BH_TERRAIN_OPS_FLAG_BIT5            0x00000020U
#define BH_TERRAIN_OPS_FLAG_BIT7            0x00000080U
#define BH_TERRAIN_OPS_FLAG_BIT8            0x00000100U
#define BH_TERRAIN_OPS_FLAG_PART_ACTIVE     0x00000600U
#define BH_TERRAIN_OPS_FLAG_BIT12           0x00001000U
#define BH_TERRAIN_OPS_FLAG_BIT13           0x00002000U
#define BH_TERRAIN_OPS_FLAG_BIT17           0x00020000U
#define BH_TERRAIN_OPS_FLAG_BIT21           0x00200000U
#define BH_TERRAIN_OPS_FLAG_BIT27           0x08000000U
#define BH_TERRAIN_OPS_FLAG_BIT30           0x40000000U
#define BH_TERRAIN_OPS_FLAG_CLEAR_1A0       0x000001A0U
#define BH_TERRAIN_OPS_FLAG_CLEAR_1E0       0x000001E0U
#define BH_TERRAIN_OPS_FLAG_WAIT_17         0x00001020U
#define BH_TERRAIN_OPS_FLAG_PERSON_27       0x00001100U
#define BH_TERRAIN_OPS_FLAG_BOARD_11        0x00020080U
#define BH_TERRAIN_OPS_FLAG_RANGE_HIT_SET   0x08000100U
#define BH_TERRAIN_OPS_FLAG_DESTRUCT_26     0x08001100U
#define BH_TERRAIN_OPS_FLAG_SLOT_PHASE      0x08020000U

/* Actor phase IDs stored in BhTerrainOpsActor.phase_24 (offset 0x24). */
#define BH_TERRAIN_OPS_PHASE_NONE           0
#define BH_TERRAIN_OPS_PHASE_TRACK_PLAYER   1
#define BH_TERRAIN_OPS_PHASE_GRID_STEP      2
#define BH_TERRAIN_OPS_PHASE_PATROL_4       4
#define BH_TERRAIN_OPS_PHASE_SLOT_5         5
#define BH_TERRAIN_OPS_PHASE_COUNTDOWN_6    6
#define BH_TERRAIN_OPS_PHASE_SLOT_7         7
#define BH_TERRAIN_OPS_PHASE_STEER_8        8
#define BH_TERRAIN_OPS_PHASE_SLOT_9         9
#define BH_TERRAIN_OPS_PHASE_BOARD_11       11
#define BH_TERRAIN_OPS_PHASE_IGNORE_C       12
#define BH_TERRAIN_OPS_PHASE_SLOT_13        13
#define BH_TERRAIN_OPS_PHASE_PART_ACTIVE_15 15
#define BH_TERRAIN_OPS_PHASE_WAIT_17        17
#define BH_TERRAIN_OPS_PHASE_IDLE_19        19
#define BH_TERRAIN_OPS_PHASE_DOOR_APPROACH  20
#define BH_TERRAIN_OPS_PHASE_FIXED_YAW_25   25
#define BH_TERRAIN_OPS_PHASE_DESTRUCT_26    26
#define BH_TERRAIN_OPS_PHASE_PERSON_27      27

/* Pending state_48 values and shared slot sentinels. */
#define BH_TERRAIN_OPS_SLOT_NONE            0xFFU
#define BH_TERRAIN_OPS_ZONE_NONE            (-1)
#define BH_TERRAIN_OPS_STATE_48_ACTIVE      0xC0
#define BH_TERRAIN_OPS_STATE_48_DOOR        0xA0
#define BH_TERRAIN_OPS_STATE_48_NORMAL      0x40
#define BH_TERRAIN_OPS_STATE_48_IDLE        0x30
#define BH_TERRAIN_OPS_SPAWN_ALLOC_KIND     1U
#define BH_TERRAIN_OPS_SKIP_ERA_3           3
#define BH_TERRAIN_OPS_SKIP_BUILDING_3E     0x3EU
#define BH_TERRAIN_OPS_QUEST_ERA_4          4
#define BH_TERRAIN_OPS_BITMASK_KEY_B        0x0B
#define BH_TERRAIN_OPS_BITMASK_KEY_C        0x0C
#define BH_TERRAIN_OPS_SLOT_POOL_SIZE       8
#define BH_TERRAIN_OPS_TARGET_WAIT_17       0x100
#define BH_TERRAIN_OPS_FIXED_YAW_POS        0x4000
#define BH_TERRAIN_OPS_FIXED_YAW_NEG        (-0x4000)

/* Grid tile stepping, proximity, and fixed-point geometry constants. */
#define BH_TERRAIN_OPS_PROXIMITY_RANGE      0x800
#define BH_TERRAIN_OPS_TILE_SIZE            0x100
#define BH_TERRAIN_OPS_TILE_HALF            0x80
#define BH_TERRAIN_OPS_TILE_MASK            0xFF
#define BH_TERRAIN_OPS_TILE_SHIFT           8
#define BH_TERRAIN_OPS_QUARTER_TURN         0x4000
#define BH_TERRAIN_OPS_ANGLE_MASK           0xFFFFU
#define BH_TERRAIN_OPS_BOX_MARGIN           0x24
#define BH_TERRAIN_OPS_TRIG_SCALE           32768.0

/* Phase update thresholds, particle emission, and comms prompt IDs. */
#define BH_TERRAIN_OPS_CAM_RANGE_PARAM      0x1000U
#define BH_TERRAIN_OPS_ENGAGE_DIST_NEAR     0x320
#define BH_TERRAIN_OPS_ENGAGE_DIST_FAR      0x3E9
#define BH_TERRAIN_OPS_GRID_PROBE_RANGE     0x32
#define BH_TERRAIN_OPS_COUNTDOWN_INIT       0x1F4
#define BH_TERRAIN_OPS_COMMS_TICK_EARLY     0x1E0
#define BH_TERRAIN_OPS_UNMOUNT_TICK         0x1CC
#define BH_TERRAIN_OPS_COMMS_TICK_NEAR      0x191
#define BH_TERRAIN_OPS_PLAYER_NEAR_DIST     0x190
#define BH_TERRAIN_OPS_COMMS_PROMPT_EARLY   0xDEU
#define BH_TERRAIN_OPS_COMMS_PROMPT_NEAR    0xDFU
#define BH_TERRAIN_OPS_ARENA_STATE_2        2
#define BH_TERRAIN_OPS_FLAG47_BIT3          0x08U
#define BH_TERRAIN_OPS_TICK_MOD_MASK        3U
#define BH_TERRAIN_OPS_PARTICLE_Y_OFF       0x28
#define BH_TERRAIN_OPS_PARTICLE_VEL_Y       (-128)
#define BH_TERRAIN_OPS_PARTICLE_KIND        5U
#define BH_TERRAIN_OPS_PARTICLE_PARAM_7     6U
#define BH_TERRAIN_OPS_PARTICLE_SCALE       8U
#define BH_TERRAIN_OPS_COLOR_MAX            0xFFU
#define BH_TERRAIN_OPS_ERA_ZONE_COUNT       32

/* ABI bridge callbacks for functions with incomplete signatures in bh_prototypes.h. */
typedef s32 (*BhTerrainOpsTestBitmaskFn)(s32 high_word, s32 bit_index);
typedef void (*BhTerrainOpsUnmountFn)(void *player_stats, s32 mode);

/* Union converting between guest virtual addresses, pointers, and ABI-matched function pointers. */
typedef union BhTerrainOpsAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*void_fn)(void);
    BhTerrainOpsTestBitmaskFn bitmask_fn;
    BhTerrainOpsUnmountFn unmount_fn;
} BhTerrainOpsAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhTerrainOpsActor {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw;                /* 0x06: Facing yaw angle */
    u8 data_08[6];          /* 0x08..0x0D: Intermediate orientation and link bytes */
    s16 move_yaw;           /* 0x0E: Movement heading passed to WorldGrid_060 */
    u8 data_10[2];          /* 0x10..0x11: Intermediate velocity bytes */
    s16 speed_12;           /* 0x12: Forward speed (cleared on stop/arrival) */
    s16 target_x;           /* 0x14: Target world X coordinate */
    s16 target_y;           /* 0x16: Target world Y coordinate */
    s16 target_z;           /* 0x18: Target world Z coordinate */
    u8 type_id;             /* 0x1A: Vehicle/actor archetype index */
    u8 terrain_type_1B;     /* 0x1B: Ground surface type from TerrainCollision_106 */
    s16 slot_1C;            /* 0x1C: Auxiliary threshold compared against gArenaWork_0825 / 4 */
    s16 timer_1E;           /* 0x1E: Per-frame countdown timer decremented in TerrainCollision_034 */
    u32 flags;              /* 0x20: Actor state bitmask */
    u8 phase_24;            /* 0x24: Current behavior phase selector */
    u8 data_25;             /* 0x25: Linked partner slot byte */
    u8 slot_26;             /* 0x26: Zero/one completion flag set before CameraAnd_064 */
    s8 slot_27;             /* 0x27: Round-robin slot index assigned from gBhState_0435 */
    u8 data_28[4];          /* 0x28..0x2B: Intermediate actor bytes */
    s16 timer_2C;           /* 0x2C: Phase countdown timer */
    s16 prev_x_2E;          /* 0x2E: Saved spawn/previous X coordinate */
    s16 slot_30;            /* 0x30: Auxiliary halfword */
    s16 prev_z_32;          /* 0x32: Saved spawn/previous Z coordinate */
    u8 data_34[4];          /* 0x34..0x37: Intermediate actor bytes */
    s16 target_slot_38;     /* 0x38: Target building, vehicle, or sentinel slot index */
    u8 data_3A[2];          /* 0x3A..0x3B: Intermediate actor bytes */
    s8 slot_3C;             /* 0x3C: Sub-parameter assigned in phase 26 */
    u8 data_3D[2];          /* 0x3D..0x3E: Intermediate actor bytes */
    u8 arg_3F;              /* 0x3F: Parameter forwarded to TerrainCollision_031 */
    u8 data_40[6];          /* 0x40..0x45: Intermediate actor bytes */
    u8 spawner_idx_46;      /* 0x46: Originating building/spawner index */
    u8 flags_47;            /* 0x47: Secondary status bitfield (bit 3 ends phase 6) */
    s16 state_48;           /* 0x48: Pending readiness/state value (0x30/0x40/0xA0/0xC0/0) */
    u8 data_4A[4];          /* 0x4A..0x4D: Intermediate actor bytes */
    s8 slot_4E;             /* 0x4E: Auxiliary signed byte tested in phase 4 */
    u8 trailing_4F;         /* 0x4F: Trailing struct alignment byte */
} BhTerrainOpsActor;

/* 0x18-byte building/spawner table entry in gBhState_0015. */
typedef struct BhTerrainOpsBuilding {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 type_id;             /* 0x06: Building archetype index */
    u8 spawn_count;         /* 0x07: Remaining spawn count */
    u8 data_08[6];          /* 0x08..0x0D: Intermediate building bytes */
    u8 target_0E;           /* 0x0E: Linked target slot (0xFF when none) */
    u8 data_0F[2];          /* 0x0F..0x10: Intermediate building bytes */
    s8 zone_11;             /* 0x11: Containing era zone index (gBhState_0465, -1 when none) */
    u8 data_12[6];          /* 0x12..0x17: Trailing building bytes */
} BhTerrainOpsBuilding;

/* 0x70-byte vehicle/harvester archetype entry in gArenaWork_0017. */
typedef struct BhTerrainOpsVehicleType {
    u8 data_00[0x34];       /* 0x00..0x33: Leading archetype fields */
    s16 width_34;           /* 0x34: Bounding width used for corner offset calculation */
    s16 length_36;          /* 0x36: Bounding length used for corner offset calculation */
    u8 data_38[0x38];       /* 0x38..0x6F: Remaining archetype fields */
} BhTerrainOpsVehicleType;

/* Leading fields of an oriented entity or the active player/vehicle at gBhState_0019. */
typedef struct BhTerrainOpsEntityView {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    s16 yaw;                /* 0x06: Facing yaw angle */
    u8 data_08[0x12];       /* 0x08..0x19: Intermediate entity bytes */
    u8 type_id;             /* 0x1A: Vehicle/archetype index (0 when on foot) */
} BhTerrainOpsEntityView;

/* 0x10-byte era zone entry inside BhTerrainOpsEraZoneTable. */
typedef struct BhTerrainOpsEraZoneEntry {
    u8 data_00[0x0A];       /* 0x00..0x09: Zone bounds and metadata */
    s16 active_count_0A;    /* 0x0A: Active spawned actor counter for this zone */
    u8 data_0C[4];          /* 0x0C..0x0F: Trailing zone fields */
} BhTerrainOpsEraZoneEntry;

/* 0x200-byte per-era table of 32 zone entries anchored at gGameData_0364. */
typedef struct BhTerrainOpsEraZoneTable {
    BhTerrainOpsEraZoneEntry entries[BH_TERRAIN_OPS_ERA_ZONE_COUNT];
} BhTerrainOpsEraZoneTable;

#endif /* WORLD_TERRAIN_COLLISION_OPS_H */
