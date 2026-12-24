/* Stage/boss defeat HUD banners, score bonus tallies, and gameplay camera initialization/update helpers. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_helpers.h"

STATIC_ASSERT(sizeof(WaveAndBossBhWaveGfxCmd) == 8, "BhWaveGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWaveRgb) == 3, "BhWaveRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhWaveEraProgress) == 8, "BhWaveEraProgress must be 8 bytes");
STATIC_ASSERT(sizeof(BhWaveBonusTimer) == 4, "BhWaveBonusTimer must be 4 bytes");
STATIC_ASSERT(sizeof(BhWaveVehicleSpec) == 0x70, "BhWaveVehicleSpec must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhWaveVehicleSpec, cam_dist_near) == 0x24, "BhWaveVehicleSpec.cam_dist_near must be at 0x24");
STATIC_ASSERT(sizeof(BhWaveCameraState) == 0x70, "BhWaveCameraState must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhWaveCameraState, zoom_mode) == 0x6C, "BhWaveCameraState.zoom_mode must be at 0x6C");

/* Converts a 32-bit guest virtual address integer into a generic pointer without pointer casts. */
static void *WaveAnd_AddrToPtr(u32 addr) {
    BhWaveAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a string literal to u8 * via void * without a pointer cast. */
static u8 *WaveAnd_TextArg(void *str) {
    return str;
}

/* Converts a string literal to s8 * via void * without a pointer cast. */
static s8 *WaveAnd_S8TextArg(void *str) {
    return str;
}

/* Appends one 64-bit RSP/RDP display list command to the global display list cursor. */
static void WaveAnd_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = WaveAnd_AddrToPtr(gBhState_0023);
    WaveAndBossBhWaveGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(WaveAndBossBhWaveGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Returns the physical address mask of a pointer for RSP segment/display-list commands. */
static u32 WaveAnd_PtrPhysAddr(void *ptr) {
    BhWaveAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr & BH_WAVE_K0_PHYS_MASK;
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument ABI. */
static s32 WaveAnd_TestWorldBitmask(s32 high_word, s32 bit_index) {
    BhWaveFnBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.bitmask_test_fn(high_word, bit_index);
}

/* Invokes Render_Routine_057 via a variadic function pointer matching its binary ABI. */
static void WaveAnd_EmitHudFmt(const char *fmt, s32 a1, s32 a2, s32 a3, s32 a4) {
    void *fn_raw = Render_Routine_057;
    BhWaveFnBridge bridge;

    bridge.format_text_fn = fn_raw;
    bridge.format_text_fn(fmt, a1, a2, a3, a4);
}

/* Invokes WaveAnd_010 with its RGB tinting arguments. */
static void WaveAnd_TintRgb(void *src_rgb, BhWaveRgb *dst_rgb, s32 amount) {
    BhWaveFnBridge bridge;

    bridge.void_fn = WaveAnd_010;
    bridge.tint_rgb_fn(src_rgb, dst_rgb, amount);
}

/* Invokes WaveAnd_011 with its full banner text animation arguments. */
static s32 WaveAnd_DrawBannerText(u8 *text, s32 char_w, s32 char_h, s32 pos_y, void *rgb_ptr, s32 active, s32 reset_timer, u8 speed) {
    BhWaveFnBridge bridge;

    bridge.void_fn = WaveAnd_011;
    return bridge.draw_banner_text_fn(text, char_w, char_h, pos_y, rgb_ptr, active, reset_timer, speed);
}

/* Emits localized "score" or "punkte" banner text at the requested vertical position. */
static s32 WaveAnd_DrawLocalizedScoreLabel(s32 pos_y, s32 active, s32 reset_timer, u8 speed) {
    switch ((BhWaveLangId)gBhConst_0029) {
    case BH_WAVE_LANG_GERMAN:
        return WaveAnd_DrawBannerText(WaveAnd_TextArg("punkte"), 0x12, 0x18, pos_y, &gGameData_0300, active, reset_timer, speed);
    case BH_WAVE_LANG_FRENCH:
    case BH_WAVE_LANG_ENGLISH:
    default:
        return WaveAnd_DrawBannerText(WaveAnd_TextArg("score"), 0x12, 0x18, pos_y, &gGameData_0300, active, reset_timer, speed);
    }
}

/* Updates the active camera from the player/vehicle state; exposed via WaveAnd_021. */
static void WaveAnd_UpdateCameraImpl(BhWaveCameraState *cam, void *player_raw) {
    void *state_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWavePlayerView *player = state_raw;
    void *specs_raw = &gArenaWork_0832;
    const BhWaveVehicleSpec *vehicle_specs = specs_raw;
    BhWaveFnBridge bridge;

    gArenaWork_0153 = BH_WAVE_CAM_DEFAULT_FOV;
    if ((gBhState_0068 != BH_WAVE_GAME_MODE_PAUSE_2) &&
        (gBhState_0068 != BH_WAVE_GAME_MODE_CUTSCENE_9) &&
        (gBhState_0068 != BH_WAVE_GAME_MODE_ARENA_BANNER)) {
        u8 vehicle_id;

        if ((gArenaWork_0772 != 0) && (gArenaWork_0774 == 0)) {
            gArenaWork_0774 = 1;
            if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_NORMAL) {
                Audio_Routine_051(gArenaWork_0773, (s16)(s32)((1.0 - (f64)gBhConstFlt_0158) * 500.0), 0x40);
            } else if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_FAR) {
                Audio_Routine_051(gArenaWork_0773, (s16)(s32)((f64)gBhConstFlt_0158 * 500.0), 0x40);
            }
        }

        if ((gArenaWork_0027 != 0) && (gArenaWork_0444 != 3)) {
            f32 dx = (f32)gArenaWork_0439 - (f32)gArenaWork_0436;
            f32 dy = (f32)gArenaWork_0440 - (f32)gArenaWork_0437;
            f32 dz = (f32)gArenaWork_0441 - (f32)gArenaWork_0438;
            f32 horiz_dist = sqrtf((dx * dx) + (dz * dz));

            gArenaWork_0027 = 0;
            cam->yaw = Core_Routine_035(dz, dx);
            cam->pitch = Core_Routine_035(horiz_dist, -dy);
            cam->dist = (s16)(s32)sqrtf((horiz_dist * horiz_dist) + (dy * dy));
            cam->dist = (s16)(s32)((f64)cam->dist * 4.0);
            cam->look_at.x = (f32)((f64)(f32)gArenaWork_0439 * 4.0);
            cam->look_at.y = (f32)((f64)(f32)gArenaWork_0440 * 4.0);
            cam->look_at.z = (f32)((f64)(f32)gArenaWork_0441 * 4.0);
            gBhConstFlt_0156 = 0.0f;
            gBhConstFlt_0160 = 0.05f;
            gBhConstFlt_0157 = 0.0f;
            gBhConstFlt_0161 = 0.05f;
            gBhConstFlt_0158 = 0.0f;
            gBhConstFlt_0162 = 0.05f;
            gBhConstFlt_0155 = 0.0f;
            gBhConstFlt_0159 = 0.05f;
        }

        vehicle_id = player->vehicle_id;
        if (((vehicle_id == 0) && (gArenaWork_0759 != 0)) || ((vehicle_id != 0) && (gArenaWork_0759 == 0))) {
            if (vehicle_id == 0) {
                if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_NORMAL) {
                    cam->target_dist = BH_WAVE_CAM_DIST_NORMAL;
                } else if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_FAR) {
                    cam->target_dist = BH_WAVE_CAM_DIST_FAR;
                } else if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_CLOSE) {
                    cam->target_dist = BH_WAVE_CAM_DIST_CLOSE;
                }
                cam->follow_yaw = player->yaw;
                gArenaWork_0767 = player->yaw;
            } else {
                if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_NORMAL) {
                    cam->target_dist = (s16)((s32)vehicle_specs[vehicle_id].cam_dist_near * 16);
                } else {
                    cam->target_dist = (s16)((s32)vehicle_specs[vehicle_id].cam_dist_far * 16);
                }
                cam->vehicle_yaw = player->vehicle_yaw;
            }
            gBhConstFlt_0155 = 0.0f;
            gBhConstFlt_0156 = 0.0f;
            gBhConstFlt_0157 = 0.0f;
            gBhConstFlt_0158 = 0.0f;
            gBhConstFlt_0159 = 0.1f;
            gBhConstFlt_0160 = 0.1f;
            gBhConstFlt_0161 = 0.1f;
            gBhConstFlt_0162 = 0.1f;
            gArenaWork_0768 = 0;
            gArenaWork_0769 = 0;
            vehicle_id = player->vehicle_id;
        }

        if (vehicle_id == 0) {
            WaveAnd_024(&cam->eye.x);
        } else {
            WaveAnd_027(&cam->eye.x);
        }
        WaveAnd_036(&cam->eye.x);
    } else if (gArenaWork_0772 != 0) {
        Audio_Routine_066(gArenaWork_0773);
        gArenaWork_0774 = 0;
    }

    WaveAnd_047(0.0f);
    gArenaWork_0153 = (s16)(s32)((f32)gArenaWork_0153 + gBhConstFlt_0163);

    bridge.orbit_6arg_fn = WaveAnd_029;
    bridge.orbit_cam_fn(&cam->eye.x, &cam->look_at.x, &cam->up.x, cam->yaw, (u16)cam->pitch, cam->roll, cam->dist);

    bridge.void_fn = WaveAnd_034;
    bridge.cam_player_fn(&cam->eye.x, player_raw);

    bridge.void_fn = WaveAnd_035;
    bridge.cam_player_fn(&cam->eye.x, player_raw);

    if (gArenaWork_0444 == 0) {
        gBhConstFlt_0167 = (f32)((f64)cam->eye.x * 0.25);
        gBhConstFlt_0168 = (f32)((f64)cam->eye.y * 0.25);
        gBhConstFlt_0169 = (f32)((f64)cam->eye.z * 0.25);
        gBhConstFlt_0170 = (f32)((f64)cam->look_at.x * 0.25);
        gBhConstFlt_0171 = (f32)((f64)cam->look_at.y * 0.25);
        gBhConstFlt_0172 = (f32)((f64)cam->look_at.z * 0.25);
        gArenaWork_0354 = (s16)(s32)gBhConstFlt_0170;
        gArenaWork_0355 = (s16)(s32)gBhConstFlt_0171;
        gArenaWork_0356 = (s16)(s32)gBhConstFlt_0172;
        PlayerControl_065(gBhConstFlt_0167, gBhConstFlt_0168, gBhConstFlt_0169);
        gBhState_0150 = Core_Routine_035(gBhConstFlt_0172 - gBhConstFlt_0169, gBhConstFlt_0170 - gBhConstFlt_0167);
        gBhConstFlt_0065 = gBhConstFlt_0171;
        gBhState_0149 = -cam->pitch;
        if ((gBhConstFlt_0168 * 4.0f) < (f32)gArenaWork_0009) {
            gArenaWork_0140 = 1;
        } else {
            gArenaWork_0140 = 0;
        }
    }

    {
        void *anchor_raw = &gArenaWork_0758;
        Vec3f *prev_anchor = anchor_raw;

        prev_anchor->x = cam->anchor_pos.x;
        prev_anchor->y = cam->anchor_pos.y;
        prev_anchor->z = cam->anchor_pos.z;
    }

    gArenaWork_0770 = (s32)(gBhState_0025 & BH_WAVE_TARGET_BUTTON_MASK);
    gArenaWork_0757 = gArenaWork_0141;
    gArenaWork_0759 = (s16)player->vehicle_id;
    gArenaWork_0771 = gArenaWork_0569;
    gArenaWork_0781 = gArenaWork_0780;
}

