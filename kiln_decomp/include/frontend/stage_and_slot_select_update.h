#ifndef FRONTEND_STAGE_AND_SLOT_SELECT_UPDATE_H
#define FRONTEND_STAGE_AND_SLOT_SELECT_UPDATE_H

#include "common.h"
#include "types/bh_structs.h"

/* Effect and particle pool sentinels and capacity constants. */
#define BH_FE_EFFECT_SLOT_NONE          0xFBU
#define BH_FE_PARTICLE_ALLOC_FAILED     (-3)
#define BH_FE_NODE_END_A                (-5)
#define BH_FE_NODE_END_B                (-6)
#define BH_FE_STREAK_INIT_SEGMENTS      8
#define BH_FE_STREAK_RAND_RANGE         230
#define BH_FE_STREAK_MIN_ALPHA          0x19
#define BH_FE_STREAK_MAX_ALPHA          0xE6
#define BH_FE_STREAK_MIN_RADIUS         0x0C
#define BH_FE_STREAK_MAX_RADIUS         0xF4
#define BH_FE_STREAK_INTERP_MIN         0x11
#define BH_FE_STREAK_INTERP_MAX         0xE5
#define BH_FE_STREAK_INTERP_WIDTH       0x0A
#define BH_FE_STREAK_RADIUS_SCALE       0.00390625
#define BH_FE_STREAK_INTERP_SCALE       256.0f
#define BH_FE_STREAK_DIST_BIAS          800.0
#define BH_FE_STREAK_TAIL_ALPHA         0x14U

/* Burst/spark emitter and tuple constants. */
#define BH_FE_BURST_MAX_COUNT           0x50
#define BH_FE_BURST_MIN_COUNT           1
#define BH_FE_BURST_TUPLE_SLOT          0x95
#define BH_FE_BURST_COLOR_BYTES         12
#define BH_FE_BURST_RGB_BASE            0xC8
#define BH_FE_BURST_RGB_SPAN            55
#define BH_FE_SPARK_MIN_ALPHA           0x0F
#define BH_FE_SPARK_FADE_AGE            0x0B
#define BH_FE_SPARK_FADE_STEP           0x0AU
#define BH_FE_SPARK_FLOOR_Y             (-0xC7)
#define BH_FE_SPARK_GRAVITY_MIN         (-10)
#define BH_FE_SPARK_GRAVITY_LIMIT       (-9)
#define BH_FE_SPARK_ATTRACT_MAX_ALPHA   0xEB
#define BH_FE_SPARK_ATTRACT_ALPHA_STEP  0x14U
#define BH_FE_SPARK_ROT_STEP_RAD        6.283185307
#define BH_FE_TUPLE_SPEED_FAST_THRESH   0x4B
#define BH_FE_TUPLE_SPEED_MED_THRESH    0x96

/* Burst/spark emitter behavior modes stored in BhFeBurstHead.mode. */
typedef enum BhFeBurstMode {
    BH_FE_BURST_MODE_1 = 1,     /* Directional burst with velocity normalization */
    BH_FE_BURST_MODE_2 = 2,     /* Imploding/attracting sparks with color jitter */
    BH_FE_BURST_MODE_3 = 3,     /* Directional burst without gravity */
    BH_FE_BURST_MODE_4 = 4      /* Swirling directional burst */
} BhFeBurstMode;

/* Quadrant indices for streak billboard vector combination. */
typedef enum BhFeStreakQuadrant {
    BH_FE_QUADRANT_0 = 0,
    BH_FE_QUADRANT_1 = 1,
    BH_FE_QUADRANT_2 = 2,
    BH_FE_QUADRANT_3 = 3
} BhFeStreakQuadrant;

/* RSP/RDP display list command words and vertex buffer strides. */
#define BH_FE_PHYS_ADDR_MASK            0x1FFFFFFFU
#define BH_FE_DL_G_VTX_2                0x0400081FU
#define BH_FE_DL_G_VTX_3                0x04000C2FU
#define BH_FE_DL_G_VTX_5                0x0400144FU
#define BH_FE_DL_G_TRI1_STREAK          0xBF000000U
#define BH_FE_DL_G_TRI1_STREAK_LO       0x00000204U
#define BH_FE_DL_G_TRI2_QUAD_HI         0xB1000208U
#define BH_FE_DL_G_TRI2_QUAD_LO         0x00080204U
#define BH_FE_DL_G_TRI2_QUAD2_HI        0xB1080406U
#define BH_FE_DL_G_TRI2_QUAD2_LO        0x00000608U
#define BH_FE_DL_G_LINE3D               0xB5000000U
#define BH_FE_DL_G_LINE3D_LO            0x00000201U
#define BH_FE_DL_G_SETGEOM              0xB7000000U
#define BH_FE_DL_G_CLRGEOM              0xB6000000U
#define BH_FE_DL_G_SETOTHERMODE_L       0xB900031DU
#define BH_FE_DL_G_RDPLOADSYNC          0xE6000000U
#define BH_FE_DL_G_RDPPIPESYNC          0xE7000000U
#define BH_FE_DL_G_SETTILESIZE          0xF2000000U
#define BH_FE_DL_G_SETTILESIZE_32X32    0x0007C07CU
#define BH_FE_DL_G_LOADBLOCK            0xF3000000U
#define BH_FE_DL_G_LOADBLOCK_32X32      0x070FF400U
#define BH_FE_DL_G_SETTILE_LOAD_I4      0xF5900000U
#define BH_FE_DL_G_SETTILE_LOAD_CFG     0x07080200U
#define BH_FE_DL_G_SETTILE_DRAW_I4      0xF5800400U
#define BH_FE_DL_G_SETTILE_DRAW_CFG     0x00080200U
#define BH_FE_DL_G_SETPRIMCOLOR         0xFA000000U
#define BH_FE_DL_G_SETCOMBINE_SOLID_HI  0xFCFFFFFFU
#define BH_FE_DL_G_SETCOMBINE_SOLID_LO  0xFFFDF8FCU
#define BH_FE_DL_G_SETCOMBINE_TEX_HI    0xFC6218C4U
#define BH_FE_DL_G_SETCOMBINE_TEX_LO    0xFF33FFFFU
#define BH_FE_DL_G_SETTIMG_I4           0xFD900000U
#define BH_FE_DL_RMODE_STREAK_DRAW      0x00504240U
#define BH_FE_DL_RMODE_STREAK_END       0x00504A50U

