#ifndef RENDER_HUD_AND_LIGHTING_RENDER_H
#define RENDER_HUD_AND_LIGHTING_RENDER_H

#include "common.h"

/* Effect list sentinels, pool IDs, and slot indices in gArenaWork_0364 / gArenaWork_0370. */
#define BH_HLR_UNIT_INVALID            (-3)
#define BH_HLR_UNIT_LIST_TAIL          (-5)
#define BH_HLR_UNIT_LIST_EMPTY         (-6)
#define BH_HLR_UNIT_FLAG_ACTIVE        0x01U
#define BH_HLR_POOL_PERMANENT          1
#define BH_HLR_SLOT_BARRIER            0x0BU
#define BH_HLR_SLOT_VENT               0x0DU
#define BH_HLR_SLOT_ARC                0x0EU
#define BH_HLR_SLOT_RING_BEAM          0x0FU

/* Building barrier / shockwave ring constants (HudAnd_085, HudAnd_087, HudAnd_088). */
#define BH_HLR_BARRIER_HIT_DAMAGE      20
#define BH_HLR_BARRIER_DIST_DIV        12.0
#define BH_HLR_BARRIER_VEH_ACTIVE_FLAG 0x8000U
#define BH_HLR_BARRIER_FADE_STEP       3U
#define BH_HLR_BARRIER_SIDE_COUNT      8
#define BH_HLR_BARRIER_FRAME_COUNT     0x10U
#define BH_HLR_BARRIER_MODE_FADE       0U
#define BH_HLR_BARRIER_MODE_PULSE      1U
#define BH_HLR_BARRIER_PULSE_DIST_MAX  0x1E8480
#define BH_HLR_BARRIER_WAVE_FADE_ID    2
#define BH_HLR_BARRIER_WAVE_PULSE_ID   0x10
#define BH_HLR_BARRIER_WAVE_RING_ID    0xEB
#define BH_HLR_BARRIER_WAVE_PULSE_SCL  0.5f
#define BH_HLR_BARRIER_WAVE_RING_SCL   0.4f
#define BH_HLR_BARRIER_RIPPLE_SCALE    3.0f
#define BH_HLR_BARRIER_SPARK_KIND      0x0BU
#define BH_HLR_BARRIER_SPARK_LIFE_BASE 0x0F
#define BH_HLR_BARRIER_SPARK_LIFE_MOD  15
#define BH_HLR_BARRIER_ALPHA_MAX       0xFF
#define BH_HLR_BARRIER_TC_S_MIN        0x80
#define BH_HLR_BARRIER_TC_S_MAX        0x780
#define BH_HLR_BARRIER_TC_T_MAX        0x800
#define BH_HLR_BARRIER_LIGHT_JITTER    30
#define BH_HLR_BARRIER_LIGHT_INTENSITY 0x200
#define BH_HLR_BUILDING_FLAG_BARRIER   0x00010000U

/* Burning vent / crater particle constants (HudAnd_089). */
#define BH_HLR_GAME_MODE_ACTIVE        2
#define BH_HLR_VENT_Y_OFFSET           0x0A
#define BH_HLR_VENT_SMOKE_CHANCE_MOD   20
#define BH_HLR_VENT_SMOKE_CHANCE_MAX   4
#define BH_HLR_VENT_SMOKE_KIND         3U
#define BH_HLR_VENT_SMOKE_LIFE_BASE    0x28
#define BH_HLR_VENT_SMOKE_RGB_BASE     0x50
#define BH_HLR_VENT_SMOKE_RGB_MOD      30
#define BH_HLR_VENT_SMOKE_MODE         4U
#define BH_HLR_VENT_SPARK_CHANCE_MOD   60
#define BH_HLR_VENT_SPARK_CHANCE_MAX   5
#define BH_HLR_VENT_SPARK_VEL_MOD      160
#define BH_HLR_VENT_SPARK_VEL_BIAS     0x50
#define BH_HLR_VENT_SPARK_VELY_MOD     45
#define BH_HLR_VENT_SPARK_VELY_BASE    0x50
#define BH_HLR_VENT_SPARK_SIZE_MOD     30
#define BH_HLR_VENT_SPARK_SIZE_BASE    0x32
#define BH_HLR_VENT_SPARK_PARAM7       5U
#define BH_HLR_VENT_SPARK_COUNT_MOD    12
#define BH_HLR_VENT_SPARK_COUNT_BASE   8
#define BH_HLR_VENT_SPARK_LIFE_MOD     50
#define BH_HLR_VENT_SPARK_LIFE_BASE    0x28
#define BH_HLR_VENT_SPARK_R            0xFFU
#define BH_HLR_VENT_SPARK_G            0x5AU
#define BH_HLR_VENT_SPARK_B            0x1EU
#define BH_HLR_VENT_SPARK_A            0xFAU
#define BH_HLR_VENT_DEBRIS_CHANCE_MOD  20
#define BH_HLR_VENT_DEBRIS_CHANCE_MAX  0x0F
#define BH_HLR_VENT_DEBRIS_COUNT_MOD   20
#define BH_HLR_VENT_DEBRIS_COUNT_BASE  0x14
#define BH_HLR_VENT_DEBRIS_VEL_Y       (-8)
#define BH_HLR_VENT_DEBRIS_KIND        3U

