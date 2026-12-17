#ifndef PLAYER_WEAPONS_AND_PROJECTILES_HELPERS_H
#define PLAYER_WEAPONS_AND_PROJECTILES_HELPERS_H

#include "common.h"
#include "types/bh_structs.h"

/* F3DEX display list commands and matrix buffer constants for WeaponsAnd_013. */
#define BH_WEAPONS_GFX_SP_MTX_MODEL_MUL   0x01000040U
#define BH_WEAPONS_GFX_SP_MTX_MODEL_LOAD  0x01020040U
#define BH_WEAPONS_GFX_SP_DL              0x06000000U
#define BH_WEAPONS_MTX_SIZE_BYTES         0x40
#define BH_WEAPONS_PHYS_ADDR_MASK         0x1FFFFFFFU

/* Building rotation, hitbox ID stride, and hitbox kind constants for WeaponsAnd_014..WeaponsAnd_024. */
#define BH_WEAPONS_BLD_ROT_MASK           0x03U
#define BH_WEAPONS_BLD_HITBOX_STRIDE      0x10
#define BH_WEAPONS_HALFWORD_MASK          0xFFFF
#define BH_WEAPONS_HITBOX_KIND_SOLID      5U
#define BH_WEAPONS_HITBOX_KIND_ALT        6U

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhWeaponsAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhWeaponsAddrConv;

/* 64-bit F3DEX display list command word pair emitted into gBhState_0023. */
typedef struct BhWeaponsGfxCmd {
    u32 w0;             /* 0x00: Upper command word */
    u32 w1;             /* 0x04: Lower command word */
} BhWeaponsGfxCmd;

/* 0x18-byte building instance record stored in gBhState_0015. */
typedef struct BhWeaponsBuildingSlot {
    s16 pos_x;          /* 0x00: Building world X coordinate */
    s16 pos_y;          /* 0x02: Building world Y coordinate */
    s16 pos_z;          /* 0x04: Building world Z coordinate */
    u8 type_id;         /* 0x06: Building archetype index */
    u8 slot_07;         /* 0x07: Reserved / state byte */
    u32 flags_08;       /* 0x08: Building flags (bits 0..1 encode 90-degree rotation quadrant) */
    u8 data_0C[0x0C];   /* 0x0C..0x17: Remaining building instance fields */
} BhWeaponsBuildingSlot;

/* Full 13-argument signature for WeaponsAnd_084 (simplified to void(void) in bh_prototypes.h). */
typedef s32 (*BhWeaponsRegisterHitboxFn)(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_z,
    s16 half_y,
    void (*on_hit)(s16, s16),
    void (*on_tick)(s32, s16)
);

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_HELPERS_H */
