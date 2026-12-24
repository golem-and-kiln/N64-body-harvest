/* Update routines for Comet era enemy AI, articulated limb detachment, hover kinematics, and death explosions. */
#include "game_api.h"
#include "eras/era_comet_update.h"

STATIC_ASSERT(sizeof(EraCometUpdateBhCometActor) == 0x50, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometUpdateBhCometPart) == 0x10, "BhCometPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraCometUpdateBhCometActorType) == 0x68, "BhCometActorType must be 0x68 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraCometUpdateBhCometActor *BhComet_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static EraCometUpdateBhCometPart *BhComet_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static EraCometUpdateBhCometActorType *BhComet_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Converts the guest address in gBhState_0019 to a player view pointer without pointer casts. */
static EraCometUpdateBhCometPlayerView *BhComet_GetActivePlayer(void) {
    BhCometAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f32 BhComet_SinNorm(u16 angle) {
    return (f32)((f64)(f32)sins(angle) / BH_COMET_FIXED16_SCALE);
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f32 BhComet_CosNorm(u16 angle) {
    return (f32)((f64)(f32)coss(angle) / BH_COMET_FIXED16_SCALE);
}

/* Detaches an articulated part along the given launch angle and velocity. */
static void BhComet_DetachPart(
    u8 actor_idx,
    s16 part_idx,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z,
    u16 launch_angle,
    f64 speed_scale,
    s8 vel_y
) {
    s8 vel_x = (s8)(s32)((f64)BhComet_SinNorm(launch_angle) * speed_scale);
    s8 vel_z = (s8)(s32)((f64)BhComet_CosNorm(launch_angle) * -speed_scale);

    CameraAnd_066(actor_idx, part_idx, offset_x, offset_y, offset_z, vel_x, vel_y, vel_z);
}

/* Computes terrain-clamped hover Y with sinusoidal bobbing for airborne Comet actors. */
static s16 BhComet_CalcHoverY(const EraCometUpdateBhCometActor *actor, const EraCometUpdateBhCometActorType *actor_type) {
    s32 ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    f64 bob;

    if (gArenaWork_0009 >= ground_y) {
        ground_y = gArenaWork_0009;
    }
    bob = (f64)BhComet_SinNorm((u16)(gBhState_0017 * 0x5DCU)) * 20.0;
    return (s16)(s32)(bob + (f64)(ground_y + actor_type->hover_height));
}

/* Decrements the parent actor's active child counter if owned by a type-27 spawner. */
static void BhComet_DecrementParentCount(EraCometUpdateBhCometActor *actors, u8 parent_idx) {
    if (parent_idx != BH_COMET_ACTOR_NONE) {
        EraCometUpdateBhCometActor *parent = &actors[parent_idx];

        if (parent->type_id == BH_COMET_SPECIAL_TYPE_27) {
            parent->child_count = (u8)(parent->child_count - 1U);
        }
    }
}

/* Notifies the grid spawner when a child owned by a type-27 parent is destroyed. */
static void BhComet_NotifyParentOnKill(EraCometUpdateBhCometActor *actors, u8 actor_idx, u8 parent_idx) {
    if ((parent_idx != BH_COMET_ACTOR_NONE) && (actors[parent_idx].type_id == BH_COMET_SPECIAL_TYPE_27)) {
        WorldGrid_017((s32)actor_idx, (u8)((Core_Routine_037() % 4) + 0x14));
    }
}

void Comet_Task_048(u8 actor_idx) {
    EraCometUpdateBhCometActor *actors = BhComet_GetActors();
    EraCometUpdateBhCometActor *actor = &actors[actor_idx];
    EraCometUpdateBhCometPart *parts = BhComet_GetParts();
    EraCometUpdateBhCometActorType *actor_types = BhComet_GetActorTypes();
    s8 child_part = parts[actor->root_part_idx].child_idx;
    s16 limb_idx = (s16)parts[child_part].sibling_idx;
    EraCometUpdateBhCometPart *limb = &parts[limb_idx];
    s8 outer_part = limb->sibling_idx;

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        CameraAnd_066(actor_idx, limb_idx, limb->offset_x, limb->offset_y, limb->offset_z, 0, 0x19, 0);
        actor->phase_timer = 0x3C;
        WaveAnd_062(actor_idx, 0x10);
        return;
    }

    Comet_Task_044(
        actor_idx,
        0x96,
        0U,
        (s16)parts[outer_part].sibling_idx,
        (s16)outer_part,
        0x1F40,
        -0x1388,
        0x9C4,
        0.1f
    );

    if ((actor->phase_timer & 3) == 0) {
        u16 rand_x = (u16)Core_Routine_037();
        u16 rand_y = (u16)Core_Routine_037();
        u16 rand_z = (u16)Core_Routine_037();

        DestructiblesAnd_034(
            (s16)((((s32)rand_x % 400) + actor->pos_x) - 0xC8),
            (s16)((((s32)rand_y % 400) + actor->pos_y) - 0xC8),
            (s16)((((s32)rand_z % 400) + actor->pos_z) - 0xC8),
            (u16)((Core_Routine_037() % 50) + 0x1E),
            0U,
            NULL
        );
    }

    if (actor->phase_timer == 1) {
        EraCometUpdateBhCometActorType *actor_type = &actor_types[actor->type_id];

        if ((actor_type->type_flags & BH_COMET_TYPE_FLAG_TRAIL_FX) != 0U) {
            if (actor->trail_fx_a != BH_COMET_TRAIL_FX_NONE) {
                HudAnd_051(actor->trail_fx_a);
            }
            if (actor->trail_fx_b != BH_COMET_TRAIL_FX_NONE) {
                HudAnd_051(actor->trail_fx_b);
            }
        }
        DestructiblesAnd_034(actor->pos_x, actor->pos_y, actor->pos_z, (u16)actor_type->explosion_scale, 6U, NULL);
    }
}

s32 Comet_Task_049(u8 actor_idx, s16 part_base_idx) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometUpdateBhCometPart *parts = BhComet_GetParts();
    EraCometUpdateBhCometActorType *actor_types = BhComet_GetActorTypes();
    s16 part_ids[5];
    s8 grid_step;

    if ((actor->flags & BH_COMET_FLAG_BIT_4000) != 0U) {
        s8 part_child = parts[part_base_idx].child_idx;
        s16 root_idx = actor->root_part_idx;

        part_ids[0] = part_base_idx;
        part_ids[1] = (s16)part_child;
        part_ids[2] = (s16)parts[part_child].child_idx;
        part_ids[3] = root_idx;
        part_ids[4] = (s16)parts[root_idx].child_idx;

        grid_step = WorldGrid_075(actor_idx, 5U, 3, part_ids, &gCometData_0018);
        if (grid_step == BH_COMET_GRID_STEP_2) {
            void *attack_raw = CameraAnd_045;
            BhCometMoveQueryFn attack_fn = attack_raw;
            EraCometUpdateBhCometActorType *actor_type = &actor_types[actor->type_id];
            s32 world_x;
            s32 world_y;
            s32 world_z;
            s16 step;

            for (step = 0; step < 6; step++) {
                s32 fired;

                actor->cooldown = 0;
                WaveAnd_062(actor_idx, 0x134);
                if (CameraAnd_014(actor_idx, 0x800U) != 0) {
                    fired = CameraAnd_046(actor_idx, 1, (u32)(step * 0x28));
                } else {
                    fired = attack_fn(actor_idx, 1, (u32)(step * 0x14));
                }
                if (fired != 0) {
                    actor->cooldown = 0xA;
                }
            }

            WeaponsAnd_070(
                &actor->pos_x,
                actor_type->probe_offset.x,
                actor_type->probe_offset.y,
                actor_type->probe_offset.z,
                &world_x,
                &world_y,
                &world_z
            );
            DestructiblesAnd_028(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                0x64,
                9,
                0,
                0x14U,
                0x96U,
                0xA6U,
                0x85U,
                0x2FU
            );
            return 1;
        }
        if (grid_step == BH_COMET_GRID_STEP_3) {
            actor->flags &= ~BH_COMET_FLAG_BIT_4000;
        }
    }

    return 0;
}

