#ifndef CORE_GAME_LOOP_AND_MODE_STATE_H
#define CORE_GAME_LOOP_AND_MODE_STATE_H

#include "common.h"

/* Cheat input ring-buffer size, reset fill character, and activation tag ("ICHEAT"). */
#define BH_CHEAT_BUF_LEN             10
#define BH_CHEAT_FILL_CHAR           '-'
#define BH_CHEAT_ENTRY_COUNT         21
#define BH_CHEAT_MIN_LEN             4
#define BH_CHEAT_MSG_BASE            0x77
#define BH_CHEAT_TAG_0               0x49U
#define BH_CHEAT_TAG_1               0x43U
#define BH_CHEAT_TAG_2               0x48U
#define BH_CHEAT_TAG_3               0x45U
#define BH_CHEAT_TAG_4               0x41U
#define BH_CHEAT_TAG_5               0x54U

/* N64 controller button bitmasks mapped to cheat input characters in GameLoop_042. */
typedef enum BhCheatButtonMask {
    BH_CHEAT_BTN_CRIGHT = 0x0001,
    BH_CHEAT_BTN_CLEFT  = 0x0002,
    BH_CHEAT_BTN_CDOWN  = 0x0004,
    BH_CHEAT_BTN_CUP    = 0x0008,
    BH_CHEAT_BTN_DRIGHT = 0x0100,
    BH_CHEAT_BTN_DLEFT  = 0x0200,
    BH_CHEAT_BTN_DDOWN  = 0x0400,
    BH_CHEAT_BTN_DUP    = 0x0800,
    BH_CHEAT_BTN_Z      = 0x2000,
    BH_CHEAT_BTN_B      = 0x4000,
    BH_CHEAT_BTN_A      = 0x8000
} BhCheatButtonMask;

/* Target reference kinds validated by GameLoop_045 and resolved by World_Routine_008. */
typedef enum BhStateTargetKind {
    BH_STATE_TARGET_PLAYER     = 0x98,
    BH_STATE_TARGET_BUILDING   = 0x99,
    BH_STATE_TARGET_VEHICLE    = 0x9A,
    BH_STATE_TARGET_CHARACTER  = 0x9B,
    BH_STATE_TARGET_LOCATION   = 0xAD,
    BH_STATE_TARGET_RANDOM_OBJ = 0xAF
} BhStateTargetKind;

/* Scripted event action opcodes executed by GameLoop_043 and recognized by GameLoop_046. */
typedef enum BhEventActionOp {
    BH_EVENT_OP_HARVESTER      = 0x9C,
    BH_EVENT_OP_TRIGGER_CHEAT  = 0x9D,
    BH_EVENT_OP_PLACE_OR_FLAG  = 0x9E,
    BH_EVENT_OP_TERRAIN_ACTION = 0x9F,
    BH_EVENT_OP_SPAWN_SCENE    = 0xA0,
    BH_EVENT_OP_WAVE_OR_SCORE  = 0xA2,
    BH_EVENT_OP_ERA_DISPATCH   = 0xA3,
    BH_EVENT_OP_COMMS_MESSAGE  = 0xA4,
    BH_EVENT_OP_CLEAR_FLAG     = 0xA5,
    BH_EVENT_OP_END_RANGE      = 0xA6,
    BH_EVENT_OP_SENTINEL       = 0xA9
} BhEventActionOp;

/* Wave parameter dispatch sub-codes used in GameLoop_043 opcode 0xA2. */
typedef enum BhWaveDispatchOp {
    BH_WAVE_DISPATCH_2 = 2,
    BH_WAVE_DISPATCH_3 = 3,
    BH_WAVE_DISPATCH_4 = 4,
    BH_WAVE_DISPATCH_5 = 5,
    BH_WAVE_DISPATCH_6 = 6,
    BH_WAVE_DISPATCH_7 = 7,
    BH_WAVE_DISPATCH_8 = 8,
    BH_WAVE_DISPATCH_9 = 9
} BhWaveDispatchOp;

