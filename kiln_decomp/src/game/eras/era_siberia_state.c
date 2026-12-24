/* Siberia era enemy spawn setup, articulated limb attack sequences, and destruction state tasks. */
#include "game_api.h"
#include "eras/era_siberia_state.h"

STATIC_ASSERT(sizeof(BhSiberiaSpawnPoint) == 8, "BhSiberiaSpawnPoint must be 8 bytes");
STATIC_ASSERT(sizeof(EraSiberiaStateBhSiberiaBuildingSlot) == 0x18, "BhSiberiaBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(EraSiberiaStateBhSiberiaActor) == 0x50, "BhSiberiaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSiberiaPart) == 0x10, "BhSiberiaPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhSiberiaActorType) == 0x68, "BhSiberiaActorType must be 0x68 bytes");

/* Returns the 0x50-byte actor table base pointer from gBhState_0007. */
static EraSiberiaStateBhSiberiaActor *BhSiberia_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the 0x10-byte articulated part table base pointer from gArenaWork_0002. */
static BhSiberiaPart *BhSiberia_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the 0x68-byte actor archetype table base pointer from gArenaWork_0010. */
static BhSiberiaActorType *BhSiberia_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the 0x18-byte building slot table base pointer from gBhState_0015. */
static EraSiberiaStateBhSiberiaBuildingSlot *BhSiberia_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Resolves the active player/vehicle record from the guest pointer in gBhState_0019. */
static EraSiberiaStateBhSiberiaPlayerView *BhSiberia_ResolvePlayerView(void) {
    BhSiberiaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook. */
static void BhSiberia_RegisterOverlayTask(BhSiberiaVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhSiberiaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f32 BhSiberia_SinNorm(u16 angle) {
    return (f32)((f64)(f32)sins(angle) / BH_SIBERIA_FIXED16_SCALE);
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f32 BhSiberia_CosNorm(u16 angle) {
    return (f32)((f64)(f32)coss(angle) / BH_SIBERIA_FIXED16_SCALE);
}

/* Applies knockback, particle burst, and damage to the player during a melee strike. */
static void BhSiberia_ApplyPlayerStrike(
    u8 actor_idx,
    const EraSiberiaStateBhSiberiaActor *actor,
    u16 strike_angle,
    s16 damage_scale
) {
    EraSiberiaStateBhSiberiaPlayerView *player = BhSiberia_ResolvePlayerView();

    if (player->vehicle_type != 0) {
        f32 sin_dir = BhSiberia_SinNorm(strike_angle);
        f32 cos_neg = -BhSiberia_CosNorm(strike_angle);

        WaveAnd_062(actor_idx, 0x258);
        HudAnd_011(
            player->pos_x,
            player->pos_y,
            player->pos_z,
            (s8)(s32)(sin_dir * 127.0f),
            -0x50,
            (s8)(s32)(cos_neg * 127.0f),
            0xB4U,
            0xFFU,
            0x28U,
            0x14U,
            0xFFU,
            0xFFU,
            0xC8U
        );
    }

    WeaponsAnd_046(&player->pos_x, damage_scale, actor->pos_x, actor->pos_z);
    VehiclePhysics_035(&player->pos_x, strike_angle, 0, BH_SIBERIA_KNOCKBACK_SPEED);
}

/* Detaches a two-part limb chain from the actor along outer and inner yaw angles. */
static void BhSiberia_DetachPartPair(
    u8 actor_idx,
    const BhSiberiaPart *parts,
    s16 outer_part,
    s16 inner_part,
    s16 base_part_a,
    s16 base_part_b,
    u16 outer_angle,
    u16 inner_angle
) {
    s8 vx_outer = (s8)(s32)((f64)BhSiberia_SinNorm(outer_angle) * 15.0);
    s8 vz_outer = (s8)(s32)((f64)BhSiberia_CosNorm(outer_angle) * -15.0);
    s8 vx_inner = (s8)(s32)((f64)BhSiberia_SinNorm(inner_angle) * 15.0);
    s8 vz_inner = (s8)(s32)((f64)BhSiberia_CosNorm(inner_angle) * -15.0);

    CameraAnd_066(
        actor_idx,
        outer_part,
        (s16)(parts[outer_part].pos_x + parts[base_part_a].pos_x + parts[base_part_b].pos_x),
        (s16)(parts[outer_part].pos_y + parts[base_part_a].pos_y + parts[base_part_b].pos_y),
        (s16)(parts[outer_part].pos_z + parts[base_part_a].pos_z + parts[base_part_b].pos_z),
        vx_outer,
        0xF,
        vz_outer
    );

    CameraAnd_066(
        actor_idx,
        inner_part,
        (s16)(parts[base_part_b].pos_x + parts[base_part_a].pos_x),
        (s16)(parts[base_part_b].pos_y + parts[base_part_a].pos_y),
        (s16)(parts[base_part_b].pos_z + parts[base_part_a].pos_z),
        vx_inner,
        0xF,
        vz_inner
    );
}

/* Emits a smoke/spark particle burst at a computed limb world position in Siberia_Task_047. */
static void BhSiberia_EmitJointBurst(
    EraSiberiaStateBhSiberiaActor *actor,
    s16 local_x,
    s16 local_y,
    s16 local_z,
    u16 yaw_angle
) {
    s32 world_x;
    s32 world_y;
    s32 world_z;
    f32 sin_dir;
    f32 cos_neg;

    WeaponsAnd_070(&actor->pos_x, local_x, local_y, local_z, &world_x, &world_y, &world_z);
    sin_dir = BhSiberia_SinNorm(yaw_angle);
    cos_neg = -BhSiberia_CosNorm(yaw_angle);
    HudAnd_033(
        (s16)world_x,
        (s16)(world_y - 0x28),
        (s16)world_z,
        (s8)(s32)(sin_dir * 128.0f),
        0,
        (s8)(s32)(cos_neg * 128.0f),
        0x28U,
        0xAU,
        3U,
        0x32U,
        (u8)(0xB4 - (Core_Routine_037() % 80)),
        0U,
        0x32U,
        0xFFU
    );
}

void Siberia_Task_036(void) {
    EraSiberiaStateBhSiberiaActor *actors = BhSiberia_GetActors();
    const EraSiberiaStateBhSiberiaBuildingSlot *buildings = BhSiberia_GetBuildings();
    void *spawns_raw = &gSiberiaData_0007;
    const BhSiberiaSpawnPoint *spawns = spawns_raw;
    s32 i;

    gSiberiaData_0051 = 0;
    for (i = 0; i < BH_SIBERIA_SPAWN_GROUP_COUNT; i++) {
        u8 actor_idx = WorldGrid_016(BH_SIBERIA_ACTOR_KIND_09);

        if (actor_idx != BH_SIBERIA_ACTOR_INVALID) {
            EraSiberiaStateBhSiberiaActor *actor = &actors[actor_idx];
            EraSiberiaStateBhSiberiaCollisionEvent event = { 0 };
            void *event_raw = &event;
            s32 *event_words = event_raw;

            gSiberiaData_0051 += 1;
            actor->flags &= ~BH_SIBERIA_FLAG_SPAWN_SUPPRESS;
            actor->pos_x = (s16)spawns[i].pos_x;
            actor->pos_z = (s16)spawns[i].pos_z;
            actor->home_x = buildings[BH_SIBERIA_SPAWN_BUILDING_IDX].pos_x;
            actor->home_z = buildings[BH_SIBERIA_SPAWN_BUILDING_IDX].pos_z;

            event.kind = BH_SIBERIA_EVENT_KIND_03;
            event.actor_index = actor_idx;
            event.callback = Siberia_Task_035;
            (void)TerrainCollision_044(event_words);
        }
    }
}

void Siberia_Task_037(void) {
    EraSiberiaStateBhSiberiaBuildingSlot *buildings = BhSiberia_GetBuildings();

    Audio_SetMusicTrack(BH_SIBERIA_MUSIC_TRACK_0C);
    buildings[BH_SIBERIA_SPAWN_BUILDING_IDX].state_12 = BH_SIBERIA_BLDG_STATE_6E;
    buildings[BH_SIBERIA_SPAWN_BUILDING_IDX].flags_0A = (u16)(
        (buildings[BH_SIBERIA_SPAWN_BUILDING_IDX].flags_0A & BH_SIBERIA_BLDG_FLAG_MASK_F03F) |
        BH_SIBERIA_BLDG_FLAG_SET_0400
    );
    gArenaWork_0020 = 0;
    BhSiberia_RegisterOverlayTask(Siberia_Task_034);
    Siberia_Task_036();
}

s32 Siberia_Task_038(u8 actor_idx, s16 part_idx) {
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const BhSiberiaPart *parts = BhSiberia_GetParts();

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_B) != 0U) {
        s8 child_part = parts[part_idx].child_c;
        s16 part_ids[4];
        s8 step;

        part_ids[0] = part_idx;
        part_ids[1] = (s16)child_part;
        part_ids[2] = (s16)parts[child_part].child_c;
        part_ids[3] = actor->root_part_idx;

        step = WorldGrid_075(actor_idx, 4U, 3, part_ids, &gSiberiaData_0011);
        if (step == BH_SIBERIA_GRID_STEP_2) {
            if (CameraAnd_014(actor_idx, BH_SIBERIA_CAM_QUERY_800) != 0) {
                (void)CameraAnd_046(actor_idx, 1, 0xFU);
            } else {
                CameraAnd_045(actor_idx, 1, 0xFU);
            }
            actor->cooldown = 0xF;
            return 1;
        }
        if (step == BH_SIBERIA_GRID_STEP_3) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_B;
        }
    }

    return 0;
}

