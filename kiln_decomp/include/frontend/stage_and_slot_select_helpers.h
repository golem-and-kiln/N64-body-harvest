#ifndef FRONTEND_STAGE_AND_SLOT_SELECT_HELPERS_H
#define FRONTEND_STAGE_AND_SLOT_SELECT_HELPERS_H

#include "common.h"

/* Address masking and segment base constants for RSP/RDP display lists */
#define BH_FE_STAGE_PHYS_ADDR_MASK          0x1FFFFFFFU
#define BH_FE_STAGE_KSEG0_BASE              0x80000000U

/* Language ID that skips the 3D morph banner in Fe_Task_106 */
#define BH_FE_STAGE_LANG_GERMAN             2

/* Morph banner animation and geometry constants */
#define BH_FE_STAGE_MORPH_STEP              0.01
#define BH_FE_STAGE_MORPH_MAX               1.0
#define BH_FE_STAGE_MORPH_SCALE_FACTOR      0.128
#define BH_FE_STAGE_VTX_ALPHA_OPAQUE        0xFFU
#define BH_FE_STAGE_MTX_SIZE_BYTES          0x40
#define BH_FE_STAGE_VTX_STRIDE_BYTES        16U
#define BH_FE_STAGE_VTX_CMD_LOAD            0x04000000U
#define BH_FE_STAGE_TRI2_CMD                0xB1000000U
#define BH_FE_STAGE_TRI1_CMD                0xBF000000U

/* Morph triangle vertex permutation modes */
typedef enum BhFeStageMorphWinding {
    BH_FE_MORPH_WIND_BASE = 0,
    BH_FE_MORPH_WIND_ROT1 = 1,
    BH_FE_MORPH_WIND_ROT2 = 2
} BhFeStageMorphWinding;

/* Animated texture frame and TMEM load constants (Fe_Task_107 / Fe_Task_108) */
#define BH_FE_STAGE_ANIM_THRESHOLD          1.0
#define BH_FE_STAGE_TMEM_LRS_MAX            0x7FF
#define BH_FE_STAGE_ROW_TEXELS_4B           16
#define BH_FE_STAGE_COMBINE_ANIM_LO         0xFFFFF3F9U
#define BH_FE_STAGE_COMBINE_ANIM_HI         0xFC30FE61U

/* Tiled background scroll constants (Fe_Task_109) */
#define BH_FE_STAGE_BG_TILE_DIM             32.0
#define BH_FE_STAGE_BG_TEXRECT_SCALE        1024.0f
#define BH_FE_STAGE_BG_SCROLL_STEP          6U

/* Palette cycle, oscillation, and slot fade constants (Fe_Task_110..112) */
#define BH_FE_STAGE_PALETTE_CYCLE_ACTIVE    0x0FU
#define BH_FE_STAGE_PALETTE_CYCLE_COUNT     4U
#define BH_FE_STAGE_PALETTE_ENTRY_BASE_IDX  4U
#define BH_FE_STAGE_OSC_STOP_THRESHOLD      0.4
#define BH_FE_STAGE_OSC_DAMP_FACTOR         0.125
#define BH_FE_STAGE_FADE_IN_MODE            1U
#define BH_FE_STAGE_FADE_IN_STEP            0.0025f
#define BH_FE_STAGE_FADE_OUT_STEP           0.005f
#define BH_FE_STAGE_FADE_ALPHA_MAX          0xFF
#define BH_FE_STAGE_FADE_PROGRESS_MAX       1.0

