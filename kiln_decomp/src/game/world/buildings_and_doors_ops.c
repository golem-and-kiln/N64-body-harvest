/* Flying/hovering enemy altitude probing, wing/part animation updates, target acquisition, and attack state transitions. */
#include "game_api.h"
#include "world/buildings_and_doors_ops.h"

STATIC_ASSERT(sizeof(BuildingsAndDoorsBhBldActor) == 0x50, "BhBldActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBldActorType) == 0x68, "BhBldActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BuildingsAndDoorsBhBldPart) == 0x10, "BhBldPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBldPartKeyframe) == 0x10, "BhBldPartKeyframe must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBldBuildingTypeTail) == 0x18, "BhBldBuildingTypeTail must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhBldBuildingZoneTail) == 0x18, "BhBldBuildingZoneTail must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhBldBuildingTypeHeight) == 0x20, "BhBldBuildingTypeHeight must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhBldEraZoneEntry) == 0x10, "BhBldEraZoneEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBldEraZoneTable) == 0x200, "BhBldEraZoneTable must be 0x200 bytes");

/* Resolves the active player/vehicle entity pointer stored in gBhState_0019. */
static const BuildingsAndDoorsBhBldPlayerEntity *BhBld_GetPlayerEntity(void) {
    BhBldAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Returns the 0x50-byte actor slot table anchored at gBhState_0007. */
static BuildingsAndDoorsBhBldActor *BhBld_GetActors(void) {
    void *actors_raw = &gBhState_0007;

    return actors_raw;
}

/* Returns the 0x68-byte actor archetype table anchored at gArenaWork_0010. */
static const BhBldActorType *BhBld_GetActorTypes(void) {
    void *types_raw = &gArenaWork_0010;

    return types_raw;
}

/* Returns the 0x10-byte articulated part table anchored at gArenaWork_0002. */
static const BuildingsAndDoorsBhBldPart *BhBld_GetParts(void) {
    void *parts_raw = &gArenaWork_0002;

    return parts_raw;
}

/* Computes vertical pitch velocity from the actor's climb angle and clamped forward speed. */
static void BhBld_ApplyVerticalPitchVelocity(BuildingsAndDoorsBhBldActor *actor, s32 min_speed, s32 min_speed_thresh) {
    s16 abs_speed = (actor->speed_fixed < 0) ? (s16)(-actor->speed_fixed) : actor->speed_fixed;

    actor->pitch_0A = (s16)(s32)((f64)actor->pitch_0A * BH_BLD_PITCH_DAMPING);
    if (abs_speed < min_speed_thresh) {
        abs_speed = (s16)min_speed;
    }
    actor->vel_y_10 = (s16)(-(s32)(((f64)(f32)sins((u16)actor->pitch_0A) / BH_BLD_TRIG_SCALE) * (f64)abs_speed));
}

s32 BuildingsAnd_025(u8 actor_idx, s32 base_height, s32 probe_count) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BhBldActorType *actor_types = BhBld_GetActorTypes();
    const BuildingsAndDoorsBhBldPlayerEntity *player = BhBld_GetPlayerEntity();
    BuildingsAndDoorsBhBldActor *actor = &actors[actor_idx & BH_BLD_ACTOR_INDEX_MASK];
    u8 type_id = actor->type_id;
    s16 step_count = (s16)(probe_count & BH_BLD_ACTOR_INDEX_MASK);
    s32 hit_obstacle = 0;
    s16 origin_x = 0;
    s16 origin_z = 0;
    s16 sample_y = 0;
    s16 base_sample_y = 0;
    s16 hit_y = 0;
    u16 probe_angle;
    f32 step_x;
    f32 step_z;
    s16 step;

    if (actor->speed_fixed == 0) {
        return base_height;
    }

    probe_angle = (u16)((actor->yaw - BH_BLD_QUARTER_TURN) & BH_BLD_ANGLE_MASK);
    step_x = (f32)(((f64)(f32)sins(probe_angle) / BH_BLD_TRIG_SCALE) * BH_BLD_PROBE_STEP_DIST);
    step_z = (f32)(((f64)(f32)coss(probe_angle) / BH_BLD_TRIG_SCALE) * -BH_BLD_PROBE_STEP_DIST);
    if (actor->speed_fixed < 0) {
        step_x = -step_x;
        step_z = -step_z;
    }

    switch ((s16)(gBhState_0017 % BH_BLD_PROBE_SWEEP_MOD)) {
    case BH_BLD_PROBE_LEFT: {
        const BhBldActorType *atype = &actor_types[type_id];
        f64 sin_yaw = (f64)(f32)sins((u16)actor->yaw) / BH_BLD_TRIG_SCALE;
        f64 cos_yaw = (f64)(f32)coss((u16)actor->yaw) / BH_BLD_TRIG_SCALE;

        origin_x = (s16)(s32)(((f64)atype->wing_offset_34 * sin_yaw * BH_BLD_PROBE_WING_MULT) + (f64)actor->pos_x);
        origin_z = (s16)(s32)((f64)actor->pos_z - ((f64)atype->wing_offset_34 * cos_yaw * BH_BLD_PROBE_WING_MULT));
        break;
    }
    case BH_BLD_PROBE_CENTER:
        origin_x = actor->pos_x;
        origin_z = actor->pos_z;
        break;
    case BH_BLD_PROBE_RIGHT: {
        const BhBldActorType *atype = &actor_types[type_id];
        f64 sin_yaw = (f64)(f32)sins((u16)actor->yaw) / BH_BLD_TRIG_SCALE;
        f64 cos_yaw = (f64)(f32)coss((u16)actor->yaw) / BH_BLD_TRIG_SCALE;

        origin_x = (s16)(s32)((f64)actor->pos_x - ((f64)atype->wing_offset_34 * sin_yaw * BH_BLD_PROBE_WING_MULT));
        origin_z = (s16)(s32)(((f64)atype->wing_offset_34 * cos_yaw * BH_BLD_PROBE_WING_MULT) + (f64)actor->pos_z);
        break;
    }
    }

    step = step_count;
    if (step_count >= 0) {
        do {
            f32 step_f = (f32)step;

            WeaponsAnd_001(
                (s16)(s32)((f32)origin_x - (step_x * step_f)),
                (s16)(s32)((f32)origin_z - (step_z * step_f)),
                &sample_y
            );
            if ((s32)sample_y < gArenaWork_0009) {
                sample_y = (s16)gArenaWork_0009;
            }
            if (step == 0) {
                base_sample_y = sample_y;
            }
            if (sample_y < player->pos_y) {
                sample_y = player->pos_y;
            }
            if ((s32)actor->pos_y < ((s32)sample_y + base_height)) {
                hit_obstacle = 1;
                hit_y = sample_y;
            }
            step = (s16)(step - 1);
        } while (step >= 0);
    }

    if (hit_obstacle != 0) {
        return ((s32)hit_y - (s32)base_sample_y) + base_height;
    }
    return ((s32)sample_y - (s32)base_sample_y) + base_height;
}