/* Event script constants, arena reset counts, and spawn jitter parameters. */
#define BH_EVENT_INDEX_NONE          0xFFU
#define BH_EVENT_BUILDING_FLAG_MASK  0x3CU
#define BH_EVENT_BUILDING_FLAG_KEEP  0xC3U
#define BH_EVENT_ACTOR_X_BIAS        0x104
#define BH_EVENT_SPAWN_Y_OFFSET      0x100
#define BH_EVENT_SPAWN_JITTER_MASK   0x3FFU
#define BH_EVENT_SPAWN_DIR_SCALE     500.0f
#define BH_EVENT_SPAWN_JITTER_BIAS   511.0f
#define BH_EVENT_WAVE_ARG_MIN        0xA5U
#define BH_EVENT_WAVE_ARG_MAX        0xACU
#define BH_EVENT_WAVE_ARG_BASE       0xA3
#define BH_EVENT_WAVE_VAL_10         0xA
#define BH_EVENT_WAVE_VAL_100        0x64
#define BH_EVENT_WAVE_VAL_5          5
#define BH_EVENT_WAVE_VAL_3          3
#define BH_EVENT_WAVE_VAL_8          8
#define BH_EVENT_WAVE_VAL_DEFAULT    (-0x8000)
#define BH_EVENT_SCORE_ARG_LIMIT     0x65
#define BH_EVENT_SCORE_MULTIPLIER    100
#define BH_EVENT_BITMASK_ARG_BASE    0x64
#define BH_EVENT_ERA_OP_STRIDE       20
#define BH_EVENT_COMMS_ERA_STRIDE    50

#define BH_ARENA_CLEAR_BYTES         0x2580
#define BH_ARENA_RECORD_COUNT        24
#define BH_ARENA_FLAGS4_COUNT        64
#define BH_ARENA_SLOT6_COUNT         128
#define BH_ARENA_STATE_FLAG_COUNT    16
#define BH_ARENA_PAIRS2_COUNT        192
#define BH_ARENA_TARGET_SLOT_COUNT   16
#define BH_ARENA_PTR_SLOT_COUNT      16
#define BH_ARENA_CHAR_SLOT_COUNT     16
#define BH_ARENA_AUX_HALF_COUNT      24
#define BH_ARENA_INIT_VAL_6E         0x6EU
#define BH_ARENA_INIT_VAL_64         0x64U
#define BH_ARENA_INIT_LOW7_MASK      0x7FU
#define BH_ARENA_INIT_KEEP_HIGH_BIT  0x80U
#define BH_ARENA_INIT_PAIR_C1        0xC1U
#define BH_ARENA_SLOT_NONE           0xFFU

/* Cheat callback function pointer stored inside each cheat table entry. */
typedef void (*BhCheatCallback)(void);

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhStateAddrConv {
    uintptr_t addr;
    void *ptr;
    u8 *u8_ptr;
    BhCheatCallback fn;
} BhStateAddrConv;

/* 16-byte cheat code table entry anchored at gGameData_0024 (21 entries). */
typedef struct BhCheatTableEntry {
    u8 code[12];                /* 0x00..0x0B: Null-terminated ASCII button sequence */
    u32 callback_addr;          /* 0x0C: 32-bit guest function address invoked when the code matches */
} BhCheatTableEntry;

/* 3-byte scripted event action command anchored at gArenaWork_0184. */
typedef struct BhEventActionStep {
    u8 opcode;                  /* 0x00: BhEventActionOp command byte */
    u8 arg;                     /* 0x01: Primary operand byte */
    u8 extra;                   /* 0x02: Secondary operand or target index */
} BhEventActionStep;

/* 3-byte target reference record stored in gArenaWork_0186 and gBhState_0186. */
typedef struct BhStateTargetRef {
    u8 kind;                    /* 0x00: BhStateTargetKind or 0xFF when unused */
    u8 index;                   /* 0x01: Slot index or tile X */
    u8 extra;                   /* 0x02: Tile Z or auxiliary parameter */
} BhStateTargetRef;

