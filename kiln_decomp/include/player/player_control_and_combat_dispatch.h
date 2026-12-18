#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_DISPATCH_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_DISPATCH_H

#include "common.h"

/* Camera look-at matrix offset in the frame arena and billboard basis half-extent. */
#define BH_PC_DISPATCH_LOOKAT_MTX_OFFSET 0x200U
#define BH_PC_BILLBOARD_HALF_EXTENT      0.5f

/* Game substate values checked during effect/unit allocation warnings. */
#define BH_FX_PAUSE_STATE_2              2
#define BH_FX_PAUSE_STATE_9              9

/* Dynamic effect pool capacity, type boundary, and sentinels. */
#define BH_FX_SLOT_CAP                   0x1E
#define BH_FX_PERMANENT_TYPE_MIN         0x0AU
#define BH_FX_TYPE_FREE                  0xFAU
#define BH_FX_INVALID_ID                 0xFBU
#define BH_FX_FLAG_08                    0x08U

/* Effect unit pool capacity, flags, linked-list sentinels, and load-tier thresholds. */
#define BH_FX_UNIT_CAP                   0x190
#define BH_FX_UNIT_OUT_OF_SPACE          (-3)
#define BH_FX_UNIT_HEAD                  (-4)
#define BH_FX_UNIT_TAIL                  (-5)
#define BH_FX_UNIT_NONE                  (-6)
#define BH_FX_UNIT_FLAG_ACTIVE           0x01U
#define BH_FX_UNIT_FLAG_AUX              0x02U

#define BH_FX_LOAD_LOW                   0U
#define BH_FX_LOAD_MEDIUM                1U
#define BH_FX_LOAD_HIGH                  2U
#define BH_FX_LOAD_MED_THRESHOLD         0xFA
#define BH_FX_LOAD_HIGH_THRESHOLD        0x15E

/* Union converting 32-bit guest virtual addresses to host void pointers without casts. */
typedef union BhPlayerDispatchAddrConv {
    uintptr_t addr;
    void *ptr;
} BhPlayerDispatchAddrConv;

/* 0x0C-byte effect descriptor slot in gArenaWork_0364 (dynamic) or gArenaWork_0370 (permanent). */
typedef struct BhEffectSlot {
    u8 effect_type;     /* 0x00: Effect type ID (0xFA when slot is free) */
    u8 flags;           /* 0x01: Effect behavior flags (bit 3 set when linked mode requested) */
    u16 reserved_02;    /* 0x02..0x03: Alignment/unused halfword */
    u8 unit_count;      /* 0x04: Active units linked to this effect */
    u8 reserved_05;     /* 0x05: Unused alignment byte */
    s16 head_unit;      /* 0x06: First unit index in doubly-linked list (-6 when empty) */
    s16 tail_unit;      /* 0x08: Last unit index in doubly-linked list (-6 when empty) */
    s16 anchor_unit;    /* 0x0A: Primary/anchor unit index (-6 when unset) */
} BhEffectSlot;

/* 0x1C-byte particle/effect unit slot in the 400-entry pool at gArenaWork_0024. */
typedef struct BhEffectUnit {
    u8 flags;           /* 0x00: Status bitmask (bit 0 = active, bit 1 = aux mode) */
    u8 effect_idx;      /* 0x01: Owning effect slot index (0xFF when freed) */
    s16 timer;          /* 0x02: Unit lifetime/timer counter */
    s16 next_unit;      /* 0x04: Next unit index in owning effect's list (-5 = tail) */
    s16 prev_unit;      /* 0x06: Previous unit index in owning effect's list (-4 = head) */
    u8 payload_08[0x14]; /* 0x08..0x1B: Per-effect-type payload data */
} BhEffectUnit;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_DISPATCH_H */
