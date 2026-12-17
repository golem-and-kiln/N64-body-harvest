/* Articulated multi-legged alien walker allocation, step/IK solver, lifecycle dispatch, and limb geometry rendering. */
#include "game_api.h"
#include "ai/alien_harvesters_dispatch.h"

STATIC_ASSERT(sizeof(BhWalkerGfxCmd) == 8, "BhWalkerGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWalkerVtx) == 0x10, "BhWalkerVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWalkerEraPalette) == 9, "BhWalkerEraPalette must be 9 bytes");
STATIC_ASSERT(sizeof(BhWalkerActor) == 0x50, "BhWalkerActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWalkerSector) == 0x10, "BhWalkerSector must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWalkerSectorTail) == 0x10, "BhWalkerSectorTail must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWalkerSpeciesInfo) == 0x68, "BhWalkerSpeciesInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWalkerSpec) == 0x16, "BhWalkerSpec must be 0x16 bytes");
STATIC_ASSERT(sizeof(BhWalkerLeg) == 0x24, "BhWalkerLeg must be 0x24 bytes");
STATIC_ASSERT(sizeof(BhWalker) == 0x170, "BhWalker must be 0x170 bytes");
STATIC_ASSERT(offsetof(BhWalker, actor_idx) == 0x144, "BhWalker.actor_idx must be at 0x144");
STATIC_ASSERT(offsetof(BhWalker, detach_timer) == 0x168, "BhWalker.detach_timer must be at 0x168");

