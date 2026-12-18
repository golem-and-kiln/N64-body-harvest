/* Main gameplay frame loop, mode dispatch, display list submission, and debug placement helpers. */
#include "game_api.h"
#include "core/game_loop_and_mode_helpers.h"

STATIC_ASSERT(sizeof(BhLoopVehicleType) == 0x70, "BhLoopVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhLoopActorSlot) == 0x50, "BhLoopActorSlot must be 0x50 bytes");

static void *GameLoop_AddrToPtr(u32 addr) {
    BhLoopAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static s16 *GameLoop_AddrToS16Ptr(u32 addr) {
    BhLoopAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.s16_ptr;
}

static u32 GameLoop_PtrToAddr(const void *ptr) {
    BhLoopAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

static u32 GameLoop_PtrToPhysAddr(const void *ptr) {
    BhLoopAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr & BH_LOOP_K0_PHYS_MASK;
}

static void GameLoop_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = GameLoop_AddrToPtr(gBhState_0023);
    BhLoopGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhLoopGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

static void GameLoop_EmitLineCmd(u32 word0, u32 word1) {
    void *cmd_raw = GameLoop_AddrToPtr((u32)gBhState_0266);
    BhLoopGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhLoopGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

static void GameLoop_FormatText1(const char *fmt, s32 a1) {
    BhLoopFnBridge bridge;

    bridge.render_text_proto_fn = Render_Routine_057;
    bridge.format_text_fn(fmt, a1);
}

static void GameLoop_FormatText2(const char *fmt, s32 a1, s32 a2) {
    BhLoopFnBridge bridge;

    bridge.render_text_proto_fn = Render_Routine_057;
    bridge.format_text_fn(fmt, a1, a2);
}

static void GameLoop_FormatText5(const char *fmt, s32 a1, s32 a2, void *a3, s32 a4, s32 a5) {
    BhLoopFnBridge bridge;

    bridge.render_text_proto_fn = Render_Routine_057;
    bridge.format_text_fn(fmt, a1, a2, a3, a4, a5);
}

static void GameLoop_CallScene009(void) {
    BhLoopFnBridge bridge;

    bridge.s16_fn = SceneAnd_009;
    bridge.void_fn();
}

static void GameLoop_CallVehiclePhysics178(void) {
    BhLoopFnBridge bridge;

    bridge.s32_fn = VehiclePhysics_178;
    bridge.void_fn();
}

static void GameLoop_ApplyPlayerBounds(void *target_raw) {
    const BhLoopPlayerState *target = target_raw;

    gArenaWork_0157 = (s16)(s32)target->prev_x;
    gArenaWork_0158 = (s16)(s32)target->prev_z;
    gArenaWork_0159 = target->slot_3C;
    gArenaWork_0160 = target->slot_3E;
    gBhConstFlt_0062 = (f32)((f64)target->pos_x * BH_LOOP_POS_SCALE);
    gBhConstFlt_0063 = (f32)((f64)target->pos_y * BH_LOOP_POS_SCALE);
    gBhConstFlt_0064 = (f32)((f64)target->pos_z * BH_LOOP_POS_SCALE);
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass target pointer in $a0. */
void GameLoop_013(void) {
    GameLoop_ApplyPlayerBounds(GameLoop_AddrToPtr(gBhState_0214));
}

void GameLoop_014(void) {
    void *player_raw = GameLoop_AddrToPtr(gBhState_0214);
    const BhLoopPlayerState *player = player_raw;
    BhLoopFnBridge bridge;

    gBhState_0019 = player->vehicle_ptr;
    gArenaWork_0162 = player->vehicle_idx;
    GameLoop_012();

    bridge.void_fn = VehiclePhysics_044;
    bridge.veh_phys_update_fn(player_raw, &gBhState_0025);

    gArenaWork_0154 = (s16)(-gArenaWork_0154);
    if (gArenaWork_0154 > 0) {
        gArenaWork_0154 = (s16)(gArenaWork_0154 - (gArenaWork_0154 >> 1));
        gArenaWork_0154 = (s16)(gArenaWork_0154 - 1);
    }
    if (gArenaWork_0154 > BH_LOOP_FALL_TIMER_CAP) {
        gArenaWork_0154 = BH_LOOP_FALL_TIMER_CAP;
    }

    PlayerControl_045();
    World_Routine_003();
    PlayerControl_040();
    DestructiblesAnd_089();
    WeaponsAnd_080();
    VehiclePhysics_110();
    VehiclePhysics_105();

    if ((gBhState_0444 != 0) && (gArenaWork_0603 == 0)) {
        AlienHarvesters_069();
        TerrainCollision_046();
        WorldGrid_029();
    }

    AlienHarvesters_116();
    SceneAnd_040();
    SceneAnd_041();
    WaveAnd_005();
    VehiclePhysics_147();
    SceneAnd_073();
    SceneAnd_072();

    if (gBhState_0004 == BH_LOOP_ERA_COMET) {
        BhEra_DispatchOp(0x12, 0);
    }

    GameLoop_068();
    SceneAnd_068();
    WaveAnd_098();
    PlayerControl_046();
    PlayerControl_051();
    BhEra_DispatchOp(0x45, 0);
}

void GameLoop_015(void) {
    void *player_raw = GameLoop_AddrToPtr(gBhState_0214);
    const BhLoopPlayerState *player = player_raw;

    gBhState_0019 = player->vehicle_ptr;
    gArenaWork_0162 = player->vehicle_idx;
    GameLoop_012();
}

void GameLoop_016(void) {
    s32 exit_loop = 0;
    s32 max_gfx_cmds = 0;
    s32 max_line_cmds = 0;
    s32 max_vtx_count = 0;
    s32 max_mtx_count = 0;
    u32 ucode_data_addr = GameLoop_PtrToAddr(gRomAsset_0021);
    u32 ucode_text_addr = GameLoop_PtrToAddr(gRomAsset_0020);
    u32 base_mtx_phys = GameLoop_PtrToPhysAddr(&gBhConst_0179);
    u32 dl_init_addr = GameLoop_PtrToAddr(&gBhConst_0181);
    u32 dl_setup_addr = GameLoop_PtrToAddr(&gBhConst_0182);
    void *pad_raw = &gBhState_0025;
    BhLoopContPad *pad = pad_raw;
    void *fb_raw = &gBhState_0269;
    const BhLoopFrameBufferPair *fb_pair = fb_raw;

    gBhState_0208 = BH_LOOP_EXIT_NONE;
    GameLoop_005();
    Render_Routine_058();
    gBhState_0211 = BH_LOOP_EXIT_TIMER_INIT;
    gArenaWork_0236 = 8;
    DestructiblesAnd_100();
    DestructiblesAnd_097(GameLoop_AddrToS16Ptr(gBhState_0019), (s32)gArenaWork_0144);
    gArenaWork_0001 = 1;
    gBhState_0068 = BH_LOOP_MODE_PLAY;
    gArenaWork_0148 = 1;
    AlienHarvesters_036();
    PlayerControl_049();

    do {
        void *veh_raw;
        const BhLoopVehicleSlot *veh;
        s32 prev_mode;
        u32 frame_arena_base;
        s32 prof_frames;
        s32 gfx_cmds_used;
        s32 line_cmds_used;
        s32 vtx_used;
        s32 mtx_used;
        BhLoopFnBridge bridge;

        GameLoop_002(0);
        osRecvMesg(&gBhState_0319, &gBhState_0302, BH_LOOP_MESG_BLOCK);

        if ((gBhState_0068 == BH_LOOP_MODE_EXITING) && (gBhState_0359 == -1)) {
            pad->button = 0U;
            pad->stick_x = 0;
            pad->stick_y = 0;
        }

        Core_Routine_029(BH_LOOP_CONT_MASK_CLEAR, 0);
        if (gArenaWork_0444 == 2) {
            Core_Routine_029(BH_LOOP_CONT_MASK_ALT, 1);
        } else {
            Core_Routine_029(BH_LOOP_CONT_MASK_ALL, 1);
        }

        GameLoop_006();
        veh_raw = GameLoop_AddrToPtr(gBhState_0019);
        veh = veh_raw;
        PlayerControl_033(veh->pos_x, veh->pos_z);

        if ((pad->button & BH_LOOP_BTN_DEBUG_POS) != 0U) {
            osSyncPrintf("Position %d, %d, %d\n", (s32)veh->pos_x, (s32)veh->pos_y, (s32)veh->pos_z);
        }

        if ((gArenaWork_0148 != 0U) && (gBhState_0026 == 0)) {
            BhEra_DispatchOp(0x15, 0);
            gArenaWork_0148 = 0U;
        }

        if (gBhState_0170 == 1) {
            Render_Routine_033();
            GameLoop_FormatText1("%Y", -0xC);
            GameLoop_FormatText2("%@Demo", 0xF, 0);
        }

        if (Core_Routine_031(BH_LOOP_CONT_PAD_1, BH_LOOP_CONT_FLAG_Z) != 0) {
            PlayerControl_041();
        }

        prev_mode = gBhState_0068;
        switch (prev_mode) {
        case BH_LOOP_MODE_PAUSE:
        case BH_LOOP_MODE_CUTSCENE:
            Core_Routine_036(BH_LOOP_DEBUG_RNG_SEED);
            DestructiblesAnd_102();
            GameLoop_007();
            GameLoop_015();
            SceneAnd_035();
            Render_Routine_059();
            break;

        case BH_LOOP_MODE_PLAY_ALT:
            AlienHarvesters_037();
            GameLoop_007();
            DestructiblesAnd_102();
            GameLoop_014();
            SceneAnd_035();
            Render_Routine_059();
            DestructiblesAnd_105();
            gBhState_0017 += 1U;
            break;

        case BH_LOOP_MODE_PLAY:
            DestructiblesAnd_102();
            GameLoop_007();
            GameLoop_014();
            SceneAnd_035();
            Render_Routine_059();
            DestructiblesAnd_105();
            gBhState_0017 += 1U;
            break;

        case BH_LOOP_MODE_INTERIOR: {
            void *player_raw = GameLoop_AddrToPtr(gBhState_0214);
            const BhLoopPlayerState *player = player_raw;

            World_Routine_003();
            AlienHarvesters_037();
            DestructiblesAnd_089();
            PlayerControl_040();
            SceneAnd_040();
            GameLoop_007();
            DestructiblesAnd_102();
            gBhState_0019 = player->vehicle_ptr;
            gArenaWork_0162 = player->vehicle_idx;
            GameLoop_012();
            SceneAnd_035();
            Render_Routine_059();
            DestructiblesAnd_105();
            gBhState_0017 += 1U;
            break;
        }

        case BH_LOOP_MODE_BANNER:
            Core_Routine_036(BH_LOOP_DEBUG_RNG_SEED);
            DestructiblesAnd_102();
            GameLoop_007();
            GameLoop_015();
            SceneAnd_035();
            Render_Routine_059();
            if (gGameData_0110 != 0U) {
                gBhState_0068 = BH_LOOP_MODE_PLAY;
                gGameData_0110 = 0U;
                gBhState_0425 = 0;
                gBhState_0424 = gBhState_0425;
                gBhState_0428 = 0;
            }
            break;

        case BH_LOOP_MODE_MENU:
            Audio_Routine_032();
            GameLoop_CallScene009();
            GameLoop_002(1);
            if (gBhState_0396 != 0) {
                gBhState_0068 = BH_LOOP_MODE_TRANSIT;
                gBhState_0396 = 0;
            } else {
                veh_raw = GameLoop_AddrToPtr(gBhState_0019);
                veh = veh_raw;
                if ((veh->type_id == 0U) &&
                    ((gArenaWork_0467 & BH_LOOP_ARENA_FLAG_WATER) == 0) &&
                    (gArenaWork_0627 == 0)) {
                    DestructiblesAnd_119();
                    DestructiblesAnd_118();
                }
            }
            gArenaWork_0259 = 0;
            break;

        case BH_LOOP_MODE_SUBSCREEN:
            Audio_Routine_033();
            Render_Routine_052();
            if (gBhState_0396 != 0) {
                gBhState_0068 = BH_LOOP_MODE_TRANSIT;
                gBhState_0396 = 0;
            } else {
                VehiclePhysics_124();
            }
            gArenaWork_0259 = 0;
            break;

        case BH_LOOP_MODE_TRANSIT:
            Comms_Routine_007();
            DestructiblesAnd_119();
            World_Routine_001();
            PlayerControl_049();
            DestructiblesAnd_118();
            VehiclePhysics_124();
            VehiclePhysics_123();
            VehiclePhysics_133();
            AlienHarvesters_020();
            if (gBhState_0417 != 0) {
                gArenaWork_0444 = 0;
                gBhState_0199 = 0;
            }
            veh_raw = GameLoop_AddrToPtr(gBhState_0019);
            veh = veh_raw;
            gBhState_0051 = TerrainCollision_106(veh->pos_x, veh->pos_z);
            TerrainCollision_103();
            SceneAnd_077();
            VehiclePhysics_115();
            GameLoop_002(1);
            if (gBhState_0068 == BH_LOOP_MODE_EXITING) {
                exit_loop = 1;
            }
            break;

        case BH_LOOP_MODE_EXITING:
            gBhState_0056 = 1;
            DestructiblesAnd_102();
            GameLoop_007();
            GameLoop_014();
            SceneAnd_035();
            Render_Routine_059();
            DestructiblesAnd_105();
            gBhState_0017 += 1U;
            gBhState_0211 -= 1;
            if (gBhState_0211 <= 0) {
                exit_loop = 1;
            }
            if (gBhState_0211 == BH_LOOP_EXIT_SFX_TICK) {
                SceneAnd_016();
            }
            if ((gBhState_0208 == BH_LOOP_EXIT_CLEAR) && (gBhState_0211 < BH_LOOP_EXIT_FADE_START)) {
                s32 fade_val = (gBhState_0211 * -BH_LOOP_EXIT_FADE_STEP) + BH_LOOP_EXIT_FADE_BASE;
                if (fade_val > BH_LOOP_EXIT_FADE_MAX) {
                    fade_val = BH_LOOP_EXIT_FADE_MAX;
                }
                DestructiblesAnd_067(fade_val & BH_LOOP_EXIT_FADE_MAX);
            }
            if ((gArenaWork_0031 & BH_LOOP_ARENA_FLAG_UNLUCKY) != 0) {
                GameLoop_FormatText5("%C%@UNLUCKY ANDREW!", 0xFF, 0, NULL, 0x80, 5);
            }
            break;

        default:
            break;
        }

        gBhState_0212 += 1;
        if ((prev_mode != BH_LOOP_MODE_BANNER) && (gBhState_0067 == 0)) {
            gBhState_0068 = BH_LOOP_MODE_EXITING;
        }

        GameLoop_CallVehiclePhysics178();

        GameLoop_EmitGfxCmd(BH_LOOP_GFX_DP_RDPHALF_1, ucode_data_addr);
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_SP_LOAD_UCODE, ucode_text_addr);
        GameLoop_006();
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_SP_CLEAR_GEOM, 0xFFFFFFFFU);
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_SP_SET_GEOM, BH_LOOP_GFX_SP_GEOM_MODE_VAL);
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_DP_PIPESYNC, 0U);

        if (gBhState_0199 != 0) {
            u32 top_y = (u32)((s32)((f32)gBhState_0199 * 4.0f) & 0xFFF);
            u32 right_x = (u32)((s32)((f32)gBhState_0308 * 4.0f) & 0xFFF);
            u32 bottom_y = (u32)((s32)((f32)(gBhState_0309 - gBhState_0199) * 4.0f) & 0xFFF);

            GameLoop_EmitGfxCmd(BH_LOOP_GFX_DP_SETSCISSOR | top_y, (right_x << 12) | bottom_y);
        } else {
            u32 right_x = (u32)((s32)((f32)gBhState_0308 * 4.0f) & 0xFFF);
            u32 bottom_y = (u32)((s32)((f32)gBhState_0309 * 4.0f) & 0xFFF);

            GameLoop_EmitGfxCmd(BH_LOOP_GFX_DP_SETSCISSOR, (right_x << 12) | bottom_y);
        }

        GameLoop_EmitGfxCmd(BH_LOOP_GFX_DP_SETCIMG_RGBA16, fb_pair->addrs[gBhConst_0050] & BH_LOOP_K0_PHYS_MASK);
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_SP_DL, dl_init_addr);
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_SP_DL, dl_setup_addr);
        (void)GameLoop_008();
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_DP_SETCOMBINE_HI, BH_LOOP_GFX_DP_SETCOMBINE_LO);
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_DP_RENDERMODE_HI, BH_LOOP_GFX_DP_RENDERMODE_LO);

        /* bh_sdk.h swaps guRotate/guPerspective relative to the binary's libultra routines. */
        bridge.sdk_rotate_fn = guRotate;
        bridge.persp_fn(
            GameLoop_AddrToPtr((u32)gBhState_0263 + BH_LOOP_MTX_PERSP_OFFSET),
            &gArenaWork_0143,
            (f32)gArenaWork_0153,
            BH_LOOP_PERSP_ASPECT,
            (f32)gArenaWork_0432,
            (f32)gArenaWork_0433,
            1.0f
        );

        GameLoop_EmitGfxCmd(BH_LOOP_GFX_SP_PERSP_NORM, (u32)gArenaWork_0143);
        GameLoop_EmitGfxCmd(
            BH_LOOP_GFX_SP_MTX_PROJ_LOAD,
            ((u32)gBhState_0263 + BH_LOOP_MTX_PERSP_OFFSET) & BH_LOOP_K0_PHYS_MASK
        );
        GameLoop_EmitGfxCmd(
            BH_LOOP_GFX_SP_MTX_MV_LOAD,
            ((u32)gBhState_0263 + BH_LOOP_MTX_LOOKAT_OFFSET) & BH_LOOP_K0_PHYS_MASK
        );
        GameLoop_EmitGfxCmd(BH_LOOP_GFX_SP_MTX_MV_MUL, base_mtx_phys);
        GameLoop_EmitGfxCmd(
            BH_LOOP_GFX_SP_DL_PUSH_MODEL,
            ((u32)gBhState_0263 + BH_LOOP_LINE_LIST_OFFSET) & BH_LOOP_K0_PHYS_MASK
        );

        GameLoop_EmitLineCmd(BH_LOOP_GFX_DP_FULLSYNC, 0U);
        GameLoop_EmitLineCmd(BH_LOOP_GFX_DP_ENDDL, 0U);

        frame_arena_base = (u32)gBhState_0263;
        gBhState_0483 = BH_LOOP_GFX_STATUS_OK;

        gfx_cmds_used = (s32)((gBhState_0023 - frame_arena_base) - BH_LOOP_GFX_LIST_OFFSET) >> 3;
        if (gfx_cmds_used > BH_LOOP_GFX_CMD_CAP) {
            osSyncPrintf("GfxList overflowed by %d\n", gfx_cmds_used - BH_LOOP_GFX_CMD_CAP);
            gBhState_0483 = BH_LOOP_GFX_STATUS_OVERFLOW;
            frame_arena_base = (u32)gBhState_0263;
        } else if (gfx_cmds_used >= BH_LOOP_GFX_CMD_WARN) {
            osSyncPrintf("GfxList about to overflow!\n");
            gBhState_0483 = BH_LOOP_GFX_STATUS_WARN;
            frame_arena_base = (u32)gBhState_0263;
        }
        prof_frames = gArenaWork_0077;
        if (prof_frames != 0) {
            gArenaWork_0121 += gfx_cmds_used;
        }
        if (max_gfx_cmds < gfx_cmds_used) {
            max_gfx_cmds = gfx_cmds_used;
        }

        line_cmds_used = (s32)((u32)gBhState_0266 - frame_arena_base - BH_LOOP_LINE_LIST_OFFSET) >> 3;
        if (line_cmds_used > BH_LOOP_LINE_CMD_CAP) {
            osSyncPrintf("LineList overflowed by %d\n", line_cmds_used - BH_LOOP_LINE_CMD_CAP);
            prof_frames = gArenaWork_0077;
            frame_arena_base = (u32)gBhState_0263;
        }
        if (prof_frames != 0) {
            gArenaWork_0122 += line_cmds_used;
        }
        if (max_line_cmds < line_cmds_used) {
            max_line_cmds = line_cmds_used;
        }

        vtx_used = (s32)((gBhState_0040 - frame_arena_base) - BH_LOOP_VTX_LIST_OFFSET) >> 4;
        if (vtx_used > BH_LOOP_VTX_CAP) {
            osSyncPrintf("VtxList overflowed by %d\n", vtx_used - BH_LOOP_VTX_CAP);
            gBhState_0483 = BH_LOOP_GFX_STATUS_OVERFLOW;
            prof_frames = gArenaWork_0077;
            frame_arena_base = (u32)gBhState_0263;
        } else if (vtx_used >= BH_LOOP_VTX_WARN) {
            osSyncPrintf("VtxList about to overflow!\n");
            gBhState_0483 = BH_LOOP_GFX_STATUS_WARN;
            prof_frames = gArenaWork_0077;
            frame_arena_base = (u32)gBhState_0263;
        }
        if (prof_frames != 0) {
            gArenaWork_0123 += vtx_used;
        }
        if (max_vtx_count < vtx_used) {
            max_vtx_count = vtx_used;
        }

        mtx_used = (s32)((u32)gBhState_0024 - frame_arena_base - BH_LOOP_MTX_LIST_OFFSET) >> 6;
        if (mtx_used > BH_LOOP_MTX_CAP) {
            osSyncPrintf("MtxList overflowed by %d\n", mtx_used - BH_LOOP_MTX_CAP);
            gBhState_0483 = BH_LOOP_GFX_STATUS_OVERFLOW;
            prof_frames = gArenaWork_0077;
        } else if (mtx_used >= BH_LOOP_MTX_WARN) {
            osSyncPrintf("MtxList about to overflow!\n");
            gBhState_0483 = BH_LOOP_GFX_STATUS_WARN;
            prof_frames = gArenaWork_0077;
        }
        if (prof_frames != 0) {
            gArenaWork_0124 += mtx_used;
        }
        if (max_mtx_count < mtx_used) {
            max_mtx_count = mtx_used;
        }

        if (prof_frames != 0) {
            prof_frames -= 1;
            gArenaWork_0077 = prof_frames;
            if (prof_frames == 0) {
                gArenaWork_0125 = BH_LOOP_PROFILE_COOLDOWN;
            }
        }
        if (((gBhState_0092 & BH_LOOP_PROF_ENABLE_MASK) != 0U) && (prof_frames == 0)) {
            gArenaWork_0077 = BH_LOOP_PROFILE_FRAMES_INIT;
            gArenaWork_0125 = 0;
            gArenaWork_0121 = 0;
            gArenaWork_0122 = 0;
            gArenaWork_0123 = 0;
            gArenaWork_0124 = 0;
        }

        GameLoop_042();

        if (gBhState_0068 != BH_LOOP_MODE_MENU) {
            if ((gArenaWork_0144 == 1) || (gArenaWork_0144 == 2)) {
                DestructiblesAnd_097(GameLoop_AddrToS16Ptr(gBhState_0019), (s32)gArenaWork_0144);
            }
            if (gBhState_0068 == BH_LOOP_MODE_PLAY) {
                if (((gArenaWork_0031 & BH_LOOP_ARENA_FLAG_TARGET_CAM) != 0) && (gArenaWork_0550 != 0U)) {
                    void *player_raw = GameLoop_AddrToPtr(gBhState_0214);
                    const BhLoopPlayerState *player = player_raw;
                    void *target_raw = GameLoop_AddrToPtr(gArenaWork_0550);
                    const BhLoopTargetPos *target = target_raw;
                    s32 dx_step = (s32)((player->pos_x - player->prev_x) / 4.0f);
                    s32 dz_step = (s32)((player->pos_z - player->prev_z) / 4.0f);
                    s32 move_dist = (s32)sqrtf((f32)((dx_step * dx_step) + (dz_step * dz_step)));
                    s32 dx_tgt = (s32)((player->pos_x - (f32)target->pos_x) / 4.0f);
                    s32 dz_tgt = (s32)((player->pos_z - (f32)target->pos_z) / 4.0f);
                    s32 tgt_dist = (s32)sqrtf((f32)((dx_tgt * dx_tgt) + (dz_tgt * dz_tgt)));
                    s16 pitch_angle = Core_Routine_035((f32)tgt_dist, player->pos_y - (f32)target->pos_y);
                    s16 sin_pitch = sins((u16)pitch_angle);
                    s16 cos_pitch = sins((u16)(BH_LOOP_QUARTER_TURN - pitch_angle));

                    gArenaWork_0145 = (s16)(s32)(-(((f64)move_dist * ((f64)(f32)sin_pitch / BH_LOOP_TRIG_SCALE)) /
                                                   ((f64)(f32)cos_pitch / BH_LOOP_TRIG_SCALE)));
                    gArenaWork_0141 = 1;
                } else {
                    gArenaWork_0145 = (s16)(gArenaWork_0145 - (gArenaWork_0145 >> 2));
                    gArenaWork_0141 = 0;
                }
            }
            BuildingsAnd_085();
        }

        osSendMesg(&gBhState_0317, &gBhConst_0035, BH_LOOP_MESG_BLOCK);
    } while (exit_loop == 0);

    gBhState_0039 = BH_LOOP_STATE_EXIT_3;
    gBhState_0068 = BH_LOOP_MODE_ENDED;
    DestructiblesAnd_119();
    Audio_Routine_070();
}