void Comet_Task_050(u8 actor_idx, s16 part_a0, s16 part_a1, s16 part_b0, s16 part_b1, s32 dist) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    u32 flags = actor->flags;
    s32 end_sequence = 0;

    if ((flags & BH_COMET_FLAG_BIT_1000) != 0U) {
        s16 pair_ids[2];
        u8 grid_step;

        if ((flags & BH_COMET_FLAG_ALT_GRID_TABLE) != 0U) {
            pair_ids[0] = part_b0;
            pair_ids[1] = part_b1;
            grid_step = (u8)WorldGrid_075(actor_idx, 2U, 2, pair_ids, &gCometData_0020);
        } else {
            pair_ids[0] = part_a0;
            pair_ids[1] = part_a1;
            grid_step = (u8)WorldGrid_075(actor_idx, 2U, 2, pair_ids, &gCometData_0019);
        }

        if (grid_step == 0U) {
            actor->cooldown = 0;
            if ((CameraAnd_014(actor_idx, 0x400U) != 0) && (dist >= 0x12D)) {
                CameraAnd_046(actor_idx, 0, (u32)(Core_Routine_037() % 300));
            } else {
                end_sequence = 1;
            }
        }
        if (grid_step == (u8)BH_COMET_GRID_STEP_2) {
            actor->anim_phase = 0U;
        }
    }

    if (end_sequence != 0) {
        actor->phase_timer = 0;
        actor->flags &= ~BH_COMET_FLAG_BIT_1000;
    }
}

