#ifndef CUTSCENE_CAMERA_PATHS_UPDATE_H
#define CUTSCENE_CAMERA_PATHS_UPDATE_H

#include "common.h"

/* Effect system pool limits and sentinel IDs in gCsData_0259 and gCsData_0270. */
#define BH_CS_FX_INVALID_ID         0xFBU
#define BH_CS_FX_FREE_SLOT          0xFAU
#define BH_CS_FX_UNIT_ALLOC_FAIL    (-3)
#define BH_CS_FX_UNIT_HEAD          (-4)
#define BH_CS_FX_UNIT_TAIL          (-5)
#define BH_CS_FX_UNIT_NONE          (-6)

/* Effect type IDs passed to Cs_Task_155 and Cs_Task_157 / Cs_Task_159. */
typedef enum BhCsFxType {
    BH_CS_FX_TYPE_FIRE       = 0,
    BH_CS_FX_TYPE_FIRE_TRAIL = 1,
    BH_CS_FX_TYPE_SPARKS     = 2,
    BH_CS_FX_TYPE_SPURT      = 7,
    BH_CS_FX_TYPE_RING       = 0x0B,
    BH_CS_FX_TYPE_BURST      = 0x0C,
    BH_CS_FX_TYPE_GLOW       = 0x0D,
    BH_CS_FX_TYPE_DEBRIS     = 0x0E
} BhCsFxType;

/* Bitmasks, coordinate scale, and unit update parameters. */
#define BH_CS_U8_MASK               0xFF
#define BH_CS_U16_MASK              0xFFFF
#define BH_CS_FX_COORD_SCALE        4
#define BH_CS_FX_UNIT_MODE_GATHER   2U
#define BH_CS_FX_ALPHA_BOOST_LIMIT  0xEB
#define BH_CS_FX_ALPHA_BOOST_STEP   0x14U
#define BH_CS_FX_SPARK_MIN_ALPHA    0x0F
#define BH_CS_FX_MIN_ACTIVE_UNITS   3
#define BH_CS_FX_SPARK_FADE_STEP    0x0BU
#define BH_CS_FX_SPARK_ALPHA_DECAY  0x0AU
#define BH_CS_FX_FLOOR_Y            2
#define BH_CS_FX_GRAVITY_CLAMP      (-0x13)
#define BH_CS_FX_GRAVITY_MIN        (-0x14)
#define BH_CS_FX_GATHER_COLOR_RANGE 55
#define BH_CS_FX_GATHER_COLOR_BASE  0xC8

/* Smoke and ember spawning constants (Cs_Task_168, Cs_Task_169). */
#define BH_CS_FX_SMOKE_ALPHA_RANGE  50
#define BH_CS_FX_SMOKE_ALPHA_BASE   0x5A
#define BH_CS_FX_EMBER_LIFE_RANGE   5
#define BH_CS_FX_EMBER_Y_RANGE      10
#define BH_CS_FX_EMBER_ALPHA        0x3CU
#define BH_CS_FX_EMBER_COLOR_RANGE  30
#define BH_CS_FX_EMBER_R_BASE       0xB4
#define BH_CS_FX_EMBER_GB_BASE      0xA0

/* Fire, glow, burst, spurt, and debris creation constants (Cs_Task_171..178). */
#define BH_CS_FX_FIRE_FULL_SCALE    0xFFFFU
#define BH_CS_FX_FIRE_SCALE_DIV     16
#define BH_CS_FX_FIRE_MIN_SCALE     0x10
#define BH_CS_FX_FIRE_MIN_INTENSITY 0x18
#define BH_CS_FX_COLOR_MAX          0xFF
#define BH_CS_FX_COLOR_WHITE        0xFFU
#define BH_CS_FX_COLOR_BOOST_DIV    3

#define BH_CS_FX_GLOW_LIFE_SCALE    0.9
#define BH_CS_FX_GLOW_FADE_STEP     0x0F

#define BH_CS_FX_BURST_R1           0xF0U
#define BH_CS_FX_BURST_G1           0xC8U
#define BH_CS_FX_BURST_B1           0x64U
#define BH_CS_FX_BURST_R2           0xFFU
#define BH_CS_FX_BURST_G2           0xB4U
#define BH_CS_FX_BURST_B2           0x46U
#define BH_CS_FX_BURST_ALPHA        0x32U
#define BH_CS_FX_BURST_FLAG         1U

#define BH_CS_FX_SPURT_JITTER_DIV   255.0
#define BH_CS_FX_SIGN_FLIP_MOD      21
#define BH_CS_FX_SIGN_FLIP_HALF     0x0A
#define BH_CS_FX_SPURT_SPEED_DIV    4
#define BH_CS_FX_SPURT_COLOR_BIAS   0x78
#define BH_CS_FX_SPURT_MAX_COUNT    0x4CU
#define BH_CS_FX_SPURT_CLAMP_COUNT  0x4BU

