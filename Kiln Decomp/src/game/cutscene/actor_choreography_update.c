/* Cutscene and player skeletal choreography, animation blending, search-table lookup, and shadow/limb display-list submission. */
#include "game_api.h"
#include "cutscene/actor_choreography_update.h"

STATIC_ASSERT(sizeof(BhCsGfxCmd) == 8, "BhCsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCsVtx) == 0x10, "BhCsVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCsVec3s) == 6, "BhCsVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhCsAnimClip) == 0xE58, "BhCsAnimClip must be 0xE58 bytes");
STATIC_ASSERT(offsetof(BhCsAnimClip, asset_id) == 0xE50, "BhCsAnimClip.asset_id must be at 0xE50");
STATIC_ASSERT(sizeof(BhCsAnimPart) == 0x40, "BhCsAnimPart must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhCsSkeletalState) == 0x428, "BhCsSkeletalState must be 0x428 bytes");
STATIC_ASSERT(offsetof(BhCsSkeletalState, clip_a_addr) == 0x404, "BhCsSkeletalState.clip_a_addr must be at 0x404");
STATIC_ASSERT(offsetof(BhCsSkeletalState, anim_id) == 0x40C, "BhCsSkeletalState.anim_id must be at 0x40C");
STATIC_ASSERT(offsetof(BhCsSkeletalState, actor_kind) == 0x426, "BhCsSkeletalState.actor_kind must be at 0x426");
STATIC_ASSERT(offsetof(BhCsActor, yaw) == 0x0E, "BhCsActor.yaw must be at 0x0E");
STATIC_ASSERT(offsetof(BhCsActor, pos_x) == 0x4C, "BhCsActor.pos_x must be at 0x4C");
STATIC_ASSERT(sizeof(BhCsVehicleInfo) == 0x70, "BhCsVehicleInfo must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhCsAnimDef) == 0x34, "BhCsAnimDef must be 0x34 bytes");
STATIC_ASSERT(offsetof(BhCsAnimDef, name) == 0x20, "BhCsAnimDef.name must be at 0x20");
STATIC_ASSERT(sizeof(BhCsModelVariant) == 0x10, "BhCsModelVariant must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCsModelRow) == 0xD0, "BhCsModelRow must be 0xD0 bytes");
STATIC_ASSERT(offsetof(BhCsTrackHeader, yaws) == 0x14, "BhCsTrackHeader.yaws must be at 0x14");
STATIC_ASSERT(offsetof(BhCsTrackHeader, anim_ids) == 0x20, "BhCsTrackHeader.anim_ids must be at 0x20");
STATIC_ASSERT(offsetof(BhCsCamData, step_frames) == 0x3C, "BhCsCamData.step_frames must be at 0x3C");
STATIC_ASSERT(offsetof(BhCsCamData, shots) == 0x48, "BhCsCamData.shots must be at 0x48");
STATIC_ASSERT(offsetof(BhCsCamData, fade_frames) == 0x54, "BhCsCamData.fade_frames must be at 0x54");
STATIC_ASSERT(sizeof(BhCsCutsceneEntry) == 0x1C, "BhCsCutsceneEntry must be 0x1C bytes");

static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 Cs_ExtractAddress(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

static s32 Cs_EncodeAddress(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (s32)conv.addr;
}

static u32 Cs_AddrToPhys(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)(conv.addr & BH_CS_K0_PHYS_MASK);
}

static u8 *Cs_AsBytePtr(void *ptr) {
    return ptr;
}

static s32 Cs_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCsBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

static u32 Cs_AllocClipAddr(void) {
    void *fn_raw = Render_Routine_064;
    BhCsAllocClipFn alloc_fn = fn_raw;

    return Cs_ExtractAddress(alloc_fn());
}

static u32 Cs_ResolveSegAddr(u32 seg_addr) {
    void *fn_raw = Audio_Routine_001;
    BhCsResolveSegAddrFn resolve_fn = fn_raw;

    return resolve_fn(seg_addr);
}

static void Cs_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    BhCsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhCsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

static s32 *Cs_AllocMtxPtr(void) {
    void *mtx_raw = Cs_AddrToPtr((u32)gBhState_0024);

    gBhState_0024 += BH_CS_MTX_BYTES;
    return mtx_raw;
}

static u8 *Cs_SelectSearchTable(void) {
    switch (gBhState_0004) {
    case BH_CS_ERA_JAVA:
        osSyncPrintf("Java Search Table Parse\n");
        switch (gCsData_0183) {
        case BH_CS_SEARCH_STYLE_0:
            return Cs_AsBytePtr(&gCsData_0036);
        case BH_CS_SEARCH_STYLE_1:
            return Cs_AsBytePtr(&gCsData_0037);
        case BH_CS_SEARCH_STYLE_2:
            return Cs_AsBytePtr(&gCsData_0038);
        case BH_CS_SEARCH_STYLE_3:
            return Cs_AsBytePtr(&gCsData_0039);
        default:
            return Cs_AsBytePtr(&gCsData_0035);
        }

    case BH_CS_ERA_USA:
        osSyncPrintf("Usa Search Table Parse\n");
        switch (gCsData_0183) {
        case BH_CS_SEARCH_STYLE_0:
            return Cs_AsBytePtr(&gCsData_0040);
        case BH_CS_SEARCH_STYLE_1:
            return Cs_AsBytePtr(&gCsData_0041);
        case BH_CS_SEARCH_STYLE_2:
            return Cs_AsBytePtr(&gCsData_0042);
        case BH_CS_SEARCH_STYLE_3:
            return Cs_AsBytePtr(&gCsData_0043);
        case BH_CS_SEARCH_STYLE_4:
            return Cs_AsBytePtr(&gCsData_0044);
        default:
            return Cs_AsBytePtr(&gCsData_0035);
        }

    case BH_CS_ERA_USSR:
        osSyncPrintf("Ussr Search Table Parse\n");
        switch (gCsData_0183) {
        case BH_CS_SEARCH_STYLE_0:
            return Cs_AsBytePtr(&gCsData_0045);
        case BH_CS_SEARCH_STYLE_1:
            return Cs_AsBytePtr(&gCsData_0046);
        case BH_CS_SEARCH_STYLE_2:
            return Cs_AsBytePtr(&gCsData_0047);
        case BH_CS_SEARCH_STYLE_3:
            return Cs_AsBytePtr(&gCsData_0048);
        case BH_CS_SEARCH_STYLE_4:
            return Cs_AsBytePtr(&gCsData_0049);
        default:
            return Cs_AsBytePtr(&gCsData_0035);
        }

    case BH_CS_ERA_COMET:
        return Cs_AsBytePtr(&gCsData_0050);

    default:
        osSyncPrintf("Greec Search Table Parse\n");
        switch (gCsData_0183) {
        case BH_CS_SEARCH_STYLE_0:
            return Cs_AsBytePtr(&gCsData_0030);
        case BH_CS_SEARCH_STYLE_1:
            return Cs_AsBytePtr(&gCsData_0031);
        case BH_CS_SEARCH_STYLE_2:
            return Cs_AsBytePtr(&gCsData_0032);
        case BH_CS_SEARCH_STYLE_3:
            return Cs_AsBytePtr(&gCsData_0033);
        case BH_CS_SEARCH_STYLE_4:
            return Cs_AsBytePtr(&gCsData_0034);
        default:
            return Cs_AsBytePtr(&gCsData_0035);
        }
    }
}

void Cs_Task_105(void *actor_ptr) {
    void *actor_raw = actor_ptr;
    BhCsActor *actor = actor_raw;
    void *skel_raw = &gCsData_0196;
    BhCsSkeletalState *player_skel = skel_raw;
    void *anim_table_raw = &gCsData_0025;
    const BhCsAnimDef *anim_table = anim_table_raw;
    s32 target_yaw = gCsData_0184;

    if ((target_yaw & BH_CS_U16_MASK) != (actor->yaw & BH_CS_U16_MASK)) {
        if ((player_skel->anim_id != BH_CS_ANIM_IDLE) &&
            (player_skel->anim_id != BH_CS_ANIM_TURN_B) &&
            (player_skel->anim_id != BH_CS_ANIM_TURN_A)) {
            Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 0, 0.0f, BH_CS_PART_COUNT);
        }
        Cs_Task_101(actor_ptr, (s16)target_yaw, 0);
        gCsData_0189 |= BH_CS_FLAG_SEARCH_TURNING;
        return;
    }

    if ((gCsData_0189 & BH_CS_FLAG_SEARCH_TURNING) == BH_CS_FLAG_SEARCH_TURNING) {
        u8 *search_table;
        s32 anim_id;

        gCsData_0189 &= ~BH_CS_FLAG_SEARCH_TURNING;
        search_table = Cs_SelectSearchTable();
        anim_id = Cs_Task_104(search_table, gCsData_0182);
        osSyncPrintf("For obj=%d style = %d,  search anim is %s\n",
                     gCsData_0182, gCsData_0183, anim_table[anim_id].name);
        Cs_Task_106(&gCsData_0196, anim_id, 0, 0.0f, BH_CS_PART_COUNT);
        gCsData_0189 |= BH_CS_FLAG_SEARCH_ACTIVE;
        return;
    }

    if ((gCsData_0189 & BH_CS_FLAG_SEARCH_ACTIVE) == BH_CS_FLAG_SEARCH_ACTIVE) {
        void *clip_raw = Cs_AddrToPtr(player_skel->clip_a_addr);
        const BhCsAnimClip *clip_a = clip_raw;

        if (player_skel->parts[0].frame_index >= ((s32)clip_a->tracks[0].frame_count / 2)) {
            osSyncPrintf("Call Doug - inSearchObject() NOW!\n");
            Cs_Task_082(gCsData_0179);
            gCsData_0189 &= ~BH_CS_FLAG_SEARCH_ACTIVE;
        }
    }

    if ((player_skel->anim_id == BH_CS_ANIM_INTERACT) && ((gCsData_0116 & BH_CS_STATE_SEARCH_REQ) != 0)) {
        Cs_Task_075();
    }
}

void Cs_Task_106(f32 *skel_ptr, s32 anim_id, s32 force_advance, f32 blend, s32 part_count) {
    void *skel_raw = skel_ptr;
    BhCsSkeletalState *skel = skel_raw;
    void *anim_table_raw = &gCsData_0025;
    const BhCsAnimDef *anim_table = anim_table_raw;
    const BhCsAnimDef *anim;
    s32 prev_anim = skel->anim_id;
    s32 advance_first = 0;
    s32 skel_addr;

    if ((prev_anim == BH_CS_ANIM_SPECIAL_LIMIT) || (prev_anim == BH_CS_ANIM_ACTION_B)) {
        advance_first = 1;
    }
    if (force_advance != 0) {
        advance_first = 1;
    }

    skel->anim_id = anim_id;
    anim = &anim_table[anim_id];
    skel_addr = Cs_EncodeAddress(skel_ptr);

    if ((anim->flags & BH_CS_ANIM_FLAG_BLENDED) != 0U) {
        (void)Render_Routine_076(Cs_AddrToPtr(skel->clip_a_addr), Cs_AddrToPtr(skel->clip_b_addr),
                                 skel_addr, part_count, anim->rom_offset,
                                 anim_table[anim->blend_anim_id].rom_offset, blend, advance_first);
    } else {
        (void)Render_Routine_070(Cs_AddrToPtr(skel->clip_a_addr), skel_addr, part_count,
                                 anim->rom_offset, advance_first);
    }

    skel->slot_414 = 0.0f;
    skel->slot_418 = 0.0f;
    skel->parts[0].pos_x = 0.0f;
    skel->parts[0].pos_z = 0.0f;
}

void Cs_Task_107(f32 *skel_ptr, s32 anim_id, s32 blend_anim_id, f32 blend) {
    void *skel_raw = skel_ptr;
    BhCsSkeletalState *skel = skel_raw;
    void *anim_table_raw = &gCsData_0025;
    const BhCsAnimDef *anim_table = anim_table_raw;
    s32 cur_anim = skel->anim_id;

    if ((anim_table[cur_anim].flags & BH_CS_ANIM_FLAG_LOCKED) != 0U) {
        return;
    }

    if (blend > 0.0f) {
        if (blend_anim_id != cur_anim) {
            Cs_Task_106(skel_ptr, blend_anim_id, 0, blend, BH_CS_PART_COUNT);
        }
    } else if (cur_anim < BH_CS_ANIM_SPECIAL_LIMIT) {
        void *veh_ref_raw = &gBhState_0011;
        const BhCsPlayerVehicleRef *veh_ref = veh_ref_raw;
        void *veh_info_raw = &gArenaWork_0101;
        const BhCsVehicleInfo *veh_info = veh_info_raw;
        s32 next_anim = anim_id;

        if ((next_anim == BH_CS_ANIM_IDLE) &&
            (((s32)veh_info[veh_ref->vehicle_type].limit_00 >> 2) >= (s32)veh_ref->fuel_or_timer)) {
            next_anim = BH_CS_ANIM_SWIM;
        }
        Cs_Task_106(skel_ptr, next_anim, 0, 0.0f, BH_CS_PART_COUNT);
    }
}

void Cs_Task_108(void *actor_ptr, f32 *skel_ptr, f32 blend) {
    void *actor_raw = actor_ptr;
    BhCsActor *actor = actor_raw;
    void *skel_raw = skel_ptr;
    BhCsSkeletalState *skel = skel_raw;
    void *anim_table_raw = &gCsData_0025;
    const BhCsAnimDef *anim_table = anim_table_raw;
    void *clip_raw = Cs_AddrToPtr(skel->clip_a_addr);
    const BhCsAnimClip *clip_a = clip_raw;
    const BhCsAnimDef *anim;
    s32 cur_anim;
    u32 flags;

    if (clip_a->asset_id != 0) {
        return;
    }

    cur_anim = skel->anim_id;
    anim = &anim_table[cur_anim];
    actor->yaw = (s16)(actor->yaw + (s32)(((f64)((f32)anim->turn_deg * BH_CS_ANGLE_FULL_SCALE_F) /
                                            BH_CS_ANGLE_HALF_CIRCLE_DEG)));
    skel->parts[0].rot_y = 0;

    cur_anim = skel->anim_id;
    anim = &anim_table[cur_anim];
    flags = anim->flags;
    if ((flags & BH_CS_ANIM_FLAG_LOOP) != 0U) {
        Cs_Task_106(skel_ptr, cur_anim, anim->next_anim_id, blend, BH_CS_PART_COUNT);
        anim = &anim_table[skel->anim_id];
        flags = anim->flags;
    }
    if ((flags & BH_CS_ANIM_FLAG_CHAIN) != 0U) {
        Cs_Task_106(skel_ptr, anim->next_anim_id, 0, blend, BH_CS_PART_COUNT);
    }
}

static void Cs_StepScriptedCutscene(BhCsActor *actor, BhCsSkeletalState *player_skel,
                                    BhCsActor *cs_actor, const BhCsCutsceneEntry *cs_table) {
    s32 fade_in_ready = 1;
    s32 cs_idx;
    const BhCsCutsceneEntry *entry;
    const BhCsTrackHeader *track;
    const BhCsCamData *cam;
    s32 track_idx;
    s32 next_anim;
    s32 yaw_deg;
    s32 cam_step;
    s32 frame;
    s32 fade_out_done = 0;

    void *clip_raw;
    const BhCsAnimClip *clip_a;
    void *track_raw;
    void *cam_raw;
    void *steps_raw;
    const f32 *fx_scale_steps;

    gCsData_0185 = Cs_Task_063();
    gCsData_0062 = (u32)gCsData_0185;
    if ((gCsData_0051 & BH_CS_STATE_SCRIPTED_CS) == 0U) {
        gCsData_0060 = 1;
        Render_Routine_035(0, 0, 0, BH_CS_FADE_DURATION);
        gCsData_0059 = 1;
        Cs_Task_102();
    }

    if (gCsData_0060 != 0U) {
        fade_in_ready = Render_Routine_036();
    }
    if (fade_in_ready == 0) {
        return;
    }

    gCsData_0060 = 0;
    cs_idx = gCsData_0185;
    if (gCsData_0059 != 0U) {
        s32 step;

        gCsData_0059 = 0;
        gCsData_0057 = 0;
        gCsData_0054 = 0;
        gCsData_0052 = 0;
        gCsData_0053 = 0;
        Cs_Task_134((s32)cs_table[cs_idx].cam_frames_addr);
        Cs_Task_135();
        Cs_Task_138(gCsData_0055);

        track_raw = Cs_AddrToPtr(cs_table[gCsData_0185].track_hdr_addr);
        track = track_raw;
        step = (s32)gCsData_0053;
        actor->yaw = (s16)(s32)(((f64)((f32)track->yaws[step] * BH_CS_ANGLE_FULL_SCALE_F) /
                                 BH_CS_ANGLE_HALF_CIRCLE_DEG));
        cs_actor->pos_x = (f32)track->positions[step].x;
        cs_actor->pos_y = (f32)track->positions[step].y;
        cs_actor->pos_z = (f32)track->positions[step].z;
        gCsFlt_0015 = track->initial_fx_scale;
        gCsData_0056 = 0;
        gCsData_0054 += 1;
        Cs_Task_106(&gCsData_0196, track->anim_ids[step], 0, 0.0f, BH_CS_PART_COUNT);
        cs_idx = gCsData_0185;
    }

    clip_raw = Cs_AddrToPtr(player_skel->clip_a_addr);
    clip_a = clip_raw;
    if (clip_a->asset_id == 0) {
        gCsData_0053 += 1U;
    }

    entry = &cs_table[cs_idx];
    track_raw = Cs_AddrToPtr(entry->track_hdr_addr);
    track = track_raw;
    track_idx = (s32)gCsData_0053;
    next_anim = track->anim_ids[track_idx];
    if (player_skel->anim_id != next_anim) {
        Cs_Task_106(&gCsData_0196, next_anim, 0, 0.0f, BH_CS_PART_COUNT);
        entry = &cs_table[gCsData_0185];
        track_raw = Cs_AddrToPtr(entry->track_hdr_addr);
        track = track_raw;
        track_idx = (s32)gCsData_0053;
    }

    yaw_deg = track->yaws[track_idx];
    if (yaw_deg != BH_CS_YAW_KEEP) {
        actor->yaw = (s16)(s32)(((f64)((f32)yaw_deg * BH_CS_ANGLE_FULL_SCALE_F) /
                                 BH_CS_ANGLE_HALF_CIRCLE_DEG));
        entry = &cs_table[gCsData_0185];
    }

    cam_step = (s32)gCsData_0054;
    cam_raw = Cs_AddrToPtr(entry->cam_frames_addr);
    cam = cam_raw;
    if ((s32)gCsData_0052 >= cam->step_frames[cam_step]) {
        if (cam_step < BH_CS_MAX_CAM_STEPS) {
            Cs_Task_139((s16)(cam_step - 1), (s16)cam_step, cam->shots[cam_step].param_02);
            gCsData_0054 += 1;
            cam_raw = Cs_AddrToPtr(cs_table[gCsData_0185].cam_frames_addr);
            cam = cam_raw;
        }
    }

    if ((s32)gCsData_0052 == cam->fade_frames[gCsData_0057]) {
        gCsData_0061 = 1;
        Render_Routine_035(0, 0, 0, BH_CS_FADE_DURATION);
        gCsData_0057 += 1U;
    }

    frame = (s32)gCsData_0052;
    if (gCsData_0061 != 0U) {
        fade_out_done = Render_Routine_036();
    }

    cs_idx = gCsData_0185;
    entry = &cs_table[cs_idx];
    track_raw = Cs_AddrToPtr(entry->track_hdr_addr);
    track = track_raw;
    if (fade_out_done != 0) {
        gCsData_0061 = 0;
    }

    if ((frame >= (s32)track->fx_start_frame) && ((s32)track->fx_end_frame >= frame)) {
        if (track->screen_fx_id != 0) {
            gCsData_0191 = track->screen_fx_id;
            if (frame >= (s32)track->fx_step_start_frame) {
                f32 scale_step;

                steps_raw = Cs_AddrToPtr(track->fx_scale_steps_addr);
                fx_scale_steps = steps_raw;
                scale_step = fx_scale_steps[gCsData_0056];
                if (scale_step != BH_CS_FX_SCALE_END) {
                    gCsFlt_0015 = scale_step;
                    gCsData_0056 += 1U;
                }
            }
        }
    } else {
        gCsData_0191 = 0;
    }

    if (frame == entry->event_frame) {
        Cs_Task_082(gCsData_0179);
        if (gCsData_0185 == BH_CS_COMPANION_SCENE_ID) {
            Cs_Task_106(&gCsData_0195, BH_CS_ANIM_COMPANION_73, 0, 0.0f, BH_CS_PART_COUNT);
        }
    }

    entry = &cs_table[gCsData_0185];
    if (frame == entry->audio_frame) {
        Audio_Routine_059(entry->audio_sfx_id);
        entry = &cs_table[gCsData_0185];
    }

    frame += 1;
    gCsData_0052 = (u32)frame;
    if (frame == entry->total_frames) {
        if ((gCsData_0185 == BH_CS_HOLD_SCENE_6) || (gCsData_0185 == BH_CS_COMPANION_SCENE_ID)) {
            gCsData_0116 |= BH_CS_STATE_HOLD_END;
        } else {
            gCsData_0116 &= ~(s32)BH_CS_STATE_SCRIPTED_CS;
            Cs_Task_136();
            gCsData_0191 = 0;
            if (player_skel->anim_id != BH_CS_ANIM_IDLE) {
                Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 0, 0.0f, BH_CS_PART_COUNT);
            }
        }
    }
}

void Cs_Task_109(void *actor_ptr, u16 *input_flags) {
    void *actor_raw = actor_ptr;
    BhCsActor *actor = actor_raw;
    void *skel_raw = &gCsData_0196;
    BhCsSkeletalState *player_skel = skel_raw;
    void *anim_table_raw = &gCsData_0025;
    const BhCsAnimDef *anim_table = anim_table_raw;
    void *cs_table_raw = &gCsData_0027;
    const BhCsCutsceneEntry *cs_table = cs_table_raw;
    void *cs_actor_raw = &gCsData_0193;
    BhCsActor *cs_actor = cs_actor_raw;
    void *player_raw = Cs_AddrToPtr(gBhState_0019);
    const BhCsPlayerWork *player = player_raw;
    f32 blend = 1.0f;

    if ((gCsData_0116 & BH_CS_STATE_DEAD_OR_DOWN) != 0) {
        if (((gCsData_0189 & BH_CS_FLAG_DEATH_ANIM_DONE) != BH_CS_FLAG_DEATH_ANIM_DONE) &&
            (player->health <= 0)) {
            void *death_anims_raw = &gCsData_0029;
            const s32 *death_anims = death_anims_raw;

            Cs_Task_106(&gCsData_0196, death_anims[gCsData_0190], 0, 0.0f, BH_CS_PART_COUNT);
            gCsData_0189 |= BH_CS_FLAG_DEATH_ANIM_DONE;
        }
        if ((gCsData_0189 & BH_CS_FLAG_DEATH_ANIM_DONE) == BH_CS_FLAG_DEATH_ANIM_DONE) {
            Render_Routine_071(Cs_AddrToPtr(player_skel->clip_a_addr), Cs_EncodeAddress(&gCsData_0196),
                               BH_CS_PART_COUNT, player_skel->anim_dt);
            return;
        }
    } else if ((gCsData_0116 & BH_CS_STATE_SCRIPTED_CS) != 0) {
        Cs_StepScriptedCutscene(actor, player_skel, cs_actor, cs_table);
    } else if ((gCsData_0116 & BH_CS_STATE_SEARCH_REQ) != 0) {
        if (Cs_Task_237() != 0) {
            Cs_Task_105(actor_ptr);
        }
    } else if ((gCsData_0116 & BH_CS_STATE_ACTION_ANIM) != 0) {
        s32 action_anim = ((*input_flags & BH_CS_INPUT_ALT_ACTION) != 0U)
                          ? BH_CS_ANIM_ACTION_B
                          : BH_CS_ANIM_ACTION_A;

        Cs_Task_102();
        if (gCsData_0058 == 0U) {
            gCsData_0058 = 1;
            Cs_Task_106(&gCsData_0196, action_anim, 0, 0.0f, BH_CS_PART_COUNT);
        } else {
            void *clip_raw = Cs_AddrToPtr(player_skel->clip_a_addr);
            const BhCsAnimClip *clip_a = clip_raw;

            if (clip_a->asset_id == 0) {
                gCsData_0189 |= BH_CS_FLAG_ACTION_FINISHED;
                if (player_skel->anim_id != BH_CS_ANIM_IDLE) {
                    Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 0, 0.0f, BH_CS_PART_COUNT);
                }
            }
        }
    } else if (((gCsData_0116 & BH_CS_STATE_DOOR_ENTER) != 0) ||
               ((gCsData_0116 & BH_CS_STATE_DOOR_TURN) != 0)) {
        f32 dx;
        s32 door_z;
        s32 target_yaw;

        Cs_Task_102();
        door_z = (s32)cs_actor->pos_z;
        dx = (f32)(s32)((cs_actor->pos_x - BH_CS_WORLD_ORIGIN_OFFSET) - (f32)Cs_Task_002());
        target_yaw = (Core_Routine_035(dx, (f32)door_z) + BH_CS_ANGLE_180_DEG) & BH_CS_U16_MASK;

        if ((target_yaw & BH_CS_U16_MASK) != (actor->yaw & BH_CS_U16_MASK)) {
            if ((player_skel->anim_id != BH_CS_ANIM_IDLE) &&
                (player_skel->anim_id != BH_CS_ANIM_TURN_B) &&
                (player_skel->anim_id != BH_CS_ANIM_TURN_A)) {
                Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 0, 0.0f, BH_CS_PART_COUNT);
            }
            Cs_Task_101(actor_ptr, (s16)target_yaw, 0);
            osSyncPrintf("Turn to door\n");
        } else {
            if (player_skel->anim_id != BH_CS_ANIM_INTERACT) {
                Cs_Task_106(&gCsData_0196, BH_CS_ANIM_INTERACT, 0, 0.0f, BH_CS_PART_COUNT);
            }
            gCsData_0116 = BH_CS_STATE_DOOR_TURN;
        }
    } else if ((gCsData_0116 & BH_CS_STATE_COMM_GESTURE) != 0) {
        void *clip_raw;
        const BhCsAnimClip *clip_a;

        if (player_skel->anim_id != BH_CS_ANIM_COMM) {
            Cs_Task_106(&gCsData_0196, BH_CS_ANIM_COMM, 0, 0.0f, BH_CS_PART_COUNT);
        }
        clip_raw = Cs_AddrToPtr(player_skel->clip_a_addr);
        clip_a = clip_raw;
        if (clip_a->asset_id == 0) {
            Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 0, 0.0f, BH_CS_PART_COUNT);
            Comms_Routine_033();
            gCsData_0116 |= BH_CS_STATE_COMM_DONE;
            gCsData_0116 &= ~(s32)BH_CS_STATE_COMM_GESTURE;
        }
    } else if (((u32)gCsData_0116 & ~BH_CS_STATE_MOVE_IGNORE_MASK) == BH_CS_STATE_ACTIVE_IDLE) {
        u16 flags;
        s32 move_anim = BH_CS_ANIM_MOVE_F;

        gCsData_0058 = 0;
        Cs_Task_102();
        flags = *input_flags;
        if ((flags & BH_CS_INPUT_MOVE_A) != 0U) {
            gCsData_0203 = BH_CS_MAX_MOVE_SPEED;
        } else if ((flags & BH_CS_INPUT_MOVE_B) != 0U) {
            move_anim = BH_CS_ANIM_MOVE_E;
            gCsData_0203 = BH_CS_MAX_MOVE_SPEED;
        } else {
            move_anim = BH_CS_ANIM_WALK;
        }

        if (gCsData_0203 >= (BH_CS_MAX_MOVE_SPEED + 1)) {
            gCsData_0203 = BH_CS_MAX_MOVE_SPEED;
        }
        blend = (f32)((f64)gCsData_0203 / BH_CS_MOVE_SPEED_DIVISOR);
        if (blend < 0.0f) {
            blend = 0.0f;
        }

        if ((anim_table[player_skel->anim_id].flags & BH_CS_ANIM_FLAG_LOCOMOTION_LOCK) == 0U) {
            Cs_Task_107(&gCsData_0196, BH_CS_ANIM_IDLE, move_anim, blend);
        }

        if (player_skel->anim_id == BH_CS_ANIM_IDLE) {
            gCsData_0201 += 1;
        } else {
            gCsData_0201 = 0;
        }
    } else {
        gCsData_0189 |= BH_CS_FLAG_ACTION_FINISHED;
        if (player_skel->anim_id != BH_CS_ANIM_IDLE) {
            Cs_Task_106(&gCsData_0196, BH_CS_ANIM_IDLE, 0, 0.0f, BH_CS_PART_COUNT);
        }
    }

    if ((player_skel->anim_id == BH_CS_ANIM_SWIM) &&
        ((gBhState_0004 != BH_CS_ERA_USSR) || (gBhState_0395 != BH_CS_USSR_CHECK_32) ||
         (Cs_TestBitmaskPair(0, 2) != 0))) {
        void *veh_ref_raw = &gBhState_0011;
        BhCsPlayerVehicleRef *veh_ref = veh_ref_raw;

        veh_ref->fuel_or_timer = (s16)(veh_ref->fuel_or_timer + 1);
    }

    Cs_Task_108(actor_ptr, &gCsData_0196, blend);

    if ((anim_table[player_skel->anim_id].flags & BH_CS_ANIM_FLAG_BLENDED) != 0U) {
        Render_Routine_077(Cs_AddrToPtr(player_skel->clip_a_addr),
                           Cs_AddrToPtr(player_skel->clip_b_addr),
                           Cs_EncodeAddress(&gCsData_0196), BH_CS_PART_COUNT, blend, player_skel->anim_dt);
    } else {
        Render_Routine_071(Cs_AddrToPtr(player_skel->clip_a_addr),
                           Cs_EncodeAddress(&gCsData_0196), BH_CS_PART_COUNT, player_skel->anim_dt);
    }

    if ((player_skel->anim_id == BH_CS_ANIM_WALK) &&
        ((player_skel->parts[0].frame_index == 3) || (player_skel->parts[0].frame_index == 8)) &&
        (player_skel->parts[0].elapsed_time == 1.0f)) {
        Audio_Routine_059(BH_CS_SFX_FOOTSTEP_A);
        Audio_Routine_055(&gCsData_0196, BH_CS_SFX_FOOTSTEP_B, 0.0f, 0,
                          (f32)(((f64)(Core_Routine_037() & 1) * BH_CS_FOOTSTEP_PITCH_STEP) +
                                BH_CS_FOOTSTEP_PITCH_BASE));
    }

    gCsData_0051 = (u32)gCsData_0116;
}

