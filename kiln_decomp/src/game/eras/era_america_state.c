/* America era multi-part enemy kinematics, emergence/submersion state machine, and ground/particle effects. */
#include "game_api.h"
#include "eras/era_america_state.h"

STATIC_ASSERT(sizeof(EraAmericaStateBhAmericaActor) == 0x50, "BhAmericaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraAmericaStateBhAmericaPart) == 0x10, "BhAmericaPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhAmericaActorType) == 0x68, "BhAmericaActorType must be 0x68 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraAmericaStateBhAmericaActor *BhAmerica_GetActors(void) {
    void *raw = &gBhState_0007;
    EraAmericaStateBhAmericaActor *actors = raw;
    return actors;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static EraAmericaStateBhAmericaPart *BhAmerica_GetParts(void) {
    void *raw = &gArenaWork_0002;
    EraAmericaStateBhAmericaPart *parts = raw;
    return parts;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static BhAmericaActorType *BhAmerica_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;
    BhAmericaActorType *types = raw;
    return types;
}

/* Converts the guest address in gBhState_0019 to a player view pointer without pointer casts. */
static EraAmericaStateBhAmericaPlayerView *BhAmerica_GetActivePlayer(void) {
    BhAmericaAddrConv conv = { 0 };
    EraAmericaStateBhAmericaPlayerView *player;

    conv.addr = (uintptr_t)gBhState_0019;
    player = conv.ptr;
    return player;
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f32 BhAmerica_SinNorm(u16 angle) {
    return (f32)((f64)(f32)sins(angle) / BH_AMERICA_FIXED16_SCALE);
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f32 BhAmerica_CosNorm(u16 angle) {
    return (f32)((f64)(f32)coss(angle) / BH_AMERICA_FIXED16_SCALE);
}

/* Detaches a two-part limb chain from the actor along the given yaw angle. */
static void BhAmerica_DetachPartPair(
    u8 actor_idx,
    const EraAmericaStateBhAmericaPart *parts,
    s16 outer_part,
    s16 inner_part,
    s16 base_part_a,
    s16 base_part_b,
    u16 outer_angle,
    u16 inner_angle
) {
    s8 vx_outer = (s8)(s32)((f64)BhAmerica_SinNorm(outer_angle) * 15.0);
    s8 vz_outer = (s8)(s32)((f64)BhAmerica_CosNorm(outer_angle) * -15.0);
    s8 vx_inner;
    s8 vz_inner;

    CameraAnd_066(
        actor_idx,
        outer_part,
        (s16)(parts[outer_part].offset_x + parts[base_part_a].offset_x + parts[base_part_b].offset_x),
        (s16)(parts[outer_part].offset_y + parts[base_part_a].offset_y + parts[base_part_b].offset_y),
        (s16)(parts[outer_part].offset_z + parts[base_part_a].offset_z + parts[base_part_b].offset_z),
        vx_outer,
        0xF,
        vz_outer
    );

    vx_inner = (s8)(s32)((f64)BhAmerica_SinNorm(inner_angle) * 15.0);
    vz_inner = (s8)(s32)((f64)BhAmerica_CosNorm(inner_angle) * -15.0);

    CameraAnd_066(
        actor_idx,
        inner_part,
        (s16)(parts[base_part_b].offset_x + parts[base_part_a].offset_x),
        (s16)(parts[base_part_b].offset_y + parts[base_part_a].offset_y),
        (s16)(parts[base_part_b].offset_z + parts[base_part_a].offset_z),
        vx_inner,
        0xF,
        vz_inner
    );
}

/* Detaches a single articulated part relative to its parent base part. */
static void BhAmerica_DetachSinglePart(
    u8 actor_idx,
    const EraAmericaStateBhAmericaPart *parts,
    s16 part_idx,
    s16 parent_idx,
    u16 angle
) {
    s8 vx = (s8)(s32)((f64)BhAmerica_SinNorm(angle) * 15.0);
    s8 vz = (s8)(s32)((f64)BhAmerica_CosNorm(angle) * -15.0);

    CameraAnd_066(
        actor_idx,
        part_idx,
        (s16)(parts[part_idx].offset_x + parts[parent_idx].offset_x),
        (s16)(parts[part_idx].offset_y + parts[parent_idx].offset_y),
        (s16)(parts[part_idx].offset_z + parts[parent_idx].offset_z),
        vx,
        0xF,
        vz
    );
}

void America_Task_036(u8 actor_idx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    EraAmericaStateBhAmericaPart *parts = BhAmerica_GetParts();
    BhAmericaActorType *types = BhAmerica_GetActorTypes();
    s16 part_ids[11];
    s8 part_0;
    s8 part_1_child;
    s8 part_1_sib;
    s8 part_2_child;
    s8 part_2_sib;
    s8 part_3_child;
    s8 part_3_sib;
    s8 part_4_from_2c;
    s8 part_4_from_3c;
    s8 part_4_from_3s;
    s8 part_5_from_4s;
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s8 grid_step;

    if ((actor->flags & BH_AMERICA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((actor->flags & BH_AMERICA_FLAG_INITIALIZED) == 0U) {
        actor->anim_frame = 0U;
        actor->slot_4b = 0U;
        actor->state_timer = 0x7D00;
        WaveAnd_062(actor_idx, 0x10);
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, types[actor->type_id].debris_id, 0U);
        return;
    }

    part_0 = parts[actor->part_root].child_idx;
    part_1_child = parts[part_0].child_idx;
    part_1_sib = parts[part_0].sibling_idx;
    part_2_child = parts[part_1_sib].child_idx;
    part_2_sib = parts[part_1_sib].sibling_idx;
    part_3_child = parts[part_2_sib].child_idx;
    part_3_sib = parts[part_2_sib].sibling_idx;
    part_4_from_2c = parts[part_2_child].child_idx;
    part_4_from_3c = parts[part_3_child].child_idx;
    part_4_from_3s = parts[part_3_sib].child_idx;
    part_5_from_4s = parts[part_4_from_3s].child_idx;

    part_ids[0] = (s16)part_0;
    part_ids[1] = (s16)part_1_child;
    part_ids[2] = (s16)part_1_sib;
    part_ids[3] = (s16)part_2_child;
    part_ids[4] = (s16)part_4_from_2c;
    part_ids[5] = (s16)part_2_sib;
    part_ids[6] = (s16)part_3_child;
    part_ids[7] = (s16)part_4_from_3c;
    part_ids[8] = (s16)part_3_sib;
    part_ids[9] = (s16)part_4_from_3s;
    part_ids[10] = (s16)part_5_from_4s;

    if (actor->state_timer >= 0x3D) {
        CameraAnd_049(actor_idx, -0xC8);
        grid_step = WorldGrid_075(actor_idx, 0xB, 6, part_ids, &gAmericaData_0011);
        switch (grid_step) {
        case BH_AMERICA_GRID_STEP_2:
            BhAmerica_DetachPartPair(
                actor_idx,
                parts,
                (s16)part_4_from_3c,
                (s16)part_3_child,
                (s16)part_2_sib,
                (s16)part_3_child,
                (u16)(actor->rot_y + BH_AMERICA_ANGLE_OCTANT_3),
                (u16)(actor->rot_y + BH_AMERICA_ANGLE_HALF)
            );
            break;
        case BH_AMERICA_GRID_STEP_3:
            BhAmerica_DetachPartPair(
                actor_idx,
                parts,
                (s16)part_4_from_2c,
                (s16)part_2_child,
                (s16)part_1_sib,
                (s16)part_2_child,
                (u16)(actor->rot_y + BH_AMERICA_ANGLE_OCTANT_1),
                (u16)actor->rot_y
            );
            break;
        case BH_AMERICA_GRID_STEP_5: {
            u16 launch_angle = (u16)(actor->rot_y + BH_AMERICA_ANGLE_QUARTER);
            s8 vx;
            s8 vz;

            types[actor->type_id].param_2e = 0x64;
            types[actor->type_id].param_30 = 0x8C;
            WeaponsAnd_070(
                &actor->pos_x,
                parts[part_0].offset_x,
                (s16)(parts[part_0].offset_y - 0xA),
                (s16)(parts[part_0].offset_z + 0x28),
                &world_x,
                &world_y,
                &world_z
            );
            CameraAnd_040(
                actor_idx,
                1,
                world_x,
                PlayerControl_012((s16)world_x, (s16)world_z) >> 8,
                world_z
            );
            types[actor->type_id].param_2e = 0x55;
            types[actor->type_id].param_30 = 0xD2;
            vx = (s8)(s32)((f64)BhAmerica_SinNorm(launch_angle) * 5.0);
            vz = (s8)(s32)((f64)BhAmerica_CosNorm(launch_angle) * -5.0);
            CameraAnd_066(
                actor_idx,
                (s16)part_0,
                parts[part_0].offset_x,
                parts[part_0].offset_y,
                parts[part_0].offset_z,
                vx,
                5,
                vz
            );
            break;
        }
        case BH_AMERICA_GRID_STEP_6:
            actor->state_timer = 0x3C;
            break;
        default:
            break;
        }
        return;
    }

    actor->rot_z = (s16)(actor->rot_z + 0x4B);
    parts[part_5_from_4s].rot_z = (u16)(parts[part_5_from_4s].rot_z + 0x78U);
    actor->timer_12 = 0;
    WaveAnd_062(actor_idx, 0x12);

    if ((actor->state_timer >= 0xB) && ((actor->state_timer % 6) == 0) && ((gBhConst_0001 & 3) != 0)) {
        u16 burst_angle = (u16)(actor->rot_y + BH_AMERICA_ANGLE_QUARTER);
        f32 sin_dir;
        f32 cos_neg;

        WeaponsAnd_070(
            &actor->pos_x,
            parts[part_0].offset_x,
            (s16)(parts[part_0].offset_y - 0x8000),
            parts[part_0].offset_z,
            &world_x,
            &world_y,
            &world_z
        );
        sin_dir = BhAmerica_SinNorm(burst_angle);
        cos_neg = -BhAmerica_CosNorm(burst_angle);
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

    if (actor->state_timer == 1) {
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, types[actor->type_id].debris_id, 6U);
    }
}

void America_Task_037(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    EraAmericaStateBhAmericaPart *parts = BhAmerica_GetParts();
    BhAmericaActorType *types = BhAmerica_GetActorTypes();
    EraAmericaStateBhAmericaPlayerView *player = BhAmerica_GetActivePlayer();
    s8 part_a;
    s8 part_b;
    s8 part_c;
    s8 part_d;
    s8 part_e;
    s32 fx_x;
    s32 fx_y;
    s32 fx_z;
    s16 rand_x;
    s32 ground_y;
    s32 rand_z;

    if ((actor->flags & BH_AMERICA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((actor->flags & BH_AMERICA_FLAG_INITIALIZED) == 0U) {
        actor->anim_frame = 0U;
        actor->slot_4b = 0U;
        actor->state_timer = 0x50;
        CameraAnd_056((s32)actor_idx);
        actor->anim_frame = 0U;
        actor->flags |= BH_AMERICA_FLAG_ATTACK_ACTIVE;
        WaveAnd_062(actor_idx, 0x10);
        return;
    }

    part_a = parts[actor->part_root].child_idx;
    part_b = parts[part_a].sibling_idx;
    part_c = parts[part_b].sibling_idx;
    part_d = parts[part_b].child_idx;
    part_e = parts[part_c].child_idx;

    CameraAnd_057(actor_idx);
    CameraAnd_071((s32)actor_idx, (s16)part_a, 0xBB8, 0x3E8, 0, -0xFA0, 0x7D0, 4, 0xA);
    WaveAnd_062(actor_idx, 0x137);

    if (America_Task_033(
            (s32)actor_idx,
            (s32)CameraAnd_012(&player->pos_x, &actor->pos_x),
            (s16)part_a,
            (s16)part_b,
            (s16)part_d,
            (s16)part_c,
            (s16)part_e
        ) == BH_AMERICA_GRID_STEP_5) {
        actor->anim_frame = 0U;
        actor->flags |= BH_AMERICA_FLAG_ATTACK_ACTIVE;
    }

    if (actor->state_timer == 0x28) {
        BhAmerica_DetachSinglePart(
            actor_idx,
            parts,
            (s16)part_e,
            (s16)part_c,
            (u16)(actor->rot_y + BH_AMERICA_ANGLE_HALF)
        );
    }

    if (actor->state_timer == 0x14) {
        BhAmerica_DetachSinglePart(
            actor_idx,
            parts,
            (s16)part_d,
            (s16)part_b,
            (u16)actor->rot_y
        );
    }

    if ((actor->state_timer & 7) == 0) {
        WeaponsAnd_071(&actor->pos_x, 1, &fx_x, &fx_y, &fx_z);
        HudAnd_070((s16)fx_x, (s16)fx_y, (s16)fx_z, 0x3E8, 0xFFU, 0xFFU, 0xFFU);
        rand_x = (s16)(((Core_Routine_037() % 200) + actor->pos_x) - 0x64);
        ground_y = PlayerControl_012(rand_x, (s16)fx_z) >> 8;
        rand_z = ((Core_Routine_037() % 200) + actor->pos_z) - 0x64;
        CameraAnd_040(actor_idx, 0, (s32)rand_x, ground_y, rand_z);
    }

    if (actor->state_timer == 1) {
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, types[actor->type_id].debris_id, 6U);
    }
}

void America_Task_038(u8 actor_idx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    EraAmericaStateBhAmericaPart *parts = BhAmerica_GetParts();
    BhAmericaActorType *types = BhAmerica_GetActorTypes();
    EraAmericaStateBhAmericaPlayerView *player = BhAmerica_GetActivePlayer();
    s16 part_root = actor->part_root;
    u8 type_id = actor->type_id;
    s8 part_child = parts[part_root].child_idx;
    s8 part_sib = parts[(u8)part_child].sibling_idx;
    s32 dx = actor->pos_x - actor->home_x;
    s32 dz = actor->pos_z - actor->home_z;
    s32 move_range = 0x226;

    if ((actor->flags & BH_AMERICA_FLAG_CHARGING) == 0U) {
        s32 dist_sq = (dx * dx) + (dz * dz);

        if ((dist_sq >= BH_AMERICA_DIST_SQ_MIN) &&
            (dist_sq < BH_AMERICA_DIST_SQ_MAX) &&
            (CameraAnd_014(actor_idx, 0x400U) != 0) &&
            (actor->pos_y >= player->pos_y) &&
            (((s32)types[type_id].max_health / 4) < actor->health)) {
            if ((Core_Routine_037() % 2) != 0) {
                actor->sub_timer = 0x78;
                actor->anim_frame = 0U;
                actor->flags |= BH_AMERICA_FLAG_CHARGING | BH_AMERICA_FLAG_AIRBORNE;
                actor->cooldown_1e = 0;
            }
        } else if ((dist_sq < BH_AMERICA_DIST_SQ_CLOSE) &&
                   ((actor->flags & BH_AMERICA_FLAG_LUNGE_COOLDOWN) == 0U)) {
            if (actor->timer_12 > 0) {
                actor->flags |= BH_AMERICA_FLAG_LUNGE_COOLDOWN | BH_AMERICA_FLAG_AIRBORNE;
                actor->ai_state = BH_AMERICA_AI_LUNGE;
                actor->cooldown_1e = 0;
            }
        }
    }

    if ((actor->flags & BH_AMERICA_FLAG_AIRBORNE) != 0U) {
        if (CameraAnd_014(actor_idx, 0x800U) != 0) {
            if ((actor->flags & BH_AMERICA_FLAG_CHARGING) != 0U) {
                if (actor->sub_timer < 0x78) {
                    void *move_raw = CameraAnd_045;
                    BhAmericaMoveQueryFn move_fn = move_raw;
                    s16 part_id = (s16)(u8)part_sib;
                    s8 step = WorldGrid_075(actor_idx, 1, 2, &part_id, &gAmericaData_0012);

                    if (move_fn(actor_idx, 0, 0x10U) != 0) {
                        actor->cooldown_1e = 0x3E8;
                    }
                    if ((u8)step == BH_AMERICA_GRID_STEP_2) {
                        actor->anim_frame = 0U;
                        actor->cooldown_1e = 0;
                    }
                }
            } else {
                if ((player->pos_y + 0x32) < actor->pos_y) {
                    CameraAnd_045(actor_idx, 1, 0x20U);
                }
                actor->cooldown_1e = 0x3E8;
                actor->flags &= ~BH_AMERICA_FLAG_AIRBORNE;
            }
        }
        move_range = 0x1C2;
    }

    if ((actor->flags & BH_AMERICA_FLAG_CHARGING) != 0U) {
        s16 next_timer = (s16)(actor->timer_12 - 0xA0);

        CameraAnd_036(actor_idx, part_root);
        actor->rot_z = (s16)parts[part_root].rot_z;
        actor->timer_12 = (next_timer < 0) ? 0 : next_timer;
        move_range = 0x12C;

        if ((actor->sub_timer == 0) ||
            (((dx * dx) + (dz * dz)) < BH_AMERICA_DIST_SQ_CLOSE) ||
            (actor->pos_y < (player->pos_y - 0x32)) ||
            (((s32)types[type_id].max_health / 4) >= actor->health)) {
            actor->flags &= ~(BH_AMERICA_FLAG_CHARGING | BH_AMERICA_FLAG_AIRBORNE);
        }
    }

    SceneAnd_057(actor_idx, BuildingsAnd_025(actor_idx, move_range, 4), BH_AMERICA_SCENE_BLEND_PARAM, (s16)(u8)part_child);

    if (actor->sub_timer != 0) {
        actor->sub_timer--;
    }
    if (actor->ai_state != 0U) {
        actor->ai_state--;
    } else {
        actor->flags &= ~BH_AMERICA_FLAG_LUNGE_COOLDOWN;
    }
    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e--;
    }
}

void America_Task_039(u8 actor_idx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];

    WaveAnd_062(actor_idx, 0x1C);
    CameraAnd_047(actor_idx);
    actor->flags &= ~BH_AMERICA_FLAG_LUNGE_COOLDOWN;
}

void America_Task_040(u8 actor_idx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    s16 height_offset = actor->height_offset;
    s32 ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    f32 raw_tilt_angle;
    u16 tilt_angle;
    s16 tilt_sin;
    s16 player_dist;
    s32 surface_threshold;

    actor->pos_y = (s16)(height_offset + ground_y + 0x2D);
    actor->rot_z = 0;

    raw_tilt_angle = ((f32)height_offset / (f32)BH_AMERICA_MIN_DEPTH) * (f32)BH_AMERICA_FIXED16_SCALE;
    tilt_angle = (raw_tilt_angle >= 0.0f) ? (u16)(u32)raw_tilt_angle : 0xFFFFU;
    tilt_sin = sins(tilt_angle);

    if (actor->ai_state == BH_AMERICA_AI_RISING) {
        actor->rot_z = (s16)(s32)(-(f32)((f64)(f32)tilt_sin / BH_AMERICA_FIXED16_SCALE) * 6000.0f);
    } else {
        actor->rot_z = (s16)(s32)((f32)((f64)(f32)tilt_sin / BH_AMERICA_FIXED16_SCALE) * 6000.0f);
    }

    player_dist = CameraAnd_012(&actor->pos_x, &BhAmerica_GetActivePlayer()->pos_x);
    if ((player_dist >= 0x709) || ((actor->status_47 & BH_AMERICA_STATUS_RESET_TIMER) != 0U)) {
        actor->flags = (actor->flags | BH_AMERICA_FLAG_MODE_0100) & ~(BH_AMERICA_FLAG_MODE_0800 | BH_AMERICA_FLAG_MODE_0040);
    } else if (player_dist >= 0x5DD) {
        actor->flags = (actor->flags | BH_AMERICA_FLAG_MODE_0800) & ~(BH_AMERICA_FLAG_MODE_0100 | BH_AMERICA_FLAG_MODE_0040);
    } else {
        actor->flags = (actor->flags | BH_AMERICA_FLAG_MODE_0100 | BH_AMERICA_FLAG_MODE_0040) & ~BH_AMERICA_FLAG_MODE_0800;
    }

    if ((actor->sub_timer == 0) &&
        (actor->pos_y < (ground_y - 0xC8)) &&
        (player_dist < 0x708) &&
        (player_dist >= 0x259)) {
        actor->ai_state = BH_AMERICA_AI_SURFACED;
    }

    if ((actor->status_47 & BH_AMERICA_STATUS_RESET_TIMER) != 0U) {
        actor->state_timer = 0x3C;
    }

    if (actor->height_offset == BH_AMERICA_MIN_DEPTH) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    surface_threshold = ground_y - 0x96;
    if (((surface_threshold >= actor->pos_y) && ((gBhState_0017 % 20U) == 0U)) ||
        ((surface_threshold < actor->pos_y) && ((gBhState_0017 & 3U) == 0U))) {
        u16 facing_angle = (u16)(actor->rot_y + BH_AMERICA_ANGLE_QUARTER);
        f32 sin_dir = BhAmerica_SinNorm(facing_angle);
        f32 cos_neg = -BhAmerica_CosNorm(facing_angle);
        f32 offset_x = sin_dir * 250.0f;
        f32 offset_z = cos_neg * 250.0f;
        s16 fx_x = (s16)(s32)((f32)actor->pos_x + offset_x);
        s16 fx_z = (s16)(s32)((f32)actor->pos_z + offset_z);

        DestructiblesAnd_028(fx_x, (s16)ground_y, fx_z, 0x64, 0xF, 0, 0x32U, 0xFFU, 0xA6U, 0x85U, 0x2FU);
        if (surface_threshold < actor->pos_y) {
            WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, 3.0f);
            HudAnd_011(
                fx_x,
                (s16)ground_y,
                fx_z,
                (s8)(s32)(-sin_dir * 127.0f),
                0x7F,
                (s8)(s32)(-cos_neg * 127.0f),
                0x64U,
                0xFFU,
                0x28U,
                0x14U,
                0x6AU,
                0x53U,
                0U
            );
        }
    }

    if (surface_threshold < actor->pos_y) {
        WaveAnd_062(actor_idx, 0x12D);
    }
    if (actor->state_timer != 0) {
        actor->state_timer--;
    }
}

void America_Task_041(u8 actor_idx, s16 p1, s16 p2, s16 p3, s16 p4, s16 p5, s16 p6, s16 p7) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    s16 part_ids[7];
    s8 grid_step;

    if ((actor->flags & BH_AMERICA_FLAG_ATTACK_ACTIVE) == 0U) {
        return;
    }

    part_ids[0] = p1;
    part_ids[1] = p2;
    part_ids[2] = p3;
    part_ids[3] = p4;
    part_ids[4] = p5;
    part_ids[5] = p6;
    part_ids[6] = p7;

    grid_step = WorldGrid_075(actor_idx, 7, 7, part_ids, &gAmericaData_0013);
    if ((u8)grid_step == BH_AMERICA_GRID_STEP_4) {
        actor->cooldown_1e = 0;
        if (CameraAnd_014(actor_idx, 0x800U) != 0) {
            CameraAnd_046(actor_idx, 0, 0xAU);
        } else {
            CameraAnd_045(actor_idx, 0, 0xAU);
        }
        WaveAnd_062(actor_idx, 0x12F);
    }

    if ((u8)grid_step == BH_AMERICA_GRID_STEP_7) {
        if (actor->state_timer >= 0x29) {
            actor->anim_frame = 0U;
            return;
        }
        actor->flags &= ~BH_AMERICA_FLAG_ATTACK_ACTIVE;
    }
}

