/* Boss arrival sequences, multi-part boss spawning, post-defeat warp triggers, and wave trigger pruning. */
#include "game_api.h"
#include "world/terrain_collision_render.h"

STATIC_ASSERT(sizeof(BhBossActor) == 0x50, "BhBossActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBossLinkActor) == 0x50, "BhBossLinkActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBossPartDef) == 8, "BhBossPartDef must be 8 bytes");
STATIC_ASSERT(sizeof(BhBossDef) == 0x28, "BhBossDef must be 0x28 bytes");
STATIC_ASSERT(sizeof(BhBossTriggerEntry) == 0x10, "BhBossTriggerEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBossWaveSlot) == 0x14, "BhBossWaveSlot must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhBossEnemyDef) == 0x68, "BhBossEnemyDef must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhBossRingRadiusEntry) == 4, "BhBossRingRadiusEntry must be 4 bytes");

/* Resolves a 32-bit guest virtual address to a host pointer without plain pointer casts. */
static void *BhBoss_ResolveGuestPtr(u32 addr) {
    BhBossAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address integer. */
static u32 BhBoss_GetGuestAddr(void *ptr) {
    BhBossAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts an s32-argument trigger callback into a 32-bit guest address. */
static u32 BhBoss_ArgCbAddr(BhBossTriggerArgCbFn cb) {
    BhBossAddrConv conv = { 0 };

    conv.arg_cb = cb;
    return (u32)conv.addr;
}

/* Converts a void*-argument trigger callback into a 32-bit guest address. */
static u32 BhBoss_PtrCbAddr(BhBossTriggerPtrCbFn cb) {
    BhBossAddrConv conv = { 0 };

    conv.ptr_cb = cb;
    return (u32)conv.addr;
}

/* Returns the 32-bit guest address of the default wave callback TerrainCollision_078. */
static u32 BhBoss_GetDefaultTriggerAddr(void) {
    BhBossAddrConv conv = { 0 };

    conv.ptr_cb = TerrainCollision_078;
    return (u32)conv.addr;
}

/* Invokes AlienHarvesters_141 using its real (player_stats, mode) ABI. */
static void BhBoss_UnmountPlayer(void *player_stats, s32 mode) {
    BhBossAddrConv conv = { 0 };

    conv.void_fn = AlienHarvesters_141;
    conv.unmount_fn(player_stats, mode);
}

/* Returns the base pointer to the 0x50-byte actor slot table at gBhState_0007. */
static BhBossActor *BhBoss_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte trigger descriptor table at gArenaWork_0094. */
static BhBossTriggerEntry *BhBoss_GetTriggers(void) {
    void *raw = &gArenaWork_0094;

    return raw;
}

/* Returns the base pointer to the 0x14-byte level wave table at gArenaWork_0096. */
static const BhBossWaveSlot *BhBoss_GetWaves(void) {
    void *raw = &gArenaWork_0096;

    return raw;
}

/* Returns the base pointer to the 0x28-byte boss definition table at gBhConst_0213. */
static const BhBossDef *BhBoss_GetBossDefs(void) {
    void *raw = &gBhConst_0213;

    return raw;
}

/* Schedules a timed trigger event through TerrainCollision_044. */
static void BhBoss_ScheduleTrigger(BhBossTriggerEntry *trigger) {
    void *raw = trigger;
    s32 *words = raw;

    (void)TerrainCollision_044(words);
}

/* Disables player movement, spawns a shrinking teleport ring, and queues the warp fadeout trigger. */
void TerrainCollision_085(s32 trigger_arg) {
    BhBossTriggerEntry trigger = { 0 };
    const BhBossPlayerPos *player;
    void *player_words_raw;
    s16 *player_words;

    (void)trigger_arg;
    trigger.kind = BH_BOSS_TRIGGER_KIND_TIMER;
    trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_RING_FADEOUT);
    trigger.callback_addr = BhBoss_ArgCbAddr(TerrainCollision_082);

    BhBoss_UnmountPlayer(BhBoss_ResolveGuestPtr(gBhState_0214), 1);
    gArenaWork_0147 = 0;

    player = BhBoss_ResolveGuestPtr(gBhState_0019);
    HudAnd_067(
        player->pos_x,
        player->pos_y,
        player->pos_z,
        BH_BOSS_RING_RADIUS_WARP,
        BH_BOSS_RING_COLOR_R,
        BH_BOSS_RING_COLOR_G,
        BH_BOSS_RING_COLOR_B,
        BH_BOSS_RING_MODE_SHRINK
    );

    player_words_raw = BhBoss_ResolveGuestPtr(gBhState_0019);
    player_words = player_words_raw;
    AlienHarvesters_111(player_words, 0.0f);
    BhBoss_ScheduleTrigger(&trigger);
}

/* Spawns an expanding warp-in shockwave ring at the player and queues the ring stop callback. */
void TerrainCollision_086(s32 trigger_arg) {
    BhBossTriggerEntry trigger = { 0 };
    const BhBossPlayerPos *player = BhBoss_ResolveGuestPtr(gBhState_0019);

    (void)trigger_arg;
    trigger.kind = BH_BOSS_TRIGGER_KIND_TIMER;
    trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_RING_STOP);
    trigger.callback_addr = BhBoss_ArgCbAddr(TerrainCollision_083);

    HudAnd_067(
        player->pos_x,
        player->pos_y,
        player->pos_z,
        BH_BOSS_RING_RADIUS_WARP,
        BH_BOSS_RING_COLOR_R,
        BH_BOSS_RING_COLOR_G,
        BH_BOSS_RING_COLOR_B,
        BH_BOSS_RING_MODE_EXPAND
    );
    BhBoss_ScheduleTrigger(&trigger);
}

