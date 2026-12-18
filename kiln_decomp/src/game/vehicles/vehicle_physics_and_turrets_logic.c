/* Vehicle boundary, pickup, force-box, entity, prop, and sector collision checks, plus level vehicle reset and water clamping. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_logic.h"

STATIC_ASSERT(sizeof(BhVehLogicEntity) == 0x5C, "BhVehLogicEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVehLogicVehicleType) == 0x70, "BhVehLogicVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVehLogicPickup) == 0x12, "BhVehLogicPickup must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhVehLogicForceBox) == 0x30, "BhVehLogicForceBox must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhVehLogicBeamTarget) == 0x08, "BhVehLogicBeamTarget must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVehLogicObstacle) == 0x50, "BhVehLogicObstacle must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhVehLogicProp) == 0x18, "BhVehLogicProp must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehLogicPropDef) == 0x20, "BhVehLogicPropDef must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhVehLogicPropSubBox) == 0x0C, "BhVehLogicPropSubBox must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhVehLogicStartInfo) == 0x12, "BhVehLogicStartInfo must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhVehLogicModeEntry) == 0x0A, "BhVehLogicModeEntry must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhVehLogicMountPos) == 0x04, "BhVehLogicMountPos must be 0x04 bytes");
STATIC_ASSERT(sizeof(BhVehLogicColorRgb) == 0x03, "BhVehLogicColorRgb must be 0x03 bytes");

/* Resolves a 32-bit guest virtual address into a host void pointer without plain casts. */
static void *BhVehLogic_ResolveAddr(u32 addr) {
    BhVehLogicAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without plain casts. */
static u32 BhVehLogic_ToGuestAddr(const void *ptr) {
    BhVehLogicAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Encodes a collision status code into the s16 * return convention used by VehiclePhysics_097..101. */
static s16 *BhVehLogic_StatusCode(BhVehLogicHitCode code) {
    BhVehLogicAddrConv conv = { 0 };

    conv.addr = (uintptr_t)(u32)code;
    return conv.s16_ptr;
}

/* Encodes an integer command parameter into s16 * for VehiclePhysics_094 without plain casts. */
static s16 *BhVehLogic_CmdPtrArg(s32 value) {
    BhVehLogicAddrConv conv = { 0 };

    conv.addr = (uintptr_t)value;
    return conv.s16_ptr;
}

/* Reinterprets a 32-bit IEEE-754 float bit pattern stored in a u32 global. */
static f32 BhVehLogic_U32BitsToF32(u32 bits) {
    BhVehLogicAddrConv conv = { 0 };

    conv.u32_val = bits;
    return conv.flt;
}

/* Invokes VehiclePhysics_075 with the second entity context pointer expected by the binary ABI. */
static void BhVehLogic_SetOtherCtx(s16 *other_veh) {
    void *fn_raw = VehiclePhysics_075;
    BhVehLogicSetOtherCtxFn set_fn = fn_raw;

    set_fn(other_veh);
}

/* Invokes VehiclePhysics_080 with its true scalar radius third argument. */
static s32 BhVehLogic_CircleBoxTest(s16 pos_x, s16 pos_z, s16 radius, const void *other_type) {
    void *fn_raw = VehiclePhysics_080;
    BhVehLogicCircleBoxTestFn test_fn = fn_raw;

    return test_fn(pos_x, pos_z, radius, other_type);
}

/* Invokes GameLoop_070 and preserves its s32 unlock-check return value in $v0. */
static s32 BhVehLogic_QueryUnlockFlag(u8 query_id) {
    void *fn_raw = GameLoop_070;
    BhVehLogicQueryBitmaskFn query_fn = fn_raw;

    return query_fn(query_id);
}

/* Invokes a terrain slope helper (AlienHarvesters_089/090/092) and preserves its s16 return in $v0. */
static s16 BhVehLogic_QuerySlope(void (*slope_fn_raw)(s16 *, s16, s32), s16 *veh_words, s16 heading, s32 span) {
    void *fn_ptr = slope_fn_raw;
    BhVehLogicSlopeQueryFn slope_fn = fn_ptr;

    return slope_fn(veh_words, heading, span);
}

/* Invokes WeaponsAnd_001 with its signed s32 zone return (-1 when outside ground zones). */
static s32 BhVehLogic_QueryGroundZone(s16 pos_x, s16 pos_z, s16 *out_y) {
    void *fn_raw = WeaponsAnd_001;
    BhVehLogicZoneQueryFn zone_fn = fn_raw;

    return zone_fn(pos_x, pos_z, out_y);
}

/* Invokes AlienHarvesters_141 with the binary two-argument player-state and mode ABI. */
static void BhVehLogic_UnmountPlayer(void *player_state, s32 mode) {
    void *fn_raw = AlienHarvesters_141;
    BhVehLogicUnmountFn unmount_fn = fn_raw;

    unmount_fn(player_state, mode);
}

/* Returns non-zero if closed integer intervals [a_min, a_max] and [b_min, b_max] overlap. */
static s32 BhVehLogic_IntervalsOverlap(s16 a_min, s16 a_max, s16 b_min, s16 b_max) {
    return ((a_max >= b_min) && (b_max >= a_max)) ||
           ((a_min >= b_min) && (b_max >= a_min)) ||
           ((b_min >= a_min) && (a_max >= b_min)) ||
           ((b_max >= a_min) && (a_max >= b_max));
}

/* Reinitializes a dynamic vehicle slot from a level start descriptor (shared by VehiclePhysics_104). */
static void BhVehLogic_ResetVehicleFromStart(
    BhVehLogicEntity *veh,
    const BhVehLogicStartInfo *start,
    const BhVehLogicVehicleType *veh_types
) {
    void *veh_raw = veh;
    s16 *veh_words = veh_raw;
    s16 spawn_z = (s16)((start->tile_z << 8) + BH_VEH_LOGIC_TILE_COORD_HALF);

    if (start->veh_type == 0) {
        veh->flags_20 = (u16)(veh->flags_20 & BH_VEH_LOGIC_FLAG_CLEAR_SPAWNED);
        return;
    }

    veh->flags_20 = (u16)(veh->flags_20 | (BH_VEH_LOGIC_FLAG_SPAWNED | BH_VEH_LOGIC_FLAG_ACTIVE));
    AlienHarvesters_112(veh_words, (f32)(s16)((start->tile_x << 8) + BH_VEH_LOGIC_TILE_COORD_HALF));
    AlienHarvesters_114(veh_words, (f32)spawn_z);

    {
        s16 ground_y = 0;
        s32 zone = BhVehLogic_QueryGroundZone(veh->pos_x, veh->pos_z, &ground_y);

        AlienHarvesters_113(veh_words, (f32)ground_y);
        if (zone != -1) {
            veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_LOGIC_FLAG_SUBMERGED);
        }
    }

    veh->move_yaw = (s16)(BH_VEH_LOGIC_ANGLE_90 - start->yaw_offset);
    veh->yaw = (s16)(BH_VEH_LOGIC_ANGLE_90 - start->yaw_offset);
    veh->fuel_3C = (s16)(s32)(
        (f64)(f32)(veh_types[start->veh_type].fuel_init_61 << 8) *
        ((f64)(f32)start->fuel_pct / BH_VEH_LOGIC_PCT_DIV)
    );
    veh->health_1C = (s16)(s32)(
        (f64)(f32)veh_types[veh->type_id].init_health_3A *
        ((f64)(f32)start->health_pct / BH_VEH_LOGIC_PCT_DIV)
    );
}

/* Evaluates terrain-sector floor/roof collisions for VehiclePhysics_101; returns NULL to continue. */
static s16 *BhVehLogic_CheckSectorCollision(
    BhVehLogicEntity *veh,
    const BhVehLogicVehicleType *vtype,
    s32 probe_only,
    s16 veh_bot_y,
    s16 veh_top_y
) {
    void *veh_raw = veh;
    s16 *veh_words = veh_raw;
    void *veh_types_raw = &gArenaWork_0017;
    const BhVehLogicVehicleType *veh_types = veh_types_raw;
    void *corners_x_raw = &gBhConstFlt_0145;
    const f32 *corners_x = corners_x_raw;
    void *corners_z_raw = &gBhConstFlt_0146;
    const f32 *corners_z = corners_z_raw;
    void *props_raw = &gBhState_0015;
    BhVehLogicProp *props = props_raw;
    void *prop_defs_raw = &gArenaWork_0105;
    const BhVehLogicPropDef *prop_defs = prop_defs_raw;
    s16 best_max = -1;
    s32 found_sector = 0;
    s16 sector_ground_y = 0;
    s16 sector_roof_min = 0;
    s16 sector_roof_max = 0;
    s32 best_x_i = 0;
    s32 best_z_i = 0;
    f32 best_x_f = 0.0f;
    f32 best_z_f = 0.0f;
    BhVehLogicProp *sector_prop = NULL;
    s32 sector_def_idx = 0;
    s32 i;
    s16 probe_ground = 0;
    s16 probe_min = 0;
    s16 probe_max = 0;

    if ((gArenaWork_0603 != 0) &&
        (gArenaWork_0604 == 0) &&
        (veh_raw == BhVehLogic_ResolveAddr(gBhState_0019))) {
        return NULL;
    }

    if ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) ||
        ((veh_types[veh->type_id].flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(1);
    }

    for (i = BH_VEH_LOGIC_CORNER_COUNT - 1; i >= 0; i--) {
        s32 px = (s32)(corners_x[i] + (f32)veh->pos_x);
        s32 pz = (s32)(corners_z[i] + (f32)veh->pos_z);

        if ((AlienHarvesters_083((s16)px, (s16)pz, &probe_ground, &probe_min, &probe_max) != -1) &&
            (probe_ground < probe_max) &&
            (probe_max >= best_max)) {
            best_max = probe_max;
            sector_ground_y = probe_ground;
            sector_roof_min = probe_min;
            sector_roof_max = probe_max;
            best_x_f = (f32)px;
            best_z_f = (f32)pz;
        }
    }

    if ((AlienHarvesters_083(veh->pos_x, veh->pos_z, &probe_ground, &probe_min, &probe_max) != -1) &&
        (probe_ground < probe_max) &&
        (probe_max >= best_max)) {
        best_max = probe_max;
        best_x_f = (f32)veh->pos_x;
        sector_ground_y = probe_ground;
        sector_roof_min = probe_min;
        sector_roof_max = probe_max;
        best_z_f = (f32)veh->pos_z;
    }

    if ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) ||
        ((veh_types[veh->type_id].flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(0);
    }

    if (best_max >= 0) {
        found_sector = 5;
        best_x_i = (s32)best_x_f;
        best_z_i = (s32)best_z_f;
        sector_prop = &props[VehiclePhysics_174((s8)(best_x_i >> 8), (s8)(best_z_i >> 8))];
        sector_def_idx = (s32)sector_prop->def_idx;
    }

    if (veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) {
        u16 flags = veh->flags_20;
        s32 airborne = (s32)(flags & BH_VEH_LOGIC_FLAG_AIRBORNE);

        if (found_sector == 0) {
            if (probe_only == 0) {
                VehiclePhysics_094(
                    BH_VEH_LOGIC_CMD_CLEAR_FLAGS,
                    BhVehLogic_CmdPtrArg((s32)(BH_VEH_LOGIC_FLAG_DISABLED | BH_VEH_LOGIC_FLAG_NO_STEP_UP | BH_VEH_LOGIC_FLAG_SUBMERGED))
                );
            }
            return NULL;
        }
        if (veh_top_y < sector_roof_min) {
            if (probe_only == 0) {
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_SET_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_NO_STEP_UP));
            }
            return NULL;
        }
        if ((sector_roof_max + BH_VEH_LOGIC_ROOF_CLEARANCE_20) < veh_bot_y) {
            if (probe_only == 0) {
                VehiclePhysics_094(
                    BH_VEH_LOGIC_CMD_CLEAR_FLAGS,
                    BhVehLogic_CmdPtrArg((s32)(BH_VEH_LOGIC_FLAG_NO_STEP_UP | BH_VEH_LOGIC_FLAG_SUBMERGED))
                );
            }
            return NULL;
        }
        if ((airborne != 0) &&
            ((f32)(sector_roof_max - BH_VEH_LOGIC_SECTOR_STEP_HEIGHT) <= gBhConstFlt_0122) &&
            (sector_roof_max >= veh_bot_y)) {
            if (probe_only == 0) {
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_LAND_SECTOR, BhVehLogic_CmdPtrArg((s32)sector_roof_max));
            }
            return NULL;
        }
        if ((airborne != 0) && (sector_roof_max >= veh_bot_y) && (sector_roof_min < veh_top_y)) {
            if (probe_only == 0) {
                void *prop_raw = sector_prop;

                VehiclePhysics_094(BH_VEH_LOGIC_CMD_CLEAR_SUBMERGE, NULL);
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_PROP_IMPACT, prop_raw);
            }
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
        }
        if ((airborne != 0) && ((flags & BH_VEH_LOGIC_FLAG_SUBMERGED) == 0U) && (gArenaWork_0009 < veh->pos_y)) {
            return NULL;
        }
        if ((sector_ground_y < sector_roof_max) &&
            ((flags & (BH_VEH_LOGIC_FLAG_SUBMERGED | BH_VEH_LOGIC_FLAG_NO_STEP_UP)) == 0U) &&
            ((sector_roof_max - veh_bot_y) < BH_VEH_LOGIC_SECTOR_STEP_HEIGHT) &&
            (VehiclePhysics_052(veh->pos_x, veh->pos_z) != 0)) {
            if (probe_only == 0) {
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_SET_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_SUBMERGED));
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_CLEAR_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_AIRBORNE));
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_SNAP_TOP_Y, BhVehLogic_CmdPtrArg((s32)sector_roof_max));
            }
            return NULL;
        }
        if ((veh_bot_y < sector_roof_max) &&
            ((sector_roof_max - veh_bot_y) >= BH_VEH_LOGIC_SECTOR_STEP_HEIGHT) &&
            ((flags & BH_VEH_LOGIC_FLAG_SUBMERGED) != 0U)) {
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_CEILING_5);
        }
        if ((veh_bot_y < sector_roof_max) &&
            ((veh_bot_y + BH_VEH_LOGIC_SECTOR_STEP_HEIGHT) >= sector_roof_max) &&
            ((flags & BH_VEH_LOGIC_FLAG_SUBMERGED) != 0U)) {
            if (probe_only == 0) {
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_SNAP_TOP_Y, BhVehLogic_CmdPtrArg((s32)sector_roof_max));
            }
            return NULL;
        }
        if ((sector_ground_y < sector_roof_max) &&
            ((veh->flags_20 & (BH_VEH_LOGIC_FLAG_SUBMERGED | BH_VEH_LOGIC_FLAG_NO_STEP_UP)) == 0U) &&
            ((sector_roof_max - veh_bot_y) < BH_VEH_LOGIC_SECTOR_STEP_HEIGHT) &&
            (VehiclePhysics_052(veh->pos_x, veh->pos_z) == 0)) {
            if (probe_only == 0) {
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_SET_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_DISABLED));
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_CLEAR_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_AIRBORNE));
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_SNAP_TOP_Y, BhVehLogic_CmdPtrArg((s32)sector_roof_max));
            }
            return NULL;
        }
        if (((sector_roof_min < veh_top_y) && (veh_top_y < sector_roof_max)) ||
            ((sector_roof_min < veh_bot_y) && (veh_top_y < sector_roof_max)) ||
            ((veh_bot_y < sector_roof_min) && (sector_roof_min < veh_top_y)) ||
            ((veh_bot_y < sector_roof_max) && (sector_roof_max < veh_top_y))) {
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_CEILING_5);
        }
        return NULL;
    }

    if (found_sector == 0) {
        if (probe_only == 0) {
            VehiclePhysics_094(
                BH_VEH_LOGIC_CMD_CLEAR_FLAGS,
                BhVehLogic_CmdPtrArg((s32)(BH_VEH_LOGIC_FLAG_DISABLED | BH_VEH_LOGIC_FLAG_NO_STEP_UP | BH_VEH_LOGIC_FLAG_SUBMERGED))
            );
        }
        return NULL;
    }
    if (veh_top_y < sector_roof_min) {
        if (probe_only == 0) {
            VehiclePhysics_094(BH_VEH_LOGIC_CMD_SET_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_NO_STEP_UP));
        }
        return NULL;
    }
    if ((sector_roof_max < veh_bot_y) && ((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U)) {
        if ((gArenaWork_0009 < veh->pos_y) && (probe_only == 0)) {
            VehiclePhysics_094(
                BH_VEH_LOGIC_CMD_CLEAR_FLAGS,
                BhVehLogic_CmdPtrArg((s32)(BH_VEH_LOGIC_FLAG_NO_STEP_UP | BH_VEH_LOGIC_FLAG_SUBMERGED))
            );
        }
        return NULL;
    }

    {
        u16 flags = veh->flags_20;
        s32 airborne = (s32)(flags & BH_VEH_LOGIC_FLAG_AIRBORNE);
        u32 type_flags = veh_types[veh->type_id].flags_4C;

        if ((airborne != 0) &&
            (((f64)sector_roof_max - ((f64)vtype->dim_36 * BH_VEH_LOGIC_SECTOR_HEIGHT_FRAC)) < (f64)gBhConstFlt_0122) &&
            (sector_roof_max >= veh_bot_y)) {
            if (probe_only == 0) {
                if ((veh_raw == BhVehLogic_ResolveAddr(gBhState_0019)) &&
                    (gArenaWork_0565 == BH_VEH_LOGIC_SPAWN_FLASH_LIMIT)) {
                    return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_CEILING_5);
                }
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_LAND_SECTOR, BhVehLogic_CmdPtrArg((s32)sector_roof_max));
            }
            return NULL;
        }
        if ((airborne != 0) &&
            ((type_flags & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) == 0U) &&
            (sector_roof_max >= veh_bot_y) &&
            (sector_roof_min < veh_top_y)) {
            if (probe_only == 0) {
                void *prop_raw = sector_prop;

                VehiclePhysics_094(BH_VEH_LOGIC_CMD_CLEAR_SUBMERGE, NULL);
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_PROP_IMPACT, prop_raw);
            }
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
        }
        if ((airborne != 0) &&
            ((type_flags & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) == 0U) &&
            ((flags & BH_VEH_LOGIC_FLAG_SUBMERGED) == 0U) &&
            (gArenaWork_0009 < veh->pos_y)) {
            return NULL;
        }
        if ((flags & BH_VEH_LOGIC_FLAG_DISABLED) != 0U) {
            if (probe_only == 0) {
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_CLEAR_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_AIRBORNE));
            }
            return NULL;
        }
        if ((sector_ground_y < sector_roof_max) &&
            ((flags & (BH_VEH_LOGIC_FLAG_SUBMERGED | BH_VEH_LOGIC_FLAG_NO_STEP_UP)) == 0U) &&
            ((f64)(sector_roof_max - veh_bot_y) < ((f64)vtype->dim_36 * BH_VEH_LOGIC_SECTOR_HEIGHT_FRAC)) &&
            (VehiclePhysics_051(veh->pos_x, veh->pos_y, veh->pos_z) != 0)) {
            if (probe_only == 0) {
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_SET_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_SUBMERGED));
                VehiclePhysics_094(BH_VEH_LOGIC_CMD_CLEAR_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_AIRBORNE));
            }
            return NULL;
        }
        if ((sector_roof_max >= veh_bot_y) && (sector_def_idx != (s32)gArenaWork_0685)) {
            u16 cur_flags = veh->flags_20;

            if (((cur_flags & BH_VEH_LOGIC_FLAG_AIRBORNE) == 0U) &&
                (((f64)vtype->dim_36 * BH_VEH_LOGIC_SECTOR_HEIGHT_FRAC) <= (f64)(sector_roof_max - veh_bot_y)) &&
                ((cur_flags & BH_VEH_LOGIC_FLAG_SUBMERGED) != 0U)) {
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
            }
        }
        if ((sector_roof_max >= veh_bot_y) &&
            ((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) == 0U) &&
            ((f64)sector_roof_max <= ((f64)veh_bot_y + ((f64)vtype->dim_36 * BH_VEH_LOGIC_SECTOR_HEIGHT_FRAC))) &&
            ((veh->flags_20 & BH_VEH_LOGIC_FLAG_SUBMERGED) != 0U)) {
            return NULL;
        }
        if (((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_GROUND_CTL) != 0U) && (sector_ground_y < sector_roof_max)) {
            u16 cur_flags = veh->flags_20;

            if (((cur_flags & (BH_VEH_LOGIC_FLAG_SUBMERGED | BH_VEH_LOGIC_FLAG_NO_STEP_UP)) == 0U) &&
                ((f64)(sector_roof_max - veh_bot_y) < ((f64)vtype->dim_36 * BH_VEH_LOGIC_SECTOR_HEIGHT_FRAC)) &&
                (VehiclePhysics_051(veh->pos_x, veh->pos_y, veh->pos_z) == 0)) {
                if (probe_only == 0) {
                    VehiclePhysics_094(BH_VEH_LOGIC_CMD_SET_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_DISABLED));
                    VehiclePhysics_094(BH_VEH_LOGIC_CMD_CLEAR_FLAGS, BhVehLogic_CmdPtrArg((s32)BH_VEH_LOGIC_FLAG_AIRBORNE));
                }
                return NULL;
            }
        }
        if ((BhVehLogic_IntervalsOverlap(veh_bot_y, veh_top_y, sector_roof_min, sector_roof_max) == 0) &&
            ((sector_roof_max < veh_bot_y) || (veh_top_y < sector_roof_max))) {
            return NULL;
        }
        if ((sector_roof_min >= (s32)((f32)vtype->height_38 + gBhConstFlt_0122)) &&
            (sector_roof_min < veh_top_y) &&
            (veh_top_y < sector_roof_max)) {
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_CEILING_5);
        }
        if ((probe_only == 0) &&
            (gBhState_0004 == BH_VEH_LOGIC_ERA_4) &&
            (((veh->type_id == BH_VEH_LOGIC_TYPE_BOAT) &&
              (veh->speed_fixed >= BH_VEH_LOGIC_PROP_DESTROY_SPEED_02)) ||
             ((veh->type_id == BH_VEH_LOGIC_TYPE_11) &&
              (veh->speed_fixed >= BH_VEH_LOGIC_PROP_DESTROY_SPEED_11)))) {
            s16 prop_idx = VehiclePhysics_174((s8)(best_x_i >> 8), (s8)(best_z_i >> 8));
            BhVehLogicProp *hit_prop = &props[prop_idx];
            const BhVehLogicPropDef *hit_def = &prop_defs[hit_prop->def_idx];
            u32 pflags = hit_prop->flags_08 >> BH_VEH_LOGIC_PROP_FLAG_SHIFT;

            if (((pflags & BH_VEH_LOGIC_PROP_FLAG_INDESTRUCT) == 0U) &&
                (((hit_def->extent_x * hit_def->extent_z) < BH_VEH_LOGIC_PROP_AREA_FREE) ||
                 (hit_def->dl_addr == BhVehLogic_ToGuestAddr(&gRspSegment_0152[0])))) {
                VehiclePhysics_156(prop_idx & 0xFF);
            }
        }
        if (probe_only == 0) {
            AlienHarvesters_111(veh_words, (f32)(veh->speed_fixed >> 1));
            veh->vel_x /= 2.0f;
            veh->vel_z /= 2.0f;
        }
        return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
    }
}

