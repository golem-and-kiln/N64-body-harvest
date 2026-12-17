/* Comet era boss/enemy movement, wing-sweep and pod attacks, part transforms, and boss scale initialization. */
#include "game_api.h"
#include "eras/era_comet_dispatch.h"

STATIC_ASSERT(sizeof(BhCometActor) == BH_COMET_ACTOR_STRIDE, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCometPart) == BH_COMET_PART_STRIDE, "BhCometPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCometEnemyDef) == BH_COMET_ENEMY_DEF_STRIDE, "BhCometEnemyDef must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCometOffset3s) == 6, "BhCometOffset3s must be 6 bytes");

/* Resolves the 32-bit guest address in gBhState_0019 to the active player pointer without casts. */
static BhCometPlayer *BhComet_GetPlayer(void) {
    BhCometAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Converts a segment symbol pointer into an integer segmented address without pointer casts. */
static u32 BhComet_PtrToSegAddr(void *ptr) {
    BhCometAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the typed actor table at gBhState_0007 without pointer casts. */
static BhCometActor *BhComet_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table at gArenaWork_0002 without pointer casts. */
static BhCometPart *BhComet_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the enemy/boss archetype table at gArenaWork_0010 without pointer casts. */
static BhCometEnemyDef *BhComet_GetEnemyDefs(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Clamps a signed 16-bit velocity component to [-BH_COMET_VEL_CLAMP, BH_COMET_VEL_CLAMP]. */
static s16 BhComet_ClampVelComponent(s16 val) {
    if (val < -BH_COMET_VEL_CLAMP + 1) {
        return -BH_COMET_VEL_CLAMP;
    }
    if (val >= BH_COMET_VEL_CLAMP) {
        return BH_COMET_VEL_CLAMP;
    }
    return val;
}

/* Decays a signed 16-bit velocity component toward zero by BH_COMET_VEL_DECAY. */
static s16 BhComet_DecayVelComponent(s16 val) {
    if (val > 0) {
        s16 stepped = (s16)(val - BH_COMET_VEL_DECAY);

        val = (stepped < 0) ? 0 : stepped;
    }
    if (val < 0) {
        s16 stepped = (s16)(val + BH_COMET_VEL_DECAY);

        val = (stepped > 0) ? 0 : stepped;
    }
    return val;
}

/* Adjusts an articulated part Y rotation toward +-BH_COMET_PART_ROT_LIMIT or back to 0. */
static void BhComet_StepPartRotY(BhCometPart *parts, s16 part_a, s16 part_b, s32 open_wings) {
    if (open_wings != 0) {
        s16 next_a = (s16)(parts[part_a].rot_y - BH_COMET_PART_ROT_STEP);
        s32 next_b = (s32)parts[part_b].rot_y + BH_COMET_PART_ROT_STEP;

        if (next_a < -BH_COMET_PART_ROT_LIMIT) {
            parts[part_a].rot_y = (u16)(-BH_COMET_PART_ROT_LIMIT);
        } else {
            parts[part_a].rot_y = (u16)next_a;
        }
        if (next_b >= BH_COMET_PART_ROT_LIMIT + 1) {
            parts[part_b].rot_y = BH_COMET_PART_ROT_LIMIT;
        } else {
            parts[part_b].rot_y = (u16)next_b;
        }
    } else {
        s16 next_a = (s16)(parts[part_a].rot_y + BH_COMET_PART_ROT_STEP);
        s32 next_b = (s32)parts[part_b].rot_y - BH_COMET_PART_ROT_STEP;

        parts[part_a].rot_y = (next_a > 0) ? 0U : (u16)next_a;
        parts[part_b].rot_y = (next_b < 0) ? 0U : (u16)next_b;
    }
}

s32 Comet_Task_060(u8 actor_id) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometActor *actor = &actors[actor_id];

    if ((actor->pos_x < BH_COMET_ARENA_MIN_X) || (actor->pos_x >= BH_COMET_ARENA_MAX_X)) {
        return 0;
    }
    if ((actor->pos_z < BH_COMET_ARENA_MIN_Z) || (actor->pos_z >= BH_COMET_ARENA_MAX_Z)) {
        return 0;
    }
    return 1;
}

void Comet_Task_061(u8 actor_id) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometPart *parts = BhComet_GetParts();
    BhCometEnemyDef *defs = BhComet_GetEnemyDefs();
    BhCometPlayer *player = BhComet_GetPlayer();
    BhCometActor *actor = &actors[actor_id];
    s16 child_part = (s16)parts[actor->part_index].child_idx;
    s16 sibling_part = (s16)parts[child_part].next_idx;
    u8 def_idx = actor->type_id;
    BhCometEnemyDef *def = &defs[def_idx];
    s32 player_dist;
    s32 in_bounds;
    s32 accel;
    s32 ground_y;

    WaveAnd_062(actor_id, 0x26A);
    player_dist = CameraAnd_012(&actor->pos_x, &player->pos_x);
    PlayerControl_012(actor->pos_x, actor->pos_z);
    in_bounds = Comet_Task_060(actor_id);

    accel = (s32)(((f32)(actor->speed - actor->prev_speed) / (f32)def->accel_denom) * 6500.0f * 2.0f);
    if ((accel == 0) || (actor->speed >= (def->accel_denom - (def->decel_step * 2)))) {
        actor->vel_x = BhComet_DecayVelComponent(actor->vel_x);
        actor->vel_z = BhComet_DecayVelComponent(actor->vel_z);
        if ((actor->vel_x == 0) && (actor->vel_z == 0)) {
            actor->hover_idle_3a = 1;
        }
    } else {
        u16 delta_angle = (u16)((actor->aim_yaw - actor->yaw) & BH_COMET_ANGLE_MASK);
        f64 cos_val = (f64)(f32)coss(delta_angle) / BH_COMET_TRIG_SCALE;
        f64 accel_d = (f64)accel;
        f32 sin_val = (f32)sins(delta_angle);

        actor->vel_x = (s16)(s32)((f64)actor->vel_x + (accel_d * cos_val));
        actor->hover_idle_3a = 0;
        actor->phase_48 = 0;
        actor->vel_z = (s16)(s32)((f64)actor->vel_z + (accel_d * ((f64)sin_val / BH_COMET_TRIG_SCALE)));
    }

    actor->vel_x = BhComet_ClampVelComponent(actor->vel_x);
    actor->vel_z = BhComet_ClampVelComponent(actor->vel_z);

    if ((actor->hover_idle_3a != 0) && ((actor->flags & BH_COMET_FLAG_ACTION_1000) == 0U)) {
        if (actor->health < ((s32)def->max_health / 4)) {
            actor->vel_z = (s16)(s32)(((f64)(f32)sins((u16)((actor->phase_48 * 0x32C8) & BH_COMET_ANGLE_MASK)) /
                                       BH_COMET_TRIG_SCALE) * 700.0);
        } else {
            actor->vel_z = (s16)(s32)(((f64)(f32)sins((u16)((actor->phase_48 * 0x03E8) & BH_COMET_ANGLE_MASK)) /
                                       BH_COMET_TRIG_SCALE) * 4000.0);
        }
        actor->phase_48 = (s16)(actor->phase_48 + 1);
    }

    actor->prev_speed = actor->speed;
    if ((actor->phase_3c == 0) && ((actor->flags & BH_COMET_FLAG_ACTION_1000) == 0U)) {
        if ((actor->anim_flags & 1U) != 0U) {
            WorldGrid_057(actor_id);
        } else {
            WorldGrid_058(actor_id);
        }
    }

    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    if (gArenaWork_0009 >= ground_y) {
        ground_y = gArenaWork_0009;
    }
    actor->pos_y = (s16)(s32)((((f64)(f32)sins((u16)((gBhState_0017 * 0x5DCU) & BH_COMET_ANGLE_MASK)) /
                                BH_COMET_TRIG_SCALE) * 20.0) +
                              (f64)(ground_y + def->height_offset));

    if ((actor->flags & BH_COMET_FLAG_ACTION_1000) != 0U) {
        s16 local_offset[3];
        s32 world_offset[3];
        s32 left_x;
        s32 left_y;
        s32 left_z;
        s32 right_x;
        s32 right_y;
        s32 right_z;

        actor->speed = (s16)(actor->speed - (def->decel_step / 2));
        if (actor->speed < 0) {
            actor->speed = 0;
        }

        local_offset[0] = -0x14;
        local_offset[1] = 0x78;
        local_offset[2] = -0x28;
        SceneAnd_080((s8)child_part, local_offset, world_offset);
        WeaponsAnd_070(&actor->pos_x, (s16)world_offset[0], (s16)world_offset[1], (s16)world_offset[2],
                       &left_x, &left_y, &left_z);

        local_offset[0] = 0x14;
        local_offset[1] = 0x78;
        local_offset[2] = -0x28;
        SceneAnd_080((s8)sibling_part, local_offset, world_offset);
        WeaponsAnd_070(&actor->pos_x, (s16)world_offset[0], (s16)world_offset[1], (s16)world_offset[2],
                       &right_x, &right_y, &right_z);

        HudAnd_078((s16)left_x, (s16)left_y, (s16)left_z, (s16)right_x, (s16)right_y, (s16)right_z, 1);

        if ((s32)actor->timer_26 >= 0x6E) {
            BhComet_StepPartRotY(parts, sibling_part, child_part, 1);
            WaveAnd_062(actor_id, 0x261);
        }
        if ((s32)actor->timer_26 < 0x6E) {
            actor->phase_48 = (s16)(actor->phase_48 + 0x2EE0);
            if (CameraAnd_043(actor_id, 1, actor->phase_48) != 0) {
                WaveAnd_062(actor_id, 0x25B);
                actor->timer_1e = 0;
            }
        }
        if ((actor->timer_26 == 0U) || (actor->health < ((s32)def->max_health / 4))) {
            actor->flags &= ~BH_COMET_FLAG_ACTION_1000;
            actor->phase_3c = 0;
            actor->aim_yaw = (s16)(actor->aim_yaw + BH_COMET_HALF_TURN);
            actor->timer_26 = (u8)((Core_Routine_037() % 80) + 0x3C);
            actor->timer_1e = 0x14;
            actor->phase_48 = 0;
        }
    } else {
        BhComet_StepPartRotY(parts, sibling_part, child_part, 0);
        CameraAnd_020(actor_id);

        if ((in_bounds == 0) ||
            (((player_dist >= 0x385) || ((actor->anim_flags & 1U) != 0U)) && (actor->target_valid != 0))) {
            actor->flags = (actor->flags | BH_COMET_FLAG_CHASE_FAR) &
                           ~(BH_COMET_FLAG_HOLD_DIST | BH_COMET_FLAG_MOVE_STEP);
        } else if ((player_dist >= 0x28B) || (actor->target_valid == 0)) {
            actor->flags = (actor->flags | BH_COMET_FLAG_HOLD_DIST) &
                           ~(BH_COMET_FLAG_CHASE_FAR | BH_COMET_FLAG_MOVE_STEP);
        } else {
            actor->flags = (actor->flags | BH_COMET_FLAG_CHASE_FAR | BH_COMET_FLAG_MOVE_STEP) &
                           ~BH_COMET_FLAG_HOLD_DIST;
        }

        switch (Core_Routine_037() % 3) {
        case BH_COMET_ANIM_ROLL_A:
            def->anim_state = 0x20;
            break;
        case BH_COMET_ANIM_ROLL_B:
            def->anim_state = 0x22;
            break;
        case BH_COMET_ANIM_ROLL_C:
            def->anim_state = 0x23;
            break;
        }

        if ((actor->target_valid != 0) && (CameraAnd_046(actor_id, 0, 0x64U) != 0)) {
            actor->timer_1e = (s16)((Core_Routine_037() % 20) + 0xF);
        }
        if (actor->timer_26 == 0U) {
            if (actor->phase_3c == 0) {
                actor->phase_3c = (s8)((Core_Routine_037() % 70) + 0x1E);
                def->accel_denom = (s16)(((Core_Routine_037() % 20) + 0x1E) << 5);
            } else {
                actor->speed = (s16)(actor->speed - (def->decel_step / 2));
                if (actor->speed < 0) {
                    actor->speed = 0;
                }
                actor->phase_3c = (s8)(actor->phase_3c - 1);
                if (actor->phase_3c == 0) {
                    if (((Core_Routine_037() & 1) == 0) && (in_bounds != 0) &&
                        (actor->health >= ((s32)def->max_health / 4)) && (player_dist < 0x640)) {
                        actor->timer_26 = 0x96U;
                        actor->phase_48 = 0;
                        actor->flags |= BH_COMET_FLAG_ACTION_1000;
                    } else {
                        actor->phase_3c = 0;
                        actor->aim_yaw = (s16)(actor->aim_yaw + BH_COMET_HALF_TURN);
                        actor->timer_26 = (u8)((Core_Routine_037() % 80) + 0x3C);
                    }
                }
            }
        }
    }

    if (actor->health < ((s32)def->max_health / 4)) {
        u32 tick = gBhState_0017;

        CameraAnd_070(actor_id, 4, 0x20U);
        if ((tick % (u32)((Core_Routine_037() % 5) + 4)) == 0U) {
            s32 spark_x;
            s32 spark_y;
            s32 spark_z;

            WeaponsAnd_070(&actor->pos_x, 0, 0x32, 0, &spark_x, &spark_y, &spark_z);
            HudAnd_044(0x28, 0x55, 2U, (s16)spark_x, (s16)spark_y, (s16)spark_z);
        }
        if ((tick % 3U) == 0U) {
            HudAnd_033(actor->pos_x, actor->pos_y, actor->pos_z, 0, -1, 0,
                       0x2DU, 5U, 8U, 0x80U, 0U, 0U, 0U, 0xFFU);
        }
        if (actor->health < 0x0B) {
            if ((actor->flags & BH_COMET_FLAG_LOW_HP_WARNED) == 0U) {
                Comms_Routine_027(0xDAU);
            }
            CameraAnd_054(actor_id);
        }
    }

    if ((defs[actor->type_id].def_flags & BH_COMET_DEF_TRACK_PLAYER) != 0U) {
        s32 dz = actor->pos_z - player->pos_z;

        actor->yaw = (s16)(Core_Routine_035((f32)(actor->pos_x - player->pos_x), (f32)dz) + BH_COMET_HALF_TURN);
    }

    if (actor->timer_1e != 0) {
        actor->timer_1e = (s16)(actor->timer_1e - 1);
    }
    if (actor->timer_26 != 0U) {
        actor->timer_26 = (u8)(actor->timer_26 - 1U);
    }
}

void Comet_Task_062(u8 actor_id) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometPart *parts = BhComet_GetParts();
    BhCometEnemyDef *defs = BhComet_GetEnemyDefs();
    BhCometActor *actor = &actors[actor_id];
    s16 child_idx = (s16)parts[actor->part_index].child_idx;
    u8 def_idx = actor->type_id;

    if ((actor->flags & BH_COMET_FLAG_ALT_BEHAVIOR) != 0U) {
        WorldGrid_018(actor_id);
        return;
    }

    if ((actor->flags & BH_COMET_FLAG_ACTION_1000) != 0U) {
        s16 sibling_idx = (s16)parts[child_idx].next_idx;

        actor->speed = (s16)(actor->speed - (defs[def_idx].decel_step / 2));
        if (actor->speed < 0) {
            actor->speed = 0;
        }
        if ((s32)actor->timer_26 >= 0x6E) {
            BhComet_StepPartRotY(parts, sibling_idx, child_idx, 1);
        }
        if ((s32)actor->timer_26 < 0x6E) {
            actor->phase_48 = (s16)(actor->phase_48 + 0x2EE0);
            if (CameraAnd_043(actor_id, 1, actor->phase_48) != 0) {
                actor->timer_1e = 0;
            }
        }
        if (actor->timer_26 == 0U) {
            actor->phase_3c = 0;
            actor->flags &= ~BH_COMET_FLAG_ACTION_1000;
            actor->aim_yaw = (s16)(actor->aim_yaw + BH_COMET_HALF_TURN);
            actor->timer_26 = (u8)((Core_Routine_037() % 80) + 0x3C);
            actor->timer_1e = 0x14;
            actor->phase_48 = 0;
        }
        if (actor->timer_1e != 0) {
            actor->timer_1e = (s16)(actor->timer_1e - 1);
        }
        if (actor->timer_26 != 0U) {
            actor->timer_26 = (u8)(actor->timer_26 - 1U);
        }
    } else {
        CameraAnd_047(actor_id);
    }
}

