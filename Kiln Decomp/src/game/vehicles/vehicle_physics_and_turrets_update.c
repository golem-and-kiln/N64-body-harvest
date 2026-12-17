/* Vehicle ground/water physics integration, airborne/flip recovery, lateral grip impulses, and surface traction lookup. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_update.h"

STATIC_ASSERT(sizeof(BhVehUpdVehicleSlot) == 0x5C, "BhVehUpdVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVehUpdVehicleType) == 0x70, "BhVehUpdVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVehUpdModeTableEntry) == 0x0A, "BhVehUpdModeTableEntry must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhVehUpdSurfaceInfo) == 0x10, "BhVehUpdSurfaceInfo must be 0x10 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhVehUpd_AddrToPtr(u32 addr) {
    BhVehUpdAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without casts. */
static u32 BhVehUpd_PtrToAddr(const void *ptr) {
    BhVehUpdAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Calls AlienHarvesters_089 and preserves its s16 slope angle return in $v0. */
static s16 BhVehUpd_QueryGroundSlope(s16 *vehicle_words, s16 heading, s32 span) {
    BhVehUpdFnBridge bridge;

    bridge.slope_void_fn = AlienHarvesters_089;
    return bridge.slope_s16_fn(vehicle_words, heading, span);
}

/* Calls AlienHarvesters_104 and preserves its f32 horizontal speed return in $f0. */
static f32 BhVehUpd_GetHorizSpeed(s16 *entity_words) {
    BhVehUpdFnBridge bridge;

    bridge.speed_void_fn = AlienHarvesters_104;
    return bridge.speed_f32_fn(entity_words);
}

/* Calls WeaponsAnd_001 with its true signed $v0 zone-query return (-1 when outside). */
static s32 BhVehUpd_QueryGroundZone(s16 pos_x, s16 pos_z, s16 *out_y) {
    BhVehUpdFnBridge bridge;

    bridge.zone_u8_fn = WeaponsAnd_001;
    return bridge.zone_s32_fn(pos_x, pos_z, out_y);
}

/* Clamps an angular velocity value to [-BH_VEH_UPD_ANG_VEL_CLAMP, BH_VEH_UPD_ANG_VEL_CLAMP]. */
static s16 BhVehUpd_ClampAngVel(s16 value) {
    if (value > BH_VEH_UPD_ANG_VEL_CLAMP) {
        return BH_VEH_UPD_ANG_VEL_CLAMP;
    }
    if (value < -BH_VEH_UPD_ANG_VEL_CLAMP) {
        return -BH_VEH_UPD_ANG_VEL_CLAMP;
    }
    return value;
}

/* Returns the absolute value of a signed 16-bit integer. */
static s16 BhVehUpd_AbsS16(s16 value) {
    return (value < 0) ? (s16)(-value) : value;
}

/* Integrates vehicle pitch, roll, and yaw angular velocities toward targets and applies damping. */
static void BhVehUpd_IntegrateAngVels(
    BhVehUpdVehicleSlot *vehicle,
    const BhVehUpdVehicleType *vtype,
    f32 rot_damping
) {
    s16 avx;
    s16 avy;
    s16 avz;
    s16 tilt;

    vehicle->ang_vel_x_26 = (s16)(vehicle->ang_vel_x_26 +
                                  (AlienHarvesters_080(vehicle->rot_target_x_2A, vehicle->pitch_0A) /
                                   (s32)vtype->turn_inertia_44));
    avx = vehicle->ang_vel_x_26;
    vehicle->ang_vel_y_24 = (s16)(vehicle->ang_vel_y_24 +
                                  (AlienHarvesters_080(vehicle->rot_target_y_28, vehicle->roll_08) /
                                   (s32)vtype->turn_inertia_44));
    avy = vehicle->ang_vel_y_24;
    avz = vehicle->rot_vel_yaw_22;
    tilt = vehicle->tilt_16;

    vehicle->pitch_0A = (s16)(vehicle->pitch_0A + avx);
    vehicle->roll_08 = (s16)(vehicle->roll_08 + avy);
    vehicle->yaw = (s16)(vehicle->yaw + avz + tilt);
    vehicle->ang_vel_x_26 = (s16)(s32)((f32)avx * rot_damping);
    vehicle->ang_vel_y_24 = (s16)(s32)((f32)avy * rot_damping);
    vehicle->rot_vel_yaw_22 = (s16)(s32)((f32)avz * rot_damping);
    vehicle->tilt_16 = (s16)(s32)((f32)tilt * rot_damping);
}

/* Clamps all three vehicle angular velocity channels in place. */
static void BhVehUpd_ClampAllAngVels(BhVehUpdVehicleSlot *vehicle) {
    vehicle->rot_vel_yaw_22 = BhVehUpd_ClampAngVel(vehicle->rot_vel_yaw_22);
    vehicle->ang_vel_y_24 = BhVehUpd_ClampAngVel(vehicle->ang_vel_y_24);
    vehicle->ang_vel_x_26 = BhVehUpd_ClampAngVel(vehicle->ang_vel_x_26);
}

/* Resolves ground/water impact, terrain slope alignment, and splash particles for a vehicle. */
void VehiclePhysics_049(s16 *vehicle_words, s32 ground_y) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *types_raw = &gArenaWork_0017;
    const BhVehUpdVehicleType *veh_types = types_raw;
    const BhVehUpdVehicleType *vtype = &veh_types[vehicle->type_id];
    s16 scatter_span = vtype->spread_0C;
    s16 cur_y;
    s16 target_pitch;
    s16 target_roll;
    s16 pitch_err;
    s16 roll_err;
    s16 excess_pitch;
    s16 excess_roll;
    void *active_raw;

    if ((gArenaWork_0009 < ground_y) &&
        ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_HEAVY_LAND) != 0U) &&
        (vehicle->speed_fixed >= BH_VEH_UPD_FALL_SPLASH_SPEED_MIN)) {
        WaveAnd_058(vehicle_words, BH_VEH_UPD_FALL_SPLASH_SFX,
                    vehicle->pos_x, vehicle->pos_y, vehicle->pos_z,
                    BH_VEH_UPD_SFX_PITCH_DEFAULT);
        AlienHarvesters_111(vehicle_words,
                            (f32)((f64)vehicle->forward_speed * BH_VEH_UPD_WATER_LAND_DAMPING));
    }

    cur_y = vehicle->pos_y;
    if ((cur_y < gArenaWork_0009) && (cur_y >= ground_y)) {
        AlienHarvesters_106(vehicle_words, vehicle->pos_x, vehicle->pos_z, BH_VEH_UPD_SPLASH_PARAM_64);
        vehicle->slot_2E = (s16)(vehicle->pos_y - (s16)ground_y);
        vehicle->vel_y /= 2.0f;
        if ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_BUOYANT) != 0U) {
            vehicle->flags_20 = (u16)(vehicle->flags_20 | BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE);
        }
        return;
    }

    if (ground_y >= cur_y) {
        vehicle->pos_y = (s16)ground_y;
        vehicle->slot_2E = 0;
        vehicle->flags_20 = (u16)(vehicle->flags_20 & (u16)(~BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE));
        vehicle->vel_y = 0.0f;
        if (vehicle->type_id == BH_VEH_UPD_TYPE_ON_FOOT) {
            gArenaWork_0467 |= BH_VEH_UPD_PLAYER_FLAG_GROUNDED;
        }
    }

    vehicle->move_pitch = 0;
    vehicle->vel_y = 0.0f;

    if ((vehicle->type_id == BH_VEH_UPD_TYPE_ON_FOOT) ||
        ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_HEAVY_LAND) != 0U)) {
        VehiclePhysics_179(1);
    }

    target_pitch = BhVehUpd_QueryGroundSlope(vehicle_words, vehicle->yaw, (s32)vtype->dim_36);
    target_roll = BhVehUpd_QueryGroundSlope(
        vehicle_words,
        (s16)(vehicle->yaw + BH_VEH_UPD_ANGLE_QUARTER_TURN),
        (s32)vtype->dim_34
    );

    if ((vehicle->type_id == BH_VEH_UPD_TYPE_ON_FOOT) ||
        ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_HEAVY_LAND) != 0U)) {
        VehiclePhysics_179(0);
    }

    pitch_err = AlienHarvesters_080(target_pitch, vehicle->pitch_0A);
    roll_err = AlienHarvesters_080(target_roll, vehicle->roll_08);

    excess_pitch = (s16)(BhVehUpd_AbsS16(pitch_err) - BH_VEH_UPD_IMPACT_TILT_DEADZONE);
    excess_roll = (s16)(BhVehUpd_AbsS16(roll_err) - BH_VEH_UPD_IMPACT_TILT_DEADZONE);
    if (excess_pitch < 0) {
        excess_pitch = 0;
    }
    if (excess_roll < 0) {
        excess_roll = 0;
    }

    active_raw = BhVehUpd_AddrToPtr(gBhState_0019);
    if (veh_raw == active_raw) {
        const BhVehUpdVehicleSlot *active_veh = active_raw;

        if (active_veh->type_id != BH_VEH_UPD_TYPE_ON_FOOT) {
            s32 *veh_words_s32 = veh_raw;
            s16 rand_x;
            s16 rand_z;
            f32 vel_x;
            f32 vel_z;
            f32 impact_mag;
            u8 impact_byte;
            s32 half_span;

            WeaponsAnd_052(veh_words_s32, (s16)(excess_pitch / BH_VEH_UPD_IMPACT_DAMAGE_DIV));
            WeaponsAnd_052(veh_words_s32, (s16)(excess_roll / BH_VEH_UPD_IMPACT_DAMAGE_DIV));
            rand_x = (s16)Core_Routine_037();
            rand_z = (s16)Core_Routine_037();
            vel_x = AlienHarvesters_102(vehicle_words);
            vel_z = AlienHarvesters_103(vehicle_words);
            half_span = (s32)scatter_span >> 1;
            impact_mag = sqrtf((f32)(excess_pitch + excess_roll)) / BH_VEH_UPD_IMPACT_PARTICLE_SCALE;
            impact_byte = (impact_mag < 0.0f) ? (u8)BH_VEH_UPD_BYTE_MASK : (u8)(u32)impact_mag;

            HudAnd_011(
                (s16)((((s32)(u16)rand_x % (s32)scatter_span) + vehicle->pos_x) - half_span),
                (s16)ground_y,
                (s16)((((s32)(u16)rand_z % (s32)scatter_span) + vehicle->pos_z) - half_span),
                (s8)(s32)vel_x,
                (s8)BH_VEH_UPD_PARTICLE_VEL_Y,
                (s8)(s32)vel_z,
                BH_VEH_UPD_PARTICLE_PARAM_6,
                BH_VEH_UPD_PARTICLE_PARAM_7,
                impact_byte,
                BH_VEH_UPD_PARTICLE_PARAM_9,
                BH_VEH_UPD_PARTICLE_COLOR_A,
                BH_VEH_UPD_PARTICLE_COLOR_B,
                BH_VEH_UPD_PARTICLE_LIFE
            );
        }
        gArenaWork_0031 &= ~BH_VEH_UPD_ARENA_FLAG_CLEAR_BIT;
    }
}

