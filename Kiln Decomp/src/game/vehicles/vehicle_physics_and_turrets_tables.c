/* Vehicle physics frame loop, collision response, corner ground probes, squad formation spawns, and building span helpers. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_tables.h"

STATIC_ASSERT(sizeof(BhVehTabVec3s) == 0x06, "BhVehTabVec3s must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhVehTabVehicleSlot) == 0x5C, "BhVehTabVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVehTabVehicleType) == 0x70, "BhVehTabVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVehTabWeaponAudioEntry) == 0x18, "BhVehTabWeaponAudioEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehTabCornerHeights) == 0x10, "BhVehTabCornerHeights must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVehTabBuildingSlot) == 0x18, "BhVehTabBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehTabBuildingTypeInfo) == 0x20, "BhVehTabBuildingTypeInfo must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhVehTabBuildingRef) == 0x14, "BhVehTabBuildingRef must be 0x14 bytes");

/* Converts a 32-bit guest virtual address to a host void pointer without casts. */
static void *BhVehTab_AddrToPtr(u32 addr) {
    BhVehTabAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Reads an f32 value stored inside a u32 global without pointer casts. */
static f32 BhVehTab_ReadF32Bits(u32 bits) {
    BhVehTabBitsF32 conv;

    conv.bits = bits;
    return conv.fval;
}

/* Converts an f32 value into raw 32-bit storage for u32 globals. */
static u32 BhVehTab_WriteF32Bits(f32 fval) {
    BhVehTabBitsF32 conv;

    conv.fval = fval;
    return conv.bits;
}

/* Invokes VehiclePhysics_101 with its integer collision-kind return ABI. */
static s32 BhVehTab_QueryCollision(s16 *veh_words, s32 mode) {
    BhVehTabFnBridge bridge;

    bridge.collision_s16p_fn = VehiclePhysics_101;
    return bridge.collision_s32_fn(veh_words, mode);
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument s32 return ABI. */
static s32 BhVehTab_TestBitmaskPair(s32 high_word, s32 bit_index) {
    BhVehTabFnBridge bridge;

    bridge.bitmask_void_fn = BhWorld_TestBitmaskPair;
    return bridge.bitmask_s32_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_141 with its two-argument player-state/mode ABI. */
static void BhVehTab_UnmountPlayer(void *player_state, s32 mode) {
    BhVehTabFnBridge bridge;

    bridge.unmount_void_fn = AlienHarvesters_141;
    bridge.unmount_args_fn(player_state, mode);
}

/* Returns the base pointer to the 0x5C-byte vehicle slot pool at gBhState_0011. */
static BhVehTabVehicleSlot *BhVehTab_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static BhVehTabVehicleType *BhVehTab_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the base pointer to the 0x18-byte building pool at gBhState_0015. */
static BhVehTabBuildingSlot *BhVehTab_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Returns the pointer to the 32-bit gArenaWork_0656 vehicle pointer slot. */
static u32 *BhVehTab_GetTargetGuideSlot(void) {
    void *raw = &gArenaWork_0656;

    return raw;
}

/* Samples and clamps terrain/water elevation at a vehicle's corner probe index. */
static s32 BhVehTab_SampleCornerHeight(const BhVehTabVehicleSlot *veh, s32 corner_idx) {
    void *probe_x_raw = &gBhConstFlt_0145;
    const f32 *probe_x = probe_x_raw;
    void *probe_z_raw = &gBhConstFlt_0146;
    const f32 *probe_z = probe_z_raw;
    BhVehTabVehicleType *veh_types = BhVehTab_GetVehicleTypes();
    s32 height = PlayerControl_012(
        (s16)(s32)(probe_x[corner_idx] + veh->world_x),
        (s16)(s32)(probe_z[corner_idx] + veh->world_z)
    ) >> BH_VEH_TAB_TILE_SHIFT;

    if (((veh_types[veh->type_id].flags_4C & BH_VEH_TAB_VTYPE_FLAG_BUOYANT) == 0U) &&
        (height < gArenaWork_0009)) {
        height = gArenaWork_0009;
    }
    return height;
}

/* Clamps a signed 16-bit angular velocity to [-0x190, 0x190]. */
static s16 BhVehTab_ClampAngVel(s16 val) {
    if (val >= (BH_VEH_TAB_ANG_VEL_LIMIT + 1)) {
        return BH_VEH_TAB_ANG_VEL_LIMIT;
    }
    if (val < (-BH_VEH_TAB_ANG_VEL_LIMIT)) {
        return (-BH_VEH_TAB_ANG_VEL_LIMIT);
    }
    return val;
}

/* Sets a vehicle slot's facing and movement yaw along with one snapped coordinate axis. */
static void BhVehTab_AlignFormationSlot(BhVehTabVehicleSlot *slot, s16 yaw_val, s32 use_x_axis) {
    void *slot_raw = slot;
    s16 *slot_words = slot_raw;

    slot->yaw = yaw_val;
    slot->move_yaw_0E = yaw_val;
    if (use_x_axis != 0) {
        s16 snapped_x = (s16)((s32)(slot->pos_x & BH_VEH_TAB_TILE_SNAP_MASK) + BH_VEH_TAB_FORMATION_X_OFF);
        AlienHarvesters_112(slot_words, (f32)snapped_x);
    } else {
        s16 snapped_z = (s16)((s32)(slot->pos_z & BH_VEH_TAB_TILE_SNAP_MASK) + BH_VEH_TAB_FORMATION_Z_OFF);
        AlienHarvesters_114(slot_words, (f32)snapped_z);
    }
}

s32 VehiclePhysics_109(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehTabVehicleSlot *veh = veh_raw;
    BhVehTabVehicleSlot *player_veh = BhVehTab_AddrToPtr(gBhState_0019);
    s32 hit_kind = BH_VEH_TAB_HIT_NONE;

    VehiclePhysics_093();
    if ((veh->flags_20 & BH_VEH_TAB_FLAG_ACTIVE_MOTION) != 0U) {
        hit_kind = BhVehTab_QueryCollision(vehicle_words, 0);
        if (hit_kind != BH_VEH_TAB_HIT_NONE) {
            if ((veh == player_veh) && (gArenaWork_0565 == BH_VEH_TAB_STATE_6)) {
                VehiclePhysics_107(vehicle_words);
                return 1;
            }
            if ((veh->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE) != 0U) {
                if (hit_kind == BH_VEH_TAB_HIT_9) {
                    AlienHarvesters_112(vehicle_words, BhVehTab_ReadF32Bits(gArenaWork_0559));
                    AlienHarvesters_114(vehicle_words, gArenaWork_0560);
                    hit_kind = BhVehTab_QueryCollision(vehicle_words, 1);
                    if ((hit_kind == BH_VEH_TAB_HIT_NONE) && (veh->vel_y > 0.0f)) {
                        AlienHarvesters_111(vehicle_words, 0.0f);
                        veh->vel_y = 0.0f;
                    }
                }
                if (hit_kind != BH_VEH_TAB_HIT_4) {
                    VehiclePhysics_048(vehicle_words);
                }
            } else {
                f32 dz = veh->world_z - gArenaWork_0560;

                if (((hit_kind == BH_VEH_TAB_HIT_5) || (hit_kind == BH_VEH_TAB_HIT_6) ||
                     (hit_kind == BH_VEH_TAB_HIT_8) || (hit_kind == BH_VEH_TAB_HIT_9)) &&
                    (veh == player_veh)) {
                    f32 prev_x = BhVehTab_ReadF32Bits(gArenaWork_0559);

                    AlienHarvesters_112(vehicle_words, ((veh->world_x - prev_x) / 2.0f) + prev_x);
                    AlienHarvesters_114(vehicle_words, gArenaWork_0560);
                    hit_kind = BhVehTab_QueryCollision(vehicle_words, 1);
                    if (hit_kind != BH_VEH_TAB_HIT_NONE) {
                        AlienHarvesters_112(vehicle_words, prev_x);
                        AlienHarvesters_114(vehicle_words, (dz / 2.0f) + gArenaWork_0560);
                        hit_kind = BhVehTab_QueryCollision(vehicle_words, 1);
                    }
                }
            }

            if (veh->type_id != BH_VEH_TAB_TYPE_ON_FOOT) {
                if ((((u32)gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_DUAL_CRAFT) != 0U) &&
                    (veh == player_veh) &&
                    ((veh->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE) != 0U)) {
                    if (gBhState_0004 == BH_VEH_TAB_ERA_COMET) {
                        BhVehTabVehicleSlot *other = BhVehTab_AddrToPtr(gArenaWork_0534);

                        if ((veh->type_id == BH_VEH_TAB_TYPE_5) && (other->pos_y < veh->pos_y)) {
                            AlienHarvesters_140();
                        }
                        if ((other->type_id == BH_VEH_TAB_TYPE_5) && (veh->pos_y < other->pos_y)) {
                            AlienHarvesters_140();
                        }
                    }
                } else {
                    f32 speed = veh->forward_speed;

                    if (speed > BH_VEH_TAB_HIGH_SPEED_THRESH) {
                        gArenaWork_0527 = (s16)(s32)((f32)gArenaWork_0527 + (speed * BH_VEH_TAB_BOUNCE_GAIN));
                    } else {
                        AlienHarvesters_111(vehicle_words, (f32)((f64)speed * BH_VEH_TAB_SPEED_DAMP_73));
                    }
                }
            }
        }
    }

    if (VehiclePhysics_095(vehicle_words) != 0) {
        return 1;
    }

    if (hit_kind != BH_VEH_TAB_HIT_NONE) {
        if ((gBhState_0004 == BH_VEH_TAB_ERA_COMET) && (veh->type_id == BH_VEH_TAB_TYPE_E)) {
            AlienHarvesters_136(vehicle_words);
            return 1;
        }

        VehiclePhysics_106(vehicle_words);
        veh->yaw_rate_22 = 0;

        switch (hit_kind) {
        case BH_VEH_TAB_HIT_IGNORE:
            break;

        case BH_VEH_TAB_HIT_BOUNCE_REVERSE:
            AlienHarvesters_111(vehicle_words, (f32)(-(veh->speed_fixed >> 4)));
            veh->vel_x = (f32)((f64)veh->vel_x * BH_VEH_TAB_BOUNCE_DAMP_9375);
            veh->vel_y = (f32)((f64)veh->vel_y * BH_VEH_TAB_BOUNCE_DAMP_9375);
            veh->vel_z = (f32)((f64)veh->vel_z * BH_VEH_TAB_BOUNCE_DAMP_9375);
            break;

        case BH_VEH_TAB_HIT_SLIDE:
            AlienHarvesters_111(vehicle_words, (f32)((f64)veh->speed_fixed * BH_VEH_TAB_SLIDE_DAMP_90));
            veh->vel_x = (f32)((f64)veh->vel_x * BH_VEH_TAB_SLIDE_DAMP_90);
            veh->vel_y = (f32)((f64)veh->vel_y * BH_VEH_TAB_SLIDE_DAMP_90);
            veh->vel_z = (f32)((f64)veh->vel_z * BH_VEH_TAB_SLIDE_DAMP_90);
            break;

        default:
            AlienHarvesters_111(vehicle_words, 0.0f);
            if ((veh->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE) == 0U) {
                veh->vel_x = 0.0f;
                veh->vel_y = 0.0f;
                veh->vel_z = 0.0f;
            }
            break;
        }
    }

    VehiclePhysics_111(vehicle_words);
    return 0;
}

void VehiclePhysics_110(void) {
    BhVehTabVehicleType *veh_types = BhVehTab_GetVehicleTypes();
    BhVehTabVehicleSlot *vehicles = BhVehTab_GetVehicles();
    BhVehTabVehicleSlot *player_veh;
    void *player_words_raw;
    s16 *player_words;
    u32 *target_guide_slot = BhVehTab_GetTargetGuideSlot();
    s16 yaw_step;
    s32 i;

    if ((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_HUD_REFRESH) != 0) {
        AlienHarvesters_096();
    }
    if (gArenaWork_0627 != 0) {
        gArenaWork_0627 -= 1;
    }
    if (gBhState_0004 == BH_VEH_TAB_ERA_SIBERIA) {
        BhEra_DispatchOp(5, 0);
    }

    gBhConstFlt_0124 = (f32)((f64)gBhState_0413 / BH_VEH_TAB_MILLI_TO_SEC_SCALE);
    gBhConstFlt_0123 = (f32)((f64)gBhState_0414 / BH_VEH_TAB_MILLI_TO_SEC_SCALE);
    *target_guide_slot = 0U;
    gArenaWork_0657 = 0U;

    player_veh = BhVehTab_AddrToPtr(gBhState_0019);
    player_words_raw = player_veh;
    player_words = player_words_raw;

    if (gArenaWork_0603 != 0) {
        gArenaWork_0603 -= 1;
        if (gArenaWork_0603 == 0) {
            s16 door_x;
            s16 door_y;
            s16 door_z;
            s16 door_yaw;
            s16 half_span;
            f64 span_d;
            s32 probe_x;
            s32 probe_z;
            s32 dx;
            s32 dz;
            u16 opp_angle;

            gArenaWork_0633 = 0;
            gBhConstFlt_0152 = BH_VEH_TAB_WARP_DROP_PITCH;
            gArenaWork_0031 &= ~BH_VEH_TAB_ARENA_FLAG_CLEAR_MOUNT;
            VehiclePhysics_122(gBhState_0475, 0U, &door_x, &door_y, &door_z, &door_yaw);

            half_span = veh_types[player_veh->type_id].dim_36;
            span_d = (f64)half_span;
            opp_angle = (u16)((-BH_VEH_TAB_ANGLE_90 - door_yaw) & BH_VEH_TAB_LOW16_MASK);
            probe_x = (s32)((f64)door_x + (((f64)(f32)coss(opp_angle) / BH_VEH_TAB_TRIG_SCALE) * span_d));
            probe_z = (s32)((f64)door_z + (((f64)(f32)sins(opp_angle) / BH_VEH_TAB_TRIG_SCALE) * span_d));
            door_x = (s16)probe_x;
            door_z = (s16)probe_z;

            dx = (s32)(player_veh->pos_x - door_x);
            dz = (s32)(player_veh->pos_z - probe_z);
            if (dx < 0) {
                dx = -dx;
            }
            if (dz < 0) {
                dz = -dz;
            }
            if ((dz + dx) < (half_span * 2)) {
                u16 fwd_angle = (u16)((BH_VEH_TAB_ANGLE_90 - door_yaw) & BH_VEH_TAB_LOW16_MASK);

                AlienHarvesters_112(
                    player_words,
                    (f32)((((f64)(f32)coss(fwd_angle) / BH_VEH_TAB_TRIG_SCALE) * 2.0 * span_d) + (f64)door_x)
                );
                AlienHarvesters_113(player_words, (f32)door_y);
                AlienHarvesters_114(
                    player_words,
                    (f32)((((f64)(f32)sins(fwd_angle) / BH_VEH_TAB_TRIG_SCALE) * 2.0 * span_d) + (f64)door_z)
                );
            }
        }

        if ((player_veh->type_id == BH_VEH_TAB_TYPE_11) && (gBhState_0004 == BH_VEH_TAB_ERA_SIBERIA)) {
            AlienHarvesters_111(player_words, BH_VEH_TAB_WARP_OUT_SPEED_FAST);
        } else {
            AlienHarvesters_111(player_words, BH_VEH_TAB_WARP_OUT_SPEED_NORM);
        }
        player_veh->vel_x = 0.0f;
        player_veh->vel_z = 0.0f;
    }

    if ((gBhState_0004 == BH_VEH_TAB_ERA_AMERICA) && (player_veh->type_id == BH_VEH_TAB_TYPE_8)) {
        BhEra_DispatchOp(0x17, 0);
    }

    if (((gArenaWork_0009 - BH_VEH_TAB_SUBMERGE_WARN_DEPTH) >=
         (s32)AlienHarvesters_082(player_veh->pos_x, player_veh->pos_z)) &&
        (gArenaWork_0009 >= (s32)player_veh->pos_y)) {
        gArenaWork_0031 |= BH_VEH_TAB_ARENA_FLAG_SUBMERGED;
    } else {
        gArenaWork_0031 &= ~BH_VEH_TAB_ARENA_FLAG_SUBMERGED;
    }

    if (gBhState_0068 != BH_VEH_TAB_GAME_STATE_PAUSED_ALT) {
        u8 active_type = player_veh->type_id;

        if ((active_type == BH_VEH_TAB_TYPE_ON_FOOT) && (gArenaWork_0627 == 0)) {
            if (((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_SUBMERGED) != 0) ||
                (((s32)player_veh->pos_y < gArenaWork_0009) && (gBhState_0004 == BH_VEH_TAB_ERA_5))) {
                (void)VehiclePhysics_086();
            } else if ((gArenaWork_0467 & BH_VEH_TAB_FLAG_467_WATER_ALLOW) == 0) {
                gArenaWork_0639 = 0;
                if (gGameData_0267 != 0U) {
                    if (gGameData_0267 == BH_VEH_TAB_SUBMERGE_WARN_TICK) {
                        DestructiblesAnd_053(
                            player_veh->pos_x,
                            player_veh->pos_z,
                            veh_types[active_type].spread_0C
                        );
                    }
                    (void)HudAnd_044(
                        5,
                        0x28,
                        5U,
                        player_veh->pos_x,
                        player_veh->pos_y,
                        player_veh->pos_z
                    );
                    gGameData_0267 -= 1U;
                }
            } else {
                (void)VehiclePhysics_086();
            }
        } else if ((s32)player_veh->pos_y < (gArenaWork_0009 - BH_VEH_TAB_SUBMERGE_DAMAGE_DEPTH)) {
            if ((veh_types[active_type].flags_4C & BH_VEH_TAB_VTYPE_FLAG_LAND_HULL) != 0U) {
                gArenaWork_0639 = 0;
                gGameData_0267 = 0U;
            } else {
                (void)VehiclePhysics_086();
            }

            if ((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_WATER_BURN) != 0) {
                void *player_s32_raw = player_veh;
                s32 *player_s32 = player_s32_raw;

                WeaponsAnd_052(player_s32, 0x0A);
                WaveAnd_058(
                    player_words,
                    0xFE,
                    player_veh->pos_x,
                    (s16)gArenaWork_0009,
                    player_veh->pos_z,
                    0.5f
                );
                if ((gBhState_0017 & 7U) == 0U) {
                    DestructiblesAnd_028(
                        player_veh->pos_x,
                        (s16)(player_veh->pos_y + 0x32),
                        player_veh->pos_z,
                        0xC8,
                        4,
                        4,
                        0x28U,
                        0xC8U,
                        0xFFU,
                        0xD2U,
                        0xAAU
                    );
                }
            }
        } else if ((veh_types[active_type].flags_4C & BH_VEH_TAB_VTYPE_FLAG_LAND_HULL) != 0U) {
            gArenaWork_0639 = 0;
            gGameData_0267 = 0U;
        }
    }

    if (BhVehTab_TestBitmaskPair(0, 0x32) != 0) {
        VehiclePhysics_104(0, 0, 0);
        World_SetBitmaskPair(0, 0x32);
    }

    switch (gArenaWork_0565) {
    case BH_VEH_TAB_SUBMODE_0:
        VehiclePhysics_071();
        break;
    case BH_VEH_TAB_SUBMODE_2:
        VehiclePhysics_072();
        break;
    case BH_VEH_TAB_SUBMODE_4:
        VehiclePhysics_073();
        break;
    default:
        break;
    }

    if (gArenaWork_0583 != 0U) {
        BhVehTabAddrConv cb_conv = { 0 };

        cb_conv.addr = (uintptr_t)gArenaWork_0583;
        cb_conv.void_fn();
    }

    player_veh = BhVehTab_AddrToPtr(gBhState_0019);
    if (player_veh->fuel_3C > 0) {
        s16 prev_rotor_speed;

        if ((veh_types[player_veh->type_id].flags_4C & BH_VEH_TAB_VTYPE_FLAG_TANK_STEER) != 0U) {
            gArenaWork_0632 = (s16)(gArenaWork_0632 - (gArenaWork_0632 >> 4));
            if ((gBhState_0025 & BH_VEH_TAB_BTN_A) != 0U) {
                gArenaWork_0632 += BH_VEH_TAB_TANK_STEER_STEP;
            }
            if ((gBhState_0025 & BH_VEH_TAB_BTN_B) != 0U) {
                gArenaWork_0632 -= BH_VEH_TAB_TANK_STEER_STEP;
            }
            if (gArenaWork_0632 >= (BH_VEH_TAB_TANK_STEER_CLAMP + 1)) {
                gArenaWork_0632 = BH_VEH_TAB_TANK_STEER_CLAMP;
            }
            if (gArenaWork_0632 < (-BH_VEH_TAB_TANK_STEER_CLAMP)) {
                gArenaWork_0632 = (-BH_VEH_TAB_TANK_STEER_CLAMP);
            }
        }

        prev_rotor_speed = gArenaWork_0591;
        gArenaWork_0591 = (s16)(prev_rotor_speed - BH_VEH_TAB_ROTOR_STEP_DEC);
        gArenaWork_0590 = (s16)(gArenaWork_0590 + prev_rotor_speed);
        if ((gArenaWork_0591 > 0) && (gArenaWork_0532 != 0U) && (gBhState_0039 != BH_VEH_TAB_GAME_STATE_ACTIVE)) {
            Audio_Routine_054(BhVehTab_AddrToPtr(gArenaWork_0532), 1, gArenaWork_0591);
            yaw_step = gArenaWork_0632;
        } else {
            gArenaWork_0591 = 0;
            yaw_step = gArenaWork_0632;
        }
    } else {
        yaw_step = gArenaWork_0632;
        if (yaw_step != 0) {
            s32 damped = (s32)((f64)(f32)yaw_step * BH_VEH_TAB_YAW_RATE_DAMP_95);

            yaw_step = (s16)damped;
            gArenaWork_0632 = yaw_step;
        }
        gArenaWork_0591 = yaw_step;
    }

    gArenaWork_0631 = (s16)(gArenaWork_0631 + yaw_step);
    if (((gBhState_0004 * 100) + (s32)player_veh->type_id) == BH_VEH_TAB_COMET_SUBTYPE_KEY) {
        gArenaWork_0571 = (s16)(gArenaWork_0571 + (player_veh->speed_fixed * 0x1CD));
    }

    gArenaWork_0574 = (s16)(gArenaWork_0574 + gArenaWork_0573);
    gArenaWork_0576 = (f32)((f64)gArenaWork_0576 * BH_VEH_TAB_TILT_DAMP_69);
    gArenaWork_0575 = (f32)((f64)gArenaWork_0575 * BH_VEH_TAB_TILT_DAMP_69);

    if (gArenaWork_0526 > 0) {
        gArenaWork_0527 = (s16)(gArenaWork_0527 - BH_VEH_TAB_BOUNCE_GRAVITY);
    }
    gArenaWork_0526 = (s16)(gArenaWork_0526 + gArenaWork_0527);
    if (gArenaWork_0526 < 0) {
        gArenaWork_0526 = 0;
        gArenaWork_0527 = (s16)(s32)((f64)(-gArenaWork_0527) * BH_VEH_TAB_BOUNCE_RESTITUTION);
    }
    if (gArenaWork_0526 >= (BH_VEH_TAB_BOUNCE_HEIGHT_MAX + 1)) {
        gArenaWork_0526 = BH_VEH_TAB_BOUNCE_HEIGHT_MAX;
        gArenaWork_0527 = (s16)(s32)((f64)(-gArenaWork_0527) * BH_VEH_TAB_BOUNCE_RESTITUTION);
    }

    if (gArenaWork_0538 != 0U) {
        gArenaWork_0538 -= 1U;
    }
    if (gArenaWork_0573 != 0) {
        gArenaWork_0573 = (s16)(gArenaWork_0573 - BH_VEH_TAB_SPIN_DECEL_STEP);
    }
    if (gArenaWork_0581 != 0) {
        gArenaWork_0581 -= 1;
    }
    if (gArenaWork_0623 != 0) {
        gArenaWork_0623 -= 1;
        if (gArenaWork_0623 == 0) {
            gArenaWork_0633 = 0;
        }
    }

    if (gArenaWork_0640 != 0) {
        gArenaWork_0640 -= 1;
        if (gArenaWork_0640 == 0) {
            BhVehTabVehicleSlot *explode_slot = BhVehTab_AddrToPtr(gArenaWork_0530);
            void *explode_raw = explode_slot;
            s16 *explode_words = explode_raw;

            if (explode_slot == player_veh) {
                BhVehTab_UnmountPlayer(BhVehTab_AddrToPtr(gBhState_0214), 1);
            }
            DestructiblesAnd_054(explode_slot->pos_x, explode_slot->pos_y, explode_slot->pos_z, 0x18);
            WaveAnd_046(explode_slot->pos_x, explode_slot->pos_y, explode_slot->pos_z, 3.0f);
            AlienHarvesters_139(explode_words, 0);
        }
    }

    if ((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_CAMERA_LINK) != 0) {
        void *cam_target_raw = BhVehTab_AddrToPtr(gArenaWork_0540);
        s16 *cam_target_words = cam_target_raw;

        VehiclePhysics_039(player_words, cam_target_words);
    }
    if (((u32)gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_TOP_BIT) != 0U) {
        (void)VehiclePhysics_036();
    }

    if (gArenaWork_0543 != 0) {
        void *indices_raw = &gArenaWork_0535;
        const u8 *active_indices = indices_raw;
        void *audio_raw = &gGameData_0352;
        const BhVehTabWeaponAudioEntry *weapon_audio = audio_raw;
        void *speeds_raw = &gBhConstFlt_0118;
        f32 *slot_speeds = speeds_raw;
        void *guide_pos_raw = &gArenaWork_0584;
        const BhVehTabVec3s *guide_pos = guide_pos_raw;

        for (i = (s32)gArenaWork_0543 - 1; i >= 0; i--) {
            u8 slot_idx = active_indices[i];
            BhVehTabVehicleSlot *slot = &vehicles[slot_idx];
            void *slot_raw = slot;
            s16 *slot_words = slot_raw;
            BhVehTabVehicleType *vtype = &veh_types[slot->type_id];
            void *vtype_raw = vtype;
            s16 *vtype_words = vtype_raw;

            if ((slot->flags_20 & BH_VEH_TAB_FLAG_ACTIVE) == 0U) {
                continue;
            }
            if ((slot->flags_20 & BH_VEH_TAB_FLAG_IN_WORLD) == 0U) {
                continue;
            }

            gArenaWork_0559 = BhVehTab_WriteF32Bits(slot->world_x);
            gArenaWork_0560 = slot->world_z;
            gBhConstFlt_0122 = slot->world_y;
            gArenaWork_0561 = slot->yaw;
            gArenaWork_0562 = slot->pitch_0A;
            gArenaWork_0563 = slot->roll_08;

            player_veh = BhVehTab_AddrToPtr(gBhState_0019);
            if ((slot == player_veh) && ((gBhState_0068 == BH_VEH_TAB_GAME_STATE_3) || (gArenaWork_0147 == 0))) {
                (void)VehiclePhysics_109(slot_words);
                continue;
            }

            if (slot->cooldown_1E != 0) {
                s16 prev_cd = slot->cooldown_1E;

                slot->cooldown_1E = (s16)(prev_cd - 1);
                if (prev_cd == (s16)weapon_audio[gArenaWork_0592].trigger_tick_09) {
                    Audio_Routine_063(weapon_audio[gArenaWork_0592].sfx_id_00);
                }
            }

            if ((gBhState_0004 == BH_VEH_TAB_ERA_AMERICA) &&
                (slot->type_id == BH_VEH_TAB_TYPE_C) &&
                (gArenaWork_0009 >= (s32)slot->pos_y)) {
                void *slot_s32_raw = slot;
                s32 *slot_s32 = slot_s32_raw;

                WeaponsAnd_052(slot_s32, 0x7FFF);
            }

            if ((gBhState_0068 != BH_VEH_TAB_GAME_STATE_ACTIVE) &&
                ((gBhState_0004 != BH_VEH_TAB_ERA_COMET) || (slot->type_id != BH_VEH_TAB_TYPE_F))) {
                if (slot->type_id == BH_VEH_TAB_TYPE_ON_FOOT) {
                    if (((gArenaWork_0467 & BH_VEH_TAB_FLAG_467_WATER_ALLOW) != 0) &&
                        ((gBhState_0017 % 60U) < 0x1EU) &&
                        ((s32)slot->pos_y < (gArenaWork_0009 - BH_VEH_TAB_SUBMERGE_SPLASH_STEP))) {
                        HudAnd_125(slot->pos_x, (s16)(slot->pos_y + BH_VEH_TAB_SUBMERGE_SPLASH_STEP), slot->pos_z);
                        HudAnd_125(slot->pos_x, (s16)(slot->pos_y + BH_VEH_TAB_SUBMERGE_SPLASH_STEP), slot->pos_z);
                    }
                } else if (((s32)slot->pos_y < (gArenaWork_0009 - BH_VEH_TAB_SUBMERGE_SPLASH_STEP)) &&
                           ((gBhState_0017 % 60U) < 0x1EU)) {
                    HudAnd_125(slot->pos_x, (s16)(slot->pos_y + BH_VEH_TAB_SUBMERGE_SPLASH_STEP), slot->pos_z);
                    HudAnd_125(slot->pos_x, (s16)(slot->pos_y + BH_VEH_TAB_SUBMERGE_SPLASH_STEP), slot->pos_z);
                }
            }

            if (vtype->weapon_primary_1C == BH_VEH_TAB_WEAPON_NONE) {
                slot->fuel_3C = 0;
            }
            gArenaWork_0595 = 0;

            if ((slot->type_id == BH_VEH_TAB_TYPE_5) && (gBhState_0004 == BH_VEH_TAB_ERA_JAVA)) {
                VehiclePhysics_066(slot_words, vtype_words);
                gArenaWork_0561 = slot->yaw;
                gArenaWork_0562 = slot->pitch_0A;
                gArenaWork_0563 = slot->roll_08;
            } else if ((slot->type_id == BH_VEH_TAB_TYPE_11) && (gBhState_0004 == BH_VEH_TAB_ERA_AMERICA)) {
                VehiclePhysics_067(slot_words, vtype_words);
                gArenaWork_0561 = slot->yaw;
                gArenaWork_0562 = slot->pitch_0A;
                gArenaWork_0563 = slot->roll_08;
            } else {
                s32 in_active_band = 0;

                if (((slot->flags_20 & BH_VEH_TAB_FLAG_AI_CONTROL) != 0U) &&
                    ((gBhState_0004 != BH_VEH_TAB_ERA_SIBERIA) || (slot->type_id != BH_VEH_TAB_TYPE_D))) {
                    VehiclePhysics_045(slot_words);
                    in_active_band = 1;
                } else {
                    s16 px = player_veh->pos_x;
                    s16 pz = player_veh->pos_z;

                    if (((slot->pos_x >= (px - BH_VEH_TAB_ACTIVE_CULL_DIST)) &&
                         (slot->pos_x <= (px + BH_VEH_TAB_ACTIVE_CULL_DIST)) &&
                         (slot->pos_z >= (pz - BH_VEH_TAB_ACTIVE_CULL_DIST)) &&
                         (slot->pos_z <= (pz + BH_VEH_TAB_ACTIVE_CULL_DIST))) ||
                        ((gBhState_0017 & 3U) == ((u32)i & 3U)) ||
                        ((gBhState_0004 == BH_VEH_TAB_ERA_SIBERIA) && (slot->type_id == BH_VEH_TAB_TYPE_D)) ||
                        ((gBhState_0004 == BH_VEH_TAB_ERA_COMET) &&
                         ((slot->type_id == BH_VEH_TAB_TYPE_11) || (slot->type_id == BH_VEH_TAB_TYPE_12)))) {
                        in_active_band = 1;
                    }
                }

                if (in_active_band == 0) {
                    continue;
                }

                if ((slot == player_veh) && (slot->type_id != BH_VEH_TAB_TYPE_ON_FOOT)) {
                    Audio_Routine_054(slot, gArenaWork_0633, gArenaWork_0632);
                }

                if ((slot->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE) == 0U) {
                    s16 new_pitch = VehiclePhysics_102(slot_words);
                    s16 old_sin = sins(slot->move_pitch_10);
                    s16 new_sin = sins((u16)new_pitch);
                    f64 fixed_spd = (f64)slot->speed_fixed;
                    f64 vert_delta =
                        ((((f64)(f32)old_sin / BH_VEH_TAB_TRIG_SCALE) * fixed_spd) + (f64)slot->vel_y) -
                        (((f64)(f32)new_sin / BH_VEH_TAB_TRIG_SCALE) * fixed_spd);

                    slot->move_pitch_10 = (u16)new_pitch;
                    if ((s32)vert_delta < BH_VEH_TAB_LAND_IMPULSE_LIMIT) {
                        slot->flags_20 = (u16)(slot->flags_20 | BH_VEH_TAB_FLAG_AIRBORNE);
                        slot->roll_vel_26 = BhVehTab_ClampAngVel(slot->roll_vel_26);
                        slot->yaw_rate_22 = BhVehTab_ClampAngVel(slot->yaw_rate_22);
                        slot->pitch_vel_24 = BhVehTab_ClampAngVel(slot->pitch_vel_24);
                    }
                }

                if ((slot == player_veh) && (gArenaWork_0565 == BH_VEH_TAB_STATE_6)) {
                    u8 slot_type = slot->type_id;

                    if ((vtype->flags_4C & BH_VEH_TAB_VTYPE_FLAG_AIRCRAFT) != 0U) {
                        if (((gBhState_0004 == BH_VEH_TAB_ERA_COMET) && (slot_type == BH_VEH_TAB_TYPE_5)) ||
                            ((gBhState_0004 == BH_VEH_TAB_ERA_COMET) && (slot_type == 9U)) ||
                            ((gBhState_0004 == BH_VEH_TAB_ERA_SIBERIA) && (slot_type == BH_VEH_TAB_TYPE_8)) ||
                            ((gBhState_0004 == BH_VEH_TAB_ERA_SIBERIA) && (slot_type == 7U)) ||
                            ((gBhState_0004 == BH_VEH_TAB_ERA_JAVA) && (slot_type == 6U))) {
                            VehiclePhysics_055(slot_words);
                        } else {
                            VehiclePhysics_056(slot_words);
                        }

                        gArenaWork_0568 -= 1;
                        if (gArenaWork_0568 == 0) {
                            s32 box_span = (s32)((s16)vtype->spread_0C / 2);
                            u16 rand_x = (u16)Core_Routine_037();
                            u16 rand_y = (u16)Core_Routine_037();
                            s32 half_box = box_span >> 1;

                            DestructiblesAnd_054(
                                (s16)((((s32)rand_x % box_span) + slot->pos_x) - half_box),
                                (s16)((((s32)rand_y % box_span) + slot->pos_y) - half_box),
                                (s16)(((Core_Routine_037() % box_span) + slot->pos_z) - half_box),
                                0x16
                            );
                            gArenaWork_0568 = Core_Routine_037() & 0x0B;
                        }
                    } else {
                        VehiclePhysics_054(slot_words);
                    }

                    if (AlienHarvesters_088(slot->pos_x, slot->pos_z) >= slot->pos_y) {
                        VehiclePhysics_107(slot_words);
                    }
                    continue;
                }

                {
                    s32 airborne_bit = (s32)(slot->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE);

                    if (gArenaWork_0009 >= (s32)slot->pos_y) {
                        if (airborne_bit != 0) {
                            if (slot->type_id == BH_VEH_TAB_TYPE_ON_FOOT) {
                                VehiclePhysics_057(slot_words, vtype_words);
                            } else if (((vtype->flags_4C & BH_VEH_TAB_VTYPE_FLAG_LAND_HULL) != 0U) &&
                                       (vtype->mode_table_idx_55 != 0U)) {
                                VehiclePhysics_053(slot_words, vtype_words);
                            } else {
                                VehiclePhysics_058(slot_words, vtype_words);
                            }
                        } else if ((vtype->flags_4C & BH_VEH_TAB_VTYPE_FLAG_LAND_HULL) != 0U) {
                            VehiclePhysics_065(slot_words, vtype_words);
                        } else if ((gArenaWork_0009 - (s32)slot->pos_y) < ((s32)vtype->height_38 >> 1)) {
                            VehiclePhysics_065(slot_words, vtype_words);
                        } else {
                            VehiclePhysics_068(slot_words, vtype_words);
                        }
                    } else if (airborne_bit != 0) {
                        if (((vtype->flags_4C & BH_VEH_TAB_VTYPE_FLAG_AIRCRAFT) != 0U) &&
                            (slot == player_veh) &&
                            (slot->fuel_3C != 0)) {
                            VehiclePhysics_053(slot_words, vtype_words);
                        } else {
                            VehiclePhysics_054(slot_words);
                        }
                    } else if ((vtype->flags_4C & 0x20U) != 0U) {
                        VehiclePhysics_065(slot_words, vtype_words);
                    } else {
                        VehiclePhysics_068(slot_words, vtype_words);
                    }
                }
            }

            if ((slot == player_veh) && (slot->type_id == BH_VEH_TAB_TYPE_ON_FOOT)) {
                if (((slot->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE) == 0U) ||
                    (gArenaWork_0009 >= (s32)slot->pos_y)) {
                    gArenaWork_0031 &= ~BH_VEH_TAB_ARENA_FLAG_LOCK_ON_FOOT;
                }
                if ((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_LOCK_ON_FOOT) == 0) {
                    AlienHarvesters_007(slot_words);
                }
            }

            if ((gArenaWork_0009 == (s32)slot->pos_y) ||
                (((vtype->flags_4C & BH_VEH_TAB_VTYPE_FLAG_NO_WATER_DMG) != 0U) &&
                 ((s32)slot->pos_y < (gArenaWork_0009 + BH_VEH_TAB_WATER_BURN_MARGIN)))) {
                DestructiblesAnd_057(slot_words);
            }

            VehiclePhysics_050(slot_words);
            VehiclePhysics_062(slot_words);
            VehiclePhysics_108(slot_words);

            player_veh = BhVehTab_AddrToPtr(gBhState_0019);
            if ((slot == player_veh) && ((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_TARGET_GUIDE) != 0)) {
                if (gBhState_0019 != *target_guide_slot) {
                    VehiclePhysics_074(BhVehTab_AddrToPtr(gBhState_0019));
                }
                if (VehiclePhysics_076(guide_pos->x, guide_pos->z) == 0) {
                    gArenaWork_0031 &= ~BH_VEH_TAB_ARENA_FLAG_TARGET_GUIDE;
                }
            }

            if (VehiclePhysics_109(slot_words) == 0) {
                if ((gBhState_0004 == BH_VEH_TAB_ERA_JAVA) && (slot->type_id == BH_VEH_TAB_TYPE_1)) {
                    AlienHarvesters_112(slot_words, BhVehTab_ReadF32Bits(gArenaWork_0559));
                    AlienHarvesters_114(slot_words, gArenaWork_0560);
                    slot->yaw_rate_22 = 0;
                    slot->yaw = gArenaWork_0561;
                }

                if (((slot->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE) == 0U) &&
                    ((slot->flags_20 & BH_VEH_TAB_FLAG_ACTIVE_MOTION) != 0U) &&
                    (slot->speed_fixed == 0) &&
                    (slot->roll_vel_26 == 0) &&
                    (slot->pitch_vel_24 == 0) &&
                    (slot->yaw_rate_22 == 0) &&
                    (slot->vel_x == 0.0f) &&
                    (slot->vel_y == 0.0f) &&
                    (slot->vel_z == 0.0f)) {
                    slot->flags_20 = (u16)(slot->flags_20 & ~BH_VEH_TAB_FLAG_ACTIVE_MOTION);
                }

                slot_speeds[slot_idx] = slot->forward_speed;

                player_veh = BhVehTab_AddrToPtr(gBhState_0019);
                if ((slot == player_veh) &&
                    ((vtype->flags_4C & BH_VEH_TAB_VTYPE_FLAG_AIRCRAFT) != 0U) &&
                    ((vtype->flags_4C & BH_VEH_TAB_VTYPE_FLAG_NO_WATER_DMG) == 0U) &&
                    ((slot->flags_20 & BH_VEH_TAB_FLAG_AIRBORNE) != 0U)) {
                    if (((s32)BhVehTab_ReadF32Bits(gArenaWork_0559) == (s32)slot->pos_x) &&
                        ((s32)gBhConstFlt_0122 == (s32)slot->pos_y) &&
                        ((s32)gArenaWork_0560 == (s32)slot->pos_z)) {
                        osSyncPrintf("Max static count %d\n", (s32)gArenaWork_0629);
                        gArenaWork_0629 += 1;
                        if (gArenaWork_0629 >= BH_VEH_TAB_STATIC_MAX_COUNT) {
                            gArenaWork_0629 = 0;
                            WeaponsAnd_051(slot_words);
                        }
                    } else {
                        gArenaWork_0629 = 0;
                    }
                }
            }
        }
    }

    if (gBhState_0004 == BH_VEH_TAB_ERA_COMET) {
        (void)VehiclePhysics_116();
    }
    if ((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_HUD_REFRESH) != 0) {
        AlienHarvesters_096();
    }

    {
        void *player_state_raw = BhVehTab_AddrToPtr(gBhState_0214);
        const BhVehTabPlayerState *player_state = player_state_raw;
        const BhVehTabVehicleSlot *tracked_veh = BhVehTab_AddrToPtr(player_state->vehicle_ptr);
        void *trail_raw = &gArenaWork_0556;
        BhVehTabVec3s *trail = trail_raw;
        BhVehTabVec3s *entry = &trail[gArenaWork_0555];

        entry->x = tracked_veh->pos_x;
        entry->y = tracked_veh->pos_y;
        gArenaWork_0555 = (s16)((gArenaWork_0555 + 1) % BH_VEH_TAB_TRAIL_RING_LEN);
        entry->z = tracked_veh->pos_z;
    }
}

s32 VehiclePhysics_111(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    const BhVehTabVehicleSlot *veh = veh_raw;
    void *table_raw = &gArenaWork_0654;
    BhVehTabCornerHeights *probe_table = table_raw;
    s16 entry_idx = AlienHarvesters_098(vehicle_words);
    BhVehTabCornerHeights *entry = &probe_table[entry_idx];
    s32 i;

    for (i = BH_VEH_TAB_PROBE_CORNERS - 1; i >= 0; i--) {
        entry->heights[i] = BhVehTab_SampleCornerHeight(veh, i);
    }
    return 0;
}

s32 VehiclePhysics_112(s16 *vehicle_words, s32 corner_idx) {
    void *veh_raw = vehicle_words;
    const BhVehTabVehicleSlot *veh = veh_raw;
    void *table_raw = &gArenaWork_0654;
    const BhVehTabCornerHeights *probe_table = table_raw;
    s32 height = BhVehTab_SampleCornerHeight(veh, corner_idx);
    s16 entry_idx = AlienHarvesters_098(vehicle_words);

    return height - probe_table[entry_idx].heights[corner_idx];
}

s32 VehiclePhysics_113(s16 *vehicle_words, s32 corner_idx) {
    void *veh_raw = vehicle_words;
    const BhVehTabVehicleSlot *veh = veh_raw;
    void *table_raw = &gArenaWork_0654;
    const BhVehTabCornerHeights *probe_table = table_raw;
    s32 height = BhVehTab_SampleCornerHeight(veh, corner_idx);
    s16 entry_idx = AlienHarvesters_098(vehicle_words);

    return (probe_table[entry_idx].heights[corner_idx] < height) ? 1 : 0;
}

void VehiclePhysics_114(s16 pos_x, s16 pos_z) {
    BhVehTabVehicleSlot *turret = BhVehTab_AddrToPtr(gGameData_0007);
    void *turret_raw = turret;
    s16 *turret_words = turret_raw;
    const BhVehTabVehicleSlot *player_veh = BhVehTab_AddrToPtr(gBhState_0019);

    gArenaWork_0609 = 0U;
    gArenaWork_0610 = 0;
    gArenaWork_0611 = 0;
    turret->type_id = BH_VEH_TAB_TYPE_13;
    AlienHarvesters_099(turret_words);
    turret->flags_20 = (u16)(turret->flags_20 | BH_VEH_TAB_FLAG_TURRET_INIT);
    turret->move_yaw_0E = turret->yaw;
    turret->pitch_0A = Render_Routine_040(
        BH_VEH_TAB_TURRET_OSC_AMP,
        (s16)(player_veh->pitch_0A >> 1),
        (s32)(((u32)gArenaWork_0609 << BH_VEH_TAB_TURRET_OSC_SHIFT) & BH_VEH_TAB_LOW16_MASK)
    );
    AlienHarvesters_112(turret_words, (f32)pos_x);
    AlienHarvesters_114(turret_words, (f32)pos_z);
    AlienHarvesters_113(turret_words, (f32)(PlayerControl_012(pos_x, pos_z) >> BH_VEH_TAB_TILE_SHIFT));
    gArenaWork_0031 |= BH_VEH_TAB_ARENA_FLAG_TURRET_READY;
    AlienHarvesters_096();
    gArenaWork_0574 = 0;
    gArenaWork_0573 = 0;
}

void VehiclePhysics_115(void) {
    const BhVehTabVehicleSlot *player_veh = BhVehTab_AddrToPtr(gBhState_0019);

    if ((gBhState_0004 == BH_VEH_TAB_ERA_AMERICA) &&
        ((gArenaWork_0031 & BH_VEH_TAB_ARENA_FLAG_WAVE_SPAWNED) == 0) &&
        (player_veh->type_id == BH_VEH_TAB_TYPE_3)) {
        void *squad_raw = &gBhState_0460;
        BhVehTabVehicleSlot *squad = squad_raw;
        s8 *squad_flags = &gArenaWork_0523;
        s32 i;

        gArenaWork_0031 |= BH_VEH_TAB_ARENA_FLAG_WAVE_SPAWNED;
        BhEra_DispatchOp(7, 0);
        Core_Routine_036(BH_VEH_TAB_SPAWN_SEED);

        for (i = 0; i < BH_VEH_TAB_SQUAD_COUNT; i++) {
            BhVehTabVehicleSlot *slot = &squad[i];
            void *slot_raw = slot;
            s16 *slot_words = slot_raw;
            s16 rand_yaw;

            slot->type_id = BH_VEH_TAB_TYPE_11;
            AlienHarvesters_099(slot_words);

            do {
                AlienHarvesters_112(
                    slot_words,
                    (f32)(((Core_Routine_037() % BH_VEH_TAB_SPAWN_X_MOD) + BH_VEH_TAB_SPAWN_X_BASE) << BH_VEH_TAB_TILE_SHIFT)
                );
                AlienHarvesters_114(
                    slot_words,
                    (f32)(((Core_Routine_037() % BH_VEH_TAB_SPAWN_Z_MOD) + BH_VEH_TAB_SPAWN_Z_BASE) << BH_VEH_TAB_TILE_SHIFT)
                );
                AlienHarvesters_113(
                    slot_words,
                    (f32)(AlienHarvesters_082(slot->pos_x, slot->pos_z) + BH_VEH_TAB_SPAWN_Y_OFFSET)
                );
            } while ((slot->pos_x >= BH_VEH_TAB_SPAWN_EXCL_MIN_X) &&
                     (slot->pos_x < BH_VEH_TAB_SPAWN_EXCL_MAX_X) &&
                     (slot->pos_z >= BH_VEH_TAB_SPAWN_EXCL_MIN_Z) &&
                     (slot->pos_z < BH_VEH_TAB_SPAWN_EXCL_MAX_Z));

            rand_yaw = (s16)Core_Routine_037();
            slot->move_yaw_0E = rand_yaw;
            slot->yaw = rand_yaw;
            slot->nav_flags_46 = (u8)(slot->nav_flags_46 | 0x3FU);
            squad_flags[i] = 2;
            slot->flags_20 = (u16)((slot->flags_20 | BH_VEH_TAB_FLAG_SPAWN_INIT) & ~BH_VEH_TAB_FLAG_ACTIVE_MOTION);
        }
    }
    AlienHarvesters_096();
}

s32 VehiclePhysics_116(void) {
    BhVehTabVehicleSlot *vehicles = BhVehTab_GetVehicles();
    BhVehTabVehicleSlot *anchor_x = NULL;
    BhVehTabVehicleSlot *anchor_z = NULL;
    s32 follower_idx = 0;
    s32 i;

    for (i = 0; i < BH_VEH_TAB_SLOT_POOL_COUNT; i++) {
        BhVehTabVehicleSlot *slot = &vehicles[i];

        if (slot->type_id == BH_VEH_TAB_TYPE_11) {
            if (((slot->yaw + (BH_VEH_TAB_ANGLE_90 / 2)) & BH_VEH_TAB_ANGLE_90) != 0) {
                BhVehTab_AlignFormationSlot(slot, (s16)(-BH_VEH_TAB_ANGLE_90), 1);
                anchor_x = slot;
            } else {
                BhVehTab_AlignFormationSlot(slot, (s16)(-BH_VEH_TAB_ANGLE_180), 0);
                anchor_z = slot;
            }
        }
    }

    for (i = 0; i < BH_VEH_TAB_SLOT_POOL_COUNT; i++) {
        BhVehTabVehicleSlot *slot = &vehicles[i];

        if (slot->type_id == BH_VEH_TAB_TYPE_12) {
            void *slot_raw = slot;
            s16 *slot_words = slot_raw;
            f32 step_dist = (f32)((follower_idx >> 1) * BH_VEH_TAB_FORMATION_STEP_DIST);

            if ((follower_idx & 1) != 0) {
                if ((anchor_z != NULL) && ((anchor_z->flags_20 & BH_VEH_TAB_FLAG_ACTIVE) != 0U)) {
                    AlienHarvesters_112(slot_words, anchor_z->world_x + BH_VEH_TAB_FORMATION_LEAD_DIST + step_dist);
                    AlienHarvesters_114(slot_words, anchor_z->world_z);
                    slot->yaw = (s16)(-BH_VEH_TAB_ANGLE_180);
                    slot->move_yaw_0E = slot->yaw;
                }
            } else if ((anchor_x != NULL) && ((anchor_x->flags_20 & BH_VEH_TAB_FLAG_ACTIVE) != 0U)) {
                AlienHarvesters_112(slot_words, anchor_x->world_x);
                AlienHarvesters_114(slot_words, anchor_x->world_z + BH_VEH_TAB_FORMATION_LEAD_DIST + step_dist);
                slot->yaw = (s16)(-BH_VEH_TAB_ANGLE_90);
                slot->move_yaw_0E = slot->yaw;
            }
            slot->flags_20 = (u16)(slot->flags_20 | BH_VEH_TAB_FLAG_ACTIVE_MOTION);
            AlienHarvesters_111(slot_words, 0.0f);
            follower_idx += 1;
        }
    }

    return 0;
}

s16 VehiclePhysics_117(s16 pos_x, s16 pos_z, s16 *out_pos_end, s16 *out_neg_end) {
    const BhVehTabBuildingSlot *buildings = BhVehTab_GetBuildings();
    s16 start_tile_x = (s16)(pos_x >> BH_VEH_TAB_TILE_SHIFT);
    s16 start_tile_z = (s16)(pos_z >> BH_VEH_TAB_TILE_SHIFT);
    s16 start_idx = VehiclePhysics_174((s8)start_tile_x, (s8)start_tile_z);
    const BhVehTabBuildingSlot *start_bld;
    s32 step_x;
    s32 step_z;
    s16 tile_x;
    s16 tile_z;

    if (start_idx == BH_VEH_TAB_BLD_INVALID) {
        *out_pos_end = BH_VEH_TAB_BLD_INVALID;
        *out_neg_end = BH_VEH_TAB_BLD_INVALID;
        return BH_VEH_TAB_BLD_INVALID;
    }

    start_bld = &buildings[start_idx];
    if ((start_bld->type_id != BH_VEH_TAB_BLD_BRIDGE_SPAN) &&
        (start_bld->type_id != gArenaWork_0685)) {
        *out_pos_end = BH_VEH_TAB_BLD_INVALID;
        *out_neg_end = BH_VEH_TAB_BLD_INVALID;
        return BH_VEH_TAB_BLD_INVALID;
    }

    step_x = 1;
    step_z = 0;
    if ((start_bld->flags_08 & 1U) != 0U) {
        step_x = 0;
        step_z = 1;
    }

    *out_pos_end = 0;
    *out_neg_end = 0;

    tile_x = start_tile_x;
    tile_z = start_tile_z;
    while (*out_pos_end == 0) {
        s16 probe_idx;
        u8 probe_type;

        tile_x = (s16)(tile_x + step_x);
        tile_z = (s16)(tile_z + step_z);
        probe_idx = VehiclePhysics_174((s8)tile_x, (s8)tile_z);
        probe_type = buildings[probe_idx].type_id;
        if (probe_type != BH_VEH_TAB_BLD_BRIDGE_SPAN) {
            *out_pos_end = (probe_type == gArenaWork_0685) ? probe_idx : start_idx;
        }
    }

    tile_x = start_tile_x;
    tile_z = start_tile_z;
    while (*out_neg_end == 0) {
        s16 probe_idx;
        u8 probe_type;

        tile_x = (s16)(tile_x - step_x);
        tile_z = (s16)(tile_z - step_z);
        probe_idx = VehiclePhysics_174((s8)tile_x, (s8)tile_z);
        probe_type = buildings[probe_idx].type_id;
        if (probe_type != BH_VEH_TAB_BLD_BRIDGE_SPAN) {
            *out_neg_end = (probe_type == gArenaWork_0685) ? probe_idx : start_idx;
        }
    }

    return start_idx;
}

s16 VehiclePhysics_118(s16 angle, s16 height_a, s16 height_b) {
    f32 rad = (f32)(((f64)(f32)angle * BH_VEH_TAB_PI) / BH_VEH_TAB_TRIG_SCALE);
    f32 cot = cosf(rad) / sinf(rad);
    s16 offset;

    if (height_b >= 0) {
        offset = (s16)(s32)(-cot * (f32)(height_a - height_b));
    } else {
        offset = (s16)(s32)(
            (f64)((f32)(height_a - height_b) * cot) -
            (2.0 * (f64)(cot * (f32)height_a))
        );
    }
    return (s16)(offset - (offset >> 2));
}

s8 VehiclePhysics_119(void *building_ptr, s16 step_x, s16 step_z) {
    BhVehTabBuildingSlot *start_bld = building_ptr;
    BhVehTabBuildingSlot *buildings = BhVehTab_GetBuildings();
    void *btypes_raw = &gArenaWork_0019;
    const BhVehTabBuildingTypeInfo *btypes = btypes_raw;
    s16 tile_x = (s16)(start_bld->pos_x >> BH_VEH_TAB_TILE_SHIFT);
    s16 tile_z = (s16)(start_bld->pos_z >> BH_VEH_TAB_TILE_SHIFT);
    BhVehTabBuildingSlot *prev_bld = NULL;
    BhVehTabBuildingSlot *hit_bld = NULL;
    u8 last_bld_byte = 0U;
    s8 step_count = (-1);
    s16 max_y;
    s8 bld_hp;
    s8 result;

    for (;;) {
        s16 probe_idx;
        BhVehTabBuildingSlot *probe_bld;

        tile_x = (s16)(tile_x + step_x);
        tile_z = (s16)(tile_z + step_z);
        probe_idx = VehiclePhysics_174((s8)tile_x, (s8)tile_z);
        step_count += 1;
        if (probe_idx == BH_VEH_TAB_BLD_INVALID) {
            continue;
        }
        probe_bld = &buildings[probe_idx];
        if (probe_bld->type_id == gArenaWork_0685) {
            hit_bld = probe_bld;
            break;
        }
        last_bld_byte = (u8)probe_idx;
        prev_bld = probe_bld;
    }

    max_y = (hit_bld->pos_y < start_bld->pos_y) ? start_bld->pos_y : hit_bld->pos_y;
    prev_bld->pos_y = max_y;
    hit_bld->pos_y = max_y;
    start_bld->pos_y = max_y;

    bld_hp = btypes[gArenaWork_0685].max_health;
    prev_bld->health_0F = bld_hp;
    hit_bld->health_0F = bld_hp;
    start_bld->health_0F = bld_hp;

    start_bld->span_steps_0D = step_count;
    hit_bld->span_steps_0D = step_count;
    prev_bld->type_id = BH_VEH_TAB_BLD_BRIDGE_SPAN;
    prev_bld->flags_08 = (prev_bld->flags_08 & ~3U) | (start_bld->flags_08 & 3U);

    result = step_count;
    if (step_count != 0) {
        s32 rem = step_count - 1;

        tile_x = (s16)(start_bld->pos_x >> BH_VEH_TAB_TILE_SHIFT);
        tile_z = (s16)(start_bld->pos_z >> BH_VEH_TAB_TILE_SHIFT);
        do {
            tile_x = (s16)(tile_x + step_x);
            tile_z = (s16)(tile_z + step_z);
            VehiclePhysics_170((u8)tile_x, (u8)tile_z, last_bld_byte);
            result = (s8)rem;
        } while (rem-- != 0);
    }

    return result;
}

void *VehiclePhysics_120(s16 bld_idx, s16 match_index) {
    const BhVehTabBuildingSlot *buildings = BhVehTab_GetBuildings();
    s32 target_type = (s32)buildings[bld_idx].type_id;
    void *refs_raw = &gBhState_0473;
    BhVehTabBuildingRef *ref = refs_raw;
    s32 i;

    for (i = 0; i < BH_VEH_TAB_BLD_REF_COUNT; i++, ref--) {
        if ((ref->active_13 != 0U) && (ref->building_type_0C == target_type)) {
            if (match_index == 0) {
                return ref;
            }
            match_index -= 1;
        }
    }
    return NULL;
}
