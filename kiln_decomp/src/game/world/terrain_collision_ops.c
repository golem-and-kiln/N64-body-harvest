/* Actor spawning from buildings, tile-center stepping, vehicle corner projection, and per-phase AI state updates. */
#include "game_api.h"
#include "world/terrain_collision_ops.h"

STATIC_ASSERT(sizeof(BhTerrainOpsActor) == 0x50, "BhTerrainOpsActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhTerrainOpsBuilding) == 0x18, "BhTerrainOpsBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhTerrainOpsVehicleType) == 0x70, "BhTerrainOpsVehicleType must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhTerrainOpsEntityView, type_id) == 0x1A, "BhTerrainOpsEntityView.type_id must be at 0x1A");
STATIC_ASSERT(sizeof(BhTerrainOpsEraZoneEntry) == 0x10, "BhTerrainOpsEraZoneEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhTerrainOpsEraZoneTable) == 0x200, "BhTerrainOpsEraZoneTable must be 0x200 bytes");

/* Converts a 32-bit guest virtual address into a host pointer without casts. */
static void *BhTerrainOps_AddrToPtr(u32 addr) {
    BhTerrainOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static BhTerrainOpsActor *BhTerrainOps_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x18-byte building/spawner table at gBhState_0015. */
static BhTerrainOpsBuilding *BhTerrainOps_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Returns the active player/vehicle record pointed to by gBhState_0019. */
static const BhTerrainOpsEntityView *BhTerrainOps_GetPlayer(void) {
    return BhTerrainOps_AddrToPtr(gBhState_0019);
}

/* Invokes BhWorld_TestBitmaskPair using its real two-argument s32 return ABI. */
static s32 BhTerrainOps_TestBitmaskPair(s32 high_word, s32 bit_index) {
    BhTerrainOpsAddrConv conv = { 0 };

    conv.void_fn = BhWorld_TestBitmaskPair;
    return conv.bitmask_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_141 using its real (player_stats, mode) ABI. */
static void BhTerrainOps_UnmountPlayer(void *player_stats, s32 mode) {
    BhTerrainOpsAddrConv conv = { 0 };

    conv.void_fn = AlienHarvesters_141;
    conv.unmount_fn(player_stats, mode);
}

/* Computes Chebyshev (L-infinity) XZ distance between two world coordinates. */
static s32 BhTerrainOps_ChebyshevDistXZ(s16 ax, s16 az, s16 bx, s16 bz) {
    s32 dx = (s32)ax - (s32)bx;
    s32 dz = (s32)az - (s32)bz;
    s32 abs_dx = ABS(dx);
    s32 abs_dz = ABS(dz);

    return MAX(abs_dx, abs_dz);
}

/* Assigns the next round-robin slot from gBhState_0435 and configures phase flags. */
static void BhTerrainOps_AssignSlotPhase(BhTerrainOpsActor *actor, u32 set_flags, s32 target_slot) {
    s32 slot = gBhState_0435;

    if (slot == BH_TERRAIN_OPS_SLOT_POOL_SIZE) {
        gBhState_0435 = 0;
        slot = 0;
    }
    actor->flags = (actor->flags & ~BH_TERRAIN_OPS_FLAG_CLEAR_1E0) | set_flags;
    actor->state_48 = BH_TERRAIN_OPS_STATE_48_ACTIVE;
    actor->slot_27 = (s8)slot;
    actor->target_slot_38 = (s16)target_slot;
    gBhState_0435 = slot + 1;
}

void TerrainCollision_025(u8 p0, s32 p1, void *p2) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    const BhTerrainOpsBuilding *buildings = BhTerrainOps_GetBuildings();
    const BhTerrainOpsBuilding *spawner = &buildings[p0];
    s32 active_count = (s32)gArenaWork_0070;
    s32 idx;

    (void)p1;
    (void)p2;

    if (active_count > 0) {
        const u8 *active_indices = &gArenaWork_0069;

        for (idx = 0; idx < active_count; idx++) {
            BhTerrainOpsActor *actor = &actors[active_indices[idx]];
            u32 flags = actor->flags;

            if (((flags & BH_TERRAIN_OPS_FLAG_BIT7) == 0U) &&
                (actor->phase_24 == BH_TERRAIN_OPS_PHASE_NONE)) {
                s32 dist = BhTerrainOps_ChebyshevDistXZ(
                    spawner->pos_x, spawner->pos_z, actor->pos_x, actor->pos_z
                );

                if (dist < BH_TERRAIN_OPS_PROXIMITY_RANGE) {
                    actor->flags = (flags | BH_TERRAIN_OPS_FLAG_BIT12) & ~BH_TERRAIN_OPS_FLAG_CLEAR_1A0;
                }
            }
        }
    }

    VehiclePhysics_152(p0, BH_TERRAIN_OPS_PROXIMITY_RANGE);
}

void TerrainCollision_026(u8 p0) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    BhTerrainOpsActor *actor = &actors[p0];
    s16 pos_x = actor->pos_x;
    s16 pos_z = actor->pos_z;
    s16 sub_x = (s16)((pos_x & BH_TERRAIN_OPS_TILE_MASK) - BH_TERRAIN_OPS_TILE_HALF);
    s16 sub_z = (s16)((pos_z & BH_TERRAIN_OPS_TILE_MASK) - BH_TERRAIN_OPS_TILE_HALF);
    s16 center_x;
    s16 center_z;

    actor->target_slot_38 = (s16)BH_TERRAIN_OPS_SLOT_NONE;
    actor->flags = (actor->flags | BH_TERRAIN_OPS_FLAG_BIT8) & ~BH_TERRAIN_OPS_FLAG_BIT12;
    actor->state_48 = 0;

    if (sub_z < sub_x) {
        if (-sub_z < sub_x) {
            pos_x = (s16)(pos_x + BH_TERRAIN_OPS_TILE_SIZE);
        } else {
            pos_z = (s16)(pos_z - BH_TERRAIN_OPS_TILE_SIZE);
        }
    } else if (-sub_z < sub_x) {
        pos_z = (s16)(pos_z + BH_TERRAIN_OPS_TILE_SIZE);
    } else {
        pos_x = (s16)(pos_x - BH_TERRAIN_OPS_TILE_SIZE);
    }

    center_x = (s16)(((pos_x >> BH_TERRAIN_OPS_TILE_SHIFT) << BH_TERRAIN_OPS_TILE_SHIFT) +
                     BH_TERRAIN_OPS_TILE_HALF);
    center_z = (s16)(((pos_z >> BH_TERRAIN_OPS_TILE_SHIFT) << BH_TERRAIN_OPS_TILE_SHIFT) +
                     BH_TERRAIN_OPS_TILE_HALF);
    actor->target_x = center_x;
    actor->target_z = center_z;
    actor->target_y = (s16)(PlayerControl_012(center_x, center_z) >> BH_TERRAIN_OPS_TILE_SHIFT);

    if ((actor->flags & BH_TERRAIN_OPS_FLAG_PART_ACTIVE) != 0U) {
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_NORMAL;
    }
}

u8 TerrainCollision_027(u8 p0) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    BhTerrainOpsBuilding *buildings = BhTerrainOps_GetBuildings();
    BhTerrainOpsBuilding *spawner = &buildings[p0];
    s16 spawn_x;
    s16 spawn_y;
    s16 spawn_z;
    u8 actor_idx;

    if ((spawner->spawn_count == 0U) ||
        ((gBhState_0004 == BH_TERRAIN_OPS_SKIP_ERA_3) && (p0 == BH_TERRAIN_OPS_SKIP_BUILDING_3E))) {
        return BH_TERRAIN_OPS_SLOT_NONE;
    }

    (void)VehiclePhysics_149((s16)p0, &spawn_x, &spawn_y, &spawn_z);
    actor_idx = WorldGrid_016(BH_TERRAIN_OPS_SPAWN_ALLOC_KIND);
    if (actor_idx != BH_TERRAIN_OPS_SLOT_NONE) {
        BhTerrainOpsActor *actor = &actors[actor_idx];

        spawner->spawn_count = (u8)(spawner->spawn_count - 1U);
        actor->flags |= BH_TERRAIN_OPS_FLAG_BIT13;
        actor->pos_x = spawn_x;
        actor->pos_z = spawn_z;
        actor->pos_y = spawn_y;
        actor->spawner_idx_46 = p0;
        actor->terrain_type_1B = (u8)TerrainCollision_106(spawn_x, spawn_z);
        VehiclePhysics_163(actor_idx, spawner->zone_11);
        TerrainCollision_026(actor_idx);

        if ((gBhState_0004 == BH_TERRAIN_OPS_QUEST_ERA_4) &&
            (gBhState_0051 == 0) &&
            (BhTerrainOps_TestBitmaskPair(0, BH_TERRAIN_OPS_BITMASK_KEY_B) == 0) &&
            (BhTerrainOps_TestBitmaskPair(0, BH_TERRAIN_OPS_BITMASK_KEY_C) == 0)) {
            TerrainCollision_031(actor_idx, BH_TERRAIN_OPS_PHASE_TRACK_PLAYER, 0, 0U);
        }
    }

    return actor_idx;
}

