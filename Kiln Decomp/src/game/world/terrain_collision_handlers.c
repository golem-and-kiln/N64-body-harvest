/* Deferred actor/wave spawn trigger callbacks, building-part arrival alerts, and arena pause toggles. */
#include "game_api.h"
#include "world/terrain_collision_handlers.h"

STATIC_ASSERT(sizeof(BhTchActor) == 0x50, "BhTchActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhTchTrigger) == 0x10, "BhTchTrigger must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhTchWaveSlot) == 0x14, "BhTchWaveSlot must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhTchWaveLeadActorSlice) == 0x60, "BhTchWaveLeadActorSlice must be 0x60 bytes");

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static BhTchActor *BhTch_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x14-byte level wave table at gArenaWork_0096. */
static const BhTchWaveSlot *BhTch_GetWaves(void) {
    void *raw = &gArenaWork_0096;

    return raw;
}

/* Converts a void-pointer callback to a 32-bit guest address without casts. */
static u32 BhTch_VoidPtrCallbackAddr(BhTchVoidPtrFn fn) {
    BhTchAddrConv conv = { 0 };

    conv.void_ptr_fn = fn;
    return (u32)conv.addr;
}

/* Converts a byte-pointer callback to a 32-bit guest address without casts. */
static u32 BhTch_U8PtrCallbackAddr(BhTchU8PtrFn fn) {
    BhTchAddrConv conv = { 0 };

    conv.u8_ptr_fn = fn;
    return (u32)conv.addr;
}

/* Converts an s32-argument callback to a 32-bit guest address without casts. */
static u32 BhTch_S32CallbackAddr(BhTchS32Fn fn) {
    BhTchAddrConv conv = { 0 };

    conv.s32_fn = fn;
    return (u32)conv.addr;
}

/* Registers a trigger descriptor with TerrainCollision_044 without pointer casts. */
static s16 BhTch_AddTrigger(BhTchTrigger *trigger) {
    void *raw = trigger;
    s32 *words = raw;

    return TerrainCollision_044(words);
}

/* Spawns an actor at the trigger's coarse tile center and copies its partner's yaw if linked. */
void TerrainCollision_073(void *trigger_ptr) {
    const BhTchTrigger *trigger = trigger_ptr;
    u8 actor_idx = WorldGrid_016(trigger->wave_or_type);

    if (actor_idx != BH_TCH_SLOT_NONE) {
        BhTchActor *actors = BhTch_GetActors();
        BhTchActor *actor = &actors[actor_idx];
        s16 spawn_x = (s16)((trigger->tile_x << BH_TCH_TILE_SHIFT) + BH_TCH_TILE_CENTER_BIAS);
        s16 spawn_z = (s16)((trigger->tile_z << BH_TCH_TILE_SHIFT) + BH_TCH_TILE_CENTER_BIAS);
        u8 partner_idx = trigger->target_id;

        actor->partner_idx = partner_idx;
        actor->pos_x = spawn_x;
        actor->pos_z = spawn_z;
        actor->prev_x_2E = spawn_x;
        actor->prev_z_32 = spawn_z;
        actor->terrain_type_1B = (u8)TerrainCollision_106(spawn_x, spawn_z);
        (void)WeaponsAnd_001(actor->pos_x, actor->pos_z, &actor->pos_y);

        if (partner_idx != BH_TCH_SLOT_NONE) {
            actor->rot_0E = actors[partner_idx].rot_0E;
        }
    }
}

/* Previews an incoming actor spawn marker and schedules TerrainCollision_073 after 18 ticks. */
void TerrainCollision_074(void *trigger_ptr) {
    const BhTchTrigger *trigger = trigger_ptr;
    s16 world_x = (s16)((trigger->tile_x << BH_TCH_TILE_SHIFT) + BH_TCH_TILE_CENTER_BIAS);
    s16 world_z = (s16)((trigger->tile_z << BH_TCH_TILE_SHIFT) + BH_TCH_TILE_CENTER_BIAS);
    BhTchTrigger next_trigger = { 0 };

    TerrainCollision_050(world_x, world_z, trigger->wave_or_type);

    next_trigger.kind = BH_TCH_TRIGGER_TIMER;
    next_trigger.tile_x = trigger->tile_x;
    next_trigger.tile_z = trigger->tile_z;
    next_trigger.timer_tick = (u32)(gArenaWork_0023 + BH_TCH_SPAWN_DELAY_TICKS);
    next_trigger.target_id = trigger->target_id;
    next_trigger.wave_or_type = trigger->wave_or_type;
    next_trigger.callback_addr = BhTch_VoidPtrCallbackAddr(TerrainCollision_073);
    (void)BhTch_AddTrigger(&next_trigger);
}

