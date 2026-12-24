#ifndef FRONTEND_FRONTEND_RENDER_UPDATE_H
#define FRONTEND_FRONTEND_RENDER_UPDATE_H

#include "common.h"
#include "types/bh_structs.h"

/* Palette jitter, burst emitter, and overlay pool dimensions. */
#define BH_FE_RENDER_PALETTE_ROWS        4
#define BH_FE_RENDER_COLOR_CHANNELS      3
#define BH_FE_RENDER_COLOR_JITTER_MOD    120
#define BH_FE_RENDER_COLOR_JITTER_BIAS   60
#define BH_FE_RENDER_EFFECT_SLOTS        150
#define BH_FE_RENDER_PARTICLE_SLOTS      450
#define BH_FE_RENDER_QUAD_VERTS          4

/* Effect emitter slot kinds and reset defaults. */
#define BH_FE_EFFECT_KIND_NONE           0xFAU
#define BH_FE_EFFECT_KIND_02             2
#define BH_FE_EFFECT_KIND_03             3
#define BH_FE_EFFECT_KIND_05             5
#define BH_FE_EFFECT_KIND_10             10
#define BH_FE_EFFECT_INIT_SLOT_A         0x95
#define BH_FE_EFFECT_INIT_SLOT_B         0x94
#define BH_FE_EFFECT_INIT_SLOT_C         0x93
#define BH_FE_EFFECT_INIT_SLOT_D         0x92
#define BH_FE_EFFECT_INIT_VALUE          (-6)
#define BH_FE_PARTICLE_KIND_0D           0x0DU
#define BH_FE_OVERLAY_QUAD_NONE          0xFFU

/* Origin position, radial burst, and sprite setup constants. */
#define BH_FE_ORIGIN_INIT_X              120
#define BH_FE_ORIGIN_INIT_Y              (-620)
#define BH_FE_ORIGIN_INIT_Z              (-3580)
#define BH_FE_ORIGIN_STEP                40
#define BH_FE_BURST_STREAK_COUNT         3
#define BH_FE_BURST_RAND_MOD             1000
#define BH_FE_BURST_RAND_HALF            500
#define BH_FE_RING_RADIUS                500.0f
#define BH_FE_RING_SPEED_NEAR            80.0f
#define BH_FE_RING_SPEED_MID             250.0f
#define BH_FE_RING_SPEED_FAR             340.0f
#define BH_FE_TWO_PI                     6.283185307
#define BH_FE_DEG_90                     90
#define BH_FE_DEG_180                    180
#define BH_FE_DEG_270                    270
#define BH_FE_DEG_360                    360
#define BH_FE_SPRITE_SCALE               450.0f
#define BH_FE_SPRITE_TEX_W               0x20U
#define BH_FE_SPRITE_TEX_H               0x20U
#define BH_FE_SPRITE_ALPHA               0xF0U

/* Controller bitmasks polled to nudge the frontend effect origin. */
#define BH_FE_BTN_DPAD_UP                0x0800
#define BH_FE_BTN_DPAD_DOWN              0x0400
#define BH_FE_BTN_DPAD_LEFT              0x0200
#define BH_FE_BTN_DPAD_RIGHT             0x0100
#define BH_FE_BTN_C_UP                   0x0008
#define BH_FE_BTN_C_DOWN                 0x0004