u8 TerrainCollision_028(u8 p0) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    BhTerrainOpsBuilding *buildings = BhTerrainOps_GetBuildings();
    s16 spawn_x;
    s16 spawn_y;
    s16 spawn_z;
    u8 actor_idx;

    (void)VehiclePhysics_149((s16)p0, &spawn_x, &spawn_y, &spawn_z);
    actor_idx = WorldGrid_016(BH_TERRAIN_OPS_SPAWN_ALLOC_KIND);
    if (actor_idx != BH_TERRAIN_OPS_SLOT_NONE) {
        BhTerrainOpsActor *actor = &actors[actor_idx];
        BhTerrainOpsBuilding *spawner = &buildings[p0];

        spawner->spawn_count = (u8)(spawner->spawn_count - 1U);
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_DOOR;
        actor->flags |= BH_TERRAIN_OPS_FLAG_BIT12;
        actor->spawner_idx_46 = p0;
        actor->pos_x = spawn_x;
        actor->pos_z = spawn_z;
        actor->pos_y = spawn_y;
        actor->terrain_type_1B = (u8)TerrainCollision_106(spawn_x, spawn_z);
        VehiclePhysics_163(actor_idx, spawner->zone_11);

        if (spawner->target_0E != BH_TERRAIN_OPS_SLOT_NONE) {
            actor->target_slot_38 = (s16)spawner->target_0E;
            actor->flags |= BH_TERRAIN_OPS_FLAG_BIT7;
        }

        if ((gBhState_0004 == BH_TERRAIN_OPS_SKIP_ERA_3) && (p0 == BH_TERRAIN_OPS_SKIP_BUILDING_3E)) {
            gBhState_0006 = (s16)(gBhState_0006 + 1);
            TerrainCollision_031(actor_idx, BH_TERRAIN_OPS_PHASE_DOOR_APPROACH, 0, 0U);
        }

        if ((gBhState_0004 == BH_TERRAIN_OPS_QUEST_ERA_4) &&
            (BhTerrainOps_TestBitmaskPair(0, BH_TERRAIN_OPS_BITMASK_KEY_B) == 0) &&
            (BhTerrainOps_TestBitmaskPair(0, BH_TERRAIN_OPS_BITMASK_KEY_C) == 0)) {
            TerrainCollision_031(actor_idx, BH_TERRAIN_OPS_PHASE_TRACK_PLAYER, 0, 0U);
        }
    }

    return actor_idx;
}

