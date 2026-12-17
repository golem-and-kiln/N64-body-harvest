#ifndef RENDER_HUD_AND_LIGHTING_HELPERS_H
#define RENDER_HUD_AND_LIGHTING_HELPERS_H

#include "common.h"

/* Effect pool limits, list sentinels, and unit status flags. */
#define BH_HL_EFFECT_ID_MASK         0xFFU
#define BH_HL_DEBRIS_MAX_ACTIVE      0x23
#define BH_HL_EFFECT_ALLOC_FAIL      (-3)
#define BH_HL_UNIT_LIST_TAIL         (-5)
#define BH_HL_UNIT_LIST_EMPTY        (-6)
#define BH_HL_EXPLOSION_NONE         (-3)
#define BH_HL_EXPLOSION_SKIP_TRAIL   (-9)
#define BH_HL_MIN_ARC_SEGMENTS       3
#define BH_HL_BYTE_MASK              0xFFU
#define BH_HL_HALFWORD_MASK          0xFFFFU
#define BH_HL_K0_PHYS_MASK           0x1FFFFFFFU

/* Permanent effect table indices in gArenaWork_0370. */
#define BH_HL_POOL_DYNAMIC           0
#define BH_HL_POOL_PERMANENT         1
#define BH_HL_PERM_FIREBALL_SLOT     1
#define BH_HL_PERM_DEBRIS_SLOT       2

/* Lightning / electric arc update and render constants (HudAnd_013, HudAnd_014). */
#define BH_HL_ARC_MODE_CONVERGE      2U
#define BH_HL_ARC_ALPHA_MAX_INC      0xEB
#define BH_HL_ARC_ALPHA_INC          0x14U
#define BH_HL_ARC_ALPHA_MIN          0x0F
#define BH_HL_ARC_ALPHA_DECAY_TICK   0x0BU
#define BH_HL_ARC_ALPHA_DECAY        0x14
#define BH_HL_ARC_GROUND_LIFT        2
#define BH_HL_ARC_GRAVITY_FLOOR      (-0x13)
#define BH_HL_ARC_VEL_Y_MIN          (-0x14)
#define BH_HL_ARC_RGB_BASE           0xC8
#define BH_HL_ARC_RGB_MOD            55
#define BH_HL_ARC_BUDGET_VTX_MAX     0x1F5
#define BH_HL_ARC_BUDGET_SLOT_MAX    0x79
#define BH_HL_ARC_MODE_DISABLED      2U
#define BH_HL_ARC_TAIL_ALPHA         0x14U
#define BH_HL_ARC_VTX_BATCH_BYTES    0x20U