/* Tests the four vehicle corner probes against world boundary/border collision and applies pushback. */
s16 *VehiclePhysics_097(s16 *veh_words, s32 probe_only) {
    void *veh_raw = veh_words;
    BhVehLogicEntity *veh = veh_raw;
    void *corners_x_raw = &gBhConstFlt_0145;
    const f32 *corners_x = corners_x_raw;
    void *corners_z_raw = &gBhConstFlt_0146;
    const f32 *corners_z = corners_z_raw;
    s32 i;

    for (i = BH_VEH_LOGIC_CORNER_COUNT - 1; i >= 0; i--) {
        s16 px = (s16)(s32)(corners_x[i] + veh->world_x);
        s16 pz = (s16)(s32)(corners_z[i] + veh->world_z);
        s32 bound_hit = TerrainCollision_104(px, pz, 0);

        if ((bound_hit != 0) &&
            (PlayerControl_039(px, (s16)(s32)veh->world_y, pz, veh_words) != 0)) {
            if (probe_only == 0) {
                s16 wall_angle = TerrainCollision_105(px, pz, 0, bound_hit);
                s32 axis_flag;

                if ((wall_angle == BH_VEH_LOGIC_ANGLE_90) || (wall_angle == BH_VEH_LOGIC_ANGLE_NEG_90)) {
                    s32 push_x = (wall_angle == BH_VEH_LOGIC_ANGLE_90)
                                     ? BH_VEH_LOGIC_BOUND_PUSH_STEP
                                     : -BH_VEH_LOGIC_BOUND_PUSH_STEP;

                    axis_flag = 1;
                    veh->vel_x += (f32)push_x;
                } else {
                    s32 push_z = (wall_angle != 0)
                                     ? BH_VEH_LOGIC_BOUND_PUSH_STEP
                                     : -BH_VEH_LOGIC_BOUND_PUSH_STEP;

                    axis_flag = 0;
                    veh->vel_z += (f32)push_z;
                }

                if ((veh_raw == BhVehLogic_ResolveAddr(gBhState_0019)) && (gArenaWork_0538 == 0U)) {
                    gArenaWork_0538 = BH_VEH_LOGIC_BOUND_FX_TIMER;
                    HudAnd_006(
                        px,
                        (s16)(veh->pos_y + BH_VEH_LOGIC_BOUND_FX_Y_OFF),
                        pz,
                        (u8)(axis_flag & 0xFF),
                        BH_VEH_LOGIC_BOUND_FX_SCALE
                    );
                    AlienHarvesters_016(wall_angle);
                }
            }
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_BOUND_10);
        }
    }

    return NULL;
}

