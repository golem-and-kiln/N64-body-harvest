/* Cutscene interior actor choreography state, frustum/grid queries, movement kinematics, and search animation lookup. */
#include "game_api.h"
#include "cutscene/actor_choreography_state.h"

STATIC_ASSERT(sizeof(BhCsVec3f) == 0x0C, "BhCsVec3f must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhCsPadInput) == 0x04, "BhCsPadInput must be 0x04 bytes");
STATIC_ASSERT(sizeof(BhCsSceneObject) == 0x30, "BhCsSceneObject must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhCsAnimDesc) == 0x34, "BhCsAnimDesc must be 0x34 bytes");
STATIC_ASSERT(sizeof(ActorChoreographyStateBhCsActorState) == 0x58, "BhCsActorState must be 0x58 bytes");
STATIC_ASSERT(sizeof(BhCsAnimPartState) == 0x40, "BhCsAnimPartState must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhCsPlayerAnimState) == 0x41C, "BhCsPlayerAnimState must be 0x41C bytes");

/* Resolves a 32-bit guest address into a host void pointer without pointer casts. */
static void *BhCs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Invokes Render_Routine_064 using its binary return convention (clip handle in $v0). */
static u32 BhCs_AllocAnimClip(void) {
    void *fn_raw = Render_Routine_064;
    BhCsAllocAnimClipFn alloc_fn = fn_raw;

    return alloc_fn();
}

s32 Cs_Task_093(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, s16 sector_angle) {
    void *mtx_raw = &gCsData_0205;
    const BhMatrix4f *mtx = mtx_raw;
    f32 fx = (f32)pos_x;
    f32 fy = (f32)pos_y;
    f32 fz = (f32)pos_z;
    s32 view_x;
    s32 neg_view_z;
    s32 dist;
    f64 dist_d;
    s32 angle_right;
    s32 angle_left;
    s32 forward_proj;
    s32 in_range;

    view_x = (s32)(mtx->m[3][0] + ((fx * mtx->m[0][0]) + (fy * mtx->m[1][0]) + (fz * mtx->m[2][0])));
    neg_view_z = -(s32)(mtx->m[3][2] + ((fx * mtx->m[0][2]) + (fy * mtx->m[1][2]) + (fz * mtx->m[2][2])));
    dist = (s32)sqrtf((f32)((view_x * view_x) + (neg_view_z * neg_view_z)));

    angle_right = (sector_angle / 2) + Core_Routine_035((f32)neg_view_z, (f32)view_x);
    (void)coss((u16)(angle_right & 0xFFFF));

    angle_left = (angle_right - sector_angle) & 0xFFFF;
    dist_d = (f64)dist;
    if ((s32)(((f64)(f32)sins((u16)(angle_right & 0xFFFF)) / BH_CS_FIXED16_SCALE) * dist_d) < -(s32)radius) {
        return 0;
    }

    forward_proj = (s32)(((f64)(f32)coss((u16)angle_left) / BH_CS_FIXED16_SCALE) * dist_d);
    if ((s32)radius < (s32)(((f64)(f32)sins((u16)angle_left) / BH_CS_FIXED16_SCALE) * dist_d)) {
        return 0;
    }

    if (forward_proj < (BH_CS_FRUSTUM_NEAR_OFFSET - (s32)radius)) {
        return 0;
    }

    in_range = 1;
    if (forward_proj >= BH_CS_FRUSTUM_MAX_DEPTH) {
        in_range = 0;
    }
    return in_range;
}

s32 Cs_Task_094(s32 pos_x, s32 pos_z) {
    void *grid_raw = &gCsData_0175;
    const u8 *tile_grid = grid_raw;
    void *objs_raw = &gCsData_0169;
    const BhCsSceneObject *objects = objs_raw;
    void *room_raw = BhCs_AddrToPtr(gCsData_0130);
    const BhCsRoomHeader *room = room_raw;
    s32 col = pos_x / BH_CS_TILE_SIZE;
    s32 row = (pos_z / BH_CS_TILE_SIZE) - 1;
    u8 tile_val = tile_grid[(gCsData_0110 * row) + col];
    s32 i;
    s32 grid_x;

    for (i = 0; i < gCsData_0161; i++) {
        if (objects[i].type == BH_CS_OBJ_DOOR_BLOCKER) {
            if (((s32)room->obj_grid_x[i] + 1 == col) &&
                ((s32)room->obj_grid_z[i] == row) &&
                (objects[i].open_progress == 0.0f)) {
                tile_val = BH_CS_TILE_BLOCKED;
            }
        }
    }

    grid_x = col - 1;
    if ((grid_x < 0) || (row < 0) || (grid_x >= gCsData_0110) || (row >= gCsData_0111) || (tile_val == BH_CS_TILE_BLOCKED)) {
        return 1;
    }
    return 0;
}

void Cs_Task_095(void) {
    void *actor_raw = &gCsData_0193;
    ActorChoreographyStateBhCsActorState *actor = actor_raw;
    void *anim_raw = &gCsData_0196;
    BhCsPlayerAnimState *anim_state = anim_raw;
    void *bones_raw = &gBhConst_0185;
    s16 *init_bones = bones_raw;

    actor->pitch_12 = 0;
    actor->yaw = BH_CS_ANGLE_90_DEG;
    actor->pos_x = BH_CS_PLAYER_INIT_POS_X;
    actor->pos_y = BH_CS_PLAYER_INIT_POS_Y;
    actor->pos_z = BH_CS_PLAYER_INIT_POS_Z;

    BhDebug_LogSegmentLoad();
    gCsData_0197 = BhCs_AllocAnimClip();
    anim_state->secondary_clip_addr = (s32)BhCs_AllocAnimClip();
    anim_state->anim_speed = 1.0f;

    Render_Routine_066(&gCsData_0196, init_bones, BH_CS_PART_COUNT);
    Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 7, 0.0f, BH_CS_PART_COUNT);

    gCsData_0201 = 0;
    if (!(gCsData_0116 & BH_CS_STATE_INIT_SKIP_ERA)) {
        gCsData_0191 = (s32)gBhState_0389;
    }
}

void Cs_Task_096(void) {
    void *anim_raw = &gCsData_0196;
    BhCsPlayerAnimState *anim_state = anim_raw;

    Render_Routine_065((s32)gCsData_0197);
    Render_Routine_065(anim_state->secondary_clip_addr);
    anim_state->secondary_clip_addr = 0;
    anim_state->primary_clip_addr = 0U;
}

void Cs_Task_097(void) {
    Cs_Task_109(&gCsData_0193, &gBhState_0025);
    Cs_Task_100(&gCsData_0193, &gBhState_0025);
}

void Cs_Task_098(void) {
    Cs_Task_110(&gCsData_0193);
    Cs_Task_111(&gCsData_0193);
}

f32 Cs_Task_099(void *pad_ptr) {
    const BhCsPadInput *pad = pad_ptr;
    s16 stick_x = (s16)(s32)((f64)pad->stick_x / BH_CS_STICK_DIVISOR);
    s16 stick_y = (s16)(s32)(-((f64)pad->stick_y / BH_CS_STICK_DIVISOR));
    f32 raw_mag = sqrtf((f32)((stick_x * stick_x) + (stick_y * stick_y)));
    f32 clamped_mag = 0.0f;
    f64 scaled;
    f32 norm_speed;

    if (raw_mag > 0.0f) {
        if (raw_mag >= BH_CS_STICK_MAX_SPEED) {
            clamped_mag = BH_CS_STICK_MAX_SPEED;
        } else {
            clamped_mag = raw_mag;
        }
    }

    scaled = (f64)clamped_mag / BH_CS_STICK_NORM_DIVISOR;
    if (scaled >= 0.0) {
        norm_speed = (f32)scaled;
    } else {
        norm_speed = (f32)(-scaled);
    }

    if ((f64)norm_speed > 1.0) {
        norm_speed = 1.0f;
    }
    return norm_speed;
}

void Cs_Task_100(void *actor_ptr, u16 *pad_buttons) {
    ActorChoreographyStateBhCsActorState *actor = actor_ptr;
    void *pad_raw = pad_buttons;
    const BhCsPadInput *pad = pad_raw;
    void *player_raw = BhCs_AddrToPtr(gBhState_0019);
    const ActorChoreographyStateBhCsPlayerView *player = player_raw;
    void *anim_raw = &gCsData_0196;
    const BhCsPlayerAnimState *anim_state = anim_raw;
    void *anim_table_raw = &gCsData_0026;
    const BhCsAnimDesc *anim_table = anim_table_raw;
    void *cs_actor_raw = &gCsData_0193;
    ActorChoreographyStateBhCsActorState *cs_actor = cs_actor_raw;
    void *vel_raw = &gCsData_0204;
    BhCsVec3f *vel = vel_raw;
    void *probe_pos_raw = &gCsData_0178;
    BhCsVec3f *probe_pos = probe_pos_raw;
    void *hit_raw = &gCsData_0186;
    const BhCsWallProbeResult *hit = hit_raw;
    s16 stick_x = 0;
    s16 stick_y = 0;
    u32 anim_flags;

    if ((player->health <= 0) && (gBhState_0067 != 0)) {
        gCsData_0116 |= BH_CS_STATE_PLAYER_DEAD;
        Render_Routine_048(BH_CS_RENDER_FLASH_FRAMES, 0);
    }

    if ((gCsData_0189 & BH_CS_CTRL_LOCKED) == BH_CS_CTRL_LOCKED) {
        return;
    }

    anim_flags = anim_table[anim_state->cur_anim].flags;
    if (!(anim_flags & BH_CS_ANIM_FLAG_NO_TURN)) {
        f32 move_mag;
        f32 clamped_mag;
        f32 cam_rel_rad;
        f32 sin_cam;
        f32 cos_cam;
        s32 rot_x;
        s32 rot_z;

        actor->idle_timer_22 = 0;
        stick_x = (s16)(s32)((f64)pad->stick_x / BH_CS_STICK_DIVISOR);
        stick_y = (s16)(s32)(-((f64)pad->stick_y / BH_CS_STICK_DIVISOR));
        move_mag = sqrtf((f32)((stick_x * stick_x) + (stick_y * stick_y)));

        if (move_mag <= 0.0f) {
            gCsFlt_0009 = 0.0f;
        } else {
            if (move_mag >= BH_CS_STICK_MAX_SPEED) {
                clamped_mag = BH_CS_STICK_MAX_SPEED;
            } else {
                clamped_mag = move_mag;
            }
            gCsFlt_0009 = clamped_mag;
        }

        if (anim_table[gCsData_0199].flags & BH_CS_ANIM_FLAG_FREEZE_MOVE) {
            gCsFlt_0009 = 0.0f;
        }

        cam_rel_rad = (f32)(((f64)(f32)((actor->move_yaw - gCsData_0192) + BH_CS_ANGLE_90_DEG) * BH_CS_PI) / BH_CS_FIXED16_SCALE);
        sin_cam = sinf(cam_rel_rad);
        cos_cam = cosf(cam_rel_rad);
        rot_x = (s32)(((f32)pad->stick_x * sin_cam) - (cos_cam * (f32)pad->stick_y));
        cos_cam = cosf(cam_rel_rad);
        rot_z = (s32)((sinf(cam_rel_rad) * (f32)pad->stick_y) + ((f32)pad->stick_x * cos_cam));
        gCsData_0187 = Core_Routine_035((f32)(-rot_x), (f32)rot_z);

        if (0.0f < gCsFlt_0009) {
            Cs_Task_101(actor, gCsData_0188, 0);
        }

        anim_flags = anim_table[gCsData_0199].flags;
        if (anim_flags & BH_CS_ANIM_FLAG_ZERO_SPEED) {
            gCsFlt_0009 = 0.0f;
        }
        gCsData_0203 = (s16)(s32)gCsFlt_0009;
    }

    if (!(anim_flags & BH_CS_ANIM_FLAG_FREEZE_MOVE)) {
        if ((anim_flags & BH_CS_ANIM_FLAG_ROOT_MOTION) && (gCsData_0024 == 0U)) {
            s32 root_dx = (s32)(anim_state->parts[0].pos_x - anim_state->prev_root_x) / 4;
            s32 root_dz = (s32)(anim_state->parts[0].pos_z - anim_state->prev_root_z) / 4;
            f32 actor_yaw_rad = (f32)(((f64)(f32)actor->yaw * BH_CS_PI) / BH_CS_FIXED16_SCALE);
            f32 sin_yaw = sinf(actor_yaw_rad);
            f32 cos_yaw = cosf(actor_yaw_rad);

            vel->x = (sin_yaw * (f32)root_dz) - (cos_yaw * (f32)root_dx);
            vel->z = (sinf(actor_yaw_rad) * (f32)root_dx) + (cosf(actor_yaw_rad) * (f32)root_dz);
        } else if (gCsData_0024 != 0U) {
            s16 half_turn = (s16)(s32)((f64)(BH_CS_ANGLE_HALF_CIRCLE_F * BH_CS_FIXED16_SCALE_F) / BH_CS_ANGLE_HALF_CIRCLE_D);
            f32 turn_rad = (f32)(((f64)(f32)half_turn * BH_CS_PI) / BH_CS_FIXED16_SCALE);

            gCsFlt_0009 = sqrtf((f32)((stick_x * stick_x) + (stick_y * stick_y)));
            vel->z = cosf(turn_rad) * gCsFlt_0009;
            vel->x = sinf(turn_rad) * gCsFlt_0009;
        } else {
            f32 yaw_rad = (f32)(((f64)(f32)cs_actor->yaw * BH_CS_PI) / BH_CS_FIXED16_SCALE);

            vel->z = cosf(yaw_rad) * gCsFlt_0009;
            vel->x = sinf(yaw_rad) * gCsFlt_0009;
        }

        gCsFlt_0020 = gCsFlt_0018;
        gCsFlt_0021 = gCsFlt_0019;

        if ((gCsData_0199 == BH_CS_ANIM_FREE_MOVE_8) ||
            (gCsData_0199 == BH_CS_ANIM_FREE_MOVE_2D) ||
            (gCsData_0199 == BH_CS_ANIM_FREE_MOVE_2E)) {
            cs_actor->pos_x += vel->x;
            cs_actor->pos_z += vel->z;
        } else {
            probe_pos->x = cs_actor->pos_x;
            probe_pos->y = cs_actor->pos_y;
            probe_pos->z = cs_actor->pos_z;

            Cs_Task_086(&gCsData_0178, &gCsData_0204, BH_CS_WALL_PROBE_RADIUS, &gCsData_0186);
            Cs_Task_001(&gCsData_0186);

            if ((hit->push_dist == 0.0f) && (hit->hit_type != 0U)) {
                if ((hit->hit_type == BH_CS_COLLISION_SLIDE_A) || (hit->hit_type == BH_CS_COLLISION_SLIDE_B)) {
                    vel->x = 0.0f;
                    vel->z /= 2.0f;
                    Cs_Task_086(&gCsData_0178, &gCsData_0204, BH_CS_WALL_PROBE_RADIUS, &gCsData_0186);
                } else {
                    vel->z = 0.0f;
                    vel->x /= 2.0f;
                    Cs_Task_086(&gCsData_0178, &gCsData_0204, BH_CS_WALL_PROBE_RADIUS, &gCsData_0186);
                }
            }

            if (hit->hit_type != 0U) {
                cs_actor->pos_x = hit->resolved_x;
                cs_actor->pos_z = hit->resolved_z;
            } else {
                cs_actor->pos_x += vel->x;
                cs_actor->pos_z += vel->z;
            }
        }
    }

    if ((Core_Routine_031(0, BH_CS_BTN_INTERACT) != 0) && (Comms_Routine_021() == 0) && (gCsData_0116 == BH_CS_STATE_ACTIVE)) {
        gCsData_0116 |= BH_CS_STATE_INTERACT_REQ;
    }
}

void Cs_Task_101(void *actor_ptr, s16 target_yaw, s32 unused_param) {
    ActorChoreographyStateBhCsActorState *actor = actor_ptr;
    void *anim_raw = &gCsData_0196;
    const BhCsPlayerAnimState *anim_state = anim_raw;
    void *anim_table_raw = &gCsData_0026;
    const BhCsAnimDesc *anim_table = anim_table_raw;
    s16 cur_yaw = actor->yaw;
    s16 delta_yaw = (s16)(cur_yaw - target_yaw);

    (void)unused_param;

    if (delta_yaw < -BH_CS_TURN_THRESHOLD) {
        if (anim_state->cur_anim != BH_CS_ANIM_TURN_LEFT) {
            Cs_Task_106(&gCsData_0196, BH_CS_ANIM_TURN_LEFT, 0, 0.0f, BH_CS_PART_COUNT);
            cur_yaw = actor->yaw;
        }
        gCsData_0202 = (s32)(s16)(target_yaw - cur_yaw) / BH_CS_TURN_DIVISOR;
        cur_yaw = actor->yaw;
        delta_yaw = (s16)(cur_yaw - target_yaw);
    } else if (delta_yaw >= (BH_CS_TURN_THRESHOLD + 1)) {
        if (anim_state->cur_anim != BH_CS_ANIM_TURN_RIGHT) {
            Cs_Task_106(&gCsData_0196, BH_CS_ANIM_TURN_RIGHT, 0, 0.0f, BH_CS_PART_COUNT);
            delta_yaw = (s16)(actor->yaw - target_yaw);
        }
        gCsData_0202 = (s32)delta_yaw / BH_CS_TURN_DIVISOR;
        cur_yaw = actor->yaw;
        delta_yaw = (s16)(cur_yaw - target_yaw);
    } else if (!(anim_table[anim_state->cur_anim].flags & BH_CS_ANIM_FLAG_ZERO_SPEED)) {
        gCsData_0202 = BH_CS_TURN_MAX_STEP;
        cur_yaw = actor->yaw;
        delta_yaw = (s16)(cur_yaw - target_yaw);
    }

    if (-gCsData_0202 >= (s32)delta_yaw) {
        actor->yaw = (s16)(cur_yaw + gCsData_0202);
        return;
    }
    if ((s32)delta_yaw >= gCsData_0202) {
        actor->yaw = (s16)(cur_yaw - gCsData_0202);
        return;
    }
    actor->yaw = target_yaw;
}

void Cs_Task_102(void) {
    gCsData_0189 &= ~BH_CS_CTRL_LOCKED;
}

void Cs_Task_103(s32 target_id, s32 target_x, s32 target_z, s32 object_id, u32 search_style) {
    void *actor_raw = &gCsData_0193;
    const ActorChoreographyStateBhCsActorState *actor = actor_raw;

    Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 0, 0.0f, BH_CS_PART_COUNT);
    gCsData_0179 = target_id;
    gCsData_0180 = target_x;
    gCsData_0181 = target_z;
    gCsData_0182 = object_id;
    gCsData_0183 = search_style;
    gCsData_0184 = (Core_Routine_035(actor->pos_x - (f32)gCsData_0180, actor->pos_z - (f32)gCsData_0181) + BH_CS_ANGLE_180_DEG) & 0xFFFF;
    gCsData_0189 |= BH_CS_CTRL_SEARCH_TURN;
}

s32 Cs_Task_104(u8 *table, s32 object_id) {
    void *raw = table;
    const BhCsSearchAnimEntry *entry = raw;
    s32 anim_id = BH_CS_ANIM_SEARCH_MED;
    u8 found = 0U;

    while (entry->object_id != BH_CS_SEARCH_TABLE_END) {
        if (object_id == (s32)entry->object_id) {
            found = 1U;
            anim_id = (s32)entry->anim_id;
            break;
        }
        entry++;
    }

    if (found == 0U) {
        BhDebug_LogSegmentLoad();
        anim_id = BH_CS_ANIM_SEARCH_MED;
    }
    return anim_id;
}
