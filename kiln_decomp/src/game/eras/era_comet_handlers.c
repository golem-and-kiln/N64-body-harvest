/* Comet era boss intro/beam sequences, articulated part lookups, arena bounds checks, teleport leaps, and wheel rolling physics. */
#include "game_api.h"
#include "eras/era_comet_handlers.h"

STATIC_ASSERT(sizeof(EraCometHandlersBhCometActor) == 0x50, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometHandlersBhCometPartNode) == 0x10, "BhCometPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCometActorTypeInfo) == 0x68, "BhCometActorTypeInfo must be 0x68 bytes");
STATIC_ASSERT(offsetof(BhCometTerrainEvent, trigger_tick) == 0x04, "BhCometTerrainEvent.trigger_tick must be at 0x04");
STATIC_ASSERT(offsetof(BhCometTerrainEvent, actor_index) == 0x08, "BhCometTerrainEvent.actor_index must be at 0x08");

/* Converts a 32-bit guest virtual address stored in a global into a host void pointer. */
static void *Comet_AddrToPtr(u32 addr) {
    BhCometAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its real function-pointer ABI. */
static void Comet_RegisterOverlayTask(BhCometVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhCometRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its real function-pointer ABI. */
static void Comet_UnregisterOverlayTask(BhCometVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhCometUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Updates the HUD/beam effect scale using the Comet era fixed-point divisor. */
static void Comet_UpdateBeamScale(s16 beam_handle, s16 scale_value) {
    s32 scaled_width = ((s32)(scale_value * BH_COMET_BEAM_WIDTH_UNIT) / 25) & 0xFFFF;

    HudAnd_075(beam_handle, scaled_width);
}

/* Projects and draws a spark/lightning beam ray from start coordinates toward a spherical direction. */
static void Comet_EmitSparkRay(
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s32 base_x,
    s32 base_y,
    s32 base_z,
    u16 angle_yaw,
    u16 angle_pitch
) {
    s16 sin_yaw = sins(angle_yaw);
    s16 cos_pitch = coss(angle_pitch);
    s16 sin_pitch = sins(angle_pitch);
    s16 cos_yaw = coss(angle_yaw);
    s16 cos_pitch_z = coss(angle_pitch);
    s16 end_x = (s16)(s32)((((f64)(f32)cos_pitch / BH_COMET_TRIG_SCALE) *
                            (BH_COMET_SPARK_RAY_LEN * ((f64)(f32)sin_yaw / BH_COMET_TRIG_SCALE))) +
                           (f64)base_x);
    s16 end_y = (s16)(s32)((((f64)(f32)sin_pitch / BH_COMET_TRIG_SCALE) *
                            BH_COMET_SPARK_RAY_LEN) +
                           (f64)base_y);
    s16 end_z = (s16)(s32)((((f64)(f32)cos_pitch_z / BH_COMET_TRIG_SCALE) *
                            (BH_COMET_SPARK_RAY_LEN * ((f64)(f32)cos_yaw / BH_COMET_TRIG_SCALE))) +
                           (f64)base_z);

    (void)HudAnd_078(start_x, start_y, start_z, end_x, end_y, end_z, 1);
}

/* Advances a single wheel rotation angle while matching MIPS unsigned float-to-u16 clamping on negative underflow. */
static u16 Comet_AdvanceWheelAngle(u16 current_angle, f32 delta) {
    f32 next_angle = (f32)current_angle + delta;

    return (next_angle < 0.0f) ? (u16)0xFFFFU : (u16)(u32)next_angle;
}

/* Updates the left and right wheel rotations for one axle pair given linear travel, turn arc, and circumference. */
static void Comet_UpdateWheelPair(
    EraCometHandlersBhCometPartNode *left_wheel,
    EraCometHandlersBhCometPartNode *right_wheel,
    f64 forward_step,
    f64 turn_arc,
    f64 circumference
) {
    f32 forward_rot = (f32)((forward_step / circumference) * BH_COMET_ANGLE_FULL_F64);
    f32 turn_rot = (f32)((turn_arc / circumference) * BH_COMET_ANGLE_FULL_F64);

    left_wheel->rot_y = Comet_AdvanceWheelAngle(left_wheel->rot_y, forward_rot + turn_rot);
    right_wheel->rot_y = Comet_AdvanceWheelAngle(right_wheel->rot_y, forward_rot - turn_rot);
}

void Comet_Task_072(void) {
    void *actors_raw = &gBhState_0007;
    EraCometHandlersBhCometActor *actors = actors_raw;
    EraCometHandlersBhCometActor *main_actor = &actors[gArenaWork_0021];
    s16 timer = gArenaWork_0020;

    switch (timer) {
    case BH_COMET_SEQ_SET_STATE_3:
        main_actor->state_24 = BH_COMET_STATE_INTRO_READY;
        break;
    case BH_COMET_SEQ_SPAWN_SUB_ACTOR:
        WorldGrid_018((u8)gArenaWork_0021);
        gCometData_0068 = TerrainCollision_093(
            (u8)((gBhState_0004 - 1) & 0xFF),
            main_actor->pos_x,
            main_actor->pos_z
        );
        Comet_Task_071();
        timer = gArenaWork_0020;
        break;
    case BH_COMET_SEQ_PREPARE_BEAM:
        gCometData_0067 = HudAnd_073(
            main_actor->pos_x,
            (s16)(main_actor->pos_y + BH_COMET_BEAM_PREPARE_Y_OFFSET),
            main_actor->pos_z,
            BH_COMET_BEAM_PARAM_00C8,
            0,
            BH_COMET_BEAM_COLOR_ALPHA,
            BH_COMET_BEAM_LIFE
        );
        timer = gArenaWork_0020;
        break;
    case BH_COMET_SEQ_HIDE_PREPARE_BEAM:
        HudAnd_076(gCometData_0067);
        timer = gArenaWork_0020;
        break;
    case BH_COMET_SEQ_START_CHARGE: {
        s16 origin_x = main_actor->pos_x;
        s16 origin_z = main_actor->pos_z;
        s32 origin_y;

        gCometData_0066 = BH_COMET_BEAM_SCALE_INIT;
        gCometData_0069 = (s32)origin_x;
        gCometData_0071 = (s32)origin_z;
        origin_y = (s32)((f64)(PlayerControl_012(origin_x, origin_z) >> 8) +
                         ((f64)(gCometData_0066 * BH_COMET_BEAM_CHARGE_Y_MULT) *
                          BH_COMET_BEAM_Y_FIXED_SCALE));
        gCometData_0070 = origin_y;
        gCometData_0067 = HudAnd_073(
            (s16)gCometData_0069,
            (s16)origin_y,
            (s16)gCometData_0071,
            BH_COMET_BEAM_PARAM_00C8,
            0,
            BH_COMET_BEAM_COLOR_ALPHA,
            BH_COMET_BEAM_LIFE
        );
        WaveAnd_058(
            NULL,
            BH_COMET_SFX_BEAM_CHARGE,
            main_actor->pos_x,
            main_actor->pos_y,
            main_actor->pos_z,
            BH_COMET_SFX_PITCH_DEFAULT
        );
        timer = gArenaWork_0020;
        gBhState_0039 = 2;
        break;
    }
    default:
        break;
    }

    if (timer >= BH_COMET_SEQ_BEAM_ACTIVE) {
        u16 angle_yaw = (u16)Core_Routine_037();
        u16 angle_pitch = (u16)(Core_Routine_037() >> 1);
        u16 jitter_x = (u16)Core_Routine_037();
        u16 jitter_y = (u16)Core_Routine_037();
        u16 jitter_z = (u16)Core_Routine_037();
        s32 elapsed = gArenaWork_0020 - BH_COMET_SEQ_START_CHARGE;

        Comet_EmitSparkRay(
            (s16)((gCometData_0069 - ((s32)jitter_x % BH_COMET_SPARK_JITTER_MOD)) +
                  BH_COMET_SPARK_JITTER_BIAS),
            (s16)((gCometData_0070 - ((s32)jitter_y % BH_COMET_SPARK_JITTER_MOD)) +
                  BH_COMET_SPARK_JITTER_BIAS),
            (s16)((gCometData_0071 - ((s32)jitter_z % BH_COMET_SPARK_JITTER_MOD)) +
                  BH_COMET_SPARK_JITTER_BIAS),
            gCometData_0069,
            gCometData_0070,
            gCometData_0071,
            angle_yaw,
            angle_pitch
        );

        if (gArenaWork_0020 >= BH_COMET_SEQ_FIRE_BEAM) {
            EraCometHandlersBhCometActor *sub_actor = &actors[gCometData_0068];

            gCometData_0066 += BH_COMET_BEAM_SCALE_STEP;
            Comet_Task_071();
            WaveAnd_062(gCometData_0068, BH_COMET_WAVE_BEAM_CHARGE);
            if (gCometData_0066 >= BH_COMET_BEAM_SCALE_LIMIT) {
                gCometData_0066 = BH_COMET_BEAM_SCALE_MAX;
                Comet_UnregisterOverlayTask(Comet_Task_072);
                HudAnd_076(gCometData_0067);
                Comms_Routine_027(BH_COMET_COMMS_MSG_BEAM_DONE);
            }
            Comet_UpdateBeamScale(gCometData_0067, gCometData_0066);
            HudAnd_074(gCometData_0067, sub_actor->pos_x, sub_actor->pos_y, sub_actor->pos_z);
        } else {
            u16 pulse_angle = (u16)((s32)((f32)(elapsed << 17) / BH_COMET_BEAM_COS_DIVISOR) & 0xFFFF);

            gCometData_0066 = (s16)(s32)((f64)(elapsed + BH_COMET_BEAM_CHARGE_BIAS) -
                                         (((f64)(f32)coss(pulse_angle) / BH_COMET_TRIG_SCALE) *
                                          (f64)(elapsed + BH_COMET_BEAM_CHARGE_BASE)));
            Comet_UpdateBeamScale(gCometData_0067, gCometData_0066);
        }
        timer = gArenaWork_0020;
    }

    gArenaWork_0020 = (s16)(timer + 1);
}

void Comet_Task_073(void) {
    void *actors_raw = &gBhState_0007;
    EraCometHandlersBhCometActor *actors = actors_raw;
    EraCometHandlersBhCometActor *actor = &actors[gArenaWork_0021];
    s16 pos_x = actor->pos_x;
    s16 pos_y = actor->pos_y;
    s16 pos_z = actor->pos_z;

    if (gArenaWork_0020 == BH_COMET_SEQ_START) {
        gCometData_0066 = BH_COMET_BEAM_SCALE_MAX;
        gCometData_0072 = HudAnd_073(
            pos_x,
            pos_y,
            pos_z,
            BH_COMET_BEAM_PARAM_C800,
            0,
            BH_COMET_BEAM_COLOR_ALPHA,
            BH_COMET_BEAM_LIFE
        );
        WaveAnd_058(
            NULL,
            BH_COMET_SFX_BEAM_FIRE,
            pos_x,
            pos_y,
            pos_z,
            BH_COMET_SFX_PITCH_DEFAULT
        );
    } else if (gArenaWork_0020 < BH_COMET_SEQ_BA_SPAWN) {
        u16 angle_yaw;
        u16 angle_pitch;

        gCometData_0066 -= BH_COMET_BEAM_SCALE_DECAY;
        Comet_Task_071();
        WaveAnd_062((u8)gArenaWork_0021, BH_COMET_WAVE_BEAM_FIRE);
        Comet_UpdateBeamScale(gCometData_0072, gCometData_0066);
        HudAnd_074(gCometData_0072, pos_x, pos_y, pos_z);
        angle_yaw = (u16)Core_Routine_037();
        angle_pitch = (u16)(Core_Routine_037() >> 1);
        Comet_EmitSparkRay(pos_x, pos_y, pos_z, pos_x, pos_y, pos_z, angle_yaw, angle_pitch);
    } else if (gArenaWork_0020 == BH_COMET_SEQ_BA_SPAWN) {
        u8 new_actor_idx = WorldGrid_016(BH_COMET_ACTOR_TYPE_SPECIAL);

        if (new_actor_idx != BH_COMET_ACTOR_INVALID) {
            EraCometHandlersBhCometActor *new_actor = &actors[new_actor_idx];

            osSyncPrintf(
                "BA made at %d, ground at %d\n",
                pos_y,
                PlayerControl_012(pos_x, pos_z) >> 8
            );
            new_actor->state_24 = BH_COMET_STATE_BA_ACTIVE;
            new_actor->flags = BH_COMET_FLAG_BOSS_ACTIVE;
            new_actor->pos_x = pos_x;
            new_actor->pos_y = pos_y;
            new_actor->pos_z = pos_z;
            new_actor->home_x = pos_x;
            new_actor->home_y = pos_y;
            new_actor->home_z = pos_z;
            new_actor->yaw = actors[gArenaWork_0021].yaw;
            HudAnd_076(gCometData_0072);
            DestructiblesAnd_067(0xFF);
            DestructiblesAnd_028(pos_x, pos_y, pos_z, 0xC8, 8, 4, 0x3C, 0xD2, 0xFF, 0xFF, 0xFF);
            HudAnd_011(pos_x, pos_y, pos_z, 0, -0x80, 0, 0x50, 0xFF, 0x14, 6, 0xFF, 0xFF, 0xFF);
            Comet_UnregisterOverlayTask(Comet_Task_073);
            WorldGrid_018((u8)gArenaWork_0021);
            (void)WorldGrid_025(new_actor_idx);
            gArenaWork_0021 = (s16)new_actor_idx;
        }
    }

    gArenaWork_0020 += 1;
}

void Comet_Task_074(void) {
    u8 actor_idx;

    CameraAnd_061(-1);
    TerrainCollision_041();
    actor_idx = WorldGrid_016(BH_COMET_ACTOR_TYPE_SPECIAL);
    if (actor_idx != BH_COMET_ACTOR_INVALID) {
        void *actors_raw = &gBhState_0007;
        EraCometHandlersBhCometActor *actors = actors_raw;
        EraCometHandlersBhCometActor *actor = &actors[actor_idx];

        actor->pos_x = BH_COMET_INTRO_SPAWN_X;
        actor->pos_y = 0;
        actor->pos_z = 0;
        actor->flags |= BH_COMET_FLAG_SPAWN_INIT;
        actor->state_24 = BH_COMET_STATE_INTRO_INIT;
        actor->aim_yaw = 0;
        gArenaWork_0021 = (s16)actor_idx;
    }

    gArenaWork_0020 = BH_COMET_SEQ_START;
    Comet_RegisterOverlayTask(Comet_Task_072);
}

s8 Comet_Task_075(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    const EraCometHandlersBhCometActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    const EraCometHandlersBhCometPartNode *parts = parts_raw;
    s8 part_idx = parts[actors[actor_idx].root_part_idx].child_idx;
    s32 step;

    for (step = 0; step < BH_COMET_WHEEL_COUNT_CHAIN; step++) {
        part_idx = parts[part_idx].sibling_idx;
    }

    return part_idx;
}

s8 Comet_Task_076(u8 actor_idx) {
    void *parts_raw = &gArenaWork_0002;
    const EraCometHandlersBhCometPartNode *parts = parts_raw;
    s8 base_part = Comet_Task_075(actor_idx);
    s8 child_part = parts[base_part].child_idx;

    return parts[child_part].sibling_idx;
}

s8 Comet_Task_077(u8 actor_idx) {
    void *parts_raw = &gArenaWork_0002;
    const EraCometHandlersBhCometPartNode *parts = parts_raw;
    s8 base_part = Comet_Task_075(actor_idx);
    s8 child_part = parts[base_part].child_idx;
    s8 first_sibling = parts[child_part].sibling_idx;

    return parts[first_sibling].sibling_idx;
}

s32 Comet_Task_078(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraCometHandlersBhCometActor *actors = actors_raw;
    EraCometHandlersBhCometActor *actor = &actors[actor_idx];
    s16 pos_x = actor->pos_x;
    s16 pos_z;

    if (pos_x < BH_COMET_BOUND_MIN_X) {
        (void)WorldGrid_042(&actor->pos_x, BH_COMET_HEADING_EAST);
        return 1;
    }
    if (pos_x >= BH_COMET_BOUND_MAX_X) {
        (void)WorldGrid_042(&actor->pos_x, BH_COMET_HEADING_WEST);
        return 1;
    }

    pos_z = actor->pos_z;
    if (pos_z < BH_COMET_BOUND_MIN_Z) {
        (void)WorldGrid_042(&actor->pos_x, BH_COMET_HEADING_SOUTH);
        return 1;
    }
    if (pos_z >= BH_COMET_BOUND_MAX_Z) {
        (void)WorldGrid_042(&actor->pos_x, BH_COMET_HEADING_NORTH);
        return 1;
    }

    return 0;
}

s32 Comet_Task_079(s16 pos_x, s32 pos_z) {
    if ((pos_x < BH_COMET_BOUND_MIN_X) ||
        (pos_x >= BH_COMET_BOUND_MAX_X) ||
        (pos_z < BH_COMET_BOUND_MIN_Z) ||
        (pos_z >= BH_COMET_BOUND_MAX_Z)) {
        return 0;
    }

    return 1;
}

void Comet_Task_080(void *event_ptr) {
    void *event_raw = event_ptr;
    const BhCometTerrainEvent *event = event_raw;
    void *actors_raw = &gBhState_0007;
    EraCometHandlersBhCometActor *actors = actors_raw;
    EraCometHandlersBhCometActor *actor = &actors[event->actor_index];
    EraCometHandlersBhCometActor *parent = &actors[actor->parent_idx];

    parent->flags &= ~BH_COMET_FLAG_TARGET_LOCKED;
    actor->flags &= BH_COMET_FLAG_TELEPORT_CLEAR_MASK;
}

void Comet_Task_081(void *event_ptr) {
    void *event_raw = event_ptr;
    BhCometTerrainEvent *event = event_raw;
    s32 *event_words = event_raw;
    void *actors_raw = &gBhState_0007;
    EraCometHandlersBhCometActor *actors = actors_raw;
    EraCometHandlersBhCometActor *actor = &actors[event->actor_index];
    void *player_raw;
    const BhCometPlayerEntity *player;
    s16 spawn_x = (s16)((event->grid_x << 8) + BH_COMET_CELL_CENTER_OFFSET);
    s16 spawn_z = (s16)((event->grid_z << 8) + BH_COMET_CELL_CENTER_OFFSET);
    s32 dx;
    s32 dz;

    actor->pos_x = spawn_x;
    actor->pos_z = spawn_z;
    actor->pos_y = (s16)(actor->pos_y + BH_COMET_TELEPORT_Y_OFFSET);
    actor->flags |= BH_COMET_FLAG_TELEPORTING;
    event->trigger_tick += BH_COMET_EVENT_DELAY_POST;
    event->callback = Comet_Task_080;
    (void)TerrainCollision_044(event_words);

    player_raw = Comet_AddrToPtr(gBhState_0019);
    player = player_raw;
    dx = player->pos_x - actor->pos_x;
    dz = player->pos_z - actor->pos_z;
    actor->aim_yaw = Core_Routine_035((f32)dx, (f32)dz);
    actor->hit_val_3A = BH_COMET_HIT_VAL_INIT;
}

s32 Comet_Task_082(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraCometHandlersBhCometActor *actors = actors_raw;
    EraCometHandlersBhCometActor *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    EraCometHandlersBhCometActor *parent = &actors[actor->parent_idx];
    void *player_raw;
    const BhCometPlayerEntity *player;
    void *types_raw = &gArenaWork_0010;
    const BhCometActorTypeInfo *actor_types = types_raw;
    const BhCometActorTypeInfo *actor_type;
    BhCometTerrainEvent event = { 0 };
    void *event_raw = &event;
    s32 *event_words = event_raw;
    s32 dx;
    s32 dz;
    u16 dir_angle;
    f64 dist;
    s16 target_x;
    s16 target_z;
    s32 target_y;
    s16 fx_radius;

    if ((parent->flags & BH_COMET_FLAG_BUSY_MASK) != 0U) {
        return 0;
    }

    player_raw = Comet_AddrToPtr(gBhState_0019);
    player = player_raw;
    dx = actor->pos_x - player->pos_x;
    dz = actor->pos_z - player->pos_z;
    dir_angle = (u16)(Core_Routine_035((f32)dx, (f32)dz) + BH_COMET_HEADING_SOUTH);
    dist = (f64)((Core_Routine_037() % BH_COMET_LEAP_DIST_RANGE) + BH_COMET_LEAP_DIST_MIN);
    target_x = (s16)((((s32)((((f64)(f32)coss(dir_angle) / BH_COMET_TRIG_SCALE) * dist) +
                             (f64)player->pos_x) >> 8) << 8) +
                     BH_COMET_CELL_CENTER_OFFSET);
    target_z = (s16)((((s32)((((f64)(f32)sins(dir_angle) / BH_COMET_TRIG_SCALE) * dist) +
                             (f64)player->pos_z) >> 8) << 8) +
                     BH_COMET_CELL_CENTER_OFFSET);

    if (Comet_Task_079(target_x, target_z) == 0) {
        return 0;
    }

    parent->flags |= BH_COMET_FLAG_TARGET_LOCKED;
    actor->speed = 0;
    actor->flags |= BH_COMET_FLAG_LEAP_PENDING;

    actor_type = &actor_types[type_id];
    target_y = (PlayerControl_012(target_x, target_z) >> 8) + actor_type->spawn_y_offset;

    event.kind = BH_COMET_EVENT_KIND_TELEPORT;
    event.grid_x = (s8)(target_x >> 8);
    event.grid_z = (s8)(target_z >> 8);
    event.trigger_tick = (u32)(gArenaWork_0023 + BH_COMET_EVENT_DELAY_PRE);
    event.actor_index = actor_idx;
    event.callback = Comet_Task_081;
    (void)TerrainCollision_044(event_words);

    fx_radius = (s16)(s32)((f64)actor_type->explosion_scale * BH_COMET_RING_SCALE_MULT);
    HudAnd_067(
        actor->pos_x,
        actor->pos_y,
        actor->pos_z,
        fx_radius,
        BH_COMET_RING_COLOR_R,
        BH_COMET_RING_COLOR_G,
        BH_COMET_RING_COLOR_B,
        BH_COMET_RING_KIND_DEPART
    );
    HudAnd_067(
        target_x,
        (s16)target_y,
        target_z,
        fx_radius,
        BH_COMET_RING_COLOR_R,
        BH_COMET_RING_COLOR_G,
        BH_COMET_RING_COLOR_B,
        BH_COMET_RING_KIND_ARRIVE
    );

    return 1;
}

void Comet_Task_083(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    const EraCometHandlersBhCometActor *actors = actors_raw;
    const EraCometHandlersBhCometActor *actor = &actors[actor_idx];
    void *parts_raw = &gArenaWork_0002;
    EraCometHandlersBhCometPartNode *parts = parts_raw;
    EraCometHandlersBhCometPartNode *wheel_0_left = &parts[parts[actor->root_part_idx].child_idx];
    EraCometHandlersBhCometPartNode *wheel_0_right = &parts[wheel_0_left->sibling_idx];
    EraCometHandlersBhCometPartNode *wheel_1_left = &parts[wheel_0_right->sibling_idx];
    EraCometHandlersBhCometPartNode *wheel_1_right = &parts[wheel_1_left->sibling_idx];
    EraCometHandlersBhCometPartNode *wheel_2_left = &parts[wheel_1_right->sibling_idx];
    EraCometHandlersBhCometPartNode *wheel_2_right = &parts[wheel_2_left->sibling_idx];
    s16 cur_yaw = actor->yaw;
    s16 yaw_delta = (s16)(cur_yaw - (s16)gCometData_0037);
    f64 forward_step = (f64)(f32)(actor->speed / BH_COMET_SPEED_DIVISOR);
    f64 turn_arc = (f64)(f32)((f64)(wheel_0_left->pos_x * 2) *
                              BH_COMET_PI *
                              (f64)((f32)yaw_delta / BH_COMET_ANGLE_FULL_F32));

    Comet_UpdateWheelPair(
        wheel_0_left,
        wheel_0_right,
        forward_step,
        turn_arc,
        BH_COMET_WHEEL_CIRC_LARGE
    );
    Comet_UpdateWheelPair(
        wheel_1_left,
        wheel_1_right,
        forward_step,
        turn_arc,
        BH_COMET_WHEEL_CIRC_MEDIUM
    );
    Comet_UpdateWheelPair(
        wheel_2_left,
        wheel_2_right,
        forward_step,
        turn_arc,
        BH_COMET_WHEEL_CIRC_SMALL
    );

    gCometData_0037 = (u32)(u16)cur_yaw;
}
