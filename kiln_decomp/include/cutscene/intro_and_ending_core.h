#ifndef CUTSCENE_INTRO_AND_ENDING_CORE_H
#define CUTSCENE_INTRO_AND_ENDING_CORE_H

#include "common.h"
#include "types/bh_structs.h"

/* Effect pool capacity, slot indices, and linked-list sentinel values. */
#define BH_CS_FX_MAX_SLOTS              15U
#define BH_CS_FX_SLOT_MASK              0xFF
#define BH_CS_FX_SLOT_INVALID           0xFB
#define BH_CS_FX_TYPE_JET_STREAM        8U

#define BH_CS_FX_UNIT_INVALID           (-3)
#define BH_CS_FX_UNIT_END_A             (-5)
#define BH_CS_FX_UNIT_END_B             (-6)

/* Texture dimensions, scale factors, and vertex buffer constants. */
#define BH_CS_POS_SCALE                 4
#define BH_CS_TEX_SIZE_32               0x20U
#define BH_CS_TEX_SIZE_16               0x10U
#define BH_CS_TEX_COORD_SHIFT           6U
#define BH_CS_VTX_PER_TRI               3U
#define BH_CS_VTX_PER_QUAD              4U
#define BH_CS_VTX_TEX_FULL              0x800
#define BH_CS_K0_PHYS_MASK              0x1FFFFFFFU

/* Jitter-quad fixed vertex colors for Cs_Task_196. */
#define BH_CS_JITTER_R                  0xFFU
#define BH_CS_JITTER_V0_G               0xE6U
#define BH_CS_JITTER_V0_B               0x96U
#define BH_CS_JITTER_V0_A               0x64U
#define BH_CS_JITTER_V12_G              0xDCU
#define BH_CS_JITTER_V12_B              0x78U
#define BH_CS_JITTER_V3_G               0xC8U
#define BH_CS_JITTER_V3_B               0x64U
#define BH_CS_JITTER_V123_A             0xB4U

/* Jet-stream particle spawning and update thresholds. */
#define BH_CS_JET_MIN_ALPHA             0x34U
#define BH_CS_JET_MIN_UNITS             3U
#define BH_CS_JET_FREE_MIN_UNITS        2U
#define BH_CS_JET_SMOKE_SIZE_MIN        0x23
#define BH_CS_JET_SMOKE_SIZE_SPAN       35
#define BH_CS_JET_SMOKE_ALPHA           0x82U
#define BH_CS_JET_SMOKE_GRAY            0xAAU
#define BH_CS_JET_STD_SIZE_MIN          0x0A
#define BH_CS_JET_STD_SIZE_SPAN         10
#define BH_CS_JET_STD_ALPHA             0xFFU
#define BH_CS_JET_PLASMA_R              0x32U
#define BH_CS_JET_PLASMA_G              0xFFU
#define BH_CS_JET_PLASMA_B              0x82U
#define BH_CS_JET_VEL_JITTER_SPAN       6
#define BH_CS_JET_VEL_JITTER_BIAS       3
#define BH_CS_JET_BOUNCE_SPAN           20
#define BH_CS_JET_BOUNCE_BIAS           10

/* N64 F3DEX display-list opcodes and parameter words. */
#define BH_CS_GFX_PIPE_SYNC             0xE7000000U
#define BH_CS_GFX_LOAD_SYNC             0xE6000000U
#define BH_CS_GFX_SET_COMBINE_MOD_HI    0xFCFF99FFU
#define BH_CS_GFX_SET_COMBINE_MOD_LO    0xFF327F3FU
#define BH_CS_GFX_SET_COMBINE_SPURT_HI  0xFC30B261U
#define BH_CS_GFX_SET_COMBINE_SPURT_LO  0x5566FF7FU
#define BH_CS_GFX_SET_PRIM_COLOR        0xFA000000U
#define BH_CS_GFX_SET_ENV_COLOR         0xFB000000U

#define BH_CS_GFX_SETTIMG_I4_32         0xFD900000U
#define BH_CS_GFX_SETTILE_LOAD_I4_32    0xF5900000U
#define BH_CS_GFX_SETTIMG_I4_16         0xFD700000U
#define BH_CS_GFX_SETTILE_LOAD_I4_16    0xF5700000U
#define BH_CS_GFX_SETTILE_LOAD_W1       0x07080200U
#define BH_CS_GFX_LOADBLOCK             0xF3000000U
#define BH_CS_GFX_LOADBLOCK_32X32_W1    0x070FF400U
#define BH_CS_GFX_LOADBLOCK_16X16_W1    0x0707F400U
#define BH_CS_GFX_SETTILE_DRAW_32X32    0xF5800400U
#define BH_CS_GFX_SETTILE_DRAW_16X16    0xF5680400U
#define BH_CS_GFX_SETTILE_DRAW_W1       0x00080200U
#define BH_CS_GFX_SETTILESIZE           0xF2000000U
#define BH_CS_GFX_SETTILESIZE_32X32_W1  0x0007C07CU
#define BH_CS_GFX_SETTILESIZE_16X16_W1  0x0003C03CU