/* Electric beam / ring-weapon bolt constants (HudAnd_090 - HudAnd_096). */
#define BH_HLR_ARC_SCALE               6
#define BH_HLR_ARC_MAX_AGE             9U
#define BH_HLR_ARC_SPARK_KIND          0x0DU
#define BH_HLR_ARC_SPARK_LIFE          0x19U
#define BH_HLR_RING_SPARK_LIFE         0x1EU
#define BH_HLR_ARC_TEX_VARIANTS        4
#define BH_HLR_ARC_JITTER_MOD          15
#define BH_HLR_ARC_JITTER_OFFSET       0x14
#define BH_HLR_ARC_COLOR_MOD           55
#define BH_HLR_ARC_R_BASE              0xC8
#define BH_HLR_ARC_G_BASE              0x32
#define BH_HLR_ARC_B_BASE              0x82
#define BH_HLR_ARC_TC_MAX              0x800
#define BH_HLR_ARC_ALPHA_MAX           0xFF
#define BH_HLR_ARC_ALPHA_STEP          0x12
#define BH_HLR_ARC_ANGLE_POS           0x0888U
#define BH_HLR_ARC_ANGLE_NEG           0xF778U
#define BH_HLR_ARC_TRIG_NORM           32768.0

/* Frustum culling and F3DEX/RDP display list opcodes. */
#define BH_HLR_WORLD_SCALE             4.0f
#define BH_HLR_CAM_YAW_OFFSET          0x4000
#define BH_HLR_K0_PHYS_MASK            0x1FFFFFFFU
#define BH_HLR_TEX_FRAME_SHIFT         9U
#define BH_HLR_QUAD_VTX_COUNT          4
#define BH_HLR_DL_PIPESYNC             0xE7000000U
#define BH_HLR_DL_LOADSYNC             0xE6000000U
#define BH_HLR_DL_COMBINE_W0           0xFCFF99FFU
#define BH_HLR_DL_COMBINE_W1           0xFF327F3FU
#define BH_HLR_DL_SETTIMG_IA8          0xFD900000U
#define BH_HLR_DL_SETTILE_LOAD         0xF5900000U
#define BH_HLR_DL_SETTILE_LOAD_W1      0x07080200U
#define BH_HLR_DL_LOADBLOCK            0xF3000000U
#define BH_HLR_DL_LOADBLOCK_32X32      0x070FF400U
#define BH_HLR_DL_SETTILE_DRAW         0xF5800400U
#define BH_HLR_DL_SETTILE_DRAW_W1      0x00080200U
#define BH_HLR_DL_SETTILESIZE          0xF2000000U
#define BH_HLR_DL_SETTILESIZE_32X32    0x0007C07CU
#define BH_HLR_DL_VTX_4                0x0400103FU
#define BH_HLR_DL_TRI2                 0xB1000206U
#define BH_HLR_DL_TRI2_BARRIER_W1      0x00060204U
#define BH_HLR_DL_TRI2_ARC_W1          0x00040602U

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHlrAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHlrAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHlrGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / segment address */
} BhHlrGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhHlrVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag (0) */
    s16 s;    /* 0x08: Texture S coordinate */
    s16 t;    /* 0x0A: Texture T coordinate */
    u8 r;     /* 0x0C: Vertex red channel */
    u8 g;     /* 0x0D: Vertex green channel */
    u8 b;     /* 0x0E: Vertex blue channel */
    u8 a;     /* 0x0F: Vertex alpha channel */
} BhHlrVtx;

/* 8-byte top/bottom RGBA gradient entry in gGameData_0217. */
typedef struct BhHlrBarrierColorPair {
    u8 top_r; /* 0x00: Top vertex red channel */
    u8 top_g; /* 0x01: Top vertex green channel */
    u8 top_b; /* 0x02: Top vertex blue channel */
    u8 top_a; /* 0x03: Top vertex alpha channel */
    u8 bot_r; /* 0x04: Bottom vertex red channel */
    u8 bot_g; /* 0x05: Bottom vertex green channel */
    u8 bot_b; /* 0x06: Bottom vertex blue channel */
    u8 bot_a; /* 0x07: Bottom vertex alpha channel */
} BhHlrBarrierColorPair;

