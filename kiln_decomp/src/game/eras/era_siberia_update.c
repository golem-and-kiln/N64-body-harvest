/* Update routines for Siberia era enemy movement, attack sequences, and destruction tasks. */
#include "game_api.h"
#include "eras/era_siberia_update.h"

STATIC_ASSERT(sizeof(EraSiberiaUpdateBhSiberiaActor) == 0x50, "BhSiberiaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraSiberiaUpdateBhSiberiaPartNode) == 0x10, "BhSiberiaPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraSiberiaUpdateBhSiberiaActorTypeInfo) == 0x68, "BhSiberiaActorTypeInfo must be 0x68 bytes");

/* Converts a 32-bit guest virtual address integer into a generic pointer without pointer casts. */
static void *BhSiberia_AddrToPtr(u32 addr) {
    BhSiberiaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the typed actor table at gBhState_0007. */
static EraSiberiaUpdateBhSiberiaActor *BhSiberia_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table at gArenaWork_0002. */
static EraSiberiaUpdateBhSiberiaPartNode *BhSiberia_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table at gArenaWork_0010. */
static EraSiberiaUpdateBhSiberiaActorTypeInfo *BhSiberia_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the active player/vehicle entity pointed to by gBhState_0019. */
static EraSiberiaUpdateBhSiberiaPlayer *BhSiberia_GetPlayer(void) {
    return BhSiberia_AddrToPtr(gBhState_0019);
}

/* Computes vertical hover coordinate with sine-wave bobbing above base_y. */
static s16 BhSiberia_CalcHoverY(s32 base_y, u8 type_id) {
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    f64 bob = ((f64)(f32)sins((u16)(gBhState_0017 * BH_SIBERIA_HOVER_BOB_FREQ)) / BH_SIBERIA_FIXED16_SCALE) *
              BH_SIBERIA_HOVER_BOB_AMP;

    return (s16)(s32)(bob + (f64)(base_y + actor_types[type_id].hover_height));
}

void Siberia_Task_048(u8 actor_idx, s16 part_a, s16 part_b) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_1000) != 0U) {
        s16 part_ids[2];
        u8 step_result;

        part_ids[0] = part_a;
        part_ids[1] = part_b;
        step_result = (u8)WorldGrid_075(actor_idx, 2U, 0xD, part_ids, &gSiberiaData_0019);
        switch (step_result) {
        case BH_SIBERIA_STEP048_PLAY_SFX:
            WaveAnd_062(actor_idx, BH_SIBERIA_SFX_SWEEP_192);
            return;
        case BH_SIBERIA_STEP048_FIRE_A:
        case BH_SIBERIA_STEP048_FIRE_B:
        case BH_SIBERIA_STEP048_FIRE_C:
            actor->timer = 0;
            CameraAnd_045(actor_idx, 0, 0x10U);
            return;
        case BH_SIBERIA_STEP048_FINISH:
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_1000;
            break;
        default:
            break;
        }
    }
}

