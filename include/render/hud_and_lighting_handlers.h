#ifndef RENDER_HUD_AND_LIGHTING_HANDLERS_H
#define RENDER_HUD_AND_LIGHTING_HANDLERS_H

#include "common.h"

/* Effect pool IDs, pool selectors, and linked-list sentinels. */
#define BH_HH_POOL_DYNAMIC                 0
#define BH_HH_POOL_PERMANENT               1
#define BH_HH_PERM_SLOT_GLOW               7U
#define BH_HH_PERM_SLOT_BEAM               0x0BU
#define BH_HH_FX_TYPE_LIGHTNING            8U
#define BH_HH_FX_SLOT_NONE                 0xFBU
#define BH_HH_UNIT_INVALID                 (-3)
#define BH_HH_UNIT_LIST_TAIL               (-5)
#define BH_HH_UNIT_LIST_EMPTY              (-6)
#define BH_HH_BYTE_MASK                    0xFFU
#define BH_HH_HALFWORD_MASK                0xFFFFU
#define BH_HH_K0_PHYS_MASK                 0x1FFFFFFFU

/* Billboard glow / flare constants (HudAnd_073 - HudAnd_077). */
#define BH_HH_WORLD_SCALE                  4.0f
#define BH_HH_CAM_YAW_OFFSET               0x4000
#define BH_HH_GLOW_ALPHA_OPAQUE            0xFFU
#define BH_HH_GLOW_STAGE_DEFAULT           0xFFU
#define BH_HH_GLOW_STAGE_SCALE_MAX         3
#define BH_HH_GLOW_SPARKLE_TYPE            9U
#define BH_HH_GLOW_KILL_PARAM_A            (-0x1E)
#define BH_HH_GLOW_KILL_PARAM_B            0
#define BH_HH_GLOW_KILL_RATE               0x28
#define BH_HH_GLOW_CULL_SCALE_MUL          6
#define BH_HH_GLOW_VTX_BUDGET_STEP         0x15
#define BH_HH_GLOW_TERRAIN_LIGHT_PARAM     0x12C

/* Lightning bolt constants (HudAnd_078 - HudAnd_082). */
#define BH_HH_LIGHTNING_STEP_DIV           100.0f
#define BH_HH_LIGHTNING_SEG_MIN            2
#define BH_HH_LIGHTNING_SEG_MAX            0x0F
#define BH_HH_LIGHTNING_SEG_LIMIT          0x10
#define BH_HH_LIGHTNING_TIMER_INF          0xFFU
#define BH_HH_LIGHTNING_LIGHT_RGB          0xFFU
#define BH_HH_LIGHTNING_WAVE_KIND          7
#define BH_HH_LIGHTNING_TINT_MOD           6
#define BH_HH_LIGHTNING_TEX_COUNT          4
#define BH_HH_LIGHTNING_TEX_SHIFT          9U
#define BH_HH_LIGHTNING_JITTER_MOD         5
#define BH_HH_LIGHTNING_JITTER_STEP        4
#define BH_HH_LIGHTNING_JITTER_BASE        0x14
#define BH_HH_LIGHTNING_SIGN_MOD           11
#define BH_HH_LIGHTNING_SIGN_THRESH        6
#define BH_HH_LIGHTNING_QUAD_TC_MAX        0x800
#define BH_HH_LIGHTNING_VTX_BATCH_BYTES    0x20U
#define BH_HH_LIGHTNING_QUAD_VTX_COUNT     4
#define BH_HH_LIGHTNING_COLOR_DIM          0xC8U
#define BH_HH_LIGHTNING_COLOR_FULL         0xFFU

/* Energy column / beam constants (HudAnd_083 - HudAnd_084). */
#define BH_HH_BEAM_ALPHA_INIT              0xF5U
#define BH_HH_BEAM_PANEL_COUNT             8
#define BH_HH_BEAM_PANEL_FRAME_MOD         16

