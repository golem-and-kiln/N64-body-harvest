/* Target reference resolution, bitmask helpers, condition logging, tile-distance squared, and damage/destruction checks. */
#include "game_api.h"
#include "world/entity_targeting_helpers.h"

STATIC_ASSERT(sizeof(BhTargetRef) == 3, "BhTargetRef must be 3 bytes");
STATIC_ASSERT(sizeof(BhTargetCondition) == 9, "BhTargetCondition must be 9 bytes");
STATIC_ASSERT(sizeof(BhTargetRule) == 6, "BhTargetRule must be 6 bytes");
STATIC_ASSERT(sizeof(BhTargetVehicleSlot) == 0x5C, "BhTargetVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhTargetVehicleHealthSlot) == 0x5C, "BhTargetVehicleHealthSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhTargetCharacterSlot) == 0x50, "BhTargetCharacterSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhTargetBuildingSlot) == 0x18, "BhTargetBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhTargetVehicleTypeInfo) == 0x70, "BhTargetVehicleTypeInfo must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhTargetCharacterTypeInfo) == 0x68, "BhTargetCharacterTypeInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhTargetBuildingTypeInfo) == 0x20, "BhTargetBuildingTypeInfo must be 0x20 bytes");

static void *BhWorld_AddrToPtr(uintptr_t addr) {
    BhTargetHandle handle = { 0 };

    handle.addr = addr;
    return handle.ptr;
}

static const BhTargetRef *BhWorld_ResolveTarget(void *target_ptr) {
    void *table_raw = &gBhState_0186;
    const BhTargetRef *random_table = table_raw;
    const BhTargetRef *target = target_ptr;

    while (target->kind == BH_TARGET_KIND_RANDOM_OBJ) {
        target = &random_table[target->index];
    }
    return target;
}

static const BhTargetCharacterSlot *BhWorld_LookupCharacter(u8 char_slot_idx) {
    void *lut_raw = &gBhState_0185;
    const u8 *char_lut = lut_raw;
    void *chars_raw = &gBhState_0007;
    const BhTargetCharacterSlot *characters = chars_raw;
    u8 char_idx = char_lut[(u32)char_slot_idx * BH_TARGET_CHAR_STRIDE_STEP];

    return &characters[char_idx];
}

u8 World_Routine_009(s16 wave_idx) {
    void *table_raw = &gBhState_0171;
    const u8 *wave_states = table_raw;

    return wave_states[wave_idx];
}

s32 World_Routine_010(u8 bit_idx, u32 *flags_ptr) {
    return (s32)(*flags_ptr & (1U << bit_idx));
}

void World_Routine_011(s32 bit_idx, s32 *flags_ptr) {
    *flags_ptr |= (s32)(1U << (u32)bit_idx);
}

void World_Routine_012(s32 bit_idx, s32 *flags_ptr) {
    *flags_ptr &= ~(s32)(1U << (u32)bit_idx);
}

void World_Routine_013(void *target_ptr) {
    BhTargetRef *target = target_ptr;

    switch (target->kind) {
    case BH_TARGET_KIND_PLAYER:
        osSyncPrintf(" player");
        return;

    case BH_TARGET_KIND_VEHICLE:
        osSyncPrintf(" vehicle %d", target->index);
        return;

    case BH_TARGET_KIND_CHARACTER:
        osSyncPrintf(" character %d", target->index);
        return;

    case BH_TARGET_KIND_BUILDING: {
        void *bld_raw = &gBhState_0015;
        const BhTargetBuildingSlot *buildings = bld_raw;
        const BhTargetBuildingSlot *building = &buildings[target->index];

        osSyncPrintf(" building %d (%d,%d)", target->index, building->pos_x, building->pos_z);
        return;
    }

    case BH_TARGET_KIND_LOCATION:
        osSyncPrintf(" location (%d,%d)", target->index, target->extra);
        return;

    case BH_TARGET_KIND_RANDOM_OBJ: {
        void *table_raw = &gBhState_0186;
        BhTargetRef *random_table = table_raw;

        osSyncPrintf(" random object %d (", target->index);
        World_Routine_013(&random_table[target->index]);
        osSyncPrintf(" )");
        return;
    }

    default:
        return;
    }
}

