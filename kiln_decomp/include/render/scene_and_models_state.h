#ifndef RENDER_SCENE_AND_MODELS_STATE_H
#define RENDER_SCENE_AND_MODELS_STATE_H

#include "common.h"

/* Fade state machine values stored in gGameData_0114. */
typedef enum BhSceneFadeState {
    BH_SCENE_FADE_IDLE   = 0,
    BH_SCENE_FADE_IN     = 1,
    BH_SCENE_FADE_OUT    = 2,
    BH_SCENE_FADE_ACTIVE = 3
} BhSceneFadeState;

/* Target-lock substate values stored in gGameData_0116. */
typedef enum BhSceneLockSubstate {
    BH_SCENE_LOCK_NONE      = 0,
    BH_SCENE_LOCK_COUNTDOWN = 1,
    BH_SCENE_LOCK_ENGAGED   = 2
} BhSceneLockSubstate;

/* Pulse scale oscillation modes stored in BhSceneFlareState.pulse_mode. */
typedef enum BhScenePulseMode {
    BH_SCENE_PULSE_SETTLE = 0,
    BH_SCENE_PULSE_GROW   = 1,
    BH_SCENE_PULSE_SHRINK = 2
} BhScenePulseMode;

/* Bitmasks, thresholds, and gameplay constants for reticle/target-lock rendering. */
#define BH_SCENE_MASK_U8                0xFFU
#define BH_SCENE_BLDG_WORD_SHIFT        5
#define BH_SCENE_BLDG_BIT_MASK          0x1F
#define BH_SCENE_FADE_STEP_IN           0x10
#define BH_SCENE_FADE_DONE_THRESH       0xF1
#define BH_SCENE_FADE_STEP_OUT          0x20
#define BH_SCENE_FADE_MID_THRESH        0x8CU
#define BH_SCENE_FADE_BLEND_THRESH      0x8DU
#define BH_SCENE_FADE_MID_DIV           140U
#define BH_SCENE_FADE_TAIL_DIV          115.0f
#define BH_SCENE_LOCK_COUNTDOWN_TICKS   0x0A
#define BH_SCENE_LOCK_SFX_ID            0x154
#define BH_SCENE_PAUSE_SFX_ID           0xC6
#define BH_SCENE_PAUSE_INPUT_MASK       0x1000U
#define BH_SCENE_AIM_INPUT_MASK         0x0010U
#define BH_SCENE_MODE_PAUSED            3
#define BH_SCENE_MODE_MAP               0x0B
#define BH_SCENE_MODE_ACTIVE_PAUSE      2
#define BH_SCENE_TARGET_KIND_BOSS       0x0E
#define BH_SCENE_TARGET_KIND_ALT_A      7
#define BH_SCENE_TARGET_KIND_ALT_B      8
#define BH_SCENE_WEAPON_NO_RETICLE_BIT  0x20000000U
#define BH_SCENE_ARENA_FLAG_MASK_OFF    0x10000
#define BH_SCENE_TIMER_MAX_145          0x1E
#define BH_SCENE_DIST_BIAS              0x587
#define BH_SCENE_DIST_ALPHA_DIV         12
#define BH_SCENE_PASS_COUNT_MULTI       4
#define BH_SCENE_PULSE_STEP             0x0FU
#define BH_SCENE_PULSE_SETTLE_STEP      0x0AU
#define BH_SCENE_PULSE_SETTLE_LOW       0x0AU
#define BH_SCENE_PULSE_SETTLE_HIGH      0x15U
#define BH_SCENE_PULSE_MAX              0x79U
#define BH_SCENE_PULSE_MIN              0x0FU
#define BH_SCENE_WORLD_SCALE            4.0f
#define BH_SCENE_BILLBOARD_DIV          6.0f
#define BH_SCENE_FLARE_SCALE_UNIT       0.03125
#define BH_SCENE_HALF_SCALE             0.5
#define BH_SCENE_CAM_PITCH_OFFSET       0x4000
#define BH_SCENE_FLARE_SLOT_COUNT       4
#define BH_SCENE_TEX_STRIDE_SHIFT       7U
#define BH_SCENE_QUAD_VTX_COUNT         4
#define BH_SCENE_GRID_VTX_COUNT         9
#define BH_SCENE_QUAD_TC_MAX            0x400
#define BH_SCENE_GRID_TC_MAX            0x800
#define BH_SCENE_MTX_BYTE_SIZE          0x40

