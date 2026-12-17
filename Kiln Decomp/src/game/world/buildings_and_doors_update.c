/* Building-breach patrol actors, articulated ram/swing updates, collision damage, and waypoint spawning. */
#include "game_api.h"
#include "world/buildings_and_doors_update.h"

STATIC_ASSERT(sizeof(BhBdActorSlot) == 0x50, "BhBdActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBdPartNode) == 0x10, "BhBdPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBdActorType) == 0x68, "BhBdActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhBdVehicleType) == 0x70, "BhBdVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhBdWeaponDef) == 0x18, "BhBdWeaponDef must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhBdTriggerSlot) == 0x18, "BhBdTriggerSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhBdTilePair) == 2, "BhBdTilePair must be 2 bytes");

/* Converts a 32-bit N64 virtual address integer into a generic pointer without pointer casts. */
static void *BhBd_AddrToPtr(u32 addr) {
    BhBdAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Computes the XZ Chebyshev (L-infinity) distance between two world positions. */
static s32 BhBd_ChebyshevDistXZ(s16 x0, s16 z0, s16 x1, s16 z1) {
    s32 dx = x0 - x1;
    s32 dz = z0 - z1;
    s32 abs_dx = (dx < 0) ? -dx : dx;
    s32 abs_dz = (dz < 0) ? -dz : dz;

    return (abs_dz < abs_dx) ? abs_dx : abs_dz;
}

/* Computes normalized XZ direction components from a 16-bit fixed-point N64 angle. */
static void BhBd_UnitDirXZ(u16 angle, f32 *out_x, f32 *out_z) {
    *out_x = (f32)((f64)(f32)sins(angle) / BH_BD_TRIG_SCALE_F64);
    *out_z = (f32)(-((f64)(f32)coss(angle) / BH_BD_TRIG_SCALE_F64));
}

void BuildingsAnd_049(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];
    u8 linked_idx = actor->linked_idx;
    BhBdActorSlot *linked = &actors[linked_idx];

    if ((linked->flags & BH_BD_FLAG_ENGAGED) && (actor->flags & BH_BD_FLAG_ACTIVE_PATROL)) {
        linked->flags &= ~BH_BD_FLAG_ENGAGED;
        WorldGrid_062(linked_idx, (u8)actor->target_slot_38);
        linked->flags |= BH_BD_FLAG_RECOIL_ACTIVE;
    }
}

s32 BuildingsAnd_050(u8 actor_idx, s32 tile_radius) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];
    void *player_raw = BhBd_AddrToPtr(gBhState_0019);
    const BhBdPlayerView *player = player_raw;
    s32 dist = BhBd_ChebyshevDistXZ(actor->pos_x, actor->pos_z, player->pos_x, player->pos_z);

    if (dist < (tile_radius << BH_BD_TILE_SHIFT)) {
        if (!(actor->flags & BH_BD_FLAG_NEAR_PLAYER)) {
            WorldGrid_070(actor_idx);
            actor->flags = (actor->flags | BH_BD_FLAG_NEAR_ACTIVE_MASK) & ~BH_BD_FLAG_RECOIL_ACTIVE;
        }
        return 1;
    }

    if (actor->flags & BH_BD_FLAG_NEAR_PLAYER) {
        actor->flags &= ~BH_BD_FLAG_NEAR_ACTIVE_MASK;
    }
    return 0;
}

void BuildingsAnd_051(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[(u8)actor_idx];

    if (actor->flags & BH_BD_FLAG_ACTIVE_PATROL) {
        s32 dist = BhBd_ChebyshevDistXZ(actor->pos_x, actor->pos_z, actor->home_x, actor->home_z);

        if (dist < BH_BD_ENGAGE_HOME_DIST) {
            actor->flags |= BH_BD_FLAG_ENGAGED;
            return;
        }
    }
    actor->flags &= ~BH_BD_FLAG_ENGAGED;
}

