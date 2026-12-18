#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_HELPERS_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_HELPERS_H

#include "common.h"

/* Effect pool counts, sentinels, and load-shedding thresholds. */
#define BH_DP_DYN_SLOT_COUNT           0x1E
#define BH_DP_PERM_SLOT_COUNT          0x16
#define BH_DP_PARTICLE_POOL_SIZE       0x50
#define BH_DP_SLOT_SKIP                0xFEU
#define BH_DP_EFFECT_TYPE_SKIP         0xFAU
#define BH_DP_EFFECT_PERM_MIN          0x0AU
#define BH_DP_PARTICLE_NONE            0xFFU
#define BH_DP_PARTICLE_KIND_PALETTE    0x0EU
#define BH_DP_BYTE_MASK                0xFFU
#define BH_DP_VTX_LOAD_MED_THRESH      0x28B
#define BH_DP_VTX_MAX_LIMIT            0x321
#define BH_DP_LOAD_NORMAL              0U
#define BH_DP_LOAD_MED                 1U
#define BH_DP_LOAD_HIGH                2U

/* Game-mode overlay and bitmask constants used in DestructiblesAnd_013. */
#define BH_DP_MODE_GAME                2
#define BH_DP_MODE_ALT                 4
#define BH_DP_SUBMODE_SKIP             2U
#define BH_DP_BIT_NO_HUD_OVERLAY       0x1E
#define BH_DP_STAGE_OVERLAY_MIN        6

/* F3DEX / RDP display-list opcodes emitted before drawing active effects. */
#define BH_DP_GFX_DP_PIPESYNC          0xE7000000U
#define BH_DP_GFX_SP_CLEAR_GEOM        0xB6000000U
#define BH_DP_GFX_SP_SET_GEOM          0xB7000000U
#define BH_DP_GFX_GEOM_ALL             0xFFFFFFFFU
#define BH_DP_GFX_GEOM_EFFECTS         0x00000205U
#define BH_DP_GFX_DP_SETOTHERMODE_H_14 0xBA001402U
#define BH_DP_GFX_DP_SETOTHERMODE_L    0xB900031DU
#define BH_DP_GFX_RENDERMODE_EFFECTS   0x00407858U
#define BH_DP_GFX_DP_SETCOMBINE_HI     0xFCFFFFFFU
#define BH_DP_GFX_DP_SETCOMBINE_LO     0xFFFE793CU

/* Dynamic effect types (0..9) dispatched from gArenaWork_0364. */
typedef enum BhDpDynamicEffectType {
    BH_DP_FX_SMOKE_TRAIL  = 0,
    BH_DP_FX_PHOTON_BURST = 1,
    BH_DP_FX_ELECTRIC_ARC = 2,
    BH_DP_FX_SMOKE_PUFFS  = 3,
    BH_DP_FX_SPURT        = 4,
    BH_DP_FX_JET_STREAM   = 5,
    BH_DP_FX_RIBBON_TRAIL = 6,
    BH_DP_FX_NUKE         = 7,
    BH_DP_FX_LIGHTNING    = 8,
    BH_DP_FX_BEAM_STREAM  = 9
} BhDpDynamicEffectType;

/* Permanent effect types (10..30) dispatched from gArenaWork_0370. */
typedef enum BhDpPermanentEffectType {
    BH_DP_PFX_BLAST_PUFF    = 10,
    BH_DP_PFX_EXPAND_RING   = 15,
    BH_DP_PFX_STARBURST     = 16,
    BH_DP_PFX_SCORE_POPUP   = 18,
    BH_DP_PFX_BARRIER       = 21,
    BH_DP_PFX_FIRE          = 22,
    BH_DP_PFX_ELECTRIC_BEAM = 24,
    BH_DP_PFX_BEAM_TRAIL    = 25,
    BH_DP_PFX_TRIPLE_SPINNER = 26,
    BH_DP_PFX_MINI_PHOTON   = 27,
    BH_DP_PFX_FIREBALL      = 28,
    BH_DP_PFX_WATER_DROPLET = 29,
    BH_DP_PFX_MODEL         = 30
} BhDpPermanentEffectType;

