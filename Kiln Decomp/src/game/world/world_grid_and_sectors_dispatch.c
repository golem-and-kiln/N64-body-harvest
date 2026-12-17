/* Actor steering, formation tracking, vehicle/building targeting, sector boundary nudging, and part pose dispatch. */
#include "game_api.h"
#include "world/world_grid_and_sectors_dispatch.h"

STATIC_ASSERT(sizeof(BhGridDispatchActorSlot) == 0x50, "BhGridDispatchActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchActorType) == 0x68, "BhGridDispatchActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchActorTypeTurnSlice) == 0x68, "BhGridDispatchActorTypeTurnSlice must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchVehicleSlot) == 0x5C, "BhGridDispatchVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhGridDispatchVehicleTypeSlice) == 0x70, "BhGridDispatchVehicleTypeSlice must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchBuildingSlot) == 0x18, "BhGridDispatchBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchTargetPoseView) == 0x10, "BhGridDispatchTargetPoseView must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchVec3s) == 6, "BhGridDispatchVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchPartPose) == 0x10, "BhGridDispatchPartPose must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhGridDispatchPartStateSlice) == 0x10, "BhGridDispatchPartStateSlice must be 0x10 bytes");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *BhGridDispatch_AddrToPtr(u32 addr) {
    BhGridDispatchAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte dynamic actor array at gBhState_0007. */
static BhGridDispatchActorSlot *BhGridDispatch_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x5C-byte vehicle/player array at gBhState_0011. */
static BhGridDispatchVehicleSlot *BhGridDispatch_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

s32 WorldGrid_061(s32 actor_idx_raw, s16 target_x, s16 target_z) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[(u32)actor_idx_raw & BH_GRID_DISP_BYTE_MASK];
    void *turn_table_raw = &gArenaWork_0014;
    const BhGridDispatchActorTypeTurnSlice *turn_table = turn_table_raw;
    s16 turn_step = turn_table[actor->type_id].turn_step_00;
    s16 cur_yaw = actor->heading_yaw;
    s16 target_yaw = Core_Routine_035((f32)(target_x - actor->pos_x), (f32)(target_z - actor->pos_z));
    s16 delta_yaw = (s16)(target_yaw - cur_yaw);

    if (delta_yaw <= -turn_step) {
        actor->heading_yaw = (s16)(cur_yaw - turn_step);
        return 1;
    }
    if (delta_yaw > turn_step) {
        actor->heading_yaw = (s16)(cur_yaw + turn_step);
        return 1;
    }
    return 0;
}

void WorldGrid_062(u8 actor_idx, u8 bldg_idx) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[(u32)actor_idx & BH_GRID_DISP_BYTE_MASK];
    void *bldgs_raw = &gBhState_0015;
    const BhGridDispatchBuildingSlot *bldgs = bldgs_raw;
    s16 slot_idx = (s16)((u32)bldg_idx & BH_GRID_DISP_BYTE_MASK);
    const BhGridDispatchBuildingSlot *bldg = &bldgs[slot_idx];

    actor->target_slot_38 = slot_idx;
    actor->target_x_14 = (s16)(bldg->pos_x + BH_GRID_DISP_BLDG_CENTER_OFFSET);
    actor->target_z_18 = (s16)(bldg->pos_z + BH_GRID_DISP_BLDG_CENTER_OFFSET);
    actor->flags_20 |= BH_GRID_DISP_ACTOR_FLAG_BLDG_100;
    actor->zone_3D = bldg->zone_11;
    actor->target_y_16 = bldg->pos_y;
}

