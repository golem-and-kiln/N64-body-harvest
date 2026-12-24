/* America era enemy and boss task routines handling articulated joint updates, scripted attack sequences, and target collisions. */
#include "game_api.h"
#include "eras/era_america_ops.h"

STATIC_ASSERT(sizeof(EraAmericaOpsBhAmericaActor) == 0x50, "BhAmericaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhAmericaPart) == 0x10, "BhAmericaPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhAmericaAuxWork) == 0x68, "BhAmericaAuxWork must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhAmericaTrackEntry) == 0x18, "BhAmericaTrackEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhAmericaAnimFrame16) == 0x10, "BhAmericaAnimFrame16 must be 0x10 bytes");

/* Returns the active player/vehicle target pointer stored in gBhState_0019 without pointer casts. */
static BhAmericaPlayerTarget *BhAmerica_GetPlayerTarget(void) {
    BhAmericaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Converts a 16-bit fixed-point N64 trig result into normalized double [-1.0, 1.0]. */
static f64 BhAmerica_FixedCosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_AMERICA_TRIG_SCALE;
}

static f64 BhAmerica_FixedSinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_AMERICA_TRIG_SCALE;
}

/* Spawns directional hit particles at the player target and triggers hit SFX. */
static void BhAmerica_EmitImpactSparks(const BhAmericaPlayerTarget *player, s16 yaw, u8 range_param) {
    u16 angle = (u16)((yaw + 0x4000) & BH_AMERICA_ANGLE_MASK);
    f32 sin_dir = (f32)BhAmerica_FixedSinNorm(angle);
    f32 cos_dir = (f32)-BhAmerica_FixedCosNorm(angle);

    HudAnd_011(player->pos_x, player->pos_y, player->pos_z,
               (s8)(s32)(sin_dir * 127.0f), -0x50, (s8)(s32)(cos_dir * 127.0f),
               range_param, 0xFF, 0x28, 0x14, 0xFF, 0xFF, 0xC8);
}

void America_Task_024(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaPart *parts = parts_raw;
    void *aux_raw = &gArenaWork_0010;
    BhAmericaAuxWork *aux_table = aux_raw;
    void *frames_raw = &gAmericaData_0002;
    BhAmericaAnimFrame16 *anim_frames = frames_raw;

    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];
    u8 step = actor->anim_step;
    u8 root_child = (u8)parts[actor->root_part_idx].child_c;
    s8 part_id = parts[root_child].child_d;
    u8 part_idx = (u8)part_id;
    s32 local_y = 0;
    s32 local_z = 0;

    if ((s32)step < 4) {
        BhAmericaPart *part = &parts[part_idx];
        u16 yaw = part->yaw_0A;
        s32 local_x = (s32)part->pos_x + 0x17;
        f64 cos_1 = BhAmerica_FixedCosNorm(yaw);
        f64 sin_1 = BhAmerica_FixedSinNorm(yaw);
        f64 sin_2;
        f64 cos_2;
        s32 world_a_x;
        s32 world_a_y;
        s32 world_a_z;
        s32 world_b_x;
        s32 world_b_y;
        s32 world_b_z;

        local_y = (s32)(((f64)part->pos_y + (-166.0 * cos_1)) - (sin_1 * 0.0));
        sin_2 = BhAmerica_FixedSinNorm(yaw);
        cos_2 = BhAmerica_FixedCosNorm(yaw);
        local_z = (s32)((cos_2 * 0.0) + ((f64)part->pos_z + (-166.0 * sin_2)));

        WeaponsAnd_070(&actor->pos_x, (s16)local_x, (s16)local_y, (s16)local_z,
                       &world_a_x, &world_a_y, &world_a_z);
        WeaponsAnd_070(&actor->pos_x, (s16)(-local_x), (s16)local_y, (s16)local_z,
                       &world_b_x, &world_b_y, &world_b_z);
        HudAnd_078((s16)world_a_x, (s16)world_a_y, (s16)world_a_z,
                   (s16)world_b_x, (s16)world_b_y, (s16)world_b_z, 1);
    }

    if (parts[part_idx].state_0E == 0) {
        if ((s32)step == 3) {
            BhAmericaAuxWork *aux = &aux_table[actor->aux_idx];

            aux->slot_20 = 0;
            actor->cooldown = 0;
            aux->slot_22 = (s16)local_y;
            aux->slot_24 = (s16)local_z;
            CameraAnd_045(actor_idx, 0, 0x20U);
        }
        if ((s32)step < 5) {
            WorldGrid_072(part_idx, &anim_frames[step]);
        } else {
            actor->flags &= ~BH_AMERICA_FLAG_BITS_13_15;
        }
        actor->anim_step = (u8)(actor->anim_step + 1U);
    }

    WorldGrid_074((s16)part_idx);
}

