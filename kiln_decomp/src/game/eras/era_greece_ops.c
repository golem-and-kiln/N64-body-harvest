/* Greece era enemy and boss task routines handling articulated joint attacks, leaping/airborne AI, explosions, and building/terrain checks. */
#include "game_api.h"
#include "eras/era_greece_ops.h"

STATIC_ASSERT(sizeof(EraGreeceOpsBhGreeceGfxCmd) == 8, "BhGreeceGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(EraGreeceOpsBhGreeceActor) == 0x50, "BhGreeceActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhGreecePart) == 0x10, "BhGreecePart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhGreeceAuxWork) == 0x68, "BhGreeceAuxWork must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhGreeceVehicleTypeEntry) == 0x70, "BhGreeceVehicleTypeEntry must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhGreeceTrackEntry) == 0x18, "BhGreeceTrackEntry must be 0x18 bytes");

/* Converts a 32-bit guest virtual address into a void pointer without plain casts. */
static void *BhGreece_AddrToPtr(u32 addr) {
    BhGreeceAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest/segment address without plain casts. */
static u32 BhGreece_PtrToAddr(void *ptr) {
    BhGreeceAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static EraGreeceOpsBhGreeceActor *BhGreece_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static BhGreecePart *BhGreece_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x68-byte auxiliary archetype table at gArenaWork_0010. */
static BhGreeceAuxWork *BhGreece_GetAuxTable(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle/player archetype table at gArenaWork_0018. */
static const BhGreeceVehicleTypeEntry *BhGreece_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0018;

    return raw;
}

/* Returns the base pointer to the 0x18-byte tracking table at gBhState_0016. */
static const BhGreeceTrackEntry *BhGreece_GetTrackEntries(void) {
    void *raw = &gBhState_0016;

    return raw;
}

/* Returns the active player/vehicle record pointed to by gBhState_0019. */
static BhGreecePlayerTarget *BhGreece_GetPlayerTarget(void) {
    return BhGreece_AddrToPtr(gBhState_0019);
}

void Greece_Task_024(void) {
    void *dl_raw = BhGreece_AddrToPtr(gBhState_0023);
    EraGreeceOpsBhGreeceGfxCmd *cmd = dl_raw;

    gBhState_0023 += (u32)sizeof(EraGreeceOpsBhGreeceGfxCmd);
    cmd->w0 = BH_GREECE_GFX_DL_CMD;
    cmd->w1 = BhGreece_PtrToAddr(gRspSegment_0012);
}

void Greece_Task_025(u8 actor_idx) {
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    BhGreecePart *parts = BhGreece_GetParts();
    BhGreeceAuxWork *aux = &BhGreece_GetAuxTable()[actor->aux_idx];
    BhGreecePlayerTarget *player = BhGreece_GetPlayerTarget();
    void *attack_fn_raw = CameraAnd_045;
    BhGreeceAttackStartFn attack_start_fn = attack_fn_raw;

    s16 root_part_idx = actor->root_part_idx;
    BhGreecePart *part_a = &parts[root_part_idx];
    s8 part_b_id = part_a->child_c;
    BhGreecePart *part_b = &parts[part_b_id];
    s8 part_c_id = part_b->child_c;
    s8 part_d_id = parts[part_c_id].child_d;
    s8 part_e_id = parts[part_d_id].child_d;
    Vec3s local_pos;
    BhGreeceVec3i world_pos;
    s32 target_dist;
    s16 charge_limit;

    WorldGrid_060(actor_idx, &actor->base_yaw);
    part_a->angle_06 = (u16)actor->yaw;
    part_b->angle_06 = (u16)(s16)(-actor->yaw);
    CameraAnd_036(actor_idx, (s16)part_b_id);

    local_pos.x = 0x3C;
    local_pos.y = -8;
    local_pos.z = 0x70;
    SceneAnd_080(part_b_id, &local_pos.x, &world_pos.x);

    local_pos.x = (s16)world_pos.x;
    local_pos.y = (s16)world_pos.y;
    local_pos.z = (s16)world_pos.z;
    SceneAnd_080((s8)root_part_idx, &local_pos.x, &world_pos.x);

    aux->slot_20 = (s16)world_pos.x;
    aux->slot_22 = (s16)world_pos.y;
    aux->slot_24 = (s16)world_pos.z;

    target_dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
    charge_limit = (gBhState_0004 == BH_GREECE_ERA_MODE_1) ? 0x3C : 0x1E;

    if ((CameraAnd_014(actor_idx, BH_GREECE_FLAG_BIT_12) != 0) &&
        (target_dist < BH_GREECE_ATTACK_DIST_MAX)) {
        actor->timer_26 = (u8)(actor->timer_26 + 1U);
        if ((charge_limit + 0x28) < (s32)actor->timer_26) {
            actor->cooldown = 0x28;
            actor->flags &= ~BH_GREECE_FLAG_BIT_13;
            actor->timer_26 = 0U;
        }
        if (attack_start_fn(actor_idx, 0, 0x28U) != 0) {
            actor->anim_step = 0U;
            actor->cooldown = 6;
            actor->flags |= BH_GREECE_FLAG_MASK_12_13_15;
        }
    } else {
        actor->timer_26 = 0U;
        actor->cooldown = 0;
    }

    if (actor->flags & BH_GREECE_FLAG_MASK_12_15) {
        s16 joint_pair[2];

        joint_pair[0] = (actor->flags & BH_GREECE_FLAG_BIT_26) ? (s16)part_c_id : (s16)part_d_id;
        joint_pair[1] = (s16)part_e_id;
        if (WorldGrid_075(actor_idx, 2U, 2, joint_pair, &gGreeceData_0003) == BH_GREECE_SEQ_DONE_2) {
            actor->flags &= ~BH_GREECE_FLAG_BIT_15;
        }
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Greece_Task_026(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & BH_GREECE_INDEX_MASK_U8);
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    const BhGreeceAuxWork *aux = &BhGreece_GetAuxTable()[actor->aux_idx];

    if (actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) {
        u16 radius = (u16)aux->slot_0C;

        DestructiblesAnd_035(actor->pos_x, (s16)(actor->pos_y + 0x14), actor->pos_z, radius, 0U);
        actor->slot_24 = PlayerControl_081(actor->pos_x, (s16)(actor->pos_y + 0x64), actor->pos_z, 2);
        actor->age_counter = 0x5A;
        actor->init_flag = 0;
        HudAnd_001(actor->pos_x, actor->pos_y, actor->pos_z,
                   (u16)(aux->slot_0C + 0x32), 0x5AU, 0xF0U, 0x78U, 0U);
    }
}

void Greece_Task_027(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & BH_GREECE_INDEX_MASK_U8);
    EraGreeceOpsBhGreeceActor *actors = BhGreece_GetActors();
    EraGreeceOpsBhGreeceActor *actor = &actors[actor_idx];
    BhGreecePart *parts = BhGreece_GetParts();
    const BhGreeceAuxWork *aux_table = BhGreece_GetAuxTable();

    BhGreecePart *part_1;
    BhGreecePart *part_2;
    BhGreecePart *part_3;
    u8 part_4_idx;

    if (!(actor->flags & BH_GREECE_FLAG_BIT_20)) {
        Greece_Task_026((s32)actor_idx);
        return;
    }

    part_1 = &parts[(u8)parts[(u8)actor->root_part_idx].child_c];
    part_2 = &parts[(u8)part_1->child_c];
    part_3 = &parts[(u8)part_2->child_d];
    part_4_idx = (u8)part_3->child_d;

    if (actor->age_counter < 0x51) {
        BhGreecePart *part_4 = &parts[part_4_idx];
        s32 world_x;
        s32 world_y;
        s32 world_z;
        s16 age = actor->age_counter;

        WeaponsAnd_070(&actor->pos_x,
                       (s16)(part_4->pos_x + part_1->pos_x),
                       (s16)(part_4->pos_y + part_1->pos_y),
                       (s16)(part_4->pos_z + part_1->pos_z),
                       &world_x, &world_y, &world_z);

        if (age >= 0x49) {
            part_4->pos_y = (s16)(part_4->pos_y + 0xA);
            if (actor->slot_24 != BH_GREECE_EFFECT_DISABLED) {
                PlayerControl_079((s16)world_x, (s16)world_y, (s16)world_z, actor->slot_3C, 2U);
            }
        } else if (age == 0x48) {
            u8 spawned_idx;
            EraGreeceOpsBhGreeceActor *spawned;

            part_4->pos_y = (s16)(part_4->pos_y + 0xA);
            spawned_idx = WorldGrid_016(0xDU);
            spawned = &actors[spawned_idx];

            actor->slot_3C = spawned_idx;
            actor->timer_26 = 0U;
            spawned->ready_state = (s16)(world_y + 0xA);
            spawned->slot_1B = actor->slot_1B;
            spawned->slot_2E = (s16)world_x;
            spawned->pos_x = (s16)world_x;
            spawned->slot_32 = (s16)world_z;
            spawned->pos_z = (s16)world_z;
            spawned->slot_30 = spawned->ready_state;
            spawned->pos_y = spawned->ready_state;
            spawned->flags |= BH_GREECE_FLAG_BIT_30;
            spawned->speed_12 = 0x200;
            spawned->yaw = actor->yaw;
            spawned->base_yaw = actor->yaw;
            WorldGrid_025((s32)spawned_idx);
        } else if (actor->timer_26 == 0U) {
            EraGreeceOpsBhGreeceActor *child = &actors[(s8)actor->slot_3C];

            if (child->flags & BH_GREECE_FLAG_ACTIVE_MASK) {
                CameraAnd_065((s16)part_4_idx);
                actor->timer_26 = 1U;
            } else {
                child->ready_state = (s16)(world_y + 0xA);
                part_4->pos_y = (s16)(part_4->pos_y + 0xA);
                if (actor->slot_24 != BH_GREECE_EFFECT_DISABLED) {
                    PlayerControl_079((s16)world_x, (s16)world_y, (s16)world_z, actor->slot_3C, 2U);
                }
            }
        }
    }

    if (part_3->yaw_0A < 0x1000U) {
        part_3->yaw_0A = (u16)(part_3->yaw_0A + 0x400U);
        part_2->yaw_0A = (u16)(part_2->yaw_0A + 0x400U);
    }

    if (actor->age_counter < 0x48) {
        part_1->angle_06 = (u16)(part_1->angle_06 + 0x96U);
        if (((s32)actor->age_counter % ((Core_Routine_037() % 7) + 1)) == 0) {
            u16 rx = (u16)Core_Routine_037();
            u16 ry = (u16)Core_Routine_037();
            u16 rz = (u16)Core_Routine_037();
            s16 px = (s16)(((s32)rx % 100) + actor->pos_x - 0x32);
            s16 py = (s16)(((s32)ry % 100) + actor->pos_y - 0x32);
            s16 pz = (s16)(((s32)rz % 100) + actor->pos_z - 0x32);
            u16 radius = (u16)((Core_Routine_037() % 20) + 0x14);

            DestructiblesAnd_037(px, py, pz, radius, 0U);
        }
    }

    if (actor->age_counter == 1) {
        u16 radius = (u16)(u32)((f64)aux_table[actor->aux_idx].slot_0C * BH_GREECE_DEBRIS_RADIUS_SCALE);

        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, radius, 6U);
    }
}

/* Triggers a jump/launch cycle on an actor and resets its flight timers. */
static s32 BhGreece_TriggerLaunch(EraGreeceOpsBhGreeceActor *actor, s32 age_reset, s32 slot10_reset) {
    actor->flags |= BH_GREECE_FLAG_MASK_12_30;
    actor->anim_step = 0U;
    actor->slot_10 = (s16)slot10_reset;
    actor->age_counter = (s16)age_reset;
    return 1;
}

/* Returns non-zero when an actor enters its submerged/building-interior task branch. */
static s32 BhGreece_IsSubmergedOrInside(const EraGreeceOpsBhGreeceActor *actor, u8 actor_idx) {
    if (actor->flags & BH_GREECE_FLAG_BIT_14) {
        return 0;
    }
    return (BuildingsAnd_024(actor_idx) != 0) ||
           (BuildingsAnd_022(actor_idx, (s32)BH_GREECE_FLAG_BIT_31) != 0);
}

/* Updates surface/building behavior and clears flag bit 8 when its track entry expires. */
static void BhGreece_UpdateSurfaceTrack(EraGreeceOpsBhGreeceActor *actor, u8 actor_idx,
                                        u32 slot_mask, u32 entry_clear_mask) {
    const BhGreeceTrackEntry *entries = BhGreece_GetTrackEntries();
    u32 flags;

    Greece_Task_033(actor_idx);
    flags = actor->flags;
    if ((flags & BH_GREECE_FLAG_BIT_08) &&
        ((gBhState_0017 & slot_mask) == ((u32)actor_idx & slot_mask))) {
        u32 shifted = entries[actor->slot_39].flags >> BH_GREECE_ENTRY_SHIFT;

        if (((shifted & BH_GREECE_ENTRY_MASK_LOW) == 0U) ||
            ((shifted & entry_clear_mask) != 0U)) {
            actor->flags = flags & ~BH_GREECE_FLAG_BIT_08;
        }
    }
}

s32 Greece_Task_028(u8 actor_idx, s32 age_reset, s32 slot10_reset) {
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    void *slope_fn_raw = BuildingsAnd_068;
    BhGreeceSlopeSampleFn sample_slope = slope_fn_raw;
    s32 launched = 0;

    actor->pitch_0A = sample_slope(actor_idx, actor->yaw);
    actor->roll_08 = sample_slope(actor_idx, (s16)(actor->yaw + BH_GREECE_QUARTER_TURN));

    if (((PlayerControl_012(actor->pos_x, actor->pos_z) >> 8) + 0x12C) < actor->pos_y) {
        CameraAnd_064(&actor->pos_x);
    }

    if (actor->flags & BH_GREECE_FLAG_BIT_30) {
        actor->yaw = actor->base_yaw;
        if (gArenaWork_0009 < actor->pos_y) {
            actor->slot_10 = (s16)(actor->slot_10 + 0x30);
        }
        if (actor->slot_47 & BH_GREECE_SLOT47_BIT_2) {
            actor->speed_12 = 0;
        }
        if ((actor->slot_47 & BH_GREECE_SLOT47_BIT_1) &&
            ((actor->slot_3A == 0) || (actor->slot_10 != 0))) {
            launched = BhGreece_TriggerLaunch(actor, age_reset, slot10_reset);
        }
        actor->slot_3A = actor->slot_10;
    } else {
        actor->speed_12 = 0;
        if (actor->age_counter != 0) {
            actor->age_counter = (s16)(actor->age_counter - 1);
        } else {
            launched = BhGreece_TriggerLaunch(actor, age_reset, slot10_reset);
        }
        if (actor->slot_47 & BH_GREECE_SLOT47_BIT_0) {
            actor->age_counter = 0;
        }
    }

    return launched;
}

void Greece_Task_029(u8 actor_idx) {
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    if ((actor->flags & BH_GREECE_FLAG_BIT_13) && (actor->age_counter >= 0xF)) {
        CameraAnd_064(&actor->pos_x);
    }

    if (actor->age_counter == 0xE) {
        BhGreecePlayerTarget *player = BhGreece_GetPlayerTarget();
        const BhGreeceVehicleTypeEntry *vehicle_types = BhGreece_GetVehicleTypes();
        const BhGreeceAuxWork *aux_table = BhGreece_GetAuxTable();
        s32 gap = ((s32)CameraAnd_013(&player->pos_x, &actor->pos_x) -
                   (s32)vehicle_types[player->type_id].hit_radius) -
                  (s32)aux_table[actor->aux_idx].slot_0C;

        if ((CameraAnd_014(actor_idx, BH_GREECE_FLAG_BIT_11) != 0) &&
            (gap < BH_GREECE_LUNGE_GAP_MAX)) {
            actor->flags |= BH_GREECE_FLAG_BIT_13;
        }
    }
}

void Greece_Task_030(u8 actor_idx) {
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];
    BhGreecePart *parts = BhGreece_GetParts();
    const BhGreeceAuxWork *aux_table = BhGreece_GetAuxTable();
    s32 launched = 0;

    if (actor->ready_state != 0) {
        actor->pos_y = actor->ready_state;
        actor->ready_state = 0;
    } else {
        launched = Greece_Task_028(actor_idx, 0x14, 0x180);
    }

    if (actor->slot_47 & BH_GREECE_SLOT47_BIT_3) {
        CameraAnd_064(&actor->pos_x);
    }

    if (actor->flags & BH_GREECE_FLAG_BIT_30) {
        if ((launched != 0) && !(actor->slot_47 & BH_GREECE_SLOT47_BIT_0)) {
            actor->speed_12 = aux_table[actor->aux_idx].slot_40;
        }
        WorldGrid_060(actor_idx, &actor->base_yaw);
        if (actor->flags & BH_GREECE_FLAG_BIT_12) {
            s8 child_c = parts[actor->root_part_idx].child_c;
            s16 joint_pair[2];

            joint_pair[0] = (s16)child_c;
            joint_pair[1] = (s16)parts[child_c].child_d;
            if (WorldGrid_075(actor_idx, 2U, 2, joint_pair, &gGreeceData_0004) == BH_GREECE_SEQ_DONE_2) {
                actor->flags &= ~BH_GREECE_FLAG_BIT_12;
            }
        }
    } else {
        Greece_Task_029(actor_idx);
    }

    if ((actor->flags & BH_GREECE_FLAG_BIT_13) && (gBhState_0017 & 1U)) {
        actor->flags |= BH_GREECE_FLAG_BIT_31;
    }
}

