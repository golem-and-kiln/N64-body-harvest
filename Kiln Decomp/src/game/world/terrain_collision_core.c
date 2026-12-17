/* Actor terrain-proximity checks, water-floor splash triggers, doorway approaches, and partner attachment updates. */
#include "game_api.h"
#include "world/terrain_collision_core.h"

STATIC_ASSERT(sizeof(BhTerrainActor) == 0x50, "BhTerrainActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhTerrainVehicle) == 0x5C, "BhTerrainVehicle must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhTerrainPartY) == 0x10, "BhTerrainPartY must be 0x10 bytes");

/* Returns the base pointer to the 0x50-byte actor table at gBhState_0007. */
static BhTerrainActor *BhTerrain_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x5C-byte vehicle table at gBhState_0011. */
static const BhTerrainVehicle *BhTerrain_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Converts the 32-bit guest pointer in gBhState_0019 to the active player/vehicle struct without casts. */
static const BhTerrainVehicle *BhTerrain_GetPlayer(void) {
    BhTerrainAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Returns the articulated part Y-offset table at gArenaWork_0225. */
static const BhTerrainPartY *BhTerrain_GetPartYTable(void) {
    void *raw = &gArenaWork_0225;

    return raw;
}

/* Returns the absolute value of a signed 32-bit integer. */
static s32 BhTerrain_AbsS32(s32 value) {
    return (value < 0) ? -value : value;
}

s32 TerrainCollision_001(s32 actor_idx, s32 range) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[(u8)actor_idx];
    const BhTerrainVehicle *player;
    s32 dx;
    s32 dz;
    s32 dist;

    if ((actor->flags & BH_TERRAIN_FLAG_RANGE_DONE) != 0U) {
        return 1;
    }

    player = BhTerrain_GetPlayer();
    dx = player->pos_x - actor->pos_x;
    dz = player->pos_z - actor->pos_z;
    dist = (s32)sqrtf((f32)((dx * dx) + (dz * dz)));
    if (dist < range) {
        actor->flags |= BH_TERRAIN_FLAG_RANGE_HIT_SET;
        return 1;
    }

    return 0;
}

void TerrainCollision_002(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];

    if (gArenaWork_0009 >= actor->pos_y) {
        CameraAnd_064(&actor->pos_x);
        actor->timer_2C = BH_TERRAIN_WATER_TIMER_10;
    }
}

void TerrainCollision_003(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];

    if (WorldGrid_059(actor_idx, BH_TERRAIN_GRID_RANGE_25) != 0) {
        actor->flags = (actor->flags | BH_TERRAIN_FLAG_GRID_HIT) & ~BH_TERRAIN_FLAG_TARGET_ACTIVE;
        actor->phase_24 = BH_TERRAIN_PHASE_GRID_HIT;
    }

    TerrainCollision_002(actor_idx);
}

void TerrainCollision_004(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];

    actor->state_48 = BH_TERRAIN_STATE_48_ACTIVE;
    if (actor->target_slot_38 != BH_TERRAIN_SPECIAL_SLOT_100) {
        const BhTerrainVehicle *vehicles = BhTerrain_GetVehicles();
        const BhTerrainVehicle *veh = &vehicles[BH_TERRAIN_FIXED_VEH_SLOT_13];
        s32 dx = veh->pos_x - actor->pos_x;
        s32 dz = veh->pos_z - actor->pos_z;

        if (((dx * dx) + (dz * dz)) < BH_TERRAIN_DIST_SQ_LIMIT) {
            TerrainCollision_031(actor_idx, BH_TERRAIN_TERRAIN_CALL_ARG1, BH_TERRAIN_TERRAIN_CALL_ARG2, actor->arg_3F);
        }
    }
}

void TerrainCollision_005(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];
    const BhTerrainVehicle *vehicles = BhTerrain_GetVehicles();
    const BhTerrainVehicle *veh = &vehicles[actor->target_slot_38];
    s32 abs_dx = BhTerrain_AbsS32(actor->pos_x - veh->pos_x);
    s32 abs_dz = BhTerrain_AbsS32(actor->pos_z - veh->pos_z);

    if ((abs_dx >= BH_TERRAIN_PROXIMITY_CHEB_MAX) || (abs_dz >= BH_TERRAIN_PROXIMITY_CHEB_MAX)) {
        actor->state_48 = BH_TERRAIN_STATE_48_ACTIVE;
        actor->phase_24 = (u8)(actor->phase_24 - 1U);
    }
}