void America_Task_025(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *entries_raw = &gBhState_0016;
    BhAmericaTrackEntry *entries = entries_raw;
    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];
    s32 flags;

    BuildingsAnd_048(actor_idx);
    flags = actor->flags;
    if (!(flags & BH_AMERICA_FLAG_BIT_14)) {
        BuildingsAnd_049(actor_idx);
        flags = actor->flags;
    }

    if ((flags & BH_AMERICA_FLAG_BIT_08) &&
        ((gBhState_0017 & BH_AMERICA_SLOT_INDEX_MASK) == ((u32)actor_idx & BH_AMERICA_SLOT_INDEX_MASK))) {
        u32 shifted = entries[actor->slot_38].flags >> BH_AMERICA_ENTRY_SHIFT;

        if (((shifted & BH_AMERICA_ENTRY_MASK_LOW) == 0U) ||
            ((shifted & BH_AMERICA_ENTRY_MASK_HIGH) != 0U)) {
            actor->flags = flags & ~BH_AMERICA_FLAG_BIT_08;
        }
    }
}

void America_Task_026(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaPart *parts = parts_raw;
    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];
    s32 range_param = 0x1C2;
    s8 part_child = parts[actor->root_part_idx].child_c;
    s32 dx;
    s32 dz;
    s32 flags;

    BuildingsAnd_024(actor_idx);
    if (actor->slot_25 != BH_AMERICA_SLOT_INVALID_U8) {
        America_Task_025(actor_idx);
    }

    dx = actor->pos_x - actor->home_x;
    dz = actor->pos_z - actor->home_z;
    if (((dx * dx) + (dz * dz)) < BH_AMERICA_DIST_SQ_360K) {
        if (!(actor->flags & BH_AMERICA_FLAG_BIT_04)) {
            actor->flags |= BH_AMERICA_FLAG_BIT_04 | BH_AMERICA_FLAG_BIT_13;
            actor->timer_26 = 0x96U;
            actor->cooldown = 0;
        }
    }

    flags = actor->flags;
    if (flags & BH_AMERICA_FLAG_BIT_13) {
        if (flags & BH_AMERICA_FLAG_BIT_15) {
            America_Task_024(actor_idx);
        } else if (CameraAnd_015(actor_idx, 0x1000U) != 0) {
            actor->anim_step = 0U;
            actor->flags |= BH_AMERICA_FLAG_BIT_15;
        }
        range_param = 0x190;
    }

    SceneAnd_057(actor_idx, BuildingsAnd_025(actor_idx, range_param, 4),
                 BH_AMERICA_SCENE_SCALE_BITS, (s16)(u8)part_child);

    if (actor->timer_26 != 0U) {
        actor->timer_26 = (u8)(actor->timer_26 - 1U);
    } else {
        actor->flags &= ~BH_AMERICA_FLAG_BIT_04;
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void America_Task_027(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];

    WaveAnd_062(actor_idx, 0x1C);
    actor->flags &= ~BH_AMERICA_FLAG_BIT_04;
    actor->yaw = actor->base_yaw;
    WorldGrid_058(actor_idx);
}

