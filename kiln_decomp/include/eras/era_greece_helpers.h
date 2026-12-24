#ifndef ERAS_ERA_GREECE_HELPERS_H
#define ERAS_ERA_GREECE_HELPERS_H

#include "common.h"

/* Invalid actor/slot sentinel and vehicle/building indices used across Greece tasks. */
#define BH_GREECE_SLOT_NONE               0xFFU
#define BH_GREECE_TASK12_VEHICLE_IDX      84
#define BH_GREECE_T19_BUILDING_IDX        97
#define BH_GREECE_VEHICLE_ACTIVE_FLAG     0x8000U
#define BH_GREECE_VEHICLE_FLAG_0400       0x0400U
#define BH_GREECE_BOUND_X_MAX             0x1000
#define BH_GREECE_BOUND_Z_MAX             (-0x6B00)
#define BH_GREECE_TASK12_TIMEOUT          0x09C4U

/* World bitmask indices and overlay hook parameters. */
#define BH_GREECE_WORLD_FLAG_0A           0x0A
#define BH_GREECE_WORLD_FLAG_14           0x14
#define BH_GREECE_WORLD_FLAG_1C           0x1C
#define BH_GREECE_WORLD_FLAG_1E           0x1E
#define BH_GREECE_WORLD_FLAG_24           0x24
#define BH_GREECE_WORLD_FLAG_28           0x28
#define BH_GREECE_WORLD_FLAG_29           0x29
#define BH_GREECE_WORLD_FLAG_2A           0x2A
#define BH_GREECE_WORLD_FLAG_30           0x30

/* Greece_Task_014..017 sink, music, and cutscene launch constants. */
#define BH_GREECE_SINK_TICKS              0x32
#define BH_GREECE_SINK_STEP_SCALE         8
#define BH_GREECE_SINK_OBJ_STAGE          0x10U
#define BH_GREECE_CUTSCENE_MODE_T19       6
#define BH_GREECE_CUTSCENE_MODE_T20       7
#define BH_GREECE_MUSIC_TRACK_T16         2
#define BH_GREECE_MUSIC_TRACK_T17         3
#define BH_GREECE_MUSIC_TRACK_T18         4

/* Greece_Task_018 eruption cutscene constants, particle bounds, and tile-grid offsets. */
#define BH_GREECE_T18_CENTER_X            0x4600
#define BH_GREECE_T18_CENTER_Z            (-0x2500)
#define BH_GREECE_T18_PROBE_X             0x46
#define BH_GREECE_T18_PROBE_Z             (-0x25)
#define BH_GREECE_T18_CAM_DIST_400        400.0f
#define BH_GREECE_T18_CAM_DIST_300        300.0f
#define BH_GREECE_T18_CAM_PITCH_NEG2      (-2.0f)
#define BH_GREECE_T18_BURST_TICKS         0x1F
#define BH_GREECE_T18_ERUPT_PHASE1_TICKS  0x4B
#define BH_GREECE_T18_ERUPT_PHASE2_TICKS  0x55
#define BH_GREECE_T18_ERUPT_END_TICKS     0x65
#define BH_GREECE_T18_CRACK_TICK          0x46
#define BH_GREECE_T18_SPARK_BURST_COUNT   3
#define BH_GREECE_T18_PLUME_BURST_COUNT   6
#define BH_GREECE_T18_SPARK_RANGE_1       1200
#define BH_GREECE_T18_SPARK_OFF_1         0x320
#define BH_GREECE_T18_SPARK_SIZE_MOD_1    20
#define BH_GREECE_T18_SPARK_SIZE_BASE_1   0x0A
#define BH_GREECE_T18_SPARK_RANGE_2       1600
#define BH_GREECE_T18_SPARK_OFF_2         0x3E8
#define BH_GREECE_T18_SPARK_SIZE_MOD_2    30
#define BH_GREECE_T18_SPARK_SIZE_BASE_2   0x14
#define BH_GREECE_T18_PLUME_RANGE         1000
#define BH_GREECE_T18_PLUME_OFF           0x2F3
#define BH_GREECE_T18_PLUME_SIZE_BASE     0xC8
#define BH_GREECE_T18_SPARK_RGBA_R        0xE1U
#define BH_GREECE_T18_SPARK_RGBA_G        0xFFU
#define BH_GREECE_T18_SPARK_RGBA_B        0xFFU
#define BH_GREECE_T18_SPARK_RGBA_A        0x96U
#define BH_GREECE_T18_PLUME_RGBA_R        0x96U
#define BH_GREECE_T18_PLUME_RGBA_G        0xC8U
#define BH_GREECE_T18_PLUME_RGBA_B        0xFFU
#define BH_GREECE_T18_PLUME_RGBA_A        0xC8U
#define BH_GREECE_TILE_GRID_STRIDE        256
#define BH_GREECE_TILE_INDEX_MASK         0x003FU
#define BH_GREECE_CRACK_ROW               (-0x29)
#define BH_GREECE_CRACK_COL_START         0x45
#define BH_GREECE_CRACK_COL_END           0x48
#define BH_GREECE_CRACK_TILE_STEP         4
#define BH_GREECE_ERUPT_ROW_START         (-0x28)
#define BH_GREECE_ERUPT_ROW_END           (-0x22)
#define BH_GREECE_ERUPT_COL_START         0x43
#define BH_GREECE_ERUPT_COL_END           0x4A
#define BH_GREECE_TERRAIN_SHIFT           8

