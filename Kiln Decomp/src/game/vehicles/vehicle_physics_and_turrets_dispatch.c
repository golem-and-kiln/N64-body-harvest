/* Vehicle physics dispatch, terrain/water drag integration, rail/carrier motion, collision momentum checks, and drop-pod launch sequencing. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_dispatch.h"

STATIC_ASSERT(sizeof(BhVehDispEntity) == 0x5C, "BhVehDispEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVehDispVehicleType) == 0x70, "BhVehDispVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVehDispModeTableEntry) == 0x0A, "BhVehDispModeTableEntry must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhVehDispSurfaceInfo) == 0x10, "BhVehDispSurfaceInfo must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVehDispAnchorNode) == 0x18, "BhVehDispAnchorNode must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehDispEraThresholdRow) == 0x20, "BhVehDispEraThresholdRow must be 0x20 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhVehDisp_AddrToPtr(u32 addr) {
    BhVehDispAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhVehDisp_PtrToAddr(const void *ptr) {
    BhVehDispAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static const BhVehDispVehicleType *BhVehDisp_GetArchetypes(void) {
    void *types_raw = &gArenaWork_0017;

    return types_raw;
}

/* Calls AlienHarvesters_104 and preserves its f32 horizontal speed return in $f0. */
static f32 BhVehDisp_GetHorizSpeed(s16 *entity_words) {
    BhVehDispFnBridge bridge;

    bridge.speed_void_fn = AlienHarvesters_104;
    return bridge.speed_f32_fn(entity_words);
}

/* Calls BhWorld_TestBitmaskPair with its real two-argument s32 return ABI. */
static s32 BhVehDisp_TestBitmaskPair(s32 high_word, s32 bit_index) {
    BhVehDispFnBridge bridge;

    bridge.bitmask_void_fn = BhWorld_TestBitmaskPair;
    return bridge.bitmask_s32_fn(high_word, bit_index);
}

/* Calls AlienHarvesters_141 with its real (player_stats, mode) ABI. */
static void BhVehDisp_UnmountOrRespawn(void *player_stats, s32 mode) {
    BhVehDispFnBridge bridge;

    bridge.unmount_void_fn = AlienHarvesters_141;
    bridge.unmount_args_fn(player_stats, mode);
}

/* Converts a floating-point value to u16, returning 0xFFFF on negative overflow. */
static u16 BhVehDisp_FloatToU16(f32 val) {
    if (val < 0.0f) {
        return (u16)BH_VEH_DISP_ANGLE_U16_MASK;
    }
    return (u16)(u32)val;
}

/* Converts a floating-point value to u8, returning 0xFF on negative overflow. */
static u8 BhVehDisp_FloatToU8(f32 val) {
    if (val < 0.0f) {
        return (u8)BH_VEH_DISP_BYTE_MASK;
    }
    return (u8)(u32)val;
}

/* Clamps a signed difference relative to base within [-BH_VEH_DISP_ANG_ERR_CLAMP, BH_VEH_DISP_ANG_ERR_CLAMP]. */
static s16 BhVehDisp_ClampAngleFromTarget(s16 current, s16 target) {
    s16 diff = (s16)(current - target);

    if (diff > BH_VEH_DISP_ANG_ERR_CLAMP) {
        return (s16)(target + BH_VEH_DISP_ANG_ERR_CLAMP);
    }
    if (diff < -BH_VEH_DISP_ANG_ERR_CLAMP) {
        return (s16)(target - BH_VEH_DISP_ANG_ERR_CLAMP);
    }
    return current;
}

/* Integrates vehicle pitch, roll, and yaw angular velocities and damps angular rates. */
static void BhVehDisp_IntegrateAngVels(
    BhVehDispEntity *veh,
    const BhVehDispVehicleType *vtype,
    f32 rot_damping,
    s32 damp_tilt
) {
    s16 pitch_vel;
    s16 roll_vel;
    s16 yaw_rate;
    s16 tilt;

    veh->roll_vel_26 = (s16)(veh->roll_vel_26 +
                             (AlienHarvesters_080(veh->pitch_target_2A, veh->pitch_0A) /
                              (s32)vtype->turn_inertia_44));
    pitch_vel = veh->roll_vel_26;
    veh->pitch_vel_24 = (s16)(veh->pitch_vel_24 +
                              (AlienHarvesters_080(veh->roll_target_28, veh->roll_08) /
                               (s32)vtype->turn_inertia_44));
    roll_vel = veh->pitch_vel_24;
    yaw_rate = veh->yaw_rate_22;
    tilt = veh->tilt_16;

    veh->pitch_0A = (s16)(veh->pitch_0A + pitch_vel);
    veh->roll_08 = (s16)(veh->roll_08 + roll_vel);
    veh->yaw = (s16)(veh->yaw + yaw_rate + tilt);
    veh->roll_vel_26 = (s16)(s32)((f32)pitch_vel * rot_damping);
    veh->pitch_vel_24 = (s16)(s32)((f32)roll_vel * rot_damping);
    veh->yaw_rate_22 = (s16)(s32)((f32)yaw_rate * rot_damping);
    if (damp_tilt != 0) {
        veh->tilt_16 = (s16)(s32)((f32)tilt * rot_damping);
    }
}

/* Scans the vehicle slot pool backwards for the first carrier slot with type_id == 5. */
s16 *VehiclePhysics_061(void) {
    void *tail_raw = &gBhState_0462;
    BhVehDispEntity *slot = tail_raw;
    s32 remaining;

    for (remaining = BH_VEH_DISP_ENTITY_POOL_LAST; remaining >= 0; remaining--) {
        if (slot->type_id == BH_VEH_DISP_TYPE_CARRIER_5) {
            return &slot->pos_x;
        }
        slot--;
    }

    return NULL;
}