void TerrainCollision_006(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];
    s16 door_x;
    s16 door_y;
    s16 door_z;
    s32 abs_dx;
    s32 abs_dz;
    s32 chebyshev_dist;

    actor->state_48 = BH_TERRAIN_STATE_48_ACTIVE;
    if (WorldGrid_059(actor_idx, BH_TERRAIN_GRID_RANGE_35) != 0) {
        actor->state_48 = 0;
        actor->state_36 = 0U;
        actor->phase_24 = (u8)(actor->phase_24 + 1U);
        return;
    }

    VehiclePhysics_148(BH_TERRAIN_SPECIAL_SLOT_100, &door_x, &door_y, &door_z);
    abs_dx = BhTerrain_AbsS32(actor->pos_x - door_x);
    abs_dz = BhTerrain_AbsS32(actor->pos_z - door_z);
    chebyshev_dist = (abs_dz < abs_dx) ? abs_dx : abs_dz;

    if (chebyshev_dist < BH_TERRAIN_DOOR_CHEB_MAX) {
        actor->phase_24 = BH_TERRAIN_PHASE_DOOR_APPROACH;
        actor->flags = (actor->flags & ~BH_TERRAIN_FLAG_ROUTE_CLEAR) | BH_TERRAIN_FLAG_TARGET_ACTIVE;
        actor->target_slot_38 = BH_TERRAIN_SPECIAL_SLOT_100;
        actor->target_x = door_x;
        actor->target_y = door_y;
        actor->target_z = door_z;
        actor->state_48 = BH_TERRAIN_STATE_48_DOOR;
    }
}

void TerrainCollision_007(s32 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[(u8)actor_idx];

    actor->rot_0E = (s16)(actor->rot_0E + BH_TERRAIN_ROT_STEP_SLOW);
}

void TerrainCollision_008(s32 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[(u8)actor_idx];

    actor->rot_0E = (s16)(actor->rot_0E + BH_TERRAIN_ROT_STEP_FAST);
}

void TerrainCollision_009(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];
    const BhTerrainVehicle *player = BhTerrain_GetPlayer();
    s32 abs_dx = BhTerrain_AbsS32(actor->pos_x - player->pos_x);
    s32 abs_dz = BhTerrain_AbsS32(actor->pos_z - player->pos_z);

    if ((abs_dx >= BH_TERRAIN_PROXIMITY_CHEB_MAX) ||
        (abs_dz >= BH_TERRAIN_PROXIMITY_CHEB_MAX) ||
        ((actor->phase_24 == BH_TERRAIN_PHASE_NEAR_CHECK) && (player->vehicle_type != 0U))) {
        actor->flags = (actor->flags | BH_TERRAIN_FLAG_PROXIMITY_SET) & ~BH_TERRAIN_FLAG_PROXIMITY_CLR;
        actor->phase_24 = (u8)(actor->phase_24 - 1U);
        actor->state_48 = BH_TERRAIN_STATE_48_ACTIVE;
    }
}

void TerrainCollision_010(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];
    const BhTerrainVehicle *player = BhTerrain_GetPlayer();

    actor->state_48 = BH_TERRAIN_STATE_48_ACTIVE;
    if ((actor->phase_24 == BH_TERRAIN_PHASE_VEHICLE_CHECK) && (player->vehicle_type != 0U)) {
        actor->phase_24 = BH_TERRAIN_PHASE_MOUNTED;
        actor->flags &= ~BH_TERRAIN_FLAG_PHASE_ACTIVE;
        return;
    }

    if (WorldGrid_059(actor_idx, BH_TERRAIN_GRID_RANGE_35) != 0) {
        actor->state_48 = 0;
        actor->phase_24 = (u8)(actor->phase_24 + 1U);
        actor->state_36 = 0U;
        actor->flags &= ~BH_TERRAIN_FLAG_PHASE_ACTIVE;
    }
}

