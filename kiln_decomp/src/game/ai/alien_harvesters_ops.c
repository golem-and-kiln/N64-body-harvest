/* Player movement, aiming, weapon switching, entry/exit transitions, display-list setup, and cutscene triggers. */
#include "game_api.h"
#include "ai/alien_harvesters_ops.h"

STATIC_ASSERT(sizeof(BhOpsVec3f) == 0x0C, "BhOpsVec3f must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhOpsVec3s) == 0x06, "BhOpsVec3s must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhOpsContPad) == 0x04, "BhOpsContPad must be 0x04 bytes");
STATIC_ASSERT(sizeof(BhOpsPlayerActor) == 0x5C, "BhOpsPlayerActor must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhOpsActorSlot) == 0x50, "BhOpsActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhOpsTransitionState) == 0x18, "BhOpsTransitionState must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhOpsAnimInfo) == 0x34, "BhOpsAnimInfo must be 0x34 bytes");
STATIC_ASSERT(sizeof(BhOpsWeaponEntry) == 0x20, "BhOpsWeaponEntry must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhOpsVehicleSlot) == 0x5C, "BhOpsVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhOpsEntityTypeStats) == 0x70, "BhOpsEntityTypeStats must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhOpsTriggerSlot) == 0x18, "BhOpsTriggerSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhOpsModelSlot) == 0x68, "BhOpsModelSlot must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhOpsWeaponUnlockEntry) == 0x08, "BhOpsWeaponUnlockEntry must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhOpsCutsceneTrack) == 0x18, "BhOpsCutsceneTrack must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhOpsGfxCmd) == 0x08, "BhOpsGfxCmd must be 0x08 bytes");

/* Converts a 32-bit guest virtual address into a generic pointer without pointer casts. */
static void *BhOps_AddrToPtr(u32 addr) {
    BhHarvesterOpsPtrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhOps_PtrToAddr(const void *ptr) {
    BhHarvesterOpsPtrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Converts an integer virtual address into its masked 29-bit physical RDRAM address. */
static u32 BhOps_PhysAddr(s32 virt_addr) {
    return (u32)virt_addr & BH_OPS_PHYS_ADDR_MASK;
}

/* Appends one 64-bit display list command to gBhState_0023 and returns its slot. */
static BhOpsGfxCmd *BhOps_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhOps_AddrToPtr(gBhState_0023);
    BhOpsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhOpsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
    return cmd;
}

/* Invokes AlienHarvesters_009 with its true 4-argument binary signature. */
static void BhOps_UpdateAnim(void *anim_work, s32 anim_id, s32 sub_id, f32 speed) {
    void *fn_raw = AlienHarvesters_009;
    BhOpsAnimUpdateFn fn = fn_raw;

    fn(anim_work, anim_id, sub_id, speed);
}

/* Invokes AlienHarvesters_010 with its true floating-point speed argument. */
static void BhOps_AdvanceAnim(void *anim_work, f32 speed) {
    void *fn_raw = AlienHarvesters_010;
    BhOpsAnimAdvanceFn fn = fn_raw;

    fn(anim_work, speed);
}

/* Invokes WeaponsAnd_077 with its true 4-argument binary signature. */
static void BhOps_FireWeapon(s16 *actor_words, s32 slot, void *muzzle_pos, void *target_pos) {
    void *fn_raw = WeaponsAnd_077;
    BhOpsWeaponFireFn fn = fn_raw;

    fn(actor_words, slot, muzzle_pos, target_pos);
}

/* Populates a floating-point aim position from the quarter-scaled camera focus vector. */
static void BhOps_LoadScaledCamFocus(BhOpsVec3f *out_pos) {
    void *cam_raw = BhOps_AddrToPtr(gArenaWork_0552);
    const BhOpsVec3s *cam_pos = cam_raw;

    out_pos->x = (f32)(cam_pos->x / 4);
    out_pos->y = (f32)(cam_pos->y / 4);
    out_pos->z = (f32)(cam_pos->z / 4);
}

/* Selects strafe/fire/aim animation on button press when aiming or crouching. */
static void BhOps_TriggerButtonAnim(
    u16 button,
    f32 aim_blend,
    const BhOpsAnimInfo *anim_table,
    const BhOpsWeaponEntry *weapon_table,
    s32 is_aiming_mode
) {
    void *anim_raw = &gArenaWork_0463;
    BhOpsAnimWork *anim_work = anim_raw;

    if ((button & BH_OPS_BTN_C_RIGHT) != 0U) {
        AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_STRAFE_RIGHT, 0, aim_blend);
    } else if ((button & BH_OPS_BTN_C_LEFT) != 0U) {
        AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_STRAFE_LEFT, 0, aim_blend);
    } else if ((button & BH_OPS_BTN_C_UP) != 0U) {
        AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_STRAFE_UP, 0, aim_blend);
    } else if ((gArenaWork_0466 != BH_OPS_ANIM_STRAFE_RIGHT) &&
               (gArenaWork_0466 != BH_OPS_ANIM_STRAFE_LEFT) &&
               (gArenaWork_0466 != BH_OPS_ANIM_STRAFE_UP)) {
        if ((button & BH_OPS_BTN_Z_TRIG) != 0U) {
            if (is_aiming_mode != 0) {
                gArenaWork_0467 &= ~BH_OPS_CTRL_FLAG_AIMING;
                AlienHarvesters_008(&gArenaWork_0463, weapon_table[gArenaWork_0457].fire_anim, 0, aim_blend);
                gArenaWork_0467 &= ~BH_OPS_CTRL_FLAG_GROUNDED;
            } else {
                if ((anim_table[anim_work->anim_id].flags &
                     (BH_OPS_ANIM_FLAG_WEAPON_FIRE | BH_OPS_ANIM_FLAG_SPECIAL_STATE)) == 0U) {
                    AlienHarvesters_008(&gArenaWork_0463, weapon_table[gArenaWork_0457].fire_anim, 0, aim_blend);
                }
                gArenaWork_0467 &= ~BH_OPS_CTRL_FLAG_GROUNDED;
            }
        } else if (is_aiming_mode != 0) {
            gArenaWork_0467 |= BH_OPS_CTRL_FLAG_GROUNDED;
            if ((anim_table[gArenaWork_0466].flags & BH_OPS_ANIM_FLAG_NO_AIM) == 0U) {
                AlienHarvesters_008(&gArenaWork_0463, weapon_table[gArenaWork_0457].aim_anim, 0, aim_blend);
            }
        }
    }
}

/* Linearly interpolates the player actor position toward the active transition target. */
static void BhOps_InterpActorToTransition(
    s16 *actor_words,
    BhOpsPlayerActor *actor,
    const BhOpsTransitionState *trans,
    f32 step,
    f64 total_frames
) {
    s16 idx = trans->pair_index;
    f32 pos_x = (f32)actor->pos_x + (f32)(((f64)((f32)(trans->target_x[idx] - actor->pos_x) * step)) / total_frames);
    f32 pos_y = (f32)actor->pos_y + (f32)(((f64)((f32)(trans->target_y[idx] - actor->pos_y) * step)) / total_frames);
    f32 pos_z = (f32)actor->pos_z + (f32)(((f64)((f32)(trans->target_z[idx] - actor->pos_z) * step)) / total_frames);

    AlienHarvesters_112(actor_words, pos_x);
    AlienHarvesters_113(actor_words, pos_y);
    AlienHarvesters_114(actor_words, pos_z);
}

/* Spawns exit-leap impact particles at the player actor's ground X/Z position. */
static void BhOps_SpawnTransitionSparkBurst(const BhOpsPlayerActor *actor) {
    BhOpsPos2s origin;
    u8 color[3];

    origin.x = actor->pos_x;
    origin.z = actor->pos_z;
    color[0] = (u8)BH_OPS_PARTICLE_RGB_GRAY;
    color[1] = (u8)BH_OPS_PARTICLE_RGB_GRAY;
    color[2] = (u8)BH_OPS_PARTICLE_RGB_GRAY;
    PlayerControl_024(&origin.x, 0x25, 0xD3, 0x84U, color, 0x34, 7, 0U);
}

/* Renders the active skeleton using either dual-part or single-part rendering. */
static void BhOps_RenderAnimModel(
    BhOpsAnimWork *anim_work,
    const BhOpsAnimInfo *anim_table,
    f32 blend_speed,
    s32 double_on_weapon_switch
) {
    s32 anim_ptr = (s32)BhOps_PtrToAddr(anim_work);

    if ((anim_table[anim_work->anim_id].flags & BH_OPS_ANIM_FLAG_RENDER_ALT) != 0U) {
        Render_Routine_077(
            anim_work->model_404,
            anim_work->aux_408,
            anim_ptr,
            BH_OPS_RENDER_BONE_FLAG,
            blend_speed,
            anim_work->anim_rate
        );
    } else {
        if ((double_on_weapon_switch != 0) && (anim_work->anim_id == BH_OPS_ANIM_WEAPON_SWITCH)) {
            Render_Routine_071(anim_work->model_404, anim_ptr, BH_OPS_RENDER_BONE_FLAG, anim_work->anim_rate);
        }
        Render_Routine_071(anim_work->model_404, anim_ptr, BH_OPS_RENDER_BONE_FLAG, anim_work->anim_rate);
    }
}

