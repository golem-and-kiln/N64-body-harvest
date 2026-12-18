/* Building proximity tests, era zone building/occupant queries, actor zone routing, and coordinate hashing. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_pass.h"

STATIC_ASSERT(sizeof(BhVptBuilding) == 0x18, "BhVptBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVptBuildingType) == 0x20, "BhVptBuildingType must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhVptEraZoneEntry) == 0x10, "BhVptEraZoneEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVptEraZoneTable) == 0x200, "BhVptEraZoneTable must be 0x200 bytes");
STATIC_ASSERT(sizeof(BhVptActorSlot) == 0x50, "BhVptActorSlot must be 0x50 bytes");

/* Returns the base pointer of the gBhState_0015 building instance array. */
static BhVptBuilding *BhVpt_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Returns the base pointer of the gArenaWork_0105 building archetype array. */
static const BhVptBuildingType *BhVpt_GetBuildingTypes(void) {
    void *raw = &gArenaWork_0105;

    return raw;
}

/* Returns the per-era zone count byte array anchored at gGameData_0362. */
static const s8 *BhVpt_GetEraZoneCounts(void) {
    void *raw = &gGameData_0362;

    return raw;
}

/* Returns the base pointer of the gGameData_0364 per-era zone table array. */
static BhVptEraZoneTable *BhVpt_GetEraZoneTables(void) {
    void *raw = &gGameData_0364;

    return raw;
}

/* Returns the base pointer of the gBhState_0007 dynamic actor pool. */
static BhVptActorSlot *BhVpt_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the active actor index list anchored at gArenaWork_0069. */
static const u8 *BhVpt_GetActiveActorIndices(void) {
    void *raw = &gArenaWork_0069;

    return raw;
}

/* Reads the next 4-byte aligned s32 argument from a stacked vararg cursor. */
static s32 BhVpt_NextStackArgS32(BhVptVaCursor *cursor) {
    BhVptAddrConv conv;
    const s32 *val_ptr;
    s32 val;

    conv.ptr = cursor->ptr;
    conv.addr = (conv.addr + 3U) & ~(uintptr_t)3U;
    val_ptr = conv.s32_ptr;
    val = *val_ptr;
    conv.s32_ptr = val_ptr + 1;
    cursor->ptr = conv.ptr;
    return val;
}

s32 VehiclePhysics_157(s32 bld_idx, s16 pos_x, s16 pos_z, s16 radius) {
    const BhVptBuilding *buildings = BhVpt_GetBuildings();
    const BhVptBuilding *bld = &buildings[bld_idx];
    const BhVptBuildingType *btypes = BhVpt_GetBuildingTypes();
    const BhVptBuildingType *btype = &btypes[bld->type_id];
    s16 half_x;
    s16 half_z;
    s16 center_x;
    s16 center_z;
    s32 min_x;
    s32 max_x;
    s32 min_z;
    s32 max_z;
    s32 radius_sq_shr4;
    s32 diff_x;
    s32 diff_z;
    BhVptPoint2i corners[BH_VPT_BBOX_CORNER_COUNT];
    s32 i;

    if ((bld->flags & BH_VPT_BLD_FLAG_ROT_SWAP_XZ) != 0U) {
        half_x = btype->half_depth;
        half_z = btype->half_width;
    } else {
        half_x = btype->half_width;
        half_z = btype->half_depth;
    }

    center_x = bld->pos_x;
    center_z = bld->pos_z;
    min_x = center_x - half_x;
    max_x = center_x + half_x;
    min_z = center_z - half_z;
    max_z = center_z + half_z;

    corners[0].x = min_x;
    corners[0].z = min_z;
    corners[1].x = max_x;
    corners[1].z = min_z;
    corners[2].x = min_x;
    corners[2].z = max_z;
    corners[3].x = max_x;
    corners[3].z = max_z;

    radius_sq_shr4 = ((s32)radius * (s32)radius) >> BH_VPT_RADIUS_SQ_SHIFT;
    for (i = 0; i < BH_VPT_BBOX_CORNER_COUNT; i++) {
        s32 dx = (corners[i].x - pos_x) >> BH_VPT_CORNER_DIST_SHIFT;
        s32 dz = (corners[i].z - pos_z) >> BH_VPT_CORNER_DIST_SHIFT;

        if (((dx * dx) + (dz * dz)) < radius_sq_shr4) {
            return 1;
        }
    }

    diff_x = center_x - pos_x;
    diff_z = center_z - pos_z;
    if ((diff_x < half_x) && (diff_z < (half_z + radius))) {
        return 1;
    }
    if ((diff_z < half_z) && (diff_x < (half_x + radius))) {
        return 1;
    }

    return 0;
}