s32 WaveAnd_013(void) {
    void *eras_raw = &gBhState_0207;
    BhWaveEraProgress *eras = eras_raw;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0214);
    const BhWavePlayerScoreView *player = player_raw;
    s32 era_idx = gBhState_0004;
    s32 total_score = 0;
    s32 i;

    eras[era_idx - 1].score = player->score;
    for (i = 0; i < BH_WAVE_ERA_PROGRESS_COUNT; i++) {
        total_score += eras[i].score;
    }
    return total_score;
}

void WaveAnd_014(void) {
    u8 stage_buf[BH_WAVE_STAGE_BUF_SIZE];
    s8 digit_str[2];
    void *names_en_raw = &gBhConst_0191;
    u8 *const *era_names_en = names_en_raw;
    void *names_fr_raw = &gBhConst_0192;
    u8 *const *era_names_fr = names_fr_raw;
    void *names_de_raw = &gBhConst_0193;
    u8 *const *era_names_de = names_de_raw;
    s32 aperture = (s32)gGameData_0303;

    if (gBhState_0068 == BH_WAVE_GAME_MODE_ARENA_BANNER) {
        if (gGameData_0305 != 0U) {
            if (aperture > 0) {
                gArenaWork_0749 = BH_WAVE_APERTURE_CLOSE_SPEED;
            } else {
                gGameData_0110 = 1U;
                gGameData_0305 = 0U;
            }
        } else if (aperture == 0) {
            if (gBhState_0039 == BH_WAVE_END_COND_BOSS) {
                gArenaWork_0744 = BH_WAVE_BANNER_PHASE_BOSS;
            } else {
                gArenaWork_0744 = BH_WAVE_BANNER_PHASE_PROCESSOR;
            }
            gGameData_0303 = BH_WAVE_APERTURE_INIT;
            gArenaWork_0749 = BH_WAVE_APERTURE_OPEN_SPEED;
        }
    }

    aperture = (s32)gGameData_0303;
    if (aperture > 0) {
        s16 box_left;
        s16 box_top;
        s16 box_right;
        s16 box_bottom;
        s32 next_aperture;

        WaveAnd_012((s16)(s32)(((f32)aperture / BH_WAVE_APERTURE_SCALE_MAX) * BH_WAVE_APERTURE_ANGLE_MAX));

        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_TILE_SYNC, 0U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_CLEAR_GEOM_MODE, 0x00033001U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_H, 0U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_COMB_KEY, 0U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_TEXTURE_ON, 0x80008000U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_L, 0x0F0A7008U);

        box_left = Render_Routine_039((s16)(gBhState_0308 * 2), 0x70, (s32)gGameData_0304);
        box_right = (s16)(box_left + Render_Routine_039(0, (s16)((gBhState_0308 * 4) - 0xE0), (s32)gGameData_0304));
        box_top = Render_Routine_039((s16)(gBhState_0309 * 2), 0x60, (s32)gGameData_0304);
        box_bottom = (s16)(box_top + Render_Routine_039(0, (s16)((gBhState_0309 * 4) - 0xC0), (s32)gGameData_0304));

        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_PRIM_COLOR, 0x8C96F0AAU);
        Render_Routine_050(box_left, box_top, box_right, box_bottom, 0U);

        next_aperture = aperture + gArenaWork_0749;
        if ((next_aperture >= 0x10000) && (gArenaWork_0749 > 0)) {
            gArenaWork_0749 = 0;
            gGameData_0303 = BH_WAVE_APERTURE_MAX;
        } else if ((next_aperture <= 0) && (gArenaWork_0749 < 0)) {
            gArenaWork_0749 = 0;
            gGameData_0303 = 0U;
        } else {
            gGameData_0303 = (u32)next_aperture;
        }
    }

    if (gGameData_0303 == BH_WAVE_APERTURE_MAX) {
        s32 half_w = gBhState_0308 >> 1;
        s32 half_h = gBhState_0309 >> 1;

        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_COMBINE_TEXT, BH_WAVE_GFX_DP_COMBINE_TEXT_LO);
        WaveAnd_EmitHudFmt("%X%Y\n", 0, 0, 0, 0);
        WaveAnd_EmitHudFmt(
            "%W",
            (s32)(s16)(half_w - BH_WAVE_HUD_SCISSOR_HALF_W),
            (s32)(s16)(half_h - BH_WAVE_HUD_SCISSOR_HALF_H),
            (s32)(s16)(half_w + BH_WAVE_HUD_SCISSOR_HALF_W),
            (s32)(s16)(half_h + BH_WAVE_HUD_SCISSOR_HALF_H)
        );

        switch ((BhWaveBannerPhase)gArenaWork_0744) {
        case BH_WAVE_BANNER_PHASE_DONE:
            gGameData_0305 = 1U;
            return;

        case BH_WAVE_BANNER_PHASE_PROCESSOR:
            switch ((BhWaveLangId)gBhConst_0029) {
            case BH_WAVE_LANG_GERMAN:
                WaveAnd_015(WaveAnd_TextArg("prozessor zerst:rt"));
                return;
            case BH_WAVE_LANG_FRENCH:
                WaveAnd_015(WaveAnd_TextArg(&gGameData_0345));
                return;
            case BH_WAVE_LANG_ENGLISH:
            default:
                WaveAnd_015(WaveAnd_TextArg("processor destroyed"));
                return;
            }

        case BH_WAVE_BANNER_PHASE_BONUS:
            WaveAnd_016();
            return;

        case BH_WAVE_BANNER_PHASE_STAGE:
            switch ((BhWaveLangId)gBhConst_0029) {
            case BH_WAVE_LANG_GERMAN:
                WaveAnd_007(era_names_de[gBhState_0004], WaveAnd_S8TextArg(" level "), stage_buf);
                break;
            case BH_WAVE_LANG_FRENCH:
                WaveAnd_007(era_names_fr[gBhState_0004], WaveAnd_S8TextArg(" niveau "), stage_buf);
                break;
            case BH_WAVE_LANG_ENGLISH:
            default:
                WaveAnd_007(era_names_en[gBhState_0004], WaveAnd_S8TextArg(" stage "), stage_buf);
                break;
            }
            if ((gBhState_0004 == 4) && (WaveAnd_TestWorldBitmask(0, BH_WAVE_BIT_FINAL_STAGE) != 0)) {
                digit_str[0] = '4';
            } else {
                digit_str[0] = (s8)(gBhState_0051 + '1');
            }
            digit_str[1] = '\0';
            WaveAnd_007(stage_buf, digit_str, stage_buf);
            WaveAnd_017(stage_buf);
            return;

        case BH_WAVE_BANNER_PHASE_BOSS:
            switch ((BhWaveLangId)gBhConst_0029) {
            case BH_WAVE_LANG_GERMAN:
                WaveAnd_015(WaveAnd_TextArg("bo& zerst:rt"));
                return;
            case BH_WAVE_LANG_FRENCH:
                WaveAnd_015(WaveAnd_TextArg(&gGameData_0346));
                return;
            case BH_WAVE_LANG_ENGLISH:
            default:
                WaveAnd_015(WaveAnd_TextArg("boss destroyed"));
                return;
            }

        case BH_WAVE_BANNER_PHASE_COMPLETE:
            switch ((BhWaveLangId)gBhConst_0029) {
            case BH_WAVE_LANG_GERMAN:
                WaveAnd_007(era_names_de[gBhState_0004], WaveAnd_S8TextArg(" beendet"), stage_buf);
                break;
            case BH_WAVE_LANG_FRENCH:
                WaveAnd_007(era_names_fr[gBhState_0004], WaveAnd_S8TextArg(&gGameData_0347), stage_buf);
                break;
            case BH_WAVE_LANG_ENGLISH:
            default:
                WaveAnd_007(era_names_en[gBhState_0004], WaveAnd_S8TextArg(" complete"), stage_buf);
                break;
            }
            WaveAnd_017(stage_buf);
            break;

        default:
            break;
        }
    }
}

