/* Articulated boss part attachment, beam burst rendering, wing smoke, and turret detachment routines for the Comet era. */
#include "game_api.h"
#include "eras/era_comet_tables.h"

STATIC_ASSERT(sizeof(EraCometTablesBhCometActor) == 0x50, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometTablesBhCometLinkedActor) == 0x50, "BhCometLinkedActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometTablesBhCometPartNode) == 0x10, "BhCometPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraCometTablesBhCometActorType) == 0x68, "BhCometActorType must be 0x68 bytes");
STATIC_ASSERT(offsetof(BhCometCamView, slot_3C) == 0x3C, "BhCometCamView.slot_3C must be at 0x3C");

/* Returns the typed actor table at gBhState_0007 without pointer casts. */
static EraCometTablesBhCometActor *BhComet_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the grandparent linked-actor table view at gBhState_0007 without pointer casts. */
static EraCometTablesBhCometLinkedActor *BhComet_GetLinkedActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table at gArenaWork_0002 without pointer casts. */
static EraCometTablesBhCometPartNode *BhComet_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table at gArenaWork_0010 without pointer casts. */
static EraCometTablesBhCometActorType *BhComet_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Converts a 32-bit guest address into a host void pointer without pointer casts. */
static void *BhComet_AddrToPtr(u32 addr) {
    BhCometAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without pointer casts. */
static u32 BhComet_PtrToAddr(void *ptr) {
    BhCometAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook. */
static void BhComet_RegisterOverlayTask(BhCometOverlayTaskFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhCometRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Walks a part's child link and sibling chain to select a sub-part index. */
static s8 BhComet_WalkChildSiblings(s8 base_part, s32 sibling_hops) {
    const EraCometTablesBhCometPartNode *parts = BhComet_GetParts();
    s8 part = parts[base_part].child_idx;
    s32 step;

    for (step = 0; step < sibling_hops; step++) {
        part = parts[part].sibling_idx;
    }
    return part;
}

/* Computes a sub-part relative offset and applies articulated transform via Comet_Task_105. */
static s16 BhComet_ApplyArticulatedOffset(u8 actor_idx, const u32 *offset_src, s32 sibling_hops) {
    const EraCometTablesBhCometActor *actors = BhComet_GetActors();
    const void *src_raw = offset_src;
    const Vec3s *src_vec = src_raw;
    Vec3s offset = *src_vec;
    s8 base_part = Comet_Task_075(actors[actor_idx].parent_idx);
    s8 target_part = BhComet_WalkChildSiblings(base_part, sibling_hops);

    Comet_Task_105(actor_idx, base_part, (s16)target_part, &offset.x);
    return (s16)target_part;
}

/* Spawns an explosion effect at the actor's world position using its archetype radius. */
static void BhComet_SpawnActorExplosion(const EraCometTablesBhCometActor *actor) {
    const EraCometTablesBhCometActorType *actor_types = BhComet_GetActorTypes();

    DestructiblesAnd_034(
        actor->pos_x,
        actor->pos_y,
        actor->pos_z,
        actor_types[actor->type_id].explosion_scale,
        BH_COMET_EXPLOSION_KIND,
        NULL
    );
}

/* Updates a rising beam burst counter, sets completion flags, and submits the segmented display matrix. */
static void BhComet_UpdateBeamBurst(EraCometTablesBhCometActor *actor, s32 *counter, u8 *segment_base) {
    void *mtx_raw;

    if (*counter < BH_COMET_BEAM_COUNTER_LIMIT) {
        HudAnd_012(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)(*counter + BH_COMET_BEAM_SCALE_BIAS),
            BH_COMET_HUD_PARAM_F,
            BH_COMET_HUD_PARAM_3,
            BH_COMET_HUD_PARAM_28
        );
        *counter += BH_COMET_BEAM_STEP_INC;
    } else if ((actor->flags & BH_COMET_FLAG_BURST_DONE_4000) == 0U) {
        actor->flags = (actor->flags | BH_COMET_FLAG_BURST_DONE_4000) & ~BH_COMET_FLAG_CLEAR_400000;
    }

    mtx_raw = Core_Routine_055((s32)BhComet_PtrToAddr(segment_base));
    Render_Routine_005((s16)*counter, mtx_raw);
}

/* Computes a world-space spark endpoint from a fixed-16 angle, radial distance, and beam scale. */
static void BhComet_TransformSparkPoint(
    EraCometTablesBhCometActor *actor,
    u16 angle,
    f64 radius,
    f64 bias_x,
    f64 bias_y,
    f32 bias_z,
    f32 scale,
    s32 *out_x,
    s32 *out_y,
    s32 *out_z
) {
    s16 cos_val = coss(angle);
    s16 sin_val = sins(angle);
    f64 scale_d = (f64)scale;
    s16 off_x = (s16)(s32)(((((f64)(f32)cos_val / BH_COMET_FIXED16_SCALE) * radius) + bias_x) * scale_d);
    s16 off_y = (s16)(s32)(((((f64)(f32)sin_val / BH_COMET_FIXED16_SCALE) * radius) + bias_y) * scale_d);
    s16 off_z = (s16)(s32)(scale * bias_z);

    WeaponsAnd_070(&actor->pos_x, off_x, off_y, off_z, out_x, out_y, out_z);
}

/* Shared update routine for left and right detachable boss gun turrets (Comet_Task_118 and 119). */
static void BhComet_UpdateDetachedTurret(
    u8 actor_idx,
    const u32 *offset_src,
    s32 sibling_hops,
    s32 link_index,
    u32 grandparent_clear_flag,
    s32 *beam_counter,
    s32 respawn_slot,
    u8 respawn_type
) {
    EraCometTablesBhCometActor *actors = BhComet_GetActors();
    EraCometTablesBhCometLinkedActor *linked_actors = BhComet_GetLinkedActors();
    EraCometTablesBhCometActor *actor = &actors[actor_idx];
    u8 parent_idx = actor->parent_idx;
    EraCometTablesBhCometLinkedActor *grandparent = &linked_actors[actors[parent_idx].parent_idx];
    s16 target_part;

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        grandparent->links[link_index] = BH_COMET_ACTOR_NONE;
        grandparent->flags &= ~grandparent_clear_flag;
        actor->fx_handle = HudAnd_001(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            BH_COMET_TURRET_HUD_PARAM,
            BH_COMET_TURRET_HUD_MASK,
            BH_COMET_TURRET_HUD_COLOR_R,
            BH_COMET_TURRET_HUD_COLOR_G,
            0U
        );
    }

    target_part = (s16)BhComet_WalkChildSiblings(Comet_Task_075(parent_idx), sibling_hops);
    if (((actor->flags & BH_COMET_FLAG_DETACH_2000) == 0U) && (actor->phase_timer >= BH_COMET_PHASE_TIMER_SPIN_HOLD)) {
        target_part = BhComet_ApplyArticulatedOffset(actor_idx, offset_src, sibling_hops);
    }

    Comet_Task_116(actor_idx, target_part);

    if ((actor->flags & BH_COMET_FLAG_DETACH_2000) != 0U) {
        actor->roll = (s16)(actor->roll + BH_COMET_TURRET_ROLL_STEP);
        actor->pitch = (s16)(actor->pitch + BH_COMET_TURRET_PITCH_STEP);
    }

    if (actor->phase_timer == BH_COMET_PHASE_TIMER_DETACH_DONE) {
        *beam_counter = BH_COMET_BEAM_STEP_INC;
        Comet_Task_117(actor_idx, respawn_slot, respawn_type);
    }
}

void Comet_Task_108(u8 actor_idx) {
    (void)BhComet_ApplyArticulatedOffset(actor_idx, &gCometData_0045, 2);
}

void Comet_Task_109(s32 actor_idx) {
    SceneAnd_081(
        actor_idx & (s32)BH_COMET_MASK_U8,
        BH_COMET_SCENE109_X,
        BH_COMET_SCENE109_Y,
        BH_COMET_SCENE109_Z
    );
}

void Comet_Task_110(u8 actor_idx) {
    EraCometTablesBhCometActor *actor = &BhComet_GetActors()[actor_idx];

    (void)BhComet_ApplyArticulatedOffset(actor_idx, &gCometData_0046, 1);
    BhComet_UpdateBeamBurst(actor, &gCometData_0065, gRspSegment_0008);
}

void Comet_Task_111(s32 actor_idx) {
    SceneAnd_081(
        actor_idx & (s32)BH_COMET_MASK_U8,
        BH_COMET_SCENE111_X,
        BH_COMET_SCENE111_Y,
        BH_COMET_SCENE111_Z
    );
}

void Comet_Task_112(u8 actor_idx) {
    EraCometTablesBhCometActor *actors = BhComet_GetActors();
    EraCometTablesBhCometActor *actor = &actors[actor_idx];
    const EraCometTablesBhCometActor *grandparent = &actors[actors[actor->parent_idx].parent_idx];

    (void)BhComet_ApplyArticulatedOffset(actor_idx, &gCometData_0047, 2);

    if (((grandparent->flags & BH_COMET_FLAG_GUARD_8000) == 0U) &&
        ((u32)(((Core_Routine_037() % BH_COMET_SPARK_TIMER_MOD) + BH_COMET_SPARK_TIMER_BIAS)) & gBhState_0017) == 0U) {
        u16 spark_angle = (u16)Core_Routine_037();
        f32 scale = (f32)((f64)gCometData_0063 * BH_COMET_BEAM_SCALE_INV);
        s32 start_x;
        s32 start_y;
        s32 start_z;
        s32 end_x;
        s32 end_y;
        s32 end_z;

        BhComet_TransformSparkPoint(
            actor,
            spark_angle,
            BH_COMET_SPARK_RADIUS_A,
            BH_COMET_SPARK_OFFSET_X_A,
            BH_COMET_SPARK_OFFSET_Y_A,
            BH_COMET_SPARK_OFFSET_Z_A,
            scale,
            &start_x,
            &start_y,
            &start_z
        );
        BhComet_TransformSparkPoint(
            actor,
            spark_angle,
            BH_COMET_SPARK_RADIUS_B,
            BH_COMET_SPARK_OFFSET_X_B,
            BH_COMET_SPARK_OFFSET_Y_B,
            BH_COMET_SPARK_OFFSET_Z_B,
            scale,
            &end_x,
            &end_y,
            &end_z
        );
        (void)HudAnd_078(
            (s16)start_x,
            (s16)start_y,
            (s16)start_z,
            (s16)end_x,
            (s16)end_y,
            (s16)end_z,
            BH_COMET_HUD78_KIND
        );
    }

    BhComet_UpdateBeamBurst(actor, &gCometData_0063, gRspSegment_0007);
}

void Comet_Task_113(s32 actor_idx) {
    SceneAnd_081(
        actor_idx & (s32)BH_COMET_MASK_U8,
        BH_COMET_SCENE109_X,
        BH_COMET_SCENE109_Y,
        BH_COMET_SCENE109_Z
    );
}

void Comet_Task_114(u8 actor_idx) {
    EraCometTablesBhCometActor *actors = BhComet_GetActors();
    EraCometTablesBhCometActor *actor = &actors[actor_idx];
    const EraCometTablesBhCometPartNode *parts = BhComet_GetParts();
    s16 child_part = (s16)parts[Comet_Task_075(actor_idx)].child_idx;

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        void *cam_raw = BhComet_AddrToPtr(gGameData_0007);
        BhCometCamView *cam = cam_raw;

        actor->flags &= ~BH_COMET_FLAG_DIVING_1000;
        actor->phase_timer = BH_COMET_PHASE_TIMER_INIT_114;
        BhComet_SpawnActorExplosion(actor);
        gArenaWork_0020 = 0;
        CameraAnd_061((s16)actor_idx);
        cam->slot_3C = 0;
        return;
    }

    Comet_Task_098(actor_idx);

    if ((gArenaWork_0020 == 0) && ((gBhState_0017 & 3U) == 0U) && ((gBhConst_0001 & 3) != 0)) {
        u16 rot_angle = (u16)(-(s32)parts[child_part].rot_z);
        s32 fx_x;
        s32 fx_y;
        s32 fx_z;
        s16 sin_val;
        s8 vel_xz;

        WeaponsAnd_071(&actor->pos_x, 0, &fx_x, &fx_y, &fx_z);
        sin_val = sins(rot_angle);
        (void)coss(rot_angle);
        vel_xz = (s8)(s32)((f32)((f64)(f32)sin_val / BH_COMET_FIXED16_SCALE) * BH_COMET_SMOKE_VEL_SCALE);
        (void)HudAnd_033(
            (s16)fx_x,
            (s16)fx_y,
            (s16)fx_z,
            vel_xz,
            BH_COMET_SMOKE_VEL_Y,
            vel_xz,
            BH_COMET_SMOKE_RADIUS,
            BH_COMET_SMOKE_KIND,
            BH_COMET_SMOKE_LIFE,
            BH_COMET_SMOKE_COLOR_R,
            BH_COMET_SMOKE_COLOR_G,
            BH_COMET_SMOKE_COLOR_B,
            0U,
            BH_COMET_SMOKE_COLOR_A
        );

        WeaponsAnd_071(&actor->pos_x, 1, &fx_x, &fx_y, &fx_z);
        (void)HudAnd_033(
            (s16)fx_x,
            (s16)fx_y,
            (s16)fx_z,
            vel_xz,
            BH_COMET_SMOKE_VEL_Y,
            vel_xz,
            BH_COMET_SMOKE_RADIUS,
            BH_COMET_SMOKE_KIND,
            BH_COMET_SMOKE_LIFE,
            BH_COMET_SMOKE_COLOR_R,
            BH_COMET_SMOKE_COLOR_G,
            BH_COMET_SMOKE_COLOR_B,
            0U,
            BH_COMET_SMOKE_COLOR_A
        );
    }

    if (actor->phase_timer == BH_COMET_PHASE_TIMER_TRIGGER_114) {
        actor->anim_phase = 0U;
        actor->flags |= BH_COMET_FLAG_DIVING_1000;
    }

    if ((actor->flags & BH_COMET_FLAG_DIVING_1000) != 0U) {
        s16 part_ids[8];
        s8 root_child = parts[actor->root_part_idx].child_idx;
        s8 base_part = Comet_Task_075(actor_idx);
        s8 part_c = parts[base_part].child_idx;
        s8 part_d = parts[part_c].sibling_idx;
        s8 part_dd = parts[part_d].sibling_idx;
        s8 step;

        part_ids[0] = (s16)parts[root_child].sibling_idx;
        part_ids[1] = (s16)base_part;
        part_ids[2] = (s16)part_c;
        part_ids[3] = (s16)parts[part_c].child_idx;
        part_ids[4] = (s16)part_d;
        part_ids[5] = (s16)parts[part_d].child_idx;
        part_ids[6] = (s16)part_dd;
        part_ids[7] = (s16)parts[part_dd].child_idx;

        step = WorldGrid_075(actor_idx, 8U, BH_COMET_GRID_STEP_DONE_9, part_ids, &gCometData_0048);
        if (step == BH_COMET_GRID_STEP_HOOK) {
            gArenaWork_0020 = 0;
            gArenaWork_0021 = (s16)actor_idx;
            BhComet_RegisterOverlayTask(Comet_Task_073);
        }
        if (step == BH_COMET_GRID_STEP_DONE_9) {
            actor->flags &= ~BH_COMET_FLAG_DIVING_1000;
        }
    }
}

