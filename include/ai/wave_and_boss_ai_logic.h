#ifndef AI_WAVE_AND_BOSS_AI_LOGIC_H
#define AI_WAVE_AND_BOSS_AI_LOGIC_H

#include "common.h"

/* Weapon selector HUD timing, input masks, and player status flag bits. */
#define BH_WEAPON_HUD_HOLD_FRAMES       0x23
#define BH_WEAPON_HUD_SLIDE_MAX         6
#define BH_WEAPON_COMMS_NONE            (-1)
#define BH_PLAYER_STATUS_BIT_12         0x1000U /* Bit 12: hides weapon HUD when on foot */
#define BH_PLAYER_STATUS_BIT_01         0x0002U /* Bit 1: hides weapon HUD on foot unless bit 23 in gArenaWork_0031 is set */
#define BH_ARENA_FLAG_ALLOW_HUD_BIT_23  0x00800000
#define BH_BTN_WEAPON_PREV              0x0800  /* N64 U_JPAD button mask */
#define BH_BTN_WEAPON_NEXT              0x0400  /* N64 D_JPAD button mask */

/* Direction passed to WaveAnd_097 when cycling past invalid weapon slots. */
typedef enum BhWaveWeaponCycleDir {
    BH_WEAPON_CYCLE_PREV = 0,
    BH_WEAPON_CYCLE_NEXT = 1
} BhWaveWeaponCycleDir;

/* Slide/visibility state machine stored in gArenaWork_0793. */
typedef enum BhWaveWeaponHudState {
    BH_WEAPON_HUD_HIDDEN  = 0,
    BH_WEAPON_HUD_CLOSING = 1,
    BH_WEAPON_HUD_OPENING = 2,
    BH_WEAPON_HUD_OPEN    = 3
} BhWaveWeaponHudState;

/* Player state view referenced by gBhState_0019. */
typedef struct BhWaveLogicPlayerState {
    u8 data_00[0x1A];           /* 0x00..0x19: Preceding player runtime fields */
    u8 vehicle_id;              /* 0x1A: Active vehicle table index (0 when on foot) */
    u8 data_1B[0x05];           /* 0x1B..0x1F: Intermediate player state bytes */
    u16 status_flags;           /* 0x20: Status bitmask checked by weapon selector HUD */
} BhWaveLogicPlayerState;

/* 0x70-byte per-vehicle weapon state entry anchored at gArenaWork_0828. */
typedef struct BhWaveLogicVehicleEntry {
    s32 weapon_slot;            /* 0x00: Active weapon slot state for this vehicle */
    u8 data_04[0x6C];           /* 0x04..0x6F: Remaining vehicle entry fields */
} BhWaveLogicVehicleEntry;

/* Pointer-to-address conversion union avoiding plain pointer casts. */
typedef union BhWaveLogicPtrConv {
    uintptr_t addr;
    void *ptr;
} BhWaveLogicPtrConv;

#endif /* AI_WAVE_AND_BOSS_AI_LOGIC_H */
