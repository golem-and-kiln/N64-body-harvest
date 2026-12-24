#ifndef ERAS_ERA_SIBERIA_HELPERS_H
#define ERAS_ERA_SIBERIA_HELPERS_H

#include "common.h"

/* Invalid entity/slot sentinel and actor/building indices used across Siberia tasks. */
#define BH_SIBERIA_SLOT_NONE            0xFFU
#define BH_SIBERIA_ACTOR_SNOWBEAST      0x13U
#define BH_SIBERIA_ACTOR_PERSON         0x1BU
#define BH_SIBERIA_PLAYER_VEH_TYPE_5    5U
#define BH_SIBERIA_VEH_FLAG_ACTIVE_800  0x0800U
#define BH_SIBERIA_TICK_MASK_1F         0x1FU

/* Building indices and bitmask flags used by Siberia demolition and rescue hooks. */
#define BH_SIBERIA_T16_BLD_IDX          0xA0
#define BH_SIBERIA_T18_BLD_IDX          0x71
#define BH_SIBERIA_RESCUE_BLD_A         0x41
#define BH_SIBERIA_RESCUE_BLD_B         0x45
#define BH_SIBERIA_RESCUE_BLD_C         0x50
#define BH_SIBERIA_RESCUE_BLD_D         0x56
#define BH_SIBERIA_BLD_ROT_SHIFT        14U
#define BH_SIBERIA_BLD_ROT_QUAD_MASK    0x03U
#define BH_SIBERIA_BLD_FLAG_10000000    0x10000000U

/* Snowbeast spawn offset and demolition blast parameters (Siberia_Task_013..019). */
#define BH_SIBERIA_SNOWBEAST_X_OFF      0x320
#define BH_SIBERIA_BLAST_SCALE_MOD      50
#define BH_SIBERIA_BLAST_SCALE_BASE     0xC8
#define BH_SIBERIA_BIG_BANG_LEAD_TICKS  0x18
#define BH_SIBERIA_T16_START_TICK       0x15
#define BH_SIBERIA_T16_TICK_BIAS        0x14
#define BH_SIBERIA_T16_DESTROY_TICK     0xC8
#define BH_SIBERIA_T16_BURST_INTERVAL   0x18
#define BH_SIBERIA_T16_OFFSET_COUNT     6
#define BH_SIBERIA_T16_SINK_START_TICK  0x28
#define BH_SIBERIA_T16_SINK_STEP_Y      1
#define BH_SIBERIA_T18_DESTROY_TICK     0xC8
#define BH_SIBERIA_T18_BURST_INTERVAL   0x18
#define BH_SIBERIA_T18_OFFSET_COUNT     5
#define BH_SIBERIA_T18_SINK_START_TICK  0x28
#define BH_SIBERIA_T18_SINK_STEP_Y      1

/* Music, wave, cutscene, and screen-fade constants for Siberia_Task_017..019. */
#define BH_SIBERIA_MUSIC_TRACK_0A       0x0A
#define BH_SIBERIA_MUSIC_TRACK_0E       0x0E
#define BH_SIBERIA_WAVE_SCALE_ONE       1.0f
#define BH_SIBERIA_WAVE_PARAM_40        0x28
#define BH_SIBERIA_WAVE_PARAM_70        0x46
#define BH_SIBERIA_WAVE_PARAM_50        0x32
#define BH_SIBERIA_CUTSCENE_MODE_17     0x17
#define BH_SIBERIA_CUTSCENE_MODE_18     0x18
#define BH_SIBERIA_WORLD_FLAG_18        0x18
#define BH_SIBERIA_WORLD_FLAG_21        0x21
#define BH_SIBERIA_SEQ_INTRO_TICKS      2
#define BH_SIBERIA_SEQ_WEAPON_TICK      0x3C
#define BH_SIBERIA_SEQ_BLAST_TICKS      0xC9
#define BH_SIBERIA_SEQ_HUD_TICK         5
#define BH_SIBERIA_SEQ_HUD_Y_OFFSET     0x64
#define BH_SIBERIA_SEQ_HUD_PARAM_7      7
#define BH_SIBERIA_SEQ_FADE_STEP        0x0C
#define BH_SIBERIA_SEQ_FADE_MAX         0xF0
#define BH_SIBERIA_SEQ_FADE_OPAQUE      ((s8)0xFF)
#define BH_SIBERIA_SEQ_FADE_TICKS       0x15
#define BH_SIBERIA_SEQ_HOLD_TICKS       6

