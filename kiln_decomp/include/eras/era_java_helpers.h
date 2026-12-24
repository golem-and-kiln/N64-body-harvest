#ifndef ERAS_ERA_JAVA_HELPERS_H
#define ERAS_ERA_JAVA_HELPERS_H

#include "common.h"

/* Java boat damage countdown and evacuation sequence constants (Java_Task_012..017). */
#define BH_JAVA_BOAT_TIMER_INIT          0x1E
#define BH_JAVA_BOAT_DAMAGE_PERIOD       0x0A
#define BH_JAVA_BOAT_WARMUP_TICKS        (-0x32)
#define BH_JAVA_BOAT_SLOT_IDX            80
#define BH_JAVA_BOAT_VEHICLE_SLOT_79     79
#define BH_JAVA_BOAT_VEHICLE_SLOT_49     49
#define BH_JAVA_BOAT_FLAG_CLEAR_BIT10    0xFBFFU
#define BH_JAVA_HUT_BUILDING_IDX         38
#define BH_JAVA_BOAT_MARKER_BLD_IDX      147

#define BH_JAVA_OBJECTIVE_STAGE_8        8
#define BH_JAVA_OBJECTIVE_STAGE_9        9
#define BH_JAVA_DIALOGUE_DC              0xDCU
#define BH_JAVA_WEAPON_PARAM_2           2

#define BH_JAVA_SMOKE_POS_Y_OFFSET       0x0A
#define BH_JAVA_SMOKE_RADIUS             0xC8
#define BH_JAVA_SMOKE_MAX_COUNT          8
#define BH_JAVA_WAVE_MAX_COUNT           4
#define BH_JAVA_WAVE_EFFECT_ID           0x185
#define BH_JAVA_WAVE_RAND_MOD            100
#define BH_JAVA_WAVE_RAND_DIV            1000.0
#define BH_JAVA_WAVE_SCALE_BASE          0.25
#define BH_JAVA_HUD_EFFECT_PARAM         0x10

#define BH_JAVA_HUT_FLAG_PREP            0x10000000U
#define BH_JAVA_HUT_FLAG_EXITING         0x00020000U
#define BH_JAVA_HUT_EXIT_PARAM           0x50U
#define BH_JAVA_TYPE_ARRAY_CUTSCENE_BIT  2U
#define BH_JAVA_HEIGHTMAP_REQ_ID         0x0CU
#define BH_JAVA_HUT_PREP_TRIGGER_TICK    1
#define BH_JAVA_HUT_PREP_END_TICK        0x15
#define BH_JAVA_HUT_EXIT_START_TICK      5
#define BH_JAVA_ESCAPE_TURN_TICK         0xB4U
#define BH_JAVA_ESCAPE_SFX_TICK_1        0x91U
#define BH_JAVA_ESCAPE_SFX_TICK_2        0xC8U
#define BH_JAVA_ESCAPE_SFX_ID            0xDB
#define BH_JAVA_ESCAPE_SFX_PITCH         800.0f
#define BH_JAVA_ESCAPE_END_TICK          0x191
#define BH_JAVA_ESCAPE_TURN_PARAM_A      (-0x50)
#define BH_JAVA_ESCAPE_TURN_PARAM_B      0x50

#define BH_JAVA_EVAC_MUSIC_TRACK         8
#define BH_JAVA_EVAC_CUTSCENE_MODE       0x0E
#define BH_JAVA_INIT_VAL_29              0x0A
#define BH_JAVA_FINISH_HUMAN_PERIOD      3
#define BH_JAVA_FINISH_HUMAN_OFFSET      0x64
#define BH_JAVA_HUMAN_BUILDING_IDX       0x33

/* Java_Task_018 stage-2 explosion/wave coordinates and parameters. */
#define BH_JAVA_STAGE_2                  2
#define BH_JAVA_TERRAIN_HEIGHT_SHIFT     8U
#define BH_JAVA_WAVE45_SCALE             1.0f
#define BH_JAVA_WAVE45_PARAM_1           1
#define BH_JAVA_WAVE45_PARAM_3C          0x3C
#define BH_JAVA_WORLD_FLAG_15            0x15
#define BH_JAVA_WORLD_FLAG_0D            0x0D

