/* America era enemy part positioning, hover/orbit combat AI, burst firing, and linked boss-part dispatch tasks. */
#include "game_api.h"
#include "eras/era_america_dispatch.h"

STATIC_ASSERT(sizeof(BhAmericaActor) == BH_AMERICA_ACTOR_STRIDE, "BhAmericaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhAmericaArenaPart) == BH_AMERICA_PART_STRIDE, "BhAmericaArenaPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhAmericaEnemyDef) == BH_AMERICA_ENEMY_DEF_STRIDE, "BhAmericaEnemyDef must be 0x68 bytes");

/* Resolves a 32-bit guest pointer integer into a generic pointer without casts. */
static void *BhAmerica_ResolveHandle(u32 addr) {
    BhAmericaHandleConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

void America_Task_060(s32 actor_id) {
    SceneAnd_081(actor_id & 0xFF, -0x7C, 0x12, 0x15);
}

void America_Task_061(u8 actor_id) {
    SceneAnd_081((s32)actor_id, 124, 18, 21);
    America_Task_058(actor_id, 0x22, 7, 0x4D, -1);
}

void America_Task_062(s32 actor_id) {
    SceneAnd_081(actor_id & 0xFF, 0x7C, 0x12, 0x15);
}

void America_Task_063(s32 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaArenaPart *parts = parts_raw;
    u8 idx = (u8)(actor_id & 0xFF);
    BhAmericaActor *actor = &actors[idx];
    s16 part_idx = actor->part_index;
    s8 child_part = parts[part_idx].child_idx;
    s32 part_offset[3];
    s32 world_x;
    s32 world_y;
    s32 world_z;
    u8 spawn_idx;

    SceneAnd_080((s8)part_idx, &parts[child_part].pos_x, part_offset);
    WeaponsAnd_070(&actor->pos_x, (s16)part_offset[0], (s16)part_offset[1], (s16)part_offset[2],
                   &world_x, &world_y, &world_z);

    spawn_idx = WorldGrid_016(BH_AMERICA_SPAWN_PROJ_KIND);
    if (spawn_idx != BH_AMERICA_ACTOR_NONE) {
        BhAmericaActor *spawned = &actors[spawn_idx];

        spawned->flags |= BH_AMERICA_FLAG_AIRBORNE;
        spawned->pos_x = (s16)world_x;
        spawned->pos_y = (s16)world_y;
        spawned->pos_z = (s16)world_z;
        spawned->aim_yaw = actor->yaw;
        spawned->speed = BH_AMERICA_SPAWN_SPEED;
        spawned->timer_2c = BH_AMERICA_SPAWN_TIMER;
        spawned->yaw = actor->yaw;
        WorldGrid_025((s32)spawn_idx);
    }
}

void America_Task_064(s32 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaArenaPart *parts = parts_raw;
    u8 idx = (u8)(actor_id & 0xFF);
    BhAmericaActor *actor = &actors[idx];
    s16 part_pair[2];
    u8 spin_step;
    void *mtx_raw;
    s32 *mtx;

    SceneAnd_081((s32)idx, -6, -0x73, 0x13);

    part_pair[0] = actor->part_index;
    part_pair[1] = (s16)parts[part_pair[0]].child_idx;

    if ((actor->flags & BH_AMERICA_FLAG_ATTACK_2000) != 0U) {
        s8 step_result;

        if ((s32)actor->state_timer < BH_AMERICA_ATTACK_RAMP_MAX) {
            actor->state_timer = (u8)(actor->state_timer + 1U);
        }
        step_result = WorldGrid_075(idx, 1U, 4, part_pair, &gAmericaData_0017);
        if (step_result == BH_AMERICA_STEP_FIRE) {
            America_Task_063((s32)idx);
            actor->counter_3c = (s8)(actor->counter_3c + 1);
            actor->timer_2c = BH_AMERICA_TIMER_INIT;
            actor->flags &= ~BH_AMERICA_FLAG_GROUND_FX;
        } else if (step_result == BH_AMERICA_STEP_FINISH) {
            actor->flags &= ~BH_AMERICA_FLAG_ATTACK_2000;
        }
        spin_step = actor->state_timer;
    } else if (actor->state_timer == 0U) {
        if ((actor->timer_2c == 0) && (actor->cooldown_3a == 0) &&
            (actor->counter_3c < BH_AMERICA_MAX_SHOTS)) {
            if (CameraAnd_014(idx, BH_AMERICA_SIGHT_RANGE) != 0) {
                if (actor->burst_count == 0U) {
                    actor->burst_count = BH_AMERICA_BURST_RESET;
                } else {
                    WaveAnd_062(idx, 0x13A);
                    actor->flags |= BH_AMERICA_FLAG_ATTACK_2000;
                    if (actor->burst_count == 1U) {
                        actor->cooldown_3a = BH_AMERICA_BURST_COOLDOWN;
                    }
                    actor->burst_count = (u8)(actor->burst_count - 1U);
                }
                actor->state_timer = 0U;
                actor->sub_state_36 = 0U;
            }
        }
        spin_step = actor->state_timer;
    } else {
        actor->state_timer = (u8)(actor->state_timer - 1U);
        spin_step = actor->state_timer;
    }

    parts[part_pair[1]].rot_z = (u16)(parts[part_pair[1]].rot_z +
                                      (u16)((u32)spin_step * BH_AMERICA_PART_ROT_STEP));
    WaveAnd_062(idx, 0x261);

    if (actor->timer_2c != 0) {
        actor->timer_2c = (s16)(actor->timer_2c - BH_AMERICA_TIMER_STEP_16);
    }

    mtx_raw = Core_Routine_055((s32)(uintptr_t)gRspSegment_0005);
    mtx = mtx_raw;
    Render_Routine_005((s16)(BH_AMERICA_TIMER_INIT - actor->timer_2c), mtx);

    if (actor->cooldown_3a != 0) {
        actor->cooldown_3a = (s16)(actor->cooldown_3a - 1);
    }
}

void America_Task_065(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhAmericaActor *actors = actors_raw;

    SceneAnd_081((s32)actor_id, -6, -0x73, 0x13);
    actors[actor_id].timer_2c = BH_AMERICA_TIMER_INIT;
}

void America_Task_066(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhAmericaActor *actors = actors_raw;
    void *defs_raw = &gArenaWork_0015;
    BhAmericaEnemyDef *enemy_defs = defs_raw;
    void *player_raw = BhAmerica_ResolveHandle(gBhState_0019);
    BhAmericaPlayer *player = player_raw;
    BhAmericaActor *actor = &actors[actor_id];
    s16 actor_type = (s16)actor->type_id;
    s32 ground_y;

    if (actor->timer_2c >= 2) {
        actor->speed = BH_AMERICA_SPAWN_SPEED;
    }
    actor->anim_yaw = (s16)(actor->anim_yaw + BH_AMERICA_ROTOR_SPIN_STEP);
    WaveAnd_062(actor_id, 0x265);

    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    if (ground_y < (actor->pos_y - enemy_defs[actor_type].height_offset)) {
        actor->flags |= BH_AMERICA_FLAG_AIRBORNE;
    } else {
        actor->flags &= ~BH_AMERICA_FLAG_AIRBORNE;
        actor->vel_y = 0;
    }

    if (actor->timer_2c != 0) {
        actor->timer_2c = (s16)(actor->timer_2c - 1);
        actor->flags |= BH_AMERICA_FLAG_GROUND_FX;
        if (((actor->flags & BH_AMERICA_FLAG_AIRBORNE) == 0U) && ((gBhState_0017 & 3U) == 0U)) {
            u16 dir_angle = (u16)((actor->yaw - BH_AMERICA_QUARTER_TURN) & BH_AMERICA_FULL_ANGLE_MASK);
            f32 dir_x = (f32)((f64)(f32)sins(dir_angle) / BH_AMERICA_TRIG_SCALE);
            f32 dir_z = (f32)-((f64)(f32)coss(dir_angle) / BH_AMERICA_TRIG_SCALE);
            u8 alpha = (u8)((Core_Routine_037() % 155) + BH_AMERICA_HOVER_TIME_BASE);

            HudAnd_011(actor->pos_x, actor->pos_y, actor->pos_z,
                       (s8)(s32)(dir_x * BH_AMERICA_DUST_VEL_SCALE), 0x7F,
                       (s8)(s32)(dir_z * BH_AMERICA_DUST_VEL_SCALE),
                       0x32U, 0xC8U, 6U, 2U, 0xFFU, 0xFFU, alpha);
        }
        if (actor->timer_2c == 0) {
            actor->flags &= ~BH_AMERICA_FLAG_GROUND_FX;
            actor->flags |= BH_AMERICA_FLAG_ORBIT_MODE;
            actor->orbit_dist_48 = (s16)((Core_Routine_037() % BH_AMERICA_ORBIT_DIST_SPAN) +
                                         BH_AMERICA_ORBIT_DIST_MIN);
            actor->burst_count = (u8)((Core_Routine_037() % BH_AMERICA_BURST_TIME_SPAN) +
                                      BH_AMERICA_BURST_TIME_BASE);
        }
    } else if (actor->burst_count == 0U) {
        s32 dx = actor->pos_x - actor->target_x;
        s32 dz = actor->pos_z - actor->target_z;

        if ((s32)sqrtf((f32)((dx * dx) + (dz * dz))) < BH_AMERICA_HIT_DIST_LIMIT) {
            actor->flags |= BH_AMERICA_FLAG_STOP_CHASE;
        }
        if ((actor->flags & BH_AMERICA_FLAG_STOP_CHASE) == 0U) {
            WorldGrid_058(actor_id);
        }
        if (actor->counter_3c != 0) {
            actor->counter_3c = (s8)(actor->counter_3c - 1);
        } else {
            actor->flags |= BH_AMERICA_FLAG_ORBIT_MODE;
            actor->flags &= ~BH_AMERICA_FLAG_STOP_CHASE;
            actor->orbit_dist_48 = (s16)((Core_Routine_037() % BH_AMERICA_ORBIT_DIST_SPAN) +
                                         BH_AMERICA_ORBIT_DIST_MIN);
            actor->burst_count = (u8)((Core_Routine_037() % BH_AMERICA_BURST_TIME_SPAN) +
                                      BH_AMERICA_HOVER_TIME_BASE);
        }
    } else {
        s32 dist = CameraAnd_012(&actor->pos_x, &player->pos_x);

        WorldGrid_058(actor_id);
        if ((actor->orbit_dist_48 + BH_AMERICA_ORBIT_HYSTERESIS) < dist) {
            actor->flags |= BH_AMERICA_FLAG_CHASE_FAR;
            actor->flags &= ~(BH_AMERICA_FLAG_HOLD_DIST | BH_AMERICA_FLAG_MOVE_STEP);
        } else if ((actor->orbit_dist_48 - BH_AMERICA_ORBIT_HYSTERESIS) < dist) {
            actor->flags |= BH_AMERICA_FLAG_HOLD_DIST;
            actor->flags &= ~(BH_AMERICA_FLAG_STRAFE_8000 | BH_AMERICA_FLAG_CHASE_FAR |
                              BH_AMERICA_FLAG_MOVE_STEP);
        } else {
            actor->flags |= (BH_AMERICA_FLAG_CHASE_FAR | BH_AMERICA_FLAG_MOVE_STEP);
            actor->flags &= ~BH_AMERICA_FLAG_HOLD_DIST;
        }

        if (actor->burst_count != 0U) {
            actor->burst_count = (u8)(actor->burst_count - 1U);
            if (actor->burst_count == 0U) {
                actor->flags &= ~BH_AMERICA_FLAG_ORBIT_MODE;
                actor->flags |= BH_AMERICA_FLAG_CHASE_FAR;
                actor->flags &= ~(BH_AMERICA_FLAG_HOLD_DIST | BH_AMERICA_FLAG_MOVE_STEP);
                actor->target_x = player->pos_x;
                actor->counter_3c = BH_AMERICA_ORBIT_RESET_WAIT;
                actor->target_z = player->pos_z;
            }
        }
    }

    if (CameraAnd_053(actor_id, 0x32, 0U) != 0) {
        s16 cos_ring = (s16)(s32)(((f64)(f32)coss((u16)actor->yaw) / BH_AMERICA_TRIG_SCALE) *
                                  BH_AMERICA_RING_RADIUS_SCALE);
        s16 sin_ring = (s16)(s32)(((f64)(f32)sins((u16)actor->yaw) / BH_AMERICA_TRIG_SCALE) *
                                  BH_AMERICA_RING_RADIUS_SCALE);
        s16 aim_cos;
        s16 aim_sin;
        s16 aim_target_x;
        s16 aim_target_z;

        HudAnd_011(actor->pos_x, (s16)(actor->pos_y - 0x32), actor->pos_z,
                   (s8)cos_ring, 0x1E, (s8)sin_ring,
                   0x46U, 0x1EU, 0x14U, 0x32U, 0xFFU, 0xFFU, 0U);

        if ((gBhState_0017 & 1U) == 0U) {
            DestructiblesAnd_037(actor->pos_x, actor->pos_y, actor->pos_z, 0x4CU, 0U);
        }

        aim_cos = coss((u16)actor->aim_yaw);
        aim_sin = sins((u16)actor->aim_yaw);
        aim_target_x = (s16)(s32)((f64)player->pos_x -
                                  (((f64)(f32)aim_cos / BH_AMERICA_TRIG_SCALE) *
                                   BH_AMERICA_TARGET_BACK_OFFSET));
        aim_target_z = (s16)(s32)((f64)player->pos_z -
                                  (((f64)(f32)aim_sin / BH_AMERICA_TRIG_SCALE) *
                                   BH_AMERICA_TARGET_BACK_OFFSET));
        WeaponsAnd_046(&player->pos_x, 0xFA, aim_target_x, aim_target_z);

        if ((player->type_id != 0U) && (actor->state_timer == 0U)) {
            WaveAnd_062(actor_id, 0x264);
            actor->state_timer = 1U;
        }
    } else {
        actor->state_timer = 0U;
    }
}

void America_Task_067(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaArenaPart *parts = parts_raw;
    void *spawn_raw = &gAmericaData_0030;
    const BhAmericaSpawnOffset *spawn_src = spawn_raw;
    BhAmericaSpawnOffset local_offset = *spawn_src;
    BhAmericaActor *actor = &actors[actor_id];
    void *pair_raw = &actors[actor->linked_actor];
    const BhAmericaLinkedPair *pair = pair_raw;
    s16 part_b = (s16)parts[parts[actor->part_index].child_idx].next_idx;
    BhAmericaArenaPart *part_b_ptr = &parts[part_b];
    s16 part_c = (s16)part_b_ptr->next_idx;
    s32 world_x = 0;
    s32 world_y = 0;
    s32 world_z = 0;

    (void)local_offset;

    if ((actor->flags & BH_AMERICA_FLAG_INIT_DONE) == 0U) {
        CameraAnd_061((s16)actor_id);
        WeaponsAnd_079();
        SceneAnd_078();
        actors[pair->slot_a].timer_2c = (s16)(actors[pair->slot_a].timer_2c +
                                              BH_AMERICA_TIMER_STEP_20);
        actors[pair->slot_b].timer_2c = (s16)(actors[pair->slot_b].timer_2c +
                                              BH_AMERICA_TIMER_STEP_20);
        actor->timer_2c = BH_AMERICA_BOSS_PREP_TIMER;
        DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x12CU, 3U);
        WaveAnd_062(actor_id, 0x11);
    } else if (actor->timer_2c >= BH_AMERICA_BOSS_WAIT_TICK) {
        America_Task_051(actor_id, 0x258, 0U, part_c, part_b,
                         0x1F40, -0x1388, 0x9C4, BH_AMERICA_SCALE_UNIT_100);
    }

    if (actor->timer_2c == BH_AMERICA_BOSS_FIRE_TICK) {
        BhAmericaArenaPart *part_c_ptr = &parts[part_c];

        WeaponsAnd_070(&actor->pos_x, part_b_ptr->pos_x, part_b_ptr->pos_y, part_b_ptr->pos_z,
                       &world_x, &world_y, &world_z);
        DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x12CU, 3U);
        CameraAnd_065(part_b);

        WeaponsAnd_070(&actor->pos_x, part_c_ptr->pos_x, part_c_ptr->pos_y, part_c_ptr->pos_z,
                       &world_x, &world_y, &world_z);
        DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x12CU, 3U);
        CameraAnd_065(part_c);

        actor->flags |= (BH_AMERICA_FLAG_AIRBORNE | BH_AMERICA_FLAG_TRIGGER_1000);
        actor->speed = 0;
    }

    if (((actor->flags & BH_AMERICA_FLAG_AIRBORNE) == 0U) &&
        ((actor->flags & BH_AMERICA_FLAG_TRIGGER_1000) != 0U)) {
        actor->flags &= ~BH_AMERICA_FLAG_TRIGGER_1000;
        WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, BH_AMERICA_WAVE_PULSE_SPEED);
        WaveAnd_062(actor_id, 0x13D);
        DestructiblesAnd_028(actor->pos_x, actor->pos_y, actor->pos_z,
                             0x320, 0xC, 0x10, 0x28U, 0xFFU, 0xA6U, 0x85U, 0x2FU);
        HudAnd_011(actor->pos_x, actor->pos_y, actor->pos_z,
                   0, 0x7F, 0, 0x64U, 0xFFU, 0x3CU, 0x14U, 0x6AU, 0x53U, 0U);
        DestructiblesAnd_067(0xFF);
        CameraAnd_061((s16)actor_id);
    }

    SceneAnd_090((s32)actor_id);
    WaveAnd_062(actor_id, 0x28);
}

