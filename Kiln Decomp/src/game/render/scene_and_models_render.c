/* Boss tracking, multi-part damage polling, obstacle teleportation, and boss death collapse effects. */
#include "game_api.h"
#include "render/scene_and_models_render.h"

STATIC_ASSERT(sizeof(BhSceneRenderActorSlot) == 0x50, "BhSceneRenderActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSceneRenderParentSlot) == 0x50, "BhSceneRenderParentSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSceneRenderMaxHealthEntry) == 0x68, "BhSceneRenderMaxHealthEntry must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhSceneRenderTurnRateEntry) == 0x68, "BhSceneRenderTurnRateEntry must be 0x68 bytes");
STATIC_ASSERT(offsetof(BhSceneRenderTerrainEvent, trigger_tick) == 0x04, "trigger_tick must be at 0x04");
STATIC_ASSERT(offsetof(BhSceneRenderTerrainEvent, actor_index) == 0x08, "actor_index must be at 0x08");
STATIC_ASSERT(sizeof(BhSceneRenderRingEntry) == 4, "BhSceneRenderRingEntry must be 4 bytes");
STATIC_ASSERT(offsetof(BhSceneRenderArenaWork, boss_blast_radius_B04) == 0xB04, "boss_blast_radius_B04 must be at 0xB04");
STATIC_ASSERT(offsetof(BhSceneRenderArenaWork, boss_bbox_x_B2C) == 0xB2C, "boss_bbox_x_B2C must be at 0xB2C");
STATIC_ASSERT(offsetof(BhSceneRenderArenaWork, boss_bbox_z_B2E) == 0xB2E, "boss_bbox_z_B2E must be at 0xB2E");
STATIC_ASSERT(offsetof(BhSceneRenderArenaWork, boss_bbox_y_B30) == 0xB30, "boss_bbox_y_B30 must be at 0xB30");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *SceneRender_AddrToPtr(u32 addr) {
    BhSceneRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte actor slot table at gBhState_0007. */
static BhSceneRenderActorSlot *SceneRender_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the parent controller view for a given actor's parent slot index. */
static BhSceneRenderParentSlot *SceneRender_GetParentSlot(BhSceneRenderActorSlot *actors, u8 parent_idx) {
    void *raw = &actors[parent_idx];

    return raw;
}

/* Steers an actor's heading yaw toward the active player, clamped by its archetype turn rate. */
void SceneAnd_085(s32 actor_arg) {
    BhSceneRenderActorSlot *actors = SceneRender_GetActors();
    BhSceneRenderActorSlot *actor = &actors[(u32)actor_arg & BH_SCENE_RND_ACTOR_MASK];
    void *player_raw = SceneRender_AddrToPtr(gBhState_0019);
    const BhSceneRenderEntityPos *player = player_raw;
    void *rates_raw = &gArenaWork_0014;
    const BhSceneRenderTurnRateEntry *turn_rates = rates_raw;
    s16 turn_rate = turn_rates[actor->type_id].turn_rate;
    s16 dx = (s16)(player->pos_x - actor->pos_x);
    s16 dz = (s16)(player->pos_z - actor->pos_z);
    s16 cur_yaw = actor->heading_yaw;
    s16 delta = (s16)(Core_Routine_035((f32)dx, (f32)dz) - cur_yaw);

    if (-turn_rate >= delta) {
        actor->heading_yaw = (s16)(cur_yaw - turn_rate);
        return;
    }
    if (turn_rate < delta) {
        actor->heading_yaw = (s16)(cur_yaw + turn_rate);
    }
}

/* Periodically polls cumulative damage across an actor and its linked sub-actors against a health ratio. */
s32 SceneAnd_086(s32 actor_arg, s32 part_count, f32 damage_ratio) {
    BhSceneRenderActorSlot *actors = SceneRender_GetActors();
    BhSceneRenderActorSlot *actor = &actors[(u32)actor_arg & BH_SCENE_RND_ACTOR_MASK];
    const BhSceneRenderParentSlot *parent = SceneRender_GetParentSlot(actors, actor->parent_idx);
    void *hist_raw = &gGameData_0156;
    s32 *prev_health = hist_raw;
    void *hp_raw = &gArenaWork_0012;
    const BhSceneRenderMaxHealthEntry *max_healths = hp_raw;
    s16 cur_health;
    s32 damage_sum;
    s32 idx;
    u16 max_health;

    if ((gBhState_0017 % BH_SCENE_RND_DAMAGE_POLL_PERIOD) != 0U) {
        return 0;
    }

    cur_health = actor->health_1C;
    damage_sum = prev_health[0] - cur_health;
    for (idx = 1; idx < part_count; idx++) {
        u8 sub_idx = parent->linked_actors[idx - 1];

        if (sub_idx != BH_SCENE_RND_ACTOR_INVALID) {
            damage_sum += prev_health[idx] - actors[sub_idx].health_1C;
        }
    }

    prev_health[0] = (s32)cur_health;
    for (idx = 1; idx < part_count; idx++) {
        u8 sub_idx = parent->linked_actors[idx - 1];

        if (sub_idx != BH_SCENE_RND_ACTOR_INVALID) {
            prev_health[idx] = (s32)actors[sub_idx].health_1C;
        }
    }

    max_health = max_healths[actor->type_id].max_health;
    if (((f32)max_health * damage_ratio) < (f32)damage_sum) {
        return 1;
    }
    return 0;
}

/* Deferred terrain callback that clears warp-lock and pending-warp flags after a teleport finishes. */
void SceneAnd_087(void *event_ptr) {
    BhSceneRenderActorSlot *actors = SceneRender_GetActors();
    void *event_raw = event_ptr;
    const BhSceneRenderTerrainEvent *event = event_raw;
    BhSceneRenderActorSlot *actor = &actors[event->actor_index];
    BhSceneRenderParentSlot *parent = SceneRender_GetParentSlot(actors, actor->parent_idx);

    parent->flags_20 &= ~BH_SCENE_RND_FLAG_WARP_LOCKED;
    actor->flags_20 &= ~BH_SCENE_RND_FLAG_WARP_PENDING;
}

/* Deferred terrain callback that moves an actor to its target grid cell and schedules flag cleanup. */
void SceneAnd_088(u8 *event_bytes) {
    BhSceneRenderActorSlot *actors = SceneRender_GetActors();
    void *event_raw = event_bytes;
    BhSceneRenderTerrainEvent *event = event_raw;
    s32 *event_words = event_raw;
    BhSceneRenderActorSlot *actor = &actors[event->actor_index];
    s16 spawn_x = (s16)((event->grid_x << 8) + BH_SCENE_RND_CELL_CENTER_OFFSET);
    s16 spawn_z = (s16)((event->grid_z << 8) + BH_SCENE_RND_CELL_CENTER_OFFSET);
    u32 flags = actor->flags_20 | BH_SCENE_RND_FLAG_TELEPORTED;
    void *player_raw;
    const BhSceneRenderEntityPos *player;
    s16 dx;
    s16 dz;

    actor->pos_x = spawn_x;
    actor->pos_z = spawn_z;
    actor->pos_y = (s16)(actor->pos_y + BH_SCENE_RND_TELEPORT_Y_OFFSET);
    actor->flags_20 = flags;

    if ((flags & BH_SCENE_RND_FLAG_WALKER_SYNC) != 0U) {
        AlienHarvesters_050((s8)(flags & BH_SCENE_RND_WALKER_ID_MASK), spawn_x, spawn_z);
    }

    event->trigger_tick += BH_SCENE_RND_WARP_DELAY_POST;
    event->callback = SceneAnd_087;
    (void)TerrainCollision_044(event_words);

    player_raw = SceneRender_AddrToPtr(gBhState_0019);
    player = player_raw;
    dx = (s16)(player->pos_x - actor->pos_x);
    dz = (s16)(player->pos_z - actor->pos_z);
    actor->move_yaw = Core_Routine_035((f32)dx, (f32)dz);
}

/* Teleports an actor near its parent anchor when terrain ahead rises sharply above its current ground. */
s32 SceneAnd_089(u8 actor_idx) {
    BhSceneRenderActorSlot *actors = SceneRender_GetActors();
    BhSceneRenderActorSlot *actor = &actors[actor_idx];
    BhSceneRenderParentSlot *parent = SceneRender_GetParentSlot(actors, actor->parent_idx);
    s32 target_x;
    s32 target_z;
    s32 abs_dx;
    s32 abs_dz;
    u16 probe_angle;
    s32 probe_dx;
    s32 probe_dz;
    s32 probe_height;
    s32 curr_height;

    if ((parent->flags_20 & BH_SCENE_RND_FLAG_WARP_LOCKED) != 0U) {
        return 0;
    }

    target_x = ((Core_Routine_037() % BH_SCENE_RND_WARP_SPREAD_MOD) + parent->anchor_x_24) -
               BH_SCENE_RND_WARP_SPREAD_BIAS;
    target_z = ((Core_Routine_037() % BH_SCENE_RND_WARP_SPREAD_MOD) + parent->anchor_z_26) -
               BH_SCENE_RND_WARP_SPREAD_BIAS;

    abs_dx = actor->pos_x - target_x;
    if (abs_dx < 0) {
        abs_dx = -abs_dx;
    }
    abs_dz = actor->pos_z - target_z;
    if (abs_dz < 0) {
        abs_dz = -abs_dz;
    }
    (void)sqrtf((f32)((abs_dx * abs_dx) + (abs_dz * abs_dz)));

    if (actor->speed_fixed >= 0) {
        probe_angle = (u16)(actor->heading_yaw - BH_SCENE_RND_QUARTER_TURN);
    } else {
        probe_angle = (u16)(actor->heading_yaw + BH_SCENE_RND_QUARTER_TURN);
    }

    probe_dx = (s32)(((f64)(f32)sins(probe_angle) / BH_SCENE_RND_TRIG_SCALE) * BH_SCENE_RND_PROBE_STEP_DIST);
    probe_dz = (s32)(((f64)(f32)coss(probe_angle) / BH_SCENE_RND_TRIG_SCALE) * -BH_SCENE_RND_PROBE_STEP_DIST);

    probe_height = PlayerControl_012((s16)(actor->pos_x - probe_dx), (s16)(actor->pos_z - probe_dz)) >> 8;
    curr_height = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;

    if ((curr_height + BH_SCENE_RND_CLIFF_HEIGHT_DELTA) < probe_height) {
        BhSceneRenderTerrainEvent event = { 0 };
        void *event_raw = &event;
        s32 *event_words = event_raw;
        BhSceneRenderCallbackBridge cb_bridge;
        void *rings_raw = &gGameData_0155;
        const BhSceneRenderRingEntry *ring_radii = rings_raw;
        s16 ring_radius = ring_radii[gBhState_0004].radius;
        s16 target_y;

        parent->flags_20 |= BH_SCENE_RND_FLAG_WARP_LOCKED;
        actor->speed_fixed = 0;
        actor->flags_20 |= BH_SCENE_RND_FLAG_WARP_PENDING;

        cb_bridge.u8_cb = SceneAnd_088;
        event.kind = BH_SCENE_RND_EVENT_KIND_WARP;
        event.grid_x = (s8)(target_x >> 8);
        event.grid_z = (s8)(target_z >> 8);
        event.trigger_tick = (u32)(gArenaWork_0023 + BH_SCENE_RND_WARP_DELAY_PRE);
        event.actor_index = actor_idx;
        event.callback = cb_bridge.void_cb;
        (void)TerrainCollision_044(event_words);

        HudAnd_067(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            ring_radius,
            BH_SCENE_RND_RING_COLOR_R,
            BH_SCENE_RND_RING_COLOR_G,
            BH_SCENE_RND_RING_COLOR_B,
            BH_SCENE_RND_RING_KIND_DEPART
        );

        target_y = (s16)(PlayerControl_012((s16)target_x, (s16)target_z) >> (gArenaWork_0076 + 8));
        HudAnd_067(
            (s16)target_x,
            target_y,
            (s16)target_z,
            ring_radii[gBhState_0004].radius,
            BH_SCENE_RND_RING_COLOR_R,
            BH_SCENE_RND_RING_COLOR_G,
            BH_SCENE_RND_RING_COLOR_B,
            BH_SCENE_RND_RING_KIND_ARRIVE
        );
        return 1;
    }

    return 0;
}

/* Drives boss collapse lightning arcs, debris bursts, shockwave rings, and camera shake by phase timer. */
void SceneAnd_090(s32 actor_arg) {
    u8 actor_idx = (u8)((u32)actor_arg & BH_SCENE_RND_ACTOR_MASK);
    BhSceneRenderActorSlot *actors = SceneRender_GetActors();
    BhSceneRenderActorSlot *actor;
    void *arena_raw = &gArenaWork_0010;
    const BhSceneRenderArenaWork *arena = arena_raw;
    s16 phase_timer;
    s32 spawn_burst = 0;

    gBhConst_0006 = 1;
    CameraAnd_070(actor_idx, BH_SCENE_RND_CAMERA_FOCUS_KIND, BH_SCENE_RND_CAMERA_FOCUS_DIST);

    actor = &actors[actor_idx];
    phase_timer = actor->phase_timer_2C;

    if (phase_timer >= BH_SCENE_RND_DEATH_PHASE_END) {
        u8 bolt_count;
        u8 seg_count;
        s16 arc_amp;
        u16 osc_angle = (u16)(gBhState_0017 * BH_SCENE_RND_ROLL_WOBBLE_FREQ);
        u16 bolt_angle = 0U;
        s16 bolt_idx;

        if (phase_timer >= BH_SCENE_RND_DEATH_PHASE_HIGH) {
            bolt_count = BH_SCENE_RND_BOLT_SINGLE;
            seg_count = 6U;
            arc_amp = (s16)((phase_timer * BH_SCENE_RND_ARC_AMP_SLOPE) + BH_SCENE_RND_ARC_AMP_BIAS);
            actor->roll_0A = (s16)(s32)(((f64)(f32)coss(osc_angle) / BH_SCENE_RND_TRIG_SCALE) *
                                        BH_SCENE_RND_ROLL_AMP_HIGH);
            if ((Core_Routine_037() % 4) == 0) {
                spawn_burst = 1;
            }
        } else if (phase_timer >= BH_SCENE_RND_DEATH_PHASE_MID) {
            bolt_count = BH_SCENE_RND_BOLT_DUAL;
            seg_count = 4U;
            arc_amp = (s16)((phase_timer * BH_SCENE_RND_ARC_AMP_SLOPE) + BH_SCENE_RND_ARC_AMP_BIAS);
            actor->roll_0A = (s16)(s32)(((f64)(f32)coss(osc_angle) / BH_SCENE_RND_TRIG_SCALE) *
                                        BH_SCENE_RND_ROLL_AMP_MID);
            if ((Core_Routine_037() % 2) == 0) {
                spawn_burst = 1;
            }
        } else {
            bolt_count = BH_SCENE_RND_BOLT_QUAD;
            seg_count = 3U;
            arc_amp = BH_SCENE_RND_ARC_AMP_FIXED;
            spawn_burst = 1;
            actor->roll_0A = (s16)(s32)(((f64)(f32)coss(osc_angle) / BH_SCENE_RND_TRIG_SCALE) *
                                        BH_SCENE_RND_ROLL_AMP_LOW);
        }

        if (spawn_burst != 0) {
            s16 span_x = (s16)(arena->boss_bbox_x_B2C - BH_SCENE_RND_BBOX_MARGIN);
            s16 span_z = (s16)(arena->boss_bbox_z_B2E - BH_SCENE_RND_BBOX_MARGIN);
            s16 span_y = (s16)(arena->boss_bbox_y_B30 - BH_SCENE_RND_BBOX_MARGIN);
            s32 half_x = span_x >> 1;
            s32 half_y = span_y >> 1;
            s32 half_z = span_z >> 1;
            s32 rand_x = (s32)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
            s32 rand_y = (s32)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
            s32 rand_z = (s32)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
            u8 fx_id = DestructiblesAnd_015(
                (s16)(((rand_x % span_x) + actor->pos_x) - half_x),
                (s16)(((rand_y % span_y) + actor->pos_y) - half_y),
                (s16)(((rand_z % span_z) + actor->pos_z) - half_z),
                BH_SCENE_RND_PARTICLE_KIND,
                (u16)((Core_Routine_037() % BH_SCENE_RND_PARTICLE_DUR_MOD) + BH_SCENE_RND_PARTICLE_DUR_BASE)
            );
            f32 pitch;

            DestructiblesAnd_019(fx_id, 0xFFU);
            DestructiblesAnd_022((s32)fx_id, 1);

            pitch = (f32)((f64)((f32)(Core_Routine_037() % BH_SCENE_RND_SFX_PITCH_MOD) /
                                BH_SCENE_RND_SFX_PITCH_DIV) +
                          BH_SCENE_RND_SFX_PITCH_BASE);
            WaveAnd_058(NULL, BH_SCENE_RND_SFX_LIGHTNING, actor->pos_x, actor->pos_y, actor->pos_z, pitch);

            rand_x = (s32)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
            rand_y = (s32)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
            rand_z = (s32)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
            DestructiblesAnd_037(
                (s16)(((rand_x % span_x) + actor->pos_x) - half_x),
                (s16)(((rand_y % span_y) + actor->pos_y) - half_y),
                (s16)(((rand_z % span_z) + actor->pos_z) - half_z),
                (u16)((Core_Routine_037() % BH_SCENE_RND_DEBRIS_DUR_MOD) + BH_SCENE_RND_DEBRIS_DUR_BASE),
                0U
            );
            DestructiblesAnd_067(BH_SCENE_RND_SHAKE_LIGHT);
        }

        for (bolt_idx = 0; bolt_idx < (s16)bolt_count; bolt_idx++) {
            s16 prev_x = actor->pos_x;
            s32 prev_y = actor->pos_y + BH_SCENE_RND_ARC_Y_OFFSET;
            s16 prev_z = actor->pos_z;
            s16 seg_len = (s16)((s16)((Core_Routine_037() % BH_SCENE_RND_ARC_LEN_MOD) + BH_SCENE_RND_ARC_LEN_BASE) /
                                (s32)seg_count);
            s16 seg_idx;

            switch ((s32)bolt_count) {
            case BH_SCENE_RND_BOLT_SINGLE:
                bolt_angle = (u16)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
                break;
            case BH_SCENE_RND_BOLT_DUAL:
                bolt_angle = (u16)(actor->heading_yaw +
                                   (bolt_idx * (s16)(BH_SCENE_RND_FULL_TURN / BH_SCENE_RND_BOLT_DUAL)) +
                                   ((gBhState_0017 * BH_SCENE_RND_ARC_DUAL_SPIN) & BH_SCENE_RND_U16_MASK) +
                                   BH_SCENE_RND_QUARTER_TURN);
                break;
            case BH_SCENE_RND_BOLT_QUAD:
                bolt_angle = (u16)(actor->heading_yaw +
                                   (bolt_idx * (s16)(BH_SCENE_RND_FULL_TURN / BH_SCENE_RND_BOLT_QUAD)) +
                                   ((gBhState_0017 * BH_SCENE_RND_ARC_QUAD_SPIN) & BH_SCENE_RND_U16_MASK) +
                                   BH_SCENE_RND_QUARTER_TURN);
                break;
            default:
                break;
            }

            for (seg_idx = 1; seg_idx < ((s32)seg_count + 1); seg_idx++) {
                s16 base_x = actor->pos_x;
                s16 base_z = actor->pos_z;
                s32 ground_y = PlayerControl_012(base_x, base_z) >> 8;
                s32 next_x = (s32)((f64)base_x +
                                   (((f64)(f32)sins(bolt_angle) / BH_SCENE_RND_TRIG_SCALE) *
                                    (f64)seg_len * (f64)seg_idx));
                s32 next_z = (s32)((f64)base_z +
                                   (-((f64)(f32)coss(bolt_angle) / BH_SCENE_RND_TRIG_SCALE) *
                                    (f64)seg_len * (f64)seg_idx));
                s32 next_y = (s32)((f64)ground_y +
                                   (((f64)(f32)sins((u16)(seg_idx * (s16)(BH_SCENE_RND_HALF_TURN / (s32)seg_count))) /
                                     BH_SCENE_RND_TRIG_SCALE) *
                                    (f64)arc_amp));

                (void)HudAnd_078(
                    (s16)next_x,
                    (s16)next_y,
                    (s16)next_z,
                    prev_x,
                    (s16)prev_y,
                    prev_z,
                    1
                );
                prev_x = (s16)next_x;
                prev_y = next_y;
                prev_z = (s16)next_z;
            }
        }
    } else {
        if (phase_timer == BH_SCENE_RND_DEATH_PHASE_RING) {
            u16 ring_scale = (u16)(u32)((f64)(s16)arena->boss_blast_radius_B04 * BH_SCENE_RND_RING_SCALE_MULT);

            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, arena->boss_blast_radius_B04, 0U);
            DestructiblesAnd_067(BH_SCENE_RND_SHAKE_HEAVY);
            (void)HudAnd_001(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                ring_scale,
                BH_SCENE_RND_RING_YAW,
                BH_SCENE_RND_RING_ALPHA,
                BH_SCENE_RND_RING_LIFE,
                0U
            );
            phase_timer = actor->phase_timer_2C;
        }

        if ((phase_timer >= BH_SCENE_RND_DEATH_SWEEP_MIN) && (phase_timer < BH_SCENE_RND_DEATH_SWEEP_MAX)) {
            u16 sweep_angle = (u16)((phase_timer - BH_SCENE_RND_DEATH_PHASE_RING) * BH_SCENE_RND_SWEEP_ANGLE_STEP);
            s16 pair_idx;

            for (pair_idx = 0; pair_idx < 2; pair_idx++) {
                s16 origin_x = actor->pos_x;
                s16 origin_z = actor->pos_z;
                s32 radius_factor = actor->phase_timer_2C - BH_SCENE_RND_DEATH_PHASE_RING;
                s32 debris_x;
                s32 debris_z;

                (void)PlayerControl_012(origin_x, origin_z);
                debris_x = (s32)((f64)origin_x +
                                 (((f64)(f32)sins(sweep_angle) / BH_SCENE_RND_TRIG_SCALE) *
                                  (f64)radius_factor * BH_SCENE_RND_SWEEP_RADIUS_STEP));
                debris_z = (s32)((f64)origin_z +
                                 (-((f64)(f32)coss(sweep_angle) / BH_SCENE_RND_TRIG_SCALE) *
                                  (f64)(actor->phase_timer_2C - BH_SCENE_RND_DEATH_PHASE_RING) *
                                  BH_SCENE_RND_SWEEP_RADIUS_STEP));
                WaveAnd_058(
                    NULL,
                    BH_SCENE_RND_SFX_LIGHTNING,
                    actor->pos_x,
                    actor->pos_y,
                    actor->pos_z,
                    BH_SCENE_RND_SFX_PITCH_SWEEP
                );
                DestructiblesAnd_037(
                    (s16)debris_x,
                    (s16)(PlayerControl_012((s16)debris_x, (s16)debris_z) >> 8),
                    (s16)debris_z,
                    BH_SCENE_RND_SWEEP_DEBRIS_DUR,
                    0U
                );
                sweep_angle = (u16)(sweep_angle + BH_SCENE_RND_SWEEP_PAIR_OFFSET);
            }
            phase_timer = actor->phase_timer_2C;
        }

        if ((phase_timer < BH_SCENE_RND_DEATH_BURST_MAX) &&
            (((phase_timer % BH_SCENE_RND_DEATH_BURST_MOD) == 0) ||
             (phase_timer == BH_SCENE_RND_EXPLOSION_FINAL))) {
            s16 burst_x = (s16)(((Core_Routine_037() % BH_SCENE_RND_BURST_POS_MOD) + actor->pos_x) -
                                BH_SCENE_RND_BURST_POS_BIAS);
            s16 burst_y = actor->pos_y;
            s16 burst_z = (s16)(((Core_Routine_037() % BH_SCENE_RND_BURST_POS_MOD) + actor->pos_z) -
                                BH_SCENE_RND_BURST_POS_BIAS);
            s32 arc_rand_x = (s32)(Core_Routine_037() & BH_SCENE_RND_U16_MASK);
            s16 arc_end_x = (s16)(((arc_rand_x % BH_SCENE_RND_BURST_ARC_MOD) + burst_x) -
                                  BH_SCENE_RND_BURST_ARC_BIAS);
            s16 arc_end_z = (s16)(((Core_Routine_037() % BH_SCENE_RND_BURST_ARC_MOD) + burst_z) -
                                  BH_SCENE_RND_BURST_ARC_BIAS);

            (void)HudAnd_078(
                burst_x,
                burst_y,
                burst_z,
                arc_end_x,
                BH_SCENE_RND_BURST_ARC_TOP_Y,
                arc_end_z,
                5
            );

            if (actor->phase_timer_2C == BH_SCENE_RND_EXPLOSION_FINAL) {
                DestructiblesAnd_035(
                    burst_x,
                    burst_y,
                    burst_z,
                    (u16)((s16)arena->boss_blast_radius_B04 * 2),
                    BH_SCENE_RND_EXPLOSION_KIND
                );
                PlayerControl_017(burst_x, burst_z, 1, 2);
                PlayerControl_050();
            } else {
                DestructiblesAnd_035(
                    burst_x,
                    burst_y,
                    burst_z,
                    arena->boss_blast_radius_B04,
                    BH_SCENE_RND_EXPLOSION_KIND
                );
            }
            DestructiblesAnd_067(BH_SCENE_RND_SHAKE_HEAVY);
        }

        if (actor->roll_0A < BH_SCENE_RND_ROLL_MAX) {
            actor->roll_0A = (s16)(actor->roll_0A + BH_SCENE_RND_ROLL_STEP);
        }
    }
}