void Siberia_Task_039(u8 actor_idx, s16 part_a, s16 part_b, s16 part_c, s16 part_d) {
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    u32 flags = actor->flags;

    if ((flags & BH_SIBERIA_FLAG_MASK_CD) != 0U) {
        s16 part_ids[4];
        u8 step;

        part_ids[0] = part_a;
        part_ids[1] = part_b;
        part_ids[2] = part_c;
        part_ids[3] = part_d;

        if ((flags & BH_SIBERIA_FLAG_ATTACK_D) != 0U) {
            step = (u8)WorldGrid_075(actor_idx, 4U, 4, part_ids, &gSiberiaData_0009);
        } else {
            step = (u8)WorldGrid_075(actor_idx, 4U, 4, part_ids, &gSiberiaData_0008);
        }

        if (step == BH_SIBERIA_GRID_STEP_2) {
            if (CameraAnd_053(actor_idx, 0x3C, 0U) != 0) {
                u16 strike_angle = (u16)((actor->yaw + BH_SIBERIA_ANGLE_QUARTER) & 0xFFFFU);

                BhSiberia_ApplyPlayerStrike(actor_idx, actor, strike_angle, gGameData_0006);
            }
            WaveAnd_062(actor_idx, 0x134);
            WaveAnd_062(actor_idx, 0x131);
        }

        if (step == BH_SIBERIA_GRID_STEP_4) {
            actor->flags &= ~BH_SIBERIA_FLAG_MASK_CD;
        }
    }
}