void World_Routine_014(void *cond_ptr) {
    BhTargetCondition *cond = cond_ptr;

    switch (cond->opcode) {
    case BH_TARGET_COND_ALWAYS:
        osSyncPrintf(" it's always so");
        return;

    case BH_TARGET_COND_NEVER:
        osSyncPrintf(" it's never so");
        return;

    case BH_TARGET_COND_WITHIN_TILES:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is less than %d tiles from", cond->param_a);
        World_Routine_013(&cond->target);
        return;

    case BH_TARGET_COND_BEYOND_TILES:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is less than %d tiles from", cond->param_a);
        World_Routine_013(&cond->target);
        return;

    case BH_TARGET_COND_IS_DAMAGED:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is damaged");
        return;

    case BH_TARGET_COND_NOT_DAMAGED:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is not damaged");
        return;

    case BH_TARGET_COND_NOT_BURNING:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is not burning");
        return;

    case BH_TARGET_COND_IS_DESTROYED:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is destroyed");
        return;

    case BH_TARGET_COND_NOT_DESTROYED:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is not destroyed");
        return;

    case BH_TARGET_COND_IS_INSIDE:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is inside");
        World_Routine_013(&cond->target);
        return;

    case BH_TARGET_COND_NOT_INSIDE:
        World_Routine_013(&cond->subject);
        osSyncPrintf(" is not inside");
        World_Routine_013(&cond->target);
        return;

    case BH_TARGET_COND_MISSION_COMPLETE:
        osSyncPrintf(" mission %d has been completed", cond->param_a);
        return;

    case BH_TARGET_COND_MISSION_FAILED:
        osSyncPrintf(" mission %d has been failed", cond->param_a);
        return;

    case BH_TARGET_COND_WAVE_MUTATED:
        osSyncPrintf(" wave %d has mutated", cond->param_a);
        return;

    case BH_TARGET_COND_WAVE_DESTROYED:
        osSyncPrintf(" wave %d has been destroyed", cond->param_a);
        return;

    case BH_TARGET_COND_TIMER_LT:
        osSyncPrintf(" timer %d is less than %d seconds", cond->param_a, cond->param_b);
        return;

    case BH_TARGET_COND_TIMER_GT:
        osSyncPrintf(" timer %d is more than %d seconds", cond->param_a, cond->param_b);
        return;

    case BH_TARGET_COND_HAS_KEY:
        osSyncPrintf(" player has key %d", cond->param_a);
        return;

    case BH_TARGET_COND_MISSING_KEY:
        osSyncPrintf(" player doesn't have key %d", cond->param_a);
        return;

    default:
        return;
    }
}

void World_Routine_015(void *rule_ptr) {
    const BhTargetRule *rule = rule_ptr;
    void *conds_raw = &gBhState_0190;
    BhTargetCondition *conditions = conds_raw;
    BhTargetCondition *cond = &conditions[rule->cond_start];
    s32 remaining = (s32)rule->cond_count;

    osSyncPrintf(" because");
    while (remaining != 0) {
        remaining--;
        World_Routine_014(cond);
        cond++;
        if (remaining >= 2) {
            osSyncPrintf(",");
        } else if (remaining == 1) {
            osSyncPrintf(" and");
        }
    }
    osSyncPrintf("\n");
}

