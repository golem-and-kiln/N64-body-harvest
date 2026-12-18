#ifndef RENDER_DISPLAY_LISTS_OPS_H
#define RENDER_DISPLAY_LISTS_OPS_H

#include "common.h"

/* N64 KSEG0-to-physical address mask and 10.2 fixed-point display list shifts/masks. */
#define BH_DL_K0_PHYS_MASK              0x1FFFFFFFU
#define BH_DL_SCISSOR_COORD_MASK        0xFFFU
#define BH_DL_SCISSOR_X_SHIFT           12
#define BH_DL_RECT_COORD_MASK           0x3FFU
#define BH_DL_RECT_XL_SHIFT             14
#define BH_DL_RECT_Y_SHIFT              2

/* F3DEX / RDP display list command words for frame init, color clear, and Z-buffer clear. */
#define BH_GFX_SP_DL_PUSH_HI            0x06000000U
#define BH_GFX_DP_PIPESYNC_HI           0xE7000000U
#define BH_GFX_DP_SETSCISSOR_HI         0xED000000U
#define BH_GFX_DP_SETFILLCOLOR_HI       0xF7000000U
#define BH_GFX_DP_FILLRECT_HI           0xF6000000U
#define BH_GFX_DP_CYCLETYPE_HI          0xBA001402U
#define BH_GFX_DP_CYCLETYPE_1CYC        0x00000000U
#define BH_GFX_DP_CYCLETYPE_FILL        0x00300000U
#define BH_GFX_DP_SETCIMG_RGBA16_320    0xFF10013FU
#define BH_GFX_DP_ZBUF_CLEAR_PAIR       0xFFFCFFFCU

/* RGBA5551 16-bit color packing constants for RDP fill-color clear commands. */
#define BH_RGBA5551_R_SHIFT             8
#define BH_RGBA5551_R_MASK              0xF800U
#define BH_RGBA5551_G_SHIFT             3
#define BH_RGBA5551_G_MASK              0x07C0U
#define BH_RGBA5551_B_SHIFT             2
#define BH_RGBA5551_B_MASK              0x003EU
#define BH_RGBA5551_ALPHA_BIT           0x0001U
#define BH_RGBA5551_PAIR_SHIFT          16

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhDisplayListCmd {
    u32 word0;
    u32 word1;
} BhDisplayListCmd;

/* Double-buffered framebuffer pointer table anchored at gBhState_0269. */
typedef struct BhDisplayFbPair {
    void *buffers[2];
} BhDisplayFbPair;

/* Union for converting 32-bit guest addresses to and from opaque pointers. */
typedef union BhDisplayHandle {
    uintptr_t addr;
    void *ptr;
} BhDisplayHandle;

#endif /* RENDER_DISPLAY_LISTS_OPS_H */
