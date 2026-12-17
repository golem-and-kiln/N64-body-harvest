#ifndef CORE_GAME_LOOP_AND_MODE_DISPATCH_H
#define CORE_GAME_LOOP_AND_MODE_DISPATCH_H

#include "common.h"

/* Mission script buffer, pool capacities, and debug stat limits. */
#define BH_DISPATCH_SCRIPT_BUF_SIZE   0x800
#define BH_DISPATCH_MAX_MISSIONS      0x18
#define BH_DISPATCH_MISSION_LIMIT     0x19
#define BH_DISPATCH_MAX_RULES         0x80
#define BH_DISPATCH_MAX_DIALOGUE_RULES 0x40
#define BH_DISPATCH_MAX_CONDITIONS    0xFF
#define BH_DISPATCH_MAX_COMMANDS      0xFE
#define BH_DISPATCH_MAX_INFO_ENTRIES  0x40
#define BH_DISPATCH_MAX_RANDOM_OBJS   0x10
#define BH_DISPATCH_MAX_CMD_OBJS      0x10
#define BH_DISPATCH_MAX_CHARACTERS    0x10

/* Table dimensions and stride constants. */
#define BH_DISPATCH_ERA_MISSION_SLOTS 4
#define BH_DISPATCH_CALLBACK_COUNT    16
#define BH_DISPATCH_CALLBACK_LAST     15
#define BH_DISPATCH_MISSION_TIMER_CNT 15
#define BH_DISPATCH_BLDG_MASK_WORDS   8
#define BH_DISPATCH_TEXT_BLOCK_STRIDE 0x226
#define BH_DISPATCH_VEHICLE_DATA_BYTES 0x1E
#define BH_DISPATCH_VEHICLE_TAIL_BYTES 0x1E
#define BH_DISPATCH_COND_PAYLOAD_BYTES 9
#define BH_DISPATCH_QUERY_COUNT       18

/* Bitmask helpers and mission prompt sentinel values. */
#define BH_DISPATCH_BYTE_MASK         0xFF
#define BH_DISPATCH_WORD_SHIFT        5
#define BH_DISPATCH_BIT_MOD_MASK      0x1F
#define BH_DISPATCH_VEH_FLAG_CLEAR15  0x7FFFU
#define BH_DISPATCH_TIMER_INACTIVE    0xFFU
#define BH_DISPATCH_TIMER_PERIOD      20U
#define BH_DISPATCH_COMMS_TICK_MIN    0xDDU
#define BH_DISPATCH_TEXT_NONE         0x6EU
#define BH_DISPATCH_PROMPT_ACTIVE     0x73

/* Dialogue rule defaults and speaker validation bounds. */
#define BH_DISPATCH_DIALOGUE_ACTIVE   4U
#define BH_DISPATCH_DIALOGUE_DELAY    3U
#define BH_DISPATCH_SPEAKER_MIN       0x46U
#define BH_DISPATCH_SPEAKER_MAX       0x48U

/* Era dispatch state values and Greece wave activation constants. */
#define BH_DISPATCH_STATE_RUN_OP      0x0A
#define BH_DISPATCH_STATE_OP_DONE     0x09
#define BH_DISPATCH_ERA_OP_GREECE     0x12
#define BH_DISPATCH_ERA_OP_JAVA       0x13
#define BH_DISPATCH_GREECE_BIT_IDX    0x15
#define BH_DISPATCH_GREECE_WAVE_ID    8
#define BH_DISPATCH_WAVE_FLAG_ACTIVE  (-0x8000)
#define BH_DISPATCH_DESTRUCTIBLE_MODE 2
#define BH_DISPATCH_VEH_STATE_ACTIVE  1

/* Mission rule trigger types stored in BhDispatchMissionRule::trigger_type. */
typedef enum BhDispatchRuleType {
    BH_DISPATCH_RULE_NONE      = 0,
    BH_DISPATCH_RULE_ACTIVATE  = 1, /* Triggered by 0xB7: activates mission and runs 0x84 actions */
    BH_DISPATCH_RULE_OUTCOME_A = 2, /* Triggered by 0x82: runs GameLoop_076 and 0x85 actions */
    BH_DISPATCH_RULE_OUTCOME_B = 3  /* Triggered by 0x83: runs GameLoop_077 and 0x86 actions */
} BhDispatchRuleType;

/* Era identifiers read from gBhState_0004. */
typedef enum BhDispatchEraId {
    BH_DISPATCH_ERA_GREECE  = 1,
    BH_DISPATCH_ERA_JAVA    = 2,
    BH_DISPATCH_ERA_AMERICA = 3,
    BH_DISPATCH_ERA_SIBERIA = 4,
    BH_DISPATCH_ERA_COMET   = 5
} BhDispatchEraId;