/* Pushes an airborne vehicle horizontally away from surrounding terrain cliff walls. */
void VehiclePhysics_062(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehDispEntity *veh = veh_raw;
    const BhVehDispVehicleType *veh_types = BhVehDisp_GetArchetypes();
    s16 push_x = 0;
    s16 push_z = 0;
    s32 ix;
    s32 iz;

    if (((veh->flags_20 & BH_VEH_DISP_FLAG_AIRBORNE) == 0U) ||
        ((veh_types[veh->type_id].flags_4C & BH_VEH_DISP_VTYPE_FLAG_ALT_PHYSICS) != 0U) ||
        ((gArenaWork_0031 & BH_VEH_DISP_ARENA_FLAG_PROBE_MASK) != 0)) {
        return;
    }

    for (ix = -1; ix < 2; ix++) {
        s32 off_x = ix * BH_VEH_DISP_REPEL_GRID_STEP;

        for (iz = -1; iz < 2; iz++) {
            s32 off_z = iz * BH_VEH_DISP_REPEL_GRID_STEP;
            s16 top_y = 0;
            s16 mid_y = 0;
            s16 bot_y = 0;

            if (AlienHarvesters_083(
                    (s16)(veh->pos_x + off_x),
                    (s16)(veh->pos_z + off_z),
                    &top_y,
                    &mid_y,
                    &bot_y) != -1) {
                s16 pos_y = veh->pos_y;

                if ((pos_y < top_y) && (mid_y < pos_y)) {
                    push_x = (s16)(push_x + ix);
                    push_z = (s16)(push_z + iz);
                }
            }
        }
    }

    veh->vel_x -= (f32)push_x;
    veh->vel_z -= (f32)push_z;
}

/* Zeros a vehicle's forward speed and sets its horizontal X/Z linear velocity directly. */
void VehiclePhysics_063(void *vehicle_ptr, f32 vel_x, f32 vel_z) {
    void *veh_raw = vehicle_ptr;
    BhVehDispEntity *veh = veh_raw;

    AlienHarvesters_111(&veh->pos_x, 0.0f);
    veh->vel_x = vel_x;
    veh->vel_z = vel_z;
}

/* Applies periodic hazard surface damage and sparks when a grounded vehicle sits on hazard terrain. */
void VehiclePhysics_064(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehDispEntity *veh = veh_raw;
    const BhVehDispSurfaceInfo *surface = BhVehDisp_AddrToPtr(gArenaWork_0588);
    s32 *veh_words_s32 = veh_raw;
    u8 type_id;

    if ((gBhState_0068 == BH_VEH_DISP_STATE_B) ||
        (surface->surface_tag_08 != BH_VEH_DISP_SURFACE_HAZARD_TAG) ||
        ((veh->flags_20 & BH_VEH_DISP_FLAG_AIRBORNE) != 0U)) {
        return;
    }

    if (((gBhState_0017 & BH_VEH_DISP_TICK_INTERVAL_3) == 0U) &&
        (veh->type_id == BH_VEH_DISP_TYPE_ON_FOOT)) {
        (void)HudAnd_001(
            veh->pos_x,
            veh->pos_y,
            veh->pos_z,
            BH_VEH_DISP_HAZARD_SPARK_SIZE,
            BH_VEH_DISP_HAZARD_SPARK_DUR,
            BH_VEH_DISP_HAZARD_SPARK_R,
            BH_VEH_DISP_HAZARD_SPARK_G,
            BH_VEH_DISP_HAZARD_SPARK_B
        );
    }

    type_id = veh->type_id;
    if ((gBhState_0004 == BH_VEH_DISP_ERA_2) &&
        ((type_id == BH_VEH_DISP_TYPE_ID_10) || (type_id == BH_VEH_DISP_TYPE_ID_2))) {
        WeaponsAnd_052(veh_words_s32, 4);
        return;
    }
    if (gBhState_0004 == BH_VEH_DISP_ERA_5) {
        WeaponsAnd_052(veh_words_s32, 0x18);
        return;
    }
    WeaponsAnd_052(veh_words_s32, 8);
}

