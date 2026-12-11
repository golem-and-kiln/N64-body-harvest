#ifndef RENDER_SCENE_AND_MODELS_OPS_H
#define RENDER_SCENE_AND_MODELS_OPS_H

#include "common.h"

/* N64 KSEG0 physical address mask and shared HUD / radar limits. */
#define BH_SCENE_OPS_K0_PHYS_MASK          0x1FFFFFFFU
#define BH_SCENE_OPS_BYTE_MASK             0xFFU
#define BH_SCENE_OPS_HALF_MASK             0xFFFFU
#define BH_SCENE_OPS_COORD_MASK            0xFFFU
#define BH_SCENE_OPS_FILL_COORD_MASK       0x3FFU
#define BH_SCENE_OPS_SHIFT_MASK_64         0x3FU

/* Gameplay modes, eras, and actor/vehicle identifiers. */
#define BH_SCENE_OPS_MODE_BANNER           10
#define BH_SCENE_OPS_MODE_EXITING          12
#define BH_SCENE_OPS_ERA_GREECE            1
#define BH_SCENE_OPS_ERA_COMET             5
#define BH_SCENE_OPS_ENGINE_STATE_2        2
#define BH_SCENE_OPS_EXIT_CLEAR            2
#define BH_SCENE_OPS_VEH_EXCLUDED_12       0x12U
#define BH_SCENE_OPS_VEH_NO_FUEL_13        0x13U
#define BH_SCENE_OPS_ACTOR_RADAR_TARGET    0x19U
#define BH_SCENE_OPS_ACTOR_TYPE_SPECIAL_1  1U
#define BH_SCENE_OPS_ACTOR_TYPE_MIN_3      3U
#define BH_SCENE_OPS_ACTOR_STATE_1         1U
#define BH_SCENE_OPS_ACTOR_STATE_F         0x0FU
#define BH_SCENE_OPS_ACTOR_STATE_10        0x10U
#define BH_SCENE_OPS_ACTOR_FLAG_HIDDEN     0x100000U
#define BH_SCENE_OPS_ARENA_FLAG_UNLUCKY    0x08000000
#define BH_SCENE_OPS_CONT_Z_MASK           0x10U
#define BH_SCENE_OPS_BTN_ACCEPT            0x9000
#define BH_SCENE_OPS_BTN_QUICK_ACTION      0x20

/* HUD bar, slide timer, and target status panel constants. */
#define BH_SCENE_OPS_SLIDE_HIDDEN          0x80
#define BH_SCENE_OPS_BAR_WIDTH_48          0x30
#define BH_SCENE_OPS_BAR_WIDTH_180         0xB4
#define BH_SCENE_OPS_PLAYER_BAR_X          0x50
#define BH_SCENE_OPS_VEH_BAR_X_OFFSET      0x20
#define BH_SCENE_OPS_BAR_Y_OFFSET          0x1E
#define BH_SCENE_OPS_FUEL_BAR_Y_OFFSET     0x32
#define BH_SCENE_OPS_PLAYER_BAR_Y_PAD      (-0x14)
#define BH_SCENE_OPS_TARGET_BAR_Y          0x8B
#define BH_SCENE_OPS_TARGET_SLIDE_SCALE    32.0f
#define BH_SCENE_OPS_TARGET_SLIDE_STEP     0.2
#define BH_SCENE_OPS_TARGET_SLIDE_OFF      (-32.0f)
#define BH_SCENE_OPS_TARGET_NONE           0U
#define BH_SCENE_OPS_TARGET_BUILDING       1U
#define BH_SCENE_OPS_TARGET_VEHICLE        2U
#define BH_SCENE_OPS_TARGET_ACTOR          3U
#define BH_SCENE_OPS_TARGET_BOSS           4U
#define BH_SCENE_OPS_SHIELD_DIVISOR        200
#define BH_SCENE_OPS_SHIELD_MAX            0xC8
#define BH_SCENE_OPS_SHIELD_THRESH         0xC9
#define BH_SCENE_OPS_SHIELD_STEP_F         200.0f
#define BH_SCENE_OPS_ACTOR_HP_DIV          100.0
#define BH_SCENE_OPS_VEH_HP_DIV            500.0
#define BH_SCENE_OPS_BLD_HP_SCALE          0.0625
#define BH_SCENE_OPS_BAR_SCALE_50          50.0
#define BH_SCENE_OPS_BAR_SCALE_48          48.0
#define BH_SCENE_OPS_VEH_BAR_DIV_1000      1000.0
#define BH_SCENE_OPS_FUEL_SCALE_MAX        20224.0
#define BH_SCENE_OPS_FUEL_LOW_THRESH       0x13C1
#define BH_SCENE_OPS_HUMAN_LOW_MARGIN      3
#define BH_SCENE_OPS_FLASH_DURATION        8
#define BH_SCENE_OPS_RADAR_POLL_MOD        10U
#define BH_SCENE_OPS_COMMS_MAX_LINES       8
#define BH_SCENE_OPS_COMMS_BOX_Y_BASE      0x30
#define BH_SCENE_OPS_COMMS_LINE_H          6
#define BH_SCENE_OPS_COMMS_X_LEFT_PAD      0x2A
#define BH_SCENE_OPS_COMMS_X_RIGHT_PAD     0x2C
#define BH_SCENE_OPS_COMMS_Y_TOP_PAD       0xAF
#define BH_SCENE_OPS_COMMS_Y_BOT_PAD       0xD2
#define BH_SCENE_OPS_ORTHO_Z_NEAR          (-1000.0f)
#define BH_SCENE_OPS_ORTHO_Z_FAR           1000.0f

