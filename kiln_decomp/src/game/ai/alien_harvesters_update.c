/* Procedural leg placement, gait state transitions, slot lifecycle, and foot terrain clamping for multi-legged alien walkers. */
#include "game_api.h"
#include "ai/alien_harvesters_update.h"

STATIC_ASSERT(sizeof(AlienHarvestersUpdateBhWalkerLeg) == 0x24, "BhWalkerLeg must be 0x24 bytes");
STATIC_ASSERT(sizeof(AlienHarvestersUpdateBhWalker) == 0x170, "BhWalker must be 0x170 bytes");
STATIC_ASSERT(sizeof(BhWalkerConfig) == 0x16, "BhWalkerConfig must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhWalkerEraTable) == 0x108, "BhWalkerEraTable must be 0x108 bytes");
STATIC_ASSERT(sizeof(BhWalkerActorView) == 0x50, "BhWalkerActorView must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWalkerPartY) == 0x10, "BhWalkerPartY must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWalkerActorTypeStep) == 0x68, "BhWalkerActorTypeStep must be 0x68 bytes");

/* Returns the walker slot allocation table from gArenaWork_0514 without pointer casts. */
static s8 *BhHarvester_GetSlotTable(void) {
    void *raw = &gArenaWork_0514;

    return raw;
}

/* Returns the walker instance array from gArenaWork_0516 without pointer casts. */
static AlienHarvestersUpdateBhWalker *BhHarvester_GetWalkers(void) {
    void *raw = &gArenaWork_0516;

    return raw;
}

/* Returns the active walker configuration array from gArenaWork_0797 without pointer casts. */
static BhWalkerConfig *BhHarvester_GetConfigs(void) {
    void *raw = &gArenaWork_0797;

    return raw;
}

/* Returns the per-era walker configuration table array from gGameData_0367 without pointer casts. */
static const BhWalkerEraTable *BhHarvester_GetEraConfigTables(void) {
    void *raw = &gGameData_0367;

    return raw;
}

/* Returns the actor table from gBhState_0007 without pointer casts. */
static const BhWalkerActorView *BhHarvester_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part Y-offset table from gArenaWork_0225 without pointer casts. */
static const BhWalkerPartY *BhHarvester_GetPartYTable(void) {
    void *raw = &gArenaWork_0225;

    return raw;
}

/* Returns the actor archetype step-metric table from gArenaWork_0015 without pointer casts. */
static const BhWalkerActorTypeStep *BhHarvester_GetActorTypeSteps(void) {
    void *raw = &gArenaWork_0015;

    return raw;
}

/* Converts a 16-bit fixed-point angle to a normalized double sine. */
static f64 BhHarvester_SinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_WALKER_TRIG_SCALE;
}

/* Converts a 16-bit fixed-point angle to a normalized double cosine. */
static f64 BhHarvester_CosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_WALKER_TRIG_SCALE;
}

/* Logs debug diagnostics if a walker slot index is out of range or unallocated, then returns the walker pointer. */
static AlienHarvestersUpdateBhWalker *BhHarvester_ValidateWalker(u8 walker_id, const char *unalloc_msg) {
    const s8 *slot_table = BhHarvester_GetSlotTable();
    AlienHarvestersUpdateBhWalker *walkers = BhHarvester_GetWalkers();

    if (walker_id >= BH_WALKER_SLOTS_LIMIT_9) {
        osSyncPrintf("Error in walker index");
    }
    if (slot_table[walker_id] != BH_WALKER_SLOT_ALLOCATED) {
        osSyncPrintf(unalloc_msg);
    }
    return &walkers[walker_id];
}

/* Resets collapse counters and chooses initial vertical fall speed from the walker's configuration. */
static void BhHarvester_InitCollapseTimers(AlienHarvestersUpdateBhWalker *walker, const BhWalkerConfig *cfg) {
    walker->collapse_tick = 0;
    walker->body_y = 0;
    if (cfg->collapse_threshold >= BH_WALKER_HEAVY_THRESHOLD) {
        walker->fall_vel_y = BH_WALKER_FALL_VEL_FAST;
    } else {
        walker->fall_vel_y = BH_WALKER_FALL_VEL_SLOW;
    }
}

