/* Cutscene camera keyframe stepping, harvester beam-in/beam-out sequences, game-over countdown, and walker query helpers. */
#include "game_api.h"
#include "ai/alien_harvesters_state.h"

STATIC_ASSERT(sizeof(BhAiCameraKeyframe) == 0x18, "BhAiCameraKeyframe must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhAiCameraRigState) == 0x40, "BhAiCameraRigState must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhAiBuildingSlot) == 0x18, "BhAiBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhAiBuildingTypeHeight) == 0x20, "BhAiBuildingTypeHeight must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhAiVehicleTypeHeight) == 0x70, "BhAiVehicleTypeHeight must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhAiVehicleSlot) == 0x5C, "BhAiVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhAiActorSlot) == 0x50, "BhAiActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhAiDebrisPalette) == 0x0C, "BhAiDebrisPalette must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhAiEffectSlotPair) == 0x02, "BhAiEffectSlotPair must be 0x02 bytes");
STATIC_ASSERT(sizeof(BhAiWalkerSlot) == 0x170, "BhAiWalkerSlot must be 0x170 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *Ai_AddrToPtr(u32 addr) {
    BhAiAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without casts. */
static u32 Ai_PtrToAddr(void *ptr) {
    BhAiAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Invokes the active cutscene completion callback stored in gArenaWork_0497. */
static s32 Ai_InvokeCutsceneCallback(u32 fn_addr) {
    BhAiAddrConv conv = { 0 };

    conv.addr = (uintptr_t)fn_addr;
    return conv.done_fn();
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its callback ABI. */
static void Ai_RegisterOverlayTask(BhAiVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhAiRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its callback ABI. */
static void Ai_UnregisterOverlayTask(BhAiVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhAiUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Invokes AlienHarvesters_141 with its real player-stats pointer and mode parameters. */
static void Ai_CallHarvester141(void *player_stats, s32 mode) {
    void *fn_raw = AlienHarvesters_141;
    BhAiHarvester141Fn call_fn = fn_raw;

    call_fn(player_stats, mode);
}

/* Returns the post heightmap grid pointer backed by gArenaWork_0088. */
static u16 *Ai_GetPostGrid(void) {
    void *raw = &gArenaWork_0088;

    return raw;
}

/* Returns the building table base pointer at gBhState_0015. */
static BhAiBuildingSlot *Ai_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Returns the vehicle table base pointer at gBhState_0011. */
static BhAiVehicleSlot *Ai_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Returns the actor table base pointer at gBhState_0007. */
static BhAiActorSlot *Ai_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Computes the three ground beam X/Z coordinates around a target building. */
static void Ai_ComputeBeamTriad(const BhAiBuildingSlot *bld, BhAiBeamTriad *out_triad) {
    s16 bx = bld->pos_x;
    s16 bz = bld->pos_z;

    if (gBhState_0004 == BH_AI_ERA_3) {
        s16 back_z = (s16)(bz - 0x50);

        out_triad->x0 = bx;
        out_triad->z0 = (s16)(bz + 0x64);
        out_triad->x1 = (s16)(bx + 0x78);
        out_triad->z1 = back_z;
        out_triad->x2 = (s16)(bx - 0x78);
        out_triad->z2 = back_z;
    } else {
        out_triad->x0 = (s16)(bx - 0x64);
        out_triad->z0 = bz;
        out_triad->x1 = (s16)(bx + 0x64);
        out_triad->z1 = (s16)(bz + 0x78);
        out_triad->x2 = (s16)(bx + 0x50);
        out_triad->z2 = (s16)(bz - 0x78);
    }
}

/* Resolves the cutscene camera look-at coordinates from a keyframe's target mode. */
static void Ai_ResolveCameraTarget(const BhAiCameraKeyframe *key, s16 *out_x, s16 *out_y, s16 *out_z) {
    *out_x = 0;
    *out_y = 0;
    *out_z = 0;

    switch (key->target_mode) {
    case BH_AI_CAM_TARGET_STATIC:
        *out_x = key->target_x;
        *out_y = key->target_y;
        *out_z = key->target_z;
        break;

    case BH_AI_CAM_TARGET_PLAYER: {
        const BhAiPlayerEntity *player = Ai_AddrToPtr(gBhState_0019);
        void *veh_types_raw = &gArenaWork_0832;
        const BhAiVehicleTypeHeight *veh_types = veh_types_raw;

        *out_x = (s16)(player->pos_x >> 2);
        *out_y = (s16)((player->pos_y >> 2) + (veh_types[player->vehicle_type].height_offset >> 3));
        *out_z = (s16)(player->pos_z >> 2);
        break;
    }

    case BH_AI_CAM_TARGET_BUILDING: {
        const BhAiBuildingSlot *buildings = Ai_GetBuildings();
        const BhAiBuildingSlot *bld = &buildings[key->target_index];
        void *bld_types_raw = &gArenaWork_0845;
        const BhAiBuildingTypeHeight *bld_types = bld_types_raw;

        *out_x = (s16)((bld->pos_x >> 2) + gArenaWork_0033);
        *out_y = (s16)((bld->pos_y >> 2) + (s16)gArenaWork_0034 + (bld_types[bld->type_id].height_offset >> 3));
        *out_z = (s16)((bld->pos_z >> 2) + gArenaWork_0035);
        break;
    }

    case BH_AI_CAM_TARGET_VEHICLE: {
        const BhAiVehicleSlot *vehicles = Ai_GetVehicles();
        const BhAiVehicleSlot *veh = &vehicles[key->target_index];

        *out_x = (s16)(veh->pos_x >> 2);
        *out_y = (s16)(veh->pos_y >> 2);
        *out_z = (s16)(veh->pos_z >> 2);
        break;
    }

    default:
        break;
    }
}

void AlienHarvesters_037(void) {
    const BhAiPlayerStatsView *stats;

    if (gArenaWork_0495 == BH_AI_CUTSCENE_DONE) {
        gBhState_0199 = 0;
        return;
    }

    if ((gArenaWork_0500 == 0) && (gArenaWork_0495 != 0)) {
        gArenaWork_0500 = AlienHarvesters_043(-1, 0, 0);
        gArenaWork_0499 = (s16)(gArenaWork_0499 + 1);
        if ((gArenaWork_0497 != 0U) && (Ai_InvokeCutsceneCallback(gArenaWork_0497) != 0)) {
            gArenaWork_0007 = 0;
            gArenaWork_0049 = 0;
            gArenaWork_0497 = 0U;
        }
        return;
    }

    gBhConstFlt_0151 = 0.0f;
    gArenaWork_0001 = 1;
    if ((gBhState_0039 != 2U) || (gBhState_0004 == BH_AI_ERA_5)) {
        gArenaWork_0147 = 1;
    }

    gArenaWork_0500 = 0;
    gArenaWork_0032 = BH_AI_SLOT_INVALID_U8;
    gArenaWork_0495 = BH_AI_CUTSCENE_DONE;
    gBhState_0307 = 0;

    if (gBhState_0396 != 0) {
        gBhState_0068 = 6;
        gBhState_0417 = 1;
    } else {
        gBhState_0068 = 1;
        gArenaWork_0444 = 0;
        gBhState_0199 = 0;
    }

    Audio_Routine_026();
    stats = Ai_AddrToPtr(gBhState_0214);
    PlayerControl_001(
        (u8)(((stats->pos_x >> 8) + BH_AI_TILE_OFFSET) & BH_AI_TILE_MASK),
        (u8)(((stats->pos_z >> 8) + BH_AI_TILE_OFFSET) & BH_AI_TILE_MASK),
        Ai_GetPostGrid(),
        0U
    );
    gBhState_0056 = 1;
}

void AlienHarvesters_038(void) {
    gArenaWork_0495 = 0;
    gArenaWork_0007 = 0;
    gArenaWork_0049 = 0;
    gArenaWork_0497 = 0U;
    gArenaWork_0027 = 0;
    gBhState_0417 = 1;
}

s32 AlienHarvesters_039(s16 x0, s16 y0, s16 x1, s16 y1) {
    s32 dx = (s32)x0 - (s32)x1;
    s32 dy = (s32)y0 - (s32)y1;

    return (s32)sqrtf((f32)((dx * dx) + (dy * dy)));
}

s32 AlienHarvesters_040(void) {
    return 0;
}

void AlienHarvesters_041(s16 key_idx) {
    BhAiCameraKeyframe *base = Ai_AddrToPtr(gArenaWork_0491);
    BhAiCameraKeyframe *curr = &base[key_idx];

    gArenaWork_0488 = Ai_PtrToAddr(curr);
    gArenaWork_0489 = Ai_PtrToAddr(curr + 1);
    gArenaWork_0494 = (s32)curr->duration;
    gArenaWork_0490 = 0;
}

void AlienHarvesters_042(void *keyframes, s16 start_idx, s32 end_idx) {
    const BhAiCameraKeyframe *curr;
    s16 target_x;
    s16 target_y;
    s16 target_z;

    gArenaWork_0491 = Ai_PtrToAddr(keyframes);
    gArenaWork_0492 = 0;
    gArenaWork_0493 = (s32)start_idx;
    gArenaWork_0495 = (s16)(end_idx - (s32)start_idx);

    AlienHarvesters_041((s16)(gArenaWork_0493 + gArenaWork_0492));
    curr = Ai_AddrToPtr(gArenaWork_0488);
    Ai_ResolveCameraTarget(curr, &target_x, &target_y, &target_z);

    gArenaWork_0439 = target_x;
    gArenaWork_0440 = target_y;
    gArenaWork_0441 = target_z;

    if (curr->cam_mode == BH_AI_CAM_MODE_RELATIVE) {
        gArenaWork_0436 = (s16)(gArenaWork_0439 + curr->cam_x);
        gArenaWork_0437 = (s16)(gArenaWork_0440 + curr->cam_y);
        gArenaWork_0438 = (s16)(gArenaWork_0441 + curr->cam_z);
    } else {
        gArenaWork_0436 = curr->cam_x;
        gArenaWork_0437 = curr->cam_y;
        gArenaWork_0438 = curr->cam_z;
    }

    gArenaWork_0444 = BH_AI_CUTSCENE_CAM_MODE;
    gBhState_0199 = BH_AI_CUTSCENE_SCRIPT_STATE;
    gArenaWork_0055 = 0;
    gArenaWork_0054 = 0;
    gArenaWork_0053 = 0;
}

s32 AlienHarvesters_043(s16 unused_p0, s16 unused_p1, s16 unused_p2) {
    const BhAiCameraKeyframe *curr = Ai_AddrToPtr(gArenaWork_0488);
    void *rig_raw = &gArenaWork_0485;
    BhAiCameraRigState *rig = rig_raw;
    s32 finished = 0;
    s16 target_x;
    s16 target_y;
    s16 target_z;
    s16 look_x;
    s16 look_z;

    (void)unused_p0;
    (void)unused_p1;
    (void)unused_p2;

    Ai_ResolveCameraTarget(curr, &target_x, &target_y, &target_z);

    switch (curr->cam_mode) {
    case BH_AI_CAM_MODE_RELATIVE: {
        s16 off_x = curr->cam_x;
        s16 off_y = curr->cam_y;
        s16 off_z = curr->cam_z;

        gArenaWork_0439 = target_x;
        gArenaWork_0440 = target_y;
        gArenaWork_0441 = target_z;
        gArenaWork_0436 = (s16)(gArenaWork_0439 + off_x);
        gArenaWork_0437 = (s16)(gArenaWork_0440 + off_y);
        gArenaWork_0438 = (s16)(gArenaWork_0441 + off_z);
        gArenaWork_0501 = off_x;
        gArenaWork_0502 = off_y;
        gArenaWork_0503 = off_z;
        break;
    }

    case BH_AI_CAM_MODE_FIXED_EX:
        if (gArenaWork_0490 == 0) {
            gBhState_0307 = 8;
        }
        /* fallthrough */
    case BH_AI_CAM_MODE_FIXED:
        gArenaWork_0436 = curr->cam_x;
        gArenaWork_0437 = curr->cam_y;
        gArenaWork_0438 = curr->cam_z;
        gArenaWork_0439 = target_x;
        gArenaWork_0440 = target_y;
        gArenaWork_0441 = target_z;
        break;

    case BH_AI_CAM_MODE_LERP: {
        s16 dest_x = curr->cam_x;
        s16 dest_y = curr->cam_y;
        s16 dest_z = curr->cam_z;

        gBhConstFlt_0111 = 0.0f;
        gArenaWork_0498 = 0;
        if (gArenaWork_0494 == gArenaWork_0490) {
            gArenaWork_0436 = dest_x;
            gArenaWork_0437 = dest_y;
            gArenaWork_0438 = dest_z;
            gArenaWork_0439 = target_x;
            gArenaWork_0440 = target_y;
            gArenaWork_0441 = target_z;
        } else {
            f32 t = (f32)gArenaWork_0490 / (f32)(u32)gArenaWork_0494;

            gArenaWork_0436 = (s16)(s32)((f32)gArenaWork_0436 + ((f32)(dest_x - gArenaWork_0436) * t));
            gArenaWork_0437 = (s16)(s32)((f32)gArenaWork_0437 + ((f32)(dest_y - gArenaWork_0437) * t));
            gArenaWork_0438 = (s16)(s32)((f32)gArenaWork_0438 + ((f32)(dest_z - gArenaWork_0438) * t));
            gArenaWork_0439 = (s16)(s32)((f32)gArenaWork_0439 + ((f32)(target_x - gArenaWork_0439) * t));
            gArenaWork_0440 = (s16)(s32)((f32)gArenaWork_0440 + ((f32)(target_y - gArenaWork_0440) * t));
            gArenaWork_0441 = (s16)(s32)((f32)gArenaWork_0441 + ((f32)(target_z - gArenaWork_0441) * t));
        }
        break;
    }

    case BH_AI_CAM_MODE_ORBIT: {
        f64 angle_rad;
        f32 cos_a;
        f32 sin_a;
        f32 rel_x;
        f32 rel_z;

        if (gArenaWork_0490 == 0) {
            gBhConstFlt_0116 = 0.0f;
            gArenaWork_0501 = (s16)(curr->cam_x - target_x);
            gArenaWork_0502 = (s16)(curr->cam_y - target_y);
            gArenaWork_0503 = (s16)(curr->cam_z - target_z);
        }

        angle_rad = ((f64)gBhConstFlt_0116 * BH_AI_TWO_PI) / BH_AI_DEG_PER_REV;
        cos_a = cosf((f32)angle_rad);
        sin_a = sinf((f32)angle_rad);
        rel_x = (sin_a * (f32)gArenaWork_0503) + ((f32)gArenaWork_0501 * cos_a);
        rel_z = ((f32)gArenaWork_0501 * sin_a) - (cos_a * (f32)gArenaWork_0503);

        gArenaWork_0439 = target_x;
        gArenaWork_0440 = target_y;
        gArenaWork_0441 = target_z;
        gArenaWork_0436 = (s16)(s32)((f32)gArenaWork_0439 + rel_x);
        gArenaWork_0437 = (s16)(gArenaWork_0440 + gArenaWork_0502);
        gArenaWork_0438 = (s16)(s32)((f32)gArenaWork_0441 + rel_z);

        if (gArenaWork_0490 < BH_AI_ORBIT_RAMP_FRAMES) {
            gBhConstFlt_0116 += (f32)(gArenaWork_0490 / 2);
        } else {
            u32 remaining = (u32)(gArenaWork_0494 - gArenaWork_0490);

            if (remaining < (u32)BH_AI_ORBIT_RAMP_FRAMES) {
                gBhConstFlt_0116 += (f32)(remaining >> 1);
            } else {
                gBhConstFlt_0116 += BH_AI_ORBIT_MAX_STEP;
            }
        }
        break;
    }

    default:
        break;
    }

    gArenaWork_0439 = (s16)(gArenaWork_0439 + gArenaWork_0053);
    gArenaWork_0440 = (s16)(gArenaWork_0440 + gArenaWork_0054);
    gArenaWork_0441 = (s16)(gArenaWork_0441 + gArenaWork_0055);
    gArenaWork_0490 += 1;

    if (gArenaWork_0494 == gArenaWork_0490) {
        gArenaWork_0492 += 1;
        if (gArenaWork_0492 == gArenaWork_0495) {
            finished = 1;
        } else {
            AlienHarvesters_041((s16)(gArenaWork_0493 + gArenaWork_0492));
        }
    }

    look_x = gArenaWork_0439;
    look_z = gArenaWork_0441;
    rig->scaled_look_x = (s16)(look_x * 4);
    rig->scaled_look_z = (s16)(look_z * 4);
    rig->look_x = (f32)look_x;
    rig->tile_look_x = look_x;
    rig->tile_look_z = look_z;
    rig->look_y = (f32)gArenaWork_0440;
    rig->look_z = (f32)look_z;
    rig->eye_x = (f32)(gArenaWork_0436 * 4);
    rig->eye_y = (f32)(gArenaWork_0437 * 4);
    rig->eye_z = (f32)(gArenaWork_0438 * 4);

    if (((look_z >> 8) != (gArenaWork_0505 >> 8)) || ((look_x >> 8) != (gArenaWork_0504 >> 8))) {
        GameLoop_086(look_x, look_z);
        look_z = gArenaWork_0441;
        gArenaWork_0505 = look_z;
        look_x = gArenaWork_0439;
        gArenaWork_0504 = look_x;
    }

    PlayerControl_001(
        (u8)(((look_x >> 6) + BH_AI_TILE_OFFSET) & BH_AI_TILE_MASK),
        (u8)(((look_z >> 6) + BH_AI_TILE_OFFSET) & BH_AI_TILE_MASK),
        Ai_GetPostGrid(),
        0U
    );
    return finished;
}

void AlienHarvesters_044(void) {
    s16 timer;

    gArenaWork_0506 = (s16)(gArenaWork_0506 - 1);
    timer = gArenaWork_0506;

    if ((timer == BH_AI_GAMEOVER_WARN_TICK) && (gBhState_0027 != BH_AI_ERA_5)) {
        switch (gBhState_0004) {
        case BH_AI_ERA_1:
            Comms_Routine_027(0xFFU);
            break;
        case BH_AI_ERA_2:
            Comms_Routine_027(0xE2U);
            break;
        case BH_AI_ERA_3:
            Comms_Routine_027(0xFAU);
            break;
        case BH_AI_ERA_4:
            Comms_Routine_027(0xE6U);
            break;
        case BH_AI_ERA_5:
            Comms_Routine_027(0xFAU);
            break;
        default:
            break;
        }
        Audio_Routine_055(NULL, BH_AI_GAMEOVER_SFX_ID, 0.0f, 0, 0.3f);
    }

    if (timer <= 0) {
        const BhAiActorSlot *actors = Ai_GetActors();
        const BhAiActorSlot *actor = &actors[gArenaWork_0008];

        TerrainCollision_095(actor->pos_x, (s16)(actor->pos_z - BH_AI_GAMEOVER_DROP_Y_OFFSET));
        Ai_UnregisterOverlayTask(AlienHarvesters_044);
    }
}

s32 AlienHarvesters_045(void) {
    void *pal_src_raw = &gGameData_0261;
    const BhAiDebrisPalette *pal_src = pal_src_raw;
    BhAiDebrisPalette palette = *pal_src;
    BhAiBuildingSlot *buildings = Ai_GetBuildings();
    const BhAiActorSlot *actors = Ai_GetActors();
    const BhAiActorSlot *focus_actor;
    BhAiBeamTriad triad;
    s16 actor_x;
    s16 actor_z;
    BhAiBuildingSlot *target_bld;
    s16 bld_y;

    Audio_SetMusicTrack(BH_AI_MUSIC_TRACK_INTRO);
    gArenaWork_0032 = WeaponsAnd_032();
    gArenaWork_0030 = Ai_PtrToAddr(&buildings[gArenaWork_0032]);
    focus_actor = &actors[gArenaWork_0008];
    actor_x = focus_actor->pos_x;
    actor_z = focus_actor->pos_z;
    Ai_ComputeBeamTriad(&buildings[gArenaWork_0032], &triad);

    switch (gArenaWork_0007) {
    case BH_AI_INTRO_PHASE_SETUP: {
        s16 tick = gArenaWork_0049;

        gArenaWork_0073 = 1;
        gArenaWork_0001 = 0;
        if (tick == 1) {
            WeaponsAnd_079();
        }
        if (tick == 0x5E) {
            PlayerControl_019((s16)((actor_x >> 8) + 1), (s16)(actor_z >> 8), 0x14);
        }
        if ((tick >= 0x5B) && ((gBhState_0017 & 1U) == 0U)) {
            Audio_Routine_055(NULL, 0xEB, 0.0f, 0, 0.8f);
            WaveAnd_045(10.0f, 1, 1, 1);
        }
        gArenaWork_0049 = (s16)(tick + 1);
        if (tick >= 0x8D) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_SPAWN_BEAMS: {
        s16 tick = gArenaWork_0049;

        if (tick == 0x0A) {
            target_bld = Ai_AddrToPtr(gArenaWork_0030);
            bld_y = target_bld->pos_y;
            gArenaWork_0507 = (s16)HudAnd_049(triad.x0, bld_y, triad.z0, 0, BH_AI_BEAM_PARAM_Z, 0);
            gArenaWork_0509 = (s16)HudAnd_049(triad.x1, bld_y, triad.z1, 0, BH_AI_BEAM_PARAM_Z, 0);
            gArenaWork_0511 = (s16)HudAnd_049(triad.x2, bld_y, triad.z2, 0, BH_AI_BEAM_PARAM_Z, 0);
            WaveAnd_046(target_bld->pos_x, bld_y, target_bld->pos_z, 3.0f);
            DestructiblesAnd_036(triad.x0, bld_y, triad.z0, 0x32, 0U, NULL);
            DestructiblesAnd_036(triad.x1, bld_y, triad.z1, 0x32, 0U, NULL);
            DestructiblesAnd_036(triad.x2, bld_y, triad.z2, 0x32, 0U, NULL);
        }
        gArenaWork_0049 = (s16)(tick + 1);
        if (tick >= 0x0D) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_RAISE_TARGET:
        target_bld = Ai_AddrToPtr(gArenaWork_0030);
        if (gArenaWork_0049 >= 0x15) {
            target_bld->pos_y = (s16)(target_bld->pos_y + (gArenaWork_0049 / 10));
        }
        bld_y = target_bld->pos_y;
        HudAnd_050(triad.x0, bld_y, triad.z0, (u8)gArenaWork_0507);
        HudAnd_050(triad.x1, bld_y, triad.z1, (u8)gArenaWork_0509);
        HudAnd_050(triad.x2, bld_y, triad.z2, (u8)gArenaWork_0511);
        gArenaWork_0049 = (s16)(gArenaWork_0049 + 1);
        if (gArenaWork_0049 >= 0x60) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;

    case BH_AI_INTRO_PHASE_DESCEND_BEAM: {
        s32 ground_y = PlayerControl_012(actor_x, actor_z);
        s16 tick = gArenaWork_0049;
        s32 alt;

        target_bld = Ai_AddrToPtr(gArenaWork_0030);
        if (tick == 0) {
            target_bld->pos_x = actor_x;
            target_bld->pos_z = actor_z;
            target_bld->pos_y = (s16)(ground_y >> 8);
        }
        alt = 0xC8 - (tick * 2);
        gArenaWork_0034 = (alt > 0) ? (u16)alt : 0U;
        bld_y = (s16)(target_bld->pos_y + (s16)(gArenaWork_0034 * 4U));
        if (gArenaWork_0034 == 2U) {
            const BhAiBuildingSlot *active_bld = &buildings[gArenaWork_0032];

            WaveAnd_046(active_bld->pos_x, active_bld->pos_y, active_bld->pos_z, 2.0f);
        }
        if (tick < 0x64) {
            HudAnd_050(triad.x0, bld_y, triad.z0, (u8)gArenaWork_0507);
            HudAnd_050(triad.x1, bld_y, triad.z1, (u8)gArenaWork_0509);
            HudAnd_050(triad.x2, bld_y, triad.z2, (u8)gArenaWork_0511);
        }
        gArenaWork_0049 = (s16)(tick + 1);
        if (tick >= 0x6A) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_CHARGE_GLOW: {
        s16 bx;
        s16 bz;

        target_bld = Ai_AddrToPtr(gArenaWork_0030);
        gBhState_0209 = 0U;
        gArenaWork_0633 = 0;
        bx = target_bld->pos_x;
        bld_y = target_bld->pos_y;
        bz = target_bld->pos_z;
        if (gArenaWork_0049 == 0) {
            HudAnd_051((s8)gArenaWork_0507);
            HudAnd_051((s8)gArenaWork_0509);
            HudAnd_051((s8)gArenaWork_0511);
        }
        HudAnd_012(bx, (s16)(bld_y + 0x32), bz, 0x190U, 0x14U, 5U, 2U);
        gArenaWork_0049 = (s16)(gArenaWork_0049 + 1);
        if (gArenaWork_0049 >= 0x33) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_EXPLODE: {
        s16 tick = gArenaWork_0049;
        s16 bx;
        s16 bz;

        target_bld = Ai_AddrToPtr(gArenaWork_0030);
        bx = target_bld->pos_x;
        bld_y = target_bld->pos_y;
        bz = target_bld->pos_z;
        if (tick < 0x1E) {
            HudAnd_012(bx, (s16)(bld_y + 0x32), bz, 0x190U, 0x14U, 5U, 2U);
        }
        if ((tick % 18) == 0) {
            s16 burst_y = (s16)(bld_y + BH_AI_BURST_Y_OFFSET);
            Vec3s pos_vec;
            u8 color[3];

            HudAnd_070(bx, bld_y, bz, 0x3E8, 0xFAU, 0x64U, 0x14U);
            DestructiblesAnd_031(bx, burst_y, bz, 0x0A, 2);
            DestructiblesAnd_031(bx, burst_y, bz, 0x0D, 1);

            pos_vec.x = bx;
            pos_vec.y = bld_y;
            pos_vec.z = bz;
            color[0] = 0xFAU;
            color[1] = 0x64U;
            color[2] = 0x14U;
            PlayerControl_024(&pos_vec.x, 0x1E, 0x1F4, 0xFFU, color, 0x50, 0x0A, 0U);
        }
        if (tick == 0x30) {
            DestructiblesAnd_036(bx, bld_y, bz, 0x190, 0U, &palette);
        }
        gArenaWork_0049 = (s16)(tick + 1);
        if (tick >= 0x33) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_TELEPORT_OUT: {
        s16 tick;
        s16 bx;
        s16 bz;

        target_bld = Ai_AddrToPtr(gArenaWork_0030);
        bx = target_bld->pos_x;
        bld_y = target_bld->pos_y;
        bz = target_bld->pos_z;
        gBhState_0039 = 2U;
        WeaponsAnd_087();
        tick = gArenaWork_0049;
        if (tick == 0) {
            BhAiPlayerEntity *player = Ai_AddrToPtr(gBhState_0019);
            BhAiVehicleSlot *vehicles = Ai_GetVehicles();
            BhAiCameraState *cam = Ai_AddrToPtr(gGameData_0007);
            void *veh_idx_raw = &gArenaWork_0535;
            const u8 *veh_indices = veh_idx_raw;
            s16 burst_y = (s16)(bld_y + BH_AI_BURST_Y_OFFSET);
            s16 i;

            gArenaWork_0001 = 1;
            if (player->vehicle_type != 0U) {
                Ai_CallHarvester141(Ai_AddrToPtr(gBhState_0214), 1);
            }
            VehiclePhysics_114(bx, bz);
            AlienHarvesters_133(0, BH_AI_HARVESTER_PARAM_72);
            for (i = 0; i < gArenaWork_0543; i++) {
                BhAiVehicleSlot *veh = &vehicles[veh_indices[i]];

                if (veh->kind_1A != BH_AI_VEHICLE_KIND_13) {
                    veh->flags_20 &= BH_AI_VEHICLE_FLAG_CLEAR_15;
                }
            }
            cam->slot_0A = 0;
            AlienHarvesters_096();
            player->yaw = BH_AI_PLAYER_YAW_FINAL;
            DestructiblesAnd_031(bx, burst_y, bz, 0x0D, 2);
            DestructiblesAnd_031(bx, burst_y, bz, 0x0F, 1);
            DestructiblesAnd_067(BH_AI_FLASH_ALPHA_MAX);
        }
        gArenaWork_0049 = (s16)(tick + 1);
        if (tick > 0) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_RING_BURST: {
        void *ring_raw = &gArenaWork_0513;
        u8 *ring_handles = ring_raw;
        s16 bx;
        s16 bz;
        s16 burst_y;
        s16 i;

        target_bld = Ai_AddrToPtr(gArenaWork_0030);
        bx = target_bld->pos_x;
        bld_y = target_bld->pos_y;
        bz = target_bld->pos_z;
        if (gArenaWork_0049 < 5) {
            DestructiblesAnd_067((BH_AI_FLASH_ALPHA_MAX - (gArenaWork_0049 * BH_AI_FLASH_FADE_STEP)) & BH_AI_FLASH_ALPHA_MAX);
        }
        burst_y = (s16)(bld_y + BH_AI_BURST_Y_OFFSET);
        for (i = 0; i < BH_AI_RING_COUNT; i++) {
            if (gArenaWork_0049 == 0) {
                ring_handles[i] = (u8)HudAnd_149(bx, burst_y, bz, 1);
            } else {
                u16 angle = (u16)(i * BH_AI_RING_ANGLE_STEP);
                f64 radius = (f64)(gArenaWork_0049 * BH_AI_RING_RADIUS_STEP);
                s16 off_x = (s16)(s32)(((f64)(f32)coss(angle) / BH_AI_TRIG_SCALE) * radius);
                s16 off_z = (s16)(s32)(((f64)(f32)sins(angle) / BH_AI_TRIG_SCALE) * radius);

                HudAnd_137((s16)(bx + off_x), burst_y, (s16)(bz + off_z), (s16)ring_handles[i]);
            }
        }
        gArenaWork_0049 = (s16)(gArenaWork_0049 + 1);
        if (gArenaWork_0049 >= 0x47) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_CLEANUP_RING: {
        s16 tick = gArenaWork_0049;

        if (tick == 0) {
            void *ring_raw = &gArenaWork_0513;
            const u8 *ring_handles = ring_raw;
            s16 i;

            for (i = 0; i < BH_AI_RING_COUNT; i++) {
                HudAnd_139((s16)ring_handles[i]);
            }
            gArenaWork_0032 = BH_AI_SLOT_INVALID_U8;
        }
        gArenaWork_0049 = (s16)(tick + 1);
        if (tick >= 0x15) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_INTRO_PHASE_FINISH:
        gArenaWork_0506 = BH_AI_GAMEOVER_RESET_DELAY;
        Ai_RegisterOverlayTask(AlienHarvesters_044);
        AlienHarvesters_095();
        return 1;

    default:
        return 0;
    }
}

s32 AlienHarvesters_046(void) {
    BhAiBuildingSlot *buildings = Ai_GetBuildings();
    BhAiPlayerEntity *player = Ai_AddrToPtr(gBhState_0019);
    void *player_raw = player;
    s16 *player_s16 = player_raw;
    void *fx_raw = &gArenaWork_0028;
    BhAiEffectSlotPair *fx_slots = fx_raw;
    BhAiBeamTriad triad;

    gArenaWork_0027 = 1;

    if (((gBhState_0025 & BH_AI_ABORT_BUTTON_MASK) != 0U) && (gArenaWork_0007 > 0) && (gBhConst_0005 == 1)) {
        BhAiBuildingSlot *bld = &buildings[gArenaWork_0032];

        bld->pos_y = (s16)(PlayerControl_012(bld->pos_x, bld->pos_z) >> 8);
        gArenaWork_0034 = 0U;
        HudAnd_051((s8)fx_slots->slot_00);
        HudAnd_051((s8)fx_slots->slot_01);
        HudAnd_051((s8)gArenaWork_0029);

        if (gBhState_0004 == BH_AI_ERA_1) {
            AlienHarvesters_112(player_s16, -5296.0f);
            AlienHarvesters_114(player_s16, -7936.0f);
        } else if (gBhState_0004 == BH_AI_ERA_2) {
            AlienHarvesters_112(player_s16, -256.0f);
            AlienHarvesters_114(player_s16, 26624.0f);
        } else if (gBhState_0004 == BH_AI_ERA_3) {
            AlienHarvesters_112(player_s16, -19712.0f);
            AlienHarvesters_114(player_s16, 13312.0f);
        } else {
            AlienHarvesters_112(player_s16, 14336.0f);
            AlienHarvesters_114(player_s16, 24576.0f);
        }
        AlienHarvesters_113(player_s16, (f32)AlienHarvesters_086(player->pos_x, player->pos_z));
        gBhConstFlt_0151 = 0.0f;
        AlienHarvesters_038();
        return 1;
    }

    gArenaWork_0032 = WeaponsAnd_032();
    Ai_ComputeBeamTriad(&buildings[gArenaWork_0032], &triad);

    switch (gArenaWork_0007) {
    case BH_AI_OUTRO_PHASE_INIT: {
        const BhAiBuildingSlot *bld;
        s16 bld_y;

        gArenaWork_0001 = 0;
        if (gArenaWork_0049 == 0) {
            Audio_SetMusicTrack(0);
        }
        gArenaWork_0033 = 0;
        gArenaWork_0034 = 0U;
        gArenaWork_0035 = 0;
        gBhState_0038 = (s32)gArenaWork_0032 * 0x10;
        gArenaWork_0026 = 0;
        gBhConstFlt_0151 = 0.0f;
        if (gBhState_0004 == BH_AI_ERA_3) {
            player->pitch_0E = BH_AI_PLAYER_PITCH_ERA3;
        } else {
            player->pitch_0E = BH_AI_PLAYER_PITCH_DEFAULT;
        }

        bld = &buildings[gArenaWork_0032];
        AlienHarvesters_112(player_s16, (f32)bld->pos_x);
        AlienHarvesters_113(player_s16, 0.0f);
        AlienHarvesters_114(player_s16, (f32)bld->pos_z);

        gArenaWork_0049 = 0;
        fx_slots->slot_01 = BH_AI_SLOT_INVALID_U8;
        gArenaWork_0029 = BH_AI_SLOT_INVALID_U8;
        fx_slots->slot_00 = BH_AI_SLOT_INVALID_U8;
        gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);

        if (gBhState_0004 == BH_AI_ERA_1) {
            gBhConstFlt_0117 = BH_AI_BEAM_SPEED_ERA1;
            gArenaWork_0034 = BH_AI_BEAM_ALT_INIT_ERA1;
        } else {
            gBhConstFlt_0117 = BH_AI_BEAM_SPEED_DEFAULT;
            gArenaWork_0034 = BH_AI_BEAM_ALT_INIT_DEFAULT;
        }

        bld_y = bld->pos_y;
        fx_slots->slot_00 = HudAnd_049(triad.x0, bld_y, triad.z0, 0, BH_AI_BEAM_PARAM_Z, 0);
        fx_slots->slot_01 = HudAnd_049(triad.x1, bld_y, triad.z1, 0, BH_AI_BEAM_PARAM_Z, 0);
        gArenaWork_0029 = HudAnd_049(triad.x2, bld_y, triad.z2, 0, BH_AI_BEAM_PARAM_Z, 0);

        gArenaWork_0049 = (s16)(gArenaWork_0049 + 1);
        if (gArenaWork_0049 >= 2) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_OUTRO_PHASE_BEAM_DESCENT: {
        const BhAiBuildingSlot *bld = &buildings[gArenaWork_0032];
        f32 next_alt = (f32)gArenaWork_0034 - gBhConstFlt_0117;
        s32 next_alt_i = (next_alt < 0.0f) ? -1 : (s32)next_alt;
        u32 next_alt_u16 = (u32)next_alt_i & 0xFFFFU;
        s16 beam_y;

        gArenaWork_0034 = (u16)next_alt_i;
        if (((next_alt_u16 >= BH_AI_BEAM_ALT_LIMIT) || (next_alt_u16 == 0U)) && (gBhConstFlt_0117 != 0.0f)) {
            gArenaWork_0034 = 0U;
            gBhConstFlt_0117 = 0.0f;
            WaveAnd_046(bld->pos_x, bld->pos_y, bld->pos_z, 2.0f);
        } else if (gBhConstFlt_0117 != 0.0f) {
            gBhConstFlt_0117 = (f32)((f64)gBhConstFlt_0117 - BH_AI_BEAM_FALL_DECEL);
        }

        beam_y = (s16)(bld->pos_y + (s16)(gArenaWork_0034 * 4U));
        HudAnd_050(triad.x0, beam_y, triad.z0, fx_slots->slot_00);
        HudAnd_050(triad.x1, beam_y, triad.z1, fx_slots->slot_01);
        HudAnd_050(triad.x2, beam_y, triad.z2, gArenaWork_0029);

        gArenaWork_0049 = (s16)(gArenaWork_0049 + 1);
        if (gArenaWork_0049 >= 0x79) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_OUTRO_PHASE_BEAM_FADEOUT: {
        s16 tick = gArenaWork_0049;

        if (tick == 0) {
            HudAnd_051((s8)fx_slots->slot_00);
            HudAnd_051((s8)fx_slots->slot_01);
            HudAnd_051((s8)gArenaWork_0029);
            gArenaWork_0001 = 1;
        }
        gArenaWork_0049 = (s16)(tick + 1);
        gBhConstFlt_0151 = (f32)((f64)gBhConstFlt_0151 + BH_AI_FADE_IN_STEP);
        if (tick >= 0x14) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_OUTRO_PHASE_SET_STATE:
        AlienHarvesters_021(4);
        gArenaWork_0049 = (s16)(gArenaWork_0049 + 1);
        if (gArenaWork_0049 >= 2) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;

    case BH_AI_OUTRO_PHASE_PLAYER_LAND: {
        f32 ground_y;

        AlienHarvesters_025(player_s16, &gBhState_0025);
        AlienHarvesters_007(player_s16);
        ground_y = (f32)(PlayerControl_012(player->pos_x, player->pos_z) >> 8);
        if (gArenaWork_0049 < 0x17) {
            AlienHarvesters_113(player_s16, (ground_y + BH_AI_LAND_HEIGHT_OFFSET) - (f32)(gArenaWork_0049 * 2));
        } else {
            if ((f64)gBhConstFlt_0151 >= 0.0) {
                gBhConstFlt_0151 = (f32)((f64)gBhConstFlt_0151 - BH_AI_FADE_OUT_STEP);
            } else {
                gBhConstFlt_0151 = 0.0f;
                gBhState_0038 = -1;
            }
            AlienHarvesters_113(player_s16, ground_y);
        }
        gArenaWork_0049 = (s16)(gArenaWork_0049 + 1);
        if (gArenaWork_0049 >= 0xB5) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;
    }

    case BH_AI_OUTRO_PHASE_FINISH:
        gArenaWork_0032 = BH_AI_SLOT_INVALID_U8;
        gBhConstFlt_0151 = 0.0f;
        gBhState_0038 = -1;
        return 1;

    default:
        return 0;
    }
}

void AlienHarvesters_047(void) {
}

void AlienHarvesters_048(u8 walker_idx, s32 *out_x, s32 *out_z, u8 *out_status) {
    void *flags_raw = &gArenaWork_0514;
    const s8 *alloc_flags = flags_raw;
    void *walkers_raw = &gArenaWork_0516;
    const BhAiWalkerSlot *walkers = walkers_raw;

    if ((s32)walker_idx >= BH_AI_WALKER_WARN_THRESHOLD) {
        osSyncPrintf("Error in walker index");
    }
    if (alloc_flags[walker_idx] != BH_AI_WALKER_ALLOCATED) {
        osSyncPrintf("Attempt to get info on unallocated walker ID");
    }
    if (((s32)walker_idx < BH_AI_WALKER_MAX_COUNT) && (alloc_flags[walker_idx] == BH_AI_WALKER_ALLOCATED)) {
        *out_x = walkers[walker_idx].pos_x;
        *out_z = walkers[walker_idx].pos_z;
        *out_status = walkers[walker_idx].status_22;
        return;
    }
    *out_status = BH_AI_WALKER_STATUS_INVALID;
}