void WorldGrid_063(s32 actor_idx_raw, s16 target_x, s16 target_z, s32 shift_raw) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[(u32)actor_idx_raw & BH_GRID_DISP_BYTE_MASK];
    s16 cur_x = actor->pos_x;
    s16 cur_z = actor->pos_z;
    s32 shift = shift_raw & (s32)BH_GRID_DISP_BYTE_MASK;
    s16 cur_cell_x = (s16)(cur_x >> shift);
    s16 target_cell_x = (s16)(target_x >> shift);
    s16 cur_cell_z = (s16)(cur_z >> shift);
    s16 target_cell_z = (s16)(target_z >> shift);

    if ((cur_cell_x != target_cell_x) || (cur_cell_z != target_cell_z)) {
        if (cur_cell_x != target_cell_x) {
            s16 move_yaw = actor->move_yaw;
            s16 yaw_delta = (s16)((cur_cell_x - target_cell_x) << BH_GRID_DISP_CELL_YAW_SHIFT);

            if (move_yaw < 0) {
                actor->move_yaw = (s16)(move_yaw - yaw_delta);
            } else {
                actor->move_yaw = (s16)(move_yaw + yaw_delta);
            }
            actor->pos_x = target_x;
            return;
        }
        if (cur_cell_z != target_cell_z) {
            s16 move_yaw = actor->move_yaw;
            s16 abs_yaw = ABS(move_yaw);
            s16 yaw_delta = (s16)((cur_cell_z - target_cell_z) << BH_GRID_DISP_CELL_YAW_SHIFT);

            if (abs_yaw >= BH_GRID_DISP_YAW_QUAD_LIMIT) {
                actor->move_yaw = (s16)(move_yaw + yaw_delta);
            } else {
                actor->move_yaw = (s16)(move_yaw - yaw_delta);
            }
            actor->pos_z = target_z;
        }
        return;
    }

    {
        s32 cell_size = 1 << shift;
        s32 cell_mask = cell_size - 1;
        s32 half_cell = cell_size / 2;
        s32 dx_from_center = (cur_x & cell_mask) - half_cell;
        s32 dz_from_center = (cur_z & cell_mask) - half_cell;
        s32 abs_dx = ABS(dx_from_center);
        s32 abs_dz = ABS(dz_from_center);

        if (abs_dz < abs_dx) {
            if (dx_from_center < 0) {
                actor->pos_x = (s16)((cur_x & BH_GRID_DISP_CELL_BASE_MASK) - 1);
            } else {
                actor->pos_x = (s16)((cur_x & BH_GRID_DISP_CELL_BASE_MASK) + BH_GRID_DISP_CELL_NEXT_STEP);
            }
            return;
        }
        if (dz_from_center < 0) {
            actor->pos_z = (s16)((cur_z & BH_GRID_DISP_CELL_BASE_MASK) - 1);
        } else {
            actor->pos_z = (s16)((cur_z & BH_GRID_DISP_CELL_BASE_MASK) + BH_GRID_DISP_CELL_NEXT_STEP);
        }
    }
}