#define BH_CS_GFX_VTX_TRI               0x04000C2FU
#define BH_CS_GFX_VTX_QUAD              0x0400103FU
#define BH_CS_GFX_TRI1                  0xBF000000U
#define BH_CS_GFX_TRI1_INDICES          0x00000204U
#define BH_CS_GFX_TRI2_QUAD_026         0xB1000206U
#define BH_CS_GFX_TRI2_QUAD_046         0xB1000406U
#define BH_CS_GFX_TRI2_INDICES          0x00060204U

/* Color profile modes selected by BhCsJetEmitterUnit.color_mode. */
typedef enum BhCsJetColorMode {
    BH_CS_JET_COLOR_WHITE  = 0,
    BH_CS_JET_COLOR_SMOKE  = 1,
    BH_CS_JET_COLOR_PLASMA = 2
} BhCsJetColorMode;

/* Union converting between 32-bit guest addresses and pointers without casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 8-byte RSP/RDP display-list command record. */
typedef struct IntroAndEndingBhCsGfxCmd {
    u32 w0;                 /* 0x00: Primary command word */
    u32 w1;                 /* 0x04: Secondary parameter or physical address */
} IntroAndEndingBhCsGfxCmd;

/* 16-byte N64 RSP textured/colored vertex entry. */
typedef struct IntroAndEndingBhCsVtx {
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
} IntroAndEndingBhCsVtx;

/* Camera-aligned billboard basis vectors stored at gCsData_0250 (0x18 bytes). */
typedef struct IntroAndEndingBhCsBillboardAxes {
    Vec3f right;            /* 0x00: Camera right vector */
    Vec3f up;               /* 0x0C: Camera up vector */
} IntroAndEndingBhCsBillboardAxes;

/* 12-byte special-effect slot descriptor in the table at gCsData_0259. */
typedef struct IntroAndEndingBhCsEffectSlot {
    u8 type;                /* 0x00: Effect type ID (0xFA when free) */
    u8 slot_01[3];          /* 0x01: Auxiliary slot configuration bytes */
    u8 unit_count;          /* 0x04: Active linked unit count */
    u8 slot_05;             /* 0x05: Alignment/state byte */
    s16 head_unit;          /* 0x06: First unit index in gCsData_0270 */
    s16 tail_unit;          /* 0x08: Last unit index in gCsData_0270 */
    s16 aux_unit;           /* 0x0A: Auxiliary anchor unit index */
} IntroAndEndingBhCsEffectSlot;

/* 22-byte generic pooled effect unit record in gCsData_0270. */
typedef struct IntroAndEndingBhCsEffectUnit {
    s16 active;             /* 0x00: Nonzero while allocated */
    s16 size;               /* 0x02: Quad or sprite scale parameter */
    s16 next_unit;          /* 0x04: Next linked unit index (-5/-6 terminates) */
    s16 prev_unit;          /* 0x06: Previous linked unit index */
    s16 pos_x;              /* 0x08: Scaled world X coordinate */
    s16 pos_y;              /* 0x0A: Scaled world Y coordinate */
    s16 pos_z;              /* 0x0C: Scaled world Z coordinate */
    u8 color_r;             /* 0x0E: Red color component */
    u8 color_g;             /* 0x0F: Green color component */
    u8 color_b;             /* 0x10: Blue color component */
    u8 alpha;               /* 0x11: Opacity / lifetime byte */
    u8 phase_12;            /* 0x12: Effect phase or secondary opacity byte */
    u8 data_13[3];          /* 0x13: Trailing unit bytes */
} IntroAndEndingBhCsEffectUnit;

/* 22-byte oscillating sprite unit used by Cs_Task_195 (effect type 4). */
typedef struct BhCsOscSpriteUnit {
    s16 active;             /* 0x00: Nonzero while allocated */
    s16 size;               /* 0x02: Sprite scale */
    s16 next_unit;          /* 0x04: Next unit index */
    s16 prev_unit;          /* 0x06: Previous unit index */
    s16 pos_x;              /* 0x08: Scaled world X coordinate */
    s16 pos_y;              /* 0x0A: Scaled world Y coordinate */
    s16 pos_z;              /* 0x0C: Scaled world Z coordinate */
    u8 color_r;             /* 0x0E: Red color component */
    u8 color_g;             /* 0x0F: Green color component */
    u8 color_b;             /* 0x10: Blue color component */
    u8 alpha;               /* 0x11: Base alpha component */
    s8 alpha_delta;         /* 0x12: Signed oscillating alpha offset */
    u8 data_13[2];          /* 0x13: Limit and direction bytes */
    u8 radial_offset;       /* 0x15: Camera-facing depth pull offset */
} BhCsOscSpriteUnit;

