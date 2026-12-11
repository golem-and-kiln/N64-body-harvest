#ifndef WORLD_BUILDINGS_AND_DOORS_CORE_H
#define WORLD_BUILDINGS_AND_DOORS_CORE_H

#include "common.h"

/* Era identifier for Greece (used for era-specific collapse and door behavior). */
#define BH_BUILDINGS_ERA_GREECE             1

/* Fixed-point and world-space terrain sampling constants. */
#define BH_BUILDINGS_TRIG_SCALE             32768.0
#define BH_BUILDINGS_SLOPE_SAMPLE_DIST      25.0
#define BH_BUILDINGS_SLOPE_BASELINE_DIST    50.0f
#define BH_BUILDINGS_HEIGHT_SHIFT           8
#define BH_BUILDINGS_WORLD_POS_DIV          4
#define BH_BUILDINGS_DEBRIS_OFFSET_DIST     200.0f
#define BH_BUILDINGS_DEBRIS_HEIGHT_ADD      0x32
#define BH_BUILDINGS_WAVE_RIPPLE_SCALE      3.0f

/* Actor status bitmasks stored in BhBuildingsActor.flags (offset 0x20). */
#define BH_BUILDINGS_FLAG_PART_TILT_MODE    0x40000000U
#define BH_BUILDINGS_FLAG_CLEAR_00080000    0x00080000U
#define BH_BUILDINGS_FLAG_INITIALIZED       0x00100000U
#define BH_BUILDINGS_FLAG_ACTIVE_MASK       0x00000600U
#define BH_BUILDINGS_FLAG_BUSY_OR_STEP      0x00001000U
#define BH_BUILDINGS_FLAG_LOCKED_MASK       0x0000F000U
#define BH_BUILDINGS_FLAG_DOOR_OPEN         0x00004000U
#define BH_BUILDINGS_FLAG_ACTIVE_STATE      0x00000100U
#define BH_BUILDINGS_FLAG_TARGET_ACQUIRED   0x00000020U

/* Actor initialization, timer, and state constants. */
#define BH_BUILDINGS_INIT_VAL_10            0x0300
#define BH_BUILDINGS_INIT_VAL_12            0x0140
#define BH_BUILDINGS_PHASE_MOD              10
#define BH_BUILDINGS_TIMER_GREECE           0x64
#define BH_BUILDINGS_TIMER_DEFAULT          0xC8
#define BH_BUILDINGS_TILT_START_TIMER       0x58
#define BH_BUILDINGS_TILT_QUARTER_TURN      0x4000
#define BH_BUILDINGS_TILT_STEP_DIV          12
#define BH_BUILDINGS_PART_RISE_STEP         2
#define BH_BUILDINGS_BASE_COOLDOWN          0x4B0
#define BH_BUILDINGS_COOLDOWN_SCALE_MULT    5
#define BH_BUILDINGS_MIN_PARTNER_TIMER      4
#define BH_BUILDINGS_TARGET_RANGE_DIV       20
#define BH_BUILDINGS_STATE_48_ACTIVE        0xE0
#define BH_BUILDINGS_SLOPE_Z_STEP           0x64

/* World-grid door/rig animation parameters and target sentinels. */
#define BH_BUILDINGS_DOOR_NODE_COUNT        12U
#define BH_BUILDINGS_DOOR_GRID_MODE         1
#define BH_BUILDINGS_GRID_STEP_KIND         6
#define BH_BUILDINGS_WAVE_CMD_COLLAPSE      0x14
#define BH_BUILDINGS_TARGET_NONE            0xFF
#define BH_BUILDINGS_TARGET_SPECIAL         0x100
#define BH_BUILDINGS_ERA_SLOT_NONE          (-1)
#define BH_BUILDINGS_ERA_ENTRIES_PER_ERA    32

