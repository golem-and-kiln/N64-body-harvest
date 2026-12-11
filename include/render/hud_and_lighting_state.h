#ifndef RENDER_HUD_AND_LIGHTING_STATE_H
#define RENDER_HUD_AND_LIGHTING_STATE_H

#include "common.h"

/* Effect unit pool limits, permanent slot IDs, and linked-list sentinels. */
#define BH_HLS_UNIT_CAP                 0x190
#define BH_HLS_UNIT_INVALID             (-3)
#define BH_HLS_UNIT_LIST_TAIL           (-5)
#define BH_HLS_UNIT_LIST_EMPTY          (-6)
#define BH_HLS_UNIT_FLAG_ACTIVE         0x01U
#define BH_HLS_POOL_DYNAMIC             0
#define BH_HLS_POOL_PERMANENT           1
#define BH_HLS_PERM_SLOT_BUBBLE         4U
#define BH_HLS_PERM_SLOT_RING           5U
#define BH_HLS_PERM_SLOT_STAR           6U

/* Render budget, system load, world-coordinate, and address masks. */
#define BH_HLS_LOAD_HIGH                2U
#define BH_HLS_MAX_VTX_BUDGET           0x28B
#define BH_HLS_WORLD_SCALE              4.0f
#define BH_HLS_CAM_YAW_OFFSET           0x4000
#define BH_HLS_K0_PHYS_MASK             0x1FFFFFFFU
#define BH_HLS_BYTE_MASK                0xFFU
#define BH_HLS_RGB_MAX                  0xFFU
#define BH_HLS_VTX_PER_QUAD             4
#define BH_HLS_BUBBLE_VTX_STEP          0x0C
#define BH_HLS_STAR_VTX_STEP            4

/* Bubble / splash ring effect constants (HudAnd_037 - HudAnd_040). */
#define BH_HLS_BUBBLE_TILE_DIM          0x20U
#define BH_HLS_BUBBLE_RGB_BASE          0xC3
#define BH_HLS_BUBBLE_RGB_MOD           60
#define BH_HLS_BUBBLE_PULSE_BASE        0xCD
#define BH_HLS_BUBBLE_PULSE_MOD         50
#define BH_HLS_BUBBLE_ANIM_FRAMES       5U
#define BH_HLS_BUBBLE_TYPE_LARGE_A      0x10U
#define BH_HLS_BUBBLE_TYPE_LARGE_MIN    0x15
#define BH_HLS_BUBBLE_TYPE_LARGE_MAX    0x1B
#define BH_HLS_BUBBLE_LARGE_Y_BIAS      5
#define BH_HLS_BUBBLE_TEX_SHIFT         9U
#define BH_HLS_BUBBLE_RISE_DIV          50
#define BH_HLS_BUBBLE_SHADOW_ALPHA      0x69U
#define BH_HLS_BUBBLE_SHADOW_Y_LIFT     2
#define BH_HLS_BUBBLE_RING_SCALE        0.6
#define BH_HLS_BUBBLE_ICON_SCALE        0.5
#define BH_HLS_BUBBLE_POP_Y_OFFSET      0x0F
#define BH_HLS_BUBBLE_POP_DIR_Y         0x7F
#define BH_HLS_BUBBLE_POP_SPARK_SPEED   0x41U
#define BH_HLS_BUBBLE_POP_SPARK_SPREAD  0xFEU
#define BH_HLS_BUBBLE_POP_SPARK_COUNT   0x19U
#define BH_HLS_BUBBLE_POP_SPARK_SIZE    0x0FU

/* Expanding ring / shockwave effect constants (HudAnd_041 - HudAnd_043). */
#define BH_HLS_RING_REVERSE_PHASES      0x18
#define BH_HLS_RING_ALPHA_STEP          0x28
#define BH_HLS_RING_PHASE_Q1            6
#define BH_HLS_RING_PHASE_Q2            0x0C
#define BH_HLS_RING_PHASE_Q3            0x12
#define BH_HLS_RING_GROW_END            0x14
#define BH_HLS_RING_GROW_DIV            20.0f
#define BH_HLS_RING_GROW_GAIN           1.6666666f
#define BH_HLS_RING_SHRINK_DIV          25.0f
#define BH_HLS_RING_SHRINK_GAIN         2.5f
#define BH_HLS_RING_TOP_Y_BIAS          10000.0f
#define BH_HLS_RING_TEX_S_MAX           0x800
#define BH_HLS_RING_TEX_T_MAX           0x40
#define BH_HLS_RING_SPAWN_PHASE         5
#define BH_HLS_RING_LAND_P1             0x1E
#define BH_HLS_RING_LAND_P2             0x1F4
#define BH_HLS_RING_LAND_P5             0x50
#define BH_HLS_RING_LAND_P6             0x14

