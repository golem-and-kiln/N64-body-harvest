/* Terrain height, surface pitch/slope sampling, and active vehicle slot tracking helpers for Alien Harvester and vehicle rendering/physics. */
#include "game_api.h"
#include "ai/alien_harvesters_render.h"

STATIC_ASSERT(sizeof(AlienHarvestersRenderBhHarvesterVehicleSlot) == 0x5C, "BhHarvesterVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(AlienHarvestersRenderBhHarvesterVehicleTypeInfo) == 0x70, "BhHarvesterVehicleTypeInfo must be 0x70 bytes");

static void *BhHarvester_ResolvePtr(u32 addr) {
    BhHarvesterAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static void BhHarvester_ComputeHeadingOffset(u16 angle, f64 scale, f32 *out_dx, f32 *out_dz) {
    *out_dx = (f32)(((f64)(f32)coss(angle) / BH_HARVESTER_TRIG_SCALE) * scale);
    *out_dz = (f32)(((f64)(f32)sins(angle) / BH_HARVESTER_TRIG_SCALE) * scale);
}

static s16 BhHarvester_ClampToFloor(s16 height) {
    if (gArenaWork_0009 < (s32)height) {
        return height;
    }
    return (s16)gArenaWork_0009;
}

static s16 BhHarvester_MaxS16(s16 a, s16 b) {
    return (a < b) ? b : a;
}

s16 AlienHarvesters_085(s16 pos_x, s16 pos_z) {
    return (s16)(PlayerControl_013(pos_x, pos_z) >> BH_HARVESTER_HEIGHT_SHIFT);
}

s16 AlienHarvesters_086(s16 pos_x, s16 pos_z) {
    s16 ground_y = (s16)(PlayerControl_013(pos_x, pos_z) >> BH_HARVESTER_HEIGHT_SHIFT);

    return BhHarvester_ClampToFloor(ground_y);
}

s16 AlienHarvesters_087(s16 pos_x, s16 pos_z) {
    s16 ground_y;
    s16 surface_y;
    s16 top_y;

    AlienHarvesters_083(pos_x, pos_z, &ground_y, &surface_y, &top_y);
    return top_y;
}

s16 AlienHarvesters_088(s16 pos_x, s16 pos_z) {
    s16 ground_y;
    s16 surface_y;
    s16 top_y;

    AlienHarvesters_083(pos_x, pos_z, &ground_y, &surface_y, &top_y);
    return BhHarvester_ClampToFloor(top_y);
}

void AlienHarvesters_089(s16 *vehicle_pos, s16 heading, s32 span) {
    void *vehicle_raw = vehicle_pos;
    AlienHarvestersRenderBhHarvesterVehicleSlot *vehicle = vehicle_raw;
    void *types_raw = &gArenaWork_0017;
    AlienHarvestersRenderBhHarvesterVehicleTypeInfo *vehicle_types = types_raw;
    AlienHarvestersRenderBhHarvesterVehicleTypeInfo *vehicle_type = &vehicle_types[vehicle->type_id];
    u16 angle = (u16)heading;
    f32 dx;
    f32 dz;
    s16 rear_ground_y;
    s16 front_ground_y;
    s16 mid_rear_ground_y;
    s16 mid_front_ground_y;
    s16 unused_surface_y;
    s16 rear_top_y;
    s16 front_top_y;
    s16 mid_rear_top_y;
    s16 mid_front_top_y;

    BhHarvester_ComputeHeadingOffset(angle, (f64)(span >> 1), &dx, &dz);
    AlienHarvesters_083((s16)(s32)((f32)vehicle->pos_x - dx),
                        (s16)(s32)((f32)vehicle->pos_z - dz),
                        &rear_ground_y, &unused_surface_y, &rear_top_y);
    AlienHarvesters_083((s16)(s32)((f32)vehicle->pos_x + dx),
                        (s16)(s32)((f32)vehicle->pos_z + dz),
                        &front_ground_y, &unused_surface_y, &front_top_y);

    BhHarvester_ComputeHeadingOffset(angle, (f64)(span >> 2), &dx, &dz);
    AlienHarvesters_083((s16)(s32)((f32)vehicle->pos_x - dx),
                        (s16)(s32)((f32)vehicle->pos_z - dz),
                        &mid_rear_ground_y, &unused_surface_y, &mid_rear_top_y);
    AlienHarvesters_083((s16)(s32)((f32)vehicle->pos_x + dx),
                        (s16)(s32)((f32)vehicle->pos_z + dz),
                        &mid_front_ground_y, &unused_surface_y, &mid_front_top_y);

    if ((vehicle_type->flags_4C & BH_HARVESTER_TYPE_FLAG_SKIP_FLOOR_CLAMP) == 0U) {
        rear_ground_y = BhHarvester_ClampToFloor(rear_ground_y);
        front_ground_y = BhHarvester_ClampToFloor(front_ground_y);
        mid_rear_ground_y = BhHarvester_ClampToFloor(mid_rear_ground_y);
        mid_front_ground_y = BhHarvester_ClampToFloor(mid_front_ground_y);
    }

    if ((vehicle->flags_20 & (BH_HARVESTER_SLOT_FLAG_SURFACE_PRIMARY | BH_HARVESTER_SLOT_FLAG_SURFACE_ALT)) != 0U) {
        rear_ground_y = BhHarvester_MaxS16(rear_ground_y, rear_top_y);
        front_ground_y = BhHarvester_MaxS16(front_ground_y, front_top_y);
        mid_rear_ground_y = BhHarvester_MaxS16(mid_rear_ground_y, mid_rear_top_y);
        mid_front_ground_y = BhHarvester_MaxS16(mid_front_ground_y, mid_front_top_y);
    }

    rear_ground_y = BhHarvester_MaxS16(rear_ground_y, mid_rear_ground_y);
    front_ground_y = BhHarvester_MaxS16(front_ground_y, mid_front_ground_y);
    Core_Routine_035((f32)span, (f32)(rear_ground_y - front_ground_y));
}

void AlienHarvesters_090(s16 *vehicle_pos, s16 heading, s32 span) {
    void *vehicle_raw = vehicle_pos;
    AlienHarvestersRenderBhHarvesterVehicleSlot *vehicle = vehicle_raw;
    void *types_raw = &gArenaWork_0017;
    AlienHarvestersRenderBhHarvesterVehicleTypeInfo *vehicle_types = types_raw;
    AlienHarvestersRenderBhHarvesterVehicleTypeInfo *vehicle_type = &vehicle_types[vehicle->type_id];
    u16 angle = (u16)heading;
    f32 dx;
    f32 dz;
    s16 rear_x;
    s16 rear_z;
    s16 front_x;
    s16 front_z;
    s16 rear_y;
    s16 front_y;

    BhHarvester_ComputeHeadingOffset(angle, (f64)(span >> 1), &dx, &dz);
    rear_x = (s16)(s32)((f32)vehicle->pos_x - dx);
    rear_z = (s16)(s32)((f32)vehicle->pos_z - dz);
    rear_y = (s16)(PlayerControl_013(rear_x, rear_z) >> BH_HARVESTER_HEIGHT_SHIFT);

    front_x = (s16)(s32)((f32)vehicle->pos_x + dx);
    front_z = (s16)(s32)((f32)vehicle->pos_z + dz);
    front_y = (s16)(PlayerControl_013(front_x, front_z) >> BH_HARVESTER_HEIGHT_SHIFT);

    if ((vehicle_raw == BhHarvester_ResolvePtr(gBhState_0019)) &&
        ((gArenaWork_0031 & BH_HARVESTER_ARENA_FLAG_PLAYER_ADJUST) != 0)) {
        AlienHarvesters_081(rear_x, &rear_y, rear_z);
        AlienHarvesters_081(front_x, &front_y, front_z);
    }

    if ((vehicle_type->flags_4C & BH_HARVESTER_TYPE_FLAG_SKIP_FLOOR_CLAMP) == 0U) {
        rear_y = BhHarvester_ClampToFloor(rear_y);
        front_y = BhHarvester_ClampToFloor(front_y);
    }

    Core_Routine_035((f32)span, (f32)(rear_y - front_y));
}

void AlienHarvesters_091(s16 pos_x, s16 pos_z, s16 heading) {
    u16 angle = (u16)heading;
    f32 dx;
    f32 dz;
    s16 rear_y;
    s16 front_y;

    BhHarvester_ComputeHeadingOffset(angle, BH_HARVESTER_HALF_SPAN_50, &dx, &dz);
    rear_y = (s16)(PlayerControl_013((s16)(s32)((f32)pos_x - dx),
                                     (s16)(s32)((f32)pos_z - dz)) >> BH_HARVESTER_HEIGHT_SHIFT);
    front_y = (s16)(PlayerControl_013((s16)(s32)((f32)pos_x + dx),
                                      (s16)(s32)((f32)pos_z + dz)) >> BH_HARVESTER_HEIGHT_SHIFT);
    Core_Routine_035(BH_HARVESTER_FULL_SPAN_100, (f32)(rear_y - front_y));
}

void AlienHarvesters_092(s16 *vehicle_pos, s16 heading, s32 span) {
    void *vehicle_raw = vehicle_pos;
    AlienHarvestersRenderBhHarvesterVehicleSlot *vehicle = vehicle_raw;
    void *types_raw = &gArenaWork_0017;
    AlienHarvestersRenderBhHarvesterVehicleTypeInfo *vehicle_types = types_raw;
    AlienHarvestersRenderBhHarvesterVehicleTypeInfo *vehicle_type = &vehicle_types[vehicle->type_id];
    u16 angle = (u16)heading;
    f32 dx;
    f32 dz;
    s16 rear_y;
    s16 front_y;

    BhHarvester_ComputeHeadingOffset(angle, (f64)(span >> 1), &dx, &dz);
    rear_y = (s16)(PlayerControl_013((s16)(s32)((f32)vehicle->pos_x - (dx * 2.0f)),
                                     (s16)(s32)((f32)vehicle->pos_z - (dz * 2.0f))) >> BH_HARVESTER_HEIGHT_SHIFT);
    front_y = (s16)(PlayerControl_013((s16)(s32)((f32)vehicle->pos_x + dx),
                                      (s16)(s32)((f32)vehicle->pos_z + dz)) >> BH_HARVESTER_HEIGHT_SHIFT);

    if ((vehicle_type->flags_4C & BH_HARVESTER_TYPE_FLAG_SKIP_FLOOR_CLAMP) == 0U) {
        rear_y = BhHarvester_ClampToFloor(rear_y);
        front_y = BhHarvester_ClampToFloor(front_y);
    }

    Core_Routine_035((f32)((f64)span * BH_HARVESTER_SPAN_SCALE_1_5), (f32)(rear_y - front_y));
}

s16 AlienHarvesters_093(s16 pos_x, s16 pos_z) {
    void *grid_raw = BhHarvester_ResolvePtr((u32)gBhState_0018);
    const u16 *tile_grid = grid_raw;
    s16 sub_x = (s16)(pos_x & BH_HARVESTER_CELL_MASK);
    s16 inv_sub_z = (s16)(BH_HARVESTER_CELL_MAX - (s16)(pos_z & BH_HARVESTER_CELL_MASK));
    s32 col = (s16)(pos_x >> BH_HARVESTER_HEIGHT_SHIFT);
    s32 row = (s16)(pos_z >> BH_HARVESTER_HEIGHT_SHIFT);
    s32 cell_idx = (row * BH_HARVESTER_TILE_GRID_COLS) + col;
    s16 diff_x;
    s16 diff_z;
    s16 abs_x;
    s16 abs_z;

    if (inv_sub_z < sub_x) {
        diff_x = (s16)((s32)(tile_grid[cell_idx + BH_HARVESTER_TILE_GRID_COLS] & BH_HARVESTER_TILE_HEIGHT_MASK) -
                       (s32)(tile_grid[cell_idx + BH_HARVESTER_TILE_GRID_COLS + 1] & BH_HARVESTER_TILE_HEIGHT_MASK));
        diff_z = (s16)((s32)(tile_grid[cell_idx + 1] & BH_HARVESTER_TILE_HEIGHT_MASK) -
                       (s32)(tile_grid[cell_idx + BH_HARVESTER_TILE_GRID_COLS + 1] & BH_HARVESTER_TILE_HEIGHT_MASK));
    } else {
        diff_x = (s16)((s32)(tile_grid[cell_idx] & BH_HARVESTER_TILE_HEIGHT_MASK) -
                       (s32)(tile_grid[cell_idx + 1] & BH_HARVESTER_TILE_HEIGHT_MASK));
        diff_z = (s16)((s32)(tile_grid[cell_idx] & BH_HARVESTER_TILE_HEIGHT_MASK) -
                       (s32)(tile_grid[cell_idx + BH_HARVESTER_TILE_GRID_COLS] & BH_HARVESTER_TILE_HEIGHT_MASK));
    }

    abs_x = (diff_x >= 0) ? diff_x : (s16)(-diff_x);
    abs_z = (diff_z >= 0) ? diff_z : (s16)(-diff_z);
    return BhHarvester_MaxS16(abs_z, abs_x);
}

s16 AlienHarvesters_094(s16 x0, s16 z0, s16 x1, s16 z1) {
    s32 y0 = PlayerControl_012(x0, z0) >> BH_HARVESTER_HEIGHT_SHIFT;
    s32 y1 = PlayerControl_012(x1, z1) >> BH_HARVESTER_HEIGHT_SHIFT;
    s32 dx = x1 - x0;
    s32 dz = z1 - z0;
    s32 dist = (s32)sqrtf((f32)((dx * dx) + (dz * dz)));
    f32 slope = ((f32)(y1 - y0) / (f32)dist) * BH_HARVESTER_SLOPE_SCALE;

    if (slope < 0.0f) {
        slope = -slope;
    }
    return (s16)(s32)slope;
}

void AlienHarvesters_095(void) {
    void *slot_raw = &gBhState_0011;
    void *end_raw = &gBhState_0463;
    AlienHarvestersRenderBhHarvesterVehicleSlot *slot = slot_raw;
    AlienHarvestersRenderBhHarvesterVehicleSlot *end = end_raw;

    do {
        if (TerrainCollision_104(slot->pos_x, slot->pos_z, 0) != 0) {
            slot->flags_20 = (u16)(slot->flags_20 & ~BH_HARVESTER_SLOT_FLAG_COLLISION_CLEAR);
        } else {
            slot->flags_20 = (u16)(slot->flags_20 | BH_HARVESTER_SLOT_FLAG_COLLISION_CLEAR);
        }
        slot++;
    } while (slot != end);
}

void AlienHarvesters_096(void) {
    void *slot_raw = &gBhState_0011;
    AlienHarvestersRenderBhHarvesterVehicleSlot *slots = slot_raw;
    void *active_raw = &gArenaWork_0535;
    u8 *active_indices = active_raw;
    s32 i;

    gArenaWork_0543 = 0;
    for (i = 0; i < BH_HARVESTER_VEHICLE_SLOT_COUNT; i++) {
        if ((slots[i].flags_20 & BH_HARVESTER_SLOT_FLAG_ACTIVE_LISTED) != 0U) {
            active_indices[gArenaWork_0543] = (u8)i;
            gArenaWork_0543 = (s16)(gArenaWork_0543 + 1);
        }
    }
    gArenaWork_0031 = (s32)((u32)gArenaWork_0031 & ~((u32)BH_HARVESTER_ARENA_FLAG_REBUILD_SLOTS));
}