/* Checks the weapon unlock table returned by Audio_Routine_001 for the given segment pointer. */
static s32 BhOps_CheckWeaponUnlockTable(u32 seg_addr) {
    void *fn_raw = Audio_Routine_001;
    BhOpsSegToVirtFn seg_to_virt = fn_raw;
    void *table_raw = seg_to_virt(seg_addr);
    const BhOpsWeaponUnlockEntry *entries = table_raw;
    s32 count = 0;
    s32 sum = 0;
    BhOpsWeaponUnlockEntry entry;

    do {
        entry = entries[count];
        count += 1;
        sum += (s32)entry.tag;
    } while ((entry.tag != BH_OPS_WEAPON_UNLOCK_END_TAG) || (count >= BH_OPS_WEAPON_UNLOCK_ABORT_CNT));

    if ((gBhState_0092 & BH_OPS_UNLOCK_FLAG_BLOCKED) != 0U) {
        return 0;
    }

    if ((sum == BH_OPS_WEAPON_UNLOCK_TARGET_SUM) && (count == BH_OPS_WEAPON_UNLOCK_TARGET_CNT)) {
        return 1;
    }
    return 0;
}

/* Launches a cutscene sequence from a callback, scene ID, and mode flag. */
static void BhOps_StartCutscene(BhOpsCutsceneTickFn callback, s16 scene_id, s32 mode_flag) {
    if (gBhState_0067 == 0) {
        return;
    }

    if (scene_id == 1) {
        gBhConstFlt_0151 = 0.0f;
    }

    gBhState_0056 = 0;
    gBhState_0417 = 0;
    AlienHarvesters_034((s32)((u32)(s32)scene_id & 0xFFU));
    gArenaWork_0496 = (s8)scene_id;
    gBhState_0068 = (mode_flag != 0) ? 3 : 0xB;

    if (scene_id != 3) {
        gArenaWork_0147 = 0;
    }

    gArenaWork_0007 = 0;
    gArenaWork_0049 = 0;
    gArenaWork_0499 = 0;
    gArenaWork_0497 = 0U;
    if (callback != NULL) {
        BhHarvesterOpsPtrConv conv = { 0 };

        conv.cutscene_fn = callback;
        gArenaWork_0497 = (u32)conv.addr;
        callback();
    }
    AlienHarvesters_042(&gArenaWork_0483, 0, BH_OPS_CUTSCENE_TRACK_COUNT);
}