void Comet_Task_063(s32 unused_arg) {
    (void)unused_arg;
}

void Comet_Task_064(u8 actor_id, s32 dist_to_player, s16 part_a, s16 part_b, s16 part_c) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometPart *parts = BhComet_GetParts();
    BhCometEnemyDef *defs = BhComet_GetEnemyDefs();
    BhCometPlayer *player = BhComet_GetPlayer();
    BhCometActor *actor = &actors[actor_id];
    s16 part_chain[14];
    s16 c_child;
    s16 c_next;
    s16 next_child;
    s16 chain_mid;
    s16 mid_child;
    s16 chain_end;
    s16 end_child;
    s8 step_result;

    if ((actor->flags & BH_COMET_FLAG_ACTION_2000) == 0U) {
        return;
    }

    c_child = (s16)parts[part_c].child_idx;
    c_next = (s16)parts[part_c].next_idx;
    next_child = (s16)parts[c_next].child_idx;
    chain_mid = (s16)parts[c_next].next_idx;
    mid_child = (s16)parts[chain_mid].child_idx;
    chain_end = (s16)parts[chain_mid].next_idx;
    end_child = (s16)parts[chain_end].child_idx;

    part_chain[0] = part_a;
    part_chain[1] = part_b;
    part_chain[2] = part_c;
    part_chain[3] = c_child;
    part_chain[4] = (s16)parts[c_child].child_idx;
    part_chain[5] = c_next;
    part_chain[6] = next_child;
    part_chain[7] = (s16)parts[next_child].child_idx;
    part_chain[8] = chain_mid;
    part_chain[9] = mid_child;
    part_chain[10] = (s16)parts[mid_child].child_idx;
    part_chain[11] = chain_end;
    part_chain[12] = end_child;
    part_chain[13] = (s16)parts[end_child].child_idx;

    step_result = WorldGrid_075(actor_id, 0xEU, 3, part_chain, &gCometData_0023);
    if ((u8)step_result == 2U) {
        BhCometEnemyDef *def = &defs[actor->type_id];
        u16 side_angle = (u16)((actor->yaw + BH_COMET_QUARTER_TURN) & BH_COMET_ANGLE_MASK);
        s32 impact_x;
        s32 impact_y;
        s32 impact_z;
        f32 dir_x;
        f32 dir_z;
        s32 ground_y;

        WeaponsAnd_070(&actor->pos_x, def->target_off_x, def->target_off_y, def->target_off_z,
                       &impact_x, &impact_y, &impact_z);
        dir_x = (f32)((f64)(f32)sins(side_angle) / BH_COMET_TRIG_SCALE);
        dir_z = (f32)-((f64)(f32)coss(side_angle) / BH_COMET_TRIG_SCALE);

        DestructiblesAnd_027((s16)impact_x, (s16)impact_y, (s16)impact_z, 0xDCU);
        HudAnd_011((s16)impact_x, (s16)impact_y, (s16)impact_z,
                   (s8)(s32)(dir_x * 127.0f), -0x50, (s8)(s32)(dir_z * 127.0f),
                   0xDCU, 0xFFU, 0x3CU, 0x14U, 0xFFU, 0xFFU, 0xC8U);
        WaveAnd_046((s16)impact_x, (s16)impact_y, (s16)impact_z, 8.0f);
        WaveAnd_062(actor_id, 0x25A);

        ground_y = PlayerControl_012((s16)impact_x, (s16)impact_z) >> 8;
        DestructiblesAnd_031((s16)impact_x, (s16)(ground_y + 5), (s16)impact_z, 0x50, 0xA);
        if (dist_to_player < 0x320) {
            VehiclePhysics_035(&player->pos_x, (u16)actor->yaw, 0,
                               (f32)((1.0 - (f64)((f32)dist_to_player / 800.0f)) * 150.0));
        }
        WeaponsAnd_055((s16)impact_x, (s16)impact_y, (s16)impact_z, 0x1F40);
        WaveAnd_062(actor_id, 0x258);
    }

    if ((u8)step_result == 3U) {
        actor->flags &= ~BH_COMET_FLAG_ACTION_2000;
    }
}