void BuildingsAnd_026(u8 actor_idx, s32 height_offset) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BuildingsAndDoorsBhBldPlayerEntity *player = BhBld_GetPlayerEntity();
    BuildingsAndDoorsBhBldActor *actor = &actors[actor_idx];
    s32 follow_player = 0;
    s16 ground_y = 0;
    s16 target_y;

    WeaponsAnd_001(actor->pos_x, actor->pos_z, &ground_y);
    if ((s32)ground_y < gArenaWork_0009) {
        ground_y = (s16)gArenaWork_0009;
    }
    target_y = (s16)(height_offset + (s32)ground_y);

    if (actor->flags & BH_BLD_ACTOR_FLAG_BIT27) {
        follow_player = (s32)(player->flags_20 & BH_BLD_PLAYER_FLAG_BIT1);
        if ((follow_player != 0) && (gArenaWork_0009 >= (s32)player->pos_y)) {
            follow_player = 0;
        }
    }
    if (follow_player != 0) {
        target_y = player->pos_y;
    }

    if (actor->pos_y < target_y) {
        actor->pitch_0A = (s16)(actor->pitch_0A - BH_BLD_PITCH_STEP);
    }
    if (target_y < actor->pos_y) {
        actor->pitch_0A = (s16)(actor->pitch_0A + BH_BLD_PITCH_STEP);
    }

    BhBld_ApplyVerticalPitchVelocity(actor, BH_BLD_MIN_SPEED_FAST, BH_BLD_MIN_SPEED_FAST_THRESH);
}