void AlienHarvesters_025(s16 *actor_words, u16 *pad_words) {
    void *actor_raw = actor_words;
    BhOpsPlayerActor *actor = actor_raw;
    void *pad_raw = pad_words;
    const BhOpsContPad *pad = pad_raw;
    void *anim_raw = &gArenaWork_0463;
    BhOpsAnimWork *anim_work = anim_raw;
    void *anim_tbl_raw = &gGameData_0251;
    const BhOpsAnimInfo *anim_table = anim_tbl_raw;
    void *weapon_tbl_raw = &gGameData_0241;
    const BhOpsWeaponEntry *weapon_table = weapon_tbl_raw;
    void *yaw_slot_raw = &gGameData_0252;
    s32 *stored_target_yaw = yaw_slot_raw;
    void *turn_curve_raw = &gBhConst_0219;
    const u8 *turn_curve = turn_curve_raw;
    f32 aim_blend = 0.0f;
    s32 ctrl_flags;

    Render_Routine_032(actor->pos_x, actor->pos_z);
    AlienHarvesters_091(actor->pos_x, actor->pos_z, actor->yaw);
    gBhConstFlt_0110 = 1.0f;

    if ((gBhState_0433 != 0) || ((anim_table[gArenaWork_0466].flags & BH_OPS_ANIM_FLAG_ALLOW_TURN) != 0U)) {
        Audio_Routine_041(gArenaWork_0467);
        if ((gArenaWork_0466 == 0x12) || (gArenaWork_0466 == 0x15) ||
            (gArenaWork_0466 == 0x14) || (gArenaWork_0466 == 0x13)) {
            s8 stick_x = pad->stick_x;
            s8 stick_y = pad->stick_y;
            f32 stick_mag = sqrtf((f32)((stick_x * stick_x) + (stick_y * stick_y)));

            if ((f32)((f64)stick_mag / BH_OPS_STICK_MAX_SPEED) > 0.0f) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_WATER_IDLE, 0, 0.0f);
            }
        }
        AlienHarvesters_027(actor_words, pad_words);
        actor->prev_yaw = actor->yaw;
        return;
    }

    ctrl_flags = gArenaWork_0467;
    if ((ctrl_flags & BH_OPS_CTRL_FLAG_NO_AIM_LOCK) != 0) {
        f32 render_rate;

        if (gArenaWork_0466 != BH_OPS_ANIM_IDLE) {
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
            ctrl_flags = gArenaWork_0467;
        }
        Audio_Routine_041(ctrl_flags);
        render_rate = (anim_work->anim_id == BH_OPS_ANIM_WEAPON_SWITCH)
                          ? (anim_work->anim_rate * 2.0f)
                          : anim_work->anim_rate;
        Render_Routine_071(
            anim_work->model_404,
            (s32)BhOps_PtrToAddr(&gArenaWork_0463),
            BH_OPS_RENDER_BONE_FLAG,
            render_rate
        );
        actor->prev_yaw = actor->yaw;
        return;
    }

    ctrl_flags |= BH_OPS_CTRL_FLAG_GROUNDED;
    gArenaWork_0467 = ctrl_flags & ~BH_OPS_CTRL_FLAG_AIMING;
    AlienHarvesters_111(actor_words, 0.0f);
    Core_Routine_030(0x20);

    if (((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) == 0) &&
        ((actor->pos_y < (gArenaWork_0009 - BH_OPS_WATER_MARGIN)) ||
         ((gArenaWork_0031 & BH_OPS_WORLD_FLAG_WATER_OVERRIDE) != 0))) {
        s16 probe_x = (s16)(s32)((((f64)(f32)coss((u16)actor->yaw) / BH_OPS_TRIG_SCALE) * BH_OPS_WATER_PROBE_DIST) +
                                 (f64)actor->pos_x);
        s16 probe_z = (s16)(s32)((((f64)(f32)sins((u16)actor->yaw) / BH_OPS_TRIG_SCALE) * BH_OPS_WATER_PROBE_DIST) +
                                 (f64)actor->pos_z);
        s16 probe_y;
        s16 cur_y;

        gArenaWork_0450 = probe_x;
        gArenaWork_0451 = probe_z;
        probe_y = (s16)(PlayerControl_012(probe_x, probe_z) >> 8);
        cur_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> 8);

        if (((probe_y <= (gArenaWork_0009 - BH_OPS_WATER_MARGIN)) && (probe_y < cur_y)) ||
            ((gArenaWork_0031 & BH_OPS_WORLD_FLAG_WATER_OVERRIDE) != 0)) {
            AlienHarvesters_005();
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_DIVE_ENTER, 0, 0.0f);
        }
    }

    if (((pad->button & BH_OPS_BTN_L_TRIG) != 0U) && ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) == 0)) {
        gArenaWork_0467 |= BH_OPS_CTRL_FLAG_CROUCH_ACTION;
    } else if (((pad->button & BH_OPS_BTN_R_TRIG) != 0U) && ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) == 0)) {
        s8 stick_x = pad->stick_x;
        s8 stick_y = pad->stick_y;
        s16 stick_x_clamped;
        s32 abs_stick_x;
        s32 stick_delta;
        f32 abs_delta;
        f32 turn_norm;
        f32 turn_accel;
        BhOpsVec3f cam_aim_pos;
        BhOpsVec3f aim_target;

        gArenaWork_0467 |= BH_OPS_CTRL_FLAG_AIMING;
        AlienHarvesters_003(actor_words);

        if ((stick_x >= BH_OPS_STICK_DEADZONE_NEG) && (stick_x < BH_OPS_STICK_DEADZONE_POS)) {
            stick_x = 0;
        }
        if ((stick_y >= BH_OPS_STICK_DEADZONE_NEG) && (stick_y < BH_OPS_STICK_DEADZONE_POS)) {
            stick_y = 0;
        }
        if (stick_x > BH_OPS_STICK_CLAMP_MAX) {
            stick_x = BH_OPS_STICK_CLAMP_MAX;
        }
        if (stick_x < -BH_OPS_STICK_CLAMP_MAX) {
            stick_x = -BH_OPS_STICK_CLAMP_MAX;
        }
        (void)stick_y;

        stick_x_clamped = (s16)stick_x;
        BhOps_LoadScaledCamFocus(&cam_aim_pos);
        aim_target.x = gBhConstFlt_0062;
        aim_target.y = gBhConstFlt_0063;
        aim_target.z = gBhConstFlt_0064;
        gArenaWork_0431 = AlienHarvesters_001(
            stick_x_clamped,
            &cam_aim_pos.x,
            &aim_target.x,
            BH_OPS_ANGLE_QUARTER_TURN - gArenaWork_0434,
            BH_OPS_AIM_CAM_DIST
        );

        abs_stick_x = (stick_x_clamped >= 0) ? (s32)stick_x_clamped : (s32)(-stick_x_clamped);
        turn_norm = (f32)turn_curve[abs_stick_x] / BH_OPS_STICK_NORM_DIV;
        stick_delta = (s32)gGameData_0254 - (s32)stick_x_clamped;
        abs_delta = (stick_delta >= 0) ? (f32)stick_delta : (f32)(-stick_delta);
        if (abs_delta < gGameFlt_0044) {
            abs_delta = gGameFlt_0044 - 2.0f;
            if (gGameFlt_0044 < 2.0f) {
                abs_delta = 0.0f;
            }
        }
        turn_accel = (f32)(((f64)abs_delta / BH_OPS_TURN_DELTA_DIV) + 1.0);
        if (turn_accel > BH_OPS_TURN_MULT_MAX) {
            turn_accel = BH_OPS_TURN_MULT_MAX;
        }

        gGameData_0254 = (u32)stick_x_clamped;
        gGameFlt_0044 = abs_delta;

        if (stick_x_clamped < 0) {
            gArenaWork_0453 = (s32)((f32)(s16)(s32)(((f64)turn_norm * -BH_OPS_TURN_RATE_DEG * BH_OPS_TRIG_SCALE) /
                                                     BH_OPS_DEG_HALF_CIRCLE) *
                                    turn_accel);
        } else {
            gArenaWork_0453 = (s32)((f32)(s16)(s32)(((f64)turn_norm * BH_OPS_TURN_RATE_DEG * BH_OPS_TRIG_SCALE) /
                                                     BH_OPS_DEG_HALF_CIRCLE) *
                                    turn_accel);
        }
        if ((gBhState_0025 & BH_OPS_CFG_FAST_TURN) != 0U) {
            gArenaWork_0453 *= 2;
        }
        actor->yaw = (s16)(actor->yaw + gArenaWork_0453);

        if ((pad->button & BH_OPS_BTN_Z_TRIG) != 0U) {
            aim_blend = DestructiblesAnd_120(actor_words, &cam_aim_pos.x);
        } else if ((pad->button & (BH_OPS_BTN_C_RIGHT | BH_OPS_BTN_C_LEFT | BH_OPS_BTN_C_UP)) == 0U) {
            if ((anim_table[gArenaWork_0466].flags & BH_OPS_ANIM_FLAG_NO_AIM) == 0U) {
                aim_blend = DestructiblesAnd_120(actor_words, &cam_aim_pos.x);
            }
        }
        BhOps_TriggerButtonAnim(pad->button, aim_blend, anim_table, weapon_table, 1);
    } else if (((pad->button & BH_OPS_BTN_Z_TRIG) != 0U) && ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) == 0)) {
        BhOpsVec3f cam_aim_pos;

        BhOps_LoadScaledCamFocus(&cam_aim_pos);
        aim_blend = DestructiblesAnd_120(actor_words, &cam_aim_pos.x);
        if ((pad->button & (BH_OPS_BTN_C_RIGHT | BH_OPS_BTN_C_LEFT | BH_OPS_BTN_C_UP)) == 0U) {
            if ((gArenaWork_0466 != BH_OPS_ANIM_STRAFE_RIGHT) &&
                (gArenaWork_0466 != BH_OPS_ANIM_STRAFE_LEFT) &&
                (gArenaWork_0466 != BH_OPS_ANIM_STRAFE_UP)) {
                AlienHarvesters_015(actor_words, pad_words);
            }
        }
        BhOps_TriggerButtonAnim(pad->button, aim_blend, anim_table, weapon_table, 0);
    } else {
        s8 stick_x = pad->stick_x;
        s8 stick_y = pad->stick_y;
        f32 stick_mag = sqrtf((f32)((stick_x * stick_x) + (stick_y * stick_y)));
        f32 stick_ratio = (f32)((f64)stick_mag / BH_OPS_STICK_MAX_SPEED);
        f32 target_speed = stick_ratio * BH_OPS_MOVE_RUN_SPEED;
        s32 cur_anim = gArenaWork_0466;
        s16 target_yaw = (s16)(Core_Routine_035((f32)pad->stick_x, (f32)(-pad->stick_y)) - gArenaWork_0473);
        u32 anim_flags;

        gArenaWork_0467 |= BH_OPS_CTRL_FLAG_GROUNDED;
        actor->state_22 = 0;
        *stored_target_yaw = (s32)target_yaw;

        if ((anim_table[cur_anim].flags & (BH_OPS_ANIM_FLAG_WEAPON_FIRE | BH_OPS_ANIM_FLAG_SPECIAL_STATE)) != 0U) {
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
        }

        if (((f64)stick_mag > BH_OPS_MOVE_IDLE_MAX) && (cur_anim != BH_OPS_ANIM_SPRINT_CHARGE)) {
            s16 yaw_diff = (s16)(actor->yaw - target_yaw);

            if ((cur_anim == BH_OPS_ANIM_WATER_IDLE) &&
                ((f64)gGameFlt_0043 >= BH_OPS_MOVE_SPRINT_MIN) &&
                ((gArenaWork_0031 & BH_OPS_WORLD_FLAG_NO_SPRINT) == 0) &&
                ((yaw_diff >= BH_OPS_SPRINT_ANGLE_LIMIT) || (yaw_diff < -(BH_OPS_SPRINT_ANGLE_LIMIT - 1)))) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_SPRINT_CHARGE, 0, 0.0f);
                *stored_target_yaw = (s32)target_yaw;
            } else {
                s16 desired_yaw = (s16)(Core_Routine_035((f32)pad->stick_x, (f32)(-pad->stick_y)) - gArenaWork_0473);

                AlienHarvesters_002(actor_words, desired_yaw, stick_ratio);
            }
        }

        if (cur_anim == BH_OPS_ANIM_SPRINT_CHARGE) {
            s32 yaw_err;

            DestructiblesAnd_028(
                (s16)(s32)actor->world_x,
                (s16)(s32)actor->world_y,
                (s16)(s32)actor->world_z,
                0x0A,
                2,
                1,
                0x1EU,
                0xC1U,
                0xB4U,
                0x96U,
                0x64U
            );
            yaw_err = (s32)target_yaw - (s32)actor->yaw;
            if (yaw_err < 0) {
                actor->yaw = (s16)(s32)((f64)actor->yaw +
                                        ((f64)(target_yaw - actor->yaw) *
                                         ((f64)(f32)AlienHarvesters_011(&gArenaWork_0463) / BH_OPS_YAW_BLEND_DIVISOR)));
                yaw_err = (s32)target_yaw - (s32)actor->yaw;
            }
            if (yaw_err > 0) {
                actor->yaw = (s16)(s32)((f64)actor->yaw -
                                        ((f64)(target_yaw - actor->yaw) *
                                         ((f64)(f32)AlienHarvesters_011(&gArenaWork_0463) / BH_OPS_YAW_BLEND_DIVISOR)));
            }
        }

        anim_flags = anim_table[gArenaWork_0466].flags;
        if ((anim_flags & BH_OPS_ANIM_FLAG_ZERO_SPEED) != 0U) {
            target_speed = 0.0f;
        }
        if ((anim_flags & BH_OPS_ANIM_FLAG_LOCK_MOVE) == 0U) {
            AlienHarvesters_111(actor_words, target_speed);
        }

        if (((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) != 0) &&
            ((((actor->flags_20 & BH_OPS_ACTOR_FLAG_ON_GROUND) == 0U) &&
              ((gArenaWork_0009 - BH_OPS_WATER_MARGIN) < actor->pos_y)) ||
             (gArenaWork_0009 < actor->pos_y))) {
            s16 back_x = (s16)(s32)((f64)actor->pos_x -
                                    (((f64)(f32)coss((u16)actor->yaw) / BH_OPS_TRIG_SCALE) * BH_OPS_WATER_PROBE_DIST));
            s16 back_z = (s16)(s32)((f64)actor->pos_z -
                                    (((f64)(f32)sins((u16)actor->yaw) / BH_OPS_TRIG_SCALE) * BH_OPS_WATER_PROBE_DIST));

            gArenaWork_0450 = back_x;
            gArenaWork_0451 = back_z;
            if ((gArenaWork_0009 - BH_OPS_WATER_MARGIN) < (s16)(PlayerControl_012(back_x, back_z) >> 8)) {
                AlienHarvesters_006();
                if ((actor->flags_20 & BH_OPS_ACTOR_FLAG_ON_GROUND) == 0U) {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_STOP_SWIM, 0, 0.0f);
                    osSyncPrintf("Animate player stop swimming\n");
                }
            }
        }

        if ((gArenaWork_0466 == BH_OPS_ANIM_DIVE_ENTER) &&
            ((actor->speed_fixed >> BH_OPS_SWIM_EXIT_SPEED_SHIFT) < BH_OPS_SWIM_MIN_SPEED_THRESH)) {
            AlienHarvesters_111(actor_words, BH_OPS_SWIM_BOOST_SPEED);
        }

        if (((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) == BH_OPS_CTRL_FLAG_SWIMMING) &&
            (gArenaWork_0466 != BH_OPS_ANIM_DIVE_ENTER)) {
            if (gArenaWork_0466 == BH_OPS_ANIM_SWIM_MOVE) {
                AlienHarvesters_111(actor_words, BH_OPS_SWIM_PADDLE_SPEED);
                WaveAnd_056(
                    actor_words,
                    (s16)((gBhState_0017 & 1U) + BH_OPS_SWIM_SPLASH_SFX_BASE),
                    actor->pos_x,
                    actor->pos_y,
                    actor->pos_z
                );
            } else {
                AlienHarvesters_111(actor_words, 0.0f);
            }
        }
    }

    Audio_Routine_041(gArenaWork_0467);
    AlienHarvesters_027(actor_words, pad_words);
    actor->prev_yaw = actor->yaw;
}

