#ifndef ERAS_ERA_GREECE_CORE_H
#define ERAS_ERA_GREECE_CORE_H

#include "common.h"

/* Script dispatch table size and named opcodes for Greece_DispatchScriptOp. */
#define BH_GREECE_OP_TABLE_COUNT             0x14

typedef enum BhGreeceScriptOp {
    BH_GREECE_OP_CUTSCENE_HARVESTERS_A = 0x14,
    BH_GREECE_OP_CUTSCENE_HARVESTERS_B = 0x15,
    BH_GREECE_OP_CUTSCENE_TASK_18      = 0x16,
    BH_GREECE_OP_TASK_22               = 0x17,
    BH_GREECE_OP_TASK_23               = 0x18,
    BH_GREECE_OP_TASK_24               = 0x19,
    BH_GREECE_OP_ADVANCE_OBJECTIVE     = 0x44,
    BH_GREECE_OP_TASK_21               = 0x45
} BhGreeceScriptOp;

/* Cutscene mode parameters passed to AlienHarvesters_035. */
#define BH_GREECE_CUTSCENE_MODE_0            0
#define BH_GREECE_CUTSCENE_MODE_1            1
#define BH_GREECE_CUTSCENE_MODE_4            4
#define BH_GREECE_CUTSCENE_MODE_5            5

/* World bitmask indices and state flags used in Greece tasks. */
#define BH_GREECE_FLAG_0B                    0x0B
#define BH_GREECE_FLAG_0F                    0x0F
#define BH_GREECE_FLAG_17                    0x17
#define BH_GREECE_FLAG_19                    0x19
#define BH_GREECE_FLAG_1A                    0x1A
#define BH_GREECE_FLAG_1E                    0x1E
#define BH_GREECE_FLAG_2A                    0x2A
#define BH_GREECE_STATE_45_VALUE             0x77

/* Tile trigger coordinates and dialogue IDs for Greece_Task_002. */
#define BH_GREECE_TRIGGER_TILE_X             (-0x1A)
#define BH_GREECE_TRIGGER_TILE_Z             (-0x26)
#define BH_GREECE_TRIGGER_RANGE              2
#define BH_GREECE_COMM_MSG_100               0x0100U

/* Phases of the vehicle-lock sequence managed by Greece_Task_004 and Greece_Task_005. */
typedef enum BhGreeceTask4Phase {
    BH_GREECE_TASK4_PHASE_INIT      = 0,
    BH_GREECE_TASK4_PHASE_1         = 1,
    BH_GREECE_TASK4_PHASE_2         = 2,
    BH_GREECE_TASK4_PHASE_3         = 3,
    BH_GREECE_TASK4_PHASE_4         = 4,
    BH_GREECE_TASK4_PHASE_ABORT     = 5,
    BH_GREECE_TASK4_PHASE_EXIT_WAIT = 6,
    BH_GREECE_TASK4_PHASE_CLEANUP   = 7,
    BH_GREECE_TASK4_PHASE_8         = 8
} BhGreeceTask4Phase;

/* Timers, slot states, flags, and dialogue IDs used by Greece_Task_004. */
#define BH_GREECE_TASK4_TIMER_MAX            0x03E8
#define BH_GREECE_TASK4_TIMEOUT              0x01F5
#define BH_GREECE_TASK4_INIT_MSG_TICK        0x48
#define BH_GREECE_TASK4_STEP_DELAY           0x14
#define BH_GREECE_PLAYER_TYPE_2              2U
#define BH_GREECE_PLAYER_TYPE_3              3U
#define BH_GREECE_PLAYER_FLAG_ACTIVE         0x0002U
#define BH_GREECE_SLOT_FLAG_DISABLED         2U
#define BH_GREECE_ARENA_FLAG_22              0x00400000U
#define BH_GREECE_COMM_MSG_E8                0x00E8U
#define BH_GREECE_COMM_MSG_E9                0x00E9U
#define BH_GREECE_COMM_MSG_EA                0x00EAU
#define BH_GREECE_COMM_MSG_EB                0x00EBU
#define BH_GREECE_COMM_MSG_EC                0x00ECU

/* Timer constants used by Greece_Task_006 and Greece_Task_007. */
#define BH_GREECE_TIMER_STEP                 0x0055
#define BH_GREECE_TIMER_MIN_THRESHOLD        0x0401
#define BH_GREECE_TIMER_MIN_VALUE            0x0400
#define BH_GREECE_TIMER_INIT_VALUE           0x38A4
#define BH_GREECE_MUSIC_TRACK_1              1

/* Countdown and building target constants for Greece_Task_008..011. */
#define BH_GREECE_COUNTDOWN_BASE             0xBD
#define BH_GREECE_COUNTDOWN_SHOW_THRESHOLD   0xB5
#define BH_GREECE_COUNTDOWN_DELAY            0x0A
#define BH_GREECE_OBJ_STAGE_5                5U
#define BH_GREECE_TARGET_BLDG_COUNT          4
#define BH_GREECE_TARGET_BLDG_37             0x37U
#define BH_GREECE_TARGET_BLDG_39             0x39U
#define BH_GREECE_TARGET_BLDG_3E             0x3EU
#define BH_GREECE_TARGET_BLDG_3F             0x3FU
#define BH_GREECE_BLDG_FLAG_10000            0x00010000U
#define BH_GREECE_COLLISION_PARAM_3          3U

/* Function-pointer types for script dispatch, overlay hooks, and cutscenes. */
typedef void (*BhGreeceVoidFn)(void);
typedef s32 (*BhGreeceCutsceneCallbackFn)(void);
typedef void (*BhGreeceStartCutsceneFn)(BhGreeceCutsceneCallbackFn callback, s16 mode, s32 flag);
typedef s32 (*BhGreeceBitmaskTestFn)(s32 high_word, s32 bit_index);
typedef s8 (*BhGreeceRegisterHookFn)(BhGreeceVoidFn hook_fn);
typedef s32 (*BhGreeceUnregisterHookFn)(BhGreeceVoidFn hook_fn);

/* Union for converting between 32-bit guest virtual addresses and pointers without casts. */
typedef union BhGreeceAddrConv {
    uintptr_t addr;
    void *ptr;
} BhGreeceAddrConv;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct BhGreeceVehicleSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x1A];
    u16 flags_20;
    u8 data_22[0x3A];
} BhGreeceVehicleSlot;

/* Active player/vehicle dynamic work struct referenced by gBhState_0019. */
typedef struct BhGreecePlayerView {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x14];
    u8 type_id;
    u8 data_1B[0x05];
    u16 flags_20;
    u8 data_22[0x3A];
} BhGreecePlayerView;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhGreeceBuildingSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 type_id;
    u8 count_07;
    u32 flags_08;
    u8 data_0C[3];
    s8 health;
    u32 flags_10;
    u32 data_14;
} BhGreeceBuildingSlot;

/* 4-byte state block at gGreeceData_0019 used by Greece_Task_004 and Greece_Task_005. */
typedef struct BhGreeceTask4State {
    s16 timer;
    s16 vehicle_slot;
} BhGreeceTask4State;

#endif /* ERAS_ERA_GREECE_CORE_H */