/* Integrates grounded vehicle motion, surface/water drag, lateral slip, and body roll/pitch suspension. */
void VehiclePhysics_065(s16 *vehicle_words, s16 *vtype_words) {
    void *veh_raw = vehicle_words;
    BhVehDispEntity *veh = veh_raw;
    void *vtype_raw = vtype_words;
    const BhVehDispVehicleType *vtype = vtype_raw;
    void *active_raw = BhVehDisp_AddrToPtr(gBhState_0019);
    const BhVehDispSurfaceInfo *surface;
    void *terrain_speeds_raw = &gBhConstFlt_0118;
    const f32 *terrain_speeds = terrain_speeds_raw;
    void *modes_raw = &gGameData_0270;
    const BhVehDispModeTableEntry *modes = modes_raw;
    f32 rot_damping = (f32)((f64)vtype->rot_decay_45 * BH_VEH_DISP_INV_256);
    s32 terrain_idx = (s32)AlienHarvesters_098(vehicle_words);

    VehiclePhysics_060(vehicle_words);
    VehiclePhysics_064(vehicle_words);
    surface = BhVehDisp_AddrToPtr(gArenaWork_0588);

    if ((veh_raw != active_raw) && ((veh->flags_20 & BH_VEH_DISP_FLAG_DISABLE_DRIVE) == 0U)) {
        AlienHarvesters_111(vehicle_words, (f32)((f64)veh->forward_speed * BH_VEH_DISP_NONPLAYER_VEL_DAMP));
    }

    if (((veh->flags_20 & BH_VEH_DISP_FLAG_LOCKED_8) == 0U) &&
        ((veh->flags_20 & BH_VEH_DISP_FLAG_LOCKED_4) != 0U) &&
        (VehiclePhysics_051(veh->pos_x, veh->pos_y, veh->pos_z) != 0)) {
        u16 cleared = (u16)(veh->flags_20 & (u16)(~BH_VEH_DISP_FLAG_LOCKED_4));

        veh->flags_20 = (u16)(cleared | BH_VEH_DISP_FLAG_SPECIAL_SURF);
    }

    if (((veh->flags_20 & BH_VEH_DISP_FLAG_SPECIAL_SURF) != 0U) &&
        (VehiclePhysics_051(veh->pos_x, veh->pos_y, veh->pos_z) == 0)) {
        s16 zone_height = 0;
        u16 cleared = (u16)(veh->flags_20 & (u16)(~BH_VEH_DISP_FLAG_SPECIAL_SURF));

        veh->flags_20 = cleared;
        if ((f64)zone_height < ((f64)veh->pos_y - ((f64)vtype->half_width_36 * BH_VEH_DISP_ZONE_WIDTH_SCALE))) {
            veh->flags_20 = (u16)((cleared | BH_VEH_DISP_FLAG_SURFACE_MASK) & (u16)(~BH_VEH_DISP_FLAG_LOCKED_4));
        } else {
            veh->flags_20 = (u16)(cleared | BH_VEH_DISP_FLAG_GROUND_ACTIVE | BH_VEH_DISP_FLAG_LOCKED_4);
        }
        return;
    }

    BhVehDisp_IntegrateAngVels(veh, vtype, rot_damping, 0);
    VehiclePhysics_059(vehicle_words);

    if ((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_TANK_STEER) != 0U) {
        f32 drag;

        AlienHarvesters_111(vehicle_words, 0.0f);
        if (gArenaWork_0009 >= veh->pos_y) {
            drag = (f32)((f64)vtype->vel_decay_47 / BH_VEH_DISP_INV_255);
        } else if ((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_WATER_CRAFT) == 0U) {
            drag = surface->drag_factor_00;
        } else {
            drag = BH_VEH_DISP_TANK_WATER_DRAG;
        }
        veh->vel_x *= drag;
        veh->vel_z *= drag;
    } else if (veh->type_id == BH_VEH_DISP_TYPE_ON_FOOT) {
        veh->vel_x = (f32)((f64)veh->vel_x * BH_VEH_DISP_ONFOOT_VEL_DRAG);
        veh->vel_z = (f32)((f64)veh->vel_z * BH_VEH_DISP_ONFOOT_VEL_DRAG);
    } else if ((veh_raw == active_raw) && ((gArenaWork_0031 & BH_VEH_DISP_ARENA_FLAG_HANDBRAKE) != 0)) {
        f32 horiz_speed;
        f32 max_speed;
        f64 slip_factor;
        f32 drag;

        AlienHarvesters_111(vehicle_words, 0.0f);
        horiz_speed = BhVehDisp_GetHorizSpeed(vehicle_words);
        veh->move_yaw = veh->yaw;
        max_speed = (f32)vtype->max_speed_40;
        if (horiz_speed < max_speed) {
            u16 trig_angle = BhVehDisp_FloatToU16(
                ((horiz_speed / max_speed) * BH_VEH_DISP_HANDBRAKE_ANGLE_SCALE) +
                BH_VEH_DISP_HANDBRAKE_ANGLE_BASE
            );

            slip_factor = (f64)(f32)sins(trig_angle) / BH_VEH_DISP_TRIG_SCALE_D;
        } else {
            slip_factor = 0.0;
        }
        drag = (f32)(slip_factor * BH_VEH_DISP_HANDBRAKE_VEL_DRAG);
        veh->vel_x *= drag;
        veh->vel_z *= drag;
    } else {
        u16 move_trig = (u16)((s32)veh->move_yaw + BH_VEH_DISP_ANGLE_QUARTER_TURN);
        f32 fwd_x = (f32)(((f64)(f32)coss(move_trig) / BH_VEH_DISP_TRIG_SCALE_D) * (f64)veh->forward_speed);
        f32 fwd_z = (f32)(((f64)(f32)sins(move_trig) / BH_VEH_DISP_TRIG_SCALE_D) * (f64)veh->forward_speed);
        s16 dir_sign = (veh->forward_speed < 0.0f) ? -1 : 1;
        f32 fwd_mag = sqrtf((fwd_x * fwd_x) + (fwd_z * fwd_z));
        u16 rel_angle = (u16)(Core_Routine_035(fwd_x, fwd_z) - veh->yaw);
        f32 lat_x = (f32)(((f64)(f32)coss(rel_angle) / BH_VEH_DISP_TRIG_SCALE_D) *
                          (f64)fwd_mag * BH_VEH_DISP_LAT_GRIP_SCALE);
        f32 lat_z = (f32)(((f64)(f32)sins(rel_angle) / BH_VEH_DISP_TRIG_SCALE_D) * (f64)fwd_mag);
        f32 drag = surface->drag_factor_00;
        f32 water_ratio = (f32)(gArenaWork_0009 - veh->pos_y) / (f32)(vtype->height_38 >> 1);
        s16 vel_yaw;
        f64 sin_slip;
        f64 abs_sin_slip;

        if (((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_LAND_VEHICLE) == 0U) &&
            (gArenaWork_0009 >= veh->pos_y)) {
            if (water_ratio > 0.0f) {
                drag *= 1.0f - (water_ratio / 4.0f);
            } else {
                drag = BH_VEH_DISP_WATER_BASE_DRAG;
            }
        }
        if (gArenaWork_0009 == veh->pos_y) {
            drag = (f32)((f64)vtype->vel_decay_47 / BH_VEH_DISP_INV_255);
        }
        if ((gBhState_0004 == BH_VEH_DISP_ERA_4) && (veh->type_id == BH_VEH_DISP_TYPE_ID_11)) {
            drag = BH_VEH_DISP_TANK_WATER_DRAG;
        }
        if ((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_ALT_PHYSICS) != 0U) {
            drag = (f32)((f64)drag - BH_VEH_DISP_ALT_DRAG_OFFSET);
        }

        lat_x *= drag;
        lat_z *= drag;
        vel_yaw = Core_Routine_035(veh->vel_x, veh->vel_z);
        sin_slip = (f64)(f32)sins((u16)(veh->yaw - vel_yaw)) / BH_VEH_DISP_TRIG_SCALE_D;
        abs_sin_slip = (-sin_slip < sin_slip) ? sin_slip : -sin_slip;
        veh->vel_x = (f32)((f64)veh->vel_x * ((f64)drag - (BH_VEH_DISP_SLIP_DRAG_GAIN * abs_sin_slip)));
        veh->vel_z = (f32)((f64)veh->vel_z * ((f64)drag - (BH_VEH_DISP_SLIP_DRAG_GAIN * abs_sin_slip)));

        AlienHarvesters_111(vehicle_words, sqrtf((lat_x * lat_x) + (lat_z * lat_z)));
        veh->move_yaw = (s16)(Core_Routine_035(lat_x, lat_z) - BH_VEH_DISP_ANGLE_QUARTER_TURN);
        if (dir_sign == -1) {
            AlienHarvesters_111(vehicle_words, veh->forward_speed * (f32)dir_sign);
            veh->move_yaw = (s16)(veh->move_yaw + BH_VEH_DISP_ANGLE_HALF_TURN);
        }
        veh->move_yaw = (s16)(veh->move_yaw + veh->yaw);
    }

    if ((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_HYDRO_PITCH) != 0U) {
        s32 target_roll = (s16)(veh->yaw_rate_22 * BH_VEH_DISP_HYDRO_ROLL_SCALE);

        if (target_roll > BH_VEH_DISP_HYDRO_ROLL_CLAMP) {
            target_roll = BH_VEH_DISP_HYDRO_ROLL_CLAMP;
        }
        if (target_roll < -BH_VEH_DISP_HYDRO_ROLL_CLAMP) {
            target_roll = -BH_VEH_DISP_HYDRO_ROLL_CLAMP;
        }
        if (veh->speed_fixed_12 <= 0) {
            target_roll = 0;
        }
        gArenaWork_0580 = (s16)(gArenaWork_0580 + ((target_roll - (s32)gArenaWork_0580) / BH_VEH_DISP_HYDRO_ROLL_DIV));
        veh->roll_08 = gArenaWork_0580;
    } else {
        f32 abs_speed = (veh->forward_speed >= 0.0f) ? veh->forward_speed : -veh->forward_speed;
        s16 roll_delta = (s16)(s32)((((f64)(sqrtf(abs_speed) * (f32)veh->yaw_rate_22) *
                                      ((f64)gArenaWork_0594 / 10.0)) -
                                     (f64)(f32)veh->roll_target_28) *
                                    BH_VEH_DISP_ROLL_ACCEL_SCALE);

        veh->roll_target_28 = (s16)(veh->roll_target_28 + roll_delta);
        if (((f64)BhVehDisp_GetHorizSpeed(vehicle_words) > BH_VEH_DISP_MIN_TRACK_SPEED) &&
            (gArenaWork_0009 != veh->pos_y) &&
            ((veh->flags_20 & BH_VEH_DISP_FLAG_SPECIAL_SURF) == 0U) &&
            ((veh->flags_20 & BH_VEH_DISP_FLAG_LOCKED_4) == 0U)) {
            f64 cos_yaw = (f64)(f32)coss((u16)veh->yaw) / BH_VEH_DISP_TRIG_SCALE_D;
            f64 sin_yaw = (f64)(f32)sins((u16)veh->yaw) / BH_VEH_DISP_TRIG_SCALE_D;
            f64 half_w = (f64)(vtype->wheelbase_34 >> 1);
            f64 half_l = (f64)(vtype->half_width_36 >> 1);
            s16 rear_lx = (s16)(s32)((sin_yaw * half_w) + ((f64)veh->pos_x - (cos_yaw * half_l)));
            s16 rear_lz = (s16)(s32)(((f64)veh->pos_z - (sin_yaw * half_l)) - (cos_yaw * half_w));
            s16 rear_rx = (s16)(s32)(((f64)veh->pos_x - (cos_yaw * half_l)) - (sin_yaw * half_w));
            s16 rear_rz = (s16)(s32)((cos_yaw * half_w) + ((f64)veh->pos_z - (sin_yaw * half_l)));

            if (roll_delta > 0) {
                DestructiblesAnd_092(rear_rx, rear_rz, 0);
                DestructiblesAnd_092(rear_lx, rear_lz, (s16)(roll_delta >> 5));
            } else if (roll_delta < 0) {
                DestructiblesAnd_092(rear_lx, rear_lz, 0);
                DestructiblesAnd_092(rear_rx, rear_rz, (s16)((s16)(-roll_delta) >> 5));
            } else {
                DestructiblesAnd_092(rear_lx, rear_lz, 0);
                DestructiblesAnd_092(rear_rx, rear_rz, 0);
            }
        }
    }

    if ((((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_PITCH_CLAMP) != 0U) ||
         (gArenaWork_0009 != veh->pos_y)) &&
        ((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_HEAVY_LAND) == 0U)) {
        if ((veh_raw != active_raw) || (veh->type_id != BH_VEH_DISP_TYPE_ID_13)) {
            veh->pitch_0A = (s16)(s32)((f32)veh->pitch_0A +
                                       ((terrain_speeds[terrain_idx] - veh->forward_speed) *
                                        (f32)(vtype->turn_inertia_44 * BH_VEH_DISP_PITCH_GAIN_MULT)));
            veh->pitch_0A = BhVehDisp_ClampAngleFromTarget(veh->pitch_0A, veh->pitch_target_2A);
        }
        if (veh->type_id != BH_VEH_DISP_TYPE_ID_13) {
            veh->roll_08 = BhVehDisp_ClampAngleFromTarget(veh->roll_08, veh->roll_target_28);
        }
    }

    if ((veh_raw == active_raw) && (vtype->mode_table_idx_55 != 0U)) {
        const BhVehDispModeTableEntry *mode = &modes[vtype->mode_table_idx_55];

        if ((f32)mode->splash_speed_04 <= BhVehDisp_GetHorizSpeed(vehicle_words)) {
            veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_DISP_FLAG_AIRBORNE);
            veh->slot_2E = (s16)((veh->pos_y - AlienHarvesters_082(veh->pos_x, veh->pos_z)) + 2);
            if (vtype->engine_profile_62 == BH_VEH_DISP_WAKE_PROFILE_ID) {
                Audio_Routine_064(0x10);
                WaveAnd_058(
                    vehicle_words,
                    BH_VEH_DISP_WAKE_SFX_ID,
                    veh->pos_x,
                    veh->pos_y,
                    veh->pos_z,
                    -1.0f
                );
            }
        }
    }
}

