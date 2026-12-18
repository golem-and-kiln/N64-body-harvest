/* Core gameplay initialization, frame timer tracking, world bounds checks, fog/scissor setup, and scene render pass orchestration. */
#include "game_api.h"
#include "core/game_loop_and_mode_core.h"

STATIC_ASSERT(sizeof(BhGameLoopGfxCmd) == 8, "BhGameLoopGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhGameLoopWarpPoint) == 8, "BhGameLoopWarpPoint must be 8 bytes");
STATIC_ASSERT(sizeof(BhGameLoopEraProgress) == 8, "BhGameLoopEraProgress must be 8 bytes");
STATIC_ASSERT(sizeof(BhGameLoopPlayerState) == 0x44, "BhGameLoopPlayerState must be 0x44 bytes");
STATIC_ASSERT(offsetof(BhGameLoopPlayerState, score) == 0x30, "BhGameLoopPlayerState.score must be at 0x30");
STATIC_ASSERT(offsetof(BhGameLoopPlayerState, vehicle_ptr) == 0x38, "BhGameLoopPlayerState.vehicle_ptr must be at 0x38");

/* Converts a 32-bit guest virtual address integer into an opaque pointer without plain casts. */
static void *GameLoop_PtrFromAddr(u32 addr) {
    BhGameLoopAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Extracts a 32-bit guest virtual address integer from an opaque pointer without plain casts. */
static u32 GameLoop_AddrFromPtr(void *ptr) {
    BhGameLoopAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the physical KSEG0-masked address of a pointer for RSP/RDP display list commands. */
static u32 GameLoop_PhysFromPtr(void *ptr) {
    return GameLoop_AddrFromPtr(ptr) & BH_GAMELOOP_K0_PHYS_MASK;
}

/* Appends one 64-bit RSP/RDP command pair to the global display list buffer and returns its pointer. */
static void *GameLoop_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = GameLoop_PtrFromAddr(gBhState_0023);
    BhGameLoopGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhGameLoopGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
    return cmd_raw;
}

/* Logs a stage completion diagnostic string when render profiling flag 0x30 is active. */
static void GameLoop_DebugStage(const char *msg) {
    if (gBhState_0025 == BH_GAMELOOP_DEBUG_LOG_FLAG) {
        osSyncPrintf("%s", msg);
    }
}

s32 GameLoop_001(s32 op) {
    if (op == BH_GAMELOOP_OP_7) {
        GameLoop_016();
    } else if (op == BH_GAMELOOP_OP_8) {
        GameLoop_016();
        gBhState_0056 = 1;
    }
    return 0;
}

void GameLoop_002(s16 mode) {
    u32 cur_count = osGetCount();
    u32 prev_count;
    u64 clock_rate;
    u32 elapsed_usec;

    switch ((BhGameLoopTimerMode)mode) {
    case BH_GAMELOOP_TIMER_SYNC:
        prev_count = cur_count;
        break;
    case BH_GAMELOOP_TIMER_RESET:
        prev_count = cur_count;
        gBhState_0206 = 0U;
        break;
    case BH_GAMELOOP_TIMER_CONTINUE:
    default:
        prev_count = gArenaWork_0164;
        break;
    }

    if (cur_count < prev_count) {
        prev_count += 1U;
    }

    gArenaWork_0164 = prev_count;
    clock_rate = ((u64)gBhConst_0140 << 32) | (u64)gBhConst_0141;
    elapsed_usec = (u32)(((u64)(cur_count - prev_count) * BH_GAMELOOP_USEC_PER_SEC) / clock_rate);

    if (gBhState_0068 == BH_GAMELOOP_MODE_GAMEPLAY) {
        gBhState_0206 += elapsed_usec / BH_GAMELOOP_USEC_PER_MSEC;
    }
    gArenaWork_0164 = cur_count;
}

s32 GameLoop_003(s16 pos_x, s16 pos_z) {
    return (pos_x >= (gArenaWork_0159 - BH_GAMELOOP_BOUNDS_MIN_X_PAD)) &&
           (pos_z >= (gArenaWork_0160 - BH_GAMELOOP_BOUNDS_MIN_Z_PAD)) &&
           (pos_x <= (gArenaWork_0159 + BH_GAMELOOP_BOUNDS_MAX_PAD)) &&
           (pos_z <= (gArenaWork_0160 + BH_GAMELOOP_BOUNDS_MAX_PAD));
}

void GameLoop_004(void *obj_ptr) {
    const BhGameLoopDispatchObj *obj = obj_ptr;

    GameLoop_079((s16)obj->slot_09);
}

void GameLoop_005(void) {
    void *warp_era1_raw = &gBhConst_0215;
    const BhGameLoopWarpPoint *warp_era1 = warp_era1_raw;
    void *start_raw = &gArenaWork_0106;
    BhGameLoopStartInfo *start_info = start_raw;
    void *player_state_raw = &gBhState_0213;
    BhGameLoopPlayerState *player_state = player_state_raw;
    void *tile_map_raw = &gArenaWork_0088;
    u16 *tile_map = tile_map_raw;
    void *player_view_raw;
    BhGameLoopPlayerView *player_view;
    const BhGameLoopWarpPoint *warp_entry;
    s32 warp_num;
    s16 warp_tile_x;
    s16 warp_tile_z;
    s16 warp_yaw;
    s16 spawn_x;
    s16 spawn_z;
    f32 spawn_x_f;
    f32 spawn_z_f;
    s16 cos_pitch_x;
    s16 cos_pitch_z;

    Audio_Routine_070();
    osSyncPrintf("WarpPointNumber = %d\n", gBhState_0027);

    if ((gBhState_0026 == 0) || (gBhState_0004 == BH_GAMELOOP_ERA_COMET)) {
        warp_num = gBhState_0027;
        gBhState_0051 = 0;
    } else {
        warp_num = gBhState_0027;
        gBhState_0051 = warp_num - 1;
    }

    warp_entry = &warp_era1[((gBhState_0004 - 1) * BH_GAMELOOP_WARPS_PER_ERA) + warp_num];

    if (warp_num == BH_GAMELOOP_WARP_SPECIAL) {
        void *inv_raw = &gBhState_0172;
        u8 *inventory = inv_raw;
        s32 i;

        gBhState_0051 = (s32)warp_entry->stage_index;
        inventory[0] = BH_GAMELOOP_INV_SLOT0_INIT;
        for (i = 1; i < BH_GAMELOOP_INVENTORY_COUNT; i++) {
            inventory[i] = 0U;
        }
    }

    warp_tile_x = warp_entry->tile_x;
    warp_tile_z = warp_entry->tile_z;
    warp_yaw = warp_entry->yaw;

    gArenaWork_0128 = BH_GAMELOOP_AREA_BOUND_MIN;
    gArenaWork_0126 = BH_GAMELOOP_AREA_BOUND_MAX;
    gArenaWork_0129 = BH_GAMELOOP_AREA_BOUND_MIN;
    gArenaWork_0127 = BH_GAMELOOP_AREA_BOUND_MAX;

    spawn_x = (s16)(warp_tile_x << 8);
    spawn_z = (s16)(warp_tile_z << 8);

    gBhState_0214 = GameLoop_AddrFromPtr(&gBhState_0213);
    start_info->tile_x = warp_tile_x;
    start_info->tile_z = warp_tile_z;
    start_info->yaw = warp_yaw;

    gBhState_0067 = 1;
    gBhState_0017 = 0U;
    player_state->score = 0;
    gBhState_0180 = 0;

    if (gBhState_0026 > 0) {
        void *eras_raw = &gBhState_0207;
        const BhGameLoopEraProgress *eras = eras_raw;
        const BhGameLoopEraProgress *era_stats = &eras[gBhState_0004 - 1];

        gBhState_0017 = (u32)era_stats->time_seconds;
        player_state->score = era_stats->score;
        gBhState_0180 = (s16)era_stats->humans_saved;
    }

    if ((gBhState_0210 & BH_GAMELOOP_FLAG_EASY_REQ) != 0U) {
        osSyncPrintf("Easy mode activated\n");
        gBhState_0210 |= BH_GAMELOOP_FLAG_EASY_ACTIVE;
    } else {
        osSyncPrintf("Easy mode disactivated\n");
        gBhState_0210 &= (u8)(~BH_GAMELOOP_FLAG_EASY_ACTIVE);
    }

    if ((gBhState_0210 & BH_GAMELOOP_FLAG_EASY_ACTIVE) != 0U) {
        gBhConst_0184 = BH_GAMELOOP_EASY_HEALTH;
        gBhState_0423 = BH_GAMELOOP_EASY_LIVES;
    } else {
        gBhConst_0184 = BH_GAMELOOP_NORMAL_HEALTH;
        gBhState_0423 = BH_GAMELOOP_NORMAL_LIVES;
    }

    gBhState_0212 = 0;
    gArenaWork_0142 = 0;
    gBhState_0018 = (s32)(GameLoop_AddrFromPtr(&gArenaWork_0088) + BH_GAMELOOP_TILE_MAP_OFFSET);
    gArenaWork_0337 = 0;
    gArenaWork_0146 = 0;
    gArenaWork_0140 = 0;
    gArenaWork_0144 = 1;
    gBhState_0444 = 1;
    gBhState_0452 = 0;
    gArenaWork_0001 = 0;
    gArenaWork_0147 = 0;
    gArenaWork_0150 = BH_GAMELOOP_COORD_INIT_F;
    gArenaWork_0149 = gArenaWork_0150;
    gBhConstFlt_0082 = gArenaWork_0149;
    gArenaWork_0152 = BH_GAMELOOP_COORD_INIT_F;
    gArenaWork_0151 = gArenaWork_0152;
    gBhConstFlt_0083 = gArenaWork_0151;
    gBhConstFlt_0084 = 0.0f;
    gArenaWork_0153 = BH_GAMELOOP_DEFAULT_FOV;
    gArenaWork_0077 = 0;
    gArenaWork_0155 = 0;
    gBhState_0424 = 0;
    gBhState_0425 = 0;
    gBhConst_0006 = 0;
    gGameData_0262 = 0U;
    gBhState_0428 = 0;
    gBhState_0209 = 0U;
    gBhState_0396 = 0;
    gBhConst_0196 = 0;

    (void)WeaponsAnd_086();
    Comms_Routine_016();
    Render_Routine_014();
    Render_Routine_015();
    Render_Routine_016();
    gBhState_0152 = 0;
    gBhState_0392 = 0U;
    SceneAnd_037();

    PlayerControl_003(((spawn_x >> 8) + BH_GAMELOOP_GRID_CENTER_OFFSET) & BH_GAMELOOP_GRID_MASK,
                      (u8)(((spawn_z >> 8) + BH_GAMELOOP_GRID_CENTER_OFFSET) & BH_GAMELOOP_GRID_MASK),
                      tile_map, 0U);
    GameLoop_086(spawn_x, spawn_z);
    WorldGrid_028();
    VehiclePhysics_126();
    DestructiblesAnd_112();
    AlienHarvesters_058();
    DestructiblesAnd_118();
    WeaponsAnd_056();
    WaveAnd_080();
    DestructiblesAnd_044();
    SceneAnd_010();
    Comms_Routine_038(0);
    SceneAnd_063();
    GameLoop_040();
    TerrainCollision_045();

    if ((gBhState_0027 == BH_GAMELOOP_WARP_SPECIAL) && (gBhState_0004 != BH_GAMELOOP_ERA_COMET)) {
        TerrainCollision_055(BH_GAMELOOP_COLLISION_PARAM);
    }

    (void)World_Routine_004();
    Comms_Routine_015();
    PlayerControl_037();
    Render_Routine_020();

    spawn_x_f = (f32)spawn_x;
    spawn_z_f = (f32)spawn_z;
    player_state->cam_eye_x = spawn_x_f;
    player_state->cam_eye_y = BH_GAMELOOP_CAM_EYE_Y_INIT;
    player_state->cam_eye_z = spawn_z_f;
    player_state->cam_target_x = spawn_x_f;
    player_state->cam_target_y = BH_GAMELOOP_CAM_TGT_Y_INIT;
    player_state->cam_target_z = spawn_z_f;
    player_state->spawn_x = spawn_x;
    player_state->spawn_z = spawn_z;
    player_state->prev_x = spawn_x;
    player_state->prev_z = spawn_z;
    player_state->cam_dist = BH_GAMELOOP_CAM_DIST_PRE;
    player_state->cam_pitch = BH_GAMELOOP_CAM_PITCH_PRE;
    player_state->slot_34 = 0;
    player_state->slot_36 = 0;
    player_state->vehicle_ptr = GameLoop_AddrFromPtr(&gBhState_0011);

    AlienHarvesters_122();
    GameLoop_067();
    (void)GameLoop_069();
    PlayerControl_043();

    player_view_raw = GameLoop_PtrFromAddr(gBhState_0019);
    player_view = player_view_raw;
    player_view->yaw = warp_yaw;

    player_state->cam_dist = BH_GAMELOOP_CAM_DIST_INIT;
    player_state->cam_pitch = BH_GAMELOOP_CAM_PITCH_INIT;

    cos_pitch_x = coss(player_state->cam_pitch);
    player_state->cam_eye_x = (f32)((((f64)(f32)coss(BH_GAMELOOP_CAM_YAW_INIT) / BH_GAMELOOP_TRIG_SCALE) *
                                     (f64)player_state->cam_dist *
                                     ((f64)(f32)cos_pitch_x / BH_GAMELOOP_TRIG_SCALE)) +
                                    (f64)player_state->cam_target_x);
    player_state->cam_eye_y = (f32)((((f64)(f32)sins(player_state->cam_pitch) / BH_GAMELOOP_TRIG_SCALE) *
                                     (f64)player_state->cam_dist) +
                                    (f64)player_view->pos_y);
    cos_pitch_z = coss(player_state->cam_pitch);
    player_state->cam_eye_z = (f32)((((f64)(f32)sins(BH_GAMELOOP_CAM_YAW_INIT) / BH_GAMELOOP_TRIG_SCALE) *
                                     (f64)player_state->cam_dist *
                                     ((f64)(f32)cos_pitch_z / BH_GAMELOOP_TRIG_SCALE)) +
                                    (f64)player_state->cam_target_z);

    gArenaWork_0444 = 0;
    gBhState_0199 = 0;
    TerrainCollision_103();
    AlienHarvesters_095();

    if (gBhState_0170 == 1) {
        gBhConst_0027 = 2U;
        BhEra_DispatchOp(BH_GAMELOOP_ERA_OP_13, 0);
    }

    Audio_Routine_026();
    if (gBhState_0026 != 0) {
        if (gBhState_0004 != BH_GAMELOOP_ERA_COMET) {
            SceneAnd_065(gBhState_0418);
        } else {
            BhEra_DispatchOp(BH_GAMELOOP_ERA_OP_10, 0);
            gArenaWork_0001 = 0;
        }
    }
    gArenaWork_0147 = 1;
}

void GameLoop_006(void) {
    Core_Routine_054(gBhState_0160);
    Render_Routine_024();
    Render_Routine_025();
    gBhState_0214 = GameLoop_AddrFromPtr(&gBhState_0213);

    GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEWORD_LIGHT0_A, BH_GFX_LIGHT_VEC_POS);
    GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEWORD_LIGHT0_B, BH_GFX_LIGHT_VEC_POS);
    GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEWORD_LIGHT1_A, BH_GFX_LIGHT_VEC_NEG);
    GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEWORD_LIGHT1_B, BH_GFX_LIGHT_VEC_NEG);
}

