/* Player/harvester steering, yaw-turning state machine, tilt-motion calculation, swimming flags, and skeletal animation control. */
#include "game_api.h"
#include "ai/alien_harvesters_core.h"

STATIC_ASSERT(sizeof(BhHarvMotionParams) == 0x20, "BhHarvMotionParams must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhHarvWaypointPath) == 0x18, "BhHarvWaypointPath must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhHarvAnimDef) == 0x34, "BhHarvAnimDef must be 0x34 bytes");
STATIC_ASSERT(offsetof(BhHarvEntity, yaw) == 0x0E, "BhHarvEntity.yaw must be at 0x0E");
STATIC_ASSERT(offsetof(BhHarvEntity, flags_20) == 0x20, "BhHarvEntity.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(BhHarvEntity, pos_x_f) == 0x4C, "BhHarvEntity.pos_x_f must be at 0x4C");
STATIC_ASSERT(offsetof(BhHarvEntity, pos_z_f) == 0x54, "BhHarvEntity.pos_z_f must be at 0x54");
STATIC_ASSERT(offsetof(BhHarvAnimClip, asset_id) == 0xE50, "BhHarvAnimClip.asset_id must be at 0xE50");
STATIC_ASSERT(offsetof(BhHarvSkeletalState, root_frame_index) == 0x1A, "BhHarvSkeletalState.root_frame_index must be at 0x1A");
STATIC_ASSERT(offsetof(BhHarvSkeletalState, root_elapsed_time) == 0x1C, "BhHarvSkeletalState.root_elapsed_time must be at 0x1C");
STATIC_ASSERT(offsetof(BhHarvSkeletalState, clip_a_addr) == 0x404, "BhHarvSkeletalState.clip_a_addr must be at 0x404");
STATIC_ASSERT(offsetof(BhHarvSkeletalState, anim_id) == 0x40C, "BhHarvSkeletalState.anim_id must be at 0x40C");
STATIC_ASSERT(offsetof(BhHarvSkeletalState, prev_root_x) == 0x414, "BhHarvSkeletalState.prev_root_x must be at 0x414");
STATIC_ASSERT(offsetof(BhHarvSkeletalState, loop_count) == 0x41C, "BhHarvSkeletalState.loop_count must be at 0x41C");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhHarv_AddrToPtr(u32 addr) {
    BhHarvAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host void pointer into a 32-bit address value for render/animation APIs. */
static s32 BhHarv_PtrToAddrS32(void *ptr) {
    BhHarvAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (s32)conv.addr;
}

/* Reinterprets 32 raw register bits stored in a void * argument as an IEEE-754 f32. */
static f32 BhHarv_PtrBitsToF32(void *ptr) {
    BhHarvAddrConv addr_conv = { 0 };
    BhHarvFloatBitsConv float_conv = { 0 };

    addr_conv.ptr = ptr;
    float_conv.bits = (u32)addr_conv.addr;
    return float_conv.fval;
}

/* Calls AlienHarvesters_101 with its real entity-pointer argument and pointer return value. */
static BhHarvTypeMotionView *BhHarv_LookupTypeMotion(s16 *entity_ptr) {
    void *fn_raw = AlienHarvesters_101;
    BhHarvTypeMotionFn lookup_fn = fn_raw;

    return lookup_fn(entity_ptr);
}

/* Calls AlienHarvesters_091 and returns its s16 terrain slope angle in $v0. */
static s16 BhHarv_GetGroundSlope(s16 pos_x, s16 pos_z, s16 yaw) {
    void *fn_raw = AlienHarvesters_091;
    BhHarvGroundSlopeFn slope_fn = fn_raw;

    return slope_fn(pos_x, pos_z, yaw);
}

/* Steps an entity's yaw toward target_yaw by step_size, snapping when within range. */
static void BhHarv_StepYawToward(BhHarvEntity *entity, s16 cur_yaw, s16 target_yaw, s16 diff, s32 step_size) {
    if (diff < -step_size) {
        entity->yaw = (s16)(cur_yaw + step_size);
        return;
    }
    if (step_size < diff) {
        entity->yaw = (s16)(cur_yaw - step_size);
        return;
    }
    entity->yaw = target_yaw;
}

/* Copies the mirror bit and return-animation target from the active animation entry into turn_anim_id. */
static void BhHarv_ConfigureTurnAnim(BhHarvAnimDef *anim_table, s32 turn_anim_id) {
    BhHarvAnimDef *cur_desc = &anim_table[gArenaWork_0466];
    BhHarvAnimDef *turn_desc = &anim_table[turn_anim_id];

    if (cur_desc->flags & BH_HARV_ANIM_FLAG_MIRROR) {
        turn_desc->flags |= BH_HARV_ANIM_FLAG_MIRROR;
    } else {
        turn_desc->flags &= ~BH_HARV_ANIM_FLAG_MIRROR;
    }

    if (!(cur_desc->flags & BH_HARV_ANIM_FLAG_TURN_RETURN)) {
        turn_desc->next_anim_id = gArenaWork_0466;
    } else {
        turn_desc->next_anim_id = cur_desc->next_anim_id;
    }
}

/* Binary four-argument implementation of AlienHarvesters_009 locomotion animation dispatch. */
static void BhHarv_UpdateLocomotionAnim(void *skel_ptr, s32 idle_anim, s32 move_anim, f32 speed) {
    BhHarvSkeletalState *skel = skel_ptr;
    void *table_raw = &gGameData_0250;
    const BhHarvAnimDef *anim_table = table_raw;
    s32 cur_anim = skel->anim_id;

    if (anim_table[cur_anim].flags & BH_HARV_ANIM_FLAG_LOCKED) {
        return;
    }

    if (speed > 0.0f) {
        if ((move_anim != cur_anim) && (cur_anim >= BH_HARV_ANIM_LOCOMOTION_MIN)) {
            AlienHarvesters_008(skel_ptr, move_anim, 0, speed);
            return;
        }
        {
            void *clip_raw = BhHarv_AddrToPtr(skel->clip_a_addr);
            const BhHarvAnimClip *clip = clip_raw;

            if (clip->asset_id == 0) {
                AlienHarvesters_008(skel_ptr, move_anim, anim_table[move_anim].next_anim_id, speed);
            }
        }
        return;
    }

    if ((cur_anim < BH_HARV_ANIM_STOP_MAX) || (cur_anim == BH_HARV_ANIM_SPECIAL_3B)) {
        AlienHarvesters_008(skel_ptr, idle_anim, 0, 0.0f);
    }
}

/* Binary float-argument implementation of AlienHarvesters_010 clip completion chaining. */
static void BhHarv_AdvanceClipChain(void *skel_ptr, f32 start_frame) {
    BhHarvSkeletalState *skel = skel_ptr;
    void *clip_raw = BhHarv_AddrToPtr(skel->clip_a_addr);
    const BhHarvAnimClip *clip = clip_raw;
    void *table_raw = &gGameData_0250;
    const BhHarvAnimDef *anim_table = table_raw;
    const BhHarvAnimDef *desc;
    s32 cur_anim;

    if (clip->asset_id != 0) {
        return;
    }

    cur_anim = skel->anim_id;
    desc = &anim_table[cur_anim];
    if (desc->chain_enabled != 0) {
        if (desc->flags & BH_HARV_ANIM_FLAG_LOOP) {
            if (skel->loop_count == desc->max_loops) {
                AlienHarvesters_008(skel_ptr, desc->chain_next_anim, 0, start_frame);
                skel->loop_count = 0U;
                return;
            }
            AlienHarvesters_008(skel_ptr, cur_anim, desc->next_anim_id, start_frame);
            skel->loop_count = (u8)(skel->loop_count + 1U);
            return;
        }
        AlienHarvesters_008(skel_ptr, desc->chain_next_anim, 0, start_frame);
        return;
    }

    if (desc->flags & BH_HARV_ANIM_FLAG_LOOP) {
        AlienHarvesters_008(skel_ptr, cur_anim, desc->next_anim_id, start_frame);
        return;
    }
    if (desc->flags & BH_HARV_ANIM_FLAG_CHAIN) {
        AlienHarvesters_008(skel_ptr, desc->next_anim_id, 0, start_frame);
    }
}

s32 AlienHarvesters_001(s16 steer_dir, f32 *target_ptr, f32 *origin_ptr, s32 current_yaw, f32 deadzone_deg) {
    void *target_raw = target_ptr;
    const Vec3f *target_pos = target_raw;
    void *origin_raw = origin_ptr;
    const Vec3f *origin_pos = origin_raw;
    s32 aim_yaw = Core_Routine_035(target_pos->z - origin_pos->z, target_pos->x - origin_pos->x) & BH_HARV_ANGLE_MASK;
    s32 raw_diff = (current_yaw & BH_HARV_ANGLE_MASK) - aim_yaw;
    s32 abs_raw = (raw_diff >= 0) ? raw_diff : -raw_diff;
    s32 signed_diff = raw_diff;
    s32 abs_diff;
    s16 half_deadzone;

    if (abs_raw >= BH_HARV_ANGLE_HALF_TURN_PLUS_1) {
        signed_diff = raw_diff + ((raw_diff > 0) ? -BH_HARV_ANGLE_FULL_TURN_I : BH_HARV_ANGLE_FULL_TURN_I);
    }

    abs_diff = (signed_diff >= 0) ? signed_diff : -signed_diff;
    half_deadzone = (s16)(s32)(((f64)((deadzone_deg / 2.0f) * BH_HARV_ANGLE_HALF_SCALE_F)) / BH_HARV_HALF_CIRCLE_DEG);
    if (abs_diff < half_deadzone) {
        return BH_HARV_STEER_NONE;
    }

    if ((signed_diff >= 0) && (steer_dir >= BH_HARV_STEER_MIN_LEFT)) {
        return BH_HARV_STEER_RIGHT;
    }
    if ((signed_diff < 0) && (steer_dir < BH_HARV_STEER_MAX_RIGHT)) {
        return BH_HARV_STEER_LEFT;
    }
    return BH_HARV_STEER_NONE;
}

void AlienHarvesters_002(s16 *entity_ptr, s16 target_yaw, f32 unused_rate) {
    void *entity_raw = entity_ptr;
    BhHarvEntity *entity = entity_raw;
    void *table_raw = &gGameData_0250;
    BhHarvAnimDef *anim_table = table_raw;
    s16 cur_yaw;
    s16 diff;
    s16 abs_diff;

    (void)unused_rate;
    gArenaWork_0435 = 0;
    cur_yaw = entity->yaw;
    diff = (s16)(cur_yaw - target_yaw);
    abs_diff = (diff >= 0) ? diff : (s16)(-diff);
    if ((s32)abs_diff >= BH_HARV_ANGLE_LARGE_WRAP_THRESH) {
        gArenaWork_0435 = 1;
        cur_yaw = entity->yaw;
        diff = (s16)(cur_yaw - target_yaw);
    }

    if ((diff < -BH_HARV_ANGLE_90_DEG) &&
        (gArenaWork_0466 != BH_HARV_ANIM_TURN_STAND_R) &&
        !(gArenaWork_0467 & BH_HARV_STATUS_SWIMMING)) {
        BhHarv_ConfigureTurnAnim(anim_table, BH_HARV_ANIM_TURN_STAND_R);
        AlienHarvesters_008(&gArenaWork_0463, BH_HARV_ANIM_TURN_STAND_R, 0, 0.0f);
        gArenaWork_0455 = (s16)(target_yaw - entity->yaw) / BH_HARV_TURN_DIVISOR_STAND;
        cur_yaw = entity->yaw;
        diff = (s16)(cur_yaw - target_yaw);
    } else if ((diff >= BH_HARV_ANGLE_90_DEG_PLUS_1) &&
               (gArenaWork_0466 != BH_HARV_ANIM_TURN_STAND_L) &&
               !(gArenaWork_0467 & BH_HARV_STATUS_SWIMMING)) {
        BhHarv_ConfigureTurnAnim(anim_table, BH_HARV_ANIM_TURN_STAND_L);
        AlienHarvesters_008(&gArenaWork_0463, BH_HARV_ANIM_TURN_STAND_L, 0, 0.0f);
        gArenaWork_0455 = (s16)(entity->yaw - target_yaw) / BH_HARV_TURN_DIVISOR_STAND;
        cur_yaw = entity->yaw;
        diff = (s16)(cur_yaw - target_yaw);
    } else if (!(anim_table[gArenaWork_0466].flags & BH_HARV_ANIM_FLAG_TURN_RETURN)) {
        gArenaWork_0455 = BH_HARV_TURN_STEP_FAST;
        cur_yaw = entity->yaw;
        diff = (s16)(cur_yaw - target_yaw);
    }

    BhHarv_StepYawToward(entity, cur_yaw, target_yaw, diff, gArenaWork_0455);
}

void AlienHarvesters_003(s16 *entity_ptr) {
    void *stick_raw = BhHarv_AddrToPtr(gArenaWork_0552);
    const Vec3s *stick = stick_raw;
    Vec3f scaled_input;
    f32 blend_t;
    void *table_raw = &gGameData_0241;
    const BhHarvMotionParams *motion_table = table_raw;
    const BhHarvMotionParams *entry;
    BhHarvTypeMotionView *type_motion;
    s16 base_tilt;
    u16 tilt_angle;

    scaled_input.x = (f32)(stick->x / 4);
    scaled_input.y = (f32)(stick->y / 4);
    scaled_input.z = (f32)(stick->z / 4);
    blend_t = DestructiblesAnd_120(entity_ptr, &scaled_input.x);

    entry = &motion_table[gArenaWork_0457];
    base_tilt = entry->tilt_angle;
    tilt_angle = (u16)(s32)(((f32)base_tilt * (1.0f - blend_t)) + ((f32)(-base_tilt) * blend_t));

    type_motion = BhHarv_LookupTypeMotion(entity_ptr);
    type_motion->slot_20 = entry->slot_18;
    type_motion->slot_22 = (s16)(s32)(
        ((f64)entry->slot_1C * ((f64)(f32)sins(tilt_angle) / BH_HARV_ANGLE_HALF_SCALE_D)) +
        (((f64)(f32)entry->slot_1A * 64.0) / (f64)(f32)gArenaWork_0471));
    type_motion->slot_24 = (s16)(s32)(
        ((f64)(f32)coss(tilt_angle) / BH_HARV_ANGLE_HALF_SCALE_D) * (f64)entry->slot_1C);
}

void AlienHarvesters_004(s16 *entity_ptr, s16 target_yaw) {
    void *entity_raw = entity_ptr;
    BhHarvEntity *entity = entity_raw;
    void *table_raw = &gGameData_0250;
    const BhHarvAnimDef *anim_table = table_raw;
    s32 swimming = gArenaWork_0467 & BH_HARV_STATUS_SWIMMING;
    s16 diff;

    if (swimming == (s32)BH_HARV_STATUS_SWIMMING) {
        if (gArenaWork_0466 != BH_HARV_ANIM_SWIM_IDLE) {
            AlienHarvesters_008(&gArenaWork_0463, BH_HARV_ANIM_SWIM_IDLE, 0, 0.0f);
            swimming = gArenaWork_0467 & BH_HARV_STATUS_SWIMMING;
        }
    } else if ((gArenaWork_0466 != BH_HARV_ANIM_WADE_IDLE) &&
               (gArenaWork_0466 != BH_HARV_ANIM_WADE_TURN_L) &&
               (gArenaWork_0466 != BH_HARV_ANIM_WADE_TURN_R)) {
        AlienHarvesters_008(&gArenaWork_0463, BH_HARV_ANIM_WADE_IDLE, 0, 0.0f);
        swimming = gArenaWork_0467 & BH_HARV_STATUS_SWIMMING;
    }

    if (swimming == (s32)BH_HARV_STATUS_SWIMMING) {
        gArenaWork_0455 = BH_HARV_TURN_STEP_FAST;
        diff = (s16)(entity->yaw - target_yaw);
    } else {
        diff = (s16)(entity->yaw - target_yaw);
        if ((diff < -BH_HARV_ANGLE_90_DEG) && (gArenaWork_0466 != BH_HARV_ANIM_WADE_TURN_R) && (swimming == 0)) {
            AlienHarvesters_008(&gArenaWork_0463, BH_HARV_ANIM_WADE_TURN_R, 0, 0.0f);
            gArenaWork_0455 = (s16)(target_yaw - entity->yaw) / BH_HARV_TURN_DIVISOR_WADE;
            diff = (s16)(entity->yaw - target_yaw);
        } else if ((diff >= BH_HARV_ANGLE_90_DEG_PLUS_1) && (gArenaWork_0466 != BH_HARV_ANIM_WADE_TURN_L) && (swimming == 0)) {
            AlienHarvesters_008(&gArenaWork_0463, BH_HARV_ANIM_WADE_TURN_L, 0, 0.0f);
            gArenaWork_0455 = (s16)(entity->yaw - target_yaw) / BH_HARV_TURN_DIVISOR_WADE;
            diff = (s16)(entity->yaw - target_yaw);
        } else if (!(anim_table[gArenaWork_0466].flags & BH_HARV_ANIM_FLAG_TURN_RETURN)) {
            gArenaWork_0455 = BH_HARV_TURN_STEP_FAST;
            diff = (s16)(entity->yaw - target_yaw);
        }
    }

    BhHarv_StepYawToward(entity, entity->yaw, target_yaw, diff, gArenaWork_0455);
}

void AlienHarvesters_005(void) {
    osSyncPrintf("Player start swimming\n");
    gArenaWork_0467 |= BH_HARV_STATUS_SWIMMING;
}

void AlienHarvesters_006(void) {
    osSyncPrintf("Player stops swimming\n");
    gArenaWork_0467 &= ~BH_HARV_STATUS_SWIMMING;
}

void AlienHarvesters_007(s16 *entity_ptr) {
    void *entity_raw = entity_ptr;
    const BhHarvEntity *entity = entity_raw;
    void *skel_raw = &gArenaWork_0463;
    BhHarvSkeletalState *skel = skel_raw;
    void *table_raw = &gGameData_0250;
    const BhHarvAnimDef *anim_table = table_raw;
    u32 flags = anim_table[skel->anim_id].flags;
    f32 slope_scale = 1.0f;

    if (flags & BH_HARV_ANIM_FLAG_RESET_Y) {
        AlienHarvesters_111(entity_ptr, 0.0f);
        flags = anim_table[gArenaWork_0466].flags;
    }

    if (flags & BH_HARV_ANIM_FLAG_ROOT_MOTION) {
        f32 dx_local;
        f32 dz_local;
        f32 yaw_rad;
        f32 sin_yaw;
        f32 cos_yaw;
        f32 step_x;
        f32 step_z;
        f32 slope_deg;
        f32 new_x;
        f32 new_z;

        AlienHarvesters_111(entity_ptr, 0.0f);
        dx_local = (skel->root_motion_x - skel->prev_root_x) / 4.0f;
        dz_local = (skel->root_motion_z - skel->prev_root_z) / 4.0f;
        yaw_rad = (f32)(((f64)(f32)entity->yaw * BH_HARV_PI) / BH_HARV_ANGLE_HALF_SCALE_D);
        sin_yaw = sinf(yaw_rad);
        cos_yaw = cosf(yaw_rad);
        step_x = (sin_yaw * dz_local) - (cos_yaw * dx_local);
        step_z = (sin_yaw * dx_local) + (cos_yaw * dz_local);

        slope_deg = (f32)(((f64)(f32)BhHarv_GetGroundSlope(entity->pos_x, entity->pos_z, entity->yaw) * BH_HARV_HALF_CIRCLE_DEG) / BH_HARV_ANGLE_HALF_SCALE_D);
        if (slope_deg < BH_HARV_SLOPE_DEG_10) {
            void *player_raw = BhHarv_AddrToPtr(gBhState_0019);
            const BhHarvEntity *player = player_raw;
            u16 player_flags = player->flags_20;

            if (!(player_flags & BH_HARV_ENTITY_FLAG_800) &&
                !(player_flags & BH_HARV_ENTITY_FLAG_004) &&
                !(gArenaWork_0467 & BH_HARV_STATUS_SWIMMING)) {
                if (slope_deg < BH_HARV_SLOPE_DEG_10) {
                    slope_scale = BH_HARV_SLOPE_SCALE_90;
                }
                if (slope_deg < BH_HARV_SLOPE_DEG_15) {
                    slope_scale = BH_HARV_SLOPE_SCALE_80;
                }
                if (slope_deg < BH_HARV_SLOPE_DEG_20) {
                    slope_scale = BH_HARV_SLOPE_SCALE_70;
                }
                if (slope_deg < BH_HARV_SLOPE_DEG_25) {
                    slope_scale = BH_HARV_SLOPE_SCALE_60;
                }
            }
        }

        step_x *= slope_scale;
        step_z *= slope_scale;

        {
            void *path_raw = &gArenaWork_0458;
            const BhHarvWaypointPath *path = path_raw;
            s16 wp_x = path->wp_x[path->step_index];

            if ((gBhState_0433 != 0) && (wp_x != BH_HARV_WAYPOINT_NONE)) {
                s16 wp_z = path->wp_z[path->step_index];
                s16 dx_wp = (s16)(wp_x - entity->pos_x);
                s16 dz_wp = (s16)(wp_z - entity->pos_z);
                s16 abs_dx_wp = (dx_wp >= 0) ? dx_wp : (s16)(-dx_wp);
                s16 abs_dz_wp = (dz_wp >= 0) ? dz_wp : (s16)(-dz_wp);
                f32 abs_step_x = (step_x >= 0.0f) ? step_x : -step_x;
                f32 abs_step_z = (step_z >= 0.0f) ? step_z : -step_z;

                new_x = ((f32)abs_dx_wp < abs_step_x) ? (f32)wp_x : (entity->pos_x_f + step_x);
                new_z = ((f32)abs_dz_wp < abs_step_z) ? (f32)wp_z : (entity->pos_z_f + step_z);
            } else {
                new_x = entity->pos_x_f + step_x;
                new_z = entity->pos_z_f + step_z;
            }
        }

        AlienHarvesters_112(entity_ptr, new_x);
        AlienHarvesters_114(entity_ptr, new_z);
    }

    skel->prev_root_x = skel->root_motion_x;
    skel->prev_root_z = skel->root_motion_z;
}

void AlienHarvesters_008(void *skel_ptr, s32 anim_id, s32 force_reset, f32 start_frame) {
    BhHarvSkeletalState *skel = skel_ptr;
    void *player_skel_raw = &gArenaWork_0463;
    BhHarvSkeletalState *player_skel = player_skel_raw;
    void *player_raw = BhHarv_AddrToPtr(gBhState_0019);
    BhHarvEntity *player = player_raw;
    void *table_raw = &gGameData_0250;
    const BhHarvAnimDef *anim_table = table_raw;
    s32 reset_flag = 0;
    s32 yaw_delta = 0;

    if (skel_ptr == &gArenaWork_0474) {
        osSyncPrintf("START ANIM %d\n", anim_id);
    }

    switch (skel->anim_id) {
    case BH_HARV_ANIM_STEP_17:
    case BH_HARV_ANIM_TURN_180:
    case BH_HARV_ANIM_ACTION_28:
    case BH_HARV_ANIM_ACTION_5B:
    case BH_HARV_ANIM_ACTION_5C:
        reset_flag = 1;
        break;
    case BH_HARV_ANIM_TURN_90_R:
        yaw_delta = BH_HARV_ANGLE_90_DEG;
        break;
    case BH_HARV_ANIM_TURN_90_L:
        yaw_delta = -BH_HARV_ANGLE_90_DEG;
        break;
    case BH_HARV_ANIM_TURN_135_L:
        yaw_delta = -BH_HARV_ANGLE_135_DEG;
        break;
    case BH_HARV_ANIM_TURN_45_L:
        yaw_delta = -BH_HARV_ANGLE_45_DEG;
        break;
    case BH_HARV_ANIM_TURN_135_R:
        yaw_delta = BH_HARV_ANGLE_135_DEG;
        break;
    case BH_HARV_ANIM_TURN_45_R:
        yaw_delta = BH_HARV_ANGLE_45_DEG;
        break;
    default:
        break;
    }

    if (yaw_delta != 0) {
        reset_flag = 1;
        player->yaw = (s16)(player->yaw + yaw_delta);
        player_skel->turn_lock_02 = 0;
    }
    if (force_reset != 0) {
        reset_flag = 1;
    }

    if ((skel->anim_id == BH_HARV_ANIM_STEP_16) || (skel->anim_id == BH_HARV_ANIM_STEP_17)) {
        reset_flag = 0;
        player_skel->step_flags_00 = 0;
        player_skel->turn_lock_02 = 0;
        player_skel->state_04 = 0;
    } else if (skel->anim_id == BH_HARV_ANIM_TURN_180) {
        player->yaw = (s16)(player->yaw + BH_HARV_ANGLE_HALF_TURN);
        player_skel->turn_lock_02 = 0;
    } else if (skel->anim_id == BH_HARV_ANIM_ALIGN_YAW) {
        player->yaw = (s16)anim_table[skel->anim_id].align_yaw;
        player_skel->turn_lock_02 = 0;
    }

    if (anim_id != BH_HARV_ANIM_NONE) {
        void *clip_a_raw = BhHarv_AddrToPtr(skel->clip_a_addr);
        const BhHarvAnimClip *clip_a = clip_a_raw;

        if ((anim_id != skel->anim_id) || (clip_a->asset_id == 0)) {
            const BhHarvAnimDef *desc = &anim_table[anim_id];
            s32 skel_addr = BhHarv_PtrToAddrS32(skel_ptr);

            skel->anim_id = anim_id;
            if (desc->flags & BH_HARV_ANIM_FLAG_BLENDED) {
                void *clip_b_raw = BhHarv_AddrToPtr(skel->clip_b_addr);

                (void)Render_Routine_076(
                    clip_a_raw,
                    clip_b_raw,
                    skel_addr,
                    BH_HARV_SKELETAL_PART_COUNT,
                    desc->clip_id,
                    anim_table[desc->blend_entry_id].clip_id,
                    start_frame,
                    reset_flag);
            } else {
                (void)Render_Routine_070(
                    clip_a_raw,
                    skel_addr,
                    BH_HARV_SKELETAL_PART_COUNT,
                    desc->clip_id,
                    reset_flag);
            }

            skel->prev_root_x = 0.0f;
            skel->prev_root_z = 0.0f;
            skel->root_motion_x = 0.0f;
            skel->root_motion_z = 0.0f;
        }
    }
}

/* Matches 3-arg signature in bh_prototypes.h; binary callers pass (skel_ptr, idle_anim, move_anim, speed). */
void AlienHarvesters_009(void *skel_ptr, s32 move_anim, f32 speed) {
    BhHarv_UpdateLocomotionAnim(skel_ptr, BH_HARV_ANIM_IDLE, move_anim, speed);
}

/* Matches void * signature in bh_prototypes.h; binary callers pass (skel_ptr, start_frame) via $a1. */
void AlienHarvesters_010(void *skel_ptr, void *frame_arg) {
    BhHarv_AdvanceClipChain(skel_ptr, BhHarv_PtrBitsToF32(frame_arg));
}

s16 AlienHarvesters_011(void *skel_ptr) {
    const BhHarvSkeletalState *skel = skel_ptr;

    return skel->root_frame_index;
}

f32 AlienHarvesters_012(void *skel_ptr) {
    const BhHarvSkeletalState *skel = skel_ptr;

    return skel->root_elapsed_time;
}