/* Greece_Task_019..020 cutscene actor, effect, and camera constants. */
#define BH_GREECE_CUTSCENE_ACTOR_TYPE     0x12U
#define BH_GREECE_ACTOR_FLAG_100          0x00000100U
#define BH_GREECE_ACTOR_FLAG_CLEAR_27     0xF7FFFFFFU
#define BH_GREECE_ACTOR_FLAG_SPAWN_CLEAR  0xF7FFFE5FU
#define BH_GREECE_ACTOR_COUNT_2           2
#define BH_GREECE_T19_PROBE_X             0x4A
#define BH_GREECE_T19_PROBE_Z             (-7)
#define BH_GREECE_T19_SINK_INIT           0x0400
#define BH_GREECE_T19_HUD_A_X             0x4AF0
#define BH_GREECE_T19_HUD_A_Y             0x3B6
#define BH_GREECE_T19_HUD_A_Z             (-0x664)
#define BH_GREECE_T19_HUD_B_X             0x4AFC
#define BH_GREECE_T19_HUD_B_Y             0x3B6
#define BH_GREECE_T19_HUD_B_Z             (-0x69C)
#define BH_GREECE_T19_ACTOR_OFF_X         0x80
#define BH_GREECE_T19_ACTOR_TARGET_OFF_X  0x600
#define BH_GREECE_T19_WAIT_TICKS          0xD8
#define BH_GREECE_T19_SHAKE_160           0xA0
#define BH_GREECE_T19_SHAKE_255           0xFF
#define BH_GREECE_T19_SHAKE_80            0x50
#define BH_GREECE_T19_BLAST_Y             0x3A2
#define BH_GREECE_T19_BLAST_Z             (-0x680)
#define BH_GREECE_T19_BLAST_PARAM         0xB4
#define BH_GREECE_T19_BLAST_KIND          6U
#define BH_GREECE_T19_PLUME_DX            0x28
#define BH_GREECE_T19_PLUME_DY            0x32
#define BH_GREECE_T19_PLUME_COUNT         0x0AU
#define BH_GREECE_T19_PLUME_SPREAD        0x19U
#define BH_GREECE_T19_PLUME_LIFE          0xB4U
#define BH_GREECE_T19_PLUME_R             0x5AU
#define BH_GREECE_T19_PLUME_G             0x50U
#define BH_GREECE_T19_PLUME_B             0x2DU
#define BH_GREECE_T19_PLUME_A             0xFFU
#define BH_GREECE_T19_FALL_TICKS          0x33
#define BH_GREECE_T19_SETTLE_TICKS        2

