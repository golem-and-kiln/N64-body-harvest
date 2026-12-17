#ifndef AI_WAVE_AND_BOSS_AI_RENDER_H
#define AI_WAVE_AND_BOSS_AI_RENDER_H

#include "common.h"

/* Weapon selector HUD rendering constants, coordinates, and RSP/RDP commands. */
#define BH_WAVE_RENDER_PHYS_ADDR_MASK      0x1FFFFFFFU
#define BH_WAVE_HUD_SLIDE_MAX              0x51
#define BH_WAVE_HUD_GAME_MODE_3            3
#define BH_WAVE_HUD_ERA_5                  5

#define BH_WAVE_HUD_AMMO_UNLIMITED         (-0x8000)
#define BH_WAVE_HUD_GLYPH_UNLIMITED        0x0EU
#define BH_WAVE_HUD_GLYPH_SIZE_PX          8
#define BH_WAVE_HUD_GLYPH_STRIDE_SHIFT     7
#define BH_WAVE_HUD_DIGIT_HUNDREDS_X       0x2C
#define BH_WAVE_HUD_DIGIT_TENS_X           0x33
#define BH_WAVE_HUD_DIGIT_ONES_X           0x3A
#define BH_WAVE_HUD_DIGIT_Y_OFFSET         4

#define BH_WAVE_HUD_ICON_STRIDE_BYTES      0x240U
#define BH_WAVE_HUD_ICON_UNSEL_XH          0x29
#define BH_WAVE_HUD_ICON_UNSEL_XL          0x1B
#define BH_WAVE_HUD_ICON_UNSEL_YH_OFF      0x10
#define BH_WAVE_HUD_ICON_UNSEL_YL_OFF      2
#define BH_WAVE_HUD_ICON_UNSEL_TEXT_Y_OFF  1
#define BH_WAVE_HUD_ICON_SEL_XH            0x27
#define BH_WAVE_HUD_ICON_SEL_XL            0x15
#define BH_WAVE_HUD_ICON_SEL_YH_OFF        0x15
#define BH_WAVE_HUD_ICON_SEL_YL_OFF        3
#define BH_WAVE_HUD_ICON_SEL_TEXT_Y_OFF    4

#define BH_WAVE_HUD_BOX_XH                 0x47
#define BH_WAVE_HUD_BOX_XL                 0x27
#define BH_WAVE_HUD_BOX_H_OFF              0x10

#define BH_WAVE_HUD_SLOT_STEP_SELECTED     0x18
#define BH_WAVE_HUD_SLOT_STEP_UNSELECTED   0x12
#define BH_WAVE_HUD_BASE_Y_DEFAULT         0xAF
#define BH_WAVE_HUD_BASE_Y_ERA_5           0xC3
#define BH_WAVE_HUD_ALPHA_SELECTED         0xFFU
#define BH_WAVE_HUD_ALPHA_STEP             0x26
#define BH_WAVE_HUD_PRIM_WHITE_RGB         0xFFFFFF00U

#define BH_WAVE_HUD_VEHICLE_FOOT           0U
#define BH_WAVE_HUD_VEHICLE_19             0x13U
#define BH_WAVE_HUD_TYPE_FLAG_ALT_WEAPONS  0x04000000U
#define BH_WAVE_HUD_LABEL_ALT_OFFSET       0x18
#define BH_WAVE_HUD_LABEL_GERMAN_DELTA     0x0C

#define BH_WAVE_WEAPON_INVALID_1           1
#define BH_WAVE_WEAPON_ALT_MAX             6
#define BH_WAVE_WEAPON_FOOT_MAX            0x0B
#define BH_WAVE_WEAPON_SPECIAL_B           0x0B
#define BH_WAVE_WEAPON_SPECIAL_C           0x0C
#define BH_WAVE_WEAPON_V19_MIN             0x0D
#define BH_WAVE_WEAPON_V19_MAX             0x14