/* 0x14-byte smoke/spark pool record in gArenaWork_0415. */
typedef struct BhHlrSmokeParticle {
    u8 data_00[6]; /* 0x00..0x05: Leading particle fields */
    u8 color_r;    /* 0x06: Smoke red channel */
    u8 color_g;    /* 0x07: Smoke green channel */
    u8 color_b;    /* 0x08: Smoke blue channel */
    u8 data_09[8]; /* 0x09..0x10: Intermediate particle fields */
    u8 mode_11;    /* 0x11: Render/behavior mode byte */
    u8 data_12[2]; /* 0x12..0x13: Trailing particle fields */
} BhHlrSmokeParticle;

/* 0x18-byte building slot record in gBhState_0015. */
typedef struct BhHlrBuildingSlot {
    u8 data_00[8];  /* 0x00..0x07: Leading building position/header fields */
    u32 flags_08;   /* 0x08..0x0B: Building state flags (bit 16 = barrier active) */
    u8 data_0C[12]; /* 0x0C..0x17: Remaining building fields */
} BhHlrBuildingSlot;

/* Leading fields of the active player/vehicle state pointed to by gBhState_0019 / gGameData_0007. */
typedef struct BhHlrEntityView {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 data_06[26]; /* 0x06..0x1F: Intermediate entity fields */
    u16 flags_20;  /* 0x20: Entity active flags (bit 0x8000 = active vehicle) */
} BhHlrEntityView;

/* 0x14-byte barrier head unit payload at offset 0x08 of BhHlrEffectUnit. */
typedef struct BhHlrBarrierHeadPayload {
    s16 pos_x;         /* 0x08: World X center */
    s16 pos_y;         /* 0x0A: World Y base */
    s16 pos_z;         /* 0x0C: World Z center */
    u8 fade;           /* 0x0E: Fade-out progress (0..255) */
    u8 damage_active;  /* 0x0F: Nonzero when contact damages player/vehicle */
    s16 building_id;   /* 0x10: Owning building slot index */
    u8 style;          /* 0x12: Barrier mode and palette index (0 = fade, 1 = pulse) */
    u8 data_13[9];     /* 0x13..0x1B: Trailing unit bytes */
} BhHlrBarrierHeadPayload;

/* 0x14-byte barrier tail unit payload at offset 0x08 of BhHlrEffectUnit. */
typedef struct BhHlrBarrierTailPayload {
    s16 radius_x;      /* 0x08: X-axis half-extent */
    s16 radius_z;      /* 0x0A: Z-axis half-extent */
    u8 tex_frames[8];  /* 0x0C..0x13: Per-side flame texture frame indices (0..15) */
    u8 data_14[8];     /* 0x14..0x1B: Trailing unit bytes */
} BhHlrBarrierTailPayload;

/* 0x14-byte burning vent unit payload at offset 0x08 of BhHlrEffectUnit. */
typedef struct BhHlrVentPayload {
    s16 pos_x;      /* 0x08: World X coordinate */
    s16 pos_y;      /* 0x0A: World Y coordinate */
    s16 pos_z;      /* 0x0C: World Z coordinate */
    u8 data_0E[14]; /* 0x0E..0x1B: Trailing unit bytes */
} BhHlrVentPayload;

/* 0x14-byte electric beam / ring-weapon bolt payload at offset 0x08 of BhHlrEffectUnit. */
typedef struct BhHlrBeamPayload {
    s16 start_x;   /* 0x08: Beam start world X */
    s16 start_y;   /* 0x0A: Beam start world Y */
    s16 start_z;   /* 0x0C: Beam start world Z */
    s16 end_x;     /* 0x0E: Beam end world X */
    s16 end_y;     /* 0x10: Beam end world Y */
    s16 end_z;     /* 0x12: Beam end world Z */
    u8 age;        /* 0x14: Elapsed frame counter (0..9) */
    u8 data_15[7]; /* 0x15..0x1B: Trailing unit bytes */
} BhHlrBeamPayload;

/* 0x14-byte overlay union covering unit payloads in gArenaWork_0024. */
typedef union BhHlrUnitPayload {
    BhHlrBarrierHeadPayload barrier_head;
    BhHlrBarrierTailPayload barrier_tail;
    BhHlrVentPayload vent;
    BhHlrBeamPayload beam;
} BhHlrUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024. */
typedef struct BhHlrEffectUnit {
    u8 flags;                 /* 0x00: Allocation and active flags (bit 0 = active) */
    u8 effect_id;             /* 0x01: Owning effect slot index */
    s16 scale;                /* 0x02: Effect height / radius / scale */
    s16 next_unit;            /* 0x04: Next unit index in chain (-5/-6 sentinel) */
    s16 prev_unit;            /* 0x06: Previous unit index in chain */
    BhHlrUnitPayload payload; /* 0x08..0x1B: Effect-specific payload */
} BhHlrEffectUnit;

#endif /* RENDER_HUD_AND_LIGHTING_RENDER_H */
