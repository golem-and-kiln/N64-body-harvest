/* Actor speed ramping, target chase/LOS behavior, proximity checks, deactivation effects, and batch actor cleanup. */
#include "game_api.h"
#include "render/camera_and_projection_update.h"

STATIC_ASSERT(sizeof(BhCamUpdateActorSlot) == 0x50, "BhCamUpdateActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamUpdateTimerSlice) == 0x50, "BhCamUpdateTimerSlice must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamUpdateActorType) == 0x68, "BhCamUpdateActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCamUpdateVehicleRadiusSlice) == 0x70, "BhCamUpdateVehicleRadiusSlice must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhCamUpdateWaveSlot) == 0x14, "BhCamUpdateWaveSlot must be 0x14 bytes");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, move_yaw) == 0x0E, "BhCamUpdateActorSlot.move_yaw must be at 0x0E");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, speed_fixed) == 0x12, "BhCamUpdateActorSlot.speed_fixed must be at 0x12");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, type_id) == 0x1A, "BhCamUpdateActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, flags_20) == 0x20, "BhCamUpdateActorSlot.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, sub_type_24) == 0x24, "BhCamUpdateActorSlot.sub_type_24 must be at 0x24");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, desired_yaw_2A) == 0x2A, "BhCamUpdateActorSlot.desired_yaw_2A must be at 0x2A");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, timer_2C) == 0x2C, "BhCamUpdateActorSlot.timer_2C must be at 0x2C");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, timer_3A) == 0x3A, "BhCamUpdateActorSlot.timer_3A must be at 0x3A");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, wave_idx_3E) == 0x3E, "BhCamUpdateActorSlot.wave_idx_3E must be at 0x3E");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, state_47) == 0x47, "BhCamUpdateActorSlot.state_47 must be at 0x47");
STATIC_ASSERT(offsetof(BhCamUpdateActorSlot, los_clear_4E) == 0x4E, "BhCamUpdateActorSlot.los_clear_4E must be at 0x4E");
STATIC_ASSERT(offsetof(BhCamUpdateActorType, slot_0C) == 0x0C, "BhCamUpdateActorType.slot_0C must be at 0x0C");
STATIC_ASSERT(offsetof(BhCamUpdateActorType, flags_16) == 0x16, "BhCamUpdateActorType.flags_16 must be at 0x16");
STATIC_ASSERT(offsetof(BhCamUpdateActorType, slot_38) == 0x38, "BhCamUpdateActorType.slot_38 must be at 0x38");
STATIC_ASSERT(offsetof(BhCamUpdateActorType, speed_step_3E) == 0x3E, "BhCamUpdateActorType.speed_step_3E must be at 0x3E");
STATIC_ASSERT(offsetof(BhCamUpdateActorType, move_speed_40) == 0x40, "BhCamUpdateActorType.move_speed_40 must be at 0x40");
STATIC_ASSERT(offsetof(BhCamUpdateWaveSlot, active_flag_11) == 0x11, "BhCamUpdateWaveSlot.active_flag_11 must be at 0x11");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *BhCamUpd_AddrToPtr(u32 addr) {
    BhCamUpdateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the actor slot array at gBhState_0007. */
static BhCamUpdateActorSlot *BhCamUpd_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhCamUpdateActorType *BhCamUpd_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the active player or vehicle entity referenced by gBhState_0019. */
static const BhCamUpdatePlayer *BhCamUpd_GetActivePlayer(void) {
    return BhCamUpd_AddrToPtr(gBhState_0019);
}

/* Adjusts movement speed for range bounds, updates the stuck timer, and ramps speed toward target. */
static s16 BhCamUpd_ApplyRangeSpeedAndStuckCheck(
    u8 actor_idx,
    BhCamUpdateActorSlot *actor,
    s16 dist,
    s16 min_dist,
    s16 max_dist,
    s16 move_speed
) {
    if ((actor->flags_20 & BH_CAM_UPD_FLAG_RANGE_MODE) != 0U) {
        if ((actor->flags_20 & BH_CAM_UPD_FLAG_REVERSE_RANGE) != 0U) {
            if (max_dist < dist) {
                move_speed = (s16)(-move_speed);
            } else if (min_dist < dist) {
                move_speed = 0;
            }
        } else if (dist < min_dist) {
            move_speed = (s16)(-move_speed);
        } else if (dist < max_dist) {
            move_speed = 0;
        }
    }

    if ((move_speed == 0) && ((actor->state_47 & BH_CAM_UPD_STATE_NO_STUCK_CHK) == 0U)) {
        actor->timer_3A = (s16)(actor->timer_3A - 1);
    } else {
        actor->timer_3A = BH_CAM_UPD_TIMER_RESET;
    }

    if ((actor->timer_3A <= 0) && ((actor->state_47 & BH_CAM_UPD_STATE_NO_STUCK_CHK) == 0U)) {
        CameraAnd_006(actor_idx);
    }

    CameraAnd_049(actor_idx, move_speed);
    return move_speed;
}

void CameraAnd_049(u8 actor_idx, s16 target_speed) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[actor_idx];
    const BhCamUpdateActorType *actor_types = BhCamUpd_GetActorTypes();
    u8 type_id = actor->type_id;
    s16 step = actor_types[type_id].speed_step_3E;

    if (WorldGrid_060(actor_idx, &actor->move_yaw) != 0) {
        target_speed = 0;
    }

    if (target_speed < actor->speed_fixed) {
        actor->speed_fixed = (s16)(actor->speed_fixed - step);
        if (actor->speed_fixed < target_speed) {
            actor->speed_fixed = target_speed;
        }
    }

    if (actor->speed_fixed < target_speed) {
        actor->speed_fixed = (s16)(actor->speed_fixed + step);
        if (target_speed < actor->speed_fixed) {
            actor->speed_fixed = target_speed;
        }
    }
}

