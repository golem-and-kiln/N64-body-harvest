#ifndef CUTSCENE_INTRO_AND_ENDING_STATE_H
#define CUTSCENE_INTRO_AND_ENDING_STATE_H

#include "common.h"

/* Era and game-state thresholds referenced by HUD and pause-menu logic. */
#define BH_CS_ERA_COMET              5
#define BH_CS_GAME_STATE_INDOOR      0x0A

/* Language IDs stored in gBhConst_0029. */
typedef enum BhCsIntroLanguage {
    BH_CS_LANG_ENGLISH = 0,
    BH_CS_LANG_FRENCH  = 1,
    BH_CS_LANG_GERMAN  = 2
} BhCsIntroLanguage;

/* Pause-menu item IDs placed in the 3x3 radial/grid slot array. */
typedef enum BhCsMenuItemId {
    BH_CS_MENU_ITEM_03    = 0x03,
    BH_CS_MENU_ITEM_06    = 0x06,
    BH_CS_MENU_ITEM_08    = 0x08,
    BH_CS_MENU_ITEM_0D    = 0x0D,
    BH_CS_MENU_ITEM_0E    = 0x0E,
    BH_CS_MENU_SLOT_EMPTY = 0x0F
} BhCsMenuItemId;

/* Status bar rendering modes passed to Cs_Task_231. */
#define BH_CS_BAR_MODE_EMPTY         0
#define BH_CS_BAR_MODE_HEALTH        1
#define BH_CS_BAR_MODE_SHIELD        2

/* HUD slide, color-clamping, and status-bar geometry constants. */
#define BH_CS_HUD_SLIDE_MAX          0x80
#define BH_CS_HUD_BAR_X              0x50
#define BH_CS_HUD_BAR_WIDTH          0x30
#define BH_CS_HUD_HEALTH_Y_OFF       (-0x14)
#define BH_CS_HUD_BAR_BASE_Y_OFF     0x1E
#define BH_CS_SHIELD_LOW_THRESH      3
#define BH_CS_FLASH_CYCLE_LEN        8
#define BH_CS_FLASH_SHIFT            5
#define BH_CS_COLOR_OVERFLOW         0x100
#define BH_CS_COLOR_MAX_U8           0xFFU
#define BH_CS_COLOR_MAX_F64          255.0

/* Controller masks and menu layout constants. */
#define BH_CS_BTN_START              0x1000
#define BH_CS_MENU_BTN_CONFIRM       0x9000
#define BH_CS_STICK_DEADZONE         0x14
#define BH_CS_STICK_POS_THRESH       0x1F
#define BH_CS_STICK_NEG_THRESH       (-0x1E)
#define BH_CS_MENU_GRID_COUNT        9
#define BH_CS_MENU_DEFAULT_SLOT      4
#define BH_CS_MENU_FADE_STEP         0x20
#define BH_CS_MENU_FADE_VISIBLE_MIN  0x21
#define BH_CS_MENU_FADE_OPAQUE       0xFF
#define BH_CS_ICON_TEX_BYTES         0x240
#define BH_CS_SFX_MENU_CONFIRM       0xC6
#define BH_CS_ERA_TEXT_STRIDE        11
#define BH_CS_ERA_TEXT_BASE          10

/* Cutscene global flag bits modified in gCsData_0116. */
#define BH_CS_FLAG_ACTIVE            1
#define BH_CS_FLAG_PAUSED            0x00000002
#define BH_CS_FLAG_MENU_06           0x00000100
#define BH_CS_FLAG_MENU_03           0x00002000
#define BH_CS_FLAG_MENU_0E           0x00004100
#define BH_CS_FLAG_MENU_0D           0x00080000

/* Ortho projection bounds passed to libgu in Cs_Task_232. */
#define BH_CS_ORTHO_NEAR             (-1000.0f)
#define BH_CS_ORTHO_FAR              1000.0f
#define BH_CS_ORTHO_SCALE            1.0f

/* RSP/RDP display list command words used by HUD bars and pause-menu icons. */
#define BH_CS_K0_PHYS_MASK           0x1FFFFFFFU
#define BH_CS_MTX_BYTES              0x40U
#define BH_CS_VTX_QUAD_BYTES         0x40U

