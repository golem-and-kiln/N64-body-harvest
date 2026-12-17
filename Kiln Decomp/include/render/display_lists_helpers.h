#ifndef RENDER_DISPLAY_LISTS_HELPERS_H
#define RENDER_DISPLAY_LISTS_HELPERS_H

#include "common.h"

/* N64 address masks and KSEG0 offset constants. */
#define BH_RDRAM_KSEG0_BASE          0x80000000U
#define BH_K0_TO_PHYS_MASK           0x1FFFFFFFU

/* Player tile-proximity check constants. */
#define BH_TILE_RANGE_MASK           0xFF
#define BH_TILE_COORD_SHIFT          8

/* Sky palette and RGBA5551 unpacking/packing constants. */
#define BH_SKY_PALETTE_COLORS        256
#define BH_SKY_OVERRIDE_ERA          2
#define BH_SKY_OVERRIDE_BIT          0x21
#define BH_SKY_OVERRIDE_R            0x0CU
#define BH_SKY_OVERRIDE_G            0x0CU
#define BH_SKY_OVERRIDE_B            0x0AU

#define BH_RGBA5551_R_MASK           0xF800U
#define BH_RGBA5551_G_MASK           0x07C0U
#define BH_RGBA5551_B_MASK           0x003EU
#define BH_RGBA5551_R_SHIFT          11U
#define BH_RGBA5551_G_SHIFT          6U
#define BH_RGBA5551_B_SHIFT          1U
#define BH_RGBA5551_R_TO_U8_SHIFT    8U
#define BH_RGBA5551_G_TO_U8_SHIFT    3U
#define BH_RGBA5551_B_TO_U8_SHIFT    2U

/* F3DEX display list command words for segment, viewport, and geometry mode setup. */
#define BH_GFX_SP_MOVEWORD_SEG_HI    0xBC000806U
#define BH_GFX_SP_MOVEMEM_VP_HI      0x03800010U
#define BH_GFX_SP_CLEAR_GEOM_HI      0xB6000000U
#define BH_GFX_SP_CLEAR_GEOM_ALL     0xFFFFFFFFU
#define BH_GFX_SP_SET_GEOM_HI        0xB7000000U
#define BH_GFX_SP_SET_GEOM_DEFAULT   0x00000204U

/* Union for converting between N64 32-bit virtual addresses and host pointers without casts. */
typedef union BhRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhRenderAddrConv;

/* Function-pointer adapter for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef s32 (*BhRenderBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* Leading world position fields of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhPlayerPosView {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
} BhPlayerPosView;

/* 8-byte quad halfword record cleared in render work buffers. */
typedef struct BhRenderQuadHalfword {
    s16 h0;
    s16 h1;
    s16 h2;
    s16 h3;
} BhRenderQuadHalfword;

/* 16-byte quad word record cleared in render work buffers. */
typedef struct BhRenderQuadWord {
    s32 w0;
    s32 w1;
    s32 w2;
    s32 w3;
} BhRenderQuadWord;

/* Unpacked 8-bit RGB sky/backdrop color triplet stored in a 32-bit state slot. */
typedef struct BhSkyRgbColor {
    u8 r;
    u8 g;
    u8 b;
    u8 alpha_byte;
} BhSkyRgbColor;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhRenderGfxCmd {
    u32 w0;
    u32 w1;
} BhRenderGfxCmd;

#endif /* RENDER_DISPLAY_LISTS_HELPERS_H */
