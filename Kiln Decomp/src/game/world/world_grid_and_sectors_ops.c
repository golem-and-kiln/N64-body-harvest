/* Active actor lifecycle, screen-wrap recovery, type bucket sorting, articulated rendering, and shield-pulse display list emission. */
#include "game_api.h"
#include "world/world_grid_and_sectors_ops.h"

STATIC_ASSERT(sizeof(BhWgOpsGfxCmd) == 8, "BhWgOpsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWgOpsNameEntry) == 8, "BhWgOpsNameEntry must be 8 bytes");
STATIC_ASSERT(sizeof(BhWgOpsVehNameEntry) == 0x70, "BhWgOpsVehNameEntry must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWgOpsActorNameEntry) == 0x68, "BhWgOpsActorNameEntry must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWgOpsVehicleSlot) == 0x5C, "BhWgOpsVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWgOpsActorSlot) == 0x50, "BhWgOpsActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWgOpsBossExtraSlot) == 0x50, "BhWgOpsBossExtraSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWgOpsActorType) == 0x68, "BhWgOpsActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWgOpsPartNode) == 0x10, "BhWgOpsPartNode must be 0x10 bytes");
STATIC_ASSERT(offsetof(BhWgOpsActorSlot, squash_4C) == 0x4C, "BhWgOpsActorSlot.squash_4C must be at 0x4C");
STATIC_ASSERT(offsetof(BhWgOpsActorType, flags_54) == 0x54, "BhWgOpsActorType.flags_54 must be at 0x54");

