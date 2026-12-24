/* Comet era mission sequence, objective progression, turret AI, and enemy vehicle/actor behavior tasks. */
#include "game_api.h"
#include "eras/era_comet_ops.h"

STATIC_ASSERT(sizeof(EraCometOpsBhCometActor) == 0x50, "BhCometActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraCometOpsBhCometPart) == 0x10, "BhCometPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCometAuxWork) == 0x68, "BhCometAuxWork must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCometBuilding) == 0x18, "BhCometBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCometDebrisPalette) == 12, "BhCometDebrisPalette must be 12 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *Comet_AddrToPtr(u32 addr) {
    BhCometAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 Comet_PtrToAddr(void *ptr) {
    BhCometAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the active player record pointer from gBhState_0019. */
static EraCometOpsBhCometPlayer *Comet_GetPlayer(void) {
    void *raw = Comet_AddrToPtr(gBhState_0019);

    return raw;
}

/* Converts a 16-bit N64 trig result into normalized double [-1.0, 1.0]. */
static f64 Comet_SinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_COMET_TRIG_SCALE;
}

static f64 Comet_CosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_COMET_TRIG_SCALE;
}

/* Invokes AlienHarvesters_035 with its real cutscene-callback, mode, and flag signature. */
static void Comet_StartCutscene(BhCometVoidFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhCometStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Registers a per-frame overlay hook via World_RegisterOverlayHook. */
static void Comet_RegisterOverlayHook(BhCometVoidFn hook_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhCometRegisterHookFn register_fn = fn_raw;

    (void)register_fn(hook_fn);
}

/* Unregisters a per-frame overlay hook via World_Routine_002. */
static void Comet_UnregisterOverlayHook(BhCometVoidFn hook_fn) {
    void *fn_raw = World_Routine_002;
    BhCometUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(hook_fn);
}

/* Tests a world bitmask flag via BhWorld_TestBitmaskPair's real two-argument ABI. */
static s32 Comet_TestWorldBit(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCometBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Updates the active player's world X/Y/Z target position via AlienHarvesters_112..114. */
static void Comet_SetPlayerPos(EraCometOpsBhCometPlayer *player, f32 x, f32 y, f32 z) {
    AlienHarvesters_112(&player->pos_x, x);
    AlienHarvesters_113(&player->pos_x, y);
    AlienHarvesters_114(&player->pos_x, z);
}

void Comet_Task_024(void) {
    VehiclePhysics_156(BH_COMET_VEH_PHYSICS_156_ARG);
}

void Comet_Task_025(void) {
    EraCometOpsBhCometPlayer *player = Comet_GetPlayer();
    s32 bit_idx;

    AlienHarvesters_111(&player->pos_x, 0.0f);
    player->vel_x = 0.0f;
    player->vel_y = 0.0f;
    player->vel_z = 0.0f;
    Audio_SetMusicTrack(BH_COMET_MUSIC_TRACK_COMET);
    Comet_Task_074();
    Comet_StartCutscene(NULL, BH_COMET_CUTSCENE_MODE_23, 0);

    for (bit_idx = BH_COMET_CLEAR_BIT_START; bit_idx <= BH_COMET_CLEAR_BIT_END; bit_idx++) {
        World_ClearBitmaskPair(0, bit_idx);
    }
}

void Comet_Task_026(void) {
    s16 step;

    gCometData_0061 = (s16)(gCometData_0061 + 1);
    osSyncPrintf("%d\n", (s32)gCometData_0061);
    step = gCometData_0061;

    if ((step > 0) && (step < 6)) {
        DestructiblesAnd_067((BH_COMET_FLASH_ALPHA_MAX - (step * BH_COMET_FLASH_STEP_FAST)) & BH_COMET_FLASH_ALPHA_MAX);
    }

    if (step == 1) {
        EraCometOpsBhCometPlayer *player = Comet_GetPlayer();
        void *cam_raw = Comet_AddrToPtr(gGameData_0007);
        BhCometCameraState *cam = cam_raw;

        VehiclePhysics_114(player->pos_x, player->pos_z);
        cam->yaw_06 = player->yaw;
        AlienHarvesters_133(0, BH_COMET_HARV_133_PARAM);
        AlienHarvesters_137(0);
        gArenaWork_0001 = 1;
        Audio_Routine_059(BH_COMET_SFX_D7);
    }

    if (step == 0x0A) {
        Comet_UnregisterOverlayHook(Comet_Task_026);
    }
}

void Comet_Task_027(void) {
    gCometData_0061 = 0;
    osSyncPrintf("***********************************\n");
    Comet_RegisterOverlayHook(Comet_Task_026);
}

s32 Comet_Task_028(void) {
    static const BhCometDebrisPalette default_palette = {
        { 0xFFU, 0xFFU, 0xFFU, 0x78U, 0x78U, 0x78U, 0x96U, 0x96U, 0x96U, 0x3CU, 0x3CU, 0x3CU }
    };
    BhCometDebrisPalette palette = default_palette;
    void *seq_raw = &gArenaWork_0007;
    BhCometSeqState *seq = seq_raw;
    void *bld_raw = &gBhState_0015;
    BhCometBuilding *buildings = bld_raw;
    void *fx_slots_raw = &gArenaWork_0028;
    BhCometEffectSlots *fx_slots = fx_slots_raw;
    void *fx_ids_raw = &gCometData_0062;
    u8 *fx_ids = fx_ids_raw;
    EraCometOpsBhCometPlayer *player = Comet_GetPlayer();
    s16 burst_y = 0;

    gArenaWork_0027 = 1;
    gBhConstFlt_0151 = 0.0f;

    if (((gBhState_0025 & BH_COMET_ABORT_MASK) != 0U) && (seq->phase > 0) && (gBhConst_0005 == 1)) {
        BhCometBuilding *active_bld = &buildings[gArenaWork_0032];
        BhCometBuilding *target_bld;
        u8 target_idx;

        active_bld->pos_y = (s16)(PlayerControl_012(active_bld->pos_x, active_bld->pos_z) >> 8);
        gArenaWork_0034 = 0U;
        HudAnd_051((s8)fx_slots->slot_00);
        HudAnd_051((s8)fx_slots->slot_01);
        HudAnd_051((s8)gArenaWork_0029);
        Comet_SetPlayerPos(
            player,
            BH_COMET_PLAYER_TARGET_X,
            BH_COMET_PLAYER_TARGET_Y,
            BH_COMET_PLAYER_TARGET_Z
        );

        target_idx = WeaponsAnd_032();
        gArenaWork_0030 = Comet_PtrToAddr(&buildings[target_idx]);
        gArenaWork_0032 = WeaponsAnd_032();
        target_bld = Comet_AddrToPtr(gArenaWork_0030);
        target_bld->pos_y = BH_COMET_ALPHA_Y_RESET;
        player->angle_0E = BH_COMET_PLAYER_PITCH_RESET;
        Comet_SetPlayerPos(
            player,
            (f32)buildings[gArenaWork_0032].pos_x,
            0.0f,
            (f32)buildings[gArenaWork_0032].pos_z
        );
        player->yaw = BH_COMET_PLAYER_YAW_FINAL;
        gCometData_0061 = 0;
        Comet_RegisterOverlayHook(Comet_Task_026);
        gArenaWork_0031 &= (s32)BH_COMET_FLAG_CLEAR_20;
        AlienHarvesters_038();
        return 1;
    }

    switch ((u16)seq->phase) {
    case BH_COMET_SEQ_PHASE_INIT: {
        u8 alpha_idx;
        BhCometBuilding *bld;

        if (seq->timer == 0) {
            Audio_SetMusicTrack(0);
        }
        gArenaWork_0030 = Comet_PtrToAddr(&buildings[WeaponsAnd_032()]);
        alpha_idx = WeaponsAnd_032();
        gArenaWork_0032 = alpha_idx;
        osSyncPrintf("alpha : %d\n", (u32)alpha_idx);

        gArenaWork_0033 = 0;
        gArenaWork_0034 = 0U;
        gArenaWork_0035 = 0;
        gBhState_0038 = (s32)gArenaWork_0032 * 0x10;
        gArenaWork_0026 = 0;
        gBhConstFlt_0151 = 0.0f;
        player->angle_0E = BH_COMET_PLAYER_PITCH_RESET;
        Comet_SetPlayerPos(
            player,
            (f32)buildings[gArenaWork_0032].pos_x,
            0.0f,
            (f32)buildings[gArenaWork_0032].pos_z
        );

        seq->timer = 0;
        fx_slots->slot_01 = BH_COMET_SLOT_INVALID_U8;
        gArenaWork_0029 = BH_COMET_SLOT_INVALID_U8;
        fx_slots->slot_00 = BH_COMET_SLOT_INVALID_U8;
        seq->phase = (s16)(seq->phase + 1);
        gArenaWork_0034 = BH_COMET_FALL_ALT_INIT;
        gCometFlt_0004 = BH_COMET_FALL_SPEED_INIT;

        bld = &buildings[gArenaWork_0032];
        fx_slots->slot_00 = HudAnd_049(bld->pos_x, bld->pos_y, (s16)(bld->pos_z - 0x64), 0, -0x23, 0);
        bld = &buildings[gArenaWork_0032];
        fx_slots->slot_01 = HudAnd_049((s16)(bld->pos_x + 0x78), bld->pos_y, (s16)(bld->pos_z + 0x50), 0, -0x23, 0);
        bld = &buildings[gArenaWork_0032];
        gArenaWork_0029 = HudAnd_049((s16)(bld->pos_x - 0x78), bld->pos_y, (s16)(bld->pos_z + 0x50), 0, -0x23, 0);

        seq->timer = (s16)(seq->timer + 1);
        if (seq->timer >= 2) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        return 0;
    }

    case BH_COMET_SEQ_PHASE_DESCENT: {
        f32 next_alt = (f32)gArenaWork_0034 - gCometFlt_0004;
        s32 next_alt_i = (next_alt < 0.0f) ? -1 : (s32)next_alt;
        u32 next_alt_u16 = (u32)next_alt_i & BH_COMET_ANGLE_MASK_U16;
        void *harv_raw = &gBhState_0011;
        s16 *harv_pos = harv_raw;
        BhCometBuilding *bld;
        s16 y_elev;

        if ((next_alt_u16 >= BH_COMET_FALL_ALT_LIMIT) || (next_alt_u16 == 0U)) {
            gArenaWork_0034 = 0U;
            gCometFlt_0004 = 0.0f;
        } else {
            gArenaWork_0034 = (u16)next_alt_i;
            gCometFlt_0004 = (f32)((f64)gCometFlt_0004 - BH_COMET_FALL_DECEL);
        }

        if (seq->timer == 0x3D) {
            bld = &buildings[gArenaWork_0032];
            WaveAnd_046(bld->pos_x, bld->pos_y, bld->pos_z, 3.0f);
        }

        y_elev = (s16)(gArenaWork_0034 * 4U);
        bld = &buildings[gArenaWork_0032];
        HudAnd_050(bld->pos_x, (s16)(bld->pos_y + y_elev), (s16)(bld->pos_z - 0x64), fx_slots->slot_00);
        bld = &buildings[gArenaWork_0032];
        HudAnd_050((s16)(bld->pos_x + 0x78), (s16)(bld->pos_y + y_elev), (s16)(bld->pos_z + 0x50), fx_slots->slot_01);
        bld = &buildings[gArenaWork_0032];
        HudAnd_050((s16)(bld->pos_x - 0x78), (s16)(bld->pos_y + y_elev), (s16)(bld->pos_z + 0x50), gArenaWork_0029);

        AlienHarvesters_113(harv_pos, BH_COMET_HARVESTER_TARGET_Y);
        seq->timer = (s16)(seq->timer + 1);
        if (seq->timer >= 0x79) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        return 0;
    }

    case BH_COMET_SEQ_PHASE_PRE_IMPACT:
        if (seq->timer == 0) {
            AlienHarvesters_137(0);
            HudAnd_051((s8)fx_slots->slot_00);
            HudAnd_051((s8)fx_slots->slot_01);
            HudAnd_051((s8)gArenaWork_0029);
            gBhConstFlt_0151 = 0.0f;
            gBhState_0038 = -1;
        }
        HudAnd_012(
            BH_COMET_IMPACT_CENTER_X,
            BH_COMET_IMPACT_PRE_Y,
            BH_COMET_IMPACT_CENTER_Z,
            0x190U,
            0x14U,
            5U,
            2U
        );
        seq->timer = (s16)(seq->timer + 1);
        if (seq->timer >= 0x33) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        return 0;

    case BH_COMET_SEQ_PHASE_IMPACT: {
        void *target_raw = Comet_AddrToPtr(gArenaWork_0030);
        BhCometBuilding *target_bld = target_raw;
        s16 bx = target_bld->pos_x;
        s16 bz = target_bld->pos_z;
        s16 tick = seq->timer;

        burst_y = (s16)(target_bld->pos_y + (gArenaWork_0034 * 4U));
        HudAnd_012(
            BH_COMET_IMPACT_CENTER_X,
            BH_COMET_IMPACT_PRE_Y,
            BH_COMET_IMPACT_CENTER_Z,
            0x190U,
            0x14U,
            5U,
            2U
        );

        if ((tick % 18) == 0) {
            Vec3s pos_vec;
            u8 color[3];

            HudAnd_070(bx, burst_y, bz, 0x3E8, 0xFAU, 0x64U, 0x14U);
            DestructiblesAnd_031(bx, (s16)(burst_y + 0x1E), bz, 0x0A, 2);
            DestructiblesAnd_031(bx, (s16)(burst_y + 0x1E), bz, 0x0D, 1);

            pos_vec.x = bx;
            pos_vec.y = burst_y;
            pos_vec.z = bz;
            color[0] = 0xFAU;
            color[1] = 0x64U;
            color[2] = 0x14U;
            PlayerControl_024(&pos_vec.x, 0x1E, 0x1F4, 0xFFU, color, 0x50, 0x0A, 0U);
        }
        if (tick == 0x30) {
            DestructiblesAnd_036(bx, burst_y, bz, 0x190, 0U, &palette);
        }

        seq->timer = (s16)(tick + 1);
        if (tick >= 0x33) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        return 0;
    }

    case BH_COMET_SEQ_PHASE_TELEPORT: {
        void *target_raw = Comet_AddrToPtr(gArenaWork_0030);
        BhCometBuilding *target_bld = target_raw;
        s16 bx = target_bld->pos_x;
        s16 bz = target_bld->pos_z;
        s16 tick;

        target_bld->pos_y = BH_COMET_ALPHA_Y_RESET;
        target_bld->pos_x = (s16)(target_bld->pos_x + BH_COMET_TELEPORT_X_SHIFT);
        tick = seq->timer;

        if (tick == 0) {
            void *cam_raw = Comet_AddrToPtr(gGameData_0007);
            BhCometCameraState *cam = cam_raw;
            Vec3s pos_vec;
            u8 color[3];

            VehiclePhysics_114(bx, bz);
            AlienHarvesters_133(0, BH_COMET_HARV_133_PARAM);
            cam->slot_0A = 0;
            player->yaw = BH_COMET_PLAYER_YAW_FINAL;

            DestructiblesAnd_031(BH_COMET_IMPACT_CENTER_X, BH_COMET_IMPACT_CENTER_Y, BH_COMET_IMPACT_CENTER_Z, 0x0D, 2);
            DestructiblesAnd_031(BH_COMET_IMPACT_CENTER_X, BH_COMET_IMPACT_CENTER_Y, BH_COMET_IMPACT_CENTER_Z, 0x0F, 1);

            pos_vec.x = bx;
            pos_vec.y = burst_y;
            pos_vec.z = bz;
            color[0] = 0xFAU;
            color[1] = 0x64U;
            color[2] = 0x14U;
            PlayerControl_024(&pos_vec.x, 0x1E, 0x1F4, 0xFFU, color, 0x50, 0x0A, 0U);
            DestructiblesAnd_067(BH_COMET_FLASH_ALPHA_MAX);
        }

        seq->timer = (s16)(tick + 1);
        if (tick > 0) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        return 0;
    }

    case BH_COMET_SEQ_PHASE_RING_BURST: {
        s16 i;

        if (seq->timer < 5) {
            DestructiblesAnd_067((BH_COMET_FLASH_ALPHA_MAX - (seq->timer * BH_COMET_FLASH_STEP_SEQ)) & BH_COMET_FLASH_ALPHA_MAX);
        }

        for (i = 0; i < BH_COMET_RING_COUNT; i++) {
            if (seq->timer == 0) {
                fx_ids[i] = (u8)HudAnd_149(BH_COMET_IMPACT_CENTER_X, BH_COMET_IMPACT_CENTER_Y, BH_COMET_IMPACT_CENTER_Z, 1);
            } else {
                u16 angle = (u16)(i * BH_COMET_RING_ANGLE_STEP);
                f64 radius = (f64)(seq->timer * BH_COMET_RING_RADIUS_STEP);
                s16 off_x = (s16)(s32)(Comet_CosNorm(angle) * radius);
                s16 off_z = (s16)(s32)(Comet_SinNorm(angle) * radius);

                HudAnd_137(
                    (s16)(off_x + BH_COMET_IMPACT_CENTER_X),
                    BH_COMET_IMPACT_CENTER_Y,
                    (s16)(off_z + BH_COMET_IMPACT_CENTER_Z),
                    (s16)fx_ids[i]
                );
            }
        }

        seq->timer = (s16)(seq->timer + 1);
        if (seq->timer >= 0x29) {
            seq->timer = 0;
            seq->phase = (s16)(seq->phase + 1);
        }
        return 0;
    }

    case BH_COMET_SEQ_PHASE_FINISH: {
        s16 i;

        for (i = 0; i < BH_COMET_RING_COUNT; i++) {
            HudAnd_139((s16)fx_ids[i]);
        }
        gArenaWork_0032 = BH_COMET_SLOT_INVALID_U8;
        return 1;
    }

    default:
        return 0;
    }
}

void Comet_Task_029(void) {
    if (gBhState_0039 == 2U) {
        return;
    }

    if ((Render_Routine_013(0x5C, 0x1F, 0x0E) != 0) && ((s32)gBhState_0005 <= 0)) {
        World_Routine_007(BH_COMET_OBJ_STAGE_1);
    }
    if ((Render_Routine_013(-0x14, 0x52, 4) != 0) && ((s32)gBhState_0005 < BH_COMET_OBJ_STAGE_2)) {
        World_Routine_007(BH_COMET_OBJ_STAGE_2);
    }
    if ((Render_Routine_013(0x2B, 0, 6) != 0) && ((s32)gBhState_0005 < BH_COMET_OBJ_STAGE_3)) {
        World_Routine_007(BH_COMET_OBJ_STAGE_3);
    }
    if ((Comet_TestWorldBit(0, BH_COMET_OBJ4_BIT) != 0) && ((s32)gBhState_0005 < BH_COMET_OBJ_STAGE_4)) {
        World_Routine_007(BH_COMET_OBJ_STAGE_4);
    }
    if ((Comet_TestWorldBit(0, BH_COMET_OBJ5_BIT_0) != 0) &&
        (Comet_TestWorldBit(0, BH_COMET_OBJ5_BIT_1) != 0) &&
        (Comet_TestWorldBit(0, BH_COMET_OBJ5_BIT_2) != 0) &&
        (Comet_TestWorldBit(0, BH_COMET_OBJ5_BIT_3) != 0) &&
        ((s32)gBhState_0005 < BH_COMET_OBJ_STAGE_5)) {
        World_Routine_007(BH_COMET_OBJ_STAGE_5);
    }
    if ((Comet_TestWorldBit(0, BH_COMET_OBJ6_BIT) != 0) && ((s32)gBhState_0005 < BH_COMET_OBJ_STAGE_6)) {
        World_Routine_007(BH_COMET_OBJ_STAGE_6);
    }
}

void Comet_Task_030(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraCometOpsBhCometActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    EraCometOpsBhCometPart *parts = parts_raw;
    EraCometOpsBhCometPlayer *player = Comet_GetPlayer();
    EraCometOpsBhCometActor *actor = &actors[actor_idx];
    s16 part_idx = (s16)parts[actor->root_part_idx].child_c;
    EraCometOpsBhCometPart *part = &parts[part_idx];
    s32 world_x;
    s32 world_y;
    s32 world_z;
    s16 dist;
    s16 aim_yaw;
    s16 target_yaw;
    s32 yaw_err;
    s32 abs_err;
    s32 in_arc = 0;

    CameraAnd_037(actor_idx, part_idx, BH_COMET_QUARTER_TURN);
    part->pos_y = (s16)(s32)(Comet_SinNorm((u16)(gBhState_0017 * 0x3E8U)) * 10.0);
    part->yaw_0A = (u16)(s16)(-actor->age_counter);
    part->rot_08 = (u16)(s16)(s32)(Comet_SinNorm((u16)(gBhState_0017 * 0x5DCU)) * 1300.0);

    WeaponsAnd_070(&actor->pos_x, part->pos_x, part->pos_y, part->pos_z, &world_x, &world_y, &world_z);
    dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
    aim_yaw = (s16)(-BH_COMET_QUARTER_TURN - ((s16)part->yaw_06 - actor->yaw));
    target_yaw = Core_Routine_035((f32)(player->pos_x - world_x), (f32)(player->pos_z - world_z));

    yaw_err = (s32)target_yaw - (s32)aim_yaw;
    abs_err = ((BH_COMET_QUARTER_TURN - yaw_err) < (yaw_err - BH_COMET_QUARTER_TURN))
        ? (yaw_err - BH_COMET_QUARTER_TURN)
        : (BH_COMET_QUARTER_TURN - yaw_err);
    if (abs_err < BH_COMET_ARC_HALF_WIDTH) {
        in_arc = 1;
    }

    if ((dist < BH_COMET_TURRET_RANGE_MAX) && (in_arc != 0)) {
        if (CameraAnd_046(actor_idx, 0, 0x14U) != 0) {
            f32 dir_x;
            f32 dir_z;
            Vec3s hit_pos;
            u8 color[3];

            actor->init_flag = (s8)(actor->init_flag + 1);
            if (actor->init_flag == 3) {
                actor->cooldown = BH_COMET_TURRET_COOLDOWN_3;
                actor->init_flag = 0;
            } else {
                actor->cooldown = BH_COMET_TURRET_COOLDOWN_NORM;
            }
            actor->age_counter = BH_COMET_TURRET_PITCH_CLAMP;

            dir_x = (f32)(-Comet_SinNorm((u16)aim_yaw));
            dir_z = (f32)Comet_CosNorm((u16)aim_yaw);
            DestructiblesAnd_027(
                (s16)(s32)((f32)world_x + (dir_x * 80.0f)),
                (s16)world_y,
                (s16)(s32)((f32)world_z + (dir_z * 80.0f)),
                0xC8U
            );

            hit_pos.x = actor->pos_x;
            hit_pos.z = actor->pos_z;
            color[0] = 0xFFU;
            color[1] = 0xFFU;
            color[2] = 0xFFU;
            TerrainCollision_112(&hit_pos.x, color, 0xC8, 5);
        }
    } else {
        actor->cooldown = BH_COMET_TURRET_COOLDOWN_IDLE;
        actor->init_flag = 0;
    }

    if ((actor->flags & BH_COMET_FLAG_BIT_31) != 0U) {
        s16 next_recoil = (s16)(actor->age_counter + 0x1000);

        actor->age_counter = (next_recoil >= (BH_COMET_TURRET_PITCH_CLAMP + 1))
            ? BH_COMET_TURRET_PITCH_CLAMP
            : next_recoil;
    }

    if (actor->cooldown == BH_COMET_TURRET_BEAM_TICK) {
        HudAnd_012((s16)world_x, (s16)(world_y - 0x0A), (s16)world_z, 0xB4U, 0x1EU, 0x32U, 0x28U);
        HudAnd_078((s16)world_x, (s16)world_y, (s16)world_z, (s16)world_x, (s16)world_y, (s16)world_z, 0x1E);
    }

    if (actor->age_counter != 0) {
        actor->age_counter = (s16)(actor->age_counter - BH_COMET_TURRET_PITCH_STEP);
    }
    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Comet_Task_031(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraCometOpsBhCometActor *actors = actors_raw;
    EraCometOpsBhCometPlayer *player = Comet_GetPlayer();
    EraCometOpsBhCometActor *actor = &actors[actor_idx];

    if ((CameraAnd_012(&player->pos_x, &actor->pos_x) < 0x1388) && (CameraAnd_014(actor_idx, 0x8000U) != 0)) {
        if (CameraAnd_046(actor_idx, 0, 0x14U) != 0) {
            actor->init_flag = (s8)(actor->init_flag + 1);
            if (actor->init_flag == 3) {
                actor->cooldown = BH_COMET_TURRET_COOLDOWN_3;
                actor->init_flag = 0;
            } else {
                actor->cooldown = BH_COMET_TURRET_COOLDOWN_NORM;
            }
        }
    } else {
        WorldGrid_052((s32)actor_idx);
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }
}

void Comet_Task_032(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraCometOpsBhCometActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    EraCometOpsBhCometPart *parts = parts_raw;
    void *aux_raw = &gArenaWork_0010;
    BhCometAuxWork *aux_table = aux_raw;
    EraCometOpsBhCometActor *actor = &actors[actor_idx];
    s16 part_idx = (s16)parts[actor->root_part_idx].child_c;
    EraCometOpsBhCometPart *part;

    if ((actor->flags & BH_COMET_FLAG_BIT_20) == 0U) {
        actor->age_counter = 0x2D;
        HudAnd_070(
            actor->pos_x,
            (s16)(actor->pos_y + 0x64),
            actor->pos_z,
            (s32)(u16)(aux_table[actor->aux_idx].slot_0C * 5),
            0xFFU,
            0xFFU,
            0xFFU
        );
        return;
    }

    part = &parts[part_idx];
    if (part->pos_y >= -0x36) {
        part->pos_y = (s16)((part->pos_y + (actor->age_counter * 2)) - 0x5A);
    }

    if ((actor->age_counter == 0x28) && ((gBhConst_0001 & 3) != 0)) {
        HudAnd_033(
            actor->pos_x,
            (s16)(actor->pos_y + 0x46),
            actor->pos_z,
            0,
            1,
            0,
            0x46U,
            0x0AU,
            0x0CU,
            0x80U,
            0U,
            (u8)(0xB4 - (Core_Routine_037() % 80)),
            0x32U,
            0xFFU
        );
    }

    if (actor->age_counter == 1) {
        HudAnd_070(
            actor->pos_x,
            (s16)(actor->pos_y + 0x64),
            actor->pos_z,
            (s32)(u16)(aux_table[actor->aux_idx].slot_0C * 0x0A),
            0xFFU,
            0xFFU,
            0xFFU
        );
        CameraAnd_066(actor_idx, part_idx, part->pos_x, part->pos_y, part->pos_z, 0, 0x1E, 0);
    }
}

void Comet_Task_033(u8 actor_idx, s16 part_id) {
    void *actors_raw = &gBhState_0007;
    EraCometOpsBhCometActor *actors = actors_raw;
    EraCometOpsBhCometActor *actor = &actors[actor_idx];

    if ((actor->flags & BH_COMET_FLAG_BIT_13) != 0U) {
        s16 local_part = part_id;

        if ((u8)WorldGrid_075(actor_idx, 1U, 2, &local_part, &gCometData_0014) == BH_COMET_GRID_SEQ_DONE) {
            actor->flags &= ~BH_COMET_FLAG_BIT_13;
        }
    }
}

void Comet_Task_034(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraCometOpsBhCometActor *actors = actors_raw;
    void *parts_raw = &gArenaWork_0002;
    EraCometOpsBhCometPart *parts = parts_raw;
    void *aux_raw = &gArenaWork_0010;
    BhCometAuxWork *aux_table = aux_raw;
    EraCometOpsBhCometPlayer *player = Comet_GetPlayer();
    EraCometOpsBhCometActor *actor = &actors[actor_idx];
    BhCometAuxWork *aux = &aux_table[actor->aux_idx];
    s8 part_c = parts[actor->root_part_idx].child_c;
    EraCometOpsBhCometPart *part = &parts[part_c];
    s16 sub_part_d = (s16)part->child_d;
    s32 spin_step = ((s32)aux->slot_40 >> 5) * 0x4B;
    s32 dist;
    f32 speed_ratio;
    s32 ground_y;
    s32 accel;
    s16 abs_tilt;

    SceneAnd_056(actor_idx, 0x1F4, 0x1388);
    dist = (s32)CameraAnd_012(&actor->pos_x, &player->pos_x);
    speed_ratio = (f32)actor->speed_12 / (f32)aux->slot_40;
    ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;

    if (ground_y < (actor->pos_y - aux->slot_58)) {
        actor->flags |= BH_COMET_FLAG_BIT_30;
        part->yaw_0A = (u16)(part->yaw_0A + (u16)(spin_step * 2));
    } else {
        f32 next_yaw = (f32)(u32)part->yaw_0A + (speed_ratio * (f32)spin_step);

        part->yaw_0A = (next_yaw < 0.0f) ? BH_COMET_ANGLE_MASK_U16 : (u16)(s32)next_yaw;
        actor->flags &= ~BH_COMET_FLAG_BIT_30;
        actor->slot_10 = 0;
    }

    accel = (s32)((((f32)(actor->speed_12 - actor->age_counter) / (f32)aux->slot_40) * 5000.0f) * 2.0f);
    if ((accel == 0) || (actor->speed_12 >= (aux->slot_40 - (aux->slot_3E * 2)))) {
        if (actor->slot_0A > 0) {
            s16 next_tilt = (s16)(actor->slot_0A - BH_COMET_TILT_STEP);

            actor->slot_0A = (next_tilt < 0) ? 0 : next_tilt;
        }
        if (actor->slot_0A < 0) {
            s16 next_tilt = (s16)(actor->slot_0A + BH_COMET_TILT_STEP);

            actor->slot_0A = (next_tilt > 0) ? 0 : next_tilt;
        }
    } else {
        actor->slot_0A = (s16)(actor->slot_0A - accel);
    }

    if (actor->slot_0A < BH_COMET_TILT_MIN) {
        actor->slot_0A = BH_COMET_TILT_MIN;
    }
    if (actor->slot_0A >= BH_COMET_TILT_MAX) {
        actor->slot_0A = BH_COMET_TILT_MAX;
    }

    actor->age_counter = actor->speed_12;
    if (((actor->slot_08 != 0) || (actor->slot_0A < BH_COMET_TILT_ACTIVE_MIN) || (actor->slot_0A >= BH_COMET_TILT_ACTIVE_MAX)) &&
        (accel != 0) && (actor->pos_y == (s16)ground_y) && ((gBhState_0017 & 1U) == 0U)) {
        u16 dir_angle = (u16)((actor->yaw - BH_COMET_QUARTER_TURN) & BH_COMET_ANGLE_MASK_U16);
        f32 dir_x;
        f32 dir_z;
        s32 rand_val;
        f32 scale_f;
        u8 scale_u8;

        abs_tilt = (actor->slot_0A < 0) ? (s16)(-actor->slot_0A) : actor->slot_0A;
        if (accel > 0) {
            dir_x = (f32)Comet_SinNorm(dir_angle);
            dir_z = (f32)(-Comet_CosNorm(dir_angle));
        } else {
            dir_x = (f32)(-Comet_CosNorm(dir_angle));
            dir_z = (f32)Comet_SinNorm(dir_angle);
        }

        rand_val = Core_Routine_037();
        scale_f = (((f32)abs_tilt / 8000.0f) * 120.0f) + 40.0f;
        scale_u8 = (scale_f < 0.0f) ? 0xFFU : (u8)(s32)scale_f;

        HudAnd_011(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (s8)(s32)(dir_x * 64.0f),
            0x7F,
            (s8)(s32)(dir_z * 64.0f),
            scale_u8,
            0x32U,
            6U,
            2U,
            0xFFU,
            0xFFU,
            (u8)((rand_val % 155) + 0x64)
        );
    }

    if (actor->slot_0A < 0) {
        WaveAnd_062(actor_idx, BH_COMET_SFX_ENGINE_REV_LOW);
    } else if (actor->slot_0A > 0) {
        WaveAnd_062(actor_idx, BH_COMET_SFX_ENGINE_REV_HIGH);
    } else {
        WaveAnd_062(actor_idx, BH_COMET_SFX_ENGINE_IDLE);
    }

    if (((actor->slot_47 & BH_COMET_SLOT47_BIT_0) == 0U) && ((actor->flags & BH_COMET_FLAG_MASK_12_14) == 0U)) {
        if (dist >= BH_COMET_DIST_FAR) {
            actor->flags = (actor->flags | BH_COMET_FLAG_BIT_08) & ~BH_COMET_FLAG_MASK_NEAR_CLR;
        } else if (dist >= BH_COMET_DIST_MID) {
            if ((CameraAnd_014(actor_idx, BH_COMET_FLAG_BIT_11) != 0) && ((actor->flags & BH_COMET_FLAG_BIT_15) == 0U)) {
                actor->flags = (actor->flags | BH_COMET_FLAG_BIT_12) & ~BH_COMET_FLAG_MASK_MID_CLR;
            } else {
                actor->flags = (actor->flags | BH_COMET_FLAG_BIT_11) & BH_COMET_FLAG_CLEAR_COMBAT;
                if (actor->timer_26 == 0U) {
                    actor->timer_26 = 0x64U;
                }
            }
        } else {
            actor->flags = (actor->flags | BH_COMET_FLAG_MASK_COMBAT) & ~BH_COMET_FLAG_BIT_11;
        }
    }

    if ((actor->flags & BH_COMET_FLAG_BIT_12) != 0U) {
        if (CameraAnd_014(actor_idx, BH_COMET_FLAG_BIT_11) == 0) {
            actor->flags &= ~BH_COMET_FLAG_BIT_12;
            actor->timer_26 = 0x64U;
        } else {
            actor->speed_12 = (s16)(actor->speed_12 - (aux->slot_3E * 2));
            if (actor->speed_12 < 0) {
                actor->speed_12 = 0;
            }
        }
    } else if ((actor->timer_26 == 1U) || ((actor->flags & BH_COMET_FLAG_BIT_31) != 0U)) {
        if ((actor->flags & BH_COMET_FLAG_BIT_15) == 0U) {
            actor->flags = ((actor->flags | BH_COMET_FLAG_BIT_04 | BH_COMET_FLAG_MASK_COMBAT) & ~BH_COMET_FLAG_BIT_11);
            actor->init_flag = 0x50;
        }
    }

    if ((actor->flags & BH_COMET_FLAG_BIT_14) == 0U) {
        WorldGrid_058(actor_idx);
        if (((dist < BH_COMET_DIST_CLOSE) && (CameraAnd_014(actor_idx, 0x7FEU) != 0)) ||
            (((actor->slot_47 & BH_COMET_SLOT47_MASK_1_3) != 0U) && (actor->speed_12 > 0))) {
            actor->flags = ((actor->flags | BH_COMET_FLAG_MASK_14_15 | BH_COMET_FLAG_BIT_04) & ~BH_COMET_FLAG_MASK_COMBAT);
            actor->init_flag = 0x19;
            if (actor->speed_12 > 0) {
                actor->speed_12 = 0;
            }
        }
    } else {
        s16 min_rev = (s16)(-aux->slot_40);

        WorldGrid_060(actor_idx, &actor->base_yaw);
        actor->speed_12 = (s16)(actor->speed_12 - aux->slot_3E);
        if (actor->speed_12 < min_rev) {
            actor->speed_12 = min_rev;
        }
        if (((actor->slot_47 & BH_COMET_SLOT47_MASK_1_3) != 0U) || (actor->init_flag == 0)) {
            actor->flags = (actor->flags & ~BH_COMET_FLAG_BIT_14) | BH_COMET_FLAG_BIT_15;
        }
    }

    if (((actor->flags & BH_COMET_FLAG_BIT_12) != 0U) ||
        ((CameraAnd_014(actor_idx, BH_COMET_FLAG_BIT_11) != 0) && (dist < BH_COMET_DIST_FIRE_MAX))) {
        abs_tilt = (actor->slot_0A < 0) ? (s16)(-actor->slot_0A) : actor->slot_0A;
        if (abs_tilt < 0x3E9) {
            if (CameraAnd_046(actor_idx, 0, 0x19U) != 0) {
                actor->anim_step = 0U;
                actor->flags |= BH_COMET_FLAG_BIT_13;
            } else if (actor->cooldown == 0) {
                actor->init_flag = 0x19;
                actor->flags = ((actor->flags | BH_COMET_FLAG_MASK_14_15 | BH_COMET_FLAG_BIT_04) & ~BH_COMET_FLAG_MASK_COMBAT);
            }
        }
    } else if (actor->timer_26 != 0U) {
        actor->timer_26 = (u8)(actor->timer_26 - 1U);
    }

    Comet_Task_033(actor_idx, sub_part_d);
    if ((actor->slot_1C < ((s32)aux->slot_3A / 4)) && ((gBhState_0017 % 5U) == 0U)) {
        DestructiblesAnd_028(actor->pos_x, actor->pos_y, actor->pos_z, 0x50, 8, 8, 0x1EU, 0xFFU, 0U, 0U, 0U);
    }

    if (actor->init_flag != 0) {
        actor->init_flag = (s8)(actor->init_flag - 1);
    } else {
        actor->flags &= ~BH_COMET_FLAG_BIT_04;
    }

    if (actor->cooldown != 0) {
        actor->cooldown = (s16)(actor->cooldown - 1);
    }

    if (actor->phase_timer >= 0x1F) {
        CameraAnd_064(&actor->pos_x);
    }

    if ((actor->slot_47 & BH_COMET_SLOT47_BIT_3) != 0U) {
        actor->phase_timer = (s8)(actor->phase_timer + 1);
    } else {
        actor->phase_timer = 0;
    }
}

void Comet_Task_035(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraCometOpsBhCometActor *actors = actors_raw;
    EraCometOpsBhCometActor *actor = &actors[actor_idx];

    actor->flags = (actor->flags & ~BH_COMET_FLAG_MASK_RESET_35) | BH_COMET_FLAG_BIT_08;
    actor->slot_47 = (u8)(actor->slot_47 & ~BH_COMET_SLOT47_BIT_0);
    CameraAnd_047(actor_idx);
    WaveAnd_062(actor_idx, BH_COMET_SFX_ENGINE_IDLE);
}