/* Updates the cable/rail shuttle vehicle moving between two tile anchor nodes. */
void VehiclePhysics_066(s16 *vehicle_words, s16 *vtype_words) {
    void *veh_raw = vehicle_words;
    BhVehDispEntity *veh = veh_raw;
    void *vtype_raw = vtype_words;
    const BhVehDispVehicleType *vtype = vtype_raw;
    void *nodes_raw = &gBhState_0015;
    const BhVehDispAnchorNode *nodes = nodes_raw;
    const BhVehDispEntity *active_veh = BhVehDisp_AddrToPtr(gBhState_0019);
    s8 tile_x = (s8)(veh->pos_x >> 8);
    s16 node_a_idx = VehiclePhysics_174(tile_x, BH_VEH_DISP_RAIL_TILE_A);
    s16 node_b_idx = VehiclePhysics_174(tile_x, BH_VEH_DISP_RAIL_TILE_B);
    s16 anchor_x = (s16)(nodes[node_a_idx].pos_x + BH_VEH_DISP_RAIL_X_OFFSET);
    s16 end_z = (s16)(nodes[node_a_idx].pos_z - BH_VEH_DISP_RAIL_Z_END_OFFSET);
    s16 start_z = (s16)(nodes[node_b_idx].pos_z + BH_VEH_DISP_RAIL_Z_START_OFFSET);
    s16 start_y = (s16)(nodes[node_b_idx].pos_y + BH_VEH_DISP_RAIL_Y_OFFSET);
    s16 end_y = (s16)(nodes[node_a_idx].pos_y + BH_VEH_DISP_RAIL_Y_OFFSET);
    f32 span_z = (f32)(end_z - start_z);
    f32 progress = (f32)(end_z - veh->pos_z) / span_z;
    f32 prev_speed;
    s16 player_tile_idx;
    s16 max_speed;
    f64 min_vel;
    f64 max_vel;
    u16 arc_angle;
    f32 arc_val;
    f32 abs_speed;

    (void)AlienHarvesters_098(vehicle_words);
    player_tile_idx = VehiclePhysics_174(
        (s8)(active_veh->pos_x >> 8),
        (s8)(active_veh->pos_z >> 8)
    );
    prev_speed = veh->forward_speed;

    if (((f64)progress != 0.0) && ((f64)progress != 1.0)) {
        gGameData_0264 = 0x30U;
        gGameData_0265 = 0x8CU;
    } else {
        gGameData_0264 = 0x20U;
        gGameData_0265 = 0xAFU;
    }

    if ((active_veh->flags_20 & BH_VEH_DISP_FLAG_SPECIAL_SURF) != 0U) {
        if (player_tile_idx == node_a_idx) {
            gArenaWork_0597 = BH_VEH_DISP_RAIL_MOVE_BACK;
        }
        if (player_tile_idx == node_b_idx) {
            gArenaWork_0597 = BH_VEH_DISP_RAIL_MOVE_FWD;
        }
    }

    if ((gArenaWork_0031 & BH_VEH_DISP_ARENA_FLAG_TETHER_PULL) != 0) {
        f32 dz = active_veh->world_z - veh->world_z;
        f32 abs_dz = (dz >= 0.0f) ? dz : -dz;

        if ((abs_dz > BH_VEH_DISP_RAIL_DIST_MIN) && (abs_dz < BH_VEH_DISP_RAIL_DIST_MAX)) {
            gArenaWork_0597 = (veh->world_z < active_veh->world_z)
                ? BH_VEH_DISP_RAIL_MOVE_BACK
                : BH_VEH_DISP_RAIL_MOVE_FWD;
        } else {
            gArenaWork_0597 = BH_VEH_DISP_RAIL_IDLE;
        }
    }

    if ((BhVehDisp_TestBitmaskPair(0, BH_VEH_DISP_WORLD_TEST_BIT_B) != 0) ||
        (BhVehDisp_TestBitmaskPair(0, BH_VEH_DISP_WORLD_TEST_BIT_C) == 0)) {
        gArenaWork_0597 = BH_VEH_DISP_RAIL_IDLE;
    }

    switch ((BhVehDispRailDriveState)gArenaWork_0597) {
    case BH_VEH_DISP_RAIL_MOVE_BACK:
        if ((f64)progress != 0.0) {
            WaveAnd_058(vehicle_words, BH_VEH_DISP_RAIL_SFX_MOVE, veh->pos_x, veh->pos_y, veh->pos_z, 0.3f);
            veh->forward_speed = (f32)((f64)veh->forward_speed - ((f64)vtype->turn_rate_3E * BH_VEH_DISP_RAIL_ACCEL_SCALE));
        }
        break;
    case BH_VEH_DISP_RAIL_MOVE_FWD:
        if ((f64)progress != 1.0) {
            WaveAnd_058(vehicle_words, BH_VEH_DISP_RAIL_SFX_MOVE, veh->pos_x, veh->pos_y, veh->pos_z, 0.3f);
            veh->forward_speed = (f32)((f64)veh->forward_speed + ((f64)vtype->turn_rate_3E * BH_VEH_DISP_RAIL_ACCEL_SCALE));
        }
        break;
    case BH_VEH_DISP_RAIL_IDLE:
        break;
    }

    max_speed = vtype->max_speed_40;
    min_vel = (f64)(-max_speed) * BH_VEH_DISP_RAIL_ACCEL_SCALE;
    if ((f64)veh->forward_speed < min_vel) {
        veh->forward_speed = (f32)min_vel;
        max_speed = vtype->max_speed_40;
    }
    max_vel = (f64)max_speed * BH_VEH_DISP_RAIL_ACCEL_SCALE;
    if (max_vel < (f64)veh->forward_speed) {
        veh->forward_speed = (f32)max_vel;
    }

    progress += veh->forward_speed;
    veh->roll_vel_26 = (s16)(s32)((f64)veh->roll_vel_26 + ((f64)(veh->forward_speed - prev_speed) * BH_VEH_DISP_RAIL_ROLL_KICK));

    if ((f64)progress < 0.0) {
        WaveAnd_056(NULL, BH_VEH_DISP_RAIL_SFX_END, veh->pos_x, veh->pos_y, veh->pos_z);
        progress = 0.0f;
        veh->forward_speed = 0.0f;
    }
    if ((f64)progress > 1.0) {
        WaveAnd_056(NULL, BH_VEH_DISP_RAIL_SFX_END, veh->pos_x, veh->pos_y, veh->pos_z);
        progress = 1.0f;
        veh->forward_speed = 0.0f;
    }

    arc_angle = BhVehDisp_FloatToU16((progress * BH_VEH_DISP_RAIL_ARC_SCALE) + BH_VEH_DISP_RAIL_ARC_BASE);
    arc_val = (f32)(((f64)(f32)sins(arc_angle) / BH_VEH_DISP_TRIG_SCALE_D) + BH_VEH_DISP_RAIL_ARC_BIAS);
    veh->flags_20 = (u16)((veh->flags_20 | BH_VEH_DISP_FLAG_SURFACE_MASK) & (u16)(~BH_VEH_DISP_FLAG_SPECIAL_SURF));

    AlienHarvesters_112(vehicle_words, (f32)anchor_x);
    AlienHarvesters_113(
        vehicle_words,
        ((f32)end_y - (arc_val * BH_VEH_DISP_RAIL_ARC_HEIGHT)) +
        (progress * (f32)(start_y - end_y)) +
        (f32)(-((f64)(f32)coss((u16)veh->pitch_0A) / BH_VEH_DISP_TRIG_SCALE_D) * BH_VEH_DISP_RAIL_PITCH_SCALE)
    );
    AlienHarvesters_114(vehicle_words, (f32)end_z - (progress * span_z));

    gArenaWork_0596 = (s16)(s32)(((f64)(f32)coss(arc_angle) / BH_VEH_DISP_TRIG_SCALE_D) * BH_VEH_DISP_RAIL_SWAY_SCALE);
    veh->roll_vel_26 = 0;
    veh->pitch_0A = 0;
    veh->pitch_vel_24 = 0;
    veh->roll_08 = 0;
    veh->yaw = -BH_VEH_DISP_ANGLE_QUARTER_TURN;

    veh->forward_speed = (f32)((f64)veh->forward_speed * ((f64)vtype->vel_decay_47 / BH_VEH_DISP_INV_255));
    abs_speed = (veh->forward_speed >= 0.0f) ? veh->forward_speed : -veh->forward_speed;
    if ((f64)abs_speed < BH_VEH_DISP_RAIL_SPEED_EPS) {
        veh->forward_speed = 0.0f;
    }
    gArenaWork_0599 = 0U;
}

