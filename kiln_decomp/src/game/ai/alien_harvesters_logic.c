/* Vehicle and actor slot indexing, state reset, 3D velocity decomposition, heading calculation, and high-speed movement effects. */
#include "game_api.h"
#include "ai/alien_harvesters_logic.h"

STATIC_ASSERT(sizeof(BhHarvLogicEntity) == 0x5C, "BhHarvLogicEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhHarvLogicVehicleType) == 0x70, "BhHarvLogicVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhHarvLogicActorType) == 0x68, "BhHarvLogicActorType must be 0x68 bytes");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, mode_tag_0C) == 0x0C, "BhHarvLogicEntity.mode_tag_0C must be at 0x0C");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, type_id) == 0x1A, "BhHarvLogicEntity.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, flags_20) == 0x20, "BhHarvLogicEntity.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, slot_2E) == 0x2E, "BhHarvLogicEntity.slot_2E must be at 0x2E");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, vel_x) == 0x30, "BhHarvLogicEntity.vel_x must be at 0x30");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, slot_3C) == 0x3C, "BhHarvLogicEntity.slot_3C must be at 0x3C");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, flags_46) == 0x46, "BhHarvLogicEntity.flags_46 must be at 0x46");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, world_x) == 0x4C, "BhHarvLogicEntity.world_x must be at 0x4C");
STATIC_ASSERT(offsetof(BhHarvLogicEntity, forward_speed) == 0x58, "BhHarvLogicEntity.forward_speed must be at 0x58");
STATIC_ASSERT(offsetof(BhHarvLogicVehicleType, slot_0C) == 0x0C, "BhHarvLogicVehicleType.slot_0C must be at 0x0C");
STATIC_ASSERT(offsetof(BhHarvLogicVehicleType, slot_3A) == 0x3A, "BhHarvLogicVehicleType.slot_3A must be at 0x3A");
STATIC_ASSERT(offsetof(BhHarvLogicVehicleType, flags_4C) == 0x4C, "BhHarvLogicVehicleType.flags_4C must be at 0x4C");
STATIC_ASSERT(offsetof(BhHarvLogicVehicleType, slot_61) == 0x61, "BhHarvLogicVehicleType.slot_61 must be at 0x61");

/* Computes horizontal XZ distance between two entities in $f0. */
static f32 BhHarvLogic_CalcEntityDistXZ(const void *entity_a_raw, const void *entity_b_raw) {
    const BhHarvLogicEntity *entity_a = entity_a_raw;
    const BhHarvLogicEntity *entity_b = entity_b_raw;
    f32 dx = entity_a->world_x - entity_b->world_x;
    f32 dz = entity_a->world_z - entity_b->world_z;

    return sqrtf((dx * dx) + (dz * dz));
}

/* Returns the vehicle (0x70-byte) or actor (0x68-byte) archetype pointer for an entity. */
static void *BhHarvLogic_GetArchetypePtr(const s16 *entity_words) {
    const void *entity_raw = entity_words;
    const BhHarvLogicEntity *entity = entity_raw;

    if (entity->mode_tag_0C == BH_HARV_LOGIC_VEHICLE_TAG) {
        void *veh_table_raw = &gArenaWork_0017;
        BhHarvLogicVehicleType *veh_types = veh_table_raw;

        return &veh_types[entity->type_id];
    } else {
        void *actor_table_raw = &gArenaWork_0010;
        BhHarvLogicActorType *actor_types = actor_table_raw;

        return &actor_types[entity->type_id];
    }
}

/* Computes total horizontal speed magnitude sqrt(vx^2 + vz^2) in $f0. */
static f32 BhHarvLogic_CalcHorizSpeed(s16 *entity_words) {
    f32 vel_x = AlienHarvesters_102(entity_words);
    f32 vel_z = AlienHarvesters_103(entity_words);

    return sqrtf((vel_x * vel_x) + (vel_z * vel_z));
}