/* Union for cast-free conversion between 32-bit guest/segment addresses and pointers. */
typedef union BhFeStageAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeStageAddrConv;

/* 64-bit RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct StageAndSlotBhFeStageGfxCmdV2 {
    u32 word0;                  /* 0x00: High command word */
    u32 word1;                  /* 0x04: Low command / address word */
} StageAndSlotBhFeStageGfxCmdV2;

/* 16-byte F3DEX vertex entry emitted into gBhState_0040. */
typedef struct StageAndSlotBhFeStageVtxV2 {
    s16 x;                      /* 0x00: Vertex X coordinate */
    s16 y;                      /* 0x02: Vertex Y coordinate */
    s16 z;                      /* 0x04: Vertex Z coordinate */
    u16 flag;                   /* 0x06: Vertex flag */
    s16 s;                      /* 0x08: Texture S coordinate */
    s16 t;                      /* 0x0A: Texture T coordinate */
    u8 r;                       /* 0x0C: Vertex red / normal X */
    u8 g;                       /* 0x0D: Vertex green / normal Y */
    u8 b;                       /* 0x0E: Vertex blue / normal Z */
    u8 a;                       /* 0x0F: Vertex alpha */
} StageAndSlotBhFeStageVtxV2;

/* Camera-aligned right and up basis vectors stored starting at gFeData_0256 (24 bytes). */
typedef struct BhFeStageBillboardAxes {
    Vec3f right;                /* 0x00: Camera right axis */
    Vec3f up;                   /* 0x0C: Camera up axis */
} BhFeStageBillboardAxes;