/* Transitions a walker into a collapse mode and triggers detachment on all active legs. */
static void BhHarvester_EnterCollapseMode(s8 walker_id, u8 mode) {
    AlienHarvestersUpdateBhWalker *walker = BhHarvester_ValidateWalker((u8)walker_id, "Attempt to move unallocated walker ID");
    const BhWalkerConfig *configs = BhHarvester_GetConfigs();
    const BhWalkerConfig *cfg = &configs[walker->config_id];
    u8 leg_count = cfg->leg_count;
    s32 leg_idx;

    walker->mode_flags = mode;
    for (leg_idx = 0; leg_idx < (s32)leg_count; leg_idx++) {
        AlienHarvestersUpdateBhWalkerLeg *leg = &walker->legs[leg_idx];

        if (leg->leg_state == BH_LEG_STATE_DETACHING) {
            leg->leg_state = BH_LEG_STATE_DETACHED;
        } else if (leg->leg_state == BH_LEG_STATE_ACTIVE) {
            leg->leg_state = BH_LEG_STATE_DETACHING;
        }
    }
    BhHarvester_InitCollapseTimers(walker, cfg);
}

void AlienHarvesters_049(void *walker_ptr) {
    AlienHarvestersUpdateBhWalker *walker = walker_ptr;
    const BhWalkerConfig *configs = BhHarvester_GetConfigs();
    const BhWalkerConfig *cfg = &configs[walker->config_id];
    s16 angle_step = cfg->leg_angle_step;
    s16 foot_radius = cfg->foot_radius;
    s16 hip_radius = cfg->hip_radius;
    u8 mode_flags = walker->mode_flags;
    u8 leg_count = cfg->leg_count;
    s16 leg_angle = cfg->base_leg_angle;
    s16 move_yaw = walker->move_yaw;
    s16 facing_yaw;
    s32 target_x;
    s32 target_z;
    s32 half_legs;
    s32 pair_idx;

    if ((mode_flags & BH_WALKER_FLAG_CUSTOM_FACING) != 0U) {
        facing_yaw = walker->facing_yaw;
    } else {
        facing_yaw = move_yaw;
    }
    if (mode_flags == BH_WALKER_MODE_IDLE_10) {
        facing_yaw = 0;
    }

    target_x = (s32)((BhHarvester_CosNorm((u16)move_yaw) * (f64)walker->stride_length) + (f64)walker->pos_start_x);
    target_z = (s32)((BhHarvester_SinNorm((u16)walker->move_yaw) * (f64)walker->stride_length) + (f64)walker->pos_start_z);
    walker->pos_target_x = target_x;
    walker->pos_target_z = target_z;

    half_legs = (s32)leg_count / 2;
    for (pair_idx = 0; pair_idx < half_legs; pair_idx++) {
        AlienHarvestersUpdateBhWalkerLeg *left_leg = &walker->legs[pair_idx];

        if (left_leg->leg_state == BH_LEG_STATE_ACTIVE) {
            f64 foot_rad_d = (f64)foot_radius;
            f64 hip_rad_d = (f64)hip_radius;
            f64 base_x_d = (f64)target_x;
            f64 base_z_d = (f64)target_z;
            u16 left_angle = (u16)((facing_yaw - leg_angle) - BH_WALKER_ANGLE_QUARTER);
            u16 right_angle = (u16)(facing_yaw + leg_angle + BH_WALKER_ANGLE_QUARTER);
            AlienHarvestersUpdateBhWalkerLeg *right_leg = &walker->legs[pair_idx + half_legs];

            left_leg->foot_target_x = (s16)(s32)((BhHarvester_CosNorm(left_angle) * foot_rad_d) + base_x_d);
            left_leg->foot_target_z = (s16)(s32)((BhHarvester_SinNorm(left_angle) * foot_rad_d) + base_z_d);
            left_leg->hip_target_x = (s16)(s32)((BhHarvester_CosNorm(left_angle) * hip_rad_d) + base_x_d);
            left_leg->hip_target_z = (s16)(s32)((BhHarvester_SinNorm(left_angle) * hip_rad_d) + base_z_d);

            right_leg->foot_target_x = (s16)(s32)((BhHarvester_CosNorm(right_angle) * foot_rad_d) + base_x_d);
            right_leg->foot_target_z = (s16)(s32)((BhHarvester_SinNorm(right_angle) * foot_rad_d) + base_z_d);
            right_leg->hip_target_x = (s16)(s32)((BhHarvester_CosNorm(right_angle) * hip_rad_d) + base_x_d);
            right_leg->hip_target_z = (s16)(s32)((BhHarvester_SinNorm(right_angle) * hip_rad_d) + base_z_d);

            leg_angle = (s16)(leg_angle + angle_step);
        }
    }
}