void America_Task_028(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaPart *parts = parts_raw;
    void *aux_raw = &gArenaWork_0010;
    BhAmericaAuxWork *aux_table = aux_raw;
    BhAmericaPlayerTarget *player = BhAmerica_GetPlayerTarget();

    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];
    s16 part0_idx = (s16)parts[actor->root_part_idx].child_c;
    BhAmericaPart *part0 = &parts[part0_idx];
    BhAmericaPart *part1 = &parts[part0->child_d];
    BhAmericaPart *part2 = &parts[part1->child_d];
    s8 part3_id = part2->child_d;
    BhAmericaPart *part3 = &parts[part3_id];
    s8 part4_id = part3->child_d;
    BhAmericaPart *part4 = &parts[part4_id];
    s16 part3_idx = (s16)part3_id;
    s16 part4_idx = (s16)part4_id;
    s16 part3_child_c = (s16)part3->child_c;
    s16 part4_child_c = (s16)part4->child_c;
    BhAmericaAuxWork *aux = &aux_table[actor->aux_idx];
    u8 spin_val;

    if (actor->slot_1C < ((s32)aux->slot_3A / 4)) {
        CameraAnd_070(actor_idx, 4U, 0x5A);
    }
    CameraAnd_023(actor_idx);

    if ((actor->flags & BH_AMERICA_FLAG_BIT_27) || (CameraAnd_027(actor_idx) != 0)) {
        CameraAnd_033(actor_idx, part0_idx, 0x2000);
        WorldGrid_060(actor_idx, &actor->base_yaw);
        CameraAnd_020(actor_idx);
        if ((CameraAnd_014(actor_idx, 0x800U) != 0) && (actor->target_valid != 0)) {
            actor->ready_state = 1;
        }
        if ((actor->ready_state == 1) && (actor->phase_timer == 0)) {
            if (!(actor->flags & BH_AMERICA_FLAG_BIT_12) && (gBhState_0004 == BH_AMERICA_ERA_ID_MAIN)) {
                actor->flags |= BH_AMERICA_FLAG_BIT_12;
                actor->phase_timer = 0x3C;
            }
        }
        if ((gBhState_0004 == BH_AMERICA_ERA_ID_ALT) && (actor->ready_state != 0)) {
            actor->phase_timer = 1;
        }
    }

    if (actor->flags & BH_AMERICA_FLAG_BIT_12) {
        if (actor->phase_timer < 0x1E) {
            s32 jitter_z = (s32)(gBhState_0017 & 1U) * -0x10;
            s32 out_x;
            s32 out_y;
            s32 out_z;

            part1->pos_z = (s16)(jitter_z - 0x18);
            part2->pos_z = (s16)(jitter_z - 0x1C);
            part0->yaw_0A = (u16)(part0->yaw_0A - 0xC8U);

            WeaponsAnd_070(&actor->pos_x, aux->slot_20, aux->slot_22, aux->slot_24,
                           &out_x, &out_y, &out_z);
            HudAnd_012((s16)out_x, (s16)out_y, (s16)out_z, 0xC8U, 3, 0xF, 0xA);

            WeaponsAnd_070(&actor->pos_x, (s16)(-aux->slot_20), aux->slot_22, aux->slot_24,
                           &out_x, &out_y, &out_z);
            HudAnd_012((s16)out_x, (s16)out_y, (s16)out_z, 0xC8U, 3, 0xF, 0xA);
        }
        if (actor->phase_timer == 0) {
            actor->flags &= ~BH_AMERICA_FLAG_BIT_12;
            actor->phase_timer = 0x50;
            actor->ready_state = 0;
        }
    } else {
        part0->yaw_0A = (u16)(part0->yaw_0A + 0x1F4U);
        if ((part0->yaw_0A > 0U) && (part0->yaw_0A < 0x1F5U)) {
            part0->yaw_0A = 0U;
        }
    }

    spin_val = actor->timer_26;
    if (spin_val != 0U) {
        spin_val = (u8)(spin_val - 1U);
        actor->timer_26 = spin_val;
    }
    if (spin_val >= 0x21U) {
        actor->timer_26 = 0U;
        spin_val = 0U;
    }

    if (gBhState_0004 == BH_AMERICA_ERA_ID_ALT) {
        u16 delta = (u16)((u32)spin_val << 7);

        part1->rot_08 = (u16)(part1->rot_08 + delta);
        part2->rot_08 = (u16)(part2->rot_08 - delta);
    } else {
        u16 delta = (u16)(spin_val * 0xE6U);

        part1->rot_08 = (u16)(part1->rot_08 + delta);
        part2->rot_08 = (u16)(part2->rot_08 - delta);
    }

    if (part3_child_c == BH_AMERICA_PART_NONE) {
        u16 delta = (u16)((u32)spin_val << 7);

        part3->rot_08 = (u16)(part3->rot_08 + delta);
        part4->rot_08 = (u16)(part4->rot_08 - delta);
    }

    if (!(actor->flags & BH_AMERICA_FLAG_BIT_12) &&
        (actor->phase_timer != 0) &&
        !(actor->slot_47 & BH_AMERICA_BODY_PART_FLAG_BIT0)) {
        if ((CameraAnd_043(actor_idx, 0, CameraAnd_044(0x200, 0x10U)) != 0) &&
            (gBhState_0004 == BH_AMERICA_ERA_ID_MAIN)) {
            if (actor->phase_timer >= 0x45) {
                actor->cooldown = 4;
            } else if (actor->phase_timer >= 0x36) {
                actor->cooldown = 3;
            } else {
                actor->cooldown = 2;
            }
        }
        if (part3_child_c == BH_AMERICA_PART_NONE) {
            actor->cooldown = 0;
            CameraAnd_045(actor_idx, 1, 0x3FU);
        }
        if (actor->timer_26 < 0x20U) {
            WaveAnd_062(actor_idx, 0xC9);
            actor->timer_26 = (u8)(actor->timer_26 + 2U);
        }
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
    if (actor->phase_timer != 0) {
        actor->phase_timer = (s8)(actor->phase_timer - 1);
    }

    if ((part3_child_c != BH_AMERICA_PART_NONE) && (actor->flags & BH_AMERICA_FLAG_BIT_27)) {
        s32 flags = actor->flags;

        if (flags & BH_AMERICA_FLAG_BITS_13_14) {
            s16 joint_pair[2];
            s8 seq_state;

            if (flags & BH_AMERICA_FLAG_BIT_14) {
                joint_pair[0] = part3_idx;
                joint_pair[1] = part3_child_c;
                seq_state = WorldGrid_075(actor_idx, 2U, 3, joint_pair, &gAmericaData_0003);
            } else {
                joint_pair[0] = part4_idx;
                joint_pair[1] = part4_child_c;
                seq_state = WorldGrid_075(actor_idx, 2U, 3, joint_pair, &gAmericaData_0004);
            }

            if ((seq_state == BH_AMERICA_SEQ_TRIGGER_A) || (actor->anim_step == 2U)) {
                u16 outer_ang = parts[joint_pair[1]].angle_06;
                s32 arm_x = (s32)(BhAmerica_FixedSinNorm(outer_ang) * 120.0);
                s32 arm_z = (s32)((BhAmerica_FixedCosNorm(outer_ang) * 120.0) + 188.0);
                u16 inner_ang = parts[joint_pair[0]].angle_06;
                s16 sum_ang;
                s16 hit_yaw;

                aux->slot_2C = (s16)(s32)((BhAmerica_FixedSinNorm(inner_ang) * (f64)arm_z) +
                                          ((f64)parts[joint_pair[0]].pos_x +
                                           ((f64)arm_x * BhAmerica_FixedCosNorm(inner_ang))));
                aux->slot_30 = (s16)(s32)((BhAmerica_FixedCosNorm(inner_ang) * (f64)arm_z) +
                                          ((f64)parts[joint_pair[0]].pos_z +
                                           ((f64)(-arm_x) * BhAmerica_FixedSinNorm(inner_ang))));
                aux->slot_2E = parts[joint_pair[0]].pos_y;

                sum_ang = (s16)(inner_ang + outer_ang);
                if (actor->flags & BH_AMERICA_FLAG_BIT_14) {
                    hit_yaw = (s16)((actor->yaw - sum_ang) - 0x4000);
                } else {
                    hit_yaw = (s16)((actor->yaw - sum_ang) + 0x4000);
                }

                if (CameraAnd_053(actor_idx, 0x87, 1U) != 0) {
                    VehiclePhysics_035(&player->pos_x, (u16)hit_yaw, 0, 30.0f);
                    if (player->vehicle_flag != 0U) {
                        WaveAnd_062(actor_idx, 0x258);
                        BhAmerica_EmitImpactSparks(player, actor->yaw, 0x5AU);
                    } else {
                        WaveAnd_062(actor_idx, 0x134);
                    }
                    WeaponsAnd_046(&player->pos_x, 0xC8, actor->pos_x, actor->pos_z);
                }
            }

            if (seq_state == BH_AMERICA_SEQ_DONE_3) {
                actor->flags &= ~BH_AMERICA_FLAG_BITS_13_14;
            }
        } else {
            s32 dx = actor->pos_x - player->pos_x;
            s32 dz = actor->pos_z - player->pos_z;

            if (((dx * dx) + (dz * dz)) < BH_AMERICA_DIST_SQ_120K) {
                if (actor->slot_2A < actor->base_yaw) {
                    actor->flags |= BH_AMERICA_FLAG_BIT_14;
                } else {
                    actor->flags |= BH_AMERICA_FLAG_BIT_13;
                }
                actor->anim_step = 0U;
            }
        }
    }
}