s32 BuildingsAnd_052(u8 actor_idx, u8 check_home) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];

    if ((BuildingsAnd_024(actor_idx) == 0) && (BuildingsAnd_050(actor_idx, 1) == 0)) {
        BuildingsAnd_049(actor_idx);
        BuildingsAnd_048(actor_idx);
    }

    if (!(actor->flags & BH_BD_FLAG_ENGAGED) && (WorldGrid_060(actor_idx, &actor->base_yaw) != 0)) {
        return 1;
    }

    if (check_home != 0) {
        BuildingsAnd_051(actor_idx);
    }
    return 0;
}

void BuildingsAnd_053(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];

    actor->flags = (actor->flags & ~BH_BD_FLAG_ENGAGED) | BH_BD_FLAG_RECOIL_ACTIVE;
    actor->speed = 0;
    actor->state_timer = BH_BD_RECOIL_TIMER_INIT;
}

s32 BuildingsAnd_054(u8 actor_idx, s8 tile_x, s8 tile_z) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];
    void *parts_raw = &gArenaWork_0002;
    const BhBdPartNode *parts = parts_raw;
    const void *types_raw = &gArenaWork_0010;
    const BhBdActorType *actor_types = types_raw;
    const void *triggers_raw = &gBhState_0016;
    const BhBdTriggerSlot *triggers = triggers_raw;
    s16 child_part_idx = parts[actor->root_part_idx].child_c;
    s16 hit_result = VehiclePhysics_174(tile_x, tile_z);
    u8 building_idx = (u8)hit_result;
    s16 abs_speed;

    if (building_idx == BH_BD_INVALID_INDEX) {
        return 0;
    }

    abs_speed = (actor->speed < 0) ? (s16)(-actor->speed) : actor->speed;

    if (!(actor->flags & BH_BD_FLAG_NEAR_PLAYER)) {
        s32 impact = (actor_types[actor->type_id].impact_scale_52 * abs_speed) / BH_BD_IMPACT_DIVISOR;

        VehiclePhysics_154(building_idx, impact);
        if (actor->flags & BH_BD_FLAG_CHASE_MASK) {
            WaveAnd_062(actor_idx, BH_BD_SFX_IMPACT_BREACH);
        }
        if (actor->flags & BH_BD_FLAG_CHASE_MASK) {
            const BhBdPartNode *part = &parts[child_part_idx];
            f32 dir_x;
            f32 dir_z;
            s32 world_x;
            s32 world_y;
            s32 world_z;
            s16 wx;
            s16 wy;
            s16 wz;
            s16 ground_y;

            BhBd_UnitDirXZ((u16)(actor->yaw - BH_BD_QUARTER_TURN), &dir_x, &dir_z);
            WeaponsAnd_070(&actor->pos_x, part->pos_x, part->pos_y,
                           (s16)(part->pos_z + BH_BD_MUZZLE_Z_OFFSET),
                           &world_x, &world_y, &world_z);
            wx = (s16)world_x;
            wy = (s16)world_y;
            wz = (s16)world_z;

            DestructiblesAnd_027(wx, wy, wz, BH_BD_DESTRUCT_DEBRIS_PARAM);
            ground_y = (s16)((PlayerControl_012(wx, wz) >> BH_BD_TILE_SHIFT) + BH_BD_DESTRUCT_CRATER_Y_ADD);
            DestructiblesAnd_031(wx, ground_y, wz, BH_BD_DESTRUCT_CRATER_RAD, BH_BD_DESTRUCT_CRATER_DEPTH);
            HudAnd_011(wx, wy, wz,
                       (s8)(s32)(dir_x * BH_BD_DIR_BYTE_SCALE_F32),
                       BH_BD_HUD_FX_VEL_Y,
                       (s8)(s32)(dir_z * BH_BD_DIR_BYTE_SCALE_F32),
                       BH_BD_HUD_FX_SIZE_A, BH_BD_HUD_FX_ALPHA_FULL, BH_BD_HUD_FX_LIFE_A,
                       BH_BD_HUD_FX_GRAV_A, BH_BD_HUD_FX_ALPHA_FULL, BH_BD_HUD_FX_ALPHA_FULL,
                       BH_BD_HUD_FX_ALPHA_HALF);
            DestructiblesAnd_028(wx, wy, wz, BH_BD_BLAST_FX_ARG, BH_BD_BLAST_FX_COUNT_A,
                                 BH_BD_BLAST_FX_COUNT_B, BH_BD_BLAST_FX_PARAM_C,
                                 BH_BD_BLAST_FX_PARAM_D, BH_BD_BLAST_FX_RGB,
                                 BH_BD_BLAST_FX_RGB, BH_BD_BLAST_FX_RGB);
            WaveAnd_046(wx, wy, wz, BH_BD_WAVE_BLAST_RADIUS_F32);
        }
    }

    actor->flags &= ~BH_BD_FLAG_ENGAGED;
    if (!(actor->flags & BH_BD_FLAG_NEAR_PLAYER)) {
        if (((triggers[building_idx].flags >> BH_BD_TRIGGER_SHIFT) & BH_BD_TRIGGER_BLOCKED_MASK) == 0U) {
            actors[actor->linked_idx].target_slot_38 = (s16)building_idx;
        }
        actor->flags &= ~BH_BD_FLAG_ACTIVE_PATROL;
    }

    BuildingsAnd_053(actor_idx);
    return 1;
}

