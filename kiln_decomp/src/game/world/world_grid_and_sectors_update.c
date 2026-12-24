/* Per-frame world sector grid relocation, active actor updates, movement kinematics, terrain bounce, and steering. */
#include "game_api.h"
#include "world/world_grid_and_sectors_update.h"

STATIC_ASSERT(sizeof(WorldGridAndBhWgActorSlotV2) == 0x50, "BhWgActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(WorldGridAndBhWgActorType) == 0x68, "BhWgActorType must be 0x68 bytes");

/* Returns the base pointer to the 0x50-byte dynamic actor table at gBhState_0007. */
static WorldGridAndBhWgActorSlotV2 *BhWg_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const WorldGridAndBhWgActorType *BhWg_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Probes primary sector placement candidates for an actor based on archetype flags. */
static s16 BhWg_ProbePrimarySector(u8 actor_idx, u32 type_flags) {
    if ((type_flags & BH_WGU_TYPE_FLAG_PRIMARY_PROBE_A) != 0U) {
        return WorldGrid_085(actor_idx);
    }
    if ((type_flags & BH_WGU_TYPE_FLAG_PRIMARY_PROBE_B) != 0U) {
        return WorldGrid_088(actor_idx);
    }
    return BH_WGU_SECTOR_NONE;
}

/* Probes fallback sector placement candidates when primary placement fails. */
static s16 BhWg_ProbeFallbackSector(u8 actor_idx, u32 type_flags) {
    s16 sector_slot = BH_WGU_SECTOR_NONE;
    u32 fallback_mode = (type_flags & BH_WGU_TYPE_FLAG_FALLBACK_MASK) >> BH_WGU_TYPE_FLAG_FALLBACK_SHIFT;

    if (fallback_mode < BH_WGU_TYPE_FALLBACK_LIMIT) {
        sector_slot = WorldGrid_086(actor_idx);
    }
    if ((sector_slot == BH_WGU_SECTOR_NONE) && ((type_flags & BH_WGU_TYPE_FLAG_NO_FALLBACK_PROBE) == 0U)) {
        sector_slot = WorldGrid_087(actor_idx);
    }
    return sector_slot;
}

/* Accelerates or decelerates actor forward speed toward the archetype cruise speed. */
static void BhWg_StepSpeedTowardTarget(WorldGridAndBhWgActorSlotV2 *actor, const WorldGridAndBhWgActorType *type_info, s32 step_mult) {
    s16 cur_speed = actor->speed_fixed;
    s32 delta = (s32)type_info->accel_3E * step_mult;

    if (cur_speed < type_info->move_speed_40) {
        actor->speed_fixed = (s16)(cur_speed + delta);
    } else {
        actor->speed_fixed = (s16)(cur_speed - delta);
    }
}

s32 WorldGrid_049(u8 actor_idx, u8 type_id) {
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    u32 type_flags = actor_types[type_id].flags_54;
    s16 sector_slot;

    if ((type_flags & BH_WGU_TYPE_FLAG_STATIC_SECTOR) != 0U) {
        return 0;
    }

    sector_slot = BhWg_ProbePrimarySector(actor_idx, type_flags);
    if (sector_slot != BH_WGU_SECTOR_NONE) {
        return 1;
    }

    sector_slot = BhWg_ProbeFallbackSector(actor_idx, type_flags);
    return (sector_slot != BH_WGU_SECTOR_NONE) ? 1 : 0;
}

s32 WorldGrid_050(u8 actor_idx, u8 type_id) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    const WorldGridAndBhWgActorType *type_info = &actor_types[type_id];
    u32 type_flags = type_info->flags_54;
    WorldGridAndBhWgActorSlotV2 *actor;
    s16 sector_slot;

    if ((type_flags & BH_WGU_TYPE_FLAG_STATIC_SECTOR) != 0U) {
        return 0;
    }

    sector_slot = BhWg_ProbePrimarySector(actor_idx, type_flags);
    if (sector_slot != BH_WGU_SECTOR_NONE) {
        actor = &actors[actor_idx];
        if (actor->sector_wait_40 == 0) {
            WorldGrid_042(&actor->pos_x, sector_slot);
            WorldGrid_046(actor_idx);
            actor->status_47 |= BH_WGU_STATUS_SECTOR_UPDATED;
            if (BhWg_ProbePrimarySector(actor_idx, type_info->flags_54) != BH_WGU_SECTOR_NONE) {
                actor->sector_wait_40 = 1;
            }
            return 1;
        }

        if ((actor->flags_20 & BH_WGU_FLAG_SECTOR_WAIT_MASK) != 0U) {
            actor->sector_wait_40 = (s16)(actor->sector_wait_40 + 1);
            if (type_id == BH_WGU_ACTOR_TYPE_PLAYER) {
                if (actor->sector_wait_40 >= BH_WGU_SECTOR_WAIT_PLAYER_MAX) {
                    CameraAnd_064(&actor->pos_x);
                }
                return 1;
            }
            if ((actor->sector_wait_40 >= BH_WGU_SECTOR_WAIT_NPC_MAX) ||
                ((type_info->flags_54 & BH_WGU_TYPE_FLAG_PRIMARY_PROBE_B) != 0U)) {
                CameraAnd_064(&actor->pos_x);
            }
            return 1;
        }
        return 0;
    }

    sector_slot = BhWg_ProbeFallbackSector(actor_idx, type_flags);
    if (sector_slot != BH_WGU_SECTOR_NONE) {
        actor = &actors[actor_idx];
        WorldGrid_042(&actor->pos_x, sector_slot);
        WorldGrid_046(actor_idx);
        actor->status_47 |= BH_WGU_STATUS_SECTOR_UPDATED;
        return 1;
    }
    return 0;
}