/* Checks whether the active player vehicle overlaps any level pickups and collects matching items. */
void VehiclePhysics_098(s16 *veh_words, void *vtype_ptr) {
    void *veh_raw = veh_words;
    const BhVehLogicEntity *veh = veh_raw;
    const BhVehLogicVehicleType *vtype = vtype_ptr;
    void *pickup_end_raw = &gArenaWork_0290;
    BhVehLogicPickup *pickup_end = pickup_end_raw;
    s32 i;

    if (veh_raw != BhVehLogic_ResolveAddr(gBhState_0019)) {
        return;
    }

    for (i = 0; i < BH_VEH_LOGIC_PICKUP_COUNT; i++) {
        BhVehLogicPickup *pickup = &pickup_end[-i];

        if (pickup->item_id != BH_VEH_LOGIC_PICKUP_INACTIVE) {
            s16 veh_y = veh->pos_y;
            s16 item_y = pickup->pos_y;

            if (((veh_y - BH_VEH_LOGIC_PICKUP_Y_PAD) < item_y) &&
                (item_y < (veh_y + vtype->height_38 + BH_VEH_LOGIC_PICKUP_Y_PAD)) &&
                (VehiclePhysics_079(pickup->pos_x, pickup->pos_z, BH_VEH_LOGIC_PICKUP_RADIUS, NULL) != 0)) {
                if (SceneAnd_076((u32)(s32)pickup->item_id) != 0) {
                    Audio_Routine_059(BH_VEH_LOGIC_PICKUP_SFX);
                }
                HudAnd_040(pickup->hud_arg);
                pickup->item_id = BH_VEH_LOGIC_PICKUP_INACTIVE;
            }
        }
    }
}