/* Collapse VFX, explosion, camera shake, and HUD particle constants. */
#define BH_BUILDINGS_CAM_SHAKE_KIND         4U
#define BH_BUILDINGS_CAM_SHAKE_POWER        0x5A
#define BH_BUILDINGS_GREECE_FX_MASK         7
#define BH_BUILDINGS_DEFAULT_FX_MOD         20
#define BH_BUILDINGS_FX_BRANCH_MASK         3
#define BH_BUILDINGS_FX_RAND_XZ_MOD         128
#define BH_BUILDINGS_FX_RAND_Y_MOD          64
#define BH_BUILDINGS_FX_RAND_XZ_BIAS        0x40
#define BH_BUILDINGS_FX_BLAST_RADIUS        0x32U
#define BH_BUILDINGS_DEBRIS_LIFE            0x12C
#define BH_BUILDINGS_DEBRIS_SPEED           0x14
#define BH_BUILDINGS_DEBRIS_SCALE           0x32U
#define BH_BUILDINGS_DEBRIS_ALPHA           0xFFU
#define BH_BUILDINGS_DEBRIS_COLOR_R         0x88U
#define BH_BUILDINGS_DEBRIS_COLOR_G         0x67U
#define BH_BUILDINGS_DEBRIS_COLOR_B         0x11U
#define BH_BUILDINGS_SPLASH_PARTICLE_SCALE  0x46U
#define BH_BUILDINGS_SPLASH_PARTICLE_TYPE   4U
#define BH_BUILDINGS_SPLASH_PARTICLE_ARG8   0x0CU
#define BH_BUILDINGS_SPLASH_PARTICLE_ARG9   0x80U
#define BH_BUILDINGS_SPLASH_PARTICLE_ALPHA  0xFFU
#define BH_BUILDINGS_FINAL_BLAST_TYPE       6U

/* Escalating damage/camera preset parameters passed by BuildingsAnd_004..007. */
#define BH_BUILDINGS_PRESET1_TIMER          0x1C
#define BH_BUILDINGS_PRESET1_HIT_KIND       1
#define BH_BUILDINGS_PRESET1_END_KIND       2
#define BH_BUILDINGS_PRESET2_TIMER          0x28
#define BH_BUILDINGS_PRESET2_HIT_KIND       2
#define BH_BUILDINGS_PRESET2_END_KIND       4
#define BH_BUILDINGS_PRESET3_TIMER          0x3C
#define BH_BUILDINGS_PRESET3_HIT_KIND       4
#define BH_BUILDINGS_PRESET3_END_KIND       7
#define BH_BUILDINGS_PRESET4_TIMER          0x50
#define BH_BUILDINGS_PRESET4_HIT_KIND       6
#define BH_BUILDINGS_PRESET4_END_KIND       0x0A

/* Player grab/struggle minigame constants in BuildingsAnd_009. */
#define BH_BUILDINGS_GRAB_HEIGHT_OFFSET     10.0f
#define BH_BUILDINGS_GRAB_WIGGLE_THRESHOLD  3
#define BH_BUILDINGS_GRAB_CONTROL_FLAG      0x20
#define BH_BUILDINGS_GRAB_FX_RAND_MOD       120
#define BH_BUILDINGS_GRAB_FX_RAND_BIAS      0x3C
#define BH_BUILDINGS_GRAB_FX_VEL_Y          0x7F
#define BH_BUILDINGS_GRAB_FX_SCALE          0x32U
#define BH_BUILDINGS_GRAB_FX_TYPE           4U
#define BH_BUILDINGS_GRAB_FX_COUNT          3U
#define BH_BUILDINGS_GRAB_FX_ARG9           0x28U
#define BH_BUILDINGS_GRAB_FX_COLOR_G        0xDCU
#define BH_BUILDINGS_GRAB_FX_COLOR_B        0x1EU
#define BH_BUILDINGS_GRAB_FX_ALPHA          0xFFU
#define BH_BUILDINGS_GRAB_ROT_SHIFT_MULT    64
#define BH_BUILDINGS_DEATH_FADE_FRAMES      0x3C

