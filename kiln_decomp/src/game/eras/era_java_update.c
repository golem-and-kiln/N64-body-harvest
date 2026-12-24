/* Update routines for Java era flying insects, leaping water bugs, and multi-part boss limbs. */
#include "game_api.h"
#include "eras/era_java_update.h"

STATIC_ASSERT(sizeof(BhJavaKeyframe) == 0x10, "BhJavaKeyframe must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraJavaUpdateBhJavaActor) == 0x50, "BhJavaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhJavaPartNode) == 0x10, "BhJavaPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraJavaUpdateBhJavaActorType) == 0x68, "BhJavaActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(EraJavaUpdateBhJavaVehicleType) == 0x70, "BhJavaVehicleType must be 0x70 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraJavaUpdateBhJavaActor *BhJava_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static BhJavaPartNode *BhJava_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static EraJavaUpdateBhJavaActorType *BhJava_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the vehicle archetype table base pointer from gArenaWork_0018 without pointer casts. */
static EraJavaUpdateBhJavaVehicleType *BhJava_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0018;

    return raw;
}

/* Returns the active player/vehicle entity pointed to by gBhState_0019 without pointer casts. */
static EraJavaUpdateBhJavaPlayerView *BhJava_GetActivePlayer(void) {
    BhJavaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Converts a 16-bit fixed-point angle to normalized double sine. */
static f64 BhJava_SinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_JAVA_FIXED16_SCALE;
}

/* Converts a 16-bit fixed-point angle to normalized double cosine. */
static f64 BhJava_CosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_JAVA_FIXED16_SCALE;
}

/* Computes the horizontal Chebyshev distance max(|dx|, |dz|) from actor to the active player. */
static s32 BhJava_CalcPlayerChebyshevDist(const EraJavaUpdateBhJavaActor *actor) {
    const EraJavaUpdateBhJavaPlayerView *player = BhJava_GetActivePlayer();
    s32 dx = actor->pos_x - player->pos_x;
    s32 dz = actor->pos_z - player->pos_z;
    s32 abs_dx = (dx < 0) ? -dx : dx;
    s32 abs_dz = (dz < 0) ? -dz : dz;

    return (abs_dz < abs_dx) ? abs_dx : abs_dz;
}

/* Calls CameraAnd_037 and returns its boolean angle-window status. */
static s32 BhJava_CheckAngleWindow(u8 actor_idx, s16 part_idx, s32 angle_range) {
    void *fn_raw = CameraAnd_037;
    BhJavaCameraQueryFn query_fn = fn_raw;

    return query_fn(actor_idx, part_idx, angle_range);
}

/* Calls CameraAnd_045 and returns its movement query result. */
static s32 BhJava_QueryMove(u8 actor_idx, s32 dir, u32 speed) {
    void *fn_raw = CameraAnd_045;
    BhJavaMoveQueryFn move_fn = fn_raw;

    return move_fn(actor_idx, dir, speed);
}

/* Calls CameraAnd_069 and returns the resolved part transform pointer. */
static void *BhJava_FindNodePtr(u8 actor_idx, s16 part_idx) {
    void *fn_raw = CameraAnd_069;
    BhJavaFindNodePtrFn find_fn = fn_raw;

    return find_fn(actor_idx, part_idx);
}

/* Calls CameraAnd_076 using its full 5-argument signature. */
static void BhJava_SetCameraMode(u8 actor_idx, s32 param_a, s32 param_b, s32 param_c, s32 param_d) {
    void *fn_raw = CameraAnd_076;
    BhJavaCameraModeFn mode_fn = fn_raw;

    mode_fn(actor_idx, param_a, param_b, param_c, param_d);
}

/* Spawns a weapon/beam effect via WeaponsAnd_055's full 5-argument signature. */
static void BhJava_SpawnBeamEffect(s16 pos_x, s16 pos_y, s16 pos_z, s32 param_a, s32 param_b) {
    void *fn_raw = WeaponsAnd_055;
    BhJavaSpawnBeamFn beam_fn = fn_raw;

    beam_fn(pos_x, pos_y, pos_z, param_a, param_b);
}

/* Steps a multi-part keyframe animation via WorldGrid_076 with a pointer-typed table. */
static s8 BhJava_StepGridAnim76(
    u8 actor_idx,
    u8 part_count,
    s32 end_frame,
    s16 *part_indices,
    const void *anim_table
) {
    void *fn_raw = WorldGrid_076;
    BhJavaWorldGridStep76Fn step_fn = fn_raw;

    return step_fn((s32)actor_idx, part_count, end_frame, part_indices, anim_table);
}

/* Spawns a detached tumbling limb segment with an explosion and directional drift. */
static void BhJava_SpawnLimbSegmentBurst(
    u8 actor_idx,
    EraJavaUpdateBhJavaActor *actor,
    const EraJavaUpdateBhJavaActorType *actor_type,
    s16 part_idx,
    s16 local_x,
    s16 local_y,
    s16 local_z,
    s8 drift_x,
    s8 drift_z
) {
    void *node_ptr = BhJava_FindNodePtr(actor_idx, part_idx);
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s16 fx_handle;

    WeaponsAnd_070(&actor->pos_x, local_x, local_y, local_z, &world_x, &world_y, &world_z);
    fx_handle = HudAnd_018(
        (s16)world_x,
        (s16)world_y,
        (s16)world_z,
        0x40,
        -8,
        actor_type->explosion_scale,
        node_ptr,
        1U
    );
    HudAnd_020((0x4000 - actor->yaw) & 0xFFFF, 0, 0, fx_handle);
    HudAnd_022(0, 0, 0, fx_handle);
    HudAnd_021(drift_x, 3, drift_z, fx_handle);
}

