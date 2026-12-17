/* World frame overlay dispatch, 64-bit key/flag bitmask management, always-active hook list, objective progression, and entity target coordinate lookup. */
#include "game_api.h"
#include "world/entity_targeting_core.h"

STATIC_ASSERT(sizeof(BhWorldBitmaskPair) == 8, "BhWorldBitmaskPair must be 8 bytes");
STATIC_ASSERT(sizeof(BhWorldEraProgress) == 8, "BhWorldEraProgress must be 8 bytes");
STATIC_ASSERT(sizeof(BhWorldTargetRef) == 3, "BhWorldTargetRef must be 3 bytes");
STATIC_ASSERT(sizeof(BhWorldVehiclePosView) == 0x5C, "BhWorldVehiclePosView must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWorldCharSlot) == 2, "BhWorldCharSlot must be 2 bytes");
STATIC_ASSERT(sizeof(BhWorldActorPosView) == 0x50, "BhWorldActorPosView must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWorldBuildingPosView) == 0x18, "BhWorldBuildingPosView must be 0x18 bytes");

/* Converts a 32-bit N64 virtual address integer into a generic pointer without pointer casts. */
static void *BhWorld_AddrToPtr(u32 addr) {
    BhWorldAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Computes a single-bit 64-bit mask from a 0..63 bit index. */
static u64 BhWorld_BitmaskFromIndex(s32 bit_index) {
    return 1ULL << ((u32)bit_index & BH_WORLD_BITMASK_SHIFT_MASK);
}

/* Core implementation of BhWorld_TestBitmaskPair testing a bit in the 64-bit key mask at gBhState_0193. */
static s32 BhWorld_TestBitmaskPairImpl(s32 high_word, s32 bit_index) {
    void *keys_raw = &gBhState_0193;
    const BhWorldBitmaskPair *keys = keys_raw;
    u64 bit_mask = BhWorld_BitmaskFromIndex(bit_index);
    u32 hi_mask = (u32)(bit_mask >> BH_WORLD_BITMASK_U32_BITS);
    u32 lo_mask = (u32)bit_mask;

    (void)high_word;
    return (((keys->hi_bits & hi_mask) | (keys->lo_bits & lo_mask)) != 0U) ? 1 : 0;
}

/* Core implementation of World_RegisterOverlayHook using the real function-pointer callback type. */
static s8 BhWorld_RegisterOverlayHookImpl(BhWorldHookFn hook_fn) {
    void *hooks_raw = &gBhState_0200;
    BhWorldHookFn *hooks = hooks_raw;
    s32 idx;

    for (idx = BH_WORLD_HOOK_COUNT - 1; idx >= 0; idx--) {
        if (hooks[idx] == hook_fn) {
            return (s8)idx;
        }
    }

    for (idx = BH_WORLD_HOOK_COUNT - 1; idx >= 0; idx--) {
        if (hooks[idx] == NULL) {
            hooks[idx] = hook_fn;
            return (s8)idx;
        }
    }

    osSyncPrintf("**** ERROR: ALWAYS FUNCTION LIST OVERFLOW ****\n");
    return 0;
}

void World_Routine_001(void) {
    BhDisplay_FinishFrameList();
    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();
    Render_Routine_046();
    Loader_LoadCutsceneOverlay();
    BhOverlay_InvokeActiveEntry(0);
    if ((gBhState_0068 != BH_WORLD_STATE_IDLE) &&
        (gBhState_0068 != BH_WORLD_STATE_ALT_10) &&
        (gBhState_0067 != 0)) {
        Render_Routine_047();
    }
    Loader_LoadGameOverlay();
    Loader_VerifyModelBudget(gBhState_0160);
    Render_Routine_028();
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass (high_word, bit_index) and read the s32 return. */
void BhWorld_TestBitmaskPair(void) {
    (void)BhWorld_TestBitmaskPairImpl(0, 0);
}

void World_ClearBitmaskPair(s32 high_word, s32 bit_index) {
    if ((high_word == 0) && (bit_index == BH_WORLD_KEY_ERA_COMPLETE)) {
        void *eras_raw = &gBhState_0207;
        BhWorldEraProgress *eras = eras_raw;
        void *player_raw = BhWorld_AddrToPtr(gBhState_0214);
        const BhWorldPlayerScoreView *player = player_raw;
        s32 era_idx = gBhState_0004;

        if (era_idx != BH_WORLD_WARP_ERA_COMPLETE) {
            gBhState_0027 = BH_WORLD_WARP_ERA_COMPLETE;
        }
        gBhState_0210 |= BH_WORLD_GAME_INFO_ERA_CLEARED;
        eras[era_idx - 1].score = player->score;
        eras[era_idx - 1].people_saved = (u16)gBhState_0180;
        eras[era_idx - 1].time = (u16)(gBhState_0206 / BH_WORLD_TICKS_PER_SEC);
        gBhState_0127 = 1;
        Comms_Routine_041(BH_WORLD_PROMPT_ERA_COMPLETE);
        return;
    }

    {
        void *keys_raw = &gBhState_0193;
        BhWorldBitmaskPair *keys = keys_raw;
        u64 bit_mask = BhWorld_BitmaskFromIndex(bit_index);

        keys->hi_bits |= (u32)(bit_mask >> BH_WORLD_BITMASK_U32_BITS);
        keys->lo_bits |= (u32)bit_mask;
    }
}

void World_SetBitmaskPair(s32 high_word, s32 bit_index) {
    void *keys_raw = &gBhState_0193;
    BhWorldBitmaskPair *keys = keys_raw;
    u64 bit_mask = BhWorld_BitmaskFromIndex(bit_index);

    (void)high_word;
    keys->hi_bits &= ~(u32)(bit_mask >> BH_WORLD_BITMASK_U32_BITS);
    keys->lo_bits &= ~(u32)bit_mask;
}

/* Matches u8 parameter in bh_prototypes.h; MIPS callers pass a 32-bit void (*)(void) hook pointer in $a0. */
s8 World_RegisterOverlayHook(u8 hook_addr) {
    BhWorldAddrConv conv = { 0 };

    conv.addr = (uintptr_t)hook_addr;
    return BhWorld_RegisterOverlayHookImpl(conv.fn);
}

s32 World_Routine_002(s32 hook_addr) {
    void *hooks_raw = &gBhState_0200;
    BhWorldHookFn *hooks = hooks_raw;
    BhWorldAddrConv target = { 0 };
    s32 idx;

    target.addr = (uintptr_t)(u32)hook_addr;
    for (idx = BH_WORLD_HOOK_COUNT - 1; idx >= 0; idx--) {
        if (hooks[idx] == target.fn) {
            hooks[idx] = NULL;
            return idx;
        }
    }
    return 0;
}

s32 World_Routine_003(void) {
    void *hooks_raw = &gBhState_0200;
    BhWorldHookFn *hooks = hooks_raw;
    s32 idx;

    for (idx = BH_WORLD_HOOK_COUNT - 1; idx >= 0; idx--) {
        if (hooks[idx] != NULL) {
            hooks[idx]();
        }
    }
    return 0;
}

s32 World_Routine_004(void) {
    void *hooks_raw = &gBhState_0200;
    BhWorldHookFn *hooks = hooks_raw;
    s32 idx;

    for (idx = BH_WORLD_HOOK_COUNT - 1; idx >= 0; idx--) {
        hooks[idx] = NULL;
    }
    return 0;
}

void World_Routine_005(void) {
    void *inv_raw = &gBhState_0172;
    u8 *inventory = inv_raw;
    void *keys_raw = &gBhState_0193;
    BhWorldBitmaskPair *keys = keys_raw;
    void *conv_raw = &gBhState_0195;
    BhWorldBitmaskPair *conv_states = conv_raw;
    void *eras_raw = &gBhState_0207;
    BhWorldEraProgress *eras = eras_raw;
    s32 era_idx = gBhState_0004;
    u32 artefact_shift;
    s32 artefact_bits;
    s32 i;

    gBhState_0026 = 0;
    gBhState_0027 = 0;
    gBhState_0051 = 0;

    inventory[0] = BH_WORLD_DEFAULT_FIRST_ITEM;
    for (i = 1; i < BH_WORLD_INVENTORY_COUNT; i++) {
        inventory[i] = 0;
    }

    keys->hi_bits = 0U;
    keys->lo_bits = 1U;
    conv_states->hi_bits = 0U;
    conv_states->lo_bits = 0U;

    gBhState_0206 = 0U;
    gBhState_0182 = 0U;
    gBhState_0181 = 0;
    gBhState_0183 = 0U;
    gBhState_0005 = 0;
    gBhState_0197 = 0;

    artefact_shift = ((u32)((era_idx * 3) + BH_WORLD_ARTEFACT_ERA_SHIFT_ADD)) & BH_WORLD_ARTEFACT_SHIFT_MASK;
    artefact_bits = (s32)gBhState_0168 >> artefact_shift;
    if ((artefact_bits & 1) != 0) {
        gBhState_0197 = 1;
    }
    if ((artefact_bits & 2) != 0) {
        gBhState_0197 += 1;
    }
    if ((artefact_bits & 4) != 0) {
        gBhState_0197 += 1;
    }

    eras[era_idx - 1].score = 0;
    eras[era_idx - 1].people_saved = 0U;
    eras[era_idx - 1].time = 0U;
}

void World_Routine_006(void) {
    gBhState_0005 += 1;
    osSyncPrintf("Increment objective %d\n", (u32)gBhState_0005);
    Comms_Routine_041(BH_WORLD_PROMPT_OBJECTIVE_UPDATE);
}

void World_Routine_007(u8 objective_id) {
    osSyncPrintf("Set objective %d\n", (u32)objective_id);
    if ((s32)gBhState_0005 < (s32)objective_id) {
        gBhState_0005 = objective_id;
        Comms_Routine_041(BH_WORLD_PROMPT_OBJECTIVE_UPDATE);
    }
}

void World_Routine_008(s16 *target_ref, s16 *out_x, s16 *out_z) {
    void *ref_raw = target_ref;
    const BhWorldTargetRef *ref = ref_raw;
    void *random_raw = &gBhState_0186;
    const BhWorldTargetRef *random_table = random_raw;

    while (ref->kind == BH_WORLD_TARGET_RANDOM_OBJ) {
        ref = &random_table[ref->index];
    }

    switch (ref->kind) {
    case BH_WORLD_TARGET_PLAYER: {
        void *player_raw = BhWorld_AddrToPtr(gBhState_0019);
        const BhWorldPlayerPosView *player = player_raw;

        *out_x = player->pos_x;
        *out_z = player->pos_z;
        return;
    }
    case BH_WORLD_TARGET_VEHICLE: {
        void *veh_raw = &gBhState_0011;
        const BhWorldVehiclePosView *vehicles = veh_raw;

        *out_x = vehicles[ref->index].pos_x;
        *out_z = vehicles[ref->index].pos_z;
        return;
    }
    case BH_WORLD_TARGET_CHARACTER: {
        void *slots_raw = &gBhState_0184;
        const BhWorldCharSlot *char_slots = slots_raw;
        void *actors_raw = &gBhState_0007;
        const BhWorldActorPosView *actors = actors_raw;
        u8 actor_idx = char_slots[ref->index].actor_index;

        *out_x = actors[actor_idx].pos_x;
        *out_z = actors[actor_idx].pos_z;
        return;
    }
    case BH_WORLD_TARGET_BUILDING: {
        void *bld_raw = &gBhState_0015;
        const BhWorldBuildingPosView *buildings = bld_raw;

        *out_x = buildings[ref->index].pos_x;
        *out_z = buildings[ref->index].pos_z;
        return;
    }
    case BH_WORLD_TARGET_LOCATION:
        *out_x = (s16)((u32)ref->index << BH_WORLD_TILE_COORD_SHIFT);
        *out_z = (s16)((u32)ref->extra << BH_WORLD_TILE_COORD_SHIFT);
        return;
    default:
        return;
    }
}
