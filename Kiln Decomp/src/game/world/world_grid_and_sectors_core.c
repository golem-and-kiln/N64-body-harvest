/* World sector/cell prop grid lookups, prop destruction & animation triggers, and barrier impact tests. */
#include "game_api.h"
#include "world/world_grid_and_sectors_core.h"

STATIC_ASSERT(sizeof(BhWorldPropVtx) == 0x10, "BhWorldPropVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWorldPropSlot) == 0x50, "BhWorldPropSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWorldEntity) == 0x5C, "BhWorldEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWorldArchetype) == 0x70, "BhWorldArchetype must be 0x70 bytes");

/* Returns the 64x64 sector ID map at gArenaWork_0092. */
static const u8 *BhWg_GetSectorMap(void) {
    void *raw = &gArenaWork_0092;

    return raw;
}

/* Returns the packed 16-bit sector cell array at gArenaWork_0091. */
static u16 *BhWg_GetSectorCells(void) {
    void *raw = &gArenaWork_0091;

    return raw;
}

/* Returns the 150-entry prop pool at gArenaWork_0851. */
static BhWorldPropSlot *BhWg_GetPropPool(void) {
    void *raw = &gArenaWork_0851;

    return raw;
}

/* Returns the prop display-list/texture address table at gArenaWork_0093. */
static const u32 *BhWg_GetPropGfxTable(void) {
    void *raw = &gArenaWork_0093;

    return raw;
}

/* Returns the era-indexed prop hardness/property table at gGameData_0031. */
static const s16 *BhWg_GetPropPropertyTable(void) {
    void *raw = &gGameData_0031;

    return raw;
}

/* Invokes AlienHarvesters_101 with its real entity-pointer argument and archetype pointer return value. */
static const BhWorldArchetype *BhWg_GetArchetype(s16 *entity_words) {
    BhWgFnBridge bridge;
    void *arch_raw;

    bridge.void_noarg_fn = AlienHarvesters_101;
    arch_raw = bridge.lookup_fn(entity_words);
    return arch_raw;
}

/* Invokes AlienHarvesters_104 with its real f32 horizontal speed return value. */
static f32 BhWg_GetHorizSpeed(s16 *entity_words) {
    BhWgFnBridge bridge;

    bridge.void_entity_fn = AlienHarvesters_104;
    return bridge.speed_fn(entity_words);
}

u16 WorldGrid_001(s16 cell_x, s16 cell_z) {
    const u8 *sector_map = BhWg_GetSectorMap();
    const u16 *sector_cells = BhWg_GetSectorCells();
    s16 map_x = (s16)(cell_x + BH_WG_CELL_GRID_HALF);
    s16 map_z = (s16)(cell_z + BH_WG_CELL_GRID_HALF);
    u8 sector_id = sector_map[(((s32)map_z >> 2) * BH_WG_SECTOR_GRID_DIM) + ((s32)map_x >> 2)];

    if (sector_id == BH_WG_SECTOR_EMPTY) {
        return 0U;
    }

    return sector_cells[((s32)sector_id * BH_WG_SECTOR_CELLS) + (((s32)map_z & 3) * 4) + ((s32)map_x & 3)];
}

u16 *WorldGrid_002(s16 pos_x, s16 pos_z, s32 *out_sub_idx) {
    const u8 *sector_map = BhWg_GetSectorMap();
    u16 *sector_cells = BhWg_GetSectorCells();
    s16 cell_x = (s16)((pos_x + BH_WG_WORLD_ORIGIN_OFFSET) >> BH_WG_CELL_SHIFT);
    s16 cell_z = (s16)((pos_z + BH_WG_WORLD_ORIGIN_OFFSET) >> BH_WG_CELL_SHIFT);
    u8 sector_id = sector_map[(((s32)cell_z >> 2) * BH_WG_SECTOR_GRID_DIM) + ((s32)cell_x >> 2)];

    if (sector_id == BH_WG_SECTOR_EMPTY) {
        return NULL;
    }

    *out_sub_idx = ((pos_x & BH_WG_CELL_GRID_HALF) != 0) ? 1 : 0;
    if ((pos_z & BH_WG_CELL_GRID_HALF) != 0) {
        *out_sub_idx += 2;
    }

    return &sector_cells[((s32)sector_id * BH_WG_SECTOR_CELLS) + (((s32)cell_z & 3) * 4) + ((s32)cell_x & 3)];
}

