/* Player weapon validation, D-pad weapon cycling, and weapon selector HUD state machine. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_logic.h"

STATIC_ASSERT(offsetof(BhWaveLogicPlayerState, vehicle_id) == 0x1A, "vehicle_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhWaveLogicPlayerState, status_flags) == 0x20, "status_flags must be at 0x20");
STATIC_ASSERT(sizeof(BhWaveLogicVehicleEntry) == 0x70, "BhWaveLogicVehicleEntry must be 0x70 bytes");

/* Resolves the active player state pointer from the guest address in gBhState_0019. */
static BhWaveLogicPlayerState *WaveAnd_GetPlayerState(void) {
    BhWaveLogicPtrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Ensures a valid weapon slot is selected, cycling in cycle_dir until one is found. */
s32 WaveAnd_097(s32 cycle_dir) {
    if (WaveAnd_096() != 0) {
        return 1;
    }

    if (gArenaWork_0789 == 0) {
        BhWaveLogicPlayerState *player = WaveAnd_GetPlayerState();
        void *vehicle_table_raw = &gArenaWork_0828;
        BhWaveLogicVehicleEntry *vehicle_table = vehicle_table_raw;

        vehicle_table[player->vehicle_id].weapon_slot = 0;
        return 1;
    }

    osSyncPrintf("Weapon %d not valid\n", gArenaWork_0789);
    if (cycle_dir == BH_WEAPON_CYCLE_PREV) {
        WaveAnd_092();
    } else {
        WaveAnd_093();
    }
    WaveAnd_097(cycle_dir);
    return 0;
}

/* Updates weapon validity, D-pad cycling input, and the weapon HUD slide timer. */
void WaveAnd_098(void) {
    const BhWaveLogicPlayerState *player = WaveAnd_GetPlayerState();

    if ((player->vehicle_id == 0) &&
        (((player->status_flags & BH_PLAYER_STATUS_BIT_12) != 0U) ||
         (((player->status_flags & BH_PLAYER_STATUS_BIT_01) != 0U) &&
          ((gArenaWork_0031 & BH_ARENA_FLAG_ALLOW_HUD_BIT_23) == 0)))) {
        gArenaWork_0793 = BH_WEAPON_HUD_HIDDEN;
        gArenaWork_0795 = 0;
        WaveAnd_094();
        return;
    }

    WaveAnd_079(gArenaWork_0790);
    WaveAnd_084();

    if (WaveAnd_097(BH_WEAPON_CYCLE_PREV) == 0) {
        if ((gArenaWork_0793 == BH_WEAPON_HUD_HIDDEN) ||
            (gArenaWork_0793 == BH_WEAPON_HUD_CLOSING)) {
            gArenaWork_0793 = BH_WEAPON_HUD_OPENING;
        }
    } else {
        if (Core_Routine_031(0, BH_BTN_WEAPON_PREV) != 0) {
            if (gArenaWork_0793 == BH_WEAPON_HUD_OPEN) {
                WaveAnd_092();
                WaveAnd_097(BH_WEAPON_CYCLE_PREV);
                gArenaWork_0794 = BH_WEAPON_HUD_HOLD_FRAMES;
            } else {
                gArenaWork_0793 = BH_WEAPON_HUD_OPENING;
            }
        }
        if (Core_Routine_031(0, BH_BTN_WEAPON_NEXT) != 0) {
            if (gArenaWork_0793 == BH_WEAPON_HUD_OPEN) {
                osSyncPrintf("New weapon down\n");
                WaveAnd_093();
                WaveAnd_097(BH_WEAPON_CYCLE_NEXT);
                gArenaWork_0794 = BH_WEAPON_HUD_HOLD_FRAMES;
            } else {
                gArenaWork_0793 = BH_WEAPON_HUD_OPENING;
            }
        }
    }

    switch ((BhWaveWeaponHudState)gArenaWork_0793) {
    case BH_WEAPON_HUD_OPENING:
        if (gArenaWork_0795 == BH_WEAPON_HUD_SLIDE_MAX) {
            gArenaWork_0793 = BH_WEAPON_HUD_OPEN;
            gArenaWork_0794 = BH_WEAPON_HUD_HOLD_FRAMES;
        } else {
            gArenaWork_0795 += 1;
        }
        break;
    case BH_WEAPON_HUD_CLOSING:
        if (gArenaWork_0795 == 0) {
            gArenaWork_0793 = BH_WEAPON_HUD_HIDDEN;
        } else {
            gArenaWork_0795 -= 1;
        }
        break;
    case BH_WEAPON_HUD_OPEN:
        if (gArenaWork_0794 == 0) {
            gArenaWork_0793 = BH_WEAPON_HUD_CLOSING;
            if (gArenaWork_0792 != BH_WEAPON_COMMS_NONE) {
                Comms_Routine_041((s16)gArenaWork_0792);
                gArenaWork_0792 = BH_WEAPON_COMMS_NONE;
            }
        } else {
            gArenaWork_0794 -= 1;
        }
        break;
    case BH_WEAPON_HUD_HIDDEN:
    default:
        break;
    }

    WaveAnd_094();
}

/* Returns whether the weapon selector HUD is currently active or animating. */
s32 WaveAnd_099(void) {
    if (gArenaWork_0793 == BH_WEAPON_HUD_HIDDEN) {
        return 0;
    }
    return 1;
}
