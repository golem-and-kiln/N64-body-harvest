#ifndef FRONTEND_FRONTEND_RENDER_CORE_H
#define FRONTEND_FRONTEND_RENDER_CORE_H

#include "common.h"

/* Particle pool, trail list, and ripple ring capacities and sentinel IDs. */
#define BH_FE_FX_LIST_CAPACITY          0x96
#define BH_FE_FX_LIST_RING              0x93U
#define BH_FE_FX_LIST_DEBRIS            0x94
#define BH_FE_FX_MAX_DEBRIS_COUNT       0x23
#define BH_FE_FX_MAX_RING_COUNT         0x41

#define BH_FE_FX_LIST_TYPE_SMOKE        4U
#define BH_FE_FX_LIST_NONE              0xFBU
#define BH_FE_FX_LIST_UNLINKED          0xFCU

#define BH_FE_FX_NODE_NONE              (-3)
#define BH_FE_FX_NODE_END               (-5)
#define BH_FE_FX_NODE_EMPTY             (-6)
#define BH_FE_FX_SRC_DEFAULT_GRAY       (-8)
#define BH_FE_FX_SRC_NO_TRAIL           (-9)

/* Debris particle flags stored in BhFeFxMainData.state.debris.flags. */
#define BH_FE_FX_FLAG_SPAWN_SPLASH      0x01U
#define BH_FE_FX_FLAG_SMOKE_TRAIL       0x04U
#define BH_FE_FX_FLAG_TRANSPARENT       0x08U
#define BH_FE_FX_FLAG_ZBUFFER           0x80U

/* Debris, smoke trail, and ripple ring physics/animation constants. */
#define BH_FE_FX_DEBRIS_SCALE_MULT      4
#define BH_FE_FX_DEBRIS_SPLASH_DIV      6
#define BH_FE_FX_GRAVITY_CLAMP_Y        (-0x13)
#define BH_FE_FX_GRAVITY_MIN_Y          (-0x14)
#define BH_FE_FX_TRAIL_TICK_WRAP        3U
#define BH_FE_FX_TRAIL_FADE_STEPS       0x23
#define BH_FE_FX_TRAIL_ALPHA_INIT       0xFAU
#define BH_FE_FX_TRAIL_ALPHA_STEP       9U
#define BH_FE_FX_TRAIL_ALPHA_MIN        0x0A
#define BH_FE_FX_SMOKE_DEFAULT_RGB      0xC8U
#define BH_FE_FX_SMOKE_DEFAULT_TARGET   0x64U
#define BH_FE_FX_RING_GROW_FRAMES       4
#define BH_FE_FX_SMOKE_TEX_SIZE         0x20U

/* Display list matrix and physical address masks. */
#define BH_FE_FX_MTX_SIZE_BYTES         0x40
#define BH_FE_PHYS_ADDR_MASK            0x1FFFFFFFU

/* RSP / RDP display list command words for debris and smoke particle rendering. */
#define BH_FE_GFX_MTX_PUSH_LOAD         0x01040040U
#define BH_FE_GFX_DL                    0x06000000U
#define BH_FE_GFX_SETGEOMETRYMODE       0xB7000000U
#define BH_FE_GFX_CLEARGEOMETRYMODE     0xB6000000U
#define BH_FE_GFX_SETOTHERMODE_L_MODE   0xB900031DU
#define BH_FE_GFX_SETOTHERMODE_H_LUT    0xBA000E02U
#define BH_FE_GFX_SETOTHERMODE_H_CYCLE  0xBA001402U
#define BH_FE_GFX_POPMTX                0xBD000000U
#define BH_FE_GFX_RDPLOADSYNC           0xE6000000U
#define BH_FE_GFX_RDPPIPESYNC           0xE7000000U
#define BH_FE_GFX_SETTILESIZE           0xF2000000U
#define BH_FE_GFX_LOADBLOCK             0xF3000000U
#define BH_FE_GFX_SETTILE_LOAD          0xF5900000U
#define BH_FE_GFX_SETTILE_DRAW          0xF5800400U
#define BH_FE_GFX_SETPRIMCOLOR          0xFA000000U
#define BH_FE_GFX_SETCOMBINE_HI         0xFCFFFFFFU
#define BH_FE_GFX_SETCOMBINE_SMOKE_HI   0xFC6218C4U
#define BH_FE_GFX_SETTIMG_IA16          0xFD900000U

#define BH_FE_GFX_GEOM_ZBUFFER          0x00020000U
#define BH_FE_GFX_GEOM_SHADE_CULL       0x00030001U
#define BH_FE_GFX_CYCLE_1CYCLE          0x00000000U
#define BH_FE_GFX_CYCLE_2CYCLE          0x00100000U
#define BH_FE_GFX_LUT_NONE              0x00000000U
#define BH_FE_GFX_LUT_RGBA16            0x00008000U
#define BH_FE_GFX_RMODE_OPA_SURF        0x00552078U
#define BH_FE_GFX_RMODE_XLU_SURF        0xC8112078U
#define BH_FE_GFX_COMBINE_OPA_LO        0xFFFDF6FBU
#define BH_FE_GFX_COMBINE_XLU_LO        0xFFFE7838U
#define BH_FE_GFX_COMBINE_SMOKE_LO      0xFF33FFFFU
#define BH_FE_GFX_SMOKE_TILE_LOAD_W1    0x07080200U
#define BH_FE_GFX_SMOKE_LOADBLOCK_W1    0x070FF400U
#define BH_FE_GFX_SMOKE_TILE_DRAW_W1    0x00080200U
#define BH_FE_GFX_SMOKE_TILESIZE_32X32  0x0007C07CU

