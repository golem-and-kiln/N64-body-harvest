#ifndef RENDER_HUD_AND_LIGHTING_DISPATCH_H
#define RENDER_HUD_AND_LIGHTING_DISPATCH_H

#include "common.h"

/* Effect pool IDs, permanent slot indices, and list sentinels. */
#define BH_HD_POOL_DYNAMIC              0
#define BH_HD_POOL_PERMANENT            1
#define BH_HD_PERM_SLOT_FLASH           7U
#define BH_HD_PERM_SLOT_SCORE           8U
#define BH_HD_PERM_SLOT_RING            10U
#define BH_HD_UNIT_INVALID              (-3)
#define BH_HD_UNIT_LIST_TAIL            (-5)
#define BH_HD_UNIT_LIST_EMPTY           (-6)
#define BH_HD_BYTE_MASK                 0xFFU
#define BH_HD_HALFWORD_MASK             0xFFFFU
#define BH_HD_K0_PHYS_MASK              0x1FFFFFFFU
#define BH_HD_WORLD_SCALE               4.0f
#define BH_HD_CAM_YAW_OFFSET            0x4000

/* Stream / particle trail physics and collision constants (HudAnd_061, HudAnd_062). */
#define BH_HD_MIN_STREAM_UNITS          3
#define BH_HD_STREAM_GRAVITY            5
#define BH_HD_STREAM_VEL_Y_MIN          (-0x14)
#define BH_HD_STREAM_TILE_SHIFT         8
#define BH_HD_STREAM_SPLASH_CHANCE      6
#define BH_HD_STREAM_SPARK_CHANCE       3
#define BH_HD_STREAM_SPARK_SPREAD       50
#define BH_HD_STREAM_SPARK_BIAS         0x19
#define BH_HD_STREAM_SPARK_LIFE_BASE    0x3C
#define BH_HD_STREAM_SPARK_LIFE_MOD     40
#define BH_HD_STREAM_SPARK_TYPE         0x0AU
#define BH_HD_STREAM_WATER_CHANCE       3
#define BH_HD_STREAM_SPLASH_SIZE        0x28U
#define BH_HD_STREAM_WAVE_TYPE          8
#define BH_HD_SURFACE_FLAG_SPARKS       0x10000U
#define BH_HD_BEAM_HALF_WIDTH           0x0F
#define BH_HD_BEAM_Y_JITTER_MOD         5
#define BH_HD_BEAM_TC_MAX               0x800
#define BH_HD_BEAM_VTX_R                0x96U
#define BH_HD_BEAM_VTX_G                0xAAU
#define BH_HD_BEAM_VTX_B                0xFFU
#define BH_HD_BEAM_VTX_A                0xB4U
#define BH_HD_BEAM_VTX_COUNT            8U
#define BH_HD_BEAM_LINE_COST            8

/* Floating 3D numeric popup constants (HudAnd_063 - HudAnd_066). */
#define BH_HD_SCORE_VIS_RADIUS          0xC8U
#define BH_HD_SCORE_SCALE_DIV           50
#define BH_HD_SCORE_SCALE_BASE          0x19
#define BH_HD_SCORE_RISE_DIV            300
#define BH_HD_SCORE_RISE_BASE           5
#define BH_HD_SCORE_HIGH_THRESH         0x3E8
#define BH_HD_SCORE_ALPHA_INIT          0xFFU
#define BH_HD_SCORE_ALPHA_MIN           8
#define BH_HD_SCORE_ALPHA_STEP          4U
#define BH_HD_SCORE_TILE_DIM            0x20U
#define BH_HD_SCORE_SCALE_MUL           3.0
#define BH_HD_SCORE_HALF_SPAN           0.5
#define BH_HD_SCORE_THIRD_SPAN          0.33333
#define BH_HD_SCORE_LINE_COST           4

