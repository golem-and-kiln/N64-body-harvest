/* Siberia era enemy flight physics, articulated part animation, hazard effects, and boss attack dispatch tasks. */
#include "game_api.h"
#include "eras/era_siberia_dispatch.h"

STATIC_ASSERT(sizeof(BhSiberiaActor) == BH_SIBERIA_ACTOR_STRIDE, "BhSiberiaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSiberiaPartNode) == BH_SIBERIA_PART_STRIDE, "BhSiberiaPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhSiberiaEnemyDef) == BH_SIBERIA_ENEMY_DEF_STRIDE, "BhSiberiaEnemyDef must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhSiberiaColorRgb) == BH_SIBERIA_PALETTE_STRIDE, "BhSiberiaColorRgb must be 3 bytes");

/* Resolves a 32-bit guest pointer integer into a generic pointer without casts. */
static void *BhSiberia_ResolveHandle(u32 addr) {
    BhSiberiaHandleConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x50-byte actor table in gBhState_0007. */
static BhSiberiaActor *BhSiberia_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table in gArenaWork_0002. */
static BhSiberiaPartNode *BhSiberia_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x68-byte enemy archetype table in gArenaWork_0010. */
static BhSiberiaEnemyDef *BhSiberia_GetEnemyDefs(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Calls CameraAnd_035 with its real s16 pitch return value in $v0. */
static s16 BhSiberia_CalcAimPitch(s16 pos_x, s16 pos_y, s16 pos_z) {
    void *fn_raw = CameraAnd_035;
    BhSiberiaCalcAimPitchFn calc_fn = fn_raw;

    return calc_fn(pos_x, pos_y, pos_z);
}

/* Calls CameraAnd_069 and returns the resolved part transform pointer. */
static void *BhSiberia_FindNodePtr(u8 actor_idx, s16 part_idx) {
    void *fn_raw = CameraAnd_069;
    BhSiberiaFindNodePtrFn find_fn = fn_raw;

    return find_fn(actor_idx, part_idx);
}

/* Computes ground height clamped to the arena floor threshold gArenaWork_0009. */
static s32 BhSiberia_GetClampedGroundY(s16 pos_x, s16 pos_z) {
    s32 ground_y = PlayerControl_012(pos_x, pos_z) >> 8;

    if (ground_y < gArenaWork_0009) {
        return gArenaWork_0009;
    }
    return ground_y;
}

void Siberia_Task_060(u8 actor_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];

    WaveAnd_062(actor_idx, 0x1C);
    CameraAnd_047(actor_idx);
    actor->flags &= ~BH_SIBERIA_FLAG_STOP_ALIGN;
    actor->yaw = actor->aim_yaw;
}

void Siberia_Task_061(u8 actor_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaEnemyDef *enemy_defs = BhSiberia_GetEnemyDefs();
    void *player_raw = BhSiberia_ResolveHandle(gBhState_0019);
    BhSiberiaPlayer *player = player_raw;
    void *palette_raw = &gSiberiaData_0025;
    const BhSiberiaColorRgb *palette = palette_raw;

    if (((actor->flags & BH_SIBERIA_FLAG_ATTACK_2000) == 0U) &&
        (VehiclePhysics_175(actor->pos_x, actor->pos_z) != -1)) {
        actor->flags |= BH_SIBERIA_FLAG_ATTACK_1000;
    }

    if (CameraAnd_012(&player->pos_x, &actor->pos_x) < BH_SIBERIA_PLAYER_PROXIMITY) {
        CameraAnd_046(actor_idx, 0, 0U);
    }

    if (actor->timer_1e != 0) {
        actor->timer_1e = (s16)(actor->timer_1e - 1);
    }

    if (actor->timer_2c != 0) {
        actor->timer_2c = (s16)(actor->timer_2c - 1);
    } else {
        actor->timer_2c = (s16)(Core_Routine_037() % 8);
        HudAnd_044(
            0x50,
            enemy_defs[actor->type_id].explosion_scale,
            (u8)((Core_Routine_037() % 6) + 6),
            actor->pos_x,
            (s16)(actor->pos_y + BH_SIBERIA_DEBRIS_Y_OFFSET),
            actor->pos_z
        );
        if ((Core_Routine_037() % 10) != 0) {
            WaveAnd_058(&actor->pos_x, 0x13F, actor->pos_x, actor->pos_y, actor->pos_z, -1.0f);
        }
    }

    if ((actor->flags & BH_SIBERIA_FLAG_EMIT_SPARK) != 0U) {
        const BhSiberiaColorRgb *color = &palette[Core_Routine_037() % 4];

        HudAnd_033(
            actor->pos_x,
            (s16)(actor->pos_y + BH_SIBERIA_SPARK_Y_OFFSET),
            actor->pos_z,
            0,
            0x7F,
            0,
            0x5AU,
            0xCU,
            0xAU,
            0xFFU,
            color->r,
            color->g,
            color->b,
            0x96U
        );
    }
}

void Siberia_Task_062(s32 actor_idx_raw) {
    u8 actor_idx = (u8)(actor_idx_raw & 0xFF);
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    void *palette_raw = &gSiberiaData_0025;
    const BhSiberiaColorRgb *palette = palette_raw;
    u32 flags = actor->flags;

    if (((flags & BH_SIBERIA_FLAG_INIT_DONE) == 0U) &&
        ((flags & BH_SIBERIA_FLAG_ACTIVE_MASK) != 0U)) {
        WaveAnd_058(&actor->pos_x, 0xEB, actor->pos_x, actor->pos_y, actor->pos_z, -1.0f);
        actor->timer_2c = BH_SIBERIA_DEATH_WAIT_TIMER;
        HudAnd_070(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            0x7D0,
            palette[0].r,
            palette[0].g,
            palette[0].b
        );
        return;
    }

    if ((actor->timer_2c % ((Core_Routine_037() % 10) + 4)) == 0) {
        s16 color_idx = (s16)(Core_Routine_037() % 4);
        s16 burst_x = (s16)(((Core_Routine_037() % 90) + actor->pos_x) - 0x2D);
        s16 burst_y = (s16)((Core_Routine_037() % 160) + actor->pos_y);
        s16 burst_z = (s16)(((Core_Routine_037() % 90) + actor->pos_z) - 0x2D);
        s32 burst_radius = (s32)(u16)((Core_Routine_037() % 400) + 0x64);
        const BhSiberiaColorRgb *color = &palette[color_idx];

        HudAnd_070(burst_x, burst_y, burst_z, burst_radius, color->r, color->g, color->b);
        HudAnd_033(
            burst_x,
            burst_y,
            burst_z,
            0,
            0x7F,
            0,
            0x64U,
            0xCU,
            8U,
            0xFFU,
            color->r,
            color->g,
            color->b,
            0x96U
        );
    }

    if (actor->timer_2c == 1) {
        WaveAnd_058(&actor->pos_x, 0xEB, actor->pos_x, actor->pos_y, actor->pos_z, -1.0f);
        HudAnd_070(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            0x7D0,
            palette[0].r,
            palette[0].g,
            palette[0].b
        );
    }
}

void Siberia_Task_063(
    u8 actor_idx,
    s32 target_height,
    u8 steer_mode,
    s16 part_a_idx,
    s16 part_b_idx,
    s16 max_pitch_up,
    s16 max_pitch_down,
    s16 max_roll,
    f32 speed_damping
) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaPartNode *parts = BhSiberia_GetParts();
    BhSiberiaPartNode *part_a = &parts[part_a_idx];
    BhSiberiaPartNode *part_b = &parts[part_b_idx];
    BhSiberiaEnemyDef *enemy_defs = BhSiberia_GetEnemyDefs();
    s32 level_pitch = 0;
    s32 level_roll = 0;
    f64 lift = (f64)actor->lift_vel;
    u8 type_id = actor->type_id;
    u16 rot_y = (u16)part_a->rot_y;
    u16 rot_x = (u16)part_a->rot_x;
    s16 cos_rx;
    s16 cos_ry;
    s16 sin_ry;
    s16 sin_rx;
    s32 fwd_step;
    s32 side_step;
    s32 ground_y;

    WaveAnd_062(actor_idx, 0x1E);
    cos_rx = coss(rot_x);
    cos_ry = coss(rot_y);
    actor->hover_offset_y = (s16)(s32)(
        (f64)actor->hover_offset_y +
        (lift * ((f64)(f32)cos_ry / BH_SIBERIA_TRIG_SCALE) *
         ((f64)(f32)cos_rx / BH_SIBERIA_TRIG_SCALE))
    );

    sin_ry = sins(rot_y);
    fwd_step = (s32)(
        ((f64)(f32)coss(rot_x) / BH_SIBERIA_TRIG_SCALE) *
        (lift * ((f64)(f32)sin_ry / BH_SIBERIA_TRIG_SCALE))
    );
    sin_rx = sins(rot_x);
    side_step = (s32)(
        ((f64)(f32)coss(rot_y) / BH_SIBERIA_TRIG_SCALE) *
        (lift * ((f64)(f32)sin_rx / BH_SIBERIA_TRIG_SCALE))
    );

    if (fwd_step != 0) {
        VehiclePhysics_030(&actor->pos_x, (u16)actor->yaw, (s16)fwd_step);
    }
    if (side_step != 0) {
        VehiclePhysics_030(&actor->pos_x, (u16)(actor->yaw + BH_SIBERIA_QUARTER_TURN), (s16)side_step);
    }

    actor->lift_vel = (s16)(s32)((f64)actor->lift_vel * BH_SIBERIA_LIFT_DAMPING);
    actor->speed = (s16)(s32)((f32)actor->speed * (1.0f - speed_damping));
    ground_y = BhSiberia_GetClampedGroundY(actor->pos_x, actor->pos_z);
    if ((actor->hover_offset_y + actor->pos_y) < (target_height + ground_y)) {
        actor->lift_vel = (s16)(actor->lift_vel + enemy_defs[type_id].lift_accel);
    } else {
        actor->lift_vel = (s16)(actor->lift_vel - enemy_defs[type_id].lift_accel);
    }

    switch (steer_mode) {
    case BH_SIBERIA_STEER_LEVEL:
        level_pitch = 1;
        level_roll = 1;
        break;

    case BH_SIBERIA_STEER_PITCH_UP:
        level_roll = 1;
        if (part_b->rot_y < max_pitch_up) {
            part_b->rot_y = (s16)(part_b->rot_y + BH_SIBERIA_TILT_STEP);
        }
        if (part_a->rot_y < max_pitch_up) {
            part_a->rot_y = (s16)(part_a->rot_y + BH_SIBERIA_TILT_STEP);
        }
        break;

    case BH_SIBERIA_STEER_PITCH_DOWN:
        level_roll = 1;
        if (max_pitch_down < part_b->rot_y) {
            part_b->rot_y = (s16)(part_b->rot_y - BH_SIBERIA_TILT_STEP);
        }
        if (max_pitch_down < part_a->rot_y) {
            part_a->rot_y = (s16)(part_a->rot_y - BH_SIBERIA_TILT_STEP);
        }
        break;

    case BH_SIBERIA_STEER_BANK_ROLL:
        level_pitch = 1;
        if (part_b->rot_x < max_roll) {
            part_b->rot_x = (s16)(part_b->rot_x + BH_SIBERIA_TILT_STEP);
            part_a->rot_x = (s16)(part_a->rot_x + BH_SIBERIA_TILT_STEP);
        }
        break;

    default:
        break;
    }

    if (level_pitch != 0) {
        if (part_b->rot_y < 0) {
            part_b->rot_y = (s16)(part_b->rot_y + BH_SIBERIA_TILT_STEP);
        } else if (part_b->rot_y > 0) {
            part_b->rot_y = (s16)(part_b->rot_y - BH_SIBERIA_TILT_STEP);
        }
        if (part_a->rot_y < 0) {
            part_a->rot_y = (s16)(part_a->rot_y + BH_SIBERIA_TILT_STEP);
        } else if (part_a->rot_y > 0) {
            part_a->rot_y = (s16)(part_a->rot_y - BH_SIBERIA_TILT_STEP);
        }
    }

    if (level_roll != 0) {
        if (part_b->rot_x < 0) {
            part_b->rot_x = (s16)(part_b->rot_x + BH_SIBERIA_TILT_STEP);
            part_a->rot_x = (s16)(part_a->rot_x + BH_SIBERIA_TILT_STEP);
        } else if (part_b->rot_x > 0) {
            part_b->rot_x = (s16)(part_b->rot_x - BH_SIBERIA_TILT_STEP);
            part_a->rot_x = (s16)(part_a->rot_x - BH_SIBERIA_TILT_STEP);
        }
    }
}