/* 3-byte RGB color triplet. */
typedef struct BhFeStageRgb {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhFeStageRgb;

/* Effect slot descriptor in the 150-entry pool at gFeData_0272 (12 bytes). */
typedef struct BhFeStageEffectSlot {
    u8 kind;                    /* 0x00: Effect kind (0xFA = free) */
    u8 state_01;                /* 0x01: Sub-state cleared on alloc */
    s16 slot_02;                /* 0x02: Reserved halfword */
    u8 count;                   /* 0x04: Active linked particle count */
    u8 slot_05;                 /* 0x05: Alignment byte */
    s16 head_idx;               /* 0x06: First linked particle node index */
    s16 tail_idx;               /* 0x08: Last linked particle node index */
    s16 anchor_idx;             /* 0x0A: Anchor/emitter particle node index */
} BhFeStageEffectSlot;

/* Anchor node payload for linear streak emitters (Fe_Task_142 / 144). */
typedef struct BhFeStreakAnchorData {
    s16 x;                      /* 0x08: Current anchor X position */
    s16 y;                      /* 0x0A: Current anchor Y position */
    s16 z;                      /* 0x0C: Current anchor Z position */
    s16 vx;                     /* 0x0E: Per-tick X step */
    s16 vy;                     /* 0x10: Per-tick Y step */
    s16 vz;                     /* 0x12: Per-tick Z step */
    s16 timer;                  /* 0x14: Remaining frames before release */
    u8 slot_16[6];              /* 0x16..0x1B: Unused trailing bytes */
} BhFeStreakAnchorData;

/* Segment node payload for streak trails (Fe_Task_141 / 143 / 145). */
typedef struct BhFeStreakSegmentData {
    u8 alpha;                   /* 0x08: Current alpha intensity */
    s8 quadrant;                /* 0x09: Quadrant index (0..3) */
    u8 interp_u;                /* 0x0A: Interpolation numerator (1..229) */
    s8 interp_step;             /* 0x0B: Per-tick interpolation delta */
    s8 alpha_step;              /* 0x0C: Per-tick alpha delta */
    u8 slot_0D;                 /* 0x0D: Alignment byte */
    s16 radius;                 /* 0x0E: Radial scale factor */
    s8 radius_step;             /* 0x10: Per-tick radial delta */
    u8 slot_11[11];             /* 0x11..0x1B: Unused trailing bytes */
} BhFeStreakSegmentData;

/* Head/emitter node payload for burst/spark emitters (Fe_Task_147 / 149 / 150 / 151 / 152). */
typedef struct BhFeBurstHeadData {
    s16 x;                      /* 0x08: Emitter X position */
    s16 y;                      /* 0x0A: Emitter Y position */
    s16 z;                      /* 0x0C: Emitter Z position */
    u8 r;                       /* 0x0E: Red color channel */
    u8 g;                       /* 0x0F: Green color channel */
    u8 b;                       /* 0x10: Blue color channel */
    u8 life;                    /* 0x11: Remaining ticks or divisor */
    u8 mode;                    /* 0x12: Behavior mode (BhFeBurstMode) */
    u8 slot_13;                 /* 0x13: Alignment byte */
    s16 spread;                 /* 0x14: Spawn jitter range */
    u8 slot_16[6];              /* 0x16..0x1B: Unused trailing bytes */
} BhFeBurstHeadData;

/* Child spark particle payload (Fe_Task_147 / 151 / 152). */
typedef struct BhFeSparkNodeData {
    s16 x;                      /* 0x08: Particle X position */
    s16 y;                      /* 0x0A: Particle Y position */
    s16 z;                      /* 0x0C: Particle Z position */
    s8 vx;                      /* 0x0E: X velocity per tick */
    s8 vy;                      /* 0x0F: Y velocity per tick */
    s8 vz;                      /* 0x10: Z velocity per tick */
    u8 alpha;                   /* 0x11: Current opacity */
    u8 age;                     /* 0x12: Elapsed frame counter */
    u8 slot_13[9];              /* 0x13..0x1B: Unused trailing bytes */
} BhFeSparkNodeData;

/* Primary node payload for 3-node debris/burst tuples (Fe_Task_153). */
typedef struct BhFeTupleNode0Data {
    s16 x;                      /* 0x08: Initial X position */
    s16 y;                      /* 0x0A: Initial Y position */
    s16 z;                      /* 0x0C: Initial Z position */
    u8 color_a[6];              /* 0x0E..0x13: Primary RGB pair */
    u8 age;                     /* 0x14: Elapsed frame counter */
    u8 slot_15[7];              /* 0x15..0x1B: Unused trailing bytes */
} BhFeTupleNode0Data;

/* Secondary node payload for 3-node debris/burst tuples (Fe_Task_153). */
typedef struct BhFeTupleNode1Data {
    u8 color_b[6];              /* 0x08..0x0D: Secondary RGB pair */
    s8 phase;                   /* 0x0E: Initial animation phase */
    s8 slot_0F;                 /* 0x0F: Cleared state byte */
    s8 spin_flag;               /* 0x10: Random spin value */
    u8 alpha_hi;                /* 0x11: Initial high alpha */
    u8 alpha_lo;                /* 0x12: Initial low alpha */
    u8 speed_tier;              /* 0x13: Speed tier (1..3 based on size) */
    u8 slot_14[8];              /* 0x14..0x1B: Unused trailing bytes */
} BhFeTupleNode1Data;

/* Tertiary node payload for 3-node debris/burst tuples (Fe_Task_153). */
typedef struct BhFeTupleNode2Data {
    s16 radius;                 /* 0x08: Cleared radial value */
    s8 drift_x;                 /* 0x0A: Random X drift */
    s8 drift_y;                 /* 0x0B: Random Y drift */
    s8 drift_z;                 /* 0x0C: Random Z drift */
    s8 vel_x;                   /* 0x0D: Random X velocity */
    s8 vel_y;                   /* 0x0E: Random Y velocity */
    s8 vel_z;                   /* 0x0F: Random Z velocity */
    u8 mode_flag;               /* 0x10: Special straight-line flag */
    u8 slot_11[11];             /* 0x11..0x1B: Unused trailing bytes */
} BhFeTupleNode2Data;

/* Linked particle/effect pool entry in gFeData_0284 (28 bytes per entry). */
typedef struct BhFeStageParticleNode {
    u8 active;                  /* 0x00: Allocation flag (0 = free) */
    u8 slot_01;                 /* 0x01: Alignment byte */
    s16 param_02;               /* 0x02: Size/scale or emitter parameter */
    s16 next;                   /* 0x04: Next linked node index (-5/-6 = end) */
    s16 prev;                   /* 0x06: Previous linked node index (-4 = head) */
    union {
        BhFeStreakAnchorData streak_anchor;
        BhFeStreakSegmentData streak_seg;
        BhFeBurstHeadData burst_head;
        BhFeSparkNodeData spark;
        BhFeTupleNode0Data tuple0;
        BhFeTupleNode1Data tuple1;
        BhFeTupleNode2Data tuple2;
    } payload;                  /* 0x08..0x1B: Role-specific 20-byte payload */
} BhFeStageParticleNode;

#endif /* FRONTEND_STAGE_AND_SLOT_SELECT_UPDATE_H */