void Java_Task_048(s32 actor_idx_raw) {
    u8 actor_idx = (u8)(actor_idx_raw & 0xFF);
    EraJavaUpdateBhJavaActor *actors = BhJava_GetActors();
    EraJavaUpdateBhJavaActor *actor = &actors[actor_idx];
    const EraJavaUpdateBhJavaActorType *actor_types = BhJava_GetActorTypes();
    u8 parent_idx = actor->parent_idx;
    u8 type_id = actor->type_id;
    u32 flags;

    if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
        if (parent_idx != BH_JAVA_ACTOR_NONE) {
            EraJavaUpdateBhJavaActor *parent = &actors[parent_idx];

            if (parent->type_id == BH_JAVA_TYPE_PARENT_26) {
                parent->fx_slot = (u8)(parent->fx_slot - 1U);
            }
        }
        if ((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
            WaveAnd_062(actor_idx, 0xD);
            if (((actor->status_flags & BH_JAVA_STATUS_BIT_08) != 0U) ||
                ((actor->flags & BH_JAVA_FLAG_BIT_2000) != 0U)) {
                actor->flags |= BH_JAVA_FLAG_INITIALIZED;
                BhJava_SpawnBeamEffect(actor->pos_x, actor->pos_y, actor->pos_z, 0x12C, 0xC8);
                DestructiblesAnd_035(
                    actor->pos_x,
                    actor->pos_y,
                    actor->pos_z,
                    (u16)((actor_types[type_id].explosion_scale * 3U) & 0xFFFFU),
                    4U
                );
                actor->phase_timer = 1;
                return;
            }
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)((actor_types[type_id].explosion_scale * 2U) & 0xFFFFU),
                0U
            );
            actor->vert_vel = (s16)(actor->vert_vel + (Core_Routine_037() >> 7) + 0x300);
            actor->flags |= BH_JAVA_FLAG_AIRBORNE;
            actor->aux_vec.x = (s16)(0x1000 - (Core_Routine_037() >> 5));
            actor->aux_vec.z = (s16)(0x1000 - (Core_Routine_037() >> 5));
            actor->step_index = 1U;
            actor->phase_timer = 0x50;
            actor->speed = 0x300;
        }
    }

    if ((actor->vert_vel <= 0) && (actor->step_index != 0U)) {
        actor->vert_vel = (s16)(actor->vert_vel + (Core_Routine_037() >> 7) + 0x300);
        actor->step_index = 0U;
        if ((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)((actor_types[type_id].explosion_scale * 2U) & 0xFFFFU),
                0U
            );
        }
        actor->fx_slot = PlayerControl_081(actor->pos_x, actor->pos_y, actor->pos_z, 2);
    }

    flags = actor->flags;
    if ((((flags & BH_JAVA_FLAG_AIRBORNE) == 0U) ||
         ((actor->status_flags & BH_JAVA_STATUS_GROUNDED) != 0U)) &&
        (actor->phase_timer > 0)) {
        if ((flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                (u16)((actor_types[type_id].explosion_scale * 2U) & 0xFFFFU),
                2U
            );
        }
        actor->phase_timer = 1;
        return;
    }

    actor->rot_x = (s16)(actor->rot_x + actor->aux_vec.z);
    actor->rot_y = (u16)((s16)actor->rot_y + actor->aux_vec.x);
    if (actor->step_index == 0U) {
        PlayerControl_079(actor->pos_x, actor->pos_y, actor->pos_z, actor->fx_slot, 2U);
    }
}

void Java_Task_049(s32 actor_idx_raw) {
    u8 actor_idx = (u8)(actor_idx_raw & 0xFF);
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];

    actor->flags &= ~(BH_JAVA_FLAG_AIRBORNE | BH_JAVA_FLAG_BIT_1000);
    CameraAnd_048(actor_idx);
}