void Siberia_Task_064(u8 actor_idx, s16 part_a, s16 part_b, s16 part_c) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    u32 flags = actor->flags;
    s16 part_slot;

    if ((flags & BH_SIBERIA_FLAG_ATTACK_1000) != 0U) {
        u8 step;

        if ((flags & BH_SIBERIA_FLAG_ALT_ATTACK) != 0U) {
            part_slot = part_b;
            step = (u8)WorldGrid_075(actor_idx, 1U, 2, &part_slot, &gSiberiaData_0026);
        } else {
            part_slot = part_c;
            step = (u8)WorldGrid_075(actor_idx, 1U, 2, &part_slot, &gSiberiaData_0027);
        }

        if (step == BH_SIBERIA_GRID_STEP_2) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_1000;
        }
    } else if ((flags & BH_SIBERIA_FLAG_ATTACK_2000) != 0U) {
        part_slot = part_a;
        if ((u8)WorldGrid_075(actor_idx, 1U, 2, &part_slot, &gSiberiaData_0028) ==
            BH_SIBERIA_GRID_STEP_2) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_2000;
        }
    }
}

/* Projects a part-space offset onto world coordinates, queries ground, and places a HUD/target marker. */
static void BhSiberia_UpdateWeaponMarker(BhSiberiaActor *actor, const BhSiberiaPartNode *part, u8 slot_code) {
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s32 ground_y;

    WeaponsAnd_070(&actor->pos_x, part->pos_x, part->pos_y, part->pos_z, &world_x, &world_y, &world_z);
    ground_y = BhSiberia_GetClampedGroundY((s16)world_x, (s16)world_z);
    HudAnd_050((s16)world_x, (s16)ground_y, (s16)world_z, slot_code);
}