s32 AlienHarvesters_026(s16 *actor_words, s16 target_yaw) {
    void *actor_raw = actor_words;
    const BhOpsPlayerActor *actor = actor_raw;
    void *angles_raw = &gGameData_0255;
    const s32 *angles = angles_raw;
    void *fast_raw = &gGameData_0256;
    const s32 *fast_anims = fast_raw;
    void *slow_raw = &gGameData_0257;
    const s32 *slow_anims = slow_raw;
    s32 rel_angle = ((((s32)(target_yaw + BH_OPS_ANGLE_WRAP_THREE_QTR) % BH_OPS_ANGLE_MOD_RANGE) -
                      ((s32)(actor->yaw + BH_OPS_ANGLE_WRAP_HALF) % BH_OPS_ANGLE_MOD_RANGE)) +
                     BH_OPS_ANGLE_WRAP_QUARTER) %
                    BH_OPS_ANGLE_MOD_RANGE;
    s32 best_diff = BH_OPS_DODGE_INIT_DIFF;
    s32 best_anim = BH_OPS_ANIM_DODGE_DEFAULT;
    s32 idx;

    for (idx = 0; idx < BH_OPS_DODGE_TABLE_COUNT; idx++) {
        s32 diff = angles[idx] - rel_angle;
        s32 abs_diff = ABS(diff);

        if (abs_diff < best_diff) {
            best_diff = abs_diff;
            best_anim = (gArenaWork_0472 >= BH_OPS_DODGE_SPEED_THRESH) ? fast_anims[idx] : slow_anims[idx];
        }
    }

    return best_anim;
}

