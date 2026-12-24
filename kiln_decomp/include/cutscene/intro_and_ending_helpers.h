#ifndef CUTSCENE_INTRO_AND_ENDING_HELPERS_H
#define CUTSCENE_INTRO_AND_ENDING_HELPERS_H

#include "common.h"
#include "types/bh_structs.h"

/* Pool capacities, masks, and sentinels for generic flat effects and shared particle pools. */
#define BH_CS_MAX_FLAT_EFFECTS          20
#define BH_CS_MAX_EFFECT_SLOTS          15
#define BH_CS_MAX_EFFECT_UNITS          200
#define BH_CS_FLAT_EFFECT_NONE          0xFF
#define BH_CS_FLAT_INDEX_MASK           0xFF
#define BH_CS_FLAT_BYTE_MASK            0xFF
#define BH_CS_FLAT_POS_SCALE            4
#define BH_CS_FLAT_VTX_PER_QUAD         4U
#define BH_CS_FLAT_TEX_COORD_SHIFT      6
#define BH_CS_K0_PHYS_MASK              0x1FFFFFFFU

#define BH_CS_EFFECT_SLOT_FREE          0xFAU
#define BH_CS_UNIT_LIST_EMPTY           (-6)
#define BH_CS_DEDICATED_FX_COUNT        4U

/* Dedicated pre-allocated special-effect slot indices and type IDs initialized in Cs_Task_218. */
#define BH_CS_FX_SLOT_TYPE_6            11
#define BH_CS_FX_SLOT_TRIPLE            12
#define BH_CS_FX_SLOT_DOUBLE            13
#define BH_CS_FX_SLOT_TYPE_3            14

#define BH_CS_FX_TYPE_3                 3U
#define BH_CS_FX_TYPE_4                 4U
#define BH_CS_FX_TYPE_5                 5U
#define BH_CS_FX_TYPE_6                 6U

/* Texture format modes stored in BhCsFlatEffectDesc.tex_format. */
typedef enum BhCsFlatTexFormat {
    BH_CS_FLAT_TEX_I4 = 0,
    BH_CS_FLAT_TEX_I8 = 1
} BhCsFlatTexFormat;

/* Render dispatch modes stored in BhCsFlatEffectDesc.render_type. */
typedef enum BhCsFlatRenderType {
    BH_CS_FLAT_RENDER_BILLBOARD = 0,
    BH_CS_FLAT_RENDER_ALT       = 2
} BhCsFlatRenderType;

/* N64 F3DEX display-list command words and bitfield constants for flat-effect rendering. */
#define BH_CS_GFX_PIPE_SYNC             0xE7000000U
#define BH_CS_GFX_LOAD_SYNC             0xE6000000U
#define BH_CS_GFX_SET_COMBINE_I4_HI     0xFCFF99FFU
#define BH_CS_GFX_SET_COMBINE_I4_LO     0xFF327F3FU
#define BH_CS_GFX_SET_COMBINE_I8_HI     0xFC40C281U
#define BH_CS_GFX_SET_COMBINE_I8_LO     0xFF87FFFFU
#define BH_CS_GFX_SETTIMG_I4            0xFD900000U
#define BH_CS_GFX_SETTIMG_I8            0xFD700000U
#define BH_CS_GFX_SETTILE_LOAD_I4       0xF5900000U
#define BH_CS_GFX_SETTILE_LOAD_I8       0xF5700000U
#define BH_CS_GFX_SETTILE_LOAD_W1       0x07080200U
#define BH_CS_GFX_LOADBLOCK             0xF3000000U
#define BH_CS_GFX_LOADBLOCK_TILE7       0x07000000U
#define BH_CS_GFX_SETTILE_DRAW_I4_BASE  0xF5800000U
#define BH_CS_GFX_SETTILE_DRAW_I8_BASE  0xF5680000U
#define BH_CS_GFX_SETTILE_DRAW_W1       0x00080200U
#define BH_CS_GFX_SETTILESIZE           0xF2000000U
#define BH_CS_GFX_VTX_QUAD              0x0400103FU
#define BH_CS_GFX_TRI2_QUAD             0xB1000206U
#define BH_CS_GFX_TRI2_INDICES          0x00060204U

#define BH_CS_LOADBLOCK_MAX_LRS         0x7FF
#define BH_CS_LOADBLOCK_LRS_SHIFT       12U
#define BH_CS_TILESIZE_S_SHIFT          12U
#define BH_CS_COORD_12_MASK             0xFFFU
#define BH_CS_TILE_LINE_MASK            0x1FF
#define BH_CS_TILE_LINE_SHIFT           9U

/* Union converting between 32-bit guest addresses and pointers without plain pointer casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 8-byte RSP/RDP display-list command record. */
typedef struct IntroAndEndingBhCsGfxCmdV2 {
    u32 w0;             /* 0x00: Primary command word */
    u32 w1;             /* 0x04: Secondary parameter or physical address */
} IntroAndEndingBhCsGfxCmdV2;