void Siberia_Task_065(u8 actor_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaPartNode *parts = BhSiberia_GetParts();
    BhSiberiaEnemyDef *enemy_defs = BhSiberia_GetEnemyDefs();
    void *player_raw = BhSiberia_ResolveHandle(gBhState_0019);
    BhSiberiaPlayer *player = player_raw;
    s16 root_part = actor->part_index;
    s8 part_a = parts[root_part].child_idx;
    s8 part_b = parts[part_a].sibling_idx;
    s8 part_c = parts[part_b].sibling_idx;
    s8 part_b_child = parts[part_b].child_idx;
    s8 part_c_child = parts[part_c].child_idx;
    s8 part_d = parts[part_c].sibling_idx;
    s8 part_d_sib = parts[part_d].sibling_idx;
    s16 aim_pitch;
    s32 dx;
    s32 dz;
    s32 dist_to_player;
    u8 steer_mode;

    aim_pitch = BhSiberia_CalcAimPitch(
        actor->pos_x,
        (s16)(parts[part_a].pos_y + actor->pos_y),
        actor->pos_z
    );
    parts[part_b].rot_y = CameraAnd_028(
        parts[part_b].rot_y,
        aim_pitch,
        BH_SIBERIA_PITCH_LIMIT,
        -BH_SIBERIA_PITCH_LIMIT,
        BH_SIBERIA_PITCH_RATE
    );
    parts[part_c].rot_y = CameraAnd_028(
        parts[part_c].rot_y,
        aim_pitch,
        BH_SIBERIA_PITCH_LIMIT,
        -BH_SIBERIA_PITCH_LIMIT,
        BH_SIBERIA_PITCH_RATE
    );

    SceneAnd_085((s32)actor_idx);
    CameraAnd_036(actor_idx, (s16)part_c);
    CameraAnd_036(actor_idx, (s16)part_b);

    dx = actor->pos_x - player->pos_x;
    dz = actor->pos_z - player->pos_z;
    dist_to_player = (s32)sqrtf((f32)((dx * dx) + (dz * dz)));

    if ((CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_1000) != 0) &&
        (dist_to_player < BH_SIBERIA_ENGAGE_DIST_MAX) &&
        ((actor->flags & BH_SIBERIA_FLAG_ATTACK_MASK) == 0U)) {
        if (dist_to_player < BH_SIBERIA_MELEE_DIST_MAX) {
            if (CameraAnd_046(actor_idx, 1, 0x32U) != 0) {
                actor->timer_1e = 0x0A;
                actor->sub_state_36 = 0U;
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_2000;
            }
        } else {
            Vec3s local_pos = { 0x64, -0x2B, 0xB9 };
            s32 world_offset[3];
            BhSiberiaEnemyDef *def = &enemy_defs[actor->type_id];

            SceneAnd_080(part_c, &local_pos.x, world_offset);
            if ((actor->flags & BH_SIBERIA_FLAG_ALT_ATTACK) != 0U) {
                def->target_offset.x = (s16)(world_offset[0] + 0x0D);
                def->target_offset.y = (s16)(world_offset[1] + 0x37);
                def->target_offset.z = (s16)(world_offset[2] + 1);
            } else {
                def->target_offset.x = (s16)(world_offset[0] - 0x0D);
                def->target_offset.y = (s16)(world_offset[1] + 0x35);
                def->target_offset.z = (s16)(world_offset[2] + 1);
            }

            if (CameraAnd_046(actor_idx, 0, 0x64U) != 0) {
                actor->sub_state_36 = 0U;
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_1000;
                actor->timer_1e = ((player->state_flags & 2U) != 0U) ? 5 : 0x0F;
            }
        }
    }

    Siberia_Task_064(actor_idx, (s16)part_a, (s16)part_b_child, (s16)part_c_child);

    if ((gBhState_0017 & 3U) == 0U) {
        if (actor->counter_3c != BH_SIBERIA_COUNTER_DISABLED) {
            BhSiberia_UpdateWeaponMarker(actor, &parts[part_d_sib], (u8)actor->counter_3c);
        }
        if (actor->counter_3d != BH_SIBERIA_COUNTER_DISABLED) {
            BhSiberia_UpdateWeaponMarker(actor, &parts[part_d], (u8)actor->counter_3d);
        }
    }

    CameraAnd_020(actor_idx);

    if (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_2000) != 0) {
        if (actor->flight_mode_4e == 0) {
            steer_mode = BH_SIBERIA_STEER_BANK_ROLL;
        } else if (dist_to_player < BH_SIBERIA_CLOSE_DIST_LIMIT) {
            steer_mode = BH_SIBERIA_STEER_PITCH_DOWN;
        } else if (dist_to_player >= BH_SIBERIA_FAR_DIST_LIMIT) {
            steer_mode = BH_SIBERIA_STEER_PITCH_UP;
        } else {
            steer_mode = BH_SIBERIA_STEER_BANK_ROLL;
        }
    } else {
        steer_mode = BH_SIBERIA_STEER_LEVEL;
    }

    actor->steer_mode = steer_mode;
    Siberia_Task_063(
        actor_idx,
        BH_SIBERIA_HOVER_ALTITUDE_BASE,
        steer_mode,
        (s16)part_d,
        (s16)part_d_sib,
        0x1F40,
        -0x1388,
        0x9C4,
        BH_SIBERIA_WAVE_DEFAULT_DAMPING
    );

    if (actor->timer_1e != 0) {
        actor->timer_1e = (s16)(actor->timer_1e - 1);
    }
}

