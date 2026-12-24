#ifndef FRONTEND_FRONTEND_RENDER_STATE_H
#define FRONTEND_FRONTEND_RENDER_STATE_H

#include "common.h"

/* Particle pool capacity, sentinel index, and lifetime thresholds. */
#define BH_FE_PARTICLE_POOL_SIZE        50
#define BH_FE_PARTICLE_NONE             0xFFU
#define BH_FE_FX_0D_MAX_FRAME           7
#define BH_FE_FX_0A_ALPHA_SCALE         (-4)
#define BH_FE_FX_05_INIT_SIZE           0x000AU

/* Frontend effect type IDs referenced explicitly by update/spawn logic. */
#define BH_FE_FX_TYPE_02                2U
#define BH_FE_FX_TYPE_05                5U
#define BH_FE_FX_TYPE_06                6U
#define BH_FE_FX_TYPE_0A                0x0AU
#define BH_FE_FX_TYPE_0B                0x0BU
#define BH_FE_FX_TYPE_0D                0x0DU
#define BH_FE_FX_NONE                   0xFFU

/* Burst spawner (Fe_Task_203) intensity clamping and secondary spawn parameters. */
#define BH_FE_FX_SPAWN_FAILED           (-3)
#define BH_FE_FX_POWER_MIN              0x1E
#define BH_FE_FX_POWER_MAX              0x3E8
#define BH_FE_FX_POWER_LIMIT            0x3E9
#define BH_FE_FX_SHOCKWAVE_MIN          0x51
#define BH_FE_FX_SHOCKWAVE_DIV          10
#define BH_FE_FX_SHOCKWAVE_BIAS         0x14
#define BH_FE_FX_RING_A_SIZE_MULT       8U
#define BH_FE_FX_RING_A_ALPHA           0xB4
#define BH_FE_FX_RING_B_SIZE_MULT       6U
#define BH_FE_FX_RING_B_ALPHA           0x6E
#define BH_FE_FX_RING_B_DELAY           1
#define BH_FE_FX_DURATION_SPLIT         0x96
#define BH_FE_FX_DURATION_SHORT         0x1EU
#define BH_FE_FX_DURATION_LONG          0x3CU
#define BH_FE_FX_FLASH_ALPHA            0x96U
#define BH_FE_FX_FLASH_RGB              0x32U
#define BH_FE_FX_FLASH_SIZE_DIV         16

/* N64 KSEG0-to-physical mask and RDP display list command words for particle textures. */
#define BH_FE_K0_PHYS_MASK              0x1FFFFFFFU
#define BH_FE_RDP_PIPESYNC_W0           0xE7000000U
#define BH_FE_RDP_LOADSYNC_W0           0xE6000000U
#define BH_FE_RDP_LOADBLOCK_W0          0xF3000000U
#define BH_FE_RDP_SETTILESIZE_W0        0xF2000000U
#define BH_FE_RDP_LOADTILE_W1           0x07080200U
#define BH_FE_RDP_DRAWTILE_W1           0x00080200U
#define BH_FE_RDP_LOADBLOCK_LRS_MAX     0x7FF
#define BH_FE_RDP_LOADBLOCK_TILE7       0x07000000U
#define BH_FE_RDP_12BIT_MASK            0xFFF
#define BH_FE_RDP_9BIT_MASK             0x1FF

#define BH_FE_RDP_COMBINE_I4_W0         0xFC6218C4U
#define BH_FE_RDP_COMBINE_I4_W1         0xFF33FFFFU
#define BH_FE_RDP_SETTIMG_I4_W0         0xFD900000U
#define BH_FE_RDP_LOADTILE_I4_W0        0xF5900000U
#define BH_FE_RDP_DRAWTILE_I4_W0        0xF5800000U

#define BH_FE_RDP_COMBINE_IA8_W0        0xFC40C281U
#define BH_FE_RDP_COMBINE_IA8_W1        0xFF87FFFFU
#define BH_FE_RDP_SETTIMG_IA8_W0        0xFD700000U
#define BH_FE_RDP_LOADTILE_IA8_W0       0xF5700000U
#define BH_FE_RDP_DRAWTILE_IA8_W0       0xF5680000U

#define BH_FE_RDP_COMBINE_RGBA16_W0     0xFCFFFFFFU
#define BH_FE_RDP_COMBINE_RGBA16_W1     0xFFFCF279U
#define BH_FE_RDP_SETTIMG_RGBA16_W0     0xFD100000U
#define BH_FE_RDP_LOADTILE_RGBA16_W0    0xF5100000U
#define BH_FE_RDP_DRAWTILE_RGBA16_W0    0xF5100000U