void Siberia_Task_040(
    u8 actor_idx,
    s16 part_0,
    s16 part_1,
    s16 part_2,
    s16 part_3,
    s16 part_4,
    s16 part_5,
    s16 part_6
) {
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_A) != 0U) {
        s16 part_ids[7];
        u8 step;

        part_ids[0] = part_0;
        part_ids[1] = part_1;
        part_ids[2] = part_2;
        part_ids[3] = part_3;
        part_ids[4] = part_4;
        part_ids[5] = part_5;
        part_ids[6] = part_6;

        step = (u8)WorldGrid_075(actor_idx, 7U, 5, part_ids, &gSiberiaData_0010);
        if ((step == BH_SIBERIA_GRID_STEP_2) || (step == BH_SIBERIA_GRID_STEP_4)) {
            WaveAnd_062(actor_idx, 0x131);
        }
        if (step == BH_SIBERIA_GRID_STEP_5) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_A;
        }
    }
}

void Siberia_Task_041(s32 actor_id) {
    u8 actor_idx = (u8)(actor_id & 0xFF);
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const BhSiberiaPart *parts = BhSiberia_GetParts();
    const EraSiberiaStateBhSiberiaPlayerView *player = BhSiberia_ResolvePlayerView();
    s8 root_child = parts[actor->root_part_idx].child_c;
    s8 left_root = parts[root_child].child_d;
    s8 left_inner = parts[root_child].child_c;
    s8 left_upper = parts[left_root].child_c;
    s8 right_root = parts[left_root].child_d;
    s8 left_tip = parts[left_upper].child_c;
    s8 right_upper = parts[right_root].child_c;
    s8 aux_limb = parts[right_root].child_d;
    s8 right_tip = parts[right_upper].child_c;
    u32 flags;

    if ((actor->flags & (BH_SIBERIA_FLAG_ATTACK_A | BH_SIBERIA_FLAG_ATTACK_C)) == 0U) {
        BuildingsAnd_044((s32)actor_idx, (s16)left_root, 0x7D0U);
        BuildingsAnd_044((s32)actor_idx, (s16)left_tip, 0x7D0U);
    }
    if ((actor->flags & BH_SIBERIA_FLAG_MASK_AD) == 0U) {
        BuildingsAnd_044((s32)actor_idx, (s16)right_root, 0x7D0U);
        BuildingsAnd_044((s32)actor_idx, (s16)right_tip, 0x7D0U);
    }
    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_B) == 0U) {
        BuildingsAnd_044((s32)actor_idx, (s16)aux_limb, 0xFA0U);
    }
    if (actor->speed_12 > 0) {
        BuildingsAnd_044((s32)actor_idx, (s16)root_child, 0x7D0U);
    } else {
        CameraAnd_037(actor_idx, (s16)root_child, BH_SIBERIA_ANGLE_OCTANT_1);
    }

    (void)CameraAnd_052(actor_idx, 0xC8, 0xFA);

    if ((actor->flags & BH_SIBERIA_FLAG_MASK_ALL) == 0U) {
        s32 dx = player->pos_x - actor->pos_x;
        s32 dz = player->pos_z - actor->pos_z;
        s32 dist_sq = (dx * dx) + (dz * dz);
        s32 in_on_foot_range = ((player->flags_20 & BH_SIBERIA_PLAYER_FLAGS_VEHICLE) == 0U) &&
                               (player->vehicle_type == 0) &&
                               (dist_sq < BH_SIBERIA_DIST_SQ_ON_FOOT);
        s32 in_vehicle_range = (player->vehicle_type != 0) &&
                               (dist_sq < BH_SIBERIA_DIST_SQ_VEHICLE);

        if (in_on_foot_range || in_vehicle_range) {
            if (actor->angle_2A < actor->base_yaw) {
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_D;
            } else {
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_C;
            }
            actor->anim_step = 0U;
        } else if (dist_sq >= BH_SIBERIA_DIST_SQ_MIN_ATTACK) {
            if ((Core_Routine_037() & 7) == 0) {
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_A;
                WaveAnd_062(actor_idx, 0x10);
                actor->anim_step = 0U;
            } else if ((CameraAnd_014(actor_idx, BH_SIBERIA_CAM_QUERY_800) != 0) &&
                       (actor->slot_4E != 0) &&
                       (player->pos_y >= gArenaWork_0009) &&
                       (actor->cooldown == 0)) {
                actor->anim_step = 0U;
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_B;
            }
        }
    }

    flags = actor->flags;
    if ((flags & BH_SIBERIA_FLAG_ATTACK_D) != 0U) {
        Siberia_Task_039(actor_idx, (s16)right_root, (s16)right_upper, (s16)right_tip, (s16)left_inner);
    } else if ((flags & BH_SIBERIA_FLAG_ATTACK_C) != 0U) {
        Siberia_Task_039(actor_idx, (s16)left_root, (s16)left_upper, (s16)left_tip, (s16)left_inner);
    }

    (void)Siberia_Task_038(actor_idx, (s16)aux_limb);
    Siberia_Task_040(
        actor_idx,
        (s16)right_root,
        (s16)right_upper,
        (s16)right_tip,
        (s16)left_root,
        (s16)left_upper,
        (s16)left_tip,
        (s16)left_inner
    );

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Siberia_Task_042(s32 actor_id, s16 part_a, s16 part_b) {
    u8 actor_idx = (u8)(actor_id & 0xFF);
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const BhSiberiaPart *parts = BhSiberia_GetParts();

    if (((actor->flags & BH_SIBERIA_FLAG_ATTACK_B) != 0U) && (parts[part_a].yaw_0A == 0U)) {
        s16 part_ids[2];

        part_ids[0] = part_a;
        part_ids[1] = part_b;
        if ((u8)WorldGrid_075(actor_idx, 2U, 2, part_ids, &gSiberiaData_0012) == BH_SIBERIA_GRID_STEP_2) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_B;
        }
    }
}