/* Starburst / sparkle particle constants (HudAnd_044 - HudAnd_048). */
#define BH_HLS_STAR_TILE_DIM            0x10U
#define BH_HLS_STAR_FRAME_COUNT         8U
#define BH_HLS_STAR_TEX_SHIFT           7U
#define BH_HLS_STAR_FLAG_DRIFT          0x80
#define BH_HLS_STAR_VEL_BASE            0x37
#define BH_HLS_STAR_VEL_MOD             70
#define BH_HLS_STAR_SIGN_MOD            20
#define BH_HLS_STAR_SIGN_THRESH         0x0A
#define BH_HLS_STAR_SPARK_VY_BASE       0x41
#define BH_HLS_STAR_SPARK_VY_MOD        60
#define BH_HLS_STAR_SPARK_SPREAD_BASE   0x46
#define BH_HLS_STAR_SPARK_SPREAD_MOD    60
#define BH_HLS_STAR_SPARK_SPEED         0x14U
#define BH_HLS_STAR_SPARK_COUNT_BASE    4
#define BH_HLS_STAR_SPARK_COUNT_MOD     4
#define BH_HLS_STAR_SPARK_SIZE          4U
#define BH_HLS_STAR_SPARK_R             0xC8U
#define BH_HLS_STAR_SPARK_G             0xC8U
#define BH_HLS_STAR_BURST_SCALE         0x0F
#define BH_HLS_STAR_BURST_SPREAD        0x14
#define BH_HLS_STAR_BURST_LIFE_BASE     5
#define BH_HLS_STAR_BURST_LIFE_MOD      5
#define BH_HLS_STAR_TWINKLE_BASE        0xAA
#define BH_HLS_STAR_TWINKLE_MOD         85
#define BH_HLS_SPARK_SCALE_BASE         0x14
#define BH_HLS_SPARK_SCALE_MOD          40
#define BH_HLS_SPARK_VEL_JITTER_MOD     6
#define BH_HLS_SPARK_VEL_JITTER_BIAS    3

/* F3DEX / RDP display list opcodes and state words. */
#define BH_HLS_DL_VTX_4                 0x0400103FU
#define BH_HLS_DL_TRI2                  0xB1000206U
#define BH_HLS_DL_TRI2_QUAD_W1          0x00060204U
#define BH_HLS_DL_SETOTHERMODE_H_TLUT   0xBA000E02U
#define BH_HLS_DL_TLUT_ENABLE_W1        0x00008000U
#define BH_HLS_DL_LOADSYNC              0xE6000000U
#define BH_HLS_DL_PIPESYNC              0xE7000000U
#define BH_HLS_DL_TILESYNC              0xE8000000U
#define BH_HLS_DL_LOADTLUT              0xF0000000U
#define BH_HLS_DL_LOADTLUT_256          0x073FC000U
#define BH_HLS_DL_SETTILESIZE           0xF2000000U
#define BH_HLS_DL_SETTILESIZE_32X32     0x0007C07CU
#define BH_HLS_DL_SETTILESIZE_32X16     0x0007C000U
#define BH_HLS_DL_SETTILESIZE_16X16     0x0003C03CU
#define BH_HLS_DL_LOADBLOCK             0xF3000000U
#define BH_HLS_DL_LOADBLOCK_32X32_IA8   0x070FF400U
#define BH_HLS_DL_LOADBLOCK_32X16_IA8   0x07007400U
#define BH_HLS_DL_LOADBLOCK_32X32_CI8   0x071FF200U
#define BH_HLS_DL_LOADBLOCK_16X16_IA8   0x0703F800U
#define BH_HLS_DL_SETTILE_TLUT          0xF5000100U
#define BH_HLS_DL_SETTILE_TLUT_W1       0x07000000U
#define BH_HLS_DL_SETTILE_LOAD_IA8      0xF5900000U
#define BH_HLS_DL_SETTILE_LOAD_CI8      0xF5500000U
#define BH_HLS_DL_SETTILE_LOAD_W1       0x07080200U
#define BH_HLS_DL_SETTILE_DRAW_IA8_32   0xF5800400U
#define BH_HLS_DL_SETTILE_DRAW_IA8_16   0xF5800200U
#define BH_HLS_DL_SETTILE_DRAW_CI8      0xF5480800U
#define BH_HLS_DL_SETTILE_DRAW_W1       0x00080200U
#define BH_HLS_DL_SETPRIMCOLOR          0xFA000000U
#define BH_HLS_DL_SETPRIMCOLOR_BLK_W1   0xFF000000U
#define BH_HLS_DL_SETCOMBINE_IA8_W0     0xFCFF99FFU
#define BH_HLS_DL_SETCOMBINE_IA8_W1     0xFF327F3FU
#define BH_HLS_DL_SETCOMBINE_FULL_W0    0xFCFFFFFFU
#define BH_HLS_DL_SETCOMBINE_CI8_W1     0xFFFCF279U
#define BH_HLS_DL_SETTIMG_RGBA16        0xFD100000U
#define BH_HLS_DL_SETTIMG_CI8           0xFD500000U
#define BH_HLS_DL_SETTIMG_IA8           0xFD900000U

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHudStateAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhHudStateAddrConv;