/* Shockwave ring effect constants (HudAnd_067 - HudAnd_069). */
#define BH_HD_RING_FLAG_SHRINK          0x01U
#define BH_HD_RING_FLAG_NO_BUILDING_DMG 0x02U
#define BH_HD_RING_ACTOR_NO_PUSH_FLAG   0x02U
#define BH_HD_RING_INIT_LIFE_EXPAND     1
#define BH_HD_RING_INIT_LIFE_SHRINK     0x19
#define BH_HD_RING_MAX_LIFE             0x19
#define BH_HD_RING_PULSE_TICK           0x10
#define BH_HD_RING_PUSH_PAD             0x64
#define BH_HD_RING_PUSH_SPEED           9.0f
#define BH_HD_RING_GROW_SPLIT_TICK      0x14
#define BH_HD_RING_MIN_RENDER_LIFE      9
#define BH_HD_RING_GROW_SCALE_STEP      1.6666666f
#define BH_HD_RING_GROW_LIFE_BASE       5
#define BH_HD_RING_SHRINK_SCALE_BASE    25.0f
#define BH_HD_RING_SHRINK_SCALE_STEP    2.5f
#define BH_HD_RING_GROW_ALPHA_BASE      8
#define BH_HD_RING_GROW_ALPHA_STEP      20.833334f
#define BH_HD_RING_SHRINK_ALPHA_BASE    250.0f
#define BH_HD_RING_SHRINK_ALPHA_STEP    50.0f
#define BH_HD_RING_ROT_X_SHIFT          10
#define BH_HD_RING_TEX_FRAME_COUNT      8
#define BH_HD_RING_TEX_FRAME_SHIFT      8
#define BH_HD_RING_MTX_STRIDE           0x40
#define BH_HD_RING_LINE_COST            0x2F

/* Blast flash and radial spark burst constants (HudAnd_070 - HudAnd_072). */
#define BH_HD_FLASH_LIGHT_KIND          9U
#define BH_HD_FLASH_LIGHT_LIFE_DIV      6
#define BH_HD_FLASH_LIGHT_INTENSITY_DIV 30
#define BH_HD_FLASH_WAVE_SCALE          0.8f
#define BH_HD_FLASH_WAVE_MODEL_ID       0x188
#define BH_HD_FLASH_SHAKE_HIGH_THRESH   0x3E8
#define BH_HD_FLASH_SHAKE_HIGH          8.0f
#define BH_HD_FLASH_SHAKE_MED_THRESH    0x1F5
#define BH_HD_FLASH_SHAKE_MED           3.0f
#define BH_HD_FLASH_SHAKE_LOW_THRESH    0xC8
#define BH_HD_FLASH_SHAKE_LOW           2.0f
#define BH_HD_FLASH_LOAD_MEDIUM         1U
#define BH_HD_FLASH_LOAD_HIGH           2U
#define BH_HD_FLASH_SPARK_SPREAD_MOD    254
#define BH_HD_FLASH_SPARK_SIGN_MOD      11
#define BH_HD_FLASH_SPARK_SIGN_THRESH   6
#define BH_HD_FLASH_SPARK_LIFE_BASE     6
#define BH_HD_FLASH_SPARK_LIFE_MOD      6
#define BH_HD_FLASH_TICK_PAUSE_BIT      0x80U
#define BH_HD_FLASH_TICK_EXPIRE         0x0FU
#define BH_HD_FLASH_TICK_LIGHT_PULSE    8U
#define BH_HD_FLASH_TICK_FADE_START     6
#define BH_HD_FLASH_TICK_BRIGHT_START   5U
#define BH_HD_FLASH_LIGHT_PULSE_VAL     0x28
#define BH_HD_FLASH_ALPHA_STEP          0x1E
#define BH_HD_FLASH_RGB_STEP            0x0A
#define BH_HD_RGB_MAX                   0xFFU

