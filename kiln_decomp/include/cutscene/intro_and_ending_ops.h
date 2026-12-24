#ifndef CUTSCENE_INTRO_AND_ENDING_OPS_H
#define CUTSCENE_INTRO_AND_ENDING_OPS_H

#include "common.h"

/* Special effect slot count and sentinel values in gCsData_0259. */
#define BH_CS_FX_MAX_SLOTS              15
#define BH_CS_FX_SLOT_FREE              0xFAU

/* Special effect slot type IDs dispatched by Cs_Task_219. */
typedef enum BhCsEffectType {
    BH_CS_FX_TYPE_FIRE   = 0,
    BH_CS_FX_TYPE_SMOKE  = 1,
    BH_CS_FX_TYPE_SPARKS = 2,
    BH_CS_FX_TYPE_TRAIL  = 3,
    BH_CS_FX_TYPE_OSC    = 4,
    BH_CS_FX_TYPE_JITTER = 5,
    BH_CS_FX_TYPE_EXPAND = 6,
    BH_CS_FX_TYPE_SPURT  = 7,
    BH_CS_FX_TYPE_JET    = 8
} BhCsEffectType;

/* Physical address mask and fixed-point coordinate multiplier. */
#define BH_CS_K0_PHYS_MASK              0x1FFFFFFFU
#define BH_CS_POS_SCALE_FOUR            4
#define BH_CS_BYTE_MASK                 0xFFU
#define BH_CS_ALPHA_OPAQUE              0xFFU

/* Flash billboard constants used by Cs_Task_221 and Cs_Task_222. */
#define BH_CS_FLASH_TEX_SIZE            0x20U
#define BH_CS_FLASH_TEX_STRIDE_SHIFT    9
#define BH_CS_FLASH_FRAME_COUNT         4U
#define BH_CS_FLASH_COLOR_SPAN          60
#define BH_CS_FLASH_COLOR_BASE          0xC3
#define BH_CS_FLASH_OUTER_SCALE         1.2

/* Cutscene screen fade/overlay state constants used by Cs_Task_223..229. */
#define BH_CS_OVERLAY_CENTER            0x80
#define BH_CS_OVERLAY_STEP_FAST         8
#define BH_CS_OVERLAY_STEP_SLOW         (-1)

/* 2D glyph rectangle constants used by Cs_Task_230. */
#define BH_CS_GLYPH_STRIDE_SHIFT        7
#define BH_CS_GLYPH_SIZE                0x0B
#define BH_CS_GLYPH_COORD_SHIFT         2
#define BH_CS_GLYPH_COORD_MASK          0xFFFU
#define BH_CS_GLYPH_X_SHIFT             12
#define BH_CS_GLYPH_Y_TOP               0x318U
#define BH_CS_GLYPH_Y_BOTTOM            0x344U

/* N64 F3DEX display list opcodes and operands for interior FX and glyphs. */
#define BH_CS_GFX_SP_MTX_MV_LOAD        0x01020040U
#define BH_CS_GFX_SP_TEXTURE_ON         0xBB000001U
#define BH_CS_GFX_SP_TEXTURE_SCALE      0x80008000U
#define BH_CS_GFX_SP_CLEAR_GEOM         0xB6000000U
#define BH_CS_GFX_SP_SET_GEOM           0xB7000000U
#define BH_CS_GFX_SP_GEOM_ZBUF          0x00000001U
#define BH_CS_GFX_SP_GEOM_FX_CLEAR      0x00032000U

#define BH_CS_GFX_DP_PIPESYNC           0xE7000000U
#define BH_CS_GFX_DP_LOADSYNC           0xE6000000U
#define BH_CS_GFX_DP_TILESYNC           0xE8000000U
#define BH_CS_GFX_DP_TEXRECT_OP         0xE4000344U
#define BH_CS_GFX_DP_RDPHALF_1          0xB4000000U
#define BH_CS_GFX_DP_RDPHALF_2          0xB3000000U
#define BH_CS_GFX_DP_TEXRECT_ST_STEP    0x06000600U

#define BH_CS_GFX_DP_OM_H_CYCLE_1       0xBA001402U
#define BH_CS_GFX_DP_OM_H_TEXFILTER     0xBA000C02U
#define BH_CS_GFX_DP_OM_H_TEXLOD        0xBA000602U
#define BH_CS_GFX_DP_OM_H_TEXPERSP      0xBA001301U
#define BH_CS_GFX_DP_OM_H_TEXLUT        0xBA000E02U
#define BH_CS_GFX_DP_TF_BILERP          0x00002000U
#define BH_CS_GFX_DP_TP_PERSP           0x00080000U
#define BH_CS_GFX_DP_TT_RGBA16          0x00008000U

