#ifndef CUTSCENE_CAMERA_PATHS_HANDLERS_H
#define CUTSCENE_CAMERA_PATHS_HANDLERS_H

#include "common.h"
#include "types/bh_structs.h"

/* Linked-list sentinel values terminating effect unit chains in gCsData_0270. */
typedef enum BhCsEffectUnitSentinel {
    BH_CS_UNIT_END_A = -5,
    BH_CS_UNIT_END_B = -6
} BhCsEffectUnitSentinel;

/* Effect pool, texture stride, and vertex coordinate constants. */
#define BH_CS_EFFECT_INDEX_MASK         0xFF
#define BH_CS_EFFECT_SLOT_TRAIL         14
#define BH_CS_EFFECT_VTX_PER_QUAD       4U
#define BH_CS_TEX_SIZE_32               0x20U
#define BH_CS_TEX_SIZE_16               0x10U
#define BH_CS_TEX_STRIDE_SHIFT_32       9U
#define BH_CS_TEX_STRIDE_SHIFT_16       7U
#define BH_CS_ALPHA_OPAQUE              0xFFU
#define BH_CS_K0_PHYS_MASK              0x1FFFFFFFU
#define BH_CS_VTX_TEX_FULL              0x800
#define BH_CS_VTX_TEX_HALF              0x400

/* Trail projection origin and scale constants used by Cs_Task_194. */
#define BH_CS_TRAIL_SCALE_FOUR          4.0f
#define BH_CS_TRAIL_ORIGIN_X            100.0f
#define BH_CS_TRAIL_ORIGIN_Y            75.0f
#define BH_CS_TRAIL_ORIGIN_Z            700.0f

/* N64 F3DEX display-list opcodes and parameter words for effect sprite quads. */
#define BH_CS_GFX_PIPE_SYNC             0xE7000000U
#define BH_CS_GFX_LOAD_SYNC             0xE6000000U
#define BH_CS_GFX_SET_COMBINE_MOD_HI    0xFCFF99FFU
#define BH_CS_GFX_SET_COMBINE_MOD_LO    0xFF327F3FU
#define BH_CS_GFX_SET_COMBINE_SOLID_HI  0xFCFFFFFFU
#define BH_CS_GFX_SET_COMBINE_SOLID_LO  0xFFFE793CU
#define BH_CS_GFX_SETTIMG_I4            0xFD900000U
#define BH_CS_GFX_SETTILE_LOAD_I4       0xF5900000U
#define BH_CS_GFX_SETTILE_LOAD_W1       0x07080200U
#define BH_CS_GFX_LOADBLOCK             0xF3000000U
#define BH_CS_GFX_LOADBLOCK_32X32_W1    0x070FF400U
#define BH_CS_GFX_LOADBLOCK_16X16_W1    0x0703F800U
#define BH_CS_GFX_SETTILE_DRAW_32X32    0xF5800400U
#define BH_CS_GFX_SETTILE_DRAW_16X16    0xF5800200U
#define BH_CS_GFX_SETTILE_DRAW_W1       0x00080200U
#define BH_CS_GFX_SETTILESIZE           0xF2000000U
#define BH_CS_GFX_SETTILESIZE_32X32_W1  0x0007C07CU
#define BH_CS_GFX_SETTILESIZE_16X16_W1  0x0003C03CU
#define BH_CS_GFX_VTX_QUAD              0x0400103FU
#define BH_CS_GFX_TRI2_HEAD_QUAD        0xB1000206U
#define BH_CS_GFX_TRI2_TRAIL_QUAD       0xB1000406U
#define BH_CS_GFX_TRI2_INDICES          0x00060204U

/* Union converting between 32-bit guest addresses and pointers without casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 8-byte RSP/RDP display-list command record. */
typedef struct CameraPathsHandlersBhCsGfxCmd {
    u32 w0;                 /* 0x00: Primary command word */
    u32 w1;                 /* 0x04: Secondary parameter or physical address */
} CameraPathsHandlersBhCsGfxCmd;

/* 16-byte N64 RSP textured/colored vertex entry. */
typedef struct CameraPathsHandlersBhCsVtx {
    s16 x;                  /* 0x00: World-space X coordinate */
    s16 y;                  /* 0x02: World-space Y coordinate */
    s16 z;                  /* 0x04: World-space Z coordinate */
    u16 flag;               /* 0x06: Unused vertex flag */
    s16 s;                  /* 0x08: Texture S coordinate */
    s16 t;                  /* 0x0A: Texture T coordinate */
    u8 r;                   /* 0x0C: Vertex red component */
    u8 g;                   /* 0x0D: Vertex green component */
    u8 b;                   /* 0x0E: Vertex blue component */
    u8 a;                   /* 0x0F: Vertex alpha component */
} CameraPathsHandlersBhCsVtx;

