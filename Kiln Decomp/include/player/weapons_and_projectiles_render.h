#ifndef PLAYER_WEAPONS_AND_PROJECTILES_RENDER_H
#define PLAYER_WEAPONS_AND_PROJECTILES_RENDER_H

#include "common.h"

/* Force/collision box pool dimensions and sentinel values (gArenaWork_0738..gArenaWork_0743). */
#define BH_FORCE_BOX_COUNT               25
#define BH_FORCE_BOX_LAST_INDEX          (BH_FORCE_BOX_COUNT - 1)
#define BH_FORCE_PERSISTENT_TICK         0xFFFFFFFFU
#define BH_FORCE_FIXED_SHIFT             16

/* Force box type codes stored in BhForceBox.force_type. */
#define BH_FORCE_TYPE_INACTIVE           0U
#define BH_FORCE_TYPE_SOLID_5            5U
#define BH_FORCE_TYPE_PLATFORM_6         6U
#define BH_FORCE_TYPE_BARRIER_7          7U
#define BH_FORCE_TYPE_SOLID_11           0x0BU

/* Collision result bitflags returned by WeaponsAnd_089 and WeaponsAnd_090. */
#define BH_FORCE_HIT_SOLID               0x01
#define BH_FORCE_HIT_PLATFORM_TOP        0x02
#define BH_FORCE_HIT_FLAG_4              0x04
#define BH_FORCE_HIT_BARRIER_EXTRA       0x0C

/* Debug force-box wireframe display mode and F3DEX command constants (WeaponsAnd_088). */
#define BH_FORCE_DEBUG_DISPLAY_MODE      (-0x63)
#define BH_FORCE_PHYS_ADDR_MASK          0x1FFFFFFFU
#define BH_FORCE_GFX_MTX_MODEL_LOAD      0x01020040U
#define BH_FORCE_GFX_VTX_8               0x0400207FU
#define BH_FORCE_GFX_LINE3D              0xB5000000U
#define BH_FORCE_BOX_VTX_COUNT           8
#define BH_FORCE_BOX_VTX_BYTES           0x80U
#define BH_FORCE_VTX_BIT_X_NEG           0x04
#define BH_FORCE_VTX_BIT_Z_NEG           0x02
#define BH_FORCE_VTX_BIT_Y_NEG           0x01
#define BH_FORCE_COLOR_MAX               0xFFU

#define BH_FORCE_LINE3D_EDGE(v0, v1)     ((((u32)(v0) * 2U) << 16) | (((u32)(v1) * 2U) << 8))

/* Callback invoked when an entity overlaps a force/collision box. */
typedef void (*BhForceCollideFn)(s16 *target_ptr, s16 box_idx);

/* Union for converting between 32-bit guest addresses, host pointers, and callbacks without casts. */
typedef union BhForceAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    BhForceCollideFn collide_fn;
} BhForceAddrConv;

/* 64-bit F3DEX display list command word pair. */
typedef struct BhForceGfxCmd {
    u32 word0;
    u32 word1;
} BhForceGfxCmd;

/* 16-byte N64 F3DEX untextured colored vertex (Vtx_t). */
typedef struct BhForceVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhForceVtx;

/* 0x30-byte arena force/collision box entry (slots 0..24 from gArenaWork_0738 to gArenaWork_0743). */
typedef struct BhForceBox {
    s32 pos_x_fixed;     /* 0x00: 16.16 fixed-point world X center */
    s32 pos_y_fixed;     /* 0x04: 16.16 fixed-point world Y center */
    s32 pos_z_fixed;     /* 0x08: 16.16 fixed-point world Z center */
    s32 vel_x_fixed;     /* 0x0C: 16.16 fixed-point X velocity */
    s32 vel_y_fixed;     /* 0x10: 16.16 fixed-point Y velocity */
    s32 vel_z_fixed;     /* 0x14: 16.16 fixed-point Z velocity */
    s16 half_x;          /* 0x18: X half-extent */
    s16 half_z;          /* 0x1A: Z half-extent */
    s16 half_y;          /* 0x1C: Y half-extent */
    u16 box_id;          /* 0x1E: Caller-assigned force box identifier */
    u32 collide_cb_addr; /* 0x20: 32-bit guest address of overlap callback */
    u32 hit_cb_addr;     /* 0x24: 32-bit guest address of hit callback */
    u32 alloc_tick;      /* 0x28: Allocation timestamp or BH_FORCE_PERSISTENT_TICK (-1) */
    u8 force_type;       /* 0x2C: Force/collision mode (0 = inactive) */
    u8 data_2D[3];       /* 0x2D..0x2F: Alignment bytes */
} BhForceBox;

#endif /* PLAYER_WEAPONS_AND_PROJECTILES_RENDER_H */