/* Render callback selectors stored in BhFeParticleDesc.render_mode. */
typedef enum BhFeParticleRenderMode {
    BH_FE_RENDER_MODE_0 = 0,    /* Dispatches to Fe_Task_188 */
    BH_FE_RENDER_MODE_2 = 2,    /* Dispatches to Fe_Task_187 */
    BH_FE_RENDER_MODE_3 = 3     /* Dispatches to Fe_Task_189 */
} BhFeParticleRenderMode;

/* Texture pixel format selectors stored in BhFeParticleDesc.tex_format. */
typedef enum BhFeParticleTexFormat {
    BH_FE_TEX_FMT_I4     = 0,   /* 4-bit intensity texture with per-frame offset */
    BH_FE_TEX_FMT_IA8    = 1,   /* 8-bit intensity-alpha texture with per-frame offset */
    BH_FE_TEX_FMT_RGBA16 = 2    /* 16-bit RGBA texture (single frame) */
} BhFeParticleTexFormat;

/* Union for converting 32-bit guest/host addresses to and from generic pointers. */
typedef union BhFeRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeRenderAddrConv;

/* 64-bit RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct FrontendRenderStateBhFeRenderGfxCmd {
    u32 w0;
    u32 w1;
} FrontendRenderStateBhFeRenderGfxCmd;

/* 3D float position staged in gFeData_0267 before particle draw dispatch. */
typedef struct BhFeRenderVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhFeRenderVec3f;

/* Active frontend particle / effect slot stored in the 50-entry pool at gFeData_0290 (0x14 bytes). */
typedef struct BhFeParticle {
    s16 x;                      /* 0x00: World/screen X position */
    s16 y;                      /* 0x02: World/screen Y position */
    s16 z;                      /* 0x04: World/screen Z position */
    u8 color_r;                 /* 0x06: Red color channel */
    u8 color_g;                 /* 0x07: Green color channel */
    u8 color_b;                 /* 0x08: Blue color channel */
    u8 reserved_09;             /* 0x09: Alignment byte before size */
    s16 size;                   /* 0x0A: Current scale/size (0 = free slot) */
    u8 effect_type;             /* 0x0C: Particle effect descriptor index */
    u8 alpha;                   /* 0x0D: Current opacity value */
    u8 frame_idx;               /* 0x0E: Current animation frame index */
    u8 delay;                   /* 0x0F: Startup delay ticks before updating/drawing */
    s8 size_delta;              /* 0x10: Per-tick size increment */
    s8 vel_y;                   /* 0x11: Per-tick Y velocity */
    s8 alpha_step;              /* 0x12: Per-tick alpha decrement */
    u8 reserved_13;             /* 0x13: Trailing struct alignment byte */
} BhFeParticle;

/* Static particle effect descriptor entry in gFeData_0109 (8 bytes). */
typedef struct BhFeParticleDesc {
    s8 frame_count;             /* 0x00: Number of animation frames */
    s8 init_size_delta;         /* 0x01: Initial size delta per tick */
    s8 init_vel_y;              /* 0x02: Initial Y velocity per tick */
    s8 init_alpha_step;         /* 0x03: Initial alpha decrement per tick */
    s8 render_mode;             /* 0x04: Draw routine selector (BhFeParticleRenderMode) */
    s8 tex_format;              /* 0x05: Texture format selector (BhFeParticleTexFormat) */
    s8 tex_width;               /* 0x06: Texture width in texels */
    s8 tex_height;              /* 0x07: Texture height in texels */
} BhFeParticleDesc;

/* Static default RGBA color entry in gFeData_0110 (4 bytes). */
typedef struct BhFeParticleColor {
    u8 r;                       /* 0x00: Default red channel */
    u8 g;                       /* 0x01: Default green channel */
    u8 b;                       /* 0x02: Default blue channel */
    u8 alpha;                   /* 0x03: Default alpha value */
} BhFeParticleColor;

/* RDP command templates for each supported particle texture format. */
typedef struct BhFeTexFormatSpec {
    u32 combine_w0;
    u32 combine_w1;
    u32 timg_w0;
    u32 load_tile_w0;
    u32 draw_tile_w0;
} BhFeTexFormatSpec;

#endif /* FRONTEND_FRONTEND_RENDER_STATE_H */
