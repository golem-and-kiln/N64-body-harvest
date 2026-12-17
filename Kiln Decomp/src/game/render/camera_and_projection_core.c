/* Actor obstacle/building steering probes, terrain tile detouring, wander target selection, and entity separation physics. */
#include "game_api.h"
#include "render/camera_and_projection_core.h"

STATIC_ASSERT(sizeof(BhCamActorSlot) == 0x50, "BhCamActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamActorType) == 0x68, "BhCamActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCamVehicleType) == 0x70, "BhCamVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhCamBuildingSlot) == 0x18, "BhCamBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCamSpanPair) == 4, "BhCamSpanPair must be 4 bytes");
STATIC_ASSERT(sizeof(BhCamObstacleSlot) == 0x50, "BhCamObstacleSlot must be 0x50 bytes");
STATIC_ASSERT(offsetof(BhCamActorSlot, mode_tag_0D) == 0x0D, "BhCamActorSlot.mode_tag_0D must be at 0x0D");
STATIC_ASSERT(offsetof(BhCamActorSlot, type_id) == 0x1A, "BhCamActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhCamActorSlot, flags_20) == 0x20, "BhCamActorSlot.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(BhCamActorSlot, desired_yaw_2A) == 0x2A, "BhCamActorSlot.desired_yaw_2A must be at 0x2A");
STATIC_ASSERT(offsetof(BhCamActorSlot, state_47) == 0x47, "BhCamActorSlot.state_47 must be at 0x47");
STATIC_ASSERT(offsetof(BhCamActorSlot, block_building_4A) == 0x4A, "BhCamActorSlot.block_building_4A must be at 0x4A");
STATIC_ASSERT(offsetof(BhCamActorType, radius_0C) == 0x0C, "BhCamActorType.radius_0C must be at 0x0C");
STATIC_ASSERT(offsetof(BhCamActorType, speed_scale_32) == 0x32, "BhCamActorType.speed_scale_32 must be at 0x32");
STATIC_ASSERT(offsetof(BhCamActorType, turn_rate_40) == 0x40, "BhCamActorType.turn_rate_40 must be at 0x40");
STATIC_ASSERT(offsetof(BhCamActorType, flags_54) == 0x54, "BhCamActorType.flags_54 must be at 0x54");
STATIC_ASSERT(offsetof(BhCamActorType, height_58) == 0x58, "BhCamActorType.height_58 must be at 0x58");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *Cam_AddrToPtr(u32 addr) {
    BhCamAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 Cam_PtrToAddr(void *ptr) {
    BhCamAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the actor slot array at gBhState_0007. */
static BhCamActorSlot *Cam_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhCamActorType *Cam_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static const BhCamVehicleType *Cam_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the base pointer to the 0x18-byte building slot table at gBhState_0015. */
static const BhCamBuildingSlot *Cam_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Computes a world coordinate displaced along an axis using fixed-point 16-bit trig. */
static s32 Cam_DisplaceTrig(s16 origin, f64 radius, s16 trig_val) {
    return (s32)((((f64)(f32)trig_val / BH_CAM_TRIG_SCALE_D) * radius) + (f64)origin);
}

/* Updates the running angular min/max span for obstacle blocking probes. */
static void Cam_UpdateBlockedArc(s16 cur_lo, s16 cur_hi, s32 *has_hit, s16 *min_yaw, s16 *max_yaw) {
    s16 cmp_hi;

    if (*has_hit == 0) {
        *has_hit = 1;
        *min_yaw = cur_lo;
        *max_yaw = cur_lo;
        cmp_hi = (s16)(cur_hi - *min_yaw);
    } else if ((s16)(cur_lo - *min_yaw) < 0) {
        *min_yaw = cur_lo;
        cmp_hi = (s16)(cur_hi - *min_yaw);
    } else {
        cmp_hi = (s16)(cur_hi - *min_yaw);
        if ((s16)(cur_lo - *max_yaw) > 0) {
            *max_yaw = cur_lo;
        }
    }

    if (cmp_hi < 0) {
        *min_yaw = cur_hi;
    } else if ((s16)(cur_hi - *max_yaw) > 0) {
        *max_yaw = cur_hi;
    }
}

s32 CameraAnd_001(u8 actor_idx, s16 *out_min_yaw, s16 *out_max_yaw, u8 *out_bld) {
    BhCamActorSlot *actors = Cam_GetActors();
    BhCamActorSlot *actor = &actors[actor_idx];
    const BhCamActorType *actor_types = Cam_GetActorTypes();
    const BhCamBuildingSlot *buildings = Cam_GetBuildings();
    u8 type_id = actor->type_id;
    u8 bld_block = BH_CAM_INVALID_BLD_U8;
    u8 last_hit_bld = BH_CAM_INVALID_BLD_U8;
    u8 probe_bld = BH_CAM_INVALID_BLD_U8;
    s16 target_yaw = actor->move_yaw;
    s16 min_angle = 0;
    s16 max_angle = 0;
    s16 refined_min;
    s16 refined_max;
    s32 near_count = 0;
    s32 hit_count = 0;
    s32 dir_idx;
    s32 step_idx;
    f64 probe_radius = (f64)actor_types[type_id].radius_0C;

    if (actor->speed_fixed < 0) {
        target_yaw = (s16)(target_yaw + BH_CAM_ANGLE_HALF_TURN);
    }

    for (dir_idx = 0; dir_idx < BH_CAM_PROBE_DIR_COUNT; dir_idx++) {
        s16 probe_angle = (s16)(dir_idx << BH_CAM_PROBE_ANGLE_SHIFT);
        u16 angle_u16 = (u16)probe_angle;
        s32 probe_x = Cam_DisplaceTrig(actor->pos_x, probe_radius, coss(angle_u16));
        s32 probe_z = Cam_DisplaceTrig(actor->pos_z, probe_radius, sins(angle_u16));

        if (WorldGrid_091((s16)probe_x, (s16)probe_z, actor_idx, &probe_bld) != 0) {
            if ((probe_bld != BH_CAM_INVALID_BLD_U8) &&
                (WorldGrid_089(actor_idx, buildings[probe_bld].slot_02) == 0) &&
                ((type_id != BH_CAM_ACTOR_TYPE_16) ||
                 ((buildings[probe_bld].type_06 != gArenaWork_0685) &&
                  (buildings[probe_bld].type_06 != BH_CAM_BLD_TYPE_1F)))) {
                bld_block = probe_bld;
                continue;
            }

            {
                s16 delta_yaw = (s16)(probe_angle - target_yaw);
                s16 abs_delta = (delta_yaw < 0) ? (s16)(-delta_yaw) : delta_yaw;

                actor->grid_x_28 = (s8)(probe_x >> BH_CAM_TILE_SHIFT);
                actor->grid_z_29 = (s8)(probe_z >> BH_CAM_TILE_SHIFT);
                last_hit_bld = probe_bld;

                if (abs_delta < BH_CAM_ANGLE_QUARTER_TURN) {
                    near_count += 1;
                }

                if (hit_count == 0) {
                    min_angle = probe_angle;
                    max_angle = probe_angle;
                    hit_count += 1;
                } else if ((s16)(probe_angle - min_angle) < 0) {
                    min_angle = probe_angle;
                    break;
                } else {
                    max_angle = probe_angle;
                    hit_count += 1;
                }
            }
        }
    }

    if (bld_block != BH_CAM_INVALID_BLD_U8) {
        actor->flags_20 |= BH_CAM_ACT_FLAG_BLD_BLOCKED;
        actor->block_building_4A = bld_block;
    } else {
        actor->flags_20 &= ~BH_CAM_ACT_FLAG_BLD_BLOCKED;
    }

    if (near_count == 0) {
        if (hit_count != 0) {
            actor->timer_34 = BH_CAM_FALLBACK_TIMER;
            actor->state_47 = (u8)(actor->state_47 | BH_CAM_STATE_INIT_DONE);
            actor->desired_yaw_2A = actor->move_yaw;
        }
        actor->grid_x_28 = -1;
        actor->grid_z_29 = -1;
        return 0;
    }

    refined_min = min_angle;
    refined_max = max_angle;

    for (step_idx = 1; step_idx < BH_CAM_PROBE_DIR_COUNT; step_idx++) {
        s32 step_offset = step_idx << BH_CAM_FINE_ANGLE_SHIFT;
        s16 cand_min = (s16)(min_angle - step_offset);
        u16 min_u16 = (u16)cand_min;
        s32 min_x = Cam_DisplaceTrig(actor->pos_x, probe_radius, coss(min_u16));
        s32 min_z = Cam_DisplaceTrig(actor->pos_z, probe_radius, sins(min_u16));
        s16 cand_max;
        u16 max_u16;
        s32 max_x;
        s32 max_z;

        if ((WorldGrid_091((s16)min_x, (s16)min_z, actor_idx, &probe_bld) != 0) &&
            ((probe_bld == BH_CAM_INVALID_BLD_U8) ||
             (WorldGrid_089(actor_idx, buildings[probe_bld].slot_02) != 0))) {
            refined_min = cand_min;
        }

        cand_max = (s16)(max_angle + step_offset);
        max_u16 = (u16)cand_max;
        max_x = Cam_DisplaceTrig(actor->pos_x, probe_radius, coss(max_u16));
        max_z = Cam_DisplaceTrig(actor->pos_z, probe_radius, sins(max_u16));

        if ((WorldGrid_091((s16)max_x, (s16)max_z, actor_idx, &probe_bld) != 0) &&
            ((probe_bld == BH_CAM_INVALID_BLD_U8) ||
             (WorldGrid_089(actor_idx, buildings[probe_bld].slot_02) != 0))) {
            refined_max = cand_max;
        }
    }

    *out_min_yaw = (s16)(refined_min - BH_CAM_FINE_ANGLE_PAD);
    *out_max_yaw = (s16)(refined_max + BH_CAM_FINE_ANGLE_PAD);
    *out_bld = last_hit_bld;
    return 1;
}

s32 CameraAnd_002(s32 actor_idx_in, s16 *out_min_yaw, s16 *out_max_yaw) {
    s32 actor_idx = actor_idx_in & 0xFF;
    BhCamActorSlot *actors = Cam_GetActors();
    BhCamActorSlot *actor = &actors[actor_idx];
    void *actor_words_raw = actor;
    s16 *actor_words = actor_words_raw;
    const BhCamActorType *actor_types = Cam_GetActorTypes();
    const BhCamActorType *atype = &actor_types[actor->type_id];
    void *prop_rad_raw = &gGameData_0031;
    const s16 *prop_rad_tbl = prop_rad_raw;
    void *prop_ht_raw = &gGameData_0029;
    const s16 *prop_ht_tbl = prop_ht_raw;
    void *span_x_raw = &gGameData_0341;
    const BhCamSpanPair *span_x_tbl = span_x_raw;
    void *span_z_raw = &gGameData_0342;
    const BhCamSpanPair *span_z_tbl = span_z_raw;
    void *obs_pool_raw = &gArenaWork_0851;
    BhCamObstacleSlot *obs_pool = obs_pool_raw;
    s16 base_tile_x = (s16)((actor->pos_x >> BH_CAM_TILE_SHIFT) - 1);
    s16 base_tile_z = (s16)((actor->pos_z >> BH_CAM_TILE_SHIFT) - 1);
    s16 actor_radius = atype->radius_0C;
    s16 speed = actor->speed_fixed;
    s16 abs_speed = (speed < 0) ? (s16)(-speed) : speed;
    s32 speed_product = (s32)atype->speed_scale_32 * (s32)abs_speed;
    s32 sector_mask = WorldGrid_081(actor_idx, 0, 0U);
    s32 grid_bit = 1;
    s32 has_hit = 0;
    s16 min_yaw = 0;
    s16 max_yaw = 0;
    s16 cur_lo = 0;
    s16 cur_hi = 0;
    s32 dz;

    for (dz = 0; dz < BH_CAM_GRID_SCAN_DIM; dz++) {
        s32 dx;

        for (dx = 0; dx < BH_CAM_GRID_SCAN_DIM; dx++, grid_bit <<= 1) {
            s16 tile_x;
            s16 tile_z;
            u16 packed_cell;
            s32 cell_idx;

            if ((sector_mask & grid_bit) == 0) {
                continue;
            }

            tile_x = (s16)(base_tile_x + dx);
            tile_z = (s16)(base_tile_z + dz);
            packed_cell = WorldGrid_001(tile_x, tile_z);
            cell_idx = 0;

            while (packed_cell != 0U) {
                s32 prop_type = (s32)(packed_cell & 0xFU);
                s32 era_prop_idx = (gBhState_0004 * BH_CAM_ERA_PROP_STRIDE) + prop_type;
                s16 prop_radius = prop_rad_tbl[era_prop_idx];
                s32 blocked = 0;

                if (prop_type < BH_CAM_PROP_BILLBOARD_MIN) {
                    s16 cx = (s16)((tile_x << BH_CAM_TILE_SHIFT) + ((cell_idx & 1) << 7) + BH_CAM_SUBCELL_QUARTER);
                    s16 cz = (s16)((tile_z << BH_CAM_TILE_SHIFT) + (((cell_idx >> 1) & 1) << 7) + BH_CAM_SUBCELL_QUARTER);
                    s32 dx_c = (s32)cx - (s32)actor->pos_x;
                    s32 dz_c = (s32)cz - (s32)actor->pos_z;
                    s32 comb_rad = (s32)actor_radius + (s32)prop_radius;
                    s32 prop_top = (s32)prop_ht_tbl[era_prop_idx] + (PlayerControl_012(cx, cz) >> BH_CAM_TILE_SHIFT);

                    if ((((dx_c * dx_c) + (dz_c * dz_c)) < (comb_rad * comb_rad)) &&
                        ((s32)actor->pos_y < prop_top)) {
                        if (((speed_product >= BH_CAM_SPEED_PROD_LIMIT) ||
                             ((s32)atype->speed_scale_32 >= BH_CAM_SPEED_SCALE_LIMIT)) &&
                            (WorldGrid_007(cx, cz, (u16)Core_Routine_035((f32)dx_c, (f32)dz_c), 0) != 0)) {
                            actor->speed_fixed = 0;
                        } else {
                            cur_lo = Core_Routine_035((f32)dx_c, (f32)dz_c);
                            cur_hi = cur_lo;
                            blocked = 1;
                        }
                    }
                } else {
                    s16 world_tile_x = (s16)((s8)tile_x << BH_CAM_TILE_SHIFT);
                    s16 world_tile_z = (s16)((s8)tile_z << BH_CAM_TILE_SHIFT);
                    s16 x0 = (s16)(span_x_tbl[cell_idx].start + world_tile_x);
                    s16 z0 = (s16)(span_z_tbl[cell_idx].start + world_tile_z);
                    s16 x1 = (s16)(span_x_tbl[cell_idx].end + world_tile_x);
                    s16 z1 = (s16)(span_z_tbl[cell_idx].end + world_tile_z);
                    s32 dx_0 = (s32)x0 - (s32)actor->pos_x;
                    s32 dz_0 = (s32)z0 - (s32)actor->pos_z;
                    s32 comb_rad = (s32)actor_radius + (s32)prop_radius;
                    s32 comb_rad_sq = comb_rad * comb_rad;
                    s32 prop_top_0 = (s32)prop_ht_tbl[era_prop_idx] + (PlayerControl_012(x0, z0) >> BH_CAM_TILE_SHIFT);
                    s32 prop_top_1;
                    s32 dx_1;
                    s32 dz_1;

                    cur_lo = Core_Routine_035((f32)dx_0, (f32)dz_0);
                    if ((((dx_0 * dx_0) + (dz_0 * dz_0)) < comb_rad_sq) && ((s32)actor->pos_y < prop_top_0)) {
                        blocked = 1;
                    }

                    dx_1 = (s32)actor->pos_x - (s32)x1;
                    dz_1 = (s32)actor->pos_z - (s32)z1;
                    cur_hi = Core_Routine_035((f32)(-dx_1), (f32)(-dz_1));
                    prop_top_1 = (s32)prop_ht_tbl[era_prop_idx] + (PlayerControl_012(x1, z1) >> BH_CAM_TILE_SHIFT);

                    if ((s32)actor->pos_y < prop_top_1) {
                        f64 rad_d = (f64)comb_rad;
                        s32 step_x;
                        s32 step_z;
                        f32 hit_x;
                        f32 hit_z;

                        if (((dx_1 * dx_1) + (dz_1 * dz_1)) < comb_rad_sq) {
                            blocked = 1;
                        }

                        step_x = (s32)(((f64)(f32)coss((u16)actor->move_yaw) / BH_CAM_TRIG_SCALE_D) * rad_d);
                        step_z = (s32)(((f64)(f32)sins((u16)actor->move_yaw) / BH_CAM_TRIG_SCALE_D) * rad_d);

                        if (VehiclePhysics_085(
                                (f32)x0, (f32)z0, (f32)x1, (f32)z1,
                                (f32)actor->pos_x, (f32)actor->pos_z,
                                (f32)(step_x + (s32)actor->pos_x), (f32)(step_z + (s32)actor->pos_z),
                                &hit_x, &hit_z) != 0) {
                            blocked = 1;
                        }

                        if (blocked != 0) {
                            s32 obs_idx = WorldGrid_010(world_tile_x, world_tile_z, cell_idx);

                            if ((obs_idx != BH_CAM_INVALID_OBS_IDX) && (prop_type != BH_CAM_PROP_BILLBOARD_SPECIAL)) {
                                void *obs_raw = &obs_pool[obs_idx];
                                s32 *obs_words = obs_raw;
                                s32 hit_flag = 0;

                                if (WorldGrid_012(obs_words, actor_words, &hit_flag) != 0) {
                                    blocked = 0;
                                    WorldGrid_013(obs_words, (u16)hit_flag);
                                }
                            }
                        }
                    }
                }

                if (blocked != 0) {
                    Cam_UpdateBlockedArc(cur_lo, cur_hi, &has_hit, &min_yaw, &max_yaw);
                }

                packed_cell >>= 4;
                cell_idx += 1;
            }
        }
    }

    if (has_hit != 0) {
        *out_min_yaw = min_yaw;
        *out_max_yaw = max_yaw;
        return 1;
    }

    return 0;
}

void CameraAnd_003(s16 *actor_words, s16 *other_words, s16 delta_speed, s16 impact_yaw) {
    void *actor_raw = actor_words;
    BhCamActorSlot *actor = actor_raw;
    BhCamActorSlot *actors = Cam_GetActors();
    const BhCamActorType *actor_types = Cam_GetActorTypes();
    u8 type_id = actor->type_id;
    const BhCamActorType *atype;
    u32 flags;
    s16 half_delta;

    if ((actor->state_47 & BH_CAM_STATE_INIT_DONE) == 0U) {
        actor->state_47 = (u8)(actor->state_47 | BH_CAM_STATE_INIT_DONE);
        WorldGrid_044(actor_words, other_words);
    }

    WorldGrid_048((u8)((s32)(actor - actors) & 0xFF), 0, 1U);

    if (Cam_PtrToAddr(other_words) == gBhState_0019) {
        actor->state_47 = (u8)(actor->state_47 | BH_CAM_STATE_PLAYER_TARGET);
    }

    flags = actor->flags_20;
    if (((flags & BH_CAM_ACT_FLAG_CALL_HARV) != 0U) && ((flags & BH_CAM_ACT_FLAG_GROUP_MASK) != 0U)) {
        AlienHarvesters_050((s8)(flags & BH_CAM_ACT_FLAG_GROUP_ID_MASK), actor->pos_x, actor->pos_z);
    }

    atype = &actor_types[type_id];
    half_delta = (s16)(delta_speed / 2);
    if ((s32)half_delta >= (s32)(atype->speed_scale_32 << 2)) {
        f32 ratio = (f32)half_delta / (f32)atype->speed_scale_32;

        actor->flags_20 |= BH_CAM_ACT_FLAG_STEER_PUSH;
        actor->desired_yaw_2A = actor->heading_yaw;
        if (ratio > BH_CAM_WANDER_MAX_RATIO_F) {
            ratio = BH_CAM_WANDER_MAX_RATIO_F;
        }
        if (atype->turn_rate_40 != 0) {
            VehiclePhysics_030(actor_words, (u16)impact_yaw, (s16)(s32)(ratio * BH_CAM_WANDER_TURN_SCALE_F));
        }
    }
}

void CameraAnd_004(s8 dir_mask, s16 turn_yaw, s16 *cell_x, s16 *cell_z) {
    s8 cand_mask = dir_mask;
    s16 cur_yaw = turn_yaw;

    while (cand_mask != 0) {
        s16 abs_yaw;
        s32 cur_x;
        s32 cur_z;
        s32 in_blocked;

        if (Core_Routine_037() >= BH_CAM_RNG_FLIP_THRESH) {
            cur_yaw = (s16)(-cur_yaw);
        }

        if (cur_yaw < 0) {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_SOUTH);
        } else {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_NORTH);
        }

        abs_yaw = (cur_yaw < 0) ? (s16)(-cur_yaw) : cur_yaw;
        if (abs_yaw < BH_CAM_ANGLE_QUARTER_TURN) {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_WEST);
        } else {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_EAST);
        }

        if (cand_mask == 0) {
            return;
        }

        if (cand_mask == BH_CAM_DIR_NORTH) {
            *cell_z -= 1;
            return;
        }
        if (cand_mask == BH_CAM_DIR_EAST) {
            *cell_x += 1;
            return;
        }
        if (cand_mask == BH_CAM_DIR_SOUTH) {
            *cell_z += 1;
            return;
        }
        if (cand_mask == BH_CAM_DIR_WEST) {
            *cell_x -= 1;
            return;
        }

        cur_x = (s32)(*cell_x);
        cur_z = (s32)(*cell_z);
        in_blocked = (TerrainCollision_117((s8)cur_x, (s8)cur_z, BH_CAM_TERRAIN_FLAG_800) != 0);

        if (((cand_mask & BH_CAM_DIR_NORTH) != 0) &&
            ((TerrainCollision_117((s8)cur_x, (s8)(cur_z - 1), BH_CAM_TERRAIN_FLAG_800) != 0) != in_blocked)) {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_NORTH);
        } else if (((cand_mask & BH_CAM_DIR_SOUTH) != 0) &&
                   ((TerrainCollision_117((s8)cur_x, (s8)(cur_z + 1), BH_CAM_TERRAIN_FLAG_800) != 0) != in_blocked)) {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_SOUTH);
        } else if (((cand_mask & BH_CAM_DIR_WEST) != 0) &&
                   ((TerrainCollision_117((s8)(cur_x - 1), (s8)cur_z, BH_CAM_TERRAIN_FLAG_800) != 0) != in_blocked)) {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_WEST);
        } else if (((cand_mask & BH_CAM_DIR_EAST) != 0) &&
                   ((TerrainCollision_117((s8)(cur_x + 1), (s8)cur_z, BH_CAM_TERRAIN_FLAG_800) != 0) != in_blocked)) {
            cand_mask = (s8)(cand_mask & ~BH_CAM_DIR_EAST);
        } else if (Core_Routine_037() < BH_CAM_RNG_HALF_THRESH) {
            cand_mask = (s8)(cand_mask & BH_CAM_DIR_CLEAR_EW_MASK);
        } else {
            cand_mask = (s8)(cand_mask & BH_CAM_DIR_CLEAR_NS_MASK);
        }
    }
}