void GameLoop_007(void) {
    u32 scissor_w0;
    u32 scissor_w1;

    GameLoop_EmitGfxCmd(BH_GFX_SP_DL, GameLoop_PhysFromPtr(&gBhConst_0180));
    Render_Routine_027();
    Render_Routine_044();

    if ((gArenaWork_0444 != BH_GAMELOOP_CAM_MODE_3) && (gBhState_0199 != 0)) {
        gBhState_0199 -= 1;
    }

    if (gBhState_0199 != 0) {
        u32 right_x = ((u32)(gBhState_0308 - 1) & (u32)BH_GAMELOOP_RECT_COORD_MASK) << 14;
        u32 top_y = ((u32)(gBhState_0199 - 1) & (u32)BH_GAMELOOP_RECT_COORD_MASK) * 4U;
        u32 bot_y = ((u32)(gBhState_0309 - 1) & (u32)BH_GAMELOOP_RECT_COORD_MASK) * 4U;
        u32 bot_top = ((u32)((gBhState_0309 - (s32)gBhState_0199) - 1) & (u32)BH_GAMELOOP_RECT_COORD_MASK) * 4U;
        u32 inset_fx = (u32)(s32)((f32)gBhState_0199 * BH_GAMELOOP_SCISSOR_SCALE) & BH_GAMELOOP_SCISSOR_MASK;
        u32 width_fx = (u32)(s32)((f32)gBhState_0308 * BH_GAMELOOP_SCISSOR_SCALE) & BH_GAMELOOP_SCISSOR_MASK;
        u32 bot_fx = (u32)(s32)((f32)(gBhState_0309 - (s32)gBhState_0199) * BH_GAMELOOP_SCISSOR_SCALE) & BH_GAMELOOP_SCISSOR_MASK;

        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_CYCLE_TYPE, BH_GFX_CYCLE_FILL);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_FILL_COLOR, 0U);
        GameLoop_EmitGfxCmd(BH_GFX_DP_PIPE_SYNC, 0U);
        GameLoop_EmitGfxCmd(BH_GFX_DP_FILL_RECT | right_x | top_y, 0U);
        GameLoop_EmitGfxCmd(BH_GFX_DP_FILL_RECT | right_x | bot_y, bot_top);
        GameLoop_EmitGfxCmd(BH_GFX_DP_PIPE_SYNC, 0U);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_CYCLE_TYPE, 0U);

        scissor_w0 = BH_GFX_DP_SET_SCISSOR | inset_fx;
        scissor_w1 = (width_fx << 12) | bot_fx;
        GameLoop_EmitGfxCmd(scissor_w0, scissor_w1);
    } else {
        u32 width_fx = (u32)(s32)((f32)gBhState_0308 * BH_GAMELOOP_SCISSOR_SCALE) & BH_GAMELOOP_SCISSOR_MASK;
        u32 height_fx = (u32)(s32)((f32)gBhState_0309 * BH_GAMELOOP_SCISSOR_SCALE) & BH_GAMELOOP_SCISSOR_MASK;

        scissor_w0 = BH_GFX_DP_SET_SCISSOR;
        scissor_w1 = (width_fx << 12) | height_fx;
        GameLoop_EmitGfxCmd(scissor_w0, scissor_w1);
    }

    GameLoop_EmitGfxCmd(BH_GFX_SP_DL, GameLoop_PhysFromPtr(&gBhConst_0181));
}