void Comet_Task_051(u8 actor_idx) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometUpdateBhCometPart *parts = BhComet_GetParts();
    EraCometUpdateBhCometActorType *actor_types = BhComet_GetActorTypes();
    EraCometUpdateBhCometPlayerView *player = BhComet_GetActivePlayer();
    s8 part_root_child = parts[actor->root_part_idx].child_idx;
    s8 part_sib_a = parts[part_root_child].sibling_idx;
    EraCometUpdateBhCometPart *node_sib_a = &parts[part_sib_a];
    s8 part_sib_b = node_sib_a->sibling_idx;
    EraCometUpdateBhCometPart *node_sib_b = &parts[part_sib_b];
    s16 part_c = (s16)part_root_child;
    s16 part_a0 = (s16)part_sib_a;
    s16 part_b0 = (s16)part_sib_b;
    s16 part_a1 = (s16)node_sib_a->child_idx;
    s16 part_b1 = (s16)node_sib_b->child_idx;
    s16 part_tail = (s16)node_sib_b->sibling_idx;
    s32 dist;
    u32 flags;

    CameraAnd_052(actor_idx, 0x320, 0x384);
    if ((actor->flags & (BH_COMET_FLAG_BIT_1000 | BH_COMET_FLAG_BIT_2000)) == 0U) {
        BuildingsAnd_044((s32)actor_idx, part_a0, 0x7D0U);
        BuildingsAnd_044((s32)actor_idx, part_b0, 0x7D0U);
    }
    if ((actor->flags & BH_COMET_FLAG_BIT_4000) == 0U) {
        BuildingsAnd_044((s32)actor_idx, part_tail, 0xFA0U);
    }
    if (actor->speed > 0) {
        BuildingsAnd_044((s32)actor_idx, part_c, 0x7D0U);
    } else {
        CameraAnd_037(actor_idx, part_c, 0x2000);
    }

    dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
    if ((dist >= 0x44C) && ((actor->flags & BH_COMET_FLAG_BIT_7000) == 0U) &&
        (actor->cooldown == 0) && (CameraAnd_014(actor_idx, 0x400U) != 0)) {
        actor->anim_phase = 0U;
        flags = actor->flags | BH_COMET_FLAG_BIT_4000;
        actor->flags = flags;
    } else if (((actor->flags & BH_COMET_FLAG_BIT_7000) == 0U) &&
               (CameraAnd_014(actor_idx, 0x400U) != 0) && (dist < 0x44C)) {
        actor->phase_timer = 0;
        actor->anim_phase = 0U;
        flags = actor->flags | BH_COMET_FLAG_BIT_2000;
        actor->flags = flags;
    } else {
        flags = actor->flags;
        if (actor->phase_timer == 0) {
            if ((flags & BH_COMET_FLAG_BIT_1000) != 0U) {
                flags &= ~BH_COMET_FLAG_BIT_1000;
                actor->flags = flags;
            }
            if ((flags & BH_COMET_FLAG_BIT_2000) != 0U) {
                flags = (flags & ~BH_COMET_FLAG_BIT_2000) | BH_COMET_FLAG_BIT_1000;
                actor->flags = flags;
                actor->phase_timer = 0x3C;
                parts[part_b1].offset_z = 0x29;
                flags &= ~BH_COMET_FLAG_ALT_GRID_TABLE;
                parts[part_a1].offset_z = 0x29;
                actor->flags = flags;
            }
        }
    }

    if (((flags & BH_COMET_FLAG_BIT_2000) != 0U) && (actor->phase_timer < 0x28)) {
        parts[part_b1].offset_z = (s16)(((Core_Routine_037() * 0xA) % 20) + 0x29);
        parts[part_a1].offset_z = (s16)(((Core_Routine_037() * 0xA) % 20) + 0x29);
        actor->speed = 0;
        WaveAnd_062(actor_idx, 0x261);
        if (actor->phase_timer >= 6) {
            EraCometUpdateBhCometActorType *actor_type = &actor_types[actor->type_id];
            s32 world_x;
            s32 world_y;
            s32 world_z;

            WeaponsAnd_070(
                &actor->pos_x,
                actor_type->target_offset.x,
                actor_type->target_offset.y,
                actor_type->target_offset.z,
                &world_x,
                &world_y,
                &world_z
            );
            HudAnd_012((s16)world_x, (s16)world_y, (s16)world_z, 0xC8U, 3U, 0xFU, 0xAU);
            WeaponsAnd_070(
                &actor->pos_x,
                (s16)(-actor_type->target_offset.x),
                actor_type->target_offset.y,
                actor_type->target_offset.z,
                &world_x,
                &world_y,
                &world_z
            );
            HudAnd_012((s16)world_x, (s16)world_y, (s16)world_z, 0xC8U, 3U, 0xFU, 0xAU);
        }
    }

    Comet_Task_050(actor_idx, part_b0, part_b1, part_a0, part_a1, dist);
    Comet_Task_049(actor_idx, part_tail);

    if (actor->phase_timer != 0) {
        actor->phase_timer = (s16)(actor->phase_timer - 1);
    }
    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Comet_Task_052(u8 actor_idx) {
    EraCometUpdateBhCometActor *actors = BhComet_GetActors();
    EraCometUpdateBhCometActor *actor = &actors[actor_idx];
    EraCometUpdateBhCometPart *parts = BhComet_GetParts();
    EraCometUpdateBhCometActorType *actor_types = BhComet_GetActorTypes();
    u32 flags = actor->flags;
    u8 parent_idx = actor->parent_idx;
    s8 part_0;
    EraCometUpdateBhCometPart *node_0;
    s8 part_1_sib;
    EraCometUpdateBhCometPart *node_1_sib;
    s8 part_2_sib;
    EraCometUpdateBhCometPart *node_2_sib;
    s8 part_3_sib;
    s8 part_4_child;
    s16 part_ids[5];
    s16 part_1_child;
    s16 part_2_child;
    s16 part_3_child;
    s32 world_x = 0;
    s32 world_y = 0;
    s32 world_z = 0;

    if ((flags & BH_COMET_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        actor->anim_phase = 0U;
        actor->burst_step = 0U;
        actor->phase_timer = 0x7D00;
        BhComet_DecrementParentCount(actors, parent_idx);
        WaveAnd_062(actor_idx, 0x10);
        return;
    }

    part_0 = parts[actor->root_part_idx].child_idx;
    node_0 = &parts[part_0];
    part_1_sib = node_0->sibling_idx;
    node_1_sib = &parts[part_1_sib];
    part_2_sib = node_1_sib->sibling_idx;
    node_2_sib = &parts[part_2_sib];
    part_3_sib = node_2_sib->sibling_idx;
    part_4_child = parts[part_3_sib].child_idx;

    part_1_child = (s16)node_0->child_idx;
    part_2_child = (s16)node_1_sib->child_idx;
    part_3_child = (s16)node_2_sib->child_idx;

    part_ids[0] = (s16)part_0;
    part_ids[1] = part_1_child;
    part_ids[2] = (s16)part_3_sib;
    part_ids[3] = (s16)part_4_child;
    part_ids[4] = (s16)parts[part_4_child].child_idx;

    if (actor->phase_timer >= 0x3D) {
        u8 grid_step;

        CameraAnd_049(actor_idx, -0xC8);
        if ((actor->phase_timer & 3) == 0) {
            u16 rand_x = (u16)Core_Routine_037();
            u16 rand_y = (u16)Core_Routine_037();
            u16 rand_z = (u16)Core_Routine_037();

            DestructiblesAnd_034(
                (s16)((((s32)rand_x % 200) + actor->pos_x) - 0x64),
                (s16)((((s32)rand_y % 200) + actor->pos_y) - 0x64),
                (s16)((((s32)rand_z % 400) + actor->pos_z) - 0xC8),
                (u16)((Core_Routine_037() % 40) + 0x1E),
                0U,
                NULL
            );
        }

        grid_step = (u8)WorldGrid_075(actor_idx, 5U, 6, part_ids, &gCometData_0021);
        switch (grid_step) {
        case BH_COMET_GRID_STEP_2: {
            EraCometUpdateBhCometPart *limb = &parts[part_3_child];

            BhComet_DetachPart(
                actor_idx,
                part_3_child,
                (s16)(limb->offset_x + node_2_sib->offset_x),
                (s16)(limb->offset_y + node_2_sib->offset_y),
                (s16)(limb->offset_z + node_2_sib->offset_z),
                (u16)actor->yaw,
                15.0,
                0xF
            );
            return;
        }
        case BH_COMET_GRID_STEP_3: {
            EraCometUpdateBhCometPart *limb = &parts[part_2_child];

            BhComet_DetachPart(
                actor_idx,
                part_2_child,
                (s16)(limb->offset_x + node_1_sib->offset_x),
                (s16)(limb->offset_y + node_1_sib->offset_y),
                (s16)(limb->offset_z + node_1_sib->offset_z),
                (u16)(actor->yaw + BH_COMET_ANGLE_HALF),
                15.0,
                0xF
            );
            return;
        }
        case BH_COMET_GRID_STEP_5: {
            EraCometUpdateBhCometActorType *actor_type = &actor_types[actor->type_id];

            actor_type->target_offset.z = 0x96;
            CameraAnd_040(actor_idx, 1, world_x, world_y, world_z);
            actor_type->probe_offset.z = 0xD2;
            BhComet_DetachPart(
                actor_idx,
                (s16)part_0,
                node_0->offset_x,
                node_0->offset_y,
                node_0->offset_z,
                (u16)(actor->yaw + BH_COMET_ANGLE_QUARTER),
                5.0,
                5
            );
            return;
        }
        case BH_COMET_GRID_STEP_6:
            actor->phase_timer = 0x3C;
            return;
        default:
            return;
        }
    }

    actor->speed = 0;
    actor->roll = (s16)(actor->roll + 0x4B);
    if ((actor->phase_timer >= 0xB) && ((actor->phase_timer % 6) == 0) && ((gBhConst_0001 & 3) != 0)) {
        u16 burst_angle = (u16)(actor->yaw + BH_COMET_ANGLE_QUARTER);
        f32 sin_dir;
        f32 cos_neg;

        WeaponsAnd_070(
            &actor->pos_x,
            node_0->offset_x,
            (s16)(node_0->offset_y - 0x8000),
            node_0->offset_z,
            &world_x,
            &world_y,
            &world_z
        );
        sin_dir = BhComet_SinNorm(burst_angle);
        cos_neg = -BhComet_CosNorm(burst_angle);
        HudAnd_033(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            (s8)(s32)(sin_dir * 128.0f),
            0,
            (s8)(s32)(cos_neg * 128.0f),
            0x28U,
            0xAU,
            0x14U,
            0x32U,
            (u8)(0xB4 - (Core_Routine_037() % 80)),
            0U,
            0x32U,
            0xFFU
        );
    }

    if (actor->phase_timer == 1) {
        DestructiblesAnd_034(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)actor_types[actor->type_id].explosion_scale,
            6U,
            NULL
        );
        BhComet_NotifyParentOnKill(actors, actor_idx, parent_idx);
    }
}

