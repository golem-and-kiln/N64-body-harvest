/* Java era enemy dispatch tasks for movement, underwater/hover checks, explosions, and articulated attacks. */
#include "game_api.h"
#include "eras/era_java_dispatch.h"

STATIC_ASSERT(sizeof(BhJavaActor) == BH_JAVA_ACTOR_STRIDE, "BhJavaActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhJavaTrackActor) == BH_JAVA_ACTOR_STRIDE, "BhJavaTrackActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhJavaArenaPart) == BH_JAVA_PART_STRIDE, "BhJavaArenaPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhJavaEnemyDef) == BH_JAVA_ENEMY_DEF_STRIDE, "BhJavaEnemyDef must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhJavaTrackEntry) == BH_JAVA_TRACK_ENTRY_STRIDE, "BhJavaTrackEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhJavaColorRgb) == BH_JAVA_COLOR_RGB_STRIDE, "BhJavaColorRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhJavaAnimFrame16) == BH_JAVA_ANIM_FRAME_STRIDE, "BhJavaAnimFrame16 must be 0x10 bytes");

/* Resolves the active player/vehicle pointer stored in gBhState_0019 without plain pointer casts. */
static BhJavaPlayerTarget *BhJava_GetPlayerTarget(void) {
    BhJavaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Calls CameraAnd_041 and returns its $v0 fire-window check result. */
static s32 BhJava_CheckFireWindow(u8 actor_id, s32 mode, s16 yaw_off, s16 pitch_off) {
    void *fn_raw = CameraAnd_041;
    BhJavaFireCheckFn fn = fn_raw;

    return fn(actor_id, mode, yaw_off, pitch_off);
}

/* Calls WeaponsAnd_001 and returns its signed $v0 query result (-1 on failure). */
static s32 BhJava_QueryGroundHeight(s16 pos_x, s16 pos_z, s16 *out_y) {
    void *fn_raw = WeaponsAnd_001;
    BhJavaGroundQueryFn fn = fn_raw;

    return fn(pos_x, pos_z, out_y);
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f64 BhJava_FixedCosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_JAVA_TRIG_SCALE;
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f64 BhJava_FixedSinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_JAVA_TRIG_SCALE;
}

/* Checks whether a track entry has cleared its submerged movement flag. */
static s32 BhJava_ShouldClearSubmerged(u8 track_idx, u32 stop_mask) {
    void *entries_raw = &gBhState_0016;
    const BhJavaTrackEntry *entries = entries_raw;
    u32 shifted = entries[track_idx].flags >> BH_JAVA_TRACK_SHIFT;

    return ((shifted & BH_JAVA_TRACK_BIT_ACTIVE) == 0U) || ((shifted & stop_mask) != 0U);
}

void Java_Task_060(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;

    WaveAnd_062(actor_id, 0x25);
    actors[actor_id].speed = 0;
}

void Java_Task_061(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    BhJavaActor *actor = &actors[actor_id];
    BhJavaPlayerTarget *player = BhJava_GetPlayerTarget();

    WaveAnd_062(actor_id, 0x25);
    if ((actor->flags & BH_JAVA_FLAG_HUD_ACTIVE) != 0U) {
        HudAnd_033(actor->pos_x, actor->pos_y, actor->pos_z,
                   0, 1, 0, 0x50U, 4U, 0xAU, 0xFFU, 0xC8U, 0x32U, 0U, 0xFFU);
    }

    if ((actor->flags & BH_JAVA_FLAG_AIRBORNE) != 0U) {
        if (actor->vel_y < 0) {
            actor->flags &= ~BH_JAVA_FLAG_AIRBORNE;
        }
    } else {
        s32 dist = CameraAnd_012(&actor->pos_x, &player->pos_x);

        if (dist < 0x258) {
            BuildingsAnd_026(actor_id, 0xC8);
        } else {
            BuildingsAnd_026(actor_id, 0x190);
        }

        if ((actor->flags & BH_JAVA_FLAG_ATTACK_2000) != 0U) {
            if (actor->timer_2c != 0) {
                actor->timer_2c = (s16)(actor->timer_2c - 1);
            }
            if ((actor->timer_2c >= 9) && ((actor->timer_2c & 1) != 0)) {
                actor->anim_4c = (s16)(actor->anim_4c + 1);
            }
            if (actor->timer_2c == 2) {
                s32 fx_x;
                s32 fx_y;
                s32 fx_z;
                u16 yaw;

                WeaponsAnd_071(&actor->pos_x, 0, &fx_x, &fx_y, &fx_z);
                yaw = (u16)actor->yaw;
                if (BhJava_CheckFireWindow(actor_id, 0, 0, 0x1194) != 0) {
                    s8 vel_x = (s8)(s32)(BhJava_FixedCosNorm(yaw) * 100.0);
                    s8 vel_z = (s8)(s32)(BhJava_FixedSinNorm(yaw) * 100.0);

                    HudAnd_033((s16)fx_x, (s16)fx_y, (s16)fx_z, vel_x, -0x2E, vel_z,
                               0x96U, 7U, 0x1EU, 0x14U, 0xC8U, 0x32U, 0U, 0xFFU);
                    actor->cooldown_1e = 0x28;
                    WaveAnd_062(actor_id, 0xCD);
                }
            }
            if (actor->timer_2c < 3) {
                actor->anim_4c = (s16)(actor->anim_4c / 2);
            }
            if (actor->timer_2c == 0) {
                actor->anim_4c = 0;
                actor->flags &= ~BH_JAVA_FLAG_ATTACK_2000;
            }
        } else {
            PlayerControl_012(actor->pos_x, actor->pos_z);
            if ((dist < 0x190) && (actor->cooldown_1e == 0)) {
                actor->timer_2c = 0x20;
                actor->flags |= BH_JAVA_FLAG_ATTACK_2000;
            }
        }
    }

    BuildingsAnd_030(actor_id);
    CameraAnd_050(actor_id, 0xFA, 0xF0);
    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }
}