void WorldGrid_051(void) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    void *end_raw = &gBhState_0444;
    WorldGridAndBhWgActorSlotV2 *actors_end = end_raw;
    void *active_raw = &gArenaWork_0223;
    const u8 *active_list = active_raw;
    WorldGridAndBhWgActorSlotV2 *actor;
    s32 i;

    for (i = 0; i < (s32)BH_WGU_ACTOR_POOL_LIMIT; i++) {
        u8 type_id;

        actor = &actors[i];
        type_id = actor->type_id;
        if (type_id != BH_WGU_ACTOR_TYPE_NONE) {
            u8 status = (u8)(actor->status_47 & (u8)~BH_WGU_STATUS_UPDATE_BITS);

            actor->status_47 = status;
            if ((status & BH_WGU_STATUS_TIMER_ACTIVE) != 0U) {
                actor->timer_34 = (s16)(actor->timer_34 - 1);
                if (actor->timer_34 < 0) {
                    actor->timer_34 = 0;
                    actor->status_47 = (u8)(status & (u8)~BH_WGU_STATUS_TIMER_ACTIVE);
                    if ((actor_types[type_id].flags_54 & BH_WGU_TYPE_FLAG_KEEP_CHASE_YAW) == 0U) {
                        actor->flags_20 &= ~BH_WGU_FLAG_CHASE_YAW_ACTIVE;
                        actor->move_yaw = actor->heading_yaw;
                    }
                }
            }

            if ((actor->sector_wait_40 != 0) ||
                ((actor->pos_x >> BH_WGU_CELL_SHIFT) != (actor->prev_x_2E >> BH_WGU_CELL_SHIFT)) ||
                ((actor->pos_z >> BH_WGU_CELL_SHIFT) != (actor->prev_z_32 >> BH_WGU_CELL_SHIFT))) {
                WorldGrid_050((u8)i, type_id);
            }
        }
    }

    for (i = 0; i < (s32)gArenaWork_0230; i++) {
        u8 actor_idx = active_list[i];
        const WorldGridAndBhWgActorSlotV2 *active_actor = &actors[actor_idx];
        u8 type_id = active_actor->type_id;

        if (((actor_types[type_id].flags_54 & BH_WGU_TYPE_FLAG_UPDATE_MASK) != 0U) &&
            (((s32)type_id >= BH_WGU_ACTOR_TYPE_MIN_REGULAR) ||
             ((active_actor->flags_20 & BH_WGU_FLAG_OFFSCREEN_DELETE_EXEMPT) == 0U))) {
            gArenaWork_0233 = -1;
            gArenaWork_0218 = 0;
            WorldGrid_048(actor_idx, (i + 1) & (s32)BH_WGU_ACTOR_INDEX_MASK, 1U);
        }
    }

    for (actor = actors; actor < actors_end; actor++) {
        u8 type_id = actor->type_id;
        u32 type_flags = actor_types[type_id].flags_54;

        if (((type_flags & BH_WGU_TYPE_FLAG_UPDATE_MASK) != 0U) &&
            (type_id != BH_WGU_ACTOR_TYPE_NONE) &&
            ((actor->status_47 & BH_WGU_STATUS_UPDATE_BITS) != 0U)) {
            actor->status_47 |= BH_WGU_STATUS_TIMER_ACTIVE;
            if ((type_flags & BH_WGU_TYPE_FLAG_KEEP_CHASE_YAW) == 0U) {
                actor->flags_20 &= ~BH_WGU_FLAG_CHASE_YAW_ACTIVE;
                actor->move_yaw = actor->heading_yaw;
            }
        }
    }

    for (i = 0; i < (s32)gArenaWork_0230; i++) {
        u8 actor_idx = active_list[i];

        actor = &actors[actor_idx];
        if ((actor->status_47 & BH_WGU_STATUS_FORCE_DELETE) != 0U) {
            WorldGrid_027((s32)actor_idx);
            actor->status_47 &= (u8)~BH_WGU_STATUS_FORCE_DELETE;
            if (WorldGrid_026((u8)i) != 0) {
                i--;
            } else {
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("Problems deleting active object to force off screen\n");
            }
        }
    }
}

