#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_CORE_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_CORE_H

#include "common.h"

/* Terrain ring-buffer grid dimensions and heightmap constants. */
#define BH_PC_GRID_DIM                 19
#define BH_PC_GRID_STRIDE              20
#define BH_PC_QUAD_DIM                 18
#define BH_PC_RING_LAST_IDX            18
#define BH_PC_MAP_STRIDE               256
#define BH_PC_TILE_HEIGHT_MASK         0x3FU
#define BH_PC_TILE_HEIGHT_SHIFT        5
#define BH_PC_TILE_DIM_FLAG            0x800U
#define BH_PC_TILE_ROAD_FLAG           0x8000U
#define BH_PC_TILE_ROAD_BACK_FLAG      0x400U
#define BH_PC_TILE_TEX_MASK            0x3C0U
#define BH_PC_TILE_TEX_SHIFT           6
#define BH_PC_TILE_SHIFT_S_MASK        0x4000U
#define BH_PC_TILE_SHIFT_S_SHIFT       14
#define BH_PC_TILE_SHIFT_T_MASK        0x2000U
#define BH_PC_TILE_SHIFT_T_SHIFT       13
#define BH_PC_TILE_WORLD_OFFSET        0x80
#define BH_PC_TILE_WORLD_SCALE_SHIFT   8

/* Sparkle / dynamic terrain lighting buffer constants. */
#define BH_PC_SPARKLE_COUNT            64
#define BH_PC_SPARKLE_MOD              60
#define BH_PC_SPARKLE_R_BIAS           20
#define BH_PC_SPARKLE_G_BIAS           5
#define BH_PC_SPARKLE_B_BIAS           25
#define BH_PC_LIGHT_CLAMP_MAX          255

/* Road entry table capacity and sector rendering bucket counts. */
#define BH_PC_ROAD_ENTRY_CAP           0x90
#define BH_PC_TEX_BUCKET_COUNT         8
#define BH_PC_SECTOR_BUCKET_CAP        16
#define BH_PC_ROAD_BUCKET_CAP          289
#define BH_PC_ROAD_BATCH_MAX           8
#define BH_PC_SECTOR_SMALL_RECT_MAX    12
#define BH_PC_SECTOR_STD_DIM           4
#define BH_PC_SECTOR_VTX_STRIDE        18
#define BH_PC_SECTOR_VTX_BASE_IDX      4

/* Terrain vertex skirt bounds, wave animation, and surface types. */
#define BH_PC_SKIRT_POS_PAD            0x701
#define BH_PC_SKIRT_NEG_PAD            0x901
#define BH_PC_WATER_LOW_OFFSET         0x46
#define BH_PC_WATER_HIGH_OFFSET        0x3C
#define BH_PC_WAVE_TIME_SCALE          900
#define BH_PC_WAVE_TILE_PHASE          0x58AC
#define BH_PC_TRIG_SCALE               32768.0
#define BH_PC_SURFACE_WATER            0x10U
#define BH_PC_SURFACE_COMET_ALT        0x14U
#define BH_PC_SURFACE_JAVA_LAVA        0x15U
#define BH_PC_RIPPLE_AMP_DEFAULT       0x1E
#define BH_PC_RIPPLE_AMP_COMET         0x28
#define BH_PC_RIPPLE_AMP_JAVA_LAVA     0x50
#define BH_PC_CULL_MARGIN              0x100
#define BH_PC_VTX_ALPHA_OPAQUE         0xFFU

/* F3DEX / RDP display list command words for terrain and road rendering. */
#define BH_PC_K0_PHYS_MASK             0x1FFFFFFFU
#define BH_PC_GFX_SP_VTX_BASE          0x04000000U
#define BH_PC_GFX_SP_VTX_OFFSET4       0x04080000U
#define BH_PC_GFX_SP_2TRIS             0xB1000000U
#define BH_PC_GFX_DP_SETTIMG_CI4       0xFD500000U
#define BH_PC_GFX_DP_SETTIMG_TLUT      0xFD100000U
#define BH_PC_GFX_DP_SETTILE_LOAD_CI4  0xF5500000U
#define BH_PC_GFX_DP_SETTILE_LOAD_TLUT 0xF5000100U
#define BH_PC_GFX_DP_SETTILE_DRAW_BASE 0xF5480800U
#define BH_PC_GFX_DP_LOADSYNC          0xE6000000U
#define BH_PC_GFX_DP_PIPESYNC          0xE7000000U
#define BH_PC_GFX_DP_TILESYNC          0xE8000000U
#define BH_PC_GFX_DP_LOADBLOCK_TILE7   0xF3000000U
#define BH_PC_GFX_DP_LOADBLOCK_32X32   0x073FF200U
#define BH_PC_GFX_DP_LOADTLUT_TILE7    0xF0000000U
#define BH_PC_GFX_DP_LOADTLUT_256      0x073FC000U
#define BH_PC_GFX_DP_SETTILESIZE_32X32 0x0007C0FCU
#define BH_PC_GFX_DP_SETTILESIZE       0xF2000000U
#define BH_PC_GFX_TILE7_FMT            0x07000000U
#define BH_PC_TEX_STRIDE_SHIFT         11
#define BH_PC_ROAD_FRONT_TEX_OFFSET    0x4000U

/* Era identifiers used for terrain UV ripple effects and initialization. */
typedef enum BhPlayerEra {
    BH_PC_ERA_GREECE  = 1,
    BH_PC_ERA_JAVA    = 2,
    BH_PC_ERA_AMERICA = 3,
    BH_PC_ERA_SIBERIA = 4,
    BH_PC_ERA_COMET   = 5
} BhPlayerEra;

/* Union for converting between 32-bit guest addresses and typed pointers without casts. */
typedef union BhPlayerAddrConv {
    u32 u32_val;
    s32 s32_val;
    uintptr_t addr;
    void *ptr;
} BhPlayerAddrConv;

/* 64-bit RSP/RDP display list command entry. */
typedef struct PlayerControlAndBhGfxCmd {
    u32 word0;
    u32 word1;
} PlayerControlAndBhGfxCmd;

/* 16-byte N64 RSP terrain vertex entry. */
typedef struct BhTerrainVtx {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhTerrainVtx;

/* 6-byte cell stored inside the 20x20 terrain ring buffer at gArenaWork_0332. */
typedef struct BhTerrainCell {
    u16 tile;
    u8 r;
    u8 g;
    u8 b;
    u8 unused_05;
} BhTerrainCell;

/* 0x968-byte sliding terrain ring buffer at gArenaWork_0332. */
typedef struct BhTerrainRing {
    BhTerrainCell cells[BH_PC_GRID_STRIDE][BH_PC_GRID_STRIDE];
    s8 ring_row;
    s8 ring_col;
    u16 reserved_962;
    u8 origin_x;
    u8 origin_z;
    u8 water_wave_offset;
    u8 reserved_967;
} BhTerrainRing;

/* 3-byte additive RGB light delta per ring cell at gArenaWork_0333. */
typedef struct BhTerrainLightDelta {
    u8 r;
    u8 g;
    u8 b;
} BhTerrainLightDelta;

/* 2-byte sparkle/flash tile coordinate entry in gArenaWork_0328. */
typedef struct BhSparkleCoord {
    u8 tile_x;
    u8 tile_z;
} BhSparkleCoord;

/* 8-byte road/overlay quad entry in gArenaWork_0323. */
typedef struct BhRoadEntry {
    u32 vtx_addr;
    u8 tex_slot;
    u8 shift_s;
    u8 shift_t;
    u8 reserved_07;
} BhRoadEntry;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_CORE_H */
