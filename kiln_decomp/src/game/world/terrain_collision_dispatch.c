/* Alien wave lifecycle completion, regeneration, and delayed spawn trigger dispatch. */
#include "game_api.h"
#include "world/terrain_collision_dispatch.h"

STATIC_ASSERT(sizeof(BhTerrainWaveTrigger) == 0x10, "BhTerrainWaveTrigger must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhTerrainWaveSlot) == 0x14, "BhTerrainWaveSlot must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhTerrainWaveOutcomePair) == 0x02, "BhTerrainWaveOutcomePair must be 0x02 bytes");
STATIC_ASSERT(sizeof(BhTerrainWaveActor) == 0x50, "BhTerrainWaveActor must be 0x50 bytes");

/* Returns the base pointer to the per-wave status byte array at gBhState_0171. */
static u8 *BhWave_GetStates(void) {
    void *raw = &gBhState_0171;

    return raw;
}

/* Returns the base pointer to the 0x14-byte level wave table at gArenaWork_0096. */
static BhTerrainWaveSlot *BhWave_GetTable(void) {
    void *raw = &gArenaWork_0096;

    return raw;
}

/* Returns the base pointer to the 2-byte wave outcome chaining table at gArenaWork_0203. */
static const BhTerrainWaveOutcomePair *BhWave_GetOutcomes(void) {
    void *raw = &gArenaWork_0203;

    return raw;
}

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static const BhTerrainWaveActor *BhWave_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Encodes a trigger callback function pointer as a 32-bit guest address without plain casts. */
static u32 BhWave_CallbackAddr(BhTerrainWaveCallbackFn fn) {
    BhTerrainWaveAddrConv conv = { 0 };

    conv.trigger_fn = fn;
    return (u32)conv.addr;
}

/* Submits a trigger descriptor to TerrainCollision_044. */
static void BhWave_SubmitTrigger(BhTerrainWaveTrigger *trigger) {
    void *raw = trigger;
    s32 *words = raw;

    (void)TerrainCollision_044(words);
}

/* Converts a coarse grid tile coordinate into the world coordinate at the tile center. */
static s16 BhWave_TileCenterCoord(s8 tile_coord) {
    return (s16)(((s32)tile_coord * BH_WAVE_TILE_SIZE) + BH_WAVE_TILE_CENTER_BIAS);
}

/* Marks an active or pending wave with new_state and schedules its chained follow-up wave. */
static void BhWave_Complete(s32 wave_idx, u8 new_state, const char *log_fmt) {
    u8 *wave_states = BhWave_GetStates();
    u8 state = wave_states[wave_idx];

    if ((state == BH_WAVE_STATE_ACTIVE) || (state == BH_WAVE_STATE_PENDING)) {
        const BhTerrainWaveOutcomePair *outcomes = BhWave_GetOutcomes();
        u8 next_wave = (new_state == BH_WAVE_STATE_SUCCEEDED)
            ? outcomes[wave_idx].on_success
            : outcomes[wave_idx].on_fail;

        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf(log_fmt, wave_idx);
        wave_states[wave_idx] = new_state;
        if (next_wave != BH_WAVE_CHAIN_NONE) {
            TerrainCollision_068((s16)next_wave);
        }
    }
}

/* No-op stub preserved from retail overlay dispatch table. */
void TerrainCollision_061(s32 unused_arg) {
    (void)unused_arg;
}

/* No-op stub preserved from retail overlay dispatch table. */
void TerrainCollision_062(s32 unused_arg) {
    (void)unused_arg;
}

/* No-op stub preserved from retail overlay dispatch table. */
void TerrainCollision_063(s32 unused_arg) {
    (void)unused_arg;
}

/* Schedules a gated timer trigger to regenerate a wave and records its regeneration zone. */
void TerrainCollision_064(s32 wave_idx, s32 delay_ticks, s32 regen_zone) {
    BhTerrainWaveTrigger trigger = { 0 };
    BhTerrainWaveSlot *waves = BhWave_GetTable();

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("Wave regenerated %d in %d seconds\n", wave_idx);
    trigger.kind = BH_WAVE_TRIG_GATED_TIMER;
    trigger.tile_x = 0;
    trigger.tile_z = 0;
    trigger.timer_tick = (u32)(delay_ticks + gArenaWork_0023);
    trigger.wave_idx = (u8)wave_idx;
    trigger.callback_addr = 0U;
    BhWave_SubmitTrigger(&trigger);
    waves[wave_idx].regen_zone_13 = (s8)regen_zone;
}

/* Marks a wave as failed and triggers its failure-chain follow-up wave if configured. */
void TerrainCollision_065(s32 wave_idx) {
    BhWave_Complete(wave_idx, BH_WAVE_STATE_FAILED, "Wave failed %d\n");
}

/* Marks a wave as succeeded and triggers its success-chain follow-up wave if configured. */
void TerrainCollision_066(s32 wave_idx) {
    BhWave_Complete(wave_idx, BH_WAVE_STATE_SUCCEEDED, "Wave successful %d\n");
}