/* F3DEX / RDP display list command constants. */
#define BH_HD_GFX_MTX                   0x01040040U
#define BH_HD_GFX_VTX_8                 0x0400207FU
#define BH_HD_GFX_DL                    0x06000000U
#define BH_HD_GFX_TRI2_A                0xB1000206U
#define BH_HD_GFX_TRI2_A_W1             0x00060204U
#define BH_HD_GFX_TRI2_B                0xB10E080AU
#define BH_HD_GFX_TRI2_B_W1             0x000E0A0CU
#define BH_HD_GFX_SET_GEOMMODE          0xB7000000U
#define BH_HD_GFX_SETOTHERMODE_L        0xB900031DU
#define BH_HD_GFX_SETOTHERMODE_L_W1     0x0C1849D8U
#define BH_HD_GFX_SETOTHERMODE_H_0E     0xBA000E02U
#define BH_HD_GFX_SETOTHERMODE_H_10     0xBA001001U
#define BH_HD_GFX_SETOTHERMODE_H_13     0xBA001301U
#define BH_HD_GFX_SETOTHERMODE_H_14     0xBA001402U
#define BH_HD_GFX_SP_TEXTURE_ON         0xBB000001U
#define BH_HD_GFX_SP_TEXTURE_SCALE_10   0x10001000U
#define BH_HD_GFX_POPMTX                0xBD000000U
#define BH_HD_GFX_LOADSYNC              0xE6000000U
#define BH_HD_GFX_PIPESYNC              0xE7000000U
#define BH_HD_GFX_RDPTILESYNC           0xE8000000U
#define BH_HD_GFX_SETTILESIZE           0xF2000000U
#define BH_HD_GFX_SETTILESIZE_32X32     0x0007C07CU
#define BH_HD_GFX_SETTILESIZE_16X16     0x0003C03CU
#define BH_HD_GFX_LOADBLOCK             0xF3000000U
#define BH_HD_GFX_LOADBLOCK_32X32       0x070FF400U
#define BH_HD_GFX_LOADBLOCK_16X16       0x0707F400U
#define BH_HD_GFX_SETTILE_LOAD_IA8      0xF5900000U
#define BH_HD_GFX_SETTILE_LOAD_IA8_W1   0x07080200U
#define BH_HD_GFX_SETTILE_DRAW_IA8      0xF5800400U
#define BH_HD_GFX_SETTILE_DRAW_IA8_W1   0x00080200U
#define BH_HD_GFX_SETTILE_LOAD_I8       0xF5700000U
#define BH_HD_GFX_SETTILE_LOAD_SCORE_W1 0x07000000U
#define BH_HD_GFX_SETTILE_LOAD_RING_W1  0x07010040U
#define BH_HD_GFX_SETTILE_DRAW_SCORE    0xF5600400U
#define BH_HD_GFX_SETTILE_DRAW_RING     0xF5680400U
#define BH_HD_GFX_SETTILE_DRAW_RING_W1  0x00010040U
#define BH_HD_GFX_SETPRIMCOLOR          0xFA000000U
#define BH_HD_GFX_SETENVCOLOR           0xFB000000U
#define BH_HD_GFX_SETCOMBINE_BEAM_W0    0xFCFF99FFU
#define BH_HD_GFX_SETCOMBINE_BEAM_W1    0xFF327F3FU
#define BH_HD_GFX_SETCOMBINE_SCORE_W0   0xFC309661U
#define BH_HD_GFX_SETCOMBINE_SCORE_W1   0x552EFF7FU
#define BH_HD_GFX_SETCOMBINE_RING_W0    0xFC119603U
#define BH_HD_GFX_SETCOMBINE_RING_W1    0xFF0FFFFFU
#define BH_HD_GFX_SETTIMG_I8            0xFD700000U
#define BH_HD_GFX_SETTIMG_IA8           0xFD900000U

/* Real 8-argument ABI of HudAnd_041 (bh_prototypes.h omits the unused color slots). */
typedef void (*BhDispRingLightFn)(s16 radius, s16 pos_x, s16 pos_y, s16 pos_z, s32 r, s32 g, s32 b, s32 mode);

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhDispAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhDispAddrConv;