void Java_Task_050(u8 actor_idx) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    BhJavaPartNode *parts = BhJava_GetParts();
    BhJavaPartNode *wing_a;
    BhJavaPartNode *wing_b;
    s32 dx;
    s32 dz;
    s32 dist_sq;
    u32 flags;
    u16 wing_rot;

    if ((actor->status_flags & BH_JAVA_STATUS_GROUNDED) != 0U) {
        WorldGrid_057(actor_idx);
    } else {
        WorldGrid_058(actor_idx);
    }

    dx = actor->pos_x - actor->aux_vec.x;
    dz = actor->pos_z - actor->aux_vec.z;
    dist_sq = (dx * dx) + (dz * dz);
    if ((dist_sq >= BH_JAVA_RANGE_FAR_SQ) || ((actor->status_flags & BH_JAVA_STATUS_GROUNDED) != 0U)) {
        actor->flags = (actor->flags | BH_JAVA_FLAG_RANGE_FAR) & ~BH_JAVA_FLAG_MODE_0840;
    } else if (dist_sq >= BH_JAVA_RANGE_MID_SQ) {
        actor->flags = (actor->flags | BH_JAVA_FLAG_RANGE_MID) & ~BH_JAVA_FLAG_MODE_0140;
    } else {
        actor->flags = (actor->flags | BH_JAVA_FLAG_MODE_0140) & ~BH_JAVA_FLAG_RANGE_MID;
    }

    flags = actor->flags;
    if ((flags & BH_JAVA_FLAG_BIT_1000) != 0U) {
        if (actor->phase_timer != 0) {
            actor->phase_timer -= 1;
        } else {
            actor->vert_vel = (s16)(actor->vert_vel + 0x40);
        }

        if ((actor->vert_vel < 0) && (gArenaWork_0009 < actor->pos_y)) {
            actor->timer = 0;
            if ((actor->flags & BH_JAVA_FLAG_WATER_ALT) != 0U) {
                CameraAnd_046(actor_idx, 0, 0x18U);
            } else {
                WeaponsAnd_074(&actor->pos_x, 0, actor->aux_vec.x, actor->aux_vec.y, actor->aux_vec.z);
            }
            actor->flags &= ~BH_JAVA_FLAG_BIT_1000;
        }

        if ((actor->flags & BH_JAVA_FLAG_AIRBORNE) == 0U) {
            actor->flags |= BH_JAVA_FLAG_AIRBORNE;
            actor->phase_timer = 0;
        }
    } else if ((flags & BH_JAVA_FLAG_AIRBORNE) != 0U) {
        if ((actor->pos_y < gArenaWork_0009) && (actor->vert_vel < -0x60)) {
            actor->vert_vel = (s16)(actor->vert_vel + 0x40);
        }
        if (actor->pos_y < (gArenaWork_0009 - BH_JAVA_WATER_DEPTH_OFFSET)) {
            actor->flags &= ~BH_JAVA_FLAG_AIRBORNE;
        }
    } else if ((Core_Routine_037() < BH_JAVA_HOP_CHANCE_MAX) &&
               (actor->timer == 0) &&
               (actor->speed >= BH_JAVA_HOP_MIN_SPEED)) {
        s8 gx = (s8)(actor->pos_x >> 8);
        s8 gz = (s8)(actor->pos_z >> 8);

        if ((TerrainCollision_117((s8)(gx - 1), (s8)(gz - 1), BH_JAVA_HOP_TERRAIN_MASK) != 0) &&
            (TerrainCollision_117((s8)(gx - 1), gz, BH_JAVA_HOP_TERRAIN_MASK) != 0) &&
            (TerrainCollision_117((s8)(gx - 1), (s8)(gz + 1), BH_JAVA_HOP_TERRAIN_MASK) != 0) &&
            (TerrainCollision_117((s8)(gx + 1), (s8)(gz - 1), BH_JAVA_HOP_TERRAIN_MASK) != 0) &&
            (TerrainCollision_117((s8)(gx + 1), gz, BH_JAVA_HOP_TERRAIN_MASK) != 0) &&
            (TerrainCollision_117((s8)(gx + 1), (s8)(gz + 1), BH_JAVA_HOP_TERRAIN_MASK) != 0) &&
            (TerrainCollision_117(gx, (s8)(gz - 1), BH_JAVA_HOP_TERRAIN_MASK) != 0) &&
            (TerrainCollision_117(gx, (s8)(gz + 1), BH_JAVA_HOP_TERRAIN_MASK) != 0)) {
            actor->flags |= (BH_JAVA_FLAG_AIRBORNE | BH_JAVA_FLAG_BIT_1000);
            actor->phase_timer = 6;
            actor->vert_vel = 0;
        }
    } else {
        actor->vert_vel = 0;
    }

    if (actor->pos_y < (gArenaWork_0009 + BH_JAVA_WATER_SPLASH_OFFSET)) {
        DestructiblesAnd_058(actor_idx);
    }

    wing_a = &parts[parts[actor->root_part_idx].child_idx];
    actor->rot_y = (u16)(s16)(actor->vert_vel * -8);
    wing_b = &parts[wing_a->sibling_idx];
    wing_b->rot_y = actor->rot_y;
    wing_rot = (u16)(s32)(BhJava_SinNorm((u16)(((actor_idx + gBhState_0017) * BH_JAVA_WING_SWING_RATE) & 0xFFFFU)) *
                          BH_JAVA_WING_SWING_AMPLITUDE);
    wing_a->rot_z = wing_rot;
    wing_b->rot_z = wing_rot;
    if (actor->timer != 0) {
        actor->timer -= 1;
    }
}