s32 CameraAnd_050(u8 actor_idx, s16 min_dist, s16 max_dist) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[actor_idx];
    const BhCamUpdateActorType *actor_types = BhCamUpd_GetActorTypes();
    s16 dx = (s16)(actor->pos_x - actor->target_x);
    s16 dz = (s16)(actor->pos_z - actor->target_z);
    s16 abs_dx = ABS(dx);
    s16 abs_dz = ABS(dz);
    s16 chebyshev_dist = (abs_dz < abs_dx) ? abs_dx : abs_dz;
    s16 base_speed = actor_types[actor->type_id].move_speed_40;
    s16 applied_speed;

    applied_speed = BhCamUpd_ApplyRangeSpeedAndStuckCheck(
        actor_idx,
        actor,
        chebyshev_dist,
        min_dist,
        max_dist,
        base_speed
    );

    return (applied_speed == 0) ? 1 : 0;
}

void CameraAnd_051(u8 actor_idx, s32 dist) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[actor_idx];

    if (dist < BH_CAM_UPD_LOS_FAR_DIST) {
        CameraAnd_020(actor_idx);
    } else {
        actor->los_clear_4E = 1;
    }

    if ((actor->los_clear_4E == 0) && (dist < BH_CAM_UPD_LOS_NEAR_DIST)) {
        actor->flags_20 = (actor->flags_20 | BH_CAM_UPD_FLAG_LOS_NEAR) & ~BH_CAM_UPD_FLAG_RANGE_MODE;
        return;
    }

    actor->flags_20 = (actor->flags_20 | BH_CAM_UPD_FLAG_RANGE_MODE) & ~BH_CAM_UPD_FLAG_LOS_NEAR;
}

s32 CameraAnd_052(u8 actor_idx, s16 min_dist, s16 max_dist) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[actor_idx];
    const BhCamUpdateActorType *actor_types = BhCamUpd_GetActorTypes();
    s16 base_speed = actor_types[actor->type_id].move_speed_40;
    void *player_raw = BhCamUpd_AddrToPtr(gBhState_0019);
    s16 *player_words = player_raw;
    void *actor_raw = actor;
    s16 *actor_words = actor_raw;
    s16 dist = CameraAnd_012(player_words, actor_words);

    CameraAnd_051(actor_idx, (s32)dist);

    if (actor->los_clear_4E == 0) {
        WorldGrid_057(actor_idx);
        return 0;
    }

    if ((actor->state_47 & BH_CAM_UPD_STATE_ALT_BEHAVIOR) != 0U) {
        CameraAnd_047(actor_idx);
    } else {
        BhCamUpd_ApplyRangeSpeedAndStuckCheck(
            actor_idx,
            actor,
            dist,
            min_dist,
            max_dist,
            base_speed
        );
    }

    return 1;
}