#define BH_CS_FX_SPLASH_DIR_Y       0x78
#define BH_CS_FX_SPLASH_SPEED       0x28U
#define BH_CS_FX_SPLASH_LIFE        8U
#define BH_CS_FX_SPLASH_COUNT       0x1EU
#define BH_CS_FX_SPLASH_SPREAD      0x96U
#define BH_CS_FX_SPLASH_R           0xAAU
#define BH_CS_FX_SPLASH_G           0xB4U
#define BH_CS_FX_SPLASH_B           0xFFU
#define BH_CS_FX_SPLASH_EMIT_FLAG   0x78U

#define BH_CS_FX_DEBRIS_STYLE_MOD   8
#define BH_CS_FX_DEBRIS_VEL_RANGE   70
#define BH_CS_FX_DEBRIS_VEL_BASE    0x37
#define BH_CS_FX_SIGN_MOD_20        20
#define BH_CS_FX_SIGN_HALF_20       0x0A
#define BH_CS_FX_DEBRIS_VEL_Y_RANGE 60
#define BH_CS_FX_DEBRIS_VEL_Y_BASE  0x41
#define BH_CS_FX_DEBRIS_SPREAD_BASE 0x46
#define BH_CS_FX_DEBRIS_SPARK_SPEED 0x1EU
#define BH_CS_FX_DEBRIS_COUNT_RANGE 3
#define BH_CS_FX_DEBRIS_COUNT_BASE  3
#define BH_CS_FX_DEBRIS_LIFE        0x0AU
#define BH_CS_FX_DEBRIS_R           0xC8U
#define BH_CS_FX_DEBRIS_G           0xC8U
#define BH_CS_FX_DEBRIS_B           0xFFU

/* 0x0C-byte special effect system descriptor stored in the pool at gCsData_0259. */
typedef struct BhCsFxSystem {
    u8 type;          /* Effect type ID (0xFA = free slot) at offset 0x00 */
    u8 slot_01;       /* Alignment byte at offset 0x01 */
    s16 linked_fx_id; /* Linked secondary effect system index at offset 0x02 */
    u8 unit_count;    /* Active unit count in linked list at offset 0x04 */
    u8 slot_05;       /* Alignment byte at offset 0x05 */
    s16 head_unit;    /* Head unit index (-6 when empty) at offset 0x06 */
    s16 tail_unit;    /* Tail unit index (-6 when empty) at offset 0x08 */
    s16 primary_unit; /* Primary emitter unit index at offset 0x0A */
} BhCsFxSystem;

/* 0x16-byte particle/spark effect unit with signed 3D velocity at gCsData_0270. */
typedef struct BhCsFxUnit {
    s16 active;         /* Nonzero when unit is allocated at offset 0x00 */
    s16 life_or_scale;  /* Unit lifetime or scale parameter at offset 0x02 */
    s16 next_unit;      /* Next unit index (-5 = tail) at offset 0x04 */
    s16 prev_unit;      /* Previous unit index (-4 = head) at offset 0x06 */
    s16 pos_x;          /* Fixed-point world X position at offset 0x08 */
    s16 pos_y;          /* Fixed-point world Y position at offset 0x0A */
    s16 pos_z;          /* Fixed-point world Z position at offset 0x0C */
    s8 vel_x;           /* X velocity step at offset 0x0E */
    s8 vel_y;           /* Y velocity step at offset 0x0F */
    s8 vel_z;           /* Z velocity step at offset 0x10 */
    u8 alpha_or_timer;  /* Alpha or decay timer at offset 0x11 */
    u8 state_or_step;   /* Update mode or frame counter at offset 0x12 */
    u8 data_13;         /* Auxiliary byte at offset 0x13 */
    u8 data_14;         /* Auxiliary byte at offset 0x14 */
    u8 data_15;         /* Auxiliary byte at offset 0x15 */
} BhCsFxUnit;

/* 0x16-byte color/fade effect unit overlay sharing the gCsData_0270 pool stride. */
typedef struct BhCsFxColorUnit {
    s16 active;        /* Nonzero when unit is allocated at offset 0x00 */
    s16 life_or_scale; /* Unit lifetime or scale parameter at offset 0x02 */
    s16 next_unit;     /* Next unit index (-5 = tail) at offset 0x04 */
    s16 prev_unit;     /* Previous unit index (-4 = head) at offset 0x06 */
    s16 pos_x;         /* Fixed-point world X position at offset 0x08 */
    s16 pos_y;         /* Fixed-point world Y position at offset 0x0A */
    s16 pos_z;         /* Fixed-point world Z position at offset 0x0C */
    u8 color_r;        /* Primary red channel at offset 0x0E */
    u8 color_g;        /* Primary green channel at offset 0x0F */
    u8 color_b;        /* Primary blue channel at offset 0x10 */
    u8 aux_r;          /* Secondary red channel or alpha at offset 0x11 */
    u8 aux_g;          /* Secondary green channel or phase at offset 0x12 */
    u8 aux_b;          /* Secondary blue channel or fade step at offset 0x13 */
    u8 aux_a;          /* Extra alpha/timer byte at offset 0x14 */
    u8 aux_flag;       /* Effect behavior flag byte at offset 0x15 */
} BhCsFxColorUnit;

