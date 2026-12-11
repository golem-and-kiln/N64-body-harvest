#ifndef CUTSCENE_CAMERA_PATHS_DISPATCH_H
#define CUTSCENE_CAMERA_PATHS_DISPATCH_H

#include "common.h"

/* Maximum number of special effect emitter slots in gCsData_0259. */
#define BH_CS_FX_MAX_SLOTS          15

/* Sentinel and linked-list marker values for special effect slots and units. */
#define BH_CS_FX_SLOT_FREE          0xFAU
#define BH_CS_FX_SLOT_NONE          0xFB
#define BH_CS_FX_STOP_SIGNAL        0xF1

#define BH_CS_FX_UNIT_INVALID       (-3)
#define BH_CS_FX_UNIT_END           (-5)
#define BH_CS_FX_UNIT_EMPTY         (-6)

/* Dedicated fixed slot indices for shared particle and multi-unit effects. */
#define BH_CS_FX_SLOT_TYPE_6        0x0BU
#define BH_CS_FX_SLOT_TRIPLE        0x0CU
#define BH_CS_FX_SLOT_DOUBLE        0x0DU
#define BH_CS_FX_SLOT_TYPE_3        0x0EU

/* Tuning thresholds and step constants for fire, smoke, spurt, and generic FX updates. */
#define BH_CS_FX_DUST_SIZE          0x28
#define BH_CS_FX_DUST_SPREAD        0x50U
#define BH_CS_FX_MIN_ALPHA_ALIVE    0x1E
#define BH_CS_FX_SMOKE_PEAK_ALPHA   0xAB
#define BH_CS_FX_SMOKE_FADE_IN      0U
#define BH_CS_FX_SMOKE_FADE_OUT     1U
#define BH_CS_FX_SMOKE_ALPHA_IN     0x13U
#define BH_CS_FX_SMOKE_ALPHA_OUT    0x19U
#define BH_CS_FX_SMOKE_COLOR_DEC    3U

#define BH_CS_FX_FIRE_ANIM_PERIOD   16U
#define BH_CS_FX_FIRE_INF_TIMER     0xFFFFU
#define BH_CS_FX_FIRE_MIN_SIZE      0x1F
#define BH_CS_FX_FIRE_MAX_SMOKE     0x23U
#define BH_CS_FX_FIRE_MAX_EMBERS    0x14U
#define BH_CS_FX_FLAME_G_DEC        2U
#define BH_CS_FX_FLAME_B_DEC        3U

#define BH_CS_FX_SPURT_MIN_Y        2
#define BH_CS_FX_SPURT_MIN_UNITS    4U
#define BH_CS_FX_GRAVITY_TERMINAL   (-0x14)

#define BH_CS_FX_TYPE3_COLOR_BASE   0xAA
#define BH_CS_FX_TYPE3_COLOR_SPAN   85
#define BH_CS_FX_TYPE3_ANIM_PERIOD  8U
#define BH_CS_FX_TYPE6_MIN_VAL      9U
#define BH_CS_FX_TYPE6_MAX_GROW     4U
#define BH_CS_FX_TYPE6_DEC          7U

/* Special effect slot type IDs dispatched across gCsData_0259 in Cs_Task_187. */
typedef enum BhCsEffectType {
    BH_CS_FX_TYPE_FIRE   = 0,
    BH_CS_FX_TYPE_SMOKE  = 1,
    BH_CS_FX_TYPE_SPARKS = 2,
    BH_CS_FX_TYPE_3      = 3, /* Periodic color-cycling particle list at gCsData_0267 */
    BH_CS_FX_TYPE_4      = 4, /* Oscillating signed-offset unit list at gCsData_0266 */
    BH_CS_FX_TYPE_5      = 5, /* Quarter-size random jitter unit list at gCsData_0265 */
    BH_CS_FX_TYPE_6      = 6, /* Expanding/fading unit list at gCsData_0264 */
    BH_CS_FX_TYPE_SPURT  = 7, /* Ballistic droplet spurt emitter */
    BH_CS_FX_TYPE_8      = 8  /* Jet stream effect updated by Cs_Task_204 */
} BhCsEffectType;