/* Tests vehicle corners and force-box bounding boxes for solid or platform collisions. */
s16 *VehiclePhysics_099(s16 *veh_words, void *vtype_ptr, s32 probe_only) {
    void *veh_raw = veh_words;
    const BhVehLogicEntity *veh = veh_raw;
    const BhVehLogicVehicleType *vtype = vtype_ptr;
    void *corners_x_raw = &gBhConstFlt_0145;
    const f32 *corners_x = corners_x_raw;
    void *corners_z_raw = &gBhConstFlt_0146;
    const f32 *corners_z = corners_z_raw;
    void *boxes_end_raw = &gArenaWork_0743;
    BhVehLogicForceBox *boxes_end = boxes_end_raw;
    s16 min_y = veh->pos_y;
    s16 max_y = (s16)(min_y + vtype->height_38);
    s32 top_y = 0;
    s32 box_hits = 0;
    s32 i;

    for (i = BH_VEH_LOGIC_CORNER_COUNT - 1; i >= 0; i--) {
        void *top_y_raw = &top_y;
        s16 *top_y_ptr = top_y_raw;
        s16 *null_box = NULL;
        s32 hit = WeaponsAnd_089(
            (s16)(s32)(corners_x[i] + veh->world_x),
            (s16)(s32)veh->world_y,
            (s16)(s32)(corners_z[i] + veh->world_z),
            vtype->height_38,
            veh_words,
            probe_only,
            top_y_ptr
        );

        if ((hit & BH_VEH_LOGIC_FBOX_HIT_SOLID) != 0) {
            if (((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U) && (probe_only == 0)) {
                if ((hit & BH_VEH_LOGIC_FBOX_HIT_BARRIER) == 0) {
                    VehiclePhysics_094(BH_VEH_LOGIC_CMD_BOX_IMPACT, null_box);
                }
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
            }
            if ((hit & BH_VEH_LOGIC_FBOX_HIT_EXTRA) != 0) {
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
            }
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
        }

        if (((hit & BH_VEH_LOGIC_FBOX_HIT_TOP) != 0) && (probe_only == 0)) {
            VehiclePhysics_094(BH_VEH_LOGIC_CMD_SNAP_TOP_Y, BhVehLogic_CmdPtrArg(top_y));
        }
    }

    for (i = 0; i < BH_VEH_LOGIC_FORCE_BOX_COUNT; i++) {
        BhVehLogicForceBox *box = &boxes_end[-i];

        if (box->force_type >= BH_VEH_LOGIC_FORCE_MIN_TYPE) {
            s16 half_y = box->half_y;
            s32 box_y = box->pos_y_fixed >> 16;

            if (((box_y + half_y) >= min_y) && (max_y >= (box_y - half_y))) {
                s16 half_x = box->half_x;
                s16 half_z = box->half_z;
                s32 box_x = box->pos_x_fixed >> 16;
                s32 box_z = box->pos_z_fixed >> 16;
                s16 x_hi = (s16)(box_x + half_x);
                s16 z_hi = (s16)(box_z + half_z);
                s16 x_lo = (s16)(box_x - half_x);
                s16 z_lo = (s16)(box_z - half_z);

                if ((VehiclePhysics_076(x_hi, z_hi) != 0) ||
                    (VehiclePhysics_076(x_hi, z_lo) != 0) ||
                    (VehiclePhysics_076(x_lo, z_hi) != 0) ||
                    (VehiclePhysics_076(x_lo, z_lo) != 0)) {
                    void *box_raw = box;
                    s16 *box_words = box_raw;
                    s32 box_hit = WeaponsAnd_090(box_words, veh_words, probe_only);

                    if ((box_hit & BH_VEH_LOGIC_FBOX_HIT_SOLID) != 0) {
                        if (((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U) &&
                            (probe_only == 0) &&
                            ((box_hit & BH_VEH_LOGIC_FBOX_HIT_BARRIER) == 0)) {
                            VehiclePhysics_094(BH_VEH_LOGIC_CMD_BOX_IMPACT, box_words);
                        }
                        box_hits |= box_hit;
                    }
                    if (((box_hit & BH_VEH_LOGIC_FBOX_HIT_TOP) != 0) && (probe_only == 0)) {
                        VehiclePhysics_094(
                            BH_VEH_LOGIC_CMD_SNAP_TOP_Y,
                            BhVehLogic_CmdPtrArg((box->pos_y_fixed >> 16) + box->half_y)
                        );
                    }
                }
            }
        }
    }

    if ((box_hits & BH_VEH_LOGIC_FBOX_HIT_SOLID) != 0) {
        if (((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U) ||
            ((box_hits & BH_VEH_LOGIC_FBOX_HIT_EXTRA) != 0)) {
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
        }
        return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
    }

    return NULL;
}

/* Resolves vehicle-to-vehicle and player-to-vehicle collisions, ramming damage, and vehicle mounting. */
s16 *VehiclePhysics_100(s16 *veh_words, void *vtype_ptr, s32 probe_only) {
    void *veh_raw = veh_words;
    const BhVehLogicEntity *veh = veh_raw;
    const BhVehLogicVehicleType *vtype = vtype_ptr;
    void *vehicles_raw = &gBhState_0011;
    BhVehLogicEntity *vehicles = vehicles_raw;
    void *veh_types_raw = &gArenaWork_0017;
    BhVehLogicVehicleType *veh_types = veh_types_raw;
    void *active_slots_raw = &gArenaWork_0535;
    const u8 *active_slots = active_slots_raw;
    void *lock_ids_raw = &gArenaWork_0056;
    const u8 *veh_lock_ids = lock_ids_raw;
    void *corners_a_x_raw = &gBhConstFlt_0145;
    const f32 *corners_a_x = corners_a_x_raw;
    void *corners_a_z_raw = &gBhConstFlt_0146;
    const f32 *corners_a_z = corners_a_z_raw;
    void *corners_b_x_raw = &gArenaWork_0663;
    const f32 *corners_b_x = corners_b_x_raw;
    void *corners_b_z_raw = &gBhConstFlt_0147;
    const f32 *corners_b_z = corners_b_z_raw;
    s16 self_slot = AlienHarvesters_098(veh_words);
    s16 self_active_idx = AlienHarvesters_097(self_slot);
    void *active_veh_raw = BhVehLogic_ResolveAddr(gArenaWork_0528);
    s16 active_idx;

    if (gArenaWork_0543 == 0) {
        return NULL;
    }

    for (active_idx = (s16)(gArenaWork_0543 - 1); active_idx >= 0; active_idx--) {
        u8 other_slot = active_slots[active_idx];
        BhVehLogicEntity *other;
        void *other_raw;
        s16 *other_words;
        BhVehLogicVehicleType *other_type;
        void *other_type_raw;
        s32 dx;
        s32 dz;
        s32 abs_dx;
        s32 abs_dz;
        s32 range;
        s32 hit;

        if ((veh_raw == active_veh_raw) && (active_idx == gArenaWork_0637)) {
            continue;
        }
        if ((s16)other_slot == self_slot) {
            continue;
        }

        other = &vehicles[other_slot];
        other_raw = other;
        other_words = other_raw;

        if ((gBhState_0004 == BH_VEH_LOGIC_ERA_2) &&
            (veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) &&
            (other->type_id == BH_VEH_LOGIC_TYPE_HOVER)) {
            continue;
        }
        if ((other->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) &&
            (veh->type_id == BH_VEH_LOGIC_TYPE_HOVER)) {
            continue;
        }

        other_type = &veh_types[other->type_id];
        other_type_raw = other_type;
        dx = veh->pos_x - other->pos_x;
        dz = veh->pos_z - other->pos_z;
        abs_dx = (dx >= 0) ? dx : -dx;
        abs_dz = (dz >= 0) ? dz : -dz;
        range = (s32)other_type->cull_radius + (s32)vtype->cull_radius;

        if ((abs_dx >= range) || (abs_dz >= range)) {
            continue;
        }

        hit = 0;
        BhVehLogic_SetOtherCtx(other_words);

        if ((gArenaWork_0660 == 2) && (gArenaWork_0661 == 2)) {
            if ((WorldGrid_040(veh_words, vtype_ptr, other_words, other_type_raw) != 0) &&
                (VehiclePhysics_047(veh_words, other_words, 0, 0) != 0)) {
                hit = 1;
            }
        } else {
            s16 other_y = other->pos_y;
            s16 veh_y = veh->pos_y;

            if (((other_type->height_38 + other_y) < veh_y) ||
                ((veh_types[veh->type_id].height_38 + veh_y) < other_y)) {
                continue;
            }

            if (gArenaWork_0660 == 2) {
                if ((BhVehLogic_CircleBoxTest(veh->pos_x, veh->pos_z, vtype->cull_radius, other_type) != 0) &&
                    (VehiclePhysics_047(veh_words, other_words, 0, 0) != 0)) {
                    hit = 1;
                }
            } else if (gArenaWork_0661 == 2) {
                if ((VehiclePhysics_079(other->pos_x, other->pos_z, (s32)other_type->cull_radius, NULL) != 0) &&
                    (VehiclePhysics_047(veh_words, other_words, 0, 0) != 0)) {
                    hit = 1;
                }
            } else {
                s32 k;

                for (k = 0; k < BH_VEH_LOGIC_CORNER_COUNT; k++) {
                    if ((VehiclePhysics_077(
                             (s16)(s32)(corners_a_x[k] + (f32)veh->pos_x),
                             (s16)(s32)(corners_a_z[k] + (f32)veh->pos_z)
                         ) != 0) &&
                        (VehiclePhysics_047(veh_words, other_words, (s32)corners_a_x[k], (s32)corners_a_z[k]) != 0)) {
                        hit = 1;
                        break;
                    }
                }

                for (k = 0; k < BH_VEH_LOGIC_CORNER_COUNT; k++) {
                    if ((VehiclePhysics_076(
                             (s16)(s32)(corners_b_x[k] + (f32)other->pos_x),
                             (s16)(s32)(corners_b_z[k] + (f32)other->pos_z)
                         ) != 0) &&
                        (VehiclePhysics_047(veh_words, other_words, (s32)corners_b_x[k], (s32)corners_b_z[k]) != 0)) {
                        hit = 1;
                        break;
                    }
                }
            }
        }

        if (hit == 0) {
            if ((other->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) ||
                (veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT)) {
                gBhState_0481 = 0;
            }
            continue;
        }

        if ((gBhState_0004 == BH_VEH_LOGIC_ERA_4) && (veh->type_id == BH_VEH_LOGIC_TYPE_10)) {
            s16 min_fuel = (s16)(other_type->fuel_init_61 << 8);

            if (other->fuel_3C < min_fuel) {
                other->fuel_3C = min_fuel;
                gArenaWork_0020 += 1;
            }
        }

        if (((veh->flags_20 & BH_VEH_LOGIC_FLAG_LOCKED_400) != 0U) &&
            (other->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT)) {
            if (probe_only == 0) {
                WeaponsAnd_053(other_words, (s16)(s32)(veh->forward_speed * BH_VEH_LOGIC_RAM_DAMAGE_SCALE));
                if ((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U) {
                    VehiclePhysics_094(BH_VEH_LOGIC_CMD_ENTITY_BOUNCE, other_words);
                }
            }
            return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_MOUNT_7);
        }

        if ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) &&
            ((other->flags_20 & BH_VEH_LOGIC_FLAG_LOCKED_400) == 0U)) {
            if (((gBhState_0025 & BH_VEH_LOGIC_PAD_FLAG_ACTION) == 0U) &&
                (gBhState_0481 == 0) &&
                (probe_only == 0)) {
                if ((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U) {
                    VehiclePhysics_094(BH_VEH_LOGIC_CMD_ENTITY_BOUNCE, other_words);
                }
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_MOUNT_7);
            }
            if (probe_only != 0) {
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_MOUNT_7);
            }
            if (BhVehLogic_QueryUnlockFlag(veh_lock_ids[other_slot]) == 0) {
                if (veh_lock_ids[other_slot] == BH_VEH_LOGIC_LOCK_TYPE_3) {
                    Comms_Routine_041(BH_VEH_LOGIC_COMMS_LOCKED_TYPE3);
                    return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_MOUNT_7);
                }
                if (!((gBhState_0004 == BH_VEH_LOGIC_ERA_1) && (other->type_id == BH_VEH_LOGIC_TYPE_12)) &&
                    !((gBhState_0004 == BH_VEH_LOGIC_ERA_4) && (other->type_id == BH_VEH_LOGIC_TYPE_12)) &&
                    (other->type_id != BH_VEH_LOGIC_TYPE_13)) {
                    Comms_Routine_041(BH_VEH_LOGIC_COMMS_LOCKED_DEFAULT);
                }
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_MOUNT_7);
            }
            if ((gArenaWork_0627 != 0) ||
                (DestructiblesAnd_083(BH_VEH_LOGIC_SHIELD_OBJ_KIND, other_slot) != 0)) {
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_MOUNT_7);
            }

            {
                void *mount_pos_raw = &gArenaWork_0529;
                BhVehLogicMountPos *mount_pos = mount_pos_raw;
                void *flash_rgb_raw = &gArenaWork_0531;
                BhVehLogicColorRgb *flash_rgb = flash_rgb_raw;
                void *player_veh_raw = BhVehLogic_ResolveAddr(gBhState_0019);
                s16 *player_veh_words = player_veh_raw;

                mount_pos->x = veh->pos_x;
                mount_pos->z = veh->pos_z;
                flash_rgb->r = BH_VEH_LOGIC_SPARK_RGB_VAL;
                flash_rgb->g = BH_VEH_LOGIC_SPARK_RGB_VAL;
                flash_rgb->b = BH_VEH_LOGIC_SPARK_RGB_VAL;
                AlienHarvesters_018(0, (s16)other_slot, self_active_idx, player_veh_words);
                gArenaWork_0627 = BH_VEH_LOGIC_MOUNT_COOLDOWN;
                gBhState_0481 = 0;
                return NULL;
            }
        }

        if (((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U) && (probe_only == 0)) {
            VehiclePhysics_094(BH_VEH_LOGIC_CMD_ENTITY_BOUNCE, other_words);
        }
        gArenaWork_0031 |= BH_VEH_LOGIC_ARENA_SET_COLLIDED;
        gArenaWork_0534 = BhVehLogic_ToGuestAddr(other_words);
        return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
    }

    return NULL;
}