/* Icon slot IDs passed to SceneAnd_023. */
#define BH_SCENE_OPS_ICON_PLAYER_HP        1U
#define BH_SCENE_OPS_ICON_TARGET           2U
#define BH_SCENE_OPS_ICON_HUMAN_COUNT      3U
#define BH_SCENE_OPS_ICON_SHIELD           4U

/* Fuel gauge and quadrant-tangent helper constants (SceneAnd_027 - SceneAnd_028). */
#define BH_SCENE_OPS_TRIG_UNIT_D           32768.0
#define BH_SCENE_OPS_ANG_POS_MIN           0x2001
#define BH_SCENE_OPS_ANG_POS_MAX           0x6000
#define BH_SCENE_OPS_ANG_NEG_MAX           (-0x2000)
#define BH_SCENE_OPS_ANG_NEG_MIN           (-0x5FFF)
#define BH_SCENE_OPS_ANG_QUARTER           0x4000
#define BH_SCENE_OPS_FUEL_GAUGE_VERTS      9
#define BH_SCENE_OPS_FUEL_GAUGE_RADIUS     32.0f
#define BH_SCENE_OPS_FUEL_GAUGE_SCALE      0.75
#define BH_SCENE_OPS_FUEL_GAUGE_TC_HALF    0x400
#define BH_SCENE_OPS_FUEL_GAUGE_TC_OFF     0x20

/* Quick-action 3x3 radial pause menu constants (SceneAnd_029). */
#define BH_SCENE_OPS_MENU_CELLS            9
#define BH_SCENE_OPS_MENU_COLS             3
#define BH_SCENE_OPS_MENU_CENTER_IDX       4U
#define BH_SCENE_OPS_MENU_FADE_OPAQUE      0xFF
#define BH_SCENE_OPS_MENU_FADE_STEP        0x20
#define BH_SCENE_OPS_MENU_FADE_MIN         0x21
#define BH_SCENE_OPS_MENU_STICK_DEADZONE   0x14
#define BH_SCENE_OPS_MENU_STICK_POS        0x1F
#define BH_SCENE_OPS_MENU_STICK_NEG        (-0x1E)
#define BH_SCENE_OPS_MENU_ICON_STRIDE      0x240
#define BH_SCENE_OPS_MENU_CELL_W           0x20
#define BH_SCENE_OPS_MENU_CELL_H           0x1E
#define BH_SCENE_OPS_MENU_ORIGIN_X_PAD     0x2C
#define BH_SCENE_OPS_MENU_ORIGIN_Y         0x38
#define BH_SCENE_OPS_MENU_TILE_DIM         0x18
#define BH_SCENE_OPS_MENU_SFX_MOVE         0xC7
#define BH_SCENE_OPS_MENU_SFX_OPEN         0xC6
#define BH_SCENE_OPS_MENU_WARP_PARAM       0x190
#define BH_SCENE_OPS_MENU_STATE_WARPED     3