void WaveAnd_015(u8 *title_str) {
    u8 score_buf[BH_WAVE_SCORE_BUF_SIZE];
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0214);
    BhWavePlayerScoreView *player = player_raw;

    if (gGameData_0306 != 0U) {
        gGameData_0306 = 0U;
        player->score += BH_WAVE_PROCESSOR_BONUS_SCORE;
        gGameData_0307 = 0U;
        gGameData_0308 = 0U;
        gGameData_0309 = 0U;
        gGameData_0310 = 0U;
        gGameData_0311 = 0U;
        gGameData_0312 = 0U;
        gGameData_0313 = 0U;
    }

    WaveAnd_006(BH_WAVE_PROCESSOR_BONUS_SCORE, score_buf);
    if (gGameData_0307 == 0U) {
        s32 title_done = WaveAnd_DrawBannerText(
            title_str,
            0x0A,
            0x14,
            0x47,
            &gGameData_0300,
            gGameData_0311 == 0U,
            gGameData_0308 == 0U,
            BH_WAVE_TEXT_SPEED_SLOW
        );

        gGameData_0311 = (u32)title_done;
        gGameData_0308 = 1U;
        if (title_done != 0) {
            gGameData_0312 = (u32)WaveAnd_DrawLocalizedScoreLabel(0x82, gGameData_0312 == 0U, gGameData_0309 == 0U, 0x0CU);
            gGameData_0309 = 1U;
        }
        if (gGameData_0312 != 0U) {
            gGameData_0313 = (u32)WaveAnd_DrawBannerText(
                score_buf,
                0x14,
                0x1E,
                0xA2,
                &gGameData_0301,
                gGameData_0313 == 0U,
                gGameData_0310 == 0U,
                BH_WAVE_TEXT_SPEED_SCORE_SLOW
            );
            gGameData_0310 = 1U;
        }
    } else {
        gGameData_0311 = (u32)WaveAnd_DrawBannerText(
            title_str,
            0x0A,
            0x14,
            0x47,
            &gGameData_0300,
            gGameData_0311 == 0U,
            gGameData_0308 == 0U,
            BH_WAVE_TEXT_SPEED_FAST
        );
        gGameData_0308 = 1U;
        (void)WaveAnd_DrawLocalizedScoreLabel(0x82, 0, 0, 0U);
        (void)WaveAnd_DrawBannerText(score_buf, 0x14, 0x1E, 0xA2, &gGameData_0301, 0, 0, BH_WAVE_TEXT_SPEED_SCORE_FAST);
    }

    Core_Routine_029(BH_WAVE_SKIP_BUTTON_MASK, 0);
    if (((gBhState_0025 & BH_WAVE_SKIP_BUTTON_MASK) != 0U) && (gGameData_0307 == 0U)) {
        if ((gGameData_0311 == 0U) || (gGameData_0312 == 0U) || (gGameData_0313 == 0U)) {
            gGameData_0313 = 1U;
            gGameData_0312 = 1U;
            gGameData_0311 = 1U;
            gGameData_0310 = 0U;
            gGameData_0309 = 0U;
            gGameData_0308 = 0U;
        } else {
            gGameData_0307 = 1U;
            gGameData_0311 = 0U;
        }
    }

    if ((gGameData_0307 != 0U) && (gGameData_0311 != 0U)) {
        gGameData_0306 = 1U;
        if ((BhWaveBannerPhase)gArenaWork_0744 == BH_WAVE_BANNER_PHASE_BOSS) {
            gArenaWork_0744 = BH_WAVE_BANNER_PHASE_COMPLETE;
            return;
        }
        if ((gBhState_0424 == 0) || (gBhState_0425 == 0)) {
            gArenaWork_0744 = BH_WAVE_BANNER_PHASE_BONUS;
            return;
        }
        gArenaWork_0744 = BH_WAVE_BANNER_PHASE_STAGE;
    }
}

