#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_RENDER_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_RENDER_H

#include "common.h"

/* Effect pool capacities, sentinels, and flags. */
#define BH_PHOTON_EFFECT_CAP           0x1E
#define BH_PHOTON_EFFECT_ID_NONE       0xFBU
#define BH_PHOTON_EFFECT_TYPE_LIGHT    1U
#define BH_PHOTON_EFFECT_FLAG_ACTIVE   0x01U
#define BH_PHOTON_UNIT_FLAG_ACTIVE     0x01U
#define BH_PHOTON_UNIT_ALLOC_FAIL      (-3)
#define BH_PHOTON_UNIT_LIST_END        (-5)
#define BH_PHOTON_UNIT_LIST_NULL       (-6)
#define BH_PHOTON_POOL_SATURATED       2U
#define BH_PHOTON_BYTE_MASK            0xFF

/* Photon beam randomization ranges (PlayerControl_085, PlayerControl_086). */
#define BH_PHOTON_INITIAL_BEAMS        8
#define BH_PHOTON_INIT_ALPHA_MOD       230
#define BH_PHOTON_QUADRANT_MOD         4
#define BH_PHOTON_POS_T_MOD            10
#define BH_PHOTON_POS_T_BASE           1
#define BH_PHOTON_VEL_T_MOD            8
#define BH_PHOTON_VEL_T_BASE           8
#define BH_PHOTON_COIN_FLIP_MOD        2
#define BH_PHOTON_VEL_ALPHA_MOD        15
#define BH_PHOTON_VEL_ALPHA_BASE       10
#define BH_PHOTON_ALPHA_FLIP_THRESH    0x1A
#define BH_PHOTON_LEN_SCALE_MOD        200
#define BH_PHOTON_LEN_SCALE_BASE       25
#define BH_PHOTON_VEL_LEN_MOD          20
#define BH_PHOTON_VEL_LEN_BIAS         10
#define BH_PHOTON_VEL_LEN_STEP         5

/* Photon beam update bounds and mode flags (PlayerControl_087, PlayerControl_090). */
#define BH_PHOTON_MODE_FLASH           0U
#define BH_PHOTON_MODE_NO_RESPAWN      2U
#define BH_PHOTON_MIN_UNIT_COUNT       3
#define BH_PHOTON_MIN_ALPHA            0x19
#define BH_PHOTON_MAX_ALPHA            0xE6
#define BH_PHOTON_T_MIN                1U
#define BH_PHOTON_T_LOW_BOUND          0x11
#define BH_PHOTON_T_MAX                0xE5U
#define BH_PHOTON_LEN_MIN              0x0C
#define BH_PHOTON_LEN_MAX              0xF4U

/* Visibility culling, billboard projection, and F3DEX rendering constants (PlayerControl_090). */
#define BH_PHOTON_WORLD_SCALE          4.0f
#define BH_PHOTON_CAM_YAW_OFFSET       0x4000
#define BH_PHOTON_RAY_DIST_DIV         4.0f
#define BH_PHOTON_RAY_BASE_LEN         800.0
#define BH_PHOTON_INV_256              0.00390625
#define BH_PHOTON_T_SCALE_F            256.0f
#define BH_PHOTON_BEAM_T_SPAN          10
#define BH_PHOTON_EDGE_ALPHA           0x14U
#define BH_PHOTON_FLASH_ALPHA          0xFFU
#define BH_PHOTON_K0_PHYS_MASK         0x1FFFFFFFU

/* F3DEX / RDP display list command words for translucent photon beams and core glow sprite. */
#define BH_PHOTON_DL_PIPESYNC          0xE7000000U
#define BH_PHOTON_DL_LOADSYNC          0xE6000000U
#define BH_PHOTON_DL_CLR_GEOMODE       0xB6000000U
#define BH_PHOTON_DL_SET_GEOMODE       0xB7000000U
#define BH_PHOTON_DL_GEOM_ZBUFFER      0x00000001U
#define BH_PHOTON_DL_SETOTHERMODE_L    0xB900031DU
#define BH_PHOTON_DL_RM_BEAM           0x00504240U
#define BH_PHOTON_DL_RM_GLOW           0x00504A50U
#define BH_PHOTON_DL_COMBINE_BEAM_W0   0xFCFFFFFFU
#define BH_PHOTON_DL_COMBINE_BEAM_W1   0xFFFDF8FCU
#define BH_PHOTON_DL_COMBINE_GLOW_W0   0xFCFF99FFU
#define BH_PHOTON_DL_COMBINE_GLOW_W1   0xFF327F3FU
#define BH_PHOTON_DL_SETPRIMCOLOR      0xFA000000U
#define BH_PHOTON_DL_VTX_3             0x04000C2FU
#define BH_PHOTON_DL_TRI1              0xBF000000U
#define BH_PHOTON_DL_TRI_0_1_2         0x00000204U
#define BH_PHOTON_DL_SETTIMG_GLOW      0xFD900000U
#define BH_PHOTON_DL_SETTILE_LOAD_GLOW 0xF5900000U
#define BH_PHOTON_DL_SETTILE_GLOW_W1   0x07080200U
#define BH_PHOTON_DL_LOADBLOCK         0xF3000000U
#define BH_PHOTON_DL_LOADBLOCK_32X32   0x070FF400U
#define BH_PHOTON_DL_SETTILE_DRAW_GLOW 0xF5800400U
#define BH_PHOTON_DL_SETTILE_DRAW_W1   0x00080200U
#define BH_PHOTON_DL_SETTILESIZE       0xF2000000U
#define BH_PHOTON_DL_SETTILESIZE_32X32 0x0007C07CU

