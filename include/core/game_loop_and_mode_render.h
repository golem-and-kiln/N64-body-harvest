#ifndef CORE_GAME_LOOP_AND_MODE_RENDER_H
#define CORE_GAME_LOOP_AND_MODE_RENDER_H

#include "common.h"
#include "types/bh_structs.h"

/* Physical address mask and sector/prop pool capacities. */
#define BH_PROP_K0_PHYS_MASK          0x1FFFFFFFU
#define BH_PROP_POOL_COUNT            0x96
#define BH_PROP_POOL_INVALID          0xFFU
#define BH_PROP_SECTOR_GRID_DIM       64
#define BH_PROP_SECTOR_GRID_HALF      0x20
#define BH_PROP_SECTOR_EMPTY          0xFFU
#define BH_PROP_SECTOR_CELLS          16
#define BH_PROP_VISIBLE_SECTORS       25
#define BH_PROP_GRID_ROWS             5
#define BH_PROP_GRID_COLS             5

/* World-space sector and sub-cell geometry constants. */
#define BH_PROP_SUBCELL_SHIFT         8
#define BH_PROP_SECTOR_ORIGIN_BIAS    0x880
#define BH_PROP_WORLD_ORIGIN_OFFSET   0x8000
#define BH_PROP_TYPE_BILLBOARD_BASE   0x0E
#define BH_PROP_ROT_MODE_SUBIDX       2
#define BH_PROP_SHADE_FULL            0xFFU
#define BH_PROP_SHADE_DIM             0xC8U
#define BH_PROP_TEX_COORD_SHIFT       11
#define BH_PROP_TEX_COORD_BIAS        0x20

/* Pseudo-random variation and prop animation timing constants. */
#define BH_PROP_LCG_MUL               0x41C64E6DU
#define BH_PROP_LCG_ADD               0x3039U
#define BH_PROP_MESH_SCALE_BASE       0xF0
#define BH_PROP_SWAY_SCALE_BASE       0xE0
#define BH_PROP_TRIG_SCALE            32768.0
#define BH_PROP_SWAY_SPEED            6U
#define BH_PROP_FALL_SPEED            0x7D0U
#define BH_PROP_QUADRANT_BIAS         0x2000
#define BH_PROP_ANIM_MAX_TICKS        0x65U

/* RSP/RDP display list command words emitted for foliage meshes and billboard quads. */
#define BH_PROP_GFX_SP_MTX_MV_MUL          0x01000040U
#define BH_PROP_GFX_SP_MTX_MV_LOAD         0x01020040U
#define BH_PROP_GFX_SP_VTX_4               0x0400103FU
#define BH_PROP_GFX_SP_DL                  0x06000000U
#define BH_PROP_GFX_SP_TRI2                0xB1000204U
#define BH_PROP_GFX_SP_TRI2_INDICES        0x00020406U
#define BH_PROP_GFX_SP_CLEAR_GEOM          0xB6000000U
#define BH_PROP_GFX_SP_SET_GEOM            0xB7000000U
#define BH_PROP_GFX_DP_SET_RENDERMODE      0xB900031DU
#define BH_PROP_GFX_DP_OTHERMODE_H_PERSP   0xBA000C02U
#define BH_PROP_GFX_DP_OTHERMODE_H_ZSRC    0xBA000E02U
#define BH_PROP_GFX_DP_OTHERMODE_H_ALPHA   0xBA001001U
#define BH_PROP_GFX_SP_TEXTURE_ON_MIP      0xBB002801U
#define BH_PROP_GFX_SP_TEXTURE_OFF         0xBB000000U
#define BH_PROP_GFX_DP_LOAD_SYNC           0xE6000000U
#define BH_PROP_GFX_DP_PIPE_SYNC           0xE7000000U
#define BH_PROP_GFX_DP_SET_TILE_SIZE       0xF2000000U
#define BH_PROP_GFX_DP_LOAD_BLOCK          0xF3000000U
#define BH_PROP_GFX_DP_SET_TIMG_CI8        0xFD10001FU
#define BH_PROP_GFX_DP_SET_COMBINE_HI      0xFCFFFFFFU
#define BH_PROP_GFX_DP_SET_COMBINE_LO      0xFFFE7838U
#define BH_PROP_GFX_DP_SET_COMBINE_CUT_HI  0xFC26A024U
#define BH_PROP_GFX_DP_SET_COMBINE_CUT_LO  0x1FFC93F9U
#define BH_PROP_GFX_DP_SET_COMBINE_SOL_HI  0xFC127FFFU
#define BH_PROP_GFX_DP_SET_COMBINE_SOL_LO  0xFFFFF238U