void CameraAnd_005(s32 actor_idx_in) {
    BhCamActorSlot *actors = Cam_GetActors();
    BhCamActorSlot *actor = &actors[actor_idx_in & 0xFF];
    const BhCamActorType *actor_types = Cam_GetActorTypes();
    s8 tile_x = (s8)(actor->pos_x >> BH_CAM_TILE_SHIFT);
    s8 tile_z = (s8)(actor->pos_z >> BH_CAM_TILE_SHIFT);
    s16 cell_x = (s16)tile_x;
    s16 cell_z = (s16)tile_z;
    const BhCamActorType *atype;
    s32 height_thresh;
    s8 dir_mask = 0;

    if (TerrainCollision_117(tile_x, tile_z, BH_CAM_TERRAIN_FLAG_800) == 0) {
        return;
    }

    atype = &actor_types[actor->type_id];
    if (((atype->flags_54 & BH_CAM_TYPE_FLAG_TILE_DETOUR) == 0U) ||
        ((atype->flags_54 & BH_CAM_TYPE_FLAG_NO_AVOID) != 0U)) {
        return;
    }

    height_thresh = (s32)(actor->pos_y - atype->height_58) - BH_CAM_TERRAIN_HEIGHT_MARGIN;

    if ((TerrainCollision_117(tile_x, (s8)(tile_z - 1), BH_CAM_TERRAIN_FLAG_800) != 0) ||
        (height_thresh < (PlayerControl_012((s16)(((s32)tile_x << BH_CAM_TILE_SHIFT) + BH_CAM_SUBCELL_STEP),
                                            (s16)(((s32)tile_z << BH_CAM_TILE_SHIFT) - BH_CAM_SUBCELL_STEP)) >> BH_CAM_TILE_SHIFT))) {
        dir_mask = BH_CAM_DIR_NORTH;
    }

    if ((TerrainCollision_117((s8)(tile_x + 1), tile_z, BH_CAM_TERRAIN_FLAG_800) != 0) ||
        (height_thresh < (PlayerControl_012((s16)(((s32)tile_x << BH_CAM_TILE_SHIFT) + BH_CAM_SUBCELL_FAR),
                                            (s16)(((s32)tile_z << BH_CAM_TILE_SHIFT) + BH_CAM_SUBCELL_STEP)) >> BH_CAM_TILE_SHIFT))) {
        dir_mask = (s8)(dir_mask | BH_CAM_DIR_EAST);
    }

    if ((TerrainCollision_117(tile_x, (s8)(tile_z + 1), BH_CAM_TERRAIN_FLAG_800) != 0) ||
        (height_thresh < (PlayerControl_012((s16)(((s32)tile_x << BH_CAM_TILE_SHIFT) + BH_CAM_SUBCELL_STEP),
                                            (s16)(((s32)tile_z << BH_CAM_TILE_SHIFT) + BH_CAM_SUBCELL_FAR)) >> BH_CAM_TILE_SHIFT))) {
        dir_mask = (s8)(dir_mask | BH_CAM_DIR_SOUTH);
    }

    if ((TerrainCollision_117((s8)(tile_x - 1), tile_z, BH_CAM_TERRAIN_FLAG_800) != 0) ||
        (height_thresh < (PlayerControl_012((s16)(((s32)tile_x << BH_CAM_TILE_SHIFT) - BH_CAM_SUBCELL_STEP),
                                            (s16)(((s32)tile_z << BH_CAM_TILE_SHIFT) + BH_CAM_SUBCELL_STEP)) >> BH_CAM_TILE_SHIFT))) {
        dir_mask = (s8)(dir_mask | BH_CAM_DIR_WEST);
    }

    if (dir_mask != 0) {
        CameraAnd_004(dir_mask, actor->desired_yaw_2A, &cell_x, &cell_z);
        cell_x = (s16)((cell_x << BH_CAM_TILE_SHIFT) + BH_CAM_TILE_HALF);
        cell_z = (s16)((cell_z << BH_CAM_TILE_SHIFT) + BH_CAM_TILE_HALF);
        actor->desired_yaw_2A = Core_Routine_035((f32)(cell_x - actor->pos_x), (f32)(cell_z - actor->pos_z));
    }
}