s16 AlienHarvesters_097(s16 slot_index) {
    void *active_raw = &gArenaWork_0535;
    const u8 *active_indices = active_raw;
    s16 idx;

    if (gArenaWork_0543 == 0) {
        return BH_HARV_LOGIC_INVALID_SLOT;
    }

    for (idx = (s16)(gArenaWork_0543 - 1); idx >= 0; idx--) {
        if ((s16)active_indices[idx] == slot_index) {
            return idx;
        }
    }

    return BH_HARV_LOGIC_INVALID_SLOT;
}

s16 AlienHarvesters_098(s16 *entity_words) {
    void *base_raw = &gBhState_0011;
    const BhHarvLogicEntity *base_slot = base_raw;
    void *cur_raw = entity_words;
    const BhHarvLogicEntity *cur_slot = cur_raw;

    return (s16)(cur_slot - base_slot);
}

void AlienHarvesters_099(s16 *entity_words) {
    void *entity_raw = entity_words;
    BhHarvLogicEntity *entity = entity_raw;
    void *veh_table_raw = &gArenaWork_0017;
    const BhHarvLogicVehicleType *veh_types = veh_table_raw;
    const BhHarvLogicVehicleType *veh_type = &veh_types[entity->type_id];
    void *flt_table_raw = &gBhConstFlt_0118;
    f32 *slot_timers = flt_table_raw;
    s16 slot_idx;

    entity->pos_x = 0;
    entity->pos_y = 0;
    entity->pos_z = 0;
    entity->move_yaw = 0;
    entity->move_pitch = 0;
    entity->speed_fixed = 0;
    entity->heading_yaw = 0;
    entity->rot_x_08 = 0;
    entity->rot_z_0A = 0;
    entity->mode_tag_0C = BH_HARV_LOGIC_VEHICLE_TAG;
    entity->slot_22 = 0;
    entity->slot_24 = 0;
    entity->slot_26 = 0;
    entity->flags_20 = (u16)veh_type->flags_4C;
    entity->slot_14 = 0;
    entity->slot_16 = 0;
    entity->slot_18 = 0;
    entity->slot_28 = 0;
    entity->slot_2A = 0;
    entity->slot_2E = BH_HARV_LOGIC_INIT_PARAM_2E;
    entity->slot_1E = 0;
    entity->vel_x = 0.0f;
    entity->vel_y = 0.0f;
    entity->vel_z = 0.0f;
    entity->health = veh_type->slot_3A;
    entity->slot_40 = 0;
    entity->slot_3C = (s16)(veh_type->slot_61 << 8);
    entity->slot_42 = 0;
    entity->flags_46 = (u8)(entity->flags_46 & BH_HARV_LOGIC_FLAG46_PRESERVE_MASK);
    entity->world_x = 0.0f;
    entity->world_y = 0.0f;
    entity->world_z = 0.0f;
    entity->forward_speed = 0.0f;

    slot_idx = AlienHarvesters_098(entity_words);
    slot_timers[slot_idx] = 0.0f;
}