s32 CameraAnd_053(u8 actor_idx, s16 radius_pad, u8 part_idx) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    void *actor_raw = &actors[actor_idx];
    s16 *actor_words = actor_raw;
    const BhCamUpdatePlayer *player = BhCamUpd_GetActivePlayer();
    u8 player_type = player->type_id;
    void *veh_raw = &gArenaWork_0018;
    const BhCamUpdateVehicleRadiusSlice *veh_radii = veh_raw;
    s32 part_x = 0;
    s32 part_y = 0;
    s32 part_z = 0;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 dist;

    WeaponsAnd_071(actor_words, (s32)part_idx, &part_x, &part_y, &part_z);
    dx = (s32)player->pos_x - part_x;
    dy = (s32)player->pos_y - part_y;
    dz = (s32)player->pos_z - part_z;
    dist = (s32)sqrtf((f32)((dx * dx) + (dy * dy) + (dz * dz)));

    if (dist < ((s32)veh_radii[player_type].radius_0C + (s32)radius_pad)) {
        return 1;
    }

    return 0;
}

void CameraAnd_054(u8 actor_idx) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[actor_idx];
    u32 flags = actor->flags_20;

    if ((flags & BH_CAM_UPD_FLAG_DEACTIVATING) == 0U) {
        actor->speed_fixed = 0;
        actor->timer_2C = BH_CAM_UPD_DEATH_TIMER_INIT;
        actor->flags_20 = flags | BH_CAM_UPD_FLAG_DYING;
    }
}

void CameraAnd_055(s32 actor_idx) {
    u8 idx = (u8)((u32)actor_idx & BH_CAM_UPD_ACTOR_MASK);
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[idx];
    const BhCamUpdateActorType *actor_types = BhCamUpd_GetActorTypes();
    u32 group_flags = actor->flags_20 & BH_CAM_UPD_FLAG_GROUP_MASK;
    s32 step = (group_flags != 0U) ? BH_CAM_UPD_DEATH_STEP_GROUP : BH_CAM_UPD_DEATH_STEP_DEFAULT;
    s16 timer = actor->timer_2C;

    if (timer > 0) {
        if ((timer == BH_CAM_UPD_DEATH_FX_TICK_LO) ||
            ((group_flags == 0U) && ((timer & BH_CAM_UPD_DEATH_FX_MASK) == BH_CAM_UPD_DEATH_FX_TICK_HI))) {
            const BhCamUpdateActorType *atype = &actor_types[actor->type_id];
            s16 fx_param = ((atype->flags_16 & BH_CAM_UPD_TYPE_FX_ALT_MASK) == BH_CAM_UPD_TYPE_FX_ALT_VAL)
                ? atype->slot_38
                : atype->slot_0C;

            HudAnd_067(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                fx_param,
                BH_CAM_UPD_DEATH_FX_PARAM_R,
                BH_CAM_UPD_DEATH_FX_PARAM_G,
                BH_CAM_UPD_DEATH_FX_PARAM_B,
                BH_CAM_UPD_DEATH_FX_PARAM_A
            );
        }
        actor->timer_2C = (s16)(actor->timer_2C - step);
        return;
    }

    WorldGrid_018(idx);
}

void CameraAnd_056(s32 actor_idx) {
    void *raw = &gBhState_0053;
    BhCamUpdateTimerSlice *timer_slots = raw;

    timer_slots[(u32)actor_idx & BH_CAM_UPD_ACTOR_MASK].timer_3A = 0;
}

void CameraAnd_057(u8 actor_idx) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[actor_idx];

    if (actor->timer_3A != 0) {
        actor->timer_3A = (s16)(actor->timer_3A - 1);
    } else {
        actor->desired_yaw_2A = (s16)Core_Routine_037();
        actor->timer_3A = (s16)(Core_Routine_037() >> BH_CAM_UPD_WANDER_TIMER_SHIFT);
        if (Core_Routine_037() < BH_CAM_UPD_WANDER_FLIP_THRESH) {
            actor->flags_20 |= BH_CAM_UPD_FLAG_REVERSE_RANGE;
        } else {
            actor->flags_20 &= ~BH_CAM_UPD_FLAG_REVERSE_RANGE;
        }
    }

    WorldGrid_057(actor_idx);
}

