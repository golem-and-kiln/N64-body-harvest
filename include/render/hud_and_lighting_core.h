#ifndef RENDER_HUD_AND_LIGHTING_CORE_H
#define RENDER_HUD_AND_LIGHTING_CORE_H

#include "common.h"

/* Effect pool capacities, slot IDs, and list sentinels. */
#define BH_HUD_FX_SLOT_PUFF             0U
#define BH_HUD_FX_SLOT_FIRE             0x0CU
#define BH_HUD_FX_TYPE_SPARKS           2U
#define BH_HUD_FX_SLOT_NONE             0xFBU
#define BH_HUD_UNIT_INVALID             (-3)
#define BH_HUD_UNIT_LIST_TAIL           (-5)
#define BH_HUD_UNIT_LIST_EMPTY          (-6)
#define BH_HUD_UNIT_FLAG_ACTIVE         0x01U

/* System load throttling thresholds (gArenaWork_0410 / gArenaWork_0411). */
#define BH_HUD_LOAD_MEDIUM              1U
#define BH_HUD_LOAD_HIGH                2U
#define BH_HUD_PUFF_THROTTLE_MOD        10
#define BH_HUD_PUFF_THROTTLE_CUTOFF     5
#define BH_HUD_LINE_LIST_OFFSET         0xE380
#define BH_HUD_LINE_CMD_CAP             0x230

/* Fire effect constants (HudAnd_001 - HudAnd_005). */
#define BH_HUD_FIRE_MIN_SIZE            0x10U
#define BH_HUD_FIRE_MIN_DURATION        0x12U
#define BH_HUD_FIRE_DURATION_INF        0xFFFFU
#define BH_HUD_FIRE_GROW_TICKS          8U
#define BH_HUD_FIRE_ANIM_FRAMES         0x10U
#define BH_HUD_FIRE_SHRINK_THRESH       8U
#define BH_HUD_FIRE_TEX_SHIFT           9U
#define BH_HUD_FIRE_SMOKE_CHANCE_MOD    8
#define BH_HUD_FIRE_SMOKE_LIFE          0x0CU
#define BH_HUD_FIRE_SMOKE_RGB_MOD       50
#define BH_HUD_FIRE_SMOKE_RGB_BASE      0x46
#define BH_HUD_FIRE_LIGHT_KIND          1
#define BH_HUD_U16_MASK                 0xFFFF
#define BH_HUD_RGB_MAX                  0xFFU

/* Colored puff/blast effect constants (HudAnd_006 - HudAnd_009). */
#define BH_HUD_PUFF_INIT_SCALE          0x0F
#define BH_HUD_PUFF_PALETTE_COUNT       3
#define BH_HUD_PUFF_SPAWN_SOUND_ID      2
#define BH_HUD_PUFF_COLOR_STEP          10
#define BH_HUD_PUFF_ALPHA_KILL_THRESH   4U
#define BH_HUD_PUFF_ALPHA_STEP          3U
#define BH_HUD_PUFF_SCALE_STEP          8
#define BH_HUD_PUFF_TILE_DIM            0x20U

/* Sparks particle system constants (HudAnd_010 - HudAnd_012). */
#define BH_HUD_SPARK_MAX_COUNT          0x28U
#define BH_HUD_SPARK_VIS_RADIUS         0x96U
#define BH_HUD_SPARK_SPREAD_DIV         255.0
#define BH_HUD_SPARK_SIGN_MOD           21
#define BH_HUD_SPARK_SIGN_THRESH        10
#define BH_HUD_SPARK_DIR_LIFE           0xFFU
#define BH_HUD_SPARK_RADIAL_LIFE        0x0CU

