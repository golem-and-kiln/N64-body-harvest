/* Neighbor tile obstacle avoidance, surface traversability, and vertical clearance checks for world actors. */
#include "game_api.h"
#include "world/world_grid_and_sectors_render.h"

STATIC_ASSERT(sizeof(BhWgRenderActorSlot) == 0x50, "BhWgRenderActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWgRenderActorType) == 0x68, "BhWgRenderActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWgRenderSurfaceLimit) == 0x10, "BhWgRenderSurfaceLimit must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWgRenderZoneEntry) == 0x18, "BhWgRenderZoneEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWgRenderHeadingRow) == 0x06, "BhWgRenderHeadingRow must be 0x06 bytes");

/* Returns the base pointer to the 0x50-byte dynamic actor table at gBhState_0007. */
static BhWgRenderActorSlot *BhWgr_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhWgRenderActorType *BhWgr_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x10-byte surface tier limit table at gBhConst_0217. */
static const BhWgRenderSurfaceLimit *BhWgr_GetSurfaceLimits(void) {
    void *raw = &gBhConst_0217;

    return raw;
}

/* Returns the base pointer to the 0x18-byte building/platform zone table at gBhState_0034. */
static const BhWgRenderZoneEntry *BhWgr_GetZones(void) {
    void *raw = &gBhState_0034;

    return raw;
}

/* Returns the 3x3 neighbor heading lookup table anchored at gGameData_0055. */
static const BhWgRenderHeadingRow *BhWgr_GetHeadingTable(void) {
    void *raw = &gGameData_0055;

    return raw;
}

/* Picks a neighbor tile and heading for an actor from its sub-tile offset. */
static s16 BhWgr_SelectNeighborHeading(u8 actor_idx, s16 pos_x, s16 pos_z) {
    s32 dir_mask = WorldGrid_083((s16)(pos_x & BH_WGR_BYTE_MASK), (s16)(pos_z & BH_WGR_BYTE_MASK));

    return WorldGrid_084(actor_idx, dir_mask);
}

/* Stores the selected neighbor tile coordinates on the actor and returns its heading. */
static s16 BhWgr_CommitNeighborTile(BhWgRenderActorSlot *actor, s8 tile_x, s8 tile_z, s32 row, s32 col) {
    const BhWgRenderHeadingRow *heading_table = BhWgr_GetHeadingTable();

    actor->target_tile_x_28 = tile_x;
    actor->target_tile_z_29 = tile_z;
    return heading_table[row].headings[col];
}

/* Returns an avoidance heading if the actor is on a submerged-only blocked tile. */
s16 WorldGrid_085(u8 actor_idx) {
    const BhWgRenderActorSlot *actors = BhWgr_GetActors();
    const BhWgRenderActorSlot *actor = &actors[actor_idx];
    s16 pos_x = actor->pos_x;
    s16 pos_z = actor->pos_z;

    if (WorldGrid_082(actor_idx, BH_WGR_TILE_FLAG_SUBMERGED, BH_WGR_TILE_FLAG_BLOCKED) != 0) {
        return BhWgr_SelectNeighborHeading(actor_idx, pos_x, pos_z);
    }

    return BH_WGR_HEADING_NONE;
}

/* Returns an avoidance heading when the actor's nav tier meets the current surface limit. */
s16 WorldGrid_086(u8 actor_idx) {
    const BhWgRenderActorSlot *actors = BhWgr_GetActors();
    const BhWgRenderActorType *actor_types = BhWgr_GetActorTypes();
    const BhWgRenderSurfaceLimit *surface_limits = BhWgr_GetSurfaceLimits();
    const BhWgRenderActorSlot *actor = &actors[actor_idx];
    s16 pos_x = actor->pos_x;
    s16 pos_z = actor->pos_z;
    u32 nav_tier = (actor_types[actor->type_id].flags_54 & BH_WGR_TYPE_NAV_TIER_MASK) >> BH_WGR_TYPE_NAV_TIER_SHIFT;
    u8 surface_type = Render_Routine_032(pos_x, pos_z);

    if ((s32)nav_tier >= surface_limits[surface_type].tier_limit) {
        return BH_WGR_HEADING_NONE;
    }

    return BhWgr_SelectNeighborHeading(actor_idx, pos_x, pos_z);
}

/* Returns an avoidance heading if the actor's current tile triggers terrain collision. */
s16 WorldGrid_087(u8 actor_idx) {
    const BhWgRenderActorSlot *actors = BhWgr_GetActors();
    const BhWgRenderActorSlot *actor = &actors[actor_idx];
    s16 pos_x = actor->pos_x;
    s16 pos_z = actor->pos_z;

    if (TerrainCollision_102((s32)pos_x >> BH_WGR_TILE_SHIFT, (s32)pos_z >> BH_WGR_TILE_SHIFT) != 0) {
        return BhWgr_SelectNeighborHeading(actor_idx, pos_x, pos_z);
    }

    return BH_WGR_HEADING_NONE;
}