void Java_Task_062(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    void *defs_raw = &gArenaWork_0010;
    const BhJavaEnemyDef *enemy_defs = defs_raw;
    BhJavaActor *actor = &actors[actor_id];
    u32 flags = actor->flags;
    u8 type_id = actor->type_id;
    u32 airborne;

    if ((flags & BH_JAVA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((flags & BH_JAVA_FLAG_INIT_DONE) == 0U) {
        u16 radius = (u16)(u32)((f64)enemy_defs[type_id].radius_base * BH_JAVA_DEBRIS_RADIUS_SCALE);

        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, radius, 0U);
        actor->timer_2c = BH_JAVA_TIMER_ARMED;
        actor->flags |= BH_JAVA_FLAG_AIRBORNE;
        return;
    }

    airborne = flags & BH_JAVA_FLAG_AIRBORNE;
    if (airborne != 0U) {
        actor->vel_y = (s16)(actor->vel_y + 0x40);
        airborne = actor->flags & BH_JAVA_FLAG_AIRBORNE;
    }

    if (((airborne == 0U) || ((actor->ground_flags_47 & BH_JAVA_GROUND_FLAG_STEP) != 0U)) &&
        (actor->timer_2c >= BH_JAVA_BLAST_DELAY_TICKS)) {
        if (gArenaWork_0009 >= (s32)actor->pos_y) {
            DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z,
                                 (u16)(enemy_defs[actor_id].radius_base * 3), 0U);
            DestructiblesAnd_033(actor->pos_x, actor->pos_y, actor->pos_z, 0xFF, 2U);
            actor->timer_2c = 0;
        } else {
            DestructiblesAnd_028(actor->pos_x, actor->pos_y, actor->pos_z,
                                 0xC8, 8, 6, 0x1EU, 0xC8U, 0xC8U, 0x32U, 0U);
            WaveAnd_046(actor->pos_x, actor->pos_y, actor->pos_z, BH_JAVA_WAVE_PULSE_SPEED);
            DestructiblesAnd_031(actor->pos_x, (s16)(actor->pos_y + 5), actor->pos_z, 0x78, 0x14);
            if ((actor->flags & BH_JAVA_FLAG_AIRBORNE) == 0U) {
                actor->timer_2c = BH_JAVA_BLAST_RETRY_TICKS;
            } else {
                actor->timer_2c = 1;
            }
        }
    }

    if ((actor->timer_2c < BH_JAVA_BLAST_DELAY_TICKS) &&
        (actor->timer_2c != 0) &&
        ((actor->timer_2c % BH_JAVA_SPARK_PERIOD) == 0) &&
        (gArenaWork_0009 < (s32)actor->pos_y)) {
        HudAnd_033(actor->pos_x, actor->pos_y, actor->pos_z,
                   0, 1, 0, 0x3CU, 8U, 0xCU, 0xFFU, 0xC8U, 0x32U, 0U, 0xFFU);
    }

    if (actor->timer_2c == 1) {
        DestructiblesAnd_034(actor->pos_x, actor->pos_y, actor->pos_z,
                             (u16)(enemy_defs[type_id].radius_base * 2), 0U, &gJavaData_0014);
    }
}