void America_Task_042(u8 actor_idx, s16 p1, s16 p2, s16 p3, s16 p4, s16 p5, s16 p6, s16 p7) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    s16 part_ids[7];

    if ((actor->flags & BH_AMERICA_FLAG_AIRBORNE) == 0U) {
        return;
    }

    part_ids[0] = p1;
    part_ids[1] = p2;
    part_ids[2] = p3;
    part_ids[3] = p4;
    part_ids[4] = p5;
    part_ids[5] = p6;
    part_ids[6] = p7;

    if ((u8)WorldGrid_075(actor_idx, 7, 3, part_ids, &gAmericaData_0014) == BH_AMERICA_GRID_STEP_3) {
        actor->flags &= ~BH_AMERICA_FLAG_AIRBORNE;
    }
}

void America_Task_043(s16 actor_idx, s32 heavy_fx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    s32 ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    f32 dir_x;
    f32 dir_y;
    f32 dir_z;
    s16 trail_x;
    s16 trail_y;
    s16 trail_z;

    if ((actor->pos_y < (ground_y - 0xC8)) || (actor->height_offset == 0)) {
        return;
    }

    WaveAnd_062((u8)actor_idx, 0x12E);

    dir_x = (f32)(actor->pos_x / 4) - gBhConstFlt_0062;
    dir_y = 0.0f;
    dir_z = (f32)(actor->pos_z / 4) - gBhConstFlt_0064;
    guNormalize(&dir_x, &dir_y, &dir_z);

    dir_x *= 200.0f;
    dir_z *= 200.0f;

    trail_x = (s16)((f32)actor->pos_x - dir_x);
    trail_z = (s16)((f32)actor->pos_z - dir_z);
    trail_y = (s16)((PlayerControl_012(trail_x, trail_z) >> 8) + 0x32);

    if ((gBhState_0017 % 6U) == 0U) {
        s16 color_jitter = (s16)(Core_Routine_037() % 30);
        s16 size_jitter = (s16)Core_Routine_037();
        s32 life_rand = Core_Routine_037();
        s8 particle_life = (heavy_fx != 0) ? (s8)((life_rand % 20) + 0xA) : (s8)((life_rand % 10) + 5);
        u8 particle_alpha = (heavy_fx != 0) ? 0xC8U : 0xB4U;
        f32 wave_scale = (heavy_fx != 0) ? 3.0f : 2.0f;

        DestructiblesAnd_028(
            trail_x,
            trail_y,
            trail_z,
            (s16)(((s32)(u16)size_jitter % 100) + 0x12C),
            particle_life,
            0,
            0x32U,
            particle_alpha,
            (u8)(color_jitter + 0x88),
            (u8)(color_jitter + 0x67),
            (u8)(color_jitter + 0x11)
        );
        WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, wave_scale);
    }

    if (((gBhState_0017 & 1U) == 0U) && (heavy_fx != 0)) {
        u16 burst_angle = (u16)(actor->rot_y + BH_AMERICA_ANGLE_QUARTER);
        f32 sin_dir = BhAmerica_SinNorm(burst_angle);
        f32 cos_neg = -BhAmerica_CosNorm(burst_angle);

        HudAnd_011(
            trail_x,
            trail_y,
            trail_z,
            (s8)(s32)(sin_dir * 127.0f),
            0x7F,
            (s8)(s32)(cos_neg * 127.0f),
            0x64U,
            0xFFU,
            0x50U,
            0x14U,
            0x6AU,
            0x53U,
            0U
        );
    }
}