void CameraAnd_006(u8 actor_idx) {
    BhCamActorSlot *actors = Cam_GetActors();
    BhCamActorSlot *actor = &actors[actor_idx];
    const BhCamActorType *actor_types = Cam_GetActorTypes();
    const BhCamActorType *atype = &actor_types[actor->type_id];
    s16 rand_delta;
    s16 abs_delta;
    s32 step_sign;

    if ((atype->flags_54 & BH_CAM_TYPE_FLAG_WANDER_ARC) != 0U) {
        CameraAnd_007(actor_idx);
        return;
    }

    rand_delta = (s16)((Core_Routine_037() >> 9) - 0x20);
    abs_delta = (rand_delta < 0) ? (s16)(-rand_delta) : rand_delta;
    step_sign = (rand_delta < 0) ? -1 : 1;

    actor->target_pos_x = actor->pos_x;
    actor->target_pos_z = actor->pos_z;
    actor->timer_34 = (s16)((BH_CAM_ANGLE_EIGHTH_TURN / atype->timer_div_42) + abs_delta);
    actor->state_47 = (u8)(actor->state_47 | BH_CAM_STATE_INIT_DONE);
    actor->desired_yaw_2A = (s16)(actor->desired_yaw_2A + (step_sign << BH_CAM_PROBE_ANGLE_SHIFT));
}