/* Advances vehicle world coordinates from forward speed, linear velocity, and pivot rotation offset. */
void VehiclePhysics_050(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    const BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *types_raw = &gArenaWork_0017;
    const BhVehUpdVehicleType *veh_types = types_raw;
    const BhVehUpdVehicleType *vtype = &veh_types[vehicle->type_id];
    s32 pivot_offset = (s32)vtype->pivot_offset_52 << BH_VEH_UPD_PIVOT_SCALE_SHIFT;
    s16 cos_move_yaw = coss((u16)vehicle->move_yaw);
    s16 cos_move_pitch = coss((u16)vehicle->move_pitch);
    f32 next_x = (f32)((((f64)(f32)cos_move_pitch / BH_VEH_UPD_TRIG_SCALE_D) *
                        ((f64)(f32)cos_move_yaw / BH_VEH_UPD_TRIG_SCALE_D) *
                        (f64)vehicle->forward_speed) +
                       (f64)vehicle->world_x +
                       (f64)vehicle->vel_x);
    s16 sin_move_yaw = sins((u16)vehicle->move_yaw);
    s16 cos_move_pitch_z = coss((u16)vehicle->move_pitch);
    f32 next_z = (f32)((((f64)(f32)cos_move_pitch_z / BH_VEH_UPD_TRIG_SCALE_D) *
                        ((f64)(f32)sin_move_yaw / BH_VEH_UPD_TRIG_SCALE_D) *
                        (f64)vehicle->forward_speed) +
                       (f64)vehicle->world_z +
                       (f64)vehicle->vel_z);

    if ((vehicle->flags_20 & BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE) != 0U) {
        AlienHarvesters_109(
            vehicle_words,
            (f32)((((f64)(f32)sins((u16)vehicle->move_pitch) / BH_VEH_UPD_TRIG_SCALE_D) *
                   (f64)vehicle->forward_speed) +
                  (f64)vehicle->vel_y)
        );
    }

    if (pivot_offset != 0) {
        f64 offset_d = (f64)pivot_offset;
        u16 next_yaw = (u16)((vehicle->yaw + vehicle->rot_vel_yaw_22) & BH_VEH_UPD_LOW16_MASK);

        next_x = (f32)((f64)next_x - (((f64)(f32)coss(next_yaw) / BH_VEH_UPD_TRIG_SCALE_D) * offset_d));
        next_z = (f32)((f64)next_z - (((f64)(f32)sins(next_yaw) / BH_VEH_UPD_TRIG_SCALE_D) * offset_d));
        next_x = (f32)((f64)next_x + (((f64)(f32)coss((u16)vehicle->yaw) / BH_VEH_UPD_TRIG_SCALE_D) * offset_d));
        next_z = (f32)((f64)next_z + (((f64)(f32)sins((u16)vehicle->yaw) / BH_VEH_UPD_TRIG_SCALE_D) * offset_d));
    }

    AlienHarvesters_112(vehicle_words, next_x);
    AlienHarvesters_114(vehicle_words, next_z);
}

