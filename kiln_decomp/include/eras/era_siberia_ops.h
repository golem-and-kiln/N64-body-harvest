#ifndef ERAS_ERA_SIBERIA_OPS_H
#define ERAS_ERA_SIBERIA_OPS_H

#include "common.h"

/* Multi-target building destruction task parameters in Siberia_Task_024. */
#define BH_SIBERIA_T24_START_TICK        0x15
#define BH_SIBERIA_T24_TARGET_COUNT      4
#define BH_SIBERIA_T24_STAGGER_TICKS     0x0C
#define BH_SIBERIA_T24_TIMER_BIAS        0x14
#define BH_SIBERIA_T24_MAX_TICKS         0x7D
#define BH_SIBERIA_T24_STEP_INTERVAL     0x0C
#define BH_SIBERIA_T24_SPARK_COUNT       5
#define BH_SIBERIA_T24_DROP_START        0x4B
#define BH_SIBERIA_T24_DROP_STEP         0x18

/* Building slot indices in gBhState_0015 (0x18 bytes per entry). */
#define BH_SIBERIA_BLDG_NODE_B           0x3D
#define BH_SIBERIA_BLDG_NODE_A           0x40
#define BH_SIBERIA_BLDG_TOWER_C          0x41
#define BH_SIBERIA_BLDG_TOWER_A          0x45
#define BH_SIBERIA_BLDG_TOWER_B          0x50
#define BH_SIBERIA_BLDG_TOWER_D          0x56
#define BH_SIBERIA_BLDG_WARRIOR_GATE     0x96

/* Audio tracks, cutscene modes, and player/actor constants in Siberia_Task_025..034. */
#define BH_SIBERIA_MUSIC_TRACK_0B        0x0B
#define BH_SIBERIA_MUSIC_TRACK_0D        0x0D
#define BH_SIBERIA_CUTSCENE_MODE_19      0x19
#define BH_SIBERIA_CUTSCENE_MODE_1D      0x1D
#define BH_SIBERIA_CUTSCENE_MODE_1E      0x1E
#define BH_SIBERIA_ACTOR_TYPE_1B         0x1BU
#define BH_SIBERIA_ACTOR_SPAWN_KIND_24   0x24U
#define BH_SIBERIA_ACTOR_INVALID         0xFFU
#define BH_SIBERIA_EVENT_KIND_3          3U
#define BH_SIBERIA_SLOT_NONE             (-1)
#define BH_SIBERIA_PLAYER_FLAG_0002      0x0002U
#define BH_SIBERIA_PLAYER_FLAG_0800      0x0800U
#define BH_SIBERIA_PLAYER_TIMER_5        5.0f

/* World bitmask indices and stage IDs. */
#define BH_SIBERIA_FLAG_BIT_0E           0x0E
#define BH_SIBERIA_FLAG_BIT_0F           0x0F
#define BH_SIBERIA_FLAG_BIT_33           0x33
#define BH_SIBERIA_STAGE_0B              0x0BU
#define BH_SIBERIA_WARRIOR_FLAG_MASK     0xF03FU

/* Cutscene sequence timing and screen-fade constants in Siberia_Task_030..034. */
#define BH_SIBERIA_SEQ_WAIT_LIMIT        0x29
#define BH_SIBERIA_SEQ_STEP_LIMIT        0x15
#define BH_SIBERIA_SEQ_TRIGGER_TICK      5
#define BH_SIBERIA_SEQ_PHYSICS_ARG       0x96
#define BH_SIBERIA_FADE_ALPHA_STEP       0x0C
#define BH_SIBERIA_FADE_ALPHA_MAX        0xF0
#define BH_SIBERIA_T32_COMPLETE_TICK     0x64
#define BH_SIBERIA_T34_TIMEOUT_TICK      0x0DAC
#define BH_SIBERIA_T34_CUTSCENE_TICK     3