void Java_Task_063(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    BhJavaActor *actor = &actors[actor_id];

    if (((actor->flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U) &&
        (CameraAnd_018((s32)actor_id) != 0) &&
        (WeaponsAnd_074(&actor->pos_x, 0, 0, 0, 0) != NULL)) {
        WaveAnd_062(actor_id, 0x65);
        actor->cooldown_1e = 0x1E;
    }
}

void Java_Task_064(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    BhJavaActor *actor = &actors[actor_id];

    BuildingsAnd_048((s32)actor_id);
    if ((actor->flags & BH_JAVA_FLAG_SKIP_UPDATE) == 0U) {
        BuildingsAnd_049(actor_id);
    }

    if (((actor->flags & BH_JAVA_FLAG_SUBMERGED) != 0U) &&
        (TerrainCollision_117((s8)(actor->pos_x >> 8), (s8)(actor->pos_z >> 8), 0x800U) != 0) &&
        (WeaponsAnd_074(&actor->pos_x, 0, 0, 0, 0) != NULL)) {
        WaveAnd_062(actor_id, 0x65);
        actor->cooldown_1e = 0x1E;
    }
}

void Java_Task_065(s32 actor_id_arg) {
    u8 actor_id = (u8)(actor_id_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    BhJavaActor *actor = &actors[actor_id];
    void *track_actor_raw = actor;
    const BhJavaTrackActor *track_actor = track_actor_raw;

    if (((actor->flags & BH_JAVA_FLAG_SKIP_UPDATE) == 0U) &&
        ((BuildingsAnd_024(actor_id) != 0) ||
         (BuildingsAnd_022(actor_id, BH_JAVA_BUILDING_QUERY_FLAG) != 0))) {
        Java_Task_063(actor_id);
    } else {
        Java_Task_064(actor_id);
        if (((gBhState_0017 & BH_JAVA_SLOT_MASK_MID4) == ((u32)actor_id & BH_JAVA_SLOT_MASK_MID4)) &&
            ((actor->flags & BH_JAVA_FLAG_SUBMERGED) != 0U) &&
            (BhJava_ShouldClearSubmerged(track_actor->track_idx, BH_JAVA_TRACK_BIT_STOP_A) != 0)) {
            actor->flags &= ~BH_JAVA_FLAG_SUBMERGED;
        }
    }

    WorldGrid_058(actor_id);
    if (actor->cooldown_1e > 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 4);
    } else {
        actor->cooldown_1e = 0;
    }
}

void Java_Task_066(s32 actor_id_arg) {
    u8 actor_id = (u8)(actor_id_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    BhJavaActor *actor = &actors[actor_id];
    void *track_actor_raw = actor;
    const BhJavaTrackActor *track_actor = track_actor_raw;

    if (((actor->flags & BH_JAVA_FLAG_SKIP_UPDATE) == 0U) &&
        ((BuildingsAnd_024(actor_id) != 0) ||
         (BuildingsAnd_022(actor_id, BH_JAVA_BUILDING_QUERY_FLAG) != 0))) {
        CameraAnd_026((s32)actor_id, 0x3E8);
        Java_Task_063(actor_id);
    } else {
        Java_Task_064(actor_id);
        if (((actor->flags & BH_JAVA_FLAG_SUBMERGED) != 0U) &&
            ((gBhState_0017 & BH_JAVA_SLOT_MASK_LOW6) == ((u32)actor_id & BH_JAVA_SLOT_MASK_LOW6)) &&
            (BhJava_ShouldClearSubmerged(track_actor->track_idx, BH_JAVA_TRACK_BIT_STOP_B) != 0)) {
            actor->flags &= ~BH_JAVA_FLAG_SUBMERGED;
        }
    }

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }
    WorldGrid_058(actor_id);
    SceneAnd_056(actor_id, 0x100, 0x1000);
    BuildingsAnd_028(actor_id);
    BuildingsAnd_030(actor_id);
    WaveAnd_062(actor_id, 7);
}

void Java_Task_067(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    void *defs_raw = &gArenaWork_0010;
    const BhJavaEnemyDef *enemy_defs = defs_raw;
    BhJavaActor *actor = &actors[actor_id];
    u32 flags = actor->flags;

    if ((flags & BH_JAVA_FLAG_ACTIVE_MASK) == 0U) {
        return;
    }

    if ((flags & BH_JAVA_FLAG_INIT_DONE) == 0U) {
        u16 radius = (u16)(u32)((f64)enemy_defs[actor->type_id].radius_base * BH_JAVA_DEBRIS_RADIUS_SCALE);

        actor->timer_2c = BH_JAVA_TIMER_ARMED;
        actor->vel_y = 0;
        actor->flags = flags | BH_JAVA_FLAG_AIRBORNE;
        actor->spin_step = 0;
        actor->target_x = (s16)(actor_id & 1U);
        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, radius, 0U);
        return;
    }

    if ((flags & BH_JAVA_FLAG_AIRBORNE) != 0U) {
        s32 water_y = gArenaWork_0009;

        if (water_y < (s32)actor->pos_y) {
            s32 yaw_delta;

            if ((actor->target_x != 0) && (actor->spin_step >= BH_JAVA_SPIN_STEP_MIN)) {
                actor->spin_step = (s16)(actor->spin_step - 1);
            } else if ((actor->target_x == 0) && (actor->spin_step < BH_JAVA_SPIN_STEP_MAX)) {
                actor->spin_step = (s16)(actor->spin_step + 1);
            }
            yaw_delta = (s32)actor->spin_step * BH_JAVA_SPIN_YAW_STEP;
            actor->aim_yaw = (s16)(actor->aim_yaw + yaw_delta);
            actor->yaw = (s16)(actor->yaw + yaw_delta);
            actor->vel_y = (s16)(actor->vel_y + 0x60);
            actor->speed = (s16)(actor->speed + 0x10);
        }

        actor->roll_08 = (s16)(actor->spin_step << 8);
        actor->anim_yaw = (s16)(actor->vel_y * -4);
        if ((actor->timer_2c & 3) == 0) {
            DestructiblesAnd_028(actor->pos_x, actor->pos_y, actor->pos_z,
                                 0xFA, 2, 2, 0x1EU, 0xC8U, 0x82U, 0x82U, 0x82U);
        }
        if ((water_y < (s32)actor->slot_30) && ((s32)actor->pos_y < water_y)) {
            actor->spin_step = 0;
            actor->speed = (s16)(actor->speed >> 1);
            actor->vel_y = (s16)(actor->vel_y >> 1);
        }
    }

    CameraAnd_080(actor_id, (s32)enemy_defs[actor->type_id].radius_base, 3);
}