void Java_Task_051(u8 actor_idx) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    BhJavaPartNode *parts = BhJava_GetParts();
    EraJavaUpdateBhJavaActorType *actor_type = &BhJava_GetActorTypes()[actor->type_id];
    EraJavaUpdateBhJavaPlayerView *player = BhJava_GetActivePlayer();
    s16 part_0_idx = (s16)parts[actor->root_part_idx].child_idx;
    BhJavaPartNode *part_0 = &parts[part_0_idx];
    BhJavaPartNode *part_1 = &parts[part_0->sibling_idx];
    BhJavaPartNode *part_2 = &parts[part_1->sibling_idx];
    s16 part_3_idx = (s16)part_2->sibling_idx;
    BhJavaPartNode *part_3 = &parts[part_3_idx];
    s16 part_4_idx = (s16)part_3->sibling_idx;
    BhJavaPartNode *part_4 = &parts[part_4_idx];
    s16 part_3_child_idx = (s16)part_3->child_idx;
    s16 part_4_child_idx = (s16)part_4->child_idx;
    u8 flap;
    s32 flap_delta;
    u32 flags;

    if (actor->health < ((s32)actor_type->max_health / 4)) {
        CameraAnd_070(actor_idx, 4U, 0x5A);
    }

    CameraAnd_023((s32)actor_idx);
    if (((actor->flags & BH_JAVA_FLAG_WATER_ALT) != 0U) || (CameraAnd_027((s32)actor_idx) != 0)) {
        CameraAnd_033(actor_idx, part_0_idx, 0x2000);
        WorldGrid_060(actor_idx, &actor->slot_0e);
        CameraAnd_020(actor_idx);
        if ((CameraAnd_014(actor_idx, 0x800U) != 0) && (actor->has_los != 0)) {
            actor->attack_armed = 1;
        }
        if ((actor->attack_armed == 1) &&
            (actor->attack_timer == 0) &&
            ((actor->flags & BH_JAVA_FLAG_BIT_1000) == 0U) &&
            (gBhState_0004 == 3)) {
            actor->flags |= BH_JAVA_FLAG_BIT_1000;
            actor->attack_timer = 0x3C;
        }
        if ((gBhState_0004 == 2) && (actor->attack_armed != 0)) {
            actor->attack_timer = 1;
        }
    }

    if ((actor->flags & BH_JAVA_FLAG_BIT_1000) != 0U) {
        if (actor->attack_timer < 0x1E) {
            s32 jitter = (s32)(gBhState_0017 & 1U) * -0x10;
            s32 world_x;
            s32 world_y;
            s32 world_z;

            part_1->pos_z = (s16)(jitter - 0x18);
            part_2->pos_z = (s16)(jitter - 0x1C);
            part_0->rot_y = (u16)(part_0->rot_y - 0xC8U);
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
        if (actor->attack_timer == 0) {
            actor->flags &= ~BH_JAVA_FLAG_BIT_1000;
            actor->attack_timer = 0x50;
            actor->attack_armed = 0;
        }
    } else {
        part_0->rot_y = (u16)(part_0->rot_y + 0x1F4U);
        if ((part_0->rot_y > 0U) && (part_0->rot_y < 0x1F5U)) {
            part_0->rot_y = 0U;
        }
    }

    flap = actor->step_index;
    if (flap != 0U) {
        flap = (u8)(flap - 1U);
        actor->step_index = flap;
    }
    if (flap >= BH_JAVA_FLY_FLAP_CAP) {
        actor->step_index = 0U;
        flap = 0U;
    }
    if (gBhState_0004 == 2) {
        flap_delta = (s32)flap << 7;
    } else {
        flap_delta = (s32)flap * 0xE6;
    }
    part_1->rot_x = (u16)(part_1->rot_x + (u16)flap_delta);
    part_2->rot_x = (u16)(part_2->rot_x - (u16)flap_delta);
    if (part_3_child_idx == BH_JAVA_PART_NONE) {
        u16 tail_delta = (u16)((s32)flap << 7);

        part_3->rot_x = (u16)(part_3->rot_x + tail_delta);
        part_4->rot_x = (u16)(part_4->rot_x - tail_delta);
    }

    if (((actor->flags & BH_JAVA_FLAG_BIT_1000) == 0U) &&
        (actor->attack_timer != 0) &&
        (actor->has_los != 0) &&
        ((actor->status_flags & BH_JAVA_STATUS_GROUNDED) == 0U)) {
        if (CameraAnd_014(actor_idx, 0xBB8U) != 0) {
            CameraAnd_046(actor_idx, 0, 0x1EU);
        } else {
            CameraAnd_043(actor_idx, 0, CameraAnd_044(0xC8, 0x10U));
        }
        if (part_3_child_idx == BH_JAVA_PART_NONE) {
            actor->timer = 0;
            CameraAnd_045(actor_idx, 1, 0x3FU);
        }
        if (actor->step_index < BH_JAVA_FLY_FLAP_MAX) {
            WaveAnd_062(actor_idx, 0xC9);
            actor->step_index = (u8)(actor->step_index + 2U);
        }
    }

    if (actor->timer != 0) {
        actor->timer -= 1;
    }
    if (actor->attack_timer != 0) {
        actor->attack_timer -= 1;
    }

    flags = actor->flags;
    if ((part_3_child_idx != BH_JAVA_PART_NONE) && ((flags & BH_JAVA_FLAG_WATER_ALT) != 0U)) {
        if ((flags & BH_JAVA_FLAG_BIT_6000) != 0U) {
            s16 pair[2];
            s8 grid_step;

            if ((flags & BH_JAVA_FLAG_BIT_4000) != 0U) {
                pair[0] = part_3_idx;
                pair[1] = part_3_child_idx;
                grid_step = WorldGrid_075(actor_idx, 2U, 3, pair, &gJavaData_0009);
            } else {
                pair[0] = part_4_idx;
                pair[1] = part_4_child_idx;
                grid_step = WorldGrid_075(actor_idx, 2U, 3, pair, &gJavaData_0010);
            }

            if ((grid_step == BH_JAVA_GRID_STEP_2) || (actor->anim_phase == BH_JAVA_GRID_STEP_2)) {
                u16 base_rot = parts[pair[0]].rot_z;
                u16 tip_rot = parts[pair[1]].rot_z;
                s32 tip_off_x = (s32)(BhJava_SinNorm(tip_rot) * BH_JAVA_LIMB_REACH_A);
                s32 reach_z = (s32)((BhJava_CosNorm(tip_rot) * BH_JAVA_LIMB_REACH_A) + BH_JAVA_LIMB_REACH_B);
                f64 sin_base = BhJava_SinNorm(base_rot);
                f64 cos_base = BhJava_CosNorm(base_rot);
                s16 rot_sum = (s16)(base_rot + tip_rot);
                s16 hit_angle;

                actor_type->probe_offset.x = (s16)(s32)(
                    (sin_base * (f64)reach_z) + ((f64)parts[pair[0]].pos_x + ((f64)tip_off_x * cos_base))
                );
                actor_type->probe_offset.z = (s16)(s32)(
                    (cos_base * (f64)reach_z) + ((f64)parts[pair[0]].pos_z + ((f64)(-tip_off_x) * sin_base))
                );
                actor_type->probe_offset.y = parts[pair[0]].pos_y;

                if ((actor->flags & BH_JAVA_FLAG_BIT_4000) != 0U) {
                    hit_angle = (s16)((actor->yaw - rot_sum) - BH_JAVA_ANGLE_QUARTER);
                } else {
                    hit_angle = (s16)((actor->yaw - rot_sum) + BH_JAVA_ANGLE_QUARTER);
                }

                if (CameraAnd_053(actor_idx, 0x87, 1U) != 0) {
                    VehiclePhysics_035(&player->pos_x, (u16)hit_angle, 0, 30.0f);
                    if (player->type_id != 0U) {
                        u16 push_yaw = (u16)(actor->yaw + BH_JAVA_ANGLE_QUARTER);
                        f32 push_x = (f32)BhJava_SinNorm(push_yaw);
                        f32 push_z = (f32)(-BhJava_CosNorm(push_yaw));

                        WaveAnd_062(actor_idx, 0x258);
                        HudAnd_011(
                            player->pos_x,
                            player->pos_y,
                            player->pos_z,
                            (s8)(s32)(push_x * 127.0f),
                            -0x50,
                            (s8)(s32)(push_z * 127.0f),
                            0x5AU,
                            0xFFU,
                            0x28U,
                            0x14U,
                            0xFFU,
                            0xFFU,
                            0xC8U
                        );
                    } else {
                        WaveAnd_062(actor_idx, 0x134);
                    }
                    WeaponsAnd_046(&player->pos_x, 0xC8, actor->pos_x, actor->pos_z);
                }
            }

            if (grid_step == BH_JAVA_GRID_STEP_3) {
                actor->flags &= ~BH_JAVA_FLAG_BIT_6000;
            }
        } else {
            s32 dx = actor->pos_x - player->pos_x;
            s32 dz = actor->pos_z - player->pos_z;

            if (((dx * dx) + (dz * dz)) < BH_JAVA_STRIKE_DIST_SQ) {
                if (actor->angle_phase < actor->slot_0e) {
                    actor->flags |= BH_JAVA_FLAG_BIT_4000;
                } else {
                    actor->flags |= BH_JAVA_FLAG_BIT_2000;
                }
                actor->anim_phase = 0U;
            }
        }
    }
}

