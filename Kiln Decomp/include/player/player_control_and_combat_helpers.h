#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_HELPERS_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_HELPERS_H

#include "common.h"
#include "types/bh_structs.h"

/* LCG constants used for deterministic per-tile terrain height jitter in PlayerControl_013. */
#define BH_TERRAIN_JITTER_LCG_MUL      0x41C64E6DU
#define BH_TERRAIN_JITTER_LCG_ADD      0x3039U
#define BH_TERRAIN_JITTER_SHIFT_HI     16
#define BH_TERRAIN_JITTER_COORD_SHIFT  4

/* 256x256 terrain tile grid dimensions, masks, and crater deformation parameters. */
#define BH_TILE_GRID_COLS              256
#define BH_TILE_GRID_HALF              0x80
#define BH_TILE_GRID_MIN_COORD         (-0x80)
#define BH_TILE_GRID_MAX_COORD         0x80
#define BH_TILE_CLAMP_MIN              (-0x7F)
#define BH_TILE_CLAMP_MAX              0x80
#define BH_TILE_HEIGHT_MASK            0x3FU
#define BH_TILE_HEIGHT_MAX             0x3F
#define BH_TILE_PRESERVE_MASK          0xFFC0U
#define BH_TILE_COORD_SHIFT            8

/* Crater region bounds and animation parameters (PlayerControl_015..PlayerControl_019). */
#define BH_CRATER_SUBSTATE_PAUSED      2
#define BH_CRATER_ACTIVE_WAKE_MODE     1
#define BH_CRATER_VEHICLE_WAKE_RANGE   0x60
#define BH_CRATER_VEHICLE_WAKE_FLAG    0x0001U
#define BH_CRATER_PATCH_SPAN           0x60
#define BH_CRATER_PATCH_HALF           0x30
#define BH_CRATER_PATCH_CLAMP_LIMIT    0x20
#define BH_CRATER_PATCH_LOW_OFFSET     0xB0
#define BH_CRATER_RING_SCALE           2.0f
#define BH_CRATER_DURATION_DEFAULT     0x76
#define BH_CRATER_DURATION_SMALL       0x12
#define BH_CRATER_DURATION_SHORT       2
#define BH_CRATER_DURATION_WIDE        0x46
#define BH_CRATER_DEFAULT_DEPTH        0x1F
#define BH_CRATER_GROWTH_INIT          0.7f
#define BH_CRATER_GROWTH_SMALL         3.2f
#define BH_CRATER_GROWTH_SHORT         1.0f
#define BH_CRATER_GROWTH_WIDE          2.0f
#define BH_CRATER_GROWTH_ACCEL         1.022
#define BH_CRATER_STATE_WIDE           1
#define BH_CRATER_STATE_SMALL          3
#define BH_CRATER_STATE_SHORT          5

/* Direct 2x2 tile stamp bitmasks and surface checks for PlayerControl_018. */
#define BH_CRATER_STAMP_ERA            1
#define BH_CRATER_STAMP_SURFACE_TYPE   0x12U
#define BH_TILE_SHAPE_MASK             0x03C0U
#define BH_TILE_CRATER_SHAPE           0x02C0U
#define BH_TILE_FLAG_10                0x0400U
#define BH_TILE_FLAG_13                0x2000U
#define BH_TILE_FLAG_14                0x4000U
#define BH_TILE_FLAG_15                0x8000U
#define BH_CRATER_STAMP_HEIGHT         0x1BU

/* Camera frustum / visibility culling constants (PlayerControl_020..PlayerControl_022). */
#define BH_CULL_FULL_FOV_SENTINEL      (-0x8000)
#define BH_CULL_YAW_QUADRANT_LIMIT     0x4000
#define BH_CULL_YAW_HALF_TURN          0x8000
#define BH_CULL_YAW_BASE_OFFSET        0x4000
#define BH_CULL_POINT_MAX_DIST         0x1194
#define BH_CULL_SPHERE_MAX_DIST        0x0FA0
#define BH_CULL_TRIG_SCALE_D           32768.0
#define BH_CULL_HALFWORD_MASK          0xFFFF

/* Land-ring particle pool capacity and bitmask (PlayerControl_023..PlayerControl_024). */
#define BH_LAND_RING_MAX_SLOTS         0x0F
#define BH_LAND_RING_SLOT_FREE         0U
#define BH_BYTE_MASK                   0xFF