#define BH_PROP_GFX_GEOM_SHADE             0x00020000U
#define BH_PROP_GFX_GEOM_MESH_RESET        0x00003000U
#define BH_PROP_GFX_GEOM_END_FLAGS         0x00022000U
#define BH_PROP_GFX_RM_MESH                0xC8112078U
#define BH_PROP_GFX_RM_BILLBOARD           0xC8113078U
#define BH_PROP_GFX_ZSRC_PRIM              0x00008000U
#define BH_PROP_GFX_TEX_PERSP_ON           0x00002000U
#define BH_PROP_GFX_ALPHA_COMP_EN          0x00010000U
#define BH_PROP_GFX_TEX_SCALE_HALF         0x80008000U
#define BH_PROP_GFX_LOAD_CUTOUT_T0         0x0755C000U
#define BH_PROP_GFX_LOAD_SOLID_T0          0x073FF000U

/* Mipmap tile setup words for billboard quads. */
#define BH_PROP_GFX_TILE_LOAD_CMD          0xF5100000U
#define BH_PROP_GFX_TILE_LOAD_DESC         0x07014050U
#define BH_PROP_GFX_TILE_MIP0_CMD          0xF5101000U
#define BH_PROP_GFX_TILE_MIP0_DESC         0x00014050U
#define BH_PROP_GFX_TILE_MIP0_SIZE         0x0007C07CU
#define BH_PROP_GFX_TILE_MIP1_CMD          0xF5100900U
#define BH_PROP_GFX_TILE_MIP1_DESC         0x01010441U
#define BH_PROP_GFX_TILE_MIP1_SIZE         0x0103C03CU
#define BH_PROP_GFX_TILE_MIP2_CMD          0xF5100540U
#define BH_PROP_GFX_TILE_MIP2_DESC         0x0200C832U
#define BH_PROP_GFX_TILE_MIP2_SIZE         0x0201C01CU
#define BH_PROP_GFX_TILE_MIP3_CMD          0xF5100350U
#define BH_PROP_GFX_TILE_MIP3_DESC         0x03008C23U
#define BH_PROP_GFX_TILE_MIP3_SIZE         0x0300C00CU
#define BH_PROP_GFX_TILE_MIP4_CMD          0xF5100354U
#define BH_PROP_GFX_TILE_MIP4_DESC         0x04005014U
#define BH_PROP_GFX_TILE_MIP4_SIZE         0x04004004U
#define BH_PROP_GFX_TILE_MIP5_CMD          0xF5100356U
#define BH_PROP_GFX_TILE_MIP5_DESC         0x05001405U
#define BH_PROP_GFX_TILE_MIP5_SIZE         0x05000000U

/* Prop animation kinds dispatched from the active 8-slot animation table. */
typedef enum BhPropAnimKind {
    BH_PROP_ANIM_SWAY = 2,
    BH_PROP_ANIM_FALL = 3
} BhPropAnimKind;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhPropGfxCmd {
    u32 w0;                     /* 0x00: Upper command word */
    u32 w1;                     /* 0x04: Lower command word */
} BhPropGfxCmd;

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhPropAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhPropAddrConv;