/* Color channel presets used during aim reticle fade and lock-on transitions. */
#define BH_SCENE_ALPHA_INNER_ON         0xB4U
#define BH_SCENE_ALPHA_OUTER_ON         0xA0U
#define BH_SCENE_ALPHA_OUTER_LOCK       0xDCU
#define BH_SCENE_ALPHA_STEP_SLOW        0x0A
#define BH_SCENE_COLOR_STEP_FAST        0x14
#define BH_SCENE_ROLL_STEP_LOCK         0x0AU
#define BH_SCENE_ROLL_STEP_IDLE         2U
#define BH_SCENE_COLOR_LOCK_R           0xC8U
#define BH_SCENE_COLOR_LOCK_G           0x0AU
#define BH_SCENE_COLOR_LOCK_B           0x28U
#define BH_SCENE_COLOR_OUTER_IDLE_R     0x14U
#define BH_SCENE_COLOR_OUTER_IDLE_G     0xE6U
#define BH_SCENE_COLOR_OUTER_IDLE_B     0x1EU
#define BH_SCENE_COLOR_ALT_IDLE_R       0x0AU
#define BH_SCENE_COLOR_ALT_IDLE_G       0x1EU
#define BH_SCENE_COLOR_ALT_IDLE_B       0x96U
#define BH_SCENE_COLOR_BASE_R           0x2DU
#define BH_SCENE_COLOR_BASE_G           0x2EU
#define BH_SCENE_COLOR_BASE_B           0x91U
#define BH_SCENE_COLOR_FLASH_STEP       0x0C
#define BH_SCENE_COLOR_PULSE_STEP       0x10U
#define BH_SCENE_COLOR_PULSE_BASE       0x32U

/* N64 F3DEX/RDP display list commands and masks. */
#define BH_SCENE_K0_PHYS_MASK           0x1FFFFFFFU
#define BH_SCENE_DL_MTX_NOPUSH          0x01000040U
#define BH_SCENE_DL_MTX_PUSH            0x01020040U
#define BH_SCENE_DL_VTX_4               0x0400103FU
#define BH_SCENE_DL_VTX_9               0x0400248FU
#define BH_SCENE_DL_BRANCH_DL           0x06000000U
#define BH_SCENE_DL_TRI2_QUAD_HI        0xB1000204U
#define BH_SCENE_DL_TRI2_QUAD_LO        0x00000406U
#define BH_SCENE_DL_TRI2_GRID0_HI       0xB1000208U
#define BH_SCENE_DL_TRI2_GRID0_LO       0x00000806U
#define BH_SCENE_DL_TRI2_GRID1_HI       0xB1040A02U
#define BH_SCENE_DL_TRI2_GRID1_LO       0x000A0802U
#define BH_SCENE_DL_TRI2_GRID2_HI       0xB10E0608U
#define BH_SCENE_DL_TRI2_GRID2_LO       0x000C060EU
#define BH_SCENE_DL_TRI2_GRID3_HI       0xB110080AU
#define BH_SCENE_DL_TRI2_GRID3_LO       0x000E0810U
#define BH_SCENE_DL_CLEAR_GEOM          0xB6000000U
#define BH_SCENE_DL_CLEAR_GEOM_VAL      0x00032001U
#define BH_SCENE_DL_SET_GEOM            0xB7000000U
#define BH_SCENE_DL_SET_GEOM_SHADE      0x00000004U
#define BH_SCENE_DL_SET_GEOM_SCENE      0x00020001U
#define BH_SCENE_DL_SET_OTHER_L         0xB900031DU
#define BH_SCENE_DL_OTHER_L_RETICLE     0x00504240U
#define BH_SCENE_DL_OTHER_L_SCENE       0x00552078U
#define BH_SCENE_DL_SET_OTHER_H_Z       0xBA000C02U
#define BH_SCENE_DL_OTHER_H_Z_VAL       0x00002000U
#define BH_SCENE_DL_SET_OTHER_H_CLUT    0xBA000602U
#define BH_SCENE_DL_SET_OTHER_H_LUT     0xBA000E02U
#define BH_SCENE_DL_SET_OTHER_H_PERSP   0xBA001301U
#define BH_SCENE_DL_OTHER_H_PERSP_ON    0x00080000U
#define BH_SCENE_DL_TEXTURE_ON          0xBB000001U
#define BH_SCENE_DL_TEXTURE_SCALE       0x80008000U
#define BH_SCENE_DL_LOADSYNC            0xE6000000U
#define BH_SCENE_DL_PIPESYNC            0xE7000000U
#define BH_SCENE_DL_SETTILESIZE         0xF2000000U
#define BH_SCENE_DL_TILESIZE_16X16      0x0003C03CU
#define BH_SCENE_DL_TILESIZE_32X32      0x0007C07CU
#define BH_SCENE_DL_LOADBLOCK           0xF3000000U
#define BH_SCENE_DL_LOADBLOCK_16X16     0x0703F800U
#define BH_SCENE_DL_LOADBLOCK_32X32     0x070FF400U
#define BH_SCENE_DL_SETTILE_LOAD        0xF5900000U
#define BH_SCENE_DL_SETTILE_LOAD_W1     0x07080200U
#define BH_SCENE_DL_SETTILE_DRAW_16     0xF5800200U
#define BH_SCENE_DL_SETTILE_DRAW_32     0xF5800400U
#define BH_SCENE_DL_SETTILE_DRAW_W1     0x00080200U
#define BH_SCENE_DL_SETPRIMCOLOR        0xFA000000U
#define BH_SCENE_DL_SETPRIMCOLOR_LOD    0xFA00FFFFU
#define BH_SCENE_DL_SETCOMBINE_HI       0xFCFFB3FFU
#define BH_SCENE_DL_SETCOMBINE_LO       0xFF65FEFFU
#define BH_SCENE_DL_SETTIMG_IA8         0xFD900000U

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhSceneAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhSceneAddrConv;

