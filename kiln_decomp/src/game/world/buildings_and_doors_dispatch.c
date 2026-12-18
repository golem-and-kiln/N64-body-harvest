/* World actor state dispatch for multi-part creatures, terrain-slope alignment, leap/attack sequencing, and proximity behavior. */
#include "game_api.h"
#include "world/buildings_and_doors_dispatch.h"

STATIC_ASSERT(sizeof(BhBldActor) == 0x50, "BhBldActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBldPart) == 0x10, "BhBldPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBldAuxWork) == 0x68, "BhBldAuxWork must be 0x68 bytes");

static BhBldActor *BhBld_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

static BhBldPart *BhBld_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

static BhBldAuxWork *BhBld_GetAuxTable(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

static void *BhBld_AddrToPtr(u32 addr) {
    BhBldAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Computes Chebyshev horizontal distance (max(|dx|, |dz|)) in 32-bit signed coordinates. */
static s32 BhBld_ChebyshevDist32(s32 x0, s32 z0, s32 x1, s32 z1) {
    s32 dx = x0 - x1;
    s32 dz = z0 - z1;
    s32 abs_dx = ABS(dx);
    s32 abs_dz = ABS(dz);

    return MAX(abs_dx, abs_dz);
}

/* Samples terrain height ahead and behind an actor along angle to return pitch/roll slope. */
static s16 BhBld_SampleTerrainSlope(u8 actor_idx, s16 angle) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    f32 offset_x = (f32)(((f64)(f32)coss((u16)angle) / BH_BLD_FIXED16_SCALE) * BH_BLD_SLOPE_PROBE_DIST);
    f32 offset_z = (f32)(((f64)(f32)sins((u16)angle) / BH_BLD_FIXED16_SCALE) * BH_BLD_SLOPE_PROBE_DIST);
    s16 back_y = (s16)(PlayerControl_012((s16)(s32)((f32)actor->pos_x - offset_x),
                                         (s16)(s32)((f32)actor->pos_z - offset_z)) >> 8);
    s16 front_y = (s16)(PlayerControl_012((s16)(s32)((f32)actor->pos_x + offset_x),
                                          (s16)(s32)((f32)actor->pos_z + offset_z)) >> 8);

    return Core_Routine_035(BH_BLD_SLOPE_SAMPLE_BASE, (f32)(back_y - front_y));
}

static void BhBld_DecrementCooldown(BhBldActor *actor) {
    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

static s32 BhBld_Sign32(s32 val) {
    if (val > 0) {
        return 1;
    }
    if (val < 0) {
        return -1;
    }
    return 0;
}

void BuildingsAnd_061(u8 actor_idx) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    u32 flags;

    if ((actor->flags & BH_BLD_FLAG_BIT_11) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    flags = actor->flags;
    if ((flags & (BH_BLD_FLAG_BIT_13 | BH_BLD_FLAG_BIT_14)) != 0U) {
        if ((flags & BH_BLD_FLAG_BIT_12) != 0U) {
            if (actor->age_counter > 0) {
                actor->age_counter = (s16)(actor->age_counter - 4);
                return;
            }
            if (actor->slot_3F != BH_BLD_SOUND_HANDLE_NONE) {
                GameLoop_077(actor->slot_3F);
            }
            WeaponsAnd_074(&actor->pos_x, 0, 0, 0, 0);
            CameraAnd_064(&actor->pos_x);
            WeaponsAnd_055(actor->pos_x, actor->pos_y, actor->pos_z, 0x12C);
            return;
        }
        BuildingsAnd_060(actor_idx);
    }
}

void BuildingsAnd_062(u8 actor_idx) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    BhBldPart *parts = BhBld_GetParts();
    BhBldAuxWork *aux_table = BhBld_GetAuxTable();
    u8 aux_idx = actor->aux_idx;
    u32 flags;

    if ((actor->flags & BH_BLD_FLAG_BIT_11) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    flags = actor->flags;
    if ((flags & BH_BLD_FLAG_BIT_12) != 0U) {
        BhBldPart *part_c = &parts[parts[actor->root_part_idx].child_c];
        s16 ground_y = 0;

        WaveAnd_062(actor_idx, 0x25);
        actor->yaw = actor->base_yaw;
        if (part_c->rot_08 >= BH_BLD_ROT_WRAP_7D1) {
            part_c->rot_08 = (u16)(part_c->rot_08 - BH_BLD_ROT_STEP_7D0);
            parts[part_c->child_d].rot_08 = (u16)(parts[part_c->child_d].rot_08 + BH_BLD_ROT_STEP_7D0);
        }
        WeaponsAnd_001(actor->pos_x, actor->pos_z, &ground_y);
        if (((actor->slot_47 & BH_BLD_SLOT47_MASK_1_TO_3) != 0U) ||
            ((actor->pos_y - aux_table[aux_idx].slot_0C) < ground_y)) {
            if (actor->slot_3F != BH_BLD_SOUND_HANDLE_NONE) {
                GameLoop_077(actor->slot_3F);
            }
            actor->flags &= ~BH_BLD_FLAG_BIT_30;
            CameraAnd_064(&actor->pos_x);
            if (gBhState_0004 == BH_BLD_ERA_GREECE) {
                WeaponsAnd_055(actor->pos_x, actor->pos_y, actor->pos_z, 0x50);
            } else {
                BhBldAuxWork *aux = &aux_table[aux_idx];

                WeaponsAnd_055(actor->pos_x, actor->pos_y, actor->pos_z, 0x320);
                DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                                     (u16)(aux->slot_0C * 4), 0U);
            }
        }
    } else {
        if ((flags & BH_BLD_FLAG_BIT_11) != 0U) {
            s16 track_result = (s16)BuildingsAnd_025(actor_idx, 0x2EE, 4);

            BuildingsAnd_026(actor_idx, track_result);
        } else {
            BuildingsAnd_028(actor_idx);
        }
        BuildingsAnd_030(actor_idx);
        BuildingsAnd_060(actor_idx);
    }

    if (actor->slot_3A != 0) {
        actor->slot_3A = (s16)(actor->slot_3A - 1);
    }
}

void BuildingsAnd_063(s32 actor_idx_arg) {
    u8 actor_idx = (u8)((u32)actor_idx_arg & BH_BLD_INDEX_MASK_U8);
    BhBldActor *actors = BhBld_GetActors();

    WorldGrid_058(actor_idx);
    if ((BuildingsAnd_024(actor_idx) == 0) &&
        (BuildingsAnd_022(actor_idx, (s32)BH_BLD_FLAG_BIT_31) == 0) &&
        (BuildingsAnd_023(actor_idx) == 0)) {
        BuildingsAnd_049(actor_idx);
        BuildingsAnd_048(actor_idx);
        if ((gBhState_0017 & BH_BLD_TICK_PHASE_MASK) == 0U) {
            BhBldActor *actor = &actors[actor_idx];
            s16 target_idx = WorldGrid_079(actor->pos_x, actor->pos_z, 3);

            if ((target_idx < BH_BLD_SLOT_INVALID) &&
                ((actors[target_idx].flags & BH_BLD_FLAG_BIT_14) == 0U)) {
                BhBldActor *target = &actors[target_idx];

                DestructiblesAnd_074(actor->pos_x, actor->pos_y, actor->pos_z,
                                     target->pos_x, target->pos_y, target->pos_z, 0U);
                target->speed_12 = 0;
                target->age_counter = 0xC8;
                target->flags |= BH_BLD_FLAG_MASK_12_14;
            }
        }
    }
}

void BuildingsAnd_064(s32 actor_idx_arg) {
    u8 actor_idx = (u8)((u32)actor_idx_arg & BH_BLD_INDEX_MASK_U8);
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];

    BuildingsAnd_028(actor_idx);
    BuildingsAnd_030(actor_idx);
    BuildingsAnd_063(actor_idx);

    if ((actor->flags & BH_BLD_FLAG_BIT_27) != 0U) {
        if (CameraAnd_014(actor_idx, (u16)BH_BLD_FLAG_BIT_12) != 0) {
            void *move_fn_raw = CameraAnd_045;
            BhBldMoveQueryFn move_fn = move_fn_raw;

            if (move_fn(actor_idx, 0, 0x10U) != 0) {
                actor->cooldown = 0x32;
            }
        }
    }

    BhBld_DecrementCooldown(actor);
}