/* Schedules a delayed actor spawn sequence (TerrainCollision_074 -> TerrainCollision_073) at (pos_x, pos_z). */
void TerrainCollision_075(s16 pos_x, s16 pos_z, u8 entity_id, u8 partner_idx, s32 delay) {
    BhTchTrigger trigger = { 0 };

    trigger.kind = BH_TCH_TRIGGER_TIMER;
    trigger.tile_x = (s8)(pos_x >> BH_TCH_TILE_SHIFT);
    trigger.tile_z = (s8)(pos_z >> BH_TCH_TILE_SHIFT);
    trigger.timer_tick = (u32)(delay + gArenaWork_0023);
    trigger.target_id = partner_idx;
    trigger.wave_or_type = entity_id;
    trigger.callback_addr = BhTch_VoidPtrCallbackAddr(TerrainCollision_074);
    (void)BhTch_AddTrigger(&trigger);
}

/* Schedules a delayed boss-entity spawn at (pos_x, pos_z), queues arrival comms, and flags boss state. */
void TerrainCollision_076(s16 pos_x, s16 pos_z) {
    TerrainCollision_075(pos_x, pos_z, BH_TCH_BOSS_ENTITY_TYPE, BH_TCH_SLOT_NONE, BH_TCH_BOSS_SPAWN_DELAY);
    Comms_Routine_041(BH_TCH_COMMS_BOSS_ARRIVAL);
    gBhConst_0196 = 1;
}

/* Spawns a level wave, marks it active, and attaches cutscene, part-killed, or regeneration triggers. */
void TerrainCollision_077(u8 *trigger_bytes) {
    void *trigger_raw = trigger_bytes;
    BhTchTrigger *trigger = trigger_raw;
    const BhTchWaveSlot *waves = BhTch_GetWaves();
    BhTchActor *actors = BhTch_GetActors();
    void *wave_flags_raw = &gBhState_0171;
    u8 *wave_active_flags = wave_flags_raw;
    u8 wave_idx = trigger->wave_or_type;
    const BhTchWaveSlot *wave = &waves[wave_idx];
    u8 spawned_idx = (u8)TerrainCollision_049(wave->pos_x, wave->pos_z, wave->wave_type_00, wave_idx);

    wave_active_flags[wave_idx] = 1U;

    if ((s8)wave->wave_type_00 == BH_TCH_WAVE_TYPE_CUTSCENE) {
        BhTchTrigger cutscene_trigger = { 0 };

        cutscene_trigger.kind = BH_TCH_TRIGGER_ACTOR_DEAD;
        cutscene_trigger.tile_x = (s8)(wave->pos_x >> BH_TCH_TILE_SHIFT);
        cutscene_trigger.tile_z = (s8)(wave->pos_z >> BH_TCH_TILE_SHIFT);
        cutscene_trigger.target_id = spawned_idx;
        cutscene_trigger.callback_addr = BhTch_VoidPtrCallbackAddr(TerrainCollision_092);

        if (BhTch_AddTrigger(&cutscene_trigger) == BH_TCH_TRIGGER_POOL_FULL) {
            void *cutscene_raw = &cutscene_trigger;
            u8 *cutscene_bytes = cutscene_raw;

            Comms_Routine_041(BH_TCH_COMMS_WAVE_CUTSCENE);
            TerrainCollision_043(cutscene_bytes);
        }
    }

    if (actors[spawned_idx].type_id == BH_TCH_ACTOR_TYPE_BLD_PART) {
        BhTchTrigger kill_trigger = { 0 };

        kill_trigger.kind = BH_TCH_TRIGGER_ACTOR_DEAD;
        kill_trigger.target_id = spawned_idx;
        kill_trigger.wave_or_type = wave_idx;
        kill_trigger.callback_addr = BhTch_VoidPtrCallbackAddr(TerrainCollision_067);
        (void)BhTch_AddTrigger(&kill_trigger);
        return;
    }

    if (trigger->radius != 0U) {
        trigger->callback_addr = BhTch_U8PtrCallbackAddr(TerrainCollision_057);
        trigger->kind = BH_TCH_TRIGGER_WAVE_CLEAR;
        (void)BhTch_AddTrigger(trigger);
    }
}