/* Function-pointer bridge for binary libultra routines whose bh_sdk.h signatures differ. */
typedef union BhPropSdkBridge {
    void (*sdk_ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
    void (*rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
} BhPropSdkBridge;

/* 16-byte N64 vertex record used for billboard prop quads. */
typedef struct BhPropVtx {
    s16 x;                      /* 0x00: Local/world X */
    s16 y;                      /* 0x02: Local/world Y */
    s16 z;                      /* 0x04: Local/world Z */
    s16 flag;                   /* 0x06: Vertex flag (0) */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Vertex red shade */
    u8 g;                       /* 0x0D: Vertex green shade */
    u8 b;                       /* 0x0E: Vertex blue shade */
    u8 a;                       /* 0x0F: Vertex alpha */
} BhPropVtx;

/* 64-byte N64 fixed-point matrix view exposing integer translation words at 0x18 and 0x1C. */
typedef struct BhPropMtx {
    u8 data_00[0x18];           /* 0x00..0x17: Leading rotation/scale integer words */
    u32 trans_xy;               /* 0x18: Integer translation X/Y word (slot offset 0x28) */
    u32 trans_zw;               /* 0x1C: Integer translation Z/W word (slot offset 0x2C) */
    u8 data_20[0x20];           /* 0x20..0x3F: Fractional matrix words */
} BhPropMtx;

/* Shared 0x40-byte render payload within each prop pool entry. */
typedef union BhPropRenderData {
    BhPropMtx mtx;              /* Model transform matrix for 3D mesh props */
    BhPropVtx vtx[4];           /* Quad vertices for billboard props */
} BhPropRenderData;

/* 0x50-byte prop pool slot stored in the 150-entry array at gArenaWork_0851. */
typedef struct BhPropSlot {
    s8 type_id;                 /* 0x00: Prop type ID (1..13 = mesh, 14..15 = billboard) */
    s8 cell_idx;                /* 0x01: 4x4 sub-cell index within sector (0..15) */
    s8 sector_slot;             /* 0x02: Active 5x5 sector slot (0..24), or -1 if unused */
    s8 sub_idx;                 /* 0x03: Sub-prop nibble index within cell (0..3) */
    s16 pos_x;                  /* 0x04: World X coordinate */
    s16 pos_z;                  /* 0x06: World Z coordinate */
    u32 gfx_addr;               /* 0x08: Segment display list (mesh) or texture (billboard) */
    u32 slot_0C;                /* 0x0C: Unused prop header word */
    BhPropRenderData render;    /* 0x10..0x4F: Matrix or 4-vertex billboard quad */
} BhPropSlot;

/* 10-byte active prop animation slot in the 8-entry table at gArenaWork_0212. */
typedef struct BhPropAnimSlot {
    u16 prop_idx;               /* 0x00: Target slot index in gArenaWork_0851 */
    u16 timer;                  /* 0x02: Elapsed animation ticks */
    s16 angle;                  /* 0x04: Sway axis angle or fall heading */
    s16 duration;               /* 0x06: Maximum angular progression limit */
    u16 anim_kind;              /* 0x08: BhPropAnimKind (2 = sway, 3 = fall) */
} BhPropAnimSlot;

/* 12-byte era billboard prop definition in the [5][2] table at gGameData_0028. */
typedef struct BhPropBillboardDef {
    u32 tex_addr;               /* 0x00: Segment texture image address */
    s16 height;                 /* 0x04: Vertical height above ground */
    s16 tex_s_shift;            /* 0x06: Width exponent for S texture coordinate */
    s16 tex_t_shift;            /* 0x08: Height exponent for T texture coordinate */
    s16 alpha_cutout;           /* 0x0A: Nonzero uses alpha-cutout combine/tmem mode */
} BhPropBillboardDef;

/* 4-byte billboard endpoint offset pair in gGameData_0341 and gGameData_0342. */
typedef struct BhPropSpanPair {
    s16 start;                  /* 0x00: First endpoint offset */
    s16 end;                    /* 0x02: Second endpoint offset */
} BhPropSpanPair;

/* 8-byte cardinal fall direction vector in gGameData_0335 / gGameData_0035. */
typedef struct BhPropFallDir {
    s32 dx;                     /* 0x00: X fall direction component */
    s32 dz;                     /* 0x04: Z fall direction component */
} BhPropFallDir;

#endif /* CORE_GAME_LOOP_AND_MODE_RENDER_H */