/* 0x16-byte fire companion config unit allocated as the second unit in Cs_Task_171. */
typedef struct BhCsFxFireConfigUnit {
    s16 active;        /* Nonzero when unit is allocated at offset 0x00 */
    s16 life_or_scale; /* Unit lifetime or scale parameter at offset 0x02 */
    s16 next_unit;     /* Next unit index at offset 0x04 */
    s16 prev_unit;     /* Previous unit index at offset 0x06 */
    s16 param_08;      /* Secondary fire parameter at offset 0x08 */
    s16 intensity;     /* Clamped fire intensity at offset 0x0A */
    u8 state_0C;       /* Fire sub-state byte at offset 0x0C */
    u8 data_0D[9];     /* Remaining unused unit payload bytes at 0x0D..0x15 */
} BhCsFxFireConfigUnit;

/* 0x16-byte burst unit storing a child glow unit index in Cs_Task_173. */
typedef struct BhCsFxBurstUnit {
    s16 active;        /* Nonzero when unit is allocated at offset 0x00 */
    s16 life_or_scale; /* Burst radius at offset 0x02 */
    s16 next_unit;     /* Next unit index at offset 0x04 */
    s16 prev_unit;     /* Previous unit index at offset 0x06 */
    s16 pos_x;         /* Fixed-point world X position at offset 0x08 */
    s16 pos_y;         /* Fixed-point world Y position at offset 0x0A */
    s16 pos_z;         /* Fixed-point world Z position at offset 0x0C */
    s16 child_unit;    /* Paired glow unit index from Cs_Task_172 at offset 0x0E */
    u8 slot_10;        /* Unused byte at offset 0x10 */
    s8 spread_a;       /* Random offset parameter A at offset 0x11 */
    s8 spread_b;       /* Random offset parameter B at offset 0x12 */
    s8 spread_c;       /* Random offset parameter C at offset 0x13 */
    s8 spread_d;       /* Random offset parameter D at offset 0x14 */
    u8 slot_15;        /* Unused byte at offset 0x15 */
} BhCsFxBurstUnit;

/* 0x16-byte spurt emitter configuration unit used by Cs_Task_174 and Cs_Task_176. */
typedef struct BhCsFxCompanionUnit {
    s16 active;        /* Nonzero when unit is allocated at offset 0x00 */
    s16 life_or_scale; /* Unit lifetime or scale parameter at offset 0x02 */
    s16 next_unit;     /* Next unit index at offset 0x04 */
    s16 prev_unit;     /* Previous unit index at offset 0x06 */
    s8 dir_x;          /* Base emission X direction at offset 0x08 */
    s8 dir_y;          /* Base emission Y direction at offset 0x09 */
    s8 dir_z;          /* Base emission Z direction at offset 0x0A */
    u8 speed;          /* Base emission speed at offset 0x0B */
    u8 spread;         /* Random directional spread at offset 0x0C */
    u8 spawn_count;    /* Clamped particle count at offset 0x0D */
    s16 sub_timer;     /* Emission sub-timer at offset 0x0E */
    u8 emit_flag;      /* Particle flag propagated to spawned units at offset 0x10 */
    u8 data_11[5];     /* Remaining unused unit payload bytes at 0x11..0x15 */
} BhCsFxCompanionUnit;

/* 0x16-byte spawned spurt particle unit populated in Cs_Task_174. */
typedef struct BhCsFxSpurtParticle {
    s16 active;        /* Nonzero when unit is allocated at offset 0x00 */
    s16 life_or_scale; /* Randomized particle lifetime at offset 0x02 */
    s16 next_unit;     /* Next unit index at offset 0x04 */
    s16 prev_unit;     /* Previous unit index at offset 0x06 */
    s16 pos_x;         /* Fixed-point world X position at offset 0x08 */
    s16 pos_y;         /* Fixed-point world Y position at offset 0x0A */
    s16 pos_z;         /* Fixed-point world Z position at offset 0x0C */
    u8 data_0E[3];     /* Unreferenced color/offset bytes at 0x0E..0x10 */
    u8 emit_flag;      /* Emission flag copied from companion unit at offset 0x11 */
    s8 vel_x;          /* Jittered X velocity at offset 0x12 */
    s8 vel_y;          /* Jittered Y velocity at offset 0x13 */
    s8 vel_z;          /* Jittered Z velocity at offset 0x14 */
    u8 slot_15;        /* Unused byte at offset 0x15 */
} BhCsFxSpurtParticle;

#endif /* CUTSCENE_CAMERA_PATHS_UPDATE_H */