/* Billboard culling, vertex, and F3DEX/RDP display list constants. */
#define BH_HUD_WORLD_SCALE              4.0f
#define BH_HUD_CAM_YAW_OFFSET           0x4000
#define BH_HUD_K0_PHYS_MASK             0x1FFFFFFFU
#define BH_HUD_VTX_PER_QUAD             4
#define BH_HUD_QUAD_TC_MAX              0x800
#define BH_HUD_VTX_ALPHA_OPAQUE         0xFFU
#define BH_HUD_DL_PIPESYNC              0xE7000000U
#define BH_HUD_DL_LOADSYNC              0xE6000000U
#define BH_HUD_DL_COMBINE_FIRE_W0       0xFCFF99FFU
#define BH_HUD_DL_COMBINE_FIRE_W1       0xFF327F3FU
#define BH_HUD_DL_SETTIMG_IA8           0xFD900000U
#define BH_HUD_DL_SETTILE_LOAD          0xF5900000U
#define BH_HUD_DL_SETTILE_LOAD_W1       0x07080200U
#define BH_HUD_DL_LOADBLOCK             0xF3000000U
#define BH_HUD_DL_LOADBLOCK_32X32       0x070FF400U
#define BH_HUD_DL_SETTILE_DRAW          0xF5800400U
#define BH_HUD_DL_SETTILE_DRAW_W1       0x00080200U
#define BH_HUD_DL_SETTILESIZE           0xF2000000U
#define BH_HUD_DL_SETTILESIZE_32X32     0x0007C07CU
#define BH_HUD_DL_VTX_4                 0x0400103FU
#define BH_HUD_DL_TRI2                  0xB1000206U
#define BH_HUD_DL_TRI2_QUAD_W1          0x00060204U

/* Sparks emitter emission modes stored in BhHudSparkEmitterPayload.mode. */
typedef enum BhHudSparkMode {
    BH_HUD_SPARK_MODE_PARTICLE = 0,
    BH_HUD_SPARK_MODE_DIR      = 1,
    BH_HUD_SPARK_MODE_RADIAL   = 2
} BhHudSparkMode;

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHudAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhHudAddrConv;

/* 3-byte RGB color entry in gGameData_0210. */
typedef struct BhHudColorRgb {
    u8 r;
    u8 g;
    u8 b;
} BhHudColorRgb;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHudGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} BhHudGfxCmd;

/* 16-byte F3DEX textured/colored vertex emitted into gBhState_0040. */
typedef struct BhHudVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag (0) */
    s16 s;    /* 0x08: S texture coordinate (S10.5) */
    s16 t;    /* 0x0A: T texture coordinate (S10.5) */
    u8 r;     /* 0x0C: Vertex red channel */
    u8 g;     /* 0x0D: Vertex green channel */
    u8 b;     /* 0x0E: Vertex blue channel */
    u8 a;     /* 0x0F: Vertex alpha channel */
} BhHudVtx;

/* 0x0C-byte dynamic or permanent effect slot header in gArenaWork_0364 / gArenaWork_0370. */
typedef struct BhHudEffectSlot {
    u8 effect_type;     /* 0x00: Effect type ID (2 = sparks, 0xFA = free) */
    u8 flags;           /* 0x01: Active/permanent flags */
    u8 data_02[2];      /* 0x02..0x03: Unidentified header bytes */
    u8 unit_count;      /* 0x04: Active units linked in this slot */
    u8 data_05;         /* 0x05: Alignment/header byte */
    s16 head_idx;       /* 0x06: First unit index (-6 when empty) */
    s16 tail_idx;       /* 0x08: Last unit index (-6 when empty) */
    s16 anchor_unit_idx; /* 0x0A: Anchor/emitter unit index */
} BhHudEffectSlot;

/* 0x14-byte fire head unit payload at offset 0x08 of BhHudEffectUnit. */
typedef struct BhHudFireHeadPayload {
    s16 pos_x;     /* 0x08: World X coordinate */
    s16 pos_y;     /* 0x0A: World Y coordinate */
    s16 pos_z;     /* 0x0C: World Z coordinate */
    u8 color_r;    /* 0x0E: Base red channel */
    u8 color_g;    /* 0x0F: Base green channel */
    u8 color_b;    /* 0x10: Base blue channel */
    u8 bright_r;   /* 0x11: Highlighted red channel (1.5x clamped) */
    u8 bright_g;   /* 0x12: Highlighted green channel (1.5x clamped) */
    u8 bright_b;   /* 0x13: Highlighted blue channel (1.5x clamped) */
    u8 data_14[8]; /* 0x14..0x1B: Trailing unit bytes */
} BhHudFireHeadPayload;