void BuildingsAnd_065(u8 actor_idx) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    void *player_raw = BhBld_AddrToPtr(gBhState_0019);
    const BhBldPlayerTarget *player = player_raw;

    CameraAnd_048(actor_idx);
    if (BhBld_ChebyshevDist32(actor->pos_x, actor->pos_z, player->pos_x, player->pos_z) <
        BH_BLD_PROXIMITY_STOP_DIST) {
        actor->speed_12 = 0;
    }
}

void BuildingsAnd_066(u8 actor_idx) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    BhBldPart *parts = BhBld_GetParts();
    void *player_raw = BhBld_AddrToPtr(gBhState_0019);
    const BhBldPlayerTarget *player = player_raw;
    s16 part_c_idx = (s16)parts[actor->root_part_idx].child_c;
    s32 dist_to_player;

    BuildingsAnd_043(part_c_idx, 0x7D0U);
    dist_to_player = BhBld_ChebyshevDist32(actor->pos_x, actor->pos_z, player->pos_x, player->pos_z);

    if (player->vehicle_flag == 0U) {
        u8 status47;

        if ((actor->flags & BH_BLD_FLAG_BIT_14) != 0U) {
            status47 = actor->slot_47;
            actor->speed_12 = 0;
            if (status47 == 0U) {
                actor->flags &= ~BH_BLD_FLAG_BIT_14;
            }
        } else {
            CameraAnd_047(actor_idx);
            status47 = actor->slot_47;
        }

        if ((status47 & BH_BLD_SLOT47_BIT_3) != 0U) {
            actor->speed_12 = 0;
            actor->flags |= BH_BLD_FLAG_BIT_14;
            if ((player->vehicle_flag == 0U) && ((actor->flags & BH_BLD_FLAG_BIT_15) == 0U)) {
                actor->flags |= BH_BLD_FLAG_BIT_15;
                actor->anim_step = 0U;
            }
        } else if ((dist_to_player < BH_BLD_DIST_NEAR_1F4) && (actor->cooldown == 0) && (status47 == 0U)) {
            actor->anim_step = 0U;
            actor->cooldown = 0x20;
            actor->flags |= BH_BLD_FLAG_BIT_15;
        }
    } else {
        CameraAnd_050(actor_idx, 0xFA, 0x190);
        if ((dist_to_player < BH_BLD_DIST_NEAR_1F4) && (actor->cooldown == 0) &&
            ((actor->flags & BH_BLD_FLAG_BIT_15) == 0U)) {
            actor->flags |= BH_BLD_FLAG_BIT_15;
            actor->anim_step = 0U;
        }
    }

    if ((actor->flags & BH_BLD_FLAG_BIT_15) != 0U) {
        s8 sub_part_c = parts[part_c_idx].child_c;
        void *step_fn_raw = BuildingsAnd_021;
        BhBldStepSeqFn step_fn = step_fn_raw;
        s8 step_state = step_fn(actor_idx, (s16)sub_part_c, (s16)parts[sub_part_c].child_d);

        if (step_state == BH_BLD_SEQ_TRIGGER) {
            if ((player->vehicle_flag == 0U) && (dist_to_player < BH_BLD_DIST_CLOSE_64)) {
                if (CameraAnd_014(actor_idx, 0x400U) != 0) {
                    actor->cooldown = 0;
                    CameraAnd_021(actor_idx, 0x400);
                    WaveAnd_062(actor_idx, 9);
                    WaveAnd_062(actor_idx, 2);
                }
            }
        } else {
            CameraAnd_045(actor_idx, 1, 0x14U);
            actor->cooldown = (s16)(BH_BLD_COOLDOWN_BASE_45 - (gBhState_0004 * BH_BLD_COOLDOWN_ERA_STEP));
        }

        if (step_state == BH_BLD_SEQ_DONE) {
            actor->flags &= ~BH_BLD_FLAG_BIT_15;
        }
    }

    BhBld_DecrementCooldown(actor);
}