s16 WorldGrid_003(u16 *cell_ptr, s32 sub_idx, s32 delta) {
    u16 packed = *cell_ptr;
    s32 shift = sub_idx * BH_WG_NIBBLE_BITS;
    s16 prop_type = (s16)(((s32)packed >> shift) & BH_WG_NIBBLE_MASK);

    if (((s32)(prop_type - 1) % BH_WG_GROWTH_STAGE_STRIDE) == 0) {
        *cell_ptr = (u16)((u32)packed + ((u32)delta << shift));
        return (s16)(prop_type + delta);
    }

    return -1;
}

void WorldGrid_004(u16 *cell_ptr, s32 sub_idx) {
    *cell_ptr &= (u16)~((u32)BH_WG_NIBBLE_MASK << (sub_idx * BH_WG_NIBBLE_BITS));
}

void WorldGrid_005(u16 *cell_ptr, s32 sub_idx) {
    u16 packed = *cell_ptr;
    s32 shift = sub_idx * BH_WG_NIBBLE_BITS;

    if ((((s32)packed >> shift) & BH_WG_NIBBLE_MASK) >= BH_WG_PROP_BILLBOARD_MIN) {
        *cell_ptr = (u16)((u32)packed & ~((u32)BH_WG_NIBBLE_MASK << shift));
    }
}

void WorldGrid_006(s32 *prop_words) {
    void *prop_raw = prop_words;
    const BhWorldPropSlot *prop = prop_raw;
    s16 vtx0_x = prop->render.vtx[0].x;
    s16 vtx0_z = prop->render.vtx[0].z;
    s32 unused_sub_idx;
    u16 *cell_ptr;

    if (vtx0_x == prop->render.vtx[2].x) {
        cell_ptr = WorldGrid_002(vtx0_x, vtx0_z, &unused_sub_idx);
        if (cell_ptr != NULL) {
            WorldGrid_005(cell_ptr, BH_WG_SUBQUAD_SW);
        }

        cell_ptr = WorldGrid_002((s16)(vtx0_x - 1), vtx0_z, &unused_sub_idx);
        if (cell_ptr != NULL) {
            WorldGrid_005(cell_ptr, BH_WG_SUBQUAD_NE);
        }
    } else {
        cell_ptr = WorldGrid_002(vtx0_x, vtx0_z, &unused_sub_idx);
        if (cell_ptr != NULL) {
            WorldGrid_005(cell_ptr, BH_WG_SUBQUAD_NW);
        }

        cell_ptr = WorldGrid_002(vtx0_x, (s16)(vtx0_z - 1), &unused_sub_idx);
        if (cell_ptr != NULL) {
            WorldGrid_005(cell_ptr, BH_WG_SUBQUAD_SE);
        }
    }
}