/* 0x14-byte fire tail unit payload at offset 0x08 of BhHudEffectUnit. */
typedef struct BhHudFireTailPayload {
    u16 duration;     /* 0x08: Remaining lifetime ticks (0xFFFF = infinite) */
    s16 target_scale; /* 0x0A: Clamped full fire scale */
    u8 anim_frame;    /* 0x0C: Current flame texture frame (0..15) */
    u8 grow_ticks;    /* 0x0D: Remaining initial grow-in ticks */
    u8 data_0E[14];   /* 0x0E..0x1B: Trailing unit bytes */
} BhHudFireTailPayload;

/* 0x14-byte colored puff/blast unit payload at offset 0x08 of BhHudEffectUnit. */
typedef struct BhHudPuffPayload {
    s16 pos_x;       /* 0x08: World X coordinate */
    s16 pos_y;       /* 0x0A: World Y coordinate */
    s16 pos_z;       /* 0x0C: World Z coordinate */
    u8 color_r;      /* 0x0E: Current red channel */
    u8 color_g;      /* 0x0F: Current green channel */
    u8 color_b;      /* 0x10: Current blue channel */
    u8 palette_idx;  /* 0x11: Target color index in gGameData_0210 */
    u8 alpha;        /* 0x12: Current alpha/fade value */
    u8 style;        /* 0x13: Quad orientation selector (0 vs non-zero) */
    u8 data_14[8];   /* 0x14..0x1B: Trailing unit bytes */
} BhHudPuffPayload;

/* 0x14-byte sparks emitter unit payload at offset 0x08 of BhHudEffectUnit. */
typedef struct BhHudSparkEmitterPayload {
    s16 pos_x;     /* 0x08: Emitter world X coordinate */
    s16 pos_y;     /* 0x0A: Emitter world Y coordinate */
    s16 pos_z;     /* 0x0C: Emitter world Z coordinate */
    u8 color_r;    /* 0x0E: Spark red channel */
    u8 color_g;    /* 0x0F: Spark green channel */
    u8 color_b;    /* 0x10: Spark blue channel */
    u8 speed_div;  /* 0x11: Radial inward velocity divisor */
    u8 mode;       /* 0x12: Spark emission mode (BhHudSparkMode) */
    u8 data_13;    /* 0x13: Unidentified payload byte */
    s16 radius;    /* 0x14: Radial spawn radius */
    u8 data_16[6]; /* 0x16..0x1B: Trailing unit bytes */
} BhHudSparkEmitterPayload;

/* 0x14-byte individual spark particle payload at offset 0x08 of BhHudEffectUnit. */
typedef struct BhHudSparkUnitPayload {
    s16 pos_x;     /* 0x08: Particle world X coordinate */
    s16 pos_y;     /* 0x0A: Particle world Y coordinate */
    s16 pos_z;     /* 0x0C: Particle world Z coordinate */
    s8 vel_x;      /* 0x0E: Particle X velocity */
    s8 vel_y;      /* 0x0F: Particle Y velocity */
    s8 vel_z;      /* 0x10: Particle Z velocity */
    u8 life;       /* 0x11: Initial lifetime/alpha value */
    u8 mode;       /* 0x12: Particle mode flag (0) */
    u8 data_13[9]; /* 0x13..0x1B: Trailing unit bytes */
} BhHudSparkUnitPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhHudUnitPayload {
    BhHudFireHeadPayload fire_head;
    BhHudFireTailPayload fire_tail;
    BhHudPuffPayload puff;
    BhHudSparkEmitterPayload spark_emitter;
    BhHudSparkUnitPayload spark_unit;
} BhHudUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024 (400 slots). */
typedef struct BhHudEffectUnit {
    u8 flags;              /* 0x00: Bit 0 = active */
    u8 effect_id;          /* 0x01: Owning effect slot index */
    s16 scale;             /* 0x02: Particle size/scale */
    s16 next_idx;          /* 0x04: Next unit index in chain */
    s16 prev_idx;          /* 0x06: Previous unit index in chain */
    BhHudUnitPayload data; /* 0x08..0x1B: Effect-specific payload */
} BhHudEffectUnit;

#endif /* RENDER_HUD_AND_LIGHTING_CORE_H */