/* 22-byte jitter-quad unit used by Cs_Task_196 (effect type 5). */
typedef struct BhCsJitterQuadUnit {
    s16 active;             /* 0x00: Nonzero while allocated */
    s16 size;               /* 0x02: Quad vertical extent */
    s16 next_unit;          /* 0x04: Next unit index */
    s16 prev_unit;          /* 0x06: Previous unit index */
    s16 pos_x;              /* 0x08: Scaled world X coordinate */
    s16 pos_y;              /* 0x0A: Scaled world Y coordinate */
    s16 pos_z;              /* 0x0C: Scaled world Z coordinate */
    u8 data_0E[3];          /* 0x0E: Unused color bytes */
    u8 jitter_11;           /* 0x11: Horizontal right-axis offset */
    u8 jitter_12;           /* 0x12: Vertical Y offset for vertex 2 */
    u8 jitter_13;           /* 0x13: Horizontal up-axis offset */
    u8 jitter_14;           /* 0x14: Vertical Y offset for vertex 3 */
    u8 data_15;             /* 0x15: Trailing byte */
} BhCsJitterQuadUnit;

/* 22-byte spurt anchor unit carrying primary and environment RGB in Cs_Task_198. */
typedef struct BhCsSpurtAnchorUnit {
    s16 active;             /* 0x00: Nonzero while allocated */
    s16 size;               /* 0x02: Anchor scale */
    s16 next_unit;          /* 0x04: Index of companion BhCsSpurtCtrlUnit */
    s16 prev_unit;          /* 0x06: Previous unit index */
    s16 pos_x;              /* 0x08: Scaled world X coordinate */
    s16 pos_y;              /* 0x0A: Scaled world Y coordinate */
    s16 pos_z;              /* 0x0C: Scaled world Z coordinate */
    u8 color_r;             /* 0x0E: Primitive red component */
    u8 color_g;             /* 0x0F: Primitive green component */
    u8 color_b;             /* 0x10: Primitive blue component */
    u8 env_r;               /* 0x11: Environment red component */
    u8 env_g;               /* 0x12: Environment green component */
    u8 env_b;               /* 0x13: Environment blue component */
    u8 data_14[2];          /* 0x14: Trailing anchor bytes */
} BhCsSpurtAnchorUnit;

/* 22-byte spurt controller unit checked by Cs_Task_198. */
typedef struct IntroAndEndingBhCsSpurtCtrlUnit {
    s16 active;             /* 0x00: Nonzero while allocated */
    s16 size;               /* 0x02: Controller scale */
    s16 next_unit;          /* 0x04: First droplet unit index */
    s16 prev_unit;          /* 0x06: Anchor unit index */
    u8 data_08[6];          /* 0x08: Emitter parameters */
    u16 spawn_delay;        /* 0x0E: Countdown before particles become visible */
    u8 data_10[6];          /* 0x10: Trailing controller bytes */
} IntroAndEndingBhCsSpurtCtrlUnit;

/* 22-byte jet-stream emitter head unit used by Cs_Task_200..Cs_Task_205. */
typedef struct BhCsJetEmitterUnit {
    s16 active;             /* 0x00: Nonzero while allocated */
    s16 size;               /* 0x02: Emitter scale */
    s16 next_unit;          /* 0x04: First jet particle unit index */
    s16 prev_unit;          /* 0x06: Previous unit index */
    s16 pos_x;              /* 0x08: Scaled world X coordinate */
    s16 pos_y;              /* 0x0A: Scaled world Y coordinate */
    s16 pos_z;              /* 0x0C: Scaled world Z coordinate */
    s8 vel_x;               /* 0x0E: Base particle X velocity */
    s8 vel_y;               /* 0x0F: Base particle Y velocity */
    s8 vel_z;               /* 0x10: Base particle Z velocity */
    u8 active_emit;         /* 0x11: Nonzero while actively emitting new particles */
    u8 color_mode;          /* 0x12: BhCsJetColorMode palette selector */
    u8 data_13[3];          /* 0x13: Trailing emitter bytes */
} BhCsJetEmitterUnit;

/* 22-byte jet-stream particle unit updated and rendered by Cs_Task_200..Cs_Task_205. */
typedef struct BhCsJetParticleUnit {
    s16 active;             /* 0x00: Nonzero while allocated */
    s16 size;               /* 0x02: Particle billboard radius */
    s16 next_unit;          /* 0x04: Next particle unit index */
    s16 prev_unit;          /* 0x06: Previous unit index */
    s16 pos_x;              /* 0x08: Scaled world X coordinate */
    s16 pos_y;              /* 0x0A: Scaled world Y coordinate */
    s16 pos_z;              /* 0x0C: Scaled world Z coordinate */
    u8 color_r;             /* 0x0E: Red color component */
    u8 color_g;             /* 0x0F: Green color component */
    u8 color_b;             /* 0x10: Blue color component */
    u8 alpha;               /* 0x11: Opacity / remaining life */
    s8 vel_x;               /* 0x12: X velocity step */
    s8 vel_y;               /* 0x13: Y velocity step */
    s8 vel_z;               /* 0x14: Z velocity step */
    u8 bounced;             /* 0x15: Set to 1 after hitting ground y < 0 */
} BhCsJetParticleUnit;

#endif /* CUTSCENE_INTRO_AND_ENDING_CORE_H */