void BuildingsAnd_055(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];
    const void *types_raw = &gArenaWork_0010;
    const BhBdActorType *actor_types = types_raw;
    const BhBdActorType *actor_type = &actor_types[actor->type_id];
    s16 target_speed = actor_type->move_speed_40;
    s32 cur_tile_x = actor->pos_x >> BH_BD_TILE_SHIFT;
    s32 cur_tile_z = actor->pos_z >> BH_BD_TILE_SHIFT;
    u8 moved_tile = 0U;
    u32 flags;

    if ((cur_tile_x != (actor->prev_x >> BH_BD_TILE_SHIFT)) ||
        (cur_tile_z != (actor->prev_z >> BH_BD_TILE_SHIFT))) {
        moved_tile = 1U;
    }

    BuildingsAnd_052(actor_idx, moved_tile);
    if (moved_tile != 0U) {
        s8 tile_x = (s8)cur_tile_x;
        s8 tile_z = (s8)cur_tile_z;

        if (TerrainCollision_117(tile_x, tile_z, BH_BD_TERRAIN_MASK) != 0) {
            BuildingsAnd_054(actor_idx, tile_x, tile_z);
        }
    }

    flags = actor->flags;
    if (!(flags & BH_BD_FLAG_NEAR_PLAYER)) {
        if ((flags & BH_BD_FLAG_ENGAGED) && !(flags & BH_BD_FLAG_RECOIL_ACTIVE)) {
            target_speed = BH_BD_SPEED_ENGAGED;
            if (((actor_idx & BH_BD_PLAYER_ACTOR_MASK) == (gBhState_0017 & BH_BD_PLAYER_ACTOR_MASK)) &&
                (TerrainCollision_117((s8)(actor->home_x >> BH_BD_TILE_SHIFT),
                                      (s8)(actor->home_z >> BH_BD_TILE_SHIFT),
                                      BH_BD_TERRAIN_MASK) == 0)) {
                actor->flags &= ~BH_BD_FLAG_ENGAGE_ACTIVE;
            }
        } else if (flags & BH_BD_FLAG_RECOIL_ACTIVE) {
            target_speed = BH_BD_SPEED_RECOIL_BACK;
            actor->state_timer = (s16)(actor->state_timer - BH_BD_RECOIL_TIMER_DEC);
            if (actor->state_timer <= 0) {
                actor->flags &= ~BH_BD_FLAG_RECOIL_ACTIVE;
            }
        }
    }

    if (actor->speed < target_speed) {
        actor->speed = (s16)(actor->speed + (actor_type->accel_3E * BH_BD_SPEED_ACCEL_MULT));
    } else if (target_speed < actor->speed) {
        actor->speed = (s16)(actor->speed - (actor_type->accel_3E * BH_BD_SPEED_ACCEL_MULT));
    }
}