void BuildingsAnd_067(u8 actor_idx) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    BhBldPart *parts = BhBld_GetParts();
    s8 part_c = parts[actor->root_part_idx].child_c;
    s16 part_d = (s16)parts[part_c].child_d;
    s16 dist_from_home;

    CameraAnd_037(actor_idx, (s16)part_c, 0x4000);
    CameraAnd_052(actor_idx, 0x12C, 0x190);
    dist_from_home = (s16)BhBld_ChebyshevDist32((s16)(actor->pos_x - actor->home_x),
                                                (s16)(actor->pos_z - actor->home_z),
                                                0, 0);

    if (actor->target_valid != 0) {
        if ((CameraAnd_014(actor_idx, (u16)BH_BLD_FLAG_BIT_11) != 0) &&
            (dist_from_home < BH_BLD_DIST_MID_3E8) &&
            ((actor->flags & BH_BLD_FLAG_BIT_15) == 0U)) {
            if (CameraAnd_046(actor_idx, 0, 0x28U) != 0) {
                actor->slot_4B = 0;
                actor->flags |= BH_BLD_FLAG_BIT_15;
                actor->cooldown = 0x14;
            }
        }
    }

    SceneAnd_049(actor_idx, part_d, 2, &gGameData_0078);
    BhBld_DecrementCooldown(actor);
}