/* Converts a 32-bit guest virtual address into a host pointer without pointer casts. */
static void *BhWgOps_AddrToPtr(u32 addr) {
    BhWgOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest/segmented address without pointer casts. */
static u32 BhWgOps_PtrToAddr(void *ptr) {
    BhWgOpsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 255-slot dynamic actor table at gBhState_0007. */
static BhWgOpsActorSlot *BhWgOps_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static BhWgOpsActorType *BhWgOps_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part pool at gArenaWork_0002. */
static BhWgOpsPartNode *BhWgOps_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Appends one 8-byte RSP/RDP display list command at gBhState_0023. */
static void BhWgOps_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = BhWgOps_AddrToPtr(gBhState_0023);
    BhWgOpsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWgOpsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Invokes WeaponsAnd_001 with its real signed s32 zone-query return (-1 outside zones). */
static s32 BhWgOps_QueryZone(s16 pos_x, s16 pos_z, s16 *out_y) {
    void *fn_raw = WeaponsAnd_001;
    BhWgOpsZoneQueryFn query_fn = fn_raw;

    return query_fn(pos_x, pos_z, out_y);
}

/* Returns whether an actor belongs to the primary enemy/prop bucket in WorldGrid_030. */
static s32 BhWgOps_IsStandardEnemyType(u8 type_id) {
    return ((type_id >= BH_WG_OPS_ACTOR_TYPE_MIN_ENEMY) && (type_id < BH_WG_OPS_ACTOR_TYPE_BOSS_MIN)) ||
           (type_id >= BH_WG_OPS_ACTOR_TYPE_EXTRA_MIN);
}

s32 WorldGrid_025(s32 actor_idx) {
    BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    const BhWgOpsActorType *actor_types = BhWgOps_GetActorTypes();
    void *active_raw = &gArenaWork_0223;
    u8 *active_actors = active_raw;
    BhWgOpsActorSlot *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    const BhWgOpsActorType *actor_type;
    s8 harvester_slot;
    u32 insert_idx;

    if (gArenaWork_0230 == BH_WG_OPS_MAX_ACTIVE_ACTORS) {
        osSyncPrintf("Too many objects onscreen\n");
        return -1;
    }

    if ((actor->flags_20 & BH_WG_OPS_FLAG_ACTIVE_MASK) != 0U) {
        osSyncPrintf("%d already active\n", actor_idx);
        return -1;
    }

    active_actors[gArenaWork_0230] = (u8)actor_idx;

    if (WorldGrid_023(actor_idx) != 0) {
        osSyncPrintf("Can't add active obj: SetActiveObjectYPos set\n");
        return -1;
    }

    if ((actor_types[actor->type_id].flags_54 & BH_WG_OPS_TYPE_CHECK_OTHERS) != 0U) {
        gArenaWork_0218 = 0;
        if (WorldGrid_048((u8)actor_idx, 0, 0U) != 0) {
            osSyncPrintf("Can't add active obj: CheckWithOthers set\n");
            return -1;
        }
    }

    if (WorldGrid_020((u8)actor_idx) == 0) {
        osSyncPrintf("Can't add active obj: AddActiveObjectComponent set\n");
        return -1;
    }

    actor_type = &actor_types[type_id];
    harvester_slot = actor_type->harvester_slot_50;
    if (harvester_slot != BH_WG_OPS_HARVESTER_NONE) {
        s8 walker_id = AlienHarvesters_061((s32)((u32)actor_idx & BH_WG_OPS_ACTOR_POOL_LIMIT), (u8)harvester_slot);
        u32 masked_flags;

        if (walker_id == BH_WG_OPS_HARVESTER_NONE) {
            osSyncPrintf("Too many walkers on screen\n");
            WorldGrid_021((s8)actor->root_part_idx);
            return -1;
        }

        masked_flags = actor->flags_20 & ~BH_WG_OPS_FLAG_HARVESTER_MASK;
        actor->flags_20 = masked_flags;
        actor->flags_20 = masked_flags | ((u32)(s32)walker_id | BH_WG_OPS_FLAG_WALKER_ACTIVE);
    }

    if ((actor_type->flags_54 & BH_WG_OPS_TYPE_DYNAMIC_LIGHTS) != 0U) {
        actor->light_id_3C = (s8)HudAnd_049(0, 0, 0, 0, BH_WG_OPS_LIGHT_DEFAULT_RADIUS, 0);
        actor->light_id_3D = (s8)HudAnd_049(0, 0, 0, 0, BH_WG_OPS_LIGHT_DEFAULT_RADIUS, 0);
    }

    WorldGrid_022((u8)actor_idx);
    actor->flags_20 |= BH_WG_OPS_FLAG_ACTIVE_MASK;
    insert_idx = gArenaWork_0230;
    active_actors[insert_idx] = (u8)actor_idx;
    gArenaWork_0230 = insert_idx + 1U;
    return (s32)insert_idx;
}

s32 WorldGrid_026(u8 active_idx) {
    BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    const BhWgOpsActorType *actor_types = BhWgOps_GetActorTypes();
    void *active_raw = &gArenaWork_0223;
    u8 *active_actors = active_raw;
    u8 *active_slot = &active_actors[active_idx];
    u8 actor_idx = *active_slot;
    BhWgOpsActorSlot *actor;
    u32 flags;

    if ((u32)active_idx >= gArenaWork_0230) {
        osSyncPrintf("Object %d is not active %d\n", (s32)actor_idx, (s32)active_idx);
        return 0;
    }

    actor = &actors[actor_idx];
    flags = actor->flags_20;
    if ((flags & BH_WG_OPS_FLAG_ACTIVE_MASK) == 0U) {
        osSyncPrintf("Trying to free already freed obj %d active %d\n", (s32)actor_idx, (s32)active_idx);
        return 0;
    }

    flags &= ~BH_WG_OPS_FLAG_ACTIVE_MASK;
    actor->flags_20 = flags;

    if ((flags & BH_WG_OPS_FLAG_WALKER_ACTIVE) != 0U) {
        AlienHarvesters_059((s8)(flags & BH_WG_OPS_FLAG_HARVESTER_MASK));
        actor->flags_20 &= ~BH_WG_OPS_FLAG_WALKER_ACTIVE;
    }

    if ((actor_types[actor->type_id].flags_54 & BH_WG_OPS_TYPE_DYNAMIC_LIGHTS) != 0U) {
        if (actor->light_id_3C != BH_WG_OPS_LIGHT_SLOT_NONE) {
            HudAnd_051(actor->light_id_3C);
        }
        if (actor->light_id_3D != BH_WG_OPS_LIGHT_SLOT_NONE) {
            HudAnd_051(actor->light_id_3D);
        }
    }

    if (actor->type_id == BH_WG_OPS_ACTOR_TYPE_HUMAN) {
        if ((actor->flags_20 & BH_WG_OPS_FLAG_LOCKED_1000) == 0U) {
            actor->timer_48 = 0;
        }
        if ((actor->subtype_24 == BH_WG_OPS_SUBTYPE_1) || (actor->subtype_24 == BH_WG_OPS_SUBTYPE_1D)) {
            gBhState_0436 -= 1;
        }
    }

    WorldGrid_021((s8)actor->root_part_idx);
    gArenaWork_0230 -= 1U;
    *active_slot = active_actors[gArenaWork_0230];
    return 1;
}

void WorldGrid_027(s32 actor_idx) {
    BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    const BhWgOpsActorType *actor_types = BhWgOps_GetActorTypes();
    u32 masked_idx = (u32)actor_idx & BH_WG_OPS_ACTOR_POOL_LIMIT;
    BhWgOpsActorSlot *actor = &actors[masked_idx];
    s32 attempts = 0;
    s32 dx;
    s32 dz;
    s32 abs_dx;
    s32 abs_dz;
    s32 offset_x;
    s32 offset_z;
    s32 new_x;
    s32 new_z;
    u8 era_zone;

    if ((gBhState_0004 == BH_WG_OPS_ERA_SPACE_STATION) &&
        ((actor->type_id == BH_WG_OPS_ACTOR_TYPE_ERA3_B) || (actor->type_id == BH_WG_OPS_ACTOR_TYPE_ERA3_A))) {
        return;
    }

    dx = (s32)actor->pos_x - (s32)gArenaWork_0159;
    dz = (s32)actor->pos_z - (s32)gArenaWork_0160;
    abs_dx = (dx >= 0) ? dx : -dx;
    abs_dz = (dz >= 0) ? dz : -dz;

    offset_x = 0;
    offset_z = 0;
    if (abs_dz < abs_dx) {
        offset_x = (-dx > 0) ? -BH_WG_OPS_WRAP_STEP : BH_WG_OPS_WRAP_STEP;
    } else {
        offset_z = (-dz > 0) ? -BH_WG_OPS_WRAP_STEP : BH_WG_OPS_WRAP_STEP;
    }

    new_x = (s32)actor->pos_x;
    new_z = (s32)actor->pos_z;
    if (offset_x != 0) {
        new_x = (s32)((f64)gArenaWork_0159 + ((f64)(offset_x * BH_WG_OPS_WRAP_HALF_SPAN_SCALE) * BH_WG_OPS_WRAP_HALF_MUL));
    } else if (offset_z != 0) {
        new_z = (s32)((f64)gArenaWork_0160 + ((f64)(offset_z * BH_WG_OPS_WRAP_HALF_SPAN_SCALE) * BH_WG_OPS_WRAP_HALF_MUL));
    }

    actor->pos_x = (s16)new_x;
    actor->home_x_2E = (s16)new_x;
    actor->pos_z = (s16)new_z;
    actor->home_z_32 = (s16)new_z;

    era_zone = actor->era_zone_1B;
    if (gBhState_0051 == (s32)era_zone) {
        while ((attempts < BH_WG_OPS_WRAP_MAX_RETRIES) &&
               ((TerrainCollision_104(actor->pos_x, actor->pos_z, actor_types[actor->type_id].col_radius_0C) != 0) ||
                (WorldGrid_049((u8)masked_idx, actor->type_id) != 0))) {
            actor->pos_x = (s16)((s32)actor->pos_x - offset_x);
            actor->pos_z = (s16)((s32)actor->pos_z - offset_z);
            osSyncPrintf(
                "Is %d,%d in shield wall/on invalid tile, Screen centre %d,%d, offset %d,%d\n",
                (s32)actor->pos_x,
                (s32)actor->pos_z,
                (s32)gArenaWork_0159,
                (s32)gArenaWork_0160,
                offset_x,
                offset_z
            );
            attempts += 1;
        }
    } else if (era_zone == BH_WG_OPS_ZONE_NONE) {
        while ((attempts < BH_WG_OPS_WRAP_MAX_RETRIES) && (WorldGrid_049((u8)masked_idx, actor->type_id) != 0)) {
            actor->pos_x = (s16)((s32)actor->pos_x - offset_x);
            actor->pos_z = (s16)((s32)actor->pos_z - offset_z);
            osSyncPrintf(
                "Is %d,%d on invalid tile, Screen centre %d,%d, offset %d,%d\n",
                (s32)actor->pos_x,
                (s32)actor->pos_z,
                (s32)gArenaWork_0159,
                (s32)gArenaWork_0160,
                offset_x,
                offset_z
            );
            attempts += 1;
        }
    }
}

void WorldGrid_028(void) {
    BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    void *free_actors_raw = &gArenaWork_0219;
    u8 *free_actors = free_actors_raw;
    void *active_raw = &gArenaWork_0223;
    u8 *active_actors = active_raw;
    void *free_parts_raw = &gArenaWork_0228;
    s8 *free_parts = free_parts_raw;
    s32 i;

    gArenaWork_0230 = 0U;
    gArenaWork_0229 = 0U;
    gArenaWork_0231 = 0;
    gGameData_0012 = 0;
    gBhState_0432 = -1;
    gBhState_0431 = 0;
    gBhState_0435 = 0;
    gBhState_0436 = 0;

    for (i = 0; i < (s32)BH_WG_OPS_ACTOR_POOL_LIMIT; i++) {
        free_actors[i] = (u8)i;
        actors[i].type_id = 0U;
        actors[i].flags_20 = 0U;
        actors[i].hit_timer_37 = 0U;
    }

    for (i = 0; i < (s32)BH_WG_OPS_MAX_ACTIVE_ACTORS; i++) {
        active_actors[i] = BH_WG_OPS_ACTOR_INVALID;
    }

    for (i = 0; i < BH_WG_OPS_PART_POOL_CAPACITY; i++) {
        free_parts[i] = (s8)i;
    }
}

void WorldGrid_029(void) {
    void *player_raw = BhWgOps_AddrToPtr(gBhState_0019);
    const BhWgOpsVehicleSlot *player_veh = player_raw;
    void *target_raw = BhWgOps_AddrToPtr(gArenaWork_0548);
    const BhWgOpsActorSlot *target_actor = target_raw;
    void *vehicles_raw = &gBhState_0011;
    const BhWgOpsVehicleSlot *vehicles = vehicles_raw;
    const BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    void *names_raw = &gBhConst_0137;
    const BhWgOpsNameEntry *name_table = names_raw;
    void *veh_names_raw = &gArenaWork_0826;
    const BhWgOpsVehNameEntry *veh_names = veh_names_raw;
    void *actor_names_raw = &gArenaWork_0812;
    const BhWgOpsActorNameEntry *actor_names = actor_names_raw;

    WorldGrid_030();
    WorldGrid_039();
    WorldGrid_038();
    WorldGrid_051();

    if (Core_Routine_031(1, BH_WG_OPS_DEBUG_KEY_FLAG) == 0) {
        return;
    }

    if (player_veh != NULL) {
        u16 veh_flags = player_veh->flags_20;

        osSyncPrintf("Object %d\n", (s32)(player_veh - vehicles));
        osSyncPrintf("Type %s\n", BhWgOps_AddrToPtr(name_table[veh_names[player_veh->type_id].name_idx].text_addr));
        osSyncPrintf("Posn %d,%d,%d\n", (s32)player_veh->pos_x, (s32)player_veh->pos_y, (s32)player_veh->pos_z);
        osSyncPrintf("Orien %d,%d,%d\n", (s32)player_veh->rot_x, (s32)player_veh->rot_z, (s32)player_veh->rot_y);
        osSyncPrintf("Direction %d\n", (s32)player_veh->move_yaw);
        osSyncPrintf("Elevation %d\n", (s32)player_veh->pitch_10);
        osSyncPrintf("Speed %d\n", (s32)player_veh->speed_fixed);
        osSyncPrintf("Inc %f,%f,%f\n", (f64)player_veh->vel_x, (f64)player_veh->vel_y, (f64)player_veh->vel_z);
        osSyncPrintf("Flags 0x%x:", (u32)veh_flags);
        if ((veh_flags & BH_WG_OPS_VEH_FLAG_AIRBORNE) != 0U) {
            osSyncPrintf("AIRBORNE ");
        }
        if ((veh_flags & BH_WG_OPS_VEH_FLAG_ON_BRIDGE) != 0U) {
            osSyncPrintf("ON BRIDGE ");
        }
        if ((veh_flags & BH_WG_OPS_VEH_FLAG_HALF_BRIDGE) != 0U) {
            osSyncPrintf("HALF ON BRIDGE ");
        }
        if ((veh_flags & BH_WG_OPS_VEH_FLAG_UNDER_BRIDGE) != 0U) {
            osSyncPrintf("UNDER BRIDGE ");
        }
        osSyncPrintf("\n");
    }

    if (target_actor != NULL) {
        u32 actor_flags = target_actor->flags_20;
        u8 actor_type_id = target_actor->type_id;

        osSyncPrintf("Object %d\n", (s32)(target_actor - actors));
        osSyncPrintf("Type %s\n", BhWgOps_AddrToPtr(actor_names[actor_type_id].name_addr));
        if (actor_type_id == BH_WG_OPS_ACTOR_TYPE_HUMAN) {
            osSyncPrintf("Human type %d\n", (s32)target_actor->subtype_24);
        }
        osSyncPrintf("Posn %d,%d,%d\n", (s32)target_actor->pos_x, (s32)target_actor->pos_y, (s32)target_actor->pos_z);
        osSyncPrintf(
            "Orien %d,%d,%d\n",
            (s32)target_actor->heading_yaw,
            (s32)target_actor->rot_z_0A,
            (s32)target_actor->rot_y_08
        );
        osSyncPrintf("Direction %d\n", (s32)target_actor->move_yaw);
        osSyncPrintf("Desired Direction %d\n", (s32)target_actor->desired_yaw_2A);
        osSyncPrintf("Speed %d\n", (s32)target_actor->speed_fixed);
        osSyncPrintf("Y Velocity %d\n", (s32)target_actor->y_vel_10);
        osSyncPrintf("Flags 0x%x: ", actor_flags);
        if ((actor_flags & BH_WG_OPS_FLAG_TARGET_OBJ) != 0U) {
            osSyncPrintf(" TARGET OBJ");
        }
        if ((actor_flags & BH_WG_OPS_FLAG_TARGET_VEHICLE) != 0U) {
            osSyncPrintf(" TARGET VEHICLE");
        }
        if ((actor_flags & BH_WG_OPS_FLAG_TARGET_PT) != 0U) {
            osSyncPrintf(" TARGET PT");
        }
        if ((actor_flags & BH_WG_OPS_FLAG_PLAYER) != 0U) {
            osSyncPrintf(" PLAYER");
        }
        if ((actor_flags & BH_WG_OPS_FLAG_AWAY) != 0U) {
            osSyncPrintf(" AWAY");
        }
        if ((actor_flags & BH_WG_OPS_FLAG_FALL) != 0U) {
            osSyncPrintf(" FALL");
        }
        if ((actor_flags & BH_WG_OPS_FLAG_INVINCIBLE) != 0U) {
            osSyncPrintf(" INVINCIBLE");
        }
        osSyncPrintf("\n");
        osSyncPrintf("Hit points %d\n", (s32)target_actor->health);
        osSyncPrintf("Collision flags 0x%x\n", (u32)target_actor->col_flags_47);
        osSyncPrintf(
            "Target %d @ %d,%d,%d\n",
            (s32)target_actor->target_id_38,
            (s32)target_actor->target_x_14,
            (s32)target_actor->target_y_16,
            (s32)target_actor->target_z_18
        );
        osSyncPrintf(
            "Last collision tile %d,%d\n",
            (s32)target_actor->col_tile_x_28,
            (s32)target_actor->col_tile_z_29
        );
        osSyncPrintf(
            "Counters: %d coll %d anim %d hit %d wait %d water %d weapons %d\n",
            (s32)target_actor->counter_2C,
            (s32)target_actor->coll_timer_34,
            (u32)target_actor->anim_timer_36,
            (u32)target_actor->hit_timer_37,
            (s32)target_actor->wait_timer_3A,
            (s32)target_actor->water_timer_40,
            (s32)target_actor->weapons_timer_1E
        );
        osSyncPrintf("Stage: %d\n", (u32)target_actor->era_zone_1B);

        if ((actor_type_id == BH_WG_OPS_ACTOR_TYPE_KING_DRONE) || (actor_type_id == BH_WG_OPS_ACTOR_TYPE_BOSS_1B)) {
            const void *extra_raw = &actors[target_actor->linked_idx_25];
            const BhWgOpsBossExtraSlot *extra_actor = extra_raw;

            osSyncPrintf("King Drone/Boss extra parameters\n");
            osSyncPrintf("Counter1 %d, Counter2 %d\n", extra_actor->counter1_10, extra_actor->counter2_14);
            osSyncPrintf("Extra flags 0x%x\n", extra_actor->flags_20);
            if (actor_type_id == BH_WG_OPS_ACTOR_TYPE_KING_DRONE) {
                osSyncPrintf(
                    "Human %d, HCU %d\n",
                    (u32)extra_actor->human_id_1B,
                    (u32)extra_actor->hcu_id_1E
                );
            }
        }
    }
}

void WorldGrid_030(void) {
    const BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    void *sorted_raw = &gArenaWork_0069;
    u8 *sorted_list = sorted_raw;
    s32 human_count = 0;
    s32 veh_count = 0;
    s32 enemy_count = 0;
    s32 boss_count = 0;
    s32 i;

    for (i = 0; i < (s32)BH_WG_OPS_ACTOR_POOL_LIMIT; i++) {
        u8 type_id = actors[i].type_id;

        if ((type_id == BH_WG_OPS_ACTOR_TYPE_HUMAN) && (actors[i].subtype_24 != BH_WG_OPS_SUBTYPE_EXEMPT_13)) {
            human_count += 1;
        } else if ((type_id == BH_WG_OPS_ACTOR_TYPE_VEHICLE) || (type_id == BH_WG_OPS_ACTOR_TYPE_SPECIAL_20)) {
            veh_count += 1;
        } else if (BhWgOps_IsStandardEnemyType(type_id) != 0) {
            enemy_count += 1;
        } else if ((type_id >= BH_WG_OPS_ACTOR_TYPE_BOSS_MIN) && (type_id < BH_WG_OPS_ACTOR_TYPE_BOSS_MAX)) {
            boss_count += 1;
        }
    }

    gArenaWork_0070 = (u8)human_count;
    gArenaWork_0220 = (u8)((s32)gArenaWork_0070 + veh_count);
    gArenaWork_0221 = (u8)((s32)gArenaWork_0220 + enemy_count);
    gArenaWork_0222 = (u8)((s32)gArenaWork_0221 + boss_count);

    for (i = 0; i < (s32)BH_WG_OPS_ACTOR_POOL_LIMIT; i++) {
        u8 type_id = actors[i].type_id;

        if ((type_id == BH_WG_OPS_ACTOR_TYPE_HUMAN) && (actors[i].subtype_24 != BH_WG_OPS_SUBTYPE_EXEMPT_13)) {
            sorted_list[(s32)gArenaWork_0070 - human_count] = (u8)i;
            human_count -= 1;
        } else if ((type_id == BH_WG_OPS_ACTOR_TYPE_VEHICLE) || (type_id == BH_WG_OPS_ACTOR_TYPE_SPECIAL_20)) {
            sorted_list[(s32)gArenaWork_0220 - veh_count] = (u8)i;
            veh_count -= 1;
        } else if (BhWgOps_IsStandardEnemyType(type_id) != 0) {
            sorted_list[(s32)gArenaWork_0221 - enemy_count] = (u8)i;
            enemy_count -= 1;
        } else if ((type_id >= BH_WG_OPS_ACTOR_TYPE_BOSS_MIN) && (type_id < BH_WG_OPS_ACTOR_TYPE_BOSS_MAX)) {
            sorted_list[(s32)gArenaWork_0222 - boss_count] = (u8)i;
            boss_count -= 1;
        }
    }
}

void WorldGrid_031(s8 part_idx) {
    BhWgOpsPartNode *parts = BhWgOps_GetParts();
    s8 cur_idx = part_idx;

    while (cur_idx != BH_WG_OPS_PART_NONE) {
        BhWgOpsPartNode *part = &parts[cur_idx];
        void *mtx_raw = BhWgOps_AddrToPtr((u32)gBhState_0024);
        s32 *mtx_ptr = mtx_raw;

        Render_Routine_003(&part->pos_x, &part->rot_x, NULL, mtx_ptr);
        gBhState_0024 += BH_WG_OPS_MTX_STRIDE;
        if (part->child_idx != BH_WG_OPS_PART_NONE) {
            WorldGrid_031(part->child_idx);
        }
        cur_idx = part->sibling_idx;
    }
}

void WorldGrid_032(s16 *part_words) {
    void *part_raw = part_words;
    BhWgOpsPartNode *part = part_raw;

    while (part != NULL) {
        void *mtx_raw = BhWgOps_AddrToPtr((u32)gBhState_0024);
        s32 *mtx_ptr = mtx_raw;

        Render_Routine_003(&part->pos_x, &part->rot_x, NULL, mtx_ptr);
        gBhState_0024 += BH_WG_OPS_MTX_STRIDE;
        if (part->child_idx != BH_WG_OPS_PART_NONE) {
            WorldGrid_032(&part[part->child_idx].pos_x);
        }
        if (part->sibling_idx != BH_WG_OPS_PART_NONE) {
            part = &part[part->sibling_idx];
        } else {
            part = NULL;
        }
    }
}

void WorldGrid_033(s32 actor_idx) {
    const BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    const BhWgOpsActorType *actor_types = BhWgOps_GetActorTypes();
    const BhWgOpsActorSlot *actor = &actors[(u32)actor_idx & BH_WG_OPS_ACTOR_POOL_LIMIT];
    const BhWgOpsActorType *actor_type = &actor_types[actor->type_id];

    if (actor_type->part_tree_addr_44 != 0U) {
        void *part_tree_raw = BhWgOps_AddrToPtr(actor_type->part_tree_addr_44);
        s16 *part_tree = part_tree_raw;

        BhWgOps_EmitGfx(BH_WG_OPS_GFX_MOVEWORD_SEG7, osVirtualToPhysical(BhWgOps_AddrToPtr((u32)gBhState_0024)));
        WorldGrid_032(part_tree);
    }

    BhWgOps_EmitGfx(BH_WG_OPS_GFX_DL, actor_type->dl_addr_00);
}

void WorldGrid_034(s32 actor_idx) {
    const BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    const BhWgOpsActorType *actor_types = BhWgOps_GetActorTypes();
    const BhWgOpsActorSlot *actor = &actors[(u32)actor_idx & BH_WG_OPS_ACTOR_POOL_LIMIT];
    s16 phase = actor->timer_48;
    f32 angle_f;
    f32 scale_factor;
    u8 type_id;
    s16 radius;
    s16 base_scale;
    s16 scaled;
    Vec3s pos_vec;
    Vec3s scale_vec;

    if (phase < BH_WG_OPS_PULSE_PEAK_TICKS) {
        angle_f = (f32)(phase << 14) / BH_WG_OPS_PULSE_RISE_DIV;
    } else {
        angle_f = (f32)((BH_WG_OPS_PULSE_MAX_TICKS - phase) * BH_WG_OPS_PULSE_ANGLE_STEP) / BH_WG_OPS_PULSE_FALL_DIV;
    }
    scale_factor = (f32)((f64)(f32)sins((u16)(u32)angle_f) / BH_WG_OPS_TRIG_SCALE_D);

    type_id = actor->type_id;
    radius = actor_types[type_id].col_radius_0C;
    if (type_id == BH_WG_OPS_ACTOR_TYPE_SPECIAL_1A) {
        radius = (s16)(s32)((f64)radius * BH_WG_OPS_PULSE_TYPE1A_MUL);
    }

    base_scale = (s16)(radius * BH_WG_OPS_PULSE_RADIUS_MUL);
    scaled = (s16)(s32)((f32)base_scale * scale_factor);
    scale_vec.x = scaled;
    scale_vec.y = (s16)(scaled / 2);
    scale_vec.z = scaled;

    pos_vec.x = (s16)(actor->pos_x / 4);
    pos_vec.y = (s16)(actor->pos_y / 4);
    pos_vec.z = (s16)(actor->pos_z / 4);

    BhWgOps_EmitGfx(BH_WG_OPS_GFX_DL, BhWgOps_PtrToAddr(&gBhConst_0183));
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETOTHERMODE_H, 0U);
    BhWgOps_EmitGfx(
        BH_WG_OPS_GFX_SETTIMG_CI,
        BhWgOps_PtrToAddr(&gRspSegment_0101[(gBhState_0017 & BH_WG_OPS_PULSE_TEX_SLOTS) << BH_WG_OPS_PULSE_TEX_SHIFT])
    );
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETTILE_LOAD, BH_WG_OPS_GFX_PULSE_SETTILE_W1);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_RDPLOADSYNC, 0U);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_LOADBLOCK, BH_WG_OPS_GFX_PULSE_LOADBLK_W1);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_RDPPIPESYNC, 0U);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETTILE_DRAW, BH_WG_OPS_GFX_PULSE_DRAW_W1);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETTILESIZE, BH_WG_OPS_GFX_PULSE_TILESIZE_W1);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETTEXTURE_ON, BH_WG_OPS_GFX_TEX_SCALE_HALF);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETCOMBINE, BH_WG_OPS_GFX_PULSE_COMBINE_W1);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETOTHERMODE_L, BH_WG_OPS_GFX_PULSE_OMODE_L_W1);

    if (actor->timer_48 != 0) {
        void *mtx_raw = BhWgOps_AddrToPtr((u32)gBhState_0024);
        s32 *mtx_ptr = mtx_raw;
        u32 prim_alpha;

        Render_Routine_003(&pos_vec.x, NULL, &scale_vec.x, mtx_ptr);
        BhWgOps_EmitGfx(BH_WG_OPS_GFX_MTX_PUSH_LOAD, (u32)gBhState_0024 & BH_WG_OPS_K0_PHYS_MASK);
        gBhState_0024 += BH_WG_OPS_MTX_STRIDE;

        prim_alpha = (u32)(BH_WG_OPS_PULSE_ALPHA_MAX * scale_factor);
        BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETPRIMCOLOR, (prim_alpha & 0xFFU) | BH_WG_OPS_GFX_PULSE_PRIM_RGB);
        BhWgOps_EmitGfx(BH_WG_OPS_GFX_DL, BhWgOps_PtrToAddr(gRspSegment_0102));
        BhWgOps_EmitGfx(BH_WG_OPS_GFX_POPMTX, 0U);
    }

    BhWgOps_EmitGfx(BH_WG_OPS_GFX_DL, BhWgOps_PtrToAddr(&gBhConst_0182));
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETCOMBINE_RESET, BH_WG_OPS_GFX_PULSE_COMB_RST_W1);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_SETOTHERMODE_H, BH_WG_OPS_GFX_PULSE_OMODE_H_RST);
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_RDPPIPESYNC, 0U);
}