void Comet_Task_065(u8 actor_id, u8 offset_idx, s16 part_idx, s32 *out_world) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometPart *parts = BhComet_GetParts();
    void *offsets_raw = &gCometData_0025;
    const BhCometOffset3s *offsets = offsets_raw;
    const BhCometOffset3s *src_offset = &offsets[offset_idx];
    s16 child_a = (s16)parts[part_idx].child_idx;
    s16 child_b = (s16)parts[child_a].child_idx;
    s16 local_pos[3];
    s32 xform_pos[3];

    local_pos[0] = src_offset->x;
    local_pos[1] = src_offset->y;
    local_pos[2] = src_offset->z;

    SceneAnd_080((s8)child_b, local_pos, xform_pos);
    local_pos[0] = (s16)xform_pos[0];
    local_pos[1] = (s16)xform_pos[1];
    local_pos[2] = (s16)xform_pos[2];

    SceneAnd_080((s8)child_a, local_pos, xform_pos);
    local_pos[0] = (s16)xform_pos[0];
    local_pos[1] = (s16)xform_pos[1];
    local_pos[2] = (s16)xform_pos[2];

    SceneAnd_080((s8)part_idx, local_pos, xform_pos);
    WeaponsAnd_070(&actors[actor_id].pos_x,
                   (s16)xform_pos[0], (s16)xform_pos[1], (s16)xform_pos[2],
                   &out_world[0], &out_world[1], &out_world[2]);
}