/* 2-byte character slot mapping anchored at gBhState_0184 (16 entries). */
typedef struct BhStateCharSlot {
    u8 slot_kind;               /* 0x00: Character type/grid argument passed to WorldGrid_016 */
    u8 actor_index;             /* 0x01: Assigned actor index in gBhState_0007 */
} BhStateCharSlot;

/* 0x50-byte actor slot anchored at gBhState_0007 (position X/Z updated by event 0x9E). */
typedef struct BhStateActorSlot {
    s16 pos_x;                  /* 0x00: Actor world X coordinate */
    s16 slot_02;                /* 0x02: Actor world Y coordinate */
    s16 pos_z;                  /* 0x04: Actor world Z coordinate */
    u8 data_06[0x4A];           /* 0x06..0x4F: Remaining actor runtime fields */
} BhStateActorSlot;

/* 0x18-byte building slot anchored at gBhState_0015 (flags byte at 0x0B updated by event 0x9E). */
typedef struct BhStateBuildingSlot {
    u8 data_00[0x0B];           /* 0x00..0x0A: Leading building fields */
    u8 flags_0B;                /* 0x0B: Packed status bits updated in bits 2..5 */
    u8 data_0C[0x0C];           /* 0x0C..0x17: Trailing building fields */
} BhStateBuildingSlot;

/* Leading world position of the active player/vehicle struct pointed to by gBhState_0019. */
typedef struct BhStatePlayerPosView {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
} BhStatePlayerPosView;

/* Minimal player state view pointed to by gBhState_0214 up to score at offset 0x30. */
typedef struct BhStatePlayerScoreView {
    u32 header_words[12];       /* 0x00..0x2F: Preceding player state fields */
    s32 score;                  /* 0x30: Active player score */
} BhStatePlayerScoreView;

/* 0x226-byte arena work record initialized in GameLoop_044. */
typedef struct BhArenaWorkRecord {
    u8 val_00;                  /* 0x00: Initialized to 0x6E */
    u8 data_01[0x31];           /* 0x01..0x31: Intermediate record bytes */
    u8 val_32;                  /* 0x32: Initialized to 0x64 */
    u8 data_33[0x31];           /* 0x33..0x63: Intermediate record bytes */
    u8 val_64;                  /* 0x64: Initialized to 0x64 */
    u8 data_65[0x1C1];          /* 0x65..0x225: Trailing record bytes */
} BhArenaWorkRecord;

/* 4-byte arena flag entry initialized in GameLoop_044. */
typedef struct BhArenaFlags4 {
    u8 flags_00;                /* 0x00: Low 7 bits initialized to 0x7F */
    u8 data_01[3];              /* 0x01..0x03: Trailing entry bytes */
} BhArenaFlags4;

/* 2-byte arena pair entry initialized to 0xC1/0xC1 in GameLoop_044. */
typedef struct BhArenaPair2 {
    u8 slot_00;                 /* 0x00: First byte */
    u8 slot_01;                 /* 0x01: Second byte */
} BhArenaPair2;

/* 6-byte arena slot entry anchored at gArenaWork_0180 (128 entries). */
typedef struct BhArenaSlot6 {
    u8 slot_00;                 /* 0x00: Cleared to 0 */
    u8 slot_01;                 /* 0x01: Reset to 0xFF */
    u8 slot_02;                 /* 0x02: Cleared to 0 */
    u8 slot_03;                 /* 0x03: Cleared to 0 */
    u8 slot_04;                 /* 0x04: Reset to 0xFF */
    u8 slot_05;                 /* 0x05: Unmodified trailing byte */
} BhArenaSlot6;

/* Contiguous arena work block anchored at gArenaWork_0199 and reset by GameLoop_044. */
typedef struct BhArenaWorkBlock {
    BhArenaWorkRecord records[BH_ARENA_RECORD_COUNT]; /* 0x0000..0x338F */
    BhArenaFlags4 flags4[BH_ARENA_FLAGS4_COUNT];      /* 0x3390..0x348F */
    BhArenaPair2 pairs2[BH_ARENA_PAIRS2_COUNT];       /* 0x3490..0x360F */
} BhArenaWorkBlock;

#endif /* CORE_GAME_LOOP_AND_MODE_STATE_H */