/* Matches void declaration in bh_prototypes.h; internal and external callers use BhBld_SampleTerrainSlope / function-pointer adapters for the s16 return. */
void BuildingsAnd_068(u8 actor_idx, s16 angle) {
    (void)BhBld_SampleTerrainSlope(actor_idx, angle);
}

void BuildingsAnd_069(u8 actor_idx, s32 target_dist) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    s16 max_speed = BhBld_GetAuxTable()[actor->aux_idx].slot_40;
    s32 dist_cap = (max_speed >> 5) + BH_BLD_DIST_CLAMP_BASE;

    if (dist_cap < target_dist) {
        target_dist = dist_cap;
    }

    if ((actor->slot_47 & BH_BLD_SLOT47_BIT_0) != 0U) {
        actor->speed_12 = 0;
    } else if (target_dist >= (BH_BLD_DIST_CLAMP_BASE + 1)) {
        if (CameraAnd_014(actor_idx, (u16)BH_BLD_FLAG_BIT_11) != 0) {
            actor->flags |= BH_BLD_FLAG_BIT_14;
        } else {
            actor->flags &= ~BH_BLD_FLAG_BIT_14;
        }
        if ((actor->flags & BH_BLD_FLAG_BIT_14) == 0U) {
            max_speed = (s16)(max_speed >> 1);
        }
        actor->speed_12 = (s16)(((target_dist - BH_BLD_DIST_CLAMP_BASE) >> 1) << 5);
        if (max_speed < actor->speed_12) {
            actor->speed_12 = max_speed;
        }
    } else {
        s32 half_speed = max_speed >> 1;

        actor->speed_12 = (s16)(((target_dist - BH_BLD_DIST_CLAMP_BASE) >> 2) << 5);
        actor->flags &= ~BH_BLD_FLAG_BIT_14;
        if (actor->speed_12 < half_speed) {
            actor->speed_12 = (s16)(-half_speed);
        }
    }

    if ((actor->flags & BH_BLD_FLAG_BIT_14) != 0U) {
        actor->slot_10 = max_speed;
    } else {
        actor->slot_10 = (s16)(max_speed >> 1);
    }
    if (actor->slot_10 >= BH_BLD_SLOT10_CLAMP_LIMIT) {
        actor->slot_10 = BH_BLD_SLOT10_MAX;
    }
    actor->flags |= BH_BLD_FLAG_BIT_30;
}

