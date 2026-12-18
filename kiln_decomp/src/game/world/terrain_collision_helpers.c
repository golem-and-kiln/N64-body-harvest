/* Actor terrain navigation, wander target selection, patrol bounds clamping, vehicle dodge, and combat target tracking. */
#include "game_api.h"
#include "world/terrain_collision_helpers.h"

STATIC_ASSERT(sizeof(BhThActor) == 0x50, "BhThActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhThVehicle) == 0x5C, "BhThVehicle must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhThVehicleHpEntry) == 0x5C, "BhThVehicleHpEntry must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhThBuilding) == 0x18, "BhThBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhThPlayerCamView) == 0x38, "BhThPlayerCamView must be 0x38 bytes");
STATIC_ASSERT(sizeof(BhThGridOffset) == 0x04, "BhThGridOffset must be 0x04 bytes");
STATIC_ASSERT(sizeof(BhThZoneBounds) == 0x10, "BhThZoneBounds must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhThSpeciesSight) == 0x68, "BhThSpeciesSight must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhThVehicleBoxHalf) == 0x70, "BhThVehicleBoxHalf must be 0x70 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhTh_AddrToPtr(u32 addr) {
    BhThAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static BhThActor *BhTh_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the active player/vehicle struct pointed to by gBhState_0019. */
static const BhThVehicle *BhTh_GetPlayer(void) {
    return BhTh_AddrToPtr(gBhState_0019);
}

/* Returns the absolute value of a signed 32-bit integer. */
static s32 BhTh_AbsS32(s32 value) {
    return (value < 0) ? -value : value;
}

/* Returns the absolute value of a single-precision float. */
static f32 BhTh_AbsF32(f32 value) {
    return (-value < value) ? value : -value;
}

/* Clears target flags if the actor is out of range of its assigned building target. */
static void BhTh_CheckBuildingTargetExit(BhThActor *actor, u8 actor_idx) {
    if (VehiclePhysics_150((u8)actor->target_slot_38, (s32)actor_idx) == 0) {
        actor->flags &= ~BH_TH_FLAG_ROUTE_MASK;
    }
}

s32 TerrainCollision_013(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    u8 idx = (u8)(actor_idx & 0xFF);
    BhThActor *actor = &actors[idx];

    if ((actor->flags & BH_TH_FLAG_PART_ACTIVE) != 0U) {
        switch (actor->phase_24) {
        case BH_TH_PHASE_SPURT_A:
            TerrainCollision_012(idx);
            return 0;
        case BH_TH_PHASE_CALL_011_A:
        case BH_TH_PHASE_CALL_011_B:
        case BH_TH_PHASE_SPURT_B:
            TerrainCollision_011(idx);
            return 1;
        case BH_TH_PHASE_CALL_010_A:
        case BH_TH_PHASE_CALL_010_B:
        case BH_TH_PHASE_CALL_010_C:
        case BH_TH_PHASE_CALL_010_PART:
            TerrainCollision_010(idx);
            return 0;
        case BH_TH_PHASE_CALL_009_A:
        case BH_TH_PHASE_CALL_009_B:
        case BH_TH_PHASE_CALL_009_C:
        case BH_TH_PHASE_CALL_009_PART:
            TerrainCollision_009(idx);
            return 0;
        case BH_TH_PHASE_CALL_006:
            TerrainCollision_006(idx);
            return 0;
        case BH_TH_PHASE_CALL_005:
            TerrainCollision_005(idx);
            return 0;
        case BH_TH_PHASE_DOOR_APPROACH:
            TerrainCollision_004(idx);
            return 0;
        case BH_TH_PHASE_CALL_003:
            TerrainCollision_003(idx);
            return 0;
        case BH_TH_PHASE_CALL_002:
            TerrainCollision_002(idx);
            return 0;
        default:
            return 0;
        }
    }

    switch (actor->phase_24) {
    case BH_TH_PHASE_IDLE_HOLD_A:
    case BH_TH_PHASE_IDLE_HOLD_B:
        return 1;
    case BH_TH_PHASE_SPURT_A:
        actor->state_48 = BH_TH_STATE_48_STOP;
        return 0;
    case BH_TH_PHASE_CALL_011_A:
    case BH_TH_PHASE_CALL_011_B:
    case BH_TH_PHASE_SPURT_B:
        TerrainCollision_011(idx);
        return 1;
    case BH_TH_PHASE_CALL_010_A:
    case BH_TH_PHASE_CALL_010_B:
    case BH_TH_PHASE_CALL_010_C:
        TerrainCollision_010(idx);
        return 0;
    case BH_TH_PHASE_CALL_009_A:
    case BH_TH_PHASE_CALL_009_B:
    case BH_TH_PHASE_CALL_009_C:
        TerrainCollision_009(idx);
        return 0;
    case BH_TH_PHASE_CALL_006:
        TerrainCollision_006(idx);
        return 0;
    case BH_TH_PHASE_CALL_005:
        TerrainCollision_005(idx);
        return 0;
    case BH_TH_PHASE_DOOR_APPROACH:
        TerrainCollision_004(idx);
        return 0;
    case BH_TH_PHASE_CALL_003:
        TerrainCollision_003(idx);
        return 0;
    case BH_TH_PHASE_CALL_002:
        TerrainCollision_002(idx);
        return 0;
    default:
        return 0;
    }
}