void WorldGrid_035(s32 actor_idx) {
    const BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    const BhWgOpsActorType *actor_types = BhWgOps_GetActorTypes();
    void *def_scale_raw = &gGameData_0045;
    const Vec3s *def_scale = def_scale_raw;
    const BhWgOpsActorSlot *actor = &actors[(u32)actor_idx & BH_WG_OPS_ACTOR_POOL_LIMIT];
    u8 type_id = actor->type_id;
    s8 root_part = (s8)actor->root_part_idx;
    Vec3s scale_vec = *def_scale;
    Vec3s pos_vec;
    Vec3s rot_vec;
    const BhWgOpsActorType *actor_type;
    void *mtx_raw;
    s32 *mtx_ptr;
    u32 dl_addr;

    if (type_id == BH_WG_OPS_ACTOR_TYPE_BOSS_1B) {
        s16 shadow_pos[2];
        u8 shadow_col[3];

        shadow_col[0] = 0xFFU;
        shadow_col[1] = 0xFFU;
        shadow_col[2] = 0xFFU;
        shadow_pos[0] = actor->pos_x;
        shadow_pos[1] = actor->pos_z;

        if (gBhState_0004 == BH_WG_OPS_ERA_SPACE_STATION) {
            s16 ground_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> 8);
            f32 height_factor = (f32)((ground_y - actor->pos_y) + BH_WG_OPS_SHADOW_HEIGHT_BIAS) /
                                BH_WG_OPS_SHADOW_HEIGHT_DIV;

            TerrainCollision_112(
                shadow_pos,
                shadow_col,
                (s16)(s32)(height_factor * BH_WG_OPS_SHADOW_PARAM_A_F),
                (s16)(s32)(height_factor * BH_WG_OPS_SHADOW_PARAM_B_F)
            );
        } else {
            TerrainCollision_112(shadow_pos, shadow_col, BH_WG_OPS_SHADOW_PARAM_A_DEF, BH_WG_OPS_SHADOW_PARAM_B_DEF);
        }
    }

    pos_vec.x = (s16)(actor->pos_x >> 2);
    pos_vec.y = (s16)(actor->pos_y >> 2);
    pos_vec.z = (s16)(actor->pos_z >> 2);

    rot_vec.x = (s16)(BH_WG_OPS_ANGLE_QUARTER_TURN - actor->heading_yaw);
    rot_vec.y = (s16)(actor->rot_y_44 + actor->rot_y_08);
    rot_vec.z = (s16)(actor->rot_z_42 + actor->rot_z_0A);

    actor_type = &actor_types[type_id];
    if (((actor->flags_20 & BH_WG_OPS_FLAG_FALL) == 0U) && ((actor_type->flags_54 & BH_WG_OPS_TYPE_WOBBLE_ROT) != 0U)) {
        rot_vec.y = (s16)(rot_vec.y + (s32)(((f64)(f32)sins((u16)(gBhState_0017 << BH_WG_OPS_WOBBLE_SHIFT)) /
                                             BH_WG_OPS_TRIG_SCALE_D) *
                                            BH_WG_OPS_WOBBLE_AMPLITUDE_D));
        rot_vec.z = (s16)(rot_vec.z + (s32)(((f64)(f32)coss((u16)((gBhState_0017 + BH_WG_OPS_WOBBLE_PHASE_OFFSET) <<
                                                                   BH_WG_OPS_WOBBLE_SHIFT)) /
                                             BH_WG_OPS_TRIG_SCALE_D) *
                                            BH_WG_OPS_WOBBLE_AMPLITUDE_D));
    }

    if ((actor->flags_20 & BH_WG_OPS_FLAG_BIT_31) != 0U) {
        Core_Routine_037();
    }

    if ((type_id != BH_WG_OPS_ACTOR_TYPE_VEHICLE) && (type_id != BH_WG_OPS_ACTOR_TYPE_SPECIAL_20)) {
        s16 squash = actor->squash_4C;

        scale_vec.y = (s16)(scale_vec.y + squash);
        if ((actor_type->flags_54 & BH_WG_OPS_TYPE_UNIFORM_SQUASH) == 0U) {
            scale_vec.x = (s16)(scale_vec.x - squash);
            scale_vec.z = (s16)(scale_vec.z - squash);
        }
    }

    mtx_raw = BhWgOps_AddrToPtr((u32)gBhState_0024);
    mtx_ptr = mtx_raw;
    if ((type_id != BH_WG_OPS_ACTOR_TYPE_VEHICLE) && (type_id != BH_WG_OPS_ACTOR_TYPE_SPECIAL_20)) {
        Render_Routine_003(&pos_vec.x, &rot_vec.x, &scale_vec.x, mtx_ptr);
    } else {
        Render_Routine_003(&pos_vec.x, &rot_vec.x, &gBhConst_0186, mtx_ptr);
    }

    Core_Routine_036(gBhState_0017);

    if (((actor->flags_20 & BH_WG_OPS_FLAG_DEBRIS_ON_FREE) != 0U) && (gBhState_0068 != BH_WG_OPS_GAME_SUBSTATE_2)) {
        rot_vec.y = (s16)((Core_Routine_037() / BH_WG_OPS_SPIN_RATE_DIV) + actor->rot_y_08 + actor->rot_y_44);
        rot_vec.z = (s16)((Core_Routine_037() / BH_WG_OPS_SPIN_RATE_DIV) + actor->rot_z_0A + actor->rot_z_42);
    }

    BhWgOps_EmitGfx(BH_WG_OPS_GFX_MTX_PUSH_LOAD, (u32)gBhState_0024 & BH_WG_OPS_K0_PHYS_MASK);
    gBhState_0024 += BH_WG_OPS_MTX_STRIDE;
    BhWgOps_EmitGfx(BH_WG_OPS_GFX_MTX_NOPUSH_LOAD, (u32)gBhState_0024 & BH_WG_OPS_K0_PHYS_MASK);

    if (root_part != BH_WG_OPS_PART_NONE) {
        BhWgOps_EmitGfx(
            BH_WG_OPS_GFX_MOVEWORD_SEG7,
            osVirtualToPhysical(BhWgOps_AddrToPtr((u32)gBhState_0024 + (u32)BH_WG_OPS_MTX_STRIDE))
        );
    }

    WorldGrid_031(root_part);

    dl_addr = actor_type->dl_addr_00;
    if ((type_id == BH_WG_OPS_ACTOR_TYPE_SPECIAL_1A) &&
        ((actor->flags_20 & BH_WG_OPS_FLAG_DEBRIS_ON_FREE) != 0U) &&
        ((actor->flags_20 & BH_WG_OPS_FLAG_BIT_15) != 0U)) {
        dl_addr = BhWgOps_PtrToAddr(gRspSegment_0129);
    }

    BhWgOps_EmitGfx(BH_WG_OPS_GFX_DL, dl_addr);
}

