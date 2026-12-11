#ifndef RENDER_SCENE_AND_MODELS_HELPERS_H
#define RENDER_SCENE_AND_MODELS_HELPERS_H

#include "common.h"

/* N64 address masks and buffer strides. */
#define BH_SH_BYTE_MASK              0xFFU
#define BH_SH_HALFWORD_MASK          0xFFFU
#define BH_SH_K0_PHYS_MASK           0x1FFFFFFFU
#define BH_SH_MTX_BYTES              0x40U
#define BH_SH_VTX_QUAD_BYTES         0x40U

/* Countdown timer HUD glyph layout and blink timing (SceneAnd_013, SceneAnd_014). */
#define BH_SH_SECONDS_PER_MIN        60
#define BH_SH_DECIMAL_BASE           10
#define BH_SH_TIMER_BLINK_PERIOD     20U
#define BH_SH_TIMER_BLINK_ON         10U
#define BH_SH_TIMER_MIN_X            0x1E
#define BH_SH_TIMER_COLON_X          0x29
#define BH_SH_TIMER_COLON_GLYPH      0x0AU
#define BH_SH_TIMER_SEC_TENS_X       0x32
#define BH_SH_TIMER_SEC_ONES_X       0x41
#define BH_SH_TIMER_GLYPH_Y          0x28
#define BH_SH_TIMER_GLYPH_SIZE       0x15
#define BH_SH_MINI_GLYPH_Y_OFF       0x24
#define BH_SH_MINI_GLYPH_SIZE        0x0B
#define BH_SH_GLYPH_STRIDE_SHIFT     7U

/* Radar/compass indicator geometry and clamping bounds (SceneAnd_015). */
#define BH_SH_TRIG_SCALE_F64         32768.0
#define BH_SH_RADAR_RADIUS_F64       150.0
#define BH_SH_RADAR_MIN_X            0x1C
#define BH_SH_RADAR_MAX_X            0x117
#define BH_SH_RADAR_LIMIT_X          0x118
#define BH_SH_RADAR_MIN_Y            0x1A
#define BH_SH_RADAR_MAX_Y            0xCE
#define BH_SH_RADAR_LIMIT_Y          0xCF
#define BH_SH_ANGLE_HALF_TURN        0x8000

/* HUD slide-in/slide-out step velocities (SceneAnd_016..SceneAnd_021). */
#define BH_SH_HUD_SLIDE_STEP_OUT     0x10
#define BH_SH_HUD_SLIDE_STEP_IN      (-0x10)

/* HUD status-bar rendering modes passed via bar_mode_ptr (SceneAnd_023). */
typedef enum BhSceneHudBarMode {
    BH_SH_BAR_MODE_NONE      = 0,
    BH_SH_BAR_MODE_HEALTH    = 1,
    BH_SH_BAR_MODE_VERTICAL  = 2,
    BH_SH_BAR_MODE_RADIATION = 3,
    BH_SH_BAR_MODE_SHIELD    = 4
} BhSceneHudBarMode;