/* Returns non-zero if (pos_x, pos_y, pos_z) lies inside a ground zone at or above pos_y - 10. */
s16 VehiclePhysics_051(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 zone_height = 0;
    s32 zone_id = BhVehUpd_QueryGroundZone(pos_x, pos_z, &zone_height);

    if (zone_height < (s16)(pos_y - BH_VEH_UPD_ZONE_FLOOR_MARGIN)) {
        return 0;
    }

    return (s16)(((s16)zone_id + 1) != 0);
}

/* Returns non-zero if (pos_x, pos_z) falls inside any ground/building zone. */
s16 VehiclePhysics_052(s16 pos_x, s16 pos_z) {
    s16 zone_height = 0;
    s32 zone_id = BhVehUpd_QueryGroundZone(pos_x, pos_z, &zone_height);

    return (s16)((zone_id + 1) != 0);
}

/* Updates airborne/flipping vehicle orientation, angular damping, linear drag, and yaw slip. */
void VehiclePhysics_053(s16 *vehicle_words, s16 *vtype_words) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *vtype_raw = vtype_words;
    const BhVehUpdVehicleType *vtype = vtype_raw;
    void *mode_table_raw = &gGameData_0270;
    const BhVehUpdModeTableEntry *mode_table = mode_table_raw;
    void *drag_table_raw = &gBhConstFlt_0118;
    const f32 *drag_table = drag_table_raw;
    f32 rot_damping = (f32)((f64)vtype->rot_decay_45 * BH_VEH_UPD_INV_256);
    const BhVehUpdModeTableEntry *mode_entry = &mode_table[vtype->mode_table_idx_55];
    s32 slot_idx = (s32)AlienHarvesters_098(vehicle_words);
    u8 slot_byte = (u8)((u32)AlienHarvesters_098(vehicle_words) & BH_VEH_UPD_BYTE_MASK);
    s16 yaw_err;
    s16 yaw_step;
    s16 slip_pitch;

    if (DestructiblesAnd_083(BH_VEH_UPD_SHIELD_KIND, slot_byte) != 0) {
        DestructiblesAnd_081(BH_VEH_UPD_SHIELD_KIND, slot_byte);
    }

    (void)coss((u16)vehicle->move_pitch);
    (void)sins((u16)vehicle->move_pitch);

    if ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_ALT_PHYSICS) == 0U) {
        switch (gArenaWork_0606) {
        case BH_VEH_UPD_FLIP_PITCH_OVER: {
            s16 cur_pitch = vehicle->move_pitch;

            gArenaWork_0607 = BH_VEH_UPD_FLIP_TIMER_PITCH;
            if ((cur_pitch > 0) && ((s16)(cur_pitch + BH_VEH_UPD_PITCH_SLEW_STEP) < 0)) {
                vehicle->roll_08 = (s16)(vehicle->roll_08 + BH_VEH_UPD_ANGLE_HALF_TURN);
                vehicle->move_pitch = 0;
                vehicle->yaw = (s16)(vehicle->yaw + BH_VEH_UPD_ANGLE_HALF_TURN);
                vehicle->move_yaw = (s16)(vehicle->move_yaw + BH_VEH_UPD_ANGLE_HALF_TURN);
                vehicle->rot_target_y_28 = vehicle->roll_08;
                gArenaWork_0606 = BH_VEH_UPD_FLIP_ROLL_BACK;
            } else {
                vehicle->move_pitch = (s16)(cur_pitch + BH_VEH_UPD_PITCH_SLEW_STEP);
                vehicle->rot_target_y_28 = 0;
                vehicle->rot_target_x_2A = (s16)(-vehicle->move_pitch);
                AlienHarvesters_109(vehicle_words, BH_VEH_UPD_FLIP_ROLL_RECOVER_Y);
                gArenaWork_0649 = 0;
            }
            break;
        }
        case BH_VEH_UPD_FLIP_ROLL_BACK: {
            BhVehUpdVehicleSlot *player_veh = BhVehUpd_AddrToPtr(gBhState_0019);
            s16 roll_interp;
            s16 target_yaw;
            s16 cur_yaw;
            s32 yaw_delta;

            vehicle->move_pitch = 0;
            vehicle->rot_target_x_2A = 0;
            roll_interp = Render_Routine_040(
                BH_VEH_UPD_FULL_DAMAGE_MARK,
                0,
                (gArenaWork_0649 << BH_VEH_UPD_FLIP_ROLL_SHIFT) & BH_VEH_UPD_LOW16_MASK
            );
            vehicle->roll_08 = roll_interp;
            vehicle->rot_target_y_28 = roll_interp;

            target_yaw = Core_Routine_035(
                (f32)(player_veh->pos_x - BH_VEH_UPD_FLIP_TARGET_X),
                (f32)(player_veh->pos_z - BH_VEH_UPD_FLIP_TARGET_Z)
            );
            cur_yaw = player_veh->yaw;
            yaw_delta = (s32)cur_yaw - (s32)target_yaw;
            if (yaw_delta > BH_VEH_UPD_FLIP_YAW_SLEW_STEP) {
                player_veh->yaw = (s16)(cur_yaw - BH_VEH_UPD_FLIP_YAW_SLEW_STEP);
                cur_yaw = player_veh->yaw;
                yaw_delta = (s32)cur_yaw - (s32)target_yaw;
            }
            if (yaw_delta < -BH_VEH_UPD_FLIP_YAW_SLEW_STEP) {
                player_veh->yaw = (s16)(cur_yaw + BH_VEH_UPD_FLIP_YAW_SLEW_STEP);
            }

            gArenaWork_0649 = (s16)(gArenaWork_0649 + 1);
            if (gArenaWork_0649 >= BH_VEH_UPD_FLIP_ROLL_STEPS) {
                gArenaWork_0606 = BH_VEH_UPD_FLIP_FINISH;
            }
            break;
        }
        case BH_VEH_UPD_FLIP_FINISH:
            gArenaWork_0606 = BH_VEH_UPD_FLIP_IDLE;
            gArenaWork_0633 = 0;
            gArenaWork_0607 = BH_VEH_UPD_FLIP_TIMER_DONE;
            gArenaWork_0649 = 0;
            break;
        case BH_VEH_UPD_FLIP_IDLE: {
            s16 abs_speed;
            s16 speed_margin;

            if ((gArenaWork_0031 & BH_VEH_UPD_ARENA_FLAG_WATER_TILT) != 0) {
                s16 cur_pitch = vehicle->pitch_0A;

                if (BhVehUpd_AbsS16(cur_pitch) < BH_VEH_UPD_WATER_TILT_CAP) {
                    gArenaWork_0589 = cur_pitch;
                } else if (cur_pitch > 0) {
                    gArenaWork_0589 = -BH_VEH_UPD_WATER_TILT_CAP;
                } else {
                    gArenaWork_0589 = BH_VEH_UPD_WATER_TILT_CAP;
                }
            } else {
                s32 turn_rate = BH_VEH_UPD_TURN_RATE_DEFAULT;

                if ((gBhState_0004 == BH_VEH_UPD_ERA_COMET) &&
                    (vehicle->type_id == BH_VEH_UPD_TYPE_SPECIAL_CRAFT)) {
                    turn_rate = BH_VEH_UPD_TURN_RATE_COMET_CRAFT;
                }
                gArenaWork_0589 = (s16)(turn_rate * (s32)gBhState_0387);
            }

            (void)coss((u16)(-vehicle->pitch_0A - gArenaWork_0589));
            (void)sins((u16)(-vehicle->pitch_0A - gArenaWork_0589));

            vehicle->move_pitch = (s16)(-vehicle->pitch_0A - gArenaWork_0589);
            vehicle->rot_target_x_2A = (s16)(-vehicle->move_pitch);
            if (vehicle->rot_target_x_2A < BH_VEH_UPD_FLIP_PITCH_TARGET_MIN) {
                vehicle->rot_target_x_2A = BH_VEH_UPD_FLIP_PITCH_TARGET_MIN;
            }
            if (vehicle->rot_target_x_2A > BH_VEH_UPD_FLIP_PITCH_TARGET_CLAMP) {
                vehicle->rot_target_x_2A = BH_VEH_UPD_FLIP_PITCH_TARGET_CLAMP;
            }

            abs_speed = BhVehUpd_AbsS16(vehicle->speed_fixed);
            speed_margin = (s16)(mode_entry->pitch_speed_thresh_02 - abs_speed);
            if (speed_margin > 0) {
                vehicle->rot_target_x_2A = (s16)(vehicle->rot_target_x_2A + (speed_margin * BH_VEH_UPD_AIR_RESTORE_TORQUE));
            }

            if (vehicle->pitch_0A > 0) {
                AlienHarvesters_111(
                    vehicle_words,
                    (f32)((f64)(vehicle->forward_speed + 1.0f) *
                          (1.0 + ((f64)vehicle->pitch_0A / BH_VEH_UPD_SLOPE_SPEED_SCALE)))
                );
            } else {
                AlienHarvesters_111(
                    vehicle_words,
                    (f32)((f64)vehicle->forward_speed *
                          (1.0 + ((f64)vehicle->pitch_0A / BH_VEH_UPD_SLOPE_SPEED_SCALE)))
                );
            }
            break;
        }
        }
    }

    BhVehUpd_IntegrateAngVels(vehicle, vtype, rot_damping);

    vehicle->vel_x = (f32)((f64)vehicle->vel_x * BH_VEH_UPD_VEL_DECAY_DEFAULT);
    vehicle->vel_y = (f32)((f64)vehicle->vel_y * BH_VEH_UPD_VEL_DECAY_DEFAULT);
    vehicle->vel_z = (f32)((f64)vehicle->vel_z * BH_VEH_UPD_VEL_DECAY_DEFAULT);

    AlienHarvesters_111(vehicle_words, vehicle->forward_speed * 1.0f);

    yaw_err = AlienHarvesters_080(vehicle->yaw, vehicle->move_yaw);
    slip_pitch = (s16)(s32)((vehicle->forward_speed - drag_table[slot_idx]) *
                            (f32)vtype->turn_inertia_44 *
                            BH_VEH_UPD_SLIP_FORCE_GAIN);
    if (slip_pitch > BH_VEH_UPD_MAX_SLIP_PITCH_STEP) {
        slip_pitch = BH_VEH_UPD_MAX_SLIP_PITCH_STEP;
    }
    if (slip_pitch < BH_VEH_UPD_FLIP_PITCH_MIN_LIMIT) {
        slip_pitch = BH_VEH_UPD_FLIP_PITCH_MIN_LIMIT;
    }

    yaw_step = (s16)(yaw_err / BH_VEH_UPD_YAW_FOLLOW_DIV);
    vehicle->move_yaw = (s16)(vehicle->move_yaw + yaw_step);

    if ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_ALT_PHYSICS) == 0U) {
        s32 roll_sign = (vehicle->speed_fixed >= 0) ? -8 : 8;

        vehicle->rot_target_x_2A = (s16)(slip_pitch * 4);
        vehicle->rot_target_y_28 = (s16)(roll_sign * yaw_step);
    }
}

