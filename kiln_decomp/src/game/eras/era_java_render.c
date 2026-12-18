/* Rendering, articulated wing/pod aiming, and boss sub-part setup tasks for the Java era. */
#include "game_api.h"
#include "eras/era_java_render.h"

STATIC_ASSERT(sizeof(BhJavaRenderActor) == 0x50, "BhJavaRenderActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhJavaRenderPart) == 0x10, "BhJavaRenderPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhJavaRenderActorType) == 0x68, "BhJavaRenderActorType must be 0x68 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static BhJavaRenderActor *BhJavaRender_GetActors(void) {
    void *raw = &gBhState_0007;
    BhJavaRenderActor *actors = raw;

    return actors;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static BhJavaRenderPart *BhJavaRender_GetParts(void) {
    void *raw = &gArenaWork_0002;
    BhJavaRenderPart *parts = raw;

    return parts;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static BhJavaRenderActorType *BhJavaRender_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;
    BhJavaRenderActorType *types = raw;

    return types;
}

/* Returns the active player/vehicle entity pointed to by gBhState_0019 without pointer casts. */
static const BhJavaRenderPlayer *BhJavaRender_GetPlayer(void) {
    BhJavaRenderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Loads a 3D s16 local offset vector from a Java static data symbol without pointer casts. */
static Vec3s BhJavaRender_LoadOffsetVec(const u32 *src_word) {
    const void *raw = src_word;
    const Vec3s *vec = raw;

    return *vec;
}

/* Transforms a local offset through two articulated parts and stores the resulting s16 vector. */
static void BhJavaRender_TransformPartPair(
    s8 child_part_idx,
    s8 parent_part_idx,
    s16 *offset_io,
    Vec3s *out_vec
) {
    s32 world_vec[3];

    SceneAnd_080(parent_part_idx, offset_io, world_vec);
    offset_io[0] = (s16)world_vec[0];
    offset_io[1] = (s16)world_vec[1];
    offset_io[2] = (s16)world_vec[2];
    SceneAnd_080(child_part_idx, offset_io, world_vec);
    out_vec->x = (s16)world_vec[0];
    out_vec->y = (s16)world_vec[1];
    out_vec->z = (s16)world_vec[2];
}

/* Steps a single signed joint angle toward target_val by turn_step, clearing aligned if moved. */
static s16 BhJavaRender_StepAngle(s16 current_val, s16 target_val, s16 turn_step, s32 *aligned) {
    s16 delta = (s16)(current_val - target_val);
    s16 neg_step = (s16)(-turn_step);

    if (delta < neg_step) {
        *aligned = FALSE;
        return (s16)(current_val + turn_step);
    }
    if (delta > turn_step) {
        *aligned = FALSE;
        return (s16)(current_val - turn_step);
    }
    return current_val;
}

/* Updates either the left or right articulated pod arm, folding when the parent enters lock-on. */
static void BhJavaRender_UpdatePodArm(
    u8 actor_idx,
    s16 render_x,
    s16 fold_yaw,
    const u32 *left_offset_src,
    const u32 *right_offset_src
) {
    const BhJavaRenderActor *actors = BhJavaRender_GetActors();
    Vec3s left_offset = BhJavaRender_LoadOffsetVec(left_offset_src);
    Vec3s right_offset = BhJavaRender_LoadOffsetVec(right_offset_src);
    u8 parent_idx = actors[actor_idx].parent_idx;
    const BhJavaRenderActor *parent = &actors[parent_idx];

    SceneAnd_081(
        (s32)actor_idx,
        render_x,
        BH_JAVA_RENDER_POD_RENDER_Y,
        BH_JAVA_RENDER_POD_RENDER_Z
    );
    if ((parent->fx_slot != 0U) && (parent->phase_timer < BH_JAVA_RENDER_POD_HOLD_TIMER)) {
        Java_Task_088(
            actor_idx,
            fold_yaw,
            BH_JAVA_RENDER_POD_FOLD_PITCH,
            BH_JAVA_RENDER_POD_FOLD_ROLL
        );
        return;
    }
    Java_Task_090(actor_idx, &left_offset.x, &right_offset.x);
}

void Java_Task_084(u8 actor_idx) {
    BhJavaRenderActor *actors = BhJavaRender_GetActors();
    BhJavaRenderPart *parts = BhJavaRender_GetParts();
    BhJavaRenderActorType *actor_types = BhJavaRender_GetActorTypes();
    Vec3s offset_a = BhJavaRender_LoadOffsetVec(&gJavaData_0020);
    Vec3s offset_b = BhJavaRender_LoadOffsetVec(&gJavaData_0021);
    BhJavaRenderActor *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    u8 parent_idx = actor->parent_idx;
    const BhJavaRenderActor *parent;
    const BhJavaRenderActor *grandparent;
    s8 part_a_idx;
    s8 part_b_idx;
    s8 part_c_idx;
    BhJavaRenderPart *part_a;
    BhJavaRenderPart *part_b;
    u32 parent_flags;

    SceneAnd_081((s32)actor_idx, 0, BH_JAVA_RENDER_WING_RENDER_Y, BH_JAVA_RENDER_WING_RENDER_Z);
    parent = &actors[parent_idx];
    part_a_idx = parts[actor->root_part_idx].child_idx;
    part_a = &parts[part_a_idx];
    part_b_idx = part_a->sibling_idx;
    grandparent = &actors[parent->parent_idx];
    part_b = &parts[part_b_idx];
    part_c_idx = part_b->sibling_idx;

    CameraAnd_037(actor_idx, (s16)part_a_idx, BH_JAVA_RENDER_ANGLE_OCTANT);
    parent_flags = parent->flags;
    if ((parent_flags & BH_JAVA_RENDER_FLAG_BIT_8000) != 0U) {
        u16 wing_angle = (u16)((gBhState_0017 * BH_JAVA_RENDER_WING_RATE) & 0xFFFFU);
        f64 wing_wave = (((f64)(f32)coss(wing_angle) / BH_JAVA_RENDER_FIXED16_SCALE) + 1.0) *
                        BH_JAVA_RENDER_WING_AMPLITUDE;

        part_b->rot_z = (u16)(u32)(BH_JAVA_RENDER_U16_MAX_F64 - wing_wave);
        parts[part_c_idx].rot_z = (u16)(u32)wing_wave;
        parent_flags = parent->flags;
    }

    if (((parent_flags & BH_JAVA_RENDER_FLAG_BIT_6000) == BH_JAVA_RENDER_FLAG_BIT_6000) &&
        ((grandparent->flags & BH_JAVA_RENDER_FLAG_BIT_1000) == 0U)) {
        if (actor->timer != 0) {
            actor->timer = (s16)(actor->timer - 1);
            return;
        }
        if ((CameraAnd_016(actor_idx, (u8)part_a_idx, BH_JAVA_RENDER_SIGHT_CONE) != 0) &&
            ((grandparent->flags & BH_JAVA_RENDER_FLAG_BIT_2000) == 0U)) {
            s32 world_a[3];
            s32 world_b[3];
            BhJavaRenderActorType *type_info = &actor_types[type_id];

            SceneAnd_080(part_a_idx, &offset_a.x, world_a);
            SceneAnd_080(part_a_idx, &offset_b.x, world_b);
            type_info->target_offset.x = (s16)world_a[0];
            type_info->target_offset.y = (s16)world_a[1];
            type_info->target_offset.z = (s16)world_a[2];
            type_info->probe_offset.x = (s16)world_b[0];
            type_info->probe_offset.y = (s16)world_b[1];
            type_info->probe_offset.z = (s16)world_b[2];

            CameraAnd_043(actor_idx, 0, (s16)(CameraAnd_044(0x200, 0x10U) - (s16)part_a->rot_z));
            actor->timer = 0;
            CameraAnd_043(actor_idx, 1, (s16)(CameraAnd_044(0x200, 0x10U) - (s16)part_a->rot_z));
            actor->timer = 1;
        }
    }
}

void Java_Task_085(s32 actor_idx_raw) {
    u8 actor_idx = (u8)((u32)actor_idx_raw & BH_JAVA_RENDER_ACTOR_MASK);

    SceneAnd_081((s32)actor_idx, 0, BH_JAVA_RENDER_WING_RENDER_Y, BH_JAVA_RENDER_WING_RENDER_Z);
}

void Java_Task_086(u8 actor_idx) {
    BhJavaRenderActor *actor = &BhJavaRender_GetActors()[actor_idx];
    BhJavaRenderPart *parts = BhJavaRender_GetParts();
    BhJavaRenderPart *spin_part;
    u32 flags;
    s32 target_rate;

    SceneAnd_081((s32)actor_idx, 0, BH_JAVA_RENDER_SPIN_RENDER_Y, BH_JAVA_RENDER_SPIN_RENDER_Z);
    spin_part = &parts[(u8)actor->root_part_idx];
    spin_part->rot_x = (u16)(spin_part->rot_x + (u16)actor->phase_timer);

    flags = actor->flags;
    target_rate = ((flags & BH_JAVA_RENDER_FLAG_BIT_1000) != 0U)
                      ? BH_JAVA_RENDER_SPIN_RATE_FAST
                      : BH_JAVA_RENDER_SPIN_RATE_BASE;

    if ((flags & BH_JAVA_RENDER_FLAG_BIT_2000) != 0U) {
        actor->timer = 0;
        WaveAnd_062(actor_idx, 0x25C);
        CameraAnd_042(actor_idx, 0, CameraAnd_044(0x100, (u32)actor->step_index));
        if (actor->anim_phase != 0U) {
            actor->anim_phase = (u8)(actor->anim_phase - 1U);
        } else {
            actor->flags &= ~BH_JAVA_RENDER_FLAG_BIT_2000;
        }
    }

    if (actor->phase_timer < target_rate) {
        actor->phase_timer = (s16)(actor->phase_timer + BH_JAVA_RENDER_SPIN_RAMP_STEP);
    } else if (actor->phase_timer > target_rate) {
        actor->phase_timer = (s16)(actor->phase_timer - BH_JAVA_RENDER_SPIN_RAMP_STEP);
    }
}

void Java_Task_087(s32 actor_idx_raw) {
    u8 actor_idx = (u8)((u32)actor_idx_raw & BH_JAVA_RENDER_ACTOR_MASK);
    BhJavaRenderActor *actor = &BhJavaRender_GetActors()[actor_idx];

    actor->charge_rate = BH_JAVA_RENDER_SPIN_RATE_BASE;
    SceneAnd_081((s32)actor_idx, 0, BH_JAVA_RENDER_SPIN_RENDER_Y, BH_JAVA_RENDER_SPIN_RENDER_Z);
}

void Java_Task_088(u8 actor_idx, s16 yaw_err, s16 pitch_err, s16 roll_err) {
    BhJavaRenderActor *actor = &BhJavaRender_GetActors()[actor_idx];
    BhJavaRenderPart *parts = BhJavaRender_GetParts();
    const BhJavaRenderActorType *actor_types = BhJavaRender_GetActorTypes();
    s8 part_a_idx = parts[actor->root_part_idx].child_idx;
    BhJavaRenderPart *part_a = &parts[part_a_idx];
    BhJavaRenderPart *part_b = &parts[part_a->child_idx];
    s16 turn_step = actor_types[actor->type_id].turn_step;
    s16 neg_step = (s16)(-turn_step);
    s16 rot_a = (s16)part_a->rot_z;
    s16 rot_b = (s16)part_b->rot_z;
    s16 yaw_delta = (s16)(rot_a + rot_b + yaw_err);
    s32 aligned = FALSE;

    actor->flags &= ~BH_JAVA_RENDER_FLAG_BIT_8000;
    if (yaw_delta < neg_step) {
        if (rot_a < BH_JAVA_RENDER_PART_Z_LIMIT) {
            part_a->rot_z = (u16)(rot_a + turn_step);
        }
        if ((s16)part_b->rot_z < BH_JAVA_RENDER_CHILD_Z_LIMIT) {
            part_b->rot_z = (u16)((s16)part_b->rot_z + turn_step);
        }
    } else if (yaw_delta > turn_step) {
        if (rot_a >= -(BH_JAVA_RENDER_PART_Z_LIMIT - 1)) {
            part_a->rot_z = (u16)(rot_a - turn_step);
        }
        if ((s16)part_b->rot_z >= -(BH_JAVA_RENDER_CHILD_Z_LIMIT - 1)) {
            part_b->rot_z = (u16)((s16)part_b->rot_z - turn_step);
        }
    } else {
        aligned = TRUE;
    }

    part_b->rot_y = (u16)BhJavaRender_StepAngle((s16)part_b->rot_y, pitch_err, turn_step, &aligned);
    actor->rot_y = BhJavaRender_StepAngle(actor->rot_y, roll_err, turn_step, &aligned);
    if (aligned) {
        actor->flags |= BH_JAVA_RENDER_FLAG_BIT_8000;
    }
}

void Java_Task_089(u8 actor_idx) {
    BhJavaRenderActor *actor = &BhJavaRender_GetActors()[actor_idx];
    BhJavaRenderPart *parts = BhJavaRender_GetParts();
    const BhJavaRenderPlayer *player = BhJavaRender_GetPlayer();
    s8 part_a_idx = parts[actor->root_part_idx].child_idx;
    s8 part_b_idx = parts[part_a_idx].child_idx;
    s32 local_offset[3];
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s16 dx;
    s16 dz;
    s16 yaw_err;
    f32 horiz_dist;
    s32 dy;
    s16 pitch_err;

    SceneAnd_080(part_a_idx, &parts[part_b_idx].pos_x, local_offset);
    WeaponsAnd_070(
        &actor->pos_x,
        (s16)local_offset[0],
        (s16)local_offset[1],
        (s16)local_offset[2],
        &world_x,
        &world_y,
        &world_z
    );

    dx = (s16)(player->pos_x - world_x);
    dz = (s16)(player->pos_z - world_z);
    yaw_err = (s16)(Core_Routine_035((f32)dx, (f32)dz) - actor->yaw);
    horiz_dist = sqrtf((f32)((dx * dx) + (dz * dz)));
    dy = (actor->pos_y + local_offset[1]) - player->pos_y;
    pitch_err = (s16)((s16)((Core_Routine_035(horiz_dist, (f32)dy) - gBhState_0001) -
                            BH_JAVA_RENDER_ANGLE_OCTANT) / 2);

    if (pitch_err < BH_JAVA_RENDER_PITCH_MIN) {
        pitch_err = BH_JAVA_RENDER_PITCH_MIN;
    } else if (pitch_err > BH_JAVA_RENDER_PITCH_MAX) {
        pitch_err = BH_JAVA_RENDER_PITCH_MAX;
    }

    Java_Task_088(actor_idx, yaw_err, pitch_err, 0);
}

void Java_Task_090(u8 actor_idx, s16 *left_offset, s16 *right_offset) {
    BhJavaRenderActor *actors = BhJavaRender_GetActors();
    BhJavaRenderPart *parts = BhJavaRender_GetParts();
    BhJavaRenderActorType *actor_types = BhJavaRender_GetActorTypes();
    BhJavaRenderActor *actor = &actors[actor_idx];
    u32 flags = actor->flags;
    u8 type_id = actor->type_id;
    s8 part_a_idx = parts[actor->root_part_idx].child_idx;
    BhJavaRenderPart *part_a = &parts[part_a_idx];
    s8 part_b_idx = part_a->child_idx;
    BhJavaRenderPart *part_b = &parts[part_b_idx];

    if ((flags & BH_JAVA_RENDER_FLAG_BIT_2000) != 0U) {
        Java_Task_089(actor_idx);
        if (actor->timer != 0) {
            actor->timer = (s16)(actor->timer - 1);
            return;
        }
        if ((actor->flags & BH_JAVA_RENDER_FLAG_BIT_8000) != 0U) {
            BhJavaRenderActorType *type_info = &actor_types[type_id];
            s16 rot_sum = (s16)((s16)part_b->rot_z + (s16)part_a->rot_z);

            BhJavaRender_TransformPartPair(part_a_idx, part_b_idx, left_offset, &type_info->target_offset);
            BhJavaRender_TransformPartPair(part_a_idx, part_b_idx, right_offset, &type_info->probe_offset);

            CameraAnd_043(actor_idx, 0, (s16)(CameraAnd_044(0x80, 0x10U) - rot_sum));
            actor->timer = 0;
            CameraAnd_043(actor_idx, 1, (s16)(CameraAnd_044(0x80, 0x10U) - rot_sum));
            actor->flags &= ~BH_JAVA_RENDER_FLAG_BIT_2000;
        }
        return;
    }

    if ((actors[actor->parent_idx].flags & BH_JAVA_RENDER_FLAG_BIT_8000) != 0U) {
        actor->flags = flags | BH_JAVA_RENDER_FLAG_BIT_2000;
        actor->timer = 5;
        part_b->anim_active = 0;
        part_a->anim_active = 0;
    }
    CameraAnd_071((s32)actor_idx, (s16)part_b_idx, 0x5DC, 0x9C4, 0, -0x3E8, 0x7D0, 0x14, 0x1E);
    CameraAnd_071((s32)actor_idx, (s16)part_a_idx, 0x3E8, 0x7D0, 0, -0x5DC, 0xBB8, 0x14, 0x1E);
}

void Java_Task_091(u8 actor_idx) {
    BhJavaRender_UpdatePodArm(
        actor_idx,
        -BH_JAVA_RENDER_POD_RENDER_X,
        BH_JAVA_RENDER_POD_FOLD_YAW,
        &gJavaData_0022,
        &gJavaData_0023
    );
}

void Java_Task_092(s32 actor_idx_raw) {
    u8 actor_idx = (u8)((u32)actor_idx_raw & BH_JAVA_RENDER_ACTOR_MASK);

    SceneAnd_081(
        (s32)actor_idx,
        -BH_JAVA_RENDER_POD_RENDER_X,
        BH_JAVA_RENDER_POD_RENDER_Y,
        BH_JAVA_RENDER_POD_RENDER_Z
    );
}

void Java_Task_093(u8 actor_idx) {
    BhJavaRender_UpdatePodArm(
        actor_idx,
        BH_JAVA_RENDER_POD_RENDER_X,
        -BH_JAVA_RENDER_POD_FOLD_YAW,
        &gJavaData_0024,
        &gJavaData_0025
    );
}

void Java_Task_094(s32 actor_idx_raw) {
    u8 actor_idx = (u8)((u32)actor_idx_raw & BH_JAVA_RENDER_ACTOR_MASK);

    SceneAnd_081(
        (s32)actor_idx,
        BH_JAVA_RENDER_POD_RENDER_X,
        BH_JAVA_RENDER_POD_RENDER_Y,
        BH_JAVA_RENDER_POD_RENDER_Z
    );
}

void Java_Task_095(u8 actor_idx, void *init_ptr) {
    BhJavaRenderActor *actors = BhJavaRender_GetActors();
    BhJavaRenderActorType *actor_types = BhJavaRender_GetActorTypes();
    const void *template_raw = &gJavaData_0026;
    const BhJavaRenderActorType *template_type = template_raw;
    BhJavaRenderActor *actor = &actors[actor_idx];
    BhJavaRenderActorType *actor_type = &actor_types[actor->type_id];
    BhJavaRenderActor *parent = &actors[actor->parent_idx];
    BhJavaRenderAddrConv conv = { 0 };

    *actor_type = *template_type;
    actor->flags = BH_JAVA_RENDER_FLAG_INIT_SPAWN;
    actor->health = (s16)actor_type->max_health;

    conv.ptr = init_ptr;
    actor_type->owner_addr = (u32)conv.addr;
    parent->step_index = (u8)(parent->step_index + 1U);
}