void Comet_Task_115(s32 actor_idx) {
    EraCometTablesBhCometActor *actors = BhComet_GetActors();
    EraCometTablesBhCometLinkedActor *linked_actors = BhComet_GetLinkedActors();
    EraCometTablesBhCometActor *actor = &actors[(u8)(actor_idx & (s32)BH_COMET_MASK_U8)];
    EraCometTablesBhCometLinkedActor *grandparent = &linked_actors[actors[actor->parent_idx].parent_idx];

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        const EraCometTablesBhCometActorType *actor_types = BhComet_GetActorTypes();
        u16 launch_angle = (u16)(BH_COMET_ANGLE_90_DEG - actor->yaw);
        s16 fx_id;
        s16 sin_val;
        s16 cos_val;
        s8 vel_x;
        s8 vel_z;

        actor->phase_timer = BH_COMET_PHASE_TIMER_DETACH_DONE;
        BhComet_SpawnActorExplosion(actor);

        fx_id = HudAnd_018(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            BH_COMET_DEBRIS_PARAM_A,
            BH_COMET_DEBRIS_PARAM_B,
            BH_COMET_DEBRIS_SCALE,
            BhComet_AddrToPtr(actor_types[actor->type_id].model_addr),
            1U
        );
        HudAnd_020((s32)launch_angle, 0, 0, fx_id);
        sin_val = sins(launch_angle);
        cos_val = coss(launch_angle);
        vel_x = (s8)(s32)(((f64)(f32)sin_val / BH_COMET_FIXED16_SCALE) * BH_COMET_DEBRIS_SPEED);
        vel_z = (s8)(s32)(((f64)(f32)cos_val / BH_COMET_FIXED16_SCALE) * -BH_COMET_DEBRIS_SPEED);
        HudAnd_021(vel_x, BH_COMET_DEBRIS_VEL_Y, vel_z, fx_id);
        grandparent->links[0] = BH_COMET_ACTOR_NONE;
    }
}