s32 VehiclePhysics_158(void *zone_raw, s32 match_index) {
    const BhVptEraZoneEntry *zone = zone_raw;
    const BhVptBuilding *buildings = BhVpt_GetBuildings();
    s16 center_x = (s16)((s32)zone->center_x << BH_VPT_TILE_TO_WORLD_SHIFT);
    s16 center_z = (s16)((s32)zone->center_z << BH_VPT_TILE_TO_WORLD_SHIFT);
    s16 half_extent = (s16)((s32)zone->half_extent << BH_VPT_TILE_TO_WORLD_SHIFT);
    s32 idx = (s32)(u8)VehiclePhysics_128((s16)(center_z - half_extent)) - 1;
    s32 remaining = match_index + 1;

    while (remaining != 0) {
        const BhVptBuilding *bld;
        s16 bld_x;

        idx += 1;
        bld = &buildings[idx];
        bld_x = bld->pos_x;
        if ((bld_x >= (center_x - half_extent)) && (bld_x < (center_x + half_extent))) {
            remaining -= 1;
        }
        if (idx >= BH_VPT_BUILDING_SLOTS) {
            return BH_VPT_INDEX_NONE;
        }
        if (bld->pos_z >= (center_z + half_extent)) {
            return BH_VPT_INDEX_NONE;
        }
    }

    return idx;
}

s8 VehiclePhysics_159(void *zone_raw, u8 target_bld_idx) {
    const BhVptEraZoneEntry *zone = zone_raw;
    const BhVptBuilding *buildings = BhVpt_GetBuildings();
    s32 center_x = (s32)zone->center_x << BH_VPT_TILE_TO_WORLD_SHIFT;
    s32 center_z = (s32)zone->center_z << BH_VPT_TILE_TO_WORLD_SHIFT;
    s32 half_extent = (s32)zone->half_extent << BH_VPT_TILE_TO_WORLD_SHIFT;
    s32 start_idx = (s32)(u8)VehiclePhysics_128((s16)(center_z - half_extent));
    s32 idx = start_idx;
    s32 found_target = 0;

    for (;;) {
        const BhVptBuilding *bld = &buildings[idx];
        s16 bld_x = bld->pos_x;

        if ((bld_x >= (center_x - half_extent)) && (bld_x < (center_x + half_extent)) && (found_target != 0)) {
            return (s8)idx;
        }

        if (idx == (s32)target_bld_idx) {
            found_target = 1;
        }

        idx += 1;
        if ((idx >= BH_VPT_BUILDING_SLOTS) || (buildings[idx].pos_z >= (center_z + half_extent))) {
            return (s8)start_idx;
        }
    }
}

s16 VehiclePhysics_160(void *zone_raw) {
    const BhVptBuilding *buildings = BhVpt_GetBuildings();
    s32 match_idx = 0;
    s16 total_occupants = 0;
    s32 bld_idx = VehiclePhysics_158(zone_raw, 0);

    while (bld_idx != BH_VPT_INDEX_NONE) {
        match_idx += 1;
        total_occupants = (s16)(total_occupants + (s16)buildings[bld_idx].occupant_count);
        bld_idx = VehiclePhysics_158(zone_raw, match_idx);
    }

    return total_occupants;
}