void AlienHarvesters_050(s8 walker_id, s16 pos_x, s16 pos_z) {
    AlienHarvestersUpdateBhWalker *walker = BhHarvester_ValidateWalker((u8)walker_id, "Attempt to force unallocated walker ID");

    if (walker->mode_flags != BH_WALKER_MODE_COLLAPSE_2) {
        const BhWalkerConfig *configs = BhHarvester_GetConfigs();
        u8 leg_count;
        s32 leg_idx;

        walker->pos_start_x = (s32)pos_x;
        walker->pos_start_z = (s32)pos_z;
        walker->pos_cur_z = (s32)pos_z;
        walker->pos_cur_x = (s32)pos_x;
        walker->pos_target_z = (s32)pos_z;
        walker->stride_length = 0;
        walker->pos_target_x = (s32)pos_x;
        AlienHarvesters_049(walker);

        leg_count = configs[walker->config_id].leg_count;
        for (leg_idx = 0; leg_idx < (s32)leg_count; leg_idx++) {
            AlienHarvestersUpdateBhWalkerLeg *leg = &walker->legs[leg_idx];

            if (leg->leg_state == BH_LEG_STATE_ACTIVE) {
                leg->hip_cur_x = leg->hip_target_x;
                leg->hip_start_x = leg->hip_target_x;
                leg->hip_cur_z = leg->hip_target_z;
                leg->hip_start_z = leg->hip_target_z;
                leg->foot_cur_x = leg->foot_target_x;
                leg->foot_start_x = leg->foot_target_x;
                leg->foot_cur_z = leg->foot_target_z;
                leg->foot_start_z = leg->foot_target_z;
            }
        }
        walker->step_tick = 0;
        AlienHarvesters_068(walker);
    }
}

void AlienHarvesters_051(u8 walker_id, s16 speed, s16 move_yaw, s16 facing_yaw, u8 flags) {
    AlienHarvestersUpdateBhWalker *walker = BhHarvester_ValidateWalker(walker_id, "Attempt to move unallocated walker ID");
    const BhWalkerConfig *configs = BhHarvester_GetConfigs();
    u8 mode = walker->mode_flags;
    s16 neg_speed = (s16)(-speed);

    if (mode != BH_WALKER_MODE_IDLE_10) {
        s16 abs_speed = (neg_speed < speed) ? speed : neg_speed;

        if (((abs_speed >= BH_WALKER_MOVE_SPEED_THRESHOLD) || (move_yaw != walker->move_yaw)) &&
            (mode != BH_WALKER_MODE_DETACH_4)) {
            mode = (u8)((flags & BH_WALKER_FLAG_CUSTOM_FACING) | BH_WALKER_MODE_WALK_1);
            walker->mode_flags = mode;
        }
        walker->stride_length = (s16)(((s32)configs[walker->config_id].half_cycle_ticks * (s32)speed) / BH_WALKER_SPEED_DIVISOR);
        walker->move_yaw = move_yaw;
        if ((mode & BH_WALKER_FLAG_CUSTOM_FACING) != 0U) {
            walker->facing_yaw = facing_yaw;
        }
        if (neg_speed == 0) {
            walker->pos_start_x = walker->pos_cur_x;
            walker->pos_start_z = walker->pos_cur_z;
        }
        AlienHarvesters_049(walker);
    }
}

void AlienHarvesters_052(s8 walker_id) {
    BhHarvester_EnterCollapseMode(walker_id, BH_WALKER_MODE_COLLAPSE_2);
}

void AlienHarvesters_053(s8 walker_id) {
    BhHarvester_EnterCollapseMode(walker_id, BH_WALKER_MODE_COLLAPSE_8);
}

void AlienHarvesters_054(s32 walker_id, s32 leg_mask_bits) {
    AlienHarvestersUpdateBhWalker *walker = BhHarvester_ValidateWalker((u8)walker_id, "Attempt to move unallocated walker ID");
    const BhWalkerConfig *configs = BhHarvester_GetConfigs();
    const BhWalkerConfig *cfg = &configs[walker->config_id];
    u8 leg_count = cfg->leg_count;
    u8 leg_mask = (u8)leg_mask_bits;
    s32 leg_idx;

    walker->mode_flags = BH_WALKER_MODE_DETACH_4;
    for (leg_idx = 0; leg_idx < (s32)leg_count; leg_idx++) {
        AlienHarvestersUpdateBhWalkerLeg *leg = &walker->legs[leg_idx];

        if (leg->leg_state == BH_LEG_STATE_DETACHING) {
            leg->leg_state = BH_LEG_STATE_DETACHED;
        }
        if ((leg_mask & (1U << leg_idx)) != 0U) {
            leg->leg_state = BH_LEG_STATE_DETACHING;
            leg->debris_fx_id = PlayerControl_081(leg->hip_start_x, leg->hip_cur_y, leg->hip_start_z, 0);
        }
    }
    BhHarvester_InitCollapseTimers(walker, cfg);
}