/* Union converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhBuildingsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhBuildingsAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhBuildingsActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    u8 data_08[4];              /* 0x08..0x0B: Intermediate actor fields */
    s16 root_part_idx;          /* 0x0C: Root node index in gArenaWork_0002 (gBhState_0028) */
    s16 rot_step_0E;            /* 0x0E: Rotation/tilt accumulator adjusted during struggle */
    s16 val_10;                 /* 0x10: Collapse state parameter initialized to 0x300 */
    s16 val_12;                 /* 0x12: Collapse state parameter initialized to 0x140 */
    s16 slope_x_14;             /* 0x14: Terrain slope angle sampled along facing axis */
    s16 slope_z_16;             /* 0x16: Terrain slope angle sampled along lateral axis */
    u8 data_18[2];              /* 0x18..0x19: Intermediate actor bytes */
    u8 type_id;                 /* 0x1A: Actor archetype index (0x68-byte stride) */
    u8 data_1B[5];              /* 0x1B..0x1F: Intermediate actor bytes */
    u32 flags;                  /* 0x20: Actor state and status bitmask */
    u8 data_24;                 /* 0x24: Auxiliary status byte */
    u8 partner_idx;             /* 0x25: Linked partner actor index in gBhState_0007 */
    s8 rand_phase_26;           /* 0x26: Random phase offset (0..9) */
    u8 data_27[5];              /* 0x27..0x2B: Intermediate actor bytes */
    s16 state_timer;            /* 0x2C: Collapse or cooldown countdown timer */
    u8 data_2E[8];              /* 0x2E..0x35: Intermediate actor bytes */
    u8 state_36;                /* 0x36: Sub-state byte cleared on collapse init */
    u8 data_37;                 /* 0x37: Auxiliary sub-state byte */
    s16 target_actor_38;        /* 0x38: Acquired target or partner actor index */
    u8 data_3A[2];              /* 0x3A..0x3B: Auxiliary target bytes */
    s8 init_fx_pending_3C;      /* 0x3C: Pending initial collapse debris/wave burst flag */
    s8 era_slot_3D;             /* 0x3D: Era table entry index (-1 when unassigned) */
    u8 data_3E[10];             /* 0x3E..0x47: Intermediate actor bytes */
    s16 state_48;               /* 0x48: Door/interaction state halfword set to 0xE0 */
    u8 data_4A[6];              /* 0x4A..0x4F: Trailing actor bytes */
} BhBuildingsActor;

/* Byte-level view of a linked partner actor in gBhState_0007 exposing byte 0x39. */
typedef struct BhBuildingsPartnerActor {
    u8 data_00[0x20];           /* 0x00..0x1F: Preceding partner fields */
    u32 flags;                  /* 0x20: Partner status bitmask */
    u8 data_24[0x15];           /* 0x24..0x38: Intermediate partner bytes */
    u8 grid_arg_39;             /* 0x39: World-grid trigger parameter passed to WorldGrid_062 */
    u8 data_3A[0x16];           /* 0x3A..0x4F: Trailing partner bytes */
} BhBuildingsPartnerActor;

/* 0x10-byte articulated part node entry in gArenaWork_0002. */
typedef struct BhBuildingsPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u8 data_06[2];              /* 0x06..0x07: Intermediate node bytes */
    u16 rot_x_08;               /* 0x08: Local X rotation halfword */
    u16 rot_z_0A;               /* 0x0A: Local Z rotation halfword */
    s8 child_idx;               /* 0x0C: First child part index */
    s8 sibling_idx;             /* 0x0D: Next sibling part index */
    u8 data_0E[2];              /* 0x0E..0x0F: Trailing node bytes */
} BhBuildingsPartNode;

/* 0x68-byte actor archetype tail record anchored at gArenaWork_0011 (+0x0C of archetype). */
typedef struct BhBuildingsArchetypeTail {
    s16 blast_radius_00;        /* 0x00: Explosion/blast radius (gArenaWork_0011) */
    u8 data_02[0x0A];           /* 0x02..0x0B: Intermediate archetype fields */
    u32 name_ptr_0C;            /* 0x0C: 32-bit virtual pointer to debug name (gArenaWork_0812) */
    u8 data_10[0x35];           /* 0x10..0x44: Intermediate archetype fields */
    u8 scale_45;                /* 0x45: Cooldown and range scale byte (gArenaWork_0817) */
    u8 data_46[0x22];           /* 0x46..0x67: Trailing archetype fields */
} BhBuildingsArchetypeTail;

/* Active player/vehicle entity prefix referenced by gBhState_0019. */
typedef struct BhBuildingsPlayerSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x16];           /* 0x06..0x1B: Intermediate player/vehicle fields */
    s16 health;                 /* 0x1C: Current player/vehicle health counter */
} BhBuildingsPlayerSlot;

/* 0x10-byte per-era activation entry in gGameData_0359. */
typedef struct BhBuildingsEraEntry {
    s16 active_flag;            /* 0x00: Nonzero when the era slot is active */
    u8 data_02[0x0E];           /* 0x02..0x0F: Remaining era entry bytes */
} BhBuildingsEraEntry;

/* 0x200-byte per-era table slice in gGameData_0359. */
typedef struct BhBuildingsEraTable {
    BhBuildingsEraEntry entries[BH_BUILDINGS_ERA_ENTRIES_PER_ERA];
} BhBuildingsEraTable;

#endif /* WORLD_BUILDINGS_AND_DOORS_CORE_H */