/* Quadrant orientation around the camera billboard axes for a photon beam wedge. */
typedef enum BhPhotonQuadrant {
    BH_PHOTON_QUADRANT_POS_AB  = 0,
    BH_PHOTON_QUADRANT_POS_B_A = 1,
    BH_PHOTON_QUADRANT_NEG_AB  = 2,
    BH_PHOTON_QUADRANT_NEG_B_A = 3,
    BH_PHOTON_QUADRANT_COUNT   = 4
} BhPhotonQuadrant;

/* Union for converting between 32-bit guest addresses and host pointers without casts. */
typedef union BhPhotonAddrConv {
    u32 u32_val;
    uintptr_t addr;
    void *ptr;
} BhPhotonAddrConv;

/* 3-byte RGB color preset entry in gGameData_0211. */
typedef struct BhPhotonColorRgb {
    u8 r;
    u8 g;
    u8 b;
} BhPhotonColorRgb;

/* 0x0C-byte dynamic effect header slot in gArenaWork_0364. */
typedef struct BhPhotonEffect {
    u8 type;          /* 0x00: Effect type ID (1 = photon burst, 0xFA = free) */
    u8 flags;         /* 0x01: Active/permanent flags (bit 0 = active) */
    u8 data_02[2];    /* 0x02..0x03: Unidentified header bytes */
    u8 unit_count;    /* 0x04: Number of linked units (emitter + beams) */
    u8 data_05;       /* 0x05: Alignment/header byte */
    s16 tail_unit;    /* 0x06: Tail unit index (-6 if empty) */
    s16 list_tail;    /* 0x08: Secondary list tail index (-6 if empty) */
    s16 head_unit;    /* 0x0A: Head emitter unit index (-6 if none) */
} BhPhotonEffect;

/* 0x14-byte head emitter payload stored at offset 0x08 of a photon head unit. */
typedef struct BhPhotonEmitter {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    u8 color_r;       /* 0x06: Red color channel */
    u8 color_g;       /* 0x07: Green color channel */
    u8 color_b;       /* 0x08: Blue color channel */
    u8 mode;          /* 0x09: Effect mode (0 = flash + respawn, 2 = fade out) */
    u8 data_0A[10];   /* 0x0A..0x13: Remaining emitter payload bytes */
} BhPhotonEmitter;

/* 0x14-byte beam ray payload stored at offset 0x08 of a photon beam unit. */
typedef struct BhPhotonBeam {
    u8 alpha;         /* 0x00: Center vertex alpha and lifetime progress */
    s8 quadrant;      /* 0x01: Billboard quadrant index (0..3) */
    u8 pos_t;         /* 0x02: Normalized angular position along quadrant edge */
    s8 vel_t;         /* 0x03: Angular step per tick */
    s8 vel_alpha;     /* 0x04: Alpha/intensity step per tick */
    u8 len_scale;     /* 0x05: Ray length scale factor (0..255) */
    s8 vel_len;       /* 0x06: Ray length step per tick */
    u8 data_07[13];   /* 0x07..0x13: Remaining beam payload bytes */
} BhPhotonBeam;

/* 0x14-byte overlay union for emitter vs. beam unit payload. */
typedef union BhPhotonUnitPayload {
    BhPhotonEmitter emitter;
    BhPhotonBeam beam;
} BhPhotonUnitPayload;

/* 0x1C-byte dynamic effect unit slot in gArenaWork_0024. */
typedef struct BhPhotonUnit {
    u8 flags;                 /* 0x00: Unit status flags (bit 0 = allocated) */
    u8 owner_effect;          /* 0x01: Owning effect index (0xFF if free) */
    u16 scale;                /* 0x02: Radius/scale parameter */
    s16 next_unit;            /* 0x04: Next unit index in effect list (-5/-6 sentinel) */
    s16 prev_unit;            /* 0x06: Previous unit index in effect list (-4 = head) */
    BhPhotonUnitPayload data; /* 0x08..0x1B: Emitter or beam payload */
} BhPhotonUnit;

/* 3D float vector matching gArenaWork_0353 and billboard basis vectors. */
typedef struct BhPhotonVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhPhotonVec3f;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhPhotonGfxCmd {
    u32 word0;
    u32 word1;
} BhPhotonGfxCmd;

/* 16-byte N64 F3DEX vertex entry emitted into gBhState_0040. */
typedef struct BhPhotonVtx {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhPhotonVtx;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_RENDER_H */
