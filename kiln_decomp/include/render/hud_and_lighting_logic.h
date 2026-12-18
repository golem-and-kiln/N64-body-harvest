#ifndef RENDER_HUD_AND_LIGHTING_LOGIC_H
#define RENDER_HUD_AND_LIGHTING_LOGIC_H

#include "common.h"

/* Effect pool capacities, slot IDs, effect types, and list sentinels. */
#define BH_HLG_DYN_SLOT_COUNT           0x1EU
#define BH_HLG_FX_TYPE_RIBBON           6U
#define BH_HLG_FX_SLOT_BEAM             0x0FU
#define BH_HLG_FX_SLOT_SPINNER          0x10
#define BH_HLG_FX_SLOT_NONE             0xFBU
#define BH_HLG_UNIT_INVALID             (-3)
#define BH_HLG_LIST_TAIL                (-5)
#define BH_HLG_LIST_EMPTY               (-6)
#define BH_HLG_UNIT_FLAG_ACTIVE         0x01U

/* Beam trail constants (HudAnd_097, HudAnd_098). */
#define BH_HLG_SFX_BEAM_LOOP            0x0C
#define BH_HLG_BEAM_STEP_LEN            40.0f
#define BH_HLG_BEAM_MAX_SEGS_CAP        10
#define BH_HLG_BEAM_MAX_SEGS            9
#define BH_HLG_BEAM_SIZE_STEP           8
#define BH_HLG_BEAM_SIZE_BASE           10
#define BH_HLG_BEAM_ALPHA_SPAN          0x96
#define BH_HLG_BEAM_ALPHA_BASE          0x64
#define BH_HLG_PALETTE_COUNT            3

/* Triple spinner constants (HudAnd_099 - HudAnd_104). */
#define BH_HLG_SFX_SPINNER_LOOP         0x0B
#define BH_HLG_SPINNER_ARM_DEG_STEP     120
#define BH_HLG_SPINNER_FULL_DEG         360
#define BH_HLG_SPINNER_MAX_RADIUS       0x28
#define BH_HLG_SPINNER_RADIUS_CAP       0x29
#define BH_HLG_SPINNER_RADIUS_MUL       4U
#define BH_HLG_SPINNER_DEG_PER_TICK     15
#define BH_HLG_SPINNER_GLOW_SCALE       55.0f
#define BH_HLG_SPINNER_TEX_SHIFT        9U
#define BH_HLG_SPINNER_TEX_FRAMES       8
#define BH_HLG_SPINNER_DRAW_ENABLED     1

/* Ribbon / electric trail constants (HudAnd_105 - HudAnd_108). */
#define BH_HLG_RIBBON_INIT_LIFE         0xC8U
#define BH_HLG_RIBBON_LIFE_STEP         0x0CU
#define BH_HLG_RIBBON_LIFE_KILL_THRESH  0x14U
#define BH_HLG_RIBBON_MIN_UNITS         2
#define BH_HLG_RIBBON_DECAY_R           3U
#define BH_HLG_RIBBON_DECAY_G           2U
#define BH_HLG_RIBBON_DECAY_B           5U
#define BH_HLG_RIBBON_HALF_WIDTH        0x0F
#define BH_HLG_RIBBON_JITTER_MOD        5
#define BH_HLG_RIBBON_VTX_COUNT         8

/* Fixed-point trig and F3DEX/RDP display list constants. */
#define BH_HLG_TRIG_UNIT_DIV            32768.0
#define BH_HLG_ANGLE_90_DEG             0x4000
#define BH_HLG_ANGLE_180_DEG            0x8000
#define BH_HLG_ANGLE_360_DEG            0x10000
#define BH_HLG_ANGLE_SHIFT              16
#define BH_HLG_K0_PHYS_MASK             0x1FFFFFFFU
#define BH_HLG_BYTE_MASK                0xFFU
#define BH_HLG_U16_MASK                 0xFFFFU
#define BH_HLG_ALPHA_OPAQUE             0xFFU
#define BH_HLG_TILE_DIM                 0x20U
#define BH_HLG_VTX_PER_QUAD             4
#define BH_HLG_QUAD_TC_MAX              0x800
#define BH_HLG_DL_PIPESYNC              0xE7000000U
#define BH_HLG_DL_LOADSYNC              0xE6000000U
#define BH_HLG_DL_COMBINE_W0            0xFCFF99FFU
#define BH_HLG_DL_COMBINE_W1            0xFF327F3FU
#define BH_HLG_DL_SETTIMG_IA8           0xFD900000U
#define BH_HLG_DL_SETTILE_LOAD          0xF5900000U
#define BH_HLG_DL_SETTILE_LOAD_W1       0x07080200U
#define BH_HLG_DL_LOADBLOCK             0xF3000000U
#define BH_HLG_DL_LOADBLOCK_32X32       0x070FF400U
#define BH_HLG_DL_SETTILE_DRAW          0xF5800400U
#define BH_HLG_DL_SETTILE_DRAW_W1       0x00080200U
#define BH_HLG_DL_SETTILESIZE           0xF2000000U
#define BH_HLG_DL_SETTILESIZE_32X32     0x0007C07CU
#define BH_HLG_DL_VTX_4                 0x0400103FU
#define BH_HLG_DL_VTX_8                 0x0400207FU
#define BH_HLG_DL_TRI2_0246             0xB1000206U
#define BH_HLG_DL_TRI2_0462_W1          0x00040602U
#define BH_HLG_DL_TRI2_0624_W1          0x00060204U
#define BH_HLG_DL_TRI2_E8AC_W0          0xB10E080AU
#define BH_HLG_DL_TRI2_E0AC_W1          0x000E0A0CU

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhHlgAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhHlgAddrConv;