void Java_Task_068(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    void *defs_raw = &gArenaWork_0010;
    const BhJavaEnemyDef *enemy_defs = defs_raw;
    void *colors_raw = &gJavaData_0015;
    const BhJavaColorRgb *colors = colors_raw;
    BhJavaPlayerTarget *player = BhJava_GetPlayerTarget();
    BhJavaActor *actor = &actors[actor_id];
    s16 ground_y = 0;

    if (((actor->flags & BH_JAVA_FLAG_ATTACK_2000) == 0U) &&
        (BhJava_QueryGroundHeight(actor->pos_x, actor->pos_z, &ground_y) != BH_JAVA_QUERY_INVALID)) {
        actor->flags |= BH_JAVA_FLAG_LOCK_HEIGHT;
        actor->pos_y = (s16)(ground_y - 0x1E);
    }

    if ((CameraAnd_012(&player->pos_x, &actor->pos_x) < 0x5DC) &&
        ((actor->pos_y < player->pos_y) || ((actor->flags & BH_JAVA_FLAG_LOCK_HEIGHT) != 0U))) {
        CameraAnd_046(actor_id, 0, 0U);
    }

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }

    if (actor->timer_2c != 0) {
        actor->timer_2c = (s16)(actor->timer_2c - 1);
    } else {
        actor->timer_2c = (s16)(Core_Routine_037() % 8);
        HudAnd_044(0x3C, enemy_defs[actor->type_id].radius_base,
                   (u8)((Core_Routine_037() % 6) + 6),
                   actor->pos_x, (s16)(actor->pos_y + 0x28), actor->pos_z);
        if ((Core_Routine_037() % 10) != 0) {
            WaveAnd_058(&actor->pos_x, 0x13F, actor->pos_x, actor->pos_y, actor->pos_z, -1.0f);
        }
    }

    if ((actor->flags & BH_JAVA_FLAG_HUD_ACTIVE) != 0U) {
        const BhJavaColorRgb *color = &colors[Core_Routine_037() % 4];

        HudAnd_033(actor->pos_x, (s16)(actor->pos_y + 0x80), actor->pos_z,
                   0, 0x7F, 0, 0x5AU, 0xCU, 0xAU, 0xFFU,
                   color->r, color->g, color->b, 0x96U);
    }

    WaveAnd_062(actor_id, 0xCB);
}