void WorldGrid_052(s32 unused) {
    (void)unused;
}

void WorldGrid_053(u8 actor_idx) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    WorldGridAndBhWgActorSlotV2 *actor = &actors[actor_idx];
    u32 flags = actor->flags_20;
    s32 next_x = (s32)actor->pos_x;
    s32 next_z = (s32)actor->pos_z;
    u8 harvester_mode = ((flags & BH_WGU_FLAG_CHASE_YAW_ACTIVE) != 0U) ? BH_WGU_HARVESTER_MODE_CHASE : 0U;

    if ((flags & BH_WGU_FLAG_HARVESTER_ACTIVE) != 0U) {
        u8 harvester_id = (u8)(flags & BH_WGU_FLAG_HARVESTER_ID_MASK);

        AlienHarvesters_051(harvester_id, actor->speed_fixed, actor->move_yaw, actor->heading_yaw, harvester_mode);
        AlienHarvesters_048((u8)(actor->flags_20 & BH_WGU_FLAG_HARVESTER_ID_MASK), &next_x, &next_z, &harvester_mode);
    } else {
        f64 cos_val = (f64)(f32)coss((u16)actor->move_yaw) / BH_WGU_TRIG_SCALE_D;
        f64 sin_val = (f64)(f32)sins((u16)actor->move_yaw) / BH_WGU_TRIG_SCALE_D;

        next_x += (s32)((f64)actor->speed_fixed * cos_val) >> BH_WGU_MOVE_SHIFT;
        next_z += (s32)((f64)actor->speed_fixed * sin_val) >> BH_WGU_MOVE_SHIFT;
    }

    if (WorldGrid_055(actor_idx, (s16)next_x, (s16)next_z) != 0) {
        flags = actor->flags_20;
        if ((flags & BH_WGU_FLAG_HARVESTER_ACTIVE) != 0U) {
            s8 new_slot;

            AlienHarvesters_059((s8)(flags & BH_WGU_FLAG_HARVESTER_ID_MASK));
            actor->flags_20 &= ~BH_WGU_FLAG_HARVESTER_ID_MASK;
            new_slot = AlienHarvesters_061((s32)actor_idx, (u8)actor_types[actor->type_id].harvester_slot_50);
            actor->flags_20 |= (u32)(s32)new_slot;
        }
    }

    if (((actor_types[actor->type_id].flags_54 & BH_WGU_TYPE_FLAG_PITCH_STEP_MASK) != 0U) ||
        ((actor->flags_20 & BH_WGU_FLAG_VERTICAL_PITCH_MASK) != 0U)) {
        actor->pos_y = (s16)(actor->pos_y + (actor->pitch_10 >> BH_WGU_MOVE_SHIFT));
    }
}