#define BH_CS_GFX_SP_MTX_MODELVIEW   0x01020040U
#define BH_CS_GFX_SP_MTX_PROJ        0x01030040U
#define BH_CS_GFX_SP_MTX_BAR         0x01060040U
#define BH_CS_GFX_SP_VTX_4           0x0400103FU
#define BH_CS_GFX_SP_2TRIS_QUAD      0xB1000204U
#define BH_CS_GFX_SP_RDPHALF_2       0xB3000000U
#define BH_CS_GFX_SP_RDPHALF_1       0xB4000000U
#define BH_CS_GFX_SP_CLEAR_GEOM      0xB6000000U
#define BH_CS_GFX_SP_OTHERMODE_L     0xB900031DU
#define BH_CS_GFX_SP_OM_L_CYCLE      0xB9000002U
#define BH_CS_GFX_SP_OM_H_TLUT       0xBA000C02U
#define BH_CS_GFX_SP_OM_H_FILTER     0xBA000E02U
#define BH_CS_GFX_SP_OM_H_COMBKEY    0xBA001301U
#define BH_CS_GFX_SP_OM_H_TEXTLUT    0xBA001402U
#define BH_CS_GFX_SP_TEXTURE         0xBB000000U
#define BH_CS_GFX_SP_TEXTURE_ON      0xBB000001U
#define BH_CS_GFX_SP_SET_GEOM_LOD    0xBC00000EU
#define BH_CS_GFX_SP_POP_MTX         0xBD000000U
#define BH_CS_GFX_DP_TEXRECT         0xE4000000U
#define BH_CS_GFX_DP_LOADSYNC        0xE6000000U
#define BH_CS_GFX_DP_PIPESYNC        0xE7000000U
#define BH_CS_GFX_DP_TILESYNC        0xE8000000U
#define BH_CS_GFX_DP_LOADTLUT        0xF0000000U
#define BH_CS_GFX_DP_SETTILESIZE     0xF2000000U
#define BH_CS_GFX_DP_LOADBLOCK       0xF3000000U
#define BH_CS_GFX_DP_SETTILE_CI4     0xF5000100U
#define BH_CS_GFX_DP_SETTILE_DRAW4   0xF5480600U
#define BH_CS_GFX_DP_SETTILE_LOAD4   0xF5500000U
#define BH_CS_GFX_DP_SETTILE_BAR_D   0xF5680200U
#define BH_CS_GFX_DP_SETTILE_ICON_D  0xF5680600U
#define BH_CS_GFX_DP_SETTILE_LOAD16  0xF5700000U
#define BH_CS_GFX_DP_SETPRIMCOLOR    0xFA000000U
#define BH_CS_GFX_DP_SETPRIM_MENU    0xFA000100U
#define BH_CS_GFX_DP_SETCOMBINE_DEF  0xFCFFFFFFU
#define BH_CS_GFX_DP_SETCOMBINE_BAR  0xFC127E24U
#define BH_CS_GFX_DP_SETCOMBINE_ICON 0xFC119623U
#define BH_CS_GFX_DP_SETTIMG_CI4_PAL 0xFD100000U
#define BH_CS_GFX_DP_SETTIMG_CI4_TEX 0xFD500000U
#define BH_CS_GFX_DP_SETTIMG_16B     0xFD700000U

/* Typed function-pointer adapter for guOrtho (named guLookAt in bh_sdk.h). */
typedef void (*BhCsIntroLookAtSdkFn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
typedef void (*BhCsIntroOrthoFn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);

typedef union BhCsIntroOrthoBridge {
    BhCsIntroLookAtSdkFn sdk_lookat_fn;
    BhCsIntroOrthoFn ortho_fn;
} BhCsIntroOrthoBridge;

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhCsIntroAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsIntroAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhCsIntroGfxCmd {
    u32 word0;
    u32 word1;
} BhCsIntroGfxCmd;

/* 16-byte N64 textured/colored RSP vertex entry. */
typedef struct BhCsIntroVtx {
    s16 x;      /* 0x00: Screen-space X coordinate */
    s16 y;      /* 0x02: Screen-space Y coordinate */
    s16 z;      /* 0x04: Screen-space Z coordinate */
    u16 flag;   /* 0x06: Vertex flag slot */
    s16 s;      /* 0x08: Texture S coordinate */
    s16 t;      /* 0x0A: Texture T coordinate */
    u8 r;       /* 0x0C: Red color channel */
    u8 g;       /* 0x0D: Green color channel */
    u8 b;       /* 0x0E: Blue color channel */
    u8 a;       /* 0x0F: Alpha color channel */
} BhCsIntroVtx;

/* Active player/vehicle work slice used by HUD status bars and pause menu. */
typedef struct BhCsIntroPlayerState {
    u8 data_00[0x1A];   /* 0x00..0x19: Transform and motion fields */
    u8 type_id;         /* 0x1A: Vehicle/player archetype index */
    u8 slot_1B;         /* 0x1B: Reserved subtype byte */
    s16 health;         /* 0x1C: Current hit points */
} BhCsIntroPlayerState;

/* 0x70-byte vehicle archetype record anchored at gArenaWork_0101. */
typedef struct BhCsIntroVehicleType {
    u16 max_health;     /* 0x00: Maximum hit points for this archetype */
    u8 data_02[0x6E];   /* 0x02..0x6F: Remaining archetype parameters */
} BhCsIntroVehicleType;

#endif /* CUTSCENE_INTRO_AND_ENDING_STATE_H */