void WaveAnd_016(void) {
    u8 score_buf[BH_WAVE_SCORE_BUF_SIZE];
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0214);
    BhWavePlayerScoreView *player = player_raw;
    void *timer_raw = &gArenaWork_0754;
    BhWaveBonusTimer *bonus_timer = timer_raw;
    s32 cur_score;
    u8 stage;

    if (gGameData_0314 != 0U) {
        s32 base_score = player->score;
        s32 after_no_kill;

        gGameData_0315 = 0U;
        bonus_timer->step_frames = 0U;
        gArenaWork_0750 = 0U;
        gGameData_0314 = 0U;
        gArenaWork_0755 = base_score;
        gGameData_0316 = 0U;
        gGameData_0317 = 0U;
        bonus_timer->fade_step = 0U;

        gArenaWork_0751 = base_score;
        after_no_kill = (gBhState_0425 == 0) ? (base_score + BH_WAVE_PERFECT_BONUS_SCORE) : base_score;
        gArenaWork_0752 = after_no_kill;
        gArenaWork_0753 = (gBhState_0424 == 0) ? (after_no_kill + BH_WAVE_PERFECT_BONUS_SCORE) : after_no_kill;
    }

    cur_score = player->score;
    if ((gArenaWork_0755 == cur_score) && (bonus_timer->step_frames == BH_WAVE_BONUS_WAIT_FRAMES)) {
        s32 next_stage = (s32)gArenaWork_0750 + 1;

        bonus_timer->step_frames = 0U;
        bonus_timer->fade_step = 0U;
        gArenaWork_0750 = (next_stage < BH_WAVE_BONUS_MAX_STAGE) ? (u8)next_stage : BH_WAVE_BONUS_MAX_STAGE;
    }

    if (gArenaWork_0755 == cur_score) {
        s32 next_wait = (s32)bonus_timer->step_frames + 1;

        bonus_timer->step_frames = (next_wait < BH_WAVE_BONUS_WAIT_FRAMES) ? (u8)next_wait : BH_WAVE_BONUS_WAIT_FRAMES;
    } else {
        s32 next_score = cur_score + BH_WAVE_SCORE_TICK_STEP;

        player->score = (gArenaWork_0755 < next_score) ? gArenaWork_0755 : next_score;
        Audio_Routine_059(BH_WAVE_SFX_SCORE_TICK);
        bonus_timer->step_frames = 0U;
    }

    WaveAnd_EmitHudFmt("%H%V", 0x400, 0x400, 0, 0);
    WaveAnd_EmitHudFmt("%C%a", 0x7F, 0xC8, 0xDC, 0xFF);

    stage = gArenaWork_0750;
    if (stage > 0U) {
        if (stage == 1U) {
            Render_Routine_033();
            gArenaWork_0755 = gArenaWork_0752;
            if (bonus_timer->fade_step < BH_WAVE_BONUS_FADE_STEPS) {
                s32 alpha = (s32)bonus_timer->fade_step * 12;
                u8 next_fade = (u8)((bonus_timer->fade_step + 1U) & 0xFFU);

                bonus_timer->fade_step = next_fade;
                WaveAnd_EmitHudFmt("%a", alpha, (s32)(s16)next_fade, 0, 0);
            } else {
                WaveAnd_EmitHudFmt("%a", 0xFF, (s32)(s16)bonus_timer->fade_step, 0, 0);
            }
        }

        switch ((BhWaveLangId)gBhConst_0029) {
        case BH_WAVE_LANG_GERMAN:
            WaveAnd_EmitHudFmt("%@Keine toten:\n", 2, 2, 0, 0);
            break;
        case BH_WAVE_LANG_FRENCH:
            WaveAnd_EmitHudFmt("%@Pas de mort:\n", 2, 2, 0, 0);
            break;
        case BH_WAVE_LANG_ENGLISH:
        default:
            WaveAnd_EmitHudFmt("%@No people killed:\n", 2, 2, 0, 0);
            break;
        }
        WaveAnd_EmitHudFmt("%@%d\n", 0x1D, 2, (gBhState_0425 == 0) ? BH_WAVE_PERFECT_BONUS_SCORE : 0, 0);
        stage = gArenaWork_0750;
    }

    if (stage >= 2U) {
        if (stage == 2U) {
            Render_Routine_033();
            gArenaWork_0755 = gArenaWork_0753;
            if (bonus_timer->fade_step < BH_WAVE_BONUS_FADE_STEPS) {
                s32 alpha = (s32)bonus_timer->fade_step * 12;
                u8 next_fade = (u8)((bonus_timer->fade_step + 1U) & 0xFFU);

                bonus_timer->fade_step = next_fade;
                WaveAnd_EmitHudFmt("%a", alpha, (s32)(s16)next_fade, 0, 0);
            } else {
                WaveAnd_EmitHudFmt("%a", 0xFF, (s32)(s16)bonus_timer->fade_step, 0, 0);
            }
        }

        switch ((BhWaveLangId)gBhConst_0029) {
        case BH_WAVE_LANG_GERMAN:
            WaveAnd_EmitHudFmt("%@Keine gesammelten:\n", 2, 3, 0, 0);
            break;
        case BH_WAVE_LANG_FRENCH:
            WaveAnd_EmitHudFmt("%@Pas de prisonnier:\n", 2, 3, 0, 0);
            break;
        case BH_WAVE_LANG_ENGLISH:
        default:
            WaveAnd_EmitHudFmt("%@No people harvested:\n", 2, 3, 0, 0);
            break;
        }
        WaveAnd_EmitHudFmt("%@%d\n", 0x1D, 3, (gBhState_0424 == 0) ? BH_WAVE_PERFECT_BONUS_SCORE : 0, 0);
    }

    gGameData_0317 = (u32)WaveAnd_DrawBannerText(
        WaveAnd_TextArg("bonus"),
        0x0A,
        0x14,
        0x26,
        &gGameData_0300,
        gGameData_0317 == 0U,
        gGameData_0316 == 0U,
        (gGameData_0315 == 0U) ? BH_WAVE_TEXT_SPEED_SLOW : BH_WAVE_TEXT_SPEED_FAST
    );
    gGameData_0316 = 1U;

    WaveAnd_006(WaveAnd_013(), score_buf);
    (void)WaveAnd_DrawLocalizedScoreLabel(0x82, 0, 0, 0U);
    (void)WaveAnd_DrawBannerText(score_buf, 0x14, 0x1E, 0xA2, &gGameData_0301, 0, 0, BH_WAVE_TEXT_SPEED_SCORE_FAST);

    if (Core_Routine_031(0, BH_WAVE_SKIP_BUTTON_MASK) != 0) {
        if ((gGameData_0317 == 0U) || (gArenaWork_0750 < BH_WAVE_BONUS_DONE_STAGE)) {
            gGameData_0317 = 1U;
            gGameData_0316 = 0U;
            gArenaWork_0750 = BH_WAVE_BONUS_DONE_STAGE;
            gArenaWork_0755 = gArenaWork_0753;
            player->score = gArenaWork_0753;
        } else {
            gGameData_0315 = 1U;
            gGameData_0317 = 0U;
            gArenaWork_0750 = BH_WAVE_BONUS_DONE_STAGE;
        }
    }

    if ((gGameData_0315 != 0U) && (gGameData_0317 != 0U)) {
        gGameData_0314 = 1U;
        gArenaWork_0744 = BH_WAVE_BANNER_PHASE_STAGE;
    }
}