void AlienHarvesters_027(s16 *actor_words, u16 *pad_words) {
    void *actor_raw = actor_words;
    BhOpsPlayerActor *actor = actor_raw;
    void *pad_raw = pad_words;
    const BhOpsContPad *pad = pad_raw;
    void *anim_raw = &gArenaWork_0463;
    BhOpsAnimWork *anim_work = anim_raw;
    void *trans_raw = &gArenaWork_0458;
    BhOpsTransitionState *trans = trans_raw;
    void *anim_tbl_raw = &gGameData_0251;
    const BhOpsAnimInfo *anim_table = anim_tbl_raw;
    void *weapon_tbl_raw = &gGameData_0241;
    const BhOpsWeaponEntry *weapon_table = weapon_tbl_raw;
    void *vehicles_raw = &gBhState_0011;
    const BhOpsVehicleSlot *vehicles = vehicles_raw;
    void *type_stats_raw = &gArenaWork_0828;
    const BhOpsEntityTypeStats *type_stats = type_stats_raw;
    void *triggers_raw = &gBhState_0016;
    const BhOpsTriggerSlot *triggers = triggers_raw;
    void *player_raw = BhOps_AddrToPtr(gBhState_0019);
    const BhOpsPlayerActor *player_actor = player_raw;
    f32 move_blend = 0.0f;
    s32 transition_active;

    if ((anim_table[anim_work->anim_id].flags & BH_OPS_ANIM_FLAG_WATER_TICK) != 0U) {
        WaveAnd_030((s32)(anim_work->scale_y / 4.0f));
    }

    transition_active = gBhState_0433;
    if (transition_active != 0) {
        switch (trans->mode) {
        case BH_OPS_TRANS_PATH_5:
            if (anim_work->anim_id != BH_OPS_ANIM_WATER_IDLE) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_WATER_IDLE, 0, 0.0f);
            }
            /* fallthrough */
        case BH_OPS_TRANS_PATH_4:
            move_blend = 1.0f;
            if (anim_work->path_step_424 == 0U) {
                s32 init_anim = anim_work->path_ptr_420[0];

                if (anim_work->anim_id != init_anim) {
                    AlienHarvesters_008(&gArenaWork_0463, init_anim, 0, 0.0f);
                }
            }
            if (anim_work->model_404->anim_active == 0) {
                s32 next_anim;

                anim_work->path_step_424 = (u8)(anim_work->path_step_424 + 1U);
                anim_work->path_ptr_420 += 1;
                next_anim = anim_work->path_ptr_420[0];
                if (next_anim == BH_OPS_ANIM_PATH_END) {
                    gBhState_0433 = 0;
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                } else if (anim_work->anim_id != next_anim) {
                    AlienHarvesters_008(&gArenaWork_0463, next_anim, 0, 0.0f);
                }
            }
            break;

        case BH_OPS_TRANS_INTERIOR:
            WaveAnd_048(1);
            gBhState_0433 = 0;
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
            break;

        case BH_OPS_TRANS_BUILDING_DOOR:
            if (((u16)actor->yaw) != ((u16)trans->target_yaw[0])) {
                AlienHarvesters_004(actor_words, trans->target_yaw[trans->pair_index]);
            } else if (anim_work->anim_id != (s32)trans->target_anim) {
                AlienHarvesters_008(&gArenaWork_0463, (s32)trans->target_anim, 0, 0.0f);
            } else if ((VehiclePhysics_134(gBhState_0474) != 0) && (gBhState_0476 == 0)) {
                if ((f64)gBhConstFlt_0152 == 0.0) {
                    if ((anim_work->model_404->anim_active == 0) ||
                        (AlienHarvesters_011(&gArenaWork_0463) == 3)) {
                        Audio_Routine_059(BH_OPS_SFX_DOOR_OPEN);
                        gBhConstFlt_0152 = 0.03f;
                    }
                } else {
                    if (anim_work->model_404->anim_active == 0) {
                        AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                    }
                    if ((f64)gBhConstFlt_0151 >= 1.0) {
                        gBhState_0433 = 0;
                        AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                    }
                }
            } else if (anim_work->model_404->anim_active == 0) {
                if (gArenaWork_0495 <= 0) {
                    gBhState_0068 = BH_OPS_DOOR_FAIL_GAME_STATE;
                    gBhState_0433 = 0;
                } else {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                }
            }

            if ((actor->flags_20 & BH_OPS_ACTOR_FLAG_FALLING) != 0U) {
                gBhState_0433 = 0;
            }
            if (((triggers[gBhState_0204].flags >> 12) & BH_OPS_TRIGGER_FLAG_ABORT_DOOR) != 0U) {
                gBhState_0433 = 0;
            }
            if ((gBhState_0433 == 0) && (actor->health <= 0)) {
                actor->health = 1;
            }
            break;

        case BH_OPS_TRANS_VEHICLE_EXIT: {
            s16 target_yaw;

            if (vehicles[gArenaWork_0481].health <= 0) {
                gBhState_0433 = 0;
            }
            target_yaw = trans->target_yaw[trans->pair_index];
            if (((u16)actor->yaw) != ((u16)target_yaw)) {
                AlienHarvesters_004(actor_words, target_yaw);
                gArenaWork_0452 = 0;
                gBhConstFlt_0107 = 0.0f;
            } else {
                if (anim_work->anim_id != BH_OPS_ANIM_CLIMB_UP) {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_CLIMB_UP, 0, 0.0f);
                }
                if ((gArenaWork_0452 == 0) && (AlienHarvesters_011(&gArenaWork_0463) == 5)) {
                    Audio_Routine_059(BH_OPS_SFX_EXIT_LEAP);
                    gArenaWork_0452 = 1;
                }
                if (AlienHarvesters_011(&gArenaWork_0463) >= 5) {
                    const BhOpsVehicleSlot *vehicle = &vehicles[gArenaWork_0481];
                    f32 step = gBhConstFlt_0107 + 1.0f;
                    s32 top_y = (type_stats[vehicle->type_id].height_scale * 6) + (s32)vehicle->pos_y;
                    s32 foot_y = (s32)anim_work->scale_y + (s32)actor->pos_y;

                    gBhConstFlt_0107 = step;
                    BhOps_InterpActorToTransition(actor_words, actor, trans, step, BH_OPS_VEHICLE_INTERP_FRAMES);
                    if (((top_y - 0xC8) < foot_y) && (foot_y < (top_y + 0x32))) {
                        DestructiblesAnd_067(BH_OPS_SFX_VEHICLE_HIT);
                        Core_Routine_005(BH_OPS_RUMBLE_STRENGTH_EXIT, BH_OPS_RUMBLE_HOLD_EXIT, BH_OPS_RUMBLE_DECAY_EXIT);
                    }
                }
                if ((f64)gBhConstFlt_0107 == BH_OPS_VEHICLE_INTERP_FRAMES) {
                    s16 idx = trans->pair_index;

                    AlienHarvesters_112(actor_words, (f32)trans->target_x[idx]);
                    AlienHarvesters_114(actor_words, (f32)trans->target_z[idx]);
                    gBhState_0433 = 0;
                    gBhState_0434 = 0;
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                    AlienHarvesters_133(gArenaWork_0480, gArenaWork_0481);
                    AlienHarvesters_137(gArenaWork_0482);
                    BhOps_SpawnTransitionSparkBurst(actor);
                }
                actor->vel_x = 0.0f;
                actor->vel_y = 0.0f;
                actor->vel_z = 0.0f;
            }
            break;
        }

        case BH_OPS_TRANS_EXIT_POINT: {
            f32 step;

            if ((anim_work->anim_id != BH_OPS_ANIM_CLIMB_UP) &&
                (anim_work->anim_id != BH_OPS_ANIM_CLIMB_WATER)) {
                gArenaWork_0452 = 0;
                gBhConstFlt_0107 = 0.0f;
                if ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) != 0) {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_CLIMB_WATER, 8, 0.0f);
                } else {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_CLIMB_UP, 8, 0.0f);
                }
            }
            if ((gArenaWork_0452 == 0) && (AlienHarvesters_011(&gArenaWork_0463) == 5)) {
                Audio_Routine_059(BH_OPS_SFX_EXIT_LEAP);
                gArenaWork_0452 = 1;
            }
            if (AlienHarvesters_011(&gArenaWork_0463) >= 5) {
                BhOps_InterpActorToTransition(
                    actor_words,
                    actor,
                    trans,
                    gBhConstFlt_0107,
                    BH_OPS_EXIT_INTERP_FRAMES
                );
            } else {
                const BhOpsVehicleSlot *vehicle = &vehicles[gBhState_0485];
                s32 top_y = (type_stats[vehicle->type_id].height_scale * 6) + (s32)vehicle->pos_y;
                s32 foot_y = (s32)anim_work->scale_y + (s32)actor->pos_y;

                AlienHarvesters_112(actor_words, (f32)vehicle->pos_x);
                AlienHarvesters_114(actor_words, (f32)vehicle->pos_z);
                if (((top_y - 0x64) < foot_y) && (foot_y < (top_y + 0x5A))) {
                    DestructiblesAnd_067(BH_OPS_SFX_VEHICLE_HIT);
                    Core_Routine_005(BH_OPS_RUMBLE_STRENGTH_EXIT, BH_OPS_RUMBLE_HOLD_EXIT, BH_OPS_RUMBLE_DECAY_EXIT);
                }
            }

            step = gBhConstFlt_0107;
            if (((f64)step == BH_OPS_EXIT_INTERP_FRAMES) ||
                ((gArenaWork_0009 >= actor->pos_y) && ((f64)step > BH_OPS_EXIT_WATER_STEP_MIN))) {
                s16 idx = trans->pair_index;

                AlienHarvesters_112(actor_words, (f32)trans->target_x[idx]);
                AlienHarvesters_113(actor_words, (f32)trans->target_y[idx]);
                AlienHarvesters_114(actor_words, (f32)trans->target_z[idx]);
                if ((gArenaWork_0009 - BH_OPS_WATER_MARGIN) >= actor->pos_y) {
                    AlienHarvesters_005();
                    step = (f32)BH_OPS_EXIT_INTERP_FRAMES;
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_SWIM_IDLE, 4, 0.0f);
                } else {
                    AlienHarvesters_006();
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                }
                gBhState_0433 = 0;
                BhOps_SpawnTransitionSparkBurst(actor);
            }
            actor->vel_x = 0.0f;
            actor->vel_y = 0.0f;
            actor->vel_z = 0.0f;
            gBhConstFlt_0107 = step + 1.0f;
            break;
        }

        default:
            break;
        }
    }

    if (transition_active == 0) {
        void *death_anims_raw = &gGameData_0249;
        const s32 *death_anims = death_anims_raw;
        s32 idle_anim;
        s32 idle_sub_anim;
        f32 stick_mag;
        s32 ctrl_flags;
        s32 swim_flag;
        s32 aiming_flag;
        u16 actor_flags;

        WaveAnd_048(0);
        ctrl_flags = gArenaWork_0467;
        if (((ctrl_flags & BH_OPS_CTRL_FLAG_DYING) != BH_OPS_CTRL_FLAG_DYING) && (player_actor->health <= 0)) {
            if ((ctrl_flags & BH_OPS_CTRL_FLAG_SWIMMING) != 0) {
                gArenaWork_0470 = BH_OPS_DEATH_DYING_SUBSTATE;
            }
            AlienHarvesters_008(&gArenaWork_0463, death_anims[gArenaWork_0470], 0, 0.0f);
            gArenaWork_0467 |= BH_OPS_CTRL_FLAG_DYING;
            osSyncPrintf("PLAYER IS DYING\n");
        }
        if ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_DYING) == BH_OPS_CTRL_FLAG_DYING) {
            Render_Routine_071(
                anim_work->model_404,
                (s32)BhOps_PtrToAddr(&gArenaWork_0463),
                BH_OPS_RENDER_BONE_FLAG,
                anim_work->anim_rate
            );
            return;
        }

        ctrl_flags = gArenaWork_0467;
        if ((f64)((f32)actor->health / (f32)type_stats[actor->type_id].max_health) < BH_OPS_LOW_HEALTH_RATIO) {
            gArenaWork_0467 = ctrl_flags | BH_OPS_CTRL_FLAG_LOW_HEALTH;
            if (anim_work->anim_id == BH_OPS_ANIM_LOW_HEALTH_IDLE) {
                actor->health = (s16)(actor->health + 1);
            }
        } else if ((ctrl_flags & BH_OPS_CTRL_FLAG_LOW_HEALTH) == BH_OPS_CTRL_FLAG_LOW_HEALTH) {
            gArenaWork_0467 = ctrl_flags & ~BH_OPS_CTRL_FLAG_LOW_HEALTH;
            if (anim_work->anim_id == BH_OPS_ANIM_LOW_HEALTH_IDLE) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
            }
        }

        ctrl_flags = gArenaWork_0467;
        if ((ctrl_flags & BH_OPS_CTRL_FLAG_SWIMMING) == BH_OPS_CTRL_FLAG_SWIMMING) {
            idle_sub_anim = 2;
            idle_anim = BH_OPS_ANIM_SWIM_IDLE;
            if (anim_work->anim_id != BH_OPS_ANIM_WATER_IDLE) {
                actor->pos_y = (s16)(actor->pos_y - BH_OPS_SWIM_SINK_STEP);
            }
        } else {
            idle_sub_anim = 0;
            if ((gArenaWork_0009 - BH_OPS_WATER_MARGIN) >= actor->pos_y) {
                AlienHarvesters_005();
            }
            idle_anim = ((ctrl_flags & BH_OPS_CTRL_FLAG_LOW_HEALTH) == BH_OPS_CTRL_FLAG_LOW_HEALTH)
                            ? BH_OPS_ANIM_LOW_HEALTH_IDLE
                            : BH_OPS_ANIM_IDLE;
        }

        {
            s8 stick_x = pad->stick_x;
            s8 stick_y = pad->stick_y;

            stick_mag = sqrtf((f32)((stick_x * stick_x) + (stick_y * stick_y)));
            if ((f64)stick_mag > BH_OPS_STICK_MAX_SPEED) {
                stick_mag = (f32)BH_OPS_STICK_MAX_SPEED;
            }
        }

        ctrl_flags = gArenaWork_0467;
        swim_flag = ctrl_flags & BH_OPS_CTRL_FLAG_SWIMMING;
        if (swim_flag != BH_OPS_CTRL_FLAG_SWIMMING) {
            f64 speed_dbl = (f64)stick_mag;

            if (speed_dbl <= BH_OPS_MOVE_IDLE_MAX) {
                move_blend = (f32)((f64)gGameFlt_0043 - BH_OPS_MOVE_BLEND_STEP);
                gGameFlt_0043 = move_blend;
                if (move_blend < 0.0f) {
                    move_blend = 0.0f;
                    gGameFlt_0043 = 0.0f;
                }
            } else if (speed_dbl <= BH_OPS_MOVE_WALK_MAX) {
                f64 smoothed = (f64)gGameFlt_0043;

                move_blend = gGameFlt_0043;
                if (smoothed > BH_OPS_MOVE_WALK_STEP) {
                    move_blend = (f32)(smoothed - BH_OPS_MOVE_BLEND_STEP);
                    gGameFlt_0043 = move_blend;
                    smoothed = (f64)move_blend;
                }
                if (smoothed < BH_OPS_MOVE_WALK_STEP) {
                    move_blend = (f32)BH_OPS_MOVE_WALK_STEP;
                    gGameFlt_0043 = move_blend;
                }
            } else {
                f32 target_ratio = (f32)((speed_dbl - BH_OPS_MOVE_WALK_MAX) / BH_OPS_MOVE_RUN_RANGE);
                f32 diff = gGameFlt_0043 - target_ratio;
                f32 abs_diff = (diff < 0.0f) ? -diff : diff;

                if ((f64)abs_diff < BH_OPS_MOVE_BLEND_STEP) {
                    gGameFlt_0043 = target_ratio;
                } else if (target_ratio < gGameFlt_0043) {
                    gGameFlt_0043 = (f32)((f64)gGameFlt_0043 - BH_OPS_MOVE_BLEND_STEP);
                } else if (gGameFlt_0043 < target_ratio) {
                    gGameFlt_0043 = (f32)((f64)gGameFlt_0043 + BH_OPS_MOVE_BLEND_STEP);
                }
                move_blend = gGameFlt_0043;
            }
        } else {
            move_blend = (f32)((f64)stick_mag / BH_OPS_STICK_MAX_SPEED);
        }

        actor_flags = actor->flags_20;
        if (((actor_flags & BH_OPS_ACTOR_FLAG_ON_GROUND) != 0U) &&
            ((actor_flags & BH_OPS_ACTOR_FLAG_IN_AIR) == 0U) &&
            (swim_flag == 0)) {
            gArenaWork_0462 += 1;
            gArenaWork_0456 += 1;
            if ((gArenaWork_0456 == BH_OPS_AIRBORNE_FALL_THRESH) && (actor->vel_y > 0.0f)) {
                s16 yaw_diff = (s16)(actor->yaw - gArenaWork_0468);
                s16 abs_yaw_diff = (yaw_diff < 0) ? (s16)(-yaw_diff) : yaw_diff;

                if (abs_yaw_diff < BH_OPS_SPRINT_ANGLE_LIMIT) {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_FALL_FWD, 0, 0.0f);
                } else {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_FALL_BACK, 0, 0.0f);
                }
            }
        } else if ((actor_flags & BH_OPS_ACTOR_FLAG_FALLING) != 0U) {
            if (anim_work->anim_id != BH_OPS_ANIM_FALL_BACK) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_FALL_BACK, 0, 0.0f);
            }
        } else if (anim_work->anim_id == BH_OPS_ANIM_FALL_FWD) {
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_LAND_FWD, 0, 0.0f);
        } else if (anim_work->anim_id == BH_OPS_ANIM_FALL_BACK) {
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_LAND_BACK, 0, 0.0f);
        } else {
            gArenaWork_0456 = 0;
        }

        if (((ctrl_flags & BH_OPS_CTRL_FLAG_LANDING) == BH_OPS_CTRL_FLAG_LANDING) && (gArenaWork_0469 == 0)) {
            Core_Routine_005(BH_OPS_RUMBLE_STRENGTH_LAND, BH_OPS_RUMBLE_HOLD_LAND, BH_OPS_RUMBLE_DECAY_LAND);
            if (((actor->flags_20 & BH_OPS_ACTOR_FLAG_ON_GROUND) == 0U) &&
                ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) != BH_OPS_CTRL_FLAG_SWIMMING)) {
                AlienHarvesters_008(&gArenaWork_0463, AlienHarvesters_026(actor_words, gArenaWork_0468), 0, 0.0f);
            }
            gArenaWork_0467 &= ~BH_OPS_CTRL_FLAG_LANDING;
            gArenaWork_0469 = 5;
            GameLoop_010(1U, 2U);
        }

        if (gArenaWork_0479 != 0) {
            gArenaWork_0479 -= 1;
        }
        if (gArenaWork_0469 != 0) {
            if (stick_mag == 0.0f) {
                gArenaWork_0469 = 0;
            } else {
                gArenaWork_0469 -= 1;
            }
        }

        if ((ctrl_flags & BH_OPS_CTRL_FLAG_BIT_12) == BH_OPS_CTRL_FLAG_BIT_12) {
            gArenaWork_0467 = ctrl_flags & ~BH_OPS_CTRL_FLAG_BIT_12;
        }
        if ((ctrl_flags & BH_OPS_CTRL_FLAG_BIT_14) == BH_OPS_CTRL_FLAG_BIT_14) {
            gArenaWork_0467 = ctrl_flags & ~BH_OPS_CTRL_FLAG_BIT_14;
            if (((actor->flags_20 & BH_OPS_ACTOR_FLAG_ON_GROUND) == 0U) &&
                ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_SWIMMING) != BH_OPS_CTRL_FLAG_SWIMMING) &&
                (gArenaWork_0462 >= BH_OPS_HARD_LAND_MIN_FRAMES)) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_HARD_LAND, 7, 0.0f);
            }
            gArenaWork_0462 = 0;
        }

        if ((ctrl_flags & BH_OPS_CTRL_FLAG_CROUCH_ACTION) == BH_OPS_CTRL_FLAG_CROUCH_ACTION) {
            if (anim_work->anim_id != BH_OPS_ANIM_CROUCH_USE) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_CROUCH_USE, 0, 0.0f);
            }
            if (anim_work->model_404->anim_active == 0) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                Comms_Routine_033();
                gArenaWork_0467 &= ~BH_OPS_CTRL_FLAG_CROUCH_ACTION;
            }
        } else if (gArenaWork_0457 != (s32)gBhState_0389) {
            if ((ctrl_flags & BH_OPS_CTRL_FLAG_SWIMMING) != BH_OPS_CTRL_FLAG_SWIMMING) {
                AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_WEAPON_SWITCH, 0, 0.0f);
            }
            if ((AlienHarvesters_011(&gArenaWork_0463) >= 2) &&
                ((s32)AlienHarvesters_012(&gArenaWork_0463) == BH_OPS_WEAPON_SELECT_PHASE)) {
                osSyncPrintf("Selecting weapon:%d\n", (s32)gBhState_0389);
                if ((gBhState_0389 >= BH_OPS_WEAPON_SLOT_LIMIT) || (gBhState_0389 < 0)) {
                    gBhState_0389 = 1;
                }
                if ((gBhState_0389 == 1) && (AlienHarvesters_028() == 0)) {
                    gBhState_0389 = 0;
                }
                gArenaWork_0457 = (s32)gBhState_0389;
            }
        }

        if ((anim_table[anim_work->anim_id].flags & BH_OPS_ANIM_FLAG_WEAPON_FIRE) != 0U) {
            gArenaWork_0454 = 0;
            if (AlienHarvesters_013(gArenaWork_0457, &gArenaWork_0463) != 0) {
                void *muzzle_ptr = BhOps_AddrToPtr(gArenaWork_0550);
                void *target_ptr = (gArenaWork_0548 != 0U) ? BhOps_AddrToPtr(gArenaWork_0548) : muzzle_ptr;

                gArenaWork_0592 = (s16)type_stats[actor->type_id].weapon_param;
                AlienHarvesters_003(actor_words);
                BhOps_FireWeapon(actor_words, 0, muzzle_ptr, target_ptr);
            }
            if ((anim_work->model_404->anim_active == 0) &&
                ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_GROUNDED) == BH_OPS_CTRL_FLAG_GROUNDED)) {
                if ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_AIMING) == BH_OPS_CTRL_FLAG_AIMING) {
                    anim_work->anim_id = weapon_table[gArenaWork_0457].aim_anim;
                } else {
                    AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
                }
            }
        }

        if (((gArenaWork_0467 & BH_OPS_CTRL_FLAG_AIMING) != BH_OPS_CTRL_FLAG_AIMING) &&
            (anim_work->anim_id == weapon_table[gArenaWork_0457].aim_anim)) {
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE, 0, 0.0f);
        }

        if ((anim_table[anim_work->anim_id].flags &
             (BH_OPS_ANIM_FLAG_WEAPON_FIRE | BH_OPS_ANIM_FLAG_SPECIAL_STATE)) != 0U) {
            BhOpsVec3f cam_aim_pos;

            BhOps_LoadScaledCamFocus(&cam_aim_pos);
            move_blend = DestructiblesAnd_120(actor_words, &cam_aim_pos.x);
        }

        if ((anim_work->anim_id == BH_OPS_ANIM_IDLE) ||
            (anim_work->anim_id == BH_OPS_ANIM_LOW_HEALTH_IDLE)) {
            gArenaWork_0454 += 1;
        } else if (gArenaWork_0454 >= (BH_OPS_IDLE_FIDGET_DONE + 1)) {
            gArenaWork_0454 = BH_OPS_IDLE_FIDGET_DONE;
        }

        aiming_flag = gArenaWork_0467 & BH_OPS_CTRL_FLAG_AIMING;
        if (aiming_flag == BH_OPS_CTRL_FLAG_AIMING) {
            gArenaWork_0454 = 0;
        }
        if ((gArenaWork_0454 == BH_OPS_IDLE_FIDGET_TICKS) && (gArenaWork_0457 == 0)) {
            AlienHarvesters_008(&gArenaWork_0463, BH_OPS_ANIM_IDLE_FIDGET, 0, 0.0f);
            aiming_flag = gArenaWork_0467 & BH_OPS_CTRL_FLAG_AIMING;
            gArenaWork_0454 = BH_OPS_IDLE_FIDGET_DONE;
        }
        if (aiming_flag != BH_OPS_CTRL_FLAG_AIMING) {
            BhOps_UpdateAnim(&gArenaWork_0463, idle_anim, idle_sub_anim, move_blend);
        }
    }

    BhOps_AdvanceAnim(&gArenaWork_0463, move_blend);
    BhOps_RenderAnimModel(anim_work, anim_table, move_blend, 1);

    if (((actor->flags_20 & BH_OPS_ACTOR_FLAG_FALLING) != 0U) &&
        ((gArenaWork_0467 & BH_OPS_CTRL_FLAG_OVERLAY_RENDER) != 0)) {
        Render_Routine_071(
            anim_work->model_404,
            (s32)BhOps_PtrToAddr(&gArenaWork_0463),
            BH_OPS_RENDER_BONE_FLAG,
            anim_work->anim_rate
        );
    }

    AlienHarvesters_014(actor_words, anim_work->anim_id, &gArenaWork_0463);
    if (anim_work->anim_id != BH_OPS_ANIM_WATER_IDLE) {
        gGameFlt_0043 = 0.0f;
    }
}