/* Handles wave-controller actor destruction, scheduling regeneration or resolving wave outcome. */
void TerrainCollision_067(void *trigger_ptr) {
    void *raw = trigger_ptr;
    const BhTerrainWaveTrigger *trigger = raw;
    const BhTerrainWaveActor *actors = BhWave_GetActors();
    const BhTerrainWaveActor *actor = &actors[trigger->target_id];

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("\n\nWAVE %d KILLED\n\n", (s32)actor->wave_idx);

    if (actor->type_id == BH_WAVE_TYPE_BUILDING_PART) {
        u8 wave_idx = actor->wave_idx;
        const BhTerrainWaveActor *partner = &actors[actor->partner_idx];
        const BhTerrainWaveSlot *waves = BhWave_GetTable();
        u32 partner_flags = partner->flags;

        if ((partner_flags & BH_WAVE_ACTOR_FLAG_REGEN) != 0U) {
            u8 regen_units = waves[wave_idx].regen_delay_0E;

            if (regen_units != 0U) {
                TerrainCollision_064(
                    (s32)wave_idx,
                    (s32)regen_units * BH_WAVE_REGEN_TICKS_PER_UNIT,
                    (s32)actor->zone_id);
                partner_flags = partner->flags;
            }
        }

        if ((partner_flags & BH_WAVE_ACTOR_FLAG_SUCCESS) != 0U) {
            const BhTerrainWaveSlot *wave = &waves[wave_idx];

            TerrainCollision_066((s32)trigger->wave_idx);
            TerrainCollision_076(wave->pos_x, wave->pos_z);
            return;
        }

        TerrainCollision_065((s32)trigger->wave_idx);
    }
}

/* Schedules a timed wave-spawn trigger for wave_idx using its configured delay plus 10 ticks. */
void TerrainCollision_068(s16 wave_idx) {
    const BhTerrainWaveSlot *waves = BhWave_GetTable();
    BhTerrainWaveTrigger trigger = { 0 };

    trigger.kind = BH_WAVE_TRIG_TIMER;
    trigger.wave_idx = (u8)wave_idx;
    trigger.timer_tick = (u32)(waves[wave_idx].delay_08 + gArenaWork_0023 + BH_WAVE_SPAWN_DELAY_PAD);
    trigger.callback_addr = BhWave_CallbackAddr(TerrainCollision_078);
    BhWave_SubmitTrigger(&trigger);
}

/* Schedules either the wave's timed spawn callback or the fallback stub when wave kind is -1. */
void TerrainCollision_069(void *trigger_ptr) {
    void *raw = trigger_ptr;
    const BhTerrainWaveTrigger *trigger = raw;
    const BhTerrainWaveSlot *waves = BhWave_GetTable();
    u8 wave_idx = trigger->wave_idx;
    const BhTerrainWaveSlot *wave = &waves[wave_idx];
    BhTerrainWaveTrigger next_trigger = { 0 };

    next_trigger.kind = BH_WAVE_TRIG_TIMER;
    if (wave->kind_00 != BH_WAVE_KIND_NONE) {
        next_trigger.wave_idx = wave_idx;
        next_trigger.timer_tick = (u32)(wave->delay_08 + gArenaWork_0023);
        next_trigger.callback_addr = BhWave_CallbackAddr(TerrainCollision_078);
    } else {
        next_trigger.timer_tick = (u32)(gArenaWork_0023 + BH_WAVE_FALLBACK_DELAY);
        next_trigger.callback_addr = BhWave_CallbackAddr(TerrainCollision_081);
    }
    BhWave_SubmitTrigger(&next_trigger);
}

/* Spawns the wave entity at the center of the trigger's coarse grid tile. */
void TerrainCollision_070(void *trigger_ptr) {
    void *raw = trigger_ptr;
    const BhTerrainWaveTrigger *trigger = raw;

    (void)TerrainCollision_049(
        BhWave_TileCenterCoord(trigger->tile_x),
        BhWave_TileCenterCoord(trigger->tile_z),
        trigger->wave_idx,
        BH_WAVE_FLAG_ALL_NONE);
}

/* Plays the pre-spawn effect at the trigger tile and schedules TerrainCollision_070 18 ticks later. */
void TerrainCollision_071(void *trigger_ptr) {
    void *raw = trigger_ptr;
    const BhTerrainWaveTrigger *trigger = raw;
    BhTerrainWaveTrigger next_trigger = { 0 };

    TerrainCollision_051(
        BhWave_TileCenterCoord(trigger->tile_x),
        BhWave_TileCenterCoord(trigger->tile_z),
        trigger->wave_idx);

    next_trigger.kind = BH_WAVE_TRIG_TIMER;
    next_trigger.tile_x = trigger->tile_x;
    next_trigger.tile_z = trigger->tile_z;
    next_trigger.timer_tick = (u32)(gArenaWork_0023 + BH_WAVE_EFFECT_DELAY);
    next_trigger.wave_idx = trigger->wave_idx;
    next_trigger.callback_addr = BhWave_CallbackAddr(TerrainCollision_070);
    BhWave_SubmitTrigger(&next_trigger);
}

/* Schedules a delayed wave-telegraph trigger (TerrainCollision_071) at the given world position. */
void TerrainCollision_072(s16 world_x, s32 world_z, s8 wave_idx, s32 delay_ticks) {
    BhTerrainWaveTrigger trigger = { 0 };

    trigger.kind = BH_WAVE_TRIG_TIMER;
    trigger.tile_x = (s8)(world_x >> BH_WAVE_TILE_SHIFT);
    trigger.tile_z = (s8)(world_z >> BH_WAVE_TILE_SHIFT);
    trigger.timer_tick = (u32)(delay_ticks + gArenaWork_0023);
    trigger.wave_idx = (u8)wave_idx;
    trigger.callback_addr = BhWave_CallbackAddr(TerrainCollision_071);
    BhWave_SubmitTrigger(&trigger);
}
