/* Vehicle mounting, spawning, destruction, unmounting/respawn placement, and HUD icon rendering for Body Harvest. */
#include "game_api.h"
#include "ai/alien_harvesters_control.h"

STATIC_ASSERT(sizeof(BhHarvCtrlVehicleSlot) == 0x5C, "BhHarvCtrlVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhHarvCtrlVehicleType) == 0x70, "BhHarvCtrlVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhHarvCtrlPlayerControl) == 0x44, "BhHarvCtrlPlayerControl must be 0x44 bytes");
STATIC_ASSERT(sizeof(BhHarvCtrlPlayerStats) == 0x44, "BhHarvCtrlPlayerStats must be 0x44 bytes");
STATIC_ASSERT(sizeof(BhHarvCtrlStartInfo) == 0x12, "BhHarvCtrlStartInfo must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhHarvCtrlObstacle) == 0x50, "BhHarvCtrlObstacle must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhHarvCtrlHudModelEntry) == 0x10, "BhHarvCtrlHudModelEntry must be 0x10 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhHarvCtrl_AddrToPtr(u32 addr) {
    BhHarvCtrlAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without pointer casts. */
static u32 BhHarvCtrl_PtrToAddr(void *ptr) {
    BhHarvCtrlAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Calls WeaponsAnd_001 with its real signed $v0 zone-query return (-1 outside zones). */
static s32 BhHarvCtrl_QueryGround(s16 pos_x, s16 pos_z, s16 *out_y) {
    void *fn_raw = WeaponsAnd_001;
    BhHarvCtrlGroundQueryFn query_fn = fn_raw;

    return query_fn(pos_x, pos_z, out_y);
}

/* Returns the base pointer to the 128-slot dynamic vehicle table at gBhState_0011. */
static BhHarvCtrlVehicleSlot *BhHarvCtrl_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static BhHarvCtrlVehicleType *BhHarvCtrl_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the base pointer to the HUD icon model table at gGameData_0269. */
static BhHarvCtrlHudModelEntry *BhHarvCtrl_GetHudModels(void) {
    void *raw = &gGameData_0269;

    return raw;
}

/* Full two-argument implementation of AlienHarvesters_141 (player vehicle exit/respawn probe). */
static void BhHarvCtrl_UnmountOrRespawn(void *player_state_ptr, s32 mode) {
    BhHarvCtrlPlayerStats *player_state = player_state_ptr;
    BhHarvCtrlVehicleSlot *mounted_veh = BhHarvCtrl_AddrToPtr(player_state->vehicle_ptr);
    BhHarvCtrlVehicleType *veh_types = BhHarvCtrl_GetVehicleTypes();
    BhHarvCtrlVehicleSlot *vehicles = BhHarvCtrl_GetVehicles();
    BhHarvCtrlVehicleSlot *player_veh = &vehicles[0];
    void *player_veh_raw = player_veh;
    s16 *player_veh_words = player_veh_raw;
    u8 veh_type_id = mounted_veh->type_id;
    BhHarvCtrlVehicleType *vtype = &veh_types[veh_type_id];
    s16 half_span_z = (s16)(vtype->dim_36 >> 1);
    s16 half_span_x = (s16)(vtype->dim_34 >> 1);
    s32 had_shield = 0;
    s32 placed = 0;
    s32 water_skips = 0;
    s32 lowered_for_water;
    s32 max_probes;
    u16 base_yaw;
    u16 probe_angle;

    if (veh_type_id == BH_HARV_CTRL_TYPE_ON_FOOT) {
        return;
    }

    if ((vtype->mode_59 == BH_HARV_CTRL_MODE_CLEAR_4) || (vtype->mode_59 == BH_HARV_CTRL_MODE_CLEAR_8)) {
        gArenaWork_0532 = gBhState_0019;
        gArenaWork_0591 = gArenaWork_0632;
        gArenaWork_0590 = gArenaWork_0631;
        gArenaWork_0632 = 0;
        gArenaWork_0631 = 0;
    } else {
        gArenaWork_0532 = 0U;
    }

    if (DestructiblesAnd_083(BH_HARV_CTRL_SHIELD_OBJ_KIND, player_state->vehicle_slot_35) != 0) {
        DestructiblesAnd_081(BH_HARV_CTRL_SHIELD_OBJ_KIND, player_state->vehicle_slot_35);
        had_shield = 1;
    }

    if (gArenaWork_0583 != 0U) {
        gArenaWork_0633 = 0;
        gArenaWork_0632 = 0;
        gArenaWork_0634 = 0;
        gArenaWork_0583 = 0U;
    }

    AlienHarvesters_140();

    player_veh->type_id = (u8)BH_HARV_CTRL_TYPE_ON_FOOT;
    player_veh->flags_20 = (u16)gArenaWork_0835;
    player_veh->yaw_0E = mounted_veh->yaw_0E;
    player_veh->pitch_10 = mounted_veh->pitch_10;
    player_veh->timer_3C = BH_HARV_CTRL_HEALTH_PLAYER;
    player_veh->yaw = mounted_veh->yaw;
    AlienHarvesters_111(player_veh_words, (f32)mounted_veh->slot_12);

    if (gBhState_0202 <= 0) {
        gBhState_0202 = 1;
    }

    player_veh->flags_20 = (u16)(player_veh->flags_20 | BH_HARV_CTRL_FLAG_PLAYER_EXIT);
    gArenaWork_0031 |= BH_HARV_CTRL_ARENA_FLAG_REBUILD;
    if ((mounted_veh->flags_20 & BH_HARV_CTRL_FLAG_ALT_SURFACE) != 0U) {
        player_veh->flags_20 = (u16)(player_veh->flags_20 | BH_HARV_CTRL_FLAG_ALT_SURFACE);
    }

    AlienHarvesters_113(player_veh_words, (f32)mounted_veh->pos_y);

    half_span_z = (s16)(half_span_z + BH_HARV_CTRL_EXIT_PAD);
    half_span_x = (s16)(half_span_x + BH_HARV_CTRL_EXIT_PAD);
    base_yaw = (u16)(mounted_veh->yaw + BH_HARV_CTRL_ANGLE_90);

    if (gBhState_0091 < 0) {
        half_span_x = (s16)(-half_span_x);
    }
    if ((gBhState_0091 >= 0) && (half_span_x < 0)) {
        half_span_x = (s16)(-half_span_x);
    }

    gArenaWork_0639 = 0;
    gGameData_0267 = 0U;
    probe_angle = 0U;
    lowered_for_water = 0;
    max_probes = (mode != 0) ? BH_HARV_CTRL_PROBES_WITH_CENTER : BH_HARV_CTRL_PROBES_DEFAULT;

    do {
        s32 probe_idx;

        if (water_skips < max_probes) {
            water_skips = 0;
        }

        for (probe_idx = max_probes - 1; probe_idx >= 0; probe_idx--) {
            s16 local_dx = (s16)(s32)(((f64)(f32)coss(probe_angle) / BH_HARV_CTRL_TRIG_SCALE) *
                                      (f64)half_span_x * BH_HARV_CTRL_SQRT2);
            s16 local_dz = (s16)(s32)(((f64)(f32)sins(probe_angle) / BH_HARV_CTRL_TRIG_SCALE) *
                                      (f64)half_span_z * BH_HARV_CTRL_SQRT2);
            s16 ground_y = 0;
            s16 surface_y = 0;
            s16 top_y = 0;
            s16 sector_res;
            s32 water_floor;

            if (probe_idx == BH_HARV_CTRL_CENTER_PROBE_IDX) {
                AlienHarvesters_112(player_veh_words, (f32)mounted_veh->pos_x);
                AlienHarvesters_114(player_veh_words, (f32)mounted_veh->pos_z);
            } else {
                s16 cos_yaw = coss(base_yaw);
                s16 sin_yaw = sins(base_yaw);
                f64 dx_d = (f64)local_dx;
                f64 dz_d = (f64)local_dz;
                f32 cand_x = (f32)(((f64)mounted_veh->pos_x +
                                    (((f64)(f32)cos_yaw / BH_HARV_CTRL_TRIG_SCALE) * dx_d)) -
                                   (((f64)(f32)sin_yaw / BH_HARV_CTRL_TRIG_SCALE) * dz_d));
                f32 cand_z;

                AlienHarvesters_112(player_veh_words, cand_x);
                sin_yaw = sins(base_yaw);
                cos_yaw = coss(base_yaw);
                cand_z = (f32)((((f64)(f32)cos_yaw / BH_HARV_CTRL_TRIG_SCALE) * dz_d) +
                               ((f64)mounted_veh->pos_z +
                                (((f64)(f32)sin_yaw / BH_HARV_CTRL_TRIG_SCALE) * dx_d)));
                AlienHarvesters_114(player_veh_words, cand_z);
            }

            VehiclePhysics_111(player_veh_words);
            sector_res = AlienHarvesters_083(player_veh->pos_x, player_veh->pos_z, &ground_y, &surface_y, &top_y);
            water_floor = gArenaWork_0009 - BH_HARV_CTRL_WATER_MARGIN;
            if ((water_floor >= top_y) && (water_floor < (s32)player_veh->pos_y)) {
                lowered_for_water = 1;
                AlienHarvesters_109(player_veh_words, BH_HARV_CTRL_WATER_STEP_Y);
            }

            if ((VehiclePhysics_101(player_veh_words, 1) == NULL) && (player_veh->pos_y >= ground_y)) {
                s32 valid = 1;

                if ((mode == 0) &&
                    ((top_y + BH_HARV_CTRL_DEEP_WATER_MARGIN) < player_veh->pos_y) &&
                    ((gArenaWork_0009 + BH_HARV_CTRL_DEEP_WATER_MARGIN) < player_veh->pos_y) &&
                    (water_skips < max_probes)) {
                    water_skips += 1;
                    valid = 0;
                } else if ((mode == 0) &&
                           (player_veh->pos_y < (top_y - BH_HARV_CTRL_STEP_HEIGHT_MARGIN)) &&
                           (surface_y < (gArenaWork_0832 + player_veh->pos_y))) {
                    valid = 0;
                } else {
                    void *obs_raw = &gArenaWork_0851;
                    const BhHarvCtrlObstacle *obstacles = obs_raw;
                    f32 hit_x = 0.0f;
                    f32 hit_z = 0.0f;
                    s32 obs_idx;

                    for (obs_idx = BH_HARV_CTRL_OBSTACLE_MAX_IDX; obs_idx >= 0; obs_idx--) {
                        const BhHarvCtrlObstacle *obs = &obstacles[obs_idx];

                        if ((obs->kind_00 >= BH_HARV_CTRL_OBSTACLE_MIN_KIND) &&
                            (VehiclePhysics_085(
                                (f32)obs->x0_10,
                                (f32)obs->z0_14,
                                (f32)obs->x1_30,
                                (f32)obs->z1_34,
                                (f32)mounted_veh->pos_x,
                                (f32)mounted_veh->pos_z,
                                (f32)player_veh->pos_x,
                                (f32)player_veh->pos_z,
                                &hit_z,
                                &hit_x) != 0)) {
                            valid = 0;
                            break;
                        }
                    }
                }

                if (valid != 0) {
                    placed = 1;
                    if ((gArenaWork_0832 + player_veh->pos_y) < surface_y) {
                        player_veh->flags_20 = (u16)(player_veh->flags_20 | BH_HARV_CTRL_FLAG_ALT_SURFACE);
                        if (player_veh->pos_y < ground_y) {
                            player_veh->pos_y = ground_y;
                        }
                    } else {
                        if (sector_res != -1) {
                            player_veh->flags_20 = (u16)(player_veh->flags_20 | BH_HARV_CTRL_FLAG_GROUND_SNAP);
                        }
                        if (player_veh->pos_y < top_y) {
                            player_veh->pos_y = top_y;
                        }
                    }

                    if (mode == 0) {
                        s16 target_x = player_veh->pos_x;
                        s16 target_y = player_veh->pos_y;
                        s16 target_z = player_veh->pos_z;

                        AlienHarvesters_112(player_veh_words, (f32)mounted_veh->pos_x);
                        AlienHarvesters_113(player_veh_words, (f32)mounted_veh->pos_y);
                        AlienHarvesters_114(player_veh_words, (f32)mounted_veh->pos_z);
                        gArenaWork_0627 = BH_HARV_CTRL_MOUNT_COOLDOWN_18;
                        DestructiblesAnd_118();
                        AlienHarvesters_017(target_x, target_y, target_z);
                    } else {
                        gArenaWork_0467 &= ~BH_HARV_CTRL_PLAYER_FLAG_SWIMMING;
                    }
                    break;
                }
            }

            if (lowered_for_water != 0) {
                lowered_for_water = 0;
                AlienHarvesters_109(player_veh_words, BH_HARV_CTRL_WATER_RESTORE_Y);
            }

            probe_angle = (u16)(probe_angle + (((probe_idx & 1) != 0)
                                               ? BH_HARV_CTRL_ANGLE_STEP_ODD
                                               : BH_HARV_CTRL_ANGLE_STEP_EVEN));
        }

        if (placed == 0) {
            AlienHarvesters_113(player_veh_words, (f32)(player_veh->pos_y + BH_HARV_CTRL_RETRY_LIFT_Y));
        }
    } while (placed == 0);

    if (mode != 0) {
        gBhConstFlt_0072 = mounted_veh->vel_x;
        gBhConstFlt_0073 = mounted_veh->vel_y;
        gBhConstFlt_0074 = mounted_veh->vel_z;
    }

    gBhState_0394 = 0;
    AlienHarvesters_133(0, 0);
    player_veh->flags_20 = (u16)(player_veh->flags_20 | BH_HARV_CTRL_FLAG_ON_GROUND);
    WaveAnd_077((s32)veh_type_id);

    if (had_shield != 0) {
        DestructiblesAnd_080(BH_HARV_CTRL_SHIELD_OBJ_KIND, 0U);
    }

    if (player_state_ptr == &gBhState_0213) {
        BhHarvCtrlPlayerStats *stats = BhHarvCtrl_AddrToPtr(gBhState_0214);

        stats->vehicle_ptr = BhHarvCtrl_PtrToAddr(player_veh);
    }

    AlienHarvesters_132(vtype);

    {
        BhHarvCtrlVehicleSlot *cur_player = BhHarvCtrl_AddrToPtr(gBhState_0019);
        void *cur_player_raw = cur_player;

        WaveAnd_058(cur_player_raw, vtype->exit_sfx_6A, cur_player->pos_x, cur_player->pos_y, cur_player->pos_z, -1.0f);
    }

    if ((s32)gBhState_0180 >= (s32)gBhConst_0184) {
        WeaponsAnd_051(BhHarvCtrl_AddrToPtr(gBhState_0019));
    }
}

void AlienHarvesters_133(s16 actor_idx, s16 vehicle_idx) {
    BhHarvCtrlPlayerStats *stats = BhHarvCtrl_AddrToPtr(gBhState_0214);
    void *players_raw = &gBhState_0213;
    BhHarvCtrlPlayerControl *players = players_raw;
    BhHarvCtrlPlayerControl *player = &players[actor_idx];
    BhHarvCtrlVehicleSlot *vehicles = BhHarvCtrl_GetVehicles();
    BhHarvCtrlVehicleType *veh_types = BhHarvCtrl_GetVehicleTypes();
    BhHarvCtrlVehicleSlot *veh;
    BhHarvCtrlVehicleType *vtype;
    s32 had_shield = 0;
    u8 type_id;

    if (DestructiblesAnd_083(BH_HARV_CTRL_SHIELD_OBJ_KIND, stats->vehicle_slot_35) != 0) {
        DestructiblesAnd_081(BH_HARV_CTRL_SHIELD_OBJ_KIND, stats->vehicle_slot_35);
        had_shield = 1;
    }

    player->vehicle_idx = vehicle_idx;
    gArenaWork_0638 = 0;
    veh = &vehicles[vehicle_idx];
    player->vehicle_ptr = BhHarvCtrl_PtrToAddr(veh);
    gBhState_0019 = BhHarvCtrl_PtrToAddr(veh);

    vtype = &veh_types[veh->type_id];
    if (vtype->init_state_3C < 0) {
        player->state_36 = BH_HARV_CTRL_INIT_STATE_NEG;
    } else {
        player->state_36 = 0;
    }

    gArenaWork_0580 = 0;
    veh->slot_2E = BH_HARV_CTRL_TIMER_250;
    gArenaWork_0146 = 0;
    gArenaWork_0589 = 0;
    gArenaWork_0731 = 0;
    veh->flags_20 = (u16)(veh->flags_20 | BH_HARV_CTRL_FLAG_MOUNTED);

    AlienHarvesters_131(vtype);

    if (veh->type_id != BH_HARV_CTRL_TYPE_ON_FOOT) {
        gArenaWork_0631 = gArenaWork_0590;
        gArenaWork_0632 = gArenaWork_0591;
        gGameData_0268 = 1U;
        Core_Routine_005(BH_HARV_CTRL_RUMBLE_ENTER, 0, 0);
        Comms_Routine_041(vtype->comms_msg_1A);
        WaveAnd_078();
    }

    if (vtype->mode_1C != 0) {
        gBhState_0394 = 0;
    } else {
        gBhState_0394 = BH_HARV_CTRL_MODE_CLEAR_4;
    }

    if (had_shield != 0) {
        DestructiblesAnd_080(BH_HARV_CTRL_SHIELD_OBJ_KIND, (u8)vehicle_idx);
    }

    veh->yaw_0E = veh->yaw;
    veh->pitch_10 = 0;
    veh->vel_x = 0.0f;
    veh->vel_y = 0.0f;
    veh->vel_z = 0.0f;

    if (gArenaWork_0156 != 0) {
        void *gd20_raw = &gGameData_0020;
        BhHarvCtrlGameData20 *gd20 = gd20_raw;

        gd20->slot_02 = BH_HARV_CTRL_EXIT_PARAM_12C;
        gd20->slot_04 = BH_HARV_CTRL_EXIT_PARAM_12C;
    }

    type_id = veh->type_id;
    if ((type_id != BH_HARV_CTRL_TYPE_ON_FOOT) &&
        (veh->timer_3C == 0) &&
        ((gBhState_0004 != BH_HARV_CTRL_ERA_2) || (type_id != BH_HARV_CTRL_TYPE_ERA2_SPECIAL))) {
        WaveAnd_058(NULL, BH_HARV_CTRL_SFX_ENTER_37, veh->pos_x, veh->pos_y, veh->pos_z, -1.0f);
    } else {
        WaveAnd_058(NULL, vtype->enter_sfx_68, veh->pos_x, veh->pos_y, veh->pos_z, -1.0f);
    }

    gArenaWork_0579 = 0;
    gArenaWork_0578 = 0;
    gBhConstFlt_0066 = (f32)veh->pos_x;
    gBhConstFlt_0067 = (f32)veh->pos_z;
    gBhConstFlt_0068 = (f32)veh->pos_x;
    gBhConstFlt_0069 = (f32)veh->pos_z;
}

void AlienHarvesters_134(s16 slot_idx) {
    BhHarvCtrlVehicleSlot *vehicles = BhHarvCtrl_GetVehicles();
    BhHarvCtrlVehicleType *veh_types = BhHarvCtrl_GetVehicleTypes();
    void *active_raw = &gArenaWork_0535;
    const u8 *active_slots = active_raw;
    void *starts_raw = &gArenaWork_0106;
    const BhHarvCtrlStartInfo *start_infos = starts_raw;
    s32 i;
    BhHarvCtrlVehicleSlot *veh;
    void *veh_raw;
    s16 *veh_words;
    const BhHarvCtrlStartInfo *start_info;
    s16 ground_y = 0;
    s32 zone_res;

    for (i = (s32)gArenaWork_0543 - 1; i >= 0; i--) {
        if ((s32)slot_idx == (s32)active_slots[i]) {
            u8 slot_u8 = (u8)((u32)(s32)slot_idx & 0xFFU);

            veh = &vehicles[slot_idx];
            if (veh->timer_3C == 0) {
                veh->timer_3C = (s16)((s32)veh_types[veh->type_id].fuel_init_61 << BH_HARV_CTRL_TILE_SHIFT);
                return;
            }
            if (DestructiblesAnd_083(BH_HARV_CTRL_SHIELD_OBJ_KIND, slot_u8) != 0) {
                DestructiblesAnd_081(BH_HARV_CTRL_SHIELD_OBJ_KIND, slot_u8);
                veh->timer_3C = (s16)((s32)veh_types[veh->type_id].fuel_init_61 << BH_HARV_CTRL_TILE_SHIFT);
            }
            return;
        }
    }

    veh = &vehicles[slot_idx];
    veh_raw = veh;
    veh_words = veh_raw;
    veh->flags_20 = (u16)(veh->flags_20 | BH_HARV_CTRL_FLAG_SPAWN_ACTIVE);
    AlienHarvesters_096();

    start_info = &start_infos[slot_idx];
    veh->health_1C = (s16)veh_types[veh->type_id].health_3A;
    AlienHarvesters_112(veh_words, (f32)((start_info->tile_x << BH_HARV_CTRL_TILE_SHIFT) + BH_HARV_CTRL_TILE_HALF));
    AlienHarvesters_114(veh_words, (f32)((start_info->tile_z << BH_HARV_CTRL_TILE_SHIFT) + BH_HARV_CTRL_TILE_HALF));

    zone_res = BhHarvCtrl_QueryGround(veh->pos_x, veh->pos_z, &ground_y);
    AlienHarvesters_113(veh_words, (f32)ground_y);
    if (zone_res != BH_HARV_CTRL_MOUNT_INVALID_SLOT) {
        veh->flags_20 = (u16)(veh->flags_20 | BH_HARV_CTRL_FLAG_GROUND_SNAP);
    }

    veh->yaw_0E = (s16)(BH_HARV_CTRL_ANGLE_90 - start_info->yaw_offset);
    veh->yaw = (s16)(BH_HARV_CTRL_ANGLE_90 - start_info->yaw_offset);
    veh->health_1C = (s16)veh_types[veh->type_id].health_3A;
    veh->timer_3C = (s16)(s32)((f64)(f32)((s32)veh_types[start_info->fuel_type_06].fuel_init_61 << BH_HARV_CTRL_TILE_SHIFT) *
                               ((f64)(f32)start_info->fuel_pct_0A * BH_HARV_CTRL_FUEL_PCT_SCALE));
}

void AlienHarvesters_135(void) {
    BhHarvCtrlPlayerStats *stats = BhHarvCtrl_AddrToPtr(gBhState_0214);

    Audio_Routine_064(BH_HARV_CTRL_COMMS_AUDIO_10);
    gArenaWork_0565 = BH_HARV_CTRL_MODE_CLEAR_4;
    DestructiblesAnd_097(BhHarvCtrl_AddrToPtr(gBhState_0019), BH_HARV_CTRL_DESTRUCT_PARAM_3);
    gArenaWork_0636 = BH_HARV_CTRL_LAVA_COOLDOWN_90;
    stats->timer_1C = BH_HARV_CTRL_LAVA_TIMER_1500;
}

void AlienHarvesters_136(s16 *slot_words) {
    void *slot_raw = slot_words;
    const BhHarvCtrlVehicleSlot *slot = slot_raw;
    const BhHarvCtrlVehicleSlot *vehicles = BhHarvCtrl_GetVehicles();

    WeaponsAnd_054(slot->pos_x, slot->pos_y, slot->pos_z,
                   BH_HARV_CTRL_EXPLODE_RADIUS, BH_HARV_CTRL_EXPLODE_DAMAGE, slot_words);
    AlienHarvesters_139(slot_words, 0);
    HudAnd_110(slot->pos_x, slot->pos_y, slot->pos_z, BH_HARV_CTRL_HUD_MARKER_5);
    PlayerControl_018((s16)(slot->pos_x >> BH_HARV_CTRL_TILE_SHIFT),
                      (s16)(slot->pos_z >> BH_HARV_CTRL_TILE_SHIFT),
                      0);
    World_ClearBitmaskPair(0, BH_HARV_CTRL_BITMASK_CLEAR_1C);

    if ((vehicles[gArenaWork_0637].flags_20 & BH_HARV_CTRL_FLAG_ACTIVE) == 0U) {
        Render_Routine_048(BH_HARV_CTRL_GAMEOVER_CODE_50, 0);
    }
}

s16 *AlienHarvesters_137(s16 active_idx) {
    BhHarvCtrlVehicleSlot *vehicles = BhHarvCtrl_GetVehicles();
    void *active_raw = &gArenaWork_0535;
    const u8 *active_slots = active_raw;
    BhHarvCtrlVehicleSlot *veh = &vehicles[active_slots[active_idx]];
    void *veh_raw = veh;

    veh->flags_20 = (u16)(veh->flags_20 & (u16)(~BH_HARV_CTRL_FLAG_ACTIVE));
    gArenaWork_0031 |= BH_HARV_CTRL_ARENA_FLAG_REBUILD;

    switch (gBhState_0004) {
    case BH_HARV_CTRL_ERA_1: {
        u8 type_id = veh->type_id;

        if (type_id == BH_HARV_CTRL_TYPE_0C) {
            TerrainCollision_038(0xAU);
            return veh_raw;
        }
        if (type_id == BH_HARV_CTRL_TYPE_11) {
            s32 idx;

            for (idx = BH_HARV_CTRL_VEHICLE_SLOTS - 1; idx >= 0; idx--) {
                if ((vehicles[idx].type_id == BH_HARV_CTRL_TYPE_11) &&
                    ((vehicles[idx].flags_20 & BH_HARV_CTRL_FLAG_ACTIVE) != 0U)) {
                    void *found_raw = &vehicles[idx];

                    return found_raw;
                }
            }
            gBhState_0043 = BH_HARV_CTRL_STATE_FAIL_5;
        }
        break;
    }

    case BH_HARV_CTRL_ERA_4:
        if (veh->type_id == BH_HARV_CTRL_TYPE_0E) {
            AlienHarvesters_135();
        }
        break;

    default:
        break;
    }

    return veh_raw;
}

void AlienHarvesters_138(s16 slot_idx) {
    s16 active_idx = AlienHarvesters_097(slot_idx);

    if (active_idx != BH_HARV_CTRL_MOUNT_INVALID_SLOT) {
        (void)AlienHarvesters_137(active_idx);
    }
}

void AlienHarvesters_139(s16 *slot_words, s32 unused_arg) {
    BhHarvCtrlVehicleSlot *vehicles = BhHarvCtrl_GetVehicles();
    void *target_raw = slot_words;
    s32 idx;

    (void)unused_arg;
    for (idx = BH_HARV_CTRL_VEHICLE_SLOTS - 1; idx >= 0; idx--) {
        void *slot_raw = &vehicles[idx];

        if (target_raw == slot_raw) {
            AlienHarvesters_138((s16)idx);
            return;
        }
    }
}

void AlienHarvesters_140(void) {
    if ((gArenaWork_0031 & BH_HARV_CTRL_ARENA_FLAG_2) != 0) {
        BhHarvCtrlVehicleSlot *target_veh = BhHarvCtrl_AddrToPtr(gArenaWork_0540);

        if (target_veh->slot_0C == BH_HARV_CTRL_DETACH_SENTINEL) {
            void *vel_raw = &gArenaWork_0558;
            const Vec3f *saved_vel = vel_raw;
            u32 cleared_flags;

            target_veh->vel_x = saved_vel->x;
            target_veh->vel_y = saved_vel->y;
            target_veh->vel_z = saved_vel->z;
            target_veh->slot_12 = 0;
            target_veh->ground_y_f = 0.0f;
            target_veh->flags_20 = (u16)(target_veh->flags_20 | BH_HARV_CTRL_FLAG_DETACH_MASK);
            gArenaWork_0540 = 0U;

            cleared_flags = (u32)gArenaWork_0031 & (u32)(~BH_HARV_CTRL_ARENA_FLAG_2);
            gArenaWork_0031 = (s32)(cleared_flags | BH_HARV_CTRL_ARENA_FLAG_TOP_BIT);
        }
    }
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass (player_state, mode) via $a0/$a1. */
void AlienHarvesters_141(void) {
    BhHarvCtrl_UnmountOrRespawn(BhHarvCtrl_AddrToPtr(gBhState_0214), 0);
}

void AlienHarvesters_142(s32 entry_idx) {
    BhHarvCtrlHudModelEntry *entries = BhHarvCtrl_GetHudModels();

    Render_Routine_003(&entries[entry_idx].pos.x, NULL, NULL, BhHarvCtrl_AddrToPtr((u32)gBhState_0024));
}

void AlienHarvesters_143(u8 entry_idx) {
    BhHarvCtrlHudModelEntry *entries = BhHarvCtrl_GetHudModels();
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;

    rot->x = BH_HARV_CTRL_HUD_ROT_X_7FFF;
    rot->y = 0;
    rot->z = 0;
    Render_Routine_003(&entries[entry_idx].pos.x, rot, NULL, BhHarvCtrl_AddrToPtr((u32)gBhState_0024));
}

void AlienHarvesters_144(u8 entry_idx) {
    BhHarvCtrlHudModelEntry *entries = BhHarvCtrl_GetHudModels();
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;

    rot->x = (s16)(gBhState_0017 * BH_HARV_CTRL_HUD_SPIN_SCALE);
    rot->y = 0;
    rot->z = 0;
    Render_Routine_003(&entries[entry_idx].pos.x, rot, NULL, BhHarvCtrl_AddrToPtr((u32)gBhState_0024));
}
