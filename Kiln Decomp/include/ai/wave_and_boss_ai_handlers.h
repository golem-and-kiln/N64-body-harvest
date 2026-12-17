#ifndef AI_WAVE_AND_BOSS_AI_HANDLERS_H
#define AI_WAVE_AND_BOSS_AI_HANDLERS_H

#include "common.h"

/* Inventory, weapon wheel, and ammo array bounds and special values. */
#define BH_WAVE_INV_SLOT_COUNT          7
#define BH_WAVE_AMMO_SLOT_COUNT         20
#define BH_WAVE_WEAPON_TABLE_COUNT      13
#define BH_WAVE_WEAPON_SPRITE_START     2
#define BH_WAVE_WEAPON_SPRITE_END       11
#define BH_WAVE_WEAPON_DEFAULT          1
#define BH_WAVE_WEAPON_PLAYER_MIN       2
#define BH_WAVE_WEAPON_PLAYER_MAX       6
#define BH_WAVE_WEAPON_VEH_PRIMARY      0x0B
#define BH_WAVE_WEAPON_VEH_SECONDARY    0x0C
#define BH_WAVE_WEAPON_SPECIAL_MIN      0x0D
#define BH_WAVE_AMMO_UNLIMITED          (-0x8000)

/* Vehicle archetype types, flags, and weapon table indices. */
#define BH_WAVE_VEH_TYPE_ON_FOOT        0U
#define BH_WAVE_VEH_TYPE_6              6U
#define BH_WAVE_VEH_TYPE_8              8U
#define BH_WAVE_VEH_TYPE_SPECIAL_19     0x13U
#define BH_WAVE_VEH_FLAG_KEEP_WHEEL     0x04000000U

/* Era-specific initialization flags in gBhState_0210. */
#define BH_WAVE_INIT_FLAG_ALT_WEAPONS   0x04U
#define BH_WAVE_INIT_FLAG_EXTRA_ITEMS   0x10U

/* Weapon slot indices within the global weapon ID and HUD sprite tables. */
#define BH_WAVE_SLOT_IDX_2              2
#define BH_WAVE_SLOT_IDX_3              3
#define BH_WAVE_SLOT_IDX_4              4
#define BH_WAVE_SLOT_IDX_5              5
#define BH_WAVE_SLOT_IDX_6              6
#define BH_WAVE_SLOT_IDX_9              9
#define BH_WAVE_SLOT_IDX_11             11
#define BH_WAVE_SLOT_IDX_12             12

/* Default weapon IDs assigned to vehicle slots and HUD fallback icons. */
#define BH_WAVE_SPRITE_FALLBACK_PRIMARY     0
#define BH_WAVE_SPRITE_FALLBACK_SECONDARY   1

/* Era 5 initial ammo quantities for player weapons 3, 4, 5, and 6. */
#define BH_WAVE_ERA5_AMMO_W3            0x0A
#define BH_WAVE_ERA5_AMMO_W5            0x64
#define BH_WAVE_ERA5_AMMO_W6            0x05
#define BH_WAVE_ERA5_RESTORE_AMMO_W3    0x64
#define BH_WAVE_ERA5_RESTORE_AMMO_W4    0x190
#define BH_WAVE_ERA5_RESTORE_AMMO_W6    0x18

/* Era-specific weapon IDs written to gBhConst_0200 during mission reset. */
#define BH_WAVE_ERA_WEAPON_NONE         0
#define BH_WAVE_ERA_WEAPON_1            0x5E
#define BH_WAVE_ERA_WEAPON_2            0x5B
#define BH_WAVE_ERA_WEAPON_3            0x5A
#define BH_WAVE_ERA_WEAPON_4            0x5C

/* Era identifiers stored in gBhState_0004. */
typedef enum BhWaveEraId {
    BH_WAVE_ERA_1 = 1,
    BH_WAVE_ERA_2 = 2,
    BH_WAVE_ERA_3 = 3,
    BH_WAVE_ERA_4 = 4,
    BH_WAVE_ERA_5 = 5
} BhWaveEraId;

/* Union for converting 32-bit guest virtual addresses to pointers without casts. */
typedef union BhWaveHandlersAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWaveHandlersAddrConv;

/* Function-pointer bridge for shared declarations whose ABI differs in bh_prototypes.h. */
typedef union BhWaveHandlersFnBridge {
    void (*void_fn)(void);
    s32 (*bitmask_test_fn)(s32 high_word, u32 bit_index);
} BhWaveHandlersFnBridge;

/* Active player/vehicle view anchored at gBhState_0019 (0x1C bytes prefix). */
typedef struct BhWavePlayerActorView {
    u8 data_00[0x1A];           /* 0x00..0x19: Transform and actor fields */
    u8 vehicle_type;            /* 0x1A: Active vehicle type index (0 = on foot) */
    u8 data_1B;                 /* 0x1B: Trailing byte */
} BhWavePlayerActorView;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0017. */
typedef struct BhWaveVehicleWeaponSpec {
    u8 data_00[0x1C];           /* 0x00..0x1B: Leading vehicle specification fields */
    s32 primary_weapon_id;      /* 0x1C: Vehicle primary weapon ID (gArenaWork_0828 at slot 0) */
    u8 data_20[0x08];           /* 0x20..0x27: Intermediate vehicle specification fields */
    s32 secondary_weapon_id;    /* 0x28: Vehicle secondary weapon ID */
    u8 data_2C[0x20];           /* 0x2C..0x4B: Camera/physics specification fields */
    u32 flags;                  /* 0x4C: Archetype flags (gArenaWork_0835 at slot 0) */
    u8 data_50[0x20];           /* 0x50..0x6F: Trailing vehicle specification fields */
} BhWaveVehicleWeaponSpec;

/* 4-byte weapon wheel entry anchored at gArenaWork_0786 (inv_slot aliases gArenaWork_0787). */
typedef struct BhWaveWheelSlot {
    u8 data_00[3];              /* 0x00..0x02: Leading wheel slot bytes */
    u8 inv_slot;                /* 0x03: Index into gBhState_0172 inventory weapon list */
} BhWaveWheelSlot;

#endif /* AI_WAVE_AND_BOSS_AI_HANDLERS_H */
