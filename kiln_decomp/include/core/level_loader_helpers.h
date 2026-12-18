#ifndef CORE_LEVEL_LOADER_HELPERS_H
#define CORE_LEVEL_LOADER_HELPERS_H

#include "common.h"

/* Level table DMA sizes and alignment constants. */
#define BH_LOADER_ROM_ALIGN_BYTES       0x10U
#define BH_LOADER_ROM_ALIGN_MASK        0x0FU
#define BH_LOADER_TRIGGER_HDR_BYTES     4U
#define BH_LOADER_THREAD_PRI_BOOST      4
#define BH_LOADER_LAND_VEHICLE_MAGIC    0x3039U
#define BH_LOADER_TREE_STRUCT_SHIFT     5U

/* Expected unpacked/raw byte sizes for level data tables. */
#define BH_TABLE_SIZE_POST_DATA         0x20000U
#define BH_TABLE_SIZE_TEX_BLOCK_MAP     0x1000U
#define BH_TABLE_SIZE_LANDSCAPE_COLS    0x4000U
#define BH_TABLE_SIZE_LANDSCAPE_PAL     0x400U
#define BH_TABLE_SIZE_TREE_STRUCTS      0x2000U
#define BH_TABLE_SIZE_TREES             0x1000U
#define BH_TABLE_SIZE_TREE_GFX          0x40U
#define BH_TABLE_SIZE_WATER_HEIGHT      0x8U
#define BH_TABLE_SIZE_WATER_SHIFT       5U
#define BH_TABLE_SIZE_BUILDING_TYPES    0x400U
#define BH_TABLE_SIZE_BUILDINGS         0x17E8U
#define BH_TABLE_SIZE_TRIGGERS          0xC00U
#define BH_TABLE_CHECK_TRIGGERS         0xD00U
#define BH_TABLE_SIZE_NEXT_TRIGGER      0x8U
#define BH_TABLE_SIZE_WAVE_DATA         0xF00U
#define BH_TABLE_SIZE_VEH_START_INFOS   0x900U
#define BH_TABLE_SIZE_MISSIONS          0x800U
#define BH_TABLE_SIZE_TERRAIN_TEX       0x30000U
#define BH_TABLE_SIZE_TERRAIN_CMAP      0x1800U
#define BH_TABLE_SIZE_SKY_BACKDROP      0xA000U
#define BH_TABLE_SIZE_SKY_CMAP          0x200U
#define BH_TABLE_SIZE_TYPE_ARRAY        0x1380U
#define BH_TABLE_SIZE_LAND_VEHICLES     0x930U
#define BH_TABLE_SIZE_SIGNPOST_DATA     0x60U
#define BH_TABLE_SIZE_SIGN_STRINGS      0xC00U
#define BH_TABLE_STRIDE_SIGN_LANG       0xD00U
#define BH_TABLE_SIZE_SIGN_OFFSETS      0x100U
#define BH_TABLE_SIZE_COMMS_MSGS        0x1800U
#define BH_TABLE_STRIDE_COMMS_LANG      0x1900U
#define BH_TABLE_SIZE_COMMS_OFFSETS     0x100U
#define BH_TABLE_SIZE_COMMS_SENTENCES   0x40U
#define BH_TABLE_SIZE_DOORS             0x280U
#define BH_TABLE_SIZE_BC_POINTS         0x528U

/* Valid mission table version/format tag bytes. */
#define BH_MISSION_TAG_90               0x90U
#define BH_MISSION_TAG_A8               0xA8U
#define BH_MISSION_TAG_B0               0xB0U

/* Post heightmap grid parity-bit decoding constants (255x255 tiles in 256-wide stride). */
#define BH_POST_GRID_DIM                0xFFU
#define BH_POST_GRID_STRIDE             0x100U
#define BH_POST_ROW_PARITY_SHIFT        13U
#define BH_POST_COL_PARITY_SHIFT        14U

/* Language IDs stored in gBhConst_0029 for selecting localized level string banks. */
typedef enum BhLoaderLanguage {
    BH_LOADER_LANG_ENGLISH = 0,
    BH_LOADER_LANG_FRENCH  = 1,
    BH_LOADER_LANG_GERMAN  = 2
} BhLoaderLanguage;

/* Typed function-pointer adapters for shared declarations with incomplete prototypes. */
typedef u32 (*BhLoaderDmaRawFn)(void *dst, u32 rom_src, u32 size);
typedef u32 (*BhLoaderDmaAlignedFn)(void *dst, u32 rom_src);
typedef s32 (*BhLoaderSetThreadPriFn)(void *thread, s32 priority);

/* Union for converting between addresses, data pointers, and entrypoints without casts. */
typedef union BhLoaderAddrConv {
    uintptr_t addr;
    void *ptr;
    s32 (*overlay_entry)(s32 state);
} BhLoaderAddrConv;

#endif /* CORE_LEVEL_LOADER_HELPERS_H */