#define BH_JAVA_SPOT1_X                  0x2CB7
#define BH_JAVA_SPOT1_Z                  (-0x42FA)
#define BH_JAVA_SPOT1_WAVE_PARAM         0x8C
#define BH_JAVA_SPOT1_BLAST_Y_OFF        0x32
#define BH_JAVA_SPOT1_BLAST_RADIUS       0x1F4U

#define BH_JAVA_SPOT2_X                  0x25C3
#define BH_JAVA_SPOT2_Z                  (-0x40E6)
#define BH_JAVA_SPOT2_WAVE_PARAM         0x64
#define BH_JAVA_SPOT2_BLAST_Y_OFF        0x1E
#define BH_JAVA_SPOT2_BLAST_RADIUS       0x12CU

#define BH_JAVA_SPOT3_X                  0x2751
#define BH_JAVA_SPOT3_Z                  (-0x4D1F)
#define BH_JAVA_SPOT3_WAVE_PARAM         0xAA
#define BH_JAVA_SPOT3_BLAST_Y_OFF        0x32
#define BH_JAVA_SPOT3_BLAST_RADIUS       0x1F4U

#define BH_JAVA_SPOT4_X                  0x2779
#define BH_JAVA_SPOT4_Z                  (-0x307D)
#define BH_JAVA_SPOT4_WAVE_PARAM         0x5A

#define BH_JAVA_SPOT5_SPAWN_X            0x2EAA
#define BH_JAVA_SPOT5_QUERY_X            0x2EA7
#define BH_JAVA_SPOT5_Z                  (-0x4E6E)
#define BH_JAVA_SPOT5_WAVE_PARAM         0x64
#define BH_JAVA_SPOT5_BLAST_Y_OFF        0x1E
#define BH_JAVA_SPOT5_BLAST_RADIUS       0x12CU

/* Java_Task_021 tile trigger and Java_Task_022 proximity box thresholds. */
#define BH_JAVA_TILE_CENTER_OFFSET       0x80
#define BH_JAVA_SHOCKWAVE_PARAM          0x3E8
#define BH_JAVA_SHOCKWAVE_DURATION       0x96
#define BH_JAVA_TRIGGER_BLAST_RADIUS     0xC8U
#define BH_JAVA_BOAT_PROX_RANGE          0x500
#define BH_JAVA_PLAYER_PROX_RANGE_X      0xC8
#define BH_JAVA_PLAYER_PROX_RANGE_Z      0x15E

/* Cutscene phase states for Java_Task_014 anchored at gArenaWork_0007. */
typedef enum BhJavaEvacPhase {
    BH_JAVA_EVAC_PHASE_HUT_PREP    = 0,
    BH_JAVA_EVAC_PHASE_HUMANS_EXIT = 1,
    BH_JAVA_EVAC_PHASE_BOAT_ESCAPE = 2,
    BH_JAVA_EVAC_PHASE_DONE        = 3
} BhJavaEvacPhase;

/* Function-pointer adapters for routines whose bh_prototypes.h signatures omit or narrow arguments/returns. */
typedef void (*BhJavaVoidFn)(void);
typedef s32 (*BhJavaCutsceneFn)(void);
typedef s8 (*BhJavaRegisterHookFn)(BhJavaVoidFn hook_fn);
typedef s32 (*BhJavaUnregisterHookFn)(BhJavaVoidFn hook_fn);
typedef void (*BhJavaStartCutsceneFn)(BhJavaCutsceneFn callback, s16 mode, s32 flag);
typedef s16 (*BhJavaSpawnSmokeFn)(s16 pos_x, s16 pos_y, s16 pos_z, s32 param_3, u8 param_4, void *param_5);
typedef u8 (*BhJavaSpawnHumanFn)(s16 pos_x, s16 pos_z, s32 building_idx);
typedef void (*BhJavaSpawnShockwaveFn)(s16 pos_x, s16 pos_y, s16 pos_z, s32 param_3, s32 param_4);