/* Fireball / blast sprite update and render constants (HudAnd_015..HudAnd_017). */
#define BH_HL_FIRE_PALETTE_BYTES     12
#define BH_HL_FIRE_PALETTE_HALF      6
#define BH_HL_FIRE_FRAME_COUNT       16
#define BH_HL_FIRE_ANGLE_MOD         256
#define BH_HL_FIRE_ALPHA_INIT        0xFFU
#define BH_HL_FIRE_TIER_1_LIMIT      0x4B
#define BH_HL_FIRE_TIER_2_LIMIT      0x96
#define BH_HL_FIRE_SPEED_FAST        3U
#define BH_HL_FIRE_SPEED_MED         2U
#define BH_HL_FIRE_SPEED_SLOW        1U
#define BH_HL_FIRE_RGB_CHANCE        3
#define BH_HL_FIRE_RGB_MOD           40
#define BH_HL_FIRE_DRGB_CHANCE       2
#define BH_HL_FIRE_DRGB_MOD          7
#define BH_HL_FIRE_MAX_LIFE_NUM      0x23
#define BH_HL_FIRE_PHASE_INIT_SCALE  0x3C
#define BH_HL_FIRE_PHASE_STEP1_ADD   0x0FU
#define BH_HL_FIRE_PHASE_RAND11      11
#define BH_HL_FIRE_PHASE_RAND5       5
#define BH_HL_FIRE_PHASE_RAND4       4
#define BH_HL_FIRE_PHASE_RAND7       7
#define BH_HL_FIRE_PHASE_RAND3       3
#define BH_HL_FIRE_PHASE_RAND2       2
#define BH_HL_FIRE_PHASE_RAND14      14
#define BH_HL_FIRE_PHASE_RAND15      15
#define BH_HL_FIRE_COLOR_BLEND_START 3U
#define BH_HL_FIRE_SIZE_SCALE        6.0
#define BH_HL_FIRE_RADIUS_DIV        0.03125
#define BH_HL_FIRE_WORLD_SCALE       4.0f
#define BH_HL_FIRE_CAM_YAW_OFFSET    0x4000
#define BH_HL_FIRE_COLOR_NORM        255.0
#define BH_HL_FIRE_TEX_FRAME_SHIFT   9
#define BH_HL_FIRE_MTX_STRIDE        0x40
#define BH_HL_FIRE_VTX_BUDGET_STEP   0x15
#define BH_HL_FIRE_LIGHT_MIN_SCALE   0x4C
#define BH_HL_FIRE_LIGHT_ATTEN_MIN   0x2E
#define BH_HL_FIRE_LIGHT_MID_SCALE   0x64
#define BH_HL_FIRE_LIGHT_R           0x7F
#define BH_HL_FIRE_LIGHT_G           0x6B
#define BH_HL_FIRE_LIGHT_B           0x5C
#define BH_HL_FIRE_LIGHT_AGE_LIMIT   0x24
#define BH_HL_FIRE_LIGHT_AGE_DIV     32.0f
#define BH_HL_FIRE_LIGHT_SCALE_DIV   128.0f
#define BH_HL_FIRE_LIGHT_RAD_BASE    0x80
#define BH_HL_FIRE_LIGHT_PARAM_MUL   0x12

/* Debris chunk creation, physics, and rendering constants (HudAnd_018..HudAnd_024). */
#define BH_HL_DEBRIS_SCALE_SHIFT     4
#define BH_HL_DEBRIS_COLOR_BASE      0x14
#define BH_HL_DEBRIS_COLOR_MOD       80
#define BH_HL_DEBRIS_SPEED_DIV       7
#define BH_HL_DEBRIS_SPEED_MOD       6
#define BH_HL_DEBRIS_SPEED_BIAS      3
#define BH_HL_DEBRIS_DIR_XZ_MOD      20
#define BH_HL_DEBRIS_DIR_XZ_BIAS     10
#define BH_HL_DEBRIS_DIR_Y_MOD       6
#define BH_HL_DEBRIS_DIR_Y_BASE      6
#define BH_HL_DEBRIS_ROT_MOD         255
#define BH_HL_DEBRIS_ANG_VEL_MOD     20
#define BH_HL_DEBRIS_ANG_VEL_BIAS    10
#define BH_HL_DEBRIS_FLAG_BOUNCE     0x01U
#define BH_HL_DEBRIS_FLAG_TRAIL      0x04U
#define BH_HL_DEBRIS_FLAG_SOLID      0x08U
#define BH_HL_DEBRIS_FLAG_SPLASH     0x10U
#define BH_HL_DEBRIS_FLAG_LIT        0x80U
#define BH_HL_DEBRIS_TRAIL_SKIP_0    0xFBU
#define BH_HL_DEBRIS_TRAIL_SKIP_1    0xFCU
#define BH_HL_DEBRIS_TRAIL_CHANCE    100
#define BH_HL_DEBRIS_TRAIL_CUTOFF    0x28
#define BH_HL_DEBRIS_TRAIL_ALT_MIN   0x29
#define BH_HL_DEBRIS_DEMO_COUNT      12
#define BH_HL_DEBRIS_DEMO_X          0x4AFC
#define BH_HL_DEBRIS_DEMO_Y          0x348
#define BH_HL_DEBRIS_DEMO_Z          (-0x680)
#define BH_HL_DEBRIS_DEMO_SCALE_BASE 0x64
#define BH_HL_DEBRIS_DEMO_SCALE_MOD  50
#define BH_HL_DEBRIS_DEMO_PARENT     (-8)
#define BH_HL_DEBRIS_DEMO_SPEED      0x64U
#define BH_HL_DEBRIS_DEMO_TEX_COUNT  8
#define BH_HL_DEBRIS_GRAV_FLOOR      (-0x13)
#define BH_HL_DEBRIS_VEL_Y_MIN       (-0x14)
#define BH_HL_DEBRIS_TRAIL_PERIOD    3U
#define BH_HL_DEBRIS_WAVE_ID         0x0D
#define BH_HL_DEBRIS_SPLASH_SFX      0x16D
#define BH_HL_DEBRIS_GAME_MODE_4     4
#define BH_HL_DEBRIS_BIT_TEST_B      0x0BU
#define BH_HL_DEBRIS_BIT_TEST_C      0x0CU
#define BH_HL_DEBRIS_MTX_STRIDE      0x40