/* Union for invoking AlienHarvesters_101 via its binary ABI without casts. */
typedef struct BhSceneArchetype *(*BhSceneLookupArchetypeFn)(void *entity);
typedef union BhSceneArchetypeFnBridge {
    void (*void_fn)(void);
    BhSceneLookupArchetypeFn lookup_fn;
} BhSceneArchetypeFnBridge;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct SceneAndModelsBhSceneGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} SceneAndModelsBhSceneGfxCmd;

/* 16-byte F3DEX textured/colored vertex emitted into gBhState_0040. */
typedef struct SceneAndModelsBhSceneVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag (0) */
    s16 s;    /* 0x08: S texture coordinate */
    s16 t;    /* 0x0A: T texture coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} SceneAndModelsBhSceneVtx;

/* 6-byte signed 16-bit 3D vector matching gBhState_0020 / gBhState_0021 / gBhState_0022. */
typedef struct BhSceneVec3s {
    s16 x; /* 0x00: X component */
    s16 y; /* 0x02: Y component */
    s16 z; /* 0x04: Z component */
} BhSceneVec3s;

/* 12-byte 3D floating-point vector. */
typedef struct BhSceneVec3f {
    f32 x; /* 0x00: X component */
    f32 y; /* 0x04: Y component */
    f32 z; /* 0x08: Z component */
} BhSceneVec3f;

/* 24-byte camera-aligned billboard basis vectors anchored at gArenaWork_0344. */
typedef struct BhSceneBillboardBasis {
    BhSceneVec3f axis_a; /* 0x00: First billboard basis vector */
    BhSceneVec3f axis_b; /* 0x0C: Second billboard basis vector */
} BhSceneBillboardBasis;

/* 0x18-byte building entry anchored at gBhState_0015. */
typedef struct BhSceneBuildingEntry {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    u8 type_id;       /* 0x06: Building archetype index */
    u8 slot_07;       /* 0x07: Auxiliary building byte */
    u32 flags;        /* 0x08: Building state flags */
    u8 slot_0C;       /* 0x0C: Auxiliary building byte */
    u8 state;         /* 0x0D: Building state value */
    u8 data_0E[0x0A]; /* 0x0E..0x17: Remaining building entry bytes */
} BhSceneBuildingEntry;

/* Leading fields of the active player/vehicle entity pointed to by gBhState_0019 and target entities. */
typedef struct BhScenePlayerEntity {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    s16 yaw_06;       /* 0x06: Facing yaw angle */
    u8 data_08[0x12]; /* 0x08..0x19: Leading entity physics and state bytes */
    u8 type_id;       /* 0x1A: Vehicle/actor archetype index */
    u8 data_1B[0x05]; /* 0x1B..0x1F: Trailing slice bytes */
} BhScenePlayerEntity;