/* 4-byte cutscene phase/timer pair anchored at gArenaWork_0007 (gArenaWork_0049 at +2). */
typedef struct BhJavaSequenceState {
    s16 phase;                  /* 0x00: Active BhJavaEvacPhase */
    s16 timer;                  /* 0x02: Frame counter within current phase */
} BhJavaSequenceState;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct EraJavaHelpersBhJavaVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Intermediate vehicle state fields */
    u8 type_id;                 /* 0x1A: Vehicle archetype index */
    u8 data_1B;                 /* 0x1B: Vehicle runtime byte */
    s16 health;                 /* 0x1C: Remaining vehicle health */
    u16 data_1E;                /* 0x1E..0x1F: Vehicle runtime halfword */
    u16 flags_20;               /* 0x20: Vehicle status bitmask */
    u8 data_22[0x3A];           /* 0x22..0x5B: Remaining vehicle state fields */
} EraJavaHelpersBhJavaVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhJavaVehicleTypeInfo {
    u8 data_00[0x36];           /* 0x00..0x35: Leading archetype parameters */
    s16 slot_36;                /* 0x36: Smoke/effect scale halfword */
    u8 data_38[0x38];           /* 0x38..0x6F: Trailing archetype parameters */
} BhJavaVehicleTypeInfo;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct EraJavaHelpersBhJavaBuildingSlot {
    s16 pos_x;                  /* 0x00: Building world X coordinate */
    s16 pos_y;                  /* 0x02: Building world Y coordinate */
    s16 pos_z;                  /* 0x04: Building world Z coordinate */
    u8 type_id;                 /* 0x06: Building archetype index */
    u8 count_07;                /* 0x07: Remaining occupants/humans counter */
    u32 flags_08;               /* 0x08: Building state bitmask */
    u8 data_0C[2];              /* 0x0C..0x0D: Building runtime bytes */
    u8 slot_0E;                 /* 0x0E: Exit/door timer parameter */
    s8 health;                  /* 0x0F: Building health */
    u32 flags_10;               /* 0x10: Secondary building flags */
    u32 data_14;                /* 0x14: Building runtime word */
} EraJavaHelpersBhJavaBuildingSlot;

/* View into gArenaWork_0010 covering the cutscene control flag at offset 0xBC. */
typedef struct BhJavaTypeArrayView {
    u8 data_00[0xBC];           /* 0x00..0xBB: Preceding type table data */
    u32 flags_BC;               /* 0xBC: Cutscene/control bitmask (bit 1 toggled in Java_Task_014) */
} BhJavaTypeArrayView;

/* Tile-space trigger descriptor passed to Java_Task_021. */
typedef struct BhJavaTileTrigger {
    u8 data_00;                 /* 0x00: Trigger header byte */
    s8 tile_x;                  /* 0x01: Signed map tile X index */
    s8 tile_z;                  /* 0x02: Signed map tile Z index */
    u8 data_03;                 /* 0x03: Trailing trigger byte */
} BhJavaTileTrigger;

/* Leading position fields of the active player/vehicle struct pointed to by gBhState_0019. */
typedef struct BhJavaPlayerPos {
    s16 pos_x;                  /* 0x00: Player world X coordinate */
    s16 pos_y;                  /* 0x02: Player world Y coordinate */
    s16 pos_z;                  /* 0x04: Player world Z coordinate */
} BhJavaPlayerPos;

/* Union for converting a 32-bit guest address in gBhState_0019 to a typed pointer without casts. */
typedef union BhJavaAddrConv {
    uintptr_t addr;
    void *ptr;
    BhJavaPlayerPos *player;
} BhJavaAddrConv;

#endif /* ERAS_ERA_JAVA_HELPERS_H */
