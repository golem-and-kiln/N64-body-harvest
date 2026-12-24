/* Java era enemy and boss behavior tasks covering flight/hover debris, articulated turrets, dual cannons, and shockwave attacks. */
#include "game_api.h"
#include "eras/era_java_handlers.h"

STATIC_ASSERT(sizeof(EraJavaHandlersBhJavaActor) == 0x50, "BhJavaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhJavaGroupSlot) == 0x50, "BhJavaGroupSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhJavaPart) == 0x10, "BhJavaPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhJavaActorType) == 0x68, "BhJavaActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhJavaDebrisInfo) == 0x68, "BhJavaDebrisInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhJavaRgbColor) == 3, "BhJavaRgbColor must be 3 bytes");

/* Returns the 0x50-byte actor table base pointer from gBhState_0007 without pointer casts. */
static EraJavaHandlersBhJavaActor *Java_GetActors(void) {
    void *raw = &gBhState_0007;
    EraJavaHandlersBhJavaActor *actors = raw;
    return actors;
}

/* Returns the group-controller slot view of gBhState_0007 without pointer casts. */
static BhJavaGroupSlot *Java_GetGroupSlots(void) {
    void *raw = &gBhState_0007;
    BhJavaGroupSlot *slots = raw;
    return slots;
}

/* Returns the articulated part table base pointer from gArenaWork_0002 without pointer casts. */
static BhJavaPart *Java_GetParts(void) {
    void *raw = &gArenaWork_0002;
    BhJavaPart *parts = raw;
    return parts;
}

/* Returns the actor archetype table base pointer from gArenaWork_0010 without pointer casts. */
static BhJavaActorType *Java_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;
    BhJavaActorType *types = raw;
    return types;
}

/* Returns the debris scale table base pointer from gArenaWork_0011 without pointer casts. */
static BhJavaDebrisInfo *Java_GetDebrisTypes(void) {
    void *raw = &gArenaWork_0011;
    BhJavaDebrisInfo *debris = raw;
    return debris;
}

/* Returns the RGB particle palette table from gGameData_0009 without pointer casts. */
static BhJavaRgbColor *Java_GetRgbPalette(void) {
    void *raw = &gGameData_0009;
    BhJavaRgbColor *palette = raw;
    return palette;
}

/* Resolves the 32-bit guest address in gBhState_0019 to the active player/vehicle record. */
static BhJavaPlayerView *Java_GetActivePlayer(void) {
    BhJavaAddrConv conv = { 0 };
    BhJavaPlayerView *player;

    conv.addr = (uintptr_t)gBhState_0019;
    player = conv.ptr;
    return player;
}

/* Calls CameraAnd_037 and returns its boolean status without function-pointer casts. */
static s32 Java_CheckAngleWindow(u8 actor_idx, s16 part_idx, s32 angle_range) {
    void *fn_raw = CameraAnd_037;
    BhJavaAngleCheckFn fn = fn_raw;
    return fn(actor_idx, part_idx, angle_range);
}

/* Calls WeaponsAnd_055's full 5-argument shockwave signature without function-pointer casts. */
static void Java_SpawnShockwave(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, s32 extra_arg) {
    void *fn_raw = WeaponsAnd_055;
    BhJavaShockwaveFn fn = fn_raw;
    fn(pos_x, pos_y, pos_z, radius, extra_arg);
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f64 Java_SinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_JAVA_FIXED16_SCALE;
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f64 Java_CosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_JAVA_FIXED16_SCALE;
}

/* Transforms a local cannon offset through a part and fires a projectile toward the target actor. */
static void Java_FireCannonOffset(
    EraJavaHandlersBhJavaActor *actor,
    const EraJavaHandlersBhJavaActor *target,
    s8 part_idx,
    s16 off_x,
    s16 off_y,
    s16 off_z
) {
    s16 local_pos[3];
    s32 world_pos[3];
    s32 muzzle_x;
    s32 muzzle_y;
    s32 muzzle_z;

    local_pos[0] = off_x;
    local_pos[1] = off_y;
    local_pos[2] = off_z;
    SceneAnd_080(part_idx, local_pos, world_pos);
    WeaponsAnd_070(
        &actor->pos_x,
        (s16)world_pos[0],
        (s16)world_pos[1],
        (s16)world_pos[2],
        &muzzle_x,
        &muzzle_y,
        &muzzle_z
    );
    HudAnd_078(
        (s16)muzzle_x,
        (s16)muzzle_y,
        (s16)muzzle_z,
        target->pos_x,
        target->pos_y,
        target->pos_z,
        1
    );
}