void Siberia_Task_043(s32 actor_id, s16 part_a, s16 part_b) {
    u8 actor_idx = (u8)(actor_id & 0xFF);
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_C) != 0U) {
        s16 part_ids[2];

        part_ids[0] = part_a;
        part_ids[1] = part_b;
        if ((u8)WorldGrid_075(actor_idx, 2U, 2, part_ids, &gSiberiaData_0013) == BH_SIBERIA_GRID_STEP_2) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_C;
        }
    }
}

void Siberia_Task_044(u8 actor_idx, s16 dist_val, s16 part_0, s16 part_1, s16 part_2, s16 part_3) {
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const BhSiberiaPart *parts = BhSiberia_GetParts();

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_A) != 0U) {
        s16 part_ids[4];
        u8 step;

        part_ids[0] = part_0;
        part_ids[1] = part_1;
        part_ids[2] = part_2;
        part_ids[3] = part_3;

        step = (u8)WorldGrid_075(actor_idx, 4U, 3, part_ids, &gSiberiaData_0014);
        if (CameraAnd_014(actor_idx, BH_SIBERIA_CAM_QUERY_800) != 0) {
            s32 abs_dist = ABS((s32)dist_val);

            if ((abs_dist < BH_SIBERIA_ABS_DIST_MAX) &&
                (abs_dist >= BH_SIBERIA_ABS_DIST_MIN) &&
                (actor->anim_step == 2U) &&
                (parts[part_3].state_0E < 2)) {
                u16 strike_angle = (u16)((actor->yaw - BH_SIBERIA_ANGLE_OCTANT_3) & 0xFFFFU);

                BhSiberia_ApplyPlayerStrike(actor_idx, actor, strike_angle, (s16)(gGameData_0006 * 2));
            }
        }

        if ((actor->anim_step == 2U) && (parts[part_3].state_0E == 1)) {
            WaveAnd_062(actor_idx, 0x134);
        }
        if (step == BH_SIBERIA_GRID_STEP_3) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_A;
        }
    }
}