void America_Task_044(u8 actor_idx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    EraAmericaStateBhAmericaPart *parts = BhAmerica_GetParts();
    EraAmericaStateBhAmericaPlayerView *player = BhAmerica_GetActivePlayer();
    s8 part_0 = parts[actor->part_root].child_idx;
    s8 part_1 = parts[part_0].child_idx;
    s8 part_2 = parts[part_1].child_idx;
    s8 part_3 = parts[part_2].child_idx;
    s8 part_4 = parts[part_3].child_idx;
    s8 part_5 = parts[part_3].sibling_idx;
    s8 part_6 = parts[part_5].child_idx;
    s32 ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    s16 player_dist = CameraAnd_012(&actor->pos_x, &player->pos_x);

    actor->rot_z = -0x7D0;
    actor->pos_y = (s16)(actor->height_offset + ground_y + 0x82);
    WorldGrid_061((s32)actor_idx, player->pos_x, player->pos_z);

    actor->angle_2a = actor->rot_y;
    actor->angle_0e = actor->rot_y;

    America_Task_041(actor_idx, (s16)part_0, (s16)part_1, (s16)part_2, (s16)part_3, (s16)part_4, (s16)part_5, (s16)part_6);
    America_Task_042(actor_idx, (s16)part_0, (s16)part_1, (s16)part_2, (s16)part_3, (s16)part_4, (s16)part_5, (s16)part_6);

    if ((actor->status_47 & BH_AMERICA_STATUS_PUSH_PLAYER) != 0U) {
        f32 dx = (f32)(player->pos_x - actor->pos_x);
        f32 dz = (f32)(player->pos_z - actor->pos_z);
        s16 turn_angle = Core_Routine_035(dx, dz);
        s16 abs_angle = ABS(turn_angle);

        VehiclePhysics_035(&player->pos_x, (u16)abs_angle, 0, 50.0f);
    }

    if (actor->ai_state == BH_AMERICA_AI_SURFACED) {
        if (actor->height_offset == -0xC8) {
            actor->anim_frame = 0U;
            actor->flags |= BH_AMERICA_FLAG_ATTACK_ACTIVE;
        }
        if (actor->height_offset == 0) {
            actor->timer_12 = 0;
            actor->flags &= ~BH_AMERICA_FLAG_EMERGED;
            if (actor->state_timer != 0) {
                actor->state_timer--;
            } else {
                actor->ai_state = BH_AMERICA_AI_RETREATING;
                actor->flags |= BH_AMERICA_FLAG_AIRBORNE;
                actor->anim_frame = 0U;
            }
        } else {
            actor->flags = (actor->flags | BH_AMERICA_FLAG_MODE_0100) & ~(BH_AMERICA_FLAG_MODE_0800 | BH_AMERICA_FLAG_MODE_0040);
            if ((player_dist < 0x5DD) && (player_dist >= 0x12D)) {
                actor->height_offset = (s16)(actor->height_offset + 0xF);
                if (actor->height_offset >= 0) {
                    actor->height_offset = 0;
                }
            }
            actor->state_timer = 0x50;
        }
    }

    if (actor->ai_state == BH_AMERICA_AI_RETREATING) {
        actor->flags = (actor->flags | BH_AMERICA_FLAG_MODE_0040) & ~(BH_AMERICA_FLAG_MODE_0800 | BH_AMERICA_FLAG_MODE_0100);
    }

    America_Task_043((s16)actor_idx, 1);

    if (player_dist < 0x12C) {
        actor->ai_state = BH_AMERICA_AI_RETREATING;
    }
}