/* Mission bytecode tokens and opcodes consumed during mission parsing and scanning. */
typedef enum BhDispatchScriptToken {
    BH_DISPATCH_TOK_COMPLETE    = 0x82,
    BH_DISPATCH_TOK_FAIL        = 0x83,
    BH_DISPATCH_TOK_CMD_START   = 0x84,
    BH_DISPATCH_TOK_CMD_A       = 0x85,
    BH_DISPATCH_TOK_CMD_B       = 0x86,
    BH_DISPATCH_TOK_END         = 0x87,
    BH_DISPATCH_TOK_DESTROYED   = 0x8E,
    BH_DISPATCH_TOK_PROMPT      = 0x90,
    BH_DISPATCH_TOK_DELAY       = 0x94,
    BH_DISPATCH_TOK_BUILDING    = 0x99,
    BH_DISPATCH_CMD_VEHICLE     = 0x9C,
    BH_DISPATCH_TOK_CHARACTER   = 0xA8,
    BH_DISPATCH_TOK_RANDOM_OBJ  = 0xB0,
    BH_DISPATCH_TOK_COND_BLOCK  = 0xB7,
    BH_DISPATCH_TOK_MSG_HEADER  = 0xB9
} BhDispatchScriptToken;

typedef void (*BhDispatchCallbackFn)(void);
typedef s32 (*BhDispatchBitmaskTestFn)(s32 group_idx, s32 bit_idx);
typedef s32 (*BhDispatchEvalCondFn)(void *cond_ptr);

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhDispatchAddrConv {
    uintptr_t addr;
    void *ptr;
    u8 *u8_ptr;
    u32 *u32_ptr;
    const void *const_ptr;
    void (*void_fn)(void);
    BhDispatchBitmaskTestFn bitmask_test_fn;
    BhDispatchEvalCondFn eval_cond_fn;
} BhDispatchAddrConv;

/* 6-byte mission rule header stored in gArenaWork_0180. */
typedef struct BhDispatchMissionRule {
    u8 trigger_type; /* 0x00: BhDispatchRuleType (0..3) */
    u8 mission_id;   /* 0x01: Owning mission index */
    u8 cond_start;   /* 0x02: Starting condition index in gBhState_0190 */
    u8 cond_count;   /* 0x03: Number of conditions attached to this rule */
    u8 action_idx;   /* 0x04: Starting action index in gArenaWork_0184 (0xFF = none) */
    u8 slot_05;      /* 0x05: Trailing alignment byte */
} BhDispatchMissionRule;

/* 6-byte dialogue trigger rule stored in gBhState_0189. */
typedef struct BhDispatchDialogueRule {
    u8 active;        /* 0x00: Active state flag (4 when populated) */
    u8 speaker_id;    /* 0x01: Speaker / message format identifier */
    u8 cond_start;    /* 0x02: Starting condition index in gBhState_0190 */
    u8 cond_count;    /* 0x03: Number of conditions attached to this rule */
    u8 dialogue_id;   /* 0x04: Zero-based dialogue message index */
    u8 delay_seconds; /* 0x05: Trigger delay in seconds (default 3) */
} BhDispatchDialogueRule;

/* 9-byte condition entry stored in gBhState_0190. */
typedef struct BhDispatchCondition {
    u8 data[BH_DISPATCH_COND_PAYLOAD_BYTES];
} BhDispatchCondition;

/* 3-byte mission command record stored in gArenaWork_0184. */
typedef struct BhDispatchCommand {
    u8 opcode; /* 0x00: Command opcode */
    u8 arg1;   /* 0x01: Primary operand (e.g. vehicle index for 0x9C) */
    u8 arg2;   /* 0x02: Secondary operand */
} BhDispatchCommand;

/* 4-byte mission map info record stored in gArenaWork_0201. */
typedef struct BhDispatchInfoEntry {
    u8 mission_and_flag; /* 0x00: Mission index and alt flag */
    u8 target_kind;      /* 0x01: Target type opcode (e.g. 0x99 = building) */
    u8 target_index;     /* 0x02: Target entity/building index */
    u8 target_extra;     /* 0x03: Extra target byte */
} BhDispatchInfoEntry;

/* 2-byte script tail pair stored in gArenaWork_0203. */
typedef struct BhDispatchBytePair {
    u8 first;  /* 0x00: First pair byte */
    u8 second; /* 0x01: Second pair byte */
} BhDispatchBytePair;

/* 0x10-byte per-era mission slot list stored in gGameData_0027. */
typedef struct BhDispatchEraMissions {
    s32 mission_ids[BH_DISPATCH_ERA_MISSION_SLOTS];
} BhDispatchEraMissions;

/* 0x5C-byte vehicle slot slice in gBhState_0011 inspected by GameLoop_069. */
typedef struct BhDispatchVehicleSlot {
    u8 data_00[BH_DISPATCH_VEHICLE_DATA_BYTES]; /* 0x00..0x1D: Position and identity fields */
    u16 state_1E;                               /* 0x1E: Status halfword */
    u16 flags_20;                               /* 0x20: Vehicle flags (bit 15 cleared when inactive) */
    u8 data_22[0x1A];                           /* 0x22..0x3B: Physics and state fields */
    s16 state_3C;                               /* 0x3C: Destructible/active flag tested against 1 */
    u8 data_3E[BH_DISPATCH_VEHICLE_TAIL_BYTES]; /* 0x3E..0x5B: Trailing vehicle state */
} BhDispatchVehicleSlot;

#endif /* CORE_GAME_LOOP_AND_MODE_DISPATCH_H */