u8 TerrainCollision_029(u8 p0, s32 p1, s32 p2) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    const BhTerrainOpsBuilding *buildings = BhTerrainOps_GetBuildings();
    u8 actor_idx = WorldGrid_016(BH_TERRAIN_OPS_SPAWN_ALLOC_KIND);

    if (actor_idx != BH_TERRAIN_OPS_SLOT_NONE) {
        BhTerrainOpsActor *actor = &actors[actor_idx];
        s16 pos_x = (s16)p0;
        s16 pos_z = (s16)p1;
        s8 zone_idx;

        actor->pos_x = pos_x;
        actor->pos_z = pos_z;
        actor->prev_x_2E = pos_x;
        actor->prev_z_32 = pos_z;
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_NORMAL;
        actor->flags |= BH_TERRAIN_OPS_FLAG_BIT12;
        actor->terrain_type_1B = (u8)TerrainCollision_106(pos_x, pos_z);

        zone_idx = buildings[p2].zone_11;
        if (zone_idx != BH_TERRAIN_OPS_ZONE_NONE) {
            void *zones_raw = &gGameData_0364;
            BhTerrainOpsEraZoneTable *zone_tables = zones_raw;

            zone_tables[gBhState_0004 - 1].entries[(u8)zone_idx].active_count_0A =
                (s16)(zone_tables[gBhState_0004 - 1].entries[(u8)zone_idx].active_count_0A + 1);
        } else {
            gArenaWork_0680 += 1;
        }

        VehiclePhysics_163(actor_idx, zone_idx);
        actor->target_slot_38 = (s16)p2;
        VehiclePhysics_148(actor->target_slot_38, &actor->target_x, &actor->target_y, &actor->target_z);
        actor->flags |= BH_TERRAIN_OPS_FLAG_BIT8;
    }

    return actor_idx;
}