/* 0x0C-byte special effect emitter slot entry in gCsData_0259[15]. */
typedef struct BhCsEffectSlot {
    u8 type;          /* Active BhCsEffectType or BH_CS_FX_SLOT_FREE when unused */
    u8 slot_01;       /* Alignment byte at offset 0x01 */
    s16 linked_slot;  /* Paired slot index (e.g. smoke slot) or BH_CS_FX_SLOT_NONE / STOP_SIGNAL */
    u8 unit_count;    /* Number of linked units owned by this slot */
    u8 slot_05;       /* Alignment byte at offset 0x05 */
    s16 head_unit;    /* Index of first unit in gCsData_0270, or BH_CS_FX_UNIT_EMPTY */
    s16 tail_unit;    /* Index of last unit in gCsData_0270, or BH_CS_FX_UNIT_EMPTY */
    s16 aux_unit;     /* Auxiliary anchor unit index at offset 0x0A */
} BhCsEffectSlot;

/* 0x16-byte standard particle unit layout in gCsData_0270[200]. */
typedef struct BhCsEffectUnit {
    s16 active;         /* Nonzero while allocated from the unit pool */
    s16 size;           /* Particle scale or radius */
    s16 next_unit;      /* Next unit index in list, or BH_CS_FX_UNIT_END */
    s16 prev_unit;      /* Previous unit index in list */
    s16 pos_x;          /* Scaled world X coordinate (4x) */
    s16 pos_y;          /* Scaled world Y coordinate (4x) */
    s16 pos_z;          /* Scaled world Z coordinate (4x) */
    u8 color_r;         /* Red color channel */
    u8 color_g;         /* Green color channel */
    u8 color_b;         /* Blue color channel */
    u8 alpha;           /* Opacity / lifetime counter at offset 0x11 */
    u8 phase_12;        /* Fade phase (smoke), animation frame (type 3), or state counter */
    u8 timer_13;        /* Countdown timer (type 3) or size growth step (type 6) */
    u8 follow_offset;   /* When 1, applies gCsData_0258 delta in Cs_Task_182 */
    u8 data_15;         /* Extra unit byte at offset 0x15 */
} BhCsEffectUnit;

/* 0x16-byte fire emitter controller unit layout (2nd unit in a fire slot). */
typedef struct BhCsFireCtrlUnit {
    s16 active;         /* Nonzero while allocated */
    s16 size;           /* Controller scale slot */
    s16 next_unit;      /* First flame particle unit index */
    s16 prev_unit;      /* Anchor unit index */
    u16 timer;          /* Remaining frames before extinguishing, or BH_CS_FX_FIRE_INF_TIMER */
    s16 target_size;    /* Target fire scale when growing */
    u8 anim_frame;      /* Texture animation frame (0..15) at offset 0x0C */
    s8 jitter_0D;       /* Signed flame vertex jitter offset at offset 0x0D */
    s8 jitter_0E;       /* Signed flame vertex jitter offset at offset 0x0E */
    s8 jitter_0F;       /* Signed flame vertex jitter offset at offset 0x0F */
    s8 jitter_10;       /* Signed flame vertex jitter offset at offset 0x10 */
    u8 data_11[0x05];   /* Unused trailing controller bytes */
} BhCsFireCtrlUnit;

/* 0x16-byte flame particle unit layout with signed corner offsets in bytes 0x12..0x15. */
typedef struct BhCsFlameUnit {
    s16 active;         /* Nonzero while allocated */
    s16 size;           /* Flame quad scale */
    s16 next_unit;      /* Next flame unit index */
    s16 prev_unit;      /* Previous unit index */
    s16 pos_x;          /* Scaled world X coordinate */
    s16 pos_y;          /* Scaled world Y coordinate */
    s16 pos_z;          /* Scaled world Z coordinate */
    u8 color_r;         /* Red color channel */
    u8 color_g;         /* Green color channel */
    u8 color_b;         /* Blue color channel */
    u8 alpha;           /* Remaining opacity/life at offset 0x11 */
    s8 quad_dx0;        /* Random quad corner offset 0 at offset 0x12 */
    s8 quad_dy0;        /* Random quad corner offset 1 at offset 0x13 */
    s8 quad_dx1;        /* Random quad corner offset 2 at offset 0x14 */
    s8 quad_dy1;        /* Random quad corner offset 3 at offset 0x15 */
} BhCsFlameUnit;