/* Letterbox viewport and scroll-cap rendering constants (Fe_Task_113 / Fe_Task_116 / Fe_Task_117) */
#define BH_FE_STAGE_SCREEN_WIDTH            320
#define BH_FE_STAGE_BAND_HEIGHT             0xA0
#define BH_FE_STAGE_SCROLL_FADE_THRESHOLD   0x80
#define BH_FE_STAGE_SCROLL_FADE_MAX         0x7F
#define BH_FE_STAGE_SCROLL_LINE_HEIGHT      10
#define BH_FE_STAGE_SCROLL_BOTTOM_MARGIN    0x76
#define BH_FE_STAGE_SCROLL_SCALE_BASE       0x80
#define BH_FE_STAGE_SCROLL_SCALE_MUL        3
#define BH_FE_STAGE_SCROLL_Z_BASE           0x76C
#define BH_FE_STAGE_SCROLL_Z_STEP           8
#define BH_FE_STAGE_SPRITE_HALF_OFFSET      0x1000U
#define BH_FE_STAGE_SPRITE_INDEX_SHIFT      8U

/* Shared RSP/RDP display list command words */
#define BH_FE_STAGE_GFX_SP_MTX_MODEL        0x01040040U
#define BH_FE_STAGE_GFX_SP_MOVEMEM_VP       0x03800010U
#define BH_FE_STAGE_GFX_SP_DL               0x06000000U
#define BH_FE_STAGE_GFX_RDPHALF_2           0xB3000000U
#define BH_FE_STAGE_GFX_RDPHALF_1           0xB4000000U
#define BH_FE_STAGE_GFX_CLEAR_GEOM          0xB6000000U
#define BH_FE_STAGE_GFX_SET_GEOM            0xB7000000U
#define BH_FE_STAGE_GFX_GEOM_SHADE_SMOOTH   0x00000204U
#define BH_FE_STAGE_GFX_OTHERMODE_L         0xB900031DU
#define BH_FE_STAGE_GFX_OML_TRANS_BG        0x00552048U
#define BH_FE_STAGE_GFX_OML_OPAQUE          0x00552078U
#define BH_FE_STAGE_GFX_OTHERMODE_H         0xBA001301U
#define BH_FE_STAGE_GFX_OMH_POINT_FILTER    0x00080000U
#define BH_FE_STAGE_GFX_TEXTURE_ENABLE      0xBB000001U
#define BH_FE_STAGE_GFX_TEXTURE_SCALE_HALF  0x80008000U
#define BH_FE_STAGE_GFX_POPMTX              0xBD000000U
#define BH_FE_STAGE_GFX_TEXRECT_FULLSCREEN  0xE45003C0U
#define BH_FE_STAGE_GFX_RDPLOADSYNC         0xE6000000U
#define BH_FE_STAGE_GFX_RDPPIPESYNC         0xE7000000U
#define BH_FE_STAGE_GFX_RDPTILESYNC         0xE8000000U
#define BH_FE_STAGE_GFX_SETTILESIZE         0xF2000000U
#define BH_FE_STAGE_GFX_TILESIZE_32X32      0x0007C07CU
#define BH_FE_STAGE_GFX_TILESIZE_64X64      0x000FC0FCU
#define BH_FE_STAGE_GFX_LOADBLOCK           0xF3000000U
#define BH_FE_STAGE_GFX_LOADBLOCK_32X32_16B 0x073FF100U
#define BH_FE_STAGE_GFX_LOADBLOCK_64X64_16B 0x077FF100U
#define BH_FE_STAGE_GFX_LOADBLOCK_SPRITE_A  0x070FF400U
#define BH_FE_STAGE_GFX_LOADBLOCK_SPRITE_B  0x070FF200U
#define BH_FE_STAGE_GFX_SETTILE_16B_LOAD    0xF5100000U
#define BH_FE_STAGE_GFX_SETTILE_16B_DRAW    0xF5101000U
#define BH_FE_STAGE_GFX_SETTILE_IA16_LOAD   0xF5700000U
#define BH_FE_STAGE_GFX_SETTILE_IA16_DRAW   0xF5681000U
#define BH_FE_STAGE_GFX_SETTILE_CI4_LOAD    0xF5900000U
#define BH_FE_STAGE_GFX_SETTILE_CI4_DRAW    0xF5800000U
#define BH_FE_STAGE_GFX_SETTILE_IA4_LOAD    0xF5680000U
#define BH_FE_STAGE_GFX_SETTILE_IA4_DRAW_B  0xF5680020U
#define BH_FE_STAGE_GFX_TILE_PARAM_16B_LOAD 0x07014050U
#define BH_FE_STAGE_GFX_TILE_PARAM_16B_DRAW 0x00014050U
#define BH_FE_STAGE_GFX_TILE_PARAM_CI4      0x00080200U
#define BH_FE_STAGE_GFX_TILE_PARAM_CI4_LOAD 0x07080200U
#define BH_FE_STAGE_GFX_TILE_PARAM_TD7      0x07000000U
#define BH_FE_STAGE_GFX_SETPRIMCOLOR        0xFA000000U
#define BH_FE_STAGE_GFX_PRIMCOLOR_WHITE     0xFFFFFFFFU
#define BH_FE_STAGE_GFX_SETCOMBINE_MODULATE 0xFC121824U
#define BH_FE_STAGE_GFX_SETCOMBINE_MOD_LO   0xFF33FFFFU
#define BH_FE_STAGE_GFX_SETCOMBINE_TEX_ALPHA 0xFCFFFFFFU
#define BH_FE_STAGE_GFX_SETCOMBINE_TEX_LO   0xFFFCF279U
#define BH_FE_STAGE_GFX_SETTIMG_RGBA16_32   0xFD10001FU
#define BH_FE_STAGE_GFX_SETTIMG_RGBA16_1    0xFD100000U
#define BH_FE_STAGE_GFX_SETTIMG_IA16        0xFD700000U
#define BH_FE_STAGE_GFX_SETTIMG_CI4         0xFD900000U
#define BH_FE_STAGE_GFX_SETTIMG_IA8_16      0xFD68000FU