void Greece_Task_031(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & BH_GREECE_INDEX_MASK_U8);
    EraGreeceOpsBhGreeceActor *actors = BhGreece_GetActors();
    EraGreeceOpsBhGreeceActor *actor = &actors[actor_idx];
    const BhGreeceAuxWork *aux_table = BhGreece_GetAuxTable();
    u8 parent_idx = actor->slot_25;
    u8 aux_idx = actor->aux_idx;

    if (!(actor->flags & BH_GREECE_FLAG_BIT_20)) {
        if (parent_idx != BH_GREECE_SLOT_INVALID_U8) {
            EraGreeceOpsBhGreeceActor *parent = &actors[parent_idx];

            if (parent->aux_idx == BH_GREECE_ACTOR_TYPE_26) {
                parent->slot_24 = (u8)(parent->slot_24 - 1U);
            }
        }

        if (actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) {
            WaveAnd_062(actor_idx, 0xD);
            if ((actor->slot_47 & BH_GREECE_SLOT47_BIT_3) ||
                (actor->flags & BH_GREECE_FLAG_BIT_13)) {
                actor->flags |= BH_GREECE_FLAG_BIT_20;
                WeaponsAnd_055(actor->pos_x, actor->pos_y, actor->pos_z, BH_GREECE_SHOCKWAVE_RADIUS);
                DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                                     (u16)(aux_table[aux_idx].slot_0C * 3), 4U);
                actor->age_counter = 1;
                return;
            }

            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                                 (u16)(aux_table[aux_idx].slot_0C * 2), 0U);
            actor->slot_10 = (s16)(actor->slot_10 + (Core_Routine_037() >> 7) + 0x300);
            actor->flags |= BH_GREECE_FLAG_BIT_30;
            actor->home_x = (s16)(0x1000 - (Core_Routine_037() >> 5));
            actor->home_z = (s16)(0x1000 - (Core_Routine_037() >> 5));
            actor->timer_26 = 1U;
            actor->age_counter = 0x50;
            actor->speed_12 = 0x300;
        }
    }

    if ((actor->slot_10 <= 0) && (actor->timer_26 != 0U)) {
        actor->slot_10 = (s16)(actor->slot_10 + (Core_Routine_037() >> 7) + 0x300);
        actor->timer_26 = 0U;
        if (actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) {
            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                                 (u16)(aux_table[aux_idx].slot_0C * 2), 0U);
        }
        actor->slot_24 = PlayerControl_081(actor->pos_x, actor->pos_y, actor->pos_z, 2);
    }

    if ((!(actor->flags & BH_GREECE_FLAG_BIT_30) || (actor->slot_47 & BH_GREECE_SLOT47_BIT_0)) &&
        (actor->age_counter > 0)) {
        if (actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) {
            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                                 (u16)(aux_table[aux_idx].slot_0C * 2), 2U);
        }
        actor->age_counter = 1;
        return;
    }

    actor->roll_08 = (s16)(actor->roll_08 + actor->home_z);
    actor->pitch_0A = (s16)(actor->pitch_0A + actor->home_x);
    if (actor->timer_26 == 0U) {
        PlayerControl_079(actor->pos_x, actor->pos_y, actor->pos_z, actor->slot_24, 2U);
    }
}