/* Applies gravity, pitch/roll damping, and water entry splash for free-falling vehicles. */
void VehiclePhysics_054(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *types_raw = &gArenaWork_0017;
    const BhVehUpdVehicleType *veh_types = types_raw;
    const BhVehUpdVehicleType *vtype = &veh_types[vehicle->type_id];
    s32 was_above_water = (gArenaWork_0009 < (s32)vehicle->pos_y) ? 1 : 0;
    s16 yaw_vel;
    s16 tilt;

    if ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_HYDRO_PITCH) != 0U) {
        s16 pitch_err = AlienHarvesters_080(BH_VEH_UPD_PITCH_DAMP_TARGET, vehicle->pitch_0A);

        vehicle->ang_vel_x_26 = (s16)(s32)((f64)((pitch_err / BH_VEH_UPD_PITCH_DAMP_DIV) +
                                                 vehicle->ang_vel_x_26) *
                                           BH_VEH_UPD_PITCH_DAMP_FACTOR);
        vehicle->vel_y = (f32)((f64)vehicle->vel_y - BH_VEH_UPD_GRAVITY_WATER_STEP);
    } else {
        vehicle->roll_08 = (s16)(vehicle->roll_08 + vehicle->ang_vel_y_24);
        vehicle->vel_y -= BH_VEH_UPD_GRAVITY_AIR_STEP;
    }

    yaw_vel = vehicle->rot_vel_yaw_22;
    tilt = vehicle->tilt_16;
    vehicle->pitch_0A = (s16)(vehicle->pitch_0A + vehicle->ang_vel_x_26);
    vehicle->yaw = (s16)(vehicle->yaw + yaw_vel + tilt);
    vehicle->tilt_16 = (s16)(tilt >> 1);

    BhVehUpd_ClampAllAngVels(vehicle);

    if (((s32)vehicle->pos_y < gArenaWork_0009) && (was_above_water != 0)) {
        AlienHarvesters_106(
            vehicle_words,
            vehicle->pos_x,
            vehicle->pos_z,
            (s16)(vtype->spread_0C + vehicle->speed_fixed)
        );
    }
}