void CameraAnd_007(u8 actor_idx) {
    BhCamActorSlot *actors = Cam_GetActors();
    BhCamActorSlot *actor = &actors[actor_idx];
    const BhCamActorType *actor_types = Cam_GetActorTypes();
    const BhCamActorType *atype = &actor_types[actor->type_id];
    s16 rand_turn = (s16)((Core_Routine_037() >> 1) - BH_CAM_ANGLE_QUARTER_TURN);
    s16 turn = rand_turn;
    s16 new_yaw;
    u16 angle_u16;

    if ((atype->flags_54 & BH_CAM_TYPE_FLAG_NO_AVOID) == 0U) {
        s16 abs_turn = (rand_turn < 0) ? (s16)(-rand_turn) : rand_turn;

        if (abs_turn < BH_CAM_ANGLE_EIGHTH_TURN) {
            s32 dir = (rand_turn < 0) ? -1 : 1;

            turn = (s16)(rand_turn + (dir << BH_CAM_PROBE_ANGLE_SHIFT));
        }
    }

    new_yaw = (s16)(actor->desired_yaw_2A + turn);
    angle_u16 = (u16)new_yaw;
    actor->target_pos_x = (s16)Cam_DisplaceTrig(actor->pos_x, BH_CAM_WANDER_DIST_D, coss(angle_u16));
    actor->target_pos_z = (s16)Cam_DisplaceTrig(actor->pos_z, BH_CAM_WANDER_DIST_D, sins(angle_u16));

    if (atype->turn_rate_40 > 0) {
        actor->timer_34 = (s16)(BH_CAM_WANDER_TIMER_NUM / (s32)(atype->turn_rate_40 >> 5));
        actor->state_47 = (u8)(actor->state_47 | BH_CAM_STATE_INIT_DONE);
    }
    actor->desired_yaw_2A = new_yaw;
}