/* Clears all linear velocity and forward speed components for a stationary vehicle. */
void VehiclePhysics_067(s16 *vehicle_words, s16 *vtype_words) {
    void *veh_raw = vehicle_words;
    BhVehDispEntity *veh = veh_raw;

    (void)vtype_words;
    AlienHarvesters_111(vehicle_words, 0.0f);
    veh->vel_x = 0.0f;
    veh->vel_y = 0.0f;
    veh->vel_z = 0.0f;
}

/* Rapidly damps linear and angular motion for an immobilized or decelerating vehicle. */
void VehiclePhysics_068(s16 *vehicle_words, s16 *vtype_words) {
    void *veh_raw = vehicle_words;
    BhVehDispEntity *veh = veh_raw;
    void *vtype_raw = vtype_words;
    const BhVehDispVehicleType *vtype = vtype_raw;
    f32 rot_damping = (f32)((f64)vtype->rot_decay_45 * BH_VEH_DISP_INV_256);

    BhVehDisp_IntegrateAngVels(veh, vtype, rot_damping, 1);
    AlienHarvesters_111(vehicle_words, veh->forward_speed / 4.0f);
    veh->vel_x /= 4.0f;
    veh->vel_y /= 4.0f;
    veh->vel_z /= 4.0f;
    VehiclePhysics_060(vehicle_words);
    VehiclePhysics_059(vehicle_words);
}

