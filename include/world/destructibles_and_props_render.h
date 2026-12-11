#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_RENDER_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_RENDER_H

#include "common.h"

/* N64 KSEG0 physical address mask and common bitmasks. */
#define BH_DRND_K0_PHYS_MASK            0x1FFFFFFFU
#define BH_DRND_BYTE_MASK               0xFFU
#define BH_DRND_HALF_MASK               0xFFFFU
#define BH_DRND_FRAME_TICK_MASK         0x1FU

/* Era IDs (gBhState_0004) and game submode constants. */
typedef enum BhDrndEra {
    BH_DRND_ERA_GREECE  = 1,
    BH_DRND_ERA_JAVA    = 2,
    BH_DRND_ERA_AMERICA = 3,
    BH_DRND_ERA_SIBERIA = 4
} BhDrndEra;

#define BH_DRND_SUBMODE_SKIP_RENDER     2U
#define BH_DRND_RENDER_ABORT            0U
#define BH_DRND_BIT_WEATHER_SKIP        0x1E

/* Ambient flock simulation constants (DestructiblesAnd_084, DestructiblesAnd_085, DestructiblesAnd_086). */
#define BH_DRND_FLOCK_COUNT             4
#define BH_DRND_FLOCK_MAX_BOIDS         16
#define BH_DRND_FLOCK_WORLD_MAX         0x7A0000
#define BH_DRND_FLOCK_WORLD_MIN         (-0x7A0000)
#define BH_DRND_FLOCK_LEADER_SPEED      6000
#define BH_DRND_FLOCK_LEADER_SPEED_D    6000.0
#define BH_DRND_FLOCK_TURN_TIMER_MASK   0x24
#define BH_DRND_FLOCK_TURN_JITTER_MASK  0x1FFF
#define BH_DRND_FLOCK_TURN_JITTER_BIAS  0x0FFF
#define BH_DRND_FLOCK_HEADING_POS_X     0
#define BH_DRND_FLOCK_HEADING_NEG_X     (-0x8000)
#define BH_DRND_FLOCK_HEADING_POS_Z     0x4000
#define BH_DRND_FLOCK_HEADING_NEG_Z     (-0x4000)
#define BH_DRND_FLOCK_DESPAWN_DIST      0x1F5
#define BH_DRND_FLOCK_SPAWN_RADIUS_D    (256.0 * 12.0)
#define BH_DRND_FLOCK_TRIG_SCALE_D      32768.0
#define BH_DRND_BOID_ACCEL_XZ           0x46
#define BH_DRND_BOID_ACCEL_Y_UP         0x1E
#define BH_DRND_BOID_ACCEL_Y_DOWN       0x14
#define BH_DRND_BOID_VEL_Y_MAX          0x6A4
#define BH_DRND_BOID_VEL_XZ_MAX         0x1B58
#define BH_DRND_BOID_WING_PHASE_MAX     0x1F
#define BH_DRND_BOID_WING_MID_MIN       0x0B
#define BH_DRND_BOID_WING_MID_MAX       0x1B
#define BH_DRND_BOID_WING_STEP_UNIT     0x14
#define BH_DRND_BOID_HEAD_Y_OFFSET      0x14
#define BH_DRND_BOID_VTX_COUNT          6
#define BH_DRND_BOID_TC_MAX             0x1000
#define BH_DRND_BOID_TC_MID             0x0800
#define BH_DRND_BOID_ALPHA              0xFFU

/* Staggered explosion barrage constants (DestructiblesAnd_090, DestructiblesAnd_091). */
#define BH_DRND_BARRAGE_Y_OFFSET        0x28
#define BH_DRND_BARRAGE_RAD_MOD         50
#define BH_DRND_BARRAGE_RAD_BASE        0x32

/* Surface dust/wake puff constants (DestructiblesAnd_092). */
#define BH_DRND_DUST_SCALE              0x000FU
#define BH_DRND_DUST_R                  0x96U
#define BH_DRND_DUST_G                  0x96U
#define BH_DRND_DUST_B                  0xC8U
#define BH_DRND_DUST_ALPHA_DIV          4
#define BH_DRND_DUST_ALPHA_BASE         0x3C

/* Glow billboard and target-bearing constants (DestructiblesAnd_095, DestructiblesAnd_096). */
#define BH_DRND_GLOW_TEX_SLICE_COUNT    8
#define BH_DRND_GLOW_TEX_STRIDE_SHIFT   9
#define BH_DRND_GLOW_TEX_DIM            0x20U
#define BH_DRND_GLOW_QUAD_SCALE         100.0f
#define BH_DRND_GLOW_ALPHA              0xFFU
#define BH_DRND_TARGET_OCTANT_BIAS      0x1000
#define BH_DRND_TARGET_OCTANT_SHIFT     13