void WorldGrid_054(u8 actor_idx) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorSlotV2 *actor = &actors[actor_idx];
    s32 step_scale = (s32)actor->speed_fixed * BH_WGU_FAST_LOOKAHEAD_MULT;
    f64 cos_val = (f64)(f32)coss((u16)actor->move_yaw) / BH_WGU_TRIG_SCALE_D;
    f64 sin_val = (f64)(f32)sins((u16)actor->move_yaw) / BH_WGU_TRIG_SCALE_D;
    s32 next_x = (s32)actor->pos_x + ((s32)((f64)step_scale * cos_val) >> BH_WGU_MOVE_SHIFT);
    s32 next_z = (s32)actor->pos_z + ((s32)((f64)step_scale * sin_val) >> BH_WGU_MOVE_SHIFT);

    WorldGrid_055(actor_idx, (s16)next_x, (s16)next_z);
}

s32 WorldGrid_055(u8 actor_idx, s16 next_x, s16 next_z) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    WorldGridAndBhWgActorSlotV2 *actor = &actors[actor_idx];
    u8 radius = actor_types[actor->type_id].collision_radius_0D;
    s32 hit = TerrainCollision_104(next_x, next_z, (s16)radius);

    if (hit != 0) {
        s16 bounce_angle = TerrainCollision_105(actor->pos_x, actor->pos_z, (s32)radius, hit);

        if ((bounce_angle == BH_WGU_BOUNCE_YAW_POS_90) || (bounce_angle == BH_WGU_BOUNCE_YAW_NEG_90)) {
            actor->move_yaw = (s16)(BH_WGU_BOUNCE_YAW_180 - actor->move_yaw);
            next_x = actor->pos_x;
        } else {
            actor->move_yaw = (s16)(-actor->move_yaw);
            next_z = actor->pos_z;
        }
        hit = 1;
    }

    actor->pos_x = next_x;
    actor->pos_z = next_z;
    return hit;
}

void WorldGrid_056(s32 actor_idx, s16 *unused_surface_y) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    WorldGridAndBhWgActorSlotV2 *actor = &actors[(u32)actor_idx & BH_WGU_ACTOR_INDEX_MASK];
    u8 type_id = actor->type_id;
    s16 surface_y = 0;
    s16 ground_y;

    (void)unused_surface_y;

    if (((actor->flags_20 & BH_WGU_FLAG_PLAYER_TERRAIN_HEIGHT) != 0U) ||
        (gBhState_0039 == BH_WGU_GAME_SUBSTATE_PAUSE)) {
        ground_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> BH_WGU_TERRAIN_HEIGHT_SHIFT);
    } else {
        WeaponsAnd_001(actor->pos_x, actor->pos_z, &surface_y);
        ground_y = surface_y;
    }

    if ((type_id == BH_WGU_ACTOR_TYPE_NPC_12) || (type_id == BH_WGU_ACTOR_TYPE_FLOATER)) {
        s16 min_y = (s16)(gArenaWork_0009 - BH_WGU_WATER_FLOOR_OFFSET_NPC);

        if (min_y >= ground_y) {
            ground_y = min_y;
        }
    } else if (type_id == BH_WGU_ACTOR_TYPE_PLAYER) {
        s16 min_y = (s16)(gArenaWork_0009 - BH_WGU_WATER_FLOOR_OFFSET_PLAYER);

        if (min_y >= ground_y) {
            ground_y = min_y;
        }
    }

    actor->pos_y = (s16)(actor_types[type_id].ground_offset_58 + ground_y);
}