/* RSP/RDP display list command words used by weapon selector HUD rendering. */
#define BH_WAVE_RENDER_GFX_RDPHALF_2          0xB3000000U
#define BH_WAVE_RENDER_GFX_RDPHALF_1          0xB4000000U
#define BH_WAVE_RENDER_GFX_CLEAR_GEOM_MODE    0xB6000000U
#define BH_WAVE_RENDER_GFX_SET_GEOM_MODE      0xB7000000U
#define BH_WAVE_RENDER_GFX_SET_OTHERMODE_L    0xB900031DU
#define BH_WAVE_RENDER_GFX_OTHERMODE_L_HUD    0x00504A50U
#define BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_06 0xBA000602U
#define BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_0C 0xBA000C02U
#define BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_0E 0xBA000E02U
#define BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_13 0xBA001301U
#define BH_WAVE_RENDER_GFX_SET_OTHERMODE_H_14 0xBA001402U
#define BH_WAVE_RENDER_GFX_SP_TEXTURE_ON      0xBB000001U
#define BH_WAVE_RENDER_GFX_TEXRECT            0xE4000000U
#define BH_WAVE_RENDER_GFX_LOAD_SYNC          0xE6000000U
#define BH_WAVE_RENDER_GFX_PIPE_SYNC          0xE7000000U
#define BH_WAVE_RENDER_GFX_TILE_SYNC          0xE8000000U
#define BH_WAVE_RENDER_GFX_LOAD_TLUT          0xF0000000U
#define BH_WAVE_RENDER_GFX_SET_TILE_SIZE      0xF2000000U
#define BH_WAVE_RENDER_GFX_LOAD_BLOCK         0xF3000000U
#define BH_WAVE_RENDER_GFX_SET_TILE_TLUT      0xF5000100U
#define BH_WAVE_RENDER_GFX_SET_TILE_ICON_DRAW 0xF5480600U
#define BH_WAVE_RENDER_GFX_SET_TILE_ICON_LOAD 0xF5500000U
#define BH_WAVE_RENDER_GFX_SET_TILE_BOX_DRAW  0xF5800400U
#define BH_WAVE_RENDER_GFX_SET_TILE_GLYPH_DRW 0xF5800200U
#define BH_WAVE_RENDER_GFX_SET_TILE_GLYPH_LD  0xF5900000U
#define BH_WAVE_RENDER_GFX_SET_PRIM_COLOR     0xFA000000U
#define BH_WAVE_RENDER_GFX_SET_COMBINE_ICON   0xFC30FE61U
#define BH_WAVE_RENDER_GFX_COMBINE_ICON_LO    0xFFFFF7FBU
#define BH_WAVE_RENDER_GFX_SET_COMBINE_BOX    0xFCFFB3FFU
#define BH_WAVE_RENDER_GFX_COMBINE_BOX_LO     0xFF65FEFFU
#define BH_WAVE_RENDER_GFX_SET_TIMG_TLUT      0xFD100000U
#define BH_WAVE_RENDER_GFX_SET_TIMG_ICON      0xFD500000U
#define BH_WAVE_RENDER_GFX_SET_TIMG_HUD       0xFD900000U

#define BH_WAVE_RENDER_TILE_GLYPH_LOAD        0x07014050U
#define BH_WAVE_RENDER_BLOCK_GLYPH            0x0703F800U
#define BH_WAVE_RENDER_TILE_GLYPH_DRAW        0x00014050U
#define BH_WAVE_RENDER_SIZE_GLYPH             0x0003C03CU
#define BH_WAVE_RENDER_SCALE_GLYPH            0x08000800U

#define BH_WAVE_RENDER_CLEAR_GEOM_ALL         0xFFFFFFFFU
#define BH_WAVE_RENDER_TEXTURE_SCALE          0x80008000U
#define BH_WAVE_RENDER_OTHERMODE_H_0C_VAL     0x00002000U
#define BH_WAVE_RENDER_GEOM_SET_4             0x00000004U

#define BH_WAVE_RENDER_TILE_TLUT_W1           0x07000000U
#define BH_WAVE_RENDER_LOAD_TLUT_256          0x073FC000U
#define BH_WAVE_RENDER_TILE_ICON_LOAD         0x070C0300U
#define BH_WAVE_RENDER_BLOCK_ICON             0x0711F2ABU
#define BH_WAVE_RENDER_TILE_ICON_DRAW         0x000C0300U
#define BH_WAVE_RENDER_SIZE_ICON              0x0005C05CU
#define BH_WAVE_RENDER_SCALE_ICON_UNSEL       0x06DB06DBU
#define BH_WAVE_RENDER_SCALE_ICON_SEL         0x05550555U

#define BH_WAVE_RENDER_TILE_BOX_LOAD          0x07080200U
#define BH_WAVE_RENDER_BLOCK_BOX              0x0707F400U
#define BH_WAVE_RENDER_TILE_BOX_DRAW          0x00080200U
#define BH_WAVE_RENDER_SIZE_BOX               0x0007C03CU
#define BH_WAVE_RENDER_SCALE_BOX              0x04000400U

