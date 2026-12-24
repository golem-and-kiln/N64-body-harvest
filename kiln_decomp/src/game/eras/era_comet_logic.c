/* Comet era boss AI orchestration, multi-limb attack sequencing, barrage spawning, and joint attachment transforms. */
#include "game_api.h"
#include "eras/era_comet_logic.h"

STATIC_ASSERT(sizeof(EraCometLogicBhCometActor) == BH_COMET_ACTOR_STRIDE, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometLogicBhCometLinkedActor) == BH_COMET_ACTOR_STRIDE, "BhCometLinkedActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometLogicBhCometPartNode) == BH_COMET_PART_STRIDE, "BhCometPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraCometLogicBhCometActorTypeInfo) == BH_COMET_TYPE_STRIDE, "BhCometActorTypeInfo must be 0x68 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static EraCometLogicBhCometActor *BhComet_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the linked-slot view of gBhState_0007 without pointer casts. */
static EraCometLogicBhCometLinkedActor *BhComet_GetLinkedActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static EraCometLogicBhCometPartNode *BhComet_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static EraCometLogicBhCometActorTypeInfo *BhComet_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Converts the guest address in gBhState_0019 to a player view pointer without pointer casts. */
static BhCometPlayerView *BhComet_GetActivePlayer(void) {
    BhCometAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Copies a packed Vec3s constant from an opaque global symbol without pointer casts. */
static Vec3s BhComet_LoadVec3s(const void *src) {
    const Vec3s *vec = src;

    return *vec;
}

/* Calls WorldGrid_076 with its pointer-typed animation table parameter. */
static s8 BhComet_StepWorldGridAnim76(
    u8 actor_idx,
    u8 part_count,
    s32 end_frame,
    s16 *part_indices,
    const void *anim_table
) {
    void *fn_raw = WorldGrid_076;
    BhCometWorldGridStep76Fn step_fn = fn_raw;

    return step_fn((s32)actor_idx, part_count, end_frame, part_indices, anim_table);
}

/* Transforms a Vec3s offset sequentially through child_part and parent_part. */
static void BhComet_TransformPartPair(s8 child_part, s8 parent_part, const Vec3s *local_pos, Vec3s *out_pos) {
    Vec3s step = *local_pos;
    s32 world_vec[3];

    SceneAnd_080(child_part, &step.x, world_vec);
    step.x = (s16)world_vec[0];
    step.y = (s16)world_vec[1];
    step.z = (s16)world_vec[2];
    SceneAnd_080(parent_part, &step.x, world_vec);
    out_pos->x = (s16)world_vec[0];
    out_pos->y = (s16)world_vec[1];
    out_pos->z = (s16)world_vec[2];
}

/* Spawns a barrage impact/projectile at an angle-offset point if inside arena bounds. */
static void BhComet_TrySpawnBarrageShot(
    EraCometLogicBhCometActor *actor,
    u8 actor_idx,
    u16 angle,
    f64 cos_scale,
    u8 proj_kind
) {
    s32 off_x = (s32)(((f64)(f32)sins(angle) / BH_COMET_FIXED16_SCALE) * BH_COMET_BARRAGE_RADIUS);
    s32 off_z = (s32)(((f64)(f32)coss(angle) / BH_COMET_FIXED16_SCALE) * cos_scale);
    s16 spawn_x = (s16)(actor->pos_x + off_x);
    s32 spawn_z = actor->pos_z + off_z;

    if (Comet_Task_079(spawn_x, spawn_z) != 0) {
        TerrainCollision_075(spawn_x, (s16)spawn_z, proj_kind, actor_idx, 0);
        actor->attack_step = (u8)(actor->attack_step + 1U);
    }
}

s32 Comet_Task_096(u8 actor_idx, u8 linked_actor_idx) {
    EraCometLogicBhCometActor *actors = BhComet_GetActors();
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    s16 part_ids[3];
    s8 base_part = Comet_Task_077(actor_idx);
    s8 step;

    part_ids[0] = (s16)base_part;
    part_ids[1] = (s16)parts[base_part].child_idx;
    part_ids[2] = actors[linked_actor_idx].root_part_idx;

    step = BhComet_StepWorldGridAnim76(actor_idx, 3U, 4, part_ids, &gCometData_0031);
    if (step == BH_COMET_GRID_STEP_2) {
        Comet_Task_095(linked_actor_idx);
        actors[actor_idx].speed = (s16)(actors[actor_idx].speed - BH_COMET_SPEED_RECOIL);
    }
    if (step == BH_COMET_GRID_STEP_4) {
        return 0;
    }
    return 1;
}

s32 Comet_Task_097(u8 actor_idx) {
    EraCometLogicBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometLogicBhCometLinkedActor *linked = BhComet_GetLinkedActors();

    if (((gBhState_0017 % BH_COMET_TIMER_MOD_60) == 0U) ||
        (linked[actor->parent_idx].link_0 == BH_COMET_ACTOR_NONE)) {
        actor->cooldown = BH_COMET_COOLDOWN_20;
        return 1;
    }
    return 0;
}

void Comet_Task_098(u8 actor_idx) {
    EraCometLogicBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    EraCometLogicBhCometActorTypeInfo *actor_type = &BhComet_GetActorTypes()[actor->type_id];
    Vec3s local_a = BhComet_LoadVec3s(&gCometData_0041);
    Vec3s local_b = BhComet_LoadVec3s(&gCometData_0042);
    s8 base_part = Comet_Task_075(actor_idx);
    s8 child_part = parts[base_part].child_idx;

    BhComet_TransformPartPair(child_part, base_part, &local_a, &actor_type->target_offset);
    BhComet_TransformPartPair(child_part, base_part, &local_b, &actor_type->probe_offset);
}

void Comet_Task_099(u8 actor_idx) {
    EraCometLogicBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    s8 base_part = Comet_Task_075(actor_idx);
    s8 child_part = parts[base_part].child_idx;
    EraCometLogicBhCometPartNode *child_node = &parts[child_part];
    s16 target_yaw;

    Comet_Task_098(actor_idx);
    target_yaw = (s16)(CameraAnd_044(BH_COMET_CAM_LOOK_PARAM_A, BH_COMET_CAM_LOOK_PARAM_B) -
                       (s32)child_node->rot_z);
    if (CameraAnd_043(actor_idx, 0, target_yaw) != 0) {
        actor->cooldown = 0;
        target_yaw = (s16)(CameraAnd_044(BH_COMET_CAM_LOOK_PARAM_A, BH_COMET_CAM_LOOK_PARAM_B) -
                           (s32)child_node->rot_z);
        CameraAnd_043(actor_idx, 1, target_yaw);
        WaveAnd_062(actor_idx, BH_COMET_WAVE_BEAM_FIRE);
    }
}

s32 Comet_Task_100(u8 actor_idx) {
    EraCometLogicBhCometActor *actors = BhComet_GetActors();
    EraCometLogicBhCometLinkedActor *linked = BhComet_GetLinkedActors();
    EraCometLogicBhCometActor *actor = &actors[actor_idx];
    u8 linked_idx = linked[actor->parent_idx].link_0;

    Comet_Task_099(actor_idx);
    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }

    if (linked_idx != BH_COMET_ACTOR_NONE) {
        s16 linked_root = actors[linked_idx].root_part_idx;
        s8 step = WorldGrid_075(actor_idx, 1U, 3, &linked_root, &gCometData_0036);

        if (step == BH_COMET_GRID_STEP_2) {
            actor->cooldown = BH_COMET_COOLDOWN_100;
        }
        if (step == BH_COMET_GRID_STEP_3) {
            return 0;
        }
    }

    return 1;
}

