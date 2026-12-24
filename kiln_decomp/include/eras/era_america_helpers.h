#ifndef ERAS_ERA_AMERICA_HELPERS_H
#define ERAS_ERA_AMERICA_HELPERS_H

#include "common.h"

/* Invalid entity/slot sentinel and actor table bounds. */
#define BH_AMERICA_SLOT_NONE            0xFFU
#define BH_AMERICA_ACTOR_SLOT_COUNT     0xFF

/* America countdown and mission-setup constants. */
#define BH_AMERICA_COUNTDOWN_BASE       0x96
#define BH_AMERICA_WAVE_ID_12           0x12U
#define BH_AMERICA_ACTOR_TYPE_12        0x12U
#define BH_AMERICA_ACTOR_TYPE_1A        0x1AU
#define BH_AMERICA_ACTOR_TYPE_24        0x24U
#define BH_AMERICA_SPAWN_X              0x555C
#define BH_AMERICA_SPAWN_Z              0x568A
#define BH_AMERICA_SPAWN_COUNT_4        4
#define BH_AMERICA_ARENA_WORK_06_INIT   5
#define BH_AMERICA_ARENA_WORK_16_INIT   0x6F
#define BH_AMERICA_TASK15_TIMER         0xC8
#define BH_AMERICA_TASK15_FLAGS         0x00401000U
#define BH_AMERICA_TASK16_WORLD_PARAM   9U

/* Room-swap state values in the building state table (America_Task_017). */
#define BH_AMERICA_ROOM_STATE_READY     0x0CU
#define BH_AMERICA_ROOM_STATE_SWAPPED   0x32U

/* Terrain tile grid stride, bridge tile coordinates, and tile index adjustment steps. */
#define BH_AMERICA_TILE_GRID_STRIDE     256
#define BH_AMERICA_TILE_INDEX_MASK      0x003FU
#define BH_AMERICA_BRIDGE_TILE_COL      0x46
#define BH_AMERICA_BRIDGE_TILE_ROW_S    (-0x48)
#define BH_AMERICA_BRIDGE_TILE_ROW_N    (-0x49)
#define BH_AMERICA_BRIDGE_STEP_FULL     0x11
#define BH_AMERICA_BRIDGE_STEP_NINE     9
#define BH_AMERICA_BRIDGE_STEP_EIGHT    8

/* Cutscene sequence constants for America_Task_019. */
#define BH_AMERICA_SEQ_MUSIC_TRACK      0x0F
#define BH_AMERICA_SEQ_WORLD_FLAG       0x26
#define BH_AMERICA_SEQ_WAIT_41          0x29
#define BH_AMERICA_SEQ_FADE_FULL_TICKS  6
#define BH_AMERICA_SEQ_FADE_SCALE       0x28
#define BH_AMERICA_SEQ_FADE_DONE_TICKS  0x0B
#define BH_AMERICA_SEQ_FADE_OPAQUE      ((s8)0xFF)
#define BH_AMERICA_SEQ_BLAST_1_TICK     0x14
#define BH_AMERICA_SEQ_TILE_1_TICK      0x19
#define BH_AMERICA_SEQ_BLAST_2_TICK     0x2D
#define BH_AMERICA_SEQ_TILE_2_TICK      0x32
#define BH_AMERICA_SEQ_BRIDGE_END_TICKS 0x58
#define BH_AMERICA_SEQ_BLAST_X          0x4600
#define BH_AMERICA_SEQ_BLAST_Z          (-0x4880)
#define BH_AMERICA_SEQ_BLAST_1_Y_OFF    0xC8
#define BH_AMERICA_SEQ_BLAST_2_Y_OFF    0xFA
#define BH_AMERICA_SEQ_BLAST_RADIUS     0x1F4U
#define BH_AMERICA_SEQ_ACTOR_X          0x56D2
#define BH_AMERICA_SEQ_ACTOR_Z          (-0x3180)
#define BH_AMERICA_SEQ_ACTOR_TARGET_Z   (-0x2D80)
#define BH_AMERICA_SEQ_ACTOR_YAW        0x4000
#define BH_AMERICA_SEQ_ACTOR_COUNT      2
#define BH_AMERICA_SEQ_BURST_TICK       2
#define BH_AMERICA_SEQ_BURST_END_TICKS  0x24
#define BH_AMERICA_SEQ_END_HOLD_TICKS   0x3D
#define BH_AMERICA_SEQ_FX_ARG_100       0x64
#define BH_AMERICA_SEQ_FX_ARG_50        0x32
#define BH_AMERICA_SEQ_FX_ARG_3         3
#define BH_AMERICA_SEQ_HUD_PARAM_500    0x1F4
#define BH_AMERICA_SEQ_HUD_COLOR_R      0xC8U
#define BH_AMERICA_SEQ_HUD_COLOR_G      0xC8U
#define BH_AMERICA_SEQ_HUD_COLOR_B      0xFAU