void TerrainCollision_014(u8 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    BhThActor *actor = &actors[actor_idx];
    void *offsets_raw = &gGameData_0157;
    const BhThGridOffset *offsets = offsets_raw;
    s32 base_tile_x = (s32)actor->pos_x >> BH_TH_TILE_SHIFT;
    s32 base_tile_z = (s32)actor->pos_z >> BH_TH_TILE_SHIFT;
    u32 rand_idx = ((u32)(Core_Routine_037() >> BH_TH_OFFSET_RAND_SHIFT)) & 0xFFFFU;
    const BhThGridOffset *offset = &offsets[rand_idx];
    s32 attempts = 0;
    s16 cand_x;
    s16 cand_z;

    do {
        attempts += 1;
        cand_x = (s16)(offset->dx + (base_tile_x << BH_TH_TILE_SHIFT) + BH_TH_TILE_CENTER_BIAS);
        cand_z = (s16)(offset->dz + (base_tile_z << BH_TH_TILE_SHIFT) + BH_TH_TILE_CENTER_BIAS);
        if (TerrainCollision_117((s8)(cand_x >> BH_TH_TILE_SHIFT), (s8)(cand_z >> BH_TH_TILE_SHIFT), BH_TH_TILE_TERRAIN_MASK_1800) == 0) {
            break;
        }
    } while (attempts != BH_TH_OFFSET_MAX_TRIES);

    if (attempts < BH_TH_OFFSET_MAX_TRIES) {
        actor->target_x = cand_x;
        actor->target_z = cand_z;
        actor->target_y = (s16)(PlayerControl_012(cand_x, cand_z) >> BH_TH_TILE_SHIFT);
        actor->flags |= BH_TH_FLAG_TARGET_ACTIVE;
    }
}

void TerrainCollision_015(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    u8 idx = (u8)(actor_idx & 0xFF);
    BhThActor *actor = &actors[idx];
    s8 tile_x;
    s8 tile_z;

    WorldGrid_060(idx, &actor->rot_0E);
    tile_x = (s8)(actor->pos_x >> BH_TH_TILE_SHIFT);
    tile_z = (s8)(actor->pos_z >> BH_TH_TILE_SHIFT);
    if ((WorldGrid_059(idx, BH_TH_GRID_RANGE_10) != 0) ||
        (TerrainCollision_117(tile_x, tile_z, BH_TH_TILE_TERRAIN_MASK_800) != 0)) {
        TerrainCollision_014(idx);
    }
    TerrainCollision_018(idx);
}

void TerrainCollision_016(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    u8 idx = (u8)(actor_idx & 0xFF);
    BhThActor *actor = &actors[idx];
    u8 next_phase;

    if (actor->phase_timer_3A != 0) {
        actor->phase_timer_3A = (s16)(actor->phase_timer_3A - 1);
        return;
    }

    actor->phase_timer_3A = (s16)((Core_Routine_037() >> BH_TH_PHASE_TIMER_SHIFT) + BH_TH_PHASE_TIMER_BASE);
    next_phase = (u8)(actor->anim_phase_26 + 1U);
    actor->anim_phase_26 = (next_phase >= BH_TH_ANIM_PHASE_COUNT) ? 0U : next_phase;
}