void Comet_Task_101(u8 actor_idx) {
    EraCometLogicBhCometActor *actors = BhComet_GetActors();
    EraCometLogicBhCometLinkedActor *linked = BhComet_GetLinkedActors();
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    EraCometLogicBhCometActor *actor = &actors[actor_idx];
    EraCometLogicBhCometLinkedActor *parent = &linked[actor->parent_idx];
    u32 parent_flags;

    if ((parent->link_1 == BH_COMET_ACTOR_NONE) || (parent->link_2 == BH_COMET_ACTOR_NONE)) {
        parent->flags &= ~BH_COMET_FLAG_BARRAGE_ACTIVE;
        return;
    }

    parent_flags = parent->flags;
    if ((parent_flags & BH_COMET_FLAG_BARRAGE_ACTIVE) != 0U) {
        s8 part_0 = Comet_Task_075(actor_idx);
        s8 part_1 = parts[part_0].child_idx;
        s8 part_2 = parts[part_1].child_idx;
        s8 part_3 = parts[part_1].sibling_idx;
        s8 part_4 = parts[part_3].child_idx;
        s8 part_5 = parts[part_3].sibling_idx;
        s8 part_6 = parts[part_4].child_idx;
        s16 part_ids[7];
        s8 step;

        gArenaWork_0041 = 0;
        part_ids[0] = (s16)part_0;
        part_ids[1] = (s16)part_1;
        part_ids[2] = (s16)part_2;
        part_ids[3] = (s16)part_3;
        part_ids[4] = (s16)part_4;
        part_ids[5] = (s16)part_5;
        part_ids[6] = (s16)part_6;

        step = WorldGrid_075(actor_idx, 7U, 8, part_ids, &gCometData_0029);
        if (step == BH_COMET_GRID_STEP_1) {
            WaveAnd_062(actor_idx, BH_COMET_WAVE_BARRAGE);
            if (actor->attack_step == 0U) {
                s32 idx;

                switch ((s32)actor->barrage_phase) {
                case BH_COMET_BARRAGE_PAIR:
                    BhComet_TrySpawnBarrageShot(
                        actor, actor_idx, (u16)actor->yaw, -BH_COMET_BARRAGE_RADIUS, BH_COMET_PROJ_KIND_PAIR
                    );
                    BhComet_TrySpawnBarrageShot(
                        actor,
                        actor_idx,
                        (u16)(actor->yaw + BH_COMET_ANGLE_HALF),
                        -BH_COMET_BARRAGE_RADIUS,
                        BH_COMET_PROJ_KIND_PAIR
                    );
                    actor->barrage_phase = BH_COMET_BARRAGE_TRIPLE;
                    break;

                case BH_COMET_BARRAGE_TRIPLE:
                    for (idx = 0; idx < BH_COMET_BARRAGE_TRIPLE_COUNT; idx++) {
                        u16 angle = (u16)(actor->yaw + (idx << 13) + BH_COMET_ANGLE_OCTANT);

                        BhComet_TrySpawnBarrageShot(
                            actor, actor_idx, angle, -BH_COMET_BARRAGE_RADIUS, BH_COMET_PROJ_KIND_TRIPLE
                        );
                    }
                    actor->barrage_phase = BH_COMET_BARRAGE_RING;
                    break;

                case BH_COMET_BARRAGE_RING:
                    for (idx = 0; idx < BH_COMET_BARRAGE_RING_COUNT; idx++) {
                        u16 angle = (u16)(idx * BH_COMET_RING_ANGLE_STEP);

                        BhComet_TrySpawnBarrageShot(
                            actor, actor_idx, angle, BH_COMET_BARRAGE_RADIUS, BH_COMET_PROJ_KIND_RING
                        );
                    }
                    actor->barrage_phase = BH_COMET_BARRAGE_PAIR;
                    break;

                default:
                    break;
                }
            }
        }

        if (step == BH_COMET_GRID_STEP_5) {
            u8 left_idx = parent->link_1;
            u8 right_idx = parent->link_2;

            if (actors[left_idx].type_id == BH_COMET_TYPE_LEFT_ARM_A) {
                Comet_Task_089(left_idx);
            } else {
                Comet_Task_095(left_idx);
            }

            if (actors[right_idx].type_id == BH_COMET_TYPE_RIGHT_ARM_A) {
                Comet_Task_086(right_idx);
            } else {
                Comet_Task_092(right_idx);
            }

            actor->speed = (s16)(actor->speed - BH_COMET_SPEED_RECOIL);
        }

        if (step == BH_COMET_GRID_STEP_8) {
            parent->flags &= ~BH_COMET_FLAG_BARRAGE_ACTIVE;
            actors[parent->link_1].flags &= ~BH_COMET_FLAG_LEAP_PENDING;
            actors[parent->link_2].flags &= ~BH_COMET_FLAG_LEAP_PENDING;
        }
    } else if ((actor->attack_step == 0U) &&
               (actor->phase_timer == 0) &&
               ((parent_flags & BH_COMET_FLAG_ATTACK_MASK) == 0U) &&
               (CameraAnd_014(actor_idx, BH_COMET_SIGHT_RANGE) != 0) &&
               (parent->link_1 != BH_COMET_ACTOR_NONE) &&
               (parent->link_2 != BH_COMET_ACTOR_NONE) &&
               ((actors[parent->link_1].type_id != BH_COMET_TYPE_LEFT_ARM_B) ||
                ((actors[parent->link_1].flags & BH_COMET_FLAG_BIT_4000) != 0U)) &&
               ((actors[parent->link_2].type_id != BH_COMET_TYPE_RIGHT_ARM_B) ||
                ((actors[parent->link_2].flags & BH_COMET_FLAG_BIT_4000) != 0U))) {
        parent->flags |= BH_COMET_FLAG_BARRAGE_ACTIVE;
        actor->phase_substate = 0U;
        actor->phase_timer = (s16)((Core_Routine_037() % BH_COMET_BARRAGE_COOLDOWN_MOD) +
                                   BH_COMET_BARRAGE_COOLDOWN_BASE);
        actors[parent->link_1].flags |= BH_COMET_FLAG_LEAP_PENDING;
        actors[parent->link_2].flags |= BH_COMET_FLAG_LEAP_PENDING;
    } else {
        gArenaWork_0041 = BH_COMET_ARENA_WORK_41_IDLE;
    }

    if ((actor->attack_step == 0U) && (actor->phase_timer != 0)) {
        actor->phase_timer = (s16)(actor->phase_timer - 1);
    }
}

