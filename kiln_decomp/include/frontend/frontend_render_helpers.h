#ifndef FRONTEND_FRONTEND_RENDER_HELPERS_H
#define FRONTEND_FRONTEND_RENDER_HELPERS_H

#include "common.h"

/* Particle / effect pool capacities and sentinel indices */
#define BH_FE_FX_GROUP_MAX              0x96
#define BH_FE_FX_GROUP_INVALID          0xFBU
#define BH_FE_FX_NODE_NONE              (-3)
#define BH_FE_FX_LIST_END_NEXT          (-5)
#define BH_FE_FX_LIST_EMPTY             (-6)

/* Effect group type identifiers passed to Fe_Task_132 */
#define BH_FE_FX_TYPE_BURST             6
#define BH_FE_FX_TYPE_TRAIL             7
#define BH_FE_FX_TYPE_BEAM              9

/* Burst emitter limits, color bias, and simulation constants */
#define BH_FE_FX_BURST_SPAWN_MAX        0x96U
#define BH_FE_FX_BURST_SPAWN_CLAMP      0x97U
#define BH_FE_FX_ENV_COLOR_BIAS         0x78
#define BH_FE_FX_GRAVITY_MIN_VY         (-50)
#define BH_FE_FX_GRAVITY_CLAMP_VY       (-49)
#define BH_FE_FX_LOW_ALTITUDE_LIMIT     (-499)
#define BH_FE_FX_COLOR_MAX_DIV          255.0
#define BH_FE_FX_SIGN_FLIP_MOD          21
#define BH_FE_FX_SIGN_FLIP_THRESH       10
#define BH_FE_FX_PAUSE_SPAWN_MOD        8
#define BH_FE_FX_BURST_MIN_COUNT        2
#define BH_FE_FX_BURST_RAND_MOD         3

/* Trail particle constants */
#define BH_FE_FX_TRAIL_MIN_ALPHA        0x0B
#define BH_FE_FX_TRAIL_INIT_ALPHA       0x8CU
#define BH_FE_FX_TRAIL_SCALE_BASE       28
#define BH_FE_FX_TRAIL_SCALE_MOD        28
#define BH_FE_FX_TRAIL_VEL_MOD          4
#define BH_FE_FX_TRAIL_VEL_BIAS         2
#define BH_FE_FX_TRAIL_FADE_BASE        5U
#define BH_FE_FX_TRAIL_FADE_MOD         5
#define BH_FE_FX_TRAIL_GROW_SLOW_BASE   3
#define BH_FE_FX_TRAIL_GROW_SLOW_MOD    3
#define BH_FE_FX_TRAIL_GROW_FAST_BASE   5
#define BH_FE_FX_TRAIL_GROW_FAST_MOD    5

/* Beam segmentation constants */
#define BH_FE_FX_BEAM_STEP_SCALE        100.0f
#define BH_FE_FX_BEAM_MIN_STEPS         2
#define BH_FE_FX_BEAM_MAX_STEPS         15
#define BH_FE_FX_BEAM_STEP_LIMIT        16

/* Texture and geometry RSP/RDP command words */
#define BH_FE_PHYS_ADDR_MASK            0x1FFFFFFFU
#define BH_FE_FX_TEX_DIM_32             0x20U
#define BH_FE_FX_VTX_TC_800             0x0800
#define BH_FE_FX_VTX_TC_400             0x0400