/* F3DEX / RDP display list opcodes and state words. */
#define BH_HL_GFX_MTX                0x01040040U
#define BH_HL_GFX_VTX_2              0x0400081FU
#define BH_HL_GFX_DL                 0x06000000U
#define BH_HL_GFX_LINE3D             0xB5000000U
#define BH_HL_GFX_LINE3D_FLAG        0x0200U
#define BH_HL_GFX_CLR_GEOMMODE       0xB6000000U
#define BH_HL_GFX_SET_GEOMMODE       0xB7000000U
#define BH_HL_GFX_SETOTHERMODE_L     0xB900031DU
#define BH_HL_GFX_SETOTHERMODE_H_06  0xBA000602U
#define BH_HL_GFX_SETOTHERMODE_H_0C  0xBA000C02U
#define BH_HL_GFX_SETOTHERMODE_H_0E  0xBA000E02U
#define BH_HL_GFX_SETOTHERMODE_H_10  0xBA001001U
#define BH_HL_GFX_SETOTHERMODE_H_13  0xBA001301U
#define BH_HL_GFX_SETOTHERMODE_H_14  0xBA001402U
#define BH_HL_GFX_SP_TEXTURE_ON      0xBB000001U
#define BH_HL_GFX_SP_TEXTURE_SCALE   0x80008000U
#define BH_HL_GFX_POPMTX             0xBD000000U
#define BH_HL_GFX_LOADSYNC           0xE6000000U
#define BH_HL_GFX_PIPESYNC           0xE7000000U
#define BH_HL_GFX_SETTILESIZE        0xF2000000U
#define BH_HL_GFX_LOADBLOCK          0xF3000000U
#define BH_HL_GFX_SETTILE_LOAD_A     0xF5900000U
#define BH_HL_GFX_SETTILE_LOAD_B     0xF5900040U
#define BH_HL_GFX_SETTILE_DRAW_A     0xF5800400U
#define BH_HL_GFX_SETTILE_DRAW_B     0xF5800440U
#define BH_HL_GFX_SETPRIMCOLOR       0xFA000000U
#define BH_HL_GFX_SETENVCOLOR        0xFB000000U
#define BH_HL_GFX_SETCOMBINE_FIRE_W0 0xFC119625U
#define BH_HL_GFX_SETCOMBINE_FIRE_W1 0xFF37FE38U
#define BH_HL_GFX_SETCOMBINE_FULL_W0 0xFCFFFFFFU
#define BH_HL_GFX_SETCOMBINE_DEB_A   0xFFFDF6FBU
#define BH_HL_GFX_SETCOMBINE_DEB_B   0xFFFE7838U
#define BH_HL_GFX_SETTIMG_IA8        0xFD900000U