void Comet_Task_102(u8 actor_idx) {
    EraCometLogicBhCometActor *actors = BhComet_GetActors();
    EraCometLogicBhCometLinkedActor *linked = BhComet_GetLinkedActors();
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    BhCometPlayerView *player = BhComet_GetActivePlayer();
    EraCometLogicBhCometActor *actor = &actors[actor_idx];
    s16 base_part = Comet_Task_075(actor_idx);

    if ((s32)gArenaWork_0040 < actor->health_1C) {
        actor->health_1C = (s16)gArenaWork_0040;
    }

    if (gCometData_0001 == 0) {
        VehiclePhysics_156(BH_COMET_VEH_INIT_A);
        VehiclePhysics_156(BH_COMET_VEH_INIT_B);
        VehiclePhysics_156(BH_COMET_VEH_INIT_C);
        VehiclePhysics_156(BH_COMET_VEH_INIT_D);
        gCometData_0001 = 1;
        WaveAnd_062(actor_idx, BH_COMET_WAVE_BARRAGE);
    }

    if (gCometData_0066 == BH_COMET_ACTIVE_SCENE_READY) {
        EraCometLogicBhCometLinkedActor *parent = &linked[actor->parent_idx];
        u8 head_idx;
        u8 left_idx;
        u8 right_idx;

        SceneAnd_079((s32)actor_idx, BH_COMET_SCENE_FLAG_1000);
        if (actor->speed == 0) {
            WaveAnd_062(actor_idx, BH_COMET_WAVE_IDLE_A);
            WaveAnd_062(actor_idx, BH_COMET_WAVE_IDLE_B);
        } else {
            WaveAnd_062(actor_idx, BH_COMET_WAVE_MOVE_A);
            WaveAnd_062(actor_idx, BH_COMET_WAVE_MOVE_B);
        }

        Comet_Task_083(actor_idx);
        Comet_Task_084(actor_idx);
        if (Comet_Task_078(actor_idx) != 0) {
            actor->status_flags |= BH_COMET_STATUS_PATH_ALT;
            WorldGrid_045(actor_idx);
        }
        Comet_Task_101(actor_idx);

        if (gCometData_0028 == 0U) {
            void *aim_raw = CameraAnd_030;
            BhCometAimPitchFn aim_fn = aim_raw;
            EraCometLogicBhCometPartNode *base_node = &parts[base_part];
            s8 child_idx = base_node->child_idx;
            EraCometLogicBhCometPartNode *child_node = &parts[child_idx];
            s16 target_pitch;

            CameraAnd_033(actor_idx, (s16)child_idx, BH_COMET_CAM_TRACK_SPEED);
            target_pitch = aim_fn(
                actor->pos_x,
                (s16)(child_node->pos_y + actor->pos_y + base_node->pos_y),
                actor->pos_z,
                player->pos_x,
                player->pos_y,
                player->pos_z
            );
            child_node->rot_y = CameraAnd_028(
                child_node->rot_y,
                target_pitch,
                BH_COMET_CAM_AIM_RATE,
                BH_COMET_CAM_AIM_MIN,
                BH_COMET_CAM_AIM_MAX
            );
        }

        if (actor->aim_pitch >= BH_COMET_AIM_PITCH_THRESHOLD) {
            actor->aim_pitch = (s16)(actor->aim_pitch - BH_COMET_AIM_PITCH_STEP);
        }
        if ((actor->aim_pitch < BH_COMET_AIM_PITCH_THRESHOLD) &&
            ((parent->flags & BH_COMET_FLAG_BUSY_MASK) != 0U)) {
            actor->aim_pitch = BH_COMET_AIM_PITCH_CLAMP;
        }

        if ((parent->flags & BH_COMET_FLAG_BIT_1000) == 0U) {
            if (actor->attack_step != 0U) {
                if (CameraAnd_012(&actor->pos_x, &player->pos_x) >= BH_COMET_DIST_CHASE_LIMIT) {
                    CameraAnd_050(actor_idx, BH_COMET_MOVE_CHASE_MIN, BH_COMET_MOVE_CHASE_MAX);
                } else {
                    WorldGrid_060(actor_idx, &actor->base_yaw);
                    actor->speed = 0;
                }
            } else {
                CameraAnd_050(actor_idx, BH_COMET_MOVE_CHASE_MAX, BH_COMET_MOVE_PATROL_MAX);
            }

            head_idx = parent->link_0;
            if ((actor->attack_step == 0U) &&
                (parent->link_1 == BH_COMET_ACTOR_NONE) &&
                ((head_idx == BH_COMET_ACTOR_NONE) ||
                 ((actors[head_idx].flags & BH_COMET_FLAG_LEAP_PENDING) == 0U)) &&
                (((CameraAnd_017((s32)actor_idx, BH_COMET_LEAP_SIGHT_RANGE) != 0) &&
                  (actor->leap_cooldown == 0U) &&
                  ((Core_Routine_037() % BH_COMET_LEAP_RAND_MOD) == 0)) ||
                 ((actor->status_flags & BH_COMET_STATUS_FORCE_LEAP) != 0U))) {
                Comet_Task_082(actor_idx);
                actor->leap_cooldown = BH_COMET_LEAP_COOLDOWN;
            }

            if (actor->leap_cooldown != 0U) {
                actor->leap_cooldown = (u8)(actor->leap_cooldown - 1U);
            }

            if ((parent->flags & BH_COMET_FLAG_HEAD_LASER) != 0U) {
                if (Comet_Task_100(actor_idx) == 0) {
                    parent->flags &= ~BH_COMET_FLAG_HEAD_LASER;
                }
            }

            if ((parent->flags & BH_COMET_FLAG_BIT_2000) != 0U) {
                left_idx = parent->link_1;
                if ((actors[left_idx].type_id != BH_COMET_TYPE_LEFT_ARM_A) ||
                    (Comet_Task_090(actor_idx, left_idx) == 0)) {
                    parent->flags &= ~BH_COMET_FLAG_BIT_2000;
                }
            }

            if ((parent->flags & BH_COMET_FLAG_BIT_4000) != 0U) {
                right_idx = parent->link_2;
                if ((actors[right_idx].type_id != BH_COMET_TYPE_RIGHT_ARM_A) ||
                    (Comet_Task_087(actor_idx, right_idx) == 0)) {
                    parent->flags &= ~BH_COMET_FLAG_BIT_4000;
                }
            }

            if ((parent->flags & BH_COMET_FLAG_BIT_8000) != 0U) {
                left_idx = parent->link_1;
                if ((actors[left_idx].type_id != BH_COMET_TYPE_LEFT_ARM_B) ||
                    (Comet_Task_096(actor_idx, left_idx) == 0)) {
                    parent->flags &= ~BH_COMET_FLAG_BIT_8000;
                }
            }

            if ((parent->flags & BH_COMET_FLAG_BIT_10000) != 0U) {
                right_idx = parent->link_2;
                if ((actors[right_idx].type_id != BH_COMET_TYPE_RIGHT_ARM_B) ||
                    (Comet_Task_093(actor_idx, right_idx) == 0)) {
                    parent->flags &= ~BH_COMET_FLAG_BIT_10000;
                }
            }
        }

        if ((parent->flags & BH_COMET_FLAG_BARRAGE_ACTIVE) == 0U) {
            head_idx = parent->link_0;
            if (((head_idx == BH_COMET_ACTOR_NONE) ||
                 ((actors[head_idx].flags & BH_COMET_FLAG_LEAP_PENDING) == 0U)) &&
                ((parent->flags & BH_COMET_FLAG_HEAD_LASER) == 0U)) {
                if (Comet_Task_097(actor_idx) != 0) {
                    actor->phase_substate = 0U;
                    parent->flags |= BH_COMET_FLAG_HEAD_LASER;
                }
            }

            left_idx = parent->link_1;
            if ((actors[left_idx].type_id == BH_COMET_TYPE_LEFT_ARM_A) &&
                (Comet_Task_088((s32)left_idx) != 0) &&
                ((parent->flags & BH_COMET_FLAG_BIT_2000) == 0U)) {
                actor->burst_step = 0U;
                parent->flags |= BH_COMET_FLAG_BIT_2000;
            }

            right_idx = parent->link_2;
            if ((actors[right_idx].type_id == BH_COMET_TYPE_RIGHT_ARM_A) &&
                (Comet_Task_085((s32)right_idx) != 0) &&
                ((parent->flags & BH_COMET_FLAG_BIT_4000) == 0U)) {
                actor->phase_substate = 0U;
                actors[right_idx].phase_substate = 0U;
                parent->flags |= BH_COMET_FLAG_BIT_4000;
            }

            left_idx = parent->link_1;
            if ((actors[left_idx].type_id == BH_COMET_TYPE_LEFT_ARM_B) &&
                (Comet_Task_094((s32)left_idx) != 0) &&
                ((actors[left_idx].flags & BH_COMET_FLAG_BIT_4000) != 0U) &&
                ((parent->flags & BH_COMET_FLAG_BIT_8000) == 0U)) {
                actor->burst_step = 0U;
                parent->flags |= BH_COMET_FLAG_BIT_8000;
            }

            right_idx = parent->link_2;
            if ((actors[right_idx].type_id == BH_COMET_TYPE_RIGHT_ARM_B) &&
                (Comet_Task_091((s32)right_idx) != 0) &&
                ((actors[right_idx].flags & BH_COMET_FLAG_BIT_4000) != 0U) &&
                ((parent->flags & BH_COMET_FLAG_BIT_10000) == 0U)) {
                actor->phase_substate = 0U;
                parent->flags |= BH_COMET_FLAG_BIT_10000;
            }
        }
    }
}