void WorldGrid_036(void) {
    BhWgOpsActorSlot *actors = BhWgOps_GetActors();
    BhWgOpsActorType *actor_types = BhWgOps_GetActorTypes();
    void *active_raw = &gArenaWork_0223;
    const u8 *active_actors = active_raw;
    u32 i;

    if (gArenaWork_0231 == 0) {
        return;
    }

    for (i = 0U; i < gArenaWork_0230; i++) {
        BhWgOpsActorSlot *actor = &actors[active_actors[i]];
        u32 flags = actor->flags_20;
        u8 type_id = actor->type_id;
        s16 unused_y;

        if (((flags & BH_WG_OPS_FLAG_ACTIVE_A) != 0U) && ((flags & BH_WG_OPS_FLAG_WALKER_ACTIVE) == 0U)) {
            continue;
        }
        if ((gBhState_0004 == BH_WG_OPS_ERA_GREECE) &&
            (type_id == BH_WG_OPS_ACTOR_TYPE_ERA1_SKIP) &&
            ((flags & BH_WG_OPS_FLAG_BIT_14) == 0U)) {
            continue;
        }
        if ((gBhState_0004 == BH_WG_OPS_ERA_SPACE_STATION) &&
            ((type_id == BH_WG_OPS_ACTOR_TYPE_ERA3_B) || (type_id == BH_WG_OPS_ACTOR_TYPE_ERA3_A))) {
            continue;
        }

        if ((BhWgOps_QueryZone(actor->pos_x, actor->pos_z, &unused_y) == -1) &&
            ((flags & BH_WG_OPS_FLAG_DESPAWN_CHECK) != 0U)) {
            void *actor_raw = actor;
            void *type_raw = &actor_types[type_id];

            DestructiblesAnd_109(actor_raw, type_raw);
        }
    }
}