void Java_Task_069(s32 actor_id_arg) {
    u8 actor_id = (u8)(actor_id_arg & 0xFF);
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    void *colors_raw = &gJavaData_0015;
    const BhJavaColorRgb *colors = colors_raw;
    BhJavaActor *actor = &actors[actor_id];
    u32 flags = actor->flags;

    if (((flags & BH_JAVA_FLAG_INIT_DONE) == 0U) && ((flags & BH_JAVA_FLAG_ACTIVE_MASK) != 0U)) {
        actor->timer_2c = 0x50;
        HudAnd_070(actor->pos_x, actor->pos_y, actor->pos_z,
                   0x7D0, colors[0].r, colors[0].g, colors[0].b);
        return;
    }

    if (((s32)actor->timer_2c % ((Core_Routine_037() % 10) + 4)) == 0) {
        s16 color_idx = (s16)(Core_Routine_037() % 4);
        s16 fx_x = (s16)(((Core_Routine_037() % 90) + actor->pos_x) - 0x2D);
        s16 fx_y = (s16)((Core_Routine_037() % 160) + actor->pos_y);
        s16 fx_z = (s16)(((Core_Routine_037() % 90) + actor->pos_z) - 0x2D);
        const BhJavaColorRgb *color = &colors[color_idx];
        s32 life = ((Core_Routine_037() % 400) + 0x64) & 0xFFFF;

        HudAnd_070(fx_x, fx_y, fx_z, life, color->r, color->g, color->b);
        HudAnd_033(fx_x, fx_y, fx_z, 0, 0x7F, 0, 0x64U, 0xCU, 8U, 0xFFU,
                   color->r, color->g, color->b, 0x96U);
    }

    if (actor->timer_2c == 1) {
        WaveAnd_058(&actor->pos_x, 0xEB, actor->pos_x, actor->pos_y, actor->pos_z, -1.0f);
        HudAnd_070(actor->pos_x, actor->pos_y, actor->pos_z,
                   0x7D0, colors[0].r, colors[0].g, colors[0].b);
    }
}