/* Era portal table dimensions and America portal index. */
#define BH_AMERICA_ERA_COUNT            5
#define BH_AMERICA_PORTAL_COUNT         8
#define BH_AMERICA_ERA_AMERICA_IDX      2
#define BH_AMERICA_PORTAL_BRIDGE_IDX    1
#define BH_AMERICA_TILE_TO_WORLD_SHIFT  8U

/* Actor flags and AI/combat parameters used in America_Task_020..023. */
#define BH_AMERICA_FLAG_ACTIVE_10       0x00000010U
#define BH_AMERICA_FLAG_SEQ_100         0x00000100U
#define BH_AMERICA_FLAG_COMBAT_600      0x00000600U
#define BH_AMERICA_FLAG_PATH_800        0x00000800U
#define BH_AMERICA_FLAG_FALL_1000       0x00001000U
#define BH_AMERICA_FLAG_ALERT_2000      0x00002000U
#define BH_AMERICA_FLAG_AIR_8000        0x00008000U
#define BH_AMERICA_FLAG_DEAD_100000     0x00100000U
#define BH_AMERICA_FLAG_ENGAGED_8000000 0x08000000U
#define BH_AMERICA_FLAG_ATTACH_40000000 0x40000000U
#define BH_AMERICA_FLAG_SPAWN_CLEAR     0xF7FFFE5FU
#define BH_AMERICA_STATUS_GROUND_HIT    0x01U

#define BH_AMERICA_WAVE_PARAM_130       0x130
#define BH_AMERICA_SCENE_PARAM_200      0x200
#define BH_AMERICA_SCENE_PARAM_3000     0x3000
#define BH_AMERICA_RANGE_DEFAULT        0x2BC
#define BH_AMERICA_RANGE_ALERT          0x12C
#define BH_AMERICA_ENGAGE_DIST_LIMIT    0x640
#define BH_AMERICA_COOLDOWN_INIT        0x50
#define BH_AMERICA_CAM_TURN_LIMIT       0x800U
#define BH_AMERICA_CAM_ARG_2000         0x2000
#define BH_AMERICA_BLD_DIST_258         0x258
#define BH_AMERICA_BLD_DIST_640         0x640
#define BH_AMERICA_BLD_DIST_320         0x320
#define BH_AMERICA_BLD_STEP_10          0x0A
#define BH_AMERICA_TRIG_SCALE           32768.0
#define BH_AMERICA_SPEED_SCALE          6.0
#define BH_AMERICA_CAM_VEL_Y            8
#define BH_AMERICA_TIMER_HOLD_MAX       0x7FFF
#define BH_AMERICA_WEAPONS_PARAM_300    0x12C
#define BH_AMERICA_CAM80_PARAM_150      0x96
#define BH_AMERICA_CAM80_PARAM_4        4

/* Cutscene phase states for America_Task_019. */
typedef enum BhAmericaSequencePhase {
    BH_AMERICA_SEQ_PHASE_MUSIC_WAIT       = 0,
    BH_AMERICA_SEQ_PHASE_FADE_1           = 1,
    BH_AMERICA_SEQ_PHASE_BRIDGE_COLLAPSE  = 2,
    BH_AMERICA_SEQ_PHASE_FADE_2           = 3,
    BH_AMERICA_SEQ_PHASE_PORTAL_BURST     = 4,
    BH_AMERICA_SEQ_PHASE_FADE_3           = 5,
    BH_AMERICA_SEQ_PHASE_POST_BURST_WAIT  = 6,
    BH_AMERICA_SEQ_PHASE_FADE_4           = 7,
    BH_AMERICA_SEQ_PHASE_END_HOLD         = 8,
    BH_AMERICA_SEQ_PHASE_FADE_5           = 9,
    BH_AMERICA_SEQ_PHASE_COMPLETE         = 10
} BhAmericaSequencePhase;

/* Union for converting between addresses, function pointers, and typed pointers without casts. */
typedef union BhAmericaAddrConv {
    uintptr_t addr;
    void *ptr;
    s16 *s16_ptr;
    u16 *u16_ptr;
    void (*fn)(void);
} BhAmericaAddrConv;