void Siberia_Task_066(u8 actor_idx) {
    WaveAnd_062(actor_idx, 0x1E);
    CameraAnd_047(actor_idx);
}

/* Spawns explosion debris and directional exhaust smoke for an articulated thruster part. */
static void BhSiberia_EmitPartDebrisFx(
    u8 actor_idx,
    BhSiberiaActor *actor,
    const BhSiberiaPartNode *parent_part,
    s16 child_idx,
    const BhSiberiaPartNode *child_part,
    u16 fx_scale,
    u16 angle_offset
) {
    s32 world_x;
    s32 world_y;
    s32 world_z;
    u16 exhaust_angle = (u16)((actor->yaw + angle_offset) & BH_SIBERIA_FULL_ANGLE_MASK);
    f32 vel_x;
    f32 vel_z;
    s16 fx_handle;

    WeaponsAnd_070(
        &actor->pos_x,
        (s16)(child_part->pos_x + parent_part->pos_x),
        (s16)(child_part->pos_y + parent_part->pos_y),
        (s16)(child_part->pos_z + parent_part->pos_z),
        &world_x,
        &world_y,
        &world_z
    );
    DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x50U, 0U);

    vel_x = (f32)(((f64)(f32)sins(exhaust_angle) / BH_SIBERIA_TRIG_SCALE) * BH_SIBERIA_DEBRIS_VEL_SCALE);
    vel_z = (f32)(((f64)(f32)coss(exhaust_angle) / BH_SIBERIA_TRIG_SCALE) * -BH_SIBERIA_DEBRIS_VEL_SCALE);
    fx_handle = HudAnd_018(
        (s16)world_x,
        (s16)world_y,
        (s16)world_z,
        0x40,
        -8,
        fx_scale,
        BhSiberia_FindNodePtr(actor_idx, child_idx),
        1U
    );
    HudAnd_020((BH_SIBERIA_QUARTER_TURN - actor->yaw) & BH_SIBERIA_FULL_ANGLE_MASK, 0, 0, fx_handle);
    HudAnd_021((s8)(s32)vel_x, 0x0F, (s8)(s32)vel_z, fx_handle);
    CameraAnd_065(child_idx);
}

