#ifndef WORLD_BUILDINGS_AND_DOORS_RENDER_H
#define WORLD_BUILDINGS_AND_DOORS_RENDER_H

#include "common.h"

/* Era identifier for Siberia (used for stage-2 water-level override during map generation). */
#define BH_BLD_RENDER_ERA_SIBERIA               4

/* 5-5-6 RGB packing constants used by BuildingsAnd_086 for radar terrain pixels. */
#define BH_BLD_RENDER_COLOR_MAX_5BIT            0x1FU
#define BH_BLD_RENDER_COLOR_MAX_6BIT            0x3FU
#define BH_BLD_RENDER_COLOR_R_SHIFT             11
#define BH_BLD_RENDER_COLOR_G_SHIFT             6
#define BH_BLD_RENDER_COLOR_U16_MASK            0xFFFFU

/* RGBA5551 color-image fill constants used by BuildingsAnd_088. */
#define BH_BLD_RENDER_RGBA5551_R_MASK           0xF800U
#define BH_BLD_RENDER_RGBA5551_G_MASK           0x07C0U
#define BH_BLD_RENDER_RGBA5551_B_MASK           0x003EU
#define BH_BLD_RENDER_RGBA5551_ALPHA_BIT        1U
#define BH_BLD_RENDER_PHYS_ADDR_MASK            0x1FFFFFFFU

/* F3DEX RDP/RSP display-list command words and bitmasks. */
#define BH_BLD_RENDER_GFX_RDPPIPESYNC_W0        0xE7000000U
#define BH_BLD_RENDER_GFX_SETOTHERMODE_CYC_W0   0xBA001402U
#define BH_BLD_RENDER_GFX_CYC_FILL_W1           0x00300000U
#define BH_BLD_RENDER_GFX_SETCIMG_320_16B_W0    0xFF10013FU
#define BH_BLD_RENDER_GFX_SETFILLCOLOR_W0       0xF7000000U
#define BH_BLD_RENDER_GFX_FILLRECT_W0           0xF6000000U
#define BH_BLD_RENDER_GFX_FILLRECT_COORD_MASK   0x3FFU
#define BH_BLD_RENDER_GFX_FILLRECT_XH_SHIFT     14
#define BH_BLD_RENDER_GFX_FILLRECT_YH_SHIFT     2
#define BH_BLD_RENDER_GFX_VTX_TRI_W0            0x04000C2FU
#define BH_BLD_RENDER_GFX_TRI1_W0               0xBF000000U
#define BH_BLD_RENDER_GFX_TRI1_012_W1           0x00000204U

/* Radar marker triangle geometry and vertex attributes in BuildingsAnd_089. */
#define BH_BLD_RENDER_MARKER_POS_SHIFT          5
#define BH_BLD_RENDER_MARKER_Z_BIAS             0xFF
#define BH_BLD_RENDER_MARKER_HALF_WIDTH         7
#define BH_BLD_RENDER_MARKER_HEIGHT             0x0E
#define BH_BLD_RENDER_MARKER_TEX_MAX            0x0400
#define BH_BLD_RENDER_MARKER_ALPHA              0xFFU
#define BH_BLD_RENDER_MARKER_VTX_COUNT          3U

/* 256x256 terrain tile grid and 64x64 fog/visibility sector map indexing constants. */
#define BH_BLD_RENDER_GRID_MIN                  (-0x80)
#define BH_BLD_RENDER_GRID_MAX                  0x7F
#define BH_BLD_RENDER_GRID_LIMIT                0x80
#define BH_BLD_RENDER_GRID_BIAS                 0x80
#define BH_BLD_RENDER_TILE_ROW_SHIFT            8
#define BH_BLD_RENDER_TILE_HEIGHT_MASK          0x3FU
#define BH_BLD_RENDER_TILE_ROAD_BIT             0x0800U
#define BH_BLD_RENDER_TILE_BLDG_FLAG_BIT        0x0400U
#define BH_BLD_RENDER_TILE_BLDG_KIND_SHIFT      6
#define BH_BLD_RENDER_TILE_BLDG_KIND_MASK       0x0FU
#define BH_BLD_RENDER_TILE_BLDG_SHIFT           15
#define BH_BLD_RENDER_WORLD_TO_TILE_SHIFT       8
#define BH_BLD_RENDER_SECTOR_SHIFT              2
#define BH_BLD_RENDER_SECTOR_ROW_SHIFT          6
#define BH_BLD_RENDER_SECTOR_REVEAL_MASK        0xF0U
#define BH_BLD_RENDER_BLDG_KIND_RANGE_MIN       4
#define BH_BLD_RENDER_BLDG_KIND_RANGE_MAX       0x0C
#define BH_BLD_RENDER_BLDG_KIND_SPECIAL         0x0D