void GameLoop_017(void) {
    void *pad_raw = &gBhState_0025;
    const BhLoopContPad *pad = pad_raw;
    void *actor_raw = &gBhState_0443;
    BhLoopActorSlot *actor = actor_raw;
    s32 remaining = BH_LOOP_ACTOR_SCAN_COUNT;

    if ((gBhState_0039 == BH_LOOP_STATE_ACTIVE_2) || ((pad->button & BH_LOOP_BTN_DEBUG_POS) == 0U)) {
        return;
    }

    do {
        if ((((s32)actor->type_id >= 2) || ((actor->type_id == 1U) && (actor->state_24 == 1U))) &&
            ((actor->flags_20 & BH_LOOP_ACTOR_FLAG_HIDDEN) == 0U)) {
            void *player_veh_raw = GameLoop_AddrToPtr(gBhState_0019);
            const BhLoopVehicleSlot *player_veh = player_veh_raw;
            s32 dx = (s32)actor->pos_x - (s32)player_veh->pos_x;
            s32 dz = (s32)actor->pos_z - (s32)player_veh->pos_z;

            if ((ABS(dx) < BH_LOOP_RADAR_RANGE) && (ABS(dz) < BH_LOOP_RADAR_RANGE)) {
                CameraAnd_064(&actor->pos_x);
            }
        }
        actor--;
        remaining--;
    } while (remaining != 0);
}