/* HUD status-bar layout, color clamping, and texture UV constants (SceneAnd_023). */
#define BH_SH_VERT_BAR_MAX_CAP       0x6F
#define BH_SH_VERT_BAR_MAX_VAL       0x6E
#define BH_SH_FLASH_SHIFT            5
#define BH_SH_COLOR_OVERFLOW         0x100
#define BH_SH_COLOR_MAX_U8           0xFFU
#define BH_SH_COLOR_MAX_F64          255.0
#define BH_SH_ICON_COLOR_R           0xB9U
#define BH_SH_BAR_TEX_SCALE_F64      128.0
#define BH_SH_BAR_TEX_T_MAX          0x400
#define BH_SH_VERT_TEX_STEP          0x10
#define BH_SH_ICON_UV_STEP           0x30
#define BH_SH_ICON_UV_SPAN           0x600
#define BH_SH_BAR_ANCHOR_SHIFT       7
#define BH_SH_BAR_LEFT_PAD           0x2F
#define BH_SH_BAR_LEFT_BASE          0x30
#define BH_SH_BAR_TOP_Y              3
#define BH_SH_BAR_BOT_Y              (-4)
#define BH_SH_VERT_BAR_LEFT_OFF      0x0D
#define BH_SH_VERT_BAR_RIGHT_OFF     5
#define BH_SH_VERT_BAR_BOT_OFF       0x0A
#define BH_SH_VERT_BAR_TOP_OFF       9
#define BH_SH_ICON_HALF_SIZE         9
#define BH_SH_ICON_VERT_LEFT_OFF     0x12
#define BH_SH_ICON_RIGHT_OFF         (-0x12)
#define BH_SH_ICON_LEFT_OUTER_OFF    0x42
#define BH_SH_ICON_LEFT_INNER_OFF    0x30
#define BH_SH_BG_PAD_TOP             8
#define BH_SH_BG_PAD_BOT             6
#define BH_SH_BG_RIGHT_INNER_PAD     6
#define BH_SH_BG_RIGHT_OUTER_PAD     9
#define BH_SH_BG_LEFT_OUTER_PAD      0x0E
#define BH_SH_BG_LEFT_INNER_PAD      5
#define BH_SH_BG_VERT_LEFT_OFF       0x11
#define BH_SH_BG_VERT_RIGHT_OFF      2
#define BH_SH_BG_VERT_TOP_OFF        0x0E
#define BH_SH_BG_VERT_BOT_OFF        5
#define BH_SH_BG_RECT_KIND           3U
#define BH_SH_TARGET_ICON_OFFSET     0x1F80U
#define BH_SH_TARGET_KIND_OVERRIDE   1U

/* RSP/RDP display list command words for HUD glyphs, radar markers, and status bars. */
#define BH_SH_GFX_SP_MTX_HUD         0x01060040U
#define BH_SH_GFX_SP_VTX_4           0x0400103FU
#define BH_SH_GFX_SP_2TRIS_QUAD      0xB1000204U
#define BH_SH_GFX_SP_2TRIS_RADAR     0xB1020004U
#define BH_SH_GFX_2TRIS_BAR_W1       0x00000406U
#define BH_SH_GFX_2TRIS_ICON_W1      0x00060204U
#define BH_SH_GFX_2TRIS_RADAR_W1     0x00020406U
#define BH_SH_GFX_SP_RDPHALF_2       0xB3000000U
#define BH_SH_GFX_SP_RDPHALF_1       0xB4000000U
#define BH_SH_GFX_SP_CLEAR_GEOM      0xB6000000U
#define BH_SH_GFX_SP_OTHERMODE_L     0xB900031DU
#define BH_SH_GFX_SP_OM_H_TLUT       0xBA000C02U
#define BH_SH_GFX_SP_OM_H_FILTER     0xBA000E02U
#define BH_SH_GFX_SP_OM_H_COMBKEY    0xBA001301U
#define BH_SH_GFX_SP_TEXTURE_OFF     0xBB000000U
#define BH_SH_GFX_SP_TEXTURE_ON      0xBB000001U
#define BH_SH_GFX_SP_POP_MTX         0xBD000000U

#define BH_SH_GFX_DP_TEXRECT         0xE4000000U
#define BH_SH_GFX_DP_LOADSYNC        0xE6000000U
#define BH_SH_GFX_DP_PIPESYNC        0xE7000000U
#define BH_SH_GFX_DP_SETTILESIZE     0xF2000000U
#define BH_SH_GFX_DP_LOADBLOCK       0xF3000000U
#define BH_SH_GFX_DP_SETTILE_BAR_D   0xF5680200U
#define BH_SH_GFX_DP_SETTILE_ICON_D  0xF5680600U
#define BH_SH_GFX_DP_SETTILE_LOAD16  0xF5700000U
#define BH_SH_GFX_DP_SETTILE_GLYPH_D 0xF5800200U
#define BH_SH_GFX_DP_SETTILE_GLYPH_L 0xF5900000U
#define BH_SH_GFX_DP_SETPRIMCOLOR    0xFA000000U
#define BH_SH_GFX_DP_SETCOMBINE_DEF  0xFCFFFFFFU
#define BH_SH_GFX_DP_SETCOMBINE_TMR  0xFCFFB3FFU
#define BH_SH_GFX_DP_SETCOMBINE_ICON 0xFC127E24U
#define BH_SH_GFX_DP_SETTIMG_16B     0xFD700000U
#define BH_SH_GFX_DP_SETTIMG_I4      0xFD900000U