s32 AlienHarvesters_028(void) {
    return BhOps_CheckWeaponUnlockTable(gGameData_0248);
}

void AlienHarvesters_029(s16 *actor_words) {
    void *actor_raw = actor_words;
    const BhOpsPlayerActor *actor = actor_raw;
    void *anim_raw = &gArenaWork_0463;
    const BhOpsAnimWork *anim_work = anim_raw;
    void *weapon_tbl_raw = &gGameData_0241;
    const BhOpsWeaponEntry *weapon_table = weapon_tbl_raw;
    void *scales_src_raw = &gGameData_0258;
    const f32 *scales_src = scales_src_raw;
    void *flash_raw = &gGameData_0260;
    u16 *flash_timer = flash_raw;
    void *player_raw = BhOps_AddrToPtr(gBhState_0019);
    const BhOpsPlayerActor *player = player_raw;
    f32 scale_table[10];
    BhOpsVec3s pos;
    BhOpsVec3s rot;
    BhOpsVec3s scale;
    s32 fixed_pos[3];
    BhOpsGfxCmd *seg_cmd;
    s32 idx;
    u16 timer_val;

    for (idx = 0; idx < 10; idx++) {
        scale_table[idx] = scales_src[idx];
    }

    if (gArenaWork_0471 == 0) {
        return;
    }

    BhOps_EmitGfxCmd(BH_OPS_G_SETGEOMETRYMODE_W0, BH_OPS_G_SETGEOMETRYMODE_W1);
    BhOps_EmitGfxCmd(BH_OPS_G_CLEARGEOMETRYMODE_W0, BH_OPS_G_CLEARGEOMETRYMODE_W1);

    Render_Routine_003(NULL, NULL, &gBhConst_0186, BhOps_AddrToPtr((u32)gBhState_0024));
    BhOps_EmitGfxCmd(BH_OPS_G_MTX_MODELVIEW_LOAD, BhOps_PhysAddr(gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    pos.x = actor->pos_x;
    pos.y = actor->pos_y;
    pos.z = actor->pos_z;
    rot.x = (s16)(BH_OPS_ANGLE_QUARTER_TURN - actor->yaw);
    rot.y = 0;
    rot.z = 0;
    scale.x = gArenaWork_0471;
    scale.y = gArenaWork_0471;
    scale.z = (s16)(BH_OPS_SCALE_NUMERATOR / ((s32)gArenaWork_0471 + 1));

    Render_Routine_003(&pos.x, &rot, &scale.x, BhOps_AddrToPtr((u32)gBhState_0024));
    BhOps_EmitGfxCmd(BH_OPS_G_MTX_MODELVIEW_MUL, BhOps_PhysAddr(gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    fixed_pos[0] = 0;
    fixed_pos[1] = (s32)(anim_work->scale_y * BH_OPS_FIXED16_SCALE);
    fixed_pos[2] = 0;
    rot.x = (s16)(anim_work->rot_y * 8);
    rot.y = (s16)(anim_work->rot_z * 8);
    rot.z = (s16)(anim_work->rot_x * 8);
    {
        void *rot_raw = &rot;
        u16 *rot_u16 = rot_raw;

        Render_Routine_067(fixed_pos, rot_u16, NULL, BhOps_AddrToPtr((u32)gBhState_0024));
    }
    BhOps_EmitGfxCmd(BH_OPS_G_MTX_MODELVIEW_MUL, BhOps_PhysAddr(gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    BhOps_EmitGfxCmd(BH_OPS_G_MOVEMEM_MATRIX_W0, BhOps_PhysAddr(gBhState_0024));
    seg_cmd = BhOps_EmitGfxCmd(BH_OPS_G_MOVEMEM_SEG_W0, 0U);
    seg_cmd->w1 = BhOps_PtrToAddr(Core_Routine_056(weapon_table[gArenaWork_0457].model_seg));

    Render_Routine_068((s32)BhOps_PtrToAddr(&gArenaWork_0463), BH_OPS_RENDER_BONE_FLAG);

    scale.x = BH_OPS_SCALE_UNIT;
    scale.y = BH_OPS_SCALE_UNIT;
    scale.z = BH_OPS_SCALE_UNIT;
    if ((anim_work->anim_id == BH_OPS_ANIM_WEAPON_SWITCH) && (AlienHarvesters_011(&gArenaWork_0463) == 3)) {
        if (*flash_timer == 0U) {
            HudAnd_071(
                player->pos_x,
                (s16)(player->pos_y + 0x36),
                player->pos_z,
                0x55,
                0xFAU,
                0xA0U,
                0x50U,
                0
            );
            Core_Routine_005(0x14, 0, 5);
            WaveAnd_058(NULL, BH_OPS_SFX_WEAPON_FLASH, player->pos_x, player->pos_y, player->pos_z, 1.0f);
            *flash_timer = BH_OPS_FLASH_TIMER_MAX;
        }
        {
            s16 flash_scale = (s16)(s32)(scale_table[(s32)AlienHarvesters_012(&gArenaWork_0463)] *
                                         BH_OPS_ANIM_SCALE_SHIFT);

            scale.x = flash_scale;
            scale.y = flash_scale;
            scale.z = flash_scale;
        }
    }

    Render_Routine_003(NULL, NULL, &scale.x, BhOps_AddrToPtr((u32)gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    timer_val = *flash_timer;
    if ((s16)timer_val > 0) {
        if (gBhState_0068 == 1) {
            timer_val = (u16)(timer_val - 1U);
            *flash_timer = timer_val;
        }
    }
    if ((s16)timer_val >= BH_OPS_FLASH_TIMER_CAP) {
        *flash_timer = BH_OPS_FLASH_TIMER_MAX;
    }

    if ((gBhState_0210 & 2U) != 0U) {
        BhOps_EmitGfxCmd(BH_OPS_G_DL_WORD0, BhOps_PhysAddr((s32)BhOps_PtrToAddr(gRspSegment_0112)));
    } else {
        BhOps_EmitGfxCmd(BH_OPS_G_DL_WORD0, BhOps_PhysAddr((s32)BhOps_PtrToAddr(gRspSegment_0021)));
    }
}

s32 AlienHarvesters_030(s16 *actor_words) {
    void *actor_raw = actor_words;
    BhOpsActorSlot *actor = actor_raw;
    void *slots_raw = &gBhState_0007;
    const BhOpsActorSlot *slot_base = slots_raw;
    void *anim_raw = &gArenaWork_0474;
    BhOpsAnimWork *anim_work = anim_raw;
    void *anim_tbl_raw = &gGameData_0251;
    const BhOpsAnimInfo *anim_table = anim_tbl_raw;
    void *weapon_tbl_raw = &gGameData_0241;
    const BhOpsWeaponEntry *weapon_table = weapon_tbl_raw;
    s32 clamped_speed;
    f32 blend_speed;
    u32 anim_flags;

    clamped_speed = actor->speed_fixed >> BH_OPS_SWIM_EXIT_SPEED_SHIFT;
    if (clamped_speed < BH_OPS_NPC_MIN_SPEED) {
        clamped_speed = BH_OPS_NPC_MIN_SPEED;
    }
    if (clamped_speed > BH_OPS_NPC_MAX_SPEED) {
        clamped_speed = BH_OPS_NPC_MAX_SPEED;
    }

    AlienHarvesters_014(actor_words, anim_work->anim_id, &gArenaWork_0474);

    if (((actor->flags_20 & BH_OPS_ACTOR_FLAG_PRIMARY_FIRE) != 0U) && (gArenaWork_0479 == 0)) {
        if (((actor->flags_20 & BH_OPS_ACTOR_FLAG_ALT_FIRE) == 0U) && (gArenaWork_0477 == 0)) {
            osSyncPrintf("play shot anim\n");
            AlienHarvesters_008(
                &gArenaWork_0474,
                (gArenaWork_0478 >> 14) + BH_OPS_ANIM_NPC_SHOT_BASE,
                0,
                0.0f
            );
        }
        gArenaWork_0479 = BH_OPS_NPC_SHOT_COOLDOWN;
    }
    if (gArenaWork_0479 != 0) {
        gArenaWork_0479 -= 1;
    }

    if (((actor->state_22 & BH_OPS_ACTOR_STATE_FALLING) != 0) &&
        ((anim_table[anim_work->anim_id].flags & (BH_OPS_ANIM_FLAG_WEAPON_FIRE | BH_OPS_ANIM_FLAG_SPECIAL_STATE)) == 0U)) {
        actor->speed_fixed = 0;
        AlienHarvesters_008(&gArenaWork_0474, weapon_table[gArenaWork_0006].alt_fire_anim, 0, 0.0f);
    }

    if ((anim_table[anim_work->anim_id].flags & BH_OPS_ANIM_FLAG_WEAPON_FIRE) != 0U) {
        if (AlienHarvesters_013(gArenaWork_0006, &gArenaWork_0474) != 0) {
            u8 slot_idx = (u8)((s32)(actor - slot_base) & 0xFF);

            CameraAnd_045(slot_idx, 0, 0x18U);
        }
        if ((anim_work->model_404->anim_active == 0) && ((actor->state_22 & BH_OPS_ACTOR_STATE_FALLING) == 0)) {
            AlienHarvesters_008(&gArenaWork_0474, BH_OPS_ANIM_IDLE, 0, 0.0f);
        }
    }

    if (((actor->action_24 == 3U) || (actor->action_24 == 5U)) &&
        (anim_work->anim_id != BH_OPS_ANIM_NPC_SPECIAL_5F)) {
        AlienHarvesters_008(&gArenaWork_0474, BH_OPS_ANIM_NPC_SPECIAL_5F, 0, 0.0f);
    }
    if ((actor->action_24 == 6U) && (anim_work->anim_id != BH_OPS_ANIM_LOW_HEALTH_IDLE)) {
        AlienHarvesters_008(&gArenaWork_0474, BH_OPS_ANIM_LOW_HEALTH_IDLE, 0, 0.0f);
    }
    if ((actor->action_24 == 7U) && (anim_work->anim_id != BH_OPS_ANIM_NPC_SPECIAL_58)) {
        AlienHarvesters_008(&gArenaWork_0474, BH_OPS_ANIM_NPC_SPECIAL_58, 0, 0.0f);
    }

    blend_speed = (f32)((f64)(clamped_speed - BH_OPS_NPC_MIN_SPEED) / BH_OPS_NPC_SPEED_DIV);
    BhOps_UpdateAnim(&gArenaWork_0474, BH_OPS_ANIM_IDLE, 0, blend_speed);
    BhOps_AdvanceAnim(&gArenaWork_0474, blend_speed);
    BhOps_RenderAnimModel(anim_work, anim_table, blend_speed, 0);

    anim_flags = anim_table[anim_work->anim_id].flags;
    if ((anim_flags & (BH_OPS_ANIM_FLAG_WEAPON_FIRE | BH_OPS_ANIM_FLAG_SPECIAL_STATE)) != 0U) {
        return 1;
    }
    if ((anim_flags & (BH_OPS_ANIM_FLAG_ALLOW_TURN | BH_OPS_ANIM_FLAG_IDLE_BLEND)) != 0U) {
        return 2;
    }
    return 0;
}

void AlienHarvesters_031(s16 actor_idx) {
    void *slots_raw = &gBhState_0007;
    const BhOpsActorSlot *slots = slots_raw;
    const BhOpsActorSlot *actor = &slots[actor_idx];
    void *models_raw = &gArenaWork_0010;
    const BhOpsModelSlot *models = models_raw;
    void *anim_raw = &gArenaWork_0474;
    const BhOpsAnimWork *anim_work = anim_raw;
    u32 dl_addr = models[actor->type_id].dl_addr;
    BhOpsVec3s pos;
    BhOpsVec3s rot;

    Render_Routine_003(NULL, NULL, &gBhConst_0186, BhOps_AddrToPtr((u32)gBhState_0024));
    BhOps_EmitGfxCmd(BH_OPS_G_MTX_MODELVIEW_LOAD, BhOps_PhysAddr(gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    pos.x = actor->pos_x;
    pos.y = actor->pos_y;
    pos.z = actor->pos_z;
    rot.x = (s16)(BH_OPS_ANGLE_QUARTER_TURN - actor->prev_yaw);
    rot.y = 0;
    rot.z = 0;

    Render_Routine_003(&pos.x, &rot, &gBhConst_0186, BhOps_AddrToPtr((u32)gBhState_0024));
    BhOps_EmitGfxCmd(BH_OPS_G_MTX_MODELVIEW_MUL, BhOps_PhysAddr(gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    pos.x = 0;
    pos.y = (s16)(s32)anim_work->scale_y;
    pos.z = 0;
    rot.x = (s16)(anim_work->rot_y * 8);
    rot.y = (s16)(anim_work->rot_z * 8);
    rot.z = (s16)(anim_work->rot_x * 8);

    Render_Routine_003(&pos.x, &rot, NULL, BhOps_AddrToPtr((u32)gBhState_0024));
    BhOps_EmitGfxCmd(BH_OPS_G_MTX_MODELVIEW_MUL, BhOps_PhysAddr(gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    BhOps_EmitGfxCmd(BH_OPS_G_MOVEMEM_MATRIX_W0, BhOps_PhysAddr(gBhState_0024));
    gBhState_0024 += BH_OPS_MTX_BYTE_SIZE;

    Render_Routine_068((s32)BhOps_PtrToAddr(&gArenaWork_0474), BH_OPS_RENDER_BONE_FLAG);
    BhOps_EmitGfxCmd(BH_OPS_G_DL_WORD0, dl_addr);
}

void AlienHarvesters_032(u8 mode) {
    void *slots_raw = &gBhState_0007;
    BhOpsActorSlot *slots = slots_raw;
    BhOpsActorSlot *spawn_slot = &slots[WorldGrid_016(BH_OPS_NPC_SPAWN_TYPE)];
    void *player_raw = BhOps_AddrToPtr(gBhState_0019);
    const BhOpsPlayerActor *player = player_raw;

    spawn_slot->pos_x = player->pos_x;
    spawn_slot->pos_z = (s16)(player->pos_z + BH_OPS_NPC_SPAWN_Z_OFFSET);
    if (mode == 0U) {
        void *models_raw = &gArenaWork_0010;
        BhOpsModelSlot *models = models_raw;

        models[mode].dl_addr = BhOps_PtrToAddr(gRspSegment_0111);
        spawn_slot->action_24 = (u8)BH_OPS_RENDER_BONE_FLAG;
    }
}

s32 AlienHarvesters_033(void *dst_raw) {
    void *src_raw = &gArenaWork_0483;
    const BhOpsCutsceneTrack *src = src_raw;
    BhOpsCutsceneTrack *dst = dst_raw;
    s32 idx;
    s32 word_idx;

    for (idx = 0; idx < BH_OPS_CUTSCENE_TRACK_COUNT; idx++) {
        for (word_idx = 0; word_idx < 6; word_idx++) {
            dst[idx].words[word_idx] = src[idx].words[word_idx];
        }
    }

    return BH_OPS_CUTSCENE_TRACK_COUNT;
}

void AlienHarvesters_034(s32 scene_id) {
    void *fn_raw = BhGraphics_SubmitCommand;
    BhOpsSubmitDmaFn submit_dma = fn_raw;
    u32 idx = (u32)scene_id & 0xFFU;
    u32 seg_offset = BhOps_PtrToAddr(gRspSegment_0076) & BH_OPS_SEG_OFFSET_MASK;
    u32 table_offset = (idx * BH_OPS_CUTSCENE_ENTRY_SIZE) & BH_OPS_OFFSET_LOW16_MASK;
    u32 rom_addr = BhOps_PtrToAddr(gRomAsset_0015) + seg_offset + table_offset;

    submit_dma(&gArenaWork_0483, rom_addr, BH_OPS_CUTSCENE_ENTRY_SIZE);
}

void AlienHarvesters_035(void) {
    /* bh_prototypes.h declares AlienHarvesters_035(void); default-start helper preserves full setup. */
    BhOps_StartCutscene(NULL, 0, 0);
}

void AlienHarvesters_036(void) {
    switch (gBhState_0004) {
    case BH_OPS_ERA_JAVA:
        break;
    case BH_OPS_ERA_GREECE:
        if (VehiclePhysics_174(0x46, -0x25) == -1) {
            osSyncPrintf("**** ERROR: Cutscenes: RaiseAtlantis: Building not present ****\n");
        }
        if (VehiclePhysics_174(0x4A, -7) == -1) {
            osSyncPrintf("**** ERROR: Cutscenes: BridgeBlowerUpper: Building not present ****\n");
        }
        if (VehiclePhysics_174(-0x13, -0x1F) == -1) {
            osSyncPrintf("**** ERROR: Cutscenes: AlphaTransmute: Building not present ****\n");
        }
        break;
    default:
        break;
    }

    gArenaWork_0495 = -1;
    gArenaWork_0497 = 0U;
    gArenaWork_0007 = 0;
    gArenaWork_0049 = 0;
    gBhState_0307 = 0;
    gBhState_0199 = BH_OPS_CUTSCENE_CLEAR_STATE;
    gArenaWork_0500 = 0;
    gArenaWork_0027 = 0;
}