#define BH_FE_GFX_RDPPIPESYNC           0xE7000000U
#define BH_FE_GFX_RDPLOADSYNC           0xE6000000U
#define BH_FE_GFX_SETCOMBINE_QUAD       0xFC6218C4U
#define BH_FE_GFX_SETCOMBINE_QUAD_LO    0xFF33FFFFU
#define BH_FE_GFX_SETCOMBINE_BILLBOARD  0xFC30B261U
#define BH_FE_GFX_SETCOMBINE_BILLBOARD_LO 0x5566FF7FU
#define BH_FE_GFX_SETTIMG_QUAD          0xFD900000U
#define BH_FE_GFX_SETTIMG_BILLBOARD     0xFD700000U
#define BH_FE_GFX_SETTILE_LOAD_QUAD     0xF5900000U
#define BH_FE_GFX_SETTILE_LOAD_BILLBOARD 0xF5700000U
#define BH_FE_GFX_SETTILE_LOAD_PARAM    0x07080200U
#define BH_FE_GFX_LOADBLOCK             0xF3000000U
#define BH_FE_GFX_LOADBLOCK_QUAD        0x070FF400U
#define BH_FE_GFX_LOADBLOCK_BILLBOARD   0x0707F400U
#define BH_FE_GFX_SETTILE_DRAW_QUAD     0xF5800400U
#define BH_FE_GFX_SETTILE_DRAW_BILLBOARD 0xF5680400U
#define BH_FE_GFX_SETTILE_DRAW_PARAM    0x00080200U
#define BH_FE_GFX_SETTILESIZE           0xF2000000U
#define BH_FE_GFX_TILESIZE_32X32        0x0007C07CU
#define BH_FE_GFX_TILESIZE_16X16        0x0003C03CU
#define BH_FE_GFX_SETPRIMCOLOR          0xFA000000U
#define BH_FE_GFX_SETENVCOLOR           0xFB000000U
#define BH_FE_GFX_SP_VTX_4              0x0400103FU
#define BH_FE_GFX_SP_2TRIS_A            0xB1000204U
#define BH_FE_GFX_SP_2TRIS_A_LO         0x00000406U
#define BH_FE_GFX_SP_2TRIS_B            0xB1000206U
#define BH_FE_GFX_SP_2TRIS_B_LO         0x00060204U
#define BH_FE_GFX_SETOTHERMODE_H        0xBA001402U
#define BH_FE_GFX_SETOTHERMODE_H_LO     0x00100000U
#define BH_FE_GFX_SETGEOMETRYMODE       0xB7000000U
#define BH_FE_GFX_GEOM_MODE_LO          0x00010000U

/* Union for cast-free conversion between 32-bit guest/segment addresses and host pointers. */
typedef union BhFeAddrConv {
    void *ptr;
    uintptr_t addr;
} BhFeAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct FrontendRenderHelpersBhFeGfxCmd {
    u32 word0;
    u32 word1;
} FrontendRenderHelpersBhFeGfxCmd;

/* 16-byte N64 RSP vertex record. */
typedef struct BhFeVtx {
    s16 x;      /* 0x00: X coordinate */
    s16 y;      /* 0x02: Y coordinate */
    s16 z;      /* 0x04: Z coordinate */
    u16 flag;   /* 0x06: Vertex flag */
    s16 s;      /* 0x08: Texture S coordinate */
    s16 t;      /* 0x0A: Texture T coordinate */
    u8 r;       /* 0x0C: Vertex red / normal X */
    u8 g;       /* 0x0D: Vertex green / normal Y */
    u8 b;       /* 0x0E: Vertex blue / normal Z */
    u8 a;       /* 0x0F: Vertex alpha */
} BhFeVtx;

/* 3-byte RGB palette entry in gFeData_0106. */
typedef struct BhFeRgbColor {
    u8 r;
    u8 g;
    u8 b;
} BhFeRgbColor;

/* Pair of 3D billboard basis vectors stored at gFeData_0256..gFeData_0261. */
typedef struct BhFeBillboardBasis {
    f32 ax;     /* 0x00: First corner X offset */
    f32 ay;     /* 0x04: First corner Y offset */
    f32 az;     /* 0x08: First corner Z offset */
    f32 bx;     /* 0x0C: Second corner X offset */
    f32 by;     /* 0x10: Second corner Y offset */
    f32 bz;     /* 0x14: Second corner Z offset */
} BhFeBillboardBasis;

/* Effect group descriptor (0x0C bytes) in the gFeData_0272 table. */
typedef struct BhFeFxGroup {
    u8 type;        /* 0x00: Group effect type (0xFA = free) */
    u8 state_01;    /* 0x01: Allocation/state flag */
    u16 slot_02;    /* 0x02: Reserved halfword */
    u8 node_count;  /* 0x04: Active linked node count */
    u8 slot_05;     /* 0x05: Alignment byte */
    s16 head_node;  /* 0x06: Index of first node (-6 = empty) */
    s16 tail_node;  /* 0x08: Index of last node (-6 = empty) */
    s16 slot_0A;    /* 0x0A: Trailing halfword */
} BhFeFxGroup;

/* Payload for individual simulated/rendered particle nodes. */
typedef struct BhFeFxParticleData {
    s16 x;          /* 0x08: X position */
    s16 y;          /* 0x0A: Y position */
    s16 z;          /* 0x0C: Z position */
    u8 r;           /* 0x0E: Red color */
    u8 g;           /* 0x0F: Green color */
    u8 b;           /* 0x10: Blue color */
    u8 alpha;       /* 0x11: Alpha / fade value */
    s8 vx;          /* 0x12: X velocity */
    s8 vy;          /* 0x13: Y velocity */
    s8 vz;          /* 0x14: Z velocity */
    u8 style_15;    /* 0x15: Growth/fade rate selector */
    u8 tail_16[6];  /* 0x16: Remaining node bytes */
} BhFeFxParticleData;