void Comet_Task_053(u8 actor_idx) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometUpdateBhCometPart *parts = BhComet_GetParts();
    EraCometUpdateBhCometActorType *actor_types = BhComet_GetActorTypes();
    EraCometUpdateBhCometPlayerView *player = BhComet_GetActivePlayer();
    void *aim_pitch_raw = CameraAnd_030;
    BhCometAimPitchFn aim_pitch_fn = aim_pitch_raw;
    u8 type_id = actor->type_id;
    s8 head_part_idx = parts[actor->root_part_idx].child_idx;
    EraCometUpdateBhCometPart *head_part = &parts[head_part_idx];
    s16 dist;
    s16 rel_yaw;
    f32 dx;
    f32 dz;
    s16 target_yaw;
    s32 yaw_err;
    s32 abs_yaw_err;
    s32 in_fov = 0;

    CameraAnd_033(actor_idx, (s16)head_part_idx, 0x4000);
    actor->aim_pitch = CameraAnd_028(
        actor->aim_pitch,
        aim_pitch_fn(
            actor->pos_x,
            (s16)(head_part->offset_y + actor->pos_y),
            actor->pos_z,
            player->pos_x,
            (s16)(player->pos_y + 0x32),
            player->pos_z
        ),
        0x1000,
        -0x2000,
        0x100
    );
    head_part->rot_y = (s16)(actor->aim_pitch - actor->phase_timer);
    dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
    rel_yaw = (s16)(-0x4000 - ((s32)head_part->rot_z - (s32)actor->yaw));
    dx = (f32)(player->pos_x - actor->pos_x);
    dz = (f32)(player->pos_z - actor->pos_z);
    target_yaw = Core_Routine_035(dx, dz);
    yaw_err = ((s32)target_yaw - (s32)rel_yaw) - BH_COMET_ANGLE_QUARTER;
    abs_yaw_err = (yaw_err < 0) ? -yaw_err : yaw_err;
    if (abs_yaw_err < BH_COMET_ANGLE_OCTANT) {
        in_fov = 1;
    }

    CameraAnd_020(actor_idx);
    if ((dist >= 0x12D) && (in_fov != 0) && (actor->has_los != 0)) {
        s16 muzzle_local[3] = { -0x50, 0x1E, 0xCC };
        s32 muzzle_world[3];
        EraCometUpdateBhCometActorType *actor_type = &actor_types[type_id];

        SceneAnd_080(head_part_idx, muzzle_local, muzzle_world);
        actor_type->target_offset.x = (s16)muzzle_world[0];
        actor_type->target_offset.y = (s16)muzzle_world[1];
        actor_type->target_offset.z = (s16)muzzle_world[2];
        if (CameraAnd_046(actor_idx, 0, 0U) != 0) {
            actor->cooldown = (s16)((Core_Routine_037() % 15) + 0xF);
            actor->phase_timer = 0x2000;
        }
    } else {
        actor->cooldown = 0x14;
    }

    if ((actor->flags & BH_COMET_FLAG_PITCH_BOOST) != 0U) {
        s16 next_pitch = (s16)(actor->phase_timer + 0x1000);

        actor->phase_timer = (next_pitch >= 0x2001) ? 0x2000 : next_pitch;
    }
    if (actor->phase_timer != 0) {
        actor->phase_timer = (s16)(actor->phase_timer - 0x400);
    }
    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Comet_Task_054(u8 actor_idx) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometUpdateBhCometPlayerView *player = BhComet_GetActivePlayer();

    if ((CameraAnd_012(&player->pos_x, &actor->pos_x) < 0x1388) && (CameraAnd_014(actor_idx, 0x8000U) != 0)) {
        if (CameraAnd_046(actor_idx, 0, 0U) != 0) {
            actor->cooldown = (s16)((Core_Routine_037() % 15) + 0xF);
        }
    } else {
        WorldGrid_052((s32)actor_idx);
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Comet_Task_055(u8 actor_idx) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, 0x96U, 8U);
        actor->phase_timer = 0xA;
        WaveAnd_062(actor_idx, 0xF);
        return;
    }

    if ((actor->phase_timer % 2) == 0) {
        DestructiblesAnd_037(
            actor->pos_x,
            (s16)((actor->pos_y - (actor->phase_timer * 0x28)) + 0x190),
            actor->pos_z,
            0x96U,
            0U
        );
    }
}

