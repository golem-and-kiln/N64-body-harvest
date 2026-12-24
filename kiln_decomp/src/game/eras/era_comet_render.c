/* Comet era enemy terrain alignment, visibility/attack polling, and articulated beam/gun/dust rendering tasks. */
#include "game_api.h"
#include "eras/era_comet_render.h"

STATIC_ASSERT(sizeof(EraCometRenderBhCometActor) == BH_COMET_ACTOR_STRIDE, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometRenderBhCometLinkedActor) == BH_COMET_ACTOR_STRIDE, "BhCometLinkedActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometRenderBhCometPartNode) == BH_COMET_PART_STRIDE, "BhCometPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraCometRenderBhCometActorTypeInfo) == BH_COMET_TYPE_STRIDE, "BhCometActorTypeInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCometAnimFrame16) == 0x10U, "BhCometAnimFrame16 must be 0x10 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraCometRenderBhCometActor *BhComet_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the linked-slot view of the actor table from gBhState_0007 without pointer casts. */
static EraCometRenderBhCometLinkedActor *BhComet_GetLinkedActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part node table from gArenaWork_0002 without pointer casts. */
static EraCometRenderBhCometPartNode *BhComet_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table from gArenaWork_0010 without pointer casts. */
static EraCometRenderBhCometActorTypeInfo *BhComet_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Converts a 16-bit fixed-point N64 cosine result into normalized double [-1.0, 1.0]. */
static f64 BhComet_FixedCosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_COMET_FIXED16_SCALE;
}

/* Converts a 16-bit fixed-point N64 sine result into normalized double [-1.0, 1.0]. */
static f64 BhComet_FixedSinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_COMET_FIXED16_SCALE;
}

/* Clamps a signed 16-bit angle step toward target by at most BH_COMET_TILT_STEP_MAX. */
static s16 BhComet_StepTiltAngle(s16 current, s16 target) {
    s32 delta = target - current;

    if (delta < -BH_COMET_TILT_STEP_MAX + 1) {
        return (s16)(current - BH_COMET_TILT_STEP_MAX);
    }
    if (delta >= BH_COMET_TILT_STEP_MAX) {
        return (s16)(current + BH_COMET_TILT_STEP_MAX);
    }
    return target;
}

/* Polls timer expiration and line-of-sight range against the linked parent actor. */
static s32 BhComet_PollSightTimeout(s32 actor_id, s16 fast_timeout) {
    EraCometRenderBhCometActor *actors = BhComet_GetActors();
    EraCometRenderBhCometLinkedActor *linked = BhComet_GetLinkedActors();
    EraCometRenderBhCometActor *actor = &actors[actor_id & 0xFF];
    u8 parent_idx = actor->parent_idx;
    u8 grandparent_idx = actors[parent_idx].parent_idx;
    s16 timer;

    actor->phase_timer = (s16)(actor->phase_timer + 1);
    timer = actor->phase_timer;
    if ((timer >= BH_COMET_TIMER_TIMEOUT) ||
        ((linked[grandparent_idx].link_1 == BH_COMET_ACTOR_NONE) && (timer >= fast_timeout))) {
        if (CameraAnd_014(parent_idx, BH_COMET_SIGHT_RANGE) != 0) {
            actor->phase_timer = 0;
            return 1;
        }
    }
    return 0;
}

/* Calls WorldGrid_076 with its real pointer argument for the animation table. */
static s8 BhComet_StepWorldGridAnim76(u8 actor_idx, u8 part_count, s32 end_frame, s16 *part_indices, const void *anim_table) {
    void *fn_raw = WorldGrid_076;
    BhCometWorldGridStepFn step_fn = fn_raw;

    return step_fn((s32)actor_idx, part_count, end_frame, part_indices, anim_table);
}

/* Calls CameraAnd_035 with its real s16 pitch return value in $v0. */
static s16 BhComet_CalcAimPitch(s16 pos_x, s16 pos_y, s16 pos_z) {
    void *fn_raw = CameraAnd_035;
    BhCometCalcAimPitchFn calc_fn = fn_raw;

    return calc_fn(pos_x, pos_y, pos_z);
}