void AlienHarvesters_055(s8 walker_id) {
    AlienHarvestersUpdateBhWalker *walker = BhHarvester_ValidateWalker((u8)walker_id, "Attempt to move unallocated walker ID");
    const BhWalkerActorView *actors = BhHarvester_GetActors();
    const BhWalkerPartY *part_y_table = BhHarvester_GetPartYTable();
    const BhWalkerActorView *actor = &actors[walker->actor_idx];

    walker->mode_flags = BH_WALKER_MODE_IDLE_10;
    walker->pos_start_x = walker->pos_cur_x;
    walker->pos_start_z = walker->pos_cur_z;
    walker->body_y = (s16)(part_y_table[actor->root_part_idx].pos_y + actor->pos_y);
}

void AlienHarvesters_056(s32 walker_id) {
    AlienHarvestersUpdateBhWalker *walkers = BhHarvester_GetWalkers();

    walkers[(u8)walker_id].mode_flags = BH_WALKER_MODE_NONE;
}

void AlienHarvesters_057(u8 walker_id, s16 aux_param) {
    const s8 *slot_table = BhHarvester_GetSlotTable();
    AlienHarvestersUpdateBhWalker *walker = BhHarvester_ValidateWalker(walker_id, "Attempt to move unallocated walker ID");

    if ((walker_id < BH_WALKER_MAX_COUNT) && (slot_table[walker_id] == BH_WALKER_SLOT_ALLOCATED)) {
        walker->aux_param = aux_param;
    }
}

void AlienHarvesters_058(void) {
    s8 *slot_table = BhHarvester_GetSlotTable();
    BhWalkerConfig *dst_configs = BhHarvester_GetConfigs();
    const BhWalkerEraTable *era_tables = BhHarvester_GetEraConfigTables();
    const BhWalkerConfig *src_configs = era_tables[gBhState_0004 - 1].configs;
    s32 slot_idx;
    s32 cfg_idx;

    gArenaWork_0515 = 0;
    for (slot_idx = 0; slot_idx < BH_WALKER_MAX_COUNT; slot_idx++) {
        slot_table[slot_idx] = (s8)slot_idx;
    }
    for (cfg_idx = 0; cfg_idx < BH_WALKER_CONFIG_COUNT; cfg_idx++) {
        dst_configs[cfg_idx] = src_configs[cfg_idx];
    }
}

void AlienHarvesters_059(s8 walker_id) {
    s8 *slot_table = BhHarvester_GetSlotTable();

    osSyncPrintf("FREE WALKER %d: %d walkers allocated\n", (s32)walker_id, (s32)gArenaWork_0515);
    if ((walker_id >= BH_WALKER_MAX_COUNT) || (walker_id < BH_WALKER_ALL_SLOTS)) {
        osSyncPrintf("Error in walker index");
        return;
    }
    if ((walker_id != BH_WALKER_ALL_SLOTS) && (slot_table[walker_id] != BH_WALKER_SLOT_ALLOCATED)) {
        osSyncPrintf("Attempt to free unallocated walker ID %d\n", (s32)walker_id);
        return;
    }
    if (walker_id == BH_WALKER_ALL_SLOTS) {
        s8 slot_idx;

        for (slot_idx = 0; slot_idx < BH_WALKER_MAX_COUNT; slot_idx++) {
            slot_table[slot_idx] = slot_idx;
        }
        gArenaWork_0515 = 0;
        return;
    }
    slot_table[walker_id] = walker_id;
    gArenaWork_0515 -= 1;
}

s16 AlienHarvesters_060(void *walker_ptr, s16 ref_y, s16 pos_x, s16 pos_z) {
    const AlienHarvestersUpdateBhWalker *walker = walker_ptr;
    const BhWalkerActorView *actors = BhHarvester_GetActors();
    const BhWalkerActorTypeStep *actor_steps = BhHarvester_GetActorTypeSteps();
    s16 ground_y;
    s16 step_metric;
    f32 scale;
    s16 result_y;
    f32 ref_y_f;
    f32 max_delta_f;
    f32 ground_y_f;
    f32 min_y_f;

    WeaponsAnd_001(pos_x, pos_z, &ground_y);
    step_metric = actor_steps[actors[walker->actor_idx].type_id].step_metric;
    if (step_metric < BH_WALKER_STEP_METRIC_THRESH) {
        scale = BH_WALKER_STEP_SCALE_SMALL;
    } else {
        scale = BH_WALKER_STEP_SCALE_LARGE;
    }

    result_y = ground_y;
    ref_y_f = (f32)ref_y;
    max_delta_f = (f32)step_metric * scale;
    ground_y_f = (f32)result_y;
    min_y_f = ref_y_f - max_delta_f;
    if (ground_y_f < min_y_f) {
        result_y = (s16)(s32)min_y_f;
    } else if (min_y_f < ground_y_f) {
        result_y = (s16)(s32)(ref_y_f + max_delta_f);
    }

    if (ref_y < result_y) {
        result_y = (s16)(PlayerControl_012(pos_x, pos_z) >> 8);
    }
    return result_y;
}