void WaveAnd_017(u8 *title_str) {
    u8 score_buf[BH_WAVE_SCORE_BUF_SIZE];

    if (gGameData_0318 != 0U) {
        gGameData_0318 = 0U;
        gGameData_0319 = 0U;
        gGameData_0320 = 0U;
        gGameData_0321 = 0U;
        gGameData_0322 = 0U;
        gGameData_0323 = 0U;
        gGameData_0326 = 0U;
        gGameData_0327 = 0U;
        gGameData_0324 = 0U;
        gGameData_0325 = 0U;
        gGameData_0328 = BH_WAVE_SCORE_Y_START;
    }

    if ((gGameData_0328 >= BH_WAVE_SCORE_Y_MIN) && (gGameData_0321 != 0U)) {
        gGameData_0328 -= BH_WAVE_SCORE_Y_STEP;
    }

    WaveAnd_006(WaveAnd_013(), score_buf);
    if (gGameData_0319 == 0U) {
        s32 title_done = WaveAnd_DrawBannerText(
            title_str,
            0x0A,
            0x14,
            0x28,
            &gGameData_0300,
            gGameData_0321 == 0U,
            gGameData_0320 == 0U,
            BH_WAVE_TEXT_SPEED_SLOW
        );

        gGameData_0321 = (u32)title_done;
        gGameData_0320 = 1U;
        if (title_done != 0) {
            s32 label_done;

            switch ((BhWaveLangId)gBhConst_0029) {
            case BH_WAVE_LANG_GERMAN:
                label_done = WaveAnd_DrawBannerText(
                    WaveAnd_TextArg("gesamtpunkte"),
                    0x0F,
                    0x18,
                    0x6E,
                    &gGameData_0300,
                    gGameData_0323 == 0U,
                    gGameData_0322 == 0U,
                    BH_WAVE_TEXT_SPEED_SLOW
                );
                break;
            case BH_WAVE_LANG_FRENCH:
                label_done = WaveAnd_DrawBannerText(
                    WaveAnd_TextArg("score"),
                    0x12,
                    0x18,
                    0x6E,
                    &gGameData_0300,
                    gGameData_0323 == 0U,
                    gGameData_0322 == 0U,
                    BH_WAVE_TEXT_SPEED_SLOW
                );
                break;
            case BH_WAVE_LANG_ENGLISH:
            default:
                label_done = WaveAnd_DrawBannerText(
                    WaveAnd_TextArg("total"),
                    0x12,
                    0x18,
                    0x50,
                    &gGameData_0300,
                    gGameData_0323 == 0U,
                    gGameData_0322 == 0U,
                    BH_WAVE_TEXT_SPEED_SLOW
                );
                break;
            }
            gGameData_0323 = (u32)label_done;
            gGameData_0322 = 1U;
        }

        if ((BhWaveLangId)gBhConst_0029 == BH_WAVE_LANG_ENGLISH) {
            (void)WaveAnd_DrawBannerText(
                WaveAnd_TextArg("score"),
                0x12,
                0x18,
                (s32)gGameData_0328,
                &gGameData_0300,
                0,
                0,
                0U
            );
        }

        gGameData_0326 = (u32)WaveAnd_018(
            score_buf,
            0x14,
            0x1E,
            0xA0,
            gGameData_0326 == 0U,
            gGameData_0327 == 0U
        );
        gGameData_0327 = 1U;
    } else if (gGameData_0321 == 0U) {
        gGameData_0321 = (u32)WaveAnd_DrawBannerText(
            title_str,
            0x0A,
            0x14,
            0x28,
            &gGameData_0300,
            gGameData_0321 == 0U,
            gGameData_0320 == 0U,
            BH_WAVE_TEXT_SPEED_FAST
        );
        gGameData_0320 = 1U;

        switch ((BhWaveLangId)gBhConst_0029) {
        case BH_WAVE_LANG_GERMAN:
            (void)WaveAnd_DrawBannerText(WaveAnd_TextArg("gesamtpunkte"), 0x0F, 0x18, 0x6E, &gGameData_0300, 1, 0, BH_WAVE_TEXT_SPEED_FAST);
            break;
        case BH_WAVE_LANG_FRENCH:
            (void)WaveAnd_DrawBannerText(WaveAnd_TextArg("score"), 0x12, 0x18, 0x50, &gGameData_0300, 1, 0, BH_WAVE_TEXT_SPEED_FAST);
            (void)WaveAnd_DrawBannerText(WaveAnd_TextArg("total"), 0x12, 0x18, 0x6E, &gGameData_0300, 1, 0, BH_WAVE_TEXT_SPEED_FAST);
            break;
        case BH_WAVE_LANG_ENGLISH:
        default:
            (void)WaveAnd_DrawBannerText(WaveAnd_TextArg("total"), 0x12, 0x18, 0x50, &gGameData_0300, 1, 0, BH_WAVE_TEXT_SPEED_FAST);
            (void)WaveAnd_DrawBannerText(WaveAnd_TextArg("score"), 0x12, 0x18, 0x6E, &gGameData_0300, 1, 0, BH_WAVE_TEXT_SPEED_FAST);
            break;
        }
        (void)WaveAnd_DrawBannerText(score_buf, 0x14, 0x1E, 0x91, &gGameData_0301, 1, 0, BH_WAVE_TEXT_SPEED_STAGE_SCORE);
    }

    if (Core_Routine_031(0, BH_WAVE_SKIP_BUTTON_MASK) != 0) {
        if ((gGameData_0321 == 0U) || (gGameData_0323 == 0U) || (gGameData_0328 >= BH_WAVE_SCORE_Y_MIN) || (gGameData_0326 == 0U)) {
            gGameData_0321 = 1U;
            gGameData_0320 = 0U;
            gGameData_0323 = 1U;
            gGameData_0322 = 0U;
            gGameData_0328 = BH_WAVE_SCORE_Y_FINAL;
            gGameData_0326 = 1U;
        } else {
            gGameData_0319 = 1U;
            gGameData_0320 = 0U;
            gGameData_0321 = 0U;
            gGameData_0322 = 0U;
            gGameData_0323 = 0U;
            gGameData_0324 = 0U;
            gGameData_0325 = 0U;
        }
    }

    if ((gGameData_0319 != 0U) && (gGameData_0321 != 0U)) {
        gGameData_0318 = 1U;
        gArenaWork_0744 = BH_WAVE_BANNER_PHASE_DONE;
    }
}