void Comet_Task_056(u8 actor_idx, s16 part_a_idx, s16 part_b_idx) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];

    if ((actor->flags & BH_COMET_FLAG_BIT_1000) != 0U) {
        s16 pair_ids[2];
        s32 grid_step;

        pair_ids[0] = part_a_idx;
        pair_ids[1] = part_b_idx;
        grid_step = (s32)(u8)WorldGrid_075(actor_idx, 2U, 0xD, pair_ids, &gCometData_0022);
        switch (grid_step) {
        case BH_COMET_GRID_STEP_4:
        case BH_COMET_GRID_STEP_7:
        case BH_COMET_GRID_STEP_10:
            actor->cooldown = 0;
            CameraAnd_045(actor_idx, 0, 0x20U);
            return;
        case BH_COMET_GRID_STEP_13:
            actor->flags &= ~BH_COMET_FLAG_BIT_1000;
            break;
        default:
            break;
        }
    }
}

void Comet_Task_057(u8 actor_idx) {
    EraCometUpdateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometUpdateBhCometPart *parts = BhComet_GetParts();
    EraCometUpdateBhCometActorType *actor_types = BhComet_GetActorTypes();
    EraCometUpdateBhCometPlayerView *player = BhComet_GetActivePlayer();
    s8 part_0 = parts[parts[actor->root_part_idx].child_idx].sibling_idx;
    s16 part_a = (s16)part_0;
    s16 part_b = (s16)parts[part_0].child_idx;
    s32 dist;
    u32 flags;

    actor->yaw = (s16)(Core_Routine_035((f32)(actor->pos_x - player->pos_x), (f32)(actor->pos_z - player->pos_z)) + BH_COMET_ANGLE_HALF);
    if ((actor->status_flags & BH_COMET_STATUS_PATH_ALT) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }
    WaveAnd_062(actor_idx, 0x26A);
    actor->pos_y = BhComet_CalcHoverY(actor, &actor_types[actor->type_id]);

    dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
    if (dist < 0x7D0) {
        CameraAnd_020(actor_idx);
    } else {
        actor->has_los = 1;
    }

    if ((dist >= 0x385) && (actor->has_los != 0)) {
        flags = (actor->flags | BH_COMET_FLAG_MODE_0100) & ~(BH_COMET_FLAG_MODE_0800 | BH_COMET_FLAG_MODE_0040);
        actor->flags = flags;
        if ((CameraAnd_014(actor_idx, 0x800U) != 0) && (actor->cooldown == 0) &&
            (actor->has_los != 0) && (dist < 0x7D0)) {
            CameraAnd_046(actor_idx, 1, 0xAU);
            actor->cooldown = 8;
        }
    } else if ((dist >= 0x227) || (actor->has_los == 0)) {
        flags = (actor->flags | BH_COMET_FLAG_MODE_0800) & ~(BH_COMET_FLAG_MODE_0100 | BH_COMET_FLAG_MODE_0040);
        actor->flags = flags;
        if (((flags & BH_COMET_FLAG_BIT_1000) == 0U) && (dist < 0x3E8) && (actor->has_los != 0)) {
            actor->flags = flags | BH_COMET_FLAG_BIT_1000;
            actor->anim_phase = 0U;
        }
    } else {
        flags = (actor->flags | BH_COMET_FLAG_MODE_0100 | BH_COMET_FLAG_MODE_0040) & ~BH_COMET_FLAG_MODE_0800;
        actor->flags = flags;
        if ((flags & BH_COMET_FLAG_BIT_1000) == 0U) {
            actor->flags = flags | BH_COMET_FLAG_BIT_1000;
            actor->anim_phase = 0U;
        }
    }

    Comet_Task_056(actor_idx, part_a, part_b);
    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Comet_Task_058(u8 actor_idx) {
    CameraAnd_047(actor_idx);
    WaveAnd_062(actor_idx, 0x26A);
}

void Comet_Task_059(u8 actor_idx) {
    EraCometUpdateBhCometActor *actors = BhComet_GetActors();
    EraCometUpdateBhCometActor *actor = &actors[actor_idx];
    EraCometUpdateBhCometPart *parts = BhComet_GetParts();
    EraCometUpdateBhCometActorType *actor_types = BhComet_GetActorTypes();
    u8 parent_idx = actor->parent_idx;
    EraCometUpdateBhCometActorType *actor_type;
    s8 part_0_idx;
    EraCometUpdateBhCometPart *part_0;
    s16 child_part_idx;

    if ((actor->flags & BH_COMET_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    actor_type = &actor_types[actor->type_id];
    part_0_idx = parts[parts[actor->root_part_idx].child_idx].sibling_idx;
    part_0 = &parts[part_0_idx];
    child_part_idx = (s16)part_0->child_idx;

    actor->pos_y = BhComet_CalcHoverY(actor, actor_type);

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        actor->phase_timer = 0x64;
        CameraAnd_056((s32)actor_idx);
        DestructiblesAnd_034(actor->pos_x, actor->pos_y, actor->pos_z, (u16)actor_type->explosion_scale, 6U, NULL);
        BhComet_DecrementParentCount(actors, parent_idx);
        WaveAnd_062(actor_idx, 0x10);
        return;
    }

    CameraAnd_057(actor_idx);
    CameraAnd_070(actor_idx, 4U, 0x64);
    if ((actor->status_flags & BH_COMET_STATUS_PATH_ALT) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    actor->yaw = (s16)((actor->yaw - (actor->phase_timer * 0x96)) + 0x3A98);
    if (actor->phase_timer == 0x32) {
        EraCometUpdateBhCometPart *child_part = &parts[child_part_idx];

        BhComet_DetachPart(
            actor_idx,
            child_part_idx,
            (s16)(child_part->offset_x + part_0->offset_x),
            (s16)(child_part->offset_y + part_0->offset_y),
            (s16)(child_part->offset_z + part_0->offset_z),
            (u16)actor->yaw,
            15.0,
            0xF
        );
        actor->fx_handle = HudAnd_001(
            actor->pos_x,
            (s16)(actor->pos_y + 0x46),
            actor->pos_z,
            (u16)actor_type->explosion_scale,
            (u16)actor->phase_timer,
            0xF0U,
            0x78U,
            0U
        );
    }

    if (actor->phase_timer < 0x32) {
        if (actor->fx_handle != BH_COMET_HUD_FX_NONE) {
            HudAnd_002(
                actor->pos_x,
                (s16)((actor_type->body_height / 2) + actor->pos_y),
                actor->pos_z,
                actor->fx_handle
            );
        }
        if ((Core_Routine_037() % 10) == 0) {
            DestructiblesAnd_034(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)(actor_type->explosion_scale / 2),
                6U,
                NULL
            );
        }
    }

    if (actor->phase_timer == 1) {
        u16 blast_scale = (u16)(u32)((f64)actor_type->explosion_scale * 1.5);

        DestructiblesAnd_034(actor->pos_x, actor->pos_y, actor->pos_z, blast_scale, 6U, NULL);
        BhComet_NotifyParentOnKill(actors, actor_idx, parent_idx);
    }
}
