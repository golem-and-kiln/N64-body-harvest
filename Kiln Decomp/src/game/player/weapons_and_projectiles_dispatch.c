/* Raycast hit detection, 64-bit segment-to-point distance math, blast damage dispatch, muzzle transforms, and ballistic trajectory simulation. */
#include "game_api.h"
#include "player/weapons_and_projectiles_dispatch.h"

STATIC_ASSERT(sizeof(BhWdPropVtx) == 0x10, "BhWdPropVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWdPropSlot) == 0x50, "BhWdPropSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWdBillboardScale) == 0x0C, "BhWdBillboardScale must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhWdHitResult) == 0x14, "BhWdHitResult must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhWdWaveBoxHitSlot) == 0x30, "BhWdWaveBoxHitSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWdBuildingEntry) == 0x18, "BhWdBuildingEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWdVehicleSlot) == 0x5C, "BhWdVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWdVehicleType) == 0x70, "BhWdVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWdActorSlot) == 0x50, "BhWdActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWdActorType) == 0x68, "BhWdActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWdWeakpointDef) == 0x0C, "BhWdWeakpointDef must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhWdWeaponDef) == 0x18, "BhWdWeaponDef must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWdProjectile) == 0x30, "BhWdProjectile must be 0x30 bytes");

/* Converts a 32-bit guest pointer address into a generic host pointer without plain casts. */
static void *WeaponsAnd_AddrToPtr(u32 addr) {
    BhWdAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without plain casts. */
static u32 WeaponsAnd_PtrToAddr(const void *ptr) {
    BhWdAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

/* Returns the 32-bit guest address of a WaveAnd point-hit callback without plain casts. */
static u32 WeaponsAnd_WaveCbToAddr(void (*cb)(s32, s16)) {
    BhWdAddrConv conv = { 0 };

    conv.wave_cb_fn = cb;
    return (u32)conv.addr;
}

/* Calls WeaponsAnd_001 with its real signed s32 return value (-1 when outside buildings). */
static s32 WeaponsAnd_QueryBuildingAt(s16 pos_x, s16 pos_z, s16 *out_height) {
    void *fn_raw = WeaponsAnd_001;
    BhWdBuildingQueryFn query_fn = fn_raw;

    return query_fn(pos_x, pos_z, out_height);
}

/* Calls TerrainCollision_107 with its real s16 start coordinates. */
static s32 WeaponsAnd_QueryTerrainRay(
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s32 *end_x,
    s32 *end_y,
    s32 *end_z,
    u8 *out_surface
) {
    void *fn_raw = TerrainCollision_107;
    BhWdTerrainRayFn ray_fn = fn_raw;

    return ray_fn(start_x, start_y, start_z, end_x, end_y, end_z, out_surface);
}

/* Calls AlienHarvesters_101 with its real entity-pointer argument and profile return pointer. */
static BhWdMuzzleProfile *WeaponsAnd_LookupMuzzleProfile(s16 *entity_ptr) {
    void *fn_raw = AlienHarvesters_101;
    BhWdMuzzleLookupFn lookup_fn = fn_raw;

    return lookup_fn(entity_ptr);
}

/* Packs a 32-bit signed integer into a 64-bit value split across (hi, lo) and calls WeaponsAnd_064. */
static s32 WeaponsAnd_DistSqPointToSegment2D(s32 ax, s32 az, s32 bx, s32 bz, s32 px, s32 pz) {
    return WeaponsAnd_064(
        (ax < 0) ? -1 : 0, (u32)ax,
        (az < 0) ? -1 : 0, (u32)az,
        (bx < 0) ? -1 : 0, (u32)bx,
        (bz < 0) ? -1 : 0, (u32)bz,
        (px < 0) ? -1 : 0, (u32)px,
        (pz < 0) ? -1 : 0, (u32)pz
    );
}

/* Reconstructs a signed 64-bit integer from a split (hi, lo) O32 register pair. */
static s64 WeaponsAnd_JoinS64(s32 hi, u32 lo) {
    return (s64)(((u64)(u32)hi << 32) | (u64)lo);
}

s16 *WeaponsAnd_061(
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s32 *end_x,
    s32 *end_y,
    s32 *end_z,
    f32 *out_frac
) {
    void *props_raw = &gArenaWork_0851;
    BhWdPropSlot *props = props_raw;
    void *scales_raw = &gGameData_0026;
    const BhWdBillboardScale *scales = scales_raw;
    BhWdPropSlot *candidate_prop = NULL;
    s32 best_x = *end_x;
    s32 best_z = *end_z;
    s32 found = 0;
    s32 dx_sq = Render_Routine_012((s16)(start_x - best_x));
    s32 dz_sq = Render_Routine_012((s16)(start_z - best_z));
    f32 best_dist = sqrtf((f32)(dx_sq + dz_sq));
    s16 idx;

    for (idx = BH_WD_PROP_POOL_COUNT - 1; idx >= 0; idx--) {
        BhWdPropSlot *prop = &props[idx];
        f32 hit_x;
        f32 hit_z;

        if (prop->kind_00 < BH_WD_PROP_BILLBOARD_MIN_KIND) {
            continue;
        }

        candidate_prop = prop;
        if (VehiclePhysics_085(
                (f32)prop->vtx[0].x,
                (f32)prop->vtx[0].z,
                (f32)prop->vtx[2].x,
                (f32)prop->vtx[2].z,
                (f32)start_x,
                (f32)start_z,
                (f32)best_x,
                (f32)best_z,
                &hit_x,
                &hit_z
            ) != 0) {
            s32 hit_dx_sq = Render_Routine_012((s16)((s32)((f32)start_x - hit_x)));
            s32 hit_dz_sq = Render_Routine_012((s16)((s32)((f32)start_z - hit_z)));
            f32 hit_dist = sqrtf((f32)(hit_dx_sq + hit_dz_sq));

            if (hit_dist < best_dist) {
                f32 ratio = hit_dist / best_dist;
                f32 hit_y = (ratio * (f32)(*end_y - start_y)) + (f32)start_y;
                s16 min_y = MIN(prop->vtx[3].y, prop->vtx[1].y);

                *out_frac = ratio;
                if ((f32)min_y <= hit_y) {
                    s16 max_y = MAX(prop->vtx[2].y, prop->vtx[0].y);

                    if (hit_y <= (f32)max_y) {
                        void *tex_raw = Core_Routine_055(prop->tex_id_08);
                        const u16 *tex_pixels = tex_raw;
                        f32 axis_coord = (prop->vtx[0].x == prop->vtx[2].x) ? hit_z : hit_x;
                        f32 norm_u = (f32)((f64)axis_coord * BH_WD_TEX_COORD_SCALE);
                        f32 frac_u = -(norm_u - (f32)(s32)norm_u);
                        s16 span_y = (s16)(prop->vtx[1].y - prop->vtx[0].y);
                        s32 scale_idx = (gBhState_0004 * BH_WD_ERA_BILLBOARD_STRIDE) + (s32)prop->kind_00;
                        f32 tex_s = (f32)((f64)scales[scale_idx].repeat_count * ((f64)frac_u * BH_WD_TEX_GRID_DIM));
                        s32 ground_y = PlayerControl_012((s16)(s32)hit_x, (s16)(s32)hit_z) >> BH_WD_FIXED_SHIFT;
                        f32 tex_t = (f32)(((f64)(hit_y - (f32)ground_y) * (BH_WD_TEX_GRID_DIM / (f64)span_y)) + BH_WD_TEX_MAX_INDEX);

                        if ((tex_t >= 0.0f) || ((f64)tex_t <= BH_WD_TEX_MAX_INDEX)) {
                            s16 pixel_idx = (s16)((((s32)tex_t << BH_WD_TEX_ROW_SHIFT) - ((s32)tex_s & BH_WD_TEX_DIM_MASK)) + (BH_WD_TEX_DIM_MASK));

                            if ((tex_pixels[pixel_idx] & BH_WD_TEX_SOLID_MASK) != 0) {
                                best_dist = hit_dist;
                                found = 1;
                                best_x = (s32)hit_x;
                                best_z = (s32)hit_z;
                            }
                        }
                    }
                }
            }
        }
    }

    if (found != 0) {
        s32 full_dx_sq = Render_Routine_012((s16)(start_x - *end_x));
        s32 full_dz_sq = Render_Routine_012((s16)(start_z - *end_z));
        void *cand_raw = candidate_prop;
        s16 *cand_s16 = cand_raw;

        *out_frac = best_dist / sqrtf((f32)(full_dx_sq + full_dz_sq));
        return cand_s16;
    }

    return NULL;
}

s32 WeaponsAnd_062(
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s32 *end_x,
    s32 *end_y,
    s32 *end_z,
    s32 ray_flags,
    s32 step_shift
) {
    void *hit_raw = &gArenaWork_0726;
    BhWdHitResult *hit_info = hit_raw;
    void *buildings_raw = &gBhState_0015;
    BhWdBuildingEntry *buildings = buildings_raw;
    void *wave_boxes_raw = &gArenaWork_0740;
    const BhWdWaveBoxHitSlot *wave_boxes = wave_boxes_raw;
    u32 solid_wave_cb = WeaponsAnd_WaveCbToAddr(WaveAnd_003);
    s32 cur_x = (s32)start_x << BH_WD_FIXED_SHIFT;
    s32 cur_y = (s32)start_y << BH_WD_FIXED_SHIFT;
    s32 cur_z = (s32)start_z << BH_WD_FIXED_SHIFT;
    s16 prev_cell_x = BH_WD_CELL_INVALID;
    s16 prev_cell_z = BH_WD_CELL_INVALID;
    s16 bld_top_y = 0;
    s32 cur_zone_idx = BH_WD_INDEX_NONE;
    BhWdBuildingEntry *cur_building = NULL;
    s32 delta_x = *end_x - start_x;
    s32 delta_y = *end_y - start_y;
    s32 delta_z = *end_z - start_z;
    s32 step_x = 0;
    s32 step_y = 0;
    s32 step_z = 0;
    s32 steps = 0;

    gArenaWork_0728 = 0U;

    if ((ray_flags & BH_WD_RAY_FLAG_SKIP_BILLBOARDS) == 0) {
        f32 prop_frac = 0.0f;
        s16 *prop_hit = WeaponsAnd_061(start_x, start_y, start_z, end_x, end_y, end_z, &prop_frac);

        if (prop_hit != NULL) {
            gArenaWork_0728 = WeaponsAnd_PtrToAddr(prop_hit);
            delta_x = (s32)((f32)delta_x * prop_frac);
            *end_x = start_x + delta_x;
            delta_y = (s32)((f32)delta_y * prop_frac);
            *end_y = start_y + delta_y;
            delta_z = (s32)((f32)delta_z * prop_frac);
            *end_z = start_z + delta_z;
        }
    }

    if ((delta_x == 0) && (delta_z == 0)) {
        s32 abs_y = ABS(delta_y);

        steps = abs_y >> step_shift;
        step_x = 0;
        step_y = ((delta_y < 0) ? -BH_WD_FIXED_STEP : BH_WD_FIXED_STEP) << step_shift;
        step_z = 0;
    } else {
        s32 abs_x = ABS(delta_x);
        s32 abs_z = ABS(delta_z);

        if (abs_z < abs_x) {
            steps = abs_x >> step_shift;
            if (steps != 0) {
                step_x = ((delta_x < 0) ? -BH_WD_FIXED_STEP : BH_WD_FIXED_STEP) << step_shift;
                step_y = (delta_y << BH_WD_FIXED_SHIFT) / steps;
                step_z = (delta_z << BH_WD_FIXED_SHIFT) / steps;
            }
        } else {
            steps = abs_z >> step_shift;
            if (steps != 0) {
                step_x = (delta_x << BH_WD_FIXED_SHIFT) / steps;
                step_y = (delta_y << BH_WD_FIXED_SHIFT) / steps;
                step_z = ((delta_z < 0) ? -BH_WD_FIXED_STEP : BH_WD_FIXED_STEP) << step_shift;
            }
        }
    }

    if (gArenaWork_0564 != 0) {
        gArenaWork_0547 = 0U;
    }

    while (steps > 0) {
        s32 world_x;
        s32 world_y;
        s32 world_z;
        s16 ground_y;
        s32 cell_x;
        s32 cell_z;

        steps--;
        cur_x += step_x;
        cur_y += step_y;
        cur_z += step_z;

        world_x = cur_x >> BH_WD_FIXED_SHIFT;
        world_y = cur_y >> BH_WD_FIXED_SHIFT;
        world_z = cur_z >> BH_WD_FIXED_SHIFT;

        ground_y = (s16)(PlayerControl_012((s16)world_x, (s16)world_z) >> BH_WD_FIXED_SHIFT);
        if (world_y < ground_y) {
            *end_x = world_x;
            *end_y = (s32)ground_y;
            *end_z = world_z;
            gArenaWork_0727 = BH_WD_HIT_GROUND;
            return BH_WD_HIT_GROUND;
        }

        if ((ray_flags & BH_WD_RAY_FLAG_SKIP_WAVE_BOXES) == 0) {
            s32 box_idx = WaveAnd_002((s16)world_x, (s16)world_y, (s16)world_z);

            if (box_idx != BH_WD_INDEX_NONE) {
                hit_info->pos_x = (s16)world_x;
                *end_x = (s32)hit_info->pos_x;
                hit_info->pos_y = (s16)world_y;
                *end_y = (s32)hit_info->pos_y;
                hit_info->pos_z = (s16)world_z;
                *end_z = (s32)hit_info->pos_z;
                hit_info->hit_type = (wave_boxes[box_idx].hit_cb_addr == solid_wave_cb)
                    ? BH_WD_HIT_TERRAIN_OR_WALL
                    : BH_WD_HIT_WAVE_ALT;
                hit_info->hit_target = (u32)box_idx;
                return BH_WD_HIT_WAVE_BOX;
            }
        }

        VehiclePhysics_179(1);
        cell_x = world_x >> BH_WD_FIXED_SHIFT;
        cell_z = world_z >> BH_WD_FIXED_SHIFT;
        if ((prev_cell_z == (s16)cell_z) && (prev_cell_x == (s16)cell_x)) {
            if (cur_building != NULL) {
                VehiclePhysics_180((s16)world_x, (s16)world_z, &bld_top_y, (s16)cur_zone_idx);
            }
        } else {
            cur_zone_idx = WeaponsAnd_QueryBuildingAt((s16)world_x, (s16)world_z, &bld_top_y);
            cur_building = (cur_zone_idx != BH_WD_INDEX_NONE) ? &buildings[cur_zone_idx] : NULL;
            prev_cell_x = (s16)cell_x;
            prev_cell_z = (s16)cell_z;
        }
        VehiclePhysics_179(0);

        if ((cur_building != NULL) && (cur_building->pos_y < world_y) && (world_y < bld_top_y)) {
            if (gArenaWork_0564 != 0) {
                gArenaWork_0547 = WeaponsAnd_PtrToAddr(cur_building);
            }
            hit_info->pos_x = (s16)world_x;
            *end_x = (s32)hit_info->pos_x;
            hit_info->pos_y = (s16)world_y;
            *end_y = (s32)hit_info->pos_y;
            hit_info->pos_z = (s16)world_z;
            *end_z = (s32)hit_info->pos_z;
            hit_info->hit_type = BH_WD_HIT_BUILDING;
            hit_info->hit_target = (u32)cur_zone_idx;
            return BH_WD_HIT_BUILDING;
        }

        if (((ray_flags & BH_WD_RAY_FLAG_WATER_PLANE) != 0) && (world_y < gArenaWork_0009)) {
            *end_x = world_x;
            *end_y = gArenaWork_0009;
            *end_z = world_z;
            gArenaWork_0727 = BH_WD_HIT_WATER;
            return BH_WD_HIT_WATER;
        }
    }

    if (hit_info->hit_target != 0U) {
        hit_info->pos_x = (s16)(*end_x);
        hit_info->pos_y = (s16)(*end_y);
        hit_info->pos_z = (s16)(*end_z);
        hit_info->hit_type = BH_WD_HIT_DEFAULT_FALLBACK;
        return BH_WD_HIT_VEHICLE;
    }

    return BH_WD_HIT_NONE;
}

void WeaponsAnd_063(s32 hi, s32 lo) {
    /* 64-bit self-square helper (__ll_mul(val, val)) whose return pair is unused via C prototype. */
    void *fn_raw = __osPfsUpdateCrc;
    BhWdLlMulFn ll_mul_fn = fn_raw;

    (void)ll_mul_fn(hi, lo, hi, lo);
}

s32 WeaponsAnd_064(
    s32 x0_hi,
    u32 x0_lo,
    s32 z0_hi,
    u32 z0_lo,
    s32 x1_hi,
    u32 x1_lo,
    s32 z1_hi,
    u32 z1_lo,
    s32 px_hi,
    u32 px_lo,
    s32 pz_hi,
    u32 pz_lo
) {
    s64 x0 = WeaponsAnd_JoinS64(x0_hi, x0_lo);
    s64 z0 = WeaponsAnd_JoinS64(z0_hi, z0_lo);
    s64 x1 = WeaponsAnd_JoinS64(x1_hi, x1_lo);
    s64 z1 = WeaponsAnd_JoinS64(z1_hi, z1_lo);
    s64 px = WeaponsAnd_JoinS64(px_hi, px_lo);
    s64 pz = WeaponsAnd_JoinS64(pz_hi, pz_lo);
    s64 dx = x1 - x0;
    s64 dz = z1 - z0;
    s64 len_sq = (dx * dx) + (dz * dz);

    if (len_sq == 0) {
        s64 pdx = px - x0;
        s64 pdz = pz - z0;

        return (s32)(u32)((pdx * pdx) + (pdz * pdz));
    }

    {
        s64 cross = ((pz - z0) * dx) - ((px - x0) * dz);

        return (s32)(u32)((cross * cross) / len_sq);
    }
}

void WeaponsAnd_065(
    s16 *ignore_entity,
    s16 start_x,
    s32 start_y,
    s16 start_z,
    s32 *end_x,
    s32 *end_y,
    s32 *end_z
) {
    void *hit_raw = &gArenaWork_0726;
    BhWdHitResult *hit_info = hit_raw;
    void *ignore_raw = ignore_entity;
    void *active_indices_raw = &gArenaWork_0535;
    const u8 *active_indices = active_indices_raw;
    void *vehicles_raw = &gBhState_0011;
    BhWdVehicleSlot *vehicles = vehicles_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWdVehicleType *vehicle_types = vtypes_raw;
    void *actors_end_raw = &gBhState_0443;
    BhWdActorSlot *actors_end = actors_end_raw;
    void *atypes_raw = &gArenaWork_0010;
    const BhWdActorType *actor_types = atypes_raw;
    void *weakpoints_raw = &gGameData_0365;
    const BhWdWeakpointDef *weakpoints = weakpoints_raw;
    s32 best_dist_sq = BH_WD_DIST_INF;
    s32 best_perp_sq = 0;
    s32 best_radius_sq = 0;
    s16 min_x;
    s16 max_x;
    s16 min_z;
    s16 max_z;
    s32 dx_q;
    s32 dy_q;
    s32 dz_q;
    f32 ray_len_sq;
    s32 exact_hit;
    s32 idx;

    if (start_x < *end_x) {
        min_x = (s16)(start_x - BH_WD_BBOX_PAD);
        max_x = (s16)(*end_x + BH_WD_BBOX_PAD);
    } else {
        min_x = (s16)(*end_x - BH_WD_BBOX_PAD);
        max_x = (s16)(start_x + BH_WD_BBOX_PAD);
    }

    if (start_z < *end_z) {
        min_z = (s16)(start_z - BH_WD_BBOX_PAD);
        max_z = (s16)(*end_z + BH_WD_BBOX_PAD);
    } else {
        min_z = (s16)(*end_z - BH_WD_BBOX_PAD);
        max_z = (s16)(start_z + BH_WD_BBOX_PAD);
    }

    if (gArenaWork_0564 != 0) {
        gArenaWork_0546 = 0U;
        gArenaWork_0548 = 0U;
        gArenaWork_0549 = 0U;
    }

    dx_q = (start_x - *end_x) >> BH_WD_DIST_SHIFT;
    dy_q = (start_y - *end_y) >> BH_WD_DIST_SHIFT;
    dz_q = (start_z - *end_z) >> BH_WD_DIST_SHIFT;
    ray_len_sq = (f32)((dx_q * dx_q) + (dy_q * dy_q) + (dz_q * dz_q));

    if (ray_len_sq == 0.0f) {
        return;
    }

    exact_hit = 0;

    if ((gBhState_0004 != BH_WD_ERA_SPECIAL) || (ignore_raw != WeaponsAnd_AddrToPtr(gBhState_0019))) {
        for (idx = (s32)gArenaWork_0543 - 1; idx >= 0; idx--) {
            BhWdVehicleSlot *veh = &vehicles[active_indices[idx]];
            const BhWdVehicleType *vtype = &vehicle_types[veh->type_id];
            void *veh_raw = veh;
            s32 perp_sq = 0;
            s32 hit_matched = 0;

            if ((veh_raw == ignore_raw) || (veh->pos_x < min_x) || (veh->pos_x > max_x) ||
                (veh->pos_z < min_z) || (veh->pos_z > max_z)) {
                continue;
            }

            if ((dx_q == 0) && (dz_q == 0)) {
                if ((veh->pos_y + vtype->height_38) >= *end_y) {
                    s16 *veh_s16 = veh_raw;

                    VehiclePhysics_074(veh_s16);
                    if (VehiclePhysics_076(start_x, start_z) != 0) {
                        hit_info->pos_x = start_x;
                        hit_info->pos_z = start_z;
                        hit_info->pos_y = (s16)(veh->pos_y + vtype->height_38);
                        exact_hit = 1;
                        hit_matched = 1;
                    }
                }
            } else {
                perp_sq = WeaponsAnd_DistSqPointToSegment2D(
                    start_x, start_z, *end_x, *end_z, veh->pos_x, veh->pos_z
                );
                if (perp_sq < vtype->radius_sq_08) {
                    u32 shape = vtype->shape_flags_16 & BH_WD_SHAPE_MASK;

                    switch (shape) {
                    case BH_WD_SHAPE_SPHERE:
                        {
                            s32 span_x = ABS(start_x - *end_x);
                            s32 span_z = ABS(start_z - *end_z);
                            s32 vert_sq = (span_z < span_x)
                                ? WeaponsAnd_DistSqPointToSegment2D(
                                      start_x, start_y, *end_x, *end_y, veh->pos_x, veh->pos_y
                                  )
                                : WeaponsAnd_DistSqPointToSegment2D(
                                      start_z, start_y, *end_z, *end_y, veh->pos_z, veh->pos_y
                                  );

                            if (vert_sq <= vtype->radius_sq_08) {
                                hit_info->hit_type = BH_WD_HIT_NONE;
                                hit_matched = 1;
                            }
                        }
                        break;

                    case BH_WD_SHAPE_CYLINDER:
                        {
                            s32 vx = (start_x - veh->pos_x) >> BH_WD_DIST_SHIFT;
                            s32 vy = (start_y - veh->pos_y) >> BH_WD_DIST_SHIFT;
                            s32 vz = (start_z - veh->pos_z) >> BH_WD_DIST_SHIFT;
                            f32 frac = sqrtf((f32)((vx * vx) + (vy * vy) + (vz * vz)) / ray_len_sq);
                            s32 hit_y = (s32)((frac * (f32)(*end_y - start_y)) + (f32)start_y);

                            if ((hit_y >= veh->pos_y) && (hit_y <= (veh->pos_y + vtype->height_38))) {
                                hit_info->hit_type = BH_WD_HIT_NONE;
                                hit_matched = 1;
                            }
                        }
                        break;

                    case BH_WD_SHAPE_OBB:
                        {
                            s16 obb_x = (s16)(*end_x);
                            s16 obb_z = (s16)(*end_z);
                            s16 *veh_s16 = veh_raw;

                            if (VehiclePhysics_078(start_x, start_z, &obb_x, &obb_z, veh_s16) != 0) {
                                s32 obb_dx = (start_x - obb_x) >> BH_WD_DIST_SHIFT;
                                s32 obb_dz = (start_z - obb_z) >> BH_WD_DIST_SHIFT;
                                f32 frac = sqrtf((f32)((obb_dx * obb_dx) + (obb_dz * obb_dz)) / ray_len_sq);
                                s32 hit_y = (s32)((frac * (f32)(*end_y - start_y)) + (f32)start_y);

                                if ((hit_y >= veh->pos_y) && (hit_y <= (veh->pos_y + vtype->height_38))) {
                                    hit_info->pos_x = obb_x;
                                    hit_info->pos_y = (s16)hit_y;
                                    hit_info->pos_z = obb_z;
                                    exact_hit = 1;
                                    hit_matched = 1;
                                }
                            }
                        }
                        break;

                    default:
                        hit_matched = 1;
                        break;
                    }
                }
            }

            if (hit_matched != 0) {
                s32 cand_dx = (start_x - veh->pos_x) >> BH_WD_DIST_SHIFT;
                s32 cand_dy = (start_y - veh->pos_y) >> BH_WD_DIST_SHIFT;
                s32 cand_dz = (start_z - veh->pos_z) >> BH_WD_DIST_SHIFT;
                f32 cand_dist_sq = (f32)((cand_dx * cand_dx) + (cand_dy * cand_dy) + (cand_dz * cand_dz));

                if (cand_dist_sq < (f32)best_dist_sq) {
                    best_perp_sq = perp_sq;
                    if (gArenaWork_0564 != 0) {
                        gArenaWork_0546 = WeaponsAnd_PtrToAddr(veh);
                    }
                    best_radius_sq = vtype->radius_sq_08;
                    best_dist_sq = (s32)cand_dist_sq;
                    if (hit_info->hit_type == BH_WD_HIT_NONE) {
                        hit_info->pos_x = veh->pos_x;
                        hit_info->pos_y = veh->pos_y;
                        hit_info->pos_z = veh->pos_z;
                        exact_hit = 0;
                    }
                    hit_info->hit_target = WeaponsAnd_PtrToAddr(veh);
                    hit_info->hit_type = BH_WD_HIT_VEHICLE;
                }
            }
        }
    }

    for (idx = 0; idx <= BH_WD_ACTOR_POOL_LAST; idx++) {
        BhWdActorSlot *actor = actors_end - idx;
        void *actor_raw = actor;
        s16 *actor_s16 = actor_raw;
        const BhWdActorType *atype;
        s32 perp_sq;
        s32 actor_dx;
        s32 actor_dy;
        s32 actor_dz;
        f32 actor_dist_sq;

        if ((actor_raw == ignore_raw) || (WeaponsAnd_044(actor_s16) == 0)) {
            continue;
        }
        if ((WeaponsAnd_043(actor_s16) != 0) && (WeaponsAnd_043(ignore_entity) != 0)) {
            continue;
        }
        if ((actor->pos_x < min_x) || (actor->pos_x > max_x) ||
            (actor->pos_z < min_z) || (actor->pos_z > max_z)) {
            continue;
        }

        atype = &actor_types[actor->type_id];
        perp_sq = WeaponsAnd_DistSqPointToSegment2D(
            start_x, start_z, *end_x, *end_z, actor->pos_x, actor->pos_z
        );
        if (perp_sq >= atype->radius_sq_08) {
            continue;
        }

        if ((atype->shape_flags_16 & BH_WD_SHAPE_MASK) == BH_WD_SHAPE_SPHERE) {
            s32 span_x = ABS(start_x - *end_x);
            s32 span_z = ABS(start_z - *end_z);
            s32 vert_sq = (span_z < span_x)
                ? WeaponsAnd_DistSqPointToSegment2D(
                      start_x, start_y, *end_x, *end_y, actor->pos_x, actor->pos_y
                  )
                : WeaponsAnd_DistSqPointToSegment2D(
                      start_z, start_y, *end_z, *end_y, actor->pos_z, actor->pos_y
                  );

            if (vert_sq > atype->radius_sq_08) {
                continue;
            }
        }

        actor_dx = (start_x - actor->pos_x) >> BH_WD_DIST_SHIFT;
        actor_dy = (start_y - actor->pos_y) >> BH_WD_DIST_SHIFT;
        actor_dz = (start_z - actor->pos_z) >> BH_WD_DIST_SHIFT;

        if ((atype->shape_flags_16 & BH_WD_SHAPE_MASK) == BH_WD_SHAPE_CYLINDER) {
            f32 frac = sqrtf((f32)((actor_dx * actor_dx) + (actor_dy * actor_dy) + (actor_dz * actor_dz)) / ray_len_sq);
            s32 hit_y = (s32)((frac * (f32)(*end_y - start_y)) + (f32)start_y);
            s16 min_y = actor->pos_y;

            if ((atype->shape_flags_16 & BH_WD_SHAPE_FLAG_CENTER_Y) != 0) {
                min_y = (s16)(min_y - atype->height_38);
            }
            if ((hit_y < (min_y - BH_WD_ACTOR_Y_PAD)) || (hit_y > (actor->pos_y + atype->height_38 + BH_WD_ACTOR_Y_PAD))) {
                continue;
            }
        }

        actor_dist_sq = (f32)((actor_dx * actor_dx) + (actor_dy * actor_dy) + (actor_dz * actor_dz));
        if (actor_dist_sq >= (f32)best_dist_sq) {
            continue;
        }

        if (gArenaWork_0564 != 0) {
            gArenaWork_0548 = WeaponsAnd_PtrToAddr(actor);
            gArenaWork_0546 = 0U;
        }
        best_radius_sq = atype->radius_sq_08;
        best_perp_sq = perp_sq;
        best_dist_sq = (s32)actor_dist_sq;
        hit_info->pos_x = actor->pos_x;
        hit_info->pos_y = actor->pos_y;
        hit_info->pos_z = actor->pos_z;
        gArenaWork_0728 = WeaponsAnd_PtrToAddr(actor);
        hit_info->hit_type = BH_WD_HIT_ACTOR;

        if (atype->weakpoint_idx_5A != BH_WD_INDEX_NONE) {
            const BhWdWeakpointDef *wp = &weakpoints[atype->weakpoint_idx_5A];
            s32 wp_x;
            s32 wp_y;
            s32 wp_z;
            s32 wp_rad_sq;

            WeaponsAnd_070(actor_s16, wp->off_x, wp->off_y, wp->off_z, &wp_x, &wp_y, &wp_z);
            wp_rad_sq = wp->radius * wp->radius;
            if ((f32)WeaponsAnd_DistSqPointToSegment2D(start_x, start_z, *end_x, *end_z, wp_x, wp_z) < (f32)wp_rad_sq) {
                s32 span_x = ABS(start_x - *end_x);
                s32 span_z = ABS(start_z - *end_z);
                s32 wp_vert_sq = (span_z < span_x)
                    ? WeaponsAnd_DistSqPointToSegment2D(start_x, start_y, *end_x, *end_y, wp_x, wp_y)
                    : WeaponsAnd_DistSqPointToSegment2D(start_z, start_y, *end_z, *end_y, wp_z, wp_y);

                if (wp_vert_sq < wp_rad_sq) {
                    s32 wp_dx = (start_x - wp_x) >> BH_WD_DIST_SHIFT;
                    s32 wp_dy = (start_y - wp_y) >> BH_WD_DIST_SHIFT;
                    s32 wp_dz = (start_z - wp_z) >> BH_WD_DIST_SHIFT;

                    if (((wp_dx * wp_dx) + (wp_dy * wp_dy) + (wp_dz * wp_dz)) < best_dist_sq) {
                        if (gArenaWork_0564 != 0) {
                            gArenaWork_0549 = WeaponsAnd_PtrToAddr(actor);
                        }
                        hit_info->hit_type = BH_WD_HIT_WEAKPOINT;
                        osSyncPrintf("hit weakpoint!\n");
                    }
                }
            }
        }
    }

    if ((best_dist_sq != BH_WD_DIST_INF) && (exact_hit == 0)) {
        s32 hit_dx = (start_x - hit_info->pos_x) >> BH_WD_DIST_SHIFT;
        s32 hit_dy = (start_y - hit_info->pos_y) >> BH_WD_DIST_SHIFT;
        s32 hit_dz = (start_z - hit_info->pos_z) >> BH_WD_DIST_SHIFT;
        f32 center_proj_sq = (f32)(((hit_dx * hit_dx) + (hit_dy * hit_dy) + (hit_dz * hit_dz)) - (best_perp_sq >> BH_WD_SPHERE_RADIUS_SHIFT));
        s32 full_dx = (start_x - *end_x) >> BH_WD_DIST_SHIFT;
        s32 full_dy = (start_y - *end_y) >> BH_WD_DIST_SHIFT;
        s32 full_dz = (start_z - *end_z) >> BH_WD_DIST_SHIFT;
        f32 ray_frac = (center_proj_sq < BH_WD_SPHERE_MIN_DIST_SQ)
            ? 1.0f
            : sqrtf(center_proj_sq / (f32)((full_dx * full_dx) + (full_dy * full_dy) + (full_dz * full_dz)));

        hit_info->pos_x = (s16)(s32)((f32)start_x - ((f32)(full_dx << BH_WD_DIST_SHIFT) * ray_frac));
        hit_info->pos_y = (s16)(s32)((f32)start_y - ((f32)(full_dy << BH_WD_DIST_SHIFT) * ray_frac));
        hit_info->pos_z = (s16)(s32)((f32)start_z - ((f32)(full_dz << BH_WD_DIST_SHIFT) * ray_frac));

        if (center_proj_sq > BH_WD_SPHERE_MIN_DIST_SQ) {
            f32 pullback = sqrtf((f32)((best_radius_sq - best_perp_sq) >> BH_WD_SPHERE_RADIUS_SHIFT) / center_proj_sq);

            hit_info->pos_x = (s16)(s32)((f32)hit_info->pos_x + ((f32)(start_x - hit_info->pos_x) * pullback));
            hit_info->pos_z = (s16)(s32)((f32)hit_info->pos_z + ((f32)(start_z - hit_info->pos_z) * pullback));
        }
    }

    if (best_dist_sq != BH_WD_DIST_INF) {
        *end_x = (s32)hit_info->pos_x;
        *end_y = (s32)hit_info->pos_y;
        *end_z = (s32)hit_info->pos_z;
    }
}

s32 WeaponsAnd_066(
    s16 *ignore_entity,
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s16 target_x,
    s16 target_y,
    s16 target_z,
    s32 *out_target
) {
    void *hit_raw = &gArenaWork_0726;
    BhWdHitResult *hit_info = hit_raw;
    s32 end_x = (s32)target_x;
    s32 end_y = (s32)target_y;
    s32 end_z = (s32)target_z;
    u8 surface_type = 0;
    s32 world_hit;

    *out_target = 0;
    world_hit = WeaponsAnd_062(
        start_x, start_y, start_z, &end_x, &end_y, &end_z, 0, BH_WD_PROBE_SHIFT_VEHICLE
    );
    if (world_hit != BH_WD_HIT_NONE) {
        return world_hit;
    }

    end_x = (s32)target_x;
    end_y = (s32)target_y;
    end_z = (s32)target_z;
    if (WeaponsAnd_QueryTerrainRay(start_x, start_y, start_z, &end_x, &end_y, &end_z, &surface_type) != 0) {
        return BH_WD_QUERY_HIT_TERRAIN;
    }

    hit_info->hit_type = BH_WD_HIT_NONE;
    end_x = (s32)target_x;
    end_y = (s32)target_y;
    end_z = (s32)target_z;
    WeaponsAnd_065(ignore_entity, start_x, (s32)start_y, start_z, &end_x, &end_y, &end_z);

    switch (hit_info->hit_type) {
    case BH_WD_HIT_VEHICLE:
        *out_target = (s32)hit_info->hit_target;
        return BH_WD_QUERY_HIT_VEHICLE;

    case BH_WD_HIT_ACTOR:
    case BH_WD_HIT_WEAKPOINT:
        *out_target = (s32)hit_info->hit_target;
        return BH_WD_QUERY_HIT_ACTOR;

    default:
        return BH_WD_HIT_NONE;
    }
}

void WeaponsAnd_067(
    s16 *weapon_def_ptr,
    s16 *ignore_entity,
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s32 end_x,
    s32 end_y,
    s32 end_z
) {
    void *hit_raw = &gArenaWork_0726;
    BhWdHitResult *hit_info = hit_raw;
    void *wdef_raw = weapon_def_ptr;
    const BhWdWeaponDef *weapon_def = wdef_raw;
    void *ent_raw = ignore_entity;
    const BhWdEntityView *entity = ent_raw;
    u8 surface_type = 0;
    s32 ray_flags;
    s32 step_shift;

    hit_info->hit_target = 0U;
    hit_info->hit_type = BH_WD_HIT_MISS_END;
    hit_info->pos_x = (s16)end_x;
    hit_info->pos_y = (s16)end_y;
    hit_info->pos_z = (s16)end_z;

    if (WeaponsAnd_QueryTerrainRay(start_x, start_y, start_z, &end_x, &end_y, &end_z, &surface_type) != 0) {
        hit_info->hit_type = BH_WD_HIT_TERRAIN_RAY;
        hit_info->pos_x = (s16)end_x;
        hit_info->pos_y = (s16)end_y;
        hit_info->pos_z = (s16)end_z;
        hit_info->surface_type = surface_type;
    }

    hit_info->pos_x = (s16)end_x;
    hit_info->pos_y = (s16)end_y;
    hit_info->pos_z = (s16)end_z;
    if (((end_x - start_x) | (end_y - start_y) | (end_z - start_z)) == 0) {
        hit_info->hit_type = BH_WD_HIT_ZERO_LEN;
        return;
    }

    ray_flags = (((weapon_def->flags_08 >> BH_WD_FIXED_SHIFT) & BH_WD_RAY_FLAG_WATER_PLANE) == 0)
        ? BH_WD_RAY_FLAG_WATER_PLANE
        : 0;
    step_shift = (entity->mode_tag_0C == BH_WD_TAG_VEHICLE)
        ? BH_WD_PROBE_SHIFT_VEHICLE
        : BH_WD_PROBE_SHIFT_DEFAULT;

    WeaponsAnd_062(start_x, start_y, start_z, &end_x, &end_y, &end_z, ray_flags, step_shift);

    hit_info->pos_x = (s16)end_x;
    hit_info->pos_y = (s16)end_y;
    hit_info->pos_z = (s16)end_z;
    if (((end_x - start_x) | (end_y - start_y) | (end_z - start_z)) == 0) {
        hit_info->hit_type = BH_WD_HIT_ZERO_LEN;
        return;
    }

    WeaponsAnd_065(ignore_entity, start_x, (s32)start_y, start_z, &end_x, &end_y, &end_z);
}

void WeaponsAnd_068(s16 blast_x, s16 blast_z, s16 weapon_id) {
    void *active_indices_raw = &gArenaWork_0535;
    const u8 *active_indices = active_indices_raw;
    void *vehicles_raw = &gBhState_0011;
    BhWdVehicleSlot *vehicles = vehicles_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWdVehicleType *vehicle_types = vtypes_raw;
    void *actors_end_raw = &gBhState_0443;
    BhWdActorSlot *actors_end = actors_end_raw;
    void *atypes_raw = &gArenaWork_0010;
    const BhWdActorType *actor_types = atypes_raw;
    void *weapons_raw = &gGameData_0348;
    const BhWdWeaponDef *weapons = weapons_raw;
    void *buildings_raw = &gBhState_0015;
    BhWdBuildingEntry *buildings = buildings_raw;
    const BhWdWeaponDef *weapon = &weapons[weapon_id];
    s16 zone_idx;
    s32 idx;

    for (idx = (s32)gArenaWork_0543 - 1; idx >= 0; idx--) {
        BhWdVehicleSlot *veh = &vehicles[active_indices[idx]];
        const BhWdVehicleType *vtype = &vehicle_types[veh->type_id];
        s32 dx_sq = Render_Routine_012((s16)(veh->pos_x - blast_x));
        s32 dz_sq = Render_Routine_012((s16)(veh->pos_z - blast_z));

        if ((dx_sq + dz_sq) < vtype->radius_sq_08) {
            void *veh_raw = veh;
            s16 *veh_s16 = veh_raw;

            WeaponsAnd_057(veh_s16, weapon->damage_02, blast_x, blast_z);
        }
    }

    for (idx = 0; idx <= BH_WD_ACTOR_POOL_LAST; idx++) {
        BhWdActorSlot *actor = actors_end - idx;
        void *actor_raw = actor;
        s16 *actor_s16 = actor_raw;

        if (WeaponsAnd_044(actor_s16) != 0) {
            const BhWdActorType *atype = &actor_types[actor->type_id];
            s32 dx_sq = Render_Routine_012((s16)(actor->pos_x - blast_x));
            s32 dz_sq = Render_Routine_012((s16)(actor->pos_z - blast_z));

            if ((dx_sq + dz_sq) < atype->radius_sq_08) {
                WeaponsAnd_057(actor_s16, weapon->damage_02, blast_x, blast_z);
            }
        }
    }

    zone_idx = VehiclePhysics_174((s8)(blast_x >> BH_WD_FIXED_SHIFT), (s8)(blast_z >> BH_WD_FIXED_SHIFT));
    if ((zone_idx != BH_WD_INDEX_NONE) &&
        (gArenaWork_0547 == WeaponsAnd_PtrToAddr(&buildings[zone_idx])) &&
        (VehiclePhysics_154((u8)zone_idx, (s32)weapon->damage_02 >> BH_WD_BLDG_DAMAGE_SHIFT) != 0)) {
        gArenaWork_0252 = BH_WD_BLAST_BLDG_HIT_STATE;
    }

    WeaponsAnd_054(
        blast_x,
        AlienHarvesters_086(blast_x, blast_z),
        blast_z,
        (s32)weapon->damage_02,
        (s32)weapon->fx_param_04,
        NULL
    );
}

void WeaponsAnd_069(s16 *entity_ptr, s16 hit_yaw, s16 knock_kind, s16 impulse) {
    void *ent_raw = entity_ptr;
    BhWdEntityView *entity = ent_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWdVehicleType *vehicle_types = vtypes_raw;
    u8 type_id = entity->type_id;
    s16 scaled_impulse = (s16)(impulse / (((s32)vehicle_types[type_id].armor_32 >> BH_WD_KNOCKBACK_ARMOR_SHIFT) + 1));
    u16 knock_angle;
    f64 fixed_vel;

    if (type_id == 0U) {
        scaled_impulse = (s16)(scaled_impulse >> BH_WD_DIST_SHIFT);
    }
    if (scaled_impulse > BH_WD_KNOCKBACK_MAX) {
        scaled_impulse = BH_WD_KNOCKBACK_MAX;
    }

    VehiclePhysics_035(entity_ptr, (u16)hit_yaw, knock_kind, (f32)scaled_impulse);

    knock_angle = (u16)(((entity->yaw - hit_yaw) + BH_WD_KNOCKBACK_ANGLE_FLIP) & BH_WD_KNOCKBACK_ANGLE_MASK);
    fixed_vel = (f64)((s32)scaled_impulse << BH_WD_FIXED_SHIFT);
    entity->knock_vel_x = (s16)(s32)(-((f64)(f32)coss(knock_angle) / BH_WD_TRIG_HALF_SCALE) * fixed_vel);
    entity->flags_20 = (u16)(entity->flags_20 | BH_WD_ENTITY_FLAG_KNOCKBACK);
    entity->knock_vel_z = (s16)(s32)(-((f64)(f32)sins(knock_angle) / BH_WD_TRIG_HALF_SCALE) * fixed_vel);
}

void WeaponsAnd_070(
    s16 *entity_ptr,
    s16 local_x,
    s16 local_y,
    s16 local_z,
    s32 *out_x,
    s32 *out_y,
    s32 *out_z
) {
    void *ent_raw = entity_ptr;
    const BhWdTransformEntity *entity = ent_raw;
    s16 local_vec[3];
    s16 rot_vec[3];
    s32 world_offset[3];

    local_vec[0] = local_x;
    local_vec[1] = local_y;
    local_vec[2] = local_z;

    rot_vec[0] = (s16)(BH_WD_RIGHT_ANGLE - entity->yaw);
    rot_vec[1] = (s16)(-entity->rot_x);
    rot_vec[2] = entity->rot_z;

    if (entity->mode_tag_0D != BH_WD_TAG_VEHICLE) {
        rot_vec[1] = (s16)(rot_vec[1] + entity->turret_pitch);
        rot_vec[2] = (s16)(rot_vec[2] + entity->turret_yaw);
    }

    Render_Routine_008(local_vec, world_offset, rot_vec);
    *out_x = world_offset[0] + entity->pos_x;
    *out_y = world_offset[1] + entity->pos_y;
    *out_z = world_offset[2] + entity->pos_z;
}

void WeaponsAnd_071(s16 *entity_ptr, s32 weapon_slot, s32 *out_x, s32 *out_y, s32 *out_z) {
    void *ent_raw = entity_ptr;
    const BhWdEntityView *entity = ent_raw;
    const BhWdMuzzleProfile *profile = WeaponsAnd_LookupMuzzleProfile(entity_ptr);
    f32 off_x;
    f32 off_y;
    f32 off_z;

    if (weapon_slot == 0) {
        if ((gArenaWork_0564 == 0) && (gBhState_0004 == BH_WD_ERA_SIBERIA) && (entity->type_id == BH_WD_ACTOR_TYPE_JITTER)) {
            off_x = (f32)(((Core_Routine_037() % BH_WD_MUZZLE_JITTER_MOD) * BH_WD_MUZZLE_JITTER_STEP) - BH_WD_MUZZLE_JITTER_BIAS);
        } else {
            off_x = (f32)profile->primary.x;
        }
        off_y = (f32)profile->primary.y;
        off_z = (f32)profile->primary.z;
    } else {
        off_x = (f32)profile->secondary.x;
        off_y = (f32)profile->secondary.y;
        off_z = (f32)profile->secondary.z;
    }

    WeaponsAnd_070(entity_ptr, (s16)(s32)off_x, (s16)(s32)off_y, (s16)(s32)off_z, out_x, out_y, out_z);
}

void WeaponsAnd_072(void *proj_ptr, s32 record_arc) {
    void *proj_raw = proj_ptr;
    BhWdProjectile *proj = proj_raw;
    void *proj_pool_raw = &gArenaWork_0721;
    BhWdProjectile *proj_pool = proj_pool_raw;
    void *weapons_raw = &gGameData_0348;
    const BhWdWeaponDef *weapons = weapons_raw;
    void *trail_raw = &gArenaWork_0735;
    Vec3s *trail = trail_raw;
    void *hit_raw = &gArenaWork_0726;
    BhWdHitResult *hit_info = hit_raw;
    void *arc_end_raw = &gArenaWork_0586;
    Vec3s *arc_end = arc_end_raw;
    void *active_indices_raw = &gArenaWork_0535;
    const u8 *active_indices = active_indices_raw;
    void *vehicles_raw = &gBhState_0011;
    BhWdVehicleSlot *vehicles = vehicles_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWdVehicleType *vehicle_types = vtypes_raw;
    void *buildings_raw = &gBhState_0015;
    BhWdBuildingEntry *buildings = buildings_raw;
    void *actors_end_raw = &gBhState_0443;
    BhWdActorSlot *actors_end = actors_end_raw;
    void *atypes_raw = &gArenaWork_0010;
    const BhWdActorType *actor_types = atypes_raw;
    void *wave_boxes_raw = &gArenaWork_0740;
    const BhWdWaveBoxHitSlot *wave_boxes = wave_boxes_raw;
    u32 solid_wave_cb = WeaponsAnd_WaveCbToAddr(WaveAnd_003);
    const BhWdWeaponDef *weapon = &weapons[proj->weapon_id];
    s32 tick = 0;
    s32 idx;

    for (idx = BH_WD_TRAIL_POINT_COUNT - 1; idx >= 0; idx--) {
        trail[idx].x = BH_WD_TRAIL_SENTINEL;
    }

    gArenaWork_0031 |= BH_WD_PROJ_ACTIVE_FLAG;
    gArenaWork_0548 = 0U;
    gArenaWork_0547 = 0U;
    gArenaWork_0546 = 0U;

    while (TRUE) {
        s32 trail_idx = tick >> 1;
        s16 ground_y;
        s32 weapon_flags_hi;
        s32 box_idx;
        s32 hit_found = 0;

        if ((f64)proj->step_scale < 1.0) {
            proj->step_scale = (f32)((f64)proj->step_scale + BH_WD_PROJ_STEP_INC);
        }

        if (trail_idx < BH_WD_TRAIL_POINT_COUNT) {
            trail[trail_idx].x = (s16)(s32)proj->pos.x;
            trail[trail_idx].y = (s16)(s32)proj->pos.y;
            trail[trail_idx].z = (s16)(s32)proj->pos.z;
        }

        proj->pos.x += proj->vel.x * proj->step_scale;
        proj->pos.y += proj->vel.y * proj->step_scale;
        proj->vel.y -= BH_WD_PROJ_GRAVITY;
        proj->pos.z += proj->vel.z * proj->step_scale;
        if (proj->vel.y > BH_WD_PROJ_MAX_VEL_Y) {
            proj->vel.y = BH_WD_PROJ_MAX_VEL_Y;
        }

        ground_y = (s16)(PlayerControl_012((s16)(s32)proj->pos.x, (s16)(s32)proj->pos.z) >> BH_WD_FIXED_SHIFT);
        if (proj->pos.y < (f32)ground_y) {
            proj->pos.y = (f32)ground_y;
            hit_info->hit_type = BH_WD_HIT_GROUND;
            break;
        }

        weapon_flags_hi = weapon->flags_08 >> BH_WD_FIXED_SHIFT;
        if (((weapon_flags_hi & BH_WD_RAY_FLAG_WATER_PLANE) == 0) && (proj->pos.y < (f32)gArenaWork_0009)) {
            proj->pos.y = (f32)gArenaWork_0009;
            hit_info->hit_type = BH_WD_HIT_WATER;
            break;
        }
        if (((weapon_flags_hi & BH_WD_WEAPON_FLAG_CEILING) != 0) && ((f32)gArenaWork_0009 < proj->pos.y)) {
            proj->pos.y = (f32)gArenaWork_0009;
            hit_info->hit_type = BH_WD_HIT_CEILING;
            break;
        }

        if (TerrainCollision_104((s16)(s32)proj->pos.x, (s16)(s32)proj->pos.z, 0) != 0) {
            hit_info->hit_type = BH_WD_HIT_TERRAIN_OR_WALL;
            break;
        }

        box_idx = WaveAnd_002((s16)(s32)proj->pos.x, (s16)(s32)proj->pos.y, (s16)(s32)proj->pos.z);
        if (box_idx != BH_WD_INDEX_NONE) {
            hit_info->hit_type = (wave_boxes[box_idx].hit_cb_addr == solid_wave_cb)
                ? BH_WD_HIT_TERRAIN_OR_WALL
                : BH_WD_HIT_WAVE_ALT;
            hit_info->hit_target = (u32)box_idx;
            break;
        }

        for (idx = (s32)gArenaWork_0543 - 1; idx >= 0; idx--) {
            BhWdVehicleSlot *veh = &vehicles[active_indices[idx]];
            const BhWdVehicleType *vtype = &vehicle_types[veh->type_id];
            s32 dy_sq = Render_Routine_012((s16)(s32)((f32)veh->pos_y - proj->pos.y));
            s32 dx_sq = Render_Routine_012((s16)(s32)((f32)veh->pos_x - proj->pos.x));
            s32 dz_sq = Render_Routine_012((s16)(s32)((f32)veh->pos_z - proj->pos.z));

            if (((dx_sq + dy_sq + dz_sq) < vtype->radius_sq_08) &&
                (WeaponsAnd_PtrToAddr(veh) != proj->owner_addr)) {
                hit_info->hit_type = BH_WD_HIT_VEHICLE;
                gArenaWork_0546 = WeaponsAnd_PtrToAddr(veh);
                hit_found = 1;
                break;
            }
        }
        if (hit_found != 0) {
            break;
        }

        {
            s16 bld_top_y = 0;
            s32 zone_idx = WeaponsAnd_QueryBuildingAt((s16)(s32)proj->pos.x, (s16)(s32)proj->pos.z, &bld_top_y);

            if (zone_idx != BH_WD_INDEX_NONE) {
                BhWdBuildingEntry *building = &buildings[zone_idx];
                s32 proj_y = (s32)proj->pos.y;

                if ((building->pos_y < proj_y) && (proj_y < bld_top_y)) {
                    if (gArenaWork_0564 != 0) {
                        gArenaWork_0547 = WeaponsAnd_PtrToAddr(building);
                    }
                    hit_info->hit_type = BH_WD_HIT_BUILDING;
                    break;
                }
            }
        }

        for (idx = 0; idx <= BH_WD_ACTOR_POOL_LAST; idx++) {
            BhWdActorSlot *actor = actors_end - idx;
            void *actor_raw = actor;
            s16 *actor_s16 = actor_raw;

            if (WeaponsAnd_044(actor_s16) != 0) {
                const BhWdActorType *atype = &actor_types[actor->type_id];
                s32 dy_sq = Render_Routine_012((s16)(s32)((f32)actor->pos_y - proj->pos.y));
                s32 dx_sq = Render_Routine_012((s16)(s32)((f32)actor->pos_x - proj->pos.x));
                s32 dz_sq = Render_Routine_012((s16)(s32)((f32)actor->pos_z - proj->pos.z));

                if (((dx_sq + dy_sq + dz_sq) < atype->radius_sq_08) &&
                    (WeaponsAnd_PtrToAddr(actor) != proj->owner_addr) &&
                    ((f32)actor->pos_y < proj->pos.y) &&
                    (proj->pos.y < (f32)(actor->pos_y + atype->height_38))) {
                    hit_info->hit_type = BH_WD_HIT_ACTOR;
                    gArenaWork_0548 = WeaponsAnd_PtrToAddr(actor);
                    hit_found = 1;
                    break;
                }
            }
        }
        if (hit_found != 0) {
            break;
        }

        tick++;
    }

    hit_info->pos_x = (s16)(s32)proj->pos.x;
    hit_info->pos_y = (s16)(s32)proj->pos.y;
    hit_info->pos_z = (s16)(s32)proj->pos.z;
    if (record_arc != 0) {
        arc_end->x = (s16)(s32)proj->pos.x;
        arc_end->y = (s16)(s32)proj->pos.y;
        arc_end->z = (s16)(s32)proj->pos.z;
        gArenaWork_0587 = (s16)tick;
    }

    WeaponsAnd_050((s16)(proj - proj_pool));
}