#define BH_GREECE_T20_WORK_48             0x012C
#define BH_GREECE_T20_WORK_53             0x0E
#define BH_GREECE_T20_WORK_54             0x0B
#define BH_GREECE_T20_WORK_55             (-9)
#define BH_GREECE_T20_CAM_DIST_200        200.0f
#define BH_GREECE_T20_CAM_DIST_400        400.0f
#define BH_GREECE_T20_CAM_DIST_100        100.0f
#define BH_GREECE_T20_CAM_PITCH_0         0.0f
#define BH_GREECE_T20_CAM_PITCH_NEG2      (-2.0f)
#define BH_GREECE_T20_ACTOR_X             0x4C80
#define BH_GREECE_T20_ACTOR_Z             (-0x6780)
#define BH_GREECE_T20_ACTOR_TARGET_Z      (-0x6380)
#define BH_GREECE_T20_ACTOR_YAW           0x4000
#define BH_GREECE_T20_APPROACH_TICKS      0x38
#define BH_GREECE_T20_BLAST_X             0x4C7C
#define BH_GREECE_T20_BLAST_Y             0x350
#define BH_GREECE_T20_BLAST_Z             (-0x675C)
#define BH_GREECE_T20_BLAST_PARAM         0xB4
#define BH_GREECE_T20_BLAST_KIND          6U
#define BH_GREECE_T20_BLAST_WAIT_TICKS    5
#define BH_GREECE_T20_BEAM_PARAM_A        0x2711
#define BH_GREECE_T20_BEAM_PARAM_B        0x300
#define BH_GREECE_T20_BEAM_HOLD_TICKS     0x29
#define BH_GREECE_T20_LOG_X_OFFSET        0x96
#define BH_GREECE_T20_ACTOR_TIMER         0x14
#define BH_GREECE_T20_EXIT_TICKS          0x1F

/* Greece_Task_021 trigger coordinates, thresholds, and player form check. */
#define BH_GREECE_PLAYER_TYPE_7           7U
#define BH_GREECE_OBJ0_TILE_X             (-0x25)
#define BH_GREECE_OBJ0_TILE_Z             (-0x32)
#define BH_GREECE_OBJ0_RANGE              1
#define BH_GREECE_OBJ1_WAVE_ID            7
#define BH_GREECE_OBJ2_TILE_X             (-0x3E)
#define BH_GREECE_OBJ2_TILE_Z             (-0x5C)
#define BH_GREECE_OBJ2_RANGE              2
#define BH_GREECE_OBJ6_TILE_X             (-0x61)
#define BH_GREECE_OBJ6_TILE_Z             3
#define BH_GREECE_OBJ6_RANGE              3
#define BH_GREECE_OBJ7_TILE_X             (-0x67)
#define BH_GREECE_OBJ7_TILE_Z             0x10
#define BH_GREECE_OBJ7_RANGE              0x10
#define BH_GREECE_OBJ8_TILE_X             (-0x21)
#define BH_GREECE_OBJ8_TILE_Z             0x38
#define BH_GREECE_OBJ8_RANGE              2
#define BH_GREECE_OBJ9_TILE_X             (-0x4E)
#define BH_GREECE_OBJ9_TILE_Z             0x61
#define BH_GREECE_OBJ9_RANGE              1
#define BH_GREECE_OBJ11_TILE_X            0
#define BH_GREECE_OBJ11_TILE_Z            0x55
#define BH_GREECE_OBJ11_RANGE           2

/* Greece_Task_022 tread UV scrolling and Greece_Task_023 display list command constants. */
#define BH_GREECE_TRIG_SCALE              32768.0
#define BH_GREECE_TREAD_UV_SCALE          21.0f
#define BH_GREECE_TREAD_VTX_COUNT         12
#define BH_GREECE_TREAD_WRAP_SHIFT        12
#define BH_GREECE_GFX_DL_PUSH             0x06000000U

/* Sequence phase enum for Greece_Task_018. */
typedef enum BhGreeceEruptionPhase {
    BH_GREECE_ERUPT_PHASE_INIT        = 0,
    BH_GREECE_ERUPT_PHASE_SPARKS      = 1,
    BH_GREECE_ERUPT_PHASE_ERUPTION    = 2,
    BH_GREECE_ERUPT_PHASE_FINISH      = 3
} BhGreeceEruptionPhase;