void America_Task_045(u8 actor_idx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];

    actor->flags |= BH_AMERICA_FLAG_STATE_ACTIVE;

    switch (actor->ai_state) {
    case BH_AMERICA_AI_RISING:
        actor->flags |= BH_AMERICA_FLAG_EMERGED;
        if (actor->type_id == BH_AMERICA_TYPE_SURFACED) {
            WorldGrid_021((s8)actor->part_root);
            actor->part_root = BH_AMERICA_DETACH_PART_NONE;
            actor->type_id = BH_AMERICA_TYPE_SUBMERGED;
        }
        actor->height_offset = (s16)(actor->height_offset + 0xA);
        if (actor->height_offset >= 0) {
            actor->height_offset = 0;
            actor->ai_state = BH_AMERICA_AI_DESCENDING;
            actor->state_timer = 0x3C;
            if (actor->sub_timer != 0) {
                actor->sub_timer--;
            }
        }
        break;
    case BH_AMERICA_AI_DESCENDING:
        actor->flags |= BH_AMERICA_FLAG_EMERGED;
        if (actor->type_id == BH_AMERICA_TYPE_SURFACED) {
            WorldGrid_021((s8)actor->part_root);
            actor->type_id = BH_AMERICA_TYPE_SUBMERGED;
            WorldGrid_020(actor_idx);
        }
        actor->height_offset = (s16)(actor->height_offset - 0xA);
        if (actor->height_offset < BH_AMERICA_MIN_DEPTH) {
            actor->height_offset = BH_AMERICA_MIN_DEPTH;
        }
        if (actor->state_timer == 0) {
            actor->ai_state = BH_AMERICA_AI_RISING;
        }
        break;
    case BH_AMERICA_AI_SURFACED:
        if (actor->type_id == BH_AMERICA_TYPE_SUBMERGED) {
            WorldGrid_021((s8)actor->part_root);
            actor->type_id = BH_AMERICA_TYPE_SURFACED;
            WorldGrid_020(actor_idx);
            actor->height_offset = BH_AMERICA_MIN_DEPTH;
        }
        break;
    case BH_AMERICA_AI_RETREATING:
        actor->height_offset = (s16)(actor->height_offset - 0xF);
        actor->flags |= BH_AMERICA_FLAG_EMERGED;
        if (actor->height_offset < BH_AMERICA_MIN_DEPTH) {
            actor->height_offset = BH_AMERICA_MIN_DEPTH;
            actor->ai_state = BH_AMERICA_AI_DESCENDING;
            actor->state_timer = 0x3C;
        }
        actor->sub_timer = (s8)gGameData_0004;
        break;
    default:
        break;
    }

    if (actor->ai_state < BH_AMERICA_AI_SURFACED) {
        America_Task_040(actor_idx);
    } else {
        America_Task_044(actor_idx);
    }

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e--;
    }
}

