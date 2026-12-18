#ifndef RENDER_HUD_AND_LIGHTING_OPS_H
#define RENDER_HUD_AND_LIGHTING_OPS_H

#include "common.h"

/* Effect pool types, slot limits, and linked-list sentinels. */
#define BH_HUD_OPS_POOL_DYNAMIC          0
#define BH_HUD_OPS_POOL_PERMANENT        1
#define BH_HUD_OPS_TYPE_TRAIL            3U
#define BH_HUD_OPS_TYPE_SPURT            4U
#define BH_HUD_OPS_PERM_DECAL_SLOT       3U
#define BH_HUD_OPS_PERM_LIGHT_SLOT       4U
#define BH_HUD_OPS_MAX_DYN_SLOTS         0x1EU
#define BH_HUD_OPS_SLOT_NONE             0xFBU
#define BH_HUD_OPS_UNIT_INVALID          (-3)
#define BH_HUD_OPS_UNIT_LIST_TAIL        (-5)
#define BH_HUD_OPS_UNIT_LIST_EMPTY       (-6)
#define BH_HUD_OPS_REF_UNIT_DEFAULT      (-8)
#define BH_HUD_OPS_BYTE_MASK             0xFFU
#define BH_HUD_OPS_K0_PHYS_MASK          0x1FFFFFFFU

/* System load throttling levels (gArenaWork_0410 / gArenaWork_0411). */
#define BH_HUD_OPS_LOAD_NONE             0U
#define BH_HUD_OPS_LOAD_MEDIUM           1U
#define BH_HUD_OPS_LOAD_HIGH             2U

/* Smoke trail constants (HudAnd_025 - HudAnd_028). */
#define BH_HUD_OPS_TRAIL_THROTTLE_MOD    10
#define BH_HUD_OPS_TRAIL_THROTTLE_CUT    5
#define BH_HUD_OPS_TRAIL_DEFAULT_RGB     0xC8U
#define BH_HUD_OPS_TRAIL_DEFAULT_FADE    0x64U
#define BH_HUD_OPS_TRAIL_SCALE_MOD       15
#define BH_HUD_OPS_TRAIL_SCALE_BASE      0x1E
#define BH_HUD_OPS_TRAIL_ALPHA_INIT      0xFAU
#define BH_HUD_OPS_TRAIL_ALPHA_MIN       0x0A
#define BH_HUD_OPS_TRAIL_ALPHA_STEP      9U
#define BH_HUD_OPS_TRAIL_MAX_AGE         0x23
#define BH_HUD_OPS_TRAIL_TILE_DIM        0x20U
#define BH_HUD_OPS_TRAIL_VTX_PER_QUAD    4

/* Ground decal / scorch splatter constants (HudAnd_029 - HudAnd_031). */
#define BH_HUD_OPS_DECAL_MAX_UNITS       0x41U
#define BH_HUD_OPS_DECAL_ALPHA_MIN       9U
#define BH_HUD_OPS_DECAL_ALPHA_STEP      7U
#define BH_HUD_OPS_DECAL_GROW_TICKS      4U
#define BH_HUD_OPS_DECAL_VTX_PER_FAN     5
#define BH_HUD_OPS_DECAL_TC_HALF         0x400
#define BH_HUD_OPS_DECAL_TC_MAX          0x800
#define BH_HUD_OPS_WORLD_SCALE           4.0f
#define BH_HUD_OPS_CAM_YAW_OFFSET        0x4000