/* Advances spinning/tumbling vehicle state with restoring pitch/roll torque and slow gravity. */
void VehiclePhysics_055(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    s32 pitch_torque = (vehicle->pitch_0A > 0) ? -BH_VEH_UPD_AIR_RESTORE_TORQUE : BH_VEH_UPD_AIR_RESTORE_TORQUE;
    s32 roll_torque = (vehicle->roll_08 > 0) ? -BH_VEH_UPD_AIR_RESTORE_TORQUE : BH_VEH_UPD_AIR_RESTORE_TORQUE;
    s16 tilt;

    vehicle->ang_vel_x_26 = (s16)(vehicle->ang_vel_x_26 + pitch_torque);
    vehicle->ang_vel_x_26 = (s16)(vehicle->ang_vel_x_26 - (vehicle->ang_vel_x_26 >> 4));
    vehicle->ang_vel_y_24 = (s16)(vehicle->ang_vel_y_24 + roll_torque);
    vehicle->rot_vel_yaw_22 = (s16)(vehicle->rot_vel_yaw_22 + BH_VEH_UPD_AIR_SPIN_STEP);
    vehicle->ang_vel_y_24 = (s16)(vehicle->ang_vel_y_24 - (vehicle->ang_vel_y_24 >> 4));

    tilt = vehicle->tilt_16;
    vehicle->roll_08 = (s16)(vehicle->roll_08 + vehicle->ang_vel_y_24);
    vehicle->pitch_0A = (s16)(vehicle->pitch_0A + vehicle->ang_vel_x_26);
    vehicle->yaw = (s16)(vehicle->yaw + vehicle->rot_vel_yaw_22 + tilt);
    vehicle->tilt_16 = (s16)(tilt >> 1);

    if ((gBhState_0017 & 1U) != 0U) {
        vehicle->vel_y -= 1.0f;
    }

    BhVehUpd_ClampAllAngVels(vehicle);
}