/* Master vehicle collision evaluator across pickups, force boxes, terrain grids, obstacles, props, and entities. */
s16 *VehiclePhysics_101(s16 *veh_words, s32 probe_only) {
    void *veh_raw = veh_words;
    BhVehLogicEntity *veh = veh_raw;
    void *veh_types_raw = &gArenaWork_0017;
    BhVehLogicVehicleType *veh_types = veh_types_raw;
    BhVehLogicVehicleType *vtype = &veh_types[veh->type_id];
    void *vtype_raw = vtype;
    void *corners_x_raw = &gBhConstFlt_0145;
    const f32 *corners_x = corners_x_raw;
    void *corners_z_raw = &gBhConstFlt_0146;
    const f32 *corners_z = corners_z_raw;
    void *era_heights_raw = &gGameData_0030;
    const s16 *era_heights = era_heights_raw;
    void *era_radii_raw = &gGameData_0032;
    const s16 *era_radii = era_radii_raw;
    void *beam_end_raw = &gArenaWork_0521;
    const BhVehLogicBeamTarget *beam_end = beam_end_raw;
    void *obs_end_raw = &gArenaWork_0862;
    BhVehLogicObstacle *obs_end = obs_end_raw;
    void *props_raw = &gBhState_0015;
    BhVehLogicProp *props = props_raw;
    void *prop_defs_raw = &gArenaWork_0105;
    const BhVehLogicPropDef *prop_defs = prop_defs_raw;
    void *sub_boxes_raw = &gBhState_0205;
    const BhVehLogicPropSubBox *sub_boxes = sub_boxes_raw;
    s16 veh_bot_y;
    s16 veh_top_y;
    s16 *hit_res;
    s32 i;

    (void)AlienHarvesters_098(veh_words);
    gArenaWork_0031 &= (s32)BH_VEH_LOGIC_ARENA_CLEAR_COLLIDED;

    if ((gBhState_0004 == BH_VEH_LOGIC_ERA_2) && (veh->type_id == BH_VEH_LOGIC_TYPE_HOVER)) {
        return NULL;
    }

    VehiclePhysics_074(veh_words);
    veh_bot_y = veh->pos_y;
    veh_top_y = (s16)(veh_bot_y + vtype->height_38);

    if (probe_only == 0) {
        VehiclePhysics_098(veh_words, vtype_raw);
    }

    hit_res = VehiclePhysics_099(veh_words, vtype_raw, probe_only);
    if (hit_res != NULL) {
        return hit_res;
    }

    if (gBhState_0004 == BH_VEH_LOGIC_ERA_1) {
        for (i = 0; i < BH_VEH_LOGIC_BEAM_TARGET_COUNT; i++) {
            const BhVehLogicBeamTarget *beam = &beam_end[-i];

            if ((beam->y != BH_VEH_LOGIC_SENTINEL_MIN) &&
                (veh_top_y >= beam->ground_y) &&
                (beam->y >= veh_bot_y) &&
                (VehiclePhysics_076(beam->x, beam->z) != 0)) {
                if (probe_only == 0) {
                    AlienHarvesters_111(veh_words, (f32)(veh->speed_fixed >> 1));
                    veh->vel_x /= 2.0f;
                    veh->vel_z /= 2.0f;
                }
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
            }
        }
    }

    {
        s32 min_x = BH_VEH_LOGIC_SENTINEL_MAX;
        s32 min_z = BH_VEH_LOGIC_SENTINEL_MAX;
        s32 max_x = BH_VEH_LOGIC_SENTINEL_MIN;
        s32 max_z = BH_VEH_LOGIC_SENTINEL_MIN;
        s32 grid_hit = 0;
        s32 grid_prop_hit = 0;
        s16 start_x;
        s32 start_z;
        s32 end_x;
        s32 end_z;
        s16 gx;

        for (i = 0; i < BH_VEH_LOGIC_CORNER_COUNT; i++) {
            s32 cx = (s32)(corners_x[i] + (f32)veh->pos_x);
            s32 cz = (s32)(corners_z[i] + (f32)veh->pos_z);

            if (cx <= min_x) {
                min_x = cx;
            }
            if (cx >= max_x) {
                max_x = cx;
            }
            if (cz <= min_z) {
                min_z = cz;
            }
            if (cz >= max_z) {
                max_z = cz;
            }
        }

        start_x = (s16)((min_x & BH_VEH_LOGIC_CELL_MASK) | BH_VEH_LOGIC_CELL_CENTER);
        end_x = max_x + BH_VEH_LOGIC_CELL_STEP;
        start_z = (min_z & BH_VEH_LOGIC_CELL_MASK) | BH_VEH_LOGIC_CELL_CENTER;
        end_z = max_z + BH_VEH_LOGIC_CELL_STEP;

        for (gx = start_x; (s32)gx < end_x; gx = (s16)(gx + BH_VEH_LOGIC_CELL_STEP)) {
            s32 gz;

            for (gz = start_z; gz < end_z; gz += BH_VEH_LOGIC_CELL_STEP) {
                s32 grid_obj = WorldGrid_008(gx, (s16)gz);

                if (grid_obj > 0) {
                    s32 table_idx = ((gBhState_0004 - 1) * BH_VEH_LOGIC_ERA_PROP_STRIDE) + grid_obj;

                    if (((era_heights[table_idx] + AlienHarvesters_082(gx, (s16)gz)) >= veh->pos_y) &&
                        (VehiclePhysics_079(gx, (s16)gz, (s32)era_radii[table_idx], NULL) != 0)) {
                        grid_hit = 1;
                        if (VehiclePhysics_069(grid_obj, veh_words, gx, (s16)gz) == 0) {
                            if (probe_only == 0) {
                                VehiclePhysics_094(
                                    BH_VEH_LOGIC_CMD_GRID_IMPACT,
                                    BhVehLogic_CmdPtrArg(WorldGrid_009(gx, (s16)gz))
                                );
                            }
                        } else {
                            grid_prop_hit = 1;
                        }
                    }
                }
            }
        }

        if (grid_hit != 0) {
            return BhVehLogic_StatusCode(
                (grid_prop_hit != 0) ? BH_VEH_LOGIC_HIT_PROP_3 : BH_VEH_LOGIC_HIT_SOLID_6
            );
        }
    }

    if (!((gBhState_0004 == BH_VEH_LOGIC_ERA_3) && (veh->type_id == BH_VEH_LOGIC_TYPE_0D))) {
        for (i = 0; i < BH_VEH_LOGIC_OBSTACLE_COUNT; i++) {
            BhVehLogicObstacle *obs = &obs_end[-i];
            s16 hit_y = 0;

            if ((obs->kind_00 >= BH_VEH_LOGIC_OBSTACLE_MIN_KIND) &&
                (WorldGrid_008(obs->probe_x, obs->probe_z) != 0) &&
                (VehiclePhysics_083(obs->x0, obs->z0, obs->x1, obs->z1, &hit_y) != 0) &&
                (((hit_y + obs->top_offset) - obs->y0_offset) >= veh_bot_y)) {
                void *obs_raw = obs;
                s32 *obs_s32 = obs_raw;

                if (VehiclePhysics_070(obs_s32, veh_words) != 0) {
                    return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_OBSTACLE_8);
                }
                if (probe_only == 0) {
                    VehiclePhysics_094(
                        BH_VEH_LOGIC_CMD_GRID_IMPACT,
                        BhVehLogic_CmdPtrArg(WorldGrid_009(obs->probe_x, obs->probe_z))
                    );
                }
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
            }
        }
    }

    if (((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) == 0U) &&
        (gBhState_0004 == BH_VEH_LOGIC_ERA_1)) {
        for (i = BH_VEH_LOGIC_CORNER_COUNT - 1; i >= 0; i--) {
            if (VehiclePhysics_088(
                    (s16)(s32)(corners_x[i] + veh->world_x),
                    (s16)(s32)veh->world_y,
                    (s16)(s32)(corners_z[i] + veh->world_z),
                    vtype->height_38
                ) != 0) {
                return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
            }
        }
    }

    {
        /* Step forward through z-sorted placed props starting at VehiclePhysics_128's slot index. */
        s32 prop_idx = (s32)VehiclePhysics_128((s16)(veh->pos_z - BH_VEH_LOGIC_PROP_Z_MARGIN));
        while ((prop_idx < BH_VEH_LOGIC_PROP_LIMIT) &&
               (veh->pos_z >= (props[prop_idx].pos_z - BH_VEH_LOGIC_PROP_Z_MARGIN))) {
            BhVehLogicProp *prop = &props[prop_idx];
            u32 pflags = prop->flags_08 >> BH_VEH_LOGIC_PROP_FLAG_SHIFT;

            if (((pflags & BH_VEH_LOGIC_PROP_FLAG_ACTIVE) != 0U) &&
                ((pflags & BH_VEH_LOGIC_PROP_FLAG_HIDDEN) == 0U)) {
                const BhVehLogicPropDef *pdef = &prop_defs[prop->def_idx];
                s32 sub_idx;

                for (sub_idx = 0; sub_idx < (s32)pdef->sub_box_count; sub_idx++) {
                    const BhVehLogicPropSubBox *sub = &sub_boxes[(s32)pdef->sub_box_idx - sub_idx];
                    s16 box_min_y = (s16)(prop->pos_y + sub->min_y);
                    s16 box_max_y = (s16)(prop->pos_y + sub->max_y);
                    s16 box_x = sub->half_x;
                    s16 box_z = sub->half_z;

                    VehiclePhysics_121((s16)(prop->flags_08 & BH_VEH_LOGIC_PROP_ROT_MASK), &box_x, &box_z);
                    box_x = (s16)(box_x + prop->pos_x);
                    box_z = (s16)(box_z + prop->pos_z);

                    if ((BhVehLogic_IntervalsOverlap(veh_bot_y, veh_top_y, box_min_y, box_max_y) != 0) &&
                        (VehiclePhysics_076(box_x, box_z) != 0)) {
                        if (probe_only == 0) {
                            if (((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) != 0U) &&
                                ((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) == 0U)) {
                                void *prop_raw = prop;

                                VehiclePhysics_094(BH_VEH_LOGIC_CMD_PROP_IMPACT, prop_raw);
                            }
                            AlienHarvesters_111(veh_words, (f32)(veh->speed_fixed >> 1));
                            veh->vel_x /= 2.0f;
                            veh->vel_z /= 2.0f;
                            if ((gBhState_0004 == BH_VEH_LOGIC_ERA_4) &&
                                (veh->type_id == BH_VEH_LOGIC_TYPE_BOAT) &&
                                (veh->speed_fixed >= BH_VEH_LOGIC_PROP_DESTROY_SPEED_02) &&
                                ((pflags & BH_VEH_LOGIC_PROP_FLAG_INDESTRUCT) == 0U) &&
                                ((pdef->extent_x * pdef->extent_z) < BH_VEH_LOGIC_PROP_AREA_FREE)) {
                                VehiclePhysics_156(prop_idx & 0xFF);
                            }
                        }
                        return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_IMPACT_9);
                    }
                }
            }
            prop_idx++;
        }
    }

    hit_res = BhVehLogic_CheckSectorCollision(veh, vtype, probe_only, veh_bot_y, veh_top_y);
    if (hit_res != NULL) {
        return hit_res;
    }

    hit_res = VehiclePhysics_096(veh_words, probe_only);
    if (hit_res != NULL) {
        return hit_res;
    }

    (void)VehiclePhysics_081();

    hit_res = VehiclePhysics_097(veh_words, probe_only);
    if (hit_res != NULL) {
        return hit_res;
    }

    {
        u32 type_flags = vtype->flags_4C;
        s16 veh_y = veh->pos_y;

        if (((gArenaWork_0009 >= veh_y) && ((type_flags & BH_VEH_LOGIC_TYPE_FLAG_GROUND_CTL) == 0U)) ||
            (((type_flags & BH_VEH_LOGIC_TYPE_FLAG_GROUND_CTL) == 0U) &&
             ((type_flags & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) == 0U) &&
             ((type_flags & BH_VEH_LOGIC_TYPE_FLAG_NO_WATER_FX) != 0U))) {
            for (i = BH_VEH_LOGIC_CORNER_COUNT - 1; i >= 0; i--) {
                s16 shore_y = AlienHarvesters_082(
                    (s16)(s32)(corners_x[i] + (f32)veh->pos_x),
                    (s16)(s32)(corners_z[i] + (f32)veh->pos_z)
                );

                if ((gArenaWork_0009 < shore_y) && (shore_y >= veh_bot_y)) {
                    return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
                }
            }
        } else {
            u16 flags = veh->flags_20;

            if (((((flags & BH_VEH_LOGIC_FLAG_AIRBORNE) == 0U) ||
                  ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) && (gArenaWork_0009 >= veh_y)))) &&
                ((flags & BH_VEH_LOGIC_FLAG_SUBMERGED) == 0U) &&
                ((flags & BH_VEH_LOGIC_FLAG_DISABLED) == 0U)) {
                for (i = BH_VEH_LOGIC_CORNER_COUNT - 1; i >= 0; i--) {
                    s16 cx = (s16)(s32)(corners_x[i] + veh->world_x);
                    s16 cz = (s16)(s32)(corners_z[i] + veh->world_z);

                    if ((AlienHarvesters_093(cx, cz) >= BH_VEH_LOGIC_SLOPE_STEEP_MIN) &&
                        ((PlayerControl_012(cx, cz) >> 8) >= gArenaWork_0009) &&
                        (VehiclePhysics_113(veh_words, i) != 0)) {
                        return BhVehLogic_StatusCode(BH_VEH_LOGIC_HIT_SOLID_6);
                    }
                }
            }
        }
    }

    hit_res = VehiclePhysics_100(veh_words, vtype_raw, probe_only);
    if (hit_res != NULL) {
        return hit_res;
    }

    return NULL;
}

