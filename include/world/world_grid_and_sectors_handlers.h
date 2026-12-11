#ifndef WORLD_WORLD_GRID_AND_SECTORS_HANDLERS_H
#define WORLD_WORLD_GRID_AND_SECTORS_HANDLERS_H

#include "common.h"

/* Actor pool limits, sentinels, and bitmasks. */
#define BH_WG_ACTOR_NONE                0xFF
#define BH_WG_ACTOR_PLAYER_TARGET       0x100
#define BH_WG_PART_INVALID              (-1)
#define BH_WG_BYTE_MASK                 0xFFU
#define BH_WG_WORD_MASK                 0xFFFFU

/* Actor type and subtype filters for proximity scanning in WorldGrid_079. */
#define BH_WG_ACTOR_TYPE_NONE           0U
#define BH_WG_ACTOR_TYPE_HUMAN          1U
#define BH_WG_SUBTYPE_EXCLUDED_3        3U
#define BH_WG_SUBTYPE_EXCLUDED_4        4U
#define BH_WG_SUBTYPE_EXCLUDED_13       0x13U
#define BH_WG_SUBTYPE_EXCLUDED_1D       0x1DU
#define BH_WG_ERA_RANGE_CAP             4
#define BH_WG_ERA_SCALE_COUNT           3

/* Tile grid coordinate conversion and 3x3 neighborhood traversal constants. */
#define BH_WG_TILE_SHIFT                8
#define BH_WG_SUBTILE_MAX               0xFF
#define BH_WG_NEIGHBOR_GRID_DIM         3

/* Diagonal quadrant bitmasks for WorldGrid_083 (producing bits 0x02, 0x08, 0x20, 0x80). */
#define BH_WG_DIAG_EAST_OR_NORTH_MASK   0x88
#define BH_WG_DIAG_SOUTH_OR_WEST_MASK   0x22
#define BH_WG_DIAG_CLEAR_NW_MASK        0xA0
#define BH_WG_DIAG_CLEAR_SE_MASK        0x0A

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhWgAddrBridge {
    uintptr_t addr;
    void *ptr;
} BhWgAddrBridge;

/* 0x10-byte articulated part pose/interpolation state in gArenaWork_0002 and gArenaWork_0226. */
typedef struct BhWgPartPose {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    s16 rot_x;                  /* 0x06: Local X rotation */
    s16 rot_y;                  /* 0x08: Local Y rotation */
    s16 rot_z;                  /* 0x0A: Local Z rotation */
    u8 move_pos_flag;           /* 0x0C: Target flag enabling pos_x/y/z interpolation */
    u8 move_rot_flag;           /* 0x0D: Target flag enabling rot_y/z interpolation */
    s16 anim_steps;             /* 0x0E: Remaining interpolation ticks (0 when idle) */
} BhWgPartPose;

/* 0x50-byte dynamic actor slot entry in gBhState_0007. */
typedef struct BhWgActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    u8 data_02[2];              /* 0x02..0x03: World Y coordinate bytes */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Orientation, speed, and part root fields */
    u8 type_id;                 /* 0x1A: Actor/species archetype ID (0 on foot for player) */
    u8 data_1B[9];              /* 0x1B..0x23: Health, cooldown, and status flags */
    u8 subtype_24;              /* 0x24: Actor subtype ID */
    u8 data_25[3];              /* 0x25..0x27: Linked actor and auxiliary bytes */
    s8 target_tile_x_28;        /* 0x28: Selected neighbor tile X coordinate */
    s8 target_tile_z_29;        /* 0x29: Selected neighbor tile Z coordinate */
    u8 data_2A[0x0C];           /* 0x2A..0x35: Navigation and history fields */
    u8 anim_step_36;            /* 0x36: Primary keyframe sequence step / toggle index */
    u8 data_37[0x14];           /* 0x37..0x4A: Target, zone, and timer fields */
    u8 anim_phase_4B;           /* 0x4B: Secondary keyframe sequence step index */
    u8 data_4C[4];              /* 0x4C..0x4F: Trailing actor state bytes */
} BhWgActorSlot;

/* 0x68-byte actor species descriptor entry in gArenaWork_0810. */
typedef struct BhWgActorSpec {
    u32 hit_radius_sq;          /* 0x00: Squared collision reach threshold */
    u8 data_04[0x64];           /* 0x04..0x67: Remaining species parameters */
} BhWgActorSpec;

/* 12-byte table of early-era player detection scale factors at gGameData_0054. */
typedef struct BhWgEraRangeScales {
    f32 scale[BH_WG_ERA_SCALE_COUNT];
} BhWgEraRangeScales;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_HANDLERS_H */