/* Language indices read from gBhConst_0029 for quick-action menu labels. */
typedef enum BhSceneOpsLangId {
    BH_SCENE_OPS_LANG_ENGLISH = 0,
    BH_SCENE_OPS_LANG_FRENCH  = 1,
    BH_SCENE_OPS_LANG_GERMAN  = 2
} BhSceneOpsLangId;

/* Quick-action radial menu icon IDs stored in the 3x3 cell grid. */
typedef enum BhSceneOpsMenuIcon {
    BH_SCENE_OPS_MENU_ICON_EJECT   = 0x01,
    BH_SCENE_OPS_MENU_ICON_MAP     = 0x03,
    BH_SCENE_OPS_MENU_ICON_RESUME  = 0x08,
    BH_SCENE_OPS_MENU_ICON_MISSION = 0x0D,
    BH_SCENE_OPS_MENU_ICON_ABORT   = 0x0E,
    BH_SCENE_OPS_MENU_ICON_NONE    = 0x0F
} BhSceneOpsMenuIcon;

/* Radar, minimap, and waypoint constants (SceneAnd_031 - SceneAnd_032). */
#define BH_SCENE_OPS_RADAR_WAYPOINT_HALO   0x200
#define BH_SCENE_OPS_RADAR_OBJ_SLOTS       0x18
#define BH_SCENE_OPS_RADAR_BEACON_HIDDEN   0x186A0
#define BH_SCENE_OPS_RADAR_BEACON_CLEAR_SQ 0x190000U
#define BH_SCENE_OPS_RADAR_ACTOR_SCAN_CNT  0xFE
#define BH_SCENE_OPS_RADAR_RING_DIST_SQ    0xC351
#define BH_SCENE_OPS_RADAR_NEEDLE_SMOOTH   5.0
#define BH_SCENE_OPS_RADAR_NEEDLE_YAW      (-0x1000)
#define BH_SCENE_OPS_MINIMAP_HIDE_MODE     3
#define BH_SCENE_OPS_MINIMAP_POS_X_PAD     0x2C
#define BH_SCENE_OPS_MINIMAP_POS_Y         0x2C
#define BH_SCENE_OPS_MINIMAP_ACTORS        0xFF
#define BH_SCENE_OPS_MINIMAP_COORD_OFF     0x1000
#define BH_SCENE_OPS_MINIMAP_CELL_SHIFT    8
#define BH_SCENE_OPS_MINIMAP_ROT_BIAS      0x8000
#define BH_SCENE_OPS_MINIMAP_SFX_LIMIT     0x64
#define BH_SCENE_OPS_MINIMAP_SFX_ALERT     0xF3
#define BH_SCENE_OPS_MINIMAP_ALPHA_OFFSET  0x8000
#define BH_SCENE_OPS_MINIMAP_ALPHA_ALT_OFF 0x8B00
#define BH_SCENE_OPS_MINIMAP_HUD_R         0x7F
#define BH_SCENE_OPS_MINIMAP_HUD_G         0xC8
#define BH_SCENE_OPS_MINIMAP_HUD_B         0xDC
#define BH_SCENE_OPS_MINIMAP_HUD_A         0xFF
#define BH_SCENE_OPS_MINIMAP_PROMPT_X      0x4A
#define BH_SCENE_OPS_MINIMAP_PROMPT_Y      0x50
#define BH_SCENE_OPS_MINIMAP_COMMS_A0      0x1E
#define BH_SCENE_OPS_MINIMAP_COMMS_A1      0x1E
#define BH_SCENE_OPS_MINIMAP_COMMS_A2      0x64

/* Performance profiler constants (SceneAnd_033 - SceneAnd_035). */
#define BH_SCENE_OPS_PROF_ROWS             32
#define BH_SCENE_OPS_PROF_LANES            8
#define BH_SCENE_OPS_PROF_MAX_WIDTH        0xC8U
#define BH_SCENE_OPS_PROF_CLAMP_THRESH     0xC9U
#define BH_SCENE_OPS_PROF_BAR_X            0x20U
#define BH_SCENE_OPS_PROF_BAR_Y_BOT        0xD3
#define BH_SCENE_OPS_PROF_BAR_Y_TOP        0xCF
#define BH_SCENE_OPS_PROF_BAR_STEP         6
#define BH_SCENE_OPS_PROF_COLOR_R          0x7800
#define BH_SCENE_OPS_PROF_COLOR_G          0x03C0
#define BH_SCENE_OPS_PROF_COLOR_B          0x001E

