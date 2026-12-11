#ifndef RENDER_HUD_AND_LIGHTING_EVENTS_H
#define RENDER_HUD_AND_LIGHTING_EVENTS_H

#include "common.h"

/* Effect list sentinels, pool IDs, and permanent effect slot indices in gArenaWork_0024. */
#define BH_HLE_UNIT_INVALID            (-3)
#define BH_HLE_UNIT_LIST_TAIL          (-5)
#define BH_HLE_UNIT_LIST_EMPTY         (-6)
#define BH_HLE_UNIT_FLAG_ACTIVE        0x01U
#define BH_HLE_POOL_PERMANENT          1
#define BH_HLE_SLOT_FIREBALL           0x12U
#define BH_HLE_SLOT_DROPLET            0x13U
#define BH_HLE_SLOT_TIMED_MODEL        0x14U

/* Fireball trail constants (HudAnd_121 - HudAnd_124). */
#define BH_HLE_FIREBALL_WAVE_TYPE      0x0A
#define BH_HLE_FIREBALL_TEX_VARIANTS   16
#define BH_HLE_FIREBALL_TEX_SHIFT      9U
#define BH_HLE_FIREBALL_LENGTH_MULT    3.0f
#define BH_HLE_FIREBALL_CORE_MULT      2.5
#define BH_HLE_FIREBALL_HALF_DIV       2.0f
#define BH_HLE_FIREBALL_CORE_DIV       3.0f
#define BH_HLE_FIREBALL_BASE_ALPHA     0xD2U
#define BH_HLE_FIREBALL_CORE_ALPHA     0xD7U
#define BH_HLE_FIREBALL_TIP_ALPHA      0xFFU
#define BH_HLE_FIREBALL_TC_MID         0x400
#define BH_HLE_FIREBALL_TC_MAX         0x800
#define BH_HLE_FIREBALL_VTX_STEP       0x0D

/* Rising water droplet / bubble constants (HudAnd_125 - HudAnd_127). */
#define BH_HLE_DROPLET_SCALE_MOD       15
#define BH_HLE_DROPLET_VEL_MOD         6
#define BH_HLE_DROPLET_VEL_XZ_BIAS     3
#define BH_HLE_DROPLET_VEL_Y_BIAS      6
#define BH_HLE_DROPLET_JITTER_MOD      5
#define BH_HLE_DROPLET_JITTER_BIAS     2
#define BH_HLE_DROPLET_WAVE_SFX        5
#define BH_HLE_DROPLET_SPRITE_SIZE     0x10U
#define BH_HLE_DROPLET_SPRITE_ALPHA    0xFFU
#define BH_HLE_DROPLET_VTX_STEP        4

/* F3DEX / RDP display list command words and physical address mask. */
#define BH_HLE_K0_PHYS_MASK            0x1FFFFFFFU
#define BH_HLE_DL_PIPESYNC             0xE7000000U
#define BH_HLE_DL_LOADSYNC             0xE6000000U
#define BH_HLE_DL_SETPRIMCOLOR         0xFA000000U
#define BH_HLE_DL_DROPLET_PRIM_RGBA    0xF0F5FFFFU
#define BH_HLE_DL_COMBINE_FIRE_W0      0xFCFF99FFU
#define BH_HLE_DL_COMBINE_FIRE_W1      0xFF327F3FU
#define BH_HLE_DL_COMBINE_DROP_W0      0xFCFFB3FFU
#define BH_HLE_DL_COMBINE_DROP_W1      0xFF65FEFFU
#define BH_HLE_DL_SETTIMG_IA8          0xFD900000U
#define BH_HLE_DL_SETTILE_LOAD         0xF5900000U
#define BH_HLE_DL_SETTILE_LOAD_W1      0x07080200U
#define BH_HLE_DL_LOADBLOCK            0xF3000000U
#define BH_HLE_DL_LOADBLOCK_32X32      0x070FF400U
#define BH_HLE_DL_LOADBLOCK_16X16      0x0703F800U
#define BH_HLE_DL_SETTILE_DRAW_32      0xF5800400U
#define BH_HLE_DL_SETTILE_DRAW_16      0xF5800200U
#define BH_HLE_DL_SETTILE_DRAW_W1      0x00080200U
#define BH_HLE_DL_SETTILESIZE          0xF2000000U
#define BH_HLE_DL_SETTILESIZE_32X32    0x0007C07CU
#define BH_HLE_DL_SETTILESIZE_16X16    0x0003C03CU
#define BH_HLE_DL_VTX_4                0x0400103FU
#define BH_HLE_DL_VTX_5                0x0400144FU
#define BH_HLE_DL_TRI2_FIRE            0xB1000204U
#define BH_HLE_DL_TRI2_FIRE_W1         0x00040602U
#define BH_HLE_DL_TRI1                 0xBF000000U
#define BH_HLE_DL_TRI1_CORE_0          0x00080002U
#define BH_HLE_DL_TRI1_CORE_1          0x00080004U
#define BH_HLE_DL_TRI1_CORE_2          0x00080406U
#define BH_HLE_DL_TRI1_CORE_3          0x00080602U

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHleAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHleAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHleGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word or physical address */
} BhHleGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhHleVtx {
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
} BhHleVtx;