void Siberia_Task_067(u8 actor_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaPartNode *parts = BhSiberia_GetParts();
    BhSiberiaEnemyDef *enemy_defs = BhSiberia_GetEnemyDefs();
    s8 part_a = parts[actor->part_index].child_idx;
    s8 part_b = parts[part_a].sibling_idx;
    s8 part_c = parts[part_b].sibling_idx;
    s8 part_c_child = parts[part_c].child_idx;
    s8 part_d = parts[part_c].sibling_idx;
    s8 part_d_child = parts[part_d].child_idx;
    s8 part_e = parts[part_d].sibling_idx;
    s8 part_e_sib = parts[part_e].sibling_idx;

    if ((actor->flags & BH_SIBERIA_FLAG_INIT_DONE) == 0U) {
        u16 fx_scale = (u16)enemy_defs[actor->type_id].explosion_scale;

        BhSiberia_EmitPartDebrisFx(
            actor_idx,
            actor,
            &parts[part_c],
            (s16)part_c_child,
            &parts[part_c_child],
            fx_scale,
            BH_SIBERIA_HALF_TURN
        );
        BhSiberia_EmitPartDebrisFx(
            actor_idx,
            actor,
            &parts[part_d],
            (s16)part_d_child,
            &parts[part_d_child],
            fx_scale,
            0U
        );
        actor->timer_2c = BH_SIBERIA_PARTS_READY_TIMER;
        return;
    }

    Siberia_Task_063(
        actor_idx,
        BH_SIBERIA_TURRET_ALTITUDE_BASE,
        BH_SIBERIA_STEER_LEVEL,
        (s16)part_e,
        (s16)part_e_sib,
        0x1F40,
        -0x1388,
        0x9C4,
        BH_SIBERIA_WAVE_DEFAULT_DAMPING
    );

    if (actor->timer_2c == 1) {
        BhSiberiaEnemyDef *def = &enemy_defs[actor->type_id];

        if ((def->flags_54 & BH_SIBERIA_DEF_FLAG_CLEAR_HUD) != 0U) {
            if (actor->counter_3c != BH_SIBERIA_COUNTER_DISABLED) {
                HudAnd_051(actor->counter_3c);
            }
            if (actor->counter_3d != BH_SIBERIA_COUNTER_DISABLED) {
                HudAnd_051(actor->counter_3d);
            }
        }
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)def->explosion_scale,
            6U
        );
    }
}