/* 0x16-byte oscillating unit layout used by effect type 4 (Cs_Task_183). */
typedef struct BhCsOscUnit {
    s16 active;         /* Nonzero while allocated */
    s16 size;           /* Unit scale */
    s16 next_unit;      /* Next unit index */
    s16 prev_unit;      /* Previous unit index */
    s16 pos_x;          /* Scaled world X coordinate */
    s16 pos_y;          /* Scaled world Y coordinate */
    s16 pos_z;          /* Scaled world Z coordinate */
    u8 data_0E[0x04];   /* Intermediate color/state bytes */
    s8 offset_val;      /* Signed oscillating offset at offset 0x12 */
    s8 limit_val;       /* Signed oscillation bound at offset 0x13 */
    u8 dir_flag;        /* Direction state (0 = increasing, 1 = decreasing) at offset 0x14 */
    u8 data_15;         /* Trailing byte at offset 0x15 */
} BhCsOscUnit;

/* 0x16-byte jitter unit layout used by effect type 5 (Cs_Task_184). */
typedef struct BhCsJitterUnit {
    s16 active;         /* Nonzero while allocated */
    s16 size;           /* Base scale used to compute quarter-size jitter */
    s16 next_unit;      /* Next unit index */
    s16 prev_unit;      /* Previous unit index */
    u8 data_08[0x09];   /* Position and RGB bytes */
    s8 jitter_11;       /* Random quarter-size offset at offset 0x11 */
    s8 jitter_12;       /* Random quarter-size offset at offset 0x12 */
    s8 jitter_13;       /* Random quarter-size offset at offset 0x13 */
    s8 jitter_14;       /* Random quarter-size offset at offset 0x14 */
    u8 data_15;         /* Trailing byte at offset 0x15 */
} BhCsJitterUnit;

/* 0x16-byte spurt emitter controller unit layout (2nd unit in a spurt slot). */
typedef struct BhCsSpurtCtrlUnit {
    s16 active;         /* Nonzero while allocated */
    s16 size;           /* Controller scale slot */
    s16 next_unit;      /* First ballistic droplet unit index */
    s16 prev_unit;      /* Anchor unit index */
    u8 data_08[0x05];   /* Emitter velocity and spread parameters */
    u8 burst_count;     /* Remaining droplets to emit at offset 0x0D */
    u16 spawn_delay;    /* Delay frames before next droplet burst at offset 0x0E */
    u8 data_10[0x06];   /* Trailing spurt configuration bytes */
} BhCsSpurtCtrlUnit;

/* 0x16-byte ballistic droplet unit layout used by spurt effects (Cs_Task_186). */
typedef struct BhCsSpurtDropUnit {
    s16 active;         /* Nonzero while allocated */
    s16 size;           /* Droplet scale */
    s16 next_unit;      /* Next droplet unit index */
    s16 prev_unit;      /* Previous unit index */
    s16 pos_x;          /* Scaled world X coordinate */
    s16 pos_y;          /* Scaled world Y coordinate */
    s16 pos_z;          /* Scaled world Z coordinate */
    u8 data_0E[0x03];   /* Unused color bytes */
    u8 alpha;           /* Droplet opacity passed to Cs_Task_175 at offset 0x11 */
    s8 vel_x;           /* X velocity step at offset 0x12 */
    s8 vel_y;           /* Y velocity step (subject to gravity) at offset 0x13 */
    s8 vel_z;           /* Z velocity step at offset 0x14 */
    u8 data_15;         /* Trailing byte at offset 0x15 */
} BhCsSpurtDropUnit;

/* 0x16-byte parent/child linked unit layout used by Cs_Task_190. */
typedef struct BhCsLinkedUnit {
    s16 active;         /* Nonzero while allocated */
    s16 size;           /* Unit scale */
    s16 next_unit;      /* Next unit index */
    s16 prev_unit;      /* Previous unit index */
    u8 data_08[0x06];   /* Position bytes */
    s16 child_unit;     /* Linked double-effect unit index at offset 0x0E */
    u8 data_10[0x06];   /* Trailing unit bytes */
} BhCsLinkedUnit;

#endif /* CUTSCENE_CAMERA_PATHS_DISPATCH_H */