/* Integrates angular velocities and linear gravity step for simple falling vehicles/debris. */
void VehiclePhysics_056(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    s16 tilt = vehicle->tilt_16;

    vehicle->roll_08 = (s16)(vehicle->roll_08 + vehicle->ang_vel_y_24);
    vehicle->pitch_0A = (s16)(vehicle->pitch_0A + vehicle->ang_vel_x_26);
    vehicle->yaw = (s16)(vehicle->yaw + vehicle->rot_vel_yaw_22 + tilt);
    vehicle->tilt_16 = (s16)(tilt >> 1);
    vehicle->vel_y -= 1.0f;

    BhVehUpd_ClampAllAngVels(vehicle);
}

/* Integrates ground/water vehicle damping, terrain height following, swimming wake, and buoyancy. */
void VehiclePhysics_057(s16 *vehicle_words, s16 *vtype_words) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *vtype_raw = vtype_words;
    const BhVehUpdVehicleType *vtype = vtype_raw;
    void *mode_table_raw = &gGameData_0270;
    const BhVehUpdModeTableEntry *mode_table = mode_table_raw;
    void *drag_table_raw = &gBhConstFlt_0118;
    const f32 *drag_table = drag_table_raw;
    f32 rot_damping = (f32)((f64)vtype->rot_decay_45 * BH_VEH_UPD_INV_256);
    f32 vel_damping = (f32)((f64)vtype->vel_decay_47 / BH_VEH_UPD_INV_255);
    s32 slot_idx = (s32)AlienHarvesters_098(vehicle_words);
    void *active_raw = BhVehUpd_AddrToPtr(gBhState_0019);
    s16 cos_move_yaw;
    s16 sin_move_yaw;
    f64 speed_d;
    s16 probe_x;
    s16 probe_z;
    s16 target_ground_y;
    s16 cur_ground_y;

    if (veh_raw == active_raw) {
        gArenaWork_0031 &= ~BH_VEH_UPD_ARENA_FLAG_CLEAR_BIT;
    }

    BhVehUpd_IntegrateAngVels(vehicle, vtype, rot_damping);
    vehicle->vel_x *= vel_damping;
    vehicle->vel_y *= vel_damping;
    vehicle->vel_z *= vel_damping;

    if (vehicle->type_id != BH_VEH_UPD_TYPE_ON_FOOT) {
        s16 yaw_step = (s16)(AlienHarvesters_080(vehicle->yaw, vehicle->move_yaw) / BH_VEH_UPD_YAW_FOLLOW_DIV);
        f32 inertia_f = (f32)vtype->turn_inertia_44;
        f32 fwd_speed = vehicle->forward_speed;

        vehicle->move_yaw = (s16)(vehicle->move_yaw + yaw_step);
        (void)(s16)(s32)((fwd_speed - drag_table[slot_idx]) * inertia_f * BH_VEH_UPD_SLIP_FORCE_GAIN);
        vehicle->rot_target_x_2A = 0;
        if (fwd_speed > 0.0f) {
            vehicle->rot_target_y_28 = (s16)(yaw_step * -3);
        } else {
            vehicle->rot_target_y_28 = 0;
        }
    }

    AlienHarvesters_111(vehicle_words, vehicle->forward_speed * vel_damping);

    cos_move_yaw = coss((u16)vehicle->move_yaw);
    sin_move_yaw = sins((u16)vehicle->move_yaw);
    speed_d = (f64)vehicle->speed_fixed;
    probe_x = (s16)(s32)((((f64)(f32)cos_move_yaw / BH_VEH_UPD_TRIG_SCALE_D) * speed_d) + (f64)vehicle->pos_x);
    probe_z = (s16)(s32)((((f64)(f32)sin_move_yaw / BH_VEH_UPD_TRIG_SCALE_D) * speed_d) + (f64)vehicle->pos_z);
    target_ground_y = AlienHarvesters_085(probe_x, probe_z);
    AlienHarvesters_109(
        vehicle_words,
        (f32)(((s32)target_ground_y + (s32)vehicle->slot_2E - (s32)vehicle->pos_y) / BH_VEH_UPD_YAW_FOLLOW_DIV)
    );

    if ((gArenaWork_0009 < (s32)vehicle->pos_y) ||
        (((s32)vehicle->pos_y < gArenaWork_0009) && ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_BUOYANT) == 0U))) {
        AlienHarvesters_113(vehicle_words, (f32)gArenaWork_0009);
        vehicle->move_pitch = 0;
        vehicle->vel_y = 0.0f;
    }

    if (vehicle->slot_2E < BH_VEH_UPD_MIN_CLEARANCE_20) {
        vehicle->slot_2E = BH_VEH_UPD_MIN_CLEARANCE_20;
    }

    cur_ground_y = AlienHarvesters_085(vehicle->pos_x, vehicle->pos_z);
    if ((vehicle->type_id == BH_VEH_UPD_TYPE_ON_FOOT) && ((s32)vehicle->pos_y < gArenaWork_0009)) {
        vehicle->slot_2E = (s16)(vehicle->slot_2E + 4);
    }

    if ((vehicle->type_id == BH_VEH_UPD_TYPE_ON_FOOT) &&
        ((gArenaWork_0009 - BH_VEH_UPD_WATER_EXIT_MARGIN) < (s32)cur_ground_y) &&
        (AlienHarvesters_093((s16)(s32)vehicle->world_x, (s16)(s32)vehicle->world_z) < BH_VEH_UPD_WATER_EXIT_DIST_LIMIT)) {
        vehicle->slot_2E = 1;
        vehicle->flags_20 = (u16)(vehicle->flags_20 & (u16)(~BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE));
    } else {
        vehicle->flags_20 = (u16)(vehicle->flags_20 | BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE);
    }

    if (veh_raw == BhVehUpd_AddrToPtr(gBhState_0019)) {
        u8 mode_idx = vtype->mode_table_idx_55;

        if (mode_idx != 0U) {
            const BhVehUpdModeTableEntry *mode_entry = &mode_table[mode_idx];

            if ((f32)mode_entry->splash_speed_04 <= BhVehUpd_GetHorizSpeed(vehicle_words)) {
                vehicle->flags_20 = (u16)(vehicle->flags_20 | BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE);
                vehicle->slot_2E = (s16)(vehicle->slot_2E + 1);
                AlienHarvesters_109(vehicle_words, 1.0f);
                if (vtype->splash_mode_62 == BH_VEH_UPD_WAKE_SOUND_MODE_5) {
                    WaveAnd_058(
                        vehicle_words,
                        BH_VEH_UPD_WATER_SURFACE_WAKE_SFX,
                        vehicle->pos_x,
                        vehicle->pos_y,
                        vehicle->pos_z,
                        BH_VEH_UPD_SFX_PITCH_DEFAULT
                    );
                }
            }
        }
    }
}