/* Scans the 3x3 tiles around the actor for a non-submerged tile, preferring cardinal neighbors. */
s16 WorldGrid_088(u8 actor_idx) {
    BhWgRenderActorSlot *actors = BhWgr_GetActors();
    BhWgRenderActorSlot *actor = &actors[actor_idx];
    s16 base_tile_x = (s16)((actor->pos_x >> BH_WGR_TILE_SHIFT) - 1);
    s16 base_tile_z = (s16)((actor->pos_z >> BH_WGR_TILE_SHIFT) - 1);
    s32 best_col = -1;
    s32 best_row = -1;
    s32 row;

    for (row = 0; row < BH_WGR_NEIGHBOR_GRID_DIM; row++) {
        s16 cur_tile_z = (s16)(base_tile_z + row);
        s32 col;

        for (col = 0; col < BH_WGR_NEIGHBOR_GRID_DIM; col++) {
            s16 cur_tile_x = (s16)(base_tile_x + col);

            if (TerrainCollision_117((s8)cur_tile_x, (s8)cur_tile_z, BH_WGR_TILE_FLAG_SUBMERGED) == 0) {
                best_col = col;
                best_row = row;
                if (((row + col) & 1) != 0) {
                    return BhWgr_CommitNeighborTile(actor, (s8)cur_tile_x, (s8)cur_tile_z, row, col);
                }
            }
        }
    }

    if (best_col != -1) {
        return BhWgr_CommitNeighborTile(
            actor,
            (s8)(base_tile_x + best_col),
            (s8)(base_tile_z + best_row),
            best_row,
            best_col
        );
    }

    return BH_WGR_HEADING_NONE;
}

/* Returns 1 if the actor's top height (pos_y + height_38) reaches at least target_y. */
s32 WorldGrid_089(u8 actor_idx, s16 target_y) {
    const BhWgRenderActorSlot *actors = BhWgr_GetActors();
    const BhWgRenderActorType *actor_types = BhWgr_GetActorTypes();
    const BhWgRenderActorSlot *actor = &actors[actor_idx];
    s16 top_y = (s16)(actor_types[actor->type_id].height_38 + actor->pos_y);

    if (top_y < target_y) {
        return 0;
    }

    return 1;
}

/* Returns 0 when check_y lies within the actor's allowed vertical clearance band, else 1. */
s32 WorldGrid_090(u8 actor_idx, s16 check_y) {
    const BhWgRenderActorSlot *actors = BhWgr_GetActors();
    const BhWgRenderActorType *actor_types = BhWgr_GetActorTypes();
    const BhWgRenderZoneEntry *zones = BhWgr_GetZones();
    const BhWgRenderActorSlot *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    const BhWgRenderActorType *type_info = &actor_types[type_id];
    s16 clearance_c = type_info->clearance_0C;
    s32 combined_h = (s32)type_info->ground_offset_58 + (s32)type_info->height_38;
    s16 min_clearance = (combined_h < (s32)clearance_c) ? clearance_c : (s16)combined_h;
    s16 high_y;
    s16 low_y;

    if ((((actor->flags_20 & BH_WGR_ACTOR_FLAG_BYPASS_GROUND) != 0U) ||
         ((type_info->flags_54 & BH_WGR_TYPE_FLAG_GROUND_BYPASS_MASK) != 0U)) &&
        ((gBhState_0004 != BH_WGR_ERA_SPACE_STATION) ||
         ((type_id != BH_WGR_ACTOR_TYPE_ERA3_A) && (type_id != BH_WGR_ACTOR_TYPE_ERA3_B)))) {
        high_y = actor->pos_y;
        low_y = -1;
    } else {
        s16 base_y;
        u8 zone_idx = WeaponsAnd_001(actor->pos_x, actor->pos_z, &base_y);

        if ((zone_idx != BH_WGR_ZONE_NONE) && (WorldGrid_089(actor_idx, zones[zone_idx].top_y) == 0)) {
            base_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> BH_WGR_TILE_SHIFT);
        }
        high_y = (s16)(base_y + min_clearance);
        low_y = (s16)(base_y - (min_clearance * 2));
    }

    if ((high_y >= check_y) && (low_y < check_y)) {
        return 0;
    }

    return 1;
}

/* Validates whether (pos_x, pos_z) is passable for actor_idx and stores the zone ID in out_zone. */
s32 WorldGrid_091(s16 pos_x, s16 pos_z, u8 actor_idx, u8 *out_zone) {
    const BhWgRenderActorSlot *actors = BhWgr_GetActors();
    const BhWgRenderActorType *actor_types = BhWgr_GetActorTypes();
    u8 type_id = actors[actor_idx].type_id;
    u32 type_flags = actor_types[type_id].flags_54;
    s16 query_y;
    s16 terrain_y;
    u8 zone_idx = WeaponsAnd_001(pos_x, pos_z, &query_y);

    *out_zone = zone_idx;
    if (zone_idx != BH_WGR_ZONE_NONE) {
        terrain_y = (s16)(PlayerControl_012(pos_x, pos_z) >> BH_WGR_TILE_SHIFT);
    } else {
        terrain_y = query_y;
    }

    if ((terrain_y != query_y) && ((type_flags & BH_WGR_TYPE_FLAG_HEIGHT_DIFF_EXEMPT) == 0U)) {
        return 1;
    }

    if ((*out_zone == BH_WGR_ZONE_NONE) && ((type_flags & BH_WGR_TYPE_FLAG_CLAMP_WATER) != 0U)) {
        return 0;
    }

    if (WorldGrid_090(actor_idx, query_y) != 0) {
        return 1;
    }

    return 0;
}