/* 6-byte fireball flame tip/base color palette at gGameData_0226. */
typedef struct BhHleFireballPalette {
    u8 tip_r;  /* 0x00: Tip/core red channel */
    u8 tip_g;  /* 0x01: Tip/core green channel */
    u8 tip_b;  /* 0x02: Tip/core blue channel */
    u8 base_r; /* 0x03: Base red channel */
    u8 base_g; /* 0x04: Base green channel */
    u8 base_b; /* 0x05: Base blue channel */
} BhHleFireballPalette;

/* 0x14-byte fireball trail payload at offset 0x08 of BhHleEffectUnit. */
typedef struct BhHleFireballPayload {
    s16 pos_x;          /* 0x08: Current world X position */
    s16 pos_y;          /* 0x0A: Current world Y position */
    s16 pos_z;          /* 0x0C: Current world Z position */
    s16 prev_x;         /* 0x0E: Previous world X position */
    s16 prev_y;         /* 0x10: Previous world Y position */
    s16 prev_z;         /* 0x12: Previous world Z position */
    u8 trail_effect_id; /* 0x14: Smoke puff emitter effect slot ID */
    u8 data_15[7];      /* 0x15..0x1B: Remaining unit payload bytes */
} BhHleFireballPayload;

/* 0x14-byte rising water droplet payload at offset 0x08 of BhHleEffectUnit. */
typedef struct BhHleDropletPayload {
    s16 pos_x;     /* 0x08: World X position */
    s16 pos_y;     /* 0x0A: World Y position */
    s16 pos_z;     /* 0x0C: World Z position */
    s8 vel_x;      /* 0x0E: Base X drift per frame */
    s8 vel_y;      /* 0x0F: Base Y rise velocity per frame */
    s8 vel_z;      /* 0x10: Base Z drift per frame */
    u8 data_11[11]; /* 0x11..0x1B: Remaining unit payload bytes */
} BhHleDropletPayload;

/* 0x14-byte timed model head payload at offset 0x08 of BhHleEffectUnit. */
typedef struct BhHleTimedHeadPayload {
    u32 gfx_addr;   /* 0x08: 32-bit pointer to display list / model data */
    s32 timer;      /* 0x0C: Remaining lifetime in frames */
    u8 data_10[12]; /* 0x10..0x1B: Remaining unit payload bytes */
} BhHleTimedHeadPayload;

/* 0x14-byte timed model transform tail payload at offset 0x08 of BhHleEffectUnit. */
typedef struct BhHleTimedTailPayload {
    s16 pos_x;     /* 0x08: World X position */
    s16 pos_y;     /* 0x0A: World Y position */
    s16 pos_z;     /* 0x0C: World Z position */
    s16 rot_x;     /* 0x0E: X rotation / yaw angle */
    s16 rot_y;     /* 0x10: Y rotation angle */
    s16 rot_z;     /* 0x12: Z rotation / pitch angle */
    u8 data_14[8]; /* 0x14..0x1B: Remaining unit payload bytes */
} BhHleTimedTailPayload;

/* 0x14-byte overlay union covering unit payloads in gArenaWork_0024. */
typedef union BhHleUnitPayload {
    BhHleFireballPayload fireball;
    BhHleDropletPayload droplet;
    BhHleTimedHeadPayload timed_head;
    BhHleTimedTailPayload timed_tail;
} BhHleUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024. */
typedef struct BhHleEffectUnit {
    u8 flags;                 /* 0x00: Allocation and active flags (bit 0 = active) */
    u8 effect_id;             /* 0x01: Owning effect slot index */
    s16 scale;                /* 0x02: Effect scale / size */
    s16 next_unit;            /* 0x04: Next unit index in chain (-5/-6 sentinel) */
    s16 prev_unit;            /* 0x06: Previous unit index in chain */
    BhHleUnitPayload payload; /* 0x08..0x1B: Effect-specific payload */
} BhHleEffectUnit;

#endif /* RENDER_HUD_AND_LIGHTING_EVENTS_H */