/* 0x50-byte actor table entry in gBhState_0007. */
typedef struct EraAmericaHelpersBhAmericaActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u16 yaw;            /* 0x06: Facing angle */
    u8 slot_08[4];      /* 0x08..0x0B: Actor runtime bytes */
    s16 slot_0C;        /* 0x0C: Waypoint/node index */
    s16 rot_0E;         /* 0x0E: Target/orientation angle */
    u16 slot_10;        /* 0x10..0x11: Actor runtime halfword */
    s16 state_12;       /* 0x12: Action state reset to 0 in America_Task_023 */
    s16 target_x;       /* 0x14: Target world X coordinate */
    u16 slot_16;        /* 0x16..0x17: Actor runtime halfword */
    s16 target_z;       /* 0x18: Target world Z coordinate */
    u8 type_id;         /* 0x1A: Actor archetype ID */
    u8 slot_1B;         /* 0x1B: Actor runtime byte */
    s16 health;         /* 0x1C: Actor health */
    s16 timer_1E;       /* 0x1E: Frame countdown timer */
    u32 flags;          /* 0x20: Actor state bitmask */
    u8 count_24;        /* 0x24: Child/spawn counter */
    u8 parent_idx;      /* 0x25: Parent actor slot index (0xFF if none) */
    u8 slot_26[4];      /* 0x26..0x29: Actor runtime bytes */
    s16 rot_2A;         /* 0x2A: Secondary orientation angle */
    s16 timer_2C;       /* 0x2C: Lifespan/hold timer */
    u8 slot_2E[0x0E];   /* 0x2E..0x3B: Actor runtime bytes */
    s8 cooldown_3C;     /* 0x3C: Engagement cooldown counter */
    u8 slot_3D[0x0A];   /* 0x3D..0x46: Actor runtime bytes */
    u8 status_47;       /* 0x47: Status flags (bit 0 = ground contact) */
    u8 slot_48[8];      /* 0x48..0x4F: Trailing actor runtime bytes */
} EraAmericaHelpersBhAmericaActor;

/* 0x68-byte actor archetype entry starting at gArenaWork_0011. */
typedef struct EraAmericaHelpersBhAmericaActorTypeInfo {
    s16 radius;         /* 0x00: Bounding radius / vertical clearance */
    u8 slot_02[0x66];   /* 0x02..0x67: Remaining archetype parameters */
} EraAmericaHelpersBhAmericaActorTypeInfo;

/* 0x10-byte waypoint/spawn node entry in gArenaWork_0002 (gArenaWork_0005 is offset 0x0C). */
typedef struct BhAmericaWaypointNode {
    s16 pos_x;          /* 0x00: Node world X coordinate */
    s16 pos_y;          /* 0x02: Node world Y coordinate */
    s16 pos_z;          /* 0x04: Node world Z coordinate */
    u16 yaw;            /* 0x06: Node facing angle */
    u8 slot_08[4];      /* 0x08..0x0B: Node parameters */
    s8 next_node;       /* 0x0C: Linked target node index */
    u8 slot_0D[3];      /* 0x0D..0x0F: Trailing node bytes */
} BhAmericaWaypointNode;

/* Room-swap byte view inside the building work buffer at gBhState_0015. */
typedef struct BhAmericaBuildingRoomView {
    u8 slot_00[0x11FA]; /* 0x0000..0x11F9: Preceding building table data */
    u8 room_state;      /* 0x11FA: Room swap state checked by America_Task_017 */
} BhAmericaBuildingRoomView;

/* 4-byte cutscene phase/timer state at gArenaWork_0007. */
typedef struct BhAmericaSequenceState {
    s16 phase;          /* 0x00: Active BhAmericaSequencePhase */
    s16 timer;          /* 0x02: Frame counter within current phase */
} BhAmericaSequenceState;

/* 0x0A-byte portal entry inside gBhConst_0002. */
typedef struct BhAmericaPortalEntry {
    s16 tile_x;         /* 0x00: Portal map tile X */
    s16 pos_y;          /* 0x02: Portal world Y coordinate */
    s16 tile_z;         /* 0x04: Portal map tile Z */
    s8 anim_state;      /* 0x06: Portal activation/animation counter */
    u8 slot_07;         /* 0x07: Portal runtime byte */
    u8 slot_08;         /* 0x08: Portal runtime byte */
    u8 kind_or_dir;     /* 0x09: Portal kind/direction selector */
} BhAmericaPortalEntry;

/* 0x50-byte per-era portal list (8 portals per era). */
typedef struct BhAmericaEraPortals {
    BhAmericaPortalEntry entries[BH_AMERICA_PORTAL_COUNT];
} BhAmericaEraPortals;

/* 5-era portal table anchored at gBhConst_0002. */
typedef struct BhAmericaPortalTable {
    BhAmericaEraPortals eras[BH_AMERICA_ERA_COUNT];
} BhAmericaPortalTable;

#endif /* ERAS_ERA_AMERICA_HELPERS_H */
