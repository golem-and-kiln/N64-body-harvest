/* Comet era enemy flight kinematics, hover/swoop attack AI, jet-stream trails, and destruction state tasks. */
#include "game_api.h"
#include "eras/era_comet_state.h"

STATIC_ASSERT(sizeof(EraCometStateBhCometActor) == 0x50, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometStateBhCometPartNode) == 0x10, "BhCometPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCometActorType) == 0x68, "BhCometActorType must be 0x68 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraCometStateBhCometActor *BhComet_GetActors(void) {
    void *raw = &gBhState_0007;
    EraCometStateBhCometActor *actors = raw;

    return actors;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static EraCometStateBhCometPartNode *BhComet_GetParts(void) {
    void *raw = &gArenaWork_0002;
    EraCometStateBhCometPartNode *parts = raw;

    return parts;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static BhCometActorType *BhComet_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;
    BhCometActorType *types = raw;

    return types;
}

/* Converts the guest address in gBhState_0019 to a raw host pointer without pointer casts. */
static void *BhComet_GetPlayerRaw(void) {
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

/* Updates a single jet-stream trail particle emitter at a transformed local offset. */
static void BhComet_UpdateJetTrail(
    EraCometStateBhCometActor *actor,
    s16 local_x,
    s16 local_y,
    s16 local_z,
    s8 trail_slot
) {
    s32 out_x;
    s32 out_y;
    s32 out_z;
    s32 ground_y;

    WeaponsAnd_070(&actor->pos_x, local_x, local_y, local_z, &out_x, &out_y, &out_z);
    ground_y = PlayerControl_012((s16)out_x, (s16)out_z) >> 8;
    if (ground_y < gArenaWork_0009) {
        ground_y = gArenaWork_0009;
    }
    HudAnd_050((s16)out_x, (s16)ground_y, (s16)out_z, (u8)trail_slot);
}

void Comet_Task_036(u8 actor_idx) {
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    const BhCometActorType *types = BhComet_GetActorTypes();
    u16 blast_radius = (u16)(s32)((f64)types[actor->type_id].explosion_scale * 1.5);

    (void)DestructiblesAnd_034(actor->pos_x, actor->pos_y, actor->pos_z, blast_radius, 6U, NULL);
    actor->state_timer = 0;
}

void Comet_Task_037(u8 actor_idx) {
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    const EraCometStateBhCometPartNode *parts = BhComet_GetParts();
    const BhCometActorType *types = BhComet_GetActorTypes();
    void *player_raw = BhComet_GetPlayerRaw();
    EraCometStateBhCometPlayer *player = player_raw;
    s32 *player_words = player_raw;
    s16 part_ids[5];
    s8 grid_step;
    s32 ground_y;
    s16 target_y;
    s16 desired_y;
    s16 step_high;
    s16 step_low;
    u16 bob_step;
    f64 bob_wave;
    s16 player_dist;
    s32 fx_x;
    s32 fx_y;
    s32 fx_z;

    WaveAnd_062(actor_idx, 0x1F9);

    part_ids[0] = parts[actor->root_part_idx].child_idx;
    part_ids[1] = parts[part_ids[0]].sibling_idx;
    part_ids[2] = parts[part_ids[1]].sibling_idx;
    part_ids[3] = parts[part_ids[2]].sibling_idx;
    part_ids[4] = parts[part_ids[3]].sibling_idx;

    grid_step = WorldGrid_075(
        actor_idx,
        5U,
        2,
        part_ids,
        (actor->pulse_mode == 1U) ? &gCometData_0016 : &gCometData_0015
    );
    if ((u8)grid_step == BH_COMET_GRID_STEP_2) {
        actor->pulse_reset = 0U;
    }

    (void)CameraAnd_052(actor_idx, 0x258, 0x320);

    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    if (ground_y < gArenaWork_0009) {
        ground_y = gArenaWork_0009;
    }
    if (((gBhState_0017 % 150U) == 0U) || (actor->state_timer == 0)) {
        actor->state_timer = (s16)(Core_Routine_037() % 300);
    }

    target_y = (s16)(types[actor->type_id].hover_altitude + ground_y);
    if (target_y < player->pos_y) {
        target_y = player->pos_y;
    }
    if (actor->pos_y < target_y) {
        actor->pos_y = target_y;
    }

    desired_y = (s16)(actor->state_timer + target_y);
    step_high = (s16)(actor->pos_y + 5);
    if (actor->pos_y < desired_y) {
        actor->pos_y = (desired_y < step_high) ? desired_y : step_high;
    }
    step_low = (s16)(actor->pos_y - 5);
    if (desired_y < actor->pos_y) {
        actor->pos_y = (step_low < desired_y) ? desired_y : step_low;
    }

    bob_step = (actor->pulse_mode == 1U) ? 0x13D4U : 0x0C9EU;
    bob_wave = (f64)(f32)sins((u16)(actor->anim_phase * bob_step)) / BH_COMET_FIXED16_SCALE;
    actor->anim_phase = (u8)(actor->anim_phase + 1U);
    actor->pos_y = (s16)(s32)((f64)actor->pos_y - (bob_wave * 8.0));
    if (actor->anim_phase >= 7U) {
        actor->anim_phase = 0U;
    }

    if (actor->forward_speed > 0) {
        s16 next_roll = (s16)(actor->roll + BH_COMET_ROLL_STEP);

        actor->roll = (next_roll < BH_COMET_ROLL_LIMIT) ? next_roll : BH_COMET_ROLL_LIMIT;
        if (actor->pulse_reset == 0U) {
            actor->pulse_mode = 1U;
        }
    } else if (actor->forward_speed < 0) {
        s16 next_roll = (s16)(actor->roll - BH_COMET_ROLL_STEP);

        actor->roll = (next_roll >= (-BH_COMET_ROLL_LIMIT + 1)) ? next_roll : (-BH_COMET_ROLL_LIMIT);
        if (actor->pulse_reset == 0U) {
            actor->pulse_mode = 1U;
        }
    } else {
        if (actor->roll > 0) {
            s16 next_roll = (s16)(actor->roll - BH_COMET_ROLL_STEP);

            actor->roll = (next_roll > 0) ? next_roll : 0;
        } else if (actor->roll < 0) {
            s16 next_roll = (s16)(actor->roll + BH_COMET_ROLL_STEP);

            actor->roll = (next_roll < 0) ? next_roll : 0;
        }
        if (actor->pulse_reset == 0U) {
            actor->pulse_mode = 0U;
        }
    }

    player_dist = CameraAnd_012(&actor->pos_x, &player->pos_x);
    WeaponsAnd_071(&actor->pos_x, 0, &fx_x, &fx_y, &fx_z);
    if ((player_dist < 0x3E8) &&
        (player->pos_y < actor->pos_y) &&
        (CameraAnd_014(actor_idx, 0x800U) != 0) &&
        (actor->active_flag != 0)) {
        if (player->type_id == 0U) {
            if (CameraAnd_046(actor_idx, 0, 0) != 0) {
                WaveAnd_062(actor_idx, 0x25B);
                actor->cooldown_timer = 0x28;
                actor->attack_angle_42 = -0x3000;
            }
        } else {
            u16 max_hp = types[actor->type_id].max_health;

            WaveAnd_062(actor_idx, 0x1FA);
            (void)HudAnd_078(
                (s16)fx_x,
                (s16)fx_y,
                (s16)fx_z,
                player->pos_x,
                (s16)(player->pos_y + 0x32),
                player->pos_z,
                1
            );
            if (player->health >= 9) {
                player->health = (s16)(player->health - 8);
                gArenaWork_0022 = 8;
            } else {
                WeaponsAnd_052(player_words, 8);
            }
            actor->health = (s16)(actor->health + 6);
            if ((s32)max_hp < (s32)actor->health) {
                actor->health = (s16)max_hp;
            }
        }
    }

    if (actor->cooldown_timer != 0) {
        actor->cooldown_timer = (s16)(actor->cooldown_timer - 1);
    }
}

void Comet_Task_038(s32 actor_id) {
    CameraAnd_047((u8)actor_id);
}

void Comet_Task_039(u8 actor_idx) {
    EraCometStateBhCometActor *actors = BhComet_GetActors();
    EraCometStateBhCometActor *actor = &actors[actor_idx];
    const BhCometActorType *types = BhComet_GetActorTypes();
    u8 parent_idx = actor->parent_idx;

    (void)DestructiblesAnd_034(
        actor->pos_x,
        actor->pos_y,
        actor->pos_z,
        (u16)types[actor->type_id].explosion_scale,
        0U,
        NULL
    );

    if ((actor->flags & BH_COMET_FLAG_DEAD) == 0U) {
        WaveAnd_062(actor_idx, 0xD);
        if (parent_idx != BH_COMET_PARENT_NONE) {
            EraCometStateBhCometActor *parent = &actors[parent_idx];

            if (parent->type_id == BH_COMET_TYPE_CARRIER_27) {
                parent->anim_phase = (u8)(parent->anim_phase - 1U);
            }
        }
    }

    if ((gBhConst_0001 & 3) != 0) {
        (void)HudAnd_033(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            0,
            1,
            0,
            0x64U,
            0xCU,
            0xFU,
            0x80U,
            0U,
            (u8)(0xB4 - (Core_Routine_037() % 80)),
            0x32U,
            0xFFU
        );
    }
    actor->state_timer = 0;
}

void Comet_Task_040(s32 actor_id) {
    u8 actor_idx = (u8)actor_id;
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    const BhCometActorType *actor_type = &BhComet_GetActorTypes()[actor->type_id];
    s32 accel_mult = ((actor->flags & BH_COMET_FLAG_ACTIVE_MASK) == 0U) ? 4 : 1;
    s16 target_speed;

    (void)WorldGrid_060(actor_idx, &actor->base_yaw);
    if (actor->pulse_mode == 0U) {
        target_speed = (s16)(s32)((f64)actor_type->max_speed * 0.75);
    } else {
        target_speed = actor_type->max_speed;
    }

    if (actor->forward_speed < target_speed) {
        actor->forward_speed = (s16)(actor->forward_speed + (actor_type->speed_accel * accel_mult));
    } else {
        actor->forward_speed = (s16)(actor->forward_speed - (actor_type->speed_accel * accel_mult));
    }
}

void Comet_Task_041(s32 actor_id) {
    u8 actor_idx = (u8)actor_id;
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    const BhCometActorType *actor_type = &BhComet_GetActorTypes()[actor->type_id];
    const EraCometStateBhCometPlayer *player = BhComet_GetPlayerRaw();
    s32 dx;
    s32 dz;
    s32 dist_sq;
    s32 building_dist;

    WaveAnd_062(actor_idx, 0x1FB);
    Comet_Task_040((s32)actor_idx);

    dx = actor->pos_x - actor->anchor_x;
    dz = actor->pos_z - actor->anchor_z;
    dist_sq = (dx * dx) + (dz * dz);

    if (((actor->flags & BH_COMET_FLAG_LUNGE_COOLDOWN) == 0U) &&
        ((dist_sq < BH_COMET_DIST_SQ_APPROACH) || (actor->jet_stream_right == BH_COMET_TARGET_NONE))) {
        actor->jet_stream_right = 0;
        actor->flags |= BH_COMET_FLAG_LUNGE_COOLDOWN;
        actor->anim_phase = 0x50U;
    }

    if ((dist_sq < BH_COMET_DIST_SQ_ENGAGE) && (CameraAnd_014(actor_idx, 0x800U) != 0)) {
        if (player->type_id == 0U) {
            (void)CameraAnd_046(actor_idx, 0, 0);
        } else {
            void *aim_raw = CameraAnd_041;
            BhCometAimCheckFn aim_fn = aim_raw;

            if (aim_fn(actor_idx, 0, 0, 0x2000) != 0) {
                actor->cooldown_timer = 3;
            }
        }
    }

    building_dist = BuildingsAnd_025(actor_idx, actor_type->hover_altitude, 0xF);
    if (actor_type->hover_altitude < building_dist) {
        BuildingsAnd_027(actor_idx, building_dist, 0x640);
    } else {
        BuildingsAnd_027(actor_idx, building_dist, 0x320);
    }

    if (actor->cooldown_timer != 0) {
        actor->cooldown_timer = (s16)(actor->cooldown_timer - 1);
    }

    if ((actor->anim_phase != 0U) && (player->type_id != 0U)) {
        actor->anim_phase = (u8)(actor->anim_phase - 1U);
    } else {
        actor->flags &= ~BH_COMET_FLAG_LUNGE_COOLDOWN;
    }
}

void Comet_Task_042(u8 actor_idx) {
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];

    actor->flags &= ~BH_COMET_FLAG_LUNGE_COOLDOWN;
    WaveAnd_062(actor_idx, 0x1FB);
    CameraAnd_047(actor_idx);
}

void Comet_Task_043(u8 actor_idx) {
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    const BhCometActorType *types = BhComet_GetActorTypes();
    u32 flags = actor->flags;

    if ((flags & BH_COMET_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((flags & BH_COMET_FLAG_DEAD) == 0U) {
        u32 updated_flags = flags | BH_COMET_FLAG_DYING_SPIN;

        actor->state_timer = 0x7FFF;
        actor->hover_offset_y = 0;
        actor->flags = updated_flags;
        actor->spin_step = 0;
        actor->anchor_x = (s16)(actor_idx & 1U);
        if ((updated_flags & BH_COMET_FLAG_ACTIVE_MASK) != 0U) {
            u16 blast_radius = (u16)(s32)((f64)types[actor->type_id].explosion_scale * 0.75);

            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, blast_radius, 0U);
        }
        WaveAnd_062(actor_idx, 0xF);
        return;
    }

    if ((flags & BH_COMET_FLAG_DYING_SPIN) != 0U) {
        s32 ground_y = gArenaWork_0009;

        if (ground_y < actor->pos_y) {
            s16 yaw_delta;

            if ((actor->anchor_x != 0) && (actor->spin_step >= -9)) {
                actor->spin_step = (s16)(actor->spin_step - 1);
            } else if ((actor->anchor_x == 0) && (actor->spin_step < 10)) {
                actor->spin_step = (s16)(actor->spin_step + 1);
            }
            yaw_delta = (s16)(actor->spin_step * 0xC8);
            actor->base_yaw = (s16)(actor->base_yaw + yaw_delta);
            actor->yaw = (u16)(actor->yaw + (u16)yaw_delta);
            actor->hover_offset_y = (s16)(actor->hover_offset_y + 0x60);
            actor->forward_speed = (s16)(actor->forward_speed + 0x10);
        }

        actor->pitch = (s16)(actor->spin_step << 8);
        actor->roll = (s16)(actor->hover_offset_y * -4);
        if ((actor->state_timer & 3) == 0) {
            DestructiblesAnd_028(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                0xFA,
                2,
                2,
                0x1EU,
                0xC8U,
                0x82U,
                0x82U,
                0x82U
            );
        }

        if ((ground_y < actor->floor_y) && (actor->pos_y < ground_y)) {
            actor->spin_step = 0;
            actor->forward_speed = (s16)(actor->forward_speed >> 1);
            actor->hover_offset_y = (s16)(actor->hover_offset_y >> 1);
        } else {
            WaveAnd_062(actor_idx, 0x66);
        }
    }

    (void)CameraAnd_080(actor_idx, types[actor->type_id].explosion_scale, 3);
}

void Comet_Task_044(
    u8 actor_idx,
    s32 target_height,
    u8 steer_mode,
    s16 part_a_idx,
    s16 part_b_idx,
    s16 max_pitch_up,
    s16 max_pitch_down,
    s16 max_roll,
    f32 speed_damping
) {
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometStateBhCometPartNode *parts = BhComet_GetParts();
    EraCometStateBhCometPartNode *part_a = &parts[part_a_idx];
    EraCometStateBhCometPartNode *part_b = &parts[part_b_idx];
    const BhCometActorType *types = BhComet_GetActorTypes();
    s32 level_pitch = 0;
    s32 level_roll = 0;
    f64 lift = (f64)actor->lift_vel;
    u8 type_id = actor->type_id;
    u16 rot_y = part_a->rot_y;
    u16 rot_x = part_a->rot_x;
    f64 cos_rx;
    f64 cos_ry;
    s32 fwd_step;
    s32 side_step;
    s32 ground_y;

    WaveAnd_062(actor_idx, 0x1E);

    cos_rx = (f64)BhComet_CosNorm(rot_x);
    cos_ry = (f64)BhComet_CosNorm(rot_y);
    actor->hover_offset_y = (s16)(s32)((f64)actor->hover_offset_y + (lift * cos_ry * cos_rx));

    fwd_step = (s32)(cos_rx * (lift * (f64)BhComet_SinNorm(rot_y)));
    side_step = (s32)(cos_ry * (lift * (f64)BhComet_SinNorm(rot_x)));

    if (fwd_step != 0) {
        VehiclePhysics_030(&actor->pos_x, actor->yaw, (s16)fwd_step);
    }
    if (side_step != 0) {
        VehiclePhysics_030(&actor->pos_x, (u16)(actor->yaw + BH_COMET_ANGLE_QUARTER), (s16)side_step);
    }

    actor->lift_vel = (s16)(s32)((f64)actor->lift_vel * 0.9);
    actor->forward_speed = (s16)(s32)((f32)actor->forward_speed * (1.0f - speed_damping));

    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    if (ground_y < gArenaWork_0009) {
        ground_y = gArenaWork_0009;
    }
    if ((actor->hover_offset_y + actor->pos_y) < (target_height + ground_y)) {
        actor->lift_vel = (s16)(actor->lift_vel + types[type_id].speed_accel);
    } else {
        actor->lift_vel = (s16)(actor->lift_vel - types[type_id].speed_accel);
    }

    switch (steer_mode) {
    case BH_COMET_STEER_LEVEL:
        level_pitch = 1;
        level_roll = 1;
        break;

    case BH_COMET_STEER_PITCH_UP:
        level_roll = 1;
        if ((s16)part_b->rot_y < max_pitch_up) {
            part_b->rot_y = (u16)(part_b->rot_y + BH_COMET_PITCH_STEP);
        }
        if ((s16)part_a->rot_y < max_pitch_up) {
            part_a->rot_y = (u16)(part_a->rot_y + BH_COMET_PITCH_STEP);
        }
        break;

    case BH_COMET_STEER_PITCH_DOWN:
        level_roll = 1;
        if (max_pitch_down < (s16)part_b->rot_y) {
            part_b->rot_y = (u16)(part_b->rot_y - BH_COMET_PITCH_STEP);
        }
        if (max_pitch_down < (s16)part_a->rot_y) {
            part_a->rot_y = (u16)(part_a->rot_y - BH_COMET_PITCH_STEP);
        }
        break;

    case BH_COMET_STEER_BANK_ROLL:
        level_pitch = 1;
        if ((s16)part_b->rot_x < max_roll) {
            part_b->rot_x = (u16)(part_b->rot_x + BH_COMET_PITCH_STEP);
            part_a->rot_x = (u16)(part_a->rot_x + BH_COMET_PITCH_STEP);
        }
        break;

    default:
        break;
    }

    if (level_pitch != 0) {
        if ((s16)part_b->rot_y < 0) {
            part_b->rot_y = (u16)(part_b->rot_y + BH_COMET_PITCH_STEP);
        } else if ((s16)part_b->rot_y > 0) {
            part_b->rot_y = (u16)(part_b->rot_y - BH_COMET_PITCH_STEP);
        }
        if ((s16)part_a->rot_y < 0) {
            part_a->rot_y = (u16)(part_a->rot_y + BH_COMET_PITCH_STEP);
        } else if ((s16)part_a->rot_y > 0) {
            part_a->rot_y = (u16)(part_a->rot_y - BH_COMET_PITCH_STEP);
        }
    }

    if (level_roll != 0) {
        if ((s16)part_b->rot_x < 0) {
            part_b->rot_x = (u16)(part_b->rot_x + BH_COMET_PITCH_STEP);
            part_a->rot_x = (u16)(part_a->rot_x + BH_COMET_PITCH_STEP);
        } else if ((s16)part_b->rot_x > 0) {
            part_b->rot_x = (u16)(part_b->rot_x - BH_COMET_PITCH_STEP);
            part_a->rot_x = (u16)(part_a->rot_x - BH_COMET_PITCH_STEP);
        }
    }
}

void Comet_Task_045(u8 actor_idx, s16 part_idx) {
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];

    if ((actor->flags & BH_COMET_FLAG_ATTACK_ACTIVE) != 0U) {
        s16 part_id = part_idx;

        if ((u8)WorldGrid_075(actor_idx, 1U, 2, &part_id, &gCometData_0017) == BH_COMET_GRID_STEP_2) {
            actor->flags &= ~BH_COMET_FLAG_ATTACK_ACTIVE;
        }
    }
}

void Comet_Task_046(u8 actor_idx) {
    EraCometStateBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometStateBhCometPartNode *parts = BhComet_GetParts();
    BhCometActorType *types = BhComet_GetActorTypes();
    void *player_raw = BhComet_GetPlayerRaw();
    EraCometStateBhCometPlayer *player = player_raw;
    s32 *player_words = player_raw;
    s8 part_a_idx;
    s8 part_b_idx;
    s8 part_c_idx;
    s8 part_d_idx;
    EraCometStateBhCometPartNode *part_a;
    EraCometStateBhCometPartNode *part_b;
    EraCometStateBhCometPartNode *part_c;
    s32 dx;
    s32 dz;
    s32 dist;
    u8 steer_mode;

    CameraAnd_020(actor_idx);

    part_a_idx = parts[parts[actor->root_part_idx].child_idx].sibling_idx;
    part_a = &parts[part_a_idx];
    part_b_idx = part_a->sibling_idx;
    part_b = &parts[part_b_idx];
    part_c_idx = part_b->sibling_idx;
    part_c = &parts[part_c_idx];
    part_d_idx = part_c->sibling_idx;

    types[actor->type_id].hover_altitude = 0;

    SceneAnd_085((s32)actor_idx);
    CameraAnd_037(actor_idx, (s16)part_a_idx, 0x2000);

    dx = actor->pos_x - player->pos_x;
    dz = actor->pos_z - player->pos_z;
    dist = (s32)sqrtf((f32)((dx * dx) + (dz * dz)));

    if ((CameraAnd_014(actor_idx, 0x1000U) != 0) &&
        (dist < 0xFA0) &&
        (actor->active_flag != 0) &&
        ((actor->flags & BH_COMET_FLAG_SWOOP_ATTACK) == 0U) &&
        (actor->roll == 0)) {
        void *attack_raw = CameraAnd_045;
        BhCometAttackQueryFn attack_fn = attack_raw;

        if ((attack_fn(actor_idx, 0, 0U) != 0) && (parts[part_d_idx].rot_y == 0U)) {
            actor->pulse_reset = 0U;
            actor->cooldown_timer = 0x23;
            actor->flags |= BH_COMET_FLAG_ATTACK_ACTIVE;
        }
    }

    Comet_Task_045(actor_idx, (s16)part_d_idx);

    if ((gBhState_0017 & 3U) == 0U) {
        if ((actor->jet_stream_left != BH_COMET_JET_STREAM_NONE) && (part_b->rot_y < 0x1F41U)) {
            BhComet_UpdateJetTrail(actor, (s16)(part_b->pos_x - 0x96), part_b->pos_y, part_b->pos_z, actor->jet_stream_left);
        }
        if ((actor->jet_stream_right != BH_COMET_JET_STREAM_NONE) && (part_c->rot_y < 0x1F41U)) {
            BhComet_UpdateJetTrail(actor, (s16)(part_c->pos_x + 0x96), part_c->pos_y, part_c->pos_z, actor->jet_stream_right);
        }
    }

    if ((actor->flags & BH_COMET_FLAG_SWOOP_ATTACK) != 0U) {
        if ((CameraAnd_014(actor_idx, 0x1000U) != 0) &&
            (actor->pos_y >= (player->pos_y + 0x64)) &&
            (actor->pos_y <= (player->pos_y + 0x12C)) &&
            (actor->active_flag != 0) &&
            ((actor->contact_flags & BH_COMET_CONTACT_STOP_SWOOP) == 0U)) {
            if (actor->roll < 0x1388) {
                actor->roll = (s16)(actor->roll + BH_COMET_PITCH_STEP);
                steer_mode = BH_COMET_STEER_PITCH_DOWN;
                parts[part_d_idx].rot_y = (u16)(parts[part_d_idx].rot_y - 0x320U);
            } else {
                steer_mode = BH_COMET_STEER_PITCH_UP;
            }
        } else {
            steer_mode = BH_COMET_STEER_LEVEL;
            actor->flags &= ~BH_COMET_FLAG_SWOOP_ATTACK;
            actor->state_timer = (s16)((Core_Routine_037() % 60) + 0x28);
            if ((actor->contact_flags & BH_COMET_CONTACT_IMPACT) != 0U) {
                u16 blast_angle = (u16)(actor->yaw + BH_COMET_ANGLE_QUARTER);
                f32 dir_x = BhComet_SinNorm(blast_angle);
                f32 dir_z = -BhComet_CosNorm(blast_angle);
                s32 out_x;
                s32 out_y;
                s32 out_z;

                WaveAnd_062(actor_idx, 0x1F4);
                VehiclePhysics_035(&player->pos_x, actor->yaw, 0, 50.0f);
                WeaponsAnd_052(player_words, 0x1388);
                WeaponsAnd_070(
                    &actor->pos_x,
                    part_a->pos_x,
                    part_a->pos_y,
                    (s16)(part_a->pos_z + 0x32),
                    &out_x,
                    &out_y,
                    &out_z
                );
                DestructiblesAnd_027((s16)out_x, (s16)out_y, (s16)out_z, 0xFFU);
                HudAnd_011(
                    (s16)out_x,
                    (s16)out_y,
                    (s16)out_z,
                    (s8)(s32)(dir_x * 127.0f),
                    -0x50,
                    (s8)(s32)(dir_z * 127.0f),
                    0xDCU,
                    0xFFU,
                    0x3CU,
                    0x14U,
                    0xFFU,
                    0xFFU,
                    0xC8U
                );
                WaveAnd_062(actor_idx, 0x258);
            }
        }
        Comet_Task_044(actor_idx, 0xFA, steer_mode, (s16)part_c_idx, (s16)part_b_idx, 0x36B0, -0x1388, 0x9C4, 0.1f);
    } else {
        if (actor->roll > 0) {
            actor->roll = (s16)(actor->roll - BH_COMET_PITCH_STEP);
            parts[part_d_idx].rot_y = (u16)(parts[part_d_idx].rot_y + 0x320U);
        }

        if (CameraAnd_014(actor_idx, 0x2000U) != 0) {
            if ((actor->active_flag == 0) && ((0x2BC - actor->forward_speed) < dist)) {
                steer_mode = BH_COMET_STEER_BANK_ROLL;
            } else if (dist < (0x2BC - actor->forward_speed)) {
                steer_mode = BH_COMET_STEER_PITCH_DOWN;
            } else if ((actor->forward_speed + 0x384) < dist) {
                steer_mode = BH_COMET_STEER_PITCH_UP;
            } else {
                steer_mode = BH_COMET_STEER_BANK_ROLL;
            }
        } else {
            steer_mode = BH_COMET_STEER_LEVEL;
        }
        Comet_Task_044(actor_idx, 0x12C, steer_mode, (s16)part_c_idx, (s16)part_b_idx, 0x1F40, -0x1388, 0x9C4, 0.1f);
    }

    actor->anim_phase = steer_mode;
    if (actor->cooldown_timer != 0) {
        actor->cooldown_timer = (s16)(actor->cooldown_timer - 1);
    }
}

void Comet_Task_047(u8 actor_idx) {
    WaveAnd_062(actor_idx, 0x1E);
    CameraAnd_047(actor_idx);
}