void BuildingsAnd_027(u8 actor_idx, s32 height_offset, s32 pitch_gain) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BhBldActorType *actor_types = BhBld_GetActorTypes();
    const BuildingsAndDoorsBhBldPlayerEntity *player = BhBld_GetPlayerEntity();
    BuildingsAndDoorsBhBldActor *actor = &actors[actor_idx];
    const BhBldActorType *atype = &actor_types[actor->type_id];
    s32 follow_player = 0;
    s16 ground_y = 0;
    s32 target_y;

    WeaponsAnd_001(actor->pos_x, actor->pos_z, &ground_y);
    if (actor->flags & BH_BLD_ACTOR_FLAG_BIT27) {
        follow_player = (s32)(player->flags_20 & BH_BLD_PLAYER_FLAG_BIT1);
        if ((follow_player != 0) && (gArenaWork_0009 >= (s32)player->pos_y)) {
            follow_player = 0;
        }
    }

    if (atype->flags_54 & BH_BLD_TYPE_FLAG_SUBMERGED) {
        if ((s32)ground_y >= gArenaWork_0009) {
            ground_y = (s16)(gArenaWork_0009 - BH_BLD_SUBMERGED_OFFSET);
        }
    } else if ((s32)ground_y < gArenaWork_0009) {
        ground_y = (s16)gArenaWork_0009;
    }

    target_y = height_offset + (s32)ground_y;
    if (follow_player != 0) {
        target_y = (s32)player->pos_y + BH_BLD_PLAYER_HEIGHT_OFFSET;
    }

    if ((s32)actor->pos_y < target_y) {
        f64 ratio = (f64)((target_y - (s32)actor->pos_y) / BH_BLD_PITCH_DIST_DIV);

        if (ratio > BH_BLD_PITCH_RATIO_MAX) {
            ratio = BH_BLD_PITCH_RATIO_MAX;
        }
        actor->pitch_0A = (s16)(s32)((f64)actor->pitch_0A - ((f64)pitch_gain * ratio));
    }
    if (target_y < (s32)actor->pos_y) {
        f64 ratio = (f64)(((s32)actor->pos_y - target_y) / BH_BLD_PITCH_DIST_DIV);

        if (ratio > BH_BLD_PITCH_RATIO_MAX) {
            ratio = BH_BLD_PITCH_RATIO_MAX;
        }
        actor->pitch_0A = (s16)(s32)((f64)actor->pitch_0A + ((f64)pitch_gain * ratio));
    }

    BhBld_ApplyVerticalPitchVelocity(actor, BH_BLD_MIN_SPEED_SLOW, BH_BLD_MIN_SPEED_SLOW_THRESH);
}

void BuildingsAnd_028(u8 actor_idx) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BhBldActorType *actor_types = BhBld_GetActorTypes();
    u8 idx = (u8)(actor_idx & BH_BLD_ACTOR_INDEX_MASK);

    BuildingsAnd_026(idx, (s32)actor_types[actors[idx].type_id].hover_height_58);
}

void BuildingsAnd_029(u8 actor_idx, s16 part_a, s16 part_b) {
    const BuildingsAndDoorsBhBldPart *parts = BhBld_GetParts();

    WorldGrid_074(part_a);
    WorldGrid_074(part_b);
    if (parts[part_a].state_0E == BH_BLD_PART_STATE_IDLE) {
        BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
        BuildingsAndDoorsBhBldActor *actor = &actors[actor_idx];
        void *frames_a_raw = &gGameData_0063;
        BhBldPartKeyframe *frames_a = frames_a_raw;
        void *frames_b_raw = &gGameData_0064;
        BhBldPartKeyframe *frames_b = frames_b_raw;
        u8 phase = actor->anim_phase_4B;

        WorldGrid_072((u8)(part_a & BH_BLD_ACTOR_INDEX_MASK), &frames_a[phase]);
        WorldGrid_072((u8)part_b, &frames_b[phase]);
        actor->anim_phase_4B = (u8)((actor->anim_phase_4B + 1U) & BH_BLD_PHASE_TOGGLE_MASK);
    }
}

void BuildingsAnd_030(u8 actor_idx) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BuildingsAndDoorsBhBldPart *parts = BhBld_GetParts();
    u8 idx = (u8)(actor_idx & BH_BLD_ACTOR_INDEX_MASK);
    s8 part_a = parts[actors[idx].root_part_idx].child_c;
    s8 part_b = parts[part_a].child_d;

    BuildingsAnd_029(idx, (s16)part_a, (s16)part_b);
}