void Java_Task_070(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhJavaArenaPart *parts = parts_raw;
    void *defs_raw = &gArenaWork_0010;
    BhJavaEnemyDef *enemy_defs = defs_raw;
    void *frames_raw = &gJavaData_0016;
    BhJavaAnimFrame16 *anim_frames = frames_raw;
    BhJavaActor *actor = &actors[actor_id];
    u8 step = actor->anim_step;
    u8 root_child = parts[actor->part_index].child_idx;
    u8 part_idx = (u8)parts[root_child].next_idx;
    s32 local_y = 0;
    s32 local_z = 0;

    if ((s32)step < BH_JAVA_ANIM_STEP_DRAW_LIMIT) {
        BhJavaArenaPart *part = &parts[part_idx];
        u16 yaw = part->rot_z;
        s32 local_x = (s32)part->pos_x + BH_JAVA_PART_X_OFFSET;
        f64 cos_1 = BhJava_FixedCosNorm(yaw);
        f64 sin_1 = BhJava_FixedSinNorm(yaw);
        f64 sin_2;
        f64 cos_2;
        s32 world_a_x;
        s32 world_a_y;
        s32 world_a_z;
        s32 world_b_x;
        s32 world_b_y;
        s32 world_b_z;

        local_y = (s32)(((f64)part->pos_y + (BH_JAVA_PART_Y_OFFSET * cos_1)) - (sin_1 * 0.0));
        sin_2 = BhJava_FixedSinNorm(yaw);
        cos_2 = BhJava_FixedCosNorm(yaw);
        local_z = (s32)((cos_2 * 0.0) + ((f64)part->pos_z + (BH_JAVA_PART_Y_OFFSET * sin_2)));

        WeaponsAnd_070(&actor->pos_x, (s16)local_x, (s16)local_y, (s16)local_z,
                       &world_a_x, &world_a_y, &world_a_z);
        WeaponsAnd_070(&actor->pos_x, (s16)(-local_x), (s16)local_y, (s16)local_z,
                       &world_b_x, &world_b_y, &world_b_z);
        HudAnd_078((s16)world_a_x, (s16)world_a_y, (s16)world_a_z,
                   (s16)world_b_x, (s16)world_b_y, (s16)world_b_z, 1);
    }

    if (parts[part_idx].state_0e == 0) {
        if ((s32)step == BH_JAVA_ANIM_STEP_FIRE) {
            BhJavaEnemyDef *def = &enemy_defs[actor->type_id];

            def->target_off_x = 0;
            actor->cooldown_1e = 0;
            def->target_off_y = (s16)local_y;
            def->target_off_z = (s16)local_z;
            CameraAnd_045(actor_id, 0, 0x20U);
        }
        if ((s32)step < BH_JAVA_ANIM_STEP_PLAY_LIMIT) {
            WorldGrid_072(part_idx, &anim_frames[step]);
        } else {
            actor->flags &= ~BH_JAVA_FLAG_CLEAR_ATTACK_MASK;
        }
        actor->anim_step = (u8)(actor->anim_step + 1U);
    }

    WorldGrid_074((s16)part_idx);
}

