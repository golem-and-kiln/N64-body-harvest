#ifndef RENDER_VIEWPORT_AND_GFX_CORE_H
#define RENDER_VIEWPORT_AND_GFX_CORE_H

#include "common.h"

/* N64 address conversion, message queue, and memory-layout constants. */
#define BH_VP_K0_PHYS_MASK          0x1FFFFFFFU
#define BH_VP_KSEG0_BASE            0x80000000U
#define BH_VP_MESG_BLOCK            1

/* F3DEX / RDP display list command words and render-mode constants. */
#define BH_VP_GFX_SP_MTX_PROJ_LOAD  0x01030040U
#define BH_VP_GFX_SP_MTX_MV_LOAD    0x01020040U
#define BH_VP_GFX_SP_MTX_MV_PUSH    0x01060040U
#define BH_VP_GFX_SP_MTX_PROJ_PUSH  0x01070040U
#define BH_VP_GFX_SP_VTX_4          0x0400103FU
#define BH_VP_GFX_SP_CLEAR_GEOM     0xB6000000U
#define BH_VP_GFX_SP_ENDDL          0xB8000000U
#define BH_VP_GFX_SP_2TRIS          0xB1000204U
#define BH_VP_GFX_SP_2TRIS_IDX      0x00020604U
#define BH_VP_GFX_SP_TEXTURE        0xBB000000U
#define BH_VP_GFX_SP_POPMTX         0xBD000000U
#define BH_VP_GFX_SP_1TRI           0xBF000000U
#define BH_VP_GFX_SP_1TRI_0_2_1     0x00000402U
#define BH_VP_GFX_SP_1TRI_1_2_3     0x00020406U

#define BH_VP_GFX_DP_SETOTHERMODE_L 0xB900031DU
#define BH_VP_GFX_DP_SETOTHERMODE_H 0xBA000E02U
#define BH_VP_GFX_DP_SETCYCLE       0xBA001402U
#define BH_VP_GFX_DP_PIPESYNC       0xE7000000U
#define BH_VP_GFX_DP_FULLSYNC       0xE9000000U
#define BH_VP_GFX_DP_SETPRIMCOLOR   0xFA000000U
#define BH_VP_GFX_DP_SETCOMBINE_HI  0xFCFFFFFFU
#define BH_VP_GFX_DP_COMB_PRIM_LO   0xFFFDF6FBU

#define BH_VP_GFX_GEOM_OVERLAY      0x00032001U
#define BH_VP_GFX_GEOM_FADE         0x00020001U
#define BH_VP_GFX_MODE_XLU_SURF     0x005041C8U
#define BH_VP_GFX_TEX_SCALE_HALF    0x80008000U
#define BH_VP_GFX_POPMTX_PROJ       1U
#define BH_VP_GFX_POPMTX_MODELVIEW  0U

/* Quad and viewport overlay dimensions and texture-coordinate offsets. */
#define BH_VP_MTX_SIZE_BYTES        0x40
#define BH_VP_QUAD_VTX_COUNT        4
#define BH_VP_QUAD_TC_MIN_OFFSET    0x0040
#define BH_VP_QUAD_TC_MAX_OFFSET    0x0FC0
#define BH_VP_QUAD_ALPHA_OPAQUE     0xFFU
#define BH_VP_OVERLAY_SCREEN_W      320.0f
#define BH_VP_OVERLAY_SCREEN_H      240.0f
#define BH_VP_OVERLAY_NEAR_Z        (-10000.0f)
#define BH_VP_OVERLAY_FAR_Z         10000.0f
#define BH_VP_OVERLAY_QUAD_W        0x3C
#define BH_VP_OVERLAY_QUAD_H        0x3C
#define BH_VP_OVERLAY_SHADE_RGB     0x1E
#define BH_VP_OVERLAY_PRIM_RGB      0x1E1E1E00U

/* Fullscreen fade projection bounds, step size, and audio ducking shift. */
#define BH_VP_FADE_ORTHO_MIN        (-1.0f)
#define BH_VP_FADE_ORTHO_MAX        1.0f
#define BH_VP_FADE_ORTHO_NEAR       (-10.0f)
#define BH_VP_FADE_ORTHO_FAR        10.0f
#define BH_VP_FADE_STEP_RATE        0x40
#define BH_VP_FADE_ALPHA_MAX        0xFF
#define BH_VP_FADE_ALPHA_LIMIT      0x100
#define BH_VP_FADE_AUDIO_VOL_SHIFT  7

/* Terrain surface lookup shifts, masks, and table strides. */
#define BH_VP_TILE_COORD_SHIFT      8
#define BH_VP_SECTOR_COORD_SHIFT    10
#define BH_VP_TILE_GRID_STRIDE      256
#define BH_VP_SECTOR_GRID_STRIDE    64
#define BH_VP_TILE_VOID_SHIFT       15
#define BH_VP_TILE_SURFACE_SHIFT    6
#define BH_VP_TILE_SURFACE_MASK     0xFU
#define BH_VP_SECTOR_PALETTE_MASK   0xFU
#define BH_VP_ERA_PALETTE_STRIDE    12
#define BH_VP_SURFACE_LUT_SHIFT     4

/* Rainbow text color cycle parameters. */
#define BH_VP_RAINBOW_STEP          10
#define BH_VP_RAINBOW_PERIOD        300
#define BH_VP_RAINBOW_SEG_1         100
#define BH_VP_RAINBOW_SEG_2         200
#define BH_VP_RAINBOW_BASE_MIN      150
#define BH_VP_RAINBOW_PEAK_1        250
#define BH_VP_RAINBOW_PEAK_2        350
#define BH_VP_RAINBOW_PEAK_3        450
#define BH_VP_RAINBOW_OFFSET_2      50
#define BH_VP_RAINBOW_OFFSET_3      50

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhViewportCmd {
    u32 word0;
    u32 word1;
} BhViewportCmd;

/* 16-byte N64 vertex record emitted into the dynamic vertex buffer. */
typedef struct BhViewportVtx {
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
} BhViewportVtx;

/* Corner coordinates and texture UVs for a single quad vertex. */
typedef struct BhViewportQuadCorner {
    s16 x;
    s16 y;
    s16 s;
    s16 t;
} BhViewportQuadCorner;

/* Union bridging integer addresses/args and pointers without plain pointer casts. */
typedef union BhViewportAddrConv {
    uintptr_t addr;
    void *ptr;
} BhViewportAddrConv;

#endif /* RENDER_VIEWPORT_AND_GFX_CORE_H */