void Comet_Task_066(u8 actor_id, s16 part_a, s16 part_b, s16 part_c,
                    s16 target_x, s16 target_y, s16 target_z) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometPart *parts = BhComet_GetParts();
    BhCometActor *actor = &actors[actor_id];
    s16 part_chain[14];
    s32 tip_pos[3];
    s16 c_child;
    s16 n1_idx;
    s16 n1_child;
    s16 n2_idx;
    s16 n2_child;
    s16 n3_idx;
    s16 n3_child;
    s8 step_result;

    if ((actor->flags & BH_COMET_FLAG_ACTION_4000) == 0U) {
        return;
    }

    c_child = (s16)parts[part_c].child_idx;
    n1_idx = (s16)parts[part_c].next_idx;
    n1_child = (s16)parts[n1_idx].child_idx;
    n2_idx = (s16)parts[n1_idx].next_idx;
    n2_child = (s16)parts[n2_idx].child_idx;
    n3_idx = (s16)parts[n2_idx].next_idx;
    n3_child = (s16)parts[n3_idx].child_idx;

    part_chain[0] = part_a;
    part_chain[1] = part_b;
    part_chain[2] = part_c;
    part_chain[3] = c_child;
    part_chain[4] = (s16)parts[c_child].child_idx;
    part_chain[5] = n1_idx;
    part_chain[6] = n1_child;
    part_chain[7] = (s16)parts[n1_child].child_idx;
    part_chain[8] = n2_idx;
    part_chain[9] = n2_child;
    part_chain[10] = (s16)parts[n2_child].child_idx;
    part_chain[11] = n3_idx;
    part_chain[12] = n3_child;
    part_chain[13] = (s16)parts[n3_child].child_idx;

    step_result = WorldGrid_075(actor_id, 0xEU, 5, part_chain, &gCometData_0024);

    if (actor->seq_step == 3U) {
        Comet_Task_065(actor_id, 0U, part_chain[2], tip_pos);
        HudAnd_078(target_x, target_y, target_z,
                   (s16)tip_pos[0], (s16)tip_pos[1], (s16)tip_pos[2], 1);
        Comet_Task_065(actor_id, 1U, part_chain[5], tip_pos);
        HudAnd_078(target_x, target_y, target_z,
                   (s16)tip_pos[0], (s16)tip_pos[1], (s16)tip_pos[2], 1);
        Comet_Task_065(actor_id, 2U, part_chain[8], tip_pos);
        HudAnd_078(target_x, target_y, target_z,
                   (s16)tip_pos[0], (s16)tip_pos[1], (s16)tip_pos[2], 1);
        Comet_Task_065(actor_id, 3U, part_chain[11], tip_pos);
        HudAnd_078(target_x, target_y, target_z,
                   (s16)tip_pos[0], (s16)tip_pos[1], (s16)tip_pos[2], 1);
        WaveAnd_062(actor_id, 0x261);
        gArenaWork_0039 = 0x15E;
    } else {
        gArenaWork_0039 = 0x200;
    }

    if ((u8)step_result == 3U) {
        s32 i;

        HudAnd_070(target_x, target_y, target_z, 0x3E8, 0xFFU, 0xFFU, 0xFFU);
        for (i = 0; i < 3; i++) {
            actor->timer_1e = 0;
            CameraAnd_045(actor_id, 0, (u32)(Core_Routine_037() % 40));
        }
        WaveAnd_062(actor_id, 0x25C);
    }

    if ((u8)step_result == 5U) {
        actor->timer_1e = 0x28;
        actor->flags &= ~BH_COMET_FLAG_ACTION_4000;
    }
}