s32 WorldGrid_064(u8 actor_idx, s32 veh_idx_raw) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[actor_idx];
    BhGridDispatchVehicleSlot *vehicles = BhGridDispatch_GetVehicles();
    void *player_raw = BhGridDispatch_AddrToPtr(gBhState_0019);
    BhGridDispatchVehicleSlot *player = player_raw;
    u8 actor_type = actor->type_id;
    s32 veh_idx = veh_idx_raw & (s32)BH_GRID_DISP_BYTE_MASK;
    BhGridDispatchVehicleSlot *vehicle;
    f32 speed_sq;
    f32 horiz_speed_sq;

    if (actor_type == BH_GRID_DISP_ACTOR_TYPE_HUMAN) {
        u8 subtype = actor->subtype_24;
        u32 flags = actor->flags_20;

        if ((subtype == BH_GRID_DISP_SUBTYPE_1) && ((flags & BH_GRID_DISP_ACTOR_FLAG_HOLD_4000) != 0U)) {
            actor->timer_2C = (s16)(actor->timer_2C + 1);
            return 0;
        }
        if ((subtype == BH_GRID_DISP_SUBTYPE_13) || (subtype == BH_GRID_DISP_SUBTYPE_18)) {
            return 0;
        }
        if ((veh_idx == (s32)actor->target_slot_38) &&
            ((((flags & BH_GRID_DISP_ACTOR_FLAG_VEH_LINK_80) != 0U) &&
              ((flags & BH_GRID_DISP_ACTOR_FLAG_FORMATION) == 0U)) ||
             (subtype == BH_GRID_DISP_SUBTYPE_1B))) {
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            if ((gBhState_0004 == BH_GRID_DISP_ERA_SPACE_STATION) && (gBhState_0051 == BH_GRID_DISP_SUBMODE_2)) {
                Audio_Routine_059(BH_GRID_DISP_SFX_HUMAN_ENTER);
            }
            WorldGrid_018(actor_idx);
            gArenaWork_0064 += 1;
            gArenaWork_0683 -= 1;
            return 0;
        }
        if ((s32)actor->pos_y < gArenaWork_0009) {
            return 0;
        }
    }

    vehicle = &vehicles[veh_idx];
    if ((actor_type == BH_GRID_DISP_ACTOR_TYPE_2) && (vehicle == player) && (player->type_id == 0U)) {
        return 0;
    }

    horiz_speed_sq = (vehicle->vel_x_30 * vehicle->vel_x_30) + (vehicle->vel_z_38 * vehicle->vel_z_38);
    speed_sq = (f32)((s32)vehicle->speed_fixed * (s32)vehicle->speed_fixed);
    if (horiz_speed_sq < speed_sq) {
        horiz_speed_sq = speed_sq;
    }

    if ((horiz_speed_sq < BH_GRID_DISP_SPEED_SQ_MIN) || (vehicle->type_id == 0U)) {
        void *actor_raw = actor;
        s16 *actor_words = actor_raw;
        void *veh_raw = vehicle;
        s16 *veh_words = veh_raw;

        if (WorldGrid_044(actor_words, veh_words) != 0) {
            WorldGrid_045(actor_idx);
        }
        if ((actor->type_id == BH_GRID_DISP_ACTOR_TYPE_HUMAN) &&
            ((actor->flags_20 & BH_GRID_DISP_ACTOR_FLAG_LOCKED_1000) == 0U) &&
            (actor->subtype_24 == 0U)) {
            TerrainCollision_014(actor_idx);
        }
        if ((actor->type_id == BH_GRID_DISP_ACTOR_TYPE_HUMAN) &&
            (actor->subtype_24 == BH_GRID_DISP_SUBTYPE_1) &&
            ((actor->flags_20 & BH_GRID_DISP_ACTOR_FLAG_HOLD_4000) == 0U) &&
            (vehicle->type_id == 0U) &&
            (gBhState_0067 != 0) &&
            ((gBhState_0017 & 0x0FU) == 0U)) {
            void *player_words_raw = player;
            s16 *player_words = player_words_raw;

            WeaponsAnd_053(player_words, BH_GRID_DISP_HIT_DAMAGE);
            gArenaWork_0467 |= BH_GRID_DISP_ARENA_FLAG_HIT_2;
            if ((gBhConst_0001 & 3) == 3) {
                s32 rand_x = Core_Routine_037();
                s8 vel_x = (s8)(((s32)(u16)rand_x % BH_GRID_DISP_SPARK_MOD) - BH_GRID_DISP_SPARK_BIAS);
                s8 vel_z = (s8)((Core_Routine_037() % BH_GRID_DISP_SPARK_MOD) - BH_GRID_DISP_SPARK_BIAS);

                (void)HudAnd_033(
                    player->pos_x,
                    (s16)(player->pos_y + BH_GRID_DISP_HIT_Y_OFFSET),
                    player->pos_z,
                    vel_x,
                    0x7F,
                    vel_z,
                    0x14U,
                    2U,
                    8U,
                    0xFFU,
                    0xFFU,
                    0U,
                    0U,
                    0xFFU
                );
            }
            VehiclePhysics_035(
                player_words,
                (u16)Core_Routine_035((f32)(player->pos_x - actor->pos_x), (f32)(player->pos_z - actor->pos_z)),
                0,
                BH_GRID_DISP_KNOCKBACK_IMPULSE
            );
            WaveAnd_062(actor_idx, BH_GRID_DISP_WAVE_EVENT_2);
        }
        return 1;
    }

    {
        void *veh_types_raw = &gArenaWork_0835;
        const BhGridDispatchVehicleTypeSlice *veh_types = veh_types_raw;

        if ((veh_types[vehicle->type_id].flags_00 & BH_GRID_DISP_VEH_FLAG_COLLIDE) != 0U) {
            void *actor_raw = actor;
            s16 *actor_words = actor_raw;

            CameraAnd_064(actor_words);
            if (actor->type_id == BH_GRID_DISP_ACTOR_TYPE_HUMAN) {
                if (player->type_id == BH_GRID_DISP_VEH_TYPE_HARVESTER) {
                    u8 subtype = actor->subtype_24;

                    actor->flags_20 |= BH_GRID_DISP_ACTOR_FLAG_GRAB_100000;
                    if ((subtype == BH_GRID_DISP_SUBTYPE_1) || (subtype == BH_GRID_DISP_SUBTYPE_1D)) {
                        u16 rot_angle = (u16)(((u32)vehicle->move_yaw + BH_GRID_DISP_YAW_QUARTER_TURN) & BH_GRID_DISP_HALFWORD_MASK);

                        (void)sins(rot_angle);
                        (void)coss(rot_angle);
                        gArenaWork_0031 = (s32)((u32)gArenaWork_0031 | BH_GRID_DISP_ARENA_FLAG_GRAB_2M);
                        SceneAnd_074(player->pos_x, player->pos_y, player->pos_z, BH_GRID_DISP_SCENE_FX_1B);
                    }
                }
                actor->contact_flag_26 = 1U;
            }
            if (vehicle == player) {
                void *guide_pos_raw = &gArenaWork_0584;
                BhGridDispatchVec3s *guide_pos = guide_pos_raw;
                u32 arena_flags = (u32)gArenaWork_0031 | BH_GRID_DISP_ARENA_FLAG_CONTACT;

                gArenaWork_0031 = (s32)arena_flags;
                guide_pos->x = actor->pos_x;
                guide_pos->y = actor->pos_y;
                guide_pos->z = actor->pos_z;
                if ((actor->type_id == BH_GRID_DISP_ACTOR_TYPE_HUMAN) &&
                    (actor->subtype_24 != BH_GRID_DISP_SUBTYPE_1) &&
                    (actor->subtype_24 != BH_GRID_DISP_SUBTYPE_1D)) {
                    gArenaWork_0031 = (s32)(arena_flags | BH_GRID_DISP_ARENA_FLAG_NON_HUMAN);
                } else {
                    gArenaWork_0031 = (s32)(arena_flags & BH_GRID_DISP_ARENA_CLEAR_NON_HUMAN);
                }
                WaveAnd_062(actor_idx, BH_GRID_DISP_WAVE_EVENT_2);
            }
        }
    }
    return 0;
}