/* Transforms a local joint offset on actor_idx into world space and stores it in archetype muzzle_offset. */
static void BhComet_UpdateJointMuzzleOffset(u8 actor_idx, const void *local_vec_src, s16 pitch_bias) {
    EraCometRenderBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometRenderBhCometActorTypeInfo *type_info = &BhComet_GetActorTypes()[actor->type_id];
    EraCometRenderBhCometPartNode *part = &BhComet_GetParts()[actor->root_part_idx];
    const Vec3s *src_vec = local_vec_src;
    Vec3s local_pos = *src_vec;
    s32 world_offset[3];

    actor->timer_1E = 0;
    SceneAnd_080((s8)actor->root_part_idx, &local_pos.x, world_offset);
    type_info->muzzle_offset.x = (s16)world_offset[0];
    type_info->muzzle_offset.y = (s16)world_offset[1];
    type_info->muzzle_offset.z = (s16)world_offset[2];
    CameraAnd_041(actor_idx, 0, (s16)(-part->rot_z), (s16)(part->rot_y + actor->pitch + pitch_bias));
}

/* Draws a tracer/beam line between two local offsets on target_actor. */
static void BhComet_DrawLocalBeamSegment(s16 *target_pos, s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y, s16 end_z) {
    s32 world_start_x;
    s32 world_start_y;
    s32 world_start_z;

    WeaponsAnd_070(target_pos, start_x, start_y, start_z, &world_start_x, &world_start_y, &world_start_z);
    HudAnd_078((s16)world_start_x, (s16)world_start_y, (s16)world_start_z, end_x, end_y, end_z, 1);
}

void Comet_Task_084(u8 actor_idx) {
    EraCometRenderBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometRenderBhCometActorTypeInfo *types = BhComet_GetActorTypes();
    u16 yaw = (u16)actor->yaw;
    u16 yaw_perp = (u16)((actor->yaw + BH_COMET_ANGLE_90_DEG) & BH_COMET_ANGLE_MASK);
    u8 type_id = actor->type_id;
    s16 pitch = actor->pitch;
    s16 roll = actor->roll;
    u16 pitch_u = (u16)pitch;
    u16 roll_u = (u16)roll;
    f32 dx_front = (f32)(BhComet_FixedCosNorm(pitch_u) * (BhComet_FixedCosNorm(yaw) * BH_COMET_SAMPLE_FRONT_DIST));
    f32 dz_front = (f32)(BhComet_FixedCosNorm(pitch_u) * (BhComet_FixedSinNorm(yaw) * BH_COMET_SAMPLE_FRONT_DIST));
    f32 dx_back = (f32)(BhComet_FixedCosNorm(pitch_u) * (BhComet_FixedCosNorm(yaw) * BH_COMET_SAMPLE_BACK_DIST));
    f32 dz_back = (f32)(BhComet_FixedCosNorm(pitch_u) * (BhComet_FixedSinNorm(yaw) * BH_COMET_SAMPLE_BACK_DIST));
    s32 h_center;
    s32 h_front;
    s32 h_back;
    s32 h_back_clamped;
    s32 h_pitch_avg;
    f32 dx_right;
    f32 dz_right;
    f32 dx_left;
    f32 dz_left;
    s32 h_right;
    s32 h_left;
    s32 h_roll_avg;
    s16 target_roll;
    s32 ground_y;

    actor->flags |= BH_COMET_FLAG_GROUND_ALIGNED;

    h_center = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    h_front = PlayerControl_012((s16)(s32)((f32)actor->pos_x + dx_front), (s16)(s32)((f32)actor->pos_z + dz_front)) >> 8;
    h_back = PlayerControl_012((s16)(s32)((f32)actor->pos_x + dx_back), (s16)(s32)((f32)actor->pos_z + dz_back)) >> 8;

    h_pitch_avg = ((h_back * BH_COMET_SAMPLE_PITCH_FRONT_WT) + (h_front * BH_COMET_SAMPLE_PITCH_BACK_WT)) /
                  BH_COMET_SAMPLE_PITCH_DIVISOR;
    h_back_clamped = h_back;
    if (h_pitch_avg < h_center) {
        if (h_back < h_center) {
            h_back_clamped = h_center;
        }
        if (h_front < h_center) {
            h_front = h_center;
        }
        h_pitch_avg = h_center;
    }

    gCometData_0058 = Core_Routine_035((f32)(BhComet_FixedCosNorm(pitch_u) * BH_COMET_SAMPLE_PITCH_SPAN),
                                       (f32)(h_back_clamped - h_front));

    dx_right = (f32)(BhComet_FixedCosNorm(roll_u) * (BhComet_FixedCosNorm(yaw_perp) * BH_COMET_SAMPLE_ROLL_HALF));
    dz_right = (f32)(BhComet_FixedCosNorm(roll_u) * (BhComet_FixedSinNorm(yaw_perp) * BH_COMET_SAMPLE_ROLL_HALF));
    dx_left = (f32)(BhComet_FixedCosNorm(roll_u) * (BhComet_FixedCosNorm(yaw_perp) * -BH_COMET_SAMPLE_ROLL_HALF));
    dz_left = (f32)(BhComet_FixedCosNorm(roll_u) * (BhComet_FixedSinNorm(yaw_perp) * -BH_COMET_SAMPLE_ROLL_HALF));

    h_right = PlayerControl_012((s16)(s32)((f32)actor->pos_x + dx_right), (s16)(s32)((f32)actor->pos_z + dz_right)) >> 8;
    h_left = PlayerControl_012((s16)(s32)((f32)actor->pos_x + dx_left), (s16)(s32)((f32)actor->pos_z + dz_left)) >> 8;

    h_roll_avg = ((h_left * BH_COMET_SAMPLE_ROLL_WT) + (h_right * BH_COMET_SAMPLE_ROLL_WT)) /
                 BH_COMET_SAMPLE_ROLL_DIVISOR;
    if (h_roll_avg < h_center) {
        h_roll_avg = h_center;
        h_right = (h_back_clamped < h_center) ? h_center : h_back_clamped;
        h_left = (h_front < h_center) ? h_center : h_front;
    }

    target_roll = Core_Routine_035((f32)(BhComet_FixedCosNorm(roll_u) * BH_COMET_SAMPLE_ROLL_SPAN),
                                   (f32)(h_left - h_right));
    gCometData_0059 = target_roll;

    ground_y = (h_roll_avg < h_pitch_avg) ? h_pitch_avg : h_roll_avg;
    actor->pos_y = (s16)(types[type_id].ground_offset + ground_y);
    actor->pitch = BhComet_StepTiltAngle(actor->pitch, gCometData_0058);
    actor->roll = BhComet_StepTiltAngle(actor->roll, target_roll);
}