/* Spurt particle constants (HudAnd_032 - HudAnd_035). */
#define BH_HUD_OPS_SPURT_MOD_9           9
#define BH_HUD_OPS_SPURT_CUTOFF_3        3
#define BH_HUD_OPS_SPURT_MOD_10          10
#define BH_HUD_OPS_SPURT_SPREAD_DIV      255.0
#define BH_HUD_OPS_SPURT_SIGN_MOD        21
#define BH_HUD_OPS_SPURT_SIGN_THRESH     10
#define BH_HUD_OPS_SPURT_VIS_RADIUS      0x200U
#define BH_HUD_OPS_SPURT_COLOR_FLOOR     0x78
#define BH_HUD_OPS_SPURT_MAX_BURSTS      0x96U
#define BH_HUD_OPS_SPURT_SPLASH_ARG      0x32
#define BH_HUD_OPS_SPURT_GRAV_FLOOR      (-0x13)
#define BH_HUD_OPS_SPURT_VEL_Y_MIN       (-0x14)
#define BH_HUD_OPS_SPURT_MIN_KEEP_UNITS  4U
#define BH_HUD_OPS_SPURT_MIN_ALIVE_UNITS 3U
#define BH_HUD_OPS_SPURT_BURST_MOD       3
#define BH_HUD_OPS_SPURT_BURST_BASE      2
#define BH_HUD_OPS_SPURT_WAVE_KIND       6
#define BH_HUD_OPS_SPURT_VTX_BUDGET_MAX  0x28B
#define BH_HUD_OPS_SPURT_TC_MAX          0x400
#define BH_HUD_OPS_SPURT_VTX_PER_QUAD    4

/* F3DEX / RDP display list opcodes and state words. */
#define BH_HUD_OPS_DL_VTX_4              0x0400103FU
#define BH_HUD_OPS_DL_VTX_5              0x0400144FU
#define BH_HUD_OPS_DL_TRI2_A             0xB1000206U
#define BH_HUD_OPS_DL_TRI2_A_W1          0x00060204U
#define BH_HUD_OPS_DL_TRI2_DECAL_0       0xB1000208U
#define BH_HUD_OPS_DL_TRI2_DECAL_0_W1    0x00000806U
#define BH_HUD_OPS_DL_TRI2_DECAL_1       0xB1040802U
#define BH_HUD_OPS_DL_TRI2_DECAL_1_W1    0x00080406U
#define BH_HUD_OPS_DL_CLR_GEOMMODE       0xB6000000U
#define BH_HUD_OPS_DL_SET_GEOMMODE       0xB7000000U
#define BH_HUD_OPS_DL_SETOTHERMODE_L     0xB900031DU
#define BH_HUD_OPS_DL_SETOTHERMODE_H_06  0xBA000602U
#define BH_HUD_OPS_DL_SETOTHERMODE_H_0C  0xBA000C02U
#define BH_HUD_OPS_DL_SETOTHERMODE_H_0E  0xBA000E02U
#define BH_HUD_OPS_DL_SETOTHERMODE_H_13  0xBA001301U
#define BH_HUD_OPS_DL_SETOTHERMODE_H_14  0xBA001402U
#define BH_HUD_OPS_DL_SP_TEXTURE_ON      0xBB000001U
#define BH_HUD_OPS_DL_SP_TEXTURE_SCALE   0x80008000U
#define BH_HUD_OPS_DL_LOADSYNC           0xE6000000U
#define BH_HUD_OPS_DL_PIPESYNC           0xE7000000U
#define BH_HUD_OPS_DL_SETTILESIZE        0xF2000000U
#define BH_HUD_OPS_DL_LOADBLOCK          0xF3000000U
#define BH_HUD_OPS_DL_SETTILE_LOAD_IA8   0xF5900000U
#define BH_HUD_OPS_DL_SETTILE_LOAD_4B    0xF5700000U
#define BH_HUD_OPS_DL_SETTILE_DRAW_32    0xF5800400U
#define BH_HUD_OPS_DL_SETTILE_DRAW_16    0xF5680400U
#define BH_HUD_OPS_DL_SETPRIMCOLOR       0xFA000000U
#define BH_HUD_OPS_DL_SETENVCOLOR        0xFB000000U
#define BH_HUD_OPS_DL_COMBINE_TRAIL_W0   0xFCFF99FFU
#define BH_HUD_OPS_DL_COMBINE_TRAIL_W1   0xFF327F3FU
#define BH_HUD_OPS_DL_COMBINE_SPURT_W0   0xFC30B261U
#define BH_HUD_OPS_DL_COMBINE_SPURT_W1   0x5566FF7FU
#define BH_HUD_OPS_DL_SETTIMG_IA8        0xFD900000U
#define BH_HUD_OPS_DL_SETTIMG_4B         0xFD700000U

/* Union for converting between 32-bit guest addresses, host pointers, and slot return pointers. */
typedef union BhHudOpsAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    s16 *s16_ptr;
} BhHudOpsAddrConv;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhHudOpsGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / segment address */
} BhHudOpsGfxCmd;