static void *Walker_ResolveAddr(u32 addr) {
    BhWalkerAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 Walker_EncodePtr(void *ptr) {
    BhWalkerAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

static void Walker_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Walker_ResolveAddr(gBhState_0023);
    BhWalkerGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWalkerGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

static void Walker_EmitVtx(s16 x, s16 y, s16 z, s16 s, s16 t, u8 r, u8 g, u8 b) {
    void *vtx_raw = Walker_ResolveAddr(gBhState_0040);
    BhWalkerVtx *vtx = vtx_raw;

    gBhState_0040 += (u32)sizeof(BhWalkerVtx);
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0;
    vtx->s = s;
    vtx->t = t;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = BH_WALKER_VTX_ALPHA_OPAQUE;
}

static s16 Walker_ClampChannel(s16 value, s16 delta) {
    s16 adjusted = (s16)(value - delta);

    return (adjusted < 0) ? 0 : adjusted;
}

static void Walker_InitLegPairMember(BhWalker *walker, BhWalkerLeg *leg, const BhWalkerSpec *spec,
                                      const BhWalkerActor *actor, const BhWalkerSector *sectors,
                                      s16 start_x, s16 start_z, u16 angle) {
    f64 cos_val = (f64)(f32)coss(angle) / BH_WALKER_FIXED16_SCALE;
    f64 sin_val = (f64)(f32)sins(angle) / BH_WALKER_FIXED16_SCALE;

    leg->leg_state = BH_LEG_STATE_ACTIVE;
    leg->hip_prev_x = (s16)(s32)((cos_val * (f64)spec->hip_radius) + (f64)start_x);
    leg->hip_prev_z = (s16)(s32)((sin_val * (f64)spec->hip_radius) + (f64)start_z);
    leg->hip_y = (s16)(sectors[actor->sector_idx].base_y + actor->pos_y);
    leg->foot_prev_x = (s16)(s32)((cos_val * (f64)spec->foot_radius) + (f64)start_x);
    leg->foot_prev_z = (s16)(s32)((sin_val * (f64)spec->foot_radius) + (f64)start_z);
    leg->foot_cur_y = AlienHarvesters_060(walker, leg->hip_y, leg->foot_prev_x, leg->foot_prev_z);
    leg->foot_cur_x = leg->foot_prev_x;
    leg->foot_cur_z = leg->foot_prev_z;
}

s8 AlienHarvesters_061(s32 actor_id, u8 walker_kind) {
    void *actors_raw = &gBhState_0007;
    BhWalkerActor *actors = actors_raw;
    void *sectors_raw = &gArenaWork_0002;
    BhWalkerSector *sectors = sectors_raw;
    void *slots_raw = &gArenaWork_0514;
    s8 *walker_slots = slots_raw;
    void *walkers_raw = &gArenaWork_0516;
    BhWalker *walkers = walkers_raw;
    void *specs_raw = &gArenaWork_0797;
    BhWalkerSpec *specs = specs_raw;
    u8 actor_idx = (u8)(actor_id & 0xFF);
    BhWalkerActor *actor = &actors[actor_idx];
    s16 start_x = actor->pos_x;
    s16 start_z = actor->pos_z;
    s16 start_yaw = actor->yaw;
    s32 slot_idx;
    BhWalker *walker;
    BhWalkerSpec *spec;
    s16 angle_offset;
    s16 angle_step;
    s32 pair_count;
    s32 pair_idx;

    if ((s32)gArenaWork_0515 >= BH_WALKER_MAX_COUNT) {
        osSyncPrintf("CANNOT ALLOCATE NEW WALKER!!!\n");
        return -1;
    }

    for (slot_idx = 0; slot_idx < BH_WALKER_MAX_COUNT; slot_idx++) {
        if (walker_slots[slot_idx] != BH_WALKER_SLOT_OCCUPIED) {
            walker_slots[slot_idx] = BH_WALKER_SLOT_OCCUPIED;
            break;
        }
    }

    gArenaWork_0515 = (u8)(gArenaWork_0515 + 1);
    osSyncPrintf("ALLOCATE WALKER %d: %d walkers allocated\n", slot_idx, (s32)gArenaWork_0515);

    walker = &walkers[slot_idx];
    spec = &specs[walker_kind];
    walker->prev_x = start_x;
    walker->prev_z = start_z;
    walker->cur_x = start_x;
    walker->cur_z = start_z;
    walker->yaw = start_yaw;
    walker->target_yaw = start_yaw;
    walker->turn_rate = 0;
    walker->state_flags = BH_WALKER_STATE_IDLE;
    walker->walk_speed = 0;
    walker->actor_idx = actor_idx;
    angle_offset = spec->leg_start_angle;
    walker->target_x = start_x;
    walker->target_z = start_z;
    walker->step_phase = 0;
    walker->kind = walker_kind;
    angle_step = spec->leg_angle_step;
    pair_count = (s32)spec->leg_count / 2;

    for (pair_idx = 0; pair_idx < pair_count; pair_idx++) {
        u16 left_angle = (u16)((walker->yaw - angle_offset) - BH_WALKER_QUARTER_TURN);
        u16 right_angle = (u16)(walker->yaw + angle_offset + BH_WALKER_QUARTER_TURN);

        Walker_InitLegPairMember(walker, &walker->legs[pair_idx], spec, actor, sectors,
                                 start_x, start_z, left_angle);
        Walker_InitLegPairMember(walker, &walker->legs[pair_idx + pair_count], spec, actor, sectors,
                                 start_x, start_z, right_angle);
        angle_offset = (s16)(angle_offset + angle_step);
    }

    AlienHarvesters_049(walker);
    AlienHarvesters_068(walker);
    return (s8)slot_idx;
}

s16 AlienHarvesters_062(u8 step, s16 start_y, s16 end_y, s16 peak_y, u8 duration) {
    f64 progress = (f64)((f32)step / (f32)duration);

    if (progress < BH_WALKER_ARC_HALF) {
        return (s16)(s32)((f32)start_y + ((f32)(s16)(peak_y - start_y) * (f32)(progress / BH_WALKER_ARC_HALF)));
    }
    return (s16)(s32)((f32)end_y +
                      ((f32)(s16)(peak_y - end_y) *
                       (f32)(1.0 - ((f64)(f32)(progress - BH_WALKER_ARC_HALF) / BH_WALKER_ARC_HALF))));
}

s16 AlienHarvesters_063(s32 step, s16 start_y, s16 end_y, s16 peak_y, s16 radius, u8 half_steps) {
    s32 step_idx = step & 0xFF;
    f32 y_out;

    if ((s32)half_steps >= step_idx) {
        f32 dx = (f32)((s32)(radius * ((s32)half_steps - step_idx)) / (s32)half_steps);

        y_out = (f32)start_y + (((f32)(peak_y - start_y) * sqrtf((f32)(radius * radius) - (dx * dx))) / (f32)radius);
    } else {
        f32 dx = (f32)((s32)(radius * ((step_idx - (s32)half_steps) + 1)) / (s32)half_steps);

        y_out = (f32)end_y + (((f32)(peak_y - end_y) * sqrtf((f32)(radius * radius) - (dx * dx))) / (f32)radius);
    }
    return (s16)(s32)y_out;
}

s32 AlienHarvesters_064(s16 start_val, s16 end_val, s16 step, s16 total_steps) {
    return (s32)(((end_val - start_val) * step) + (start_val * total_steps)) / total_steps;
}

void AlienHarvesters_065(void *walker_ptr, s16 hip_x, s16 hip_y, s16 foot_x, s16 foot_y,
                         s16 *out_knee_x, s16 *out_knee_y) {
    void *specs_raw = &gArenaWork_0797;
    BhWalkerSpec *specs = specs_raw;
    BhWalker *walker = walker_ptr;
    BhWalkerSpec *spec = &specs[walker->kind];
    s16 upper_len = spec->upper_leg_len;
    s16 lower_len = spec->lower_leg_len;
    s32 dx = foot_x - hip_x;
    s32 dy = foot_y - hip_y;
    f32 dist_sq = (f32)((dx * dx) + (dy * dy));
    f32 dist = (dist_sq <= 0.0f) ? 0.0f : sqrtf(dist_sq);
    f32 upper_len_f = (f32)upper_len;
    f32 cos_alpha = -(((f32)(lower_len * lower_len) - (dist * dist)) - (f32)(upper_len * upper_len)) /
                    (2.0f * dist * upper_len_f);
    f32 alpha_deg;
    s16 base_angle_deg;
    f32 knee_rad;

    if ((f64)cos_alpha > (f64)BH_WALKER_IK_COS_CLAMP) {
        cos_alpha = BH_WALKER_IK_COS_CLAMP;
    }

    alpha_deg = (f32)(((f64)(f32)(s16)(BH_WALKER_QUARTER_TURN - Core_Routine_033(cos_alpha)) *
                       BH_WALKER_HALF_CIRCLE_DEG) /
                      BH_WALKER_FIXED16_SCALE);
    base_angle_deg = (s16)(((f64)(f32)Core_Routine_035((f32)dx, (f32)dy) * BH_WALKER_HALF_CIRCLE_DEG) /
                           BH_WALKER_FIXED16_SCALE);
    knee_rad = (f32)(((f64)((f32)base_angle_deg + alpha_deg) * BH_WALKER_PI_APPROX) / BH_WALKER_HALF_CIRCLE_DEG);

    *out_knee_x = (s16)(s32)((sinf(knee_rad) * upper_len_f) + (f32)hip_x);
    *out_knee_y = (s16)(s32)((cosf(knee_rad) * upper_len_f) + (f32)hip_y);
}

s32 AlienHarvesters_066(u8 step, u8 total_steps) {
    s32 step_i = (s32)step;
    u32 total_u = (u32)total_steps;
    s32 angle;
    f32 cos_val;
    f32 ease_num;
    f32 ease;
    f32 scaled;
    s32 result;

    osSyncPrintf("-----------------------------\n");
    osSyncPrintf("\t%d,%d\n", step_i, (s32)total_u);

    angle = (s32)(((u32)step << 15) / total_u) & (s32)BH_WALKER_U16_MASK;
    osSyncPrintf("\t%d\n", angle);

    cos_val = (f32)((f64)(f32)coss((u16)angle) / BH_WALKER_FIXED16_SCALE);
    osSyncPrintf("\t%f\n", (f64)cos_val);

    if (step_i < ((s32)total_u / 2)) {
        ease_num = (f32)(1.0 - (f64)cos_val);
    } else {
        f32 abs_cos = (cos_val >= 0.0f) ? cos_val : -cos_val;

        ease_num = (f32)((f64)abs_cos + 1.0);
    }

    ease = ease_num / 2.0f;
    osSyncPrintf("\t%f\n", (f64)ease);

    scaled = (f32)total_steps * ease;
    result = (scaled < 0.0f) ? 0xFF : (s32)((u32)scaled & 0xFFU);
    osSyncPrintf("\t%d\n", result);
    return result;
}

void AlienHarvesters_067(void *walker_ptr, u8 step, s32 leg_idx) {
    void *cycles_raw = &gArenaWork_0801;
    BhWalkerSpecCycleView *spec_cycles = cycles_raw;
    void *lifts_raw = &gArenaWork_0802;
    BhWalkerSpecLiftView *spec_lifts = lifts_raw;
    void *specs_raw = &gArenaWork_0797;
    BhWalkerSpec *specs = specs_raw;
    BhWalker *walker = walker_ptr;
    BhWalkerLeg *leg = &walker->legs[leg_idx & 0xFF];
    u8 half_cycle = spec_cycles[walker->kind].half_cycle_frames;
    s16 ground_prev_y;
    s16 ground_next_y;
    s16 prev_foot_y;
    s16 peak_y;
    BhWalkerSpec *spec;

    if (leg->leg_state != BH_LEG_STATE_ACTIVE) {
        return;
    }

    if (walker->state_flags == BH_WALKER_STATE_DISINTEGRATE) {
        leg->foot_cur_x = (s16)((Core_Routine_037() % BH_WALKER_RANDOM_JITTER_MOD) + leg->foot_prev_x);
        leg->foot_cur_z = (s16)((Core_Routine_037() % BH_WALKER_RANDOM_JITTER_MOD) + leg->foot_prev_z);
        return;
    }

    leg->foot_cur_x = (s16)AlienHarvesters_064(leg->foot_prev_x, leg->foot_next_x, (s16)step, (s16)half_cycle);
    leg->foot_cur_z = (s16)AlienHarvesters_064(leg->foot_prev_z, leg->foot_next_z, (s16)step, (s16)half_cycle);

    ground_prev_y = AlienHarvesters_060(walker, leg->hip_y, leg->foot_prev_x, leg->foot_prev_z);
    ground_next_y = AlienHarvesters_060(walker, leg->hip_y, leg->foot_next_x, leg->foot_next_z);
    prev_foot_y = leg->foot_cur_y;
    peak_y = (s16)(spec_lifts[walker->kind].step_lift_height + ground_prev_y);
    leg->foot_cur_y = AlienHarvesters_062(step, ground_prev_y, ground_next_y, peak_y, half_cycle);

    spec = &specs[walker->kind];
    if ((spec->footstep_sfx_mode == BH_WALKER_SFX_ALL) ||
        ((spec->footstep_sfx_mode == BH_WALKER_SFX_LARGE) && (spec->limb_scale >= BH_WALKER_SIZE_SFX_THRESHOLD))) {
        if ((leg->foot_cur_y == ground_next_y) && (leg->foot_cur_y < prev_foot_y)) {
            WaveAnd_062(walker->actor_idx, BH_WALKER_EXPLOSION_SFX_ID);
        }
    }
}

void AlienHarvesters_068(void *walker_ptr) {
    void *specs_raw = &gArenaWork_0797;
    BhWalkerSpec *specs = specs_raw;
    void *actors_raw = &gBhState_0007;
    BhWalkerActor *actors = actors_raw;
    void *sectors_raw = &gArenaWork_0225;
    BhWalkerSectorTail *sectors_tail = sectors_raw;
    BhWalker *walker = walker_ptr;
    u8 actor_idx = walker->actor_idx;
    s16 body_x = (s16)walker->cur_x;
    s16 body_z = (s16)walker->cur_z;
    BhWalkerSpec *spec = &specs[walker->kind];
    s32 leg_count = (s32)spec->leg_count;
    u8 half_cycle = spec->half_cycle_frames;
    s32 leg_idx;

    for (leg_idx = 0; leg_idx < leg_count; leg_idx++) {
        BhWalkerLeg *leg = &walker->legs[leg_idx];

        if (leg->leg_state == BH_LEG_STATE_ACTIVE) {
            s16 total_cycle = (s16)((s32)half_cycle * 2);
            s16 hip_x = (s16)AlienHarvesters_064(leg->hip_prev_x, leg->hip_next_x, walker->step_phase, total_cycle);
            s16 hip_z = (s16)AlienHarvesters_064(leg->hip_prev_z, leg->hip_next_z, walker->step_phase, total_cycle);
            s16 hip_y;
            s16 foot_x;
            s16 foot_z;
            s16 foot_y;
            s32 foot_dx;
            s32 foot_dz;
            s32 hip_dx;
            s32 hip_dz;
            s16 leg_yaw_deg;
            s16 hip_radial;
            s16 foot_radial;
            s16 knee_radial;
            s16 knee_y;
            f32 leg_yaw_rad;
            s16 knee_dx;
            s16 knee_dz;

            leg->hip_cur_x = hip_x;
            leg->hip_cur_z = hip_z;
            if (walker->state_flags == BH_WALKER_STATE_DISINTEGRATE) {
                leg->hip_y = walker->body_y;
            } else {
                BhWalkerActor *actor = &actors[actor_idx];

                leg->hip_y = (s16)(sectors_tail[actor->sector_idx].base_y + actor->pos_y);
            }
            hip_y = leg->hip_y;

            if (((s32)half_cycle >= walker->step_phase) && !(leg_idx & 1)) {
                AlienHarvesters_067(walker, (u8)(walker->step_phase & 0xFF), leg_idx);
            }
            if ((walker->step_phase >= (s32)half_cycle) && ((leg_idx % 2) == 1)) {
                AlienHarvesters_067(walker, (u8)((walker->step_phase - half_cycle) & 0xFF), leg_idx);
            }

            foot_x = leg->foot_cur_x;
            foot_z = leg->foot_cur_z;
            foot_y = leg->foot_cur_y;
            foot_dx = foot_x - body_x;
            foot_dz = foot_z - body_z;
            leg_yaw_deg = (s16)(((f64)(f32)Core_Routine_035((f32)(foot_x - hip_x), (f32)(foot_z - hip_z)) *
                                 BH_WALKER_HALF_CIRCLE_DEG) /
                                BH_WALKER_FIXED16_SCALE);
            hip_dx = hip_x - body_x;
            hip_dz = hip_z - body_z;
            hip_radial = (s16)(s32)sqrtf((f32)((hip_dx * hip_dx) + (hip_dz * hip_dz)));
            foot_radial = (s16)(s32)sqrtf((f32)((foot_dx * foot_dx) + (foot_dz * foot_dz)));

            AlienHarvesters_065(walker, hip_radial, hip_y, foot_radial, foot_y, &knee_radial, &knee_y);

            leg_yaw_rad = (f32)(((f64)leg_yaw_deg * BH_WALKER_PI) / BH_WALKER_HALF_CIRCLE_DEG);
            knee_dz = (s16)(s32)(cosf(leg_yaw_rad) * (f32)knee_radial);
            knee_dx = (s16)(s32)(sinf(leg_yaw_rad) * (f32)knee_radial);
            leg->knee_x = (s16)(body_x + knee_dx);
            leg->knee_y = knee_y;
            leg->knee_z = (s16)(body_z + knee_dz);
        }
    }
}

static s32 Walker_IsDetachingOrFalling(u8 state_flags) {
    return (state_flags == BH_WALKER_STATE_FALL_FAST) ||
           (state_flags == BH_WALKER_STATE_DETACH_LEGS) ||
           (state_flags == BH_WALKER_STATE_FALL_SLOW);
}

static void Walker_HandleOrphanedActor(BhWalker *walker, s32 slot_idx, BhWalkerActor *actor,
                                       const BhWalkerSpeciesInfo *species) {
    if (actor->species_id != 0) {
        if (actor->flags & BH_WALKER_ACTOR_DESTRUCT_MASK) {
            WorldGrid_026(walker->actor_idx);
            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                                 species[actor->species_id].explosion_type, 0);
            AlienHarvesters_052((s8)slot_idx);
        } else {
            WorldGrid_018(walker->actor_idx);
            AlienHarvesters_059((s8)slot_idx);
        }
    }
    osSyncPrintf("AARRGGH!! Alien buggered off leaving it's legs behind!\n");
}

static void Walker_UpdateDetachingBody(BhWalker *walker, s32 slot_idx, const BhWalkerSpec *spec,
                                       s32 *all_legs_detached) {
    s16 fall_vel = walker->fall_vel;
    s32 drag = fall_vel >> BH_WALKER_FALL_DRAG_SHIFT;
    s32 leg_idx;

    walker->detach_timer = (u8)(walker->detach_timer + 1);
    if (drag < 0) {
        drag = -drag;
    }
    walker->fall_vel = (s16)((fall_vel - drag) - BH_WALKER_FALL_GRAVITY_STEP);

    switch (walker->state_flags) {
    case BH_WALKER_STATE_FALL_FAST:
        if (walker->detach_timer == BH_WALKER_FALL_FAST_END_FRAMES) {
            AlienHarvesters_059((s8)slot_idx);
        }
        break;
    case BH_WALKER_STATE_FALL_SLOW:
        if (walker->fall_vel < 0) {
            walker->fall_vel = (s16)(walker->fall_vel / 2);
        }
        if (walker->detach_timer == BH_WALKER_FALL_SLOW_END_FRAMES) {
            AlienHarvesters_059((s8)slot_idx);
        }
        break;
    case BH_WALKER_STATE_DETACH_LEGS:
        for (leg_idx = 0; leg_idx < (s32)spec->leg_count; leg_idx++) {
            if (walker->legs[leg_idx].leg_state != BH_LEG_STATE_DETACHED) {
                *all_legs_detached = 0;
            }
        }
        if (*all_legs_detached != 0) {
            AlienHarvesters_059((s8)slot_idx);
        }
        break;
    default:
        break;
    }

    walker->body_y = (s16)(walker->body_y + walker->fall_vel);
}

void AlienHarvesters_069(void) {
    void *slots_raw = &gArenaWork_0514;
    s8 *walker_slots = slots_raw;
    void *walkers_raw = &gArenaWork_0516;
    BhWalker *walkers = walkers_raw;
    void *actors_raw = &gBhState_0007;
    BhWalkerActor *actors = actors_raw;
    void *sectors_raw = &gArenaWork_0225;
    BhWalkerSectorTail *sectors_tail = sectors_raw;
    void *species_raw = &gArenaWork_0011;
    BhWalkerSpeciesInfo *species = species_raw;
    void *specs_raw = &gArenaWork_0797;
    BhWalkerSpec *specs = specs_raw;
    s32 all_legs_detached = 1;
    s32 slot_idx;

    for (slot_idx = 0; slot_idx < BH_WALKER_MAX_COUNT; slot_idx++) {
        BhWalker *walker;
        BhWalkerActor *actor;
        BhWalkerSpec *spec;
        u8 subzone;
        s32 leg_idx;
        s16 total_cycle;

        if (walker_slots[slot_idx] != BH_WALKER_SLOT_OCCUPIED) {
            continue;
        }

        walker = &walkers[slot_idx];
        if ((((u32)slot_idx + gBhState_0017) & BH_WALKER_ORPHAN_TICK_MASK) == 0) {
            u8 state_flags = walker->state_flags;

            if (!Walker_IsDetachingOrFalling(state_flags) && (state_flags != BH_WALKER_STATE_DISINTEGRATE)) {
                actor = &actors[walker->actor_idx];
                if ((actor->species_id == 0) ||
                    !(actor->flags & BH_WALKER_ACTOR_HAS_WALKER) ||
                    ((u32)slot_idx != (actor->flags & BH_WALKER_ACTOR_SLOT_MASK))) {
                    Walker_HandleOrphanedActor(walker, slot_idx, actor, species);
                    continue;
                }
            }
        }

        actor = &actors[walker->actor_idx];
        subzone = actor->subzone_id;
        if ((subzone != BH_WALKER_SUBZONE_NONE) && (gBhState_0051 != (s32)subzone)) {
            walker->state_flags = BH_WALKER_STATE_IDLE;
        }

        spec = &specs[walker->kind];
        if ((walker->state_flags == BH_WALKER_STATE_IDLE) || (walker->state_flags == BH_WALKER_STATE_DETACH_LEGS)) {
            for (leg_idx = 0; leg_idx < (s32)spec->leg_count; leg_idx++) {
                BhWalkerLeg *leg = &walker->legs[leg_idx];

                if (leg->leg_state == BH_LEG_STATE_ACTIVE) {
                    leg->hip_y = (s16)(sectors_tail[actor->sector_idx].base_y + actor->pos_y);
                }
            }
            if (walker->state_flags == BH_WALKER_STATE_IDLE) {
                continue;
            }
        }

        if (Walker_IsDetachingOrFalling(walker->state_flags)) {
            Walker_UpdateDetachingBody(walker, slot_idx, spec, &all_legs_detached);
            continue;
        }

        if (walker->step_phase == 0) {
            walker->prev_x = walker->target_x;
            walker->cur_x = walker->target_x;
            walker->prev_z = walker->target_z;
            walker->cur_z = walker->target_z;

            for (leg_idx = 0; leg_idx < (s32)spec->leg_count; leg_idx++) {
                BhWalkerLeg *leg = &walker->legs[leg_idx];

                if (leg->leg_state == BH_LEG_STATE_ACTIVE) {
                    leg->hip_prev_x = leg->hip_next_x;
                    leg->hip_prev_z = leg->hip_next_z;
                }
            }

            AlienHarvesters_049(walker);
            if (walker->yaw == walker->target_yaw) {
                s16 abs_turn = (walker->turn_rate < 0) ? (s16)(-walker->turn_rate) : walker->turn_rate;

                if ((abs_turn < BH_WALKER_TURN_STOP_THRESHOLD) &&
                    (walker->state_flags != BH_WALKER_STATE_DISINTEGRATE)) {
                    walker->state_flags = BH_WALKER_STATE_IDLE;
                }
            }
        }

        total_cycle = (s16)((s32)spec->half_cycle_frames * 2);
        if ((total_cycle == walker->step_phase) || ((s16)spec->half_cycle_frames == walker->step_phase)) {
            for (leg_idx = 0; leg_idx < (s32)spec->leg_count; leg_idx++) {
                BhWalkerLeg *leg = &walker->legs[leg_idx];

                if (leg->leg_state == BH_LEG_STATE_ACTIVE) {
                    if ((total_cycle == walker->step_phase) && ((leg_idx % 2) == 1)) {
                        leg->foot_prev_x = leg->foot_next_x;
                        leg->foot_prev_z = leg->foot_next_z;
                    }
                    if (((s16)spec->half_cycle_frames == walker->step_phase) && !(leg_idx & 1)) {
                        leg->foot_prev_x = leg->foot_next_x;
                        leg->foot_prev_z = leg->foot_next_z;
                    }
                }
            }
        }

        walker->cur_x = AlienHarvesters_064((s16)walker->prev_x, (s16)walker->target_x,
                                            walker->step_phase, total_cycle);
        walker->cur_z = AlienHarvesters_064((s16)walker->prev_z, (s16)walker->target_z,
                                            walker->step_phase, total_cycle);
        AlienHarvesters_068(walker);
        walker->step_phase = (s16)((s32)(walker->step_phase + 1) % (s32)(total_cycle + 1));
        if (!(walker->state_flags & BH_WALKER_STATE_LOCK_YAW)) {
            walker->target_yaw = walker->yaw;
        }
    }
}

void AlienHarvesters_070(f32 *vec_in, f32 *vec_out) {
    f32 x = vec_in[0];
    f32 y = vec_in[1];
    f32 z = vec_in[2];
    f32 len_sq = (z * z) + ((x * x) + (y * y));

    if (len_sq == 0.0f) {
        vec_out[0] = x;
        vec_out[1] = y;
        vec_out[2] = z;
    } else {
        f32 len = sqrtf(len_sq);

        vec_out[0] = vec_in[0] / len;
        vec_out[1] = vec_in[1] / len;
        vec_out[2] = vec_in[2] / len;
    }
}

void AlienHarvesters_071(s32 *hip_pos, s32 *knee_pos, s32 *foot_pos, u8 walker_kind) {
    void *scales_raw = &gArenaWork_0799;
    BhWalkerSpecScaleView *spec_scales = scales_raw;
    void *palettes_raw = &gGameData_0263;
    BhWalkerEraPalette *palettes = palettes_raw;
    f32 limb_scale = (f32)spec_scales[walker_kind].limb_scale;
    s16 leg_yaw;
    f32 perp_sin;
    f32 perp_cos;
    f32 yaw_sin;
    f32 yaw_cos;
    BhWalkerEraPalette *pal;
    u8 base_r;
    u8 base_g;
    u8 base_b;
    u8 dark_r;
    u8 dark_g;
    u8 dark_b;
    u8 mid_r;
    u8 mid_g;
    u8 mid_b;
    u8 tip_r;
    u8 tip_g;
    u8 tip_b;
    f32 third_scale;
    s32 perp_x_third;
    s32 perp_z_third;
    s32 yaw_x_third;
    s32 yaw_z_third;
    f32 two_thirds_scale;
    f32 half_two_thirds;
    s32 perp_x_full;
    s32 perp_z_full;
    s32 yaw_x_two_thirds;
    s32 yaw_z_two_thirds;
    f32 half_scale;
    s32 perp_x_half;
    s32 perp_z_half;
    void *vtx_start;

    if (gGameData_0262 != 0) {
        limb_scale *= 2.0f;
    }

    leg_yaw = Core_Routine_035((f32)(hip_pos[2] - foot_pos[2]), (f32)(hip_pos[0] - foot_pos[0]));
    perp_sin = (f32)((f64)(f32)sins((u16)(leg_yaw + BH_WALKER_QUARTER_TURN)) / BH_WALKER_FIXED16_SCALE);
    perp_cos = (f32)((f64)(f32)coss((u16)(leg_yaw + BH_WALKER_QUARTER_TURN)) / BH_WALKER_FIXED16_SCALE);
    yaw_sin = (f32)((f64)(f32)sins((u16)leg_yaw) / BH_WALKER_FIXED16_SCALE);
    yaw_cos = (f32)((f64)(f32)coss((u16)leg_yaw) / BH_WALKER_FIXED16_SCALE);

    pal = &palettes[gBhState_0004 + BH_WALKER_PAL_ROW_UPPER_LEG];
    base_r = pal->base.r;
    base_g = pal->base.g;
    base_b = pal->base.b;
    dark_r = (u8)Walker_ClampChannel((s16)base_r, BH_WALKER_UPPER_SHADE_SUB);
    dark_g = (u8)Walker_ClampChannel((s16)base_g, BH_WALKER_UPPER_SHADE_SUB);
    dark_b = (u8)Walker_ClampChannel((s16)base_b, BH_WALKER_UPPER_SHADE_SUB);
    mid_r = pal->mid.r;
    mid_g = pal->mid.g;
    mid_b = pal->mid.b;
    tip_r = pal->tip.r;
    tip_g = pal->tip.g;
    tip_b = pal->tip.b;

    vtx_start = Walker_ResolveAddr(gBhState_0040);

    third_scale = limb_scale / 3.0f;
    perp_x_third = (s32)(third_scale * perp_sin);
    perp_z_third = (s32)(third_scale * perp_cos);
    yaw_x_third = (s32)(third_scale * yaw_sin);
    yaw_z_third = (s32)(third_scale * yaw_cos);

    Walker_EmitVtx((s16)hip_pos[0], (s16)hip_pos[1], (s16)hip_pos[2],
                   BH_WALKER_TC_S_UPPER_CAP, 0, 0, 0, 0);
    Walker_EmitVtx((s16)((hip_pos[0] + perp_x_third) - yaw_x_third), (s16)hip_pos[1],
                   (s16)((hip_pos[2] + perp_z_third) - yaw_z_third),
                   BH_WALKER_TC_S_UPPER_CAP, BH_WALKER_TC_T_UPPER_BAND, 0, 0, 0);
    Walker_EmitVtx((s16)((hip_pos[0] - perp_x_third) - yaw_x_third), (s16)hip_pos[1],
                   (s16)((hip_pos[2] - perp_z_third) - yaw_z_third),
                   BH_WALKER_TC_S_UPPER_CAP, BH_WALKER_TC_T_UPPER_BAND, 0, 0, 0);

    two_thirds_scale = 2.0f * third_scale;
    half_two_thirds = two_thirds_scale / 2.0f;
    perp_x_full = (s32)(limb_scale * perp_sin);
    perp_z_full = (s32)(limb_scale * perp_cos);
    yaw_x_two_thirds = (s32)(two_thirds_scale * yaw_sin);
    yaw_z_two_thirds = (s32)(two_thirds_scale * yaw_cos);

    Walker_EmitVtx((s16)knee_pos[0], (s16)knee_pos[1], (s16)knee_pos[2],
                   0, 0, mid_r, mid_g, mid_b);
    Walker_EmitVtx((s16)((knee_pos[0] + (s16)perp_x_full) - (s16)yaw_x_two_thirds),
                   (s16)(s32)((f32)knee_pos[1] - half_two_thirds),
                   (s16)((knee_pos[2] + (s16)perp_z_full) - (s16)yaw_z_two_thirds),
                   0, BH_WALKER_TC_T_UPPER_BAND, mid_r, 0, mid_b);
    Walker_EmitVtx((s16)((knee_pos[0] - (s16)perp_x_full) - (s16)yaw_x_two_thirds),
                   (s16)(s32)((f32)knee_pos[1] - half_two_thirds),
                   (s16)((knee_pos[2] - (s16)perp_z_full) - (s16)yaw_z_two_thirds),
                   0, BH_WALKER_TC_T_UPPER_BAND, mid_r, 0, mid_b);
    Walker_EmitVtx((s16)((knee_pos[0] + (s16)perp_x_full) - (s16)yaw_x_two_thirds),
                   (s16)(s32)((f32)knee_pos[1] - half_two_thirds),
                   (s16)((knee_pos[2] + (s16)perp_z_full) - (s16)yaw_z_two_thirds),
                   0, BH_WALKER_TC_T_UPPER_BAND, dark_r, dark_g, dark_b);
    Walker_EmitVtx((s16)((knee_pos[0] - (s16)perp_x_full) - (s16)yaw_x_two_thirds),
                   (s16)(s32)((f32)knee_pos[1] - half_two_thirds),
                   (s16)((knee_pos[2] - (s16)perp_z_full) - (s16)yaw_z_two_thirds),
                   0, BH_WALKER_TC_T_UPPER_BAND, dark_r, dark_g, dark_b);

    half_scale = limb_scale / 2.0f;
    Walker_EmitVtx((s16)(knee_pos[0] - ((s16)yaw_x_two_thirds / 2)),
                   (s16)(s32)((f32)knee_pos[1] + (limb_scale * 2.0f)),
                   (s16)(knee_pos[2] - ((s16)yaw_z_two_thirds / 2)),
                   BH_WALKER_TC_S_UPPER_CAP, 0, tip_r, tip_g, tip_b);
    Walker_EmitVtx((s16)(knee_pos[0] - (s16)yaw_x_two_thirds),
                   (s16)(s32)((f32)knee_pos[1] + half_scale),
                   (s16)(knee_pos[2] - (s16)yaw_z_two_thirds),
                   BH_WALKER_TC_S_UPPER_CAP, 0, mid_r, mid_g, mid_b);
    Walker_EmitVtx((s16)(knee_pos[0] - (s16)yaw_x_two_thirds),
                   (s16)(s32)((f32)knee_pos[1] + half_scale),
                   (s16)(knee_pos[2] - (s16)yaw_z_two_thirds),
                   BH_WALKER_TC_S_UPPER_CAP, 0, dark_r, dark_g, dark_b);

    perp_x_half = (s16)perp_x_full / 2;
    perp_z_half = (s16)perp_z_full / 2;
    Walker_EmitVtx((s16)foot_pos[0], (s16)foot_pos[1], (s16)foot_pos[2],
                   BH_WALKER_TC_S_LOWER_END, BH_WALKER_TC_T_CAP, base_r, base_g, base_b);
    Walker_EmitVtx((s16)(foot_pos[0] + perp_x_half), (s16)(s32)((f32)foot_pos[1] - two_thirds_scale),
                   (s16)(foot_pos[2] + perp_z_half),
                   0, BH_WALKER_TC_T_CAP, base_r, base_g, base_b);
    Walker_EmitVtx((s16)(foot_pos[0] - perp_x_half), (s16)(s32)((f32)foot_pos[1] - two_thirds_scale),
                   (s16)(foot_pos[2] - perp_z_half),
                   0, BH_WALKER_TC_T_CAP, base_r, base_g, base_b);

    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_SET_GEOM_MODE, BH_WALKER_GFX_GEOM_SHADE);
    Walker_EmitGfx(BH_WALKER_GFX_CLEAR_GEOM_MODE, BH_WALKER_GFX_GEOM_CULL_BACK);
    Walker_EmitGfx(BH_WALKER_GFX_TEXTURE_ON, BH_WALKER_GFX_TEXTURE_SCALE);
    Walker_EmitGfx(BH_WALKER_GFX_SET_COMBINE_HI, BH_WALKER_GFX_SET_COMBINE_LO);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_VTX_UPPER_HDR, Walker_EncodePtr(vtx_start) & BH_WALKER_K0_PHYS_MASK);

    Walker_EmitGfx(BH_WALKER_GFX_SET_TIMG, Walker_EncodePtr(gRspSegment_0072));
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE, BH_WALKER_TILE_FMT_RGBA16_INIT);
    Walker_EmitGfx(BH_WALKER_GFX_TILE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_LOAD_BLOCK, BH_WALKER_LOAD_32X32_PARAMS);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_MID, BH_WALKER_TILE_32X32_DESC);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_SIZE, BH_WALKER_TILE_SIZE_32X32);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);

    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_01);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_02);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_03);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_04);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_05);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_06);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_07);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_08);

    Walker_EmitGfx(BH_WALKER_GFX_SET_TIMG, Walker_EncodePtr(gRspSegment_0071));
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE, BH_WALKER_TILE_FMT_RGBA16_INIT);
    Walker_EmitGfx(BH_WALKER_GFX_TILE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_LOAD_BLOCK, BH_WALKER_LOAD_16X16_PARAMS);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_LOW, BH_WALKER_TILE_32X32_DESC);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_SIZE, BH_WALKER_TILE_SIZE_16X16);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);

    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_09);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_10);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_11);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_UPPER_12);
}

