#ifndef ERAS_ERA_COMET_HELPERS_H
#define ERAS_ERA_COMET_HELPERS_H

#include "common.h"

/* Stage and overlay timer initialization constants (Comet_Task_012). */
#define BH_COMET_STAGE_5                 5

/* Nuke/explosion cutscene sequence parameters (Comet_Task_013, 015, 017, 019). */
#define BH_COMET_CUTSCENE_FOG_FAR        0x03E8
#define BH_COMET_NUKE_WAIT_TICKS         0x47
#define BH_COMET_NUKE_TRIGGER_TICK       1
#define BH_COMET_NUKE_END_TICKS          0x79
#define BH_COMET_NUKE_EFFECT_PARAM       0x0C
#define BH_COMET_TERRAIN_HEIGHT_SHIFT    8U

/* World X/Z coordinates for the four Comet target detonation points. */
#define BH_COMET_NUKE_X_POS              0x1000
#define BH_COMET_NUKE_X_NEG              (-0x3BF6)
#define BH_COMET_NUKE_Z_POS              0x3840
#define BH_COMET_NUKE_Z_NEG              (-0x3BC4)

/* Cutscene mode IDs and world bitmask indices for Comet_Task_014..020. */
#define BH_COMET_CUTSCENE_MODE_1F        0x1F
#define BH_COMET_CUTSCENE_MODE_20        0x20
#define BH_COMET_CUTSCENE_MODE_21        0x21
#define BH_COMET_CUTSCENE_MODE_22        0x22
#define BH_COMET_NUKE_FLAG_2D            0x2D
#define BH_COMET_NUKE_FLAG_2E            0x2E
#define BH_COMET_NUKE_FLAG_2F            0x2F
#define BH_COMET_NUKE_FLAG_30            0x30

/* World bitmask indices, vehicle reset parameters, dialogue, and building IDs (Comet_Task_021..023). */
#define BH_COMET_WORLD_FLAG_0A           0x0A
#define BH_COMET_WORLD_FLAG_0B           0x0B
#define BH_COMET_WORLD_FLAG_0D           0x0D
#define BH_COMET_WORLD_FLAG_0E           0x0E
#define BH_COMET_WORLD_FLAG_0F           0x0F
#define BH_COMET_WORLD_FLAG_10           0x10
#define BH_COMET_WORLD_FLAG_28           0x28
#define BH_COMET_WORLD_FLAG_29           0x29
#define BH_COMET_WORLD_FLAG_2A           0x2A

#define BH_COMET_VEHICLE_ACTIVE_FLAG     0x8000U
#define BH_COMET_BOSS_RESET_X            (-17050.0f)
#define BH_COMET_BOSS_RESET_Y            1248.0f
#define BH_COMET_BOSS_RESET_Z            14.0f
#define BH_COMET_PLAYER_VEHICLE_ID       0x72
#define BH_COMET_DIALOGUE_D3             0xD3U
#define BH_COMET_BUILDING_ACTIVE_BIT     0x1000U
#define BH_COMET_BUILDING_F6             0xF6
#define BH_COMET_BUILDING_65             0x65

/* Phase states for the Comet detonation cutscene sequence in gArenaWork_0007. */
typedef enum BhCometNukePhase {
    BH_COMET_NUKE_PHASE_FOG_WAIT = 0,
    BH_COMET_NUKE_PHASE_DETONATE = 1,
    BH_COMET_NUKE_PHASE_DONE     = 2
} BhCometNukePhase;

/* Function-pointer adapters for shared routines whose bh_prototypes.h declarations omit arguments. */
typedef void (*BhCometVoidFn)(void);
typedef s32 (*BhCometCutsceneCallbackFn)(void);
typedef s8 (*BhCometRegisterHookFn)(BhCometVoidFn hook_fn);
typedef s32 (*BhCometBitmaskTestFn)(s32 group_idx, s32 bit_idx);
typedef void (*BhCometStartCutsceneFn)(BhCometCutsceneCallbackFn callback, s16 mode, s32 flag);

/* 4-byte cutscene phase/timer pair anchored at gArenaWork_0007. */
typedef struct BhCometSequenceState {
    s16 phase;                  /* 0x00: Active cutscene phase */
    s16 timer;                  /* 0x02: Frame counter within the phase */
} BhCometSequenceState;

/* Per-era fog distance entry anchored at gBhConst_0009 (4 bytes per era). */
typedef struct BhCometFogRangeEntry {
    s16 near_dist;              /* 0x00: Fog near clip distance */
    s16 far_dist;               /* 0x02: Fog far clip distance */
} BhCometFogRangeEntry;

/* 0x5C-byte vehicle slot structure pointed to by gGameData_0007. */
typedef struct BhCometVehicleSlot {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
    u8 data_06[0x1A];           /* 0x06..0x1F: Intermediate vehicle state fields */
    u16 flags_20;               /* 0x20: Vehicle status flags (bit 0x8000 active) */
    u8 data_22[0x3A];           /* 0x22..0x5B: Remaining vehicle state fields */
} BhCometVehicleSlot;

/* Union for converting a 32-bit guest pointer integer into typed pointers without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
    s16 *pos_ptr;
    BhCometVehicleSlot *vehicle;
} BhCometAddrConv;

#endif /* ERAS_ERA_COMET_HELPERS_H */