/* Plays the warp-out audio cue, enters warp-out state, and queues the player unmount ring sequence. */
void TerrainCollision_087(s32 trigger_arg) {
    BhBossTriggerEntry trigger = { 0 };

    (void)trigger_arg;
    Audio_Routine_025();
    gBhState_0068 = BH_BOSS_GAME_STATE_WARP_OUT;
    trigger.kind = BH_BOSS_TRIGGER_KIND_TIMER;
    trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_RING_START);
    trigger.callback_addr = BhBoss_ArgCbAddr(TerrainCollision_085);
    BhBoss_ScheduleTrigger(&trigger);
}

/* Plays the boss defeat fanfare, triggers screen fade, and queues warp-out on non-Comet eras. */
void TerrainCollision_088(s32 trigger_arg) {
    (void)trigger_arg;
    Audio_Routine_036();

    if ((gBhState_0210 & BH_BOSS_FLAG_SKIP_CUTSCENE) != 0U) {
        Render_Routine_048(BH_BOSS_RENDER_PARAM_SHORT, BH_BOSS_RENDER_MODE_ALT);
        return;
    }

    if (gBhState_0004 != BH_BOSS_ERA_COMET) {
        BhBossTriggerEntry trigger = { 0 };

        trigger.kind = BH_BOSS_TRIGGER_KIND_TIMER;
        trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_POST_SFX);
        trigger.callback_addr = BhBoss_ArgCbAddr(TerrainCollision_087);
        BhBoss_ScheduleTrigger(&trigger);
        Render_Routine_048(BH_BOSS_RENDER_PARAM_LONG, BH_BOSS_RENDER_MODE_DEFAULT);
        return;
    }

    Render_Routine_048(BH_BOSS_RENDER_PARAM_SHORT, BH_BOSS_RENDER_MODE_DEFAULT);
}

/* Schedules the boss defeat celebration timer after the boss root actor deactivates. */
void TerrainCollision_089(void *trigger_ptr) {
    BhBossTriggerEntry trigger = { 0 };

    (void)trigger_ptr;
    if (gBhState_0004 == BH_BOSS_ERA_COMET) {
        return;
    }

    trigger.kind = BH_BOSS_TRIGGER_KIND_TIMER;
    if (gBhState_0004 == BH_BOSS_ERA_GREECE) {
        trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_DEFEAT_ERA1);
    } else {
        trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_DEFEAT_OTHER);
    }
    trigger.callback_addr = BhBoss_ArgCbAddr(TerrainCollision_088);
    BhBoss_ScheduleTrigger(&trigger);
}

/* Records destruction of a boss component part and sets its destroyed-part bit on the parent boss. */
void TerrainCollision_090(void *trigger_ptr) {
    const BhBossTriggerEntry *trigger = trigger_ptr;
    BhBossActor *actors = BhBoss_GetActors();
    BhBossActor *boss = &actors[(u8)trigger->tile_z];

    gArenaWork_0046 += 1;
    boss->flags |= (1U << ((s32)trigger->tile_x + BH_BOSS_PART_FLAG_SHIFT));
}