/* 3-byte RGB color entry in gGameData_0210. */
typedef struct BhHlgColorRgb {
    u8 r;
    u8 g;
    u8 b;
} BhHlgColorRgb;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHlgGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} BhHlgGfxCmd;

/* 16-byte F3DEX textured/colored vertex emitted into gBhState_0040. */
typedef struct BhHlgVtx {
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
} BhHlgVtx;

/* 0x0C-byte dynamic effect slot header in gArenaWork_0364 (30 slots). */
typedef struct BhHlgEffectSlot {
    u8 effect_type;      /* 0x00: Effect type ID (6 = ribbon, 0xFA = free) */
    u8 flags;            /* 0x01: Active/permanent flags */
    u8 data_02[2];       /* 0x02..0x03: Unidentified header bytes */
    u8 unit_count;       /* 0x04: Active units linked in this slot */
    u8 data_05;          /* 0x05: Alignment/header byte */
    s16 head_idx;        /* 0x06: First unit index (-6 when empty) */
    s16 tail_idx;        /* 0x08: Last unit index (-6 when empty) */
    s16 anchor_unit_idx; /* 0x0A: Anchor unit index */
} BhHlgEffectSlot;

/* 0x14-byte beam trail payload at offset 0x08 of BhHlgEffectUnit (permanent slot 15). */
typedef struct BhHlgBeamPayload {
    s16 start_x;   /* 0x08: Beam start world X coordinate */
    s16 start_y;   /* 0x0A: Beam start world Y coordinate */
    s16 start_z;   /* 0x0C: Beam start world Z coordinate */
    s16 end_x;     /* 0x0E: Beam end world X coordinate */
    s16 end_y;     /* 0x10: Beam end world Y coordinate */
    s16 end_z;     /* 0x12: Beam end world Z coordinate */
    u8 age;        /* 0x14: Beam lifetime tick counter */
    u8 data_15[7]; /* 0x15..0x1B: Trailing unit bytes */
} BhHlgBeamPayload;

/* 0x14-byte triple-spinner head payload at offset 0x08 of BhHlgEffectUnit (permanent slot 16). */
typedef struct BhHlgSpinnerHeadPayload {
    s16 pos_x;          /* 0x08: World X coordinate */
    s16 pos_y;          /* 0x0A: World Y coordinate */
    s16 pos_z;          /* 0x0C: World Z coordinate */
    s8 vel_x;           /* 0x0E: Frame X displacement */
    s8 vel_y;           /* 0x0F: Frame Y displacement */
    s8 vel_z;           /* 0x10: Frame Z displacement */
    u8 trail_slots[3];  /* 0x11..0x13: Dynamic ribbon slot IDs for the 3 spinner arms */
    u8 data_14[8];      /* 0x14..0x1B: Trailing unit bytes */
} BhHlgSpinnerHeadPayload;

/* 0x14-byte triple-spinner tail payload at offset 0x08 of BhHlgEffectUnit. */
typedef struct BhHlgSpinnerTailPayload {
    u16 age;        /* 0x08: Elapsed update ticks */
    u8 color_r;     /* 0x0A: Trail red channel */
    u8 color_g;     /* 0x0B: Trail green channel */
    u8 color_b;     /* 0x0C: Trail blue channel */
    u8 data_0d[15]; /* 0x0D..0x1B: Trailing unit bytes */
} BhHlgSpinnerTailPayload;

/* Halfword view of BhHlgSpinnerTailPayload for WaveAnd_061 positional args in HudAnd_102. */
typedef struct BhHlgSpinnerTailHalfsPayload {
    u16 age;        /* 0x08: Elapsed update ticks */
    s16 packed_rg;  /* 0x0A: Packed color_r/color_g halfword */
    s16 packed_b_ext; /* 0x0C: Packed color_b/byte_0d halfword */
    u8 data_0e[14]; /* 0x0E..0x1B: Trailing unit bytes */
} BhHlgSpinnerTailHalfsPayload;

/* 0x14-byte ribbon trail node payload at offset 0x08 of BhHlgEffectUnit (dynamic effect type 6). */
typedef struct BhHlgRibbonPayload {
    s16 pos_x;      /* 0x08: Node world X coordinate */
    s16 pos_y;      /* 0x0A: Node world Y coordinate */
    s16 pos_z;      /* 0x0C: Node world Z coordinate */
    u8 color_r;     /* 0x0E: Vertex red channel */
    u8 color_g;     /* 0x0F: Vertex green channel */
    u8 color_b;     /* 0x10: Vertex blue channel */
    u8 life;        /* 0x11: Remaining lifetime / vertex alpha */
    u8 data_12[10]; /* 0x12..0x1B: Trailing unit bytes */
} BhHlgRibbonPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhHlgUnitPayload {
    BhHlgBeamPayload beam;
    BhHlgSpinnerHeadPayload spinner_head;
    BhHlgSpinnerTailPayload spinner_tail;
    BhHlgSpinnerTailHalfsPayload spinner_tail_halfs;
    BhHlgRibbonPayload ribbon;
} BhHlgUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024 (400 slots). */
typedef struct BhHlgEffectUnit {
    u8 flags;              /* 0x00: Bit 0 = active */
    u8 effect_id;          /* 0x01: Owning effect slot index */
    s16 scale;             /* 0x02: Particle size/scale */
    s16 next_idx;          /* 0x04: Next unit index in chain */
    s16 prev_idx;          /* 0x06: Previous unit index in chain */
    BhHlgUnitPayload data; /* 0x08..0x1B: Effect-specific payload */
} BhHlgEffectUnit;

#endif /* RENDER_HUD_AND_LIGHTING_LOGIC_H */
