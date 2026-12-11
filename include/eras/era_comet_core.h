#ifndef ERAS_ERA_COMET_CORE_H
#define ERAS_ERA_COMET_CORE_H

#include "common.h"

/* Script dispatch table size and named opcodes for Comet_DispatchScriptOp. */
#define BH_COMET_OP_TABLE_COUNT           0x14
#define BH_COMET_CUTSCENE_MODE_24         0x24

typedef enum BhCometScriptOp {
    BH_COMET_OP_START_BOSS_SEQUENCE = 0x15, /* Triggers Comet_Task_028 cutscene */
    BH_COMET_OP_START_TASK_74       = 0x16, /* Starts Comet_Task_074 overlay hook */
    BH_COMET_OP_ADVANCE_OBJECTIVE   = 0x44, /* Increments objective via World_Routine_006 */
    BH_COMET_OP_UPDATE_OBJECTIVE    = 0x45  /* Updates comet mission objectives */
} BhCometScriptOp;

/* Effect-pair pool sentinel and parameters used in Comet_Task_001 and Comet_Task_002. */
#define BH_COMET_PAIR_INVALID             (-3)
#define BH_COMET_PAIR_CATEGORY            0x0B
#define BH_COMET_PAIR_SPAWN_KIND          (-0x0B)
#define BH_COMET_PAIR_LAYER_PRIMARY       1U
#define BH_COMET_PAIR_LAYER_SECONDARY     2U
#define BH_COMET_PAIR_RELEASE_FLAG        1

/* Barrier crystal effect pillars, bitmask flags, and building setup in Comet_Task_003. */
#define BH_COMET_PILLAR_GROUP_COUNT       4
#define BH_COMET_PILLAR_VEHICLE_COUNT     5
#define BH_COMET_PILLAR_EFFECT_RADIUS     0x07D0
#define BH_COMET_PILLAR_EFFECT_HEIGHT     0x01F4
#define BH_COMET_PILLAR_X_WEST            (-0x3BF6)
#define BH_COMET_PILLAR_X_EAST            0x1000
#define BH_COMET_PILLAR_Z_NORTH           0x37F5
#define BH_COMET_PILLAR_Z_SOUTH           (-0x3BF6)
#define BH_COMET_PILLAR_PROBE_Z_NORTH     0x3900
#define BH_COMET_PILLAR_PROBE_Z_SOUTH     (-0x3900)
#define BH_COMET_SINGLE_TRIGGER_COUNT     4
#define BH_COMET_BOSS_BUILDING_Y          0x7D00

#define BH_COMET_FLAG_CRYSTAL_0           0x29
#define BH_COMET_FLAG_CRYSTAL_1           0x2A
#define BH_COMET_FLAG_CRYSTAL_2           0x2B
#define BH_COMET_FLAG_CRYSTAL_3           0x2C
#define BH_COMET_FLAG_PILLAR_NW           0x2D
#define BH_COMET_FLAG_PILLAR_NE           0x2E
#define BH_COMET_FLAG_PILLAR_SW           0x2F
#define BH_COMET_FLAG_PILLAR_SE           0x30

/* Force-field barrier rendering and vertex generation constants in Comet_Task_004/005. */
#define BH_COMET_BARRIER_COUNT            9
#define BH_COMET_BARRIER_ROWS             3
#define BH_COMET_BARRIER_COLS             5
#define BH_COMET_BARRIER_VTX_PER_ROW      10U
#define BH_COMET_BARRIER_TRIS_LIMIT       8
#define BH_COMET_BARRIER_RENDER_RANGE     0x0190
#define BH_COMET_BARRIER_SCALE            0x40
#define BH_COMET_BARRIER_BASE_Y           0x64
#define BH_COMET_BARRIER_ROW_STEP_Y       0x55
#define BH_COMET_BARRIER_HALF_HEIGHT      10
#define BH_COMET_BARRIER_WAVE_HALF_PERIOD 10U
#define BH_COMET_BARRIER_WAVE_FULL_PERIOD 20U
#define BH_COMET_BARRIER_PHASE_TICK_STEP  0x09C4U
#define BH_COMET_BARRIER_PHASE_COL_STEP   0x07D0U
#define BH_COMET_BARRIER_PHASE_ROW_STEP   0x1D4CU
#define BH_COMET_BARRIER_PHASE_MASK       0xFFFFU
#define BH_COMET_TRIG_FIXED_SCALE         32768.0
#define BH_COMET_COLOR_BASE               150.0
#define BH_COMET_COLOR_AMPLITUDE          100.0
#define BH_COMET_COLOR_GREEN              0x28U
#define BH_COMET_COLOR_ALPHA              0x64U
#define BH_COMET_SPARK_MOD_BASE           0x1E
#define BH_COMET_SPARK_MOD_RAND           40