s32 Comet_Task_085(s32 actor_id) {
    return BhComet_PollSightTimeout(actor_id, BH_COMET_TIMER_FAST_TIMEOUT);
}

void Comet_Task_086(u8 actor_idx) {
    EraCometRenderBhCometActor *actor = &BhComet_GetActors()[actor_idx];

    actor->timer_1E = 0;
    CameraAnd_041(actor_idx, 0, 0, (s16)(Core_Routine_035(BH_COMET_TAIL_PITCH_BASE, BH_COMET_TAIL_PITCH_SPAN) + actor->pitch));
    actor->timer_1E = 0;
    CameraAnd_041(actor_idx, 1, 0, (s16)(Core_Routine_035(BH_COMET_TAIL_PITCH_BASE, BH_COMET_TAIL_PITCH_SPAN) + actor->pitch));
}

s32 Comet_Task_087(u8 actor_a, u8 actor_b) {
    EraCometRenderBhCometActor *actors = BhComet_GetActors();
    EraCometRenderBhCometPartNode *parts = BhComet_GetParts();
    s16 part_b = (s16)parts[actors[actor_b].root_part_idx].child_idx;
    s8 root_part = Comet_Task_076(actor_a);
    s16 part_pair[2];
    s8 step_a;
    u8 substate;

    part_pair[0] = (s16)root_part;
    part_pair[1] = (s16)parts[root_part].child_idx;

    step_a = WorldGrid_075(actor_a, BH_COMET_SEQ87_PART_COUNT, BH_COMET_SEQ87_END_FRAME, part_pair, &gCometData_0032);
    WorldGrid_075(actor_b, BH_COMET_SEQ87_LINK_COUNT, BH_COMET_SEQ87_LINK_END, &part_b, &gCometData_0033);

    substate = actors[actor_a].phase_substate;
    if (((s32)substate >= BH_COMET_PHASE_MIN) && ((s32)substate < BH_COMET_PHASE_MAX) &&
        ((gBhState_0017 % BH_COMET_PHASE_MOD_DIVISOR) == 0U)) {
        Comet_Task_086(actor_b);
    }

    return (step_a == BH_COMET_SEQ87_END_FRAME) ? 0 : 1;
}