/* Matches void return in bh_prototypes.h; binary callers read the XZ distance in $f0. */
void AlienHarvesters_100(void *entity_a, void *entity_b) {
    (void)BhHarvLogic_CalcEntityDistXZ(entity_a, entity_b);
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass entity_words in $a0 and read the pointer in $v0. */
void AlienHarvesters_101(void) {
    BhHarvLogicEntity default_entity = { 0 };

    (void)BhHarvLogic_GetArchetypePtr(&default_entity.pos_x);
}

f32 AlienHarvesters_102(s16 *entity_words) {
    void *entity_raw = entity_words;
    const BhHarvLogicEntity *entity = entity_raw;
    s16 cos_yaw = coss((u16)entity->move_yaw);
    s16 cos_pitch = coss((u16)entity->move_pitch);

    return (f32)((((f64)(f32)cos_pitch / BH_HARV_LOGIC_FIXED16_SCALE_D) *
                  ((f64)(f32)cos_yaw / BH_HARV_LOGIC_FIXED16_SCALE_D) *
                  (f64)entity->forward_speed) +
                 (f64)entity->vel_x);
}

f32 AlienHarvesters_103(s16 *entity_words) {
    void *entity_raw = entity_words;
    const BhHarvLogicEntity *entity = entity_raw;
    s16 sin_yaw = sins((u16)entity->move_yaw);
    s16 cos_pitch = coss((u16)entity->move_pitch);

    return (f32)((((f64)(f32)cos_pitch / BH_HARV_LOGIC_FIXED16_SCALE_D) *
                  ((f64)(f32)sin_yaw / BH_HARV_LOGIC_FIXED16_SCALE_D) *
                  (f64)entity->forward_speed) +
                 (f64)entity->vel_z);
}

/* Matches void return in bh_prototypes.h; binary callers read the horizontal speed in $f0. */
void AlienHarvesters_104(s16 *entity_words) {
    (void)BhHarvLogic_CalcHorizSpeed(entity_words);
}

s16 AlienHarvesters_105(s16 *entity_words) {
    void *entity_raw = entity_words;
    const BhHarvLogicEntity *entity = entity_raw;
    f32 vel_x = AlienHarvesters_102(entity_words);
    f32 vel_z = AlienHarvesters_103(entity_words);
    f32 abs_x = (-vel_x < vel_x) ? vel_x : -vel_x;
    f32 abs_z = (-vel_z < vel_z) ? vel_z : -vel_z;

    if ((f64)(abs_z + abs_x) < BH_HARV_LOGIC_LOW_SPEED_THRESH_D) {
        if (entity->forward_speed < 0.0f) {
            return entity->heading_yaw;
        }
        return (s16)(-entity->heading_yaw);
    }

    return Core_Routine_035(vel_x, vel_z);
}

void AlienHarvesters_106(s16 *entity_words, s16 unused_1, s16 unused_2, s16 unused_3) {
    void *entity_raw = entity_words;
    const BhHarvLogicEntity *entity = entity_raw;
    void *veh_table_raw = &gArenaWork_0017;
    const BhHarvLogicVehicleType *veh_types = veh_table_raw;
    u32 cur_tick = gBhState_0017;
    u32 prev_sfx_tick = gArenaWork_0601;

    (void)unused_1;
    (void)unused_2;
    (void)unused_3;

    if (cur_tick < prev_sfx_tick) {
        gArenaWork_0601 = 0;
        prev_sfx_tick = 0;
    }
    if (cur_tick < gArenaWork_0602) {
        gArenaWork_0602 = 0;
    }

    if (((cur_tick - prev_sfx_tick) >= BH_HARV_LOGIC_SFX_COOLDOWN_TICKS) &&
        ((f64)entity->forward_speed > BH_HARV_LOGIC_FAST_SPEED_THRESH_D)) {
        WaveAnd_058(NULL, BH_HARV_LOGIC_FAST_MOVE_EFFECT_ID, entity->pos_x, entity->pos_y, entity->pos_z, -1.0f);
        cur_tick = gBhState_0017;
        gArenaWork_0601 = cur_tick;
    }

    if (((cur_tick - gArenaWork_0602) >= BH_HARV_LOGIC_FX_COOLDOWN_TICKS) &&
        ((f64)entity->forward_speed > BH_HARV_LOGIC_FAST_SPEED_THRESH_D)) {
        const BhHarvLogicVehicleType *veh_type = &veh_types[entity->type_id];
        u16 fx_param = (u16)((veh_type->slot_0C + entity->speed_fixed) & BH_HARV_LOGIC_LOW16_MASK);

        DestructiblesAnd_053(entity->pos_x, entity->pos_z, fx_param);
        gArenaWork_0602 = gBhState_0017;
    }
}

void AlienHarvesters_107(s16 *entity_words, f32 delta_speed) {
    void *entity_raw = entity_words;
    BhHarvLogicEntity *entity = entity_raw;

    entity->forward_speed += delta_speed;
    entity->speed_fixed = (s16)(s32)entity->forward_speed;
}

void AlienHarvesters_108(s16 *entity_words, f32 delta_x) {
    void *entity_raw = entity_words;
    BhHarvLogicEntity *entity = entity_raw;

    entity->world_x += delta_x;
    entity->pos_x = (s16)(s32)entity->world_x;
}