void TerrainCollision_017(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    u8 idx = (u8)(actor_idx & 0xFF);
    BhThActor *actor = &actors[idx];
    const BhThActor *target = &actors[actor->target_slot_38];

    actor->state_48 = BH_TH_STATE_48_STOP;
    if ((target->flags & BH_TH_FLAG_TARGET_DEAD) != 0U) {
        actor->flags &= ~BH_TH_FLAG_TARGET_ACTOR;
        actor->state_48 = BH_TH_STATE_48_WALK;
        return;
    }

    if (actor->state_36 == BH_TH_WEAPON_STATE_16) {
        actor->state_1E = 0;
    }
    WeaponsAnd_076(actor);
}

void TerrainCollision_018(u8 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    BhThActor *actor = &actors[actor_idx];
    s8 zone_id = actor->zone_id;

    if (zone_id != BH_TH_ZONE_NONE) {
        void *zones_raw = &gGameData_0364;
        const BhThZoneBounds *zones = zones_raw;
        const BhThZoneBounds *zone = &zones[((gBhState_0004 - 1) * BH_TH_ZONE_ERA_STRIDE) + (s32)zone_id];
        s32 dx = (s32)zone->center_tile_x - ((s32)actor->pos_x >> BH_TH_TILE_SHIFT);
        s32 dz = (s32)zone->center_tile_z - ((s32)actor->pos_z >> BH_TH_TILE_SHIFT);
        s32 abs_dx = BhTh_AbsS32(dx);
        s32 abs_dz = BhTh_AbsS32(dz);
        s32 max_dist = (abs_dz < abs_dx) ? abs_dx : abs_dz;

        if ((s32)zone->radius_tiles < max_dist) {
            actor->flags = (actor->flags | BH_TH_FLAG_ZONE_RETURN) & ~BH_TH_FLAG_CHASE_ACTIVE;
            actor->target_x = (s16)((s32)zone->center_tile_x << BH_TH_TILE_SHIFT);
            actor->target_z = (s16)((s32)zone->center_tile_z << BH_TH_TILE_SHIFT);
            actor->target_y = (s16)((PlayerControl_012(actor->target_x, actor->target_z) >> BH_TH_TILE_SHIFT) + BH_TH_Y_HEIGHT_OFFSET);
            actor->timer_2C = BH_TH_ZONE_TIMER_RESET;
            actor->target_slot_38 = BH_TH_TARGET_SLOT_NONE;
        }
    }
}

