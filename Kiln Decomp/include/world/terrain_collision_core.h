#ifndef WORLD_TERRAIN_COLLISION_CORE_H
#define WORLD_TERRAIN_COLLISION_CORE_H

#include "common.h"

/* Actor status bitmasks stored in BhTerrainActor.flags (offset 0x20). */
#define BH_TERRAIN_FLAG_RANGE_DONE      0x08000000U
#define BH_TERRAIN_FLAG_RANGE_HIT_SET   0x08000100U
#define BH_TERRAIN_FLAG_PROXIMITY_SET   0x08020000U
#define BH_TERRAIN_FLAG_PROXIMITY_CLR   0x00008020U
#define BH_TERRAIN_FLAG_ROUTE_CLEAR     0x000201A0U
#define BH_TERRAIN_FLAG_PHASE_ACTIVE    0x00020000U
#define BH_TERRAIN_FLAG_DOOR_OPEN       0x00004000U
#define BH_TERRAIN_FLAG_PART_ACTIVE     0x00000600U
#define BH_TERRAIN_FLAG_TARGET_ACTIVE   0x00000100U
#define BH_TERRAIN_FLAG_GRID_HIT        0x00000080U

/* Actor phase bytes stored in BhTerrainActor.phase_24 (offset 0x24). */
#define BH_TERRAIN_PHASE_NONE           0U
#define BH_TERRAIN_PHASE_SPURT_A        1U
#define BH_TERRAIN_PHASE_VEHICLE_CHECK  0x0DU
#define BH_TERRAIN_PHASE_NEAR_CHECK     0x0EU
#define BH_TERRAIN_PHASE_DOOR_APPROACH  0x14U
#define BH_TERRAIN_PHASE_MOUNTED        0x15U
#define BH_TERRAIN_PHASE_GRID_HIT       0x1CU
#define BH_TERRAIN_PHASE_SPURT_B        0x1DU

/* Actor archetype IDs tested in BhTerrainActor.type_id (offset 0x1A). */
#define BH_TERRAIN_TYPE_FLOATER         2U
#define BH_TERRAIN_TYPE_BUILDING_PART   0x19U

/* World-grid probe ranges, proximity thresholds, and timer/state values. */
#define BH_TERRAIN_GRID_RANGE_25        0x19
#define BH_TERRAIN_GRID_RANGE_35        0x23
#define BH_TERRAIN_DIST_SQ_LIMIT        0x40000
#define BH_TERRAIN_PROXIMITY_CHEB_MAX   0xC9
#define BH_TERRAIN_DOOR_CHEB_MAX        0x4B0
#define BH_TERRAIN_SPECIAL_SLOT_100     0x64
#define BH_TERRAIN_FIXED_VEH_SLOT_13    13
#define BH_TERRAIN_WATER_TIMER_10       0x0A
#define BH_TERRAIN_FALLBACK_TIMER_100   0x64
#define BH_TERRAIN_STATE_48_ACTIVE      0xC0
#define BH_TERRAIN_STATE_48_DOOR        0xA0
#define BH_TERRAIN_STATE_48_IDLE        0x30
#define BH_TERRAIN_TERRAIN_CALL_ARG1    0x0B
#define BH_TERRAIN_TERRAIN_CALL_ARG2    0x0D
#define BH_TERRAIN_ROT_STEP_SLOW        0x100
#define BH_TERRAIN_ROT_STEP_FAST        0x400

/* Bobbing, interpolation, and particle emission constants (TerrainCollision_011, TerrainCollision_012). */
#define BH_TERRAIN_BOB_FREQ_MULT        0x1388U
#define BH_TERRAIN_TRIG_SCALE           32768.0
#define BH_TERRAIN_BOB_AMPLITUDE        4.0
#define BH_TERRAIN_INTERP_DIVISOR       15
#define BH_TERRAIN_PARTICLE_TICK_MOD    12
#define BH_TERRAIN_SPURT_RAND_MOD       50
#define BH_TERRAIN_SPURT_RAND_BIAS      25
#define BH_TERRAIN_SPURT_VEL_Y          0x50
#define BH_TERRAIN_SPURT_SCALE          0x19U
#define BH_TERRAIN_SPURT_KIND           5U
#define BH_TERRAIN_SPURT_COUNT_MOD      8
#define BH_TERRAIN_SPURT_COUNT_BASE     0x0C
#define BH_TERRAIN_SPURT_LIFE_MOD       35
#define BH_TERRAIN_SPURT_LIFE_BASE      0x69
#define BH_TERRAIN_COLOR_MAX            0xFFU
#define BH_TERRAIN_DESTRUCT_PARAM_200   0xC8
#define BH_TERRAIN_DESTRUCT_Y_OFFSET    0x14

/* Union converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhTerrainAddrConv {
    uintptr_t addr;
    void *ptr;
} BhTerrainAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhTerrainActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[6];              /* 0x06..0x0B: Intermediate actor bytes */
    s16 root_part_idx;          /* 0x0C: Root articulated part index */
    s16 rot_0E;                 /* 0x0E: Rotation accumulator stepped by 0x100/0x400 */
    u8 data_10[4];              /* 0x10..0x13: Intermediate actor bytes */
    s16 target_x;               /* 0x14: Target doorway X coordinate */
    s16 target_y;               /* 0x16: Target doorway Y coordinate */
    s16 target_z;               /* 0x18: Target doorway Z coordinate */
    u8 type_id;                 /* 0x1A: Actor archetype identifier */
    u8 data_1B[5];              /* 0x1B..0x1F: Intermediate actor bytes */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 phase_24;                /* 0x24: Current behavior phase byte */
    u8 partner_idx;             /* 0x25: Linked partner actor slot index */
    u8 data_26[6];              /* 0x26..0x2B: Intermediate actor bytes */
    s16 timer_2C;               /* 0x2C: Countdown or interpolation timer */
    u8 data_2E[8];              /* 0x2E..0x35: Intermediate actor bytes */
    u8 state_36;                /* 0x36: Sub-state byte cleared on grid hit */
    u8 data_37;                 /* 0x37: Intermediate actor byte */
    s16 target_slot_38;         /* 0x38: Linked vehicle index or 0x64 sentinel */
    u8 data_3A[5];              /* 0x3A..0x3E: Intermediate actor bytes */
    u8 arg_3F;                  /* 0x3F: Parameter forwarded to TerrainCollision_031 */
    u8 data_40[8];              /* 0x40..0x47: Intermediate actor bytes */
    s16 state_48;               /* 0x48: Pending state value (0x30/0xA0/0xC0/0) */
    u8 data_4A[6];              /* 0x4A..0x4F: Trailing actor bytes */
} BhTerrainActor;

/* 0x5C-byte vehicle/player slot entry in gBhState_0011 and pointed to by gBhState_0019. */
typedef struct BhTerrainVehicle {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Orientation and kinematics bytes */
    u8 vehicle_type;            /* 0x1A: Active vehicle type (0 when on foot) */
    u8 data_1B[0x41];           /* 0x1B..0x5B: Remaining vehicle slot bytes */
} BhTerrainVehicle;

/* 0x10-byte articulated part Y-offset entry anchored at gArenaWork_0225. */
typedef struct BhTerrainPartY {
    s16 pos_y;                  /* 0x00: Part local Y offset */
    u8 data_02[0x0E];           /* 0x02..0x0F: Remaining part node bytes */
} BhTerrainPartY;

#endif /* WORLD_TERRAIN_COLLISION_CORE_H */
