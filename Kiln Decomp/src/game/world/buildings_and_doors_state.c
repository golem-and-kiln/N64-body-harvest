/* Drone hunter, wing-turret spawning, articulated jitter poses, and building-targeting state updates. */
#include "game_api.h"
#include "world/buildings_and_doors_state.h"

STATIC_ASSERT(sizeof(BhBldgActor) == 0x50, "BhBldgActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBldgParentActor) == 0x50, "BhBldgParentActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBldgPart) == 0x10, "BhBldgPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBldgPartPose) == 0x10, "BhBldgPartPose must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBldgAuxWork) == 0x68, "BhBldgAuxWork must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhBldgSlot) == 0x18, "BhBldgSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhBldgTypeInfo) == 0x20, "BhBldgTypeInfo must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhBldgEraZoneTable) == 0x200, "BhBldgEraZoneTable must be 0x200 bytes");

/* Resolves the active player/vehicle pointer stored in gBhState_0019 without plain pointer casts. */
static BhBldgPlayerEntity *BhBldg_GetPlayerEntity(void) {
    BhBldgAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Initializes a spawned wing-turret actor from its parent actor with a fixed yaw offset. */
static void BhBldg_InitTurretWing(BhBldgActor *wing, const BhBldgActor *src, s16 yaw_offset) {
    wing->speed_12 = 0x380;
    wing->flags |= BH_BLDG_FLAG_BIT_30;
    wing->slot_10 = 0x320;
    wing->spawn_count = (u8)(src->spawn_count + 1U);
    wing->yaw = src->yaw;
    wing->base_yaw = (s16)(src->yaw + yaw_offset);
}

/* Samples a signed random offset centered around zero within jitter_range. */
static s16 BhBldg_SampleJitterOffset(u16 jitter_range) {
    s32 half_range = (s32)jitter_range / 2;
    s32 scaled = (Core_Routine_037() * (s32)jitter_range) / 0x10000;

    return (s16)(scaled - half_range);
}

/* Refreshes part animation state and queues a jittered pose when the part is idle. */
static void BhBldg_ApplyJitterPose(s16 part_idx, const void *base_pose_addr, u16 jitter_range) {
    void *parts_raw = &gArenaWork_0002;
    BhBldgPart *parts = parts_raw;
    const BhBldgPartPose *base_pose = base_pose_addr;
    BhBldgPartPose pose = *base_pose;

    WorldGrid_074(part_idx);
    if (parts[part_idx].state_0E == 0) {
        pose.angle_x = BhBldg_SampleJitterOffset(jitter_range);
        pose.angle_y = BhBldg_SampleJitterOffset(jitter_range);
        pose.angle_z = BhBldg_SampleJitterOffset(jitter_range);
        WorldGrid_072((u8)part_idx, &pose);
    }
}

/* Walks the 4-hop articulated limb chain from a root part to its terminal segment. */
static s8 BhBldg_GetTipPartIdx(const BhBldgPart *parts, s16 root_part_idx) {
    s8 node_a = parts[root_part_idx].child_c;
    s8 node_b = parts[node_a].child_c;
    s8 node_c = parts[node_b].child_d;

    return parts[node_c].child_d;
}

/* Assigns a building target to a drone hunter and raises its target Y by the building height. */
static void BhBldg_AssignBuildingTarget(u8 actor_idx,
                                        BhBldgActor *actor,
                                        const BhBldgSlot *buildings,
                                        const BhBldgTypeInfo *bldg_types,
                                        u8 bldg_idx) {
    WorldGrid_062(actor_idx, bldg_idx);
    actor->target_y = (s16)(actor->target_y + bldg_types[buildings[bldg_idx].type_id].height_00 + 0xC8);
}

u8 BuildingsAnd_037(u8 actor_idx) {
    u8 spawned_idx = WorldGrid_016(0x20U);

    if (spawned_idx != BH_BLDG_SLOT_INVALID_U8) {
        void *actors_raw = &gBhState_0007;
        BhBldgActor *actors = actors_raw;
        BhBldgActor *spawned = &actors[spawned_idx];
        const BhBldgActor *src = &actors[actor_idx];

        spawned->speed_12 = 0xE0;
        spawned->pos_x = src->pos_x;
        spawned->pos_z = src->pos_z;
        if (gBhState_0004 < 3) {
            spawned->spawn_count = 1U;
        }
    }

    return spawned_idx;
}

void BuildingsAnd_038(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBldgActor *actors = actors_raw;
    const BhBldgActor *src = &actors[actor_idx];
    u8 left_idx = BuildingsAnd_037(actor_idx);
    u8 right_idx = BuildingsAnd_037(actor_idx);

    if (left_idx != BH_BLDG_SLOT_INVALID_U8) {
        BhBldg_InitTurretWing(&actors[left_idx], src, BH_BLDG_YAW_QUARTER_TURN);
    }
    if (right_idx != BH_BLDG_SLOT_INVALID_U8) {
        BhBldg_InitTurretWing(&actors[right_idx], src, (s16)(-BH_BLDG_YAW_QUARTER_TURN));
    }
}

s32 BuildingsAnd_039(u8 actor_idx) {
    u8 spawned_idx = WorldGrid_016(2U);

    if (spawned_idx != BH_BLDG_SLOT_INVALID_U8) {
        void *actors_raw = &gBhState_0007;
        BhBldgActor *actors = actors_raw;
        BhBldgActor *src = &actors[actor_idx];
        BhBldgActor *spawned = &actors[spawned_idx];
        s32 world_x;
        s32 world_y;
        s32 world_z;

        WeaponsAnd_070(&src->pos_x, 0, 0, -0x32, &world_x, &world_y, &world_z);
        spawned->ready_state_48 = 0xE0;
        spawned->pos_x = (s16)world_x;
        spawned->pos_z = (s16)world_z;
        spawned->target_idx = (s16)actor_idx;
        spawned->parent_idx = actor_idx;
        spawned->flags |= BH_BLDG_FLAG_BIT_14;
        spawned->cooldown_2C = 0x10;
        spawned->init_flag_3D = src->init_flag_3D;

        if ((src->flags & BH_BLDG_FLAG_BIT_14) == 0U) {
            s16 human_idx = WorldGrid_079(src->pos_x, src->pos_z, 8);

            if ((u16)human_idx != BH_BLDG_SLOT_INVALID_U8) {
                spawned->target_idx = human_idx;
                spawned->flags |= BH_BLDG_FLAG_BIT_05;
                spawned->ready_state_48 = 0xE0;
            }
        }
        return 1;
    }

    return 0;
}

void BuildingsAnd_040(u8 actor_idx, s32 *out_x, s32 *out_y, s32 *out_z) {
    void *actors_raw = &gBhState_0007;
    BhBldgActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    const BhBldgPart *parts = parts_raw;
    BhBldgActor *actor = &actors[actor_idx];
    const BhBldgPart *part_a = &parts[actor->root_part_idx];
    const BhBldgPart *part_b = &parts[part_a->child_c];
    s32 local_x = part_b->pos_x + part_a->pos_x;
    s32 base_y = part_b->pos_y + part_a->pos_y;
    s32 base_z = part_b->pos_z + part_a->pos_z;
    u16 yaw = part_b->yaw_0A;
    s16 sin_a = sins(yaw);
    s16 cos_a = coss(yaw);
    s32 local_y = (s32)((f64)base_y + ((-50.0 * ((f64)(f32)cos_a / BH_BLDG_TRIG_SCALE)) -
                                       (65.0 * ((f64)(f32)sin_a / BH_BLDG_TRIG_SCALE))));
    s16 cos_b = coss(yaw);
    s16 sin_b = sins(yaw);
    s32 local_z = (s32)((f64)base_z + ((-50.0 * ((f64)(f32)sin_b / BH_BLDG_TRIG_SCALE)) +
                                       (65.0 * ((f64)(f32)cos_b / BH_BLDG_TRIG_SCALE))));

    WeaponsAnd_070(&actor->pos_x, (s16)local_x, (s16)local_y, (s16)local_z, out_x, out_y, out_z);
}

void BuildingsAnd_041(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBldgActor *actors = actors_raw;
    void *parents_raw = &gBhState_0007;
    BhBldgParentActor *parents = parents_raw;
    void *parts_raw = &gArenaWork_0002;
    const BhBldgPart *parts = parts_raw;
    void *aux_raw = &gArenaWork_0010;
    const BhBldgAuxWork *aux_table = aux_raw;
    void *bldgs_raw = &gBhState_0015;
    const BhBldgSlot *buildings = bldgs_raw;

    BhBldgActor *actor = &actors[actor_idx];
    u32 init_flags = actor->flags;
    u8 aux_idx = actor->aux_idx;
    s16 root_part = actor->root_part_idx;
    BhBldgParentActor *parent = &parents[actor->parent_idx];
    s32 time_scale = ((init_flags & BH_BLDG_FLAG_BITS_9_10) != 0U) ? 1 : 4;
    s16 target_speed = 0;
    u32 retarget_flag;
    u32 cur_flags;

    if ((actor->age_3A >= BH_BLDG_AGE_ABORT_THRESHOLD) && ((init_flags & BH_BLDG_FLAG_BIT_15) == 0U)) {
        parent->flags |= BH_BLDG_FLAG_BIT_13;
        CameraAnd_054(actor_idx);
        init_flags = actor->flags;
    }

    actor->age_3A = (s16)(actor->age_3A + time_scale);
    if (((init_flags & BH_BLDG_FLAG_BIT_15) != 0U) || (WorldGrid_060(actor_idx, &actor->base_yaw) == 0)) {
        u32 bit14_flag = init_flags & BH_BLDG_FLAG_BIT_14;

        if (actor->cooldown_2C > 0) {
            actor->cooldown_2C = (s16)(actor->cooldown_2C - time_scale);
        }

        if (((init_flags & BH_BLDG_FLAG_BIT_08) != 0U) && (bit14_flag == 0U)) {
            const BhBldgAuxWork *aux = &aux_table[aux_idx];
            u32 active_flags = actor->flags;
            s32 dx = actor->pos_x - actor->target_x;
            s32 dz = actor->pos_z - actor->target_z;
            s32 dist_thresh;

            target_speed = aux->speed_40;
            retarget_flag = init_flags & BH_BLDG_FLAG_BIT_13;
            if (retarget_flag != 0U) {
                dist_thresh = (((s32)(0xC8 - (s32)aux->range_51) / 30) + 3) << 8;
            } else {
                dist_thresh = 0x300;
            }

            if (((active_flags & BH_BLDG_FLAG_BITS_9_10) == 0U) ||
                (((dx * dx) + (dz * dz)) < (dist_thresh * dist_thresh)) ||
                ((actor->status_47 & BH_BLDG_STATUS_FLAG_01) != 0U)) {
                u32 cleared_flags = active_flags & ~BH_BLDG_FLAG_BIT_08;

                actor->flags = cleared_flags;
                if (retarget_flag != 0U) {
                    actor->flags = cleared_flags | BH_BLDG_FLAG_BIT_14;
                } else {
                    parent->flags |= BH_BLDG_FLAG_BIT_12;
                }
                actor->age_3A = 0;
            }
        } else {
            if ((actor->status_47 & BH_BLDG_STATUS_FLAG_01) != 0U) {
                target_speed = aux_table[aux_idx].speed_40;
            } else if (((actor->flags & (BH_BLDG_FLAG_BIT_08 | BH_BLDG_FLAG_BIT_14)) == 0U) &&
                       ((parent->flags & BH_BLDG_FLAG_BIT_12) == 0U) &&
                       ((s32)actor->spawn_count > 0)) {
                s16 human_idx = WorldGrid_079(actor->pos_x, actor->pos_z, 8);

                if (human_idx < (s16)BH_BLDG_SLOT_INVALID_U8) {
                    const BhBldgActor *human = &actors[human_idx];

                    osSyncPrintf("nearest human %d @ %d,%d\n",
                                 (s32)human_idx, (s32)human->pos_x, (s32)human->pos_z);
                    actor->target_x = human->pos_x;
                    actor->target_y = human->pos_y;
                    actor->target_z = human->pos_z;
                    actor->flags |= BH_BLDG_FLAG_BIT_08;
                    target_speed = aux_table[aux_idx].speed_40;
                }
            }
        }

        cur_flags = actor->flags;
        retarget_flag = init_flags & BH_BLDG_FLAG_BIT_13;
        if (((cur_flags & BH_BLDG_FLAG_BIT_15) == 0U) && ((cur_flags & BH_BLDG_FLAG_BITS_9_10) != 0U)) {
            s16 accel_step = (s16)(aux_table[aux_idx].accel_3E * time_scale);

            if (actor->speed_12 < target_speed) {
                actor->speed_12 = (s16)(actor->speed_12 + accel_step);
            } else if (target_speed < actor->speed_12) {
                actor->speed_12 = (s16)(actor->speed_12 - accel_step);
            }
        }

        if (((bit14_flag != 0U) || ((parent->flags & BH_BLDG_FLAG_BIT_12) != 0U)) &&
            ((s32)actor->spawn_count > 0) &&
            (actor->cooldown_2C <= 0)) {
            u32 ready_flags = actor->flags;

            if (((ready_flags & BH_BLDG_FLAG_BIT_15) == 0U) && ((actor->speed_12 >> 5) == 0)) {
                actor->cooldown_2C = 0x32;
                if ((ready_flags & BH_BLDG_FLAG_BITS_9_10) != 0U) {
                    actor->flags = ready_flags | BH_BLDG_FLAG_BIT_15;
                    actor->seq_step_36 = 0U;
                } else if (BuildingsAnd_039(actor_idx) != 0) {
                    actor->spawn_count = (u8)(actor->spawn_count - 1U);
                }
            }
        }

        cur_flags = actor->flags;
        if ((cur_flags & BH_BLDG_FLAG_BIT_15) != 0U) {
            if (parent->active_token_1B != BH_BLDG_SLOT_INVALID_U8) {
                s8 seq_state = 0;

                if ((cur_flags & BH_BLDG_FLAG_BITS_9_10) != 0U) {
                    s8 child_0 = parts[root_part].child_c;
                    s8 child_1 = parts[child_0].child_c;
                    s16 joint_chain[3];

                    joint_chain[0] = (s16)child_0;
                    joint_chain[1] = (s16)child_1;
                    joint_chain[2] = (s16)parts[child_1].child_d;
                    seq_state = WorldGrid_075(actor_idx, 3U, BH_BLDG_SEQ_DONE_8, joint_chain, &gGameData_0072);
                    cur_flags = actor->flags;
                }
                if (((cur_flags & BH_BLDG_FLAG_BITS_9_10) == 0U) || (seq_state == BH_BLDG_SEQ_DONE_8)) {
                    actor->flags = cur_flags & ~BH_BLDG_FLAG_BIT_15;
                    WorldGrid_018(parent->active_token_1B);
                    parent->active_token_1B = BH_BLDG_SLOT_INVALID_U8;
                    if ((s32)actor->stage_24 >= (s32)gBhState_0423) {
                        parent->flags |= BH_BLDG_FLAG_BIT_15 | BH_BLDG_FLAGS_BITS_13_14;
                        CameraAnd_054(actor_idx);
                        actor->spawn_count = 4U;
                    }
                }
            } else if (parent->slot_1E == BH_BLDG_SLOT_INVALID_U8) {
                if ((cur_flags & BH_BLDG_FLAG_BITS_9_10) != 0U) {
                    s16 pair_chain[2];
                    s8 seq_state;

                    pair_chain[0] = root_part;
                    pair_chain[1] = (s16)parts[root_part].child_c;
                    seq_state = WorldGrid_075(actor_idx, 2U, BH_BLDG_SEQ_DONE_3, pair_chain, &gGameData_0070);
                    if (seq_state == BH_BLDG_SEQ_EVENT_FIRE) {
                        WaveAnd_062(actor_idx, 1);
                        if (BuildingsAnd_039(actor_idx) != 0) {
                            actor->spawn_count = (u8)(actor->spawn_count - 1U);
                        }
                    }
                    if (seq_state == BH_BLDG_SEQ_DONE_3) {
                        actor->flags &= ~BH_BLDG_FLAG_BIT_15;
                    }
                } else {
                    actor->flags = cur_flags & ~BH_BLDG_FLAG_BIT_15;
                    if (BuildingsAnd_039(actor_idx) != 0) {
                        actor->spawn_count = (u8)(actor->spawn_count - 1U);
                    }
                }
            }
        } else if (((init_flags & BH_BLDG_FLAG_BIT_12) != 0U) && (actor->cooldown_2C <= 0)) {
            actor->flags = cur_flags & ~BH_BLDG_FLAGS_BITS_12_TO_15;
        }

        if (((retarget_flag != 0U) &&
             (((buildings[actor->target_idx].flags >> BH_BLDG_TRACK_SHIFT_BITS) & BH_BLDG_TRACK_MASK_04) != 0U)) ||
            (((buildings[actor->target_idx].flags >> BH_BLDG_TRACK_SHIFT_BITS) & BH_BLDG_TRACK_MASK_01) == 0U)) {
            actor->flags &= ~BH_BLDG_FLAGS_BITS_13_14;
        }
    }
}

void BuildingsAnd_042(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    const BhBldgActor *actors = actors_raw;
    void *parents_raw = &gBhState_0007;
    BhBldgParentActor *parents = parents_raw;
    BhBldgParentActor *parent = &parents[actors[actor_idx].parent_idx];

    if (parent->burst_timer_10 <= 0) {
        BuildingsAnd_041(actor_idx);
        return;
    }

    parent->burst_timer_10--;
    parent->flags &= ~BH_BLDG_FLAGS_BITS_16_17;
}

void BuildingsAnd_043(s16 part_idx, u16 jitter_range) {
    BhBldg_ApplyJitterPose(part_idx, &gGameData_0073, jitter_range);
}

void BuildingsAnd_044(s32 actor_idx_arg, s16 part_idx, u16 jitter_range) {
    void *actors_raw = &gBhState_0007;
    const BhBldgActor *actors = actors_raw;
    const BhBldgActor *actor = &actors[(u8)(actor_idx_arg & 0xFF)];
    s32 aim_yaw = actor->aim_yaw_2A;
    s32 base_yaw = actor->base_yaw;

    if (aim_yaw >= 0x8001) {
        aim_yaw = 0xFFFF - aim_yaw;
    }
    if (base_yaw >= 0x8001) {
        base_yaw = 0xFFFF - base_yaw;
    }

    if (((actor->speed_12 > 0) || (aim_yaw >= (base_yaw + 0x3E8)) || ((base_yaw - 0x3E8) >= aim_yaw)) &&
        ((actor->flags & 0x1A0U) != 0U)) {
        BhBldg_ApplyJitterPose(part_idx, &gGameData_0074, jitter_range);
    }
}

void BuildingsAnd_045(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBldgActor *actors = actors_raw;
    BhBldgActor *actor = &actors[actor_idx];
    const BhBldgPlayerEntity *player = BhBldg_GetPlayerEntity();
    s16 target_dx = (s16)(actor->target_x - actor->pos_x);
    s16 target_dz = (s16)(actor->target_z - actor->pos_z);
    s16 aim_yaw = Core_Routine_035((f32)(-target_dz), (f32)target_dx);
    s16 player_dx = (s16)(player->pos_x - actor->pos_x);
    s16 player_dz = (s16)(player->pos_z - actor->pos_z);
    s32 yaw_diff = (s32)aim_yaw - (s32)Core_Routine_035((f32)player_dx, (f32)player_dz);
    s32 abs_diff = ABS(yaw_diff);

    if (abs_diff < BH_BLDG_YAW_QUARTER_TURN) {
        aim_yaw = (s16)(aim_yaw + BH_BLDG_YAW_HALF_TURN);
    }

    actor->lock_timer_34 = 0x78;
    actor->status_47 |= BH_BLDG_STATUS_FLAG_01;
    actor->aim_yaw_2A = aim_yaw;
}

void BuildingsAnd_046(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBldgActor *actors = actors_raw;
    void *parents_raw = &gBhState_0007;
    BhBldgParentActor *parents = parents_raw;
    void *parts_raw = &gArenaWork_0002;
    BhBldgPart *parts = parts_raw;
    void *aux_raw = &gArenaWork_0010;
    const BhBldgAuxWork *aux_table = aux_raw;
    void *player_raw = BhBldg_GetPlayerEntity();
    s16 *player_pos = player_raw;

    BhBldgActor *actor = &actors[actor_idx];
    u8 aux_idx = actor->aux_idx;
    s16 child_part_idx = (s16)parts[actor->root_part_idx].child_c;
    BhBldgParentActor *parent = &parents[actor->parent_idx];
    u32 parent_flags;
    s32 world_x;
    s32 world_y;
    s32 world_z;

    CameraAnd_037(actor_idx, child_part_idx, 0x17E8);
    actor->flags |= BH_BLDG_FLAG_BIT_27 | BH_BLDG_FLAG_BIT_15 | BH_BLDG_FLAG_BIT_08;

    parent_flags = parent->flags;
    parent->burst_timer_10--;
    if ((parent_flags & BH_BLDG_FLAG_BIT_16) != 0U) {
        s16 pair_chain[2];
        s8 seq_state;

        if (parent->burst_timer_10 == 0) {
            parent->burst_timer_10 = 1;
        }
        pair_chain[0] = actor->root_part_idx;
        pair_chain[1] = (s16)parts[actor->root_part_idx].child_c;
        seq_state = WorldGrid_075(actor_idx, 2U, BH_BLDG_SEQ_DONE_5, pair_chain, &gGameData_0071);
        if ((actor->seq_step_36 == 2U) || (seq_state == BH_BLDG_SEQ_EVENT_FIRE)) {
            if (CameraAnd_042(actor_idx, 1, (s16)(CameraAnd_044(0x40, 0x1FU) + BH_BLDG_YAW_HALF_TURN)) != 0) {
                WaveAnd_062(actor_idx, 0xA);
                actor->anim_timer_1E = 8;
            }
            actor->anim_timer_1E--;
        }
        if (seq_state == BH_BLDG_SEQ_DONE_5) {
            parent->flags &= ~BH_BLDG_FLAG_BIT_16;
        }
        return;
    }

    if ((parent_flags & BH_BLDG_FLAG_BIT_17) != 0U) {
        const BhBldgPart *part = &parts[child_part_idx];

        if (parent->burst_timer_10 == 0) {
            parent->burst_timer_10 = 1;
        }
        if (actor->anim_timer_1E > 0) {
            actor->anim_timer_1E--;
        } else {
            parent->flags &= ~BH_BLDG_FLAG_BIT_17;
            CameraAnd_046(actor_idx, 0, (u32)(0x2D - (gBhState_0004 * 5)));
        }

        WeaponsAnd_070(&actor->pos_x,
                       part->pos_x,
                       (s16)(part->pos_y + 0xA),
                       (s16)(part->pos_z + 0x37),
                       &world_x, &world_y, &world_z);
        HudAnd_012((s16)world_x, (s16)world_y, (s16)world_z, 0x8CU, 0xAU, 0x10U, 0x28U);
        return;
    }

    CameraAnd_050(actor_idx, 0x15E, 0x1F4);
    if (CameraAnd_014(actor_idx, 0x4000U) != 0) {
        actor->flags &= ~BH_BLDG_FLAG_BIT_06;
        if ((gBhState_0017 % (u32)((Core_Routine_037() % 5) + 4)) == 0U) {
            const BhBldgPart *part = &parts[child_part_idx];

            WeaponsAnd_070(&actor->pos_x,
                           part->pos_x,
                           (s16)(part->pos_y + 0xA),
                           (s16)(part->pos_z + 0x14),
                           &world_x, &world_y, &world_z);
            HudAnd_044(0x28,
                       0x32,
                       (u8)(((Core_Routine_037() % 6) + 6) & 0xFF),
                       (s16)world_x,
                       (s16)world_y,
                       (s16)world_z);
            WaveAnd_058(&actor->pos_x, 0x13F, actor->pos_x, actor->pos_y, actor->pos_z, -1.0f);
        }
    } else {
        actor->flags |= BH_BLDG_FLAG_BIT_06;
    }

    if ((parent->burst_timer_10 <= 0) || ((actor->status_47 & BH_BLDG_STATUS_FLAG_01) != 0U)) {
        actor->flags &= ~BH_BLDG_FLAGS_ATTACK_CLEAR;
        parent->burst_timer_10 = 0;
        parts[BhBldg_GetTipPartIdx(parts, actor->root_part_idx)].pos_y = -4;
        return;
    }

    if (CameraAnd_012(&actor->pos_x, player_pos) < 0x2EE) {
        s16 yaw_delta = (s16)(actor->base_yaw - actor->aim_yaw_2A);
        s16 abs_delta = (yaw_delta >= 0) ? yaw_delta : (s16)(-yaw_delta);

        if (abs_delta < aux_table[aux_idx].aim_tol_42) {
            if ((actor->flags & BH_BLDG_FLAG_BIT_06) != 0U) {
                parent->flags |= BH_BLDG_FLAG_BIT_16;
                actor->seq_step_36 = 0U;
                actor->anim_timer_1E = 0;
                return;
            }
            parent->flags |= BH_BLDG_FLAG_BIT_17;
            actor->anim_timer_1E = 0x28;
        }
    }
}

void BuildingsAnd_047(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBldgActor *actors = actors_raw;
    void *parents_raw = &gBhState_0007;
    BhBldgParentActor *parents = parents_raw;
    void *parts_raw = &gArenaWork_0002;
    BhBldgPart *parts = parts_raw;
    BhBldgActor *actor = &actors[actor_idx];
    s16 root_part_idx = actor->root_part_idx;
    BhBldgParentActor *parent = &parents[actor->parent_idx];

    if (parent->burst_timer_10 != 0) {
        BuildingsAnd_046(actor_idx);
    } else {
        BuildingsAnd_041(actor_idx);
        if ((actor->flags & BH_BLDG_FLAG_BIT_31) != 0U) {
            if ((actor->flags & BH_BLDG_FLAG_BIT_15) == 0U) {
                parent->burst_timer_10 = 0x190;
                actor->flags |= BH_BLDG_FLAG_BIT_15;
                actor->lock_timer_34 = 1;
                parts[BhBldg_GetTipPartIdx(parts, root_part_idx)].pos_y = -0x7D00;
            } else if ((actor->status_47 & BH_BLDG_STATUS_FLAG_01) == 0U) {
                BuildingsAnd_045(actor_idx);
            }
        }
    }

    if ((actor->stage_24 != 0U) &&
        ((gBhConst_0001 & 3) == 3) &&
        ((gBhState_0017 % (u32)((Core_Routine_037() % 40) + 0x14)) == 0U)) {
        const BhBldgPart *part = &parts[parts[root_part_idx].child_c];
        s32 world_x;
        s32 world_y;
        s32 world_z;

        WeaponsAnd_070(&actor->pos_x,
                       part->pos_x,
                       (s16)(part->pos_y - 0x14),
                       (s16)(part->pos_z + 0x38),
                       &world_x, &world_y, &world_z);
        if ((gBhState_0004 != 4) || (gBhState_0051 != 0)) {
            HudAnd_033((s16)world_x, (s16)world_y, (s16)world_z,
                       0, 0, 0, 0xAU, 3U, 4U, 0xFFU, 0xFFU, 0U, 0U, 0xFFU);
        }
    }
}

void BuildingsAnd_048(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    BhBldgActor *actors = actors_raw;
    void *parents_raw = &gBhState_0007;
    BhBldgParentActor *parents = parents_raw;
    void *bldgs_raw = &gBhState_0015;
    const BhBldgSlot *buildings = bldgs_raw;
    void *btypes_raw = &gArenaWork_0845;
    const BhBldgTypeInfo *bldg_types = btypes_raw;
    void *aux_raw = &gArenaWork_0010;
    const BhBldgAuxWork *aux_table = aux_raw;
    void *zones_raw = &gGameData_0364;
    BhBldgEraZoneTable *zone_tables = zones_raw;

    BhBldgActor *actor = &actors[actor_idx];
    const BhBldgParentActor *self_view = &parents[actor_idx];
    u32 flags = actor->flags;
    u8 parent_idx = actor->parent_idx;

    actor->age_3A = (s16)BH_BLDG_SLOT_INVALID_U8;
    if ((flags & BH_BLDG_FLAG_BIT_08) == 0U) {
        BhBldgParentActor *parent;

        if ((flags & BH_BLDG_FLAG_BIT_14) != 0U) {
            u8 bldg_idx = self_view->building_idx_39;
            u8 zone_idx = buildings[bldg_idx].zone_11;
            u8 next_bldg = (u8)((s32)VehiclePhysics_159(&zone_tables[gBhState_0004 - 1].entries[zone_idx], bldg_idx) & 0xFF);

            WorldGrid_062(actor_idx, next_bldg);
            return;
        }

        parent = &parents[parent_idx];
        if ((parent->flags & BH_BLDG_FLAG_BIT_14) != 0U) {
            u8 bldg_idx;
            const BhBldgSlot *bldg;

            WorldGrid_070(actor_idx);
            bldg_idx = parent->building_idx_39;
            bldg = &buildings[bldg_idx];
            if ((s32)bldg->health_0F < ((s32)bldg_types[bldg->type_id].max_health_05 / 2)) {
                s16 found_bldg;
                u8 next_bldg;

                osSyncPrintf("Drone Hunter stops targeting building %d\n", (s32)bldg_idx);
                found_bldg = VehiclePhysics_151(actor->pos_x,
                                                actor->pos_z,
                                                (s16)((s32)aux_table[actor->aux_idx].range_51 / 20),
                                                1,
                                                0x100CU);
                next_bldg = (u8)(found_bldg & 0xFF);
                if (next_bldg != BH_BLDG_SLOT_INVALID_U8) {
                    BhBldg_AssignBuildingTarget(actor_idx, actor, buildings, bldg_types, next_bldg);
                    return;
                }

                parent->flags |= BH_BLDG_FLAG_BIT_12;
                if (parent->cooldown_2C < 4) {
                    parent->cooldown_2C = 4;
                }
                WorldGrid_069(actor_idx, parent_idx);
                return;
            }

            BhBldg_AssignBuildingTarget(actor_idx, actor, buildings, bldg_types, bldg_idx);
            return;
        }

        WorldGrid_069(actor_idx, parent_idx);
    }
}