/* Dispatches submerged/airborne physics for special craft or applies heavy sinking/buoyancy step. */
void VehiclePhysics_058(s16 *vehicle_words, s16 *vtype_words) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *vtype_raw = vtype_words;
    const BhVehUpdVehicleType *vtype = vtype_raw;
    s32 pitch_restore;
    s32 roll_restore;
    s16 tilt;

    if ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_ALT_PHYSICS) != 0U) {
        s32 *veh_words_s32 = veh_raw;

        if (gArenaWork_0009 < ((s32)vehicle->pos_y + ((s32)vtype->height_38 >> 1))) {
            VehiclePhysics_053(vehicle_words, vtype_words);
            return;
        }
        WeaponsAnd_052(veh_words_s32, BH_VEH_UPD_FULL_DAMAGE_MARK);
    }

    if ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_HEAVY_LAND) != 0U) {
        VehiclePhysics_053(vehicle_words, vtype_words);
        return;
    }

    AlienHarvesters_109(vehicle_words, vehicle->vel_y);

    pitch_restore = (vehicle->pitch_0A > 0) ? -BH_VEH_UPD_CRASH_RESTORE_TORQUE : BH_VEH_UPD_CRASH_RESTORE_TORQUE;
    roll_restore = (vehicle->roll_08 > 0) ? -BH_VEH_UPD_CRASH_RESTORE_TORQUE : BH_VEH_UPD_CRASH_RESTORE_TORQUE;

    vehicle->ang_vel_x_26 = (s16)(vehicle->ang_vel_x_26 + pitch_restore);
    vehicle->ang_vel_y_24 = (s16)(vehicle->ang_vel_y_24 + roll_restore);
    vehicle->roll_08 = (s16)(vehicle->roll_08 + vehicle->ang_vel_y_24);

    tilt = vehicle->tilt_16;
    vehicle->pitch_0A = (s16)(vehicle->pitch_0A + vehicle->ang_vel_x_26);
    vehicle->yaw = (s16)(vehicle->yaw + vehicle->rot_vel_yaw_22 + tilt);
    vehicle->vel_x /= 2.0f;
    vehicle->tilt_16 = (s16)(tilt >> 1);
    vehicle->vel_y -= BH_VEH_UPD_GRAVITY_HEAVY_STEP;
    vehicle->vel_z /= 2.0f;
    AlienHarvesters_111(vehicle_words, (f32)(vehicle->speed_fixed >> 1));

    if (vehicle->vel_y < -BH_VEH_UPD_VERT_VEL_LIMIT) {
        vehicle->vel_y = -BH_VEH_UPD_VERT_VEL_LIMIT;
    }

    if ((vtype->flags_4C & BH_VEH_UPD_VTYPE_FLAG_BUOYANT) == 0U) {
        vehicle->vel_y += BH_VEH_UPD_BUOYANCY_STEP;
        if (vehicle->vel_y > BH_VEH_UPD_VERT_VEL_LIMIT) {
            vehicle->vel_y = BH_VEH_UPD_VERT_VEL_LIMIT;
        }
        if ((f32)gArenaWork_0009 < (vehicle->world_y + vehicle->vel_y)) {
            vehicle->flags_20 = (u16)(vehicle->flags_20 & (u16)(~BH_VEH_UPD_SLOT_FLAG_WATER_ACTIVE));
            AlienHarvesters_113(vehicle_words, (f32)gArenaWork_0009);
            vehicle->vel_y = 0.0f;
        }
    }
}