void America_Task_029(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaPart *parts = parts_raw;
    void *aux_raw = &gArenaWork_0010;
    BhAmericaAuxWork *aux_table = aux_raw;

    EraAmericaOpsBhAmericaActor *actor;
    s8 part0_id;
    s8 part1_id;
    s8 part2_id;
    s8 part3_id;
    s8 part4_id;

    CameraAnd_076(actor_idx, 0x46, 3, 6);

    actor = &actors[actor_idx];
    part0_id = parts[actor->root_part_idx].child_c;
    part1_id = parts[part0_id].child_d;
    part2_id = parts[part1_id].child_d;
    part3_id = parts[part2_id].child_d;
    part4_id = parts[part3_id].child_d;

    CameraAnd_071(actor_idx, part0_id, 0xBB8, 0x3E8, 0, -0xFA0, 0x7D0, 0xA, 0xE);
    CameraAnd_071(actor_idx, part1_id, 0xBB8, 0x1388, 0x7D0, -0xFA0, 0xFA0, 6, 0xC);
    CameraAnd_071(actor_idx, part2_id, 0xBB8, 0x1388, -0x7D0, -0xFA0, 0xFA0, 6, 0xC);
    CameraAnd_071(actor_idx, part3_id, 0, 0xBB8, 0x2710, -0x7D0, 0x7D0, 4, 8);
    CameraAnd_071(actor_idx, part4_id, 0, 0xBB8, -0x2904, -0x7D0, 0x7D0, 4, 8);

    if (((actor->age_counter % 25) == 0) && (actor->age_counter >= 0x19)) {
        s16 ground_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> 8);
        f64 scaled = (f64)aux_table[actor->aux_idx].slot_0C * 0.75;
        u16 power = (scaled >= 0.0) ? (u16)(u32)scaled : 0xFFFFU;

        DestructiblesAnd_035(actor->pos_x, ground_y, actor->pos_z, power, 2U);
    }

    if (actor->age_counter == 1) {
        u16 ang_a = (u16)((actor->yaw + 0x2000) & BH_AMERICA_ANGLE_MASK);
        u16 ang_b = (u16)((actor->yaw + 0x6000) & BH_AMERICA_ANGLE_MASK);
        s8 off_a_x = (s8)(s32)(f32)(BhAmerica_FixedSinNorm(ang_a) * 15.0);
        s8 off_a_z = (s8)(s32)(f32)(BhAmerica_FixedCosNorm(ang_a) * -15.0);
        s8 off_b_x = (s8)(s32)(f32)(BhAmerica_FixedSinNorm(ang_b) * 15.0);
        s8 off_b_z = (s8)(s32)(f32)(BhAmerica_FixedCosNorm(ang_b) * -15.0);

        CameraAnd_066(actor_idx, part0_id,
                      parts[part0_id].pos_x, parts[part0_id].pos_y, parts[part0_id].pos_z,
                      0, 4, 0);
        CameraAnd_066(actor_idx, part1_id,
                      parts[part1_id].pos_x, parts[part1_id].pos_y, parts[part1_id].pos_z,
                      off_a_x, 0, off_a_z);
        CameraAnd_066(actor_idx, part2_id,
                      parts[part2_id].pos_x, parts[part2_id].pos_y, parts[part2_id].pos_z,
                      off_b_x, 0, off_b_z);
    }
}