/* Resolves vehicle-vs-grid obstacle collision damage and wall destruction thresholds. */
s32 VehiclePhysics_069(s32 hit_kind, s16 *vehicle_words, s16 pos_x, s16 pos_z) {
    void *veh_raw = vehicle_words;
    const BhVehDispEntity *veh = veh_raw;
    const BhVehDispVehicleType *veh_types = BhVehDisp_GetArchetypes();
    const BhVehDispVehicleType *vtype = &veh_types[veh->type_id];
    void *thresh_raw = &gGameData_0029;
    const BhVehDispEraThresholdRow *thresh_table = thresh_raw;
    s32 horiz_speed = (s32)BhVehDisp_GetHorizSpeed(vehicle_words);
    s16 aligned_x = (s16)((s32)pos_x & BH_VEH_DISP_GRID_ALIGN_MASK);
    s16 aligned_z = (s16)((s32)pos_z & BH_VEH_DISP_GRID_ALIGN_MASK);
    s32 momentum = (s32)vtype->mass_32 * horiz_speed;

    if (veh->type_id != BH_VEH_DISP_TYPE_ON_FOOT) {
        WeaponsAnd_046(vehicle_words, (s16)(horiz_speed >> 4), aligned_x, aligned_z);
    }

    if (((momentum > ((s32)thresh_table[gBhState_0004].entries[hit_kind] * BH_VEH_DISP_MOMENTUM_ERA_SCALE)) ||
         (((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_HEAVY_LAND) != 0U) &&
          ((veh->flags_20 & BH_VEH_DISP_FLAG_AIRBORNE) != 0U))) &&
        (WorldGrid_007(aligned_x, aligned_z, (u16)AlienHarvesters_105(vehicle_words), 1) != 0)) {
        Audio_Routine_049((s8)hit_kind);
        return 1;
    }

    return 0;
}

/* Tests and destroys a breakable world-grid prop hit by a moving or heavy airborne vehicle. */
s32 VehiclePhysics_070(s32 *obs_words, s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    const BhVehDispEntity *veh = veh_raw;
    const BhVehDispVehicleType *veh_types = BhVehDisp_GetArchetypes();
    const BhVehDispVehicleType *vtype = &veh_types[veh->type_id];
    s32 hit_flag = 0;

    if ((WorldGrid_012(obs_words, vehicle_words, &hit_flag) != 0) ||
        (((vtype->flags_4C & BH_VEH_DISP_VTYPE_FLAG_HEAVY_LAND) != 0U) &&
         ((veh->flags_20 & BH_VEH_DISP_FLAG_AIRBORNE) != 0U))) {
        WorldGrid_013(obs_words, (u16)hit_flag);
        Audio_Routine_049(0);
        return 1;
    }

    return 0;
}

