#ifndef CUTSCENE_CAMERA_PATHS_STATE_H
#define CUTSCENE_CAMERA_PATHS_STATE_H

#include "common.h"

/* Special effect and unit pool capacity limits and allocation failure sentinels. */
#define BH_CS_MAX_EFFECTS        15
#define BH_CS_MAX_UNITS          200
#define BH_CS_EFFECT_FREE        0xFAU
#define BH_CS_EFFECT_ALLOC_FAIL  0xFBU
#define BH_CS_UNIT_ALLOC_FAIL    (-3)

/* Doubly-linked unit list sentinel indices stored in head/tail/prev/next fields. */
#define BH_CS_UNIT_LIST_START    (-4)
#define BH_CS_UNIT_LIST_END      (-5)
#define BH_CS_UNIT_LIST_EMPTY    (-6)

/* Special effect types checked during allocation and teardown. */
typedef enum BhCsEffectType {
    BH_CS_EFFECT_SPARKS   = 0x02,
    BH_CS_EFFECT_TRIPLE_A = 0x0B,
    BH_CS_EFFECT_TRIPLE_B = 0x0C
} BhCsEffectType;

/* Unit count cases handled when unlinking a unit from an effect's list. */
typedef enum BhCsUnitCountCase {
    BH_CS_UNIT_COUNT_ZERO = 0,
    BH_CS_UNIT_COUNT_ONE  = 1,
    BH_CS_UNIT_COUNT_TWO  = 2
} BhCsUnitCountCase;

/* Particle emitter / spark unit behavior modes stored in BhCsEffectUnit.mode. */
typedef enum BhCsSparkMode {
    BH_CS_SPARK_MODE_PARTICLE = 0,
    BH_CS_SPARK_MODE_BURST    = 1,
    BH_CS_SPARK_MODE_IMPLODE  = 2
} BhCsSparkMode;

/* Particle spawning and kinematic constants for sparks/implosion systems. */
#define BH_CS_POS_SCALE          4
#define BH_CS_SPEED_DIVISOR      4
#define BH_CS_SPREAD_SCALE       255.0
#define BH_CS_SIGN_MODULUS       21
#define BH_CS_SIGN_THRESHOLD     10
#define BH_CS_BURST_UNIT_LIFE    0xFFU
#define BH_CS_IMPLODE_UNIT_LIFE  0x0CU
#define BH_CS_COLOR_WHITE_COMP   0xFFU
#define BH_CS_MAX_SPARK_COUNT    0x32U
#define BH_CS_SPARK_COUNT_CAP    0x33

/* Active special effect descriptor slot in gCsData_0259 (15 entries, 0x0C bytes each). */
typedef struct CameraPathsStateBhCsEffectSlot {
    u8 type;
    u8 slot_01;      /* Reserved/unused byte at offset 0x01. */
    s16 slot_02;     /* Sub-field written by auxiliary effect helpers at offset 0x02. */
    u8 unit_count;
    u8 slot_05;      /* Reserved/unused byte at offset 0x05. */
    s16 head_unit;
    s16 tail_unit;
    s16 emitter_unit;
} CameraPathsStateBhCsEffectSlot;

/* Individual special effect or particle unit in gCsData_0270 (200 entries, 0x16 bytes each). */
typedef struct CameraPathsStateBhCsEffectUnit {
    u8 active;
    u8 slot_01;      /* Alignment byte at offset 0x01. */
    s16 param_02;
    s16 next_unit;
    s16 prev_unit;
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    s8 vel_x;        /* X velocity on particle units; red channel on emitter units. */
    s8 vel_y;        /* Y velocity on particle units; green channel on emitter units. */
    s8 vel_z;        /* Z velocity on particle units; blue channel on emitter units. */
    u8 life;
    u8 mode;
    u8 slot_13;      /* Alignment byte at offset 0x13. */
    s16 radius;
} CameraPathsStateBhCsEffectUnit;

#endif /* CUTSCENE_CAMERA_PATHS_STATE_H */