void GameLoop_018(void) {
    gBhState_0208 = BH_LOOP_EXIT_CLEAR;
    gBhState_0067 = 0;
}

void GameLoop_019(void) {
    WaveAnd_071(5, 0x3E7);
    switch ((BhLoopEraId)gBhState_0004) {
    case BH_LOOP_ERA_GREECE:
        WaveAnd_071(7, 3);
        WaveAnd_071(8, -0x8000);
        WaveAnd_071(0xA, 0x64);
        break;

    case BH_LOOP_ERA_JAVA:
        WaveAnd_071(3, 0x64);
        WaveAnd_071(4, 0x32);
        WaveAnd_071(9, 0x14);
        WaveAnd_071(0xA, 0x64);
        break;

    case BH_LOOP_ERA_AMERICA:
        WaveAnd_071(3, 0x64);
        WaveAnd_071(4, 0x32);
        WaveAnd_071(0xA, 0x64);
        break;

    case BH_LOOP_ERA_SIBERIA:
        WaveAnd_071(3, 0x64);
        WaveAnd_071(4, 0x32);
        WaveAnd_071(6, 0x19);
        WaveAnd_071(0xA, 0x64);
        break;

    default:
        WaveAnd_071(3, 0x64);
        WaveAnd_071(4, 0x32);
        WaveAnd_071(6, 0x19);
        WaveAnd_071(7, 3);
        break;
    }
}