s32 America_Task_030(s32 actor_idx_arg, s16 part_idx) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaPart *parts = parts_raw;
    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];

    if (actor->flags & BH_AMERICA_FLAG_BIT_13) {
        s16 joints[4];
        s8 child_c = parts[part_idx].child_c;
        s8 seq_state;

        joints[0] = part_idx;
        joints[1] = (s16)child_c;
        joints[2] = (s16)parts[child_c].child_c;
        joints[3] = actor->root_part_idx;

        seq_state = WorldGrid_075(actor_idx, 4U, 3, joints, &gAmericaData_0009);
        if (seq_state == BH_AMERICA_SEQ_TRIGGER_A) {
            if (CameraAnd_014(actor_idx, 0x800U) != 0) {
                CameraAnd_046(actor_idx, 1, 0xFU);
            } else {
                CameraAnd_045(actor_idx, 1, 0xFU);
            }
            WaveAnd_062(actor_idx, 0x25C);
            actor->cooldown = 0xF;
            return 1;
        }
        if (seq_state == BH_AMERICA_SEQ_DONE_3) {
            actor->flags &= ~BH_AMERICA_FLAG_BIT_13;
        }
    }

    return 0;
}

void America_Task_031(u8 actor_idx, s16 j0, s16 j1, s16 j2, s16 j3) {
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];

    if (actor->flags & BH_AMERICA_FLAG_BITS_14_15) {
        s16 joints[4];
        u8 seq_state;

        joints[0] = j0;
        joints[1] = j1;
        joints[2] = j2;
        joints[3] = j3;

        if (actor->flags & BH_AMERICA_FLAG_BIT_15) {
            seq_state = (u8)WorldGrid_075(actor_idx, 4U, 4, joints, &gAmericaData_0006);
        } else {
            seq_state = (u8)WorldGrid_075(actor_idx, 4U, 4, joints, &gAmericaData_0005);
        }

        if ((s32)seq_state == BH_AMERICA_SEQ_TRIGGER_A) {
            if (CameraAnd_053(actor_idx, 0x64, 0U) != 0) {
                BhAmericaPlayerTarget *player = BhAmerica_GetPlayerTarget();

                if (player->vehicle_flag != 0U) {
                    WaveAnd_062(actor_idx, 0x258);
                    BhAmerica_EmitImpactSparks(player, actor->yaw, 0xB4U);
                }
                WeaponsAnd_046(&player->pos_x, gGameData_0006, actor->pos_x, actor->pos_z);
                VehiclePhysics_035(&player->pos_x, (u16)actor->yaw, 0, 100.0f);
            }
            WaveAnd_062(actor_idx, 0x134);
            WaveAnd_062(actor_idx, 0x131);
        }

        if ((s32)seq_state == BH_AMERICA_SEQ_TRIGGER_B) {
            actor->flags &= ~BH_AMERICA_FLAG_BITS_14_15;
        }
    }
}