/* Weapon slot highlight state indexing gGameData_0337 and gGameData_0338. */
typedef enum BhWaveHudColorState {
    BH_WAVE_HUD_COLOR_EMPTY     = 0,
    BH_WAVE_HUD_COLOR_SELECTED  = 1,
    BH_WAVE_HUD_COLOR_AVAILABLE = 2
} BhWaveHudColorState;

/* Language selector values stored in gBhConst_0029. */
typedef enum BhWaveHudLang {
    BH_WAVE_HUD_LANG_ENGLISH = 0,
    BH_WAVE_HUD_LANG_FRENCH  = 1,
    BH_WAVE_HUD_LANG_GERMAN  = 2
} BhWaveHudLang;

/* Weapon HUD label string IDs stored in gArenaWork_0792 and remapped for French/German. */
typedef enum BhWaveHudLabelId {
    BH_WAVE_HUD_LABEL_EN_19 = 0x19,
    BH_WAVE_HUD_LABEL_EN_1A = 0x1A,
    BH_WAVE_HUD_LABEL_EN_1B = 0x1B,
    BH_WAVE_HUD_LABEL_EN_1C = 0x1C,
    BH_WAVE_HUD_LABEL_EN_2C = 0x2C,
    BH_WAVE_HUD_LABEL_EN_41 = 0x41,
    BH_WAVE_HUD_LABEL_EN_63 = 0x63,
    BH_WAVE_HUD_LABEL_EN_67 = 0x67,
    BH_WAVE_HUD_LABEL_EN_72 = 0x72,
    BH_WAVE_HUD_LABEL_EN_73 = 0x73,
    BH_WAVE_HUD_LABEL_EN_74 = 0x74,
    BH_WAVE_HUD_LABEL_EN_76 = 0x76,
    BH_WAVE_HUD_LABEL_FR_D8 = 0xD8,
    BH_WAVE_HUD_LABEL_FR_D9 = 0xD9,
    BH_WAVE_HUD_LABEL_FR_DA = 0xDA,
    BH_WAVE_HUD_LABEL_FR_DB = 0xDB,
    BH_WAVE_HUD_LABEL_FR_DC = 0xDC,
    BH_WAVE_HUD_LABEL_FR_DD = 0xDD,
    BH_WAVE_HUD_LABEL_FR_DE = 0xDE,
    BH_WAVE_HUD_LABEL_FR_DF = 0xDF,
    BH_WAVE_HUD_LABEL_FR_E0 = 0xE0,
    BH_WAVE_HUD_LABEL_FR_E1 = 0xE1,
    BH_WAVE_HUD_LABEL_FR_E2 = 0xE2,
    BH_WAVE_HUD_LABEL_FR_E3 = 0xE3
} BhWaveHudLabelId;

/* 64-bit RSP/RDP display list command pair emitted at gBhState_0023. */
typedef struct BhWaveRenderGfxCmd {
    u32 w0;                     /* 0x00: Upper display list word */
    u32 w1;                     /* 0x04: Lower display list word */
} BhWaveRenderGfxCmd;

/* 24-bit RGB color triple used by weapon HUD background and border tables. */
typedef struct BhWaveRenderRgb {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhWaveRenderRgb;

/* 4-byte weapon selector HUD slot entry anchored at gArenaWork_0786 (gArenaWork_0787 at +0x03). */
typedef struct BhWaveWeaponHudSlot {
    s16 pos_y;                  /* 0x00: Vertical screen coordinate */
    u8 alpha;                   /* 0x02: Slot prim color alpha */
    u8 weapon_id;               /* 0x03: Inventory weapon index */
} BhWaveWeaponHudSlot;

/* Minimal player/vehicle actor view referenced by gBhState_0019. */
typedef struct BhWaveHudPlayerView {
    u8 data_00[0x1A];           /* 0x00..0x19: Preceding player/vehicle actor fields */
    u8 vehicle_id;              /* 0x1A: Active vehicle archetype index (0 on foot) */
} BhWaveHudPlayerView;

/* 0x70-byte entity archetype stats entry anchored at gArenaWork_0828 (gArenaWork_0835 at +0x30). */
typedef struct BhWaveHudEntityStats {
    s32 weapon_id;              /* 0x00: Base weapon/label index */
    u8 data_04[0x2C];           /* 0x04..0x2F: Intermediate archetype stats */
    u32 flags_30;               /* 0x30: Vehicle capability flags */
    u8 data_34[0x3C];           /* 0x34..0x6F: Trailing archetype fields */
} BhWaveHudEntityStats;

/* Pointer-to-address conversion union avoiding plain pointer casts. */
typedef union BhWaveRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWaveRenderAddrConv;

#endif /* AI_WAVE_AND_BOSS_AI_RENDER_H */