void Java_Task_052(s32 actor_idx_raw) {
    u8 actor_idx = (u8)(actor_idx_raw & 0xFF);
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    const BhJavaPartNode *parts = BhJava_GetParts();
    const EraJavaUpdateBhJavaActorType *actor_types = BhJava_GetActorTypes();
    s16 part_0_idx = (s16)parts[actor->root_part_idx].child_idx;
    const BhJavaPartNode *part_0 = &parts[part_0_idx];
    s16 part_1_idx = (s16)part_0->sibling_idx;
    const BhJavaPartNode *part_1 = &parts[part_1_idx];
    s16 part_2_idx = (s16)part_1->sibling_idx;
    const BhJavaPartNode *part_2 = &parts[part_2_idx];
    s16 part_3_idx = (s16)part_2->sibling_idx;
    s16 part_4_idx = (s16)parts[part_3_idx].sibling_idx;

    BhJava_SetCameraMode(actor_idx, 0x46, 3, 6, 5);
    CameraAnd_071((s32)actor_idx, part_0_idx, 0xBB8, 0x3E8, 0, -0xFA0, 0x7D0, 0xA, 0xE);
    CameraAnd_071((s32)actor_idx, part_1_idx, 0xBB8, 0x1388, 0x7D0, -0xFA0, 0xFA0, 6, 0xC);
    CameraAnd_071((s32)actor_idx, part_2_idx, 0xBB8, 0x1388, -0x7D0, -0xFA0, 0xFA0, 6, 0xC);
    CameraAnd_071((s32)actor_idx, part_3_idx, 0, 0xBB8, 0x2710, -0x7D0, 0x7D0, 4, 8);
    CameraAnd_071((s32)actor_idx, part_4_idx, 0, 0xBB8, -0x2904, -0x7D0, 0x7D0, 4, 8);

    if (((actor->phase_timer % 25) == 0) && (actor->phase_timer >= 0x19)) {
        s16 ground_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> 8);
        u16 blast_scale = (u16)((f64)actor_types[actor->type_id].explosion_scale * 0.75);

        DestructiblesAnd_035(actor->pos_x, ground_y, actor->pos_z, blast_scale, 2U);
    }

    if (actor->phase_timer == 1) {
        u16 angle_a = (u16)(actor->yaw + BH_JAVA_ANGLE_OCTANT);
        u16 angle_b = (u16)(actor->yaw + BH_JAVA_ANGLE_THREE_OCTANTS);
        s8 vel_x_a = (s8)(f32)(BhJava_SinNorm(angle_a) * BH_JAVA_DEBRIS_TILT_SCALE);
        s8 vel_z_a = (s8)(f32)(BhJava_CosNorm(angle_a) * -BH_JAVA_DEBRIS_TILT_SCALE);
        s8 vel_x_b = (s8)(f32)(BhJava_SinNorm(angle_b) * BH_JAVA_DEBRIS_TILT_SCALE);
        s8 vel_z_b = (s8)(f32)(BhJava_CosNorm(angle_b) * -BH_JAVA_DEBRIS_TILT_SCALE);

        CameraAnd_066(actor_idx, part_0_idx, part_0->pos_x, part_0->pos_y, part_0->pos_z, 0, 4, 0);
        CameraAnd_066(actor_idx, part_1_idx, part_1->pos_x, part_1->pos_y, part_1->pos_z, vel_x_a, 0, vel_z_a);
        CameraAnd_066(actor_idx, part_2_idx, part_2->pos_x, part_2->pos_y, part_2->pos_z, vel_x_b, 0, vel_z_b);
    }
}