void America_Task_032(u8 actor_idx, s16 j0, s16 j1, s16 j2, s16 j3, s16 j4, s16 j5, s16 j6) {
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];

    if (actor->flags & BH_AMERICA_FLAG_BIT_12) {
        s16 joints[7];
        u8 seq_state;

        joints[0] = j0;
        joints[1] = j1;
        joints[2] = j2;
        joints[3] = j3;
        joints[4] = j4;
        joints[5] = j5;
        joints[6] = j6;

        seq_state = (u8)WorldGrid_075(actor_idx, 7U, 5, joints, &gAmericaData_0007);
        if (((s32)seq_state == BH_AMERICA_SEQ_TRIGGER_A) ||
            ((s32)seq_state == BH_AMERICA_SEQ_TRIGGER_B)) {
            WaveAnd_062(actor_idx, 0x131);
        }
        if ((s32)seq_state == BH_AMERICA_SEQ_DONE_5) {
            actor->flags &= ~BH_AMERICA_FLAG_BIT_12;
        }
    }
}

u8 America_Task_033(s32 actor_idx_arg, s32 dist_sq, s16 unused_part, s16 j0, s16 j1, s16 j2, s16 j3) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *aux_raw = &gArenaWork_0010;
    BhAmericaAuxWork *aux_table = aux_raw;
    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];

    (void)unused_part;

    if (actor->flags & BH_AMERICA_FLAG_BIT_12) {
        s16 joints[4];
        u8 seq_state;

        joints[0] = j0;
        joints[1] = j1;
        joints[2] = j2;
        joints[3] = j3;

        seq_state = (u8)WorldGrid_075(actor_idx, 4U, 5, joints, &gAmericaData_0008);
        if (((s32)seq_state == BH_AMERICA_SEQ_TRIGGER_A) ||
            ((s32)seq_state == BH_AMERICA_SEQ_TRIGGER_B)) {
            BhAmericaAuxWork *aux = &aux_table[actor->aux_idx];
            s32 hit_x;
            s32 hit_y;
            s32 hit_z;

            if ((s32)seq_state == BH_AMERICA_SEQ_TRIGGER_A) {
                WeaponsAnd_070(&actor->pos_x, (s16)(-aux->slot_20), (s16)(-aux->slot_58),
                               aux->slot_24, &hit_x, &hit_y, &hit_z);
            } else {
                WeaponsAnd_070(&actor->pos_x, aux->slot_20, (s16)(-aux->slot_58),
                               aux->slot_24, &hit_x, &hit_y, &hit_z);
            }

            if (((PlayerControl_012((s16)hit_x, (s16)hit_z) >> 8) + 5) >= hit_y) {
                DestructiblesAnd_031((s16)hit_x, (s16)(hit_y + 5), (s16)hit_z, 0x50, 0xA);
                WaveAnd_046((s16)hit_x, (s16)hit_y, (s16)hit_z, 8.0f);
                WaveAnd_058(NULL, 0xE8, (s16)hit_x, (s16)hit_y, (s16)hit_z, 0.7f);
                DestructiblesAnd_028((s16)hit_x, (s16)hit_y, (s16)hit_z,
                                     0x96, 8, 6, 0x28U, 0xC8U, 0xA6U, 0x85U, 0x2FU);
                HudAnd_011((s16)hit_x, (s16)hit_y, (s16)hit_z,
                           0, -1, 0, 0x64U, 0xFFU, 0x28U, 0x14U, 0xFFU, 0xFFU, 0x80U);
                actor->flags |= BH_AMERICA_FLAG_BIT_22;
                WeaponsAnd_055((s16)hit_x, (s16)hit_y, (s16)hit_z, 0x3E8);
                actor->flags &= ~BH_AMERICA_FLAG_BIT_22;
                if (dist_sq < BH_AMERICA_DIST_NEAR_MAX) {
                    BhAmericaPlayerTarget *player = BhAmerica_GetPlayerTarget();

                    VehiclePhysics_035(&player->pos_x, (u16)actor->yaw, 0, 120.0f);
                }
            }
        }

        if ((s32)seq_state == BH_AMERICA_SEQ_DONE_5) {
            actor->flags &= ~BH_AMERICA_FLAG_BIT_12;
        }
        return seq_state;
    }

    return 0U;
}