s32 Comet_Task_088(s32 actor_id) {
    EraCometRenderBhCometActor *actors = BhComet_GetActors();
    EraCometRenderBhCometLinkedActor *linked = BhComet_GetLinkedActors();
    EraCometRenderBhCometActor *actor = &actors[actor_id & 0xFF];
    u8 parent_idx = actor->parent_idx;
    EraCometRenderBhCometActor *parent = &actors[parent_idx];
    s16 timer;

    actor->phase_timer = (s16)(actor->phase_timer + 1);
    timer = actor->phase_timer;
    if ((timer >= BH_COMET_TIMER_TIMEOUT) ||
        ((linked[parent->parent_idx].link_1 == BH_COMET_ACTOR_NONE) && (timer >= BH_COMET_TIMER_ALT_TIMEOUT))) {
        if (CameraAnd_014(parent_idx, BH_COMET_SIGHT_RANGE) != 0) {
            actor->attack_step = BH_COMET_GUN_BURST_COUNT;
            actor->phase_timer = 0;
        }
    }

    if (actor->attack_step > 0U) {
        if ((CameraAnd_014(parent_idx, BH_COMET_SIGHT_RANGE) != 0) &&
            ((parent->anim_flags & BH_COMET_ANIM_FLAG_BUSY) == 0U) &&
            ((gBhState_0017 & 1U) != 0U)) {
            osSyncPrintf("Ready to shoot gun\n");
            actor->attack_step = (u8)(actor->attack_step - 1U);
            return 1;
        }
    }

    return 0;
}

void Comet_Task_089(u8 actor_idx) {
    EraCometRenderBhCometActor *actor = &BhComet_GetActors()[actor_idx];

    actor->timer_1E = 0;
    CameraAnd_041(actor_idx, 0, 0, (s16)(Core_Routine_035(BH_COMET_TAIL_PITCH_BASE, BH_COMET_TAIL_PITCH_SPAN) + actor->pitch));
}

s32 Comet_Task_090(u8 actor_a, u8 actor_b) {
    EraCometRenderBhCometActor *actors = BhComet_GetActors();
    EraCometRenderBhCometPartNode *parts = BhComet_GetParts();
    EraCometRenderBhCometActor *actor_a_ptr = &actors[actor_a];
    s8 root_part;
    s16 part_pair[2];
    s8 step;

    if ((s32)actor_a_ptr->burst_step < BH_COMET_SEQ90_BURST_LIMIT) {
        EraCometRenderBhCometActor *actor_b_ptr = &actors[actor_b];
        s32 end_x;
        s32 end_y;
        s32 end_z;

        WeaponsAnd_070(&actor_b_ptr->pos_x, 8, -0x2E, 0x44, &end_x, &end_y, &end_z);
        BhComet_DrawLocalBeamSegment(&actor_b_ptr->pos_x, 8, -0x31, 0x89, (s16)end_x, (s16)end_y, (s16)end_z);
        BhComet_DrawLocalBeamSegment(&actor_b_ptr->pos_x, 0x30, -0x51, 0x71, (s16)end_x, (s16)end_y, (s16)end_z);
        BhComet_DrawLocalBeamSegment(&actor_b_ptr->pos_x, 7, -0x72, 0x58, (s16)end_x, (s16)end_y, (s16)end_z);
        BhComet_DrawLocalBeamSegment(&actor_b_ptr->pos_x, -0x20, -0x51, 0x71, (s16)end_x, (s16)end_y, (s16)end_z);
    }

    root_part = Comet_Task_077(actor_a);
    part_pair[0] = (s16)root_part;
    part_pair[1] = (s16)parts[root_part].child_idx;

    step = BhComet_StepWorldGridAnim76(actor_a, BH_COMET_SEQ90_PART_COUNT, BH_COMET_SEQ90_END_FRAME, part_pair, &gCometData_0030);
    if ((step == BH_COMET_SEQ90_HIT_STEP_A) || (step == BH_COMET_SEQ90_HIT_STEP_B) || (step == BH_COMET_SEQ90_HIT_STEP_C)) {
        Comet_Task_089(actor_b);
        actor_a_ptr->speed = (s16)(actor_a_ptr->speed - BH_COMET_SPEED_RECOIL);
    }

    if (step == BH_COMET_SEQ90_END_FRAME) {
        return 0;
    }
    return 1;
}

s32 Comet_Task_091(s32 actor_id) {
    return BhComet_PollSightTimeout(actor_id, BH_COMET_TIMER_ALT_TIMEOUT);
}

void Comet_Task_092(u8 actor_idx) {
    BhComet_UpdateJointMuzzleOffset(actor_idx, &gCometData_0038, BH_COMET_CAM_PITCH_OFFSET);
}