void Siberia_Task_068(u8 actor_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaPartNode *parts = BhSiberia_GetParts();

    if ((Core_Routine_037() % 50) == 0) {
        WaveAnd_062(actor_idx, 0x199);
    }

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_1000) != 0U) {
        s8 part_1 = parts[actor->part_index].child_idx;
        s8 part_2 = parts[part_1].child_idx;
        s8 part_3 = parts[part_1].sibling_idx;
        s8 part_4 = parts[part_3].sibling_idx;
        s8 part_5 = parts[part_4].child_idx;
        s8 part_6 = parts[part_4].sibling_idx;
        s8 part_7 = parts[part_6].child_idx;
        s8 part_8 = parts[part_7].child_idx;
        s16 part_ids[BH_SIBERIA_PART_CHAIN_MAX];
        u8 step;

        part_ids[0] = (s16)part_1;
        part_ids[1] = (s16)part_2;
        part_ids[2] = (s16)parts[part_2].child_idx;
        part_ids[3] = (s16)part_3;
        part_ids[4] = (s16)parts[part_3].child_idx;
        part_ids[5] = (s16)part_4;
        part_ids[6] = (s16)part_5;
        part_ids[7] = (s16)parts[part_5].child_idx;
        part_ids[8] = (s16)part_6;
        part_ids[9] = (s16)part_7;
        part_ids[10] = (s16)part_8;
        part_ids[11] = (s16)part_8;

        step = (u8)WorldGrid_075(actor_idx, 0xBU, 2, part_ids, &gSiberiaData_0029);

        if (parts[part_1].state_0e == 8) {
            s32 world_x = 0;
            s32 world_y = 0;
            s32 world_z = 0;

            if (actor->sub_state_36 == 1U) {
                WeaponsAnd_070(&actor->pos_x, -0x3C, -0x32, 0x8A, &world_x, &world_y, &world_z);
            } else if (actor->sub_state_36 == 2U) {
                WeaponsAnd_070(&actor->pos_x, 0x3C, -0x32, 0x8A, &world_x, &world_y, &world_z);
            }
            DestructiblesAnd_028(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                0xC8,
                5,
                0,
                0x28U,
                0xC8U,
                0xE1U,
                0xE1U,
                0xE1U
            );
        }

        if (step == BH_SIBERIA_GRID_STEP_2) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_1000;
        }
    }
}