/* 16-byte N64 RSP textured/colored vertex entry. */
typedef struct IntroAndEndingBhCsVtxV2 {
    s16 x;              /* 0x00: World-space X coordinate */
    s16 y;              /* 0x02: World-space Y coordinate */
    s16 z;              /* 0x04: World-space Z coordinate */
    u16 flag;           /* 0x06: Unused vertex flag */
    s16 s;              /* 0x08: Texture S coordinate */
    s16 t;              /* 0x0A: Texture T coordinate */
    u8 r;               /* 0x0C: Vertex red component */
    u8 g;               /* 0x0D: Vertex green component */
    u8 b;               /* 0x0E: Vertex blue component */
    u8 a;               /* 0x0F: Vertex alpha component */
} IntroAndEndingBhCsVtxV2;

/* Camera-aligned billboard basis vectors stored at gCsData_0250 (0x18 bytes). */
typedef struct IntroAndEndingBhCsBillboardAxesV2 {
    Vec3f right;        /* 0x00: Camera right vector */
    Vec3f up;           /* 0x0C: Camera up vector */
} IntroAndEndingBhCsBillboardAxesV2;

/* 0x14-byte generic flat-effect pool entry in gCsData_0277[20]. */
typedef struct BhCsFlatEffect {
    s16 pos_x;          /* 0x00: Scaled world X coordinate (4x) */
    s16 pos_y;          /* 0x02: Scaled world Y coordinate (4x) */
    s16 pos_z;          /* 0x04: Scaled world Z coordinate (4x) */
    u8 r;               /* 0x06: Red color component */
    u8 g;               /* 0x07: Green color component */
    u8 b;               /* 0x08: Blue color component */
    u8 slot_09;         /* 0x09: Alignment byte */
    s16 size;           /* 0x0A: Quad half-extent scale (0 when slot is free) */
    u8 effect_type;     /* 0x0C: Flat-effect descriptor table index */
    u8 alpha;           /* 0x0D: Current alpha / remaining lifetime */
    u8 frame;           /* 0x0E: Current animation frame index */
    u8 delay;           /* 0x0F: Startup delay ticks before updating/drawing */
    s8 size_step;       /* 0x10: Per-tick signed delta applied to size */
    s8 vel_y;           /* 0x11: Per-tick signed delta applied to pos_y */
    s8 fade_step;       /* 0x12: Per-tick alpha decrement */
    u8 slot_13;         /* 0x13: Trailing alignment byte */
} BhCsFlatEffect;

/* 0x08-byte read-only flat-effect descriptor entry in gCsData_0083. */
typedef struct BhCsFlatEffectDesc {
    s8 frame_count;     /* 0x00: Number of animation frames */
    s8 size_step;       /* 0x01: Default per-tick size delta */
    s8 vel_y;           /* 0x02: Default per-tick Y velocity */
    s8 fade_step;       /* 0x03: Default per-tick alpha decrement */
    s8 render_type;     /* 0x04: BhCsFlatRenderType dispatch selector */
    s8 tex_format;      /* 0x05: BhCsFlatTexFormat (0 = I4, 1 = I8) */
    s8 tex_width;       /* 0x06: Texture width in texels */
    s8 tex_height;      /* 0x07: Texture height in texels */
} BhCsFlatEffectDesc;

/* 0x04-byte read-only default RGBA color entry in gCsData_0084. */
typedef struct BhCsFlatEffectColor {
    u8 r;               /* 0x00: Default red component */
    u8 g;               /* 0x01: Default green component */
    u8 b;               /* 0x02: Default blue component */
    u8 a;               /* 0x03: Default initial alpha */
} BhCsFlatEffectColor;

/* 0x0C-byte special-effect emitter slot entry in gCsData_0259[15]. */
typedef struct IntroAndEndingBhCsEffectSlotV2 {
    u8 type;            /* 0x00: Effect type ID or BH_CS_EFFECT_SLOT_FREE */
    u8 slot_01;         /* 0x01: Alignment byte */
    s16 linked_slot;    /* 0x02: Paired slot index */
    u8 unit_count;      /* 0x04: Number of linked units */
    u8 slot_05;         /* 0x05: Alignment byte */
    s16 head_unit;      /* 0x06: First unit index or BH_CS_UNIT_LIST_EMPTY */
    s16 tail_unit;      /* 0x08: Last unit index or BH_CS_UNIT_LIST_EMPTY */
    s16 aux_unit;       /* 0x0A: Auxiliary unit index */
} IntroAndEndingBhCsEffectSlotV2;

/* 0x16-byte pooled particle unit entry in gCsData_0270[200]. */
typedef struct IntroAndEndingBhCsEffectUnitV2 {
    u8 active;          /* 0x00: Nonzero while unit is allocated */
    u8 data_01[21];     /* 0x01..0x15: Remaining unit payload fields */
} IntroAndEndingBhCsEffectUnitV2;

#endif /* CUTSCENE_INTRO_AND_ENDING_HELPERS_H */