void America_Task_034(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaPart *parts = parts_raw;
    BhAmericaPlayerTarget *player = BhAmerica_GetPlayerTarget();

    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];
    s16 part0 = (s16)parts[actor->root_part_idx].child_c;
    s16 part1 = (s16)parts[part0].child_d;
    s16 part0_c = (s16)parts[part0].child_c;
    s16 part1_c = (s16)parts[part1].child_c;
    s16 part1_d = (s16)parts[part1].child_d;
    s16 part1_cc = (s16)parts[part1_c].child_c;
    s16 part1_dc = (s16)parts[part1_d].child_c;
    s16 part1_dd = (s16)parts[part1_d].child_d;
    s16 part1_dcc = (s16)parts[part1_dc].child_c;
    s32 flags;

    if (actor->init_flag == BH_AMERICA_PART_NONE) {
        WaveAnd_062(actor_idx, 0x10);
        actor->init_flag = 0;
    }

    if (!(actor->flags & BH_AMERICA_FLAG_BITS_12_14)) {
        BuildingsAnd_044(actor_idx, part1, 0x7D0U);
        BuildingsAnd_044(actor_idx, part1_cc, 0x7D0U);
    }
    if (!(actor->flags & BH_AMERICA_FLAG_BITS_12_15)) {
        BuildingsAnd_044(actor_idx, part1_d, 0x7D0U);
        BuildingsAnd_044(actor_idx, part1_dcc, 0x7D0U);
    }
    if (!(actor->flags & BH_AMERICA_FLAG_BIT_13)) {
        BuildingsAnd_044(actor_idx, part1_dd, 0xFA0U);
    }
    if (actor->slot_12 > 0) {
        BuildingsAnd_044(actor_idx, part0, 0x7D0U);
    } else {
        CameraAnd_037(actor_idx, part0, 0x2000);
    }

    CameraAnd_052(actor_idx, 0xC8, 0xFA);

    flags = actor->flags;
    if (!(flags & BH_AMERICA_FLAG_BITS_12_TO_15)) {
        s32 dx = player->pos_x - actor->pos_x;
        s32 dz = player->pos_z - actor->pos_z;
        s32 dist_sq = (dx * dx) + (dz * dz);

        if (!(player->flags_20 & BH_AMERICA_PLAYER_FLAGS_BIT_01) &&
            (((player->vehicle_flag == 0U) && (dist_sq < BH_AMERICA_DIST_SQ_100K)) ||
             ((player->vehicle_flag != 0U) && (dist_sq < BH_AMERICA_DIST_SQ_300K)))) {
            if (actor->slot_2A < actor->base_yaw) {
                actor->flags = flags | BH_AMERICA_FLAG_BIT_15;
            } else {
                actor->flags = flags | BH_AMERICA_FLAG_BIT_14;
            }
            actor->anim_step = 0U;
        } else if (dist_sq >= BH_AMERICA_DIST_SQ_200K) {
            if (!(Core_Routine_037() & BH_AMERICA_RAND_MODULO_MASK)) {
                actor->flags |= BH_AMERICA_FLAG_BIT_12;
                WaveAnd_062(actor_idx, 0x10);
                actor->anim_step = 0U;
            } else if ((CameraAnd_014(actor_idx, 0x800U) != 0) &&
                       (actor->target_valid != 0) &&
                       (actor->cooldown == 0)) {
                actor->anim_step = 0U;
                actor->flags |= BH_AMERICA_FLAG_BIT_13;
            }
        }
    }

    flags = actor->flags;
    if (flags & BH_AMERICA_FLAG_BIT_15) {
        America_Task_031(actor_idx, part1_d, part1_dc, part1_dcc, part0_c);
    } else if (flags & BH_AMERICA_FLAG_BIT_14) {
        America_Task_031(actor_idx, part1, part1_c, part1_cc, part0_c);
    }

    America_Task_030(actor_idx, part1_dd);
    America_Task_032(actor_idx, part1_d, part1_dc, part1_dcc, part1, part1_c, part1_cc, part0_c);

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void America_Task_035(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    EraAmericaOpsBhAmericaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhAmericaPart *parts = parts_raw;
    BhAmericaPlayerTarget *player = BhAmerica_GetPlayerTarget();
    void *attack_fn_raw = CameraAnd_045;
    BhAmericaAttackStartFn attack_start_fn = attack_fn_raw;

    EraAmericaOpsBhAmericaActor *actor = &actors[actor_idx];
    s16 part0 = (s16)parts[actor->root_part_idx].child_c;
    s16 part1 = (s16)parts[part0].child_d;
    s16 part2 = (s16)parts[part1].child_d;
    s16 part1_c = (s16)parts[part1].child_c;
    s16 part2_c = (s16)parts[part2].child_c;
    s16 part2_d = (s16)parts[part2].child_d;
    s32 target_dist = 0;
    s16 scene_part;

    CameraAnd_052(actor_idx, 0x1F4, 0x320);

    if (!(actor->flags & BH_AMERICA_FLAG_BITS_12_15)) {
        BuildingsAnd_044(actor_idx, part1, 0x7D0U);
        BuildingsAnd_044(actor_idx, part2, 0x7D0U);
    }
    if (!(actor->flags & BH_AMERICA_FLAG_BIT_13)) {
        BuildingsAnd_044(actor_idx, part2_d, 0x7D0U);
    }
    if (actor->slot_12 > 0) {
        BuildingsAnd_044(actor_idx, part0, 0x7D0U);
    } else {
        CameraAnd_037(actor_idx, part0, 0x2000);
    }

    if ((Core_Routine_037() % BH_AMERICA_RAND_PERIOD) == 0) {
        WaveAnd_062(actor_idx, 0x10);
    }

    if (!(actor->flags & BH_AMERICA_FLAG_BITS_12_13_15) && (actor->cooldown == 0)) {
        target_dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
        if (target_dist < BH_AMERICA_DIST_NEAR_MAX) {
            actor->anim_step = 0U;
            actor->flags |= BH_AMERICA_FLAG_BIT_12;
        } else if ((CameraAnd_014(actor_idx, 0x400U) != 0) &&
                   (actor->target_valid != 0) &&
                   (Core_Routine_037() < BH_AMERICA_RAND_THRESHOLD)) {
            actor->anim_step = 0U;
            actor->flags |= BH_AMERICA_FLAG_BIT_13;
        } else if ((CameraAnd_014(actor_idx, 0x1000U) != 0) &&
                   (actor->target_valid != 0) &&
                   (attack_start_fn(actor_idx, 0, 0x20U) != 0)) {
            actor->cooldown = 0x14;
            actor->slot_4B = 0;
            actor->flags |= BH_AMERICA_FLAG_BIT_15;
        }
    }

    America_Task_033(actor_idx, target_dist, part0, part1, part1_c, part2, part2_c);

    if (America_Task_030(actor_idx, part2_d) != 0) {
        s32 out_x;
        s32 out_y;
        s32 out_z;

        WeaponsAnd_071(&actor->pos_x, 1, &out_x, &out_y, &out_z);
        HudAnd_070((s16)out_x, (s16)out_y, (s16)out_z, 0x258, 0xFFU, 0xFFU, 0xFFU);
        WaveAnd_062(actor_idx, 0x25C);
    }

    if (actor->flags & BH_AMERICA_FLAG_BIT_26) {
        scene_part = part1_c;
    } else {
        scene_part = part2_c;
    }
    SceneAnd_049(actor_idx, scene_part, 2, &gAmericaData_0010);

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}