void BuildingsAnd_031(s32 actor_idx_arg) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BuildingsAndDoorsBhBldPart *parts = BhBld_GetParts();
    BuildingsAndDoorsBhBldActor *actor = &actors[actor_idx_arg & BH_BLD_ACTOR_INDEX_MASK];
    s8 part0 = parts[actor->root_part_idx].child_c;
    const BuildingsAndDoorsBhBldPart *part0_ptr = &parts[part0];
    s8 part1 = part0_ptr->child_d;
    s8 part2 = parts[part1].child_d;
    s8 part3 = parts[part2].child_d;

    WorldGrid_074((s16)part0);
    WorldGrid_074((s16)part1);
    WorldGrid_074((s16)part2);
    WorldGrid_074((s16)part3);

    if (part0_ptr->state_0E == BH_BLD_PART_STATE_IDLE) {
        void *frames_a_raw = &gGameData_0065;
        BhBldPartKeyframe *frames_a = frames_a_raw;
        void *frames_b_raw = &gGameData_0066;
        BhBldPartKeyframe *frames_b = frames_b_raw;
        void *frames_c_raw = &gGameData_0067;
        BhBldPartKeyframe *frames_c = frames_c_raw;
        void *frames_d_raw = &gGameData_0068;
        BhBldPartKeyframe *frames_d = frames_d_raw;
        u8 phase = actor->anim_phase_4B;

        WorldGrid_072((u8)part0, &frames_a[phase]);
        WorldGrid_072((u8)part1, &frames_b[phase]);
        WorldGrid_072((u8)part2, &frames_c[phase]);
        WorldGrid_072((u8)part3, &frames_d[phase]);
        actor->anim_phase_4B = (u8)((actor->anim_phase_4B + 1U) & BH_BLD_PHASE_TOGGLE_MASK);
    }
}

