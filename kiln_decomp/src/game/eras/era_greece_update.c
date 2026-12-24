/* Update routines for Greece era multi-part boss limbs, attachable appendages, and destruction sparks. */
#include "game_api.h"
#include "eras/era_greece_update.h"

STATIC_ASSERT(sizeof(EraGreeceUpdateBhGreeceColor3) == 3, "BhGreeceColor3 must be 3 bytes");
STATIC_ASSERT(sizeof(EraGreeceUpdateBhGreeceVec3s) == 6, "BhGreeceVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(EraGreeceUpdateBhGreeceActor) == 0x50, "BhGreeceActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraGreeceUpdateBhGreecePartNode) == 0x10, "BhGreecePartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraGreeceUpdateBhGreeceActorType) == 0x68, "BhGreeceActorType must be 0x68 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraGreeceUpdateBhGreeceActor *BhGreece_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static EraGreeceUpdateBhGreecePartNode *BhGreece_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static EraGreeceUpdateBhGreeceActorType *BhGreece_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the active player/vehicle entity pointed to by gBhState_0019 without pointer casts. */
static EraGreeceUpdateBhGreecePlayerView *BhGreece_GetActivePlayer(void) {
    BhGreeceAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Computes the horizontal Chebyshev distance max(|dx|, |dz|) from actor to the active player. */
static s32 BhGreece_CalcPlayerChebyshevDist(const EraGreeceUpdateBhGreeceActor *actor) {
    const EraGreeceUpdateBhGreecePlayerView *player = BhGreece_GetActivePlayer();
    s32 dx = player->pos_x - actor->pos_x;
    s32 dz = player->pos_z - actor->pos_z;
    s32 abs_dx = (dx < 0) ? -dx : dx;
    s32 abs_dz = (dz < 0) ? -dz : dz;

    return (abs_dz < abs_dx) ? abs_dx : abs_dz;
}

/* Periodically triggers a limb attack flag when the player is within range and the parent allows it. */
static void BhGreece_TryTriggerLimbAttack(
    EraGreeceUpdateBhGreeceActor *actor,
    const EraGreeceUpdateBhGreeceActor *parent,
    s32 max_range,
    u32 trigger_flag
) {
    if ((Core_Routine_037() % BH_GREECE_ATTACK_CHANCE_MOD) != 0) {
        return;
    }

    if ((BhGreece_CalcPlayerChebyshevDist(actor) < max_range) &&
        ((parent->collision_flags & BH_GREECE_COLLISION_FLAG_80) == 0U)) {
        actor->phase_substate = 0U;
        actor->flags |= trigger_flag;
    }
}

/* Updates a single-mode limb slot with scene alignment, part reset, and proximity attack trigger. */
static void BhGreece_UpdatePrimaryLimb(
    u8 actor_idx,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z,
    void *anim_primary,
    void *anim_secondary
) {
    EraGreeceUpdateBhGreeceActor *actors = BhGreece_GetActors();
    EraGreeceUpdateBhGreeceActor *actor = &actors[actor_idx];
    EraGreeceUpdateBhGreecePartNode *parts = BhGreece_GetParts();
    u8 parent_idx = actor->parent_idx;

    SceneAnd_081((s32)actor_idx, offset_x, offset_y, offset_z);
    parts[actor->root_part_idx].pos_z = BH_GREECE_PART_POS_Z_RESET;

    if (Greece_Task_047(actor_idx, anim_primary, anim_secondary) == 0) {
        BhGreece_TryTriggerLimbAttack(actor, &actors[parent_idx], BH_GREECE_RANGE_NEAR, BH_GREECE_FLAG_BIT_1000);
    }
}

/* Updates a two-stage limb slot whose animation table and trigger flag depend on a parent state bit. */
static void BhGreece_UpdateStagedLimb(
    u8 actor_idx,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z,
    u32 parent_stage_bit,
    void *anim_stage_a,
    void *anim_stage_b,
    void *anim_shared
) {
    EraGreeceUpdateBhGreeceActor *actors = BhGreece_GetActors();
    EraGreeceUpdateBhGreeceActor *actor = &actors[actor_idx];
    EraGreeceUpdateBhGreecePartNode *parts = BhGreece_GetParts();
    EraGreeceUpdateBhGreeceActor *parent = &actors[actor->parent_idx];
    s32 task_result;
    s32 trigger_range;
    u32 trigger_flag;

    SceneAnd_081((s32)actor_idx, offset_x, offset_y, offset_z);
    parts[actor->root_part_idx].pos_z = BH_GREECE_PART_POS_Z_RESET;

    if ((parent->flags & parent_stage_bit) != parent_stage_bit) {
        task_result = Greece_Task_047(actor_idx, anim_stage_a, anim_shared);
        trigger_flag = BH_GREECE_FLAG_BIT_1000;
        trigger_range = BH_GREECE_RANGE_NEAR;
    } else {
        task_result = Greece_Task_047(actor_idx, anim_stage_b, anim_shared);
        trigger_flag = BH_GREECE_FLAG_BIT_4000;
        trigger_range = BH_GREECE_RANGE_FAR;
    }

    if (task_result == 0) {
        BhGreece_TryTriggerLimbAttack(actor, parent, trigger_range, trigger_flag);
    }
}

void Greece_Task_048(u8 actor_idx) {
    BhGreece_UpdatePrimaryLimb(actor_idx, -0xBB, 0x22, 0x147, &gGreeceData_0007, &gGreeceData_0008);
}

void Greece_Task_049(s32 actor_idx) {
    SceneAnd_081(actor_idx & 0xFF, -0xBB, 0x22, 0x147);
}

void Greece_Task_050(u8 actor_idx) {
    BhGreece_UpdateStagedLimb(
        actor_idx,
        -0x88,
        0x32,
        0xD4,
        BH_GREECE_FLAG_BIT_1000,
        &gGreeceData_0011,
        &gGreeceData_0013,
        &gGreeceData_0012
    );
}

void Greece_Task_051(s32 actor_idx) {
    SceneAnd_081(actor_idx & 0xFF, -0x88, 0x32, 0xD4);
}

void Greece_Task_052(u8 actor_idx) {
    BhGreece_UpdatePrimaryLimb(actor_idx, 0xBB, 0x24, 0x145, &gGreeceData_0009, &gGreeceData_0010);
}

void Greece_Task_053(s32 actor_idx) {
    SceneAnd_081(actor_idx & 0xFF, 0xBB, 0x24, 0x145);
}

void Greece_Task_054(u8 actor_idx) {
    BhGreece_UpdateStagedLimb(
        actor_idx,
        0x99,
        0x32,
        0xD4,
        BH_GREECE_FLAG_BIT_4000,
        &gGreeceData_0014,
        &gGreeceData_0016,
        &gGreeceData_0015
    );
}

void Greece_Task_055(s32 actor_idx) {
    SceneAnd_081(actor_idx & 0xFF, 0x99, 0x32, 0xD4);
}

void Greece_Task_056(s32 actor_idx, s32 blast_kind) {
    EraGreeceUpdateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx & 0xFF];
    EraGreeceUpdateBhGreecePartNode *parts = BhGreece_GetParts();
    EraGreeceUpdateBhGreeceActorType *actor_types = BhGreece_GetActorTypes();
    EraGreeceUpdateBhGreecePartNode *child_part;
    s32 world_x;
    s32 world_y;
    s32 world_z;

    if ((actor->flags & BH_GREECE_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    child_part = &parts[parts[actor->root_part_idx].child_idx];
    WeaponsAnd_070(
        &actor->pos_x,
        (s16)(child_part->pos_x / 2),
        (s16)(child_part->pos_y / 2),
        (s16)(child_part->pos_z / 2),
        &world_x,
        &world_y,
        &world_z
    );
    DestructiblesAnd_034(
        (s16)world_x,
        (s16)world_y,
        (s16)world_z,
        actor_types[actor->type_id].explosion_scale,
        (u8)blast_kind,
        NULL
    );
}

void Greece_Task_057(u8 actor_idx) {
    EraGreeceUpdateBhGreeceActor *actors = BhGreece_GetActors();
    EraGreeceUpdateBhGreeceActor *actor = &actors[actor_idx];
    EraGreeceUpdateBhGreecePartNode *parts = BhGreece_GetParts();
    EraGreeceUpdateBhGreeceActorType *actor_types = BhGreece_GetActorTypes();
    EraGreeceUpdateBhGreecePartNode *root_part = &parts[actor->root_part_idx];
    s16 child_part_idx = (s16)root_part->child_idx;
    void *find_node_raw = CameraAnd_069;
    BhGreeceFindNodePtrFn find_node_fn = find_node_raw;
    void *node_ptr = find_node_fn(actor_idx, child_part_idx);
    EraGreeceUpdateBhGreeceVec3s rot;
    s32 out_vec[3];
    s16 world_x;
    s16 world_y;
    s16 world_z;
    s16 fx_handle;
    EraGreeceUpdateBhGreeceActor *parent;
    EraGreeceUpdateBhGreeceActor *grandparent;

    rot.x = (s16)((root_part->rot_z - (u16)actor->yaw) + BH_GREECE_ANGLE_QUARTER);
    rot.y = 0;
    rot.z = (s16)root_part->rot_y;
    Render_Routine_008(&parts[child_part_idx], out_vec, &rot);

    world_x = (s16)(out_vec[0] + actor->pos_x);
    world_y = (s16)(out_vec[1] + actor->pos_y);
    world_z = (s16)(out_vec[2] + actor->pos_z);
    fx_handle = DestructiblesAnd_034(
        world_x,
        world_y,
        world_z,
        actor_types[actor->type_id].explosion_scale,
        0U,
        NULL
    );
    HudAnd_018(
        world_x,
        world_y,
        world_z,
        BH_GREECE_HUD_RADIUS,
        fx_handle,
        BH_GREECE_HUD_DURATION,
        node_ptr,
        1U
    );
    CameraAnd_065(child_part_idx);

    parent = &actors[actor->parent_idx];
    grandparent = &actors[parent->parent_idx];
    grandparent->flags |= BH_GREECE_FLAG_BIT_8000;
    parent->phase_timer = BH_GREECE_PARENT_PHASE_INIT;
    parent->timer = BH_GREECE_PARENT_TIMER_INIT;
    SceneAnd_082((s32)actor->parent_idx, (s32)BH_GREECE_FLAG_BIT_400000);
    actor->phase_timer = BH_GREECE_PHASE_TIMER_INIT;
    WaveAnd_062(actor_idx, BH_GREECE_DETACH_SFX_ID);
}

void Greece_Task_058(u8 actor_idx) {
    EraGreeceUpdateBhGreeceActor *actors = BhGreece_GetActors();
    EraGreeceUpdateBhGreeceActor *actor = &actors[actor_idx];
    EraGreeceUpdateBhGreecePartNode *parts = BhGreece_GetParts();
    EraGreeceUpdateBhGreeceActorType *actor_types = BhGreece_GetActorTypes();
    void *spark_offset_raw = &gGreeceData_0018;
    const EraGreeceUpdateBhGreeceVec3s *spark_offset_src = spark_offset_raw;
    EraGreeceUpdateBhGreeceVec3s spark_offset = *spark_offset_src;
    s16 root_part_idx = actor->root_part_idx;
    EraGreeceUpdateBhGreeceActor *parent;

    if ((actor->flags & BH_GREECE_FLAG_INITIALIZED) == 0U) {
        Greece_Task_057(actor_idx);
    }

    if (((u32)(actor_idx + gBhState_0017) % BH_GREECE_WORLD_GRID_PERIOD) == 0U) {
        EraGreeceUpdateBhGreecePartNode *root_part = &parts[root_part_idx];
        EraGreeceUpdateBhGreeceVec3s rot;
        s32 spark_pos[3];
        s32 spark_dir[3];

        rot.x = (s16)((root_part->rot_z - (u16)actor->yaw) + BH_GREECE_ANGLE_QUARTER);
        rot.y = 0;
        rot.z = (s16)root_part->rot_y;
        Render_Routine_008(&actor->local_offset, spark_pos, &rot);
        Render_Routine_008(&spark_offset, spark_dir, &rot);

        spark_pos[0] += actor->pos_x;
        spark_pos[1] += actor->pos_y;
        spark_pos[2] += actor->pos_z;

        if (((u32)gBhConst_0001 & BH_GREECE_SPARK_COLOR_MASK) != 0U) {
            u16 rand_dir_x = (u16)Core_Routine_037();
            u16 rand_dir_y = (u16)Core_Routine_037();
            u16 rand_dir_z = (u16)Core_Routine_037();
            u16 rand_speed = (u16)Core_Routine_037();
            u16 rand_life = (u16)Core_Routine_037();
            s32 scale = (Core_Routine_037() % BH_GREECE_SPARK_SCALE_RANGE) + BH_GREECE_SPARK_SCALE_BASE;
            void *colors_raw = &gGameData_0009;
            const EraGreeceUpdateBhGreeceColor3 *era_colors = colors_raw;
            const EraGreeceUpdateBhGreeceColor3 *color = &era_colors[gBhState_0004 - 1];

            HudAnd_033(
                (s16)spark_pos[0],
                (s16)spark_pos[1],
                (s16)spark_pos[2],
                (s8)((spark_dir[0] - ((s32)rand_dir_x % BH_GREECE_SPARK_RAND_RANGE)) + BH_GREECE_SPARK_RAND_BIAS),
                (s8)((spark_dir[1] - ((s32)rand_dir_y % BH_GREECE_SPARK_RAND_RANGE)) + BH_GREECE_SPARK_RAND_BIAS),
                (s8)((spark_dir[2] - ((s32)rand_dir_z % BH_GREECE_SPARK_RAND_RANGE)) + BH_GREECE_SPARK_RAND_BIAS),
                (u8)(((s32)rand_speed % BH_GREECE_SPARK_SPEED_RANGE) + BH_GREECE_SPARK_SPEED_BASE),
                BH_GREECE_SPARK_PARAM_8,
                (u8)(((s32)rand_life % BH_GREECE_SPARK_LIFE_RANGE) + BH_GREECE_SPARK_LIFE_BASE),
                (u8)scale,
                color->r,
                color->g,
                color->b,
                BH_GREECE_SPARK_ALPHA
            );
        }
    }

    WorldGrid_077((s32)actor_idx, root_part_idx, 4, &gGreeceData_0017);

    parent = &actors[actor->parent_idx];
    if ((((gArenaWork_0046 >= BH_GREECE_LIMB_DESTROY_COUNT_MIN) &&
          (actor->phase_timer < BH_GREECE_PHASE_TIMER_CAP)) ||
         ((parent->flags & BH_GREECE_FLAG_INITIALIZED) != 0U)) &&
        (actor->phase_timer >= BH_GREECE_PHASE_TIMER_READY)) {
        actor->phase_timer = BH_GREECE_PHASE_TIMER_DETACH;
    }

    if (actor->phase_timer == BH_GREECE_PHASE_TIMER_DETACH) {
        s32 world_x;
        s32 world_y;
        s32 world_z;

        WeaponsAnd_070(
            &actor->pos_x,
            (s16)(actor->local_offset.x / 2),
            (s16)(actor->local_offset.y / 2),
            (s16)(actor->local_offset.z / 2),
            &world_x,
            &world_y,
            &world_z
        );
        DestructiblesAnd_034(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            actor_types[actor->type_id].explosion_scale,
            BH_GREECE_BLAST_KIND,
            NULL
        );
        gArenaWork_0046 -= 1;
    }
}

void Greece_Task_059(u8 actor_idx) {
    EraGreeceUpdateBhGreeceActor *actor = &BhGreece_GetActors()[actor_idx];

    actor->local_offset.x = -0x8D;
    actor->local_offset.y = -7;
    actor->local_offset.z = 0x26;
    Greece_Task_058(actor_idx);
    SceneAnd_081((s32)actor_idx, -0xBB, 0x22, 0x147);
}
