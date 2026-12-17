#ifndef FRONTEND_FRONTEND_RENDER_OPS_H
#define FRONTEND_FRONTEND_RENDER_OPS_H

#include "common.h"

/* Pool capacities and list sentinel indices for frontend particle effects. */
#define BH_FE_RENDER_EMITTER_COUNT        150
#define BH_FE_RENDER_MARKER_COUNT         50
#define BH_FE_RENDER_EMITTER_NONE         0xFB
#define BH_FE_RENDER_EMITTER_FREE         0xFAU
#define BH_FE_RENDER_SPARK_SLOT_ID        0x92U
#define BH_FE_RENDER_ALLOC_FAILED         (-3)
#define BH_FE_RENDER_NODE_END_A           (-5)
#define BH_FE_RENDER_NODE_END_B           (-6)

/* Ribbon/trail jitter, pulse animation, and fade ramp constants. */
#define BH_FE_RENDER_TRAIL_SPREAD_BASE    0x14
#define BH_FE_RENDER_TRAIL_VARIANTS       4
#define BH_FE_RENDER_TINT_MODULO          6
#define BH_FE_RENDER_TINT_GREEN           1
#define BH_FE_RENDER_TINT_BLUE            2
#define BH_FE_RENDER_TINT_DIM_CHANNEL     0xC8U
#define BH_FE_RENDER_TINT_FULL_CHANNEL    0xFFU
#define BH_FE_RENDER_PULSE_MAX_INDEX      10
#define BH_FE_RENDER_FADE_STEP            5U
#define BH_FE_RENDER_FADE_MIN_DEC         6U
#define BH_FE_RENDER_SPARK_DEFAULT_PARAM  0xF

/* Vertex texture coordinate, alpha, and line/trail mode constants. */
#define BH_FE_RENDER_UV_SHIFT             6
#define BH_FE_RENDER_TEX_TILE_UNIT        0x0800
#define BH_FE_RENDER_ALPHA_OPAQUE         0xFFU
#define BH_FE_RENDER_ALPHA_TRAIL_TAIL     0x32U
#define BH_FE_RENDER_ALPHA_SPARK_TAIL     0x19U
#define BH_FE_RENDER_TRAIL_TEX_STRIDE     9U
#define BH_FE_RENDER_PHYS_ADDR_MASK       0x1FFFFFFFU
#define BH_FE_RENDER_VTX_QUAD_BYTES       0x40U
#define BH_FE_RENDER_VTX_LINE_BYTES       0x20U

/* F3DEX RSP/RDP display list command words used by frontend particle rendering. */
#define BH_FE_RENDER_GFX_VTX_4            0x0400103FU
#define BH_FE_RENDER_GFX_VTX_2            0x0400081FU
#define BH_FE_RENDER_GFX_TRI2             0xB1000206U
#define BH_FE_RENDER_GFX_TRI2_RIBBON      0x00040602U
#define BH_FE_RENDER_GFX_TRI2_QUAD        0x00060204U
#define BH_FE_RENDER_GFX_LINE3D           0xB5000000U
#define BH_FE_RENDER_GFX_LINE_THIN        0x00000201U
#define BH_FE_RENDER_GFX_LINE_WIDE        0x00000205U
#define BH_FE_RENDER_GFX_RDPPIPESYNC      0xE7000000U
#define BH_FE_RENDER_GFX_RDPLOADSYNC      0xE6000000U
#define BH_FE_RENDER_GFX_LOADBLOCK        0xF3000000U
#define BH_FE_RENDER_GFX_LOADBLOCK_32X32  0x070FF400U
#define BH_FE_RENDER_GFX_SETTIMG_IA8      0xFD900000U
#define BH_FE_RENDER_GFX_SETTILE_LOAD_IA8 0xF5900000U
#define BH_FE_RENDER_GFX_SETTILE_LOAD_CFG 0x07080200U
#define BH_FE_RENDER_GFX_SETTILE_DRAW_IA8 0xF5800400U
#define BH_FE_RENDER_GFX_SETTILE_DRAW_CFG 0x00080200U
#define BH_FE_RENDER_GFX_SETTILESIZE      0xF2000000U
#define BH_FE_RENDER_GFX_TILESIZE_32X32   0x0007C07CU
#define BH_FE_RENDER_GFX_SETCOMBINE_TRAIL 0xFC6218C4U
#define BH_FE_RENDER_GFX_SETCOMBINE_LO    0xFF33FFFFU
#define BH_FE_RENDER_GFX_CLEAR_GEOM       0xB6000000U
#define BH_FE_RENDER_GFX_CLEAR_GEOM_BITS  0x00032000U
#define BH_FE_RENDER_GFX_SET_GEOM         0xB7000000U
#define BH_FE_RENDER_GFX_GEOM_ZBUFFER     0x00000001U
#define BH_FE_RENDER_GFX_TEXTURE          0xBB000001U
#define BH_FE_RENDER_GFX_TEXTURE_SCALE    0x80008000U
#define BH_FE_RENDER_GFX_OTHER_H_INIT     0xBA001402U
#define BH_FE_RENDER_GFX_OTHER_H_FILT     0xBA000C02U
#define BH_FE_RENDER_GFX_OTHER_H_BILERP   0x00002000U
#define BH_FE_RENDER_GFX_OTHER_H_TC       0xBA000602U
#define BH_FE_RENDER_GFX_OTHER_H_CYC      0xBA001301U
#define BH_FE_RENDER_GFX_OTHER_H_CYC_BITS 0x00080000U
#define BH_FE_RENDER_GFX_OTHER_H_TLUT     0xBA000E02U
#define BH_FE_RENDER_GFX_OTHER_L_MODE     0xB900031DU
#define BH_FE_RENDER_GFX_RENDERMODE_XLU   0x005049D8U