/* Computes target pitch, target roll, and movement slope angle for a vehicle over terrain. */
s16 VehiclePhysics_102(s16 *veh_words) {
    void *veh_raw = veh_words;
    BhVehLogicEntity *veh = veh_raw;
    void *veh_types_raw = &gArenaWork_0017;
    const BhVehLogicVehicleType *veh_types = veh_types_raw;
    const BhVehLogicVehicleType *vtype = &veh_types[veh->type_id];
    u16 flags;
    s16 move_slope;

    if ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) ||
        ((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(1);
    }

    flags = veh->flags_20;
    if ((((flags & BH_VEH_LOGIC_FLAG_SUBMERGED) == 0U) &&
         ((flags & BH_VEH_LOGIC_FLAG_DISABLED) == 0U)) ||
        ((flags & BH_VEH_LOGIC_FLAG_NO_STEP_UP) != 0U)) {
        veh->pitch_target_2A = BhVehLogic_QuerySlope(AlienHarvesters_090, veh_words, veh->yaw, (s32)vtype->dim_36);
        veh->roll_target_28 = BhVehLogic_QuerySlope(
            AlienHarvesters_090,
            veh_words,
            (s16)(veh->yaw - BH_VEH_LOGIC_ANGLE_90),
            (s32)vtype->dim_34
        );
        move_slope = BhVehLogic_QuerySlope(
            AlienHarvesters_092,
            veh_words,
            veh->move_yaw,
            (s32)vtype->dim_36 + (s32)veh->speed_fixed
        );
    } else {
        veh->pitch_target_2A = BhVehLogic_QuerySlope(AlienHarvesters_089, veh_words, veh->yaw, (s32)vtype->dim_36);
        veh->roll_target_28 = BhVehLogic_QuerySlope(
            AlienHarvesters_089,
            veh_words,
            (s16)(veh->yaw - BH_VEH_LOGIC_ANGLE_90),
            (s32)vtype->dim_34
        );
        move_slope = BhVehLogic_QuerySlope(AlienHarvesters_089, veh_words, veh->move_yaw, (s32)vtype->dim_36);
    }

    if ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) ||
        ((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(0);
    }

    return move_slope;
}

