#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_OPS_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_OPS_H

#include "common.h"

/* Flat particle pool capacity, index sentinels, and effect type IDs. */
#define BH_DESTR_MAX_PARTICLES       80
#define BH_DESTR_SLOT_NONE           0xFFU
#define BH_DESTR_FRAME_NONE          0xFFU
#define BH_DESTR_EXPLOSION_NONE      (-3)

#define BH_DESTR_FX_TYPE_1           1U
#define BH_DESTR_FX_TYPE_2           2U
#define BH_DESTR_FX_SMOKE_TINTED     3U
#define BH_DESTR_FX_TYPE_4           4U
#define BH_DESTR_FX_TYPE_5           5U
#define BH_DESTR_FX_TYPE_6           6U
#define BH_DESTR_FX_TYPE_7           7U
#define BH_DESTR_FX_RAINBOW_SMOKE    14U

/* Flat particle texture format and render dispatch modes (BhDestrFxSpec). */
typedef enum BhDestrTexFormat {
    BH_DESTR_TEX_CI4 = 0,
    BH_DESTR_TEX_IA8 = 1
} BhDestrTexFormat;

typedef enum BhDestrRenderMode {
    BH_DESTR_RENDER_BILLBOARD = 0,
    BH_DESTR_RENDER_FLAT      = 2
} BhDestrRenderMode;

/* N64 RDP/RSP display list opcodes and masks for flat particle rendering. */
#define BH_DESTR_K0_PHYS_MASK        0x1FFFFFFFU
#define BH_DESTR_G_RDPPIPESYNC_HI    0xE7000000U
#define BH_DESTR_G_RDPLOADSYNC_HI    0xE6000000U
#define BH_DESTR_G_SETCOMBINE_CI4_HI 0xFCFF99FFU
#define BH_DESTR_G_SETCOMBINE_CI4_LO 0xFF327F3FU
#define BH_DESTR_G_SETCOMBINE_IA8_HI 0xFC40C281U
#define BH_DESTR_G_SETCOMBINE_IA8_LO 0xFF87FFFFU
#define BH_DESTR_G_SETOTHERMODE_H_0  0xBA000602U
#define BH_DESTR_G_SETOTHERMODE_H_1  0xBA000402U
#define BH_DESTR_G_SETTIMG_CI4_HI    0xFD900000U
#define BH_DESTR_G_SETTIMG_IA8_HI    0xFD700000U
#define BH_DESTR_G_SETTILE_LOAD_CI4  0xF5900000U
#define BH_DESTR_G_SETTILE_LOAD_IA8  0xF5700000U
#define BH_DESTR_G_SETTILE_LOAD_LO   0x07080200U
#define BH_DESTR_G_LOADBLOCK_HI      0xF3000000U
#define BH_DESTR_G_LOADBLOCK_LO_BASE 0x07000000
#define BH_DESTR_G_SETTILE_DRAW_CI4  0xF5800000U
#define BH_DESTR_G_SETTILE_DRAW_IA8  0xF5680000U
#define BH_DESTR_G_SETTILE_DRAW_LO   0x00080200U
#define BH_DESTR_G_SETTILESIZE_HI    0xF2000000U
#define BH_DESTR_TEX_MAX_INDEX       0x7FF
#define BH_DESTR_TEX_COORD_MASK      0xFFF
#define BH_DESTR_TILE_LINE_MASK      0x1FF

/* Camera cull, exhaust, and explosion constants. */
#define BH_DESTR_CAM_CULL_SCALE      4.0f
#define BH_DESTR_CAM_YAW_BASE        0x4000
#define BH_DESTR_TRIG_SCALE          32768.0
#define BH_DESTR_EXHAUST_JITTER_MOD  8
#define BH_DESTR_EXHAUST_JITTER_BIAS 4.0
#define BH_DESTR_EXHAUST_ALPHA_BASE  0xDC
#define BH_DESTR_SMOKE_LIFE_MIN      0x19
#define BH_DESTR_SMOKE_LIFE_MOD      15
#define BH_DESTR_SMOKE_ALPHA_BIAS    0x78
#define BH_DESTR_SMOKE_ALPHA_MAX     0xFF
#define BH_DESTR_SPARK_LIFETIME      10U
#define BH_DESTR_SPARK_PHASE_STEP    12U
#define BH_DESTR_EXHAUST_ERA_SLOTS   23