/* Union for cast-free conversion between 32-bit addresses and host pointers. */
typedef union BhFeStageAddrConv {
    void *ptr;
    uintptr_t addr;
} BhFeStageAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct StageAndSlotBhFeStageGfxCmd {
    u32 word0;
    u32 word1;
} StageAndSlotBhFeStageGfxCmd;

/* 16-byte N64 RSP vertex record. */
typedef struct StageAndSlotBhFeStageVtx {
    s16 x;      /* 0x00: X coordinate */
    s16 y;      /* 0x02: Y coordinate */
    s16 z;      /* 0x04: Z coordinate */
    u16 flag;   /* 0x06: Vertex flag */
    s16 s;      /* 0x08: Texture S coordinate */
    s16 t;      /* 0x0A: Texture T coordinate */
    u8 r;       /* 0x0C: Vertex red */
    u8 g;       /* 0x0D: Vertex green */
    u8 b;       /* 0x0E: Vertex blue */
    u8 a;       /* 0x0F: Vertex alpha */
} StageAndSlotBhFeStageVtx;

/* 16-byte RSP viewport structure accessed by Fe_Task_113. */
typedef struct BhFeStageViewport {
    s16 scale_x;    /* 0x00: Horizontal scale (width * 2) */
    s16 scale_y;    /* 0x02: Vertical scale */
    s16 scale_z;    /* 0x04: Depth scale */
    s16 scale_w;    /* 0x06: Scale padding */
    s16 trans_x;    /* 0x08: Horizontal translation */
    s16 trans_y;    /* 0x0A: Vertical translation */
    s16 trans_z;    /* 0x0C: Depth translation */
    s16 trans_w;    /* 0x0E: Translation padding */
} BhFeStageViewport;

/* Per-vertex UV and RGB attributes for the morphing 3D logo mesh (gFeData_0121). */
typedef struct BhFeStageMorphVtxAttr {
    s16 s;          /* 0x00: Texture S coordinate */
    s16 t;          /* 0x02: Texture T coordinate */
    u8 r;           /* 0x04: Red color */
    u8 g;           /* 0x05: Green color */
    u8 b;           /* 0x06: Blue color */
    u8 slot_07;     /* 0x07: Alignment byte */
} BhFeStageMorphVtxAttr;