/* F3DEX / RDP display-list commands for flocks, effects state, and glow quads. */
#define BH_DRND_GFX_SP_MTX_MV_LOAD      0x01020040U
#define BH_DRND_GFX_SP_VTX_6            0x0400185FU
#define BH_DRND_GFX_SP_TRI1             0xBF000000U
#define BH_DRND_GFX_TRI1_014            0x00000208U
#define BH_DRND_GFX_TRI1_235            0x0004060AU

#define BH_DRND_GFX_DP_PIPESYNC         0xE7000000U
#define BH_DRND_GFX_DP_TILESYNC         0xE8000000U
#define BH_DRND_GFX_DP_LOADSYNC         0xE6000000U

#define BH_DRND_GFX_SP_CLEAR_GEOM       0xB6000000U
#define BH_DRND_GFX_SP_SET_GEOM         0xB7000000U
#define BH_DRND_GFX_GEOM_FLOCK_CLEAR    0x00003000U
#define BH_DRND_GFX_GEOM_FLOCK_SET      0x00020001U
#define BH_DRND_GFX_GEOM_FX_CLEAR       0x00032000U
#define BH_DRND_GFX_GEOM_FX_SET_ON      0x00000001U
#define BH_DRND_GFX_GEOM_FX_SET_OFF     0x00032000U

#define BH_DRND_GFX_SP_TEXTURE          0xBB000001U
#define BH_DRND_GFX_SP_TEXTURE_ON       0x80008000U

#define BH_DRND_GFX_DP_SETOTHERMODE_H14 0xBA001402U
#define BH_DRND_GFX_CYC_1CYCLE          0x00000000U
#define BH_DRND_GFX_CYC_COPY_OR_MASK    0x00100000U

#define BH_DRND_GFX_DP_SETOTHERMODE_H12 0xBA000C02U
#define BH_DRND_GFX_TF_BILERP           0x00002000U

#define BH_DRND_GFX_DP_SETOTHERMODE_H06 0xBA000602U
#define BH_DRND_GFX_DP_SETOTHERMODE_H19 0xBA001301U
#define BH_DRND_GFX_ALPHA_DITHER_VAL    0x00080000U

#define BH_DRND_GFX_DP_SETOTHERMODE_H14_Z 0xBA000E02U
#define BH_DRND_GFX_ZS_PRIM             0x00008000U

#define BH_DRND_GFX_DP_SETOTHERMODE_L   0xB900031DU
#define BH_DRND_GFX_RM_XLU_SURF         0x005049D8U
#define BH_DRND_GFX_RM_OPA_SURF         0xC8112078U

#define BH_DRND_GFX_DP_SETCOMBINE_W0    0xFCFFFFFFU
#define BH_DRND_GFX_DP_SETCOMBINE_FLOCK 0xFFFCF279U
#define BH_DRND_GFX_DP_SETCOMBINE_END_W0 0xFC1219FFU
#define BH_DRND_GFX_DP_SETCOMBINE_END_W1 0xFFFFFE38U
#define BH_DRND_GFX_DP_SETCOMBINE_FX_OFF 0xFFFE7838U
#define BH_DRND_GFX_DP_SETCOMBINE_GLOW_W0 0xFCFF99FFU
#define BH_DRND_GFX_DP_SETCOMBINE_GLOW_W1 0xFF327F3FU

#define BH_DRND_GFX_DP_SETTIMG_TLUT     0xFD500000U
#define BH_DRND_GFX_DP_SETTIMG_CI4      0xFD100000U
#define BH_DRND_GFX_DP_SETTIMG_IA8      0xFD900000U

#define BH_DRND_GFX_DP_SETTILE_LOAD_TLUT 0xF5500000U
#define BH_DRND_GFX_DP_SETTILE_TLUT_W1  0x07000000U
#define BH_DRND_GFX_DP_LOADTLUT         0xF0000000U
#define BH_DRND_GFX_DP_LOADTLUT_16      0x0703C000U

#define BH_DRND_GFX_DP_SETTILE_LOAD_CI4 0xF5000100U
#define BH_DRND_GFX_DP_LOADBLOCK        0xF3000000U
#define BH_DRND_GFX_DP_LOADBLOCK_FLOCK  0x071FF200U
#define BH_DRND_GFX_DP_SETTILE_DRAW_FLOCK 0xF5400800U
#define BH_DRND_GFX_DP_SETTILESIZE      0xF2000000U
#define BH_DRND_GFX_DP_SETTILESIZE_FLOCK 0x000FC07CU