s32 WorldGrid_007(s16 pos_x, s16 pos_z, u16 impact_yaw, s32 check_mode) {
    const BhWorldPropSlot *pool = BhWg_GetPropPool();
    const s16 *prop_table = BhWg_GetPropPropertyTable();
    s32 sub_idx;
    u16 *cell_ptr = WorldGrid_002(pos_x, pos_z, &sub_idx);
    s32 pool_idx;
    s8 prop_type;
    s16 prop_val;
    s16 base_y;
    s16 cos_yaw;
    s16 sin_yaw;
    s16 sample_x;
    s16 sample_z;
    s16 sample_y;
    s16 slope_angle;
    s16 max_tilt_deg;

    if (cell_ptr == NULL) {
        return 0;
    }

    pool_idx = WorldGrid_009(pos_x, pos_z);
    if (pool_idx == -1) {
        WorldGrid_004(cell_ptr, sub_idx);
        return 1;
    }

    prop_type = pool[pool_idx].type_id;
    prop_val = prop_table[(gBhState_0004 * BH_WG_ERA_PROP_STRIDE) + prop_type];
    if (((check_mode != 0) && (prop_val >= BH_WG_PROP_HARDNESS_11)) ||
        ((check_mode == 0) && (prop_val >= BH_WG_PROP_HARDNESS_15)) ||
        (prop_val == BH_WG_PROP_HARDNESS_INDESTRUCTIBLE)) {
        return 0;
    }

    if (prop_type >= BH_WG_PROP_BILLBOARD_MIN) {
        s32 quadrant = ((s32)impact_yaw + BH_WG_QUADRANT_BIAS) >> BH_WG_QUADRANT_SHIFT;

        if (((sub_idx == BH_WG_SUBQUAD_NW) || (sub_idx == BH_WG_SUBQUAD_SE)) &&
            ((quadrant == 0) || (quadrant == 2))) {
            return 0;
        }
        if (((sub_idx == BH_WG_SUBQUAD_NE) || (sub_idx == BH_WG_SUBQUAD_SW)) &&
            ((quadrant == 1) || (quadrant == 3))) {
            return 0;
        }
    }

    base_y = (s16)(PlayerControl_012(pos_x, pos_z) >> BH_WG_CELL_SHIFT);
    cos_yaw = coss(impact_yaw);
    sin_yaw = sins(impact_yaw);
    sample_x = (s16)(s32)((((f64)(f32)cos_yaw / BH_WG_TRIG_SCALE) * BH_WG_SLOPE_SAMPLE_DIST_D) + (f64)pos_x);
    sample_z = (s16)(s32)((((f64)(f32)sin_yaw / BH_WG_TRIG_SCALE) * BH_WG_SLOPE_SAMPLE_DIST_D) + (f64)pos_z);
    sample_y = (s16)(PlayerControl_012(sample_x, sample_z) >> BH_WG_CELL_SHIFT);
    slope_angle = Core_Routine_035(BH_WG_SLOPE_SAMPLE_DIST, (f32)(sample_y - base_y));
    max_tilt_deg = (s16)(BH_WG_RIGHT_ANGLE_DEG - (((f64)(f32)slope_angle * BH_WG_HALF_CIRCLE_DEG) / BH_WG_TRIG_SCALE));

    if (pool[pool_idx].type_id < BH_WG_PROP_BILLBOARD_MIN) {
        GameLoop_083(pool_idx, (s32)impact_yaw, (s32)max_tilt_deg, BH_WG_ANIM_SWAY);
    } else {
        s16 fall_limit = (s16)(s32)((f64)((f32)max_tilt_deg * BH_WG_TRIG_SCALE_F) / BH_WG_HALF_CIRCLE_DEG);

        GameLoop_083(pool_idx, (s32)impact_yaw, (s32)fall_limit, BH_WG_ANIM_FALL);
    }

    WorldGrid_004(cell_ptr, sub_idx);
    return 1;
}

s32 WorldGrid_008(s16 pos_x, s16 pos_z) {
    s32 sub_idx;
    u16 *cell_ptr = WorldGrid_002(pos_x, pos_z, &sub_idx);
    s32 shift;
    s32 prop_type;

    if (cell_ptr == NULL) {
        return -1;
    }

    shift = sub_idx * BH_WG_NIBBLE_BITS;
    prop_type = ((s32)(*cell_ptr & ((u32)BH_WG_NIBBLE_MASK << shift))) >> shift;
    if (prop_type >= BH_WG_PROP_BILLBOARD_MIN) {
        return -1;
    }

    return prop_type;
}

s32 WorldGrid_009(s16 pos_x, s16 pos_z) {
    const BhWorldPropSlot *pool = BhWg_GetPropPool();
    s16 subcell_x = (s16)(pos_x >> BH_WG_SUBCELL_SHIFT);
    s16 subcell_z = (s16)(pos_z >> BH_WG_SUBCELL_SHIFT);
    s32 i;

    for (i = 0; i < BH_WG_PROP_POOL_COUNT; i++) {
        if ((pool[i].sector_slot != -1) &&
            (subcell_x == (s16)(pool[i].pos_x >> BH_WG_SUBCELL_SHIFT)) &&
            (subcell_z == (s16)(pool[i].pos_z >> BH_WG_SUBCELL_SHIFT))) {
            return i;
        }
    }

    return -1;
}