s32 VehiclePhysics_161(void) {
    const BhVptBuilding *buildings = BhVpt_GetBuildings();
    void *end_raw = &gBhState_0203;
    const BhVptBuilding *end_ptr = end_raw;
    const BhVptBuilding *bld;
    s32 total = 0;

    for (bld = buildings; bld < end_ptr; bld += 1) {
        if (bld->zone_id == BH_VPT_INDEX_NONE) {
            total += (s32)bld->occupant_count;
        }
    }

    return total;
}

s8 VehiclePhysics_162(s32 bld_idx) {
    const s8 *zone_counts = BhVpt_GetEraZoneCounts();
    s32 zone_count = (s32)zone_counts[gBhState_0004];
    const BhVptEraZoneTable *era_zones = &BhVpt_GetEraZoneTables()[gBhState_0004 - 1];
    const BhVptBuilding *bld = &BhVpt_GetBuildings()[bld_idx & 0xFF];
    s32 zone_idx;

    for (zone_idx = 0; zone_idx < zone_count; zone_idx++) {
        const BhVptEraZoneEntry *zone = &era_zones->entries[zone_idx];

        if (zone->inactive_03 == 0) {
            s16 center_x = (s16)((s32)zone->center_x << BH_VPT_TILE_TO_WORLD_SHIFT);
            s16 center_z = (s16)((s32)zone->center_z << BH_VPT_TILE_TO_WORLD_SHIFT);
            s16 half_extent = (s16)((s32)zone->half_extent << BH_VPT_TILE_TO_WORLD_SHIFT);

            if ((bld->pos_x >= (center_x - half_extent)) && (bld->pos_x < (center_x + half_extent)) &&
                (bld->pos_z >= (center_z - half_extent)) && (bld->pos_z < (center_z + half_extent))) {
                return (s8)zone_idx;
            }
        }
    }

    return (s8)BH_VPT_INDEX_NONE;
}

void VehiclePhysics_163(u8 actor_idx, s8 zone_idx) {
    BhVptActorSlot *actors = BhVpt_GetActors();

    actors[actor_idx].zone_3D = zone_idx;
}

void VehiclePhysics_164(u8 actor_idx) {
    const BhVptActorSlot *actors = BhVpt_GetActors();
    const BhVptActorSlot *actor = &actors[actor_idx];
    s8 zone_id = actor->zone_3D;

    if (actor->kind_24 == BH_VPT_ACTOR_KIND_EVENT) {
        return;
    }

    if (zone_id != BH_VPT_INDEX_NONE) {
        BhVptEraZoneTable *era_zones = BhVpt_GetEraZoneTables();
        BhVptEraZoneEntry *zone = &era_zones[gBhState_0004 - 1].entries[zone_id];

        zone->occupant_count_0A = (s16)(zone->occupant_count_0A - 1);
        if (((actor->flags_20 & BH_VPT_ACTOR_FLAG_KILL_TRACK) != 0U) && (zone->kill_count_0C != 0)) {
            zone->kill_count_0C = (s16)(zone->kill_count_0C - 1);
        }
    } else {
        gArenaWork_0681 -= 1;
        if ((actor->flags_20 & BH_VPT_ACTOR_FLAG_KILL_TRACK) != 0U) {
            gArenaWork_0682 -= 1;
        }
    }
}