#define BH_DRND_GFX_DP_SETTILE_LOAD_IA8 0xF5900000U
#define BH_DRND_GFX_DP_SETTILE_IA8_W1   0x07080200U
#define BH_DRND_GFX_DP_LOADBLOCK_32_IA8 0x070FF400U
#define BH_DRND_GFX_DP_SETTILE_DRAW_32  0xF5800400U
#define BH_DRND_GFX_DP_SETTILE_DRAW_W1  0x00080200U
#define BH_DRND_GFX_DP_SETTILESIZE_32   0x0007C07CU

/* Union for converting between guest addresses, host pointers, and ABI-adapted fn ptrs without casts. */
typedef union BhDrndAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    void (*void_fn)(void);
    s32 (*bitmask_test_fn)(s32 group_idx, s32 bit_idx);
} BhDrndAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhDrndGfxCmd {
    u32 w0; /* 0x00: Upper command word */
    u32 w1; /* 0x04: Lower command word / address */
} BhDrndGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhDrndVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate */
    s16 t;    /* 0x0A: T texture coordinate */
    u8 r;     /* 0x0C: Red channel */
    u8 g;     /* 0x0D: Green channel */
    u8 b;     /* 0x0E: Blue channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhDrndVtx;

/* Leading world position, yaw, and vehicle type of the active player/vehicle record at gBhState_0019. */
typedef struct BhDrndPlayerState {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    s16 yaw;       /* 0x06: World yaw angle */
    u8 data_08[18];/* 0x08..0x19: Intermediate kinematics and orientation bytes */
    u8 vehicle_id; /* 0x1A: Active vehicle type index (0 = on foot) */
} BhDrndPlayerState;

/* Leading world position prefix passed to DestructiblesAnd_096. */
typedef struct BhDrndTargetPos {
    s16 pos_x; /* 0x00: Target X coordinate */
    s16 pos_y; /* 0x02: Target Y coordinate */
    s16 pos_z; /* 0x04: Target Z coordinate */
} BhDrndTargetPos;

/* 0x1C-byte boid element inside an ambient flock. */
typedef struct BhDrndFlockBoid {
    s32 pos_x;       /* 0x00: Fixed-point world X (<< 8) */
    s32 pos_y;       /* 0x04: Fixed-point world Y (<< 8) */
    s32 pos_z;       /* 0x08: Fixed-point world Z (<< 8) */
    s32 vel_x;       /* 0x0C: Fixed-point X velocity */
    s32 vel_y;       /* 0x10: Fixed-point Y velocity */
    s32 vel_z;       /* 0x14: Fixed-point Z velocity */
    s16 wing_phase;  /* 0x18: Wing flap lookup index (0..31) */
    u16 reserved_1A; /* 0x1A: Alignment halfword */
} BhDrndFlockBoid;

/* 0x1C-byte attractor leader at offset 0x1C0 inside an ambient flock. */
typedef struct BhDrndFlockLeader {
    s32 pos_x;       /* 0x00: Fixed-point world X (<< 8) */
    s32 pos_y;       /* 0x04: Fixed-point world Y (<< 8) */
    s32 pos_z;       /* 0x08: Fixed-point world Z (<< 8) */
    s32 vel_x;       /* 0x0C: Fixed-point X velocity */
    s32 vel_y;       /* 0x10: Fixed-point Y velocity */
    s32 vel_z;       /* 0x14: Fixed-point Z velocity */
    s32 reserved_18; /* 0x18: Alignment word */
} BhDrndFlockLeader;

/* 0x1EC-byte ambient flock record in the 4-entry array ending at gArenaWork_0342. */
typedef struct BhDrndFlock {
    BhDrndFlockBoid boids[BH_DRND_FLOCK_MAX_BOIDS]; /* 0x000..0x1BF: Individual flock members */
    BhDrndFlockLeader leader;                       /* 0x1C0..0x1DB: Flock steering target */
    s32 alt_offset;                                 /* 0x1DC: Fixed-point altitude offset */
    s32 alt_vel;                                    /* 0x1E0: Fixed-point altitude velocity */
    s16 heading;                                    /* 0x1E4: Current leader heading angle */
    s16 count;                                      /* 0x1E6: Active boid count (0 = free slot) */
    s16 turn_timer;                                 /* 0x1E8: Ticks until next heading jitter */
    u16 reserved_1EA;                               /* 0x1EA: Alignment halfword */
} BhDrndFlock;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_RENDER_H */