/* Function pointer type for invoking BhWorld_TestBitmaskPair with its real 2-arg ABI. */
typedef s32 (*BhHudLgtBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHudLgtAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhHudLgtAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023 / gBhState_0266. */
typedef struct BhHudLgtGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / segment address */
} BhHudLgtGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhHudLgtVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    s16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: Texture S coordinate */
    s16 t;    /* 0x0A: Texture T coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhHudLgtVtx;

/* 0x0C-byte effect list header slot in gArenaWork_0364. */
typedef struct BhHudLgtEffectSlot {
    u8 effect_type;    /* 0x00: Effect archetype ID */
    u8 flags;          /* 0x01: Active/state flags */
    u16 reserved_02;   /* 0x02..0x03: Unused header halfword */
    u8 unit_count;     /* 0x04: Number of units linked in list */
    u8 reserved_05;    /* 0x05: Unused alignment byte */
    s16 head_unit;     /* 0x06: Head unit index (-6 when empty) */
    s16 tail_unit;     /* 0x08: Tail unit index (-6 when empty) */
    s16 anchor_unit;   /* 0x0A: Anchor unit index (-6 when none) */
} BhHudLgtEffectSlot;

/* 0x14-byte payload for lightning arc segment units (HudAnd_013, HudAnd_014). */
typedef struct BhHudLgtArcPayload {
    s16 pos_x;      /* 0x00: Segment world X position */
    s16 pos_y;      /* 0x02: Segment world Y position */
    s16 pos_z;      /* 0x04: Segment world Z position */
    s8 vel_x;       /* 0x06: X velocity / head color R */
    s8 vel_y;       /* 0x07: Y velocity / head color G */
    s8 vel_z;       /* 0x08: Z velocity / head color B */
    u8 alpha;       /* 0x09: Segment alpha / converge countdown timer */
    u8 age;         /* 0x0A: Segment age / converge mode (2 = converge) */
    u8 data_0B[9];  /* 0x0B..0x13: Remaining payload bytes */
} BhHudLgtArcPayload;

/* 0x14-byte payload for fireball primary unit 0 (HudAnd_015..HudAnd_017). */
typedef struct BhHudLgtFireHeadPayload {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    u8 color_cur[6];  /* 0x06..0x0B: Current primary/env RGB bytes */
    u8 age;           /* 0x0C: Elapsed animation tick counter */
    u8 data_0D[7];    /* 0x0D..0x13: Remaining payload bytes */
} BhHudLgtFireHeadPayload;

/* 0x14-byte payload for fireball mid unit 1 (HudAnd_015..HudAnd_017). */
typedef struct BhHudLgtFireColorPayload {
    u8 color_tgt[6];  /* 0x00..0x05: Target primary/env RGB bytes */
    u8 frame_idx;     /* 0x06: Sprite sheet texture frame index (0..15) */
    u8 data_07;       /* 0x07: Secondary frame byte */
    u8 roll_byte;     /* 0x08: Billboard roll angle (scaled by << 8) */
    u8 env_alpha;     /* 0x09: Environment alpha value */
    u8 prim_alpha;    /* 0x0A: Primary alpha value */
    u8 speed_tier;    /* 0x0B: Playback speed divisor (1, 2, or 3) */
    u8 data_0C[8];    /* 0x0C..0x13: Remaining payload bytes */
} BhHudLgtFireColorPayload;

/* 0x14-byte payload for fireball tail unit 2 (HudAnd_015..HudAnd_017). */
typedef struct BhHudLgtFireSizePayload {
    u16 radius_scale; /* 0x00..0x01: Dynamic fireball radius multiplier */
    u8 tint_r;        /* 0x02: Light tint red offset */
    u8 tint_g;        /* 0x03: Light tint green offset */
    u8 tint_b;        /* 0x04: Light tint blue offset */
    s8 dtint_r;       /* 0x05: Light tint red step */
    s8 dtint_g;       /* 0x06: Light tint green step */
    s8 dtint_b;       /* 0x07: Light tint blue step */
    u8 data_08[12];   /* 0x08..0x13: Remaining payload bytes */
} BhHudLgtFireSizePayload;