static void Cs_WriteShadowVertex(BhCsVtx *vtx, s16 x, s16 y, s16 z, s16 s, s16 t, u8 alpha) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0;
    vtx->s = s;
    vtx->t = t;
    vtx->r = 0;
    vtx->g = 0;
    vtx->b = 0;
    vtx->a = alpha;
}

void Cs_Task_110(void *actor_ptr) {
    void *actor_raw = actor_ptr;
    const BhCsActor *actor = actor_raw;
    s16 center_x = (s16)(s32)((f64)(actor->pos_x - BH_CS_WORLD_ORIGIN_OFFSET) + BH_CS_ROUND_HALF);
    s16 center_y = (s16)(s32)(actor->pos_y + BH_CS_SHADOW_Y_OFFSET);
    s16 center_z = (s16)(s32)((f64)(actor->pos_z - BH_CS_WORLD_ORIGIN_OFFSET) + BH_CS_ROUND_HALF);
    u8 alpha = Cs_Task_012();
    s16 min_x = (s16)(center_x - BH_CS_SHADOW_HALF_EXTENT);
    s16 max_x = (s16)(center_x + BH_CS_SHADOW_HALF_EXTENT);
    s16 min_z = (s16)(center_z - BH_CS_SHADOW_HALF_EXTENT);
    s16 max_z = (s16)(center_z + BH_CS_SHADOW_HALF_EXTENT);
    void *vtx_raw = Cs_AddrToPtr(gBhState_0040);
    BhCsVtx *vtx = vtx_raw;

    Cs_WriteShadowVertex(&vtx[0], min_x, center_y, min_z, BH_CS_SHADOW_TEX_COORD, BH_CS_SHADOW_TEX_COORD, alpha);
    Cs_WriteShadowVertex(&vtx[1], max_x, center_y, min_z, 0, BH_CS_SHADOW_TEX_COORD, alpha);
    Cs_WriteShadowVertex(&vtx[2], max_x, center_y, max_z, 0, 0, alpha);
    Cs_WriteShadowVertex(&vtx[3], min_x, center_y, max_z, BH_CS_SHADOW_TEX_COORD, 0, alpha);
    gBhState_0040 += (u32)(BH_CS_SHADOW_VTX_COUNT * (s32)sizeof(BhCsVtx));

    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_OTHER_MODE_H, 0U);
    Cs_EmitGfx(BH_CS_GFX_CLEAR_GEOM_MODE, BH_CS_SHADOW_GEOM_CLEAR_BITS);
    Cs_EmitGfx(BH_CS_GFX_SET_OTHER_MODE_L, BH_CS_SHADOW_OM_L_XLU);
    Cs_EmitGfx(BH_CS_GFX_SET_COMBINE_HI, BH_CS_GFX_SET_COMBINE_LO);
    Cs_EmitGfx(BH_CS_GFX_TEXTURE_ON, BH_CS_GFX_TEXTURE_FULL_SCALE);
    Cs_EmitGfx(BH_CS_GFX_SET_OTHER_MODE_H_TEX, 0U);
    Cs_EmitGfx(BH_CS_GFX_TILE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SETTIMG_I4, Cs_ExtractAddress(&gCsData_0020));
    Cs_EmitGfx(BH_CS_GFX_SETTILE_LOAD, BH_CS_SHADOW_TILE_LOAD_W1);
    Cs_EmitGfx(BH_CS_GFX_TILE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_LOADBLOCK, BH_CS_SHADOW_LOADBLOCK_W1);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SETTILE_DRAW, BH_CS_SHADOW_TILE_DRAW_W1);
    Cs_EmitGfx(BH_CS_GFX_SETTILESIZE, BH_CS_SHADOW_TILESIZE_W1);
    Cs_EmitGfx(BH_CS_GFX_VTX_SHADOW,
               (gBhState_0040 - (u32)(BH_CS_SHADOW_VTX_COUNT * (s32)sizeof(BhCsVtx))) & BH_CS_K0_PHYS_MASK);
    Cs_EmitGfx(BH_CS_GFX_TRI1_QUAD, BH_CS_SHADOW_TRI_INDICES);
    Cs_EmitGfx(BH_CS_GFX_PIPE_SYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SET_GEOM_MODE, BH_CS_SHADOW_GEOM_SET_BITS);
    Cs_EmitGfx(BH_CS_GFX_SET_OTHER_MODE_L, BH_CS_SHADOW_OM_L_OPAQUE);
    Cs_EmitGfx(BH_CS_GFX_SET_OTHER_MODE_H_TEX, BH_CS_SHADOW_OM_H_RESTORE);
}