/* Union for converting between guest addresses, host pointers, and ABI-corrected fn ptrs. */
typedef union BhDpAddrConv {
    uintptr_t addr;
    const void *const_ptr;
    void *ptr;
    void (*void_fn)(void);
    s32 (*bitmask_test_fn)(s32, s32);
} BhDpAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0266. */
typedef struct BhDpGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word */
} BhDpGfxCmd;

/* 0x0C-byte effect list header slot in gArenaWork_0364 (dynamic) and gArenaWork_0370 (permanent). */
typedef struct BhDpEffectSlot {
    u8 effect_type;   /* 0x00: Effect archetype ID */
    u8 flags;         /* 0x01: Active/state flags */
    u16 reserved_02;  /* 0x02..0x03: Unused header halfword */
    u8 unit_count;    /* 0x04: Number of units linked in list */
    u8 reserved_05;   /* 0x05: Alignment byte */
    s16 head_unit;    /* 0x06: Head unit index */
    s16 tail_unit;    /* 0x08: Tail unit index */
    s16 anchor_unit;  /* 0x0A: Anchor unit index */
} BhDpEffectSlot;

/* 0x14-byte smoke/spark particle slot in gArenaWork_0415 (80 slots). */
typedef struct BhDpParticle {
    s16 pos_x;      /* 0x00: World X coordinate */
    s16 pos_y;      /* 0x02: World Y coordinate */
    s16 pos_z;      /* 0x04: World Z coordinate */
    u8 color_r;     /* 0x06: Red color channel */
    u8 color_g;     /* 0x07: Green color channel */
    u8 color_b;     /* 0x08: Blue color channel */
    u8 slot_09;     /* 0x09: Reserved alignment byte */
    s16 scale;      /* 0x0A: Current particle scale (0 = free slot) */
    u8 kind;        /* 0x0C: Archetype index into gGameData_0212 / gGameData_0213 */
    u8 alpha;       /* 0x0D: Current alpha opacity */
    u8 frame;       /* 0x0E: Current animation frame index */
    u8 delay;       /* 0x0F: Initial delay frames before updating */
    s8 scale_delta; /* 0x10: Per-tick scale delta */
    s8 vel_y;       /* 0x11: Per-tick vertical velocity */
    s8 fade_rate;   /* 0x12: Per-tick alpha fade rate */
    u8 slot_13;     /* 0x13: Trailing alignment byte */
} BhDpParticle;

/* 8-byte particle behavior archetype record in gGameData_0212. */
typedef struct BhDpParticleBehavior {
    s8 frame_count; /* 0x00: Number of animation frames */
    s8 scale_delta; /* 0x01: Initial per-tick scale delta */
    s8 vel_y;       /* 0x02: Initial per-tick vertical velocity */
    s8 fade_rate;   /* 0x03: Initial per-tick alpha fade rate */
    u8 data_04[4];  /* 0x04..0x07: Remaining archetype parameters */
} BhDpParticleBehavior;

/* 4-byte particle initial RGBA record in gGameData_0213. */
typedef struct BhDpParticleColor {
    u8 color_r; /* 0x00: Initial red channel */
    u8 color_g; /* 0x01: Initial green channel */
    u8 color_b; /* 0x02: Initial blue channel */
    u8 alpha;   /* 0x03: Initial alpha opacity */
} BhDpParticleColor;

/* 0x24-byte debug transform dump layout rooted at gBhConstFlt_0108. */
typedef struct BhDpDebugTransform {
    union {
        f32 f[3];
        u8 b[12];
    } trans;       /* 0x00..0x0B: Translation vector as floats and raw bytes */
    u8 info_0c[8]; /* 0x0C..0x13: First 8-byte debug info row */
    u8 info_14[8]; /* 0x14..0x1B: Second 8-byte debug info row */
    u8 info_1c[8]; /* 0x1C..0x23: Third 8-byte debug info row */
} BhDpDebugTransform;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_HELPERS_H */