void CameraAnd_058(u8 actor_idx) {
    BhCamUpdateActorSlot *actors = BhCamUpd_GetActors();
    BhCamUpdateActorSlot *actor = &actors[actor_idx];
    const BhCamUpdateActorType *actor_types = BhCamUpd_GetActorTypes();
    const BhCamUpdatePlayer *player = BhCamUpd_GetActivePlayer();
    s32 dx = (s32)actor->pos_x - (s32)player->pos_x;
    s32 dz = (s32)actor->pos_z - (s32)player->pos_z;
    s32 half_dist_sq = ((dx * dx) >> BH_CAM_UPD_DIST_QUARTER_SHIFT) + ((dz * dz) >> BH_CAM_UPD_DIST_QUARTER_SHIFT);

    if (((s32)sqrtf((f32)half_dist_sq) < BH_CAM_UPD_FLEE_DIST_HALF) &&
        (CameraAnd_014(actor_idx, BH_CAM_UPD_FLEE_CONE_ANGLE) != 0)) {
        CameraAnd_049(actor_idx, (s16)(-actor_types[actor->type_id].move_speed_40));
        return;
    }

    actor->flags_20 |= BH_CAM_UPD_FLAG_REVERSE_RANGE;
    WorldGrid_057(actor_idx);
}

s32 CameraAnd_059(void) {
    void *end_raw = &gBhState_0443;
    BhCamUpdateActorSlot *actor = end_raw;
    s32 idx;
    s32 last_idx = BH_CAM_UPD_LAST_ACTOR_IDX;

    for (idx = BH_CAM_UPD_LAST_ACTOR_IDX; idx >= 0; idx--, actor--) {
        u8 type_id = actor->type_id;
        s32 eligible = FALSE;

        if (type_id >= (u8)BH_CAM_UPD_TYPE_PLAYER_UNIT) {
            eligible = TRUE;
        } else if (type_id == (u8)BH_CAM_UPD_TYPE_HUMAN) {
            u8 sub_type = actor->sub_type_24;

            if ((sub_type == (u8)BH_CAM_UPD_SUBTYPE_CIVILIAN) ||
                (sub_type == (u8)BH_CAM_UPD_SUBTYPE_SPECIAL)) {
                eligible = TRUE;
            }
        }

        if (eligible &&
            (type_id < (u8)BH_CAM_UPD_TYPE_LIMIT_1A) &&
            (type_id != (u8)BH_CAM_UPD_TYPE_STATIC_18) &&
            (type_id != (u8)BH_CAM_UPD_TYPE_STATIC_17) &&
            ((actor->flags_20 & BH_CAM_UPD_FLAG_NO_SEPARATE) == 0U)) {
            void *actor_raw = actor;

            CameraAnd_064(actor_raw);
        }

        last_idx = idx;
    }

    return last_idx;
}

void CameraAnd_060(void) {
    BhCamUpdateActorSlot *actor = BhCamUpd_GetActors();
    void *waves_raw = &gArenaWork_0096;
    BhCamUpdateWaveSlot *waves = waves_raw;
    s32 idx;

    for (idx = 0; idx < BH_CAM_UPD_ACTOR_COUNT; idx++, actor++) {
        u8 type_id = actor->type_id;

        if ((type_id == (u8)BH_CAM_UPD_TYPE_PLAYER_UNIT) ||
            (type_id == (u8)BH_CAM_UPD_TYPE_SPECIAL_20)) {
            void *actor_raw = actor;

            CameraAnd_064(actor_raw);
        } else if ((type_id != (u8)BH_CAM_UPD_TYPE_HUMAN) &&
                   (type_id != (u8)BH_CAM_UPD_TYPE_STATIC_18) &&
                   (type_id != (u8)BH_CAM_UPD_TYPE_STATIC_17)) {
            u8 wave_idx = actor->wave_idx_3E;

            if (wave_idx != BH_CAM_UPD_WAVE_NONE) {
                waves[wave_idx].active_flag_11 = 1U;
            }
            CameraAnd_054((u8)idx);
        }
    }
}