void BuildingsAnd_070(u8 actor_idx) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    BhBldPart *parts = BhBld_GetParts();
    BhBldAuxWork *aux = &BhBld_GetAuxTable()[actor->aux_idx];
    void *player_raw = BhBld_AddrToPtr(gBhState_0019);
    BhBldPlayerTarget *player = player_raw;
    s16 part_c_idx = (s16)parts[actor->root_part_idx].child_c;
    BhBldPart *part_c = &parts[part_c_idx];
    BhBldPart *part_d = &parts[part_c->child_d];
    s16 sub_part_idx = (s16)part_d->child_d;
    s32 dist_to_player = 0;
    s32 dx_q;
    s32 dz_q;
    u16 clamped_angle;
    void *check_fn_raw = CameraAnd_037;
    BhBldPartCheckFn check_part = check_fn_raw;
    u32 flags;

    if ((actor->slot_1C < ((s32)aux->slot_3A / 4)) && (gArenaWork_0009 < actor->pos_y)) {
        CameraAnd_070(actor_idx, 4U, 0x5A);
    }

    if ((player->vehicle_flag == 0U) && (gArenaWork_0009 >= player->pos_y)) {
        CameraAnd_052(actor_idx, 0x1F4, 0x320);
    } else if (TerrainCollision_117((s8)(actor->pos_x >> 8), (s8)(actor->pos_z >> 8), 0x1000U) != 0) {
        CameraAnd_047(actor_idx);
        actor->target_valid = 1;
    } else {
        /* Binary passes uninitialized stack slot $sp+0xA0 here before sqrtf computes dist_to_player. */
        CameraAnd_051(actor_idx, dist_to_player);
    }

    dx_q = (s32)(actor->pos_x - player->pos_x) >> 2;
    dz_q = (s32)(actor->pos_z - player->pos_z) >> 2;
    dist_to_player = (s32)sqrtf((f32)((dx_q * dx_q) + (dz_q * dz_q))) * 4;

    if ((actor->flags & BH_BLD_FLAG_BIT_30) == 0U) {
        BhBldPart *sub_part = &parts[sub_part_idx];

        actor->slot_30 = actor->pos_y;
        if ((actor->slot_3C != 0U) && (gArenaWork_0009 < actor->pos_y)) {
            f32 dir_x = (f32)(actor->pos_x >> 2) - gBhConstFlt_0062;
            f32 dir_y = 0.0f;
            f32 dir_z = (f32)(actor->pos_z >> 2) - gBhConstFlt_0064;
            s16 hit_x;
            s16 hit_z;

            guNormalize(&dir_x, &dir_y, &dir_z);
            dir_x *= BH_BLD_LEAP_EFFECT_OFFSET;
            dir_z *= BH_BLD_LEAP_EFFECT_OFFSET;
            hit_x = (s16)(s32)((f32)actor->pos_x - dir_x);
            hit_z = (s16)(s32)((f32)actor->pos_z - dir_z);

            if ((actor->flags & BH_BLD_FLAG_BIT_14) != 0U) {
                s16 hit_y = (s16)((PlayerControl_012(hit_x, hit_z) >> 8) + 0x32);

                DestructiblesAnd_028(hit_x, hit_y, hit_z, 0xC8, 0x14, 0,
                                     0x32U, 0xC8U, 0x88U, 0x67U, 0x11U);
                DestructiblesAnd_031(hit_x, (s16)(hit_y - 0x28), hit_z, 0x50, 0x14);
                WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, BH_BLD_WAVE_RING_LARGE);
            } else {
                s16 hit_y = (s16)((PlayerControl_012(hit_x, hit_z) >> 8) + 0x14);

                DestructiblesAnd_028(hit_x, hit_y, hit_z, 0x64, 0xA, 0,
                                     0x1EU, 0xC8U, 0x88U, 0x67U, 0x11U);
                WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, BH_BLD_WAVE_RING_SMALL);
            }
            WaveAnd_062(actor_idx, 0xC);
            actor->slot_3C = 0U;
        }

        flags = actor->flags;
        actor->speed_12 = 0;
        if ((flags & BH_BLD_FLAG_BIT_12) != 0U) {
            if (actor->age_counter != 0) {
                actor->age_counter = (s16)(actor->age_counter - 1);
            } else {
                actor->flags = flags & ~BH_BLD_FLAG_BIT_12;
                BuildingsAnd_069(actor_idx, dist_to_player);
            }
        } else {
            s16 abs_angle = (s16)ABS(part_c->angle_06);

            if ((abs_angle >= (BH_BLD_JOINT_ANGLE_LIMIT - aux->slot_42)) ||
                (dist_to_player >= (BH_BLD_DIST_CLAMP_BASE + 1)) ||
                (dist_to_player < BH_BLD_DIST_CLAMP_BASE)) {
                actor->age_counter = 8;
                actor->flags = flags | BH_BLD_FLAG_BIT_12;
            }
        }

        sub_part->yaw_0A = (u16)BhBld_SampleTerrainSlope(actor_idx, actor->yaw);
        sub_part->rot_08 = (u16)BhBld_SampleTerrainSlope(actor_idx, (s16)(actor->yaw + BH_BLD_QUARTER_TURN));
        if ((actor->slot_47 & BH_BLD_SLOT47_BIT_0) != 0U) {
            actor->slot_34 = (s16)(actor->slot_34 + 1);
        }
    } else {
        BhBldPart *sub_part = &parts[sub_part_idx];

        if (actor->slot_10 > 0) {
            s32 rot_signed;

            if ((s16)sub_part->yaw_0A < BH_BLD_JOINT_YAW_CLAMP) {
                sub_part->yaw_0A = (u16)(sub_part->yaw_0A + BH_BLD_JOINT_STEP_320);
            }
            rot_signed = (s16)sub_part->rot_08;
            if (ABS(rot_signed) >= BH_BLD_JOINT_TOLERANCE_321) {
                sub_part->rot_08 = (u16)(sub_part->rot_08 - (BhBld_Sign32(rot_signed) * BH_BLD_JOINT_STEP_320));
            }
            actor->slot_3C = 1U;
        } else {
            s16 target_pitch = BhBld_SampleTerrainSlope(actor_idx, actor->yaw);
            s32 target_roll = BhBld_SampleTerrainSlope(actor_idx, (s16)(actor->yaw + BH_BLD_QUARTER_TURN));
            s32 roll_diff;

            if (target_pitch < (s16)sub_part->yaw_0A) {
                sub_part->yaw_0A = (u16)(sub_part->yaw_0A - BH_BLD_JOINT_STEP_320);
            } else {
                sub_part->yaw_0A = (u16)target_pitch;
            }
            roll_diff = (s16)sub_part->rot_08 - target_roll;
            if (ABS(roll_diff) >= BH_BLD_JOINT_TOLERANCE_321) {
                sub_part->rot_08 = (u16)(sub_part->rot_08 + (BhBld_Sign32(target_roll) * BH_BLD_JOINT_STEP_320));
            } else {
                sub_part->rot_08 = (u16)target_roll;
            }
            if ((actor->slot_47 & BH_BLD_SLOT47_MASK_1_TO_3) != 0U) {
                actor->slot_3C = 0U;
                actor->flags &= ~BH_BLD_FLAG_MASK_12_30;
                BuildingsAnd_069(actor_idx, dist_to_player);
            }
        }

        if ((actor->slot_47 & BH_BLD_SLOT47_BIT_3) != 0U) {
            if ((actor->flags & BH_BLD_FLAG_BIT_14) != 0U) {
                WeaponsAnd_051(&player->pos_x);
            } else {
                s32 *player_words = player_raw;

                WeaponsAnd_052(player_words, BH_BLD_LAND_DAMAGE_500);
            }
            if (gBhState_0067 == 0) {
                gArenaWork_0470 = 0;
            }
            WaveAnd_056(&player->pos_x, 2, player->pos_x, player->pos_y, player->pos_z);
        }

        actor->slot_10 = (s16)(actor->slot_10 + 0x40);
        WorldGrid_060(actor_idx, &actor->base_yaw);
        actor->yaw = actor->base_yaw;
        if ((actor->slot_47 & BH_BLD_SLOT47_BIT_2) != 0U) {
            actor->speed_12 = 0;
        }
    }

    clamped_angle = (u16)part_c->angle_06;
    if ((s16)clamped_angle >= (BH_BLD_JOINT_ANGLE_LIMIT + 1)) {
        part_c->angle_06 = BH_BLD_JOINT_ANGLE_LIMIT;
        clamped_angle = (u16)BH_BLD_JOINT_ANGLE_LIMIT;
    } else if ((s16)clamped_angle < -BH_BLD_JOINT_ANGLE_LIMIT) {
        part_c->angle_06 = -BH_BLD_JOINT_ANGLE_LIMIT;
        clamped_angle = (u16)(-BH_BLD_JOINT_ANGLE_LIMIT);
    }
    part_d->angle_06 = (s16)clamped_angle;

    if ((check_part(actor_idx, part_c_idx, 0x8000) == 0) &&
        (dist_to_player < BH_BLD_DIST_FAR_5DC) &&
        (dist_to_player >= BH_BLD_DIST_RANGE_C9) &&
        (actor->target_valid != 0) &&
        ((actor->flags & BH_BLD_FLAG_BIT_13) == 0U)) {
        actor->yaw = (s16)(actor->yaw - part_d->angle_06);
        if (CameraAnd_046(actor_idx, 0, 0x14U) != 0) {
            actor->anim_step = 0U;
            actor->flags |= BH_BLD_FLAG_BIT_13;
            switch ((BhBldEraId)gBhState_0004) {
            case BH_BLD_ERA_GREECE:
                actor->cooldown = 0xC;
                break;
            case BH_BLD_ERA_JAVA:
                actor->cooldown = 8;
                break;
            case BH_BLD_ERA_AMERICA:
                actor->cooldown = 6;
                break;
            default:
                break;
            }
        }
        actor->yaw = (s16)(actor->yaw + part_d->angle_06);
    }

    flags = actor->flags;
    if ((flags & BH_BLD_FLAG_BIT_13) != 0U) {
        s8 joint_a = part_d->child_c;
        BhBldPart *joint_part = &parts[joint_a];
        s8 joint_b = joint_part->child_c;
        s16 part_ids[2];
        s8 seq_state;

        part_ids[0] = (s16)joint_a;
        part_ids[1] = (s16)joint_b;
        if (gBhState_0004 == BH_BLD_ERA_GREECE) {
            seq_state = WorldGrid_075(actor_idx, 2U, 2, part_ids, &gGameData_0079);
        } else {
            if ((flags & BH_BLD_FLAG_BIT_26) != 0U) {
                part_ids[0] = (s16)joint_b;
            } else {
                part_ids[0] = (s16)parts[joint_part->child_d].child_c;
            }
            if (gBhState_0004 == BH_BLD_ERA_JAVA) {
                seq_state = WorldGrid_075(actor_idx, 1U, 2, part_ids, &gGameData_0080);
            } else {
                seq_state = WorldGrid_075(actor_idx, 1U, 2, part_ids, &gGameData_0081);
            }
        }
        if (seq_state == BH_BLD_SEQ_TRIGGER) {
            actor->flags &= ~BH_BLD_FLAG_BIT_13;
        }
    }

    BhBld_DecrementCooldown(actor);
}

