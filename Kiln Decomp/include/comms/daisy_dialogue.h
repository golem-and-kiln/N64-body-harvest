#ifndef COMMS_DAISY_DIALOGUE_H
#define COMMS_DAISY_DIALOGUE_H

#include "common.h"

/* Entity target reference types used in dialogue and mission condition records. */
enum BhDialogueTargetKind {
    BH_TARGET_PLAYER     = 0x98,
    BH_TARGET_BUILDING   = 0x99,
    BH_TARGET_VEHICLE    = 0x9A,
    BH_TARGET_CHARACTER  = 0x9B,
    BH_TARGET_LOCATION   = 0xAD,
    BH_TARGET_RANDOM_OBJ = 0xAF
};

/* Condition evaluation opcodes stored in BhDialogueCondition.opcode. */
enum BhConditionOpcode {
    BH_COND_WITHIN_TILES     = 0x89,
    BH_COND_BEYOND_TILES     = 0x8A,
    BH_COND_IS_DAMAGED       = 0x8C,
    BH_COND_NOT_DAMAGED      = 0x8D,
    BH_COND_IS_DESTROYED     = 0x8E,
    BH_COND_NOT_DESTROYED    = 0x8F,
    BH_COND_IS_INSIDE        = 0x91,
    BH_COND_NOT_INSIDE       = 0x92,
    BH_COND_MISSION_COMPLETE = 0x95,
    BH_COND_MISSION_FAILED   = 0x96,
    BH_COND_TIMER_LT         = 0xA6,
    BH_COND_TIMER_GE         = 0xA7,
    BH_COND_WAVE_MUTATED     = 0xAA,
    BH_COND_WAVE_DESTROYED   = 0xAB,
    BH_COND_NOT_BURNING      = 0xB1,
    BH_COND_NEVER            = 0xB2,
    BH_COND_ALWAYS           = 0xB3,
    BH_COND_IS_BURNING       = 0xB5,
    BH_COND_HAS_KEY          = 0xB9,
    BH_COND_MISSING_KEY      = 0xBA
};

/* Wave state values returned by World_Routine_009. */
enum BhWaveStatus {
    BH_WAVE_MUTATED   = 2,
    BH_WAVE_DESTROYED = 3
};

#define BH_DIALOGUE_RULE_COUNT     64
#define BH_DAISY_SPEAKER_MIN_ID    0x46
#define BH_DAISY_TIMER_INACTIVE    (-1)
#define BH_DAISY_FRAMES_PER_SEC    30

#define BH_VEHICLE_STRIDE_WORDS    23
#define BH_BUILDING_SLOT_WORDS     5

#define BH_BUILDING_FLAG_BURNING   0x10000U
#define BH_BUILDING_FLAG_EXTINGUISHED_MASK 0x11000U

#define BH_POWERUP_QUEUE_MAX_IDX   0x0F
#define BH_POWERUP_SLOT_EMPTY      (-1)

#define BH_CUTSCENE_ERA_GREECE     1
#define BH_CUTSCENE_ERA_SIBERIA    3
#define BH_CUTSCENE_GREECE_KEY     0x0B
#define BH_CUTSCENE_SIBERIA_KEY_A  0x31
#define BH_CUTSCENE_SIBERIA_KEY_B  0x26
#define BH_CUTSCENE_MIN_PROGRESS   0x401

#define BH_PROFILER_MICROSEC_SCALE 1000000ULL
#define BH_PROFILER_PIXEL_DIVISOR  347ULL
#define BH_PROFILER_BAR_X_ORIGIN   0x20U
#define BH_PROFILER_TICK_START_X   0x110U
#define BH_PROFILER_TICK_STEP_X    0x30U
#define BH_PROFILER_TICK_COUNT     6

#define BH_BG_SCROLL_MOD_WRAP      0x400U
#define BH_BG_ANIM_TICK_MAX        0xFA1U
#define BH_SCREEN_WIDTH            320
#define BH_SCREEN_HEIGHT           240

typedef union BhCommsOpaqueHandle {
    uintptr_t addr;
    void *ptr;
} BhCommsOpaqueHandle;

typedef s32 (*BhBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* 3-byte target reference in dialogue conditions and random object table. */
typedef struct BhDialogueTargetRef {
    u8 kind;
    u8 index;
    u8 extra;
} BhDialogueTargetRef;

/* 9-byte condition entry evaluated against world/entity state. */
typedef struct BhDialogueCondition {
    BhDialogueTargetRef subject;
    BhDialogueTargetRef target;
    u8 param_a;
    u8 param_b;
    u8 opcode;
} BhDialogueCondition;

/* 6-byte dialogue trigger rule mapping speaker/conditions to a message ID. */
typedef struct BhDialogueRule {
    u8 active;
    u8 speaker_id;
    u8 cond_start;
    u8 cond_count;
    u8 dialogue_id;
    u8 delay_seconds;
} BhDialogueRule;

/* 64-bit bitmask tracking which Daisy radio messages have already played. */
typedef struct BhDialoguePlayedMask {
    s32 hi_bits;
    s32 lo_bits;
} BhDialoguePlayedMask;

/* Minimal 0x5C-byte vehicle stride record for player vehicle pointer checks. */
typedef struct BhVehicleRecord {
    u32 words[BH_VEHICLE_STRIDE_WORDS];
} BhVehicleRecord;

/* Minimal 0x18-byte building flags slice starting at gBhState_0016. */
typedef struct BhBuildingFlagsEntry {
    u32 flags;
    u32 trailing_words[BH_BUILDING_SLOT_WORDS];
} BhBuildingFlagsEntry;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhGfxCmd {
    u32 w0;
    u32 w1;
} BhGfxCmd;

#endif /* COMMS_DAISY_DIALOGUE_H */