void WorldGrid_057(u8 actor_idx) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    WorldGridAndBhWgActorSlotV2 *actor = &actors[actor_idx];
    const WorldGridAndBhWgActorType *type_info = &actor_types[actor->type_id];
    s32 step_mult = ((actor->flags_20 & BH_WGU_FLAG_SECTOR_WAIT_MASK) != 0U) ? 1 : BH_WGU_FAST_STEER_MULT;

    if (WorldGrid_060(actor_idx, &actor->move_yaw) == 0) {
        BhWg_StepSpeedTowardTarget(actor, type_info, step_mult);
        return;
    }

    actor->speed_fixed = (s16)(actor->speed_fixed - (step_mult * type_info->accel_3E));
    if (actor->speed_fixed < 0) {
        actor->speed_fixed = 0;
    }
}

void WorldGrid_058(u8 actor_idx) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    WorldGridAndBhWgActorSlotV2 *actor = &actors[actor_idx];
    const WorldGridAndBhWgActorType *type_info = &actor_types[actor->type_id];
    s32 step_mult = ((actor->flags_20 & BH_WGU_FLAG_SECTOR_WAIT_MASK) != 0U) ? 1 : BH_WGU_FAST_STEER_MULT;

    WorldGrid_060(actor_idx, &actor->move_yaw);
    BhWg_StepSpeedTowardTarget(actor, type_info, step_mult);
}

s32 WorldGrid_059(u8 actor_idx, s32 range) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorSlotV2 *actor = &actors[actor_idx];

    if ((actor->pos_x < (actor->target_x + range)) &&
        ((actor->target_x - range) < actor->pos_x) &&
        (actor->pos_z < (actor->target_z + range)) &&
        ((actor->target_z - range) < actor->pos_z) &&
        ((gBhState_0004 != BH_WGU_ERA_MODE_7) ||
         ((actor->pos_y < (actor->target_y + range)) &&
          ((actor->target_y - range) < actor->pos_y)))) {
        return 1;
    }

    return 0;
}

s32 WorldGrid_060(u8 actor_idx, s16 *yaw_out) {
    WorldGridAndBhWgActorSlotV2 *actors = BhWg_GetActors();
    const WorldGridAndBhWgActorType *actor_types = BhWg_GetActorTypes();
    WorldGridAndBhWgActorSlotV2 *actor = &actors[actor_idx];
    const WorldGridAndBhWgActorType *type_info = &actor_types[actor->type_id];
    s16 turn_rate = type_info->turn_rate_42;
    s32 step_mult = 1;
    u32 flags;

    if ((type_info->flags_54 & BH_WGU_TYPE_FLAG_PITCH_SEEK_Y) != 0U) {
        if (actor->pos_y < actor->target_y) {
            if (actor->pitch_10 < BH_WGU_PITCH_LIMIT_MAX) {
                actor->pitch_10 = (s16)(actor->pitch_10 + type_info->accel_3E);
            }
        }
        if (actor->target_y < actor->pos_y) {
            if (actor->pitch_10 >= BH_WGU_PITCH_LIMIT_MIN) {
                actor->pitch_10 = (s16)(actor->pitch_10 - type_info->accel_3E);
            }
        }
    }

    flags = actor->flags_20;
    if ((flags & BH_WGU_FLAG_SECTOR_WAIT_MASK) == 0U) {
        step_mult = BH_WGU_FAST_STEER_MULT;
    }

    if ((flags & BH_WGU_FLAG_NO_TURN) == 0U) {
        s16 delta_yaw = (s16)(actor->target_yaw_2A - actor->move_yaw);
        s32 turn_step = (s32)turn_rate * step_mult;

        if ((-turn_rate * step_mult) >= delta_yaw) {
            *yaw_out = (s16)(*yaw_out - (s16)turn_step);
            return 1;
        }
        if (turn_step < delta_yaw) {
            *yaw_out = (s16)(*yaw_out + (s16)turn_step);
            return 1;
        }
    }

    return 0;
}