void CameraAnd_008(void *actor_raw, void *target_raw) {
    BhCamActorSlot *actor = actor_raw;
    const BhCamActorSlot *target = target_raw;
    const BhCamActorType *actor_types = Cam_GetActorTypes();
    const BhCamVehicleType *vehicle_types = Cam_GetVehicleTypes();
    s16 target_radius;
    s32 combined_radius;
    f32 dx;
    f32 dz;

    if (target->mode_tag_0D == BH_CAM_VEHICLE_MODE_TAG) {
        target_radius = vehicle_types[target->type_id].radius_0C;
    } else {
        target_radius = actor_types[target->type_id].radius_0C;
    }

    combined_radius = (s32)actor_types[actor->type_id].radius_0C + (s32)target_radius;
    dx = (f32)(actor->pos_x - target->pos_x);
    dz = (f32)(actor->pos_z - target->pos_z);

    actor->pitch_10 = (s16)(s32)((f32)actor->pitch_10 + ((f32)(actor->pos_y - target->pos_y) * BH_CAM_SEPARATE_SCALE_F));
    actor->move_yaw = Core_Routine_035(dx, dz);
    actor->speed_fixed = (s16)(s32)(((f32)combined_radius - sqrtf((dx * dx) + (dz * dz))) * BH_CAM_SEPARATE_SCALE_F);
}