void GameLoop_020(void) {
    void *veh_raw = GameLoop_AddrToPtr(gBhState_0019);
    BhLoopVehicleSlot *veh = veh_raw;
    void *types_raw = &gArenaWork_0017;
    BhLoopVehicleType *veh_types = types_raw;
    BhLoopVehicleType *vtype = &veh_types[veh->type_id];

    veh->health = vtype->health_3A;
    veh->fuel_3C = (s16)(vtype->fuel_init_61 << 8);
    AlienHarvesters_131(vtype);
}

void GameLoop_021(void) {
    void *veh_raw = GameLoop_AddrToPtr(gBhState_0019);
    BhLoopVehicleSlot *veh = veh_raw;
    s16 *veh_s16 = GameLoop_AddrToS16Ptr(gBhState_0019);
    void *pad_raw = &gBhState_0025;
    const BhLoopContPad *pad = pad_raw;
    s32 target_x = (s32)veh->pos_x + ((s32)pad->stick_x * BH_LOOP_TARGET_STEP_SCALE);
    s32 target_z = (s32)veh->pos_z - ((s32)pad->stick_y * BH_LOOP_TARGET_STEP_SCALE);

    gArenaWork_0565 = 5;

    if (target_x < -BH_LOOP_WORLD_BOUND_LIMIT) {
        target_x = -BH_LOOP_WORLD_BOUND_LIMIT;
    } else if (target_x > BH_LOOP_WORLD_BOUND_LIMIT) {
        target_x = BH_LOOP_WORLD_BOUND_LIMIT;
    }

    if (target_z < -BH_LOOP_WORLD_BOUND_LIMIT) {
        target_z = -BH_LOOP_WORLD_BOUND_LIMIT;
    } else if (target_z > BH_LOOP_WORLD_BOUND_LIMIT) {
        target_z = BH_LOOP_WORLD_BOUND_LIMIT;
    }

    AlienHarvesters_112(veh_s16, (f32)target_x);
    AlienHarvesters_113(veh_s16, (f32)(AlienHarvesters_088((s16)target_x, (s16)target_z) + BH_LOOP_SPAWN_ALT_OFFSET));
    AlienHarvesters_114(veh_s16, (f32)target_z);

    veh->yaw = -BH_LOOP_QUARTER_TURN;
    veh->slot_22 = 0;
    veh->vel_x = 0.0f;
    veh->vel_y = 0.0f;
    veh->vel_z = 0.0f;
    veh->target_yaw = -BH_LOOP_QUARTER_TURN;
    AlienHarvesters_111(veh_s16, 0.0f);
    veh->flags_20 = (u16)(veh->flags_20 | BH_LOOP_VEH_FLAG_ON_GROUND);

    if ((pad->button & BH_LOOP_BTN_Z_TRIG) != 0U) {
        BhLoopFnBridge bridge;

        veh->flags_20 = (u16)(veh->flags_20 | BH_LOOP_VEH_FLAG_MOUNTED);
        bridge.void_fn = GameLoop_073;
        bridge.debug_cb_reg_fn(GameLoop_021);
        gArenaWork_0565 = 0;
    }
}

void GameLoop_022(void) {
    BhLoopFnBridge bridge;

    bridge.void_fn = GameLoop_072;
    bridge.debug_cb_reg_fn(GameLoop_021);
}

void GameLoop_023(void) {
    gBhState_0444 = 0;
}

void GameLoop_024(void) {
    gBhState_0444 = 1;
}