void TerrainCollision_011(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];
    const BhTerrainActor *partner = &actors[actor->partner_idx];

    if (partner->type_id == BH_TERRAIN_TYPE_FLOATER) {
        actor->pos_x = partner->pos_x;
        actor->pos_z = partner->pos_z;

        if ((partner->flags & BH_TERRAIN_FLAG_DOOR_OPEN) != 0U) {
            s32 base_y = (s32)partner->pos_y;
            s32 bld_x;
            s32 bld_y;
            s32 bld_z;

            BuildingsAnd_040(partner->partner_idx, &bld_x, &bld_y, &bld_z);
            actor->pos_y = (s16)((((s32)partner->timer_2C * (bld_y - base_y)) / BH_TERRAIN_INTERP_DIVISOR) + base_y);
            return;
        } else {
            s16 sin_val = sins((u16)(((u32)actor_idx + gBhState_0017) * BH_TERRAIN_BOB_FREQ_MULT));

            actor->pos_y = (s16)(s32)(((((f64)(f32)sin_val / BH_TERRAIN_TRIG_SCALE) * BH_TERRAIN_BOB_AMPLITUDE) +
                                       (f64)partner->pos_y) -
                                      BH_TERRAIN_BOB_AMPLITUDE);
            return;
        }
    }

    if (partner->type_id == BH_TERRAIN_TYPE_BUILDING_PART) {
        s32 bld_x;
        s32 bld_y;
        s32 bld_z;

        BuildingsAnd_040(actor->partner_idx, &bld_x, &bld_y, &bld_z);
        actor->pos_x = (s16)bld_x;
        actor->pos_y = (s16)bld_y;
        actor->pos_z = (s16)bld_z;

        if ((partner->flags & BH_TERRAIN_FLAG_PART_ACTIVE) != 0U) {
            const BhTerrainPartY *part_y = BhTerrain_GetPartYTable();

            actor->pos_y = (s16)(actor->pos_y + part_y[partner->root_part_idx].pos_y);
        }

        actor->timer_2C = (s16)(actor->timer_2C + 1);
        if ((actor->timer_2C % BH_TERRAIN_PARTICLE_TICK_MOD) == 0) {
            if ((actor->phase_24 == BH_TERRAIN_PHASE_SPURT_A) ||
                (actor->phase_24 == BH_TERRAIN_PHASE_SPURT_B)) {
                u16 rand_dx = (u16)Core_Routine_037();
                u16 rand_dz = (u16)Core_Routine_037();
                u16 rand_count = (u16)Core_Routine_037();
                s32 rand_life = Core_Routine_037();

                HudAnd_033(
                    actor->pos_x,
                    actor->pos_y,
                    actor->pos_z,
                    (s8)(((s32)rand_dx % BH_TERRAIN_SPURT_RAND_MOD) - BH_TERRAIN_SPURT_RAND_BIAS),
                    BH_TERRAIN_SPURT_VEL_Y,
                    (s8)(((s32)rand_dz % BH_TERRAIN_SPURT_RAND_MOD) - BH_TERRAIN_SPURT_RAND_BIAS),
                    BH_TERRAIN_SPURT_SCALE,
                    BH_TERRAIN_SPURT_KIND,
                    (u8)(((s32)rand_count % BH_TERRAIN_SPURT_COUNT_MOD) + BH_TERRAIN_SPURT_COUNT_BASE),
                    (u8)((rand_life % BH_TERRAIN_SPURT_LIFE_MOD) + BH_TERRAIN_SPURT_LIFE_BASE),
                    0U,
                    BH_TERRAIN_COLOR_MAX,
                    0U,
                    BH_TERRAIN_COLOR_MAX
                );
                return;
            }

            DestructiblesAnd_047(actor->pos_x, actor->pos_y, actor->pos_z, BH_TERRAIN_DESTRUCT_PARAM_200);
        }
    } else {
        actor->phase_24 = BH_TERRAIN_PHASE_NONE;
        actor->timer_2C = BH_TERRAIN_FALLBACK_TIMER_100;
        actor->flags |= BH_TERRAIN_FLAG_DOOR_OPEN;
    }
}

void TerrainCollision_012(u8 actor_idx) {
    BhTerrainActor *actors = BhTerrain_GetActors();
    BhTerrainActor *actor = &actors[actor_idx];

    if ((actor->flags & BH_TERRAIN_FLAG_DOOR_OPEN) != 0U) {
        actor->state_48 = 0;
        if (actor->timer_2C != 0) {
            actor->timer_2C = (s16)(actor->timer_2C - 1);
            return;
        }

        actor->flags &= ~BH_TERRAIN_FLAG_DOOR_OPEN;
        DestructiblesAnd_050(actor->pos_x, (s16)(actor->pos_y + BH_TERRAIN_DESTRUCT_Y_OFFSET), actor->pos_z, 0U);
        return;
    }

    actor->state_48 = BH_TERRAIN_STATE_48_IDLE;
}