/* Schedules the boss defeat sequence timer with the standard warp-start delay. */
void TerrainCollision_091(void) {
    BhBossTriggerEntry trigger = { 0 };

    trigger.kind = BH_BOSS_TRIGGER_KIND_TIMER;
    trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_WARP_START);
    trigger.callback_addr = BhBoss_ArgCbAddr(TerrainCollision_088);
    BhBoss_ScheduleTrigger(&trigger);
}

/* Clears all active triggers, records the target era stage ID, and dispatches the era transition op. */
void TerrainCollision_092(void *trigger_ptr) {
    const BhBossTriggerEntry *trigger = trigger_ptr;

    TerrainCollision_041();
    gArenaWork_0008 = (s16)trigger->target_id;
    BhEra_DispatchOp(BH_BOSS_ERA_SWITCH_OP, 0);
}

/* Spawns a multi-part era boss, registers component destruction triggers, and returns its actor slot. */
u8 TerrainCollision_093(u8 boss_idx, s16 pos_x, s16 pos_z) {
    const BhBossDef *boss_defs = BhBoss_GetBossDefs();
    const BhBossDef *boss_def = &boss_defs[boss_idx];
    BhBossActor *actors = BhBoss_GetActors();
    void *boss_slots_raw = &gGameData_0008;
    u32 *boss_slots = boss_slots_raw;
    u8 boss_slot;
    BhBossActor *boss;
    void *link_raw;
    BhBossLinkActor *link_actor;
    BhBossTriggerEntry trigger;
    s16 part_idx;

    if (gBhState_0004 != BH_BOSS_ERA_COMET) {
        s32 *shared_ram = BhBoss_ResolveGuestPtr(gBhState_0329);

        (void)Loader_LoadSharedAssets(BH_BOSS_ASSET_BANK_SHARED, shared_ram);
    }

    boss_slot = WorldGrid_016(boss_def->parts[0].type_id);
    if (boss_slot == BH_BOSS_SLOT_INVALID) {
        return BH_BOSS_SLOT_INVALID;
    }

    boss = &actors[boss_slot];
    boss->pos_x = pos_x;
    boss->pos_z = pos_z;
    boss->terrain_type_1B = (u8)TerrainCollision_106(pos_x, pos_z);
    boss->timer_2C = 0;

    if (gBhState_0004 == BH_BOSS_ERA_COMET) {
        boss->move_yaw = 0;
        boss->yaw = boss->move_yaw;
    } else {
        boss->move_yaw = BH_BOSS_YAW_DEFAULT;
        boss->yaw = boss->move_yaw;
    }

    link_raw = &actors[boss->partner_idx];
    link_actor = link_raw;
    link_actor->spawn_x_24 = pos_x;
    link_actor->spawn_z_26 = pos_z;

    gGameData_0012 = (s32)BhBoss_GetGuestAddr(boss);
    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("Add boss %d, %d\n", (s32)boss_slot, (s32)boss->partner_idx);
    boss_slots[0] = BhBoss_GetGuestAddr(boss);

    for (part_idx = 1; part_idx < BH_BOSS_PART_COUNT; part_idx++) {
        const BhBossPartDef *part_def = &boss_def->parts[part_idx];
        u8 part_type = part_def->type_id;
        u8 comp_slot;

        if (part_type == 0U) {
            break;
        }

        comp_slot = WorldGrid_016(part_type);
        if (comp_slot == BH_BOSS_SLOT_INVALID) {
            boss->flags |= (1U << (part_idx + BH_BOSS_PART_FLAG_SHIFT));
        } else {
            BhBossActor *comp = &actors[comp_slot];

            comp->pos_x = (s16)(part_def->offset_x + pos_x);
            comp->pos_z = (s16)(pos_z - part_def->offset_z);
            comp->partner_idx = boss_slot;
            comp->terrain_type_1B = boss->terrain_type_1B;

            trigger = (BhBossTriggerEntry){ 0 };
            trigger.kind = BH_BOSS_TRIGGER_KIND_DEACT;
            trigger.tile_x = (s8)part_idx;
            trigger.tile_z = (s8)boss_slot;
            trigger.target_id = comp_slot;
            trigger.callback_addr = BhBoss_PtrCbAddr(TerrainCollision_090);
            BhBoss_ScheduleTrigger(&trigger);

            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("Add boss component %d\n", (s32)comp_slot);
            link_actor->links[part_idx - 1] = comp_slot;
            boss_slots[part_idx] = BhBoss_GetGuestAddr(comp);
        }
    }

    trigger = (BhBossTriggerEntry){ 0 };
    trigger.kind = BH_BOSS_TRIGGER_KIND_DEACT;
    trigger.target_id = boss_slot;
    trigger.callback_addr = BhBoss_PtrCbAddr(TerrainCollision_089);
    BhBoss_ScheduleTrigger(&trigger);

    gGameData_0011 = 0;
    gArenaWork_0046 = 0;
    gArenaWork_0147 = 1;
    return boss_slot;
}