/* 16-byte F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhHudOpsVtx {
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
} BhHudOpsVtx;

/* 0x0C-byte dynamic effect slot header in gArenaWork_0364. */
typedef struct BhHudOpsEffectSlot {
    u8 effect_type;      /* 0x00: Effect archetype ID (3 = trail, 4 = spurt) */
    u8 flags;            /* 0x01: Active/state flags */
    s16 parent_unit_idx; /* 0x02: Linked parent unit index */
    u8 unit_count;       /* 0x04: Active unit count in slot */
    u8 slot_05;          /* 0x05: Alignment header byte */
    s16 head_idx;        /* 0x06: Head unit index (-6 when empty) */
    s16 tail_idx;        /* 0x08: Tail unit index (-6 when empty) */
    s16 anchor_idx;      /* 0x0A: Anchor unit index */
} BhHudOpsEffectSlot;

/* 0x14-byte payload for smoke trail head unit 0 (HudAnd_025 - HudAnd_027). */
typedef struct BhHudOpsTrailHeadPayload {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 color_r;    /* 0x06: Initial puff red channel */
    u8 color_g;    /* 0x07: Initial puff green channel */
    u8 color_b;    /* 0x08: Initial puff blue channel */
    u8 fade_r;     /* 0x09: Target fade red channel */
    u8 fade_g;     /* 0x0A: Target fade green channel */
    u8 fade_b;     /* 0x0B: Target fade blue channel */
    u8 tail_0C[8]; /* 0x0C..0x13: Remaining payload bytes */
} BhHudOpsTrailHeadPayload;

/* 0x14-byte payload for smoke trail puff units (HudAnd_026 - HudAnd_028). */
typedef struct BhHudOpsTrailPuffPayload {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 color_r;    /* 0x06: Current red channel */
    u8 color_g;    /* 0x07: Current green channel */
    u8 color_b;    /* 0x08: Current blue channel */
    u8 alpha;      /* 0x09: Current puff alpha */
    u8 age;        /* 0x0A: Elapsed puff age ticks */
    u8 tail_0B[9]; /* 0x0B..0x13: Remaining payload bytes */
} BhHudOpsTrailPuffPayload;

/* 0x14-byte payload view for target RGB bytes at payload offset 0x00 (HudAnd_025). */
typedef struct BhHudOpsTrailTargetPayload {
    u8 target_r;   /* 0x00: Target red channel copied from linked color unit */
    u8 target_g;   /* 0x01: Target green channel copied from linked color unit */
    u8 target_b;   /* 0x02: Target blue channel copied from linked color unit */
    u8 tail_03[17]; /* 0x03..0x13: Remaining payload bytes */
} BhHudOpsTrailTargetPayload;

/* 0x14-byte payload for ground decal units (HudAnd_029 - HudAnd_031). */
typedef struct BhHudOpsDecalPayload {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 color_r;    /* 0x06: Red vertex channel */
    u8 color_g;    /* 0x07: Green vertex channel */
    u8 color_b;    /* 0x08: Blue vertex channel */
    u8 age;        /* 0x09: Elapsed growth ticks */
    u8 alpha;      /* 0x0A: Current decal alpha */
    u8 grow_step;  /* 0x0B: Scale step added during grow-in ticks */
    u8 on_water;   /* 0x0C: 1 when clamped to water surface, 0 on terrain */
    u8 tail_0D[7]; /* 0x0D..0x13: Remaining payload bytes */
} BhHudOpsDecalPayload;

/* 0x14-byte payload for spurt head unit 0 (HudAnd_032 - HudAnd_035). */
typedef struct BhHudOpsSpurtHeadPayload {
    s16 pos_x;     /* 0x00: Origin world X coordinate */
    s16 pos_y;     /* 0x02: Origin world Y coordinate */
    s16 pos_z;     /* 0x04: Origin world Z coordinate */
    u8 color_r;    /* 0x06: Primary red channel */
    u8 color_g;    /* 0x07: Primary green channel */
    u8 color_b;    /* 0x08: Primary blue channel */
    u8 env_r;      /* 0x09: Environment red channel (clamped primary - 0x78) */
    u8 env_g;      /* 0x0A: Environment green channel (clamped primary - 0x78) */
    u8 env_b;      /* 0x0B: Environment blue channel (clamped primary - 0x78) */
    u8 splat_flag; /* 0x0C: Ground decal flag (0 = emit ground decals) */
    u8 tail_0D[7]; /* 0x0D..0x13: Remaining payload bytes */
} BhHudOpsSpurtHeadPayload;