/* Union for cast-free conversion between 32-bit guest/segment addresses and host pointers. */
typedef union BhFeAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeAddrConv;

/* 64-bit RSP/RDP display list command pair. */
typedef struct FrontendRenderCoreBhFeGfxCmd {
    u32 word0;
    u32 word1;
} FrontendRenderCoreBhFeGfxCmd;

/* Particle / smoke trail list descriptor in gFeData_0272 (0x0C bytes per list). */
typedef struct BhFeFxList {
    u8 type;            /* 0x00: List/effect kind (4 = smoke trail, 0xFA = free). */
    u8 slot_01;         /* 0x01: Reserved/list state byte cleared on alloc. */
    s16 parent_node;    /* 0x02: Attached parent debris node index. */
    u8 count;           /* 0x04: Active node count in this list. */
    u8 slot_05;         /* 0x05: Alignment byte. */
    s16 head;           /* 0x06: First node index (-6 when empty). */
    s16 tail;           /* 0x08: Last node index (-6 when empty). */
    s16 slot_0A;        /* 0x0A: Trailing alignment halfword. */
} BhFeFxList;

/* Primary particle/smoke/ring payload occupying bytes 0x08..0x13 of BhFeFxNode. */
typedef struct BhFeFxMainData {
    s16 pos_x;          /* 0x08: World/local X position. */
    s16 pos_y;          /* 0x0A: World/local Y position. */
    s16 pos_z;          /* 0x0C: World/local Z position. */
    u8 r;               /* 0x0E: Primary color red channel. */
    u8 g;               /* 0x0F: Primary color green channel. */
    u8 b;               /* 0x10: Primary color blue channel. */
    union {
        struct {
            u8 trail_id;    /* 0x11: Attached smoke trail list ID (0xFB = none). */
            u8 trail_tick;  /* 0x12: Frame modulo counter (0..2) for trail emission. */
            u8 flags;       /* 0x13: Debris rendering and behavior flags. */
        } debris;
        struct {
            u8 alpha;       /* 0x11: Smoke puff alpha (or target R on head node). */
            u8 fade_tick;   /* 0x12: Fade step counter (or target G on head node). */
            u8 target_b;    /* 0x13: Target B color on smoke trail head node. */
        } smoke;
        struct {
            u8 age;         /* 0x11: Elapsed frame counter for ring expansion. */
            u8 style;       /* 0x12: Ring visual style / palette parameter. */
            u8 grow_step;   /* 0x13: Scale increment applied during initial frames. */
        } ring;
    } state;
} BhFeFxMainData;

/* Link/model payload occupying bytes 0x08..0x13 of the middle debris tuple node. */
typedef struct BhFeFxLinkData {
    union {
        u32 model_dl;   /* 0x08: RSP display list segment address for debris mesh. */
        struct {
            u8 r;       /* 0x08: Target smoke red byte. */
            u8 g;       /* 0x09: Target smoke green byte. */
            u8 b;       /* 0x0A: Target smoke blue byte. */
            u8 a;       /* 0x0B: Trailing byte in 32-bit word. */
        } target_rgb;
    } data;
    u32 tail_words[2];  /* 0x0C..0x13: Remaining bytes in 12-byte payload. */
} BhFeFxLinkData;

/* Motion/rotation payload occupying bytes 0x08..0x13 of the third debris tuple node. */
typedef struct BhFeFxMotionData {
    s8 vel_x;           /* 0x08: Linear X velocity step. */
    s8 vel_y;           /* 0x09: Linear Y velocity step (subject to gravity). */
    s8 vel_z;           /* 0x0A: Linear Z velocity step. */
    u8 rot_x;           /* 0x0B: Euler X angle (high byte of 16-bit angle). */
    u8 rot_y;           /* 0x0C: Euler Y angle (high byte of 16-bit angle). */
    u8 rot_z;           /* 0x0D: Euler Z angle (high byte of 16-bit angle). */
    s8 ang_vel_x;       /* 0x0E: Angular X velocity step. */
    s8 ang_vel_y;       /* 0x0F: Angular Y velocity step. */
    s8 ang_vel_z;       /* 0x10: Angular Z velocity step. */
    u8 tail_bytes[3];   /* 0x11..0x13: Remaining bytes in 12-byte payload. */
} BhFeFxMotionData;

/* Particle/effect node record in gFeData_0284 (0x1C bytes per node). */
typedef struct BhFeFxNode {
    u8 active;          /* 0x00: Allocation flag (1 = active, 0 = free). */
    u8 slot_01;         /* 0x01: Alignment/reserved byte. */
    s16 scale;          /* 0x02: Uniform scale or radius. */
    s16 next;           /* 0x04: Next node index in linked list (-5 at tail). */
    s16 prev;           /* 0x06: Previous node index in linked list (-4 at head). */
    union {
        BhFeFxMainData main;
        BhFeFxLinkData link;
        BhFeFxMotionData motion;
    } payload;          /* 0x08..0x13: Role-specific node payload. */
    u32 extra_words[2]; /* 0x14..0x1B: Trailing 8 bytes of 0x1C-byte node record. */
} BhFeFxNode;

#endif /* FRONTEND_FRONTEND_RENDER_CORE_H */