/* F3DEX / RDP display list command words. */
#define BH_HH_GFX_MTX                      0x01040040U
#define BH_HH_GFX_VTX_4                    0x0400103FU
#define BH_HH_GFX_DL                       0x06000000U
#define BH_HH_GFX_TRI2                     0xB1000206U
#define BH_HH_GFX_TRI2_QUAD_W1             0x00040602U
#define BH_HH_GFX_CLR_GEOMMODE             0xB6000000U
#define BH_HH_GFX_SET_GEOMMODE             0xB7000000U
#define BH_HH_GFX_SETOTHERMODE_L           0xB900031DU
#define BH_HH_GFX_SETOTHERMODE_H_06        0xBA000602U
#define BH_HH_GFX_SETOTHERMODE_H_0C        0xBA000C02U
#define BH_HH_GFX_SETOTHERMODE_H_0E        0xBA000E02U
#define BH_HH_GFX_SETOTHERMODE_H_10        0xBA001001U
#define BH_HH_GFX_SETOTHERMODE_H_13        0xBA001301U
#define BH_HH_GFX_SETOTHERMODE_H_14        0xBA001402U
#define BH_HH_GFX_SP_TEXTURE_ON            0xBB000001U
#define BH_HH_GFX_SP_TEXTURE_SCALE         0x80008000U
#define BH_HH_GFX_POPMTX                   0xBD000000U
#define BH_HH_GFX_LOADSYNC                 0xE6000000U
#define BH_HH_GFX_PIPESYNC                 0xE7000000U
#define BH_HH_GFX_SETTILESIZE              0xF2000000U
#define BH_HH_GFX_SETTILESIZE_32X32        0x0007C07CU
#define BH_HH_GFX_LOADBLOCK                0xF3000000U
#define BH_HH_GFX_LOADBLOCK_32X32          0x070FF400U
#define BH_HH_GFX_SETTILE_LOAD             0xF5900000U
#define BH_HH_GFX_SETTILE_LOAD_W1          0x07080200U
#define BH_HH_GFX_SETTILE_DRAW             0xF5800400U
#define BH_HH_GFX_SETTILE_DRAW_W1          0x00080200U
#define BH_HH_GFX_SETPRIMCOLOR             0xFA000000U
#define BH_HH_GFX_SETCOMBINE_GLOW_W0       0xFC119603U
#define BH_HH_GFX_SETCOMBINE_GLOW_W1       0xFF0FFFFFU
#define BH_HH_GFX_SETCOMBINE_BOLT_W0       0xFCFF99FFU
#define BH_HH_GFX_SETCOMBINE_BOLT_W1       0xFF327F3FU
#define BH_HH_GFX_SETTIMG_IA8              0xFD900000U

/* Lightning tint selection modes in HudAnd_082. */
typedef enum BhHudHhBoltTintMode {
    BH_HH_BOLT_TINT_GREEN = 1,
    BH_HH_BOLT_TINT_BLUE  = 2
} BhHudHhBoltTintMode;

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHudHhAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhHudHhAddrConv;

/* 3D float vector matching gArenaWork_0352 and gArenaWork_0353. */
typedef struct BhHudHhVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhHudHhVec3f;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHudHhGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} BhHudHhGfxCmd;

/* 16-byte F3DEX textured/colored vertex emitted into gBhState_0040. */
typedef struct BhHudHhVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    s16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate (S10.5) */
    s16 t;    /* 0x0A: T texture coordinate (S10.5) */
    u8 r;     /* 0x0C: Vertex red channel */
    u8 g;     /* 0x0D: Vertex green channel */
    u8 b;     /* 0x0E: Vertex blue channel */
    u8 a;     /* 0x0F: Vertex alpha channel */
} BhHudHhVtx;

/* 0x0C-byte effect slot header in gArenaWork_0364. */
typedef struct BhHudHhEffectSlot {
    u8 effect_type;    /* 0x00: Effect archetype ID (8 = lightning) */
    u8 flags;          /* 0x01: Active/state flags */
    u16 header_02;     /* 0x02..0x03: Unused header halfword */
    u8 unit_count;     /* 0x04: Linked unit count */
    u8 header_05;      /* 0x05: Alignment header byte */
    s16 head_unit;     /* 0x06: First unit index (-5/-6 when empty) */
    s16 tail_unit;     /* 0x08: Last unit index (-5/-6 when empty) */
    s16 anchor_unit;   /* 0x0A: Anchor unit index */
} BhHudHhEffectSlot;