/* N64 KSEG0 physical mask and F3DEX/RDP display list command words. */
#define BH_FE_KSEG0_PHYS_MASK            0x1FFFFFFFU
#define BH_FE_G_DL_PIPE_SYNC_HI          0xE7000000U
#define BH_FE_G_DL_LOAD_SYNC_HI          0xE6000000U
#define BH_FE_G_DL_SET_COMBINE_HI        0xFCFFFFFFU
#define BH_FE_G_DL_SET_COMBINE_LO        0xFFFE793CU
#define BH_FE_G_DL_SP_VTX_QUAD_HI        0x0400103FU
#define BH_FE_G_DL_SP_2TRIS_HI           0xB1000204U
#define BH_FE_G_DL_SP_2TRIS_LO           0x00000406U
#define BH_FE_G_DL_SP_MTX_HI             0x01020040U
#define BH_FE_G_DL_SET_TEX_IMG_HI        0xFD900000U
#define BH_FE_G_DL_SET_TILE_LOAD_HI      0xF5900000U
#define BH_FE_G_DL_SET_TILE_LOAD_LO      0x07080200U
#define BH_FE_G_DL_LOAD_BLOCK_HI         0xF3000000U
#define BH_FE_G_DL_LOAD_BLOCK_LO         0x070FF400U
#define BH_FE_G_DL_SET_TILE_DRAW_HI      0xF5800400U
#define BH_FE_G_DL_SET_TILE_DRAW_LO      0x00080200U
#define BH_FE_G_DL_SET_TILE_SIZE_HI      0xF2000000U
#define BH_FE_G_DL_SET_TILE_SIZE_LO      0x0007C07CU

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhFeRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeRenderAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct FrontendRenderUpdateBhFeRenderGfxCmd {
    u32 word0;                  /* 0x00: High command word */
    u32 word1;                  /* 0x04: Low command / address word */
} FrontendRenderUpdateBhFeRenderGfxCmd;

/* N64 F3DEX 16-byte vertex record. */
typedef struct FrontendRenderUpdateBhFeRenderVtx {
    s16 x;                      /* 0x00: Vertex X coordinate */
    s16 y;                      /* 0x02: Vertex Y coordinate */
    s16 z;                      /* 0x04: Vertex Z coordinate */
    u16 flag;                   /* 0x06: Vertex flag */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Vertex red / normal X */
    u8 g;                       /* 0x0D: Vertex green / normal Y */
    u8 b;                       /* 0x0E: Vertex blue / normal Z */
    u8 a;                       /* 0x0F: Vertex alpha */
} FrontendRenderUpdateBhFeRenderVtx;

/* 3-byte RGB palette entry. */
typedef struct BhFeRgb {
    u8 channels[3];             /* 0x00..0x02: Red, green, blue bytes */
} BhFeRgb;

/* Word-aligned 3-byte RGB color block (gFeData_0259, gFeData_0260). */
typedef struct BhFeRgbAligned {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
    u8 reserved_03;             /* 0x03: Trailing alignment byte */
} BhFeRgbAligned;

/* 4-byte RGBA vertex color entry. */
typedef struct BhFeRgba {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
    u8 a;                       /* 0x03: Alpha channel */
} BhFeRgba;

/* Quad vertex positions stored in gFeData_0117 (4x Vec3f). */
typedef struct BhFeQuadPos {
    Vec3f verts[BH_FE_RENDER_QUAD_VERTS];
} BhFeQuadPos;

/* Quad vertex colors stored in gFeData_0116 (4x RGBA). */
typedef struct BhFeQuadColors {
    BhFeRgba verts[BH_FE_RENDER_QUAD_VERTS];
} BhFeQuadColors;

/* Frontend effect emitter slot stored in gFeData_0272 (0x0C bytes per slot). */
typedef struct BhFeEffectSlot {
    u8 kind;                    /* 0x00: Emitter kind (0xFA = inactive) */
    u8 state_01;                /* 0x01: Sub-state cleared on init */
    s16 slot_02;                /* 0x02: Linked particle index */
    u8 init_flag;               /* 0x04: Counter/flag cleared on init */
    u8 reserved_05;             /* 0x05: Alignment slot before value_06 */
    s16 value_06;               /* 0x06: Signed parameter initialized to -6 */
    s16 value_08;               /* 0x08: Signed parameter initialized to -6 */
    s16 slot_0A;                /* 0x0A: Trailing 16-bit slot */
} BhFeEffectSlot;

/* Frontend particle pool slot stored in gFeData_0284 (0x1C bytes per slot). */
typedef struct BhFeParticleSlot {
    u8 active;                  /* 0x00: Active flag (0 = free) */
    u8 reserved_01;             /* 0x01: Alignment slot */
    s16 life_02;                /* 0x02: Lifetime counter */
    s16 next_idx;               /* 0x04: Linked next slot index */
    u8 data_06[22];             /* 0x06..0x1B: Remaining particle attributes */
} BhFeParticleSlot;

#endif /* FRONTEND_FRONTEND_RENDER_UPDATE_H */