/* Crater creation modes dispatched by PlayerControl_018. */
typedef enum BhCraterMode {
    BH_CRATER_MODE_SMALL = 0,       /* Expanding small crater centered on tile */
    BH_CRATER_MODE_TILE_STAMP = 1,  /* Direct 2x2 tile stamp on Era 1 surface type 0x12 */
    BH_CRATER_MODE_PLAYER_SCALE = 2 /* Short 2-tick crater seeded by player ground height */
} BhCraterMode;

/* Bounding-box sample points evaluated by PlayerControl_022. */
typedef enum BhCullBoxProbe {
    BH_CULL_PROBE_CENTER = 0,
    BH_CULL_PROBE_TOP_LEFT = 1,
    BH_CULL_PROBE_TOP_RIGHT = 2,
    BH_CULL_PROBE_BOTTOM_LEFT = 3,
    BH_CULL_PROBE_BOTTOM_RIGHT = 4,
    BH_CULL_PROBE_COUNT = 5
} BhCullBoxProbe;

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhPlayerCtrlAddrConv {
    uintptr_t addr;
    void *ptr;
} BhPlayerCtrlAddrConv;

/* 0x10-byte surface terrain height jitter entry in gBhConst_0216. */
typedef struct BhPlayerCtrlTerrainNoise {
    u8 data_00[0x08];   /* 0x00..0x07: Leading surface descriptor bytes */
    s16 mod_range_08;   /* 0x08: Modulo divisor for pseudo-random height variation */
    s16 bias_0A;        /* 0x0A: Height bias subtracted after jitter */
    u8 data_0C[0x04];   /* 0x0C..0x0F: Trailing surface descriptor bytes */
} BhPlayerCtrlTerrainNoise;

/* 0x5C-byte dynamic vehicle/actor slot in gBhState_0011. */
typedef struct BhPlayerCtrlVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x1A];   /* 0x06..0x1F: Intermediate vehicle fields */
    u16 flags_20;       /* 0x20: Vehicle status flags (bit 0 = wake/active) */
    u8 data_22[0x3A];   /* 0x22..0x5B: Remaining vehicle slot fields */
} BhPlayerCtrlVehicleSlot;

/* Leading world position fields of the active player/vehicle record at gBhState_0019. */
typedef struct BhPlayerCtrlEntityPos {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
} BhPlayerCtrlEntityPos;

/* Leading floating-point position fields of the camera/player anchor at gBhState_0214. */
typedef struct BhPlayerCtrlCamAnchor {
    f32 pos_x;          /* 0x00: Anchor world X coordinate */
    f32 pos_y;          /* 0x04: Anchor world Y coordinate */
    f32 pos_z;          /* 0x08: Anchor world Z coordinate */
} BhPlayerCtrlCamAnchor;

/* Per-era fog near/far range entry in gBhConst_0009 (4 bytes). */
typedef struct BhPlayerCtrlFogRange {
    s16 near_dist;      /* 0x00: Fog near distance */
    s16 far_dist;       /* 0x02: Fog far distance */
} BhPlayerCtrlFogRange;

/* Per-era sky/fog RGB entry in gBhConst_0013 (4 bytes). */
typedef struct BhPlayerCtrlSkyColor {
    u8 r;               /* 0x00: Red channel */
    u8 g;               /* 0x01: Green channel */
    u8 b;               /* 0x02: Blue channel */
    u8 fog_param;       /* 0x03: Era fog density/flag byte */
} BhPlayerCtrlSkyColor;

/* 0x12-byte land-ring visual effect slot in gArenaWork_0335 (15 slots max). */
typedef struct BhPlayerCtrlLandRing {
    s16 coord_00;       /* 0x00: Origin X coordinate */
    s16 coord_02;       /* 0x02: Origin Z/Y coordinate */
    s16 param_04;       /* 0x04: Initial size/radius parameter A */
    s16 param_06;       /* 0x06: Initial size/radius parameter B */
    u8 state_08;        /* 0x08: Effect mode/type (0 = inactive/free slot) */
    u8 color_r;         /* 0x09: Red color component */
    u8 color_g;         /* 0x0A: Green color component */
    u8 color_b;         /* 0x0B: Blue color component */
    s16 param_0C;       /* 0x0C: Expansion/lifetime parameter A */
    s16 param_0E;       /* 0x0E: Expansion/lifetime parameter B */
    u16 flags_10;       /* 0x10: Effect flags */
} BhPlayerCtrlLandRing;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_HELPERS_H */