void Java_Task_072(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actor = &Java_GetActors()[actor_idx];

    WaveAnd_062(actor_idx, BH_JAVA_WAVE_001C);
    CameraAnd_048(actor_idx);
    actor->flags &= ~BH_JAVA_FLAG_0010;
    actor->yaw = actor->aim_yaw;
}

void Java_Task_073(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actor = &Java_GetActors()[actor_idx];
    BhJavaActorType *actor_types = Java_GetActorTypes();
    u8 type_id = actor->type_id;

    if ((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
        s16 pos_x = actor->pos_x;
        s16 pos_z = actor->pos_z;
        const BhJavaActorType *type_info = &actor_types[type_id];
        s32 floor_y = type_info->hover_height + (PlayerControl_012(pos_x, pos_z) >> 8);

        if (floor_y < actor->pos_y) {
            u16 sin_angle = (u16)((gBhState_0017 << BH_JAVA_WOBBLE_PHASE_SHIFT) & 0xFFFFU);
            u16 cos_angle = (u16)(((gBhState_0017 + BH_JAVA_WOBBLE_COS_OFFSET) << BH_JAVA_WOBBLE_PHASE_SHIFT) & 0xFFFFU);

            actor->vel_y = (s16)(s32)((f64)actor->vel_y + BH_JAVA_FALL_ACCEL_STEP);
            actor->rot_x = (s16)(actor->rot_x + (s32)(Java_SinNorm(sin_angle) * BH_JAVA_WOBBLE_AMPLITUDE));
            actor->rot_z = (s16)(actor->rot_z + (s32)(Java_CosNorm(cos_angle) * BH_JAVA_WOBBLE_AMPLITUDE));
        } else {
            actor->pos_y = (s16)(type_info->hover_height + (PlayerControl_012(pos_x, pos_z) >> 8));
        }

        if ((gBhState_0017 & 3U) == 0U) {
            s16 spread_x = type_info->spread_x;
            s16 spread_z = type_info->spread_z;
            s16 spread_y = type_info->spread_y;
            u16 rand_x = (u16)Core_Routine_037();
            u16 rand_y = (u16)Core_Routine_037();
            u16 rand_z = (u16)Core_Routine_037();
            s32 half_y = spread_y >> 1;
            s16 debris_x = (s16)((((s32)rand_x % spread_x) + actor->pos_x) - (spread_x >> 1));
            s16 debris_y = (s16)((((s32)rand_y % half_y) + actor->pos_y) - half_y);
            s16 debris_z = (s16)((((s32)rand_z % spread_z) + actor->pos_z) - (spread_z >> 1));
            u16 debris_scale = (u16)(((Core_Routine_037() % 40) + 0x1E) & 0xFFFF);

            DestructiblesAnd_035(debris_x, debris_y, debris_z, debris_scale, 0U);
        }
    }
}

void Java_Task_074(u8 actor_idx, s32 mode_arg) {
    EraJavaHandlersBhJavaActor *actor = &Java_GetActors()[actor_idx];
    const BhJavaDebrisInfo *debris_types = Java_GetDebrisTypes();

    (void)mode_arg;
    if ((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
        u32 next_flags = actor->flags | BH_JAVA_FLAG_AIRBORNE;

        actor->flags = next_flags;
        if ((next_flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                debris_types[actor->type_id].debris_scale,
                4U
            );
            actor->state_timer = 0x50;
        }
        Java_Task_073(actor_idx);
        if (actor->state_timer == 1) {
            DestructiblesAnd_035(
                actor->pos_x,
                actor->pos_y,
                actor->pos_z,
                debris_types[actor->type_id].debris_scale,
                4U
            );
        }
    }
}

void Java_Task_075(s32 actor_idx) {
    u8 idx = (u8)((u32)actor_idx & BH_JAVA_ACTOR_INDEX_MASK);
    EraJavaHandlersBhJavaActor *actor = &Java_GetActors()[idx];

    actor->flags |= BH_JAVA_FLAG_08000000;
    CameraAnd_048(idx);
}

void Java_Task_076(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actor = &Java_GetActors()[actor_idx];
    const BhJavaActorType *actor_types = Java_GetActorTypes();
    const BhJavaPlayerView *player = Java_GetActivePlayer();
    s16 cur_speed = actor->speed;
    s32 speed_delta = cur_speed - actor->prev_speed;
    s16 type_id = (s16)actor->type_id;
    const BhJavaActorType *type_info;
    s16 max_speed;
    s32 tilt_delta;

    if (speed_delta > 0) {
        WaveAnd_062(actor_idx, BH_JAVA_WAVE_00D0);
        cur_speed = actor->speed;
    }
    if ((cur_speed == 0) && (speed_delta == 0)) {
        WaveAnd_062(actor_idx, BH_JAVA_WAVE_00D1);
    }

    type_info = &actor_types[type_id];
    max_speed = type_info->max_speed;
    tilt_delta = (s32)(((f32)speed_delta / (f32)max_speed) * BH_JAVA_TILT_SCALE_F32 * 2.0f);
    if ((tilt_delta == 0) || (actor->speed >= (max_speed - (type_info->speed_margin * 2)))) {
        if (actor->rot_z > 0) {
            s16 next_rot = (s16)(actor->rot_z - BH_JAVA_ROLL_DECAY_STEP);
            actor->rot_z = (next_rot < 0) ? 0 : next_rot;
        }
        if (actor->rot_z < 0) {
            s16 next_rot = (s16)(actor->rot_z + BH_JAVA_ROLL_DECAY_STEP);
            actor->rot_z = (next_rot > 0) ? 0 : next_rot;
        }
    } else {
        actor->rot_z = (s16)(actor->rot_z - tilt_delta);
    }

    if (actor->rot_z < -BH_JAVA_ROLL_CLAMP_LIMIT) {
        actor->rot_z = -BH_JAVA_ROLL_CLAMP_LIMIT;
    }
    if (actor->rot_z > BH_JAVA_ROLL_CLAMP_LIMIT) {
        actor->rot_z = BH_JAVA_ROLL_CLAMP_LIMIT;
    }

    actor->prev_speed = actor->speed;
    CameraAnd_050(actor_idx, 0x1F4, 0x320);
    if (CameraAnd_014(actor_idx, 0x400U) == 0) {
        actor->flags &= ~BH_JAVA_FLAG_1000;
    }

    if ((actor->flags & BH_JAVA_FLAG_1000) != 0U) {
        actor->locked_yaw = actor->yaw;
        if (actor->cooldown == 0) {
            actor->state_timer = (s16)(actor->state_timer + 1);
            if ((actor->state_timer < 4) && ((actor->status_47 & BH_JAVA_STATUS_01) == 0U)) {
                CameraAnd_045(actor_idx, 0, 0xFU);
            }
            if (actor->state_timer >= 4) {
                CameraAnd_007(actor_idx);
                actor->flags &= ~BH_JAVA_FLAG_1000;
            }
        }
    } else if ((CameraAnd_014(actor_idx, 0x400U) != 0) &&
               ((actor->status_47 & BH_JAVA_STATUS_01) == 0U) &&
               (gArenaWork_0009 >= (s32)player->pos_y)) {
        actor->state_timer = 0;
        actor->flags |= BH_JAVA_FLAG_1000;
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
    DestructiblesAnd_058(actor_idx);
    SceneAnd_056(actor_idx, -0xFA, 0xBB8);
}

void Java_Task_077(s32 actor_idx) {
    Java_Task_074((u8)((u32)actor_idx & BH_JAVA_ACTOR_INDEX_MASK), 4);
}

void Java_Task_078(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actor = &Java_GetActors()[actor_idx];
    BhJavaPart *parts = Java_GetParts();
    BhJavaActorType *actor_types = Java_GetActorTypes();
    s16 part_root = actor->part_root;
    s8 part_a = parts[part_root].child_idx;
    s8 part_b = parts[part_a].child_idx;
    s8 part_c = parts[part_b].sibling_idx;
    s8 part_d = parts[part_c].sibling_idx;
    s32 angle_blocked;

    CameraAnd_050(actor_idx, 0x2BC, 0x384);
    angle_blocked = Java_CheckAngleWindow(actor_idx, (s16)part_a, 0xFFFF);

    if ((actor->flags & BH_JAVA_FLAG_2000) != 0U) {
        s16 recoil_part = ((actor->flags & BH_JAVA_FLAG_04000000) != 0U) ? (s16)part_d : (s16)part_c;
        parts[recoil_part].offset_z = (s16)(parts[recoil_part].offset_z + 0x19);
        actor->flags &= ~BH_JAVA_FLAG_2000;
    }

    if ((actor->flags & BH_JAVA_FLAG_1000) != 0U) {
        s16 limb_pair[2];
        s8 grid_step;

        limb_pair[0] = (s16)part_c;
        limb_pair[1] = (s16)part_d;
        grid_step = WorldGrid_075(actor_idx, 2U, 7, limb_pair, &gJavaData_0017);
        if (grid_step == BH_JAVA_GRID_STEP_1) {
            WaveAnd_062(actor_idx, BH_JAVA_WAVE_00CF);
        }
        if (grid_step == BH_JAVA_GRID_STEP_7) {
            actor->flags &= ~BH_JAVA_FLAG_1000;
        }
    } else if (angle_blocked == 0) {
        s16 local_pos[3];
        s32 world_pos[3];
        BhJavaActorType *type_info;

        local_pos[0] = ((actor->flags & BH_JAVA_FLAG_04000000) != 0U) ? 0x4A : -0x4A;
        local_pos[1] = -0x13;
        local_pos[2] = 0xA5;
        SceneAnd_080(part_a, local_pos, world_pos);
        local_pos[0] = (s16)world_pos[0];
        local_pos[1] = (s16)world_pos[1];
        local_pos[2] = (s16)world_pos[2];
        SceneAnd_080((s8)part_root, local_pos, world_pos);

        type_info = &actor_types[actor->type_id];
        type_info->target_off_x = (s16)world_pos[0];
        type_info->target_off_y = (s16)world_pos[1];
        type_info->target_off_z = (s16)world_pos[2];

        if (CameraAnd_046(actor_idx, 0, 0x32U) != 0) {
            s16 recoil_part = ((actor->flags & BH_JAVA_FLAG_04000000) != 0U) ? (s16)part_d : (s16)part_c;

            actor->flags |= BH_JAVA_FLAG_2000;
            parts[recoil_part].offset_z = (s16)(parts[recoil_part].offset_z - 0x0F);
            actor->pos_y = (s16)(gArenaWork_0009 + 4);
            if (((s32)actor->attack_counter % 4) == 0) {
                DestructiblesAnd_033(actor->pos_x, (s16)gArenaWork_0009, actor->pos_z, 0xB4, 1U);
            }
            actor->attack_counter = (u8)(actor->attack_counter + 1U);
            actor->cooldown = 5;
            if (actor->attack_counter >= 0x11U) {
                actor->anim_step = 0U;
                actor->attack_counter = 0U;
                actor->flags |= BH_JAVA_FLAG_1000;
            }
            actor->flags ^= BH_JAVA_FLAG_04000000;
        }
    }

    DestructiblesAnd_058(actor_idx);
    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Java_Task_079(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actor = &Java_GetActors()[actor_idx];
    const BhJavaPart *parts = Java_GetParts();
    const BhJavaDebrisInfo *debris_types = Java_GetDebrisTypes();

    if ((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) {
        if ((actor->flags & BH_JAVA_FLAG_INITIALIZED) == 0U) {
            s16 debris_x = (s16)(s32)((f64)actor->pos_x - (Java_SinNorm((u16)actor->yaw) * BH_JAVA_REAR_DEBRIS_RADIUS));
            s16 debris_z = (s16)(s32)((Java_CosNorm((u16)actor->yaw) * BH_JAVA_REAR_DEBRIS_RADIUS) + (f64)actor->pos_z);
            u8 part_a;
            u8 part_b;
            u8 part_c;

            DestructiblesAnd_035(
                debris_x,
                actor->pos_y,
                debris_z,
                debris_types[actor->type_id].debris_scale,
                2U
            );
            part_a = (u8)parts[actor->part_root].child_idx;
            part_b = (u8)parts[part_a].child_idx;
            part_c = (u8)parts[part_b].sibling_idx;
            CameraAnd_065((s16)part_c);
        }
        Java_Task_074(actor_idx, 4);
        actor->rot_x = (s16)(actor->rot_x - 0x12C);
    }
}

void Java_Task_080(u8 actor_idx, u8 group_a_idx, u8 group_b_idx) {
    EraJavaHandlersBhJavaActor *actors = Java_GetActors();
    BhJavaGroupSlot *groups = Java_GetGroupSlots();
    BhJavaPart *parts = Java_GetParts();
    EraJavaHandlersBhJavaActor *actor = &actors[actor_idx];
    BhJavaGroupSlot *parent = &groups[actor->parent_idx];
    EraJavaHandlersBhJavaActor *sub_a = &actors[group_a_idx];
    EraJavaHandlersBhJavaActor *sub_b = &actors[group_b_idx];
    s8 part_1 = parts[sub_a->part_root].child_idx;
    s8 part_2 = parts[part_1].sibling_idx;
    BhJavaPart *part_left = &parts[part_2];
    s8 part_3 = part_left->sibling_idx;
    BhJavaPart *part_right = &parts[part_3];

    if (((sub_b->flags & BH_JAVA_FLAG_1000) == 0U) && (sub_b->state_timer < 0x960)) {
        if (CameraAnd_014(actor_idx, 0x400U) != 0) {
            sub_b->flags |= BH_JAVA_FLAG_1000;
        }
        return;
    }

    if ((sub_b->flags & BH_JAVA_FLAG_1000) != 0U) {
        s16 spin_tilt = (s16)(((gBhState_0017 & 1U) * 0x258U) - 0x258U);

        part_left->rot_0a = spin_tilt;
        part_right->rot_0a = spin_tilt;
        part_left->rot_06 = (u16)(part_left->rot_06 - 0x78U);
        part_right->rot_06 = (u16)(part_right->rot_06 + 0x78U);
        Java_FireCannonOffset(actor, sub_b, part_2, 0x6E, -0xA, 0x1B8);
        Java_FireCannonOffset(actor, sub_b, part_3, -0x50, -0x19, 0x1B8);
    } else {
        s32 next_right;

        if (part_left->rot_06 != 0U) {
            u16 next_left = (u16)(part_left->rot_06 + 0x3E8U);
            part_left->rot_06 = (next_left < 0x3E8U) ? 0U : next_left;
        }
        next_right = (s32)part_right->rot_06 - 0x3E8;
        part_right->rot_06 = (next_right < 0) ? 0U : (u16)next_right;
    }

    if ((sub_a->flags & BH_JAVA_FLAG_1000) != 0U) {
        if (actor->state_timer != 0) {
            actor->state_timer = (s16)(actor->state_timer - 1);
            if (actor->state_timer < 0xF) {
                parent->flags |= BH_JAVA_FLAG_1000;
            }
        } else {
            sub_a->flags &= ~BH_JAVA_FLAG_1000;
            sub_b->flags &= ~BH_JAVA_FLAG_1000;
            parent->flags &= ~BH_JAVA_FLAG_1000;
            part_left->rot_0a = 0;
            sub_b->flags |= BH_JAVA_FLAG_2000;
            part_right->rot_0a = 0;
            sub_b->attack_counter = 4U;
            sub_b->anim_step = 4U;
            HudAnd_070(sub_b->pos_x, sub_b->pos_y, sub_b->pos_z, 0x1F4, 0xFFU, 0xFFU, 0xFFU);
        }
    } else if (sub_b->state_timer >= 0x7D1) {
        sub_a->flags |= BH_JAVA_FLAG_1000;
        actor->state_timer = 0x32;
    }
}

void Java_Task_081(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actors = Java_GetActors();
    BhJavaGroupSlot *groups = Java_GetGroupSlots();
    BhJavaPart *parts = Java_GetParts();
    EraJavaHandlersBhJavaActor *actor = &actors[actor_idx];
    BhJavaGroupSlot *parent = &groups[actor->parent_idx];

    if (((parent->flags & BH_JAVA_FLAG_6000) == 0U) &&
        ((actor->flags & BH_JAVA_FLAG_F000) != BH_JAVA_FLAG_F000) &&
        (actor->cooldown == 0) &&
        (actor->state_timer != 0)) {
        if (CameraAnd_014(actor_idx, 0x800U) != 0) {
            parent->flags |= BH_JAVA_FLAG_2000;
            actor->anim_step = 0U;
            actor->state_timer = (s16)(actor->state_timer - 1);
        }
        return;
    }

    {
        s16 part_chain[5];
        s16 cur_timer = actor->state_timer;
        s32 target_timer = 0;
        s8 spin_part_idx;

        part_chain[0] = (s16)parts[actor->part_root].child_idx;
        part_chain[1] = (s16)parts[part_chain[0]].child_idx;
        part_chain[2] = (s16)parts[part_chain[1]].child_idx;
        part_chain[3] = (s16)parts[part_chain[2]].child_idx;
        part_chain[4] = (s16)parts[part_chain[3]].child_idx;

        if ((parent->flags & BH_JAVA_FLAG_2000) != 0U) {
            target_timer = 0x2710;
        } else if ((actor->flags & BH_JAVA_FLAG_F000) == BH_JAVA_FLAG_F000) {
            target_timer = 0x1D4C;
        }

        if (cur_timer < target_timer) {
            actor->state_timer = (s16)(cur_timer + 0x64);
        } else if (cur_timer > target_timer) {
            actor->state_timer = (s16)(cur_timer - 0x64);
        }

        spin_part_idx = parts[part_chain[4]].child_idx;
        parts[spin_part_idx].rot_08 = (u16)(parts[spin_part_idx].rot_08 + (u16)actor->state_timer);
        WaveAnd_062(actor_idx, BH_JAVA_WAVE_0261);

        if ((actor->state_timer >= 0x26AD) && ((parent->flags & BH_JAVA_FLAG_2000) != 0U)) {
            s8 grid_step;

            parent->flags |= BH_JAVA_FLAG_1000;
            grid_step = WorldGrid_075(actor_idx, 5U, 4, part_chain, &gJavaData_0018);
            if (grid_step == BH_JAVA_GRID_STEP_2) {
                CameraAnd_045(actor_idx, 0, 0U);
                if ((actor->flags & BH_JAVA_FLAG_F000) != BH_JAVA_FLAG_F000) {
                    if ((actor->flags & BH_JAVA_FLAG_6000) != 0U) {
                        actor->cooldown = (s16)((Core_Routine_037() % 70) + 0x1E);
                    } else {
                        actor->cooldown = (s16)((Core_Routine_037() % 100) + 0x32);
                    }
                }
            } else if (grid_step == BH_JAVA_GRID_STEP_4) {
                parent->flags &= ~BH_JAVA_FLAG_3000;
            }
        }
    }
}

void Java_Task_082(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actors = Java_GetActors();
    BhJavaGroupSlot *groups = Java_GetGroupSlots();
    const BhJavaPart *parts = Java_GetParts();
    BhJavaPlayerView *player = Java_GetActivePlayer();
    EraJavaHandlersBhJavaActor *actor = &actors[actor_idx];
    BhJavaGroupSlot *parent = &groups[actor->parent_idx];

    if (((parent->flags & BH_JAVA_FLAG_6000) == 0U) &&
        ((actor->flags & BH_JAVA_FLAG_F000) != BH_JAVA_FLAG_F000) &&
        (actor->cooldown == 0)) {
        s16 yaw_diff = (s16)(Core_Routine_035(
            (f32)(player->pos_x - actor->pos_x),
            (f32)(player->pos_z - actor->pos_z)
        ) - actor->aim_yaw);

        if (ABS(yaw_diff) >= BH_JAVA_ANGLE_DIFF_THRESHOLD) {
            parent->flags |= BH_JAVA_FLAG_4000;
            actor->anim_step = 0U;
        }
        return;
    }

    if ((parent->flags & BH_JAVA_FLAG_4000) != 0U) {
        s16 part_chain[6];
        s8 grid_step;

        part_chain[0] = actor->part_root;
        part_chain[1] = (s16)parts[part_chain[0]].child_idx;
        part_chain[2] = (s16)parts[part_chain[1]].child_idx;
        part_chain[3] = (s16)parts[part_chain[2]].child_idx;
        part_chain[4] = (s16)parts[part_chain[3]].child_idx;
        part_chain[5] = (s16)parts[part_chain[4]].child_idx;

        grid_step = WorldGrid_075(actor_idx, 6U, 4, part_chain, &gJavaData_0019);
        if (grid_step == BH_JAVA_GRID_STEP_2) {
            s32 fx_x;
            s32 fx_y;
            s32 fx_z;
            s16 px;
            s16 pz;
            s32 dx;
            s32 dz;
            s32 dist_sq;

            WaveAnd_062(actor_idx, BH_JAVA_WAVE_0259);
            WeaponsAnd_071(&actor->pos_x, 1, &fx_x, &fx_y, &fx_z);
            HudAnd_070((s16)fx_x, (s16)fx_y, (s16)fx_z, 0x3E8, 0x8CU, 0x8CU, 0xC8U);
            DestructiblesAnd_031((s16)fx_x, (s16)(fx_y + 5), (s16)fx_z, 0x50, 0xA);
            DestructiblesAnd_028((s16)fx_x, (s16)fx_y, (s16)fx_z, 0x258, 8, 6, 0x28U, 0xDCU, 0xA6U, 0x85U, 0x2FU);
            HudAnd_011((s16)fx_x, (s16)fx_y, (s16)fx_z, 0, 0x7F, 0, 0x78U, 0xFFU, 0x3CU, 0x14U, 0x6AU, 0x53U, 0U);
            actor->flags |= BH_JAVA_FLAG_00400000;
            Java_SpawnShockwave((s16)fx_x, (s16)fx_y, (s16)fx_z, 0x2710, 0x1F4);
            actor->flags &= ~BH_JAVA_FLAG_00400000;

            px = player->pos_x;
            pz = player->pos_z;
            dx = px - fx_x;
            dz = pz - fx_z;
            dist_sq = (dx * dx) + (dz * dz);
            if ((dist_sq < BH_JAVA_SHOCKWAVE_DIST_SQ) && ((player->flags & BH_JAVA_PLAYER_PROTECTED) == 0U)) {
                s32 falloff = BH_JAVA_SHOCKWAVE_DIST_SQ - dist_sq;
                u16 knock_dir = (u16)Core_Routine_035(
                    (f32)(-(actor->pos_x - px)),
                    (f32)(-(actor->pos_z - pz))
                );

                VehiclePhysics_035(
                    &player->pos_x,
                    knock_dir,
                    (s16)(s32)(((f32)falloff / BH_JAVA_KNOCKBACK_ANGLE_DIV) + BH_JAVA_KNOCKBACK_ANGLE_BIAS),
                    (f32)(falloff * BH_JAVA_KNOCKBACK_FORCE_MULT) / BH_JAVA_KNOCKBACK_FORCE_DIV
                );
                player->shake_x = (s16)(BH_JAVA_SHAKE_BIAS - (Core_Routine_037() % BH_JAVA_SHAKE_RANGE));
                player->shake_y = (s16)(BH_JAVA_SHAKE_BIAS - (Core_Routine_037() % BH_JAVA_SHAKE_RANGE));
                player->shake_z = (s16)(BH_JAVA_SHAKE_BIAS - (Core_Routine_037() % BH_JAVA_SHAKE_RANGE));
            }
        } else if (grid_step == BH_JAVA_GRID_STEP_3) {
            parent->flags &= ~BH_JAVA_FLAG_1000;
        } else if (grid_step == BH_JAVA_GRID_STEP_4) {
            parent->flags &= ~BH_JAVA_FLAG_4000;
        }
    }
}

void Java_Task_083(u8 actor_idx) {
    EraJavaHandlersBhJavaActor *actors = Java_GetActors();
    BhJavaGroupSlot *groups = Java_GetGroupSlots();
    BhJavaPlayerView *player = Java_GetActivePlayer();
    const BhJavaRgbColor *palette = Java_GetRgbPalette();
    EraJavaHandlersBhJavaActor *actor = &actors[actor_idx];
    BhJavaGroupSlot *parent = &groups[actor->parent_idx];

    if ((parent->flags & BH_JAVA_FLAG_DISABLED_10000) != 0U) {
        return;
    }

    WaveAnd_062(actor_idx, (actor->speed != 0) ? BH_JAVA_WAVE_025E : BH_JAVA_WAVE_025D);

    if ((parent->flags & BH_JAVA_FLAG_1000) == 0U) {
        s16 dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
        s16 aim_to_player = Core_Routine_035(
            (f32)(player->pos_x - actor->pos_x),
            (f32)(player->pos_z - actor->pos_z)
        );
        s32 turn_behind = 0;

        if (((actor->flags & BH_JAVA_FLAG_F000) != BH_JAVA_FLAG_F000) &&
            ((actor->flags & BH_JAVA_FLAG_8000) != 0U) &&
            (dist < 0x7D0)) {
            s16 yaw_diff = (s16)(aim_to_player - actor->aim_yaw);
            if (ABS(yaw_diff) >= BH_JAVA_ANGLE_DIFF_THRESHOLD) {
                turn_behind = 1;
            }
        }

        if (turn_behind != 0) {
            CameraAnd_050(actor_idx, 0x1F4, 0x258);
            actor->flags |= BH_JAVA_FLAG_0040;
        } else {
            CameraAnd_050(actor_idx, 0x44C, 0x514);
            actor->flags &= ~BH_JAVA_FLAG_0040;
        }
    } else {
        actor->locked_yaw = actor->yaw;
        CameraAnd_049(actor_idx, 0);
    }

    if ((actor->flags & BH_JAVA_FLAG_8000) == 0U) {
        Java_Task_080(actor_idx, parent->sub_actors[0], parent->sub_actors[3]);
    } else {
        Java_Task_082(actor_idx);
        Java_Task_081(actor_idx);
    }

    if ((actor->flags & BH_JAVA_FLAG_F000) == BH_JAVA_FLAG_F000) {
        if ((gBhConst_0001 & 3) != 0) {
            s32 fx_x;
            s32 fx_y;
            s32 fx_z;
            u16 spark_angle = (u16)((actor->yaw + (s16)BH_JAVA_ANGLE_QUARTER) & 0xFFFFU);
            f32 sin_norm = (f32)Java_SinNorm(spark_angle);
            f32 cos_norm = (f32)Java_CosNorm(spark_angle);

            WeaponsAnd_070(&actor->pos_x, 0, 0, 0xC6, &fx_x, &fx_y, &fx_z);
            HudAnd_033(
                (s16)fx_x,
                (s16)fx_y,
                (s16)fx_z,
                (s8)(s32)(sin_norm * 128.0f),
                0,
                (s8)(s32)(-cos_norm * 128.0f),
                0x28U,
                0x14U,
                1U,
                0x96U,
                palette[1].r,
                palette[1].g,
                palette[1].b,
                0xFFU
            );
        }

        if ((parent->flags & BH_JAVA_FLAG_6000) == 0U) {
            parent->flags |= BH_JAVA_FLAG_5000;
            actor->anim_step = 0U;
            actor->flags &= ~BH_JAVA_FLAG_08000000;
            actor->home_x = (s16)((actor->pos_x - (Core_Routine_037() >> 3)) + 0x1000);
            actor->home_z = (s16)((actor->pos_z - (Core_Routine_037() >> 3)) + 0x1000);
        }
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
    SceneAnd_079((s32)actor_idx, 0xF000);

    if (actor->attack_counter != 0U) {
        actor->flags |= BH_JAVA_FLAG_00400000;
    } else {
        actor->flags &= ~BH_JAVA_FLAG_00400000;
    }

    if ((actor->flags & BH_JAVA_FLAG_1000) == 0U) {
        WaveAnd_062(actor_idx, ((actor->flags & BH_JAVA_FLAG_6000) != 0U) ? BH_JAVA_WAVE_00D4 : BH_JAVA_WAVE_00D3);
    }
    SceneAnd_089(actor_idx);
}