/* F3DEX display list commands and matrix constants for Comet barrier rendering. */
#define BH_COMET_GFX_MTX_MODEL_LOAD       0x01020040U
#define BH_COMET_GFX_VTX_BARRIER_ROW      0x0400289FU
#define BH_COMET_GFX_CLEAR_GEOM           0xB6000000U
#define BH_COMET_GFX_SET_GEOM             0xB7000000U
#define BH_COMET_GFX_TRI1                 0xBF000000U
#define BH_COMET_GFX_PIPE_SYNC            0xE7000000U
#define BH_COMET_GFX_GEOM_CULL_BACK       0x00002000U
#define BH_COMET_PHYS_ADDR_MASK           0x1FFFFFFFU
#define BH_COMET_MTX_SIZE_BYTES           0x40

/* Barrier proximity SFX, collision hitbox, and crystal destruction timer constants. */
#define BH_COMET_BARRIER_FLAG_OFFSET      0x0A
#define BH_COMET_BARRIER_SFX_DIST_SQ      0x001E8480
#define BH_COMET_BARRIER_SFX_ID           0x017F
#define BH_COMET_BARRIER_HITBOX_KIND      1U
#define BH_COMET_BARRIER_HITBOX_ID_BASE   0x64
#define BH_COMET_BARRIER_HITBOX_HALF_NEAR 0x28
#define BH_COMET_BARRIER_HITBOX_HALF_FAR  0xAA
#define BH_COMET_BARRIER_HITBOX_HALF_Y    0x0148

#define BH_COMET_COMM_MSG_CRYSTAL_DOWN    0x00E0U
#define BH_COMET_CRYSTAL_TIMER_TICKS      0x28
#define BH_COMET_CRYSTAL_STAGE_1          1
#define BH_COMET_CRYSTAL_STAGE_2          2
#define BH_COMET_CRYSTAL_STAGE_3          3
#define BH_COMET_CRYSTAL_STAGE_4          4

/* Function-pointer types for script dispatch, overlay hooks, cutscenes, and hitboxes. */
typedef void (*BhCometVoidFn)(void);
typedef void (*BhCometScriptOpFn)(s16 op_id);
typedef s32 (*BhCometCutsceneCallbackFn)(void);
typedef void (*BhCometStartCutsceneFn)(BhCometCutsceneCallbackFn callback, s16 mode, s32 flag);
typedef s32 (*BhCometBitmaskTestFn)(s32 high_word, s32 bit_index);
typedef s8 (*BhCometRegisterHookFn)(BhCometVoidFn hook_fn);
typedef s32 (*BhCometUnregisterHookFn)(BhCometVoidFn hook_fn);
typedef s32 (*BhCometRegisterHitboxFn)(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 param_5,
    s32 param_6,
    s32 param_7,
    s16 half_x,
    s16 half_y,
    s16 half_z,
    void *cb_a,
    void *cb_b
);

/* Union converting 32-bit guest addresses stored in globals to/from pointers without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* 0x1C-byte paired-effect slot entry in gArenaWork_0024. */
typedef struct BhCometEffectPairSlot {
    u8 data_00[0x14];
    s16 partner_idx;
    u8 data_16[6];
} BhCometEffectPairSlot;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhCometBuildingSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x12];
} BhCometBuildingSlot;

/* 0x0C-byte Comet barrier descriptor entry in gCometData_0003. */
typedef struct BhCometBarrierEntry {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    s16 length;
    s16 orientation;
    u8 active;
    u8 data_0B;
} BhCometBarrierEntry;

/* Position prefix of the active player/vehicle struct pointed to by gBhState_0019. */
typedef struct BhCometPlayerPosView {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
} BhCometPlayerPosView;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhCometGfxCmd {
    u32 w0;
    u32 w1;
} BhCometGfxCmd;

/* 16-byte N64 vertex record emitted into gBhState_0040. */
typedef struct BhCometVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhCometVtx;

/* Descriptor for a barrier-pillar effect and its fallback vehicle activations. */
typedef struct BhCometPillarEffectDesc {
    s32 flag_bit;
    s16 *effect_slot;
    s16 pos_x;
    s16 probe_z;
    s16 pos_z;
    s32 vehicle_ids[BH_COMET_PILLAR_VEHICLE_COUNT];
} BhCometPillarEffectDesc;

/* Descriptor for a single crystal flag-to-vehicle trigger. */
typedef struct BhCometVehicleTriggerDesc {
    s32 flag_bit;
    s32 vehicle_id;
} BhCometVehicleTriggerDesc;

#endif /* ERAS_ERA_COMET_CORE_H */
