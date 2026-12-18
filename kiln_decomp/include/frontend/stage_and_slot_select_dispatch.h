#ifndef FRONTEND_STAGE_AND_SLOT_SELECT_DISPATCH_H
#define FRONTEND_STAGE_AND_SLOT_SELECT_DISPATCH_H

#include "common.h"

/* Blast particle pool constants, list ID, and sentinel node indices. */
#define BH_FE_BLAST_LIST_ID             0x95
#define BH_FE_BLAST_NODE_END            (-5)
#define BH_FE_BLAST_NODE_EMPTY          (-6)
#define BH_FE_BLAST_MAX_FRAMES          0x23
#define BH_FE_BLAST_COLOR_CHANNELS      6
#define BH_FE_BLAST_COLOR_LERP_AGE      3
#define BH_FE_BLAST_TEX_FRAME_COUNT     0x10U
#define BH_FE_BLAST_TEX_STRIDE_SHIFT    9U

/* Blast update timeline thresholds and scale parameters. */
#define BH_FE_BLAST_PHASE_EXPAND_FAST   7
#define BH_FE_BLAST_PHASE_FADE_ENV      0x0F
#define BH_FE_BLAST_PHASE_FADE_BOTH     0x18
#define BH_FE_BLAST_PHASE_FADE_FAST     0x1C
#define BH_FE_BLAST_ENV_GUARD_MID       0x0F
#define BH_FE_BLAST_ENV_GUARD_LATE      0x19
#define BH_FE_BLAST_PRIM_GUARD_LATE     0x25

#define BH_FE_BLAST_SCALE_INV_32        0.03125
#define BH_FE_BLAST_SCALE_MULT          6.0
#define BH_FE_BLAST_POS_WORLD_SCALE     4.0f
#define BH_FE_BLAST_COLOR_DIV           255.0
#define BH_FE_BLAST_STRETCH_STEP        0x1F4
#define BH_FE_BLAST_ANGLE_HALF_TURN     0x8000
#define BH_FE_BLAST_ANGLE_QUARTER_TURN  0x4000
#define BH_FE_BLAST_MTX_BYTES           0x40
#define BH_FE_BLAST_PHYS_ADDR_MASK      0x1FFFFFFFU

/* Blast render style selectors stored in BhFeBlastRenderData.render_style. */
typedef enum BhFeBlastRenderStyle {
    BH_FE_BLAST_STYLE_FIREBALL       = 0U,
    BH_FE_BLAST_STYLE_SHOCKWAVE      = 1U,
    BH_FE_BLAST_STYLE_OPAQUE_COMBINE = 2U
} BhFeBlastRenderStyle;

/* RSP/RDP display list opcodes and state words for blast particle rendering. */
#define BH_FE_BLAST_GFX_MTX_LOAD        0x01040040U
#define BH_FE_BLAST_GFX_DL              0x06000000U
#define BH_FE_BLAST_GFX_CLEAR_GEOM      0xB6000000U
#define BH_FE_BLAST_GFX_SET_GEOM        0xB7000000U
#define BH_FE_BLAST_GFX_OTHERMODE_L     0xB900031DU
#define BH_FE_BLAST_GFX_OTHER_H_LOD     0xBA001001U
#define BH_FE_BLAST_GFX_OTHER_H_TLUT    0xBA000E02U
#define BH_FE_BLAST_GFX_OTHER_H_PERSP   0xBA001301U
#define BH_FE_BLAST_GFX_OTHER_H_CONV    0xBA000602U
#define BH_FE_BLAST_GFX_OTHER_H_FILT    0xBA000C02U
#define BH_FE_BLAST_GFX_OTHER_H_CYCLE   0xBA001402U
#define BH_FE_BLAST_GFX_TEXTURE         0xBB000001U
#define BH_FE_BLAST_GFX_POPMTX          0xBD000000U
#define BH_FE_BLAST_GFX_RDPLOADSYNC     0xE6000000U
#define BH_FE_BLAST_GFX_RDPPIPESYNC     0xE7000000U
#define BH_FE_BLAST_GFX_SETTILESIZE     0xF2000000U
#define BH_FE_BLAST_GFX_LOADBLOCK       0xF3000000U
#define BH_FE_BLAST_GFX_SETTILE_RGBA16  0xF5100000U
#define BH_FE_BLAST_GFX_SETTILE_RGBA16D 0xF5101000U
#define BH_FE_BLAST_GFX_SETTILE_IA_T0   0xF5900000U
#define BH_FE_BLAST_GFX_SETTILE_IA_T1   0xF5900040U
#define BH_FE_BLAST_GFX_SETTILE_DRAW_T0 0xF5800400U
#define BH_FE_BLAST_GFX_SETTILE_DRAW_T1 0xF5800440U
#define BH_FE_BLAST_GFX_SETPRIMCOLOR    0xFA000000U
#define BH_FE_BLAST_GFX_SETENVCOLOR     0xFB000000U
#define BH_FE_BLAST_GFX_SETTIMG_RGBA16  0xFD100000U
#define BH_FE_BLAST_GFX_SETTIMG_IA16    0xFD900000U