s32 Siberia_Task_069(u8 actor_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    BhSiberiaPartNode *parts = BhSiberia_GetParts();
    void *player_raw = BhSiberia_ResolveHandle(gBhState_0019);
    BhSiberiaPlayer *player = player_raw;
    s32 hit_player = 0;

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_2000) != 0U) {
        s16 root_part = actor->part_index;
        s8 part_1 = parts[root_part].child_idx;
        s8 part_2 = parts[part_1].child_idx;
        s8 part_3 = parts[part_1].sibling_idx;
        s8 part_4 = parts[part_3].sibling_idx;
        s8 part_5 = parts[part_4].child_idx;
        s8 part_6 = parts[part_5].child_idx;
        s8 part_7 = parts[part_4].sibling_idx;
        s8 part_8 = parts[part_7].child_idx;
        s16 part_ids[BH_SIBERIA_PART_CHAIN_MAX];
        u8 step;
        s32 world_x;
        s32 world_y;
        s32 world_z;

        part_ids[0] = root_part;
        part_ids[1] = (s16)part_1;
        part_ids[2] = (s16)part_2;
        part_ids[3] = (s16)parts[part_2].child_idx;
        part_ids[4] = (s16)part_3;
        part_ids[5] = (s16)parts[part_3].child_idx;
        part_ids[6] = (s16)part_4;
        part_ids[7] = (s16)part_5;
        part_ids[8] = (s16)part_6;
        part_ids[9] = (s16)part_7;
        part_ids[10] = (s16)part_8;
        part_ids[11] = (s16)parts[part_8].child_idx;

        step = (u8)WorldGrid_075(actor_idx, 0xCU, 4, part_ids, &gSiberiaData_0030);

        if ((actor->sub_state_36 == 2U) && (parts[part_1].state_0e == 2)) {
            gArenaWork_0071 = (s16)CameraAnd_053(actor_idx, 0x64, 0U);
            if (gArenaWork_0071 != 0) {
                u16 push_angle = (u16)((actor->yaw + BH_SIBERIA_QUARTER_TURN) & BH_SIBERIA_FULL_ANGLE_MASK);
                f32 push_x = (f32)((f64)(f32)sins(push_angle) / BH_SIBERIA_TRIG_SCALE);
                f32 push_z = (f32)(-((f64)(f32)coss(push_angle) / BH_SIBERIA_TRIG_SCALE));
                s8 vel_x = (s8)(s32)(push_x * BH_SIBERIA_PUSH_VEL_SCALE);
                s8 vel_z = (s8)(s32)(push_z * BH_SIBERIA_PUSH_VEL_SCALE);

                WeaponsAnd_046(&player->pos_x, (s16)(gGameData_0006 * 4), actor->pos_x, actor->pos_z);
                if (player->type_id == 0U) {
                    VehiclePhysics_035(&player->pos_x, (u16)actor->yaw, 0, BH_SIBERIA_PUSH_SPEED_FOOT);
                    WaveAnd_062(actor_idx, 0x134);
                    WaveAnd_062(actor_idx, 2);
                    if ((gBhConst_0001 & 3) == 3) {
                        HudAnd_033(
                            player->pos_x,
                            player->pos_y,
                            player->pos_z,
                            vel_x,
                            -0x50,
                            vel_z,
                            0xB4U,
                            5U,
                            0x10U,
                            0x80U,
                            0xFFU,
                            0U,
                            0U,
                            0xFFU
                        );
                    }
                } else {
                    VehiclePhysics_035(&player->pos_x, (u16)actor->yaw, 0, BH_SIBERIA_PUSH_SPEED_VEHICLE);
                    WaveAnd_062(actor_idx, 0x135);
                    HudAnd_011(
                        player->pos_x,
                        player->pos_y,
                        player->pos_z,
                        vel_x,
                        -0x50,
                        vel_z,
                        0xB4U,
                        0xFFU,
                        0x28U,
                        0x14U,
                        0xFFU,
                        0xFFU,
                        0xC8U
                    );
                }
                hit_player = 1;
            } else {
                WaveAnd_062(actor_idx, 0x134);
            }
        }

        if (step == BH_SIBERIA_GRID_STEP_1) {
            WeaponsAnd_070(&actor->pos_x, 0x3C, -0x32, 0x8A, &world_x, &world_y, &world_z);
            DestructiblesAnd_028(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                0xC8,
                5,
                0,
                0x28U,
                0xC8U,
                0xE1U,
                0xE1U,
                0xE1U
            );
        }

        WeaponsAnd_070(
            &actor->pos_x,
            (s16)(parts[part_6].pos_x + parts[part_4].pos_x + parts[part_5].pos_x),
            (s16)(parts[part_6].pos_y + parts[part_4].pos_y + parts[part_5].pos_y),
            (s16)(parts[part_6].pos_z + parts[part_4].pos_z + parts[part_5].pos_z),
            &world_x,
            &world_y,
            &world_z
        );
        if ((gSiberiaData_0031 == 0U) &&
            (world_y < (PlayerControl_012((s16)world_x, (s16)world_z) >> 8))) {
            gSiberiaData_0031 = 1U;
            DestructiblesAnd_028(
                (s16)world_x,
                (s16)world_y,
                (s16)world_z,
                0xC8,
                5,
                0,
                0x28U,
                0xC8U,
                0xE1U,
                0xE1U,
                0xE1U
            );
        }

        if (step == BH_SIBERIA_GRID_STEP_4) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_2000;
            gSiberiaData_0031 = 0U;
        }
    }

    return hit_player;
}