void CameraAnd_009(void *actor_raw) {
    const BhCamActorSlot *actor = actor_raw;
    void *player_raw = Cam_AddrToPtr(gBhState_0019);
    const BhCamActorSlot *player = player_raw;
    s16 *player_words = player_raw;
    s32 dx = (s32)player->pos_x - (s32)actor->pos_x;
    s32 dz = (s32)player->pos_z - (s32)actor->pos_z;
    s16 knock_yaw;

    (void)sqrtf((f32)((dx * dx) + (dz * dz)));
    knock_yaw = Core_Routine_035((f32)dx, (f32)dz);
    osSyncPrintf("Force player off in direction %d\n", (s32)knock_yaw);
    VehiclePhysics_035(player_words, (u16)knock_yaw, BH_CAM_KNOCKBACK_ANGLE, BH_CAM_KNOCKBACK_SPEED_F);
}

void CameraAnd_010(void *actor_a_raw, void *actor_b_raw) {
    const BhCamActorSlot *actor_a = actor_a_raw;
    const BhCamActorSlot *actor_b = actor_b_raw;

    if (actor_a->mode_tag_0D != BH_CAM_VEHICLE_MODE_TAG) {
        if ((actor_a->flags_20 & BH_CAM_ACT_FLAG_NO_SEPARATE) != 0U) {
            return;
        }
        if ((actor_a->flags_20 & BH_CAM_ACT_FLAG_SEPARATE) != 0U) {
            CameraAnd_008(actor_a_raw, actor_b_raw);
        }
    }

    if (actor_b->mode_tag_0D != BH_CAM_VEHICLE_MODE_TAG) {
        if (((actor_b->flags_20 & BH_CAM_ACT_FLAG_NO_SEPARATE) == 0U) &&
            ((actor_b->flags_20 & BH_CAM_ACT_FLAG_SEPARATE) != 0U)) {
            CameraAnd_008(actor_b_raw, actor_a_raw);
        }
    }
}