/* F3DEX / RDP display list command words. */
#define BH_SCENE_OPS_DL_MTX_MV_MUL         0x01020040U
#define BH_SCENE_OPS_DL_MTX_PROJ_LOAD      0x01030040U
#define BH_SCENE_OPS_DL_MTX_MV_LOAD_ALT    0x01040040U
#define BH_SCENE_OPS_DL_MTX_MV_MUL_6       0x01060040U
#define BH_SCENE_OPS_DL_VTX_4              0x0400103FU
#define BH_SCENE_OPS_DL_VTX_10             0x0400289FU
#define BH_SCENE_OPS_DL_TRI2_0_2_4_6       0xB1000204U
#define BH_SCENE_OPS_DL_TRI2_0_2_4_6_W1    0x00000406U
#define BH_SCENE_OPS_DL_TRI2_6_8_10_12     0xB1000608U
#define BH_SCENE_OPS_DL_TRI2_6_8_10_12_W1  0x0000080AU
#define BH_SCENE_OPS_DL_TRI2_10_12_14_16   0xB1000A0CU
#define BH_SCENE_OPS_DL_TRI2_10_12_14_16W1 0x00000C0EU
#define BH_SCENE_OPS_DL_TRI2_14_16_18_20   0xB1000E10U
#define BH_SCENE_OPS_DL_TRI2_14_16_18_20W1 0x00001012U
#define BH_SCENE_OPS_DL_TRI2_QUAD          0xB1020004U
#define BH_SCENE_OPS_DL_TRI2_QUAD_W1       0x00020406U
#define BH_SCENE_OPS_DL_RDPHALF_2          0xB3000000U
#define BH_SCENE_OPS_DL_RDPHALF_2_STEP     0x04000400U
#define BH_SCENE_OPS_DL_RDPHALF_1          0xB4000000U
#define BH_SCENE_OPS_DL_CLR_GEOMMODE       0xB6000000U
#define BH_SCENE_OPS_DL_GEOM_FILTER_CLR    0x00023001U
#define BH_SCENE_OPS_DL_SET_GEOMMODE       0xB7000000U
#define BH_SCENE_OPS_DL_GEOM_ZBUF          0x00000001U
#define BH_SCENE_OPS_DL_GEOM_CULL_BACK     0x00000200U
#define BH_SCENE_OPS_DL_SETOTHERMODE_L_CMP 0xB9000002U
#define BH_SCENE_OPS_DL_SETOTHERMODE_L     0xB900031DU
#define BH_SCENE_OPS_DL_RM_OPA_HUD         0x00504240U
#define BH_SCENE_OPS_DL_RM_ZB_OPA_SURF     0x00552078U
#define BH_SCENE_OPS_DL_RM_FILL_MODE       0x0F0A4000U
#define BH_SCENE_OPS_DL_SETOTHERMODE_H_0E  0xBA000E02U
#define BH_SCENE_OPS_DL_SETOTHERMODE_H_13  0xBA001301U
#define BH_SCENE_OPS_DL_SETOTHERMODE_H_14  0xBA001402U
#define BH_SCENE_OPS_DL_CYC_FILL           0x00300000U
#define BH_SCENE_OPS_DL_TLUT_RGBA16        0x00080000U
#define BH_SCENE_OPS_DL_TF_BILERP          0x00008000U
#define BH_SCENE_OPS_DL_SP_TEXTURE_OFF     0xBB000000U
#define BH_SCENE_OPS_DL_SP_TEXTURE_ON      0xBB000001U
#define BH_SCENE_OPS_DL_SP_TEXTURE_SCALE   0x80008000U
#define BH_SCENE_OPS_DL_PERSP_NORM         0xBC00000EU
#define BH_SCENE_OPS_DL_POP_MTX            0xBD000000U
#define BH_SCENE_OPS_DL_TRI1_0_2_4         0xBF000000U
#define BH_SCENE_OPS_DL_TRI1_0_2_4_W1      0x00020004U
#define BH_SCENE_OPS_DL_TRI1_2_4_6_W1      0x00020406U
#define BH_SCENE_OPS_DL_TEXRECT            0xE4000000U
#define BH_SCENE_OPS_DL_LOADSYNC           0xE6000000U
#define BH_SCENE_OPS_DL_PIPESYNC           0xE7000000U
#define BH_SCENE_OPS_DL_TILESYNC           0xE8000000U
#define BH_SCENE_OPS_DL_LOADTLUT           0xF0000000U
#define BH_SCENE_OPS_DL_LOADTLUT_16        0x0703C000U
#define BH_SCENE_OPS_DL_LOADTLUT_64        0x073FC000U
#define BH_SCENE_OPS_DL_SETTILESIZE        0xF2000000U
#define BH_SCENE_OPS_DL_TILESIZE_24X24     0x0005C05CU
#define BH_SCENE_OPS_DL_TILESIZE_32X32     0x0007C07CU
#define BH_SCENE_OPS_DL_LOADBLOCK          0xF3000000U
#define BH_SCENE_OPS_DL_LOADBLK_32X32_4B   0x070FF400U
#define BH_SCENE_OPS_DL_LOADBLK_24X24_4B   0x0711F2ABU
#define BH_SCENE_OPS_DL_LOADBLK_64X64_4B   0x071FF200U
#define BH_SCENE_OPS_DL_SETTILE_TLUT       0xF5000100U
#define BH_SCENE_OPS_DL_SETTILE_DRAW_32_4B 0xF5400400U
#define BH_SCENE_OPS_DL_SETTILE_DRAW_24_4B 0xF5480600U
#define BH_SCENE_OPS_DL_SETTILE_LOAD_4B    0xF5500000U
#define BH_SCENE_OPS_DL_SETTILE_DRAW_64_4B 0xF5680800U
#define BH_SCENE_OPS_DL_SETTILE_LOAD_4B_7  0xF5700000U
#define BH_SCENE_OPS_DL_TMEM_ADDR_LOAD     0x07000000U
#define BH_SCENE_OPS_DL_TMEM_ADDR_MAP_TILE 0x07054150U
#define BH_SCENE_OPS_DL_TMEM_TILE_MAP_DRAW 0x00054150U
#define BH_SCENE_OPS_DL_FILLRECT           0xF6000000U
#define BH_SCENE_OPS_DL_FILLRECT_X_SHIFT   14
#define BH_SCENE_OPS_DL_FILLRECT_Y_SHIFT   2
#define BH_SCENE_OPS_DL_FILLRECT_XH_WORD   0x00080000U
#define BH_SCENE_OPS_DL_SETFILLCOLOR       0xF7000000U
#define BH_SCENE_OPS_DL_SETPRIMCOLOR       0xFA000000U
#define BH_SCENE_OPS_DL_SETPRIMCOLOR_LOD1  0xFA000100U
#define BH_SCENE_OPS_DL_SETPRIMCOLOR_MAX   0xFA00FFFFU
#define BH_SCENE_OPS_DL_PRIM_COMMS_BG      0x8C96F0AAU
#define BH_SCENE_OPS_DL_PRIM_MENU_SEL      0xB9FFFF00U
#define BH_SCENE_OPS_DL_PRIM_MENU_DIM      0x5C7F7F00U
#define BH_SCENE_OPS_DL_PRIM_BEACON_BLUE   0xFF000000U
#define BH_SCENE_OPS_DL_PRIM_MINIMAP_BG    0x602020FFU
#define BH_SCENE_OPS_DL_COMBINE_TEX_MOD    0xFC119623U
#define BH_SCENE_OPS_DL_COMBINE_TEX_MOD_W1 0xFF2FFFFFU
#define BH_SCENE_OPS_DL_COMBINE_RADAR_W0   0xFC127E24U
#define BH_SCENE_OPS_DL_COMBINE_RADAR_W1   (-0xC07)
#define BH_SCENE_OPS_DL_COMBINE_FUEL_W0    0xFCFFC3FFU
#define BH_SCENE_OPS_DL_COMBINE_FUEL_W1    0xFF867F3FU
#define BH_SCENE_OPS_DL_COMBINE_DECAL      0xFCFFFFFFU
#define BH_SCENE_OPS_DL_COMBINE_DECAL_W1   0xFFFE793CU
#define BH_SCENE_OPS_DL_COMBINE_RADAR_B_W1 0xFFFCF279U
#define BH_SCENE_OPS_DL_SETTIMG_16B_TLUT   0xFD100000U
#define BH_SCENE_OPS_DL_SETTIMG_4B_T0      0xFD500000U
#define BH_SCENE_OPS_DL_SETTIMG_4B_T7      0xFD700000U

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhSceneOpsAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    u8 *u8_ptr;
    s8 *s8_ptr;
    u16 *u16_ptr;
    s16 *s16_ptr;
    u32 *u32_ptr;
    s32 *s32_ptr;
} BhSceneOpsAddrConv;