s32 Comet_Task_093(u8 actor_a, u8 actor_b) {
    EraCometRenderBhCometActor *actors = BhComet_GetActors();
    EraCometRenderBhCometPartNode *parts = BhComet_GetParts();
    void *frames_raw = &gCometData_0034;
    BhCometAnimFrame16 *frames = frames_raw;
    EraCometRenderBhCometActor *actor_b_ptr = &actors[actor_b];
    s8 root_part = Comet_Task_076(actor_a);
    s16 part_chain[3];
    s16 aim_pitch;
    s16 base_pitch;
    s8 step;

    part_chain[0] = (s16)root_part;
    part_chain[1] = (s16)parts[root_part].child_idx;
    part_chain[2] = actor_b_ptr->root_part_idx;

    aim_pitch = BhComet_CalcAimPitch(actor_b_ptr->pos_x, actor_b_ptr->pos_y, actor_b_ptr->pos_z);
    base_pitch = (s16)(aim_pitch + BH_COMET_SEQ93_PITCH_OFFSET_B);
    frames[0].pitch_0A = (s16)(aim_pitch + BH_COMET_SEQ93_PITCH_OFFSET_A);
    frames[1].pitch_0A = base_pitch;
    frames[3].pitch_0A = base_pitch;
    frames[5].pitch_0A = base_pitch;

    step = WorldGrid_075(actor_a, BH_COMET_SEQ93_PART_COUNT, BH_COMET_SEQ93_END_FRAME, part_chain, &gCometData_0035);
    if ((step == BH_COMET_SEQ93_HIT_STEP_A) || (step == BH_COMET_SEQ93_HIT_STEP_B) || (step == BH_COMET_SEQ93_HIT_STEP_C)) {
        Comet_Task_092(actor_b);
        actors[actor_a].speed = (s16)(actors[actor_a].speed - BH_COMET_SPEED_RECOIL);
    }

    if (step == BH_COMET_SEQ93_END_FRAME) {
        return 0;
    }
    return 1;
}

s32 Comet_Task_094(s32 actor_id) {
    EraCometRenderBhCometActor *actors = BhComet_GetActors();
    EraCometRenderBhCometLinkedActor *linked = BhComet_GetLinkedActors();
    EraCometRenderBhCometActor *actor = &actors[actor_id & 0xFF];
    u8 grandparent_idx = actors[actor->parent_idx].parent_idx;
    s16 timer;

    actor->phase_timer = (s16)(actor->phase_timer + 1);
    timer = actor->phase_timer;
    if ((timer >= BH_COMET_TIMER_TIMEOUT) ||
        ((linked[grandparent_idx].link_2 == BH_COMET_ACTOR_NONE) && (timer >= BH_COMET_TIMER_ALT_TIMEOUT))) {
        actor->phase_timer = 0;
        return 1;
    }
    return 0;
}

void Comet_Task_095(u8 actor_idx) {
    EraCometRenderBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometRenderBhCometActorTypeInfo *type_info = &BhComet_GetActorTypes()[actor->type_id];
    u16 angle;
    f32 sin_dir;
    f32 cos_dir;
    s32 world_x;
    s32 world_y;
    s32 world_z;

    BhComet_UpdateJointMuzzleOffset(actor_idx, &gCometData_0040, 0);
    WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, BH_COMET_RIPPLE_SCALE);

    angle = (u16)((actor->yaw + BH_COMET_ANGLE_90_DEG) & BH_COMET_ANGLE_MASK);
    sin_dir = (f32)BhComet_FixedSinNorm(angle);
    cos_dir = (f32)-BhComet_FixedCosNorm(angle);

    WeaponsAnd_070(&actor->pos_x, type_info->muzzle_offset.x, type_info->muzzle_offset.y,
                   type_info->muzzle_offset.z, &world_x, &world_y, &world_z);
    HudAnd_011((s16)world_x, (s16)world_y, (s16)world_z,
               (s8)(s32)(sin_dir * BH_COMET_SPARK_DIR_SCALE),
               BH_COMET_SPARK_VEL_Y,
               (s8)(s32)(cos_dir * BH_COMET_SPARK_DIR_SCALE),
               BH_COMET_SPARK_RADIUS, BH_COMET_SPARK_COUNT, BH_COMET_SPARK_LIFE,
               BH_COMET_SPARK_KIND, BH_COMET_SPARK_COLOR_R, BH_COMET_SPARK_COLOR_G,
               BH_COMET_SPARK_COLOR_B);
    WaveAnd_062(actor_idx, BH_COMET_WAVE_PARAM);
}