/* 4-byte RGB color entry matching gGameData_0206. */
typedef struct BhHudStateColorRgb {
    u8 r;
    u8 g;
    u8 b;
    u8 reserved_03;
} BhHudStateColorRgb;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHudStateGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} BhHudStateGfxCmd;

/* 16-byte F3DEX textured/colored vertex emitted into gBhState_0040. */
typedef struct BhHudStateVtx {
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
} BhHudStateVtx;

/* 0x0C-byte dynamic or permanent effect slot header in gArenaWork_0364 / gArenaWork_0370. */
typedef struct BhHudStateEffectSlot {
    u8 effect_type;    /* 0x00: Effect archetype ID */
    u8 flags;          /* 0x01: Active/permanent flags */
    u16 reserved_02;   /* 0x02..0x03: Unused header halfword */
    u8 unit_count;     /* 0x04: Active units linked in this slot */
    u8 reserved_05;    /* 0x05: Alignment/header byte */
    s16 head_unit;     /* 0x06: First unit index (-6 when empty) */
    s16 tail_unit;     /* 0x08: Last unit index (-6 when empty) */
    s16 anchor_unit;   /* 0x0A: Anchor/emitter unit index */
} BhHudStateEffectSlot;

/* 0x14-byte payload for permanent slot 4 bubble/splash units (HudAnd_037 - HudAnd_040). */
typedef struct BhHudStateBubblePayload {
    s16 pos_x;         /* 0x08: World X coordinate */
    s16 pos_y;         /* 0x0A: World Y coordinate */
    s16 pos_z;         /* 0x0C: World Z coordinate */
    u8 color_r;        /* 0x0E: Bubble tint red channel */
    u8 color_g;        /* 0x0F: Bubble tint green channel */
    u8 color_b;        /* 0x10: Bubble tint blue channel */
    u8 height_offset;  /* 0x11: Vertical rise accumulator (divided by 50) */
    u8 anim_frame;     /* 0x12: Animated ring texture frame (0..4) */
    u8 tex_idx;        /* 0x13: CI8 icon texture table index */
    u8 blink_period;   /* 0x14: Visibility blink half-period (0 = steady) */
    u8 trailing_0d[7]; /* 0x15..0x1B: Remaining unit bytes */
} BhHudStateBubblePayload;