s32 WaveAnd_018(u8 *text, s32 char_w, s32 char_h, s32 pos_y, s32 active, s32 reset_timer) {
    Vec3s model_pos;
    Vec3s model_rot;
    Vec3s saved_scale;
    BhWaveRgb tinted_rgb;
    void *base_rgb_raw = &gGameData_0301;
    const BhWaveRgb *base_rgb = base_rgb_raw;
    void *ufo_dls_raw = &gGameData_0298;
    const u32 *ufo_dls = ufo_dls_raw;
    void *beam_scale_raw = &gBhConst_0186;
    Vec3s *beam_scale = beam_scale_raw;
    s32 total_width = 0;
    s16 char_count = 0;
    s32 half_char_w = char_w >> 1;
    s32 tick;
    s16 ufo_x;
    s16 cursor_x;
    s32 spawn_tick;
    s32 drop_delay;
    s32 wave_offset = 0;
    s32 char_idx;

    WaveAnd_EmitGfxCmd(
        BH_WAVE_GFX_DP_SET_SCISSOR_CLIP,
        (u32)((((s32)((f32)(gBhState_0308 - 0x21) * 4.0f) & 0xFFF) << 12) |
              ((s32)((f32)gBhState_0309 * 4.0f) & 0xFFF))
    );

    if (text[0] != '\0') {
        do {
            total_width += char_w + 2;
            if (text[char_count] == '1') {
                total_width -= half_char_w;
            }
            char_count++;
        } while (text[char_count] != '\0');
    }

    if (reset_timer != 0) {
        gGameData_0329 = 0U;
    }
    if (active == 0) {
        gGameData_0329 = BH_WAVE_APERTURE_MAX;
    }

    tick = (s32)gGameData_0329;
    ufo_x = (s16)((gBhState_0308 - (tick * BH_WAVE_CHAR_DROP_SPEED)) + BH_WAVE_UFO_X_OFFSET);
    WaveAnd_TintRgb(&gGameData_0301, &tinted_rgb, 5);

    if ((tick >= BH_WAVE_UFO_FIRST_TICK) && (ufo_x >= 0) && (ufo_x <= gBhState_0308)) {
        s16 ufo_frame = (s16)((tick & 0x0E) >> 1);

        if (tick == BH_WAVE_UFO_SFX_TICK) {
            Audio_Routine_059(BH_WAVE_SFX_UFO_APPEAR);
        }

        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_PIPELINE, 0x00100000U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_CLEAR_GEOM_MODE, 0x00002000U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_GEOM_MODE, 0x00020000U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_MOVEWORD_LIGHT, BH_WAVE_GFX_MOVEWORD_LIGHT_VAL);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_VTX_UFO_A, WaveAnd_PtrPhysAddr(&gGameData_0297));
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_VTX_UFO_B, WaveAnd_PtrPhysAddr(&gGameData_0296));
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_L, 0x0C084000U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_H, 0U);

        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TIMG_BEAM, WaveAnd_PtrPhysAddr(gRspSegment_0114));
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TILE_I8_HI, 0x07010040U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_LOAD_SYNC, 0U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_LOAD_BLOCK, 0x071FF200U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TILE_DRAW_HI, 0x02010040U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TILE_SIZE, 0x0203C03CU);

        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TIMG_BEAM, WaveAnd_PtrPhysAddr(gRspSegment_0113));
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TILE_I8_LO, 0x07010040U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_LOAD_SYNC, 0U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_LOAD_BLOCK, 0x071FF200U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TILE_DRAW_LO, 0x01010040U);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_TILE_SIZE, 0x0103C03CU);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);

        void *ufo_scale_raw = &gGameData_0299;
        s16 *ufo_scale = ufo_scale_raw;

        model_pos.x = ufo_x;
        model_pos.y = (s16)(pos_y + 0x1E);
        model_pos.z = 0;
        model_rot.x = 0;
        model_rot.y = 0;
        model_rot.z = 0;
        Render_Routine_003(&model_pos.x, &model_rot.x, ufo_scale, WaveAnd_AddrToPtr((u32)gBhState_0024));

        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_MTX_MUL_PUSH, (u32)gBhState_0024 & BH_WAVE_K0_PHYS_MASK);
        gBhState_0024 += BH_WAVE_MTX_SIZE_BYTES;
        guTranslate(WaveAnd_AddrToPtr((u32)gBhState_0024), 0.0f, 90.0f, 180.0f);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_MTX_MV_PUSH, (u32)gBhState_0024 & BH_WAVE_K0_PHYS_MASK);
        gBhState_0024 += BH_WAVE_MTX_SIZE_BYTES;
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_DL, ufo_dls[ufo_frame]);
    }

    cursor_x = (s16)(((gBhState_0308 / 2) - (total_width >> 1)) + half_char_w);
    if ((tick >= BH_WAVE_CHAR_SFX_MIN_TICK) && (tick < BH_WAVE_CHAR_SFX_MAX_TICK)) {
        s32 sfx_tick = tick - (BH_WAVE_CHAR_SFX_MIN_TICK - 1);

        if ((sfx_tick % 6) == 0) {
            Audio_Routine_059((s16)(((sfx_tick % 12) / 6) + BH_WAVE_SFX_CHAR_BASE));
        }
    }

    spawn_tick = BH_WAVE_CHAR_WAVE_START_TICK;
    drop_delay = 0;
    for (char_idx = 0; char_idx < (s32)char_count; char_idx++) {
        s16 fly_x = (s16)((gBhState_0308 - ((tick - drop_delay) * BH_WAVE_CHAR_DROP_SPEED)) + BH_WAVE_CHAR_X_OFFSET);

        if (text[char_idx] == '1') {
            cursor_x = (s16)(cursor_x - half_char_w);
        }

        if ((spawn_tick < tick) && (fly_x >= 0) && (fly_x <= gBhState_0308)) {
            s16 half_wave;
            s16 sin_raw = sins((u16)((((tick + char_idx) % 8) << 13) & 0xFFFF));

            wave_offset = (s32)((f32)(((f64)(f32)sin_raw / BH_WAVE_FIXED16_SCALE) * 32.0) / 2.0f);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_CLEAR_GEOM_MODE, 0x00013000U);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_GEOM_MODE, 0x00020000U);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_DL, WaveAnd_PtrPhysAddr(&gBhConst_0183));
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_H, 0U);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_TEXTURE_ON, 0x80008000U);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_L, 0x00404240U);

            model_pos.x = fly_x;
            model_pos.y = (s16)(pos_y + 0x1E);
            model_pos.z = 0;

            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_0_A, 0x80E580FFU);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_0_B, 0x80E580FFU);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_1_A, 0x407F40FFU);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_1_B, 0x407F40FFU);

            saved_scale = *beam_scale;
            beam_scale->y = (s16)(beam_scale->y + wave_offset);
            model_rot.x = saved_scale.x;
            model_rot.y = saved_scale.y;
            model_rot.z = saved_scale.z;
            half_wave = (s16)(wave_offset / 2);
            beam_scale->x = (s16)(beam_scale->x - half_wave);
            beam_scale->z = (s16)(beam_scale->z - half_wave);
            beam_scale->x = (s16)(s32)((f64)beam_scale->x * 2.5);
            beam_scale->y = (s16)(s32)((f64)beam_scale->y * -2.5);
            beam_scale->z = (s16)(s32)((f64)beam_scale->z * 2.5);

            WaveAnd_EmitGfxCmd(
                BH_WAVE_GFX_DP_SET_TIMG_GLYPH,
                (u32)(WaveAnd_PtrPhysAddr(gRspSegment_0110) + ((gBhState_0017 % 7U) << 9)) & BH_WAVE_K0_PHYS_MASK
            );
            Render_Routine_003(&model_pos.x, &model_rot.x, &beam_scale->x, WaveAnd_AddrToPtr((u32)gBhState_0024));

            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_MTX_MUL_PUSH, (u32)gBhState_0024 & BH_WAVE_K0_PHYS_MASK);
            gBhState_0024 += BH_WAVE_MTX_SIZE_BYTES;
            guRotate(WaveAnd_AddrToPtr((u32)gBhState_0024), 90.0f, 0.0f, 1.0f, 0.0f);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_MTX_MV_PUSH, (u32)gBhState_0024 & BH_WAVE_K0_PHYS_MASK);
            gBhState_0024 += BH_WAVE_MTX_SIZE_BYTES;
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
            WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_DL, (u32)gArenaWork_0822);

            *beam_scale = saved_scale;
        }

        if ((spawn_tick < tick) && (fly_x <= gBhState_0308)) {
            if (WaveAnd_008(text[char_idx]) != 0) {
                s32 base_y = pos_y - (char_h >> 1);
                s16 draw_x;
                s32 rect_top;
                s32 rect_bottom;
                u32 prim_rgba;

                if (fly_x < cursor_x) {
                    draw_x = cursor_x;
                    rect_top = (base_y * 4) & 0xFFF;
                    rect_bottom = ((base_y + char_h) * 4) & 0xFFF;
                    wave_offset = 0;
                } else {
                    s32 shifted_y = base_y - (wave_offset >> 1);

                    draw_x = (text[char_idx] == '1') ? (s16)(fly_x - half_char_w) : fly_x;
                    rect_top = (shifted_y * 4) & 0xFFF;
                    rect_bottom = ((shifted_y + char_h) * 4) & 0xFFF;
                }

                WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
                WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_CLEAR_GEOM_MODE, 0x00020000U);
                WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_L, 0x00504240U);
                WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_COMBINE_TEXT, BH_WAVE_GFX_DP_COMBINE_TEXT_LO);

                if (draw_x == cursor_x) {
                    prim_rgba = ((u32)tinted_rgb.r << 24) | ((u32)tinted_rgb.g << 16) | ((u32)tinted_rgb.b << 8) | 0xFFU;
                } else {
                    prim_rgba = ((u32)base_rgb->r << 24) | ((u32)base_rgb->g << 16) | ((u32)base_rgb->b << 8) | 0xFFU;
                }
                WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_SET_PRIM_COLOR, prim_rgba);

                WaveAnd_EmitGfxCmd(
                    BH_WAVE_GFX_DP_TEXRECT_HI |
                    (u32)((((half_char_w + draw_x) * 4) & 0xFFF) << 12) |
                    (u32)rect_bottom,
                    (u32)(((((draw_x - half_char_w) * 4) & 0xFFF) << 12) | rect_top)
                );
                WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_RDPHALF_1, 0U);
                WaveAnd_EmitGfxCmd(
                    BH_WAVE_GFX_DP_RDPHALF_2,
                    (u32)(((s32)((1.0f / ((f32)char_w / BH_WAVE_TEXEL_UNIT)) * BH_WAVE_RDPHALF_SCALE) << 16) |
                          ((s32)((1.0f / ((f32)char_h / BH_WAVE_TEXEL_UNIT)) * BH_WAVE_RDPHALF_SCALE) & 0xFFFF))
                );
            }
        }

        if ((char_idx + 1 == (s32)char_count) && (fly_x <= 0)) {
            gGameData_0329 = 0U;
            return 1;
        }

        spawn_tick += BH_WAVE_CHAR_DROP_INTERVAL;
        drop_delay += BH_WAVE_CHAR_DROP_INTERVAL;
        cursor_x = (s16)(cursor_x + char_w + 2);
    }

    if (tick < (s32)BH_WAVE_APERTURE_MAX) {
        gGameData_0329 = (u32)(tick + 1);
    }

    WaveAnd_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
    WaveAnd_EmitGfxCmd(
        BH_WAVE_GFX_DP_SET_SCISSOR,
        (u32)((((s32)((f32)gBhState_0308 * 4.0f) & 0xFFF) << 12) |
              ((s32)((f32)gBhState_0309 * 4.0f) & 0xFFF))
    );
    return 0;
}