/* Computes quarter-scaled squared XZ distance between a 32-bit point and a 16-bit target coordinate. */
s32 VehiclePhysics_103(s32 x0, s32 z0, s16 x1, s16 z1) {
    s32 dx = (x0 - (s32)x1) >> 2;
    s32 dz = (z0 - (s32)z1) >> 2;

    return (dx * dx) + (dz * dz);
}

/* Resets all vehicles (radius == 0) or nearby unmounted vehicles within radius from level start info. */
void VehiclePhysics_104(s32 center_x, s32 center_z, s32 radius) {
    void *vehicles_raw = &gBhState_0011;
    BhVehLogicEntity *vehicles = vehicles_raw;
    void *veh_types_raw = &gArenaWork_0017;
    const BhVehLogicVehicleType *veh_types = veh_types_raw;
    void *start_infos_raw = &gArenaWork_0106;
    const BhVehLogicStartInfo *start_infos = start_infos_raw;
    void *active_slots_raw = &gArenaWork_0535;
    const u8 *active_slots = active_slots_raw;
    s32 i;

    if (radius == 0) {
        for (i = BH_VEH_LOGIC_VEHICLE_SLOTS - 1; i >= 1; i--) {
            BhVehLogic_ResetVehicleFromStart(&vehicles[i], &start_infos[i], veh_types);
        }
    } else if (gArenaWork_0543 > 0) {
        void *active_veh_raw = BhVehLogic_ResolveAddr(gBhState_0019);
        s32 scaled_rad = radius >> 2;
        s32 rad_sq = scaled_rad * scaled_rad;

        for (i = (s32)gArenaWork_0543 - 1; i >= 0; i--) {
            BhVehLogicEntity *veh = &vehicles[active_slots[i]];
            void *veh_raw = veh;

            if ((veh_raw != active_veh_raw) &&
                (VehiclePhysics_103(center_x, center_z, veh->pos_x, veh->pos_z) < rad_sq)) {
                const BhVehLogicStartInfo *start = &start_infos[veh->start_info_idx_46 & BH_VEH_LOGIC_START_INDEX_MASK];

                BhVehLogic_ResetVehicleFromStart(veh, start, veh_types);
            }
        }
    }

    AlienHarvesters_095();
    AlienHarvesters_096();
}

/* Updates all 128 vehicle slots per frame, including spiral ascension for active type-0x11 craft. */
s32 VehiclePhysics_105(void) {
    void *vehicles_raw = &gBhState_0011;
    BhVehLogicEntity *vehicles = vehicles_raw;
    s32 i;

    for (i = BH_VEH_LOGIC_VEHICLE_SLOTS - 1; i >= 0; i--) {
        BhVehLogicEntity *slot = &vehicles[i];
        void *slot_raw = slot;
        s16 *slot_words = slot_raw;

        if ((slot->type_id == BH_VEH_LOGIC_TYPE_11) &&
            ((slot->flags_20 & BH_VEH_LOGIC_FLAG_SPAWNED) == 0U)) {
            if (slot->timer_1E >= BH_VEH_LOGIC_SPIRAL_MAX_TICKS) {
                continue;
            }

            slot->timer_1E = (s16)(slot->timer_1E + 1);
            slot->move_yaw = (s16)(slot->move_yaw + BH_VEH_LOGIC_SPIRAL_YAW_STEP);
            AlienHarvesters_111(slot_words, (f32)((f64)slot->timer_1E * BH_VEH_LOGIC_SPIRAL_SPEED_STEP));
            slot->move_pitch = (s16)(slot->move_pitch + BH_VEH_LOGIC_SPIRAL_PITCH_STEP);
            slot->roll_08 = (s16)(slot->roll_08 + BH_VEH_LOGIC_SPIRAL_ROLL_STEP);
            slot->yaw = slot->move_yaw;
            slot->pitch_0A = (s16)(slot->move_pitch * BH_VEH_LOGIC_SPIRAL_PITCH_MULT);

            {
                s16 cos_heading = coss((u16)((slot->move_yaw + BH_VEH_LOGIC_ANGLE_90) & BH_VEH_LOGIC_ANGLE_U16_MASK));
                s16 sin_heading = sins((u16)((slot->move_yaw + BH_VEH_LOGIC_ANGLE_90) & BH_VEH_LOGIC_ANGLE_U16_MASK));
                f64 cos_pitch = (f64)(f32)coss((u16)slot->move_pitch) / BH_VEH_LOGIC_TRIG_SCALE;
                f64 sin_pitch = (f64)(f32)sins((u16)slot->move_pitch) / BH_VEH_LOGIC_TRIG_SCALE;

                AlienHarvesters_108(
                    slot_words,
                    (f32)(cos_pitch * ((f64)(f32)cos_heading / BH_VEH_LOGIC_TRIG_SCALE) * (f64)slot->forward_speed)
                );
                AlienHarvesters_109(slot_words, (f32)(sin_pitch * (f64)slot->forward_speed));
                AlienHarvesters_110(
                    slot_words,
                    (f32)(cos_pitch * ((f64)(f32)sin_heading / BH_VEH_LOGIC_TRIG_SCALE) * (f64)slot->forward_speed)
                );
            }
        }

        VehiclePhysics_060(slot_words);
        VehiclePhysics_064(slot_words);
    }

    return 0;
}