s32 TerrainCollision_019(u8 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    BhThActor *actor = &actors[actor_idx];
    s32 nearest_dist_sq = BH_TH_NEAR_DIST_SQ_INIT;
    u8 phase = actor->phase_24;
    u32 flags;

    if ((phase != BH_TH_PHASE_NONE) && (phase != BH_TH_PHASE_DOOR_APPROACH)) {
        return 1;
    }

    flags = actor->flags;
    if ((flags & BH_TH_FLAG_ROUTE_MASK) == 0U) {
        s16 bld_idx = BH_TH_BLD_NONE;
        s32 door_found;

        if (phase != BH_TH_PHASE_DOOR_APPROACH) {
            void *sight_raw = &gArenaWork_0817;
            const BhThSpeciesSight *sight_table = sight_raw;
            s16 detect_range = (s16)((s32)sight_table[actor->species_id].detect_range_00 / BH_TH_DETECT_RANGE_DIV);

            bld_idx = VehiclePhysics_151(actor->pos_x, actor->pos_z, detect_range, 1, BH_TH_DOOR_QUERY_TYPE_FLAG);
        }

        if (bld_idx != BH_TH_BLD_NONE) {
            u8 use_alt = (VehiclePhysics_134(bld_idx) != 0) ? 1U : 0U;

            actor->target_slot_38 = bld_idx;
            door_found = (VehiclePhysics_120((s16)(u8)bld_idx, (s16)use_alt) != NULL) ? 1 : 0;
            VehiclePhysics_148(bld_idx, &actor->target_x, &actor->target_y, &actor->target_z);
        } else {
            actor->target_slot_38 = BH_TH_TARGET_SLOT_NONE;
            door_found = 0;
        }

        if (door_found != 0) {
            actor->state_48 = BH_TH_STATE_48_RUN;
            actor->flags |= BH_TH_FLAG_TARGET_ACTIVE;
            return 0;
        }

        {
            s32 nearest_veh = WorldGrid_080(actor->pos_x, actor->pos_z, &nearest_dist_sq);

            if (nearest_dist_sq < BH_TH_NEAR_DIST_SQ_LIMIT) {
                actor->flags = (actor->flags & ~BH_TH_FLAG_ROUTE_MASK) | BH_TH_FLAG_CHASE_PAIR;
                actor->state_48 = BH_TH_STATE_48_RUN;
                actor->target_slot_38 = (s16)(nearest_veh & 0xFF);
                return 0;
            }
        }

        actor->state_48 = BH_TH_STATE_48_WALK;
        actor->flags &= ~BH_TH_FLAG_ROUTE_MASK;
        actor->rot_0E = (s16)((actor->rot_0E + ((s32)((u32)Core_Routine_037() << BH_TH_ROT_RAND_SHIFT) / BH_TH_ROT_RAND_DIV)) - BH_TH_ROT_JITTER_BIAS_19);
        TerrainCollision_018(actor_idx);
        return 0;
    }

    if (actor->target_slot_38 == BH_TH_TARGET_SLOT_NONE) {
        if (actor->timer_2C != 0) {
            actor->timer_2C = (s16)(actor->timer_2C - 1);
        } else {
            osSyncPrintf("Stop running to target\n");
            actor->flags &= ~BH_TH_FLAG_ZONE_RETURN;
            actor->state_48 = BH_TH_STATE_48_WALK;
            TerrainCollision_014(actor_idx);
        }
    } else if ((flags & BH_TH_FLAG_CHASE_ACTIVE) != 0U) {
        const BhThActor *target = &actors[(u8)actor->target_slot_38];
        s32 dx = target->pos_x - actor->pos_x;
        s32 dz = target->pos_z - actor->pos_z;

        if (((dx * dx) + (dz * dz)) >= BH_TH_TARGET_FAR_DIST_SQ) {
            actor->flags = flags & ~BH_TH_FLAG_CHASE_OR_TARGET;
        }
    }

    return 1;
}

void TerrainCollision_020(u8 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    BhThActor *actor = &actors[actor_idx];
    const BhThVehicle *player = BhTh_GetPlayer();
    s32 should_dodge = 0;

    if ((player->vehicle_type != 0U) && ((player->flags_20 & BH_TH_VEH_FLAG_INACTIVE) == 0U) && (player->state_12 != 0)) {
        void *len_raw = &gArenaWork_0831;
        const BhThVehicleBoxHalf *veh_lengths = len_raw;
        f32 abs_speed = BhTh_AbsF32(player->forward_speed_58);
        s32 half_len = (s32)(veh_lengths[player->vehicle_type].extent_00 >> 1);
        s32 reach = (s32)((abs_speed * BH_TH_DODGE_SPEED_SCALE) + (f32)half_len);
        s32 dx = actor->pos_x - player->pos_x;
        s32 dz = actor->pos_z - player->pos_z;

        if ((BhTh_AbsS32(dx) < reach) && (BhTh_AbsS32(dz) < reach)) {
            s16 cos_yaw = coss(player->yaw);
            s16 sin_yaw = sins(player->yaw);
            f64 cos_norm = (f64)(f32)cos_yaw / BH_TH_FIXED16_SCALE;
            f64 sin_norm = (f64)(f32)sin_yaw / BH_TH_FIXED16_SCALE;
            s32 forward_proj = (s32)((sin_norm * (f64)dz) + ((f64)dx * cos_norm));

            if (((forward_proj < reach) && (player->forward_speed_58 > BH_TH_DODGE_ZERO_SPEED)) ||
                ((-reach < forward_proj) && (player->forward_speed_58 < BH_TH_DODGE_ZERO_SPEED))) {
                void *width_raw = &gArenaWork_0830;
                const BhThVehicleBoxHalf *veh_widths = width_raw;
                s32 lat_proj = (s32)((cos_norm * (f64)dz) + ((f64)(-dx) * sin_norm));
                s32 half_width = (s32)(veh_widths[player->vehicle_type].extent_00 >> 1);

                if (BhTh_AbsS32(lat_proj) < half_width) {
                    should_dodge = 1;
                }
            }
        }
    }

    if ((should_dodge != 0) || ((BhTh_AddrToPtr(gArenaWork_0548) == actor) && (SceneAnd_044() != 0))) {
        const BhThPlayerCamView *cam = BhTh_AddrToPtr(gBhState_0214);
        s16 dodge_yaw = (s16)(((s16)player->yaw - cam->yaw_36) + BH_TH_ANGLE_QUARTER_TURN);
        s16 yaw_diff = (s16)(actor->rot_0E - dodge_yaw);
        u16 dodge_angle;
        s16 target_x;
        s16 target_z;

        if (BhTh_AbsS32((s32)yaw_diff) >= BH_TH_ANGLE_DIFF_MAX) {
            dodge_yaw = (s16)((u16)dodge_yaw + BH_TH_ANGLE_HALF_TURN);
        }

        dodge_angle = (u16)dodge_yaw;
        target_x = (s16)(s32)((((f64)(f32)coss(dodge_angle) / BH_TH_FIXED16_SCALE) * BH_TH_DODGE_DIST) + (f64)actor->pos_x);
        target_z = (s16)(s32)((((f64)(f32)sins(dodge_angle) / BH_TH_FIXED16_SCALE) * BH_TH_DODGE_DIST) + (f64)actor->pos_z);
        actor->flags = (actor->flags & ~BH_TH_FLAG_NAV_CLEAR_MASK) | BH_TH_FLAG_ZONE_RETURN;
        actor->target_x = target_x;
        actor->target_z = target_z;
        actor->target_y = (s16)((PlayerControl_012(target_x, target_z) >> BH_TH_TILE_SHIFT) + BH_TH_Y_HEIGHT_OFFSET);
        actor->timer_2C = BH_TH_DODGE_TIMER_50;
        actor->target_slot_38 = BH_TH_TARGET_SLOT_NONE;
        actor->state_48 = BH_TH_STATE_48_RUN;
    }
}

