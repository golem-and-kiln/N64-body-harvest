/* Enemy wave spawning, preview marker placement, and timed comms/camera/regeneration triggers. */
#include "game_api.h"
#include "world/terrain_collision_update.h"

STATIC_ASSERT(sizeof(BhWaveSpawnMember) == 0x08, "BhWaveSpawnMember must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhWaveTemplate) == 0x60, "BhWaveTemplate must be 0x60 bytes");
STATIC_ASSERT(sizeof(BhWaveStateSlot) == 0x14, "BhWaveStateSlot must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhWaveActorSlot) == 0x50, "BhWaveActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWaveChildLinkSlot) == 0x50, "BhWaveChildLinkSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWaveArchetypeEntry) == 0x68, "BhWaveArchetypeEntry must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWaveTriggerEntry) == 0x10, "BhWaveTriggerEntry must be 0x10 bytes");

/* Invokes WorldGrid_056 using its true single-argument u8 ABI in the N64 binary. */
static void BhWave_UpdateActorGrid(u8 actor_idx) {
    BhWaveAddrConv conv = { 0 };

    conv.raw_grid_fn = WorldGrid_056;
    conv.grid_update_fn(actor_idx);
}

/* Submits a BhWaveTriggerEntry descriptor to TerrainCollision_044 without pointer casts. */
static void BhWave_SubmitTrigger(BhWaveTriggerEntry *trigger) {
    void *raw = trigger;
    s32 *words = raw;

    (void)TerrainCollision_044(words);
}

/* Spawns all members of a wave template around (pos_x, pos_z), linking children to the lead actor. */
s8 TerrainCollision_049(s16 pos_x, s16 pos_z, u8 wave_type, u8 wave_idx) {
    void *waves_raw = &gArenaWork_0096;
    BhWaveStateSlot *waves = waves_raw;
    void *templates_raw = &gBhConst_0211;
    const BhWaveTemplate *templates = templates_raw;
    void *actors_raw = &gBhState_0007;
    BhWaveActorSlot *actors = actors_raw;
    void *child_slots_raw = &gBhState_0007;
    BhWaveChildLinkSlot *child_slots = child_slots_raw;
    BhWaveStateSlot *wave = &waves[wave_idx];
    const BhWaveTemplate *tmpl = &templates[wave_type];
    BhWaveChildLinkSlot *child_slot = NULL;
    u8 first_idx = BH_WAVE_INVALID_ACTOR;
    s32 i;

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("Wave type %d\n", (s32)wave_type);

    wave->state_11 = 0U;

    for (i = 0; i < BH_WAVE_MAX_MEMBERS; i++) {
        const BhWaveSpawnMember *member = &tmpl->members[i];
        u8 actor_type = member->actor_type;
        BhWaveActorSlot *actor;
        u8 cur_idx;
        s16 yaw_val;

        if (actor_type == 0U) {
            break;
        }

        if (i != 0) {
            cur_idx = WorldGrid_016(actor_type);
            if (cur_idx == BH_WAVE_INVALID_ACTOR) {
                break;
            }
            actors[cur_idx].partner_idx = first_idx;
            child_slot->child_indices[i - 1] = cur_idx;
        } else {
            first_idx = WorldGrid_016(actor_type);
            if (first_idx == BH_WAVE_INVALID_ACTOR) {
                return BH_WAVE_RETURN_FAIL;
            }
            child_slot = &child_slots[actors[first_idx].partner_idx];

            if (wave_type == BH_WAVE_TYPE_TRIGGER_1F) {
                BhWaveTriggerEntry trigger = { 0 };
                BhWaveAddrConv cb_conv = { 0 };

                trigger.kind = BH_WAVE_TRIGGER_ACTOR_DEAD;
                trigger.target_id = first_idx;
                cb_conv.arg_fn = TerrainCollision_048;
                trigger.callback_addr = (u32)cb_conv.addr;
                BhWave_SubmitTrigger(&trigger);
            }

            cur_idx = first_idx;
            if (actors[first_idx].type_id == BH_WAVE_ACTOR_TYPE_19) {
                actors[first_idx].ai_state_26 = BH_WAVE_ACTOR_STATE_4;
            }
        }

        actor = &actors[cur_idx];
        actor->pos_x = (s16)(member->offset_x + pos_x);
        actor->pos_z = (s16)(member->offset_z + pos_z);
        wave->active_count_10 = (u8)(wave->active_count_10 + 1U);
        actor->wave_idx_3E = wave_idx;
        actor->group_tag_3D = wave->group_tag_13;
        actor->home_x_2E = actor->pos_x;
        actor->home_z_32 = actor->pos_z;
        (void)WeaponsAnd_001(actor->pos_x, actor->pos_z, &actor->pos_y);
        actor->area_id_1B = (u8)TerrainCollision_106(actor->pos_x, actor->pos_z);
        yaw_val = (s16)(((s32)wave->yaw_base_0F << BH_WAVE_YAW_SHIFT) + (s32)member->yaw_offset);
        actor->rot_06 = yaw_val;
        actor->rot_0E = yaw_val;
        BhWave_UpdateActorGrid(cur_idx);
    }

    return (s8)first_idx;
}