void Java_Task_053(u8 actor_idx, s16 step_a, s16 step_b) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];

    actor->flags |= BH_JAVA_FLAG_BIT_1000;
    if (((Core_Routine_037() & 1) != 0) && (step_b != BH_JAVA_PART_NONE)) {
        actor->step_index = (u8)step_b;
    } else {
        actor->step_index = (u8)step_a;
    }
    actor->anim_phase = 0U;
}

void Java_Task_054(u8 actor_idx, s16 step_a, s16 step_b) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    const BhJavaPartNode *parts = BhJava_GetParts();
    EraJavaUpdateBhJavaActorType *actor_type = &BhJava_GetActorTypes()[actor->type_id];
    EraJavaUpdateBhJavaPlayerView *player = BhJava_GetActivePlayer();
    void *keyframes_raw = &gJavaData_0011;
    BhJavaKeyframe *keyframes = keyframes_raw;
    u8 part_idx = actor->step_index;

    if ((actor->flags & BH_JAVA_FLAG_BIT_1000) == 0U) {
        return;
    }

    if (step_a == (s16)part_idx) {
        actor->angle_phase = (s16)(actor->angle_phase + 0x1000);
    } else {
        actor->angle_phase = (s16)(actor->angle_phase - 0x1000);
    }

    WorldGrid_074((s16)part_idx);
    if (parts[part_idx].anim_active != 0) {
        return;
    }

    if (actor->anim_phase == 3U) {
        actor->flags &= ~BH_JAVA_FLAG_BIT_1000;
        return;
    }

    WorldGrid_072(part_idx, &keyframes[actor->anim_phase]);
    actor->anim_phase = (u8)(actor->anim_phase + 1U);

    if (actor->anim_phase == 3U) {
        s32 hit = 0;
        s32 world_x;
        s32 world_y;
        s32 world_z;
        s16 strike_x;

        WaveAnd_062(actor_idx, 0x64);
        if (step_a == (s16)actor->step_index) {
            hit = CameraAnd_053(actor_idx, 0, 1U);
        }
        if (step_b == (s16)actor->step_index) {
            actor_type->probe_offset.x = (s16)(-actor_type->probe_offset.x);
            hit = CameraAnd_053(actor_idx, 0x96, 1U);
            actor_type->probe_offset.x = (s16)(-actor_type->probe_offset.x);
        }
        if (hit != 0) {
            WeaponsAnd_046(&player->pos_x, 0x190, actor->pos_x, actor->pos_z);
        }

        strike_x = (step_b == (s16)actor->step_index) ? (s16)(-actor_type->probe_offset.x) : actor_type->probe_offset.x;
        WeaponsAnd_070(
            &actor->pos_x,
            strike_x,
            actor_type->probe_offset.y,
            actor_type->probe_offset.z,
            &world_x,
            &world_y,
            &world_z
        );
        DestructiblesAnd_031((s16)world_x, (s16)(world_y + 5), (s16)world_z, 0x50, 0x14);
        HudAnd_011((s16)world_x, (s16)world_y, (s16)world_z, 0, -1, 0, 0x64U, 0xFFU, 0x28U, 0x14U, 0xFFU, 0xFFU, 0x80U);
        DestructiblesAnd_028((s16)world_x, (s16)world_y, (s16)world_z, 0x96, 8, 6, 0x28U, 0xC8U, 0xA6U, 0x85U, 0x2FU);
        WaveAnd_046((s16)world_x, (s16)world_y, (s16)world_z, 3.0f);
    }

    if (actor->anim_phase == 4U) {
        actor->flags &= ~BH_JAVA_FLAG_BIT_1000;
    }
}