s32 World_Routine_016(void *cond_ptr) {
    BhTargetCondition *cond = cond_ptr;
    void *subject_raw = &cond->subject;
    void *target_raw = &cond->target;
    s16 subj_x;
    s16 subj_z;
    s16 targ_x;
    s16 targ_z;
    s32 dx;
    s32 dz;

    World_Routine_008(subject_raw, &subj_x, &subj_z);
    World_Routine_008(target_raw, &targ_x, &targ_z);
    dx = (s32)(subj_x >> BH_TARGET_TILE_SHIFT_BITS) - (s32)(targ_x >> BH_TARGET_TILE_SHIFT_BITS);
    dz = (s32)(subj_z >> BH_TARGET_TILE_SHIFT_BITS) - (s32)(targ_z >> BH_TARGET_TILE_SHIFT_BITS);
    return (dx * dx) + (dz * dz);
}

s32 World_Routine_017(void *target_ptr) {
    const BhTargetRef *target = BhWorld_ResolveTarget(target_ptr);

    switch (target->kind) {
    case BH_TARGET_KIND_PLAYER: {
        void *player_raw = BhWorld_AddrToPtr(gBhState_0019);
        const BhTargetDynamicEntity *player = player_raw;
        void *types_raw = &gArenaWork_0101;
        const BhTargetVehicleTypeInfo *vehicle_types = types_raw;

        return (s32)player->health < (s32)vehicle_types[player->type_id].max_health;
    }

    case BH_TARGET_KIND_VEHICLE: {
        void *veh_raw = &gBhState_0011;
        const BhTargetVehicleSlot *vehicles = veh_raw;
        const BhTargetVehicleSlot *vehicle = &vehicles[target->index];
        void *types_raw = &gArenaWork_0101;
        const BhTargetVehicleTypeInfo *vehicle_types = types_raw;

        return (s32)vehicle->health < (s32)vehicle_types[vehicle->type_id].max_health;
    }

    case BH_TARGET_KIND_BUILDING: {
        void *bld_raw = &gBhState_0015;
        const BhTargetBuildingSlot *buildings = bld_raw;
        const BhTargetBuildingSlot *building = &buildings[target->index];
        void *types_raw = &gArenaWork_0019;
        const BhTargetBuildingTypeInfo *building_types = types_raw;

        return (s32)building->health < (s32)building_types[building->type_id].max_health;
    }

    case BH_TARGET_KIND_CHARACTER: {
        const BhTargetCharacterSlot *character = BhWorld_LookupCharacter(target->index);
        void *types_raw = &gArenaWork_0012;
        const BhTargetCharacterTypeInfo *char_types = types_raw;

        if ((character->flags & BH_TARGET_CHAR_DEAD_FLAG) != 0U) {
            return 1;
        }
        return (s32)character->health < (s32)char_types[character->type_id].max_health;
    }

    default:
        return 0;
    }
}

s32 World_Routine_018(void *target_ptr) {
    const BhTargetRef *target = BhWorld_ResolveTarget(target_ptr);

    switch (target->kind) {
    case BH_TARGET_KIND_PLAYER: {
        void *player_raw = BhWorld_AddrToPtr(gBhState_0019);
        const BhTargetDynamicEntity *player = player_raw;

        return (s32)player->health < BH_TARGET_ALIVE_MIN_HP;
    }

    case BH_TARGET_KIND_VEHICLE: {
        void *veh_hp_raw = &gBhState_0202;
        const BhTargetVehicleHealthSlot *vehicles = veh_hp_raw;

        return (s32)vehicles[target->index].health < BH_TARGET_ALIVE_MIN_HP;
    }

    case BH_TARGET_KIND_CHARACTER: {
        const BhTargetCharacterSlot *character = BhWorld_LookupCharacter(target->index);

        if ((character->flags & BH_TARGET_CHAR_DEAD_FLAG) != 0U) {
            return 1;
        }
        return (s32)character->health < BH_TARGET_ALIVE_MIN_HP;
    }

    case BH_TARGET_KIND_BUILDING: {
        void *bld_raw = &gBhState_0015;
        const BhTargetBuildingSlot *buildings = bld_raw;

        return (s32)buildings[target->index].health < BH_TARGET_ALIVE_MIN_HP;
    }

    default:
        return 0;
    }
}