/* Previews wave spawn points, warns on building-part waves, and schedules TerrainCollision_077. */
void TerrainCollision_078(void *trigger_ptr) {
    const BhTchTrigger *trigger = trigger_ptr;
    const BhTchWaveSlot *waves = BhTch_GetWaves();
    void *lead_slice_raw = &gBhConst_0212;
    const BhTchWaveLeadActorSlice *lead_slice = lead_slice_raw;
    u8 wave_idx = trigger->wave_or_type;
    const BhTchWaveSlot *wave = &waves[wave_idx];
    BhTchTrigger spawn_trigger = { 0 };
    u8 lead_actor_type = lead_slice[(s8)wave->wave_type_00].lead_actor_type;

    TerrainCollision_051(wave->pos_x, wave->pos_z, wave->wave_type_00);

    spawn_trigger.kind = BH_TCH_TRIGGER_TIMER;
    spawn_trigger.timer_tick = (u32)(gArenaWork_0023 + BH_TCH_SPAWN_DELAY_TICKS);
    spawn_trigger.wave_or_type = wave_idx;
    spawn_trigger.callback_addr = BhTch_U8PtrCallbackAddr(TerrainCollision_077);

    if ((trigger->kind == BH_TCH_TRIGGER_PROXIMITY) && (lead_actor_type != BH_TCH_ACTOR_TYPE_BLD_PART)) {
        spawn_trigger.tile_x = trigger->tile_x;
        spawn_trigger.tile_z = trigger->tile_z;
        spawn_trigger.radius = trigger->radius;
    } else {
        spawn_trigger.radius = 0U;
    }

    if (lead_actor_type == BH_TCH_ACTOR_TYPE_BLD_PART) {
        Comms_Routine_041(BH_TCH_COMMS_BOSS_WARNING);
        PlayerControl_047();
    }

    (void)BhTch_AddTrigger(&spawn_trigger);
}

/* Spawns a linked entity 400 units behind a building-part actor along its current yaw. */
void TerrainCollision_079(void *trigger_ptr) {
    const BhTchTrigger *trigger = trigger_ptr;
    const BhTchActor *actors = BhTch_GetActors();
    const BhTchActor *actor = &actors[trigger->target_id];

    if (actor->type_id == BH_TCH_ACTOR_TYPE_BLD_PART) {
        s16 spawn_x = (s16)(s32)((f64)actor->pos_x -
                                 (BH_TCH_OFFSET_DIST *
                                  ((f64)(f32)coss((u16)actor->rot_0E) / BH_TCH_FIXED16_TRIG_SCALE)));
        s16 spawn_z = (s16)(s32)((f64)actor->pos_z -
                                 (BH_TCH_OFFSET_DIST *
                                  ((f64)(f32)sins((u16)actor->rot_0E) / BH_TCH_FIXED16_TRIG_SCALE)));

        TerrainCollision_075(spawn_x, spawn_z, trigger->wave_or_type, trigger->target_id, 0);
    }
}

/* Schedules TerrainCollision_079 after delay ticks to spawn an entity offset from target_id. */
void TerrainCollision_080(u8 target_id, s8 wave_idx, s32 delay) {
    BhTchTrigger trigger = { 0 };

    trigger.kind = BH_TCH_TRIGGER_TIMER;
    trigger.timer_tick = (u32)(delay + gArenaWork_0023);
    trigger.target_id = target_id;
    trigger.wave_or_type = (u8)wave_idx;
    trigger.callback_addr = BhTch_VoidPtrCallbackAddr(TerrainCollision_079);
    (void)BhTch_AddTrigger(&trigger);
}

/* No-op trigger callback placeholder. */
void TerrainCollision_081(void *unused_arg) {
    (void)unused_arg;
}

/* Clears the arena active/pause state flag gArenaWork_0001. */
void TerrainCollision_082(s32 unused_arg) {
    (void)unused_arg;
    gArenaWork_0001 = 0;
}

/* Enables both gArenaWork_0001 and gArenaWork_0147 arena update flags. */
void TerrainCollision_083(s32 unused_arg) {
    (void)unused_arg;
    gArenaWork_0001 = 1;
    gArenaWork_0147 = 1;
}

/* Schedules TerrainCollision_085 after (delay_arg & 0xFFFF) ticks. */
void TerrainCollision_084(s32 delay_arg) {
    BhTchTrigger trigger = { 0 };

    trigger.kind = BH_TCH_TRIGGER_TIMER;
    trigger.timer_tick = (u32)((delay_arg & BH_TCH_DELAY_MASK_U16) + gArenaWork_0023);
    trigger.callback_addr = BhTch_S32CallbackAddr(TerrainCollision_085);
    (void)BhTch_AddTrigger(&trigger);
}