/* Payload for ground-quad nodes rendered by Fe_Task_168. */
typedef struct BhFeFxQuadData {
    s16 x;          /* 0x08: Center X */
    s16 y;          /* 0x0A: Center Y */
    s16 z;          /* 0x0C: Center Z */
    u8 r;           /* 0x0E: Red color */
    u8 g;           /* 0x0F: Green color */
    u8 b;           /* 0x10: Blue color */
    u8 slot_11;     /* 0x11: Active/state byte */
    u8 alpha;       /* 0x12: Quad alpha */
    u8 tail_13[9];  /* 0x13: Remaining node bytes */
} BhFeFxQuadData;

/* Payload for burst emitter head nodes created by Fe_Task_170. */
typedef struct BhFeFxBurstEmitterData {
    s16 x;          /* 0x08: Origin X */
    s16 y;          /* 0x0A: Origin Y */
    s16 z;          /* 0x0C: Origin Z */
    u8 prim_r;      /* 0x0E: Primary color red */
    u8 prim_g;      /* 0x0F: Primary color green */
    u8 prim_b;      /* 0x10: Primary color blue */
    u8 env_r;       /* 0x11: Environment color red */
    u8 env_g;       /* 0x12: Environment color green */
    u8 env_b;       /* 0x13: Environment color blue */
    u8 mode;        /* 0x14: Altitude cull mode (0 or 1) */
    u8 tail_15[7];  /* 0x15: Remaining node bytes */
} BhFeFxBurstEmitterData;

/* Payload for burst emitter secondary config nodes created by Fe_Task_170. */
typedef struct BhFeFxBurstConfigData {
    s8 dir_x;       /* 0x08: Base direction X */
    s8 dir_y;       /* 0x09: Base direction Y */
    s8 dir_z;       /* 0x0A: Base direction Z */
    u8 speed_scale; /* 0x0B: Speed multiplier */
    u8 spread;      /* 0x0C: Random velocity spread */
    u8 spawn_count; /* 0x0D: Remaining particles to spawn */
    u16 timer;      /* 0x0E: Delay timer before active */
    u8 init_alpha;  /* 0x10: Initial particle alpha */
    u8 tail_11[11]; /* 0x11: Remaining node bytes */
} BhFeFxBurstConfigData;

/* Payload for trail emitter head nodes created by Fe_Task_174. */
typedef struct BhFeFxTrailEmitterData {
    s16 x;          /* 0x08: Emitter X */
    s16 y;          /* 0x0A: Emitter Y */
    s16 z;          /* 0x0C: Emitter Z */
    s8 base_vx;     /* 0x0E: Base X velocity */
    s8 base_vy;     /* 0x0F: Base Y velocity */
    s8 base_vz;     /* 0x10: Base Z velocity */
    u8 active;      /* 0x11: Emitting flag (1 = active, 0 = stopped) */
    u8 color_idx;   /* 0x12: Palette color index in gFeData_0106 */
    u8 tail_13[9];  /* 0x13: Remaining node bytes */
} BhFeFxTrailEmitterData;

/* Payload for beam segment nodes created by Fe_Task_179. */
typedef struct BhFeFxBeamNodeData {
    s16 x;          /* 0x08: Segment X */
    s16 y;          /* 0x0A: Segment Y */
    s16 z;          /* 0x0C: Segment Z */
    s16 tag_0E;     /* 0x0E: Beam segment parameter */
    u8 tail_10[12]; /* 0x10: Remaining node bytes */
} BhFeFxBeamNodeData;

/* Linked effect/particle node (0x1C bytes) in the gFeData_0284 pool. */
typedef struct BhFeFxNode {
    s16 active;         /* 0x00: Allocation flag (0 = free, 1 = used) */
    s16 scale_or_life;  /* 0x02: Quad/billboard half-size or lifetime */
    s16 next;           /* 0x04: Next node index (-5 = end, -6 = empty) */
    s16 prev;           /* 0x06: Previous node index (-4 = head) */
    union {
        BhFeFxParticleData particle;
        BhFeFxQuadData quad;
        BhFeFxBurstEmitterData burst_emitter;
        BhFeFxBurstConfigData burst_config;
        BhFeFxTrailEmitterData trail_emitter;
        BhFeFxBeamNodeData beam;
    } data;
} BhFeFxNode;

#endif /* FRONTEND_FRONTEND_RENDER_HELPERS_H */