void Java_Task_055(u8 actor_idx) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    const BhJavaPartNode *parts = BhJava_GetParts();
    const EraJavaUpdateBhJavaPlayerView *player = BhJava_GetActivePlayer();
    s16 part_0_idx = (s16)parts[actor->root_part_idx].child_idx;
    s16 part_1_idx = (s16)parts[part_0_idx].sibling_idx;
    s16 part_2_idx = (s16)parts[part_1_idx].sibling_idx;

    Java_Task_054(actor_idx, part_1_idx, part_2_idx);
    if (player->type_id == 0U) {
        CameraAnd_052(actor_idx, 0x73, 0x78);
    } else {
        CameraAnd_052(actor_idx, 0x2BC, 0x320);
    }

    if (((actor->flags & BH_JAVA_FLAG_BIT_1000) == 0U) &&
        ((actor->status_flags & BH_JAVA_STATUS_GROUNDED) == 0U)) {
        s32 dist;

        if (BhJava_CheckAngleWindow(actor_idx, part_0_idx, 0x2000) == 0) {
            dist = BhJava_CalcPlayerChebyshevDist(actor);
            if ((dist >= BH_JAVA_CHASE_RANGE_MAX) &&
                (actor->has_los != 0) &&
                (BhJava_QueryMove(actor_idx, 0, 0x20U) != 0)) {
                actor->timer = 8;
            }
        }

        dist = BhJava_CalcPlayerChebyshevDist(actor);
        if ((dist >= BH_JAVA_CHASE_RANGE_MIN) && (dist < BH_JAVA_CHASE_RANGE_MAX)) {
            Java_Task_053(actor_idx, part_1_idx, part_2_idx);
        }

        BuildingsAnd_044((s32)actor_idx, part_2_idx, 0xBB8U);
        BuildingsAnd_044((s32)actor_idx, part_1_idx, 0xBB8U);
    }

    if (actor->timer != 0) {
        actor->timer -= 1;
    }
}

void Java_Task_056(u8 actor_idx) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    const BhJavaPartNode *parts = BhJava_GetParts();
    const EraJavaUpdateBhJavaActorType *actor_type = &BhJava_GetActorTypes()[actor->type_id];
    s16 part_0_idx;
    const BhJavaPartNode *part_0;
    s16 part_1_idx;
    const BhJavaPartNode *part_1;
    s16 part_2_idx;
    const BhJavaPartNode *part_2;
    s16 part_1_child_idx;
    s16 part_2_child_idx;
    void *node_0_ptr;
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s16 fx_handle;
    u16 yaw;
    s32 cos_drift;
    s32 sin_drift;

    if ((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    part_0_idx = (s16)parts[actor->root_part_idx].child_idx;
    part_0 = &parts[part_0_idx];
    part_1_idx = (s16)part_0->sibling_idx;
    part_1 = &parts[part_1_idx];
    part_2_idx = (s16)part_1->sibling_idx;
    part_2 = &parts[part_2_idx];
    part_1_child_idx = (s16)part_1->child_idx;
    part_2_child_idx = (s16)part_2->child_idx;

    node_0_ptr = BhJava_FindNodePtr(actor_idx, part_0_idx);
    WeaponsAnd_070(&actor->pos_x, part_0->pos_x, part_0->pos_y, part_0->pos_z, &world_x, &world_y, &world_z);
    fx_handle = HudAnd_018(
        (s16)world_x,
        (s16)world_y,
        (s16)world_z,
        0x40,
        -8,
        actor_type->explosion_scale,
        node_0_ptr,
        1U
    );
    HudAnd_020(((-(s32)part_0->rot_z - actor->yaw) + BH_JAVA_ANGLE_QUARTER) & 0xFFFF, 0, 0, fx_handle);
    DestructiblesAnd_049((s16)world_x, (s16)world_y, (s16)world_z, 0U);
    DestructiblesAnd_049((s16)world_x, (s16)world_y, (s16)world_z, 0x1EU);

    yaw = (u16)actor->yaw;
    actor->aux_vec.x = (s16)world_x;
    actor->aux_vec.y = (s16)world_y;
    actor->aux_vec.z = (s16)world_z;

    cos_drift = (s32)(BhJava_CosNorm(yaw) * BH_JAVA_BURST_OFFSET_RADIUS);
    sin_drift = (s32)(BhJava_SinNorm(yaw) * BH_JAVA_BURST_OFFSET_RADIUS);

    BhJava_SpawnLimbSegmentBurst(
        actor_idx,
        actor,
        actor_type,
        part_1_idx,
        part_1->pos_x,
        part_1->pos_y,
        part_1->pos_z,
        (s8)sin_drift,
        (s8)(-cos_drift)
    );
    if (part_1_child_idx != BH_JAVA_PART_NONE) {
        const BhJavaPartNode *part_1_child = &parts[part_1_child_idx];

        BhJava_SpawnLimbSegmentBurst(
            actor_idx,
            actor,
            actor_type,
            part_1_child_idx,
            (s16)(part_1_child->pos_x + part_1->pos_x),
            (s16)(part_1_child->pos_y + part_1->pos_y),
            (s16)(part_1_child->pos_z + part_1->pos_z),
            (s8)sin_drift,
            (s8)(-cos_drift)
        );
    }

    BhJava_SpawnLimbSegmentBurst(
        actor_idx,
        actor,
        actor_type,
        part_2_idx,
        part_2->pos_x,
        part_2->pos_y,
        part_2->pos_z,
        (s8)(-sin_drift),
        (s8)cos_drift
    );
    if (part_2_child_idx != BH_JAVA_PART_NONE) {
        const BhJavaPartNode *part_2_child = &parts[part_2_child_idx];

        BhJava_SpawnLimbSegmentBurst(
            actor_idx,
            actor,
            actor_type,
            part_2_child_idx,
            (s16)(part_2_child->pos_x + part_2->pos_x),
            (s16)(part_2_child->pos_y + part_2->pos_y),
            (s16)(part_2_child->pos_z + part_2->pos_z),
            (s8)(-sin_drift),
            (s8)cos_drift
        );
    }

    CameraAnd_065(part_0_idx);
    CameraAnd_065(part_1_idx);
    CameraAnd_065(part_2_idx);
}

void Java_Task_057(u8 actor_idx) {
    const EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];

    if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
        WaveAnd_062(actor_idx, 0xF);
        Java_Task_056(actor_idx);
    }
    BhJava_SetCameraMode(actor_idx, 0x3C, 0, 6, 3);
}