void Siberia_Task_070(u8 actor_idx, s16 part_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    s16 part_slot = part_idx;

    if ((u8)WorldGrid_075(actor_idx, 1U, 2, &part_slot, &gSiberiaData_0032) ==
        BH_SIBERIA_GRID_STEP_1) {
        actor->sub_state_36 = 0U;
    }
}

void Siberia_Task_071(u8 actor_idx) {
    BhSiberiaActor *actor = &BhSiberia_GetActors()[actor_idx];
    f32 dir_x;
    f32 dir_y;
    f32 dir_z;
    s16 trail_x;
    s16 trail_y;
    s16 trail_z;

    WaveAnd_062(actor_idx, 0x19B);
    dir_x = (f32)(actor->pos_x / 4) - gBhConstFlt_0062;
    dir_y = 0.0f;
    dir_z = (f32)(actor->pos_z / 4) - gBhConstFlt_0064;
    guNormalize(&dir_x, &dir_y, &dir_z);

    dir_x *= BH_SIBERIA_TRAIL_OFFSET_DIST;
    dir_z *= BH_SIBERIA_TRAIL_OFFSET_DIST;
    trail_x = (s16)((f32)actor->pos_x - dir_x);
    trail_z = (s16)((f32)actor->pos_z - dir_z);
    trail_y = (s16)((PlayerControl_012(trail_x, trail_z) >> 8) + BH_SIBERIA_TRAIL_Y_OFFSET);

    if ((gBhState_0017 & 7U) == 0U) {
        u16 rand_size = (u16)Core_Routine_037();
        s32 rand_life = Core_Routine_037();

        DestructiblesAnd_028(
            trail_x,
            trail_y,
            trail_z,
            (s16)(((s32)rand_size % 200) + 0x12C),
            (s8)((rand_life % 20) + 0x0A),
            0,
            0x32U,
            0xDCU,
            0xE1U,
            0xE1U,
            0xE1U
        );
    }
}