/* Emitter slot dispatch kinds stored in BhFeRenderEmitterSlot.kind. */
typedef enum BhFeRenderEmitterKind {
    BH_FE_FX_KIND_0       = 0,
    BH_FE_FX_KIND_1       = 1,
    BH_FE_FX_KIND_2       = 2,
    BH_FE_FX_KIND_3       = 3,
    BH_FE_FX_KIND_4       = 4,
    BH_FE_FX_KIND_5       = 5,
    BH_FE_FX_KIND_6       = 6,
    BH_FE_FX_KIND_7       = 7,
    BH_FE_FX_KIND_RIBBON  = 9,
    BH_FE_FX_KIND_SPARKS  = 10
} BhFeRenderEmitterKind;

/* Union for cast-free conversion between 32-bit guest/segment addresses and host pointers. */
typedef union BhFeRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeRenderAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeRenderGfxCmd {
    u32 word0;
    u32 word1;
} BhFeRenderGfxCmd;

/* 16-byte RSP vertex buffer entry (N64 Vtx_t layout). */
typedef struct BhFeRenderVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhFeRenderVtx;

/* RGB color triplet referenced by gFeData_0268 during quad emission. */
typedef struct BhFeRenderRgb {
    u8 r;
    u8 g;
    u8 b;
} BhFeRenderRgb;

/* Camera-aligned right/up basis vectors stored at gFeData_0256 (24 bytes). */
typedef struct BhFeRenderBillboardAxes {
    f32 right_x;
    f32 right_y;
    f32 right_z;
    f32 up_x;
    f32 up_y;
    f32 up_z;
} BhFeRenderBillboardAxes;

/* Emitter/effect slot descriptor in the 150-entry table at gFeData_0272 (12 bytes). */
typedef struct BhFeRenderEmitterSlot {
    u8 kind;        /* 0x00: Effect kind (BhFeRenderEmitterKind; 0xFA = free). */
    u8 slot_01;     /* 0x01: Alignment byte. */
    s16 param_02;   /* 0x02: Per-emitter configuration value. */
    u8 node_count;  /* 0x04: Active linked particle node count. */
    u8 slot_05;     /* 0x05: Alignment byte. */
    s16 head_node;  /* 0x06: Index of head particle node (-5/-6 = empty). */
    s16 tail_node;  /* 0x08: Index of tail particle node. */
    s16 slot_0A;    /* 0x0A: Trailing slot field. */
} BhFeRenderEmitterSlot;

/* RGB + mode byte view of particle node bytes 0x0E..0x11. */
typedef struct BhFeRenderParticleColor {
    u8 r;
    u8 g;
    u8 b;
    u8 mode_11;
} BhFeRenderParticleColor;

/* Shared view of particle node bytes 0x0E..0x11 (RGB color or ribbon delay countdown). */
typedef union BhFeRenderParticleAttr {
    BhFeRenderParticleColor color;
    s16 delay;
} BhFeRenderParticleAttr;

/* Linked particle/ribbon node in the 450-entry pool at gFeData_0284 (28 bytes). */
typedef struct BhFeRenderParticleNode {
    u8 active;                  /* 0x00: Allocation flag (non-zero when active). */
    u8 slot_01;                 /* 0x01: Alignment byte. */
    s16 param_02;               /* 0x02: Node type/parameter (0x0F for sparks). */
    s16 next;                   /* 0x04: Next node index (-5/-6 = end of list). */
    s16 prev;                   /* 0x06: Previous node index. */
    s16 x;                      /* 0x08: World/screen X position. */
    s16 y;                      /* 0x0A: World/screen Y position. */
    s16 z;                      /* 0x0C: World/screen Z position. */
    BhFeRenderParticleAttr attr;/* 0x0E: RGB color bytes or ribbon delay countdown. */
    s16 vx;                     /* 0x12: X velocity per frame. */
    s16 vy;                     /* 0x14: Y velocity per frame. */
    s16 vz;                     /* 0x16: Z velocity per frame. */
    u8 life;                    /* 0x18: Remaining lifetime ticks. */
    u8 slot_19;                 /* 0x19: Trailing byte. */
    u8 slot_1A;                 /* 0x1A: Trailing byte. */
    u8 slot_1B;                 /* 0x1B: Trailing byte. */
} BhFeRenderParticleNode;

/* Overlay marker entry in the 50-entry table at gFeData_0290 (20 bytes). */
typedef struct BhFeRenderMarker {
    s16 x;              /* 0x00: Marker X coordinate. */
    s16 y;              /* 0x02: Marker Y coordinate. */
    s16 z;              /* 0x04: Marker Z coordinate. */
    u16 slot_06;        /* 0x06: Unidentified halfword field. */
    u16 slot_08;        /* 0x08: Unidentified halfword field. */
    u16 active_timer;   /* 0x0A: Remaining active ticks (0 = inactive). */
    u8 kind;            /* 0x0C: Marker type identifier. */
    u8 slot_0D;         /* 0x0D: Unidentified byte field. */
    u8 slot_0E;         /* 0x0E: Unidentified byte field. */
    u8 slot_0F;         /* 0x0F: Status/flag byte. */
    u8 r;               /* 0x10: Red color channel. */
    u8 g;               /* 0x11: Green color channel. */
    u8 b;               /* 0x12: Blue color channel. */
    u8 slot_13;         /* 0x13: Trailing byte. */
} BhFeRenderMarker;

#endif /* FRONTEND_FRONTEND_RENDER_OPS_H */
