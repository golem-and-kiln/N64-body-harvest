#ifndef ERAS_ERA_GREECE_DISPATCH_H
#define ERAS_ERA_GREECE_DISPATCH_H

#include "common.h"

/* Actor state bitflags in BhGreeceActor.flags (offset 0x20). */
#define BH_GREECE_FLAG_INITIALIZED          0x00100000U /* Sub-entity initialization complete bit */

/* Phase timer thresholds and pitch/oscillation parameters for Greece_Task_063. */
#define BH_GREECE_PHASE_TIMER_INIT          0x010E      /* Initial phase timer set on first tick */
#define BH_GREECE_PHASE_TIMER_ACTIVE_MAX    0x00AB      /* Threshold below which SceneAnd_090 runs */
#define BH_GREECE_PHASE_TIMER_OPEN          0x0051      /* Threshold switching part Y offset and spin mode */
#define BH_GREECE_PHASE_TIMER_SPARK_MIN     0x0029      /* Minimum phase timer for lower-phase sparks */
#define BH_GREECE_PHASE_TIMER_PITCH_UP      0x00BF      /* Threshold below which actor pitch increments */
#define BH_GREECE_PHASE_TIMER_PITCH_DOWN    0x00FA      /* Threshold at/above which actor pitch decrements */
#define BH_GREECE_PITCH_STEP                0x00C8      /* Pitch delta applied per frame */
#define BH_GREECE_BURST_PERIOD_MOD          10          /* Phase modulus for upper-phase burst emission */

/* Articulated part oscillation and joint limits. */
#define BH_GREECE_PART_POS_Y_CLOSED         0x7D00      /* Part Y offset while phase_timer < 0x51 */
#define BH_GREECE_PART_ROT_Y_MAX            0x2710U     /* Maximum part Y rotation angle */
#define BH_GREECE_PART_ROT_Y_STEP           0x03E8U     /* Part Y rotation increment per tick */
#define BH_GREECE_PART_OSC_FREQ             0x4E20U     /* Fixed-16 angular step per tick for spin oscillation */
#define BH_GREECE_PART_OSC_SCALE            2000.0      /* Half-amplitude of part spin oscillation */
#define BH_GREECE_PART_OSC_INVERT_MAX       65535.0     /* Full-turn base used to mirror opposing part spin */
#define BH_GREECE_FIXED16_SCALE             32768.0     /* Fixed-16 trigonometric normalization scale */
#define BH_GREECE_SPARK_VEL_SCALE           100.0       /* Directional horizontal velocity scale for sparks */
#define BH_GREECE_BUILDING_DMG_RADIUS       0x07D0U     /* Radius argument passed to BuildingsAnd_043 */

/* Effect, sound, and particle constants. */
#define BH_GREECE_SPAWN_EFFECT_KIND         8U          /* DestructiblesAnd_035 effect kind on init */
#define BH_GREECE_INIT_SFX_ID               0x11        /* WaveAnd_062 sound ID played on init */
#define BH_GREECE_FRAME_TICK_MASK_7         7U          /* Frame counter mask for every 8th frame */
#define BH_GREECE_FRAME_COLOR_MASK_3        3U          /* Global animation mask checked for era-colored sparks */
#define BH_GREECE_SPARK_POS_Y_OFFSET        0x32        /* Vertical anchor offset for upper-phase burst */
#define BH_GREECE_SPARK_LOW_VEL_Y           (-0x14)     /* Vertical spark velocity in lower phase */
#define BH_GREECE_SPARK_HIGH_VEL_Y          0x50        /* Vertical spark velocity in upper phase */
#define BH_GREECE_SPARK_SPEED               0x64U       /* Spark speed */
#define BH_GREECE_SPARK_KIND                0x000AU     /* Spark particle kind */
#define BH_GREECE_SPARK_LIFE                0x1EU       /* Spark lifetime */
#define BH_GREECE_SPARK_SCALE               0x64U       /* Spark scale */
#define BH_GREECE_SPARK_ALPHA_FULL          0xFFU       /* Spark alpha in lower phase */
#define BH_GREECE_SPARK_ALPHA_HIGH          0xC8U       /* Spark alpha in upper phase */
#define BH_GREECE_BURST_COLOR_R             0xA0U       /* Upper-phase burst red channel */
#define BH_GREECE_BURST_COLOR_G             0x96U       /* Upper-phase burst green channel */
#define BH_GREECE_BURST_COLOR_B             0x00U       /* Upper-phase burst blue channel */
#define BH_GREECE_BLAST_RADIUS              0x00B4      /* Upper-phase blast radius */
#define BH_GREECE_BLAST_PARAM_A             0x0A        /* Upper-phase blast parameter A */
#define BH_GREECE_BLAST_PARAM_B             0           /* Upper-phase blast parameter B */
#define BH_GREECE_BLAST_LIFE                0x1EU       /* Upper-phase blast lifetime */
#define BH_GREECE_BLAST_ALPHA               0xB4U       /* Upper-phase blast alpha */