void TerrainCollision_030(void *p0, s32 *p1, s32 *p2) {
    const BhTerrainOpsEntityView *entity = p0;
    void *types_raw = &gArenaWork_0017;
    const BhTerrainOpsVehicleType *vehicle_types = types_raw;
    const BhTerrainOpsVehicleType *vtype = &vehicle_types[entity->type_id];
    s16 half_w = (s16)((vtype->width_34 >> 1) + BH_TERRAIN_OPS_BOX_MARGIN);
    s16 half_l = (s16)((vtype->length_36 >> 1) + BH_TERRAIN_OPS_BOX_MARGIN);
    u16 angle = (u16)(((s32)entity->yaw + BH_TERRAIN_OPS_QUARTER_TURN) & BH_TERRAIN_OPS_ANGLE_MASK);
    f64 half_w_f = (f64)half_w;
    f64 half_l_f = (f64)half_l;
    s16 cos_val = coss(angle);
    s16 sin_val = sins(angle);

    *p1 = (s32)(((f64)entity->pos_x +
                 (((f64)(f32)cos_val / BH_TERRAIN_OPS_TRIG_SCALE) * half_l_f)) -
                (((f64)(f32)sin_val / BH_TERRAIN_OPS_TRIG_SCALE) * half_w_f));

    sin_val = sins(angle);
    cos_val = coss(angle);
    *p2 = (s32)((((f64)(f32)cos_val / BH_TERRAIN_OPS_TRIG_SCALE) * half_w_f) +
                ((f64)entity->pos_z +
                 (((f64)(f32)sin_val / BH_TERRAIN_OPS_TRIG_SCALE) * half_l_f)));
}

void TerrainCollision_031(u8 p0, s8 p1, s32 p2, u8 p3) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    BhTerrainOpsActor *actor = &actors[p0];

    actor->state_48 = BH_TERRAIN_OPS_STATE_48_NORMAL;
    actor->arg_3F = p3;
    actor->phase_24 = (u8)p1;

    if ((p1 != BH_TERRAIN_OPS_PHASE_DOOR_APPROACH) &&
        (p1 != BH_TERRAIN_OPS_PHASE_BOARD_11) &&
        (p1 != BH_TERRAIN_OPS_PHASE_IGNORE_C) &&
        (p1 != BH_TERRAIN_OPS_PHASE_PATROL_4)) {
        gArenaWork_0680 += 1;
        VehiclePhysics_163(p0, (s8)BH_TERRAIN_OPS_ZONE_NONE);
    }

    switch ((s32)p1) {
    case BH_TERRAIN_OPS_PHASE_GRID_STEP:
        TerrainCollision_026(p0);
        return;

    case BH_TERRAIN_OPS_PHASE_TRACK_PLAYER:
        actor->flags |= BH_TERRAIN_OPS_FLAG_RANGE_HIT_SET;
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_IDLE;
        return;

    case BH_TERRAIN_OPS_PHASE_SLOT_5:
    case BH_TERRAIN_OPS_PHASE_SLOT_7:
    case BH_TERRAIN_OPS_PHASE_SLOT_9:
    case BH_TERRAIN_OPS_PHASE_SLOT_13:
        BhTerrainOps_AssignSlotPhase(actor, BH_TERRAIN_OPS_FLAG_SLOT_PHASE, p2);
        return;

    case BH_TERRAIN_OPS_PHASE_BOARD_11:
        BhTerrainOps_AssignSlotPhase(actor, BH_TERRAIN_OPS_FLAG_BOARD_11, p2);
        return;

    case BH_TERRAIN_OPS_PHASE_PART_ACTIVE_15:
        if ((actor->flags & BH_TERRAIN_OPS_FLAG_PART_ACTIVE) != 0U) {
            actor->state_48 = BH_TERRAIN_OPS_STATE_48_DOOR;
        }
        return;

    case BH_TERRAIN_OPS_PHASE_WAIT_17:
        actor->target_slot_38 = BH_TERRAIN_OPS_TARGET_WAIT_17;
        actor->flags |= BH_TERRAIN_OPS_FLAG_WAIT_17;
        return;

    case BH_TERRAIN_OPS_PHASE_IDLE_19:
        actor->state_48 = 0;
        return;

    case BH_TERRAIN_OPS_PHASE_DOOR_APPROACH:
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_DOOR;
        return;

    case BH_TERRAIN_OPS_PHASE_FIXED_YAW_25:
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_DOOR;
        actor->flags |= BH_TERRAIN_OPS_FLAG_BIT12;
        actor->yaw = BH_TERRAIN_OPS_FIXED_YAW_POS;
        actor->move_yaw = BH_TERRAIN_OPS_FIXED_YAW_NEG;
        actor->timer_2C = 0;
        return;

    case BH_TERRAIN_OPS_PHASE_DESTRUCT_26:
        actor->slot_3C = (s8)p2;
        actor->flags |= BH_TERRAIN_OPS_FLAG_DESTRUCT_26;
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_ACTIVE;
        DestructiblesAnd_096(actor);
        return;

    case BH_TERRAIN_OPS_PHASE_PERSON_27:
        actor->target_slot_38 = (s16)p2;
        actor->flags |= BH_TERRAIN_OPS_FLAG_PERSON_27;
        actor->state_48 = BH_TERRAIN_OPS_STATE_48_DOOR;
        return;

    default:
        return;
    }
}