void Comet_Task_116(u8 actor_idx, s16 part_idx) {
    EraCometTablesBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    const EraCometTablesBhCometPartNode *parts = BhComet_GetParts();
    u8 parent_idx = actor->parent_idx;
    s32 beam_x;
    s32 beam_y;
    s32 beam_z;

    CameraAnd_032(
        parent_idx,
        (s16)parts[Comet_Task_075(parent_idx)].child_idx,
        actor->pos_x,
        actor->pos_y,
        actor->pos_z
    );

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        actor->flags &= ~BH_COMET_FLAG_MASK_3000;
        actor->anim_phase = 0U;
        actor->phase_timer = BH_COMET_PHASE_TIMER_INIT_116;
        BhComet_SpawnActorExplosion(actor);
        gCometData_0028 = 1U;
    }

    if ((actor->flags & BH_COMET_FLAG_DIVING_1000) != 0U) {
        s16 part_ids[4];
        s8 step;

        part_ids[0] = part_idx;
        part_ids[1] = (s16)parts[part_idx].child_idx;
        part_ids[2] = (s16)Comet_Task_075(parent_idx);
        part_ids[3] = (s16)parts[parent_idx].child_idx;

        step = WorldGrid_075(actor_idx, 2U, BH_COMET_GRID_STEP_DONE_E, part_ids, &gCometData_0049);
        if ((u8)step == BH_COMET_GRID_STEP_DETACH) {
            actor->flags = (actor->flags | BH_COMET_FLAG_DETACH_2000) | BH_COMET_FLAG_SPIN_INIT;
            actor->hover_offset_y = BH_COMET_DETACH_HOVER_Y;
            actor->speed = BH_COMET_DETACH_SPEED;
            actor->target_yaw = (s16)(actor->target_yaw + BH_COMET_ANGLE_180_DEG);
        }
        if (step == BH_COMET_GRID_STEP_DONE_E) {
            actor->flags &= ~BH_COMET_FLAG_DIVING_1000;
        }
    }

    WeaponsAnd_070(&actor->pos_x, 0, 0, BH_COMET_BEAM_FORWARD_Z, &beam_x, &beam_y, &beam_z);
    if (actor->fx_handle != BH_COMET_FX_HANDLE_NONE) {
        HudAnd_002((s16)beam_x, (s16)beam_y, (s16)beam_z, actor->fx_handle);
    }

    if (actor->phase_timer == BH_COMET_PHASE_TIMER_TRIGGER_116) {
        actor->flags |= BH_COMET_FLAG_DIVING_1000;
    } else if ((actor->flags & BH_COMET_FLAG_DETACH_2000) != 0U) {
        if ((actor->flags & BH_COMET_FLAG_DYING_SPIN) != 0U) {
            actor->phase_timer = BH_COMET_PHASE_TIMER_SPIN_HOLD;
        } else {
            actor->phase_timer = BH_COMET_PHASE_TIMER_DETACH_DONE;
            actor->flags &= ~BH_COMET_FLAG_DETACH_2000;
        }
    }

    if (actor->phase_timer == BH_COMET_PHASE_TIMER_DETACH_DONE) {
        HudAnd_005(actor->fx_handle);
        BhComet_SpawnActorExplosion(actor);
        gCometData_0028 = 0U;
    }
}