void Comet_Task_067(u8 actor_id, s16 part_a, s16 part_b) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometActor *actor = &actors[actor_id];
    s16 part_pair[2];
    s32 step_result;

    if ((actor->flags & BH_COMET_FLAG_ACTION_1000) == 0U) {
        return;
    }

    part_pair[0] = part_a;
    part_pair[1] = part_b;
    step_result = (u8)WorldGrid_075(actor_id, 2U, 6, part_pair, &gCometData_0026);
    if (((step_result % 2) == 0) && (step_result < 6)) {
        actor->timer_1e = 0;
        CameraAnd_046(actor_id, 1, 0xAU);
    }
    if (step_result == 6) {
        actor->timer_1e = 0;
        actor->flags &= ~BH_COMET_FLAG_ACTION_1000;
    }
}

void Comet_Task_068(u8 actor_id) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometPart *parts = BhComet_GetParts();
    BhCometEnemyDef *defs = BhComet_GetEnemyDefs();
    BhCometPlayer *player = BhComet_GetPlayer();
    BhCometActor *actor = &actors[actor_id];
    s16 part_root = (s16)parts[actor->part_index].child_idx;
    s16 part_a2 = (s16)parts[part_root].child_idx;
    s16 part_a0 = (s16)parts[part_root].next_idx;
    s16 part_9e = (s16)parts[part_a0].next_idx;
    s16 part_98 = (s16)parts[part_9e].next_idx;
    s16 step_a = (s16)parts[part_98].next_idx;
    s16 step_b = (s16)parts[step_a].next_idx;
    s16 step_c = (s16)parts[step_b].next_idx;
    s16 part_9c = (s16)parts[step_c].next_idx;
    s16 part_9a = (s16)parts[part_9c].child_idx;
    s32 aim_x;
    s32 aim_y;
    s32 aim_z;
    s32 dx_half;
    s32 dz_half;
    s32 dist_to_player;
    u8 move_mode;

    if (gCometData_0001 == 0) {
        VehiclePhysics_156(0x71);
        VehiclePhysics_156(0x7A);
        VehiclePhysics_156(0x91);
        VehiclePhysics_156(0x9A);
        gCometData_0001 = 1;
        WaveAnd_062(actor_id, 0x11);
        CameraAnd_061((s16)actor_id);
    }

    WeaponsAnd_070(&actor->pos_x, 0x19, 0, 0x226, &aim_x, &aim_y, &aim_z);
    dx_half = (s32)(player->pos_x - aim_x) >> 1;
    dz_half = (s32)(player->pos_z - aim_z) >> 1;
    dist_to_player = (s32)sqrtf((f32)((dx_half * dx_half) + (dz_half * dz_half))) * 2;

    defs[actor->type_id].height_offset = 0;
    SceneAnd_085((s32)actor_id);
    CameraAnd_037(actor_id, part_root, 0x2000);

    if ((gBhState_0017 & 7U) == 0U) {
        if ((actor->phase_3c != BH_COMET_POD_DETACHED) && ((s32)parts[part_a0].rot_z < 0x1F41)) {
            s32 pod_x;
            s32 pod_y;
            s32 pod_z;
            s32 ground_y;

            WeaponsAnd_070(&actor->pos_x, (s16)(parts[part_a0].pos_x - 0x96),
                           parts[part_a0].pos_y, parts[part_a0].pos_z,
                           &pod_x, &pod_y, &pod_z);
            ground_y = PlayerControl_012((s16)pod_x, (s16)pod_z) >> 8;
            if (ground_y < gArenaWork_0009) {
                ground_y = gArenaWork_0009;
            }
            HudAnd_050((s16)pod_x, (s16)ground_y, (s16)pod_z, (u8)actor->phase_3c);
        }

        if ((actor->pod_slot_3d != BH_COMET_POD_DETACHED) && ((s32)parts[part_9e].rot_z < 0x1F41)) {
            s32 pod_x;
            s32 pod_y;
            s32 pod_z;
            s32 ground_y;

            WeaponsAnd_070(&actor->pos_x, (s16)(parts[part_9e].pos_x + 0x96),
                           parts[part_9e].pos_y, parts[part_9e].pos_z,
                           &pod_x, &pod_y, &pod_z);
            ground_y = PlayerControl_012((s16)pod_x, (s16)pod_z) >> 8;
            if (ground_y < gArenaWork_0009) {
                ground_y = gArenaWork_0009;
            }
            HudAnd_050((s16)pod_x, (s16)ground_y, (s16)pod_z, (u8)actor->pod_slot_3d);
        }
    }

    CameraAnd_020(actor_id);

    if (((actor->flags & BH_COMET_FLAG_ACTION_MASK) == 0U) &&
        (CameraAnd_014(actor_id, (u16)BH_COMET_FLAG_ACTION_1000) != 0) &&
        (actor->target_valid != 0)) {
        u32 lunge_flag = actor->flags & BH_COMET_FLAG_ACTION_8000;

        if (((lunge_flag == 0U) && (dist_to_player < 0x1F4)) ||
            ((lunge_flag != 0U) && (dist_to_player < 0x3E8))) {
            actor->flags |= BH_COMET_FLAG_ACTION_2000;
            actor->seq_step = 0U;
        } else if (lunge_flag == 0U) {
            if (dist_to_player >= 0x3E9) {
                if ((Core_Routine_037() % 20) == 0) {
                    actor->flags |= BH_COMET_FLAG_ACTION_8000;
                } else if (actor->timer_1e == 0) {
                    actor->seq_step = 0U;
                    actor->flags |= BH_COMET_FLAG_ACTION_1000;
                }
            } else if (actor->timer_1e == 0) {
                actor->flags |= BH_COMET_FLAG_ACTION_4000;
                actor->seq_step = 0U;
            }
        }
    }

    Comet_Task_064(actor_id, dist_to_player, part_root, part_a2, part_98);
    Comet_Task_066(actor_id, part_root, part_a2, part_98, (s16)aim_x, (s16)aim_y, (s16)aim_z);
    Comet_Task_067(actor_id, part_9c, part_9a);

    if ((actor->flags & BH_COMET_FLAG_ACTION_8000) != 0U) {
        if ((CameraAnd_014(actor_id, (u16)BH_COMET_FLAG_ACTION_1000) != 0) &&
            (actor->pos_y >= (player->pos_y + 0x64)) &&
            ((player->pos_y + 0x12C) >= actor->pos_y) &&
            (actor->target_valid != 0) &&
            ((actor->anim_flags & 0x0EU) == 0U)) {
            move_mode = 1U;
        } else {
            move_mode = 0U;
            actor->flags &= ~BH_COMET_FLAG_ACTION_8000;
            actor->prev_speed = (s16)((Core_Routine_037() % 150) + 0x64);
            if ((actor->anim_flags & 8U) != 0U) {
                VehiclePhysics_035(&player->pos_x, (u16)(actor->yaw - BH_COMET_QUARTER_TURN), 0, 50.0f);
                WaveAnd_062(actor_id, 0x258);
            }
        }
        Comet_Task_044(actor_id, 0x10E, move_mode, part_9e, part_a0, 0x36B0, -0x1388, 0x09C4, 0.1f);
    } else {
        if (CameraAnd_014(actor_id, (u16)BH_COMET_FLAG_ACTION_2000) != 0) {
            if (actor->target_valid == 0) {
                move_mode = 3U;
            } else if (dist_to_player < (0x1F4 - actor->speed)) {
                move_mode = 2U;
            } else if ((actor->speed + 0x258) < dist_to_player) {
                move_mode = 1U;
            } else {
                move_mode = 3U;
            }
        } else {
            move_mode = 0U;
        }
        Comet_Task_044(actor_id, 0x10E, move_mode, part_9e, part_a0, 0x1F40, -0x1388, 0x09C4, 0.1f);
    }

    actor->timer_26 = move_mode;
    if (actor->timer_1e != 0) {
        actor->timer_1e = (s16)(actor->timer_1e - 1);
    }
}