void BuildingsAnd_032(u8 actor_idx, s32 check_targets) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BhBldActorType *actor_types = BhBld_GetActorTypes();
    u8 idx = (u8)(actor_idx & BH_BLD_ACTOR_INDEX_MASK);
    BuildingsAndDoorsBhBldActor *actor = &actors[idx];
    const BhBldActorType *atype = &actor_types[actor->type_id];
    s32 accel_mult = 1;
    s16 target_speed = atype->cruise_speed_40;
    s32 flags;

    WaveAnd_062(idx, BH_BLD_WAVE_EVENT_7);
    if (!(actor->flags & BH_BLD_ACTOR_FLAGS_MASK_600)) {
        accel_mult = BH_BLD_ACCEL_FAST_MULT;
    }
    if (actor->age_counter_2C > 0) {
        actor->age_counter_2C = (s16)(actor->age_counter_2C - accel_mult);
    }

    if ((BuildingsAnd_024(idx) == 0) &&
        (BuildingsAnd_022(idx, BH_BLD_ACTOR_FLAG_BIT31) == 0) &&
        !(actor->flags & BH_BLD_ACTOR_FLAGS_MASK_120)) {
        if (check_targets != 0) {
            s16 search_radius = (s16)((s32)atype->search_range_51 / BH_BLD_SEARCH_RANGE_DIV);
            u8 bldg_idx = (u8)(VehiclePhysics_151(
                actor->pos_x,
                actor->pos_z,
                search_radius,
                1,
                BH_BLD_SEARCH_TYPE_MASK
            ) & BH_BLD_ACTOR_INDEX_MASK);

            if (bldg_idx != BH_BLD_INDEX_NONE) {
                u8 partner_idx = actor->partner_idx;
                BuildingsAndDoorsBhBldActor *partner = &actors[partner_idx];
                void *bldg_zones_raw = &gBhState_0465;
                const BhBldBuildingZoneTail *bldg_zones = bldg_zones_raw;

                if ((partner->zone_id == BH_BLD_ZONE_NONE) ||
                    (partner->zone_id == bldg_zones[bldg_idx].zone_11)) {
                    void *bldg_type_ids_raw = &gBhState_0464;
                    const BhBldBuildingTypeTail *bldg_type_ids = bldg_type_ids_raw;
                    void *bldg_types_raw = &gArenaWork_0845;
                    const BhBldBuildingTypeHeight *bldg_types = bldg_types_raw;

                    if ((s32)bldg_idx != (s32)actor->target_idx_38) {
                        TerrainCollision_025(bldg_idx, (s32)bldg_idx, NULL);
                    }
                    WorldGrid_062(idx, bldg_idx);
                    actor->home_y = (s16)(
                        actor->home_y +
                        bldg_types[bldg_type_ids[bldg_idx].type_id].height_offset +
                        BH_BLD_HOME_Y_OFFSET
                    );
                    actor->flags &= ~BH_BLD_ACTOR_FLAGS_MASK_10800;
                    WorldGrid_062(partner_idx, bldg_idx);
                    partner->alert_timer_3A = 0;
                    partner->home_y = (s16)(partner->home_y + BH_BLD_PARTNER_HOME_Y_OFFSET);
                    partner->flags |= BH_BLD_ACTOR_FLAG_BIT13;
                }
            }
        }
    } else if ((actor->flags & BH_BLD_ACTOR_FLAGS_MASK_8004000) &&
               (actor->flags & BH_BLD_ACTOR_FLAGS_MASK_600)) {
        s32 dx = (s32)actor->pos_x - (s32)actor->home_x;
        s32 dz = (s32)actor->pos_z - (s32)actor->home_z;
        s32 max_dist = MAX(ABS(dx), ABS(dz));

        if (max_dist < BH_BLD_APPROACH_DIST_MIN) {
            target_speed = -BH_BLD_CRUISE_SPEED_DEFAULT;
        } else if (max_dist >= BH_BLD_APPROACH_DIST_MAX) {
            target_speed = BH_BLD_CRUISE_SPEED_DEFAULT;
        } else {
            target_speed = 0;
        }
        CameraAnd_051(idx, max_dist);
    } else {
        BuildingsAnd_049(idx);
        target_speed = BH_BLD_CRUISE_SPEED_DEFAULT;
    }

    flags = actor->flags;
    if ((flags & BH_BLD_ACTOR_FLAG_BIT11) &&
        (check_targets != 0) &&
        (actor->zone_id != BH_BLD_ZONE_NONE)) {
        void *zone_tables_raw = &gGameData_0364;
        const BhBldEraZoneTable *zone_tables = zone_tables_raw;
        const BhBldEraZoneEntry *zone = &zone_tables[gBhState_0004 - 1].entries[actor->zone_id];
        s32 dx_tile = ((s32)actor->pos_x >> BH_BLD_TILE_COORD_SHIFT) - (s32)zone->center_tile_x;
        s32 dz_tile = ((s32)actor->pos_z >> BH_BLD_TILE_COORD_SHIFT) - (s32)zone->center_tile_z;
        s32 dist_tiles = MAX(ABS(dx_tile), ABS(dz_tile));

        if (((s32)zone->radius_tiles + BH_BLD_ZONE_EXIT_MARGIN) < dist_tiles) {
            flags = (flags | BH_BLD_ACTOR_FLAGS_MASK_2020) & ~BH_BLD_ACTOR_FLAG_BIT11;
            actor->flags = flags;
            actor->target_idx_38 = (s16)actor->partner_idx;
        }
    } else if ((flags & BH_BLD_ACTOR_FLAG_BIT13) && (check_targets != 0)) {
        u8 partner_idx = actor->partner_idx;
        const BuildingsAndDoorsBhBldActor *partner = &actors[partner_idx];
        s32 dx_tile = ((s32)actor->pos_x - (s32)partner->pos_x) >> BH_BLD_TILE_COORD_SHIFT;
        s32 dz_tile = ((s32)actor->pos_z - (s32)partner->pos_z) >> BH_BLD_TILE_COORD_SHIFT;
        s32 dist_tiles = MAX(ABS(dx_tile), ABS(dz_tile));

        if (dist_tiles < BH_BLD_PARTNER_ARRIVE_TILES) {
            flags &= ~BH_BLD_ACTOR_FLAGS_MASK_2020;
            actor->flags = flags;
            actor->target_idx_38 = (s16)partner_idx;
        }
    }

    if (flags & BH_BLD_ACTOR_FLAG_BIT14) {
        if (flags & BH_BLD_ACTOR_FLAG_BIT27) {
            actor->flags = flags & ~BH_BLD_ACTOR_FLAG_BIT14;
        }
        actor->alert_timer_3A = (s16)(actor->alert_timer_3A - 1);
        if (actor->alert_timer_3A <= 0) {
            actor->flags &= ~BH_BLD_ACTOR_FLAGS_MASK_4020;
        }
    }

    if (target_speed >= actor->speed_fixed) {
        actor->speed_fixed = (s16)(actor->speed_fixed + (atype->accel_3E * accel_mult));
    }
    if (target_speed < actor->speed_fixed) {
        actor->speed_fixed = (s16)(actor->speed_fixed - (atype->accel_3E * accel_mult));
    }
}