void BuildingsAnd_056(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];
    const void *types_raw = &gArenaWork_0010;
    const BhBdActorType *actor_types = types_raw;
    const BhBdActorType *actor_type = &actor_types[actor->type_id];
    void *parts_raw = &gArenaWork_0002;
    BhBdPartNode *parts = parts_raw;
    const void *veh_types_raw = &gArenaWork_0017;
    const BhBdVehicleType *veh_types = veh_types_raw;
    const void *weapons_raw = &gGameData_0348;
    const BhBdWeaponDef *weapon_defs = weapons_raw;
    void *player_raw = BhBd_AddrToPtr(gBhState_0019);
    const BhBdPlayerView *player = player_raw;

    s16 child_a_idx = (s16)parts[actor->root_part_idx].child_c;
    BhBdPartNode *part_a = &parts[child_a_idx];
    BhBdPartNode *part_b = &parts[part_a->child_c];
    s16 part_d_idx = (s16)parts[part_b->child_d].child_d;
    s16 target_speed = actor_type->move_speed_40;
    u8 moved_tile = 0U;
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s32 blocked;
    s32 ambient_mod;

    WeaponsAnd_070(&actor->pos_x,
                   part_a->pos_x,
                   (s16)((part_b->pos_y + part_a->pos_y) - BH_BD_OFFSET_Y_ADJUST),
                   (s16)(part_b->pos_z + part_a->pos_z + BH_BD_OFFSET_Z_ADJUST),
                   &world_x, &world_y, &world_z);

    if (part_d_idx != -1) {
        s16 sibling_idx = (s16)parts[part_d_idx].child_d;

        BuildingsAnd_043(part_d_idx, BH_BD_PART_TIMER_CHILD);
        BuildingsAnd_043(sibling_idx, BH_BD_PART_TIMER_CHILD);
    }
    BuildingsAnd_043(child_a_idx, BH_BD_PART_TIMER_ROOT);

    if (((actor->prev_x >> BH_BD_TILE_SHIFT) != (actor->pos_x >> BH_BD_TILE_SHIFT)) ||
        ((actor->prev_z >> BH_BD_TILE_SHIFT) != (actor->pos_z >> BH_BD_TILE_SHIFT))) {
        moved_tile = 1U;
    }
    blocked = BuildingsAnd_052(actor_idx, moved_tile);

    if (!(actor->flags & BH_BD_FLAG_RECOIL_ACTIVE)) {
        if ((actor->status_flags & BH_BD_STATUS_RAM_IMPACT) &&
            (BuildingsAnd_054(actor_idx, actor->hit_tile_x, actor->hit_tile_z) != 0)) {
            target_speed = 0;
            actor->status_flags &= BH_BD_STATUS_CLEAR_RAM_MASK;
        }

        if (actor->status_flags & BH_BD_STATUS_VEHICLE_HIT) {
            actor->status_flags &= BH_BD_STATUS_CLEAR_VEH_MASK;
            target_speed = 0;

            if ((player->vehicle_flag != 0U) && (actor->speed > 0)) {
                u16 armor = veh_types[player->vehicle_flag].armor_32;
                f32 dmg_scale;
                f32 dir_x;
                f32 dir_z;
                s16 damage;

                WaveAnd_062(actor_idx, BH_BD_SFX_VEHICLE_CRUSH);
                if (armor >= BH_BD_ARMOR_CLAMP_LIMIT) {
                    armor = BH_BD_ARMOR_CLAMP_MAX;
                }
                dmg_scale = (f32)(1.0 - (f64)((f32)armor / BH_BD_ARMOR_DIVISOR_F32)) *
                            ((f32)actor->speed / BH_BD_SPEED_NORM_F32);
                damage = (s16)(s32)((f32)weapon_defs[actor_type->weapon_idx_1C].damage_02 * dmg_scale);

                WeaponsAnd_046(player_raw, damage, actor->pos_x, actor->pos_z);
                WeaponsAnd_069(player_raw, actor->yaw,
                               (s16)(s32)((f64)dmg_scale * BH_BD_KNOCKBACK_A_F64),
                               (s16)(s32)((f64)dmg_scale * BH_BD_KNOCKBACK_B_F64));
                BhBd_UnitDirXZ((u16)(actor->yaw + BH_BD_QUARTER_TURN), &dir_x, &dir_z);
                HudAnd_011(player->pos_x, player->pos_y, player->pos_z,
                           (s8)(s32)(dir_x * BH_BD_DIR_BYTE_SCALE_F32),
                           BH_BD_HUD_FX_VEL_Y,
                           (s8)(s32)(dir_z * BH_BD_DIR_BYTE_SCALE_F32),
                           BH_BD_HUD_FX_SIZE_A, BH_BD_HUD_FX_ALPHA_FULL, BH_BD_HUD_FX_LIFE_B,
                           BH_BD_HUD_FX_LIFE_B, BH_BD_HUD_FX_ALPHA_FULL, BH_BD_HUD_FX_ALPHA_FULL,
                           BH_BD_HUD_FX_COLOR_BLUE);
            }

            BuildingsAnd_053(actor_idx);
            if (actor->cooldown != 0) {
                actor->cooldown = (s16)(actor->cooldown - 1);
            }
        }

        if (actor->flags & BH_BD_FLAG_ENGAGED) {
            target_speed = BH_BD_SPEED_SPECIAL_ENGAGED;
            if (!(actor->flags & BH_BD_FLAG_NEAR_PLAYER) &&
                ((actor_idx & BH_BD_FRAME_MOD_MASK) == (gBhState_0017 & BH_BD_FRAME_MOD_MASK)) &&
                (TerrainCollision_117((s8)(actor->home_x >> BH_BD_TILE_SHIFT),
                                      (s8)(actor->home_z >> BH_BD_TILE_SHIFT),
                                      BH_BD_TERRAIN_MASK) == 0)) {
                actor->flags &= ~BH_BD_FLAG_ENGAGE_ACTIVE;
            }
            if (actor->status_flags & BH_BD_STATUS_COLLIDED) {
                actor->flags &= ~BH_BD_FLAG_ENGAGE_ACTIVE;
            }
        }
    } else {
        s8 joint_sib_idx;
        s16 timer;

        actor->state_timer = (s16)(actor->state_timer - 1);
        if (part_a->child_c != -1) {
            part_b = &parts[part_a->child_c];
        }
        timer = actor->state_timer;
        joint_sib_idx = part_b->child_d;

        if (timer < BH_BD_SWING_PHASE_SPLIT) {
            target_speed = BH_BD_SPEED_RECOIL_BACK;
            if ((timer <= 0) || (actor->status_flags & BH_BD_STATUS_COLLIDED)) {
                actor->flags &= ~BH_BD_FLAG_RECOIL_ACTIVE;
                actor->status_flags &= BH_BD_STATUS_CLEAR_RAM_MASK;
            }
            part_a->angle_06 = (u16)(s16)(s32)(
                ((f64)(f32)sins((u16)(actor->state_timer * BH_BD_SWING_ANGLE_STEP)) / BH_BD_TRIG_SCALE_F64) *
                BH_BD_SWING_AMP_F64);
        } else {
            target_speed = 0;
            if ((player->vehicle_flag == 0U) && (actor->flags & BH_BD_FLAG_NEAR_PLAYER)) {
                f32 swing_rad = (f32)(((f64)(timer - BH_BD_SWING_PHASE_SPLIT) * BH_BD_SWING_PERIOD_RAD_F64) /
                                      BH_BD_SWING_PERIOD_DIV_F64);
                s16 cur_timer = actor->state_timer;
                s16 swing_pos = (s16)(s32)(cosf(swing_rad) * (f32)(cur_timer * BH_BD_SWING_TORQUE_MULT));
                s16 swing_neg = (s16)(-swing_pos);

                if (swing_neg >= swing_pos) {
                    s16 flipped = (s16)(swing_pos * -1);

                    swing_pos = flipped;
                    swing_neg = (s16)(-flipped);
                }

                part_b->angle_06 = (u16)swing_neg;
                parts[joint_sib_idx].angle_06 = (u16)swing_pos;

                if ((swing_neg == 0) && (cur_timer != BH_BD_SWING_PEAK_SKIP_FRAME)) {
                    WaveAnd_062(actor_idx, BH_BD_SFX_SWING_WHOOSH);
                    if ((CameraAnd_013(player_raw, &actor->pos_x) < BH_BD_CAM_NEAR_DIST) &&
                        (CameraAnd_014(actor_idx, BH_BD_CAM_VIS_MASK) != 0)) {
                        actor->cooldown = 0;
                        WeaponsAnd_046(player_raw, BH_BD_SLAM_DAMAGE, actor->pos_x, actor->pos_z);
                        WaveAnd_062(actor_idx, BH_BD_SFX_SLAM_NEAR);
                    }
                }

                if (((actor->state_timer + BH_BD_SMOKE_INTERVAL_PHASE) % BH_BD_SMOKE_INTERVAL_MOD) == 0) {
                    f32 dir_x;
                    f32 dir_z;

                    BhBd_UnitDirXZ((u16)(actor->yaw + BH_BD_QUARTER_TURN), &dir_x, &dir_z);
                    HudAnd_033((s16)world_x, (s16)world_y, (s16)world_z,
                               (s8)(s32)(dir_x * BH_BD_DIR_BYTE_SCALE_F32),
                               0,
                               (s8)(s32)(dir_z * BH_BD_DIR_BYTE_SCALE_F32),
                               BH_BD_HUD_FX_SCALE_SWING, BH_BD_HUD_FX_KIND_PUFF, BH_BD_HUD_FX_LIFE_SWING,
                               BH_BD_HUD_FX_ALPHA_FULL, BH_BD_HUD_FX_COLOR_G, BH_BD_HUD_FX_ALPHA_FULL,
                               0U, BH_BD_HUD_FX_ALPHA_PUFF);
                }
            }
        }
    }

    ambient_mod = (Core_Routine_037() % BH_BD_AMBIENT_RAND_MOD) + (s32)BH_BD_AMBIENT_RAND_BASE;
    if ((gBhState_0017 % (u32)ambient_mod) == 0U) {
        HudAnd_033((s16)world_x, (s16)world_y, (s16)world_z,
                   0, 0, 0,
                   BH_BD_HUD_FX_SCALE_IDLE, BH_BD_HUD_FX_KIND_PUFF, BH_BD_HUD_FX_LIFE_IDLE,
                   BH_BD_HUD_FX_ALPHA_FULL, BH_BD_HUD_FX_COLOR_G, BH_BD_HUD_FX_ALPHA_FULL,
                   0U, BH_BD_HUD_FX_ALPHA_PUFF);
    }

    if ((blocked != 0) && (target_speed > 0)) {
        target_speed = 0;
    }

    if (actor->speed < target_speed) {
        actor->speed = (s16)(actor->speed + actor_type->accel_3E);
        if (target_speed < actor->speed) {
            actor->speed = target_speed;
        }
    } else if (target_speed < actor->speed) {
        actor->speed = (s16)(actor->speed - actor_type->accel_3E);
        if (actor->speed < target_speed) {
            actor->speed = target_speed;
        }
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

s32 BuildingsAnd_057(s16 pos_x, s16 pos_z, s32 spawn_param) {
    u8 actor_idx = WorldGrid_016(BH_BD_SPAWN_KIND_DEFAULT);

    if (actor_idx != BH_BD_INVALID_INDEX) {
        void *actors_raw = &gBhState_0007;
        BhBdActorSlot *actors = actors_raw;
        BhBdActorSlot *actor = &actors[actor_idx];

        actor->flags = (actor->flags & ~BH_BD_FLAG_NEAR_PLAYER) | BH_BD_FLAG_RECOIL_ACTIVE;
        actor->pos_x = pos_x;
        actor->pos_z = pos_z;
        actor->spawn_param = (s8)spawn_param;
    }
    return actor_idx;
}

void BuildingsAnd_058(void) {
    const void *start_raw = &gGameData_0075;
    const void *end_raw = &gGameData_0076;
    const BhBdTilePair *entry = start_raw;
    const BhBdTilePair *end_entry = end_raw;
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;

    do {
        u8 actor_idx = (u8)BuildingsAnd_057((s16)(entry->tile_x << BH_BD_TILE_SHIFT),
                                            (s16)(entry->tile_z << BH_BD_TILE_SHIFT),
                                            BH_BD_SPAWN_PARAM_DEFAULT);

        if (actor_idx != BH_BD_INVALID_INDEX) {
            BhBdActorSlot *actor = &actors[actor_idx];

            gBhState_0430 += 1;
            actor->path_step = 0U;
            actor->target_slot_38 = BH_BD_DEFAULT_GRID_TARGET;
            actor->flags |= BH_BD_FLAG_WAYPOINT_PATH;
            BuildingsAnd_059(actor_idx);
        }
        entry++;
    } while (entry != end_entry);
}

void BuildingsAnd_059(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];
    const void *waypoints_raw = &gGameData_0077;
    const BhBdTilePair *waypoints = waypoints_raw;
    u8 step = actor->path_step;
    s8 tile_x = waypoints[step].tile_x;
    s8 tile_z = waypoints[step].tile_z;

    if ((tile_x == 0) && (tile_z == 0)) {
        actor->flags &= ~BH_BD_FLAG_WAYPOINT_PATH;
    }
    actor->home_x = (s16)((tile_x << BH_BD_TILE_SHIFT) + BH_BD_TILE_CENTER_OFFSET);
    actor->home_z = (s16)((tile_z << BH_BD_TILE_SHIFT) + BH_BD_TILE_CENTER_OFFSET);
    actor->path_step = (u8)(step + 1U);
}