void Cs_Task_111(void *actor_ptr) {
    void *actor_raw = actor_ptr;
    const BhCsActor *actor = actor_raw;
    void *skel_raw = &gCsData_0196;
    const BhCsSkeletalState *player_skel = skel_raw;
    void *player_raw = Cs_AddrToPtr(gBhState_0019);
    BhCsPlayerWork *player = player_raw;
    void *scale_a_raw = &gCsData_0063;
    const f32 *scale_a_src = scale_a_raw;
    void *scale_b_raw = &gCsData_0064;
    const f32 *scale_b_src = scale_b_raw;
    void *fx_segs_raw = &gCsData_0021;
    const u32 *fx_seg_table = fx_segs_raw;
    f32 warp_scales_a[BH_CS_WARP_SCALE_COUNT];
    f32 warp_scales_b[BH_CS_WARP_SCALE_COUNT];
    s16 pos_s[3];
    s16 rot_s[3];
    s16 scale_s[3];
    s32 part_pos[3];
    u16 part_rot[3];
    void *seg_cmd_raw;
    BhCsGfxCmd *seg_cmd;
    s32 i;

    for (i = 0; i < BH_CS_WARP_SCALE_COUNT; i++) {
        warp_scales_a[i] = scale_a_src[i];
        warp_scales_b[i] = scale_b_src[i];
    }
    (void)warp_scales_b;

    Cs_EmitGfx(BH_CS_GFX_MTX_PUSH_MUL, Cs_AddrToPhys(&gBhConst_0179));
    Cs_EmitGfx(BH_CS_GFX_DL, Cs_ExtractAddress(&gBhConst_0182));

    if ((player->status_flags & BH_CS_PLAYER_FLAG_HURT) != 0U) {
        Cs_EmitGfx(BH_CS_GFX_SET_PRIM_COLOR, BH_CS_HURT_PRIM_COLOR);
        Cs_EmitGfx(BH_CS_GFX_SEGMENT_LIGHT_HIT, BH_CS_HURT_LIGHT_COLOR);
        osSyncPrintf("ouch\n");
    } else {
        Cs_EmitGfx(BH_CS_GFX_SEGMENT_LIGHT_HIT, BH_CS_NORMAL_LIGHT_COLOR);
    }

    pos_s[0] = (s16)(s32)((f64)(actor->pos_x - BH_CS_WORLD_ORIGIN_OFFSET) + BH_CS_ROUND_HALF);
    pos_s[1] = (s16)(s32)((f64)actor->pos_y + BH_CS_ROUND_HALF);
    pos_s[2] = (s16)(s32)((f64)(actor->pos_z - BH_CS_WORLD_ORIGIN_OFFSET) + BH_CS_ROUND_HALF);
    rot_s[0] = (s16)(0x4000 - actor->yaw);
    rot_s[1] = 0;
    rot_s[2] = 0;
    scale_s[0] = BH_CS_UNIT_SCALE_S16;
    scale_s[1] = BH_CS_UNIT_SCALE_S16;
    scale_s[2] = BH_CS_UNIT_SCALE_S16;

    Cs_EmitGfx(BH_CS_GFX_MTX_PUSH_MUL, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    Render_Routine_003(pos_s, rot_s, scale_s, Cs_AllocMtxPtr());

    part_pos[0] = 0;
    part_pos[1] = (s32)(player_skel->parts[0].pos_y * BH_CS_FIXED16_SCALE);
    part_pos[2] = 0;
    part_rot[0] = (u16)(player_skel->parts[0].rot_y * 8);
    part_rot[1] = (u16)(player_skel->parts[0].rot_z * 8);
    part_rot[2] = (u16)(player_skel->parts[0].rot_x * 8);

    Cs_EmitGfx(BH_CS_GFX_MTX_NOPUSH_LOAD, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    Render_Routine_067(part_pos, part_rot, NULL, Cs_AllocMtxPtr());

    Cs_EmitGfx(BH_CS_GFX_SEGMENT_MTX_BASE, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);

    seg_cmd_raw = Cs_AddrToPtr(gBhState_0023);
    seg_cmd = seg_cmd_raw;
    gBhState_0023 += (u32)sizeof(BhCsGfxCmd);
    seg_cmd->w0 = BH_CS_GFX_SEGMENT_FX_PTR;
    seg_cmd->w1 = Cs_ResolveSegAddr(fx_seg_table[gCsData_0191]);

    Render_Routine_068(Cs_EncodeAddress(&gCsData_0196), BH_CS_PART_COUNT);

    switch (player_skel->anim_id) {
    case BH_CS_ANIM_ACTION_A:
        if ((player_skel->parts[0].frame_index >= 7) && (gCsData_0065 < BH_CS_WARP_SCALE_COUNT)) {
            s16 scale_val = (s16)(s32)(warp_scales_a[gCsData_0065] * BH_CS_SCALE_FIXED_ONE);

            scale_s[0] = scale_val;
            scale_s[1] = scale_val;
            scale_s[2] = scale_val;
            Render_Routine_003(NULL, NULL, scale_s, Cs_AllocMtxPtr());
            gCsData_0065 += 1U;
            if (scale_s[0] == 0) {
                gCsData_0191 = 0;
            }
        } else {
            Render_Routine_003(NULL, NULL, NULL, Cs_AllocMtxPtr());
        }
        break;

    case BH_CS_ANIM_ACTION_B:
        if ((player_skel->parts[0].frame_index >= 0xE) && (gCsData_0065 < BH_CS_WARP_SCALE_COUNT)) {
            s16 scale_val = (s16)(s32)(warp_scales_a[gCsData_0065] * BH_CS_SCALE_FIXED_ONE);

            scale_s[0] = scale_val;
            scale_s[1] = scale_val;
            scale_s[2] = scale_val;
            Render_Routine_003(NULL, NULL, scale_s, Cs_AllocMtxPtr());
            gCsData_0065 += 1U;
            if (scale_s[0] == 0) {
                gCsData_0191 = 0;
            }
        } else {
            Render_Routine_003(NULL, NULL, NULL, Cs_AllocMtxPtr());
            gCsData_0065 = 0;
        }
        break;

    default:
        if ((gCsData_0116 & BH_CS_STATE_SCRIPTED_CS) != 0) {
            s16 scale_val = (s16)(s32)(BH_CS_SCALE_FIXED_ONE * gCsFlt_0015);

            scale_s[0] = scale_val;
            scale_s[1] = scale_val;
            scale_s[2] = scale_val;
        } else {
            scale_s[0] = 0;
            scale_s[1] = 0;
            scale_s[2] = 0;
        }
        Render_Routine_003(NULL, NULL, scale_s, Cs_AllocMtxPtr());
        break;
    }

    Cs_EmitGfx(BH_CS_GFX_DL, Cs_AddrToPhys(gRspSegment_0021));
    Cs_EmitGfx(BH_CS_GFX_DL, Cs_ExtractAddress(&gBhConst_0183));
    Cs_EmitGfx(BH_CS_GFX_POPMTX, 0U);
    Cs_EmitGfx(BH_CS_GFX_POPMTX, 0U);
    Cs_EmitGfx(BH_CS_GFX_POPMTX, 0U);

    if ((player->status_flags & BH_CS_PLAYER_FLAG_HURT) != 0U) {
        player->status_flags = (u16)(player->status_flags & ~BH_CS_PLAYER_FLAG_HURT);
    }

    Cs_EmitGfx(BH_CS_GFX_MTX_PUSH_MUL, Cs_AddrToPhys(&gBhConst_0017));
}

void Cs_Task_112(u8 actor_kind_one_based, u8 variant_id) {
    void *skel_raw = &gCsData_0195;
    BhCsSkeletalState *comp_skel = skel_raw;
    void *models_raw = &gCsData_0022;
    const BhCsModelRow *model_rows = models_raw;
    const BhCsModelVariant *variant;
    void *clip_a_raw;
    BhCsAnimClip *clip_a;
    void *offsets_raw;
    s16 *bone_offsets;
    s32 kind_one_based = (s32)actor_kind_one_based;

    comp_skel->actor_kind = (u8)(kind_one_based - 1);
    comp_skel->variant_id = variant_id;
    osSyncPrintf("ALLOCATE 2 CHARACTER BUFFERS\n");

    comp_skel->clip_a_addr = Cs_AllocClipAddr();
    comp_skel->clip_b_addr = Cs_AllocClipAddr();
    comp_skel->anim_dt = 1.0f;

    variant = &model_rows[kind_one_based - 1].variants[variant_id];
    offsets_raw = Cs_AddrToPtr(variant->bone_init_offsets_addr);
    bone_offsets = offsets_raw;
    Render_Routine_066(&gCsData_0195, bone_offsets, (s32)variant->part_count);

    clip_a_raw = Cs_AddrToPtr(comp_skel->clip_a_addr);
    clip_a = clip_a_raw;
    clip_a->asset_id = 0;
}

void Cs_Task_113(void) {
    void *skel_raw = &gCsData_0195;
    BhCsSkeletalState *comp_skel = skel_raw;

    if (comp_skel->clip_a_addr != 0U) {
        Render_Routine_065((s32)comp_skel->clip_a_addr);
        Render_Routine_065((s32)comp_skel->clip_b_addr);
        comp_skel->clip_b_addr = 0U;
        comp_skel->clip_a_addr = 0U;
    }
}

void Cs_Task_114(void) {
    void *skel_raw = &gCsData_0195;
    BhCsSkeletalState *comp_skel = skel_raw;
    void *models_raw = &gCsData_0022;
    const BhCsModelRow *model_rows = models_raw;

    if (comp_skel->clip_a_addr != 0U) {
        u8 kind = comp_skel->actor_kind;
        u8 variant = comp_skel->variant_id;
        const BhCsModelVariant *vdef = &model_rows[kind].variants[variant];
        void *clip_raw = Cs_AddrToPtr(comp_skel->clip_a_addr);
        BhCsAnimClip *clip_a = clip_raw;

        if ((clip_a->asset_id == 0) &&
            !((gBhState_0004 == BH_CS_ERA_COMET) &&
              (kind == BH_CS_COMET_COMPANION_KIND) &&
              (variant == 0U) &&
              ((gCsData_0116 & BH_CS_STATE_HOLD_END) != 0))) {
            Cs_Task_106(&gCsData_0195, vdef->default_anim_id, 0, 0.0f, (s32)vdef->part_count);
        }
        Render_Routine_071(clip_a, Cs_EncodeAddress(&gCsData_0195), (s32)vdef->part_count, comp_skel->anim_dt);
    }
}

void Cs_Task_115(void) {
    void *skel_raw = &gCsData_0195;
    BhCsSkeletalState *comp_skel = skel_raw;
    void *models_raw = &gCsData_0022;
    const BhCsModelRow *model_rows = models_raw;

    if (comp_skel->clip_a_addr != 0U) {
        void *clip_raw = Cs_AddrToPtr(comp_skel->clip_a_addr);
        BhCsAnimClip *clip_a = clip_raw;

        if ((clip_a->asset_id != 0) && (comp_skel->parts[0].frame_index != 0)) {
            const BhCsModelVariant *vdef = &model_rows[comp_skel->actor_kind].variants[comp_skel->variant_id];

            Render_Routine_071(clip_a, Cs_EncodeAddress(&gCsData_0195),
                               (s32)vdef->part_count, comp_skel->anim_dt);
        }
    }
}

void Cs_Task_116(s16 pos_x, s16 pos_y, s16 pos_z, s16 yaw) {
    void *skel_raw = &gCsData_0195;
    const BhCsSkeletalState *comp_skel = skel_raw;
    void *models_raw = &gCsData_0022;
    const BhCsModelRow *model_rows = models_raw;
    u8 kind = comp_skel->actor_kind;
    u8 variant = comp_skel->variant_id;
    const BhCsModelVariant *vdef;
    s32 root_pos[3];
    u16 rot_u[3];
    s16 scale_s[3];
    s32 part_pos[3];

    root_pos[0] = (s32)pos_x * BH_CS_FIXED16_INT;
    root_pos[1] = (s32)pos_y * BH_CS_FIXED16_INT;
    root_pos[2] = (s32)pos_z * BH_CS_FIXED16_INT;
    rot_u[0] = (u16)yaw;
    rot_u[1] = 0U;
    rot_u[2] = 0U;
    scale_s[0] = BH_CS_UNIT_SCALE_S16;
    scale_s[1] = BH_CS_UNIT_SCALE_S16;
    scale_s[2] = BH_CS_UNIT_SCALE_S16;

    Cs_EmitGfx(BH_CS_GFX_MTX_PUSH_LOAD, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    Render_Routine_067(root_pos, rot_u, scale_s, Cs_AllocMtxPtr());

    if ((comp_skel->actor_kind == BH_CS_COMET_COMPANION_KIND) && (comp_skel->variant_id == 0U)) {
        part_pos[0] = (s32)(comp_skel->parts[0].pos_x * BH_CS_FIXED16_SCALE);
        part_pos[1] = (s32)(comp_skel->parts[0].pos_y * BH_CS_FIXED16_SCALE);
        part_pos[2] = (s32)(comp_skel->parts[0].pos_z * BH_CS_FIXED16_SCALE);
    } else {
        part_pos[0] = (s32)(comp_skel->parts[0].pos_x * BH_CS_FIXED16_SCALE);
        part_pos[1] = 0;
        part_pos[2] = (s32)(comp_skel->parts[0].pos_z * BH_CS_FIXED16_SCALE);
    }

    rot_u[0] = (u16)(comp_skel->parts[0].rot_y * 8);
    rot_u[1] = (u16)(comp_skel->parts[0].rot_z * 8);
    rot_u[2] = (u16)(comp_skel->parts[0].rot_x * 8);

    Cs_EmitGfx(BH_CS_GFX_MTX_NOPUSH_LOAD, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    Render_Routine_067(part_pos, rot_u, NULL, Cs_AllocMtxPtr());

    Cs_EmitGfx(BH_CS_GFX_SEGMENT_MTX_BASE, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    vdef = &model_rows[kind].variants[variant];
    Render_Routine_068(Cs_EncodeAddress(&gCsData_0195), (s32)vdef->part_count);

    Cs_EmitGfx(BH_CS_GFX_DL, vdef->display_list_addr & BH_CS_K0_PHYS_MASK);
    Cs_EmitGfx(BH_CS_GFX_POPMTX, 0U);
    Cs_EmitGfx(BH_CS_GFX_POPMTX, 0U);
}