void Comet_Task_103(u8 actor_idx) {
    EraCometLogicBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    Vec3s local_pos = BhComet_LoadVec3s(&gCometData_0043);
    s8 base_part = Comet_Task_075(actor->parent_idx);
    s8 child_part = parts[base_part].child_idx;
    Vec3s world_pos;

    BhComet_TransformPartPair(child_part, base_part, &local_pos, &world_pos);
    SceneAnd_081(
        (s32)actor_idx,
        (s16)((f32)world_pos.x * BH_COMET_UNIT_SCALE_F32),
        (s16)((f32)world_pos.y * BH_COMET_UNIT_SCALE_F32),
        (s16)((f32)world_pos.z * BH_COMET_UNIT_SCALE_F32)
    );
    actor->pitch = (s16)(actor->pitch + parts[base_part].rot_y + parts[child_part].rot_y);
    actor->yaw = (s16)((actor->yaw - (s16)parts[base_part].rot_z) - (s16)parts[child_part].rot_z);
}

void Comet_Task_104(s32 actor_id) {
    SceneAnd_081(
        actor_id & (s32)BH_COMET_INDEX_MASK_U8,
        BH_COMET_TASK104_OFF_X,
        BH_COMET_TASK104_OFF_Y,
        BH_COMET_TASK104_OFF_Z
    );
}