s16 WorldGrid_065(u8 actor_idx) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    const BhGridDispatchActorSlot *actor = &actors[(u32)actor_idx & BH_GRID_DISP_BYTE_MASK];
    u32 flags = actor->flags_20;
    s32 dx = actor->target_x_14 - actor->pos_x;
    s16 dz = (s16)(actor->target_z_18 - actor->pos_z);

    if ((flags & BH_GRID_DISP_ACTOR_FLAG_NAV_MASK) != 0U) {
        if ((flags & BH_GRID_DISP_ACTOR_FLAG_REVERSE_40) != 0U) {
            return (s16)(Core_Routine_035((f32)dx, (f32)dz) + BH_GRID_DISP_YAW_HALF_TURN);
        }
        return Core_Routine_035((f32)dx, (f32)dz);
    }

    if ((flags & BH_GRID_DISP_ACTOR_FLAG_PERP_800) != 0U) {
        s16 perp_yaw = Core_Routine_035((f32)(-dz), (f32)dx);
        s16 yaw_diff = (s16)(actor->move_yaw - perp_yaw);
        s16 abs_diff = ABS(yaw_diff);

        if (abs_diff < BH_GRID_DISP_YAW_QUARTER_TURN) {
            if ((actor->flags_20 & BH_GRID_DISP_ACTOR_FLAG_SIDE_10000) != 0U) {
                return (s16)(perp_yaw - BH_GRID_DISP_YAW_STEP_NUDGE);
            }
            return (s16)(perp_yaw + BH_GRID_DISP_YAW_STEP_NUDGE);
        }
        {
            s16 opp_yaw = (s16)(perp_yaw + BH_GRID_DISP_YAW_HALF_TURN);

            if ((actor->flags_20 & BH_GRID_DISP_ACTOR_FLAG_SIDE_10000) != 0U) {
                return (s16)(opp_yaw + BH_GRID_DISP_YAW_STEP_NUDGE);
            }
            return (s16)(opp_yaw - BH_GRID_DISP_YAW_STEP_NUDGE);
        }
    }

    return actor->move_yaw;
}