/* Applies a surface-scaled traction impulse along the specified heading when tilt exceeds threshold. */
static void BhVehUpd_ApplyGripImpulse(
    s16 *vehicle_words,
    s16 tilt_angle,
    u16 grip_angle,
    u16 impulse_yaw,
    f32 grip_scale
) {
    if (BhVehUpd_AbsS16(tilt_angle) >= BH_VEH_UPD_TILT_IMPULSE_THRESHOLD) {
        s16 sin_tilt = sins((u16)tilt_angle);
        s16 cos_grip = coss(grip_angle);
        f32 impulse = (f32)(((f64)(f32)cos_grip / BH_VEH_UPD_TRIG_SCALE_D) *
                            (BH_VEH_UPD_GRIP_IMPULSE_SCALE * ((f64)(f32)sin_tilt / BH_VEH_UPD_TRIG_SCALE_D)) *
                            (f64)grip_scale);

        VehiclePhysics_035(vehicle_words, impulse_yaw, 0, impulse);
    }
}

/* Applies surface traction/drift lateral impulses and computes steering bank tilt angle. */
void VehiclePhysics_059(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *types_raw = &gArenaWork_0017;
    const BhVehUpdVehicleType *veh_types = types_raw;
    const BhVehUpdVehicleType *vtype = &veh_types[vehicle->type_id];
    u16 grip_angle = (u16)((s32)vtype->grip_angle_46 << 8);
    f32 max_tilt = (f32)((s32)vtype->max_tilt_48 * BH_VEH_UPD_MAX_TILT_SCALE);
    const BhVehUpdSurfaceInfo *surface;
    s16 target_x;
    s16 target_y;
    f32 speed_factor;
    f32 signed_factor;
    f64 turn_scaled;
    s32 tilt_val;

    if (((vehicle->type_id != BH_VEH_UPD_TYPE_ON_FOOT) ||
         ((vehicle->flags_20 & BH_VEH_UPD_SLOT_FLAG_SPECIAL_SURF) == 0U)) &&
        ((vehicle->flags_20 & BH_VEH_UPD_SLOT_FLAG_DISABLED) == 0U)) {
        surface = BhVehUpd_AddrToPtr(gArenaWork_0588);

        target_x = vehicle->rot_target_x_2A;
        BhVehUpd_ApplyGripImpulse(
            vehicle_words,
            target_x,
            grip_angle,
            (u16)vehicle->yaw,
            surface->grip_scale_04
        );

        target_y = vehicle->rot_target_y_28;
        BhVehUpd_ApplyGripImpulse(
            vehicle_words,
            target_y,
            grip_angle,
            (u16)(s16)(vehicle->yaw - BH_VEH_UPD_ANGLE_QUARTER_TURN),
            surface->grip_scale_04
        );

        speed_factor = (f32)((f64)vehicle->forward_speed / BH_VEH_UPD_TILT_SPEED_DIV_D);
        if ((f64)speed_factor > BH_VEH_UPD_TILT_FACTOR_MAX_D) {
            speed_factor = BH_VEH_UPD_TILT_FACTOR_MAX_F;
        }
        if ((f64)speed_factor < -BH_VEH_UPD_TILT_FACTOR_MAX_D) {
            speed_factor = -BH_VEH_UPD_TILT_FACTOR_MAX_F;
        }

        signed_factor = (target_y > 0) ? speed_factor : -speed_factor;
        turn_scaled = (f64)target_y * BH_VEH_UPD_TILT_RATE_SCALE;
        tilt_val = (s32)((f64)signed_factor * (turn_scaled * turn_scaled));
        if (max_tilt < (f32)tilt_val) {
            tilt_val = (s32)max_tilt;
        }
        if ((f32)tilt_val < -max_tilt) {
            tilt_val = (s32)(-max_tilt);
        }

        if (vehicle->speed_fixed >= 0) {
            vehicle->tilt_16 = (s16)(-tilt_val);
        } else {
            vehicle->tilt_16 = (s16)tilt_val;
        }
    }
}

/* Looks up the current terrain surface descriptor for a vehicle and applies special-surface override. */
void VehiclePhysics_060(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    const BhVehUpdVehicleSlot *vehicle = veh_raw;
    void *surf_table_raw = &gBhConst_0216;
    const BhVehUpdSurfaceInfo *surf_table = surf_table_raw;
    u8 surface_idx = Render_Routine_032(vehicle->pos_x, vehicle->pos_z);

    gArenaWork_0588 = BhVehUpd_PtrToAddr(&surf_table[surface_idx]);
    if (((vehicle->flags_20 & BH_VEH_UPD_SLOT_FLAG_SPECIAL_SURF) != 0U) &&
        (gBhState_0004 != BH_VEH_UPD_STATE_FIVE)) {
        gArenaWork_0588 = BhVehUpd_PtrToAddr(&gBhConst_0218);
    }
}