/* Rescue spawn geometry, countdown, and fixed-point trigonometry scale (Siberia_Task_021..022). */
#define BH_SIBERIA_TRIG_SCALE           32768.0
#define BH_SIBERIA_RESCUE_FWD_DIST      415.0
#define BH_SIBERIA_RESCUE_SIDE_DIST     130.0
#define BH_SIBERIA_TILE_TO_WORLD_SHIFT  8
#define BH_SIBERIA_COUNTDOWN_BASE       0x69
#define BH_SIBERIA_COUNTDOWN_LIMIT      0xC8
#define BH_SIBERIA_TASK22_DONE_VAL      0x14

/* Cutscene sequence phase states for Siberia_Task_018. */
typedef enum BhSiberiaSequencePhase {
    BH_SIBERIA_SEQ_PHASE_INTRO_WAIT = 0,
    BH_SIBERIA_SEQ_PHASE_BLAST_SINK = 1,
    BH_SIBERIA_SEQ_PHASE_FADE_IN    = 2,
    BH_SIBERIA_SEQ_PHASE_FADE_HOLD  = 3,
    BH_SIBERIA_SEQ_PHASE_FADE_OUT   = 4,
    BH_SIBERIA_SEQ_PHASE_DONE       = 5
} BhSiberiaSequencePhase;

/* Function-pointer types matching the real MIPS ABI of shared engine/overlay helpers. */
typedef void (*BhSiberiaVoidFn)(void);
typedef s32 (*BhSiberiaCutsceneFn)(void);
typedef s8 (*BhSiberiaRegisterHookFn)(BhSiberiaVoidFn hook_fn);
typedef s32 (*BhSiberiaUnregisterHookFn)(BhSiberiaVoidFn hook_fn);
typedef void (*BhSiberiaStartCutsceneFn)(BhSiberiaCutsceneFn callback, s16 mode, s32 flag);
typedef void (*BhSiberiaActorGridFn)(u8 actor_idx);

/* Union for converting between 32-bit guest addresses and generic pointers without casts. */
typedef union BhSiberiaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSiberiaAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraSiberiaHelpersBhSiberiaActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[8];      /* 0x06..0x0D: Intermediate actor fields */
    s16 rot_0E;         /* 0x0E: Target/orientation yaw */
    u8 data_10[4];      /* 0x10..0x13: Intermediate actor fields */
    s16 target_x;       /* 0x14: Target world X coordinate */
    u16 data_16;        /* 0x16..0x17: Actor halfword */
    s16 target_z;       /* 0x18: Target world Z coordinate */
    u8 data_1A[0x36];   /* 0x1A..0x4F: Trailing actor fields */
} EraSiberiaHelpersBhSiberiaActor;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct EraSiberiaHelpersBhSiberiaBuildingSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06;         /* 0x06: Building byte */
    u8 count_07;        /* 0x07: Remaining occupant/spawn count */
    u32 flags_08;       /* 0x08: Building orientation (bits 0..1) and state flags */
    u8 data_0C[3];      /* 0x0C..0x0E: Intermediate building bytes */
    s8 state_0F;        /* 0x0F: Building integrity/intact counter */
    u8 data_10[8];      /* 0x10..0x17: Trailing building fields */
} EraSiberiaHelpersBhSiberiaBuildingSlot;

/* 0x5C-byte vehicle/player slot entry in gBhState_0011. */
typedef struct EraSiberiaHelpersBhSiberiaVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Intermediate vehicle fields */
    u8 type_id;         /* 0x1A: Active vehicle/form type ID */
    u8 data_1B[5];      /* 0x1B..0x1F: Intermediate vehicle bytes */
    u16 flags_20;       /* 0x20: Vehicle status flags */
    u8 data_22[0x3A];   /* 0x22..0x5B: Trailing vehicle fields */
} EraSiberiaHelpersBhSiberiaVehicleSlot;

/* 4-byte cutscene sequence phase and timer pair anchored at gArenaWork_0007. */
typedef struct BhSiberiaSequenceState {
    s16 phase;          /* 0x00: Current sequence phase */
    s16 timer;          /* 0x02: Frame counter within phase */
} BhSiberiaSequenceState;

#endif /* ERAS_ERA_SIBERIA_HELPERS_H */