void Java_Task_058(u8 actor_idx, s16 part_idx) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    const BhJavaPartNode *parts = BhJava_GetParts();
    EraJavaUpdateBhJavaActorType *actor_type = &BhJava_GetActorTypes()[actor->type_id];
    EraJavaUpdateBhJavaPlayerView *player = BhJava_GetActivePlayer();
    s16 pair[2];
    s8 grid_step;
    u8 burst_step;

    pair[0] = part_idx;
    pair[1] = (s16)parts[part_idx].child_idx;
    grid_step = BhJava_StepGridAnim76(actor_idx, 2U, BH_JAVA_GRID_STEP_10, pair, &gJavaData_0013);
    if ((grid_step == BH_JAVA_GRID_STEP_2) ||
        (grid_step == BH_JAVA_GRID_STEP_5) ||
        (grid_step == BH_JAVA_GRID_STEP_8)) {
        WaveAnd_062(actor_idx, 0xCC);
    }

    burst_step = actor->burst_step;
    if ((burst_step == BH_JAVA_GRID_STEP_2) ||
        (burst_step == BH_JAVA_GRID_STEP_5) ||
        (burst_step == BH_JAVA_GRID_STEP_8)) {
        actor_type->target_offset.x = 0;
        actor_type->target_offset.y = -0x14;
        actor_type->target_offset.z = 0x3C;
        if (CameraAnd_053(actor_idx, 0x1E, 0U) != 0) {
            WeaponsAnd_046(&player->pos_x, 0x28, actor->pos_x, actor->pos_z);
        }
    }

    if (grid_step == BH_JAVA_GRID_STEP_10) {
        actor->flags &= ~BH_JAVA_FLAG_BIT_C000;
        actor->status_flags |= BH_JAVA_STATUS_GROUNDED;
        actor->cooldown = (s16)((Core_Routine_037() >> 11) + 0x20);
        actor->burst_step = BH_JAVA_ACTOR_NONE;
    }
}

void Java_Task_059(u8 actor_idx) {
    EraJavaUpdateBhJavaActor *actor = &BhJava_GetActors()[actor_idx];
    BhJavaPartNode *parts = BhJava_GetParts();
    const EraJavaUpdateBhJavaActorType *actor_types = BhJava_GetActorTypes();
    const EraJavaUpdateBhJavaVehicleType *vehicle_types = BhJava_GetVehicleTypes();
    const EraJavaUpdateBhJavaPlayerView *player = BhJava_GetActivePlayer();
    void *keyframes_raw = &gJavaData_0012;
    BhJavaKeyframe *keyframes = keyframes_raw;
    s16 part_0_idx = (s16)parts[actor->root_part_idx].child_idx;
    BhJavaPartNode *part_0 = &parts[part_0_idx];
    s16 part_1_idx = (s16)part_0->sibling_idx;
    s32 active;

    CameraAnd_037(actor_idx, part_1_idx, 0x2000);
    active = Java_Task_045(actor_idx, 0x14, 0x180);

    if ((actor->flags & BH_JAVA_FLAG_AIRBORNE) != 0U) {
        s16 min_dist = (s16)(vehicle_types[player->type_id].hit_radius + 0x23);

        if ((active != 0) && ((actor->status_flags & BH_JAVA_STATUS_GROUNDED) == 0U)) {
            actor->speed = actor_types[actor->type_id].move_speed;
        }
        if (((actor->flags & BH_JAVA_FLAG_BIT_8000) != 0U) &&
            (actor->burst_step == BH_JAVA_GRID_STEP_10)) {
            CameraAnd_050(actor_idx, 0x3E8, 0x3E8);
        } else {
            CameraAnd_050(actor_idx, min_dist, (s16)(min_dist + 0x14));
        }

        if ((actor->flags & BH_JAVA_FLAG_BIT_1000) != 0U) {
            u8 phase = actor->anim_phase;

            if (phase < 3U) {
                if (part_0->anim_active == 0) {
                    if (phase < 2U) {
                        WorldGrid_072((u8)part_0_idx, &keyframes[phase]);
                        phase = actor->anim_phase;
                    }
                    actor->anim_phase = (u8)(phase + 1U);
                }
                WorldGrid_074(part_0_idx);
            }
        }
    } else {
        part_0->rot_y = 0U;
    }

    if ((BhJava_CalcPlayerChebyshevDist(actor) < BH_JAVA_MELEE_RANGE) &&
        ((actor->flags & BH_JAVA_FLAG_BIT_C000) == 0U)) {
        if (CameraAnd_014(actor_idx, 0x800U) != 0) {
            actor->burst_step = 0U;
            actor->flags |= BH_JAVA_FLAG_BIT_8000;
        }
    }

    if ((actor->flags & BH_JAVA_FLAG_BIT_8000) != 0U) {
        Java_Task_058(actor_idx, (s16)parts[part_1_idx].sibling_idx);
    }
}
