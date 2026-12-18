/* Mission state completion/failure handlers, loop hook unregistration, and FX slot pool allocation. */
#include "game_api.h"
#include "core/game_loop_and_mode_handlers.h"

STATIC_ASSERT(sizeof(BhMissionCondEntry) == 6, "BhMissionCondEntry must be 6 bytes");
STATIC_ASSERT(sizeof(BhMissionTextInfo) == 0x226, "BhMissionTextInfo must be 0x226 bytes");
STATIC_ASSERT(sizeof(BhFxSlotAnimEntry) == 0x0A, "BhFxSlotAnimEntry must be 10 bytes");
STATIC_ASSERT(sizeof(BhFxSlotStateEntry) == 0x50, "BhFxSlotStateEntry must be 0x50 bytes");

/* Invokes GameLoop_071 with the mission index in $a0 as used by the MIPS binary. */
static s32 GameLoop_IsMissionActive(u8 mission_id) {
    BhHandlerFnBridge bridge;

    bridge.void_fn = GameLoop_071;
    return bridge.mission_check_fn(mission_id);
}

/* Removes a registered callback from the 16-entry hook table ending at gArenaWork_0177. */
static s32 GameLoop_UnregisterHookImpl(BhHandlerHookFn callback) {
    void *hooks_tail_raw = &gArenaWork_0177;
    BhHandlerHookFn *hooks_cursor = hooks_tail_raw;
    s32 idx;

    for (idx = BH_HANDLER_HOOK_MAX_INDEX; idx >= 0; idx--) {
        if (*hooks_cursor == callback) {
            *hooks_cursor = NULL;
            return idx;
        }
        hooks_cursor--;
    }
    return 0;
}

/* Scans all 128 mission conditions backwards and executes matching active-mission entries. */
static void GameLoop_FlushMissionConditions(u8 cond_kind, s32 *target_bits_s32) {
    void *entries_tail_raw = &gArenaWork_0181;
    const BhMissionCondEntry *cursor = entries_tail_raw;
    s32 idx;

    for (idx = BH_MISSION_COND_COUNT - 1; idx >= 0; idx--) {
        if ((cursor->kind == cond_kind) && (GameLoop_IsMissionActive(cursor->mission_id) != 0)) {
            World_Routine_012((s32)cursor->mission_id, &gBhState_0181);
            World_Routine_011((s32)cursor->mission_id, target_bits_s32);
            GameLoop_043(cursor->command_idx);
        }
        cursor--;
    }
}