/* Triangle index triplet and permutation mode in a morph mesh batch. */
typedef struct BhFeStageMorphTri {
    u8 v0;          /* 0x00: First vertex index */
    u8 v1;          /* 0x01: Second vertex index */
    u8 v2;          /* 0x02: Third vertex index */
    u8 winding;     /* 0x03: Vertex index rotation selector (0..2) */
} BhFeStageMorphTri;

/* Vertex-load and triangle batch descriptor in gFeData_0121. */
typedef struct BhFeStageMorphBatch {
    u32 tris_addr;           /* 0x00: Guest address of BhFeStageMorphTri array */
    u8 vtx_count;            /* 0x04: Number of vertices to load */
    u8 vtx_offset;           /* 0x05: Starting vertex index in vertex buffer */
    u8 tri_count;            /* 0x06: Number of triangles in batch */
    u8 slot_07;              /* 0x07: Alignment byte */
} BhFeStageMorphBatch;

/* Morphing 3D frontend mesh descriptor anchored at gFeData_0121. */
typedef struct BhFeStageMorphMesh {
    u32 src_verts_addr;      /* 0x00: Guest address of source Vec3f array */
    u32 dst_verts_addr;      /* 0x04: Guest address of target Vec3f array */
    u32 vtx_attrs_addr;      /* 0x08: Guest address of BhFeStageMorphVtxAttr array */
    u32 batches_addr;        /* 0x0C: Guest address of BhFeStageMorphBatch array */
    u32 vtx_count;           /* 0x10: Total vertex count */
    u32 batch_count;         /* 0x14: Total batch count */
    f32 morph_t;             /* 0x18: Interpolation factor [0.0, 1.0] */
} BhFeStageMorphMesh;

/* Animated 4-bit texture state passed to Fe_Task_107 and Fe_Task_108 (gFeData_0063). */
typedef struct BhFeStageAnimTex {
    u32 tex_base;       /* 0x00: Base texture address */
    u32 slot_04;        /* 0x04: Unused/auxiliary word */
    f32 frame_timer;    /* 0x08: Frame advance accumulator */
    f32 frame_step;     /* 0x0C: Accumulator increment per update */
    u16 cur_frame;      /* 0x10: Active texture frame index */
    u16 frame_count;    /* 0x12: Total number of frames */
    u8 width;           /* 0x14: Texture width in texels */
    u8 height;          /* 0x15: Texture height in texels */
    u8 data_16[10];     /* 0x16: Additional animation state bytes */
    u32 active;         /* 0x20: Non-zero when frame animation is active */
} BhFeStageAnimTex;

/* 8-byte palette/color cycle entry indexed by Fe_Task_110 (gFeData_0217). */
typedef struct BhFeStagePaletteEntry {
    s32 color_word;     /* 0x00: Primary packed color value copied to gFeData_0234 */
    s32 aux_word;       /* 0x04: Secondary color word */
} BhFeStagePaletteEntry;

/* Partial view of the active menu window table anchored at gFeData_0205. */
typedef struct BhFeStageFadeTarget {
    u8 data_00[0x49C];  /* 0x000: Preceding window table entries */
    s32 fade_alpha;     /* 0x49C: Current alpha byte written by Fe_Task_112 */
} BhFeStageFadeTarget;

/* Stage/scroll text banner descriptor entry in gFeData_0072. */
typedef struct BhFeStageScrollEntry {
    s32 start_line;     /* 0x00: First scroll line index */
    s32 end_line;       /* 0x04: Last scroll line index */
    u32 top_tex;        /* 0x08: Top scroll bracket texture address */
    u32 bot_tex;        /* 0x0C: Bottom scroll bracket texture address */
} BhFeStageScrollEntry;

#endif /* FRONTEND_STAGE_AND_SLOT_SELECT_HELPERS_H */