/* Sequence phase enum for Greece_Task_019. */
typedef enum BhGreeceSinkCutscenePhase {
    BH_GREECE_SINK_PHASE_SPAWN        = 0,
    BH_GREECE_SINK_PHASE_WAIT_INTRO   = 1,
    BH_GREECE_SINK_PHASE_SHAKE_1      = 2,
    BH_GREECE_SINK_PHASE_SHAKE_2      = 3,
    BH_GREECE_SINK_PHASE_SHAKE_3      = 4,
    BH_GREECE_SINK_PHASE_BLAST        = 5,
    BH_GREECE_SINK_PHASE_FALL         = 6,
    BH_GREECE_SINK_PHASE_SETTLE       = 7,
    BH_GREECE_SINK_PHASE_DONE         = 8
} BhGreeceSinkCutscenePhase;

/* Sequence phase enum for Greece_Task_020. */
typedef enum BhGreeceTransportCutscenePhase {
    BH_GREECE_TRANS_PHASE_SPAWN       = 0,
    BH_GREECE_TRANS_PHASE_APPROACH    = 1,
    BH_GREECE_TRANS_PHASE_DISMANTLE   = 2,
    BH_GREECE_TRANS_PHASE_BLAST_WAIT  = 3,
    BH_GREECE_TRANS_PHASE_BEAM_UP     = 4,
    BH_GREECE_TRANS_PHASE_BEAM_HOLD   = 5,
    BH_GREECE_TRANS_PHASE_ASCEND      = 6,
    BH_GREECE_TRANS_PHASE_EXIT_TRACK  = 7,
    BH_GREECE_TRANS_PHASE_DONE        = 8
} BhGreeceTransportCutscenePhase;

/* Mission objective stage values checked in Greece_Task_012 and Greece_Task_021. */
typedef enum BhGreeceObjectiveStage {
    BH_GREECE_OBJ_STAGE_0  = 0,
    BH_GREECE_OBJ_STAGE_1  = 1,
    BH_GREECE_OBJ_STAGE_2  = 2,
    BH_GREECE_OBJ_STAGE_3  = 3,
    BH_GREECE_OBJ_STAGE_4  = 4,
    BH_GREECE_OBJ_STAGE_5  = 5,
    BH_GREECE_OBJ_STAGE_6  = 6,
    BH_GREECE_OBJ_STAGE_7  = 7,
    BH_GREECE_OBJ_STAGE_8  = 8,
    BH_GREECE_OBJ_STAGE_9  = 9,
    BH_GREECE_OBJ_STAGE_10 = 10,
    BH_GREECE_OBJ_STAGE_11 = 11,
    BH_GREECE_OBJ_STAGE_12 = 12,
    BH_GREECE_OBJ_STAGE_13 = 13,
    BH_GREECE_OBJ_STAGE_14 = 14,
    BH_GREECE_OBJ_STAGE_15 = 15
} BhGreeceObjectiveStage;

/* Function-pointer types for overlay hooks, cutscenes, bitmask queries, and actor ticks. */
typedef void (*BhGreeceVoidFn)(void);
typedef s32 (*BhGreeceCutsceneFn)(void);
typedef s8 (*BhGreeceRegisterHookFn)(BhGreeceVoidFn hook_fn);
typedef s32 (*BhGreeceUnregisterHookFn)(BhGreeceVoidFn hook_fn);
typedef void (*BhGreeceStartCutsceneFn)(BhGreeceCutsceneFn callback, s16 mode, s32 flag);
typedef s32 (*BhGreeceBitmaskTestFn)(s32 group_idx, s32 bit_idx);
typedef void (*BhGreeceActorGridFn)(u8 actor_idx);
typedef void (*BhGreeceActorTickFn)(u8 actor_idx);
typedef void (*BhGreeceSpawnBeamFn)(s16 pos_x, s16 pos_y, s16 pos_z, s32 param_a, s32 param_b);