/* 0x14-byte payload for permanent slot 5 expanding ring units (HudAnd_041 - HudAnd_043). */
typedef struct BhHudStateRingPayload {
    s16 pos_x;         /* 0x08: World X coordinate */
    s16 pos_y;         /* 0x0A: World Y coordinate */
    s16 pos_z;         /* 0x0C: World Z coordinate */
    u8 color_r;        /* 0x0E: Ring red channel */
    u8 color_g;        /* 0x0F: Ring green channel */
    u8 color_b;        /* 0x10: Ring blue channel */
    u8 alpha_a;        /* 0x11: Upper vertex alpha */
    u8 alpha_b;        /* 0x12: Lower vertex alpha */
    s8 phase;          /* 0x13: Lifecycle phase counter (0..24) */
    u8 reverse;        /* 0x14: Reverse playback flag (0 = expand, non-zero = contract) */
    u8 trailing_0d[7]; /* 0x15..0x1B: Remaining unit bytes */
} BhHudStateRingPayload;

/* 0x14-byte payload for permanent slot 6 starburst/sparkle units (HudAnd_044 - HudAnd_047). */
typedef struct BhHudStateStarPayload {
    s16 pos_x;         /* 0x08: World X coordinate */
    s16 pos_y;         /* 0x0A: World Y coordinate */
    s16 pos_z;         /* 0x0C: World Z coordinate */
    u8 color_r;        /* 0x0E: Twinkle red channel */
    u8 color_g;        /* 0x0F: Twinkle green channel */
    u8 color_b;        /* 0x10: Twinkle blue channel */
    u8 trailing_09;    /* 0x11: Unidentified payload byte */
    s16 flags_12;      /* 0x12: Spread distance / drift bit 0x80 */
    u8 frame_idx;      /* 0x14: Sprite sheet frame index (0..7) */
    u8 lifetime;       /* 0x15: Remaining lifetime ticks */
    u8 trailing_0e[6]; /* 0x16..0x1B: Remaining unit bytes */
} BhHudStateStarPayload;

/* 0x14-byte payload for dynamic emitter head unit read by HudAnd_048. */
typedef struct BhHudStateSparkHeadPayload {
    s16 pos_x;         /* 0x08: Emitter world X coordinate */
    s16 pos_y;         /* 0x0A: Emitter world Y coordinate */
    s16 pos_z;         /* 0x0C: Emitter world Z coordinate */
    s8 vel_x;          /* 0x0E: Base X velocity bias */
    s8 vel_y;          /* 0x0F: Base Y velocity bias */
    s8 vel_z;          /* 0x10: Base Z velocity bias */
    u8 trailing_09[11]; /* 0x11..0x1B: Remaining unit bytes */
} BhHudStateSparkHeadPayload;

/* 0x14-byte payload for spawned child spark particle in HudAnd_048. */
typedef struct BhHudStateSparkChildPayload {
    s16 pos_x;         /* 0x08: Particle world X coordinate */
    s16 pos_y;         /* 0x0A: Particle world Y coordinate */
    s16 pos_z;         /* 0x0C: Particle world Z coordinate */
    u8 color_r;        /* 0x0E: Vertex red channel */
    u8 color_g;        /* 0x0F: Vertex green channel */
    u8 color_b;        /* 0x10: Vertex blue channel */
    u8 color_a;        /* 0x11: Vertex alpha channel */
    s8 vel_x;          /* 0x12: Particle X velocity */
    s8 vel_y;          /* 0x13: Particle Y velocity */
    s8 vel_z;          /* 0x14: Particle Z velocity */
    u8 mode;           /* 0x15: Particle mode flag (0) */
    u8 trailing_0e[6]; /* 0x16..0x1B: Remaining unit bytes */
} BhHudStateSparkChildPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhHudStateUnitPayload {
    BhHudStateBubblePayload bubble;
    BhHudStateRingPayload ring;
    BhHudStateStarPayload star;
    BhHudStateSparkHeadPayload spark_head;
    BhHudStateSparkChildPayload spark_child;
} BhHudStateUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024 (400 slots). */
typedef struct BhHudStateUnit {
    u8 flags;                   /* 0x00: Bit 0 = active */
    u8 effect_id;               /* 0x01: Owning effect slot index */
    s16 scale;                  /* 0x02: Particle size/scale */
    s16 next_idx;               /* 0x04: Next unit index in chain */
    s16 prev_idx;               /* 0x06: Previous unit index in chain */
    BhHudStateUnitPayload data; /* 0x08..0x1B: Effect-specific payload */
} BhHudStateUnit;

#endif /* RENDER_HUD_AND_LIGHTING_STATE_H */