void BuildingsAnd_033(u8 actor_idx) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    BuildingsAndDoorsBhBldActor *actor = &actors[actor_idx];
    const BuildingsAndDoorsBhBldActor *partner = &actors[actor->partner_idx];
    s16 nearby_idx;
    u8 target_bldg_idx;
    void *bldg_type_ids_raw = &gBhState_0464;
    const BhBldBuildingTypeTail *bldg_type_ids = bldg_type_ids_raw;
    void *bldg_types_raw = &gArenaWork_0845;
    const BhBldBuildingTypeHeight *bldg_types = bldg_types_raw;

    if (!(partner->flags & BH_BLD_ACTOR_FLAGS_MASK_6000)) {
        actor->flags = (actor->flags & ~BH_BLD_ACTOR_FLAG_BIT8) | BH_BLD_ACTOR_FLAG_BIT11;
        actor->home_x = partner->pos_x;
        actor->home_z = partner->pos_z;
        actor->home_y = (s16)(partner->pos_y + BH_BLD_RETURN_HEIGHT_OFFSET);
        return;
    }

    nearby_idx = WorldGrid_079(actor->pos_x, actor->pos_z, BH_BLD_NEARBY_ACTOR_KIND);
    if ((nearby_idx < BH_BLD_NEARBY_ACTOR_LIMIT) &&
        !(actors[nearby_idx].flags & BH_BLD_ACTOR_FLAG_BIT14)) {
        actor->target_idx_38 = nearby_idx;
        actor->alert_timer_3A = BH_BLD_ALERT_TIMER_INIT;
        actor->flags |= BH_BLD_ACTOR_FLAGS_MASK_4020;
    }

    target_bldg_idx = (u8)((u16)actors[actor->partner_idx].target_idx_38 & BH_BLD_ACTOR_INDEX_MASK);
    WorldGrid_062(actor_idx, target_bldg_idx);
    actor->home_y = (s16)(
        actor->home_y +
        bldg_types[bldg_type_ids[target_bldg_idx].type_id].height_offset +
        BH_BLD_HOME_Y_OFFSET
    );
}

void BuildingsAnd_034(u8 actor_idx) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    u8 idx = (u8)(actor_idx & BH_BLD_ACTOR_INDEX_MASK);
    BuildingsAndDoorsBhBldActor *actor = &actors[idx];
    s32 tile_changed = 0;

    if (((actor->pos_x >> BH_BLD_TILE_COORD_SHIFT) != (actor->prev_x_2E >> BH_BLD_TILE_COORD_SHIFT)) ||
        ((actor->pos_z >> BH_BLD_TILE_COORD_SHIFT) != (actor->prev_z_32 >> BH_BLD_TILE_COORD_SHIFT))) {
        tile_changed = 1;
    }

    BuildingsAnd_032(idx, tile_changed);
    WorldGrid_060(idx, &actor->move_yaw);
    if ((tile_changed != 0) && !(actor->flags & BH_BLD_ACTOR_FLAGS_MASK_2800)) {
        BuildingsAnd_033(idx);
    }
}