/* Camera eye and look-at positions pointed to by gBhState_0214. */
typedef struct BhSceneCameraState {
    f32 eye_x; /* 0x00: Camera eye X */
    f32 eye_y; /* 0x04: Camera eye Y */
    f32 eye_z; /* 0x08: Camera eye Z */
    f32 at_x;  /* 0x0C: Camera look-at X */
    f32 at_y;  /* 0x10: Camera look-at Y */
    f32 at_z;  /* 0x14: Camera look-at Z */
} BhSceneCameraState;

/* 0x70-byte vehicle/entity stats entry anchored at gArenaWork_0828. */
typedef struct BhSceneEntityStats {
    s32 weapon_param; /* 0x00: Primary weapon ID */
    u8 data_04[0x6C]; /* 0x04..0x6F: Remaining vehicle stats bytes */
} BhSceneEntityStats;

/* 0x18-byte weapon definition entry slice anchored at gGameData_0351 (+0x08 from gGameData_0348). */
typedef struct BhSceneWeaponFlagsEntry {
    u32 flags_00;     /* 0x00: Weapon flags word (gGameData_0351) */
    u8 data_04[0x14]; /* 0x04..0x17: Stride padding to next 0x18-byte weapon entry */
} BhSceneWeaponFlagsEntry;

/* Archetype record returned by AlienHarvesters_101 (0x56+ byte prefix). */
typedef struct BhSceneArchetype {
    u8 data_00[0x55]; /* 0x00..0x54: Leading archetype bytes */
    u8 reticle_multipass_flag; /* 0x55: Multi-pass reticle indicator flag */
    u8 data_56[0x1A]; /* 0x56..0x6F: Trailing archetype bytes */
} BhSceneArchetype;

/* 0x80-byte aim reticle / target-lock rendering state anchored at gArenaWork_0278. */
typedef struct BhSceneFlareState {
    BhSceneVec3f base_pos;      /* 0x00: Center world position */
    BhSceneVec3f axis_a;        /* 0x0C: Scaled camera-aligned basis A */
    BhSceneVec3f axis_b;        /* 0x18: Scaled camera-aligned basis B */
    BhSceneVec3f corner_pos;    /* 0x24: base_pos + axis_b */
    BhSceneVec3f flare_pos[4];  /* 0x30..0x5F: Four flare element world positions */
    u16 flare_scale;            /* 0x60: Integer distance-based scale */
    u8 tex_ids[4];              /* 0x62..0x65: Texture slot indices for 4 flare quads */
    u8 active;                  /* 0x66: Active flag (also aliased as gArenaWork_0279) */
    u8 target_level_67;         /* 0x67: Target channel value for byte_68 */
    u8 level_68;                /* 0x68: Ramped channel byte */
    u8 inner_alpha;             /* 0x69: Current inner glow alpha */
    u8 target_inner_alpha;      /* 0x6A: Target inner glow alpha */
    u8 outer_alpha;             /* 0x6B: Current outer reticle alpha */
    u8 target_outer_alpha;      /* 0x6C: Target outer reticle alpha */
    u8 roll_angle;              /* 0x6D: Reticle spin byte (shifted << 8 for s16 yaw/roll) */
    u8 target_roll_speed;       /* 0x6E: Target spin byte when locked */
    u8 pulse_scale;             /* 0x6F: Current pulse scale offset */
    u8 pulse_mode;              /* 0x70: Pulse oscillation mode (BhScenePulseMode) */
    u8 outer_r;                 /* 0x71: Current outer reticle red */
    u8 outer_g;                 /* 0x72: Current outer reticle green */
    u8 outer_b;                 /* 0x73: Current outer reticle blue */
    u8 target_outer_r;          /* 0x74: Target outer reticle red */
    u8 target_outer_g;          /* 0x75: Target outer reticle green */
    u8 target_outer_b;          /* 0x76: Target outer reticle blue */
    u8 core_r;                  /* 0x77: Inner glow red */
    u8 core_g;                  /* 0x78: Inner glow green */
    u8 core_b;                  /* 0x79: Inner glow blue */
    u8 alt_r;                   /* 0x7A: Current secondary reticle red */
    u8 alt_g;                   /* 0x7B: Current secondary reticle green */
    u8 alt_b;                   /* 0x7C: Current secondary reticle blue */
    u8 target_alt_r;            /* 0x7D: Target secondary reticle red */
    u8 target_alt_g;            /* 0x7E: Target secondary reticle green */
    u8 target_alt_b;            /* 0x7F: Target secondary reticle blue */
} BhSceneFlareState;

#endif /* RENDER_SCENE_AND_MODELS_STATE_H */
