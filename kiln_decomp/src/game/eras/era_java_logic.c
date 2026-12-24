/* Java era enemy and boss logic tasks handling airborne steering, weapon/camera triggers, twin-limb death bursts, and falling impacts. */
#include "game_api.h"
#include "eras/era_java_logic.h"

STATIC_ASSERT(sizeof(EraJavaLogicBhJavaActor) == 0x50, "BhJavaActor must be 0x50 bytes");
STATIC_ASSERT(offsetof(EraJavaLogicBhJavaActor, type_id) == 0x1A, "BhJavaActor.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(EraJavaLogicBhJavaActor, flags) == 0x20, "BhJavaActor.flags must be at 0x20");
STATIC_ASSERT(offsetof(EraJavaLogicBhJavaActor, state_timer) == 0x2C, "BhJavaActor.state_timer must be at 0x2C");
STATIC_ASSERT(sizeof(EraJavaLogicBhJavaGroupSlot) == 0x50, "BhJavaGroupSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraJavaLogicBhJavaPart) == 0x10, "BhJavaPart must be 0x10 bytes");
STATIC_ASSERT(offsetof(EraJavaLogicBhJavaPart, child_idx) == 0x0C, "BhJavaPart.child_idx must be at 0x0C");
STATIC_ASSERT(sizeof(EraJavaLogicBhJavaActorType) == 0x68, "BhJavaActorType must be 0x68 bytes");
STATIC_ASSERT(offsetof(EraJavaLogicBhJavaActorType, flags_54) == 0x54, "BhJavaActorType.flags_54 must be at 0x54");
STATIC_ASSERT(sizeof(EraJavaLogicBhJavaDebrisInfo) == 0x68, "BhJavaDebrisInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhJavaTypeWork14) == 0x68, "BhJavaTypeWork14 must be 0x68 bytes");

/* Returns the 0x50-byte actor table base pointer from gBhState_0007 without pointer casts. */
static EraJavaLogicBhJavaActor *Java_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the group-controller slot view of gBhState_0007 without pointer casts. */
static EraJavaLogicBhJavaGroupSlot *Java_GetGroupSlots(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static EraJavaLogicBhJavaPart *Java_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static EraJavaLogicBhJavaActorType *Java_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the debris scale table base pointer from gArenaWork_0011 without pointer casts. */
static EraJavaLogicBhJavaDebrisInfo *Java_GetDebrisTypes(void) {
    void *raw = &gArenaWork_0011;

    return raw;
}

/* Returns the archetype auxiliary table base pointer from gArenaWork_0014 without pointer casts. */
static BhJavaTypeWork14 *Java_GetTypeWork14(void) {
    void *raw = &gArenaWork_0014;

    return raw;
}

/* Calls CameraAnd_069 and returns its resolved part transform pointer. */
static void *Java_FindNodePtr(u8 actor_idx, s16 part_idx) {
    void *fn_raw = CameraAnd_069;
    BhJavaFindNodePtrFn find_fn = fn_raw;

    return find_fn(actor_idx, part_idx);
}

/* Calls CameraAnd_076 with its full 5-argument signature. */
static void Java_SetCameraMode(u8 actor_idx, s32 param_a, s32 param_b, s32 param_c, s32 param_d) {
    void *fn_raw = CameraAnd_076;
    BhJavaCameraModeFn mode_fn = fn_raw;

    mode_fn(actor_idx, param_a, param_b, param_c, param_d);
}

/* Shared handler for twin-limb actors (Java_Task_100 and Java_Task_101) parameterized by parent flag bit. */
static void Java_UpdateTwinLimb(u8 actor_idx, u32 parent_flag_mask) {
    EraJavaLogicBhJavaActor *actors = Java_GetActors();
    EraJavaLogicBhJavaActor *actor = &actors[actor_idx];
    s16 type_id = (s16)actor->type_id;

    if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
        EraJavaLogicBhJavaActor *parent = &actors[actor->parent_idx];

        if ((parent->flags & parent_flag_mask) != 0U) {
            const EraJavaLogicBhJavaGroupSlot *group = &Java_GetGroupSlots()[parent->parent_idx];
            u8 linked_idx = group->sub_actors[0];

            actors[linked_idx].flags &= ~BH_JAVA_FLAG_LINKED_CHILD;
        }
        WaveAnd_062(actor_idx, BH_JAVA_WAVE_0011);
        WorldGrid_017((s32)actor_idx, BH_JAVA_GRID_MODE_2);
        parent->state_timer = (s16)(parent->state_timer + BH_JAVA_TIMER_STAGE_STEP);
        actor->state_timer = BH_JAVA_TIMER_STAGE_2;
        return;
    }

    if (actor->state_timer == BH_JAVA_TIMER_STAGE_1) {
        const EraJavaLogicBhJavaPart *parts = Java_GetParts();
        const EraJavaLogicBhJavaDebrisInfo *debris_types = Java_GetDebrisTypes();
        s8 child_idx = parts[actor->part_root].child_idx;
        s8 grandchild_idx = parts[child_idx].child_idx;
        void *node_ptr = Java_FindNodePtr(actor_idx, (s16)grandchild_idx);

        Java_Task_095(actor_idx, node_ptr);
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            debris_types[type_id].debris_scale,
            BH_JAVA_DEBRIS_KIND_0
        );
        HudAnd_011(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            0,
            BH_JAVA_HUD_SPREAD_POS,
            0,
            BH_JAVA_HUD_SCALE_100,
            BH_JAVA_HUD_LIFE_255,
            BH_JAVA_HUD_COUNT_20,
            BH_JAVA_HUD_SPEED_10,
            BH_JAVA_HUD_COLOR_255,
            BH_JAVA_HUD_COLOR_255,
            0U
        );
        HudAnd_011(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            0,
            BH_JAVA_HUD_SPREAD_NEG,
            0,
            BH_JAVA_HUD_SCALE_100,
            BH_JAVA_HUD_LIFE_255,
            BH_JAVA_HUD_COUNT_20,
            BH_JAVA_HUD_SPEED_10,
            BH_JAVA_HUD_COLOR_255,
            BH_JAVA_HUD_COLOR_255,
            0U
        );
    }
}

void Java_Task_096(s32 actor_arg) {
    u8 actor_idx = (u8)((u32)actor_arg & BH_JAVA_ACTOR_INDEX_MASK);
    EraJavaLogicBhJavaActor *actors = Java_GetActors();
    EraJavaLogicBhJavaActor *actor = &actors[actor_idx];
    u32 flags = actor->flags;
    u8 parent_idx = actor->parent_idx;
    u8 type_id = actor->type_id;
    EraJavaLogicBhJavaActorType *actor_types;
    EraJavaLogicBhJavaActor *parent;
    s32 min_y;

    if ((flags & BH_JAVA_FLAG_AIRBORNE) != 0U) {
        s32 lane = (s32)actor_idx % BH_JAVA_AIRBORNE_LANE_MOD;

        actor->yaw = (s16)((actor->yaw + (lane * BH_JAVA_AIRBORNE_YAW_STEP)) - BH_JAVA_AIRBORNE_YAW_BIAS);
        actor->rot_z = (s16)(actor->rot_z + (lane * BH_JAVA_AIRBORNE_ROLL_STEP) + BH_JAVA_AIRBORNE_ROLL_BIAS);
        return;
    }

    actor_types = Java_GetActorTypes();
    parent = &actors[parent_idx];
    actor_types[type_id].flags_54 |= BH_JAVA_TYPE_FLAG_0004;

    if (parent->slot_24 != 0U) {
        s16 parent_timer = parent->state_timer;

        if (parent_timer == BH_JAVA_PARENT_TIMER_SET_ALT) {
            actor->flags = flags | BH_JAVA_FLAG_ALT_CLOSE;
        } else if (parent_timer == BH_JAVA_PARENT_TIMER_CLR_CLOSE) {
            actor->flags = flags & ~BH_JAVA_FLAG_CLOSE_RANGE;
        }

        if (parent->state_timer > BH_JAVA_PARENT_TIMER_GRID_MAX) {
            SceneAnd_058(actor_idx);
        } else {
            WorldGrid_057(actor_idx);
        }
    } else {
        SceneAnd_058(actor_idx);
    }

    SceneAnd_056(actor_idx, BH_JAVA_SCENE_RANGE_MIN, BH_JAVA_SCENE_RANGE_MAX);
    BuildingsAnd_026(actor_idx, BH_JAVA_BUILDING_RADIUS);

    min_y = (PlayerControl_012(actor->pos_x, actor->pos_z) >> 8) + BH_JAVA_FLOOR_CLEARANCE;
    if ((s32)actor->pos_y < min_y) {
        actor->pos_y = (s16)min_y;
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
        return;
    }

    if (CameraAnd_014(actor_idx, BH_JAVA_CAM_RANGE_LIMIT) != 0) {
        CameraAnd_045(actor_idx, 0, BH_JAVA_CAM_EFFECT_PARAM);
        actor->cooldown = 0;
        CameraAnd_045(actor_idx, 1, BH_JAVA_CAM_EFFECT_PARAM);
        actor->cooldown = BH_JAVA_COOLDOWN_RELOAD;
    }
}

void Java_Task_097(s32 actor_arg) {
    u8 actor_idx = (u8)((u32)actor_arg & BH_JAVA_ACTOR_INDEX_MASK);
    EraJavaLogicBhJavaActor *actor = &Java_GetActors()[actor_idx];

    if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
        WeaponsAnd_079();
        SceneAnd_078();
        actor->state_timer = BH_JAVA_TIMER_BURST_DELAY;
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, gArenaWork_0059, BH_JAVA_DEBRIS_KIND_8);
        return;
    }

    SceneAnd_090((s32)actor_idx);
}