void CameraAnd_011(s32 actor_idx_in) {
    BhCamActorSlot *actors = Cam_GetActors();
    BhCamActorSlot *actor = &actors[actor_idx_in & 0xFF];

    actor->flags_20 &= ~BH_CAM_ACT_FLAG_CLEAR_24;
    if ((gBhState_0039 != BH_CAM_MODE_PAUSE_CHECK) &&
        ((actor->flags_20 & BH_CAM_ACT_FLAG_NO_SEPARATE) == 0U)) {
        u8 next_idx;

        SceneAnd_052(actor->slot_25);
        next_idx = actor->slot_26;
        if (actors[next_idx].type_id == BH_CAM_ACTOR_TYPE_19) {
            actor->slot_25 = next_idx;
            if (actor->type_id == BH_CAM_ACTOR_TYPE_03) {
                actor->slot_38 = (s16)next_idx;
                actor->flags_20 = (actor->flags_20 | BH_CAM_ACT_FLAG_TYPE3_A) & ~BH_CAM_ACT_FLAG_TYPE3_CLR;
            }
        }
        actor->slot_26 = 0U;
    }
}

s16 CameraAnd_012(s16 *actor_a_words, s16 *actor_b_words) {
    void *actor_a_raw = actor_a_words;
    const BhCamActorSlot *actor_a = actor_a_raw;
    void *actor_b_raw = actor_b_words;
    const BhCamActorSlot *actor_b = actor_b_raw;
    s32 dx = (s32)actor_a->pos_x - (s32)actor_b->pos_x;
    s32 abs_dx = (dx < 0) ? -dx : dx;
    s32 half_dx = abs_dx >> 1;
    s32 dz = (s32)actor_a->pos_z - (s32)actor_b->pos_z;
    s32 abs_dz = (dz < 0) ? -dz : dz;
    s32 half_dz = abs_dz >> 1;

    return (s16)((s32)sqrtf((f32)((half_dx * half_dx) + (half_dz * half_dz))) * 2);
}