void Comet_Task_069(s32 unused_arg) {
    (void)unused_arg;
}

void Comet_Task_070(u8 actor_id) {
    BhCometActor *actors = BhComet_GetActors();
    BhCometPart *parts = BhComet_GetParts();
    BhCometEnemyDef *defs = BhComet_GetEnemyDefs();
    BhCometActor *actor = &actors[actor_id];
    s16 part_chain[16];
    s32 leg0_pos[3];
    s32 leg2_pos[3];
    s32 leg1_pos[3];
    s32 leg3_pos[3];
    s16 root_child;
    s16 part_ec;
    s16 part_ea;
    s8 step_result;
    u16 angle;
    f32 step_x;
    f32 step_z;

    if ((actor->flags & BH_COMET_FLAG_ACTIVE) == 0U) {
        actor->seq_step = 0U;
        actor->prev_speed = BH_COMET_BOSS_TIMER_RESET;
        HudAnd_051(actor->phase_3c);
        HudAnd_051(actor->pod_slot_3d);
        actor->phase_3c = BH_COMET_POD_DETACHED;
        actor->pod_slot_3d = BH_COMET_POD_DETACHED;
        WaveAnd_062(actor_id, 0x11);
        return;
    }

    root_child = (s16)parts[actor->part_index].child_idx;
    part_ec = (s16)parts[root_child].next_idx;
    part_ea = (s16)parts[part_ec].next_idx;

    part_chain[0] = root_child;
    part_chain[1] = (s16)parts[root_child].child_idx;
    part_chain[2] = (s16)parts[part_ea].next_idx;
    part_chain[3] = (s16)parts[part_chain[2]].child_idx;
    part_chain[4] = (s16)parts[part_chain[3]].child_idx;
    part_chain[5] = (s16)parts[part_chain[2]].next_idx;
    part_chain[6] = (s16)parts[part_chain[5]].child_idx;
    part_chain[7] = (s16)parts[part_chain[6]].child_idx;
    part_chain[8] = (s16)parts[part_chain[5]].next_idx;
    part_chain[9] = (s16)parts[part_chain[8]].child_idx;
    part_chain[10] = (s16)parts[part_chain[9]].child_idx;
    part_chain[11] = (s16)parts[part_chain[8]].next_idx;
    part_chain[12] = (s16)parts[part_chain[11]].child_idx;
    part_chain[13] = (s16)parts[part_chain[12]].child_idx;
    part_chain[14] = (s16)parts[part_chain[11]].next_idx;
    part_chain[15] = (s16)parts[part_chain[14]].child_idx;

    step_result = WorldGrid_075(actor_id, 0x10U, 9, part_chain, &gCometData_0027);
    Comet_Task_044(actor_id, 0x10E, 0U, part_ea, part_ec, 0x1F40, -0x1388, 0x09C4, 0.1f);

    switch ((u8)step_result) {
    case BH_COMET_BOSS_STEP_A:
        CameraAnd_066(actor_id, part_chain[15],
                      (s16)(parts[part_chain[15]].pos_x + parts[part_chain[14]].pos_x),
                      (s16)(parts[part_chain[15]].pos_y + parts[part_chain[14]].pos_y),
                      (s16)(parts[part_chain[15]].pos_z + parts[part_chain[14]].pos_z),
                      0, 0x28, 0);
        break;
    case BH_COMET_BOSS_STEP_B:
        angle = (u16)(actor->yaw & BH_COMET_ANGLE_MASK);
        step_x = (f32)(((f64)(f32)sins(angle) / BH_COMET_TRIG_SCALE) * 15.0);
        step_z = (f32)(((f64)(f32)coss(angle) / BH_COMET_TRIG_SCALE) * -15.0);
        CameraAnd_066(actor_id, part_chain[7],
                      (s16)(parts[part_chain[7]].pos_x + parts[part_chain[5]].pos_x + parts[part_chain[6]].pos_x),
                      (s16)(parts[part_chain[7]].pos_x + parts[part_chain[5]].pos_y + parts[part_chain[6]].pos_y),
                      (s16)(parts[part_chain[7]].pos_x + parts[part_chain[5]].pos_z + parts[part_chain[6]].pos_z),
                      (s8)(s32)step_x, 0x0F, (s8)(s32)step_z);
        break;
    case BH_COMET_BOSS_STEP_C:
        angle = (u16)((actor->yaw + BH_COMET_HALF_TURN) & BH_COMET_ANGLE_MASK);
        step_x = (f32)(((f64)(f32)sins(angle) / BH_COMET_TRIG_SCALE) * 15.0);
        step_z = (f32)(((f64)(f32)coss(angle) / BH_COMET_TRIG_SCALE) * -15.0);
        CameraAnd_066(actor_id, part_chain[13],
                      (s16)(parts[part_chain[13]].pos_x + parts[part_chain[11]].pos_x + parts[part_chain[12]].pos_x),
                      (s16)(parts[part_chain[13]].pos_x + parts[part_chain[11]].pos_y + parts[part_chain[12]].pos_y),
                      (s16)(parts[part_chain[13]].pos_x + parts[part_chain[11]].pos_z + parts[part_chain[12]].pos_z),
                      (s8)(s32)step_x, 0x0F, (s8)(s32)step_z);
        break;
    case BH_COMET_BOSS_STEP_D:
        angle = (u16)((actor->yaw + BH_COMET_QUARTER_TURN) & BH_COMET_ANGLE_MASK);
        step_x = (f32)(((f64)(f32)sins(angle) / BH_COMET_TRIG_SCALE) * 15.0);
        step_z = (f32)(((f64)(f32)coss(angle) / BH_COMET_TRIG_SCALE) * -15.0);
        CameraAnd_066(actor_id, root_child,
                      parts[root_child].pos_x, parts[root_child].pos_y, parts[root_child].pos_z,
                      (s8)(s32)step_x, 5, (s8)(s32)step_z);
        DestructiblesAnd_034(actor->pos_x, actor->pos_y, actor->pos_z,
                             (u16)((defs[actor->type_id].hit_radius * 2) & BH_COMET_ANGLE_MASK),
                             0xAU, NULL);
        HudAnd_011(actor->pos_x, actor->pos_y, actor->pos_z,
                   0, 0x7F, 0, 0xDCU, 0xFFU, 0x64U, 0x14U, 0xFFU, 0xFFU, 0xC8U);
        actor->prev_speed = 0;
        WorldGrid_017((s32)actor_id, 0x14U);
        WorldGrid_017((s32)actor_id, 0x14U);
        WorldGrid_017((s32)actor_id, 0x17U);
        WorldGrid_017((s32)actor_id, 0x17U);
        WorldGrid_017((s32)actor_id, 0x15U);
        WorldGrid_017((s32)actor_id, 0x16U);
        break;
    default:
        break;
    }

    Comet_Task_065(actor_id, 0U, part_chain[2], leg0_pos);
    Comet_Task_065(actor_id, 2U, part_chain[8], leg2_pos);
    HudAnd_078((s16)leg0_pos[0], (s16)leg0_pos[1], (s16)leg0_pos[2],
               (s16)leg2_pos[0], (s16)leg2_pos[1], (s16)leg2_pos[2], 1);

    if ((s32)actor->seq_step < 6) {
        Comet_Task_065(actor_id, 1U, part_chain[5], leg1_pos);
        HudAnd_078((s16)leg0_pos[0], (s16)leg0_pos[1], (s16)leg0_pos[2],
                   (s16)leg1_pos[0], (s16)leg1_pos[1], (s16)leg1_pos[2], 1);
        HudAnd_078((s16)leg2_pos[0], (s16)leg2_pos[1], (s16)leg2_pos[2],
                   (s16)leg1_pos[0], (s16)leg1_pos[1], (s16)leg1_pos[2], 1);
    }

    if ((s32)actor->seq_step < 7) {
        Comet_Task_065(actor_id, 3U, part_chain[11], leg3_pos);
        HudAnd_078((s16)leg0_pos[0], (s16)leg0_pos[1], (s16)leg0_pos[2],
                   (s16)leg3_pos[0], (s16)leg3_pos[1], (s16)leg3_pos[2], 1);
        HudAnd_078((s16)leg2_pos[0], (s16)leg2_pos[1], (s16)leg2_pos[2],
                   (s16)leg3_pos[0], (s16)leg3_pos[1], (s16)leg3_pos[2], 1);
        if ((s32)actor->seq_step < 6) {
            HudAnd_078((s16)leg1_pos[0], (s16)leg1_pos[1], (s16)leg1_pos[2],
                       (s16)leg3_pos[0], (s16)leg3_pos[1], (s16)leg3_pos[2], 1);
        }
    }

    if ((gBhState_0017 % 6U) == 0U) {
        u16 rand_x = (u16)Core_Routine_037();
        u16 rand_y = (u16)Core_Routine_037();
        u16 rand_z = (u16)Core_Routine_037();
        s16 fx_x = (s16)((((s32)rand_x % 400) + actor->pos_x) - 0xC8);
        s16 fx_y = (s16)((((s32)rand_y % 400) + actor->pos_y) - 0xC8);
        s16 fx_z = (s16)((actor->pos_z - ((s32)rand_z % 200)) + 0xC8);

        DestructiblesAnd_034(fx_x, fx_y, fx_z, (u16)((Core_Routine_037() % 250) & BH_COMET_ANGLE_MASK), 0U, NULL);
        WaveAnd_058(NULL, 0xE8, actor->pos_x, actor->pos_y, actor->pos_z,
                    (f32)((f64)((f32)(Core_Routine_037() % 100) / 500.0f) + 0.9));
    }
}

void Comet_Task_071(void) {
    BhCometEnemyDef *defs = BhComet_GetEnemyDefs();
    BhCometEnemyDef *boss_def = &defs[BH_COMET_BOSS_TYPE_INDEX];
    f32 scale;
    u32 seg_addr;
    void *mtx_raw;
    s32 *mtx;

    gCometFlt_0003 = (f32)((f64)gCometData_0066 * BH_COMET_BOSS_SCALE_INV);
    scale = gCometFlt_0003;

    boss_def->hit_radius = (s16)(s32)(250.0f * scale);
    boss_def->hit_radius_sq = (s32)(62500.0f * scale * scale);
    boss_def->param_34 = (s16)(s32)(320.0f * scale);
    boss_def->param_36 = (s16)(s32)(500.0f * scale);
    boss_def->param_38 = (s16)(s32)(300.0f * scale);
    boss_def->height_offset = (s16)(s32)(190.0f * scale);

    seg_addr = BhComet_PtrToSegAddr(gRspSegment_0006);
    Audio_Routine_001(seg_addr);
    mtx_raw = Core_Routine_055((s32)seg_addr);
    mtx = mtx_raw;
    Render_Routine_005(gCometData_0066, mtx);
}