s32 *GameLoop_008(void) {
    void *fog_g_raw = &gBhState_0058;
    const u8 *fog_g = fog_g_raw;
    void *fog_a_raw = &gBhConst_0032;
    const u8 *fog_a = fog_a_raw;
    u32 fog_rgba = ((u32)(u8)gBhState_0057 << 24) |
                   ((u32)(*fog_g) << 16) |
                   ((u32)gBhState_0147 << 8) |
                   (u32)(*fog_a);
    void *first_cmd_raw = GameLoop_EmitGfxCmd(BH_GFX_DP_SET_FOG_COLOR, fog_rgba);
    BhGameLoopAddrConv ret_conv = { 0 };
    s32 fog_range = (s32)gBhConst_0003 - (s32)gBhConst_0007;
    s32 fog_mul = BH_GAMELOOP_FOG_SCALE_NUM / fog_range;
    s32 fog_off = (((s32)gBhConst_0007 * -0x100) + BH_GAMELOOP_FOG_SCALE_NUM) / fog_range;

    GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEWORD_FOG,
                        (((u32)fog_mul & 0xFFFFU) << 16) | ((u32)fog_off & 0xFFFFU));

    ret_conv.ptr = first_cmd_raw;
    return ret_conv.s32_ptr;
}

void GameLoop_009(s32 r, s32 g, s32 b) {
    u32 fog_rgba = (((u32)r & 0xFFU) << 24) |
                   (((u32)g & 0xFFU) << 16) |
                   (((u32)b & 0xFFU) << 8) |
                   BH_GAMELOOP_FOG_ALPHA_OPAQUE;

    GameLoop_EmitGfxCmd(BH_GFX_DP_SET_FOG_COLOR, fog_rgba);
    GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEWORD_FOG, BH_GAMELOOP_DEFAULT_FOG_POS);
}