void VehiclePhysics_165(s32 zone_idx, s8 state) {
    BhVptEraZoneTable *era_zones = BhVpt_GetEraZoneTables();
    BhVptEraZoneEntry *zone = &era_zones[gBhState_0004 - 1].entries[zone_idx];
    BhVptBuilding *buildings = BhVpt_GetBuildings();
    BhVptActorSlot *actors = BhVpt_GetActors();
    const u8 *active_actors = BhVpt_GetActiveActorIndices();
    s32 active_count = (s32)gArenaWork_0070;
    s32 match_idx = 0;
    s32 bld_idx = VehiclePhysics_158(zone, 0);
    s32 i;

    while (bld_idx != BH_VPT_INDEX_NONE) {
        BhVptBuilding *bld = &buildings[bld_idx];

        match_idx += 1;
        bld->zone_state_0E = (u8)state;
        bld->flags |= BH_VPT_BLD_FLAG_ZONE_MARKED;
        bld_idx = VehiclePhysics_158(zone, match_idx);
    }

    for (i = 0; i < active_count; i++) {
        BhVptActorSlot *actor = &actors[active_actors[i]];

        if (zone_idx == (s32)actor->zone_3D) {
            actor->timer_12 = BH_VPT_ACTOR_TIMER_RESET;
            actor->active_38 = (s16)state;
            actor->flags_20 = (actor->flags_20 & ~BH_VPT_ACTOR_STATE_CLEAR) | BH_VPT_ACTOR_STATE_SET;
        }
    }

    gArenaWork_0683 = (s32)zone->occupant_count_0A;
    gArenaWork_0684 = (s32)zone->occupant_count_0A;
}

/* Assigns a target building doorway and patrol route flags/timer to a dynamic actor slot. */
static void BhVpt_AssignActorTargetBuilding(BhVptActorSlot *actor, s16 target_bld_idx) {
    actor->active_38 = target_bld_idx;
    VehiclePhysics_148(actor->active_38, &actor->target_x_14, &actor->target_y_16, &actor->target_z_18);
    actor->timer_12 = BH_VPT_ACTOR_TIMER_RESET;
    actor->flags_20 = (actor->flags_20 & ~BH_VPT_ACTOR_ROUTE_CLEAR) | BH_VPT_ACTOR_ROUTE_SET;
}

void VehiclePhysics_166(s32 zone_idx, s16 target_bld_idx) {
    BhVptActorSlot *actors = BhVpt_GetActors();
    const u8 *active_actors = BhVpt_GetActiveActorIndices();
    s32 i;

    for (i = 0; i < (s32)gArenaWork_0070; i++) {
        BhVptActorSlot *actor = &actors[active_actors[i]];

        if (zone_idx == (s32)actor->zone_3D) {
            BhVpt_AssignActorTargetBuilding(actor, target_bld_idx);
        }
    }
}

void VehiclePhysics_167(s32 zone_idx, s32 bld_count, s32 first_bld, s32 second_bld) {
    BhVptActorSlot *actors = BhVpt_GetActors();
    const u8 *active_actors = BhVpt_GetActiveActorIndices();
    s32 bld_ids[BH_VPT_MAX_PATROL_BUILDINGS];
    s32 capped_count = 0;
    s32 i;

    if (bld_count > 0) {
        capped_count = (bld_count < BH_VPT_MAX_PATROL_BUILDINGS) ? bld_count : BH_VPT_MAX_PATROL_BUILDINGS;
        bld_ids[0] = first_bld;
        if (capped_count >= 2) {
            bld_ids[1] = second_bld;
        }
        if (capped_count > 2) {
            BhVptVaCursor cursor;
            s32 *next_slot = &second_bld + 1;
            void *cursor_raw = next_slot;

            cursor.ptr = cursor_raw;
            for (i = 2; i < capped_count; i++) {
                bld_ids[i] = BhVpt_NextStackArgS32(&cursor);
            }
        }
    }

    if (capped_count <= 0) {
        return;
    }

    for (i = 0; i < (s32)gArenaWork_0070; i++) {
        BhVptActorSlot *actor = &actors[active_actors[i]];

        if (zone_idx == (s32)actor->zone_3D) {
            BhVpt_AssignActorTargetBuilding(actor, (s16)bld_ids[i % capped_count]);
        }
    }
}

s32 VehiclePhysics_168(u8 seed_a, u8 seed_b) {
    return (((s32)seed_a * BH_VPT_HASH_MULT_A) + ((s32)seed_b * BH_VPT_HASH_MULT_B)) % BH_VPT_HASH_MODULUS;
}