/* 0x14-byte payload for debris primary unit 0 (HudAnd_018, HudAnd_023, HudAnd_024). */
typedef struct BhHudLgtDebrisHeadPayload {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    s8 color_r;       /* 0x06: Red vertex/prim color channel */
    s8 color_g;       /* 0x07: Green vertex/prim color channel */
    s8 color_b;       /* 0x08: Blue vertex/prim color channel */
    u8 trail_id;      /* 0x09: Attached smoke trail effect ID */
    u8 trail_timer;   /* 0x0A: Trail emission tick counter */
    u8 flags;         /* 0x0B: Debris behavior bitmask */
    u8 data_0C[8];    /* 0x0C..0x13: Remaining payload bytes */
} BhHudLgtDebrisHeadPayload;

/* 0x14-byte payload for debris model unit 1 (HudAnd_018, HudAnd_023, HudAnd_024). */
typedef struct BhHudLgtDebrisModelPayload {
    u32 model_dl_addr; /* 0x00..0x03: Guest display list / segment pointer */
    u8 data_04[16];    /* 0x04..0x13: Remaining payload bytes */
} BhHudLgtDebrisModelPayload;

/* 0x14-byte payload for debris kinematics unit 2 (HudAnd_018..HudAnd_024). */
typedef struct BhHudLgtDebrisKinPayload {
    s8 vel_x;         /* 0x00: World X velocity */
    s8 vel_y;         /* 0x01: World Y velocity */
    s8 vel_z;         /* 0x02: World Z velocity */
    u8 rot_x;         /* 0x03: Euler X rotation (upper 8 bits) */
    u8 rot_y;         /* 0x04: Euler Y rotation (upper 8 bits) */
    u8 rot_z;         /* 0x05: Euler Z rotation (upper 8 bits) */
    s8 ang_vel_x;     /* 0x06: Euler X angular velocity */
    s8 ang_vel_y;     /* 0x07: Euler Y angular velocity */
    s8 ang_vel_z;     /* 0x08: Euler Z angular velocity */
    u8 data_09[11];   /* 0x09..0x13: Remaining payload bytes */
} BhHudLgtDebrisKinPayload;

/* 0x14-byte overlay union covering all unit payload variants in gArenaWork_0024. */
typedef union BhHudLgtUnitPayload {
    BhHudLgtArcPayload arc;
    BhHudLgtFireHeadPayload fire_head;
    BhHudLgtFireColorPayload fire_color;
    BhHudLgtFireSizePayload fire_size;
    BhHudLgtDebrisHeadPayload debris_head;
    BhHudLgtDebrisModelPayload debris_model;
    BhHudLgtDebrisKinPayload debris_kin;
} BhHudLgtUnitPayload;

/* 0x1C-byte shared particle/effect unit slot in gArenaWork_0024. */
typedef struct BhHudLgtUnit {
    u8 flags;                    /* 0x00: Allocation and mode flags */
    u8 owner_effect;             /* 0x01: Owning effect index */
    s16 param_02;                /* 0x02: Line width / fireball size / debris scale */
    s16 next_unit;               /* 0x04: Next unit index in chain (-5/-6 sentinel) */
    s16 prev_unit;               /* 0x06: Previous unit index in chain (-4 = head) */
    BhHudLgtUnitPayload payload; /* 0x08..0x1B: Variant-specific payload */
} BhHudLgtUnit;

/* 3D float vector matching gArenaWork_0352 and gArenaWork_0353. */
typedef struct BhHudLgtVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhHudLgtVec3f;

/* 3-word RGB preset table matching gGameData_0216. */
typedef struct BhHudLgtRgbPreset {
    s32 r;
    s32 g;
    s32 b;
} BhHudLgtRgbPreset;

#endif /* RENDER_HUD_AND_LIGHTING_HELPERS_H */