/* 3-byte RGB color entry in gGameData_0206. */
typedef struct BhDispColorRgb {
    u8 r;
    u8 g;
    u8 b;
    u8 data_03;
} BhDispColorRgb;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhDispGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} BhDispGfxCmd;

/* 16-byte F3DEX vertex emitted into gBhState_0040. */
typedef struct BhDispVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate (S10.5) */
    s16 t;    /* 0x0A: T texture coordinate (S10.5) */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhDispVtx;

/* 0x0C-byte effect list header slot in gArenaWork_0364 / gArenaWork_0370. */
typedef struct BhDispEffectSlot {
    u8 effect_type;      /* 0x00: Effect archetype ID */
    u8 flags;            /* 0x01: Active/state flags */
    u8 data_02[2];       /* 0x02..0x03: Header bytes */
    u8 unit_count;       /* 0x04: Active units linked in this slot */
    u8 data_05;          /* 0x05: Alignment/header byte */
    s16 head_idx;        /* 0x06: First unit index (-5/-6 when empty) */
    s16 tail_idx;        /* 0x08: Last unit index (-5/-6 when empty) */
    s16 anchor_unit_idx; /* 0x0A: Anchor unit index */
} BhDispEffectSlot;

/* 0x14-byte payload for falling/splashing stream units (HudAnd_061, HudAnd_062). */
typedef struct BhDispStreamPayload {
    s16 pos_x;      /* 0x08: World X coordinate */
    s16 pos_y;      /* 0x0A: World Y coordinate */
    s16 pos_z;      /* 0x0C: World Z coordinate */
    s16 vel_x;      /* 0x0E: World X velocity */
    s16 vel_y;      /* 0x10: World Y velocity */
    s16 vel_z;      /* 0x12: World Z velocity */
    u8 data_14[8];  /* 0x14..0x1B: Remaining unit bytes */
} BhDispStreamPayload;

/* 0x14-byte payload for floating 3D BCD score popup units (HudAnd_063 - HudAnd_066). */
typedef struct BhDispScorePayload {
    s16 pos_x;        /* 0x08: World X coordinate */
    s16 pos_y;        /* 0x0A: World Y coordinate */
    s16 pos_z;        /* 0x0C: World Z coordinate */
    u8 color_r;       /* 0x0E: Red color channel */
    u8 color_g;       /* 0x0F: Green color channel */
    u8 color_b;       /* 0x10: Blue color channel */
    u8 bcd_high;      /* 0x11: Packed thousands (hi nibble) and hundreds (lo nibble) */
    u8 bcd_low;       /* 0x12: Packed tens (hi nibble) and ones (lo nibble) */
    u8 rise_speed;    /* 0x13: Per-frame vertical rise speed */
    u8 alpha;         /* 0x14: Sprite fade alpha */
    u8 data_15[7];    /* 0x15..0x1B: Remaining unit bytes */
} BhDispScorePayload;

/* 0x14-byte payload for shockwave ring units (HudAnd_067 - HudAnd_069). */
typedef struct BhDispRingPayload {
    s16 pos_x;      /* 0x08: World X coordinate */
    s16 pos_y;      /* 0x0A: World Y coordinate */
    s16 pos_z;      /* 0x0C: World Z coordinate */
    u8 color_r;     /* 0x0E: Ring red channel */
    u8 color_g;     /* 0x0F: Ring green channel */
    u8 color_b;     /* 0x10: Ring blue channel */
    u8 data_11[3];  /* 0x11..0x13: Padding/color bytes */
    s32 life_tick;  /* 0x14: Shockwave frame counter (1..24) */
    u8 flags;       /* 0x18: Ring behavior bitmask (BH_HD_RING_FLAG_*) */
    u8 data_19[3];  /* 0x19..0x1B: Trailing unit bytes */
} BhDispRingPayload;