void Siberia_Task_049(u8 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const EraSiberiaUpdateBhSiberiaPartNode *parts = BhSiberia_GetParts();
    EraSiberiaUpdateBhSiberiaPlayer *player = BhSiberia_GetPlayer();
    s8 sib_idx;
    s16 part_a;
    s16 part_b;
    s32 dx;
    s32 dz;
    s32 water_y;
    s32 ground_y;
    s32 base_y;
    s32 dist;

    WaveAnd_062(actor_idx, BH_SIBERIA_SFX_IDLE_26A);
    sib_idx = parts[parts[actor->root_part_idx].child_idx].sibling_idx;
    part_a = (s16)sib_idx;
    part_b = (s16)parts[sib_idx].child_idx;

    if ((actor->flags & BH_SIBERIA_FLAG_TARGET_PLAYER) != 0U) {
        dx = actor->pos_x - player->pos_x;
        dz = actor->pos_z - player->pos_z;
    } else {
        dx = actor->pos_x - actor->home_x;
        dz = actor->pos_z - actor->home_z;
    }
    actor->yaw = (u16)((s32)Core_Routine_035((f32)dx, (f32)dz) + BH_SIBERIA_ANGLE_180_DEG);

    if ((actor->anim_flags & BH_SIBERIA_ANIM_FLAG_BIT_0) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    water_y = gArenaWork_0009;
    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    base_y = ground_y;
    if (ground_y < water_y) {
        DestructiblesAnd_058(actor_idx);
    }
    if (water_y >= base_y) {
        base_y = water_y;
    }
    actor->pos_y = BhSiberia_CalcHoverY(base_y, actor->type_id);

    dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
    if (dist < BH_SIBERIA_DETECT_RANGE) {
        CameraAnd_020(actor_idx);
    } else {
        actor->engaged = 1;
    }

    if ((dist >= BH_SIBERIA_RANGE_FAR_MIN) && (actor->engaged != 0)) {
        actor->flags = (actor->flags | BH_SIBERIA_FLAG_CHASE_100) & ~(BH_SIBERIA_FLAG_HOLD_800 | BH_SIBERIA_FLAG_MOVE_40);
        if ((actor->flags & BH_SIBERIA_FLAG_TARGET_PLAYER) != 0U) {
            if ((CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_400) != 0) &&
                (dist < BH_SIBERIA_FIRE_RANGE_MAX) &&
                (CameraAnd_046(actor_idx, 1, 0x28U) != 0)) {
                actor->timer = (player->type_id == 0U) ? 0x14 : 0x0A;
            }
        } else if ((CameraAnd_015((s32)actor_idx, BH_SIBERIA_SIGHT_RANGE_400) != 0) &&
                   (dist < BH_SIBERIA_FIRE_RANGE_MAX)) {
            CameraAnd_045(actor_idx, 1, 0x14U);
        }
    } else if ((dist >= BH_SIBERIA_RANGE_MID_MIN) || (actor->engaged == 0)) {
        actor->flags = (actor->flags | BH_SIBERIA_FLAG_HOLD_800) & ~(BH_SIBERIA_FLAG_CHASE_100 | BH_SIBERIA_FLAG_MOVE_40);
        if (((actor->flags & BH_SIBERIA_FLAG_ATTACK_1000) == 0U) &&
            (dist < BH_SIBERIA_RANGE_ATTACK_MAX) &&
            (actor->engaged != 0)) {
            actor->flags |= BH_SIBERIA_FLAG_ATTACK_1000;
            actor->phase_substate = 0U;
        }
    } else {
        actor->flags = (actor->flags | BH_SIBERIA_FLAG_CHASE_100 | BH_SIBERIA_FLAG_MOVE_40) & ~BH_SIBERIA_FLAG_HOLD_800;
        if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_1000) == 0U) {
            actor->flags |= BH_SIBERIA_FLAG_ATTACK_1000;
            actor->phase_substate = 0U;
        }
    }

    Siberia_Task_048(actor_idx, part_a, part_b);
    if (actor->timer != 0) {
        actor->timer = (s16)(actor->timer - 1);
    }
}

void Siberia_Task_050(u8 actor_idx) {
    WaveAnd_062(actor_idx, BH_SIBERIA_SFX_IDLE_26A);
    CameraAnd_047(actor_idx);
}

void Siberia_Task_051(u8 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const EraSiberiaUpdateBhSiberiaPartNode *parts = BhSiberia_GetParts();
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    const EraSiberiaUpdateBhSiberiaPartNode *sib_part;
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_type;
    u8 type_id;
    s16 leaf_idx;
    s32 ground_y;
    s16 phase_timer;

    if ((actor->flags & BH_SIBERIA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    WaveAnd_062(actor_idx, BH_SIBERIA_SFX_DYING_193);
    type_id = actor->type_id;
    actor_type = &actor_types[type_id];
    sib_part = &parts[parts[parts[actor->root_part_idx].child_idx].sibling_idx];
    leaf_idx = (s16)sib_part->child_idx;

    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    if (gArenaWork_0009 >= ground_y) {
        ground_y = gArenaWork_0009;
    }
    actor->pos_y = BhSiberia_CalcHoverY(ground_y, type_id);

    if ((actor->flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        actor->phase_timer = 0x64;
        CameraAnd_056((s32)actor_idx);
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)actor_type->explosion_scale,
            BH_SIBERIA_BLAST_KIND_6
        );
        WaveAnd_062(actor_idx, BH_SIBERIA_SFX_EXPLODE_10);
        return;
    }

    CameraAnd_057(actor_idx);
    CameraAnd_070(actor_idx, 4U, 0x64);
    if ((actor->anim_flags & BH_SIBERIA_ANIM_FLAG_BIT_0) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    phase_timer = actor->phase_timer;
    actor->yaw = (u16)((actor->yaw - (phase_timer * BH_SIBERIA_SPIN_STEP)) + BH_SIBERIA_SPIN_OFFSET);
    if (phase_timer == 0x32) {
        u16 yaw_angle = actor->yaw;
        f32 sin_val = (f32)(((f64)(f32)sins(yaw_angle) / BH_SIBERIA_FIXED16_SCALE) * 15.0);
        f32 cos_val = (f32)(((f64)(f32)coss(yaw_angle) / BH_SIBERIA_FIXED16_SCALE) * -15.0);
        const EraSiberiaUpdateBhSiberiaPartNode *leaf_part = &parts[leaf_idx];

        CameraAnd_066(
            actor_idx,
            leaf_idx,
            (s16)(leaf_part->pos_x + sib_part->pos_x),
            (s16)(leaf_part->pos_y + sib_part->pos_y),
            (s16)(leaf_part->pos_z + sib_part->pos_z),
            (s8)(s32)sin_val,
            0xF,
            (s8)(s32)cos_val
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
        s16 fx_handle = actor->fx_handle;

        if (fx_handle != BH_SIBERIA_FX_HANDLE_NONE) {
            HudAnd_002(
                actor->pos_x,
                (s16)((actor_type->hud_height_38 / 2) + actor->pos_y),
                actor->pos_z,
                fx_handle
            );
        }
        if ((Core_Routine_037() % 10) == 0) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)(actor_type->explosion_scale / 2),
                BH_SIBERIA_BLAST_KIND_6
            );
        }
    }

    if (actor->phase_timer == 1) {
        s32 final_radius = (s32)((f64)actor_type->explosion_scale * 1.5);

        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)final_radius,
            BH_SIBERIA_BLAST_KIND_6
        );
    }
}