s32 WorldGrid_066(u8 actor_idx, s16 yaw_ptr_addr) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[actor_idx];
    void *types_raw = &gArenaWork_0010;
    const BhGridDispatchActorType *actor_types = types_raw;
    const BhGridDispatchActorType *type_info;
    s16 target_yaw;
    s16 yaw_diff;
    /* bh_prototypes.h declares p1 as s16 instead of s16 *; bridge via address union without casts. */
    void *yaw_raw = BhGridDispatch_AddrToPtr((u32)(u16)yaw_ptr_addr);
    s16 *yaw_ptr = yaw_raw;

    if ((actor->flags_20 & BH_GRID_DISP_ACTOR_FLAG_NAV_MASK) == 0U) {
        return 0;
    }

    type_info = &actor_types[actor->type_id];
    if ((type_info->flags_54 & BH_GRID_DISP_TYPE_FLAG_PITCH_CLAMP) != 0U) {
        s16 target_y = actor->target_y_16;

        if (actor->pos_y < target_y) {
            if (actor->pitch_10 < BH_GRID_DISP_PITCH_MAX) {
                actor->pitch_10 = (s16)(actor->pitch_10 + type_info->pitch_step_3E);
            }
        }
        if (target_y < actor->pos_y) {
            if (actor->pitch_10 >= BH_GRID_DISP_PITCH_MIN) {
                actor->pitch_10 = (s16)(actor->pitch_10 - type_info->pitch_step_3E);
            }
        }
    }

    target_yaw = WorldGrid_065(actor_idx);
    yaw_diff = (s16)(target_yaw - actor->move_yaw);
    if (yaw_diff < 0) {
        *yaw_ptr = (s16)(*yaw_ptr - actor_types[actor->type_id].turn_step_42);
        yaw_diff = (s16)(target_yaw - actor->move_yaw);
    }
    if (yaw_diff > 0) {
        *yaw_ptr = (s16)(*yaw_ptr + actor_types[actor->type_id].turn_step_42);
    }
    return 1;
}

void WorldGrid_067(s32 actor_idx_raw, s16 *target_words) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[(u32)actor_idx_raw & BH_GRID_DISP_BYTE_MASK];
    void *target_raw = target_words;
    const BhGridDispatchTargetPoseView *target = target_raw;
    u8 slot_bit = actor->formation_slot_27;
    u16 yaw = (u16)target->move_yaw;
    void *off_x_raw;
    void *off_z_raw;
    const s16 *off_x;
    const s16 *off_z;
    s16 sin_val;
    s16 cos_val;

    if (actor->type_id != BH_GRID_DISP_ACTOR_TYPE_HUMAN) {
        off_x_raw = &gGameData_0050;
        off_z_raw = &gGameData_0051;
    } else {
        off_x_raw = &gGameData_0052;
        off_z_raw = &gGameData_0053;
    }
    off_x = off_x_raw;
    off_z = off_z_raw;

    sin_val = sins(yaw);
    cos_val = coss(yaw);
    actor->target_x_14 = (s16)(s32)((f64)actor->target_x_14 +
        (((f64)off_x[slot_bit] * ((f64)(f32)cos_val / BH_GRID_DISP_TRIG_SCALE)) -
         ((f64)off_z[slot_bit] * ((f64)(f32)sin_val / BH_GRID_DISP_TRIG_SCALE))));

    cos_val = coss(yaw);
    sin_val = sins(yaw);
    actor->target_z_18 = (s16)(s32)((f64)actor->target_z_18 +
        (((f64)off_x[slot_bit] * ((f64)(f32)sin_val / BH_GRID_DISP_TRIG_SCALE)) +
         ((f64)off_z[slot_bit] * ((f64)(f32)cos_val / BH_GRID_DISP_TRIG_SCALE))));
}

s32 WorldGrid_068(s32 actor_idx_raw) {
    u8 actor_idx = (u8)((u32)actor_idx_raw & BH_GRID_DISP_BYTE_MASK);
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[actor_idx];
    u32 flags = actor->flags_20;

    if (((flags & (BH_GRID_DISP_ACTOR_FLAG_TARGET_PLAYER | BH_GRID_DISP_ACTOR_FLAG_FOLLOW_20)) != 0U) &&
        ((flags & BH_GRID_DISP_ACTOR_FLAG_NO_FOLLOW) == 0U)) {
        void *target_raw;
        const BhGridDispatchTargetPoseView *target;
        s16 *target_words;

        if (((flags & BH_GRID_DISP_ACTOR_FLAG_TARGET_PLAYER) != 0U) ||
            (actor->target_slot_38 == BH_GRID_DISP_PLAYER_SLOT_TAG)) {
            target_raw = BhGridDispatch_AddrToPtr(gBhState_0019);
        } else {
            BhGridDispatchActorSlot *target_actor = &actors[actor->target_slot_38];

            if (target_actor->type_id == 0U) {
                actor->flags_20 = flags & BH_GRID_DISP_ACTOR_FOLLOW_CLEAR_MASK;
                return 0;
            }
            target_raw = target_actor;
        }

        target = target_raw;
        target_words = target_raw;
        actor->target_x_14 = target->pos_x;
        actor->target_y_16 = target->pos_y;
        actor->target_z_18 = target->pos_z;
        if ((flags & BH_GRID_DISP_ACTOR_FLAG_FORMATION) != 0U) {
            WorldGrid_067((s32)actor_idx, target_words);
        }
        return 1;
    }

    if ((flags & BH_GRID_DISP_ACTOR_FLAG_VEH_LINK_80) != 0U) {
        BhGridDispatchVehicleSlot *vehicles = BhGridDispatch_GetVehicles();
        BhGridDispatchVehicleSlot *veh = &vehicles[actor->target_slot_38];
        void *veh_raw = veh;
        s16 *veh_words = veh_raw;

        actor->target_x_14 = veh->pos_x;
        actor->target_y_16 = veh->pos_y;
        actor->target_z_18 = veh->pos_z;
        if ((flags & BH_GRID_DISP_ACTOR_FLAG_FORMATION) != 0U) {
            WorldGrid_067((s32)actor_idx, veh_words);
        }
        return 1;
    }

    return 0;
}