s32 TerrainCollision_021(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    BhThActor *actor = &actors[(u8)(actor_idx & 0xFF)];
    u32 flags = actor->flags;

    if ((flags & BH_TH_FLAG_STUN_OR_WAIT) != 0U) {
        s16 step = ((flags & BH_TH_FLAG_PART_ACTIVE) != 0U) ? BH_TH_TIMER_DECAY_STEP : BH_TH_TIMER_DECAY_FAST;

        actor->speed_12 = BH_TH_STATE_48_STOP;
        actor->timer_2C = (s16)(actor->timer_2C - step);
        if (actor->timer_2C > 0) {
            return 0;
        }
        actor->timer_2C = 0;
        flags &= ~BH_TH_FLAG_STUN_OR_WAIT;
        actor->flags = flags;
    }

    if (((flags & BH_TH_FLAG_PART_ACTIVE) != 0U) && (actor->pos_y < gArenaWork_0009)) {
        actor->state_48 = BH_TH_STATE_48_SWIM;
        return 1;
    }

    if ((actor->speed_12 == BH_TH_SPEED_SWIM) && (gArenaWork_0009 < actor->pos_y)) {
        actor->state_48 = ((flags & BH_TH_FLAG_NAV_ACTIVE) != 0U) ? BH_TH_STATE_48_RUN : BH_TH_STATE_48_WALK;
    }

    return 1;
}

void TerrainCollision_022(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    BhThActor *actor = &actors[(u8)(actor_idx & 0xFF)];
    u32 flags = actor->flags;

    if ((flags & BH_TH_FLAG_TARGET_VEH) != 0U) {
        void *vhp_raw = &gBhState_0202;
        const BhThVehicleHpEntry *veh_hp = vhp_raw;

        if (veh_hp[actor->target_slot_38].hp_00 <= 0) {
            actor->flags = flags & ~BH_TH_FLAG_VEH_PAIR;
            return;
        }
    }

    if (((flags & BH_TH_FLAG_TARGET_ACTOR) != 0U) && (actors[actor->target_slot_38].health_1C <= 0)) {
        actor->flags = flags & ~BH_TH_FLAG_CHASE_PAIR;
        return;
    }

    if (((flags & BH_TH_FLAG_RANGE_DONE) == 0U) &&
        ((flags & BH_TH_FLAG_TARGET_ACTIVE) != 0U) &&
        (actor->target_slot_38 != BH_TH_TARGET_SLOT_NONE)) {
        if (TerrainCollision_117((s8)(actor->target_x >> BH_TH_TILE_SHIFT), (s8)(actor->target_z >> BH_TH_TILE_SHIFT), BH_TH_TILE_TERRAIN_MASK_800) == 0) {
            actor->flags &= ~BH_TH_FLAG_NAV_CLEAR_MASK;
        }
    }
}