void Siberia_Task_052(u8 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const EraSiberiaUpdateBhSiberiaPartNode *parts = BhSiberia_GetParts();
    const EraSiberiaUpdateBhSiberiaPlayer *player = BhSiberia_GetPlayer();
    const EraSiberiaUpdateBhSiberiaPartNode *sub_part;
    s16 part_a;
    s16 part_b;
    s32 dx;
    s32 dz;
    s32 dist_sq;

    sub_part = &parts[parts[parts[actor->root_part_idx].child_idx].sibling_idx];
    part_a = (s16)sub_part->child_idx;
    part_b = (s16)parts[sub_part->sibling_idx].child_idx;

    WorldGrid_057(actor_idx);
    WorldGrid_061((s32)actor_idx, player->pos_x, player->pos_z);

    dx = actor->pos_x - actor->home_x;
    dz = actor->pos_z - actor->home_z;
    dist_sq = (dx * dx) + (dz * dz);

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_1000) != 0U) {
        actor->phase_timer = (s16)(actor->phase_timer - 1);
        if (((f64)dist_sq > BH_SIBERIA_DIST_SQ_540K) ||
            (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_1000) == 0)) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_1000;
        } else if (actor->phase_timer == 0) {
            actor->phase_timer = 0x32;
            actor->flags ^= BH_SIBERIA_FLAG_BIT_10000;
        }
    } else if ((dist_sq >= BH_SIBERIA_DIST_SQ_360K_INC) ||
               ((actor->anim_flags & BH_SIBERIA_ANIM_FLAG_BIT_0) != 0U)) {
        actor->flags = (actor->flags | BH_SIBERIA_FLAG_CHASE_100) &
                       ~(BH_SIBERIA_FLAG_ATTACK_1000 | BH_SIBERIA_FLAG_HOLD_800 | BH_SIBERIA_FLAG_MOVE_40);
    } else if ((dist_sq >= BH_SIBERIA_DIST_SQ_198K) &&
               (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_1000) != 0)) {
        actor->flags = (actor->flags | BH_SIBERIA_FLAG_BIT_40000 | BH_SIBERIA_FLAG_ATTACK_1000 | BH_SIBERIA_FLAG_HOLD_800) &
                       ~(BH_SIBERIA_FLAG_CHASE_100 | BH_SIBERIA_FLAG_MOVE_40);
        actor->phase_timer = 0x32;
    } else {
        actor->flags = (actor->flags | BH_SIBERIA_FLAG_CHASE_100 | BH_SIBERIA_FLAG_MOVE_40) &
                       ~(BH_SIBERIA_FLAG_ATTACK_1000 | BH_SIBERIA_FLAG_HOLD_800);
    }

    if (((actor->flags & BH_SIBERIA_FLAG_BIT_8000) == 0U) &&
        (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_1000) != 0) &&
        (dist_sq < BH_SIBERIA_DIST_SQ_720K) &&
        (CameraAnd_046(actor_idx, 0, 0x14U) != 0)) {
        actor->attack_mode = 0U;
        actor->flags |= BH_SIBERIA_FLAG_BIT_8000;
        actor->timer = 0x14;
    }

    if ((actor->flags & BH_SIBERIA_FLAG_BIT_8000) != 0U) {
        s16 scene_part = ((actor->flags & BH_SIBERIA_FLAG_BIT_4000000) != 0U) ? part_b : part_a;

        SceneAnd_049(actor_idx, scene_part, 2, &gSiberiaData_0020);
    }

    if (actor->timer != 0) {
        actor->timer = (s16)(actor->timer - 1);
    }
}