void Siberia_Task_045(s32 actor_id) {
    u8 actor_idx = (u8)(actor_id & 0xFF);
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaPart *parts = BhSiberia_GetParts();
    const EraSiberiaStateBhSiberiaPlayerView *player = BhSiberia_ResolvePlayerView();
    void *burst_raw = &gSiberiaData_0015;
    u8 *burst_mode = burst_raw;
    s8 part_76 = parts[actor->root_part_idx].child_c;
    s8 part_74 = parts[part_76].child_c;
    s8 part_72 = parts[part_76].child_d;
    s8 part_70 = parts[part_72].child_c;
    s8 part_6E = parts[part_72].child_d;
    s8 part_6C = parts[part_6E].child_c;
    s8 part_68 = parts[part_6E].child_d;
    s8 part_6A = parts[part_6C].child_c;
    s8 part_66 = parts[part_68].child_c;
    s32 dx;
    s32 dz;
    s32 dist_sq;
    u16 cur_yaw_0A;

    if ((Core_Routine_037() % 120) == 0) {
        WaveAnd_062(actor_idx, 0x10);
    }

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_C) == 0U) {
        BuildingsAnd_044((s32)actor_idx, (s16)part_68, 0x7D0U);
    }
    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_A) == 0U) {
        BuildingsAnd_044((s32)actor_idx, (s16)part_6E, 0x7D0U);
        BuildingsAnd_044((s32)actor_idx, (s16)part_6C, 0x7D0U);
    }
    if (actor->speed_12 > 0) {
        BuildingsAnd_044((s32)actor_idx, (s16)part_76, 0x3E8U);
    } else {
        CameraAnd_037(actor_idx, (s16)part_76, BH_SIBERIA_ANGLE_OCTANT_1);
    }

    if (player->vehicle_type == 0) {
        (void)CameraAnd_052(actor_idx, 0xFA, 0x12C);
    } else {
        (void)CameraAnd_052(actor_idx, 0x1F4, 0x320);
    }

    dx = actor->pos_x - actor->home_x;
    dz = actor->pos_z - actor->home_z;
    dist_sq = (dx * dx) + (dz * dz);

    if ((actor->flags & BH_SIBERIA_FLAG_MASK_ABC) == 0U) {
        if ((dist_sq >= BH_SIBERIA_DIST_SQ_HOME_FAR) || ((player->flags_20 & BH_SIBERIA_PLAYER_FLAGS_VEHICLE) != 0U)) {
            if ((CameraAnd_014(actor_idx, BH_SIBERIA_CAM_QUERY_800) != 0) && (actor->cooldown == 0)) {
                (void)CameraAnd_046(actor_idx, 0, 0x3CU);
                actor->cooldown = 0x1E;
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_C;
                actor->anim_step = 0U;
            }
        } else if (dist_sq >= BH_SIBERIA_DIST_SQ_HOME_MID) {
            if ((CameraAnd_014(actor_idx, BH_SIBERIA_CAM_QUERY_808) != 0) && (actor->cooldown == 0)) {
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_B;
                if ((parts[part_72].yaw_0A == 0U) && (CameraAnd_046(actor_idx, 1, 0x50U) != 0)) {
                    actor->cooldown = 3;
                    actor->anim_step = 0U;
                }
            }
        } else if (gBhState_0067 != 0) {
            actor->flags |= BH_SIBERIA_FLAG_ATTACK_A;
            actor->anim_step = 0U;
        }
    }

    cur_yaw_0A = parts[part_72].yaw_0A;
    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_B) != 0U) {
        if (cur_yaw_0A != 0U) {
            u16 next_yaw = (u16)(cur_yaw_0A + 0x0808U);
            s32 threshold = BH_SIBERIA_BURST_PERIOD_BASE - (*burst_mode * BH_SIBERIA_BURST_PERIOD_STEP);

            parts[part_72].yaw_0A = next_yaw;
            if ((s32)next_yaw < threshold) {
                parts[part_72].yaw_0A = 0U;
                actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_B;
                *burst_mode = (u8)(Core_Routine_037() % 3);
            }
        }
    } else {
        s32 decayed_yaw = (s32)(u16)(cur_yaw_0A - 0x0404U);
        s32 floor_yaw = BH_SIBERIA_BURST_PERIOD_BASE - (*burst_mode * BH_SIBERIA_BURST_PERIOD_STEP);

        parts[part_72].yaw_0A = (u16)((decayed_yaw < floor_yaw) ? floor_yaw : decayed_yaw);
    }

    Siberia_Task_042((s32)actor_idx, (s16)part_72, (s16)part_70);
    Siberia_Task_043((s32)actor_idx, (s16)part_68, (s16)part_66);
    Siberia_Task_044((u8)actor_idx, (s16)dist_sq, (s16)part_74, (s16)part_6E, (s16)part_6C, (s16)part_6A);

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Siberia_Task_046(u8 actor_idx) {
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaPart *parts = BhSiberia_GetParts();
    BhSiberiaActorType *types = BhSiberia_GetActorTypes();
    s16 part_ids[11];
    s8 part_0;
    s8 part_1_c;
    s8 part_1_d;
    s8 part_2_c;
    s8 part_2_d;
    s8 part_3_c;
    s8 part_3_d;
    s8 part_4_from_2c;
    s8 part_4_from_3c;
    s8 part_4_from_3d;
    s8 part_5_from_4d;
    s32 world_x;
    s32 world_y;
    s32 world_z;

    if ((actor->flags & BH_SIBERIA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((actor->flags & BH_SIBERIA_FLAG_INITIALIZED) == 0U) {
        actor->anim_step = 0U;
        actor->sub_phase = 0U;
        actor->state_timer = 0x7D00;
        WaveAnd_062(actor_idx, 0x10);
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, types[actor->type_id].debris_id, 0U);
        return;
    }

    part_0 = parts[actor->root_part_idx].child_c;
    part_1_c = parts[part_0].child_c;
    part_1_d = parts[part_0].child_d;
    part_2_c = parts[part_1_d].child_c;
    part_2_d = parts[part_1_d].child_d;
    part_3_c = parts[part_2_d].child_c;
    part_3_d = parts[part_2_d].child_d;
    part_4_from_2c = parts[part_2_c].child_c;
    part_4_from_3c = parts[part_3_c].child_c;
    part_4_from_3d = parts[part_3_d].child_c;
    part_5_from_4d = parts[part_4_from_3d].child_c;

    part_ids[0] = (s16)part_0;
    part_ids[1] = (s16)part_1_c;
    part_ids[2] = (s16)part_1_d;
    part_ids[3] = (s16)part_2_c;
    part_ids[4] = (s16)part_4_from_2c;
    part_ids[5] = (s16)part_2_d;
    part_ids[6] = (s16)part_3_c;
    part_ids[7] = (s16)part_4_from_3c;
    part_ids[8] = (s16)part_3_d;
    part_ids[9] = (s16)part_4_from_3d;
    part_ids[10] = (s16)part_5_from_4d;

    if (actor->state_timer >= 0x3D) {
        s8 grid_step;

        CameraAnd_049(actor_idx, -0xC8);
        grid_step = WorldGrid_075(actor_idx, 0xBU, 6, part_ids, &gSiberiaData_0016);
        switch (grid_step) {
        case BH_SIBERIA_GRID_STEP_2:
            BhSiberia_DetachPartPair(
                actor_idx,
                parts,
                (s16)part_4_from_3c,
                (s16)part_3_c,
                (s16)part_2_d,
                (s16)part_3_c,
                (u16)((actor->yaw + BH_SIBERIA_ANGLE_OCTANT_3) & 0xFFFFU),
                (u16)((actor->yaw + BH_SIBERIA_ANGLE_HALF) & 0xFFFFU)
            );
            break;
        case BH_SIBERIA_GRID_STEP_3:
            BhSiberia_DetachPartPair(
                actor_idx,
                parts,
                (s16)part_4_from_2c,
                (s16)part_2_c,
                (s16)part_1_d,
                (s16)part_2_c,
                (u16)((actor->yaw + BH_SIBERIA_ANGLE_OCTANT_1) & 0xFFFFU),
                (u16)(actor->yaw & 0xFFFFU)
            );
            break;
        case BH_SIBERIA_GRID_STEP_5: {
            u16 launch_angle = (u16)((actor->yaw + BH_SIBERIA_ANGLE_QUARTER) & 0xFFFFU);
            s8 vx;
            s8 vz;

            types[actor->type_id].param_2E = 0x64;
            types[actor->type_id].param_30 = 0x8C;
            WeaponsAnd_070(
                &actor->pos_x,
                parts[part_0].pos_x,
                (s16)(parts[part_0].pos_y - 0xA),
                (s16)(parts[part_0].pos_z + 0x28),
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
            types[actor->type_id].param_2E = 0x55;
            types[actor->type_id].param_30 = 0xD2;
            vx = (s8)(s32)((f64)BhSiberia_SinNorm(launch_angle) * 5.0);
            vz = (s8)(s32)((f64)BhSiberia_CosNorm(launch_angle) * -5.0);
            CameraAnd_066(
                actor_idx,
                (s16)part_0,
                parts[part_0].pos_x,
                parts[part_0].pos_y,
                parts[part_0].pos_z,
                vx,
                5,
                vz
            );
            break;
        }
        case BH_SIBERIA_GRID_STEP_6:
            actor->state_timer = 0x3C;
            break;
        default:
            break;
        }
        return;
    }

    actor->roll_0A = (s16)(actor->roll_0A + 0x4B);
    parts[part_5_from_4d].yaw_0A = (u16)(parts[part_5_from_4d].yaw_0A + 0x78U);
    actor->speed_12 = 0;

    if ((actor->state_timer >= 0xB) && ((actor->state_timer % 6) == 0) && ((gBhConst_0001 & 3) != 0)) {
        u16 burst_angle = (u16)((actor->yaw + BH_SIBERIA_ANGLE_QUARTER) & 0xFFFFU);
        s32 sin_int;
        s32 cos_int;

        WeaponsAnd_070(
            &actor->pos_x,
            parts[part_0].pos_x,
            (s16)(parts[part_0].pos_y - 0x8000),
            parts[part_0].pos_z,
            &world_x,
            &world_y,
            &world_z
        );
        /* Preserves the binary's integer-truncated unit direction shifted by 7. */
        sin_int = (s32)BhSiberia_SinNorm(burst_angle);
        cos_int = (s32)(-BhSiberia_CosNorm(burst_angle));
        HudAnd_033(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            (s8)(sin_int << 7),
            0,
            (s8)(cos_int << 7),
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

void Siberia_Task_047(u8 actor_idx) {
    EraSiberiaStateBhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    const BhSiberiaPart *parts = BhSiberia_GetParts();
    const BhSiberiaActorType *types = BhSiberia_GetActorTypes();
    s16 part_ids[9];
    s8 part_0;
    s8 part_1;
    s8 part_2;
    s8 part_3;
    s8 part_4;
    s8 part_5;
    s8 part_6;
    s8 part_7;
    s8 part_8;
    s16 limb_len;
    f32 off_z;
    f32 off_y;
    s8 grid_step;

    if ((actor->flags & BH_SIBERIA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((actor->flags & BH_SIBERIA_FLAG_INITIALIZED) == 0U) {
        actor->anim_step = 0U;
        actor->sub_phase = 0U;
        actor->state_timer = 0x64;
        CameraAnd_056((s32)actor_idx);
        WaveAnd_062(actor_idx, 0x10);
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, types[actor->type_id].debris_id, 0U);
        return;
    }

    part_0 = parts[actor->root_part_idx].child_c;
    part_1 = parts[part_0].child_c;
    part_4 = parts[part_0].child_d;
    part_5 = parts[part_4].child_c;
    part_6 = parts[part_4].child_d;
    part_7 = parts[part_6].child_c;
    part_2 = parts[part_6].child_d;
    part_8 = parts[part_7].child_c;
    part_3 = parts[part_2].child_c;

    part_ids[0] = (s16)part_0;
    part_ids[1] = (s16)part_1;
    part_ids[2] = (s16)part_2;
    part_ids[3] = (s16)part_3;
    part_ids[4] = (s16)part_4;
    part_ids[5] = (s16)part_5;
    part_ids[6] = (s16)part_6;
    part_ids[7] = (s16)part_7;
    part_ids[8] = (s16)part_8;

    if (actor->anim_step < 4U) {
        actor->roll_0A = (s16)(actor->roll_0A - 0xFA);
    } else {
        s16 next_roll = (s16)(actor->roll_0A + 0x96);

        actor->roll_0A = (next_roll > 0) ? 0 : next_roll;
    }

    limb_len = parts[part_5].pos_z;
    off_z = (f32)((f64)BhSiberia_CosNorm((u16)actor->roll_0A) * (f64)limb_len);
    off_y = sqrtf((f32)(limb_len * limb_len) - (off_z * off_z));

    if (actor->sub_phase == 0U) {
        grid_step = WorldGrid_075(actor_idx, 9U, 6, part_ids, &gSiberiaData_0017);
    } else {
        grid_step = WorldGrid_075(actor_idx, 4U, 6, part_ids, &gSiberiaData_0018);
    }

    switch (grid_step) {
    case BH_SIBERIA_GRID_STEP_0:
        if (actor->sub_phase == 1U) {
            CameraAnd_066(
                actor_idx,
                (s16)part_3,
                (s16)(parts[part_3].pos_x + parts[part_1].pos_x),
                (s16)(parts[part_3].pos_y + parts[part_1].pos_y),
                (s16)(parts[part_3].pos_z + parts[part_1].pos_z),
                0,
                0x14,
                0
            );
        }
        break;
    case BH_SIBERIA_GRID_STEP_3:
        if (actor->sub_phase == 0U) {
            u16 angle_a = (u16)((actor->yaw + BH_SIBERIA_ANGLE_OCTANT_1) & 0xFFFFU);
            u16 angle_b = (u16)((actor->yaw + BH_SIBERIA_ANGLE_OCTANT_3) & 0xFFFFU);
            s8 vx_a = (s8)(s32)((f64)BhSiberia_SinNorm(angle_a) * 15.0);
            s8 vz_a = (s8)(s32)((f64)BhSiberia_CosNorm(angle_a) * -15.0);
            s8 vx_b = (s8)(s32)((f64)BhSiberia_SinNorm(angle_b) * 15.0);
            s8 vz_b = (s8)(s32)((f64)BhSiberia_CosNorm(angle_b) * -15.0);

            CameraAnd_066(
                actor_idx,
                (s16)part_5,
                (s16)(parts[part_5].pos_x + parts[part_5].pos_x),
                (s16)((f32)parts[part_5].pos_y + off_y),
                (s16)((f32)parts[part_5].pos_z + off_z),
                vx_a,
                0xF,
                vz_a
            );
            CameraAnd_066(
                actor_idx,
                (s16)part_8,
                (s16)(parts[part_8].pos_x + parts[part_6].pos_x + parts[part_7].pos_x),
                (s16)((f32)parts[part_8].pos_y + off_y + (f32)parts[part_7].pos_y),
                (s16)((f32)parts[part_8].pos_z + off_z + (f32)parts[part_7].pos_z),
                vx_b,
                0xF,
                vz_b
            );
        }
        break;
    case BH_SIBERIA_GRID_STEP_6:
        actor->anim_step = 0U;
        actor->sub_phase = (u8)(actor->sub_phase + 1U);
        break;
    default:
        break;
    }

    if (((actor->sub_phase != 0U) || (actor->anim_step >= 5U)) &&
        ((gBhState_0017 & BH_SIBERIA_ACTOR_ACTIVE_MASK_03) == 0U)) {
        actor->yaw = actor->base_yaw;
        CameraAnd_057(actor_idx);
        if ((gBhConst_0001 & 3) != 0) {
            BhSiberia_EmitJointBurst(
                actor,
                (s16)(parts[part_5].pos_x + parts[part_5].pos_x),
                (s16)off_y,
                (s16)((f32)parts[part_5].pos_z + off_z),
                (u16)actor->yaw
            );
            BhSiberia_EmitJointBurst(
                actor,
                (s16)(parts[part_7].pos_x + parts[part_6].pos_x),
                (s16)off_y,
                (s16)((f32)parts[part_7].pos_z + off_z),
                (u16)((actor->yaw + BH_SIBERIA_ANGLE_HALF) & 0xFFFFU)
            );
        }
    }

    if (actor->state_timer == 0) {
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, types[actor->type_id].debris_id, 6U);
    }
}