s32 WorldGrid_010(s16 pos_x, s16 pos_z, s32 sub_idx) {
    const BhWorldPropSlot *pool = BhWg_GetPropPool();
    s16 cell_x = (s16)(pos_x >> BH_WG_CELL_SHIFT);
    s16 cell_z = (s16)(pos_z >> BH_WG_CELL_SHIFT);
    s32 i;

    for (i = 0; i < BH_WG_PROP_POOL_COUNT; i++) {
        if ((pool[i].sector_slot != -1) &&
            (cell_x == (s16)(pool[i].pos_x >> BH_WG_CELL_SHIFT)) &&
            (cell_z == (s16)(pool[i].pos_z >> BH_WG_CELL_SHIFT)) &&
            (sub_idx == (s32)pool[i].sub_idx)) {
            return i;
        }
    }

    return -1;
}

void WorldGrid_011(s16 pos_x, s16 pos_z, u16 prop_type) {
    s32 pool_idx = WorldGrid_009(pos_x, pos_z);

    if (pool_idx != -1) {
        if (prop_type == 0U) {
            GameLoop_082((s8)pool_idx);
            return;
        }
        {
            BhWorldPropSlot *pool = BhWg_GetPropPool();
            const u32 *gfx_table = BhWg_GetPropGfxTable();

            pool[pool_idx].gfx_addr = gfx_table[prop_type];
        }
    }
}

s32 WorldGrid_012(s32 *prop_words, s16 *entity_words, s32 *out_fall_yaw) {
    void *prop_raw = prop_words;
    const BhWorldPropSlot *prop = prop_raw;
    void *entity_raw = entity_words;
    const BhWorldEntity *entity = entity_raw;
    const BhWorldArchetype *archetype = BhWg_GetArchetype(entity_words);
    f32 speed;
    s32 momentum;
    s32 prop_x;
    s32 prop_z;
    f64 proj_factor;
    s32 impact_impulse;

    if ((gBhState_0004 == BH_WG_ERA_3) &&
        ((entity->type_id == BH_WG_ENTITY_TYPE_9) || (entity->type_id == BH_WG_ENTITY_TYPE_8))) {
        return 1;
    }

    if (entity->mode_tag_0D == BH_WG_VEHICLE_MODE_TAG) {
        speed = BhWg_GetHorizSpeed(entity_words);
    } else {
        s16 raw_speed = entity->speed_fixed;
        s16 neg_speed = (s16)(-raw_speed);

        speed = (neg_speed < raw_speed) ? (f32)raw_speed : (f32)neg_speed;
    }

    momentum = (s32)((f32)archetype->mass_32 * speed);
    prop_x = (s32)prop->render.vtx[0].x;
    prop_z = (s32)prop->render.vtx[0].z;

    if ((prop->sub_idx == BH_WG_SUBQUAD_NE) || (prop->sub_idx == BH_WG_SUBQUAD_SW)) {
        f64 cos_val = (f64)(f32)coss((u16)entity->move_yaw) / BH_WG_TRIG_SCALE;

        proj_factor = (cos_val >= 0.0) ? cos_val : -cos_val;
        *out_fall_yaw = ((s32)entity->pos_x < prop_x) ? BH_WG_YAW_EAST : BH_WG_YAW_WEST;
    } else {
        f64 sin_val = (f64)(f32)sins((u16)entity->move_yaw) / BH_WG_TRIG_SCALE;

        proj_factor = (sin_val >= 0.0) ? sin_val : -sin_val;
        *out_fall_yaw = ((s32)entity->pos_z < prop_z) ? BH_WG_YAW_SOUTH : BH_WG_YAW_NORTH;
    }

    impact_impulse = (s32)(proj_factor * (f64)momentum);
    if (((impact_impulse >= BH_WG_IMPULSE_THRESH_LIGHT) && (prop->type_id == BH_WG_PROP_BILLBOARD_LIGHT)) ||
        ((impact_impulse >= BH_WG_IMPULSE_THRESH_HEAVY) && (prop->type_id == BH_WG_PROP_BILLBOARD_HEAVY))) {
        return 1;
    }

    return 0;
}