/* Union for converting between 32-bit guest addresses, pointers, and callbacks without casts. */
typedef union BhGreeceAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *cptr;
    BhGreeceActorTickFn actor_fn;
} BhGreeceAddrConv;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct EraGreeceHelpersBhGreeceVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x1A];   /* 0x06..0x1F: Intermediate vehicle fields */
    u16 flags_20;       /* 0x20: Vehicle status flags */
    u8 data_22[0x3A];   /* 0x22..0x5B: Trailing vehicle fields */
} EraGreeceHelpersBhGreeceVehicleSlot;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct EraGreeceHelpersBhGreeceBuildingSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x12];   /* 0x06..0x17: Remaining building fields */
} EraGreeceHelpersBhGreeceBuildingSlot;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraGreeceHelpersBhGreeceActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u16 yaw;            /* 0x06: Current facing yaw */
    u8 data_08[6];      /* 0x08..0x0D: Intermediate actor fields */
    s16 rot_0E;         /* 0x0E: Target/orientation yaw */
    u8 data_10[4];      /* 0x10..0x13: Intermediate actor fields */
    s16 target_x;       /* 0x14: Target world X coordinate */
    u16 data_16;        /* 0x16..0x17: Actor halfword */
    s16 target_z;       /* 0x18: Target world Z coordinate */
    u8 type_id;         /* 0x1A: Actor archetype index */
    u8 data_1B[5];      /* 0x1B..0x1F: Intermediate actor bytes */
    u32 flags;          /* 0x20: Actor state bitmask */
    u8 count_24;        /* 0x24: Sub-actor/spawn counter */
    u8 data_25[5];      /* 0x25..0x29: Intermediate actor bytes */
    s16 rot_2A;         /* 0x2A: Secondary yaw angle */
    s16 timer_2C;       /* 0x2C: Sequence/lifespan timer */
    u8 data_2E[0x22];   /* 0x2E..0x4F: Trailing actor fields */
} EraGreeceHelpersBhGreeceActor;

/* 0x68-byte actor archetype tick entry anchored at gArenaWork_0058 (offset 0x48 of archetype). */
typedef struct BhGreeceActorTickEntry {
    u32 tick_fn_addr;   /* 0x00: 32-bit guest address of actor behavior callback */
    u8 data_04[0x64];   /* 0x04..0x67: Trailing archetype parameters */
} BhGreeceActorTickEntry;

/* 4-byte cutscene sequence phase and timer pair anchored at gArenaWork_0007. */
typedef struct BhGreeceSequenceState {
    s16 phase;          /* 0x00: Current sequence phase */
    s16 timer;          /* 0x02: Frame counter within phase */
} BhGreeceSequenceState;

/* Active player/vehicle dynamic struct view referenced by gBhState_0019. */
typedef struct EraGreeceHelpersBhGreecePlayerView {
    u8 data_00[6];      /* 0x00..0x05: World position halfwords */
    u16 yaw;            /* 0x06: Facing yaw angle */
    u8 data_08[0x12];   /* 0x08..0x19: Intermediate fields */
    u8 type_id;         /* 0x1A: Active vehicle/form type ID */
    u8 data_1B[0x31];   /* 0x1B..0x4B: Intermediate physics fields */
    f32 pos_fx;         /* 0x4C: Floating-point world X coordinate */
    f32 pos_fy;         /* 0x50: Floating-point world Y coordinate */
    f32 pos_fz;         /* 0x54: Floating-point world Z coordinate */
} EraGreeceHelpersBhGreecePlayerView;

/* 16-byte RSP Vtx layout for tread UV scrolling in Greece_Task_022. */
typedef struct BhGreeceVtx {
    s16 ob_x;           /* 0x00: Vertex X position */
    s16 ob_y;           /* 0x02: Vertex Y position */
    s16 ob_z;           /* 0x04: Vertex Z position */
    u16 flag;           /* 0x06: Vertex flag */
    s16 tc_s;           /* 0x08: Texture S coordinate */
    s16 tc_t;           /* 0x0A: Texture T coordinate */
    u8 color[4];        /* 0x0C..0x0F: Vertex RGBA/normal bytes */
} BhGreeceVtx;

/* 8-byte F3DEX display list command written to gBhState_0023. */
typedef struct BhGreeceGfxCmd {
    u32 w0;             /* 0x00: Command word 0 */
    u32 w1;             /* 0x04: Command word 1 (segmented address or payload) */
} BhGreeceGfxCmd;

#endif /* ERAS_ERA_GREECE_HELPERS_H */