s16 WaveAnd_019(s16 angle_a, s16 angle_b) {
    return (s16)(angle_b - angle_a);
}

void WaveAnd_020(s32 cam_addr) {
    void *cam_raw = WaveAnd_AddrToPtr((u32)cam_addr);
    BhWaveCameraState *cam = cam_raw;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWavePlayerView *player = player_raw;
    void *specs_raw = &gArenaWork_0832;
    const BhWaveVehicleSpec *vehicle_specs = specs_raw;
    void *anchor_raw = &gArenaWork_0758;
    Vec3f *prev_anchor = anchor_raw;
    s16 height_offset;

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("-------- GAME CAMERA INITIALISED --------\n", cam, &gBhState_0019);

    cam->look_at.x = 0.0f;
    cam->look_at.y = 0.0f;
    cam->look_at.z = 0.0f;
    cam->target_pos.x = cam->look_at.x;
    cam->target_pos.y = cam->look_at.y;
    cam->target_pos.z = cam->look_at.z;

    cam->yaw = 0;
    cam->target_yaw = 0;
    cam->pitch = BH_WAVE_CAM_PITCH_DEFAULT;
    cam->target_pitch = BH_WAVE_CAM_PITCH_DEFAULT;
    cam->roll = 0;
    cam->target_roll = 0;
    cam->dist = BH_WAVE_CAM_DIST_NORMAL;
    cam->target_dist = BH_WAVE_CAM_DIST_NORMAL;

    cam->eye.x = 0.0f;
    cam->eye.y = 0.0f;
    cam->eye.z = 0.0f;
    cam->up.x = 0.0f;
    cam->up.y = 1.0f;
    cam->up.z = 0.0f;

    cam->follow_yaw = player->yaw;
    cam->state_64 = BH_WAVE_CAM_STATE_INIT;
    cam->flags_68 = 0;

    gBhConstFlt_0155 = 1.0f;
    gBhConstFlt_0156 = 1.0f;
    gBhConstFlt_0157 = 1.0f;
    gBhConstFlt_0158 = 1.0f;
    gBhConstFlt_0159 = 0.1f;
    gBhConstFlt_0160 = 0.1f;
    gBhConstFlt_0161 = 0.1f;
    gBhConstFlt_0162 = 0.1f;
    cam->zoom_mode = BH_WAVE_CAM_ZOOM_NORMAL;

    cam->anchor_pos.x = (f32)player->pos_x;
    height_offset = vehicle_specs[player->vehicle_id].cam_height_offset;
    cam->anchor_pos.y = (f32)(height_offset - (height_offset >> 2)) + (f32)player->pos_y;
    cam->anchor_pos.z = (f32)player->pos_z;

    prev_anchor->x = cam->anchor_pos.x;
    prev_anchor->y = cam->anchor_pos.y;
    prev_anchor->z = cam->anchor_pos.z;

    gArenaWork_0759 = 0;
    gArenaWork_0770 = 0;
    gArenaWork_0771 = 0;
    gArenaWork_0766 = 0;
    cam->velocity.x = 0.0f;
    cam->velocity.y = 0.0f;
    cam->velocity.z = 0.0f;
    gArenaWork_0767 = player->yaw;
    gArenaWork_0769 = 0;
    gArenaWork_0772 = 0;
    gArenaWork_0774 = 0;
    gArenaWork_0764 = 0;
    gArenaWork_0765 = 0;

    WaveAnd_044();
    gArenaWork_0780 = 0;
    TerrainCollision_119(BH_WAVE_CAM_WATER_CLIP_ARG);
    gArenaWork_0775 = 0;
    gArenaWork_0784 = 0;
    gArenaWork_0785 = 0;
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass (cam, player) in $a0/$a1. */
void WaveAnd_021(void) {
    void *cam_raw = &gArenaWork_0756;
    BhWaveCameraState *cam = cam_raw;

    WaveAnd_UpdateCameraImpl(cam, WaveAnd_AddrToPtr(gBhState_0214));
}

void WaveAnd_022(f32 *cam_ptr) {
    void *cam_raw = cam_ptr;
    const BhWaveCameraState *cam = cam_raw;
    u16 persp_norm;

    if (gArenaWork_0444 == 0) {
        u32 persp_mtx_addr = (u32)gBhState_0263 + BH_WAVE_MTX_PERSP_OFFSET;
        u32 lookat_mtx_addr = (u32)gBhState_0263 + BH_WAVE_MTX_LOOKAT_OFFSET;

        guPerspective(
            WaveAnd_AddrToPtr(persp_mtx_addr),
            &persp_norm,
            (f32)gArenaWork_0153,
            BH_WAVE_CAM_PERSP_ASPECT,
            BH_WAVE_CAM_PERSP_NEAR,
            BH_WAVE_CAM_PERSP_FAR,
            1.0f
        );
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_PERSP_NORM, (u32)persp_norm);

        guLookAt(
            WaveAnd_AddrToPtr(lookat_mtx_addr),
            gBhConstFlt_0167,
            gBhConstFlt_0168,
            gBhConstFlt_0169,
            gBhConstFlt_0170,
            gBhConstFlt_0171,
            gBhConstFlt_0172,
            cam->up.x,
            cam->up.y,
            cam->up.z
        );
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_MTX_PERSP_PUSH, persp_mtx_addr & BH_WAVE_K0_PHYS_MASK);
        WaveAnd_EmitGfxCmd(BH_WAVE_GFX_SP_MTX_PROJ_PUSH, lookat_mtx_addr & BH_WAVE_K0_PHYS_MASK);
    }
}