void America_Task_046(s32 actor_idx_arg) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx_arg & 0xFF];

    actor->timer_12 = 0;
    actor->ai_state = BH_AMERICA_AI_DESCENDING;
    actor->height_offset = BH_AMERICA_MIN_DEPTH;
    actor->state_timer = 0x3C;
    if (actor->type_id == BH_AMERICA_TYPE_SURFACED) {
        actor->type_id = BH_AMERICA_TYPE_SUBMERGED;
    }
}

void America_Task_047(u8 actor_idx) {
    EraAmericaStateBhAmericaActor *actor = &BhAmerica_GetActors()[actor_idx];
    EraAmericaStateBhAmericaPart *parts = BhAmerica_GetParts();
    s8 part_0 = parts[actor->part_root].child_idx;
    s8 part_1 = parts[part_0].child_idx;
    s8 part_2 = parts[part_1].child_idx;
    s8 part_3 = parts[part_2].child_idx;
    s8 part_4 = parts[part_3].child_idx;
    s8 part_5 = parts[part_3].sibling_idx;
    s8 part_6;
    s16 grid_parts[6];
    s32 ground_y;

    if ((actor->flags & BH_AMERICA_FLAG_INITIALIZED) == 0U) {
        actor->state_timer = 0x78;
        actor->anim_frame = 0U;
        actor->height_offset = 1;
        return;
    }

    part_6 = parts[part_5].child_idx;
    grid_parts[0] = (s16)part_0;
    grid_parts[1] = (s16)part_1;
    grid_parts[2] = (s16)part_2;
    grid_parts[3] = (s16)part_3;
    grid_parts[4] = (s16)part_5;
    grid_parts[5] = (s16)part_6;

    if ((WorldGrid_075(actor_idx, 5, 6, grid_parts, &gAmericaData_0015) == BH_AMERICA_GRID_STEP_6) &&
        (actor->state_timer >= 0x51)) {
        actor->anim_frame = 0U;
    }

    America_Task_042(actor_idx, (s16)part_0, (s16)part_1, (s16)part_2, (s16)part_3, (s16)part_4, (s16)part_5, (s16)part_6);

    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    actor->pos_y = (s16)(actor->height_offset + ground_y + 0x82);

    if (actor->state_timer < 0x50) {
        actor->height_offset = (s16)(actor->height_offset - 5);
        if (((gBhState_0017 & 7U) == 0U) && ((gBhConst_0001 & 3) != 0)) {
            HudAnd_033(
                actor->pos_x,
                (s16)(ground_y - 0xA),
                actor->pos_z,
                0,
                0,
                0,
                1U,
                0x1EU,
                8U,
                0xFFU,
                0xC8U,
                0x64U,
                0x1EU,
                0xFFU
            );
        }
    }

    if (((gBhState_0017 & 7U) == 0U) && ((gBhConst_0001 & 3) != 0)) {
        u16 burst_angle = (u16)(actor->rot_y + BH_AMERICA_ANGLE_QUARTER);
        f32 sin_dir = BhAmerica_SinNorm(burst_angle);
        s8 sin_byte = (s8)(s32)(sin_dir * 127.0f);
        s16 joint_in[3];
        s32 joint_out[3];
        s32 world_x;
        s32 world_y;
        s32 world_z;

        (void)coss(burst_angle);

        joint_in[0] = gBhState_0001;
        joint_in[1] = gBhState_0002;
        joint_in[2] = gBhState_0003;
        SceneAnd_080(part_2, joint_in, joint_out);

        joint_in[0] = (s16)joint_out[0];
        joint_in[1] = (s16)joint_out[1];
        joint_in[2] = (s16)joint_out[2];
        SceneAnd_080(part_1, joint_in, joint_out);

        joint_in[0] = (s16)joint_out[0];
        joint_in[1] = (s16)joint_out[1];
        joint_in[2] = (s16)joint_out[2];
        SceneAnd_080(part_0, joint_in, joint_out);

        WeaponsAnd_070(&actor->pos_x, (s16)joint_out[0], (s16)joint_out[1], (s16)joint_out[2], &world_x, &world_y, &world_z);
        HudAnd_033(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            sin_byte,
            0,
            sin_byte,
            0x50U,
            9U,
            6U,
            0x46U,
            0xC8U,
            0x64U,
            0x1EU,
            0xFFU
        );
    }

    if ((actor->state_timer >= 0x29) && ((gBhState_0017 % 12U) == 0U)) {
        America_Task_043((s16)actor_idx, 0);
    }
}