void BuildingsAnd_035(u8 actor_idx, s16 part_id) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BuildingsAndDoorsBhBldPart *parts = BhBld_GetParts();
    u8 idx = (u8)(actor_idx & BH_BLD_ACTOR_INDEX_MASK);
    BuildingsAndDoorsBhBldActor *actor = &actors[idx];

    if (actor->flags & BH_BLD_ACTOR_FLAG_BIT15) {
        s16 part_pair[2];
        s8 step_result;
        void *attack_fn_raw = CameraAnd_045;
        BhBldAttackStartFn attack_start_fn = attack_fn_raw;

        part_pair[0] = part_id;
        part_pair[1] = (s16)parts[part_id].child_c;
        step_result = WorldGrid_075(
            idx,
            BH_BLD_SEQ_PART_COUNT,
            BH_BLD_SEQ_END_FRAME,
            part_pair,
            &gGameData_0069
        );
        if (step_result == BH_BLD_SEQ_STEP_FIRE) {
            actor->cooldown = 0;
            if (attack_start_fn(idx, 0, BH_BLD_ATTACK_MODE_FLAGS) != 0) {
                if (gBhState_0004 == BH_BLD_ERA_1) {
                    actor->cooldown = BH_BLD_COOLDOWN_ERA1;
                } else {
                    actor->cooldown = BH_BLD_COOLDOWN_DEFAULT;
                }
            }
        }
        if (step_result == BH_BLD_SEQ_STEP_DONE) {
            actor->flags &= ~BH_BLD_ACTOR_FLAG_BIT15;
        }
    }
}

void BuildingsAnd_036(s32 actor_idx_arg) {
    BuildingsAndDoorsBhBldActor *actors = BhBld_GetActors();
    const BhBldActorType *actor_types = BhBld_GetActorTypes();
    const BuildingsAndDoorsBhBldPart *parts = BhBld_GetParts();
    u8 idx = (u8)(actor_idx_arg & BH_BLD_ACTOR_INDEX_MASK);
    BuildingsAndDoorsBhBldActor *actor = &actors[idx];
    s32 tile_changed = 0;
    s32 flags;
    s32 base_height;

    if (((actor->pos_x >> BH_BLD_TILE_COORD_SHIFT) != (actor->prev_x_2E >> BH_BLD_TILE_COORD_SHIFT)) ||
        ((actor->pos_z >> BH_BLD_TILE_COORD_SHIFT) != (actor->prev_z_32 >> BH_BLD_TILE_COORD_SHIFT))) {
        tile_changed = 1;
    }

    BuildingsAnd_032(idx, tile_changed);
    flags = actor->flags;
    if (flags & BH_BLD_ACTOR_FLAG_BIT12) {
        s8 part_a = parts[actor->root_part_idx].child_c;
        s8 part_b = parts[part_a].child_d;
        s8 part_c = parts[part_b].child_d;
        s8 part_d = parts[part_c].child_d;
        s16 tail_part = (s16)parts[part_d].child_d;
        s16 pitch_val = actor->pitch_0A;

        if (flags & BH_BLD_ACTOR_FLAG_BIT27) {
            base_height = BH_BLD_ATTACK_HEIGHT_OVERRIDE;
        } else {
            base_height = (s32)actor_types[actor->type_id].hover_height_58;
        }

        /* Binary checks ((s16)pitch_0A >= (s32)pitch_0A) || (flags_47 & 1), which is always true. */
        if (((s32)pitch_val >= (s32)actor->pitch_0A) || (actor->flags_47 & BH_BLD_FLAG47_BIT0)) {
            if (!(flags & BH_BLD_ACTOR_FLAG_BIT15)) {
                actor->flags = (flags | BH_BLD_ACTOR_FLAG_BIT15) & ~BH_BLD_ACTOR_FLAG_BIT12;
                actor->anim_step_36 = 0;
            }
        }
        BuildingsAnd_035(idx, tail_part);
    } else {
        base_height = (s32)actor_types[actor->type_id].hover_height_58;
        if (flags & BH_BLD_ACTOR_FLAGS_MASK_8004000) {
            if (actor->cooldown != 0) {
                actor->cooldown = (s16)(actor->cooldown - 1);
            } else if (CameraAnd_015((s32)idx, BH_BLD_CAM_RANGE_PARAM) != 0) {
                actor->flags |= BH_BLD_ACTOR_FLAG_BIT12;
            }
        } else if ((tile_changed != 0) && !(flags & BH_BLD_ACTOR_FLAGS_MASK_2800)) {
            BuildingsAnd_033(idx);
        }
    }

    WorldGrid_060(idx, &actor->rot_x_08);
    actor->rot_x_08 = (s16)(s32)((f64)actor->rot_x_08 * BH_BLD_ROT_X_DAMPING);
    actor->move_yaw = (s16)(actor->move_yaw + (actor->rot_x_08 / BH_BLD_MOVE_YAW_ROT_DIV));
    BuildingsAnd_026(idx, BuildingsAnd_025(idx, base_height, BH_BLD_TRAIL_PROBE_STEPS));
    BuildingsAnd_030(idx);
}