void Comet_Task_117(u8 actor_idx, s32 slot_idx, u8 type_id) {
    EraCometTablesBhCometActor *actors = BhComet_GetActors();
    EraCometTablesBhCometLinkedActor *linked_actors = BhComet_GetLinkedActors();
    u8 parent_idx = actors[actor_idx].parent_idx;
    u8 new_idx = WorldGrid_016(type_id);
    EraCometTablesBhCometActor *new_actor = &actors[new_idx];
    EraCometTablesBhCometLinkedActor *grandparent = &linked_actors[actors[parent_idx].parent_idx];
    void *slots_raw = &gGameData_0008;
    u32 *slot_ptrs = slots_raw;

    new_actor->parent_idx = parent_idx;
    grandparent->links[slot_idx - 1] = new_idx;
    slot_ptrs[slot_idx] = BhComet_PtrToAddr(new_actor);
    osSyncPrintf("Create new gun %d type %d\n", (s32)new_idx, (s32)type_id);
}

void Comet_Task_118(u8 actor_idx) {
    BhComet_UpdateDetachedTurret(
        actor_idx,
        &gCometData_0050,
        1,
        BH_COMET_GUN_SLOT_RIGHT - 1,
        BH_COMET_FLAG_BURST_DONE_4000,
        &gCometData_0065,
        BH_COMET_GUN_SLOT_RIGHT,
        BH_COMET_GUN_TYPE_RIGHT
    );
}

void Comet_Task_119(u8 actor_idx) {
    BhComet_UpdateDetachedTurret(
        actor_idx,
        &gCometData_0051,
        2,
        BH_COMET_GUN_SLOT_LEFT - 1,
        BH_COMET_FLAG_DETACH_2000,
        &gCometData_0063,
        BH_COMET_GUN_SLOT_LEFT,
        BH_COMET_GUN_TYPE_LEFT
    );
}