/* Trigger callback wrapper that converts coarse trigger tile coordinates into a boss spawn center. */
void TerrainCollision_094(void *trigger_ptr) {
    const BhBossTriggerEntry *trigger = trigger_ptr;
    s16 spawn_x = (s16)(((s32)trigger->tile_x << BH_BOSS_TILE_SHIFT) + BH_BOSS_TILE_CENTER_BIAS);
    s16 spawn_z = (s16)(((s32)trigger->tile_z << BH_BOSS_TILE_SHIFT) + BH_BOSS_TILE_CENTER_BIAS);

    (void)TerrainCollision_093(trigger->target_id, spawn_x, spawn_z);
}

/* Emits a boss arrival shockwave ring at the spawn location and schedules the boss spawn trigger. */
void TerrainCollision_095(s16 pos_x, s16 pos_z) {
    const BhBossDef *boss_defs = BhBoss_GetBossDefs();
    void *enemy_defs_raw = &gArenaWork_0015;
    const BhBossEnemyDef *enemy_defs = enemy_defs_raw;
    void *ring_radii_raw = &gGameData_0159;
    const BhBossRingRadiusEntry *ring_radii = ring_radii_raw;
    u8 boss_idx = (u8)((gBhState_0004 - 1) & 0xFF);
    u8 boss_type = boss_defs[boss_idx].parts[0].type_id;
    s32 ground_y = PlayerControl_012(pos_x, pos_z) >> BH_BOSS_TILE_SHIFT;
    s16 ring_y = (s16)(enemy_defs[boss_type].height_offset + ground_y);
    BhBossTriggerEntry trigger = { 0 };

    HudAnd_067(
        pos_x,
        ring_y,
        pos_z,
        ring_radii[gBhState_0004].radius,
        BH_BOSS_RING_COLOR_R,
        BH_BOSS_RING_COLOR_G,
        BH_BOSS_RING_COLOR_B,
        BH_BOSS_RING_MODE_EXPAND
    );
    PlayerControl_048();

    trigger.kind = BH_BOSS_TRIGGER_KIND_TIMER;
    trigger.tile_x = (s8)(pos_x >> BH_BOSS_TILE_SHIFT);
    trigger.tile_z = (s8)(pos_z >> BH_BOSS_TILE_SHIFT);
    trigger.timer_tick = (u32)(gArenaWork_0023 + BH_BOSS_DELAY_SPAWN);
    trigger.target_id = boss_idx;
    trigger.callback_addr = BhBoss_PtrCbAddr(TerrainCollision_094);
    BhBoss_ScheduleTrigger(&trigger);
}

/* Clears default-callback wave triggers of kind 0x1F whose wave area ID is below min_area_id. */
void TerrainCollision_096(s32 min_area_id) {
    s32 count = gArenaWork_0095;
    BhBossTriggerEntry *triggers = BhBoss_GetTriggers();
    const BhBossWaveSlot *waves = BhBoss_GetWaves();
    void *wave_flags_raw = &gBhState_0171;
    u8 *wave_flags = wave_flags_raw;
    u32 default_cb = BhBoss_GetDefaultTriggerAddr();
    s32 idx;

    if (count <= 0) {
        return;
    }

    for (idx = count - 1; idx >= 0; idx--) {
        BhBossTriggerEntry *trigger = &triggers[idx];
        u32 callback_addr = trigger->callback_addr;

        if ((callback_addr == default_cb) || (callback_addr == 0U)) {
            u8 wave_idx = trigger->wave_idx;
            const BhBossWaveSlot *wave = &waves[wave_idx];

            if ((wave->wave_kind_00 == BH_BOSS_WAVE_TYPE_PRUNE) &&
                ((s32)wave->area_id_12 < min_area_id)) {
                trigger->kind = BH_BOSS_TRIGGER_KIND_NONE;
                wave_flags[wave_idx] = 0U;
            }
        }
    }
}