/* Cutscene phases driven by gArenaWork_0007 in Siberia_Task_030. */
typedef enum BhSiberiaSeqPhase {
    BH_SIBERIA_SEQ_PHASE_WAIT = 0,
    BH_SIBERIA_SEQ_PHASE_TRIGGER = 1,
    BH_SIBERIA_SEQ_PHASE_FADE_IN = 2,
    BH_SIBERIA_SEQ_PHASE_FADE_OUT = 3,
    BH_SIBERIA_SEQ_PHASE_DONE = 4
} BhSiberiaSeqPhase;

/* Function-pointer adapters for overlay hooks, cutscenes, and terrain collision callbacks. */
typedef void (*BhSiberiaVoidFn)(void);
typedef s32 (*BhSiberiaCutsceneCallbackFn)(void);
typedef void (*BhSiberiaStartCutsceneFn)(BhSiberiaCutsceneCallbackFn callback, s16 mode, s32 flag);
typedef s8 (*BhSiberiaRegisterHookFn)(BhSiberiaVoidFn hook_fn);
typedef s32 (*BhSiberiaUnregisterHookFn)(BhSiberiaVoidFn hook_fn);
typedef void (*BhSiberiaEventCallbackFn)(void *event_ptr);

/* Union for converting a 32-bit guest address into a host pointer without casts. */
typedef union BhSiberiaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSiberiaAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraSiberiaOpsBhSiberiaActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x1E];   /* 0x06..0x23: Unidentified actor fields */
    u8 type_24;         /* 0x24: Actor behavior/type byte */
    u8 data_25[7];      /* 0x25..0x2B: Unidentified actor fields */
    s16 state_2C;       /* 0x2C: Actor state halfword */
    u8 data_2E[0x22];   /* 0x2E..0x4F: Trailing actor fields */
} EraSiberiaOpsBhSiberiaActor;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct BhSiberiaVehicle {
    s16 pos_x;          /* 0x00: Leading world X position */
    u8 data_02[0x5A];   /* 0x02..0x5B: Remaining vehicle slot data */
} BhSiberiaVehicle;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhSiberiaBuilding {
    s16 pos_x;          /* 0x00: World X position */
    s16 pos_y;          /* 0x02: World Y position */
    s16 pos_z;          /* 0x04: World Z position */
    u8 type_id;         /* 0x06: Building archetype ID */
    u8 count_07;        /* 0x07: Building counter */
    u16 flags_08_hi;    /* 0x08: Upper halfword of flags_08 */
    u16 flags_0A;       /* 0x0A: Lower halfword of flags_08 (warrior barrier bits) */
    u8 data_0C[3];      /* 0x0C..0x0E: Unidentified building bytes */
    s8 health;          /* 0x0F: Building integrity/health */
    u32 flags_10;       /* 0x10: Secondary building flags */
    u32 data_14;        /* 0x14: Trailing building word */
} BhSiberiaBuilding;

/* View of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct EraSiberiaOpsBhSiberiaPlayerView {
    u8 data_00[0x1A];   /* 0x00..0x19: Position and orientation fields */
    u8 vehicle_flag;    /* 0x1A: Non-zero when inside a vehicle */
    u8 data_1B[5];      /* 0x1B..0x1F: Unidentified player fields */
    u16 flags_20;       /* 0x20: Player status bitmask */
    u8 data_22[0x12];   /* 0x22..0x33: Unidentified player fields */
    f32 timer_34;       /* 0x34: Player timer/cooldown value */
} EraSiberiaOpsBhSiberiaPlayerView;

/* Stack collision/trigger descriptor passed to TerrainCollision_044. */
typedef struct BhSiberiaCollisionEvent {
    u8 kind;                            /* 0x00: Event kind (3) */
    u8 data_01[7];                      /* 0x01..0x07: Reserved event fields */
    u8 actor_idx;                       /* 0x08: Target actor slot index */
    u8 param_09;                        /* 0x09: Bitmask index cleared on trigger */
    u8 data_0A[2];                      /* 0x0A..0x0B: Alignment padding */
    BhSiberiaEventCallbackFn callback;  /* 0x0C: Trigger callback (Siberia_Task_027) */
} BhSiberiaCollisionEvent;

#endif /* ERAS_ERA_SIBERIA_OPS_H */