#define BH_FE_BLAST_GEOM_ZBUFFER        0x00000001U
#define BH_FE_BLAST_GEOM_SHADE_CLEAR    0x00010000U
#define BH_FE_BLAST_GEOM_SHOCKWAVE_CLR  0x00032000U
#define BH_FE_BLAST_TEX_SCALE_HALF      0x80008000U
#define BH_FE_BLAST_CYCLE_2CYCLE        0x00100000U
#define BH_FE_BLAST_FILT_BILERP         0x00002000U
#define BH_FE_BLAST_PERSP_ENABLE        0x00080000U
#define BH_FE_BLAST_RMODE_DEFAULT       0x0C1849D8U
#define BH_FE_BLAST_RMODE_SHOCKWAVE     0x005049D8U
#define BH_FE_BLAST_COMBINE_INIT_HI     0xFC119625U
#define BH_FE_BLAST_COMBINE_INIT_LO     0xFF37FE38U
#define BH_FE_BLAST_COMBINE_SHOCK_HI    0xFCFFB3FFU
#define BH_FE_BLAST_COMBINE_SHOCK_LO    0xFF64FE7FU
#define BH_FE_BLAST_COMBINE_OPA_HI      0xFCFFFFFFU
#define BH_FE_BLAST_COMBINE_OPA_LO      0xFFFDF6FBU
#define BH_FE_BLAST_TILE_LOAD_W1_T0     0x04080200U
#define BH_FE_BLAST_TILE_LOAD_W1_T1     0x05080200U
#define BH_FE_BLAST_TILE_LOAD_W1_SHOCK  0x07080200U
#define BH_FE_BLAST_LOADBLOCK_W1_T0     0x040FF400U
#define BH_FE_BLAST_LOADBLOCK_W1_T1     0x050FF400U
#define BH_FE_BLAST_LOADBLOCK_W1_SHOCK  0x073FF100U
#define BH_FE_BLAST_TILE_DRAW_W1_T0     0x00080200U
#define BH_FE_BLAST_TILE_DRAW_W1_T1     0x01080200U
#define BH_FE_BLAST_TILESIZE_W1_T0      0x0007C07CU
#define BH_FE_BLAST_TILESIZE_W1_T1      0x0107C07CU
#define BH_FE_BLAST_COLOR_WHITE         0xFFFFFFFFU
#define BH_FE_BLAST_COLOR_WHITE_RGB     0xFFFFFF00U

/* Union for cast-free conversion between 32-bit guest/segment addresses and host pointers. */
typedef union BhFeBlastAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeBlastAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeBlastGfxCmd {
    u32 word0;
    u32 word1;
} BhFeBlastGfxCmd;

/* Primary blast tuple node payload (bytes 0x08..0x17). */
typedef struct BhFeBlastMainData {
    s16 pos_x;                          /* 0x08: World/local X coordinate. */
    s16 pos_y;                          /* 0x0A: World/local Y coordinate. */
    s16 pos_z;                          /* 0x0C: World/local Z coordinate. */
    u8 cur_colors[BH_FE_BLAST_COLOR_CHANNELS]; /* 0x0E..0x13: Interpolated prim/env RGB bytes. */
    u8 age;                             /* 0x14: Elapsed animation frame counter. */
    u8 tail_15[3];                      /* 0x15..0x17: Remaining payload bytes. */
} BhFeBlastMainData;

/* Secondary blast tuple node payload storing target colors and animation state (bytes 0x08..0x17). */
typedef struct BhFeBlastStateData {
    u8 target_colors[BH_FE_BLAST_COLOR_CHANNELS]; /* 0x08..0x0D: Target prim/env RGB bytes. */
    u8 frame_idx;                       /* 0x0E: Cycling texture frame index (0..15). */
    u8 slot_0F;                         /* 0x0F: Reserved state byte. */
    u8 rot_y;                           /* 0x10: High byte of billboard roll angle. */
    u8 prim_alpha;                      /* 0x11: Primary alpha byte. */
    u8 env_alpha;                       /* 0x12: Environment alpha byte. */
    u8 anim_speed;                      /* 0x13: Speed multiplier / lifetime divisor. */
    u8 tail_14[4];                      /* 0x14..0x17: Remaining payload bytes. */
} BhFeBlastStateData;

/* Tertiary blast tuple node payload storing scale growth and render style (bytes 0x08..0x17). */
typedef struct BhFeBlastRenderData {
    u16 scale_factor;                   /* 0x08: Accumulated blast expansion scale. */
    u8 scale_bias_x;                    /* 0x0A: Per-axis X scale jitter offset. */
    u8 scale_bias_y;                    /* 0x0B: Per-axis Y scale jitter offset. */
    u8 scale_bias_z;                    /* 0x0C: Per-axis Z scale jitter offset. */
    u8 scale_step_x;                    /* 0x0D: Per-frame X scale jitter increment. */
    u8 scale_step_y;                    /* 0x0E: Per-frame Y scale jitter increment. */
    u8 scale_step_z;                    /* 0x0F: Per-frame Z scale jitter increment. */
    u8 render_style;                    /* 0x10: BhFeBlastRenderStyle selector. */
    u8 tail_11[7];                      /* 0x11..0x17: Remaining payload bytes. */
} BhFeBlastRenderData;

/* Particle pool entry in gFeData_0284 (0x1C bytes per node). */
typedef struct BhFeBlastNode {
    u8 active;                          /* 0x00: Allocation flag (1 = active, 0 = free). */
    u8 slot_01;                         /* 0x01: Alignment/reserved byte. */
    s16 scale;                          /* 0x02: Base uniform scale. */
    s16 next;                           /* 0x04: Next node index (-5/-6 when end). */
    s16 prev;                           /* 0x06: Previous node index. */
    union {
        BhFeBlastMainData main;
        BhFeBlastStateData state;
        BhFeBlastRenderData render;
    } payload;                          /* 0x08..0x17: Role-specific tuple payload. */
    u32 tail_18;                        /* 0x18..0x1B: Trailing 32-bit word. */
} BhFeBlastNode;

#endif /* FRONTEND_STAGE_AND_SLOT_SELECT_DISPATCH_H */