void Java_Task_071(u8 actor_id) {
    void *actors_raw = &gBhState_0007;
    BhJavaActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    BhJavaArenaPart *parts = parts_raw;
    void *defs_raw = &gArenaWork_0010;
    BhJavaEnemyDef *enemy_defs = defs_raw;
    BhJavaPlayerTarget *player = BhJava_GetPlayerTarget();
    BhJavaActor *actor = &actors[actor_id];
    s32 hover_height = BH_JAVA_HOVER_HEIGHT_DEFAULT;
    u8 part_child = parts[actor->part_index].child_idx;
    s32 dx = actor->pos_x - actor->target_x;
    s32 dz = actor->pos_z - actor->target_z;
    u16 side_angle;
    f32 step_x;
    f32 step_z;
    s16 probe_idx = BH_JAVA_PROBE_COUNT;
    s16 highest_y = 0;
    s16 probe_y = 0;
    s16 clamped_y = 0;
    s32 use_highest = 0;

    if (((dx * dx) + (dz * dz)) < BH_JAVA_DIST_SQ_HOME) {
        if ((actor->flags & BH_JAVA_FLAG_STOP_CHASE) == 0U) {
            actor->flags |= BH_JAVA_FLAG_STOP_CHASE | BH_JAVA_FLAG_ATTACK_2000;
            actor->timer_26 = 0x96U;
            actor->cooldown_1e = 0;
        }
    }

    if ((actor->flags & BH_JAVA_FLAG_ATTACK_2000) != 0U) {
        if ((actor->flags & BH_JAVA_FLAG_ARTICULATED) != 0U) {
            Java_Task_070(actor_id);
        } else if (CameraAnd_015((s32)actor_id, 0x1000U) != 0) {
            actor->anim_step = 0U;
            actor->flags |= BH_JAVA_FLAG_ARTICULATED;
        }
        hover_height = BH_JAVA_HOVER_HEIGHT_ATTACK;
    }

    side_angle = (u16)((actor->yaw - BH_JAVA_QUARTER_TURN) & BH_JAVA_ANGLE_MASK);
    step_x = (f32)(BhJava_FixedSinNorm(side_angle) * BH_JAVA_PROBE_SPACING);
    step_z = (f32)(BhJava_FixedCosNorm(side_angle) * -BH_JAVA_PROBE_SPACING);

    do {
        f32 scale = (f32)probe_idx;
        s16 sample_x = (s16)(s32)((f32)actor->pos_x - (step_x * scale));
        s16 sample_z = (s16)(s32)((f32)actor->pos_z - (step_z * scale));

        (void)WeaponsAnd_001(sample_x, sample_z, &probe_y);
        if (probe_y < gArenaWork_0009) {
            probe_y = (s16)gArenaWork_0009;
        }
        clamped_y = probe_y;
        probe_idx = (s16)(probe_idx - 1);
        if (probe_y < player->pos_y) {
            clamped_y = player->pos_y;
        }
        if (actor->pos_y < (enemy_defs[actor->type_id].height_offset + clamped_y)) {
            use_highest = 1;
            if (highest_y < clamped_y) {
                highest_y = clamped_y;
            }
        }
    } while (probe_idx >= 0);

    if (use_highest != 0) {
        SceneAnd_057(actor_id, (highest_y - probe_y) + hover_height,
                     BH_JAVA_SCENE_SCALE_BITS, (s16)part_child);
    } else {
        SceneAnd_057(actor_id, (clamped_y - probe_y) + hover_height,
                     BH_JAVA_SCENE_SCALE_BITS, (s16)part_child);
    }

    if (actor->timer_26 != 0U) {
        actor->timer_26 = (u8)(actor->timer_26 - 1U);
    } else {
        actor->flags &= ~BH_JAVA_FLAG_STOP_CHASE;
    }

    if (actor->cooldown_1e != 0) {
        actor->cooldown_1e = (s16)(actor->cooldown_1e - 1);
    }
}