void Siberia_Task_053(s32 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[(u8)actor_idx];
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();

    if ((actor->flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)actor_types[actor->type_id].explosion_scale,
            BH_SIBERIA_BLAST_KIND_0
        );
        actor->phase_timer = 0;
    }
}

void Siberia_Task_054(u8 actor_idx, s16 part_a, s16 part_b, s16 part_c) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    s16 part_ids[3];
    u8 seq_step;

    part_ids[0] = part_a;
    part_ids[1] = part_b;
    part_ids[2] = part_c;
    if (actor->attack_mode == 0U) {
        seq_step = (u8)WorldGrid_075(actor_idx, 3U, 5, part_ids, &gSiberiaData_0021);
    } else {
        seq_step = (u8)WorldGrid_075(actor_idx, 3U, 5, part_ids, &gSiberiaData_0022);
    }
    if (seq_step == BH_SIBERIA_STEP054_RESET_SUBSTATE) {
        actor->phase_substate = 0U;
    }
}

void Siberia_Task_055(u8 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_type = &actor_types[actor->type_id];
    s32 accel_scale = ((actor->flags & BH_SIBERIA_FLAG_ACTIVE_MASK) == 0U) ? 4 : 1;
    s16 target_speed;

    WorldGrid_060(actor_idx, &actor->base_yaw);
    if (actor->attack_mode == 0U) {
        target_speed = (s16)(actor_type->target_speed >> 1);
    } else {
        target_speed = actor_type->target_speed;
    }

    if (actor->speed < target_speed) {
        actor->speed = (s16)(actor->speed + (actor_type->speed_step * accel_scale));
    } else {
        actor->speed = (s16)(actor->speed - (actor_type->speed_step * accel_scale));
    }
}

void Siberia_Task_056(u8 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const EraSiberiaUpdateBhSiberiaPartNode *parts = BhSiberia_GetParts();
    const EraSiberiaUpdateBhSiberiaPlayer *player = BhSiberia_GetPlayer();
    s16 root_part_idx = actor->root_part_idx;
    s8 child_idx = parts[root_part_idx].child_idx;
    s16 clamped_y = (s16)(gArenaWork_0009 - BH_SIBERIA_WATER_Y_OFFSET);
    s32 steer_target;

    if (clamped_y < actor->pos_y) {
        actor->pos_y = clamped_y;
    }

    Siberia_Task_054(actor_idx, root_part_idx, (s16)child_idx, (s16)parts[child_idx].child_idx);
    Siberia_Task_055(actor_idx);

    if (gArenaWork_0009 < player->pos_y) {
        actor->flags &= ~BH_SIBERIA_FLAG_TARGET_PLAYER;
        return;
    }

    actor->flags |= BH_SIBERIA_FLAG_TARGET_PLAYER | BH_SIBERIA_FLAG_CHASE_100;
    if ((actor->anim_flags & BH_SIBERIA_ANIM_FLAG_BIT_0) == 0U) {
        s32 dx = actor->pos_x - actor->home_x;
        s32 dz = actor->pos_z - actor->home_z;

        actor->flags &= ~BH_SIBERIA_FLAG_SWEEP_2000;
        if (((dx * dx) + (dz * dz)) < BH_SIBERIA_DIST_SQ_360K) {
            actor->flags |= BH_SIBERIA_FLAG_SWEEP_2000;
            actor->sway_timer = 0x64;
            actor->anim_flags |= BH_SIBERIA_ANIM_FLAG_BIT_0;
            actor->timer = 0;
        }
    } else if (((actor->flags & BH_SIBERIA_FLAG_SWEEP_2000) != 0U) &&
               (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_400) != 0)) {
        CameraAnd_045(actor_idx, 0, 0x20U);
        WaveAnd_062(actor_idx, BH_SIBERIA_SFX_ATTACK_25B);
    }

    if ((actor->sway_timer > 0) && (actor->sway_timer < 0x46)) {
        if ((actor->phase_substate == 0U) || (actor->attack_mode == 1U)) {
            actor->attack_mode = 1U;
        } else {
            actor->attack_mode = 0U;
        }
    } else if ((actor->phase_substate == 0U) || (actor->attack_mode == 0U)) {
        actor->attack_mode = 0U;
    } else {
        actor->attack_mode = 1U;
    }

    steer_target = BuildingsAnd_025(actor_idx, 0xC8, 4);
    if (steer_target >= 0xC9) {
        BuildingsAnd_027(actor_idx, steer_target, 0x640);
    } else {
        BuildingsAnd_027(actor_idx, steer_target, 0x320);
    }

    if (actor->timer != 0) {
        actor->timer = (s16)(actor->timer - 1);
    }
}