/* Performs per-frame player vehicle state updates: tether sway, HUD speed/health gauges, flip recovery, and exit checks. */
void VehiclePhysics_071(void) {
    void *slots_raw = &gBhState_0011;
    BhVehDispEntity *veh_slots = slots_raw;
    const BhVehDispVehicleType *veh_types = BhVehDisp_GetArchetypes();
    BhVehDispEntity *active_veh = BhVehDisp_AddrToPtr(gBhState_0019);
    u8 active_type = active_veh->type_id;
    const BhVehDispVehicleType *vtype = &veh_types[active_type];
    void *slot_timers_raw = &gArenaWork_0056;
    u8 *slot_timers = slot_timers_raw;

    if ((gArenaWork_0633 == 0) &&
        (gBhState_0004 == BH_VEH_DISP_ERA_1) &&
        (active_type == BH_VEH_DISP_TYPE_ID_3) &&
        ((active_veh->pos_x < 0x3601) || (active_veh->pos_z >= -0x5400))) {
        if ((active_veh->flags_20 & BH_VEH_DISP_FLAG_AIRBORNE) == 0U) {
            s32 slot_idx = (s32)(active_veh - veh_slots);

            slot_timers[slot_idx] = 0x20U;
            BhVehDisp_UnmountOrRespawn(BhVehDisp_AddrToPtr(gBhState_0214), 0);
        } else {
            gBhState_0043 = 3;
            gArenaWork_0633 = 1;
            gArenaWork_0606 = 1;
        }
    }

    gBhConstFlt_0125 = 0.0f;
    gBhConstFlt_0126 = 0.0f;
    if ((gArenaWork_0031 & BH_VEH_DISP_ARENA_FLAG_TETHER_PULL) != 0) {
        void *carrier_raw = VehiclePhysics_061();
        const BhVehDispEntity *carrier = carrier_raw;
        f32 osc_sin = (f32)((f64)(f32)sins(gArenaWork_0599) / BH_VEH_DISP_TRIG_SCALE_D);

        gBhConstFlt_0125 = (f32)((f64)((active_veh->world_z - carrier->world_z) * osc_sin) *
                                 BH_VEH_DISP_CARRIER_SWAY_Z_SCALE);
        gBhConstFlt_0126 = osc_sin * BH_VEH_DISP_CARRIER_SWAY_Y_SCALE;
        active_veh->vel_x = 0.0f;
        active_veh->vel_y = 0.0f;
        active_veh->vel_z = 0.0f;
        AlienHarvesters_110(&active_veh->pos_x, gBhConstFlt_0154 - gBhConstFlt_0153);
    }

    active_veh = BhVehDisp_AddrToPtr(gBhState_0019);
    if (((active_veh->flags_20 & BH_VEH_DISP_FLAG_AIRBORNE) == 0U) &&
        ((gArenaWork_0031 & BH_VEH_DISP_ARENA_FLAG_400000) != 0) &&
        (gArenaWork_0606 != 0)) {
        gArenaWork_0633 = 0;
        gArenaWork_0606 = 0;
    }

    active_type = active_veh->type_id;
    if ((active_type != BH_VEH_DISP_TYPE_ON_FOOT) &&
        (active_veh->pos_y >= gArenaWork_0009) &&
        (gArenaWork_0565 != BH_VEH_DISP_STATE_6)) {
        f32 horiz_speed = BhVehDisp_GetHorizSpeed(&active_veh->pos_x);
        u16 speed_u16 = BhVehDisp_FloatToU16(horiz_speed);
        f32 hp_scaled = ((f32)active_veh->health_1C * 255.0f) / (f32)vtype->max_health_3A;
        u8 hp_u8 = BhVehDisp_FloatToU8(hp_scaled);

        DestructiblesAnd_056(speed_u16, hp_u8);
        active_veh = BhVehDisp_AddrToPtr(gBhState_0019);
        active_type = active_veh->type_id;
    }

    if ((active_type != BH_VEH_DISP_TYPE_ON_FOOT) &&
        ((active_veh->flags_20 & BH_VEH_DISP_FLAG_AIRBORNE) == 0U) &&
        (AlienHarvesters_080(active_veh->yaw, active_veh->move_yaw) >= BH_VEH_DISP_COLLISION_FLIP_MIN_YAW)) {
        s16 prev_speed;

        active_veh->move_yaw = (s16)(active_veh->move_yaw + BH_VEH_DISP_ANGLE_HALF_TURN);
        active_veh->speed_fixed_12 = (s16)(-active_veh->speed_fixed_12);
        active_veh->move_pitch_10 = (s16)(-active_veh->move_pitch_10);
        prev_speed = active_veh->speed_fixed_12;
        if (prev_speed < ((s32)veh_types[active_veh->type_id].min_reverse_speed_42 * 2)) {
            active_veh->vel_y = (f32)(-(prev_speed >> 1));
            active_veh->speed_fixed_12 = (s16)(active_veh->speed_fixed_12 >> 1);
            active_veh->flags_20 = (u16)(active_veh->flags_20 | BH_VEH_DISP_FLAG_AIRBORNE);
            active_veh->pitch_vel_24 = (s16)((active_veh->pitch_vel_24 + (Core_Routine_037() & 0x3FF)) - 0x1FF);
            active_veh->yaw_rate_22 = (s16)((active_veh->yaw_rate_22 + (Core_Routine_037() & 0x3FF)) - 0x1FF);
            active_veh->roll_vel_26 = (s16)((active_veh->roll_vel_26 + (Core_Routine_037() & 0x3FF)) - 0x1FF);
        }
    }

    if (gArenaWork_0570 < 4) {
        gArenaWork_0570 -= 1;
    } else {
        gArenaWork_0570 = (s16)(gArenaWork_0570 - (gArenaWork_0570 >> 2));
    }
    if (gArenaWork_0570 < 0) {
        gArenaWork_0570 = 0;
    }

    if (gBhState_0394 == 3) {
        gBhState_0068 = 0;
        gBhState_0394 = gBhState_0463;
    }
    if (gBhState_0394 == 0x0D) {
        gBhState_0068 = 0x10;
        gBhState_0394 = gBhState_0463;
    }
    if (gBhState_0394 == 0x0C) {
        gBhState_0068 = 8;
        gBhState_0394 = gBhState_0463;
    }

    if (((gBhState_0025 & BH_VEH_DISP_PAD_EXIT_BTN) != 0U) &&
        (gBhState_0068 != 3) &&
        (gBhState_0068 != BH_VEH_DISP_STATE_B) &&
        (gArenaWork_0627 == 0)) {
        const BhVehDispEntity *cur_veh = BhVehDisp_AddrToPtr(gBhState_0019);
        u16 cur_flags = cur_veh->flags_20;

        if (((cur_flags & BH_VEH_DISP_FLAG_DISABLE_DRIVE) == 0U) &&
            (((cur_flags & BH_VEH_DISP_FLAG_AIRBORNE) == 0U) ||
             ((gArenaWork_0009 >= cur_veh->pos_y) &&
              (((veh_types[cur_veh->type_id].flags_4C & BH_VEH_DISP_VTYPE_FLAG_HEAVY_LAND) == 0U) ||
               ((veh_types[cur_veh->type_id].flags_4C & BH_VEH_DISP_VTYPE_FLAG_BUOYANT) == 0U)))) &&
            ((gBhState_0004 != BH_VEH_DISP_ERA_4) || (cur_veh->type_id != BH_VEH_DISP_TYPE_SPECIAL_E)) &&
            (gArenaWork_0605 == 0)) {
            BhVehDisp_UnmountOrRespawn(BhVehDisp_AddrToPtr(gBhState_0214), 0);
        }
    }

    if (gBhState_0394 >= 2) {
        const BhVehDispEntity *post_veh = BhVehDisp_AddrToPtr(gBhState_0019);

        if ((gBhState_0004 != BH_VEH_DISP_ERA_3) || (post_veh->type_id != BH_VEH_DISP_TYPE_ID_3)) {
            Core_Routine_030(0x2000);
        }
    }

    if (((gArenaWork_0031 & BH_VEH_DISP_ARENA_FLAG_ALT_CAM) == 0) && (gBhConstFlt_0121 > 700.0f)) {
        gBhConstFlt_0121 -= 10.0f;
    }
}