/* Draws a wave member spawn preview marker at terrain height (clamped to water when flagged). */
void TerrainCollision_050(s16 pos_x, s16 pos_z, u8 actor_type) {
    void *archetypes_raw = &gArenaWork_0010;
    const BhWaveArchetypeEntry *archetypes = archetypes_raw;
    const BhWaveArchetypeEntry *arch;
    s16 ground_y;

    if ((gBhState_0004 == BH_WAVE_ERA_SKIP_3) &&
        ((actor_type == BH_WAVE_SKIP_TYPE_9) || (actor_type == BH_WAVE_SKIP_TYPE_8))) {
        return;
    }

    arch = &archetypes[actor_type];
    ground_y = (s16)(PlayerControl_012(pos_x, pos_z) / BH_WAVE_TERRAIN_HEIGHT_DIV);
    if (((arch->flags_54 & BH_WAVE_ARCH_FLAG_WATER_CLAMP) != 0U) && ((s32)ground_y < gArenaWork_0009)) {
        ground_y = (s16)gArenaWork_0009;
    }

    HudAnd_067(
        pos_x,
        (s16)(ground_y + arch->y_offset_58),
        pos_z,
        (s16)(s32)((f64)arch->preview_radius_0C * BH_WAVE_PREVIEW_RADIUS_SCALE),
        BH_WAVE_PREVIEW_ALPHA,
        BH_WAVE_PREVIEW_RED,
        BH_WAVE_PREVIEW_GREEN,
        BH_WAVE_PREVIEW_BLUE
    );
}

/* Renders spawn preview markers for every active member of a wave template around (pos_x, pos_z). */
void TerrainCollision_051(s16 pos_x, s16 pos_z, u8 wave_type) {
    void *templates_raw = &gBhConst_0211;
    const BhWaveTemplate *templates = templates_raw;
    const BhWaveTemplate *tmpl = &templates[wave_type];
    s32 i;

    for (i = 0; i < BH_WAVE_MAX_MEMBERS; i++) {
        const BhWaveSpawnMember *member = &tmpl->members[i];
        u8 actor_type = member->actor_type;

        if (actor_type == 0U) {
            break;
        }
        TerrainCollision_050((s16)(member->offset_x + pos_x), (s16)(member->offset_z + pos_z), actor_type);
    }
}

/* Trigger callback that dispatches a comms message using the trigger's target_id field. */
void TerrainCollision_052(void *trigger_ptr) {
    BhWaveTriggerEntry *trigger = trigger_ptr;

    Comms_Routine_017((s16)trigger->target_id);
}

/* Schedules a delayed timer trigger that invokes TerrainCollision_052 with msg_id. */
void TerrainCollision_053(s8 msg_id, s32 delay_ticks) {
    BhWaveTriggerEntry trigger = { 0 };
    BhWaveAddrConv cb_conv = { 0 };

    trigger.kind = BH_WAVE_TRIGGER_TIMER;
    trigger.timer_tick = (u32)(delay_ticks + gArenaWork_0023);
    trigger.target_id = (u8)msg_id;
    cb_conv.trigger_fn = TerrainCollision_052;
    trigger.callback_addr = (u32)cb_conv.addr;
    BhWave_SubmitTrigger(&trigger);
}

/* Trigger callback that resets the camera target via CameraAnd_061(-1). */
void TerrainCollision_054(s32 unused_arg) {
    (void)unused_arg;

    CameraAnd_061(BH_WAVE_CAMERA_RESET_ARG);
}

/* Schedules a delayed timer trigger that invokes TerrainCollision_054. */
void TerrainCollision_055(s32 delay_ticks) {
    BhWaveTriggerEntry trigger = { 0 };
    BhWaveAddrConv cb_conv = { 0 };

    trigger.kind = BH_WAVE_TRIGGER_TIMER;
    trigger.timer_tick = (u32)(delay_ticks + gArenaWork_0023);
    trigger.target_id = 0U;
    cb_conv.arg_fn = TerrainCollision_054;
    trigger.callback_addr = (u32)cb_conv.addr;
    BhWave_SubmitTrigger(&trigger);
}

/* Trigger callback that restores a positional proximity trigger and re-submits it. */
void TerrainCollision_056(void *trigger_ptr) {
    BhWaveTriggerEntry *trigger = trigger_ptr;

    trigger->kind = BH_WAVE_TRIGGER_PROXIMITY;
    trigger->callback_addr = 0U;
    BhWave_SubmitTrigger(trigger);
}

/* Schedules positional wave regeneration if the referenced wave's regen_delay_0E is nonzero. */
void TerrainCollision_057(u8 *trigger_bytes) {
    void *trigger_raw = trigger_bytes;
    BhWaveTriggerEntry *trigger = trigger_raw;
    void *waves_raw = &gArenaWork_0096;
    const BhWaveStateSlot *waves = waves_raw;
    u8 wave_idx = trigger->wave_idx;
    s32 regen_ticks = (s32)waves[wave_idx].regen_delay_0E * BH_WAVE_REGEN_TICKS_PER_UNIT;

    if (regen_ticks != 0) {
        BhWaveAddrConv cb_conv = { 0 };

        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("Create positional %d in %d seconds\n", (s32)wave_idx, regen_ticks / BH_WAVE_TICKS_PER_SECOND);
        trigger->kind = BH_WAVE_TRIGGER_TIMER;
        trigger->timer_tick = (u32)(regen_ticks + gArenaWork_0023);
        cb_conv.trigger_fn = TerrainCollision_056;
        trigger->callback_addr = (u32)cb_conv.addr;
        BhWave_SubmitTrigger(trigger);
        return;
    }

    osSyncPrintf("Do not regenerate %d\n", (s32)wave_idx);
}

/* Empty trigger/wave callback stub. */
void TerrainCollision_058(s32 unused_arg) {
    (void)unused_arg;
}

/* Empty trigger/wave callback stub. */
void TerrainCollision_059(s32 unused_arg) {
    (void)unused_arg;
}

/* Empty trigger/wave callback stub. */
void TerrainCollision_060(s32 unused_arg) {
    (void)unused_arg;
}