void Siberia_Task_057(s32 actor_idx) {
    u8 idx = (u8)actor_idx;
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[idx];
    s16 clamped_y = (s16)(gArenaWork_0009 - BH_SIBERIA_WATER_Y_OFFSET);

    if (clamped_y < actor->pos_y) {
        actor->pos_y = clamped_y;
    }
    CameraAnd_048(idx);
}

void Siberia_Task_058(s32 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actors = BhSiberia_GetActors();
    EraSiberiaUpdateBhSiberiaActor *actor = &actors[(u8)actor_idx];
    const EraSiberiaUpdateBhSiberiaPartNode *parts = BhSiberia_GetParts();
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    s8 child_idx = parts[actor->root_part_idx].child_idx;

    if ((actor->flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        const EraSiberiaUpdateBhSiberiaPartNode *child_part = &parts[child_idx];
        s32 world_x;
        s32 world_y;
        s32 world_z;

        actor->phase_timer = 0x3C;
        WeaponsAnd_070(
            &actor->pos_x,
            child_part->pos_x,
            child_part->pos_y,
            child_part->pos_z,
            &world_x,
            &world_y,
            &world_z
        );
        DestructiblesAnd_035(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            (u16)actor_types[actor->type_id].explosion_scale,
            BH_SIBERIA_BLAST_KIND_0
        );
        CameraAnd_065((s16)child_idx);
        actor->speed = (s16)(actor->speed >> 3);
        return;
    }

    {
        s16 parent_idx = (s16)actor->parent_idx;
        s16 ground_unused;

        WeaponsAnd_001(actor->pos_x, actor->pos_z, &ground_unused);
        actor->pos_y = (s16)(actor->pos_y - 2);
        actor->rot_y = (s16)(actor->rot_y + 0xDC);
        actor->rot_x = (s16)(actor->rot_x + 0x8C);
        if (actor->phase_timer == 1) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)actor_types[actor->type_id].explosion_scale,
                BH_SIBERIA_BLAST_KIND_0
            );
            if (parent_idx != BH_SIBERIA_ACTOR_NONE) {
                EraSiberiaUpdateBhSiberiaActor *parent = &actors[parent_idx];

                if (parent->type_id == BH_SIBERIA_PARENT_TYPE_26) {
                    parent->child_count = (u8)(parent->child_count - 1U);
                }
            }
        }
    }
}