void Java_Task_098(u8 actor_idx) {
    EraJavaLogicBhJavaActor *actors = Java_GetActors();
    EraJavaLogicBhJavaActor *actor = &actors[actor_idx];

    if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
        EraJavaLogicBhJavaActor *parent = &actors[actor->parent_idx];

        parent->attack_counter = (u8)(parent->attack_counter - 1U);
        WaveAnd_062(actor_idx, BH_JAVA_WAVE_000F);
    }

    CameraAnd_083(actor_idx);
}

void Java_Task_099(u8 actor_idx) {
    EraJavaLogicBhJavaActor *actors = Java_GetActors();
    EraJavaLogicBhJavaActor *actor = &actors[actor_idx];

    if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
        WaveAnd_062(actor_idx, BH_JAVA_WAVE_0011);
    }

    if (actor->state_timer == BH_JAVA_TIMER_STAGE_1) {
        EraJavaLogicBhJavaActor *parent = &actors[actor->parent_idx];
        BhJavaTypeWork14 *type_work14 = Java_GetTypeWork14();

        parent->flags &= ~BH_JAVA_FLAG_WATER_ALT;
        type_work14[parent->type_id].value_00 = BH_JAVA_TYPE_WORK14_VALUE;
    }

    Java_SetCameraMode(
        actor_idx,
        BH_JAVA_CAM_DIST_20,
        BH_JAVA_CAM_MODE_3,
        BH_JAVA_CAM_PARAM_7,
        BH_JAVA_CAM_FLAG_1
    );
}