#define BH_SH_GFX_SCALE_TIMER_GLYPH  0x03000300U
#define BH_SH_GFX_SCALE_MINI_GLYPH   0x06000600U
#define BH_SH_GFX_TILE_GLYPH_LOAD_W1 0x07014050U
#define BH_SH_GFX_TILE_GLYPH_DRAW_W1 0x00014050U
#define BH_SH_GFX_BLOCK_GLYPH_16X16  0x0703F800U
#define BH_SH_GFX_SIZE_GLYPH_16X16   0x0003C03CU
#define BH_SH_GFX_TILE_BAR_LOAD_W1   0x0700C030U
#define BH_SH_GFX_TILE_BAR_DRAW_W1   0x0000C030U
#define BH_SH_GFX_BLOCK_BAR_W1       0x0701F800U
#define BH_SH_GFX_SIZE_BAR_W1        0x0001C01CU
#define BH_SH_GFX_TILE_ICON_LOAD_W1  0x070C0300U
#define BH_SH_GFX_TILE_ICON_DRAW_W1  0x000C0300U
#define BH_SH_GFX_BLOCK_ICON_W1      0x0711F2ABU
#define BH_SH_GFX_SIZE_ICON_W1       0x0005C05CU

#define BH_SH_OM_L_TIMER             0x005041C8U
#define BH_SH_OM_L_BAR_SETUP         0x00504240U
#define BH_SH_OM_L_BAR_DRAW          0x0F0A4000U
#define BH_SH_OM_L_ICON_DRAW         0x00552048U
#define BH_SH_TEX_SCALE_FULL         0x80008000U
#define BH_SH_COMBINE_TIMER_W1       0xFF65FEFFU
#define BH_SH_COMBINE_DEF_W1         0xFFFE793CU
#define BH_SH_COMBINE_BAR_W1         0xFFFE7339U
#define BH_SH_COMBINE_ICON_W1        0xFFFFF3F9U
#define BH_SH_PRIM_COLOR_TIMER       0x325AE6FFU
#define BH_SH_PRIM_COLOR_BAR_BG      0x3C5078C8U
#define BH_SH_GEOM_Z_ENABLE          0x00002000U
#define BH_SH_OM_H_COMBKEY_ICON      0x00080000U
#define BH_SH_MTX_UNIT_SCALE         0x0100

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhSceneHelperAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhSceneHelperAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhSceneHelperGfxCmd {
    u32 w0;     /* 0x00: Upper display list word */
    u32 w1;     /* 0x04: Lower display list word */
} BhSceneHelperGfxCmd;

/* 16-byte N64 textured/colored RSP vertex entry. */
typedef struct BhSceneHelperVtx {
    s16 x;      /* 0x00: Screen-space X coordinate */
    s16 y;      /* 0x02: Screen-space Y coordinate */
    s16 z;      /* 0x04: Screen-space Z coordinate */
    u16 flag;   /* 0x06: Vertex flag slot */
    s16 s;      /* 0x08: Texture S coordinate */
    s16 t;      /* 0x0A: Texture T coordinate */
    u8 r;       /* 0x0C: Vertex red color channel */
    u8 g;       /* 0x0D: Vertex green color channel */
    u8 b;       /* 0x0E: Vertex blue color channel */
    u8 a;       /* 0x0F: Vertex alpha channel */
} BhSceneHelperVtx;

/* Active player/vehicle or locked-target entity view (gBhState_0019 / gArenaWork_0548). */
typedef struct BhSceneHelperEntityView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Intermediate entity fields */
    u8 kind_id;         /* 0x1A: Vehicle/actor archetype index (0 on foot) */
} BhSceneHelperEntityView;

#endif /* RENDER_SCENE_AND_MODELS_HELPERS_H */