/* Marks a mission completed or failed, dispatches its prompt/command, and updates mission bitmasks. */
static s32 GameLoop_FinishMission(u8 mission_id, u8 cond_kind, s32 *target_bits_s32, s16 default_prompt_id, s32 is_fail) {
    void *active_raw = &gBhState_0181;
    u32 *active_u32 = active_raw;
    void *entries_raw = &gArenaWork_0180;
    const BhMissionCondEntry *entries = entries_raw;
    const BhMissionCondEntry *matched = NULL;
    s32 idx;

    if (World_Routine_010(mission_id, active_u32) == 0) {
        return -1;
    }

    for (idx = BH_MISSION_COND_COUNT - 1; idx >= 0; idx--) {
        if ((entries[idx].kind == cond_kind) && (entries[idx].mission_id == mission_id)) {
            matched = &entries[idx];
            break;
        }
    }

    if ((s32)mission_id == (s32)gArenaWork_0175) {
        gArenaWork_0175 = BH_MISSION_ACTIVE_NONE;
    }

    if (matched != NULL) {
        void *infos_raw = &gArenaWork_0199;
        BhMissionTextInfo *infos = infos_raw;
        u8 *msg_buf = is_fail ? infos[mission_id].fail_msg : infos[mission_id].complete_msg;

        switch (msg_buf[0]) {
        case BH_MISSION_MSG_NONE:
            break;
        case BH_MISSION_MSG_DEFAULT: {
            void *suppress_raw = &gBhState_0446;
            u32 *suppress_u32 = suppress_raw;

            if (World_Routine_010(mission_id, suppress_u32) == 0) {
                Comms_Routine_041(default_prompt_id);
            }
            break;
        }
        default:
            Comms_Routine_040(msg_buf);
            break;
        }
        GameLoop_043(matched->command_idx);
    }

    World_Routine_012((s32)mission_id, &gBhState_0181);
    World_Routine_011((s32)mission_id, target_bits_s32);
    if (is_fail) {
        Audio_NoOpStub();
    }
    return 0;
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass callback in $a0 and read s32 index in $v0. */
void GameLoop_073(void) {
    (void)GameLoop_UnregisterHookImpl(NULL);
}

s32 GameLoop_074(void) {
    void *completed_raw = &gBhState_0182;
    s32 *completed_s32 = completed_raw;

    GameLoop_FlushMissionConditions(BH_MISSION_COND_COMPLETE, completed_s32);
    gArenaWork_0175 = BH_MISSION_ACTIVE_NONE;
    return 0;
}

void GameLoop_075(void) {
    void *failed_raw = &gBhState_0183;
    s32 *failed_s32 = failed_raw;

    GameLoop_FlushMissionConditions(BH_MISSION_COND_FAIL, failed_s32);
    Audio_NoOpStub();
}

s32 GameLoop_076(u8 mission_id) {
    void *completed_raw = &gBhState_0182;
    s32 *completed_s32 = completed_raw;

    return GameLoop_FinishMission(mission_id, BH_MISSION_COND_COMPLETE, completed_s32, BH_HANDLER_PROMPT_MISSION_DONE, FALSE);
}

s32 GameLoop_077(u8 mission_id) {
    void *failed_raw = &gBhState_0183;
    s32 *failed_s32 = failed_raw;

    return GameLoop_FinishMission(mission_id, BH_MISSION_COND_FAIL, failed_s32, BH_HANDLER_PROMPT_MISSION_FAIL, TRUE);
}

u8 GameLoop_078(void) {
    s32 mission_idx;

    for (mission_idx = BH_MISSION_COUNT - 1; mission_idx >= 0; mission_idx--) {
        GameLoop_076((u8)mission_idx);
    }
    gBhState_0183 = 0U;
    gBhState_0182 = BH_MISSION_MASK_ALL;
    return 0U;
}

void GameLoop_079(s16 mission_id) {
    void *entries_raw = &gArenaWork_0180;
    const BhMissionCondEntry *entries = entries_raw;
    s32 idx;

    for (idx = 0; idx < BH_MISSION_COND_COUNT; idx++) {
        if (((s32)entries[idx].mission_id == (s32)mission_id) && (entries[idx].kind == BH_MISSION_COND_START)) {
            GameLoop_043(entries[idx].command_idx);
            break;
        }
    }
    World_Routine_011((s32)mission_id, &gBhState_0181);
}

void GameLoop_080(void) {
}

u8 GameLoop_081(void) {
    void *pool_raw = &gArenaWork_0211;
    const u8 *free_slots = pool_raw;
    u8 slot_idx;

    if (gArenaWork_0213 == BH_FX_SLOT_POOL_SIZE) {
        return BH_FX_SLOT_NONE;
    }

    slot_idx = free_slots[gArenaWork_0213];
    gArenaWork_0213 += 1;
    return slot_idx;
}

void GameLoop_082(s8 slot_idx) {
    void *anims_raw = &gArenaWork_0212;
    const BhFxSlotAnimEntry *anims = anims_raw;
    void *pool_raw = &gArenaWork_0211;
    s8 *free_slots = pool_raw;
    void *states_raw = &gArenaWork_0852;
    BhFxSlotStateEntry *states = states_raw;
    s32 i;

    for (i = 0; i < gArenaWork_0214; i++) {
        if ((s32)slot_idx == (s32)anims[i].slot_idx) {
            GameLoop_084(i);
        }
    }

    states[slot_idx].state_00 = -1;
    gArenaWork_0213 -= 1;
    free_slots[gArenaWork_0213] = slot_idx;
}

s32 GameLoop_083(s32 slot_idx, s32 param1, s32 param2, s32 kind) {
    void *anims_raw = &gArenaWork_0212;
    BhFxSlotAnimEntry *anims = anims_raw;
    s32 insert_idx;

    if (gArenaWork_0214 == BH_FX_ANIM_CAPACITY) {
        GameLoop_084(0);
    }

    insert_idx = gArenaWork_0214;
    anims[insert_idx].timer = 0U;
    anims[insert_idx].slot_idx = (u16)slot_idx;
    anims[insert_idx].kind = (u16)kind;
    anims[insert_idx].param1 = (s16)param1;
    anims[insert_idx].param2 = (s16)param2;
    gArenaWork_0214 = insert_idx + 1;
    return insert_idx;
}

void GameLoop_084(s32 anim_idx) {
    void *anims_raw = &gArenaWork_0212;
    BhFxSlotAnimEntry *anims = anims_raw;
    s32 last_idx = gArenaWork_0214 - 1;

    gArenaWork_0214 = last_idx;
    anims[anim_idx] = anims[last_idx];
}