/* Advances the multi-stage drop-pod / special-craft deployment animation and spawns the craft. */
void VehiclePhysics_072(void) {
    s32 blast_x;
    s32 blast_y;
    s32 blast_z;
    void *slots_raw = &gBhState_0011;
    BhVehDispEntity *veh_slots = slots_raw;
    void *spawn_raw = &gBhState_0459;
    BhVehDispEntity *spawn_veh = spawn_raw;

    switch ((BhVehDispLaunchPhase)gGameData_0278) {
    case BH_VEH_DISP_LAUNCH_INIT:
        gArenaWork_0635 = 0;
        Comms_Routine_041(8);
        gGameData_0023 = 0x3E8U;
        Audio_Routine_059(0xD0);
        gGameData_0278 += 1U;
        gArenaWork_0655 = 0;
        return;

    case BH_VEH_DISP_LAUNCH_ROTATE:
        gArenaWork_0630 = Render_Routine_040(
            0,
            BH_VEH_DISP_LAUNCH_OPEN_TARGET,
            (s32)((u32)gArenaWork_0655 & BH_VEH_DISP_ANGLE_U16_MASK)
        );
        gArenaWork_0655 += BH_VEH_DISP_LAUNCH_ANGLE_STEP;
        if (gArenaWork_0655 >= BH_VEH_DISP_LAUNCH_ANGLE_FULL) {
            Audio_Routine_064(0xD0);
            Audio_Routine_059(0xD1);
            gGameData_0278 += 1U;
            gArenaWork_0655 = 0;
        }
        return;

    case BH_VEH_DISP_LAUNCH_WAIT:
        gArenaWork_0655 += 1;
        if (gArenaWork_0655 >= BH_VEH_DISP_LAUNCH_WAIT_FRAMES) {
            Audio_Routine_059(0x63);
            gGameData_0278 += 1U;
            gArenaWork_0655 = 0;
            WeaponsAnd_070(
                BhVehDisp_AddrToPtr(gBhState_0019),
                0,
                BH_VEH_DISP_LAUNCH_BLAST_OFFSET_Y,
                BH_VEH_DISP_LAUNCH_BLAST_OFFSET_Z,
                &blast_x,
                &blast_y,
                &blast_z
            );
            (void)DestructiblesAnd_034(
                (s16)blast_x,
                (s16)blast_y,
                (s16)blast_z,
                BH_VEH_DISP_LAUNCH_BLAST_RADIUS,
                0U,
                NULL
            );
        }
        break;

    case BH_VEH_DISP_LAUNCH_ASCEND:
        gArenaWork_0635 = (s16)(gArenaWork_0635 + gArenaWork_0655);
        gArenaWork_0655 += 1;
        if (gArenaWork_0635 >= BH_VEH_DISP_LAUNCH_ASCENT_LIMIT) {
            gGameData_0278 += 1U;
            gArenaWork_0655 = 0;
        }
        break;

    case BH_VEH_DISP_LAUNCH_DEPLOY:
        veh_slots[gArenaWork_0637].flags_20 = (u16)(veh_slots[gArenaWork_0637].flags_20 | BH_VEH_DISP_FLAG_LOCKED_10);
        gArenaWork_0528 = BhVehDisp_PtrToAddr(spawn_veh);
        spawn_veh->type_id = BH_VEH_DISP_TYPE_SPECIAL_E;
        AlienHarvesters_099(&spawn_veh->pos_x);
        AlienHarvesters_112(&spawn_veh->pos_x, gArenaWork_0616);
        AlienHarvesters_113(&spawn_veh->pos_x, gArenaWork_0617);
        AlienHarvesters_114(&spawn_veh->pos_x, gArenaWork_0618);
        AlienHarvesters_111(&spawn_veh->pos_x, BH_VEH_DISP_LAUNCH_SPAWN_SPEED);
        spawn_veh->yaw = gArenaWork_0613;
        spawn_veh->pitch_0A = gArenaWork_0614;
        spawn_veh->roll_08 = gArenaWork_0615;
        spawn_veh->flags_20 = (u16)(spawn_veh->flags_20 | BH_VEH_DISP_FLAG_DEPLOY_MASK);
        AlienHarvesters_096();
        AlienHarvesters_133(0, 0x3F);
        gArenaWork_0842 = BH_VEH_DISP_LAUNCH_HEALTH_VALUE;
        VehiclePhysics_050(&spawn_veh->pos_x);
        gArenaWork_0565 = 0;
        gArenaWork_0633 = 0;
        gArenaWork_0635 = 0;
        gArenaWork_0630 = 0;
        gGameData_0278 = 0U;
        break;

    default:
        break;
    }
}