#define BH_CS_GFX_DP_SET_RENDERMODE     0xB900031DU
#define BH_CS_GFX_DP_RM_FX_BLEND        0x00504A50U

#define BH_CS_GFX_DP_COMB_FLASH_A_HI    0xFCFF99FFU
#define BH_CS_GFX_DP_COMB_FLASH_A_LO    0xFF327F3FU
#define BH_CS_GFX_DP_COMB_FLASH_B_HI    0xFCFFFFFFU
#define BH_CS_GFX_DP_COMB_FLASH_B_LO    0xFFFCF279U

#define BH_CS_GFX_DP_SETTIMG_I8_32      0xFD900000U
#define BH_CS_GFX_DP_SETTIMG_RGBA16     0xFD100000U
#define BH_CS_GFX_DP_SETTIMG_CI8        0xFD500000U

#define BH_CS_GFX_DP_SETTILE_LOAD_I8    0xF5900000U
#define BH_CS_GFX_DP_SETTILE_DRAW_I8    0xF5800400U
#define BH_CS_GFX_DP_SETTILE_LOAD_TLUT  0xF5000100U
#define BH_CS_GFX_DP_SETTILE_LOAD_CI8   0xF5500000U
#define BH_CS_GFX_DP_SETTILE_DRAW_CI8   0xF5480800U
#define BH_CS_GFX_DP_SETTILE_DRAW_GLYPH 0xF5800200U

#define BH_CS_GFX_DP_LOADBLOCK          0xF3000000U
#define BH_CS_GFX_DP_LOADTLUT           0xF0000000U
#define BH_CS_GFX_DP_SETTILESIZE        0xF2000000U

#define BH_CS_GFX_DP_TILE_FMT_32X32     0x07080200U
#define BH_CS_GFX_DP_TILE_FMT_32X32_LO  0x00080200U
#define BH_CS_GFX_DP_LOADBLK_32X32_I4   0x070FF400U
#define BH_CS_GFX_DP_LOADBLK_32X32_CI8  0x071FF200U
#define BH_CS_GFX_DP_TILESIZE_32X32     0x0007C07CU
#define BH_CS_GFX_DP_TLUT_ADDR_ZERO     0x07000000U
#define BH_CS_GFX_DP_LOADTLUT_256       0x073FC000U

#define BH_CS_GFX_DP_TILE_FMT_GLYPH     0x07014050U
#define BH_CS_GFX_DP_TILE_FMT_GLYPH_LO  0x00014050U
#define BH_CS_GFX_DP_LOADBLK_GLYPH      0x0703F800U
#define BH_CS_GFX_DP_TILESIZE_GLYPH     0x0003C03CU

/* Union bridging 32-bit guest virtual addresses and pointers without casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 8-byte F3DEX display list command word pair. */
typedef struct IntroAndEndingBhCsGfxCmdV3 {
    u32 w0; /* 0x00: Opcode and high operand word */
    u32 w1; /* 0x04: Low operand or physical/segment address */
} IntroAndEndingBhCsGfxCmdV3;

/* 0x0C-byte special effect emitter slot entry in gCsData_0259[15]. */
typedef struct IntroAndEndingBhCsEffectSlotV3 {
    u8 type;          /* 0x00: Active BhCsEffectType or BH_CS_FX_SLOT_FREE */
    u8 slot_01;       /* 0x01: Alignment byte */
    s16 linked_slot;  /* 0x02: Paired effect slot index */
    u8 unit_count;    /* 0x04: Active linked unit count */
    u8 slot_05;       /* 0x05: Alignment byte */
    s16 head_unit;    /* 0x06: First unit index in pool */
    s16 tail_unit;    /* 0x08: Last unit index in pool */
    s16 aux_unit;     /* 0x0A: Auxiliary anchor unit index */
} IntroAndEndingBhCsEffectSlotV3;

/* 0x58-byte cutscene actor/player state block anchored at gCsData_0193. */
typedef struct IntroAndEndingBhCsActorState {
    u8 data_00[0x4C]; /* 0x00..0x4B: Leading actor state fields */
    f32 pos_x;        /* 0x4C: World X coordinate */
    f32 pos_y;        /* 0x50: World Y coordinate */
    f32 pos_z;        /* 0x54: World Z coordinate */
} IntroAndEndingBhCsActorState;

#endif /* CUTSCENE_INTRO_AND_ENDING_OPS_H */