void TerrainCollision_023(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    u8 idx = (u8)(actor_idx & 0xFF);
    BhThActor *actor = &actors[idx];
    s32 moved_grid = 0;

    actor->speed_12 = actor->state_48;
    if (((actor->pos_x >> BH_TH_TILE_SHIFT) != (actor->prev_x_2E >> BH_TH_TILE_SHIFT)) ||
        ((actor->pos_z >> BH_TH_TILE_SHIFT) != (actor->prev_z_32 >> BH_TH_TILE_SHIFT))) {
        moved_grid = 1;
    }

    if (actor->phase_24 != BH_TH_PHASE_NONE) {
        if (TerrainCollision_013((s32)idx) != 0) {
            return;
        }
    } else if ((actor->flags & BH_TH_FLAG_NAV_ACTIVE) == 0U) {
        if ((actor->flags & BH_TH_FLAG_SPAWN_BLD) != 0U) {
            if (VehiclePhysics_127(actor->spawn_bld_idx_46) == 0) {
                void *blds_raw = &gBhState_0015;
                BhThBuilding *buildings = blds_raw;
                u8 bld_idx = actor->spawn_bld_idx_46;

                actor->target_slot_38 = (s16)bld_idx;
                VehiclePhysics_150(bld_idx, (s32)idx);
                buildings[bld_idx].flags_08 |= BH_TH_BLD_FLAG_BIT27;
            }
        }
        actor->speed_12 = BH_TH_STATE_48_STOP;
        if (moved_grid != 0) {
            TerrainCollision_018(idx);
        }
        return;
    }

    if (TerrainCollision_021((s32)idx) != 0) {
        if (((actor->flags & BH_TH_FLAG_TARGET_ACTIVE) != 0U) &&
            (WorldGrid_059(idx, BH_TH_GRID_RANGE_80) != 0) &&
            ((actor->flags & BH_TH_FLAG_SKIP_BLD_EXIT) == 0U)) {
            BhTh_CheckBuildingTargetExit(actor, idx);
        }
        WorldGrid_060(idx, &actor->rot_0E);
        if ((moved_grid != 0) && (TerrainCollision_019(idx) != 0)) {
            TerrainCollision_022((s32)idx);
        }
    }
}

void TerrainCollision_024(s32 actor_idx) {
    BhThActor *actors = BhTh_GetActors();
    u8 idx = (u8)(actor_idx & 0xFF);
    BhThActor *actor = &actors[idx];

    if ((actor->flags & BH_TH_FLAG_DISABLE_UPDATE) != 0U) {
        return;
    }

    actor->speed_12 = actor->state_48;
    if (TerrainCollision_021((s32)idx) == 0) {
        return;
    }

    actor->rot_0E = (s16)((actor->rot_0E + (Core_Routine_037() >> BH_TH_ROT_JITTER_SHIFT_24)) - BH_TH_ROT_JITTER_BIAS_24);

    if (actor->phase_24 != BH_TH_PHASE_NONE) {
        if (TerrainCollision_013((s32)idx) != 0) {
            return;
        }
    } else if ((actor->flags & BH_TH_FLAG_NAV_ACTIVE) == 0U) {
        TerrainCollision_015((s32)idx);
        TerrainCollision_020(idx);
        if ((actor->flags & BH_TH_FLAG_PROMOTE_NAV) != 0U) {
            actor->flags |= BH_TH_FLAG_NAV_ACTIVE;
        }
        return;
    }

    TerrainCollision_016((s32)idx);
    if (((actor->flags & BH_TH_FLAG_TARGET_ACTIVE) != 0U) &&
        ((actor->flags & BH_TH_FLAG_SKIP_BLD_EXIT) == 0U) &&
        (WorldGrid_059(idx, BH_TH_GRID_RANGE_20) != 0)) {
        BhTh_CheckBuildingTargetExit(actor, idx);
    }
    WorldGrid_060(idx, &actor->rot_0E);
    if (TerrainCollision_019(idx) != 0) {
        TerrainCollision_022((s32)idx);
    }
}