void America_Task_068(u8 actor_id, s16 off_x, s16 off_y, s16 off_z) {
    void *actors_raw = &gBhState_0007;
    BhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaArenaPart *parts = parts_raw;
    BhAmericaActor *actor = &actors[actor_id];
    s16 root_part = actor->part_index;
    s8 child_part = parts[root_part].child_idx;
    s16 leaf_next = (s16)parts[parts[child_part].child_idx].next_idx;

    if ((actor->flags & BH_AMERICA_FLAG_INIT_DONE) == 0U) {
        s32 world_x;
        s32 world_y;
        s32 world_z;

        WeaponsAnd_070(&actor->pos_x, off_x, off_y, off_z, &world_x, &world_y, &world_z);
        DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x96U, 0U);

        actor->flags |= BH_AMERICA_FLAG_TRIGGER_1000;
        actor->timer_2c = BH_AMERICA_TURRET_PREP_TIMER;
        actor->sub_state_36 = 0U;
        actor->burst_count = 3U;

        if ((actor->flags & BH_AMERICA_FLAG_DOUBLE_SHOT) != 0U) {
            s32 part_offset[3];
            s16 local_pos[3];

            actor->burst_count = 2U;
            SceneAnd_080(child_part, &parts[leaf_next].pos_x, part_offset);
            local_pos[0] = (s16)part_offset[0];
            local_pos[1] = (s16)part_offset[1];
            local_pos[2] = (s16)part_offset[2];
            SceneAnd_080((s8)root_part, local_pos, part_offset);
            WeaponsAnd_070(&actor->pos_x, (s16)part_offset[0], (s16)part_offset[1], (s16)part_offset[2],
                           &world_x, &world_y, &world_z);
            DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x1F4U, 2U);
            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, 0x1F4U, 6U);
        }
        WaveAnd_062(actor_id, 0x11);
    }

    if (actor->timer_2c == 1) {
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, 0x1F4U, 6U);
    }
}

void America_Task_069(u8 actor_id) {
    SceneAnd_081((s32)actor_id, -124, 18, 21);
    America_Task_068(actor_id, -0x80, 0, 0);
}

void America_Task_070(u8 actor_id) {
    SceneAnd_081((s32)actor_id, 124, 18, 21);
    America_Task_068(actor_id, 0x80, 0, 0);
}

void America_Task_071(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhAmericaActor *actors = actors_raw;
    BhAmericaActor *actor = &actors[actor_id];
    BhAmericaActor *linked_parent = &actors[actors[actor->linked_actor].linked_actor];

    SceneAnd_081((s32)actor_id, -6, -115, 19);
    if ((actor->flags & BH_AMERICA_FLAG_INIT_DONE) == 0U) {
        linked_parent->flags |= BH_AMERICA_FLAG_TRIGGER_1000;
    }
    CameraAnd_076(actor_id, 0x14, 0, 3);
}