/* Camera-aligned billboard basis vectors stored at gCsData_0250 (0x18 bytes). */
typedef struct BhCsBillboardAxes {
    Vec3f right;            /* 0x00: Camera right vector */
    Vec3f up;               /* 0x0C: Camera up vector */
} BhCsBillboardAxes;

/* 12-byte special-effect slot header in the table at gCsData_0259. */
typedef struct CameraPathsHandlersBhCsEffectSlot {
    u8 type;                /* 0x00: Effect type ID (0xFA when free) */
    u8 slot_01[3];          /* 0x01: Auxiliary effect configuration bytes */
    u8 unit_count;          /* 0x04: Active linked unit count */
    u8 slot_05;             /* 0x05: Alignment/state byte */
    s16 head_unit;          /* 0x06: First unit index in gCsData_0270 */
    s16 tail_unit;          /* 0x08: Last unit index in gCsData_0270 */
    u8 slot_0a[2];          /* 0x0A: Trailing slot bytes */
} CameraPathsHandlersBhCsEffectSlot;

/* 22-byte pooled effect unit record in gCsData_0270. */
typedef struct CameraPathsHandlersBhCsEffectUnit {
    s16 active;             /* 0x00: Nonzero while unit is allocated */
    s16 size;               /* 0x02: Quad or sprite scale parameter */
    s16 next_unit;          /* 0x04: Next linked unit index (-5/-6 terminates) */
    s16 prev_unit;          /* 0x06: Previous linked unit index */
    s16 pos_x;              /* 0x08: World X coordinate */
    s16 pos_y;              /* 0x0A: World Y coordinate */
    s16 pos_z;              /* 0x0C: World Z coordinate */
    u8 r;                   /* 0x0E: Red color component */
    u8 g;                   /* 0x0F: Green color component */
    u8 b;                   /* 0x10: Blue color component */
    u8 a;                   /* 0x11: Alpha / radial offset component */
    u8 width_a;             /* 0x12: Trail quad A width / animation frame index */
    u8 height_a;            /* 0x13: Trail quad A height / lifetime */
    u8 width_b;             /* 0x14: Trail quad B width */
    u8 height_b;            /* 0x15: Trail quad B height */
} CameraPathsHandlersBhCsEffectUnit;

/* 22-byte primary head unit layout carrying split top/bottom RGB colors in Cs_Task_191. */
typedef struct BhCsEffectHeadUnit {
    s16 active;             /* 0x00: Nonzero while unit is allocated */
    s16 size;               /* 0x02: Quad half-extent scale */
    s16 next_unit;          /* 0x04: Index of companion BhCsEffectMetaUnit */
    s16 prev_unit;          /* 0x06: Previous linked unit index */
    s16 pos_x;              /* 0x08: World X coordinate */
    s16 pos_y;              /* 0x0A: World Y coordinate */
    s16 pos_z;              /* 0x0C: World Z coordinate */
    u8 top_r;               /* 0x0E: Upper vertex red component */
    u8 top_g;               /* 0x0F: Upper vertex green component */
    u8 top_b;               /* 0x10: Upper vertex blue component */
    u8 bottom_r;            /* 0x11: Lower vertex red component */
    u8 bottom_g;            /* 0x12: Lower vertex green component */
    u8 bottom_b;            /* 0x13: Lower vertex blue component */
    u8 slot_14[2];          /* 0x14: Trailing unit bytes */
} BhCsEffectHeadUnit;

/* 22-byte companion metadata unit carrying texture index and corner offsets in Cs_Task_191. */
typedef struct BhCsEffectMetaUnit {
    s16 active;             /* 0x00: Nonzero while unit is allocated */
    s16 size;               /* 0x02: Size parameter */
    s16 next_unit;          /* 0x04: First trail unit index (-5/-6 terminates) */
    s16 prev_unit;          /* 0x06: Previous linked unit index */
    s16 slot_08;            /* 0x08: Unused coordinate slot */
    s16 slot_0a;            /* 0x0A: Unused coordinate slot */
    u8 tex_index;           /* 0x0C: Texture index in gRspSegment_0022 (512B stride) */
    s8 offset_x0;           /* 0x0D: Signed X offset for vertex 0 */
    s8 offset_x1;           /* 0x0E: Signed X offset for vertex 1 */
    s8 offset_y0;           /* 0x0F: Signed Y offset for vertex 0 */
    s8 offset_y1;           /* 0x10: Signed Y offset for vertex 1 */
    u8 slot_11[5];          /* 0x11: Remaining trailing bytes */
} BhCsEffectMetaUnit;

#endif /* CUTSCENE_CAMERA_PATHS_HANDLERS_H */