void Siberia_Task_059(u8 actor_idx) {
    EraSiberiaUpdateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const EraSiberiaUpdateBhSiberiaPartNode *parts = BhSiberia_GetParts();
    const EraSiberiaUpdateBhSiberiaActorTypeInfo *actor_types = BhSiberia_GetActorTypes();
    const EraSiberiaUpdateBhSiberiaPlayer *player = BhSiberia_GetPlayer();
    void *attack_fn_raw = CameraAnd_045;
    BhSiberiaAttackStartFn attack_start_fn = attack_fn_raw;
    s16 root_part_idx = actor->root_part_idx;
    const EraSiberiaUpdateBhSiberiaPartNode *root_part = &parts[(u8)root_part_idx];
    s8 part_a_idx = root_part->child_idx;
    u8 sib_a_idx = (u8)parts[(u8)part_a_idx].sibling_idx;
    const EraSiberiaUpdateBhSiberiaPartNode *sib_a_part = &parts[sib_a_idx];
    s8 part_b_idx = sib_a_part->child_idx;
    s8 part_c_idx = parts[sib_a_part->sibling_idx].child_idx;
    s16 type_id = (s16)actor->type_id;
    s32 dx = actor->pos_x - actor->home_x;
    s32 dz = actor->pos_z - actor->home_z;
    s32 range_param = 0x190;

    if ((actor->flags & BH_SIBERIA_FLAG_DIVE_4000) == 0U) {
        s32 dist_sq = (dx * dx) + (dz * dz);

        if ((dist_sq >= BH_SIBERIA_DIST_SQ_1210K) &&
            (dist_sq < BH_SIBERIA_DIST_SQ_1250K) &&
            (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_400) != 0) &&
            (player->pos_y >= gArenaWork_0009) &&
            (((s32)actor_types[type_id].max_health / 4) < actor->health)) {
            if ((Core_Routine_037() % 2) != 0) {
                actor->dive_timer = 0x78;
                actor->phase_substate = 0U;
                actor->flags |= BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_SWEEP_2000;
                actor->timer = 0;
            }
        } else if ((dist_sq < BH_SIBERIA_DIST_SQ_360K) &&
                   ((actor->flags & BH_SIBERIA_FLAG_CHARGING) == 0U) &&
                   (actor->speed > 0)) {
            actor->flags |= BH_SIBERIA_FLAG_CHARGING | BH_SIBERIA_FLAG_SWEEP_2000;
            actor->charge_timer = 0x64U;
            actor->timer = 0;
        }
    }

    if ((actor->flags & BH_SIBERIA_FLAG_SWEEP_2000) != 0U) {
        if (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_800) != 0) {
            s16 parts_pair[2];

            parts_pair[0] = (s16)(u8)part_b_idx;
            parts_pair[1] = (s16)(u8)part_c_idx;
            if ((actor->flags & BH_SIBERIA_FLAG_DIVE_4000) != 0U) {
                if (actor->dive_timer < 0x78) {
                    if ((u8)WorldGrid_075(actor_idx, 2U, 2, parts_pair, &gSiberiaData_0023) ==
                        BH_SIBERIA_STEP059_COMPLETE) {
                        actor->phase_substate = 0U;
                    }
                    CameraAnd_045(actor_idx, 0, 0x20U);
                }
            } else {
                if (((actor->flags & BH_SIBERIA_FLAG_BIT_8000) == 0U) &&
                    (player->pos_y >= gArenaWork_0009) &&
                    (attack_start_fn(actor_idx, 1, 0x20U) != 0)) {
                    actor->phase_substate = 0U;
                    actor->flags |= BH_SIBERIA_FLAG_BIT_8000;
                }
                if ((actor->flags & BH_SIBERIA_FLAG_BIT_8000) != 0U) {
                    if ((u8)WorldGrid_075(actor_idx, 2U, 2, parts_pair, &gSiberiaData_0024) ==
                        BH_SIBERIA_STEP059_COMPLETE) {
                        actor->flags &= ~(BH_SIBERIA_FLAG_BIT_8000 | BH_SIBERIA_FLAG_SWEEP_2000);
                    }
                    actor->timer = 0x14;
                }
            }
        }
        range_param = 0x15E;
    }

    if ((actor->flags & BH_SIBERIA_FLAG_DIVE_4000) != 0U) {
        s16 next_speed = (s16)(actor->speed - 0xA0);

        CameraAnd_036(actor_idx, (s16)(u8)root_part_idx);
        actor->rot_y = (s16)root_part->rot_y;
        actor->speed = (next_speed < 0) ? 0 : next_speed;
        if ((actor->dive_timer == 0) ||
            (((dx * dx) + (dz * dz)) < BH_SIBERIA_DIST_SQ_360K) ||
            (((s32)actor_types[type_id].max_health / 4) >= actor->health)) {
            actor->flags &= ~(BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_SWEEP_2000);
        }
        range_param = 0xC8;
    }

    SceneAnd_057(
        actor_idx,
        BuildingsAnd_025(actor_idx, range_param, 4),
        BH_SIBERIA_SCENE_SCALE_BITS,
        (s16)(u8)part_a_idx
    );

    if (actor->dive_timer != 0) {
        actor->dive_timer = (s8)(actor->dive_timer - 1);
    }

    if (actor->charge_timer != 0U) {
        actor->charge_timer = (u8)(actor->charge_timer - 1U);
    } else {
        actor->flags &= ~BH_SIBERIA_FLAG_CHARGING;
    }

    if (actor->timer != 0) {
        actor->timer = (s16)(actor->timer - 1);
    }
}