u8 TerrainCollision_032(s32 p0, s32 p1, s32 p2, s32 p3, s32 p4) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    u8 actor_idx = WorldGrid_016(BH_TERRAIN_OPS_SPAWN_ALLOC_KIND);

    if (actor_idx != BH_TERRAIN_OPS_SLOT_NONE) {
        BhTerrainOpsActor *actor = &actors[actor_idx];

        actor->pos_x = (s16)p0;
        actor->pos_z = (s16)p1;
        TerrainCollision_031(actor_idx, (s8)p2, p3, (u8)p4);
    }

    return actor_idx;
}

void TerrainCollision_033(u8 p0) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    BhTerrainOpsActor *actor = &actors[p0];

    CameraAnd_048(p0);
    if (actor->phase_24 == BH_TERRAIN_OPS_PHASE_PATROL_4) {
        actor->speed_12 = 0;
    }
}

void TerrainCollision_034(u8 p0) {
    BhTerrainOpsActor *actors = BhTerrainOps_GetActors();
    BhTerrainOpsActor *actor = &actors[p0];
    void *actor_raw = actor;
    s16 *actor_words = actor_raw;
    s32 motion_state = AlienHarvesters_030(actor_words);

    if ((motion_state == 0) && ((actor->flags & BH_TERRAIN_OPS_FLAG_CLEAR_1A0) != 0U)) {
        WorldGrid_057(p0);
    } else if (motion_state == 1) {
        WorldGrid_060(p0, &actor->move_yaw);
    } else if (motion_state == 2) {
        actor->speed_12 = 0;
    }

    switch ((s32)actor->phase_24) {
    case BH_TERRAIN_OPS_PHASE_TRACK_PLAYER: {
        const BhTerrainOpsEntityView *player = BhTerrainOps_GetPlayer();
        s32 dist = BhTerrainOps_ChebyshevDistXZ(
            actor->pos_x, actor->pos_z, player->pos_x, player->pos_z
        );
        s32 cam_vis = CameraAnd_014(p0, BH_TERRAIN_OPS_CAM_RANGE_PARAM);

        if ((dist < BH_TERRAIN_OPS_ENGAGE_DIST_NEAR) && (cam_vis != 0)) {
            actor->flags |= BH_TERRAIN_OPS_FLAG_BIT12;
        } else if ((dist >= BH_TERRAIN_OPS_ENGAGE_DIST_FAR) || (cam_vis == 0)) {
            actor->flags &= ~BH_TERRAIN_OPS_FLAG_BIT12;
        }
        actor->flags |= BH_TERRAIN_OPS_FLAG_RANGE_HIT_SET;
        break;
    }

    case BH_TERRAIN_OPS_PHASE_GRID_STEP:
        if (((actor->flags & BH_TERRAIN_OPS_FLAG_BIT8) != 0U) &&
            (WorldGrid_059(p0, BH_TERRAIN_OPS_GRID_PROBE_RANGE) != 0)) {
            actor->speed_12 = 0;
            actor->flags &= ~BH_TERRAIN_OPS_FLAG_BIT8;
        }
        break;

    case BH_TERRAIN_OPS_PHASE_PATROL_4:
        if ((actor->flags & BH_TERRAIN_OPS_FLAG_BIT21) == 0U) {
            CameraAnd_020(p0);
            if ((CameraAnd_014(p0, BH_TERRAIN_OPS_CAM_RANGE_PARAM) != 0) && (actor->slot_4E != 0)) {
                actor->flags |= BH_TERRAIN_OPS_FLAG_BIT12;
            }
            actor->speed_12 = 0;
            actor->flags |= BH_TERRAIN_OPS_FLAG_RANGE_HIT_SET;
            if ((s32)actor->slot_1C < ((s32)gArenaWork_0825 / 4)) {
                CameraAnd_054(p0);
            }
        }
        break;

    case BH_TERRAIN_OPS_PHASE_STEER_8:
        if ((actor->flags & BH_TERRAIN_OPS_FLAG_BIT21) == 0U) {
            WorldGrid_060(p0, &actor->move_yaw);
            actor->speed_12 = 0;
        }
        break;

    case BH_TERRAIN_OPS_PHASE_SLOT_5:
        if ((actor->flags & BH_TERRAIN_OPS_FLAG_BIT30) == 0U) {
            actor->phase_24 = BH_TERRAIN_OPS_PHASE_COUNTDOWN_6;
            actor->timer_2C = BH_TERRAIN_OPS_COUNTDOWN_INIT;
        }
        break;

    case BH_TERRAIN_OPS_PHASE_COUNTDOWN_6: {
        const BhTerrainOpsEntityView *player;
        void *player_raw;
        s16 *player_words;
        s16 dist_to_player;

        if (((gBhState_0017 & BH_TERRAIN_OPS_TICK_MOD_MASK) == 0U) &&
            ((gBhConst_0001 & (s32)BH_TERRAIN_OPS_TICK_MOD_MASK) != 0)) {
            (void)HudAnd_033(
                actor->pos_x,
                (s16)(actor->pos_y + BH_TERRAIN_OPS_PARTICLE_Y_OFF),
                actor->pos_z,
                0,
                BH_TERRAIN_OPS_PARTICLE_VEL_Y,
                0,
                BH_TERRAIN_OPS_PARTICLE_KIND,
                BH_TERRAIN_OPS_PARTICLE_PARAM_7,
                BH_TERRAIN_OPS_PARTICLE_SCALE,
                BH_TERRAIN_OPS_COLOR_MAX,
                0U,
                BH_TERRAIN_OPS_COLOR_MAX,
                0U,
                BH_TERRAIN_OPS_COLOR_MAX
            );
        }

        if (actor->timer_2C != 0) {
            actor->timer_2C = (s16)(actor->timer_2C - 1);
        }
        actor->flags &= ~BH_TERRAIN_OPS_FLAG_BIT12;

        if (actor->timer_2C == BH_TERRAIN_OPS_COMMS_TICK_EARLY) {
            Comms_Routine_027(BH_TERRAIN_OPS_COMMS_PROMPT_EARLY);
        }

        player = BhTerrainOps_GetPlayer();
        if (actor->timer_2C == BH_TERRAIN_OPS_UNMOUNT_TICK) {
            if (player->type_id != 0U) {
                BhTerrainOps_UnmountPlayer(BhTerrainOps_AddrToPtr(gBhState_0214), 0);
            }
            gArenaWork_0522 = BH_TERRAIN_OPS_ARENA_STATE_2;
        }

        player_raw = BhTerrainOps_AddrToPtr(gBhState_0019);
        player_words = player_raw;
        dist_to_player = CameraAnd_012(actor_words, player_words);

        if ((actor->timer_2C < BH_TERRAIN_OPS_COMMS_TICK_NEAR) &&
            ((BhTerrainOps_AddrToPtr(gArenaWork_0548) == actor_raw) ||
             (dist_to_player < BH_TERRAIN_OPS_PLAYER_NEAR_DIST)) &&
            (gGameData_0158 == 0U)) {
            Comms_Routine_027(BH_TERRAIN_OPS_COMMS_PROMPT_NEAR);
            gGameData_0158 = 1U;
        }

        if (((actor->flags_47 & BH_TERRAIN_OPS_FLAG47_BIT3) != 0U) || (actor->timer_2C == 0)) {
            actor->slot_26 = (actor->timer_2C == 0) ? 1U : 0U;
            CameraAnd_064(actor_words);
        }
        break;
    }

    default:
        break;
    }

    if (actor->timer_1E != 0) {
        actor->timer_1E = (s16)(actor->timer_1E - 1);
    }
}

void TerrainCollision_035(s32 p0) {
    CameraAnd_048((u8)(p0 & BH_TERRAIN_OPS_TILE_MASK));
}

void TerrainCollision_036(s32 p0) {
    CameraAnd_048((u8)(p0 & BH_TERRAIN_OPS_TILE_MASK));
}