void BuildingsAnd_060(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhBdActorSlot *actors = actors_raw;
    BhBdActorSlot *actor = &actors[actor_idx];
    s32 dist = BhBd_ChebyshevDistXZ(actor->pos_x, actor->pos_z, actor->home_x, actor->home_z);
    u32 flags = actor->flags;

    if (flags & BH_BD_FLAG_WAYPOINT_PATH) {
        if (dist < BH_BD_PATROL_WAYPOINT_DIST) {
            BuildingsAnd_059(actor_idx);
            if (!(actor->flags & BH_BD_FLAG_WAYPOINT_PATH) && (actor->flags & BH_BD_FLAG_RECOIL_ACTIVE)) {
                WorldGrid_062(actor_idx, (u8)actor->target_slot_38);
            }
        }
        return;
    }

    if ((flags & BH_BD_FLAG_ACTIVE_PATROL) && (dist < BH_BD_APPROACH_ENTER_DIST)) {
        actor->flags = (flags & ~BH_BD_FLAG_ACTIVE_PATROL) | BH_BD_FLAG_ALERT_APPROACH;
        return;
    }

    if (flags & BH_BD_FLAG_APPROACHING) {
        if (dist >= BH_BD_APPROACH_EXIT_DIST) {
            actor->flags = (flags & ~BH_BD_FLAG_ALERT_APPROACH) | BH_BD_FLAG_ACTIVE_PATROL;
            return;
        }
        if ((dist < BH_BD_BREACH_DIST) && (actor->alert_state == 0)) {
            u32 next_flags = (flags & ~BH_BD_FLAG_ALERT_APPROACH) | BH_BD_FLAG_BREACH_SET_MASK;

            actor->flags = next_flags;
            actor->state_timer = BH_BD_BREACH_TIMER_INIT;
            actor->timer_10 = BH_BD_BREACH_AUX_TIMER;
            if (next_flags & BH_BD_FLAG_CHASE_MASK) {
                WaveAnd_062(actor_idx, BH_BD_SFX_BREACH_WARN);
            }
        }
    }
}