/* 0x14-byte payload for spurt emitter unit 1 (HudAnd_032 - HudAnd_035). */
typedef struct BhHudOpsSpurtEmitPayload {
    s8 dir_x;            /* 0x00: Base direction X component */
    s8 dir_y;            /* 0x01: Base direction Y component */
    s8 dir_z;            /* 0x02: Base direction Z component */
    u8 speed;            /* 0x03: Launch speed parameter */
    u8 spread;           /* 0x04: Directional spread parameter */
    u8 remaining_bursts; /* 0x05: Remaining particles left to spawn */
    u16 delay_ticks;     /* 0x06..0x07: Ticks before particle emission/render begins */
    u8 alpha;            /* 0x08: Particle alpha assigned to spawned drops */
    u8 tail_09[11];      /* 0x09..0x13: Remaining payload bytes */
} BhHudOpsSpurtEmitPayload;

/* 0x14-byte payload for individual spurt particle units (HudAnd_032, HudAnd_034, HudAnd_035). */
typedef struct BhHudOpsSpurtPartPayload {
    s16 pos_x;     /* 0x00: Particle world X coordinate */
    s16 pos_y;     /* 0x02: Particle world Y coordinate */
    s16 pos_z;     /* 0x04: Particle world Z coordinate */
    u8 slot_06[3]; /* 0x06..0x08: Unused particle bytes */
    u8 alpha;      /* 0x09: Particle alpha */
    s8 vel_x;      /* 0x0A: Particle X velocity */
    s8 vel_y;      /* 0x0B: Particle Y velocity */
    s8 vel_z;      /* 0x0C: Particle Z velocity */
    u8 tail_0D[7]; /* 0x0D..0x13: Remaining payload bytes */
} BhHudOpsSpurtPartPayload;

/* 0x14-byte payload for point light marker units (HudAnd_036). */
typedef struct BhHudOpsLightPayload {
    s16 pos_x;     /* 0x00: World X coordinate */
    s16 pos_y;     /* 0x02: World Y coordinate */
    s16 pos_z;     /* 0x04: World Z coordinate */
    u8 color_r;    /* 0x06: Red channel */
    u8 color_g;    /* 0x07: Green channel */
    u8 color_b;    /* 0x08: Blue channel */
    u8 intensity;  /* 0x09: Initial intensity/scale byte */
    u8 state_0A;   /* 0x0A: Light state/timer byte */
    u8 alpha;      /* 0x0B: Light alpha/falloff byte */
    u8 light_active_flag; /* 0x0C: Light active/fade flag */
    u8 tail_0D[7]; /* 0x0D..0x13: Remaining payload bytes */
} BhHudOpsLightPayload;

/* 0x14-byte overlay union for effect unit payloads at offset 0x08. */
typedef union BhHudOpsUnitPayload {
    BhHudOpsTrailHeadPayload trail_head;
    BhHudOpsTrailPuffPayload trail_puff;
    BhHudOpsTrailTargetPayload trail_target;
    BhHudOpsDecalPayload decal;
    BhHudOpsSpurtHeadPayload spurt_head;
    BhHudOpsSpurtEmitPayload spurt_emit;
    BhHudOpsSpurtPartPayload spurt_part;
    BhHudOpsLightPayload light;
} BhHudOpsUnitPayload;

/* 0x1C-byte shared particle/effect unit record in gArenaWork_0024. */
typedef struct BhHudOpsUnit {
    u8 flags;                    /* 0x00: Allocation and mode flags */
    u8 effect_id;                /* 0x01: Owning effect slot index */
    s16 scale;                   /* 0x02: Particle/decal size */
    s16 next_idx;                /* 0x04: Next unit index in linked list */
    s16 prev_idx;                /* 0x06: Previous unit index in linked list */
    BhHudOpsUnitPayload payload; /* 0x08..0x1B: Variant-specific payload */
} BhHudOpsUnit;

#endif /* RENDER_HUD_AND_LIGHTING_OPS_H */
