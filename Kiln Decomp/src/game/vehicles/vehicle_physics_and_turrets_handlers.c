/* Vehicle collision bounding-box cache setup, point/circle/ray OBB tests, and obstacle pushback handlers. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_handlers.h"

STATIC_ASSERT(sizeof(BhVehPtEntity) == 0x5C, "BhVehPtEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVehPtVehicleType) == 0x70, "BhVehPtVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVehPtActorType) == 0x68, "BhVehPtActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhVehPtBuilding) == 0x18, "BhVehPtBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehPtObstacleRef) == 0x03, "BhVehPtObstacleRef must be 0x03 bytes");

/* Converts a 32-bit guest virtual address to a host pointer without plain casts. */
static void *BhVehPt_AddrToPtr(u32 addr) {
    BhVehPtAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer to a 32-bit guest virtual address without plain casts. */
static u32 BhVehPt_PtrToAddr(const void *ptr) {
    BhVehPtAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Extracts a signed 32-bit integer carried in an s16 * ABI slot. */
static s32 BhVehPt_PtrArgToS32(const s16 *ptr_arg) {
    BhVehPtAddrConv conv = { 0 };

    conv.const_ptr = ptr_arg;
    return (s32)conv.addr;
}

/* Returns a typed f32 array view of a float global without plain casts. */
static f32 *BhVehPt_GetFloatArray(f32 *base) {
    void *raw = base;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static BhVehPtVehicleType *BhVehPt_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the primary or secondary OBB collision cache descriptor. */
static BhVehPtObbCache BhVehPt_GetObbCache(s32 is_secondary) {
    BhVehPtObbCache cache;

    if (is_secondary == 0) {
        void *ent_raw = &gArenaWork_0656;

        cache.entity_addr = ent_raw;
        cache.archetype_addr = &gArenaWork_0658;
        cache.mode = &gArenaWork_0660;
        cache.slope_z = &gBhConstFlt_0127;
        cache.slope_x = &gBhConstFlt_0128;
        cache.band_w = &gBhConstFlt_0129;
        cache.band_l = &gBhConstFlt_0130;
        cache.half_x_x = &gBhConstFlt_0135;
        cache.half_x_z = &gBhConstFlt_0136;
        cache.half_z_x = &gBhConstFlt_0137;
        cache.half_z_z = &gBhConstFlt_0138;
        cache.radius_sq = &gBhConstFlt_0143;
        cache.corners_x = BhVehPt_GetFloatArray(&gBhConstFlt_0145);
        cache.corners_z = BhVehPt_GetFloatArray(&gBhConstFlt_0146);
    } else {
        cache.entity_addr = &gArenaWork_0657;
        cache.archetype_addr = &gArenaWork_0659;
        cache.mode = &gArenaWork_0661;
        cache.slope_z = &gBhConstFlt_0131;
        cache.slope_x = &gBhConstFlt_0132;
        cache.band_w = &gBhConstFlt_0133;
        cache.band_l = &gBhConstFlt_0134;
        cache.half_x_x = &gBhConstFlt_0139;
        cache.half_x_z = &gBhConstFlt_0140;
        cache.half_z_x = &gBhConstFlt_0141;
        cache.half_z_z = &gBhConstFlt_0142;
        cache.radius_sq = &gBhConstFlt_0144;
        cache.corners_x = BhVehPt_GetFloatArray(&gArenaWork_0663);
        cache.corners_z = BhVehPt_GetFloatArray(&gBhConstFlt_0147);
    }

    return cache;
}

/* Returns true if angle lies within [-0x63, 0x63] of the reference angle modulo 0x10000. */
static s32 BhVehPt_IsYawNearCardinal(s16 yaw, s32 ref_angle) {
    s16 diff = (s16)(yaw - ref_angle);

    return (diff < BH_VEHPT_ANGLE_TOLERANCE) && (diff >= -(BH_VEHPT_ANGLE_TOLERANCE - 1));
}

/* Populates either the primary (is_secondary == 0) or secondary (is_secondary != 0) OBB cache. */
static void BhVehPt_InitObbCache(s16 *entity_words, s32 is_secondary) {
    u8 slot_byte;
    BhVehPtObbCache cache = BhVehPt_GetObbCache(is_secondary);
    void *entity_raw = entity_words;
    BhVehPtEntity *entity = entity_raw;
    BhVehPtVehicleType *veh_types = BhVehPt_GetVehicleTypes();
    BhVehPtVehicleType *arch;
    f32 hx_x;
    f32 hx_z;
    f32 hz_x;
    f32 hz_z;
    s32 use_axis_aligned_extents;

    if (entity_words == NULL) {
        return;
    }

    slot_byte = (u8)AlienHarvesters_098(entity_words);
    if (BhVehPt_PtrToAddr(entity_words) == *cache.entity_addr) {
        return;
    }

    *cache.entity_addr = BhVehPt_PtrToAddr(entity_words);
    arch = &veh_types[entity->type_id];
    *cache.archetype_addr = BhVehPt_PtrToAddr(arch);

    use_axis_aligned_extents = (is_secondary != 0)
        ? (entity->type_id == 0U)
        : (arch->hull_class_16 == BH_VEHPT_RADIAL_HULL_CLASS);

    if (use_axis_aligned_extents) {
        hx_x = (f32)(arch->half_width_36 >> 1);
        hx_z = 0.0f;
        hz_x = 0.0f;
        hz_z = (f32)((-arch->wheelbase_34) >> 1);
    } else {
        f64 cos_yaw = (f64)(f32)coss((u16)entity->yaw) / BH_VEHPT_TRIG_SCALE;
        f64 sin_yaw = (f64)(f32)sins((u16)entity->yaw) / BH_VEHPT_TRIG_SCALE;

        hx_x = (f32)(cos_yaw * (f64)(arch->half_width_36 >> 1));
        hx_z = (f32)(sin_yaw * (f64)(arch->half_width_36 >> 1));
        hz_x = (f32)(sin_yaw * (f64)(arch->wheelbase_34 >> 1));
        hz_z = (f32)((-cos_yaw) * (f64)(arch->wheelbase_34 >> 1));
    }

    *cache.half_x_x = hx_x;
    *cache.half_x_z = hx_z;
    *cache.half_z_x = hz_x;
    *cache.half_z_z = hz_z;

    cache.corners_x[0] = hx_x + hz_x;
    cache.corners_x[1] = hx_x - hz_x;
    cache.corners_x[2] = -hx_x - hz_x;
    cache.corners_x[3] = -hx_x + hz_x;

    cache.corners_z[0] = hx_z + hz_z;
    cache.corners_z[1] = hx_z - hz_z;
    cache.corners_z[2] = -hx_z - hz_z;
    cache.corners_z[3] = -hx_z + hz_z;

    *cache.band_l = 0.0f;
    *cache.band_w = 0.0f;
    *cache.slope_x = 0.0f;
    *cache.slope_z = 0.0f;

    if ((DestructiblesAnd_083(BH_VEHPT_SHIELD_QUERY_KIND, slot_byte) != 0) ||
        (arch->hull_class_16 == BH_VEHPT_RADIAL_HULL_CLASS)) {
        f32 radius;

        *cache.mode = BH_VEHPT_OBB_MODE_CIRCLE;
        if (entity->type_id == 0U) {
            radius = BH_VEHPT_DEFAULT_RADIUS;
        } else if (arch->hull_class_16 == BH_VEHPT_RADIAL_HULL_CLASS) {
            radius = (f32)veh_types[entity->type_id].radius_0C;
        } else {
            radius = (f32)((f64)veh_types[entity->type_id].radius_0C * BH_VEHPT_RADIUS_SCALE);
        }
        *cache.radius_sq = radius * radius;
        return;
    }

    if (BhVehPt_IsYawNearCardinal(entity->yaw, 0) ||
        BhVehPt_IsYawNearCardinal(entity->yaw, BH_VEHPT_ANGLE_180)) {
        *cache.mode = BH_VEHPT_OBB_MODE_AXIS_ALIGNED;
        return;
    }

    if (BhVehPt_IsYawNearCardinal(entity->yaw, BH_VEHPT_ANGLE_90) ||
        BhVehPt_IsYawNearCardinal(entity->yaw, -BH_VEHPT_ANGLE_90)) {
        *cache.mode = BH_VEHPT_OBB_MODE_SWAP_AXES;
        return;
    }

    *cache.slope_z = hz_z / hz_x;
    *cache.slope_x = hx_z / hx_x;
    *cache.band_w = (f32)(arch->half_width_36 >> 1) /
        (f32)((f64)(f32)sins((u16)entity->yaw) / BH_VEHPT_TRIG_SCALE);
    *cache.band_l = (f32)(arch->wheelbase_34 >> 1) /
        (f32)((f64)(f32)coss((u16)entity->yaw) / BH_VEHPT_TRIG_SCALE);
    *cache.mode = BH_VEHPT_OBB_MODE_ROTATED;
}

/* Tests whether value lies within the closed signed interval bounded by +/-limit. */
static s32 BhVehPt_IsWithinBand(f32 value, f32 limit) {
    return ((limit <= value) && (value <= -limit)) ||
           ((value <= limit) && (-limit <= value));
}

/* Tests whether 2D point (px, pz) lies inside the primary or secondary cached OBB. */
static s32 BhVehPt_IsPointInObb(s16 px, s16 pz, s32 is_secondary) {
    BhVehPtObbCache cache = BhVehPt_GetObbCache(is_secondary);
    void *ent_raw = BhVehPt_AddrToPtr(*cache.entity_addr);
    const BhVehPtEntity *entity = ent_raw;
    void *arch_raw = BhVehPt_AddrToPtr(*cache.archetype_addr);
    const BhVehPtVehicleType *arch = arch_raw;
    f32 dx = (f32)(px - entity->pos_x);
    f32 dz = (f32)(pz - entity->pos_z);
    f32 abs_dx = (dx < 0.0f) ? -dx : dx;
    f32 abs_dz = (dz < 0.0f) ? -dz : dz;
    f32 delta_w;
    f32 delta_l;

    switch (*cache.mode) {
    case BH_VEHPT_OBB_MODE_SWAP_AXES:
        return (abs_dx <= (f32)(arch->wheelbase_34 >> 1)) &&
               (abs_dz <= (f32)(arch->half_width_36 >> 1));

    case BH_VEHPT_OBB_MODE_AXIS_ALIGNED:
        return (abs_dx <= (f32)(arch->half_width_36 >> 1)) &&
               (abs_dz <= (f32)(arch->wheelbase_34 >> 1));

    case BH_VEHPT_OBB_MODE_CIRCLE:
        return ((dx * dx) + (dz * dz)) < *cache.radius_sq;

    case BH_VEHPT_OBB_MODE_ROTATED:
        delta_w = (-(*cache.slope_z) * dx) + dz;
        delta_l = (-(*cache.slope_x) * dx) + dz;
        return BhVehPt_IsWithinBand(delta_w, *cache.band_w) &&
               BhVehPt_IsWithinBand(delta_l, *cache.band_l);

    default:
        return 0;
    }
}

/* Tests whether a 2D circle at (cx, cz) with radius intersects the primary or secondary OBB. */
static s32 BhVehPt_IsCircleIntersectingObb(s16 cx, s16 cz, s32 radius, s32 is_secondary) {
    BhVehPtObbCache cache = BhVehPt_GetObbCache(is_secondary);
    void *ent_raw = BhVehPt_AddrToPtr(*cache.entity_addr);
    const BhVehPtEntity *entity = ent_raw;
    void *arch_raw = BhVehPt_AddrToPtr(*cache.archetype_addr);
    const BhVehPtVehicleType *arch = arch_raw;
    f64 radius_d;
    f64 cx_d;
    f64 cz_d;
    f64 cos_yaw;
    f64 sin_yaw;
    s32 i;

    if (*cache.mode == BH_VEHPT_OBB_MODE_CIRCLE) {
        f32 dx = (f32)(entity->pos_x - cx);
        f32 dz = (f32)(entity->pos_z - cz);

        return sqrtf((dx * dx) + (dz * dz)) <= (f32)(arch->radius_0C + radius);
    }

    for (i = BH_VEHPT_CORNER_COUNT - 1; i >= 0; i--) {
        s32 dx = ((s32)cache.corners_x[i] + entity->pos_x) - cx;
        s32 dz = ((s32)cache.corners_z[i] + entity->pos_z) - cz;
        s32 abs_dx = (dx < 0) ? -dx : dx;
        s32 abs_dz = (dz < 0) ? -dz : dz;

        if ((abs_dx <= radius) && (abs_dz <= radius) &&
            (((dx * dx) + (dz * dz)) < (radius * radius))) {
            return 1;
        }
    }

    radius_d = (f64)radius;
    cx_d = (f64)cx;
    cz_d = (f64)cz;
    cos_yaw = (f64)(f32)coss((u16)entity->yaw) / BH_VEHPT_TRIG_SCALE;
    sin_yaw = (f64)(f32)sins((u16)entity->yaw) / BH_VEHPT_TRIG_SCALE;

    if (BhVehPt_IsPointInObb((s16)(s32)(cx_d + (cos_yaw * radius_d)),
                             (s16)(s32)(cz_d + (sin_yaw * radius_d)),
                             is_secondary) != 0) {
        return 1;
    }
    if (BhVehPt_IsPointInObb((s16)(s32)(cx_d - (cos_yaw * radius_d)),
                             (s16)(s32)(cz_d - (sin_yaw * radius_d)),
                             is_secondary) != 0) {
        return 1;
    }
    if (BhVehPt_IsPointInObb((s16)(s32)(cx_d - (sin_yaw * radius_d)),
                             (s16)(s32)(cz_d + (cos_yaw * radius_d)),
                             is_secondary) != 0) {
        return 1;
    }
    if (BhVehPt_IsPointInObb((s16)(s32)(cx_d + (sin_yaw * radius_d)),
                             (s16)(s32)(cz_d - (cos_yaw * radius_d)),
                             is_secondary) != 0) {
        return 1;
    }

    return 0;
}

void VehiclePhysics_073(void) {
    if (gArenaWork_0636-- == 0) {
        void *vehicles_raw = &gBhState_0011;
        BhVehPtEntity *vehicles = vehicles_raw;
        void *active_raw = BhVehPt_AddrToPtr(gBhState_0019);
        s16 *active_words = active_raw;

        if (active_raw != &vehicles[gArenaWork_0637]) {
            AlienHarvesters_133(0, gArenaWork_0637);
            active_raw = BhVehPt_AddrToPtr(gBhState_0019);
            active_words = active_raw;
        }
        DestructiblesAnd_097(active_words, gArenaWork_0144);
        gArenaWork_0565 = 0;
        gArenaWork_0633 = 0;
    }
}

void VehiclePhysics_074(s16 *entity_words) {
    BhVehPt_InitObbCache(entity_words, 0);
}

/* Matches void(void) in bh_prototypes.h; binary callers pass entity_words in $a0. */
void VehiclePhysics_075(void) {
    void *active_raw = BhVehPt_AddrToPtr(gBhState_0019);
    s16 *active_words = active_raw;

    BhVehPt_InitObbCache(active_words, 1);
}

s32 VehiclePhysics_076(s16 px, s16 pz) {
    return BhVehPt_IsPointInObb(px, pz, 0);
}

s32 VehiclePhysics_077(s16 px, s16 pz) {
    return BhVehPt_IsPointInObb(px, pz, 1);
}

s32 VehiclePhysics_078(s16 start_x, s16 start_z, s16 *end_x_io, s16 *end_z_io, s16 *entity_words) {
    BhVehPtObbCache cache = BhVehPt_GetObbCache(0);
    void *entity_raw = entity_words;
    const BhVehPtEntity *entity = entity_raw;
    const BhVehPtEntity *cached_entity;
    s32 side[BH_VEHPT_CORNER_COUNT];
    f32 start_x_f;
    f32 start_z_f;
    f32 end_x_f;
    f32 abs_dx;
    f32 ray_slope;
    f32 ray_intercept;
    s32 i;
    s32 any_crossed;
    s32 min_dist_sq;
    s32 max_dist_sq;
    s32 nearest_corner;
    s32 farthest_corner;
    s16 cand_a;
    s16 cand_b;
    s16 ang_a;
    s16 ang_b;
    s16 chosen_corner;
    f32 nearest_x;
    f32 nearest_z;
    f32 chosen_x;
    f32 chosen_z;
    f32 pivot_slope;
    f32 pivot_intercept;
    s32 pivot_end_side;
    f32 edge_slope;
    f32 edge_intercept;
    s32 center_side;
    s32 start_side;
    f32 hit_x;
    f32 hit_z;

    (void)Core_Routine_035((f32)(*end_z_io - start_z), (f32)(*end_x_io - start_x));
    VehiclePhysics_074(entity_words);

    cached_entity = BhVehPt_AddrToPtr(*cache.entity_addr);
    start_x_f = (f32)start_x;
    start_z_f = (f32)start_z;
    end_x_f = (f32)(*end_x_io);

    abs_dx = (end_x_f <= start_x_f) ? (start_x_f - end_x_f) : (end_x_f - start_x_f);
    if (abs_dx < BH_VEHPT_MIN_SLOPE_SPAN) {
        end_x_f = start_x_f + BH_VEHPT_MIN_SLOPE_SPAN;
    }

    ray_slope = ((f32)(*end_z_io) - start_z_f) / (end_x_f - start_x_f);
    ray_intercept = start_z_f - (ray_slope * start_x_f);

    for (i = BH_VEHPT_CORNER_COUNT - 1; i >= 0; i--) {
        f32 cx = cache.corners_x[i] + cached_entity->world_x;
        f32 cz = cache.corners_z[i] + cached_entity->world_z;

        side[i] = (ray_intercept < (cz - (cx * ray_slope))) ? 1 : 0;
    }

    any_crossed = 0;
    for (i = BH_VEHPT_CORNER_COUNT - 2; i >= 0; i--) {
        if (side[i] != side[BH_VEHPT_CORNER_COUNT - 1]) {
            any_crossed = 1;
            break;
        }
    }
    if (any_crossed == 0) {
        return 0;
    }

    min_dist_sq = BH_VEHPT_MAX_DIST_SQ_SENTINEL;
    max_dist_sq = 0;
    nearest_corner = -1;
    farthest_corner = -1;

    for (i = BH_VEHPT_CORNER_COUNT - 1; i >= 0; i--) {
        s32 dz_i = (s32)((cache.corners_z[i] + entity->world_z) - start_z_f);
        s32 dx_i = (s32)((cache.corners_x[i] + entity->world_x) - start_x_f);
        s32 dist_sq = (dz_i * dz_i) + (dx_i * dx_i);

        if (dist_sq < min_dist_sq) {
            min_dist_sq = dist_sq;
            nearest_corner = i;
        }
        if (max_dist_sq < dist_sq) {
            max_dist_sq = dist_sq;
            farthest_corner = i;
        }
    }

    nearest_x = cache.corners_x[nearest_corner] + entity->world_x;
    nearest_z = cache.corners_z[nearest_corner] + entity->world_z;
    pivot_slope = (start_z_f - nearest_z) / (start_x_f - nearest_x);
    pivot_intercept = nearest_z - (pivot_slope * nearest_x);
    pivot_end_side = (pivot_intercept < ((f32)(*end_z_io) - ((f32)(*end_x_io) * pivot_slope))) ? 1 : 0;

    cand_a = -1;
    cand_b = -1;
    ang_a = 0;
    ang_b = 0;

    for (i = BH_VEHPT_CORNER_COUNT - 1; i >= 0; i--) {
        if ((i != nearest_corner) && (i != farthest_corner)) {
            f32 cx = cache.corners_x[i] + cached_entity->world_x;
            f32 cz = cache.corners_z[i] + cached_entity->world_z;
            s32 cand_side = (pivot_intercept < (cz - (pivot_slope * cx))) ? 1 : 0;

            if (cand_side == pivot_end_side) {
                if (cand_a == -1) {
                    cand_a = (s16)i;
                    ang_a = Core_Routine_035(cz - start_z_f, cx - start_x_f);
                } else {
                    cand_b = (s16)i;
                    ang_b = Core_Routine_035(cz - start_z_f, cx - start_x_f);
                }
            }
        }
    }

    if (cand_b == -1) {
        chosen_corner = cand_a;
    } else {
        s16 ref_ang = Core_Routine_035(nearest_z - start_z_f, nearest_x - start_x_f);
        s16 diff_a = AlienHarvesters_080(ref_ang, ang_a);
        s16 diff_b = AlienHarvesters_080(ref_ang, ang_b);
        s16 abs_a = (diff_a < 0) ? (s16)(-diff_a) : diff_a;
        s16 abs_b = (diff_b < 0) ? (s16)(-diff_b) : diff_b;

        chosen_corner = (abs_b < abs_a) ? cand_a : cand_b;
    }

    if (chosen_corner == -1) {
        *end_x_io = BH_VEHPT_INVALID_COORD;
        *end_z_io = BH_VEHPT_INVALID_COORD;
        return 0;
    }

    nearest_x = cache.corners_x[nearest_corner] + entity->world_x;
    nearest_z = cache.corners_z[nearest_corner] + entity->world_z;
    chosen_x = cache.corners_x[chosen_corner] + entity->world_x;
    chosen_z = cache.corners_z[chosen_corner] + entity->world_z;

    if (((chosen_x <= nearest_x) ? (nearest_x - chosen_x) : (chosen_x - nearest_x)) < BH_VEHPT_MIN_SLOPE_SPAN) {
        chosen_x = nearest_x + BH_VEHPT_MIN_SLOPE_SPAN;
    }
    if (((chosen_z <= nearest_z) ? (nearest_z - chosen_z) : (chosen_z - nearest_z)) < BH_VEHPT_MIN_SLOPE_SPAN) {
        chosen_z = nearest_z + BH_VEHPT_MIN_SLOPE_SPAN;
    }

    edge_slope = (chosen_z - nearest_z) / (chosen_x - nearest_x);
    edge_intercept = nearest_z - (edge_slope * nearest_x);

    center_side = (edge_intercept < (cached_entity->world_z - (edge_slope * cached_entity->world_x))) ? 1 : 0;
    start_side = (edge_intercept < (start_z_f - (edge_slope * start_x_f))) ? 1 : 0;

    hit_x = (ray_intercept - edge_intercept) / (edge_slope - ray_slope);
    hit_z = (ray_slope * hit_x) + ray_intercept;

    if (((f64)hit_z > BH_VEHPT_COORD_MAX) || ((f64)hit_z < BH_VEHPT_COORD_MIN) ||
        ((f64)hit_x > BH_VEHPT_COORD_MAX) || ((f64)hit_x < BH_VEHPT_COORD_MIN)) {
        *end_x_io = BH_VEHPT_INVALID_COORD;
        *end_z_io = BH_VEHPT_INVALID_COORD;
    } else {
        *end_x_io = (s16)(s32)hit_x;
        *end_z_io = (s16)(s32)hit_z;
    }

    return center_side != start_side;
}

s32 VehiclePhysics_079(s16 cx, s16 cz, s32 radius, f32 *unused_scratch) {
    (void)unused_scratch;
    return BhVehPt_IsCircleIntersectingObb(cx, cz, radius, 0);
}

s32 VehiclePhysics_080(s16 cx, s16 cz, s16 *radius_slot, f32 *unused_scratch) {
    (void)unused_scratch;
    return BhVehPt_IsCircleIntersectingObb(cx, cz, BhVehPt_PtrArgToS32(radius_slot), 1);
}

s32 VehiclePhysics_081(void) {
    void *primary_addr_raw = &gArenaWork_0656;
    const u32 *primary_addr = primary_addr_raw;
    const BhVehPtEntity *primary_entity = BhVehPt_AddrToPtr(*primary_addr);
    void *vehicles_raw = &gBhState_0011;
    BhVehPtEntity *vehicles = vehicles_raw;
    void *buildings_raw = &gBhState_0015;
    const BhVehPtBuilding *buildings = buildings_raw;
    const BhVehPtVehicleType *veh_types = BhVehPt_GetVehicleTypes();
    void *refs_raw = &gArenaWork_0339;
    const BhVehPtObstacleRef *refs = refs_raw;
    s32 i;

    if (gArenaWork_0338 == 0) {
        return 0;
    }

    for (i = (s32)gArenaWork_0338 - 1; i >= 0; i--) {
        u8 slot = refs[i].slot_idx;
        BhVehPtEntity *target = &vehicles[slot];
        s16 push_x = 0;
        s16 push_z = 0;
        s32 collided = 0;

        if (target == primary_entity) {
            continue;
        }

        switch (refs[i].kind) {
        case BH_VEHPT_OBS_BUILDING_OR_VEHICLE:
            push_x = (s16)((buildings[slot].tile_x << BH_VEHPT_TILE_SHIFT) + BH_VEHPT_TILE_CENTER_OFFSET);
            push_z = (s16)((buildings[slot].tile_z << BH_VEHPT_TILE_SHIFT) + BH_VEHPT_TILE_CENTER_OFFSET);
            if (VehiclePhysics_079(push_x, push_z, BH_VEHPT_BUILDING_RADIUS, NULL) != 0) {
                collided = 1;
                break;
            }
            push_x = target->pos_x;
            push_z = target->pos_z;
            collided = VehiclePhysics_079(push_x, push_z,
                (s32)veh_types[target->type_id].radius_0C / BH_VEHPT_VEHICLE_RADIUS_DIV, NULL);
            break;

        case BH_VEHPT_OBS_VEHICLE_ONLY:
            push_x = target->pos_x;
            push_z = target->pos_z;
            collided = VehiclePhysics_079(push_x, push_z,
                (s32)veh_types[target->type_id].radius_0C / BH_VEHPT_VEHICLE_RADIUS_DIV, NULL);
            break;

        default:
            break;
        }

        if (collided != 0) {
            void *primary_mut_raw = BhVehPt_AddrToPtr(*primary_addr);
            s16 *primary_words = primary_mut_raw;

            VehiclePhysics_034(
                primary_words,
                (f32)((f64)(primary_entity->pos_x - push_x) * BH_VEHPT_PUSH_SCALE),
                0.0f,
                (f32)((f64)(primary_entity->pos_z - push_z) * BH_VEHPT_PUSH_SCALE)
            );
            return 1;
        }
    }

    return 0;
}

s32 VehiclePhysics_082(s16 *obb_entity_words, s16 *other_entity_words) {
    void *obb_raw = obb_entity_words;
    const BhVehPtEntity *obb_entity = obb_raw;
    void *other_raw = other_entity_words;
    const BhVehPtEntity *other_entity = other_raw;
    void *actor_types_raw = &gArenaWork_0010;
    const BhVehPtActorType *actor_types = actor_types_raw;
    const BhVehPtActorType *other_type = &actor_types[other_entity->type_id];
    BhVehPtObbCache primary = BhVehPt_GetObbCache(0);
    BhVehPtObbCache secondary = BhVehPt_GetObbCache(1);
    f64 cos_yaw;
    f64 sin_yaw;
    f64 extent_d;
    s32 i;

    if (*primary.mode == BH_VEHPT_OBB_MODE_CIRCLE) {
        return 1;
    }

    for (i = 0; i < BH_VEHPT_CORNER_COUNT; i++) {
        s32 dx = (s32)((primary.corners_x[i] + (f32)obb_entity->pos_x) - (f32)other_entity->pos_x);
        s32 dz = (s32)((primary.corners_z[i] + (f32)obb_entity->pos_z) - (f32)other_entity->pos_z);

        if (((dx * dx) + (dz * dz)) < other_type->radius_sq_08) {
            return 1;
        }
    }

    cos_yaw = (f64)(f32)coss((u16)obb_entity->yaw) / BH_VEHPT_TRIG_SCALE;
    sin_yaw = (f64)(f32)sins((u16)obb_entity->yaw) / BH_VEHPT_TRIG_SCALE;
    extent_d = (f64)other_type->extent_0C;

    secondary.corners_x[0] = (f32)((cos_yaw * extent_d) + (f64)other_entity->pos_x);
    secondary.corners_z[0] = (f32)((sin_yaw * extent_d) + (f64)other_entity->pos_z);
    secondary.corners_x[1] = (f32)((f64)other_entity->pos_x - (cos_yaw * extent_d));
    secondary.corners_z[1] = (f32)((f64)other_entity->pos_z - (sin_yaw * extent_d));
    secondary.corners_x[2] = (f32)((f64)other_entity->pos_x - (sin_yaw * extent_d));
    secondary.corners_z[2] = (f32)((cos_yaw * extent_d) + (f64)other_entity->pos_z);
    secondary.corners_x[3] = (f32)((sin_yaw * extent_d) + (f64)other_entity->pos_x);
    secondary.corners_z[3] = (f32)((f64)other_entity->pos_z - (cos_yaw * extent_d));

    for (i = 0; i < BH_VEHPT_CORNER_COUNT; i++) {
        if (VehiclePhysics_076((s16)(s32)secondary.corners_x[i],
                               (s16)(s32)secondary.corners_z[i]) != 0) {
            return 1;
        }
    }

    return 0;
}

s32 VehiclePhysics_083(s16 x0, s16 z0, s16 x1, s16 z1, s16 *hit_angle_out) {
    BhVehPtObbCache cache = BhVehPt_GetObbCache(0);
    void *ent_raw = BhVehPt_AddrToPtr(*cache.entity_addr);
    const BhVehPtEntity *entity = ent_raw;
    void *arch_raw = BhVehPt_AddrToPtr(*cache.archetype_addr);
    const BhVehPtVehicleType *arch = arch_raw;
    s32 mid_dx = (s16)(((s32)(x0 - x1) >> 1) + x0) - entity->pos_x;
    s32 mid_dz = (s16)(((s32)(z0 - z1) >> 1) + z0) - entity->pos_z;
    s32 abs_dx = (mid_dx >= 0) ? mid_dx : -mid_dx;
    s32 abs_dz = (mid_dz >= 0) ? mid_dz : -mid_dz;
    f32 hit_x = 0.0f;
    f32 hit_z = 0.0f;
    s32 edge;

    if ((abs_dx + abs_dz) >= ((arch->radius_0C * 2) + BH_VEHPT_RAY_BROADPHASE_MARGIN)) {
        return 0;
    }

    for (edge = 0; edge < BH_VEHPT_CORNER_COUNT; edge++) {
        s32 next = (edge + 1) % BH_VEHPT_CORNER_COUNT;
        f32 pos_x_f = (f32)entity->pos_x;
        f32 pos_z_f = (f32)entity->pos_z;

        if (VehiclePhysics_085((f32)x0, (f32)z0, (f32)x1, (f32)z1,
                               cache.corners_x[edge] + pos_x_f,
                               cache.corners_z[edge] + pos_z_f,
                               cache.corners_x[next] + pos_x_f,
                               cache.corners_z[next] + pos_z_f,
                               &hit_x, &hit_z) != 0) {
            *hit_angle_out = AlienHarvesters_082((s16)(s32)hit_x, (s16)(s32)hit_z);
            return 1;
        }
    }

    *hit_angle_out = 0;
    return 0;
}

void VehiclePhysics_084(f32 *out_x, f32 *out_z, s32 use_x_axis) {
    BhVehPtObbCache primary = BhVehPt_GetObbCache(0);
    BhVehPtObbCache secondary = BhVehPt_GetObbCache(1);
    void *sec_ent_raw = BhVehPt_AddrToPtr(*secondary.entity_addr);
    const BhVehPtEntity *sec_entity = sec_ent_raw;
    void *sec_arch_raw = BhVehPt_AddrToPtr(*secondary.archetype_addr);
    const BhVehPtVehicleType *sec_arch = sec_arch_raw;
    f32 radius = (f32)sec_arch->radius_0C;
    f32 vec_x = (use_x_axis != 0) ? *primary.half_x_x : *primary.half_z_x;
    f32 vec_z = (use_x_axis != 0) ? *primary.half_x_z : *primary.half_z_z;
    f32 len = sqrtf((vec_x * vec_x) + (vec_z * vec_z));
    f32 scale;

    if ((f64)len < BH_VEHPT_AXIS_MIN_LEN) {
        *out_x = 0.0f;
        *out_z = 0.0f;
        return;
    }

    scale = radius / len;
    *out_x = (f32)sec_entity->pos_x + (vec_x * scale);
    *out_z = (f32)sec_entity->pos_z + (vec_z * scale);
}
