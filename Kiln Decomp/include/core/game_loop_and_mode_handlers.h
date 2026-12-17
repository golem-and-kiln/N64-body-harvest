#ifndef CORE_GAME_LOOP_AND_MODE_HANDLERS_H
#define CORE_GAME_LOOP_AND_MODE_HANDLERS_H

#include "common.h"

/* Mission condition table, hook callback table, and FX slot pool limits. */
#define BH_HANDLER_HOOK_MAX_INDEX         15
#define BH_MISSION_COND_COUNT             128
#define BH_MISSION_COUNT                  24
#define BH_MISSION_ACTIVE_NONE            0xFF
#define BH_MISSION_MASK_ALL               0xFFFFFFFFU
#define BH_MISSION_MSG_LEN                0x32
#define BH_MISSION_MSG_SLOTS              11

#define BH_FX_SLOT_POOL_SIZE              0x96
#define BH_FX_SLOT_NONE                   0xFFU
#define BH_FX_ANIM_CAPACITY               8
#define BH_FX_STATE_STRIDE                0x50

#define BH_HANDLER_PROMPT_MISSION_DONE    0x0B
#define BH_HANDLER_PROMPT_MISSION_FAIL    0x0C

/* Mission condition trigger kinds stored in BhMissionCondEntry.kind. */
typedef enum BhMissionCondKind {
    BH_MISSION_COND_INACTIVE = 0,
    BH_MISSION_COND_START    = 1,
    BH_MISSION_COND_COMPLETE = 2,
    BH_MISSION_COND_FAIL     = 3
} BhMissionCondKind;

/* Control tag bytes placed at index 0 of mission message slots. */
typedef enum BhMissionMsgTag {
    BH_MISSION_MSG_DEFAULT = 0x64,
    BH_MISSION_MSG_NONE    = 0x6E
} BhMissionMsgTag;

/* Void callback signature stored in the 16-slot loop hook table at gArenaWork_0177. */
typedef void (*BhHandlerHookFn)(void);

/* Union for invoking callees whose bh_prototypes.h declaration omits register arguments. */
typedef union BhHandlerFnBridge {
    void (*void_fn)(void);
    s32 (*mission_check_fn)(u8 mission_id);
} BhHandlerFnBridge;

/* 6-byte mission condition entry stored in the 128-slot table (gArenaWork_0180..gArenaWork_0181). */
typedef struct BhMissionCondEntry {
    u8 kind;            /* 0x00: Condition trigger kind (BhMissionCondKind) */
    u8 mission_id;      /* 0x01: Target mission index (0..23) */
    u8 first_cond_idx;  /* 0x02: Starting index into condition-check table */
    u8 cond_count;      /* 0x03: Number of condition checks in sequence */
    u8 command_idx;     /* 0x04: Command list index forwarded to GameLoop_043 */
    u8 slot_05;         /* 0x05: Auxiliary condition parameter byte */
} BhMissionCondEntry;

/* 0x226-byte per-mission message text block anchored at gArenaWork_0199. */
typedef struct BhMissionTextInfo {
    u8 start_msg[BH_MISSION_MSG_LEN];                             /* 0x00..0x31: Mission start prompt or tag */
    u8 complete_msg[BH_MISSION_MSG_LEN];                          /* 0x32..0x63: Mission completion prompt or tag */
    u8 fail_msg[BH_MISSION_MSG_LEN];                              /* 0x64..0x95: Mission failure prompt or tag */
    u8 extra_msgs[BH_MISSION_MSG_SLOTS - 3][BH_MISSION_MSG_LEN];  /* 0x96..0x225: Additional mission text slots */
} BhMissionTextInfo;

/* 10-byte active FX slot animation entry stored in gArenaWork_0212 (capacity 8). */
typedef struct BhFxSlotAnimEntry {
    u16 slot_idx;       /* 0x00: Allocated FX slot index (0..149) */
    u16 timer;          /* 0x02: Elapsed animation frame counter */
    s16 param1;         /* 0x04: First animation parameter */
    s16 param2;         /* 0x06: Second animation parameter / duration limit */
    u16 kind;           /* 0x08: Animation mode selector */
} BhFxSlotAnimEntry;

/* 0x50-byte per-slot FX state view anchored at offset +0x02 (gArenaWork_0852). */
typedef struct BhFxSlotStateEntry {
    s8 state_00;                            /* 0x00: Slot status byte (-1 when released) */
    u8 data_01[BH_FX_STATE_STRIDE - 1];     /* 0x01..0x4F: Remaining per-slot record bytes */
} BhFxSlotStateEntry;

#endif /* CORE_GAME_LOOP_AND_MODE_HANDLERS_H */
