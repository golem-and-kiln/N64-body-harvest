#ifndef WORLD_TERRAIN_COLLISION_TABLES_H
#define WORLD_TERRAIN_COLLISION_TABLES_H

#include "common.h"

/* Terrain heightmap, ring-buffer, and light-grid dimensions. */
#define BH_TC_GRID_DIM                  19
#define BH_TC_GRID_STRIDE               20
#define BH_TC_RING_ORIGIN_BIAS          0x7F
#define BH_TC_MAP_STRIDE                256
#define BH_TC_MAP_CENTER_OFFSET         0x80
#define BH_TC_PALETTE_ROW_SHIFT         7
#define BH_TC_PALETTE_ROW_BYTES         0x80U
#define BH_TC_SPARKLE_COUNT             64
#define BH_TC_SPARKLE_MOD               60
#define BH_TC_SPARKLE_R_BIAS            20
#define BH_TC_SPARKLE_G_BIAS            5
#define BH_TC_SPARKLE_B_BIAS            25

/* Tile bitmasks and shifts for the 16-bit terrain heightmap. */
#define BH_TC_TILE_HEIGHT_MASK          0x3FU
#define BH_TC_TILE_HEIGHT_SHIFT         5
#define BH_TC_TILE_SUBMERGED_FLAG       0x1000U
#define BH_TC_TILE_DIM_FLAG             0x0800U
#define BH_TC_TILE_ROAD_BACK_FLAG       0x0400U
#define BH_TC_TILE_ROAD_FLAG            0x8000U
#define BH_TC_TILE_TEX_MASK             0x03C0U
#define BH_TC_TILE_ROAD_TEX_VALUE       0x0300U
#define BH_TC_TILE_SCAN_LIMIT           0xFF01U

/* Siberia era water-level exception bounds (TerrainCollision_118). */
#define BH_TC_ERA_SIBERIA               4
#define BH_TC_SIBERIA_DEFAULT_LEVEL     6
#define BH_TC_SIBERIA_BASIN_LEVEL       0x20
#define BH_TC_SIBERIA_MAX_X             0x4C
#define BH_TC_SIBERIA_MIN_Z             0x59
#define BH_TC_SIBERIA_MAX_Z             0x9C

/* Dynamic radial light falloff and line-rasterization constants. */
#define BH_TC_TILE_WORLD_SIZE           256.0f
#define BH_TC_TILE_HALF_ROUND           0x81U
#define BH_TC_TILE_WORLD_SPAN           256
#define BH_TC_LIGHT_MAX_BYTE            0xFF
#define BH_TC_LIGHT_MAX_F               255.0f
#define BH_TC_LIGHT_CLAMP_LIMIT         0x100

/* Terrain normal shading, sky-fade, and camera clip constants. */
#define BH_TC_NORMAL_DELTA_SHIFT        5
#define BH_TC_NORMAL_SPAN_Z_SQ          262144.0f
#define BH_TC_NORMAL_SPAN_Y             512.0f
#define BH_TC_NORMAL_HALF_SCALE         127.5
#define BH_TC_NORMAL_DOT_MIN            1
#define BH_TC_NORMAL_DOT_MAX            0x7F
#define BH_TC_NORMAL_DOT_LIMIT          0x80
#define BH_TC_ERA_COUNT                 5

#define BH_TC_CAM_FOV_ANGLE_RAD         0.5759139f
#define BH_TC_TRIG_HALF_SCALE_D         32768.0
#define BH_TC_TRIG_HALF_SCALE_F         32768.0f
#define BH_TC_CLIP_ANGLE_CLAMP          0x2E39
#define BH_TC_CLIP_DIST_MAX             0x8000U

#define BH_TC_SKY_MODE_HALF             2U
#define BH_TC_SKY_MODE_DARK             3U
#define BH_TC_SKY_MODE_BLACK            4U
#define BH_TC_SKY_HALF_PARAM            0x40
#define BH_TC_SKY_DARK_PARAM            0x96

#define BH_TC_FADE_STAGE_THRESHOLD      0x3DU
#define BH_TC_FADE_STAGE2_BASE          0x3C
#define BH_TC_FADE_STAGE1_STEPS         60.0f
#define BH_TC_FADE_STAGE2_STEPS         15.0f
#define BH_TC_FADE_BLEND_HALF           2.0
#define BH_TC_FADE_HALF_F               2.0f
#define BH_TC_FADE_THREE_QUARTER        0.75

/* Union for converting between 32-bit guest addresses and typed pointers without casts. */
typedef union BhTerrainTableAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhTerrainTableAddrConv;

/* 4-byte RGBA landscape palette entry in gArenaWork_0110. */
typedef struct BhTerrainPaletteColor {
    u8 r;
    u8 g;
    u8 b;
    u8 alpha_03;
} BhTerrainPaletteColor;

/* 3-byte additive RGB light delta per ring cell in gArenaWork_0333. */
typedef struct BhTerrainTableLightDelta {
    u8 r;
    u8 g;
    u8 b;
} BhTerrainTableLightDelta;

/* 19x19 sliding additive terrain light grid anchored at gArenaWork_0333. */
typedef struct BhTerrainTableLightGrid {
    BhTerrainTableLightDelta cells[BH_TC_GRID_DIM][BH_TC_GRID_DIM];
} BhTerrainTableLightGrid;

/* 6-byte cell stored inside the 20x20 terrain ring buffer at gArenaWork_0332. */
typedef struct BhTerrainTableCell {
    u16 tile;
    u8 r;
    u8 g;
    u8 b;
    u8 unused_05;
} BhTerrainTableCell;

/* 0x968-byte sliding terrain ring buffer at gArenaWork_0332. */
typedef struct BhTerrainTableRing {
    BhTerrainTableCell cells[BH_TC_GRID_STRIDE][BH_TC_GRID_STRIDE];
    s8 ring_row;
    s8 ring_col;
    u16 reserved_962;
    u8 origin_x;
    u8 origin_z;
    u8 water_wave_offset;
    u8 reserved_967;
} BhTerrainTableRing;

/* 2-byte sparkle/flash tile coordinate entry in gArenaWork_0328. */
typedef struct BhTerrainTableSparkle {
    u8 tile_x;
    u8 tile_z;
} BhTerrainTableSparkle;

/* Leading world position fields of dynamic radial light ring entries passed to TerrainCollision_113. */
typedef struct BhTerrainLightRingPos {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
} BhTerrainLightRingPos;

/* 12-byte floating-point RGB color multiplier or light direction vector. */
typedef struct BhTerrainRgbF {
    f32 r;
    f32 g;
    f32 b;
} BhTerrainRgbF;

/* Paired dark/bright per-era terrain shade ramp tables (gGameData_0177/0178 and gGameData_0179+). */
typedef struct BhTerrainShadeRampPair {
    BhTerrainRgbF dark[BH_TC_ERA_COUNT];
    BhTerrainRgbF bright[BH_TC_ERA_COUNT];
} BhTerrainShadeRampPair;

#endif /* WORLD_TERRAIN_COLLISION_TABLES_H */