/* 0x14-byte payload for billboard glow/corona units (HudAnd_073 - HudAnd_077). */
typedef struct BhHudHhGlowPayload {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    u8 color_r;       /* 0x06: Glow red channel */
    u8 color_g;       /* 0x07: Glow green channel */
    u8 color_b;       /* 0x08: Glow blue channel */
    u8 alpha;         /* 0x09: Glow alpha channel */
    u8 scale_stage;   /* 0x0A: Scale factor (< 3 scales radius by stage / 2) */
    u8 sprite_id;     /* 0x0B: Linked DestructiblesAnd_015 sparkle/sprite ID */
    u8 data_0C[8];    /* 0x0C..0x13: Trailing payload bytes */
} BhHudHhGlowPayload;

/* 0x14-byte payload for lightning ribbon segment units (HudAnd_078 - HudAnd_082). */
typedef struct BhHudHhLightningPayload {
    s16 pos_x;        /* 0x00: Segment world X coordinate */
    s16 pos_y;        /* 0x02: Segment world Y coordinate */
    s16 pos_z;        /* 0x04: Segment world Z coordinate */
    u8 timer;         /* 0x06: Remaining lifetime ticks (0xFF = infinite) */
    u8 bolt_passes;   /* 0x07: Bolt pass count + 1 (1 = hidden, >1 = N-1 bolts) */
    u8 data_08[12];   /* 0x08..0x13: Trailing payload bytes */
} BhHudHhLightningPayload;

/* 0x14-byte payload for energy beam primary unit 0 (HudAnd_083 - HudAnd_084). */
typedef struct BhHudHhBeamHeadPayload {
    s16 pos_x;        /* 0x00: Column base world X coordinate */
    s16 pos_y;        /* 0x02: Column base world Y coordinate */
    s16 pos_z;        /* 0x04: Column base world Z coordinate */
    u8 alpha;         /* 0x06: Beam alpha (starts at 0xF5) */
    u8 damage_active; /* 0x07: Non-zero when beam damages nearby entities */
    s16 owner_id;     /* 0x08: Owning object/building ID */
    u8 style;         /* 0x0A: Beam style / palette index */
    u8 data_0B[9];    /* 0x0B..0x13: Trailing payload bytes */
} BhHudHhBeamHeadPayload;

/* 0x14-byte payload for energy beam secondary unit 1 (HudAnd_083). */
typedef struct BhHudHhBeamExtPayload {
    s16 radius_x;                             /* 0x00: Column X half-width */
    s16 radius_z;                             /* 0x02: Column Z half-width */
    u8 panel_frames[BH_HH_BEAM_PANEL_COUNT];  /* 0x04..0x0B: Animated frame index per wall panel */
    u8 data_0C[8];                            /* 0x0C..0x13: Trailing payload bytes */
} BhHudHhBeamExtPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhHudHhUnitPayload {
    BhHudHhGlowPayload glow;
    BhHudHhLightningPayload lightning;
    BhHudHhBeamHeadPayload beam_head;
    BhHudHhBeamExtPayload beam_ext;
} BhHudHhUnitPayload;

/* 0x1C-byte shared particle/effect unit slot in gArenaWork_0024. */
typedef struct BhHudHhUnit {
    u8 flags;                    /* 0x00: Allocation and mode flags */
    u8 owner_effect;             /* 0x01: Owning effect slot index */
    s16 scale;                   /* 0x02: Glow radius / beam height */
    s16 next_unit;               /* 0x04: Next unit index in linked list */
    s16 prev_unit;               /* 0x06: Previous unit index in linked list */
    BhHudHhUnitPayload payload;  /* 0x08..0x1B: Effect-specific payload */
} BhHudHhUnit;

#endif /* RENDER_HUD_AND_LIGHTING_HANDLERS_H */