void WorldGrid_069(u8 actor_idx, u8 leader_idx) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[(u32)actor_idx & BH_GRID_DISP_BYTE_MASK];
    s16 leader_slot = (s16)((u32)leader_idx & BH_GRID_DISP_BYTE_MASK);
    BhGridDispatchActorSlot *leader;
    u8 occ_mask;
    u8 slot_bit = 0U;

    if ((actor->flags_20 & BH_GRID_DISP_ACTOR_FLAG_FORMATION) != 0U) {
        s16 prev_leader_slot = actor->target_slot_38;

        if (leader_slot == prev_leader_slot) {
            return;
        }
        actors[prev_leader_slot].formation_slot_27 &= (u8)(~actor->formation_slot_27);
    }

    actor->target_slot_38 = leader_slot;
    actor->flags_20 |= (BH_GRID_DISP_ACTOR_FLAG_FORMATION | BH_GRID_DISP_ACTOR_FLAG_FOLLOW_20);
    leader = &actors[leader_slot];
    occ_mask = leader->formation_slot_27;
    if ((occ_mask & 1U) != 0U) {
        do {
            slot_bit = (u8)((slot_bit + 1U) & BH_GRID_DISP_BYTE_MASK);
        } while ((occ_mask & (1U << slot_bit)) != 0U);
    }
    actor->formation_slot_27 = slot_bit;
    leader->formation_slot_27 = (u8)(leader->formation_slot_27 | (1U << slot_bit));
}

void WorldGrid_070(u8 actor_idx) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    BhGridDispatchActorSlot *actor = &actors[(u32)actor_idx & BH_GRID_DISP_BYTE_MASK];
    u32 flags = actor->flags_20;

    if ((flags & BH_GRID_DISP_ACTOR_FLAG_FORMATION) != 0U) {
        u8 leader_idx = (u8)((u32)actor->target_slot_38 & BH_GRID_DISP_BYTE_MASK);

        actor->flags_20 = flags & BH_GRID_DISP_ACTOR_FOLLOW_CLEAR_MASK;
        actors[leader_idx].formation_slot_27 &= (u8)(~(1U << actor->formation_slot_27));
    }
}

void WorldGrid_071(u8 actor_idx) {
    BhGridDispatchActorSlot *actors = BhGridDispatch_GetActors();
    u8 clamped_idx = (u8)((u32)actor_idx & BH_GRID_DISP_BYTE_MASK);
    const BhGridDispatchActorSlot *actor = &actors[clamped_idx];

    if ((actor->flags_20 & BH_GRID_DISP_ACTOR_FLAG_FORMATION) == 0U) {
        WorldGrid_069(clamped_idx, actor->linked_idx_25);
    }
    WorldGrid_057(clamped_idx);
}

void WorldGrid_072(u8 part_idx, void *pose_ptr) {
    void *poses_raw = &gArenaWork_0226;
    BhGridDispatchPartPose *poses = poses_raw;
    void *states_raw = &gArenaWork_0045;
    BhGridDispatchPartStateSlice *part_states = states_raw;
    void *pose_raw = pose_ptr;
    const BhGridDispatchPartPose *pose = pose_raw;
    u32 slot = (u32)part_idx & BH_GRID_DISP_BYTE_MASK;

    poses[slot] = *pose;
    part_states[slot].state_0E = pose->step_0E;
}