/* 0x14-byte payload for blast flash units (HudAnd_071, HudAnd_072). */
typedef struct BhDispFlashPayload {
    s16 pos_x;      /* 0x08: World X coordinate */
    s16 pos_y;      /* 0x0A: World Y coordinate */
    s16 pos_z;      /* 0x0C: World Z coordinate */
    u8 color_r;     /* 0x0E: Red channel */
    u8 color_g;     /* 0x0F: Green channel */
    u8 color_b;     /* 0x10: Blue channel */
    u8 alpha;       /* 0x11: Flash alpha */
    u8 tick;        /* 0x12: Elapsed frame counter (bit 7 = paused) */
    u8 light_id;    /* 0x13: Attached dynamic light index */
    u8 data_14[8];  /* 0x14..0x1B: Trailing unit bytes */
} BhDispFlashPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhDispUnitPayload {
    BhDispStreamPayload stream;
    BhDispScorePayload score;
    BhDispRingPayload ring;
    BhDispFlashPayload flash;
} BhDispUnitPayload;

/* 0x1C-byte shared effect unit record in gArenaWork_0024. */
typedef struct BhDispEffectUnit {
    u8 flags;               /* 0x00: Allocation/state flags */
    u8 effect_id;           /* 0x01: Owning effect slot index */
    s16 scale;              /* 0x02: Effect scale/radius */
    s16 next_idx;           /* 0x04: Next unit index in list */
    s16 prev_idx;           /* 0x06: Previous unit index in list */
    BhDispUnitPayload data; /* 0x08..0x1B: Variant-specific payload */
} BhDispEffectUnit;

/* 0x18-byte surface/tile descriptor entry in gBhState_0016. */
typedef struct BhDispSurfaceInfo {
    u32 flags;     /* 0x00: Surface property bitmask */
    u8 data_04[20]; /* 0x04..0x17: Remaining surface fields */
} BhDispSurfaceInfo;

/* 0x5C-byte dynamic vehicle slot in gBhState_0011. */
typedef struct BhDispVehicleSlot {
    s16 pos_x;      /* 0x00: World X coordinate */
    s16 pos_y;      /* 0x02: World Y coordinate */
    s16 pos_z;      /* 0x04: World Z coordinate */
    u8 data_06[20]; /* 0x06..0x19: Intermediate vehicle state */
    u8 vehicle_type; /* 0x1A: Vehicle archetype index into gArenaWork_0018 */
    u8 data_1B[5];  /* 0x1B..0x1F: Intermediate vehicle state */
    u16 flags;      /* 0x20: Vehicle status bitmask */
    u8 data_22[58]; /* 0x22..0x5B: Trailing vehicle fields */
} BhDispVehicleSlot;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0018. */
typedef struct BhDispVehicleSpec {
    s16 radius;      /* 0x00: Vehicle collision/push radius */
    u8 data_02[110]; /* 0x02..0x6F: Remaining archetype fields */
} BhDispVehicleSpec;

/* 0x50-byte actor/entity slot in gBhState_0007. */
typedef struct BhDispActorSlot {
    s16 pos_x;      /* 0x00: World X coordinate */
    s16 pos_y;      /* 0x02: World Y coordinate */
    s16 pos_z;      /* 0x04: World Z coordinate */
    u8 data_06[20]; /* 0x06..0x19: Intermediate actor state */
    u8 species_id;  /* 0x1A: Species archetype index into gArenaWork_0810 */
    u8 data_1B[53]; /* 0x1B..0x4F: Trailing actor fields */
} BhDispActorSlot;

/* 0x68-byte species spec entry anchored at gArenaWork_0810. */
typedef struct BhDispActorSpec {
    s32 hit_radius_sq; /* 0x00: Squared hit radius threshold */
    u8 data_04[100];   /* 0x04..0x67: Remaining species fields */
} BhDispActorSpec;

#endif /* RENDER_HUD_AND_LIGHTING_DISPATCH_H */