/* Radar map texture generation and directional slope-shading constants. */
#define BH_BLD_RENDER_SLOPE_MIN_DIST            2
#define BH_BLD_RENDER_SLOPE_STEP_SCALE          3.0
#define BH_BLD_RENDER_MAP_PIXEL_COUNT           0x10000
#define BH_BLD_RENDER_MAP_BLOCK_DIM             0x20
#define BH_BLD_RENDER_MAP_BLOCK_MASK            0x1F
#define BH_BLD_RENDER_WATER_LVL_SHIFT           5
#define BH_BLD_RENDER_SIBERIA_WATER_DEFAULT     6
#define BH_BLD_RENDER_SIBERIA_WATER_BASIN       0x20
#define BH_BLD_RENDER_SIBERIA_ERA_IDX           3
#define BH_BLD_RENDER_SIBERIA_STAGE_IDX         2
#define BH_BLD_RENDER_WATER_NOISE_BIAS          2145.0
#define BH_BLD_RENDER_WATER_CLOSE_DIST_SQ       0x14U
#define BH_BLD_RENDER_WATER_MAX_SHADE           300
#define BH_BLD_RENDER_WATER_SHADE_NUM           220000.0
#define BH_BLD_RENDER_LAND_NOISE_BIAS           2345.0
#define BH_BLD_RENDER_LAND_DIST_BIAS            7000.0f
#define BH_BLD_RENDER_LAND_SHADE_NUM            162144.0
#define BH_BLD_RENDER_LAND_SHADE_MAX            0x7FFF
#define BH_BLD_RENDER_COLOR_ROAD_REVEALED       0xFFDFU
#define BH_BLD_RENDER_COLOR_BLDG_SPECIAL        0x528AU
#define BH_BLD_RENDER_COLOR_BLDG_DEFAULT        0x8410U
#define BH_BLD_RENDER_FOG_MAX                   0x100

/* Union converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhBldRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhBldRenderAddrConv;

/* 8-byte F3DEX display-list command slot in gBhState_0023. */
typedef struct BhBldRenderGfxCmd {
    u32 w0;                     /* 0x00: Primary command word */
    u32 w1;                     /* 0x04: Secondary command word */
} BhBldRenderGfxCmd;

/* 16-byte N64 vertex record written to gBhState_0040. */
typedef struct BhBldRenderVtx {
    s16 x;                      /* 0x00: Vertex X position */
    s16 y;                      /* 0x02: Vertex Y position */
    s16 z;                      /* 0x04: Vertex Z position */
    u16 flag;                   /* 0x06: Vertex flag */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Vertex red */
    u8 g;                       /* 0x0D: Vertex green */
    u8 b;                       /* 0x0E: Vertex blue */
    u8 a;                       /* 0x0F: Vertex alpha */
} BhBldRenderVtx;

/* 0x18-byte stage bounding-box record inside gGameData_0370. */
typedef struct BhBldRenderStageBounds {
    s16 min_x;                  /* 0x00: Minimum world X boundary */
    s16 min_z;                  /* 0x02: Minimum world Z boundary */
    s16 max_x;                  /* 0x04: Maximum world X boundary */
    s16 max_z;                  /* 0x06: Maximum world Z boundary */
    u8 data_08[0x10];           /* 0x08: Remaining per-stage descriptor fields */
} BhBldRenderStageBounds;

/* 0x90-byte per-era table of 6 stage bounds entries at gGameData_0370. */
typedef struct BhBldRenderEraStageTable {
    BhBldRenderStageBounds stages[6]; /* 0x00: Per-stage descriptor array */
} BhBldRenderEraStageTable;

#endif /* WORLD_BUILDINGS_AND_DOORS_RENDER_H */