/* Explosion radius thresholds, sound IDs, and splash/debris parameters. */
#define BH_DESTR_WATER_DEPTH_OFFSET  50
#define BH_DESTR_WATER_SKIP_ERA      4
#define BH_DESTR_WATER_SKIP_MODE     2
#define BH_DESTR_WATER_SKIP_SUBMODE  0xB
#define BH_DESTR_WATER_ALT_ERA       5
#define BH_DESTR_RADIUS_MIN          30
#define BH_DESTR_RADIUS_MAX          300
#define BH_DESTR_QUAKE_TIER_1        80
#define BH_DESTR_QUAKE_TIER_2        150
#define BH_DESTR_QUAKE_TIER_3        300
#define BH_DESTR_RING_MIN_RADIUS     81
#define BH_DESTR_SFX_TIER_3_MIN      401
#define BH_DESTR_SFX_RING            0x15F
#define BH_DESTR_SFX_EXPLODE_LARGE   0xE8
#define BH_DESTR_SFX_EXPLODE_MED     0xE9
#define BH_DESTR_SFX_EXPLODE_SMALL   0xEA
#define BH_DESTR_FLASH_MAX_SIZE      0x28
#define BH_DESTR_DEBRIS_MODEL_COUNT  8
#define BH_DESTR_FIRE_PAL_COLORS     4
#define BH_DESTR_PAL_SPLIT_ROW       2
#define BH_DESTR_PAL_TABLE_COUNT     10
#define BH_DESTR_RGB_CHANNELS        3

/* 8-byte RSP/RDP display list command entry. */
typedef struct BhDestrGfxCmd {
    u32 w0; /* 0x00: Display list command high word */
    u32 w1; /* 0x04: Display list command low word */
} BhDestrGfxCmd;

/* 3-byte RGB color entry used by palettes and rainbow smoke tables. */
typedef struct BhDestrRgb {
    u8 ch[BH_DESTR_RGB_CHANNELS]; /* 0x00..0x02: Red, green, and blue channels */
} BhDestrRgb;

/* 6-byte dual-RGB half-palette row in gGameData_0229 and gGameData_0230. */
typedef struct BhDestrHalfPalette {
    BhDestrRgb colors[BH_DESTR_PAL_SPLIT_ROW]; /* 0x00..0x05: Two consecutive RGB stops */
} BhDestrHalfPalette;

/* 0x14-byte flat particle pool entry in gArenaWork_0415. */
typedef struct BhDestrParticle {
    s16 pos_x;       /* 0x00: World X position */
    s16 pos_y;       /* 0x02: World Y position */
    s16 pos_z;       /* 0x04: World Z position */
    u8 color_r;      /* 0x06: Tint red channel */
    u8 color_g;      /* 0x07: Tint green channel */
    u8 color_b;      /* 0x08: Tint blue channel */
    u8 reserved_09;  /* 0x09: Alignment byte */
    s16 scale;       /* 0x0A: Current quad size (0 = inactive slot) */
    u8 type_id;      /* 0x0C: Effect specification index in gGameData_0212 */
    u8 alpha;        /* 0x0D: Current particle opacity */
    u8 frame_idx;    /* 0x0E: Current animation frame index */
    u8 delay_timer;  /* 0x0F: Frames remaining before particle activates */
    s8 scale_vel;    /* 0x10: Per-frame scale delta */
    s8 vel_y;        /* 0x11: Per-frame vertical position delta */
    s8 alpha_decay;  /* 0x12: Per-frame opacity reduction */
    u8 reserved_13;  /* 0x13: Trailing struct alignment byte */
} BhDestrParticle;

/* 8-byte flat particle specification entry in gGameData_0212. */
typedef struct BhDestrFxSpec {
    s8 frame_count;         /* 0x00: Number of animation frames */
    s8 vel_y_default;       /* 0x01: Default vertical velocity */
    s8 scale_vel_default;   /* 0x02: Default scale delta */
    s8 alpha_decay_default; /* 0x03: Default alpha decay */
    s8 render_mode;         /* 0x04: Render callback selector (BhDestrRenderMode) */
    s8 tex_format;          /* 0x05: Texture format selector (BhDestrTexFormat) */
    s8 tex_width;           /* 0x06: Texture width in texels */
    s8 tex_height;          /* 0x07: Texture height in texels */
} BhDestrFxSpec;

/* 4-byte vehicle exhaust attachment entry in gGameData_0198. */
typedef struct BhDestrExhaustSpec {
    s8 fwd_offset;  /* 0x00: Half-scaled forward attachment offset */
    s8 up_offset;   /* 0x01: Half-scaled vertical attachment offset */
    s8 reserved_02; /* 0x02: Unused third offset byte */
    s8 base_scale;  /* 0x03: Base exhaust puff size */
} BhDestrExhaustSpec;

/* 0x5C-byte per-era vehicle exhaust specification table in gGameData_0198. */
typedef struct BhDestrExhaustEraTable {
    BhDestrExhaustSpec vehicles[BH_DESTR_EXHAUST_ERA_SLOTS]; /* 0x00..0x5B: Per-vehicle offsets */
} BhDestrExhaustEraTable;

/* Leading fields of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct BhDestrPlayerView {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    u16 yaw;          /* 0x06: Heading angle (16-bit N64 binary angle) */
    u8 data_08[0x12]; /* 0x08..0x19: Intermediate vehicle/player state */
    u8 vehicle_type;  /* 0x1A: Active vehicle slot index for exhaust table lookup */
} BhDestrPlayerView;

/* Address/pointer bridge union for zero-cast pointer-integer conversion. */
typedef union BhDestrAddrConv {
    uintptr_t addr;
    void *ptr;
} BhDestrAddrConv;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_OPS_H */