void Comet_Task_105(u8 actor_idx, s8 part_a, s16 part_b, s16 *local_vec) {
    EraCometLogicBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    s8 child_c = parts[part_b].child_idx;
    s32 world_vec[3];
    Vec3s step_vec;

    SceneAnd_080(child_c, local_vec, world_vec);
    step_vec.x = (s16)world_vec[0];
    step_vec.y = (s16)world_vec[1];
    step_vec.z = (s16)world_vec[2];
    SceneAnd_080((s8)part_b, &step_vec.x, world_vec);
    step_vec.x = (s16)world_vec[0];
    step_vec.y = (s16)world_vec[1];
    step_vec.z = (s16)world_vec[2];
    SceneAnd_080(part_a, &step_vec.x, world_vec);

    SceneAnd_081(
        (s32)actor_idx,
        (s16)((f32)world_vec[0] * BH_COMET_UNIT_SCALE_F32),
        (s16)((f32)world_vec[1] * BH_COMET_UNIT_SCALE_F32),
        (s16)((f32)world_vec[2] * BH_COMET_UNIT_SCALE_F32)
    );
    actor->pitch = (s16)(actor->pitch + parts[part_a].rot_y + parts[part_b].rot_y + parts[child_c].rot_y);
    actor->yaw = (s16)(((actor->yaw - (s16)parts[part_a].rot_z) - (s16)parts[part_b].rot_z) - (s16)parts[child_c].rot_z);
}

void Comet_Task_106(u8 actor_idx) {
    EraCometLogicBhCometActor *actor = &BhComet_GetActors()[actor_idx];
    EraCometLogicBhCometPartNode *parts = BhComet_GetParts();
    Vec3s local_pos = BhComet_LoadVec3s(&gCometData_0044);
    s8 part_a = Comet_Task_075(actor->parent_idx);
    s8 child_c = parts[part_a].child_idx;
    s16 part_b = (s16)parts[child_c].sibling_idx;

    Comet_Task_105(actor_idx, part_a, part_b, &local_pos.x);
}

void Comet_Task_107(s32 actor_id) {
    SceneAnd_081(
        actor_id & (s32)BH_COMET_INDEX_MASK_U8,
        BH_COMET_TASK107_OFF_X,
        BH_COMET_TASK107_OFF_Y,
        BH_COMET_TASK107_OFF_Z
    );
}