void BuildingsAnd_071(s32 actor_idx) {
    CameraAnd_047((u8)((u32)actor_idx & BH_BLD_INDEX_MASK_U8));
}

s32 BuildingsAnd_072(u8 actor_idx, s32 age_reset, s32 slot10_reset) {
    BhBldActor *actor = &BhBld_GetActors()[actor_idx];
    s32 launched = 0;

    actor->pitch_0A = BhBld_SampleTerrainSlope(actor_idx, actor->yaw);
    actor->roll_08 = BhBld_SampleTerrainSlope(actor_idx, (s16)(actor->yaw + BH_BLD_QUARTER_TURN));

    if ((actor->flags & BH_BLD_FLAG_BIT_30) != 0U) {
        actor->yaw = actor->base_yaw;
        if (gArenaWork_0009 < actor->pos_y) {
            actor->slot_10 = (s16)(actor->slot_10 + 0x30);
        }
        if ((actor->slot_47 & BH_BLD_SLOT47_BIT_2) != 0U) {
            actor->speed_12 = 0;
        }
    } else {
        actor->speed_12 = 0;
        if (actor->age_counter != 0) {
            actor->age_counter = (s16)(actor->age_counter - 1);
        } else {
            actor->flags |= BH_BLD_FLAG_MASK_12_30;
            actor->anim_step = 0U;
            launched = 1;
            actor->slot_10 = (s16)slot10_reset;
            actor->age_counter = (s16)age_reset;
        }
        if ((actor->slot_47 & BH_BLD_SLOT47_BIT_0) != 0U) {
            actor->slot_34 = (s16)(actor->slot_34 + 1);
        }
    }

    return launched;
}