/* Restores a vehicle slot's world position and orientation from the saved checkpoint transform. */
void VehiclePhysics_106(s16 *veh_words) {
    void *veh_raw = veh_words;
    BhVehLogicEntity *veh = veh_raw;

    AlienHarvesters_112(veh_words, BhVehLogic_U32BitsToF32(gArenaWork_0559));
    AlienHarvesters_113(veh_words, gBhConstFlt_0122);
    AlienHarvesters_114(veh_words, gArenaWork_0560);
    veh->yaw = gArenaWork_0561;
    veh->pitch_0A = gArenaWork_0562;
    veh->roll_08 = gArenaWork_0563;
}

/* Respawns the player vehicle at its checkpoint transform with splash/ripple effects and camera reset. */
void VehiclePhysics_107(s16 *veh_words) {
    void *veh_raw = veh_words;
    const BhVehLogicEntity *veh = veh_raw;

    VehiclePhysics_106(veh_words);
    BhVehLogic_UnmountPlayer(BhVehLogic_ResolveAddr(gBhState_0214), 1);
    AlienHarvesters_139(veh_words, 0);
    DestructiblesAnd_054(veh->pos_x, veh->pos_y, veh->pos_z, BH_VEH_LOGIC_RESPAWN_SPLASH_RAD);
    WaveAnd_046(veh->pos_x, veh->pos_y, veh->pos_z, BH_VEH_LOGIC_RESPAWN_WAVE_SCALE);
    gArenaWork_0565 = 0;
    gArenaWork_0530 = BhVehLogic_ToGuestAddr(veh_words);
    gArenaWork_0640 = BH_VEH_LOGIC_RESPAWN_COUNTDOWN;
    gArenaWork_0532 = 0U;

    if (((gArenaWork_0031 & BH_VEH_LOGIC_ARENA_FLAG_CAM_RESET) != 0) &&
        (gBhState_0043 != BH_VEH_LOGIC_CAM_MODE_5) &&
        (gBhState_0043 != BH_VEH_LOGIC_CAM_MODE_6) &&
        (gBhState_0043 != BH_VEH_LOGIC_CAM_MODE_7)) {
        gBhState_0043 = BH_VEH_LOGIC_CAM_MODE_4;
    }
}

/* Clamps vehicle altitude to terrain, ceiling, and water buoyancy limits, emitting water splashes and wakes. */
void VehiclePhysics_108(s16 *veh_words) {
    void *veh_raw = veh_words;
    BhVehLogicEntity *veh = veh_raw;
    void *veh_types_raw = &gArenaWork_0017;
    const BhVehLogicVehicleType *veh_types = veh_types_raw;
    const BhVehLogicVehicleType *vtype = &veh_types[veh->type_id];
    void *mode_table_raw = &gGameData_0270;
    const BhVehLogicModeEntry *mode_table = mode_table_raw;
    const BhVehLogicModeEntry *mode_entry = &mode_table[vtype->mode_table_idx_55];
    s32 was_above_water = (gArenaWork_0009 < veh->pos_y);
    s16 ground_y = 0;
    s16 roof_min = 0;
    s16 roof_max = 0;
    s16 clamp_y;

    if ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) ||
        ((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(1);
    }

    (void)AlienHarvesters_083(veh->pos_x, veh->pos_z, &ground_y, &roof_min, &roof_max);

    if ((veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) ||
        ((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(0);
    }

    if (veh->type_id == BH_VEH_LOGIC_TYPE_ON_FOOT) {
        ground_y = AlienHarvesters_082(veh->pos_x, veh->pos_z);
    }
    if (((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_BUOYANT) == 0U) && (ground_y < gArenaWork_0009)) {
        ground_y = (s16)gArenaWork_0009;
    }

    clamp_y = ground_y;
    if (((veh->flags_20 & BH_VEH_LOGIC_FLAG_SUBMERGED) != 0U) && (roof_max >= ground_y)) {
        clamp_y = roof_max;
    }

    if ((veh->flags_20 & BH_VEH_LOGIC_FLAG_AIRBORNE) == 0U) {
        s16 cur_y = veh->pos_y;

        if ((clamp_y + BH_VEH_LOGIC_WATER_ENTRY_MARGIN) < cur_y) {
            veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_LOGIC_FLAG_AIRBORNE);
        } else if ((veh->type_id != BH_VEH_LOGIC_TYPE_ON_FOOT) ||
                   ((clamp_y - BH_VEH_LOGIC_SECTOR_STEP_HEIGHT) < cur_y) ||
                   (clamp_y == ground_y)) {
            AlienHarvesters_113(veh_words, (f32)clamp_y);
        }
    } else {
        s16 cur_y = veh->pos_y;

        if (cur_y < clamp_y) {
            VehiclePhysics_048(veh_words);
            VehiclePhysics_049(veh_words, (s32)clamp_y);
            AlienHarvesters_113(veh_words, (f32)clamp_y);
        } else {
            u32 type_flags = vtype->flags_4C;

            if (((type_flags & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U) &&
                (cur_y < gArenaWork_0009) &&
                ((veh_raw != BhVehLogic_ResolveAddr(gBhState_0019)) ||
                 (gArenaWork_0565 != BH_VEH_LOGIC_SPAWN_FLASH_LIMIT))) {
                s16 pitch = veh->pitch_0A;
                s16 pitch_lim = mode_entry->pitch_limit_08;

                if (pitch < pitch_lim) {
                    if ((type_flags & BH_VEH_LOGIC_TYPE_FLAG_BUOYANT) == 0U) {
                        VehiclePhysics_048(veh_words);
                        VehiclePhysics_049(veh_words, gArenaWork_0009);
                    } else if ((f32)mode_entry->pitch_speed_thresh_02 < veh->forward_speed) {
                        if ((type_flags & BH_VEH_LOGIC_TYPE_FLAG_ALT_WATER) != 0U) {
                            veh->pos_y = (s16)((vtype->height_38 >> 1) + gArenaWork_0009 + 1);
                        } else {
                            veh->pos_y = (s16)(gArenaWork_0009 + 1);
                            if (veh->move_pitch < 0) {
                                veh->move_pitch = 0;
                            }
                            if (veh->pitch_0A > 0) {
                                veh->pitch_0A = (s16)(veh->pitch_0A - BH_VEH_LOGIC_WATER_PITCH_STEP);
                            }
                        }
                        if (veh->vel_y < 0.0f) {
                            veh->vel_y = 0.0f;
                        }
                    }
                } else {
                    s32 *veh_s32 = veh_raw;

                    WeaponsAnd_052(veh_s32, (s16)((s32)(pitch - pitch_lim) >> 3));
                }
            } else if (((type_flags & BH_VEH_LOGIC_TYPE_FLAG_AIRCRAFT) != 0U) &&
                       (gArenaWork_0607 < (veh->pos_y - AlienHarvesters_086(veh->pos_x, veh->pos_z)))) {
                if (veh->vel_y > 0.0f) {
                    veh->vel_y = 0.0f;
                }
                if ((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_ALT_WATER) == 0U) {
                    if (veh->move_pitch > 0) {
                        veh->move_pitch = 0;
                    }
                    if (veh->pitch_0A < 0) {
                        veh->pitch_0A = (s16)(veh->pitch_0A + BH_VEH_LOGIC_WATER_PITCH_STEP);
                    }
                }
                AlienHarvesters_113(
                    veh_words,
                    (f32)(AlienHarvesters_086(veh->pos_x, veh->pos_z) + gArenaWork_0607)
                );
            }
        }
    }

    if ((gArenaWork_0009 >= veh->pos_y) &&
        (veh->type_id != BH_VEH_LOGIC_TYPE_ON_FOOT) &&
        (veh_raw == BhVehLogic_ResolveAddr(gBhState_0019)) &&
        ((vtype->flags_4C & BH_VEH_LOGIC_TYPE_FLAG_NO_WATER_FX) == 0U)) {
        if (was_above_water != 0) {
            AlienHarvesters_106(
                veh_words,
                veh->pos_x,
                veh->pos_z,
                (s16)(vtype->cull_radius + veh->speed_fixed)
            );
            return;
        }
        if (((f64)veh->forward_speed > BH_VEH_LOGIC_WATER_WAKE_MIN_SPEED) &&
            ((gBhState_0017 & BH_VEH_LOGIC_TICK_ODD_MASK) != 0U)) {
            DestructiblesAnd_057(veh_words);
            WaveAnd_060(veh->pos_x, veh->pos_y, veh->pos_z, BH_VEH_LOGIC_WATER_WAKE_PARAM);
        }
    }
}