/* Limb attachment offsets and scene anchor coordinates for Greece_Task_060..062. */
#define BH_GREECE_TASK60_LOCAL_X            (-0xA8)
#define BH_GREECE_TASK60_LOCAL_Y            0xB6
#define BH_GREECE_TASK60_LOCAL_Z            0x39
#define BH_GREECE_TASK60_ATTACH_X           (-0x88)
#define BH_GREECE_TASK60_ATTACH_Y           0x32
#define BH_GREECE_TASK60_ATTACH_Z           0xD4

#define BH_GREECE_TASK61_LOCAL_X            0x9B
#define BH_GREECE_TASK61_LOCAL_Y            (-0x11)
#define BH_GREECE_TASK61_LOCAL_Z            0x25
#define BH_GREECE_TASK61_ATTACH_X           0xBB
#define BH_GREECE_TASK61_ATTACH_Y           0x24
#define BH_GREECE_TASK61_ATTACH_Z           0x145

#define BH_GREECE_TASK62_LOCAL_X            0x9C
#define BH_GREECE_TASK62_LOCAL_Y            0xCA
#define BH_GREECE_TASK62_LOCAL_Z            0x58
#define BH_GREECE_TASK62_ATTACH_X           0x99
#define BH_GREECE_TASK62_ATTACH_Y           0x32
#define BH_GREECE_TASK62_ATTACH_Z           0xD4

/* 3-byte RGB color entry from gGameData_0009. */
typedef struct BhGreeceColor3 {
    u8 r;                           /* 0x00: Red channel */
    u8 g;                           /* 0x01: Green channel */
    u8 b;                           /* 0x02: Blue channel */
} BhGreeceColor3;

/* 3D signed 16-bit vector matching actor local attachment offsets. */
typedef struct BhGreeceVec3s {
    s16 x;                          /* 0x00: X component */
    s16 y;                          /* 0x02: Y component */
    s16 z;                          /* 0x04: Z component */
} BhGreeceVec3s;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhGreeceActor {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    s16 yaw;                        /* 0x06: Facing yaw angle */
    u8 slot_08[2];                  /* 0x08..0x09: Reserved actor bytes */
    s16 pitch_0A;                   /* 0x0A: Pitch angle adjusted during active attack phases */
    s16 root_part_idx;              /* 0x0C: Root index into gArenaWork_0002 part table */
    u8 slot_0e[6];                  /* 0x0E..0x13: Reserved actor bytes */
    BhGreeceVec3s local_offset;     /* 0x14..0x19: Local attachment offset vector */
    u8 slot_1a[6];                  /* 0x1A..0x1F: Reserved actor bytes */
    u32 flags;                      /* 0x20: Actor state bitmask */
    u8 slot_24[8];                  /* 0x24..0x2B: Reserved actor bytes */
    s16 phase_timer;                /* 0x2C: Phase/detachment countdown timer */
    u8 slot_2e[0x22];               /* 0x2E..0x4F: Trailing reserved actor bytes */
} BhGreeceActor;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct BhGreecePartNode {
    s16 pos_x;                      /* 0x00: Local X offset */
    s16 pos_y;                      /* 0x02: Local Y offset */
    s16 pos_z;                      /* 0x04: Local Z offset */
    u16 rot_z;                      /* 0x06: Local Z/spin rotation angle */
    s16 rot_x;                      /* 0x08: Local X/roll rotation angle */
    u16 rot_y;                      /* 0x0A: Local Y/pitch rotation angle */
    s8 child_idx;                   /* 0x0C: Child part index */
    s8 sibling_idx;                 /* 0x0D: Sibling part index */
    u16 slot_0e;                    /* 0x0E: Alignment/trailing halfword */
} BhGreecePartNode;

#endif /* ERAS_ERA_GREECE_DISPATCH_H */