/* Function-pointer bridge for SDK/binary callees whose declared prototypes differ from call sites. */
typedef union BhSceneOpsFnBridge {
    void (*void_fn)(void);
    void (*s32_fn)(s32 arg);
    void (*sdk_lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye,
                          f32 x_at, f32 y_at, f32 z_at,
                          f32 x_up, f32 y_up, f32 z_up);
    void (*ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
} BhSceneOpsFnBridge;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhSceneOpsGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word or address */
} BhSceneOpsGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhSceneOpsVtx {
    s16 x;    /* 0x00: Local X coordinate */
    s16 y;    /* 0x02: Local Y coordinate */
    s16 z;    /* 0x04: Local Z coordinate */
    u16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate */
    s16 t;    /* 0x0A: T texture coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhSceneOpsVtx;

/* 6-byte 16-bit signed vector used for HUD transform arguments. */
typedef struct BhSceneOpsVec3s {
    s16 x; /* 0x00: X component */
    s16 y; /* 0x02: Y component */
    s16 z; /* 0x04: Z component */
} BhSceneOpsVec3s;

/* 4-byte N64 controller snapshot anchored at gBhState_0025. */
typedef struct BhSceneOpsContPad {
    u16 button; /* 0x00: Active button bitmask */
    s8 stick_x; /* 0x02: Analog stick X axis */
    s8 stick_y; /* 0x03: Analog stick Y axis */
} BhSceneOpsContPad;

/* Player control / camera state record pointed to by gBhState_0214. */
typedef struct BhSceneOpsPlayerState {
    u8 data_00[0x36];   /* 0x00..0x35: Position and velocity fields */
    s16 mount_state_36; /* 0x36: Camera / mount yaw value */
} BhSceneOpsPlayerState;

/* 0x50-byte actor/player slot record (gBhState_0007, gBhState_0019, gArenaWork_0548). */
typedef struct BhSceneOpsActorSlot {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    s16 yaw;          /* 0x06: Current heading yaw */
    u8 data_08[0x12]; /* 0x08..0x19: Motion and auxiliary state */
    u8 type_id;       /* 0x1A: Actor or vehicle archetype index */
    u8 slot_1B;       /* 0x1B: Reserved slot byte */
    s16 health_1C;    /* 0x1C: Current health points */
    u8 data_1E[0x02]; /* 0x1E..0x1F: Auxiliary state bytes */
    u32 flags_20;     /* 0x20: Actor status flags */
    u8 state_24;      /* 0x24: Substate identifier */
    u8 data_25[0x17]; /* 0x25..0x3B: Auxiliary actor fields */
    s16 fuel_3C;      /* 0x3C: Remaining fuel level */
    u8 data_3E[0x12]; /* 0x3E..0x4F: Trailing actor fields */
} BhSceneOpsActorSlot;

/* 0x5C-byte vehicle slot record (gBhState_0011, gArenaWork_0546). */
typedef struct BhSceneOpsVehicleSlot {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    u8 data_06[0x14]; /* 0x06..0x19: Orientation and motion fields */
    u8 type_id;       /* 0x1A: Vehicle archetype index */
    u8 slot_1B;       /* 0x1B: Reserved slot byte */
    s16 health_1C;    /* 0x1C: Current hull health */
    u8 data_1E[0x3E]; /* 0x1E..0x5B: Trailing vehicle fields */
} BhSceneOpsVehicleSlot;

/* Building slot record pointed to by gArenaWork_0547. */
typedef struct BhSceneOpsBuildingSlot {
    u8 data_00[0x06]; /* 0x00..0x05: Coordinates and building metadata */
    u8 type_id;       /* 0x06: Building archetype index */
    u8 data_07[0x08]; /* 0x07..0x0E: Auxiliary building fields */
    s8 health_0F;     /* 0x0F: Remaining structural health */
} BhSceneOpsBuildingSlot;

/* 0x68-byte character archetype entry anchored at gArenaWork_0012. */
typedef struct BhSceneOpsCharType {
    u16 max_health;   /* 0x00: Maximum hit points */
    u8 data_02[0x66]; /* 0x02..0x67: Remaining character archetype attributes */
} BhSceneOpsCharType;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0017. */
typedef struct BhSceneOpsVehicleType {
    u8 data_00[0x3A];  /* 0x00..0x39: Leading archetype fields */
    u16 max_health_3A; /* 0x3A: Maximum hull health (gArenaWork_0101) */
    s16 fuel_arc_3C;   /* 0x3C: Fuel gauge half-arc angle (gArenaWork_0833) */
    u8 data_3E[0x23];  /* 0x3E..0x60: Intermediate archetype fields */
    u8 fuel_init_61;   /* 0x61: Base fuel scale byte */
    u8 data_62[0x0E];  /* 0x62..0x6F: Trailing archetype bytes */
} BhSceneOpsVehicleType;

/* 0x20-byte building archetype entry anchored at gArenaWork_0019. */
typedef struct BhSceneOpsBuildingType {
    s8 max_health;    /* 0x00: Maximum building health */
    u8 data_01[0x1F]; /* 0x01..0x1F: Remaining building archetype bytes */
} BhSceneOpsBuildingType;

/* 4-byte quick-action menu selection tracking record at gArenaWork_0263. */
typedef struct BhSceneOpsMenuSelection {
    u16 slot_00;   /* 0x00: Auxiliary menu state */
    u16 prev_slot; /* 0x02: Previously highlighted grid index */
} BhSceneOpsMenuSelection;

/* 0x20-byte profiler sample row (8 lanes per frame) in gArenaWork_0275. */
typedef struct BhSceneOpsProfilerRow {
    u32 lanes[BH_SCENE_OPS_PROF_LANES]; /* 0x00..0x1F: Cycle delta per profiler lane */
} BhSceneOpsProfilerRow;

/* 0x80-byte HUD indicator / palette state block anchored at gArenaWork_0278. */
typedef struct BhSceneOpsHudPaletteWork {
    u8 data_00[0x67]; /* 0x00..0x66: Leading HUD state bytes */
    u8 slot_67;       /* 0x67: Indicator color channel / state byte */
    u8 slot_68;       /* 0x68: Indicator color channel / state byte */
    u8 slot_69;       /* 0x69: Indicator color channel / state byte */
    u8 slot_6A;       /* 0x6A: Indicator color channel / state byte */
    u8 slot_6B;       /* 0x6B: Indicator color channel / state byte */
    u8 slot_6C;       /* 0x6C: Indicator color channel / state byte */
    u8 slot_6D;       /* 0x6D: Indicator color channel / state byte */
    u8 slot_6E;       /* 0x6E: Indicator color channel / state byte */
    u8 slot_6F;       /* 0x6F: Indicator threshold / timer byte */
    u8 slot_70;       /* 0x70: Indicator color channel / state byte */
    u8 slot_71;       /* 0x71: Primary indicator RGB triplet R */
    u8 slot_72;       /* 0x72: Primary indicator RGB triplet G */
    u8 slot_73;       /* 0x73: Primary indicator RGB triplet B */
    u8 slot_74;       /* 0x74: Secondary indicator RGB triplet R */
    u8 slot_75;       /* 0x75: Secondary indicator RGB triplet G */
    u8 slot_76;       /* 0x76: Secondary indicator RGB triplet B */
    u8 slot_77;       /* 0x77: Tertiary indicator RGB triplet 0 R */
    u8 slot_78;       /* 0x78: Tertiary indicator RGB triplet 0 G */
    u8 slot_79;       /* 0x79: Tertiary indicator RGB triplet 0 B */
    u8 slot_7A;       /* 0x7A: Tertiary indicator RGB triplet 1 R */
    u8 slot_7B;       /* 0x7B: Tertiary indicator RGB triplet 1 G */
    u8 slot_7C;       /* 0x7C: Tertiary indicator RGB triplet 1 B */
    u8 slot_7D;       /* 0x7D: Tertiary indicator RGB triplet 2 R */
    u8 slot_7E;       /* 0x7E: Tertiary indicator RGB triplet 2 G */
    u8 slot_7F;       /* 0x7F: Tertiary indicator RGB triplet 2 B */
} BhSceneOpsHudPaletteWork;

#endif /* RENDER_SCENE_AND_MODELS_OPS_H */