void AlienHarvesters_072(s32 *hip_pos, s32 *knee_pos, s32 *foot_pos, u8 walker_kind) {
    void *scales_raw = &gArenaWork_0799;
    BhWalkerSpecScaleView *spec_scales = scales_raw;
    void *palettes_raw = &gGameData_0263;
    BhWalkerEraPalette *palettes = palettes_raw;
    f32 base_scale = (f32)spec_scales[walker_kind].limb_scale;
    f32 seg_width = (base_scale * 3.0f) / 4.0f;
    f32 outer_width;
    f32 seg_dir[3];
    s16 leg_yaw;
    f32 perp_sin;
    f32 perp_cos;
    f32 double_base;
    s32 dir_x_dbl;
    s32 dir_z_dbl;
    BhWalkerEraPalette *pal;
    u8 base_r;
    u8 base_g;
    u8 base_b;
    u8 dark_r;
    u8 dark_g;
    u8 dark_b;
    u8 mid_r;
    u8 mid_g;
    u8 mid_b;
    u8 tip_r;
    u8 tip_g;
    u8 tip_b;
    s32 perp_x_outer;
    s32 perp_z_outer;
    s32 perp_x_inner;
    s32 perp_z_inner;
    s32 dir_x_base;
    s32 dir_y_seg;
    s32 dir_z_base;
    s32 dir_x_3base;
    s32 dir_z_3base;
    s32 diff_x;
    s32 diff_z;
    s32 abs_dx;
    s32 abs_dz;
    s32 mid_x;
    s32 mid_y;
    s32 mid_z;
    s32 half_inner_x;
    s32 half_inner_z;
    void *vtx_start;

    if (gGameData_0262 != 0) {
        seg_width *= 2.0f;
        base_scale *= 2.0f;
    }

    outer_width = (f32)((f64)seg_width * 1.2);
    seg_dir[0] = (f32)(knee_pos[0] - hip_pos[0]);
    seg_dir[1] = (f32)(knee_pos[1] - hip_pos[1]);
    seg_dir[2] = (f32)(knee_pos[2] - hip_pos[2]);
    AlienHarvesters_070(seg_dir, seg_dir);

    leg_yaw = Core_Routine_035((f32)(hip_pos[2] - foot_pos[2]), (f32)(hip_pos[0] - foot_pos[0]));
    perp_sin = (f32)((f64)(f32)sins((u16)(leg_yaw + BH_WALKER_QUARTER_TURN)) / BH_WALKER_FIXED16_SCALE);
    perp_cos = (f32)((f64)(f32)coss((u16)(leg_yaw + BH_WALKER_QUARTER_TURN)) / BH_WALKER_FIXED16_SCALE);

    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);

    double_base = base_scale * 2.0f;
    dir_x_dbl = (s32)(seg_dir[0] * double_base);
    dir_z_dbl = (s32)(seg_dir[2] * double_base);

    pal = &palettes[gBhState_0004 + BH_WALKER_PAL_ROW_LOWER_LEG];
    base_r = pal->base.r;
    base_g = pal->base.g;
    base_b = pal->base.b;
    dark_r = (u8)Walker_ClampChannel((s16)base_r, BH_WALKER_LOWER_SHADE_SUB);
    dark_g = (u8)Walker_ClampChannel((s16)base_g, BH_WALKER_LOWER_SHADE_SUB);
    dark_b = (u8)Walker_ClampChannel((s16)base_b, BH_WALKER_LOWER_SHADE_SUB);
    mid_r = pal->mid.r;
    mid_g = pal->mid.g;
    mid_b = pal->mid.b;
    tip_r = pal->tip.r;
    tip_g = pal->tip.g;
    tip_b = pal->tip.b;

    vtx_start = Walker_ResolveAddr(gBhState_0040);

    Walker_EmitVtx((s16)(s32)((f32)hip_pos[0] - (seg_dir[0] * 4.0f)), (s16)hip_pos[1],
                   (s16)(s32)((f32)hip_pos[2] - (seg_dir[2] * 4.0f)),
                   0, 0, 0, 0, 0);

    perp_x_outer = (s32)(outer_width * perp_sin);
    perp_z_outer = (s32)(outer_width * perp_cos);

    Walker_EmitVtx((s16)(hip_pos[0] + perp_x_outer + (s16)dir_x_dbl), (s16)hip_pos[1],
                   (s16)(hip_pos[2] + (s16)perp_z_outer + (s16)dir_z_dbl),
                   BH_WALKER_TC_S_JOINT, 0, 0, 0, 0);
    Walker_EmitVtx((s16)((hip_pos[0] - perp_x_outer) + (s16)dir_x_dbl), (s16)hip_pos[1],
                   (s16)((hip_pos[2] - (s16)perp_z_outer) + (s16)dir_z_dbl),
                   BH_WALKER_TC_S_JOINT, 0, 0, 0, 0);

    Walker_EmitVtx((s16)(knee_pos[0] - ((s16)dir_x_dbl / 3)),
                   (s16)(knee_pos[1] + ((s16)(s32)(seg_dir[1] * double_base) / 3)),
                   (s16)(knee_pos[2] - (s16)dir_z_dbl),
                   BH_WALKER_TC_S_JOINT, BH_WALKER_TC_T_LOWER_TIP, tip_r, tip_g, tip_b);
    Walker_EmitVtx((s16)(knee_pos[0] + perp_x_outer + (s16)dir_x_dbl), (s16)knee_pos[1],
                   (s16)(knee_pos[2] + (s16)perp_z_outer + (s16)dir_z_dbl),
                   0, BH_WALKER_TC_T_LOWER_TIP, mid_r, mid_g, mid_b);

    perp_x_inner = (s32)(seg_width * perp_sin);
    perp_z_inner = (s32)(seg_width * perp_cos);
    Walker_EmitVtx((s16)((knee_pos[0] - perp_x_outer) + (s16)dir_x_dbl), (s16)knee_pos[1],
                   (s16)((knee_pos[2] - (s32)(outer_width * perp_cos)) + (s16)dir_z_dbl),
                   0, BH_WALKER_TC_T_LOWER_TIP, mid_r, mid_g, mid_b);

    dir_x_base = (s32)(seg_dir[0] * base_scale);
    dir_y_seg = (s32)(seg_dir[1] * seg_width);
    dir_z_base = (s32)(seg_dir[2] * base_scale);
    dir_x_3base = (s16)dir_x_base * 3;
    dir_z_3base = (s16)dir_z_base * 3;

    Walker_EmitVtx((s16)(knee_pos[0] + (s16)perp_x_inner + dir_x_3base),
                   (s16)(knee_pos[1] + dir_y_seg),
                   (s16)(knee_pos[2] + (s16)perp_z_inner + dir_z_3base),
                   BH_WALKER_TC_S_LOWER_SEG, BH_WALKER_TC_T_LOWER_BAND, dark_r, dark_g, dark_b);
    Walker_EmitVtx((s16)((knee_pos[0] - (s16)perp_x_inner) + dir_x_3base),
                   (s16)(knee_pos[1] + dir_y_seg),
                   (s16)((knee_pos[2] - (s16)perp_z_inner) + dir_z_3base),
                   0, BH_WALKER_TC_T_LOWER_BAND, dark_r, dark_g, dark_b);
    Walker_EmitVtx((s16)(knee_pos[0] + ((s16)dir_x_base * 4)),
                   (s16)(knee_pos[1] + (dir_y_seg * 4) + 5),
                   (s16)(knee_pos[2] + ((s16)dir_z_base * 4)),
                   BH_WALKER_TC_S_LOWER_SEG, 0, base_r, base_g, base_b);

    diff_x = knee_pos[0] - foot_pos[0];
    abs_dx = (diff_x < 0) ? -diff_x : diff_x;
    diff_z = knee_pos[2] - foot_pos[2];
    abs_dz = (diff_z < 0) ? -diff_z : diff_z;

    mid_x = knee_pos[0] + (s16)(s32)((f64)seg_dir[0] * ((f64)abs_dx * BH_WALKER_ARC_HALF));
    mid_y = knee_pos[1] - (s16)(s32)(seg_dir[1] * (seg_width * 3.0f));
    mid_z = knee_pos[2] + (s16)(s32)((f64)seg_dir[2] * ((f64)abs_dz * BH_WALKER_ARC_HALF));
    half_inner_x = (s16)perp_x_inner / 2;
    half_inner_z = (s16)perp_z_inner / 2;

    Walker_EmitVtx((s16)knee_pos[0], (s16)knee_pos[1], (s16)knee_pos[2],
                   BH_WALKER_TC_S_LOWER_SEG, 0, dark_r, dark_g, dark_b);
    Walker_EmitVtx((s16)(knee_pos[0] + (s16)half_inner_x), (s16)(s32)((f32)knee_pos[1] - double_base),
                   (s16)(knee_pos[2] + (s16)half_inner_z),
                   0, 0, dark_r, dark_g, dark_b);
    Walker_EmitVtx((s16)(knee_pos[0] - (s16)half_inner_x), (s16)(s32)((f32)knee_pos[1] - double_base),
                   (s16)(knee_pos[2] - (s16)half_inner_z),
                   0, 0, dark_r, dark_g, dark_b);

    Walker_EmitVtx((s16)mid_x, (s16)mid_y, (s16)mid_z,
                   BH_WALKER_TC_S_LOWER_SEG, BH_WALKER_TC_T_LOWER_BAND, dark_r, dark_g, dark_b);
    Walker_EmitVtx((s16)(mid_x + (s16)half_inner_x), (s16)(s32)((f32)mid_y - base_scale),
                   (s16)(mid_z + (s16)half_inner_z),
                   0, BH_WALKER_TC_T_LOWER_BAND, dark_r, dark_g, dark_b);
    Walker_EmitVtx((s16)(mid_x - (s16)half_inner_x), (s16)(s32)((f32)mid_y - base_scale),
                   (s16)(mid_z - (s16)half_inner_z),
                   0, BH_WALKER_TC_T_LOWER_BAND, dark_r, dark_g, dark_b);

    Walker_EmitVtx((s16)foot_pos[0], (s16)foot_pos[1], (s16)foot_pos[2],
                   BH_WALKER_TC_S_LOWER_SEG, 0, base_r, base_g, base_b);
    Walker_EmitVtx((s16)(foot_pos[0] + (s16)half_inner_x), (s16)(s32)((f32)foot_pos[1] - base_scale),
                   (s16)(foot_pos[2] + (s16)half_inner_z),
                   0, 0, base_r, base_g, base_b);
    Walker_EmitVtx((s16)(foot_pos[0] - (s16)half_inner_x), (s16)(s32)((f32)foot_pos[1] - base_scale),
                   (s16)(foot_pos[2] - (s16)half_inner_z),
                   0, 0, base_r, base_g, base_b);

    Walker_EmitVtx((s16)(s32)((seg_dir[0] * 4.0f) + (f32)hip_pos[0]), (s16)hip_pos[1],
                   (s16)(s32)((seg_dir[2] * 4.0f) + (f32)hip_pos[2]),
                   0, 0, 0, 0, 0);

    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_SET_GEOM_MODE, BH_WALKER_GFX_GEOM_SHADE);
    Walker_EmitGfx(BH_WALKER_GFX_CLEAR_GEOM_MODE, BH_WALKER_GFX_GEOM_CULL_BACK);
    Walker_EmitGfx(BH_WALKER_GFX_TEXTURE_ON, BH_WALKER_GFX_TEXTURE_SCALE);
    Walker_EmitGfx(BH_WALKER_GFX_SET_COMBINE_HI, BH_WALKER_GFX_SET_COMBINE_LO);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_VTX_LOWER_HDR, Walker_EncodePtr(vtx_start) & BH_WALKER_K0_PHYS_MASK);

    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TIMG, Walker_EncodePtr(gRspSegment_0075));
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE, BH_WALKER_TILE_FMT_RGBA16_ALT);
    Walker_EmitGfx(BH_WALKER_GFX_TILE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_LOAD_BLOCK, BH_WALKER_LOAD_16X16_PARAMS);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_LOW, BH_WALKER_TILE_16X16_ALT_DESC);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_SIZE, BH_WALKER_TILE_SIZE_16X16);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_01);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_02);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_03);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_04);

    Walker_EmitGfx(BH_WALKER_GFX_SET_TIMG, Walker_EncodePtr(gRspSegment_0072));
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE, BH_WALKER_TILE_FMT_RGBA16_INIT);
    Walker_EmitGfx(BH_WALKER_GFX_TILE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_LOAD_BLOCK, BH_WALKER_LOAD_16X16_PARAMS);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_LOW, BH_WALKER_TILE_32X32_DESC);
    Walker_EmitGfx(BH_WALKER_GFX_SET_TILE_SIZE, BH_WALKER_TILE_SIZE_16X16);
    Walker_EmitGfx(BH_WALKER_GFX_PIPE_SYNC, 0);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_05);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_06);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_07);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_08);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_09);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_10);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_11);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_12);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_13);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_14);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_15);
    Walker_EmitGfx(BH_WALKER_GFX_TRI1_OP, BH_WALKER_TRI_LOWER_16);
}