void Java_Task_100(u8 actor_idx) {
    Java_UpdateTwinLimb(actor_idx, BH_JAVA_FLAG_LIMB_B);
}

void Java_Task_101(u8 actor_idx) {
    Java_UpdateTwinLimb(actor_idx, BH_JAVA_FLAG_LIMB_A);
}

void Java_Task_102(s32 actor_arg) {
    u8 actor_idx = (u8)((u32)actor_arg & BH_JAVA_ACTOR_INDEX_MASK);
    EraJavaLogicBhJavaActor *actors = Java_GetActors();
    EraJavaLogicBhJavaActor *actor = &actors[actor_idx];
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    s32 ground_y;

    if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
        EraJavaLogicBhJavaActor *parent = &actors[actor->parent_idx];
        const EraJavaLogicBhJavaGroupSlot *group = &Java_GetGroupSlots()[parent->parent_idx];
        u8 child_a = group->sub_actors[1];
        u8 child_b = group->sub_actors[2];

        HudAnd_070(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            BH_JAVA_HUD70_RADIUS,
            BH_JAVA_HUD70_R,
            BH_JAVA_HUD70_G,
            BH_JAVA_HUD70_B
        );
        actor->state_timer = (s16)((Core_Routine_037() % BH_JAVA_FALL_TIMER_MOD) + BH_JAVA_FALL_TIMER_BASE);
        parent->flags &= ~BH_JAVA_FLAG_ACTIVE_1000;
        actors[child_a].flags &= ~BH_JAVA_FLAG_LINKED_CHILD;
        actors[child_b].flags &= ~BH_JAVA_FLAG_LINKED_CHILD;
        return;
    }

    pos_x = actor->pos_x;
    pos_y = actor->pos_y;
    pos_z = actor->pos_z;
    ground_y = PlayerControl_012(pos_x, pos_z) >> 8;

    if (ground_y < (s32)pos_y) {
        actor->pos_y = (s16)(actor->pos_y - BH_JAVA_FALL_STEP_Y);
        if (ground_y >= (s32)actor->pos_y) {
            actor->pos_y = (s16)ground_y;
            HudAnd_044(
                BH_JAVA_IMPACT_PARAM_A,
                BH_JAVA_IMPACT_PARAM_B,
                BH_JAVA_IMPACT_PARAM_C,
                pos_x,
                pos_y,
                pos_z
            );
        }
    } else if ((Core_Routine_037() % BH_JAVA_SPARK_CHANCE_MOD) == 0) {
        s32 radius = (Core_Routine_037() % BH_JAVA_SPARK_RADIUS_MOD) + BH_JAVA_SPARK_RADIUS_BASE;
        f64 radius_d = (f64)radius;
        u16 sin_angle = (u16)((u32)(Core_Routine_037() % (s32)BH_JAVA_FIXED16_MASK) & BH_JAVA_FIXED16_MASK);
        s32 off_x = (s32)(((f64)(f32)sins(sin_angle) / BH_JAVA_FIXED16_SCALE) * radius_d);
        u16 cos_angle = (u16)((u32)(Core_Routine_037() % (s32)BH_JAVA_FIXED16_MASK) & BH_JAVA_FIXED16_MASK);
        s32 off_z = (s32)(-((f64)(f32)coss(cos_angle) / BH_JAVA_FIXED16_SCALE) * radius_d);

        HudAnd_078(
            pos_x,
            pos_y,
            pos_z,
            (s16)(pos_x + off_x),
            pos_y,
            (s16)(pos_z + off_z),
            BH_JAVA_SPARK_MODE_2
        );
    }

    if (actor->state_timer == BH_JAVA_TIMER_STAGE_1) {
        DestructiblesAnd_034(actor->pos_x, actor->pos_y, actor->pos_z, BH_JAVA_BLAST_RADIUS, BH_JAVA_DEBRIS_KIND_0, NULL);
    }
}