void GameLoop_010(u8 flash_count, u8 phase_frames) {
    gArenaWork_0165 = 1U;
    gArenaWork_0166 = flash_count;
    gArenaWork_0167 = phase_frames;
    gArenaWork_0168 = phase_frames;
}

void GameLoop_011(void) {
    if (gArenaWork_0166 > 0U) {
        if (gArenaWork_0167 > 0U) {
            if (gArenaWork_0165 == 1U) {
                GameLoop_009(BH_GAMELOOP_FLASH_FOG_R, BH_GAMELOOP_FLASH_FOG_G, BH_GAMELOOP_FLASH_FOG_B);
            }
            gArenaWork_0167--;
            return;
        }
        if (gArenaWork_0165 == 1U) {
            gArenaWork_0166--;
        }
        gArenaWork_0165 = (u8)(1U - gArenaWork_0165);
        gArenaWork_0167 = gArenaWork_0168;
    }
}

void GameLoop_012(void) {
    u32 base_mtx_phys = GameLoop_PhysFromPtr(&gBhConst_0179);
    u32 dl_sky_addr = GameLoop_AddrFromPtr(&gBhConst_0182);
    u32 dl_lights_addr = GameLoop_AddrFromPtr(&gBhConst_0181);
    u32 dl_water_addr = GameLoop_AddrFromPtr(&gBhConst_0183);

    DestructiblesAnd_103();
    GameLoop_EmitGfxCmd(BH_GFX_SP_MTX_MV_LOAD, base_mtx_phys);
    GameLoop_EmitGfxCmd(BH_GFX_DP_SET_GEOM_MODE, BH_GFX_GEOM_MODE_SHADE);
    GameLoop_EmitGfxCmd(BH_GFX_SP_DL, dl_sky_addr);
    (void)GameLoop_008();

    PlayerControl_027(0);
    GameLoop_DebugStage("DrawTileBuffer OK\n");
    TerrainCollision_110();
    GameLoop_DebugStage("ClearDynamicLightBuffer OK\n");

    if (gBhState_0483 == BH_GAMELOOP_RENDER_OK) {
        DestructiblesAnd_106();
        GameLoop_DebugStage("SetupForShadows OK\n");
        WorldGrid_036();
        GameLoop_DebugStage("DrawComplexObjectShadows OK\n");
        (void)DestructiblesAnd_111();
        GameLoop_DebugStage("DisplayVehicleShadows OK\n");
        AlienHarvesters_077();
        GameLoop_DebugStage("DrawLegsShadows OK\n");
        DestructiblesAnd_012();
        GameLoop_DebugStage("DrawNonZBufferedEffects OK\n");
        DestructiblesAnd_110();
        GameLoop_DebugStage("StopDrawingShadows OK\n");
    } else {
        osSyncPrintf("SHADOWS NOT DRAWN - overflow\n");
    }

    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    AlienHarvesters_078();
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }
    GameLoop_DebugStage("DrawLegs OK\n");

    GameLoop_EmitGfxCmd(BH_GFX_DP_SET_GEOM_MODE, BH_GFX_GEOM_MODE_INIT);
    GameLoop_EmitGfxCmd(BH_GFX_SP_DL, dl_lights_addr);
    GameLoop_EmitGfxCmd(BH_GFX_DP_SET_OTHERMODE_L, BH_GFX_OTHERMODE_L_SCENE);
    GameLoop_EmitGfxCmd(BH_GFX_DP_PIPE_SYNC, 0U);

    WeaponsAnd_058();
    GameLoop_DebugStage("DisplayBullets OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    if (gBhState_0039 != BH_GAMELOOP_MAIN_MODE_2) {
        GameLoop_089();
        GameLoop_DebugStage("DisplayTrees OK\n");
    }
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    VehiclePhysics_027(0);
    GameLoop_DebugStage("DisplayVehicles(0) OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    VehiclePhysics_028();
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }
    GameLoop_DebugStage("DisplayDeadVehicles OK\n");

    if (gArenaWork_0444 != 0) {
        VehiclePhysics_027(1);
    }
    GameLoop_DebugStage("DisplayVehicles(1) OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    if ((gBhState_0039 != BH_GAMELOOP_MAIN_MODE_2) || (gBhState_0004 == BH_GAMELOOP_ERA_COMET)) {
        if ((gArenaWork_0031 & BH_GAMELOOP_SHAKE_FLAG) != 0) {
            void *light_raw = &gBhConst_0186;
            Vec3s *light_dir = light_raw;
            Vec3s saved_light = *light_dir;
            s32 shake = (s32)(((f64)(f32)sins((u16)((gBhState_0017 << 12) & 0xFFFFU)) / BH_GAMELOOP_TRIG_SCALE) *
                              BH_GAMELOOP_SHAKE_SCALE);
            s32 half_shake = shake >> 1;

            light_dir->y = (s16)(light_dir->y + shake);
            light_dir->x = (s16)(light_dir->x - half_shake);
            light_dir->z = (s16)(light_dir->z - half_shake);

            VehiclePhysics_145();

            *light_dir = saved_light;
        } else {
            VehiclePhysics_145();
        }
        GameLoop_DebugStage("DisplayBuildings OK\n");
    }
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    WorldGrid_037();
    GameLoop_DebugStage("DrawComplexObjects OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    WeaponsAnd_088();
    GameLoop_DebugStage("DisplayForces OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    if (gBhState_0004 == BH_GAMELOOP_ERA_COMET) {
        BhEra_DispatchOp(BH_GAMELOOP_ERA_OP_11, 0);
    }
    if (gBhState_0004 == BH_GAMELOOP_ERA_AMERICA) {
        BhEra_DispatchOp(BH_GAMELOOP_ERA_OP_0E, 0);
    }
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    SceneAnd_070();
    GameLoop_DebugStage("DisplayBeacons OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    WaveAnd_052();
    GameLoop_DebugStage("DisplaySignposts OK\n");
    GameLoop_DebugStage("DoEndGameStuff OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    if (gArenaWork_0444 == 0) {
        GameLoop_EmitGfxCmd(BH_GFX_SP_DL, dl_water_addr);
        SceneAnd_047(GameLoop_PtrFromAddr(gArenaWork_0552));
        GameLoop_EmitGfxCmd(BH_GFX_SP_DL, dl_sky_addr);
        GameLoop_EmitGfxCmd(BH_GFX_SP_MTX_MV_LOAD, base_mtx_phys);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_OTHERMODE_H_Z, BH_GFX_ZSOURCE_PRIM);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_GEOM_MODE, BH_GFX_GEOM_MODE_ZBUF);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_OTHERMODE_L, BH_GFX_OTHERMODE_L_SCENE);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_CYCLE_TYPE, BH_GFX_CYCLE_2CYCLE);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_COMBINE_WATER_HI, BH_GFX_DP_SET_COMBINE_WATER_LO);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_OTHERMODE_H_FOG, BH_GFX_FOG_TEX_MODE);
        GameLoop_EmitGfxCmd(BH_GFX_SP_TEXTURE_ON, BH_GFX_TEXTURE_SCALE_HALF);
        GameLoop_EmitGfxCmd(BH_GFX_DP_PIPE_SYNC, 0U);
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_GEOM_MODE, BH_GFX_GEOM_MODE_WATER);

        GameLoop_011();
        VehiclePhysics_027(1);
        (void)GameLoop_008();
        GameLoop_EmitGfxCmd(BH_GFX_DP_SET_CYCLE_TYPE, 0U);
    }
    GameLoop_DebugStage("DisplayVehicles\t(1) OK\n");

    GameLoop_EmitGfxCmd(BH_GFX_DP_SET_OTHERMODE_H_Z, 0U);
    GameLoop_EmitGfxCmd(BH_GFX_DP_CLEAR_GEOM_MODE, BH_GFX_GEOM_MODE_SHADE);
    GameLoop_EmitGfxCmd(BH_GFX_DP_PIPE_SYNC, 0U);
    GameLoop_EmitGfxCmd(BH_GFX_SP_MTX_MV_LOAD, base_mtx_phys);
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    DestructiblesAnd_087();
    GameLoop_DebugStage("DisplayFXUnderWater OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    PlayerControl_030(0, 1);
    GameLoop_DebugStage("DrawVtxBufferWater OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    PlayerControl_038();
    GameLoop_DebugStage("DisplayGates OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    if (gBhState_0039 != BH_GAMELOOP_MAIN_MODE_2) {
        PlayerControl_032();
    }
    GameLoop_DebugStage("DrawShieldWalls OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    DestructiblesAnd_088();
    GameLoop_DebugStage("DisplayFXOnWater OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    GameLoop_EmitGfxCmd(BH_GFX_SP_DL, dl_water_addr);
    DestructiblesAnd_072();
    GameLoop_DebugStage("DisplayLasers OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    SceneAnd_045();
    GameLoop_DebugStage("DrawGhostTarget OK\n");
    if (gBhState_0483 == BH_GAMELOOP_RENDER_ABORT) {
        return;
    }

    {
        u32 persp_mtx_addr = (u32)gBhState_0263 + BH_GAMELOOP_PERSP_MTX_OFFSET;
        u32 lookat_mtx_addr = (u32)gBhState_0263 + BH_GAMELOOP_LOOKAT_MTX_OFFSET;

        GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEMEM_VIEWPORT, gBhState_0264 & BH_GAMELOOP_K0_PHYS_MASK);
        guPerspective(GameLoop_PtrFromAddr(persp_mtx_addr),
                      &gArenaWork_0143,
                      (f32)gArenaWork_0153,
                      BH_GAMELOOP_PERSP_ASPECT,
                      BH_GAMELOOP_PERSP_NEAR,
                      BH_GAMELOOP_PERSP_FAR,
                      1.0f);
        GameLoop_EmitGfxCmd(BH_GFX_SP_MOVEWORD_PERSPNORM, (u32)gArenaWork_0143);
        GameLoop_EmitGfxCmd(BH_GFX_SP_DL, dl_lights_addr);
        GameLoop_EmitGfxCmd(BH_GFX_SP_MTX_PERSP_LOAD, persp_mtx_addr & BH_GAMELOOP_K0_PHYS_MASK);
        GameLoop_EmitGfxCmd(BH_GFX_SP_MTX_PROJ_LOAD, lookat_mtx_addr & BH_GAMELOOP_K0_PHYS_MASK);
        SceneAnd_032();
        GameLoop_DebugStage("DisplayScanner OK\n");
    }
}
