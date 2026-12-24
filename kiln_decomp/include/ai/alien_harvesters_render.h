#ifndef AI_ALIEN_HARVESTERS_RENDER_H
#define AI_ALIEN_HARVESTERS_RENDER_H

#include "common.h"

/* Fixed-point trig scaling, tile grid geometry, and vehicle slot constants. */
#define BH_HARVESTER_TRIG_SCALE                  32768.0
#define BH_HARVESTER_HALF_SPAN_50                50.0
#define BH_HARVESTER_FULL_SPAN_100               100.0f
#define BH_HARVESTER_SPAN_SCALE_1_5              1.5
#define BH_HARVESTER_SLOPE_SCALE                 8.0f

#define BH_HARVESTER_HEIGHT_SHIFT                8
#define BH_HARVESTER_CELL_MASK                   0xFF
#define BH_HARVESTER_CELL_MAX                    0xFF
#define BH_HARVESTER_TILE_GRID_COLS              256
#define BH_HARVESTER_TILE_HEIGHT_MASK            0x3F

#define BH_HARVESTER_VEHICLE_SLOT_COUNT          128

/* Vehicle archetype flags at offset 0x4C in gArenaWork_0017. */
#define BH_HARVESTER_TYPE_FLAG_SKIP_FLOOR_CLAMP  0x0100U

/* Vehicle slot state flags at offset 0x20 in gBhState_0011. */
#define BH_HARVESTER_SLOT_FLAG_SURFACE_ALT       0x0004U
#define BH_HARVESTER_SLOT_FLAG_COLLISION_CLEAR   0x0040U
#define BH_HARVESTER_SLOT_FLAG_SURFACE_PRIMARY   0x0800U
#define BH_HARVESTER_SLOT_FLAG_ACTIVE_LISTED     0x8000U

/* Global arena bitflags in gArenaWork_0031. */
#define BH_HARVESTER_ARENA_FLAG_PLAYER_ADJUST    0x0400
#define BH_HARVESTER_ARENA_FLAG_REBUILD_SLOTS    0x2000

/* Union for converting a 32-bit guest virtual address to a host pointer without casts. */
typedef union BhHarvesterAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHarvesterAddrConv;

/* 0x5C-byte vehicle slot entry in gBhState_0011 (ending at gBhState_0463). */
typedef struct AlienHarvestersRenderBhHarvesterVehicleSlot {
    s16 pos_x;                   /* 0x00: World X position */
    s16 pos_y;                   /* 0x02: World Y position */
    s16 pos_z;                   /* 0x04: World Z position */
    u8 data_06[0x14];            /* 0x06..0x19: Unidentified vehicle slot fields */
    u8 type_id;                  /* 0x1A: Index into 0x70-byte gArenaWork_0017 table */
    u8 data_1B[5];               /* 0x1B..0x1F: Unidentified vehicle slot fields */
    u16 flags_20;                /* 0x20: Vehicle slot state bitmask */
    u8 data_22[0x3A];            /* 0x22..0x5B: Remaining vehicle slot fields */
} AlienHarvestersRenderBhHarvesterVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct AlienHarvestersRenderBhHarvesterVehicleTypeInfo {
    u8 data_00[0x4C];            /* 0x00..0x4B: Unidentified archetype fields */
    u32 flags_4C;                /* 0x4C: Archetype behavior flags (bit 0x100 skips floor clamp) */
    u8 data_50[0x20];            /* 0x50..0x6F: Remaining archetype fields */
} AlienHarvestersRenderBhHarvesterVehicleTypeInfo;

#endif /* AI_ALIEN_HARVESTERS_RENDER_H */