void WaveAnd_023(f32 *cam_ptr) {
    void *cam_raw = cam_ptr;
    BhWaveCameraState *cam = cam_raw;

    gArenaWork_0141 = 0;
    gArenaWork_0757 = 0;
    cam->zoom_mode = BH_WAVE_CAM_ZOOM_CLOSE;
    cam->target_pitch = BH_WAVE_CAM_PITCH_DEFAULT;
    cam->target_dist = BH_WAVE_CAM_DIST_CLOSE;
}

void WaveAnd_024(f32 *cam_ptr) {
    void *cam_raw = cam_ptr;
    BhWaveCameraState *cam = cam_raw;
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWavePlayerView *player = player_raw;

    if ((gArenaWork_0141 != 0) && (gArenaWork_0780 == 0)) {
        WaveAnd_025(&cam->eye.x);
        return;
    }

    if (gArenaWork_0757 != 0) {
        cam->follow_yaw = player->yaw;
        gArenaWork_0767 = player->yaw;
        if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_NORMAL) {
            cam->target_pitch = BH_WAVE_CAM_PITCH_DEFAULT;
            cam->target_dist = BH_WAVE_CAM_DIST_NORMAL;
        } else if (cam->zoom_mode == BH_WAVE_CAM_ZOOM_FAR) {
            cam->target_pitch = BH_WAVE_CAM_PITCH_FAR;
            cam->target_dist = BH_WAVE_CAM_DIST_FAR;
        }
        gBhConstFlt_0155 = 0.0f;
        gBhConstFlt_0156 = 0.0f;
        gBhConstFlt_0157 = 0.0f;
        gBhConstFlt_0158 = 0.0f;
        cam->velocity.x = 0.0f;
        cam->velocity.y = 0.0f;
        cam->velocity.z = 0.0f;
    }

    WaveAnd_037();
    WaveAnd_031(&cam->eye.x);
    WaveAnd_038(&cam->eye.x);
    cam->target_pos.x += cam->velocity.x;
    cam->target_pos.y += cam->velocity.y;
    cam->target_pos.z += cam->velocity.z;
    WaveAnd_032(&cam->eye.x);
    WaveAnd_033(&cam->eye.x);
}