void Greece_Task_032(u8 actor_idx) {
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    if (actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) {
        if ((CameraAnd_018((s32)actor_idx) != 0) &&
            (WeaponsAnd_074(&actor->pos_x, 0, 0, 0, 0) != NULL)) {
            WaveAnd_062(actor_idx, 0x65);
            actor->cooldown = 0x1E;
        }
    }
}

void Greece_Task_033(u8 actor_idx) {
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    BuildingsAnd_048((s32)actor_idx);
    if (!(actor->flags & BH_GREECE_FLAG_BIT_14)) {
        BuildingsAnd_049(actor_idx);
    }

    if ((actor->flags & BH_GREECE_FLAG_BIT_08) &&
        (TerrainCollision_117((s8)(actor->pos_x >> 8), (s8)(actor->pos_z >> 8), 0x800U) != 0) &&
        (WeaponsAnd_074(&actor->pos_x, 0, 0, 0, 0) != NULL)) {
        WaveAnd_062(actor_idx, 0x65);
        actor->cooldown = 0x1E;
    }
}

void Greece_Task_034(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & BH_GREECE_INDEX_MASK_U8);
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    if (BhGreece_IsSubmergedOrInside(actor, actor_idx)) {
        Greece_Task_032(actor_idx);
    } else {
        BhGreece_UpdateSurfaceTrack(actor, actor_idx,
                                    BH_GREECE_SLOT_MASK_3C, BH_GREECE_ENTRY_MASK_4);
    }

    WorldGrid_058(actor_idx);
    if (actor->cooldown > 0) {
        actor->cooldown = (s16)(actor->cooldown - 4);
    } else {
        actor->cooldown = 0;
    }
}

void Greece_Task_035(s32 actor_idx_arg) {
    u8 actor_idx = (u8)(actor_idx_arg & BH_GREECE_INDEX_MASK_U8);
    EraGreeceOpsBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    if (BhGreece_IsSubmergedOrInside(actor, actor_idx)) {
        CameraAnd_026((s32)actor_idx, 0x3E8);
        Greece_Task_032(actor_idx);
    } else {
        BhGreece_UpdateSurfaceTrack(actor, actor_idx,
                                    BH_GREECE_SLOT_MASK_3F, BH_GREECE_ENTRY_MASK_10);
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }

    WorldGrid_058(actor_idx);
    SceneAnd_056(actor_idx, 0x100, 0x1000);
    BuildingsAnd_026(actor_idx, (s16)BuildingsAnd_025(actor_idx, 0x190, 2));
    BuildingsAnd_030(actor_idx);
    WaveAnd_062(actor_idx, 7);
}
