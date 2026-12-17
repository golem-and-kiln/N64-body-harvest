/* Gameplay HUD bars, fuel gauge, quick-action radial menu, minimap/radar rendering, and frame profiler. */
#include "game_api.h"
#include "render/scene_and_models_ops.h"

STATIC_ASSERT(sizeof(BhSceneOpsGfxCmd) == 0x08, "BhSceneOpsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsVtx) == 0x10, "BhSceneOpsVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsVec3s) == 0x06, "BhSceneOpsVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsContPad) == 0x04, "BhSceneOpsContPad must be 4 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsActorSlot) == 0x50, "BhSceneOpsActorSlot must be 80 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsVehicleSlot) == 0x5C, "BhSceneOpsVehicleSlot must be 92 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsCharType) == 0x68, "BhSceneOpsCharType must be 104 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsVehicleType) == 0x70, "BhSceneOpsVehicleType must be 112 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsBuildingType) == 0x20, "BhSceneOpsBuildingType must be 32 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsMenuSelection) == 0x04, "BhSceneOpsMenuSelection must be 4 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsProfilerRow) == 0x20, "BhSceneOpsProfilerRow must be 32 bytes");
STATIC_ASSERT(sizeof(BhSceneOpsHudPaletteWork) == 0x80, "BhSceneOpsHudPaletteWork must be 128 bytes");

/* Converts a 32-bit guest virtual address into an opaque void pointer without casts. */
static void *SceneOps_AddrToPtr(u32 addr) {
    BhSceneOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 SceneOps_PtrToAddr(const void *ptr) {
    BhSceneOpsAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a string literal to u8 * via void * for Render_Routine_057 and Comms_Routine_039. */
static u8 *SceneOps_TextArg(void *str) {
    return str;
}

/* Appends one 64-bit RSP/RDP display list command pair into gBhState_0023. */
static void SceneOps_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = SceneOps_AddrToPtr(gBhState_0023);
    BhSceneOpsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhSceneOpsGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits an orthographic projection matrix setup using libgu's 8-argument guOrtho layout. */
static void SceneOps_SetOrthoMtx(void *mtx, f32 left, f32 right, f32 bottom, f32 top,
                                 f32 near_z, f32 far_z, f32 scale) {
    BhSceneOpsFnBridge bridge;

    bridge.sdk_lookat_fn = guLookAt;
    bridge.ortho_fn(mtx, left, right, bottom, top, near_z, far_z, scale);
}

/* Invokes GameLoop_071 with its real mission-slot index despite void(void) in bh_prototypes.h. */
static void SceneOps_PollMissionBeacon(s32 slot_idx) {
    BhSceneOpsFnBridge bridge;

    bridge.void_fn = GameLoop_071;
    bridge.s32_fn(slot_idx);
}

/* Returns the base pointer to the 0x68-byte character archetype table anchored at gArenaWork_0012. */
static const BhSceneOpsCharType *SceneOps_GetCharTypes(void) {
    void *raw = &gArenaWork_0012;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table anchored at gArenaWork_0017. */
static const BhSceneOpsVehicleType *SceneOps_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the base pointer to the 0x20-byte building archetype table anchored at gArenaWork_0019. */
static const BhSceneOpsBuildingType *SceneOps_GetBuildingTypes(void) {
    void *raw = &gArenaWork_0019;

    return raw;
}

/* Steps and clamps a HUD slide-in/slide-out offset within [0, BH_SCENE_OPS_SLIDE_HIDDEN]. */
static void SceneOps_StepHudSlide(s16 *offset, s16 *delta) {
    s16 next;

    if (*delta == 0) {
        return;
    }

    next = (s16)(*offset + *delta);
    *offset = next;
    if (next > BH_SCENE_OPS_SLIDE_HIDDEN) {
        *offset = BH_SCENE_OPS_SLIDE_HIDDEN;
        *delta = 0;
        next = *offset;
    }
    if (next < 0) {
        *offset = 0;
        *delta = 0;
    }
}

/* Decays a HUD flash timer down by one frame if positive, or computes a low-level pulse. */
static s16 SceneOps_ComputeLowWarnFlash(s32 is_low) {
    if (is_low != 0) {
        return (s16)(BH_SCENE_OPS_FLASH_DURATION - (s32)(gBhState_0017 & 7U));
    }
    return 0;
}

/* Loads a 4-bit CI texture and 16-color RGBA16 TLUT for radar/minimap display list drawing. */
static void SceneOps_LoadRadarTextureAndTlut(u32 tex_phys, u32 tlut_phys,
                                             u32 load_blk_w1, u32 draw_tile_w0) {
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SP_TEXTURE_ON, BH_SCENE_OPS_DL_SP_TEXTURE_SCALE);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_4B_T7, tex_phys);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_LOAD_4B_7, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADBLOCK, load_blk_w1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(draw_tile_w0, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILESIZE, BH_SCENE_OPS_DL_TILESIZE_32X32);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);

    if (tlut_phys != 0U) {
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_16B_TLUT, tlut_phys);
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TILESYNC, 0U);
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_TLUT, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADTLUT, BH_SCENE_OPS_DL_LOADTLUT_16);
    }
}

/* Emits a 4-bit 32x32 radar blip sprite load followed by a 16-color RGBA16 TLUT load. */
static void SceneOps_EmitRadarBlipTileSetup(u32 tex_phys, void *tlut_ptr, u32 tlut_cnt_w1) {
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_4B_T0, tex_phys);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_LOAD_4B, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADBLOCK, BH_SCENE_OPS_DL_LOADBLK_32X32_4B);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_DRAW_32_4B, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILESIZE, BH_SCENE_OPS_DL_TILESIZE_32X32);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_16B_TLUT, SceneOps_PtrToAddr(tlut_ptr));
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TILESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_TLUT, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADTLUT, tlut_cnt_w1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
}

/* Writes one 16-byte F3DEX vertex record into the active frame vertex pool. */
static void SceneOps_WriteVtx(BhSceneOpsVtx *vtx, s16 x, s16 y, s16 z,
                              s16 s, s16 t, u8 r, u8 g, u8 b, u8 a) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
}

/* Draws all active HUD status bars (target, player health/shield, humans, vehicle, fuel) and comms panel. */
void SceneAnd_025(void) {
    void *player_raw = SceneOps_AddrToPtr(gBhState_0019);
    const BhSceneOpsActorSlot *player = player_raw;
    const BhSceneOpsCharType *char_types = SceneOps_GetCharTypes();
    const BhSceneOpsVehicleType *veh_types = SceneOps_GetVehicleTypes();
    const BhSceneOpsBuildingType *bld_types = SceneOps_GetBuildingTypes();
    void *pad_raw = &gBhState_0025;
    const BhSceneOpsContPad *pad = pad_raw;
    void *enemy_raw = SceneOps_AddrToPtr(gArenaWork_0548);
    const BhSceneOpsActorSlot *target_enemy = enemy_raw;
    void *target_icon = NULL;
    s16 *target_ptr = NULL;
    s16 target_flash = 0;
    s16 target_width = 0;
    f32 target_ratio = 0.0f;
    f32 target_bar_val = 0.0f;
    s16 veh_fuel = 0;
    s16 veh_hp = 0;
    s16 veh_max_hp = 0;
    s16 bar_width_tmp = 0;
    f32 bar_val_tmp = 0.0f;

    SceneOps_SetOrthoMtx(
        &gArenaWork_0260,
        0.0f,
        (f32)gBhState_0308,
        (f32)gBhState_0309,
        0.0f,
        BH_SCENE_OPS_ORTHO_Z_NEAR,
        BH_SCENE_OPS_ORTHO_Z_FAR,
        1.0f
    );

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_CLR_GEOMMODE, BH_SCENE_OPS_DL_GEOM_FILTER_CLR);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SP_TEXTURE_OFF, BH_SCENE_OPS_DL_SP_TEXTURE_SCALE);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_DECAL, BH_SCENE_OPS_DL_COMBINE_DECAL_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_OPA_HUD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_14, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_13, BH_SCENE_OPS_DL_TLUT_RGBA16);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, 0U);

    Render_Routine_003(NULL, NULL, NULL, SceneOps_AddrToPtr((u32)gBhState_0024));
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_MTX_MV_MUL, (u32)gBhState_0024 & BH_SCENE_OPS_K0_PHYS_MASK);
    gBhState_0024 += 0x40;

    SceneOps_StepHudSlide(&gArenaWork_0266, &gArenaWork_0267);
    SceneOps_StepHudSlide(&gArenaWork_0269, &gArenaWork_0268);

    gArenaWork_0270 = BH_SCENE_OPS_TARGET_NONE;
    if (gBhState_0068 != BH_SCENE_OPS_MODE_EXITING) {
        if (target_enemy != NULL) {
            if (target_enemy->type_id != 0U) {
                u16 max_hp = char_types[target_enemy->type_id].max_health;

                if ((target_enemy->flags_20 & BH_SCENE_OPS_ACTOR_FLAG_HIDDEN) != 0U) {
                    target_bar_val = 0.0f;
                } else {
                    target_bar_val = (f32)((f64)(f32)target_enemy->health_1C / BH_SCENE_OPS_ACTOR_HP_DIV);
                }
                target_width = (s16)(s32)(((f64)max_hp / BH_SCENE_OPS_ACTOR_HP_DIV) * BH_SCENE_OPS_BAR_SCALE_50);
                SceneAnd_024(&target_width, &target_bar_val, BH_SCENE_OPS_BAR_WIDTH_180);

                gArenaWork_0270 = BH_SCENE_OPS_TARGET_ACTOR;
                target_icon = &gArenaWork_0865;
                target_ptr = enemy_raw;
                target_flash = gArenaWork_0251;
                target_ratio = (f32)target_enemy->health_1C / (f32)max_hp;
                if (gArenaWork_0549 != 0U) {
                    gArenaWork_0270 = BH_SCENE_OPS_TARGET_BOSS;
                }
            }
        } else if ((pad->button & BH_SCENE_OPS_CONT_Z_MASK) != 0U) {
            void *veh_raw = SceneOps_AddrToPtr(gArenaWork_0546);
            const BhSceneOpsVehicleSlot *target_veh = veh_raw;

            if (target_veh != NULL) {
                if ((gBhState_0004 != BH_SCENE_OPS_ERA_GREECE) ||
                    (target_veh->type_id != BH_SCENE_OPS_VEH_EXCLUDED_12)) {
                    u16 max_hp = veh_types[target_veh->type_id].max_health_3A;

                    target_bar_val = (f32)((f64)(f32)target_veh->health_1C / BH_SCENE_OPS_VEH_HP_DIV);
                    target_width = (s16)(s32)(((f64)max_hp / BH_SCENE_OPS_VEH_HP_DIV) * BH_SCENE_OPS_BAR_SCALE_50);
                    SceneAnd_024(&target_width, &target_bar_val, BH_SCENE_OPS_BAR_WIDTH_180);

                    target_icon = &gArenaWork_0866;
                    gArenaWork_0270 = BH_SCENE_OPS_TARGET_VEHICLE;
                    target_ptr = veh_raw;
                    target_flash = gArenaWork_0253;
                    target_ratio = (f32)target_veh->health_1C / (f32)max_hp;
                }
            } else if (gArenaWork_0547 != 0U) {
                void *bld_raw = SceneOps_AddrToPtr(gArenaWork_0547);
                const BhSceneOpsBuildingSlot *target_bld = bld_raw;
                s8 cur_hp = target_bld->health_0F;
                s8 max_hp = bld_types[target_bld->type_id].max_health;

                if (gBhState_0004 == BH_SCENE_OPS_ERA_COMET) {
                    cur_hp = (s8)(s16)(cur_hp / 3);
                }
                target_bar_val = (f32)((f64)(f32)cur_hp * BH_SCENE_OPS_BLD_HP_SCALE);
                target_width = (s16)(s32)((f64)(f32)max_hp * BH_SCENE_OPS_BLD_HP_SCALE * BH_SCENE_OPS_BAR_SCALE_50);
                SceneAnd_024(&target_width, &target_bar_val, BH_SCENE_OPS_BAR_WIDTH_180);

                gArenaWork_0270 = BH_SCENE_OPS_TARGET_BUILDING;
                target_icon = &gArenaWork_0867;
                target_flash = gArenaWork_0252;
                target_ptr = bld_raw;
                target_ratio = (f32)cur_hp / (f32)max_hp;
            }
        }
    }

    if (gArenaWork_0270 == BH_SCENE_OPS_TARGET_NONE) {
        target_flash = 0;
        target_width = 0;
        target_ptr = NULL;
        target_ratio = 0.0f;
        target_icon = SceneOps_AddrToPtr(gGameData_0125);
    }
    gGameData_0125 = SceneOps_PtrToAddr(target_icon);
    SceneAnd_026(target_ratio, target_icon, target_flash, target_width, target_ptr);
    gArenaWork_0271 = gArenaWork_0270;

    if (gArenaWork_0269 != BH_SCENE_OPS_SLIDE_HIDDEN) {
        s16 blink_div = (s16)(5 - ((s16)gArenaWork_0639 / BH_SCENE_OPS_SHIELD_DIVISOR));
        s32 y_pad = (gBhState_0004 == BH_SCENE_OPS_ERA_COMET) ? 0 : BH_SCENE_OPS_PLAYER_BAR_Y_PAD;
        s16 bar_y = (s16)((gBhState_0309 + y_pad) - BH_SCENE_OPS_BAR_Y_OFFSET);

        if ((player->health_1C > 0) && (blink_div != 0)) {
            s16 blink_frame = (s16)(7 - (s32)((gBhState_0017 / (u32)(s32)blink_div) & 7U));

            if (blink_frame >= 5) {
                blink_frame = (s16)(blink_frame - 4);
            }
            if (gArenaWork_0639 == 0) {
                blink_frame = 0;
            }

            if ((gArenaWork_0639 > 0) && (gArenaWork_0639 < BH_SCENE_OPS_SHIELD_THRESH)) {
                gArenaWork_0254 = gArenaWork_0071;
                SceneAnd_023(
                    BH_SCENE_OPS_PLAYER_BAR_X,
                    bar_y,
                    (f32)(BH_SCENE_OPS_SHIELD_MAX - gArenaWork_0639) / BH_SCENE_OPS_SHIELD_STEP_F,
                    0,
                    &gArenaWork_0119,
                    SceneOps_AddrToPtr(BH_SCENE_OPS_ICON_SHIELD),
                    (s32)blink_frame,
                    (s32)gArenaWork_0254,
                    BH_SCENE_OPS_BAR_WIDTH_48
                );
            } else {
                u16 player_max_hp = veh_types[gBhState_0393].max_health_3A;

                if ((s32)(s16)gBhState_0202 >= ((s32)player_max_hp >> 2)) {
                    gArenaWork_0254 = gArenaWork_0071;
                }
                SceneAnd_023(
                    BH_SCENE_OPS_PLAYER_BAR_X,
                    bar_y,
                    (f32)(s16)gBhState_0202 / (f32)player_max_hp,
                    0,
                    &gArenaWork_0119,
                    SceneOps_AddrToPtr(BH_SCENE_OPS_ICON_PLAYER_HP),
                    (s32)blink_frame,
                    (s32)gArenaWork_0254,
                    BH_SCENE_OPS_BAR_WIDTH_48
                );
            }
        } else {
            SceneAnd_023(
                BH_SCENE_OPS_PLAYER_BAR_X,
                bar_y,
                0.0f,
                0,
                &gArenaWork_0119,
                NULL,
                0,
                0,
                BH_SCENE_OPS_BAR_WIDTH_48
            );
        }

        if (gBhState_0004 < BH_SCENE_OPS_ERA_COMET) {
            s16 cur_humans = gBhState_0180;
            s32 max_humans = (s32)gBhConst_0184;

            if ((gArenaWork_0272 != (u32)(s32)cur_humans) &&
                ((max_humans - BH_SCENE_OPS_HUMAN_LOW_MARGIN) >= (s32)cur_humans)) {
                gArenaWork_0257 = BH_SCENE_OPS_FLASH_DURATION;
            }
            if (max_humans < (s32)cur_humans) {
                gArenaWork_0272 = (u32)gBhConst_0184;
            } else {
                gArenaWork_0272 = (u32)(s32)cur_humans;
            }
            SceneAnd_023(
                BH_SCENE_OPS_PLAYER_BAR_X,
                (s16)(gBhState_0309 - BH_SCENE_OPS_BAR_Y_OFFSET),
                (f32)gArenaWork_0272 / (f32)gBhConst_0184,
                0,
                &gArenaWork_0120,
                SceneOps_AddrToPtr(BH_SCENE_OPS_ICON_HUMAN_COUNT),
                0,
                (s32)gArenaWork_0257,
                BH_SCENE_OPS_BAR_WIDTH_48
            );
            gArenaWork_0272 = (u32)(s32)cur_humans;
            if ((gBhState_0017 % BH_SCENE_OPS_RADAR_POLL_MOD) == 0U) {
                gGameData_0124 = (u32)CameraAnd_062();
            }
        }
    }

    if (gArenaWork_0266 != BH_SCENE_OPS_SLIDE_HIDDEN) {
        u8 veh_type = player->type_id;

        if (veh_type != 0U) {
            if (gBhState_0208 != BH_SCENE_OPS_EXIT_CLEAR) {
                SceneAnd_019();
                veh_type = player->type_id;
            }
            veh_fuel = player->fuel_3C;
            gArenaWork_0281 = veh_fuel;
            veh_hp = player->health_1C;
            veh_max_hp = (s16)veh_types[veh_type].max_health_3A;
            gArenaWork_0282 = veh_hp;
            gArenaWork_0283 = veh_max_hp;
        } else {
            SceneAnd_018();
            veh_fuel = gArenaWork_0281;
            veh_hp = gArenaWork_0282;
            veh_max_hp = gArenaWork_0283;
        }

        bar_val_tmp = (f32)((f64)(f32)veh_hp / BH_SCENE_OPS_VEH_BAR_DIV_1000);
        bar_width_tmp = (s16)(s32)(((f64)(f32)veh_max_hp / BH_SCENE_OPS_VEH_BAR_DIV_1000) * BH_SCENE_OPS_BAR_SCALE_48);
        SceneAnd_024(&bar_width_tmp, &bar_val_tmp, BH_SCENE_OPS_BAR_WIDTH_48);
        if (veh_hp >= (veh_max_hp >> 2)) {
            gArenaWork_0255 = gArenaWork_0022;
        }

        SceneAnd_023(
            (s16)(gBhState_0308 - BH_SCENE_OPS_VEH_BAR_X_OFFSET),
            (s16)(gBhState_0309 - BH_SCENE_OPS_BAR_Y_OFFSET),
            (f32)veh_hp / (f32)veh_max_hp,
            1,
            &gArenaWork_0866,
            SceneOps_AddrToPtr(BH_SCENE_OPS_ICON_PLAYER_HP),
            0,
            (s32)gArenaWork_0255,
            bar_width_tmp
        );

        if (player->type_id != BH_SCENE_OPS_VEH_NO_FUEL_13) {
            SceneAnd_023(
                (s16)(gBhState_0308 - BH_SCENE_OPS_VEH_BAR_X_OFFSET),
                (s16)(gBhState_0309 - BH_SCENE_OPS_FUEL_BAR_Y_OFFSET),
                (f32)((f64)(f32)veh_fuel / BH_SCENE_OPS_FUEL_SCALE_MAX),
                1,
                &gArenaWork_0864,
                SceneOps_AddrToPtr(BH_SCENE_OPS_ICON_PLAYER_HP),
                0,
                (s32)gArenaWork_0256,
                BH_SCENE_OPS_BAR_WIDTH_48
            );
        }
    }

    if (gArenaWork_0071 > 0) {
        gArenaWork_0071 -= 1;
    }
    if (gArenaWork_0022 > 0) {
        gArenaWork_0022 -= 1;
    }
    if (gArenaWork_0251 > 0) {
        gArenaWork_0251 -= 1;
    }
    if (gArenaWork_0253 > 0) {
        gArenaWork_0253 -= 1;
    }
    if (gArenaWork_0252 > 0) {
        gArenaWork_0252 -= 1;
    }

    gArenaWork_0256 = SceneOps_ComputeLowWarnFlash(veh_fuel < BH_SCENE_OPS_FUEL_LOW_THRESH);
    gArenaWork_0257 = SceneOps_ComputeLowWarnFlash(((s32)gBhConst_0184 - BH_SCENE_OPS_HUMAN_LOW_MARGIN) < (s32)gBhState_0180);
    gArenaWork_0254 = SceneOps_ComputeLowWarnFlash((s32)(s16)gBhState_0202 < ((s32)veh_types[gBhState_0393].max_health_3A >> 2));
    gArenaWork_0255 = SceneOps_ComputeLowWarnFlash(veh_hp < (veh_max_hp >> 2));

    if (gGameData_0124 != 0U) {
        gArenaWork_0257 = (s16)(BH_SCENE_OPS_FLASH_DURATION - (s32)(gBhState_0017 & 7U));
    } else if (gArenaWork_0257 > 0) {
        gArenaWork_0257 -= 1;
    }

    Render_Routine_057(SceneOps_TextArg("%Y%a"), NULL, (s32)BH_SCENE_OPS_BYTE_MASK, NULL);

    if ((gBhState_0379 > 0U) && (Comms_Routine_023() == 0)) {
        s16 visible_lines;
        s32 half_screen_x;
        s32 box_y;

        if (((s32)gBhState_0378 - BH_SCENE_OPS_COMMS_MAX_LINES) < (s32)gBhState_0379) {
            visible_lines = (s16)((s32)gBhState_0378 - (s32)gBhState_0379);
        } else {
            visible_lines = BH_SCENE_OPS_COMMS_MAX_LINES;
            if ((s32)gBhState_0379 < BH_SCENE_OPS_COMMS_MAX_LINES) {
                visible_lines = (s16)gBhState_0379;
            }
        }

        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETPRIMCOLOR, BH_SCENE_OPS_DL_PRIM_COMMS_BG);
        half_screen_x = gBhState_0308 >> 1;
        box_y = BH_SCENE_OPS_COMMS_BOX_Y_BASE - ((s32)visible_lines * BH_SCENE_OPS_COMMS_LINE_H);
        Render_Routine_050(
            (half_screen_x - BH_SCENE_OPS_COMMS_X_LEFT_PAD) * 4,
            (box_y + BH_SCENE_OPS_COMMS_Y_TOP_PAD) * 4,
            (half_screen_x + BH_SCENE_OPS_COMMS_X_RIGHT_PAD) * 4,
            (box_y + BH_SCENE_OPS_COMMS_Y_BOT_PAD) * 4,
            0U
        );
    }

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TILESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_OPA_HUD);
}

/* Animates the target status bar slide-in/out transition and draws the target health bar. */
void SceneAnd_026(f32 health_ratio, void *icon_tex, s16 flash_timer, s16 bar_width, s16 *target_ptr) {
    f32 draw_ratio;
    s16 draw_width;
    f32 slide_t;
    f64 slide_d;
    u32 target_addr = SceneOps_PtrToAddr(target_ptr);

    if ((bar_width == 0) || (Comms_Routine_022() != 0) || (WaveAnd_099() != 0)) {
        slide_t = gGameFlt_0040;
        slide_d = (f64)slide_t;
        if (slide_d > 0.0) {
            if (slide_d < BH_SCENE_OPS_TARGET_SLIDE_STEP) {
                slide_t = 0.0f;
            } else {
                slide_t = (f32)(slide_d - BH_SCENE_OPS_TARGET_SLIDE_STEP);
            }
            slide_d = (f64)slide_t;
        }
        if (icon_tex != NULL) {
            draw_width = gArenaWork_0287;
            draw_ratio = gBhConstFlt_0099;
        } else {
            draw_ratio = 1.0f;
            draw_width = 1;
        }
    } else {
        draw_width = bar_width;
        draw_ratio = health_ratio;

        if ((gArenaWork_0270 == BH_SCENE_OPS_TARGET_BOSS) && ((gBhState_0017 & 4U) != 0U)) {
            return;
        }

        if ((gArenaWork_0270 != gArenaWork_0271) || (gArenaWork_0286 != target_addr)) {
            if (gArenaWork_0271 == BH_SCENE_OPS_TARGET_NONE) {
                gBhConstFlt_0097 = 0.0f;
                gArenaWork_0284 = 0;
            } else {
                gBhConstFlt_0097 = gBhConstFlt_0098;
                gArenaWork_0284 = gArenaWork_0285;
            }
            gGameFlt_0040 = 0.0f;
        }

        slide_d = (f64)gGameFlt_0040;
        if (slide_d < 1.0) {
            f32 cur_t = gGameFlt_0040;

            gBhConstFlt_0098 = ((draw_ratio - gBhConstFlt_0097) * cur_t) + gBhConstFlt_0097;
            gArenaWork_0285 = (s16)(s32)((f32)gArenaWork_0284 + (cur_t * (f32)(draw_width - gArenaWork_0284)));
            slide_t = (f32)(slide_d + BH_SCENE_OPS_TARGET_SLIDE_STEP);
            slide_d = (f64)slide_t;
        } else {
            slide_t = 1.0f;
            gBhConstFlt_0098 = draw_ratio;
            gArenaWork_0285 = draw_width;
            slide_d = 1.0;
        }
    }

    gBhConstFlt_0099 = draw_ratio;
    gArenaWork_0287 = draw_width;
    gGameFlt_0040 = slide_t;

    if ((0.0 <= slide_d) && ((gArenaWork_0270 != BH_SCENE_OPS_TARGET_NONE) || (slide_d < 1.0))) {
        gGameFlt_0040 = slide_t;
        SceneAnd_023(
            (s16)(s32)((slide_t * BH_SCENE_OPS_TARGET_SLIDE_SCALE * 2.0f) + BH_SCENE_OPS_TARGET_SLIDE_OFF),
            BH_SCENE_OPS_TARGET_BAR_Y,
            draw_ratio,
            0,
            icon_tex,
            SceneOps_AddrToPtr(BH_SCENE_OPS_ICON_TARGET),
            0,
            (s32)flash_timer,
            draw_width
        );
    }

    gArenaWork_0286 = target_addr;
}

/* Projects a fixed-point angle onto the unit square perimeter [-1, 1]^2 for the fuel gauge fan. */
void SceneAnd_027(s16 angle, f32 *out_x, f32 *out_y) {
    s16 abs_angle;

    if (((angle >= BH_SCENE_OPS_ANG_POS_MIN) && (angle < BH_SCENE_OPS_ANG_POS_MAX)) ||
        ((angle < BH_SCENE_OPS_ANG_NEG_MAX) && (angle >= BH_SCENE_OPS_ANG_NEG_MIN))) {
        if (angle > 0) {
            *out_x = 1.0f;
        } else {
            *out_x = (angle < 0) ? -1.0f : 0.0f;
        }
        *out_y = (f32)(((f64)*out_x * ((f64)(f32)coss((u16)angle) / BH_SCENE_OPS_TRIG_UNIT_D)) /
                       ((f64)(f32)sins((u16)angle) / BH_SCENE_OPS_TRIG_UNIT_D));
        return;
    }

    abs_angle = (angle < 0) ? (s16)(-angle) : angle;
    if (abs_angle < BH_SCENE_OPS_ANG_QUARTER) {
        *out_y = 1.0f;
    } else {
        *out_y = -1.0f;
    }
    *out_x = (f32)(((f64)*out_y * ((f64)(f32)sins((u16)angle) / BH_SCENE_OPS_TRIG_UNIT_D)) /
                   ((f64)(f32)coss((u16)angle) / BH_SCENE_OPS_TRIG_UNIT_D));
}

/* Builds the 10-vertex triangle fan for the player's current vehicle fuel gauge arc. */
void SceneAnd_028(void) {
    void *player_raw = SceneOps_AddrToPtr(gBhState_0019);
    const BhSceneOpsActorSlot *player = player_raw;
    const BhSceneOpsVehicleType *veh_types = SceneOps_GetVehicleTypes();
    s16 arc_step = veh_types[player->type_id].fuel_arc_3C;
    s32 vert_idx;
    s32 angle_accum;
    void *vtx_raw;
    BhSceneOpsVtx *vtx;

    if (arc_step == 0) {
        return;
    }

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_FUEL_W0, BH_SCENE_OPS_DL_COMBINE_FUEL_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_VTX_10, gBhState_0040 & BH_SCENE_OPS_K0_PHYS_MASK);

    vtx_raw = SceneOps_AddrToPtr(gBhState_0040);
    vtx = vtx_raw;
    SceneOps_WriteVtx(
        vtx,
        0,
        0,
        0,
        BH_SCENE_OPS_FUEL_GAUGE_TC_HALF,
        BH_SCENE_OPS_FUEL_GAUGE_TC_HALF,
        0xFFU,
        0xA0U,
        0xA0U,
        0x80U
    );
    gBhState_0040 += (u32)sizeof(BhSceneOpsVtx);

    angle_accum = 0;
    for (vert_idx = 0; vert_idx < BH_SCENE_OPS_FUEL_GAUGE_VERTS; vert_idx++) {
        f32 unit_x;
        f32 unit_y;
        s32 scaled_x;
        s32 scaled_y;

        SceneAnd_027((s16)((angle_accum / 4) - arc_step), &unit_x, &unit_y);
        angle_accum += (s32)arc_step;

        scaled_x = (s32)(unit_x * BH_SCENE_OPS_FUEL_GAUGE_RADIUS);
        scaled_y = (s32)(unit_y * BH_SCENE_OPS_FUEL_GAUGE_RADIUS);

        vtx_raw = SceneOps_AddrToPtr(gBhState_0040);
        vtx = vtx_raw;
        SceneOps_WriteVtx(
            vtx,
            (s16)(s32)((f64)scaled_x * BH_SCENE_OPS_FUEL_GAUGE_SCALE),
            (s16)(s32)((f64)scaled_y * BH_SCENE_OPS_FUEL_GAUGE_SCALE),
            0,
            (s16)((scaled_x + BH_SCENE_OPS_FUEL_GAUGE_TC_OFF) << 5),
            (s16)((BH_SCENE_OPS_FUEL_GAUGE_TC_OFF - scaled_y) << 5),
            0xFFU,
            0xFFU,
            0xFFU,
            0x80U
        );
        gBhState_0040 += (u32)sizeof(BhSceneOpsVtx);
    }

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI2_0_2_4_6, BH_SCENE_OPS_DL_TRI2_0_2_4_6_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI2_6_8_10_12, BH_SCENE_OPS_DL_TRI2_6_8_10_12_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI2_10_12_14_16, BH_SCENE_OPS_DL_TRI2_10_12_14_16W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI2_14_16_18_20, BH_SCENE_OPS_DL_TRI2_14_16_18_20W1);
}

/* Updates and renders the 3x3 quick-action radial pause menu, handling stick navigation and selection. */
void SceneAnd_029(void) {
    void *player_raw = SceneOps_AddrToPtr(gBhState_0019);
    BhSceneOpsActorSlot *player = player_raw;
    const BhSceneOpsVehicleType *veh_types = SceneOps_GetVehicleTypes();
    void *menu_sel_raw = &gArenaWork_0263;
    BhSceneOpsMenuSelection *menu_sel = menu_sel_raw;
    void *icon_map_raw = &gGameData_0128;
    const u8 *icon_tex_map = icon_map_raw;
    void *labels_en_raw = &gGameData_0129;
    const u32 *labels_en = labels_en_raw;
    void *labels_fr_raw = &gGameData_0130;
    const u32 *labels_fr = labels_fr_raw;
    void *labels_de_raw = &gGameData_0131;
    const u32 *labels_de = labels_de_raw;
    void *sfx_raw = &gGameData_0133;
    const s8 *menu_sfx = sfx_raw;
    u8 menu_grid[BH_SCENE_OPS_MENU_CELLS];
    s32 cell_idx;
    s8 stick_x;
    s8 stick_y;
    s16 fade_alpha;
    u8 selected_icon;
    u32 icon_base_addr = SceneOps_PtrToAddr(&gArenaWork_0107);

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, BH_SCENE_OPS_DL_TF_BILERP);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_13, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_16B_TLUT, SceneOps_PtrToAddr(&gArenaWork_0108));
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TILESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_TLUT, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADTLUT, BH_SCENE_OPS_DL_LOADTLUT_64);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_TEX_MOD, BH_SCENE_OPS_DL_COMBINE_TEX_MOD_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_OPA_HUD);

    for (cell_idx = BH_SCENE_OPS_MENU_CELLS - 1; cell_idx >= 0; cell_idx--) {
        menu_grid[cell_idx] = (u8)BH_SCENE_OPS_MENU_ICON_NONE;
    }

    if ((s32)gGameData_0134 == -1) {
        gGameData_0132 = BH_SCENE_OPS_MENU_CENTER_IDX;
    }

    if (gArenaWork_0258 != 0) {
        menu_grid[1] = (u8)BH_SCENE_OPS_MENU_ICON_RESUME;
        menu_grid[4] = (u8)BH_SCENE_OPS_MENU_ICON_ABORT;
    } else {
        menu_grid[1] = (u8)BH_SCENE_OPS_MENU_ICON_ABORT;
        menu_grid[4] = (u8)BH_SCENE_OPS_MENU_ICON_RESUME;
        if (gBhState_0039 != BH_SCENE_OPS_ENGINE_STATE_2) {
            menu_grid[5] = (u8)BH_SCENE_OPS_MENU_ICON_MAP;
            if (gBhState_0004 != BH_SCENE_OPS_ERA_COMET) {
                menu_grid[7] = (u8)BH_SCENE_OPS_MENU_ICON_MISSION;
                if ((player->type_id != 0U) && (gBhState_0172 == 1U)) {
                    menu_grid[3] = (u8)BH_SCENE_OPS_MENU_ICON_EJECT;
                }
            }
        }
    }

    stick_x = gBhState_0091;
    stick_y = gBhState_0387;
    if ((ABS((s32)stick_x) < BH_SCENE_OPS_MENU_STICK_DEADZONE) &&
        (ABS((s32)stick_y) < BH_SCENE_OPS_MENU_STICK_DEADZONE)) {
        gArenaWork_0265 = 1;
    }

    if (gArenaWork_0265 == 1) {
        if ((stick_x < BH_SCENE_OPS_MENU_STICK_NEG) &&
            (gGameData_0132 >= BH_SCENE_OPS_MENU_CENTER_IDX) &&
            (menu_grid[gGameData_0132 - 1U] != (u8)BH_SCENE_OPS_MENU_ICON_NONE)) {
            gGameData_0132 -= 1U;
            gArenaWork_0265 = 0;
            Audio_Routine_059(BH_SCENE_OPS_MENU_SFX_MOVE);
        }
        if ((stick_x >= BH_SCENE_OPS_MENU_STICK_POS) &&
            (gGameData_0132 < 5U) &&
            (menu_grid[gGameData_0132 + 1U] != (u8)BH_SCENE_OPS_MENU_ICON_NONE) &&
            ((s16)gGameData_0135 == 0)) {
            gGameData_0132 += 1U;
            gArenaWork_0265 = 0;
            Audio_Routine_059(BH_SCENE_OPS_MENU_SFX_MOVE);
        }
        if ((stick_y >= BH_SCENE_OPS_MENU_STICK_POS) &&
            (gGameData_0132 >= 3U) &&
            (menu_grid[gGameData_0132 - 3U] != (u8)BH_SCENE_OPS_MENU_ICON_NONE)) {
            gGameData_0132 -= 3U;
            gArenaWork_0265 = 0;
            Audio_Routine_059(BH_SCENE_OPS_MENU_SFX_MOVE);
        }
        if ((stick_y < BH_SCENE_OPS_MENU_STICK_NEG) &&
            (gGameData_0132 < 7U) &&
            (menu_grid[gGameData_0132 + 3U] != (u8)BH_SCENE_OPS_MENU_ICON_NONE)) {
            gGameData_0132 += 3U;
            gArenaWork_0265 = 0;
            Audio_Routine_059(BH_SCENE_OPS_MENU_SFX_MOVE);
        }
    }

    fade_alpha = gArenaWork_0259;
    selected_icon = menu_grid[gGameData_0132];
    if ((fade_alpha != BH_SCENE_OPS_MENU_FADE_OPAQUE) || (gBhState_0067 == 0)) {
        gGameData_0134 = (u32)(s32)(-1);
        Comms_Routine_039(SceneOps_TextArg(" "));
        fade_alpha = (s16)(gArenaWork_0259 - BH_SCENE_OPS_MENU_FADE_STEP);
        gArenaWork_0259 = fade_alpha;
    } else {
        if ((s32)gGameData_0134 != (s32)selected_icon) {
            gGameData_0134 = (u32)selected_icon;
            switch ((s16)gBhConst_0029) {
            case BH_SCENE_OPS_LANG_GERMAN:
                Comms_Routine_039(SceneOps_AddrToPtr(labels_de[gGameData_0134]));
                break;

            case BH_SCENE_OPS_LANG_FRENCH:
                Comms_Routine_039(SceneOps_AddrToPtr(labels_fr[gGameData_0134]));
                break;

            case BH_SCENE_OPS_LANG_ENGLISH:
            default:
                Comms_Routine_039(SceneOps_AddrToPtr(labels_en[gGameData_0134]));
                break;
            }
            fade_alpha = gArenaWork_0259;
        }
        gArenaWork_0288 = -1;
    }

    if (gArenaWork_0288 != -1) {
        gGameData_0132 = (u32)gArenaWork_0288;
    }

    if (fade_alpha < BH_SCENE_OPS_MENU_FADE_OPAQUE) {
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L_CMP, 3U);
    } else {
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L_CMP, 0U);
    }

    for (cell_idx = BH_SCENE_OPS_MENU_CELLS - 1; cell_idx >= 0; cell_idx--) {
        u8 icon_id = menu_grid[cell_idx];

        if (icon_id != (u8)BH_SCENE_OPS_MENU_ICON_NONE) {
            s32 col = cell_idx % BH_SCENE_OPS_MENU_COLS;
            s32 row = cell_idx / BH_SCENE_OPS_MENU_COLS;
            s16 draw_x = (s16)(((col * BH_SCENE_OPS_MENU_CELL_W) + (gBhState_0308 / 2)) - BH_SCENE_OPS_MENU_ORIGIN_X_PAD);
            s32 draw_y = (row * BH_SCENE_OPS_MENU_CELL_H) + BH_SCENE_OPS_MENU_ORIGIN_Y;
            s32 tex_idx = (s32)icon_tex_map[icon_id];
            u32 tex_phys = (icon_base_addr + (u32)(tex_idx * BH_SCENE_OPS_MENU_ICON_STRIDE)) & BH_SCENE_OPS_K0_PHYS_MASK;
            u32 rect_w0;
            u32 rect_w1;

            if ((u32)cell_idx == gGameData_0132) {
                SceneOps_EmitGfxCmd(
                    BH_SCENE_OPS_DL_SETPRIMCOLOR_LOD1,
                    ((u32)gArenaWork_0259 & BH_SCENE_OPS_BYTE_MASK) | BH_SCENE_OPS_DL_PRIM_MENU_SEL
                );
                if (gGameData_0132 != (u32)menu_sel->prev_slot) {
                    Audio_Routine_042((s32)*menu_sfx);
                    menu_sel->prev_slot = (u16)gGameData_0132;
                }
            } else {
                SceneOps_EmitGfxCmd(
                    BH_SCENE_OPS_DL_SETPRIMCOLOR_LOD1,
                    ((u32)gArenaWork_0259 & BH_SCENE_OPS_BYTE_MASK) | BH_SCENE_OPS_DL_PRIM_MENU_DIM
                );
            }

            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_4B_T0, tex_phys);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_LOAD_4B, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADBLOCK, BH_SCENE_OPS_DL_LOADBLK_24X24_4B);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_DRAW_24_4B, 0U);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILESIZE, BH_SCENE_OPS_DL_TILESIZE_24X24);

            rect_w0 = BH_SCENE_OPS_DL_TEXRECT |
                      ((((u32)((s32)draw_x + BH_SCENE_OPS_MENU_TILE_DIM) * 4U) & BH_SCENE_OPS_COORD_MASK) << 12) |
                      (((u32)(draw_y + BH_SCENE_OPS_MENU_TILE_DIM) * 4U) & BH_SCENE_OPS_COORD_MASK);
            rect_w1 = ((((u32)(s32)draw_x * 4U) & BH_SCENE_OPS_COORD_MASK) << 12) |
                      (((u32)draw_y * 4U) & BH_SCENE_OPS_COORD_MASK);
            SceneOps_EmitGfxCmd(rect_w0, rect_w1);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_RDPHALF_1, 0U);
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_RDPHALF_2, BH_SCENE_OPS_DL_RDPHALF_2_STEP);
        }
    }

    if ((Core_Routine_031(0, BH_SCENE_OPS_BTN_ACCEPT) != 0) &&
        (gArenaWork_0259 == BH_SCENE_OPS_MENU_FADE_OPAQUE)) {
        if (gArenaWork_0258 == 0) {
            Audio_Routine_059(BH_SCENE_OPS_MENU_SFX_OPEN);
        }
        if (menu_grid[gGameData_0132] == (u8)BH_SCENE_OPS_MENU_ICON_ABORT) {
            if (gArenaWork_0258 == 0) {
                gArenaWork_0258 = 1;
                return;
            }
            Render_Routine_048(0, 1);
        }

        if (gGameData_0132 == 3U) {
            void *vtype_raw;
            const BhSceneOpsVehicleType *vtype = &veh_types[player->type_id];

            vtype_raw = SceneOps_AddrToPtr(SceneOps_PtrToAddr(vtype));
            player->fuel_3C = (s16)(vtype->fuel_init_61 << 8);
            AlienHarvesters_131(vtype_raw);
            WaveAnd_072(1);
        } else {
            u8 chosen = menu_grid[gGameData_0132];

            if ((chosen != (u8)BH_SCENE_OPS_MENU_ICON_NONE) &&
                (chosen != (u8)BH_SCENE_OPS_MENU_ICON_RESUME)) {
                gBhState_0394 = (s32)chosen;
            }
        }

        gArenaWork_0565 = gArenaWork_0566;
        gBhState_0068 = (s32)gBhState_0484;
        player->yaw = gArenaWork_0577;
        gArenaWork_0259 -= 1;
        gArenaWork_0288 = (s32)gGameData_0132;
    }

    if ((gArenaWork_0031 & BH_SCENE_OPS_ARENA_FLAG_UNLUCKY) != 0) {
        Render_Routine_048(BH_SCENE_OPS_MENU_WARP_PARAM, 1);
        gBhState_0127 = BH_SCENE_OPS_MENU_STATE_WARPED;
    }

    if (gArenaWork_0259 < BH_SCENE_OPS_MENU_FADE_MIN) {
        gGameData_0132 = BH_SCENE_OPS_MENU_CENTER_IDX;
    }

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
}

/* Stores the radar compass needle target coordinates used for smoothed HUD needle tracking. */
void SceneAnd_030(s16 target_x, s16 target_y) {
    gBhConstFlt_0095 = (f32)target_x;
    gBhConstFlt_0096 = (f32)target_y;
}

/* Draws radar blips for waypoints, mission objectives, beacons, compass needle, and distant harvesters. */
void SceneAnd_031(void) {
    void *player_raw = SceneOps_AddrToPtr(gBhState_0019);
    const BhSceneOpsActorSlot *player = player_raw;
    void *needle_pos_raw = &gBhState_0020;
    BhSceneOpsVec3s *needle_pos = needle_pos_raw;
    void *needle_rot_raw = &gBhState_0021;
    BhSceneOpsVec3s *needle_rot = needle_rot_raw;
    void *needle_scale_raw = &gGameData_0111;
    s16 *needle_scale = needle_scale_raw;
    void *obj_timers_raw = &gArenaWork_0207;
    const s16 *obj_timers = obj_timers_raw;
    void *actor_raw = &gBhState_0443;
    const BhSceneOpsActorSlot *actor = actor_raw;
    u32 blip_tex_phys = SceneOps_PtrToAddr(gRspSegment_0097) & BH_SCENE_OPS_K0_PHYS_MASK;
    s32 i;

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SP_TEXTURE_ON, BH_SCENE_OPS_DL_SP_TEXTURE_SCALE);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_13, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_OPA_HUD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_TEX_MOD, BH_SCENE_OPS_DL_COMBINE_TEX_MOD_W1);

    SceneOps_EmitRadarBlipTileSetup(blip_tex_phys, gRspSegment_0098, BH_SCENE_OPS_DL_LOADTLUT_64);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETPRIMCOLOR_MAX, 0U);

    {
        u32 pulse = (gBhState_0017 * 12U) & BH_SCENE_OPS_BYTE_MASK;

        SceneOps_EmitGfxCmd(
            BH_SCENE_OPS_DL_SETPRIMCOLOR_MAX,
            (pulse << 24) | (pulse << 16) | BH_SCENE_OPS_BYTE_MASK
        );
    }

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_16B_TLUT, SceneOps_PtrToAddr(gRspSegment_0098));
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TILESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_TLUT, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADTLUT, BH_SCENE_OPS_DL_LOADTLUT_16);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_13, BH_SCENE_OPS_DL_TLUT_RGBA16);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);

    if (gBhConst_0128 != 0U) {
        s16 wp_x = (s16)(((s32)gBhState_0369 << 8) + 0x80);
        s16 wp_z = (s16)(((s32)gBhState_0370 << 8) + 0x80);

        if ((player->pos_x >= (wp_x - BH_SCENE_OPS_RADAR_WAYPOINT_HALO)) &&
            ((wp_x + BH_SCENE_OPS_RADAR_WAYPOINT_HALO) >= player->pos_x) &&
            (player->pos_z >= (wp_z - BH_SCENE_OPS_RADAR_WAYPOINT_HALO)) &&
            ((wp_z + BH_SCENE_OPS_RADAR_WAYPOINT_HALO) >= player->pos_z)) {
            gBhConst_0128 = 0U;
        } else {
            SceneAnd_015(wp_x, wp_z, 1);
        }
    }

    for (i = 0; i < BH_SCENE_OPS_RADAR_OBJ_SLOTS; i++) {
        if (obj_timers[i] > 0) {
            SceneOps_PollMissionBeacon(i);
        }
    }

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_13, BH_SCENE_OPS_DL_TLUT_RGBA16);

    if (gArenaWork_0239 != BH_SCENE_OPS_RADAR_BEACON_HIDDEN) {
        u32 pulse = (gBhState_0017 * 20U) & BH_SCENE_OPS_BYTE_MASK;
        s32 dist_sq;

        SceneOps_EmitGfxCmd(
            BH_SCENE_OPS_DL_SETPRIMCOLOR_MAX,
            (pulse << 24) | (pulse << 8) | BH_SCENE_OPS_BYTE_MASK
        );
        SceneAnd_015((s16)gArenaWork_0239, (s16)gArenaWork_0241, 1);
        dist_sq = AlienHarvesters_079((s32)player->pos_x - gArenaWork_0239);
        if ((u32)(AlienHarvesters_079((s32)player->pos_z - gArenaWork_0241) + dist_sq) <
            BH_SCENE_OPS_RADAR_BEACON_CLEAR_SQ) {
            gArenaWork_0239 = BH_SCENE_OPS_RADAR_BEACON_HIDDEN;
        }
    }

    gBhConstFlt_0093 = (f32)((f64)gBhConstFlt_0093 +
                             ((f64)(gBhConstFlt_0095 - gBhConstFlt_0093) / BH_SCENE_OPS_RADAR_NEEDLE_SMOOTH));
    gBhConstFlt_0094 = (f32)((f64)gBhConstFlt_0094 +
                             ((f64)(gBhConstFlt_0096 - gBhConstFlt_0094) / BH_SCENE_OPS_RADAR_NEEDLE_SMOOTH));

    needle_pos->x = (s16)(s32)gBhConstFlt_0093;
    needle_pos->y = (s16)(s32)gBhConstFlt_0094;
    needle_pos->z = -1;
    needle_rot->x = 0;
    needle_rot->y = BH_SCENE_OPS_RADAR_NEEDLE_YAW;
    needle_rot->z = 0;

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETPRIMCOLOR_MAX, 0xFFFFFFFFU);
    Render_Routine_003(
        needle_pos_raw,
        needle_rot_raw,
        needle_scale,
        SceneOps_AddrToPtr((u32)gBhState_0024)
    );
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_MTX_MV_MUL_6, (u32)gBhState_0024 & BH_SCENE_OPS_K0_PHYS_MASK);
    gBhState_0024 += 0x40;

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_VTX_4, SceneOps_PtrToAddr(&gGameData_0126) & BH_SCENE_OPS_K0_PHYS_MASK);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI1_0_2_4, BH_SCENE_OPS_DL_TRI1_0_2_4_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI1_0_2_4, BH_SCENE_OPS_DL_TRI1_2_4_6_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_POP_MTX, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_TEX_MOD, BH_SCENE_OPS_DL_COMBINE_TEX_MOD_W1);

    SceneOps_EmitRadarBlipTileSetup(blip_tex_phys, gRspSegment_0098, BH_SCENE_OPS_DL_LOADTLUT_16);

    for (i = 0; i < BH_SCENE_OPS_RADAR_ACTOR_SCAN_CNT; i++) {
        if ((actor->type_id == BH_SCENE_OPS_ACTOR_RADAR_TARGET) &&
            ((actor->flags_20 & BH_SCENE_OPS_ACTOR_FLAG_HIDDEN) == 0U)) {
            s32 dx_q = (s32)(player->pos_x - actor->pos_x) >> 2;
            s32 dz_q = (s32)(player->pos_z - actor->pos_z) >> 2;
            s32 dist_sq = AlienHarvesters_079(dx_q) + AlienHarvesters_079(dz_q);

            if (dist_sq >= BH_SCENE_OPS_RADAR_RING_DIST_SQ) {
                u32 pulse = (gBhState_0017 * 16U) & BH_SCENE_OPS_BYTE_MASK;

                SceneOps_EmitGfxCmd(
                    BH_SCENE_OPS_DL_SETPRIMCOLOR,
                    pulse | BH_SCENE_OPS_DL_PRIM_BEACON_BLUE
                );
                SceneAnd_015(actor->pos_x, actor->pos_z, 1);
            }
        }
        actor -= 1;
    }
}

/* Draws the corner minimap, radar grid, HUD bars, quick-action pause menu, and active overlays. */
void SceneAnd_032(void) {
    void *player_raw = SceneOps_AddrToPtr(gBhState_0019);
    const BhSceneOpsActorSlot *player = player_raw;
    void *pstate_raw = SceneOps_AddrToPtr(gBhState_0214);
    const BhSceneOpsPlayerState *pstate = pstate_raw;
    void *actors_raw = &gBhState_0007;
    const BhSceneOpsActorSlot *actors = actors_raw;
    void *vehicles_raw = &gBhState_0011;
    const BhSceneOpsVehicleSlot *vehicles = vehicles_raw;
    void *active_veh_raw = &gArenaWork_0535;
    const u8 *active_veh_indices = active_veh_raw;
    void *tlut_raw = &gGameData_0112;
    u16 *minimap_tlut = tlut_raw;
    void *pulse_raw = &gGameData_0138;
    u16 *pulse_state = pulse_raw;
    void *rot_src_a_raw = &gGameData_0136;
    const BhSceneOpsVec3s *rot_src_a = rot_src_a_raw;
    void *rot_src_b_raw = &gGameData_0137;
    const BhSceneOpsVec3s *rot_src_b = rot_src_b_raw;
    void *scale_raw = &gBhState_0022;
    BhSceneOpsVec3s *radar_scale = scale_raw;
    void *radar_grid_raw = &gArenaWork_0264;
    u32 *radar_grid = radar_grid_raw;
    BhSceneOpsVec3s radar_pos;
    BhSceneOpsVec3s radar_rot_a;
    BhSceneOpsVec3s radar_rot_b;
    u16 next_pulse;
    s16 pulse_step;
    u32 grid_phys;
    u32 vtx_quad_phys;
    s16 scale_val;
    s32 i;

    radar_rot_a = *rot_src_a;
    radar_rot_b = *rot_src_b;
    next_pulse = (u16)((*pulse_state + 1U) & BH_SCENE_OPS_HALF_MASK);
    *pulse_state = next_pulse;
    pulse_step = (s16)(((s32)next_pulse % 8) / 2);

    radar_pos.x = (s16)(gBhState_0308 - BH_SCENE_OPS_MINIMAP_POS_X_PAD);
    radar_pos.y = BH_SCENE_OPS_MINIMAP_POS_Y;
    radar_pos.z = -1;

    if (gArenaWork_0444 == BH_SCENE_OPS_MINIMAP_HIDE_MODE) {
        return;
    }

    if (gBhState_0068 == BH_SCENE_OPS_MODE_BANNER) {
        SceneAnd_016();
    } else if ((Comms_Routine_018() != 1U) &&
               (Comms_Routine_021() == 0) &&
               (gBhState_0208 != BH_SCENE_OPS_EXIT_CLEAR) &&
               (gBhState_0067 != 0)) {
        SceneAnd_017();
    }

    minimap_tlut[1] = (u16)(
        ((((pulse_step * 8) + 0x19) << 8) & 0xF800) |
        ((((pulse_step * 0x19) + 0x64) * 8) & 0x7C0) |
        (((pulse_step * 2) + 0x0A) >> 2 & 0x3E) |
        1
    );
    minimap_tlut[3] = (u16)(
        ((((pulse_step * 4) + 0x0C) << 8) & 0xF800) |
        ((((pulse_step * 0x0C) + 0x32) * 8) & 0x7C0) |
        ((pulse_step + 5) >> 2 & 0x3E) |
        1
    );

    for (i = 0; i < BH_SCENE_OPS_MINIMAP_ACTORS; i++) {
        radar_grid[i] = 0U;
    }

    for (i = 0; i < BH_SCENE_OPS_MINIMAP_ACTORS; i++) {
        const BhSceneOpsActorSlot *actor = &actors[i];
        u8 actor_type = actor->type_id;

        if (((u32)actor_type >= BH_SCENE_OPS_ACTOR_TYPE_MIN_3) ||
            ((actor_type == BH_SCENE_OPS_ACTOR_TYPE_SPECIAL_1) &&
             ((actor->state_24 == BH_SCENE_OPS_ACTOR_STATE_1) ||
              (actor->state_24 == BH_SCENE_OPS_ACTOR_STATE_F) ||
              (actor->state_24 == BH_SCENE_OPS_ACTOR_STATE_10)))) {
            s16 cell_x = (s16)((s32)((s16)(actor->pos_x - player->pos_x) + BH_SCENE_OPS_MINIMAP_COORD_OFF) >>
                               BH_SCENE_OPS_MINIMAP_CELL_SHIFT);
            s16 cell_z = (s16)((s32)((s16)(actor->pos_z - player->pos_z) + BH_SCENE_OPS_MINIMAP_COORD_OFF) >>
                               BH_SCENE_OPS_MINIMAP_CELL_SHIFT);

            if (SceneAnd_011(cell_x, cell_z, 1) != 0) {
                if (actor->type_id == BH_SCENE_OPS_ACTOR_TYPE_SPECIAL_1) {
                    if (Core_Routine_037() < BH_SCENE_OPS_MINIMAP_SFX_LIMIT) {
                        Audio_Routine_059(BH_SCENE_OPS_MINIMAP_SFX_ALERT);
                    }
                } else {
                    Audio_Routine_071((s32)actor->type_id);
                }
            } else if (gBhState_0039 == BH_SCENE_OPS_ENGINE_STATE_2) {
                Audio_Routine_071((s32)actor->type_id);
            }

            if (((actor->flags_20 & BH_SCENE_OPS_ACTOR_FLAG_HIDDEN) == 0U) &&
                (actor->type_id != BH_SCENE_OPS_ACTOR_TYPE_SPECIAL_1)) {
                SceneAnd_012((s32)cell_x, (s32)cell_z, 2U);
                SceneAnd_012((s32)cell_x, (s32)cell_z - 1, 4U);
                SceneAnd_012((s32)cell_x - 1, (s32)cell_z, 4U);
                SceneAnd_012((s32)cell_x + 1, (s32)cell_z, 4U);
                SceneAnd_012((s32)cell_x, (s32)cell_z + 1, 4U);
            }
        }
    }

    for (i = 0; i < (s32)gArenaWork_0543; i++) {
        const BhSceneOpsVehicleSlot *veh = &vehicles[active_veh_indices[i]];

        if ((SceneOps_PtrToAddr(veh) != gBhState_0019) &&
            ((gBhState_0004 != BH_SCENE_OPS_ERA_GREECE) || (veh->type_id != BH_SCENE_OPS_VEH_EXCLUDED_12))) {
            s16 cell_x = (s16)((s32)((s16)(veh->pos_x - player->pos_x) + BH_SCENE_OPS_MINIMAP_COORD_OFF) >>
                               BH_SCENE_OPS_MINIMAP_CELL_SHIFT);
            s16 cell_z = (s16)((s32)((s16)(veh->pos_z - player->pos_z) + BH_SCENE_OPS_MINIMAP_COORD_OFF) >>
                               BH_SCENE_OPS_MINIMAP_CELL_SHIFT);

            SceneAnd_012((s32)cell_x, (s32)cell_z, 1U);
            SceneAnd_012((s32)cell_x, (s32)cell_z + 1, 3U);
            SceneAnd_012((s32)cell_x - 1, (s32)cell_z, 3U);
            SceneAnd_012((s32)cell_x + 1, (s32)cell_z, 3U);
            SceneAnd_012((s32)cell_x, (s32)cell_z + 1, 3U);
        }
    }

    osWritebackDCacheAll();

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_CLR_GEOMMODE, BH_SCENE_OPS_DL_GEOM_FILTER_CLR);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PERSP_NORM, BH_SCENE_OPS_HALF_MASK);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_MTX_PROJ_LOAD, SceneOps_PtrToAddr(&gArenaWork_0260) & BH_SCENE_OPS_K0_PHYS_MASK);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_OPA_HUD);

    scale_val = (s16)(((s32)gArenaWork_0269 * -0x100 + BH_SCENE_OPS_MINIMAP_ALPHA_OFFSET) >> 7);
    radar_scale->x = scale_val;
    radar_scale->y = scale_val;
    radar_scale->z = scale_val;

    {
        void *pos_raw = &radar_pos;

        Render_Routine_003(pos_raw, NULL, scale_raw, SceneOps_AddrToPtr((u32)gBhState_0024));
    }
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_MTX_MV_MUL_6, (u32)gBhState_0024 & BH_SCENE_OPS_K0_PHYS_MASK);
    gBhState_0024 += 0x40;

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, 0U);

    if (gArenaWork_0261 == 0) {
        radar_rot_b.y = (s16)(pstate->mount_state_36 + BH_SCENE_OPS_MINIMAP_ROT_BIAS);
        radar_rot_a.y = (s16)(gBhState_0416 + BH_SCENE_OPS_MINIMAP_ROT_BIAS);
    } else {
        radar_rot_b.y = 0;
        radar_rot_a.y = 0;
        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L_CMP, 3U);
    }

    SceneOps_LoadRadarTextureAndTlut(
        SceneOps_PtrToAddr(gRspSegment_0079) & BH_SCENE_OPS_K0_PHYS_MASK,
        0U,
        BH_SCENE_OPS_DL_LOADBLK_64X64_4B,
        BH_SCENE_OPS_DL_SETTILE_DRAW_64_4B
    );
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_RADAR_W0, (u32)BH_SCENE_OPS_DL_COMBINE_RADAR_W1);

    Render_Routine_003(NULL, &radar_rot_a, NULL, SceneOps_AddrToPtr((u32)gBhState_0024));
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_MTX_MV_LOAD_ALT, (u32)gBhState_0024 & BH_SCENE_OPS_K0_PHYS_MASK);
    gBhState_0024 += 0x40;

    vtx_quad_phys = SceneOps_PtrToAddr(&gGameData_0126) & BH_SCENE_OPS_K0_PHYS_MASK;
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_VTX_4, vtx_quad_phys);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI2_QUAD, BH_SCENE_OPS_DL_TRI2_QUAD_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L_CMP, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_OPA_HUD);

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_16B_TLUT, SceneOps_PtrToAddr(&gGameData_0112) & BH_SCENE_OPS_K0_PHYS_MASK);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TILESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_TLUT, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADTLUT, BH_SCENE_OPS_DL_LOADTLUT_16);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, BH_SCENE_OPS_DL_TF_BILERP);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_DECAL, BH_SCENE_OPS_DL_COMBINE_RADAR_B_W1);

    grid_phys = SceneOps_PtrToAddr(&gArenaWork_0264) & BH_SCENE_OPS_K0_PHYS_MASK;
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_4B_T0, grid_phys);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_LOAD_4B, BH_SCENE_OPS_DL_TMEM_ADDR_LOAD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADBLOCK, BH_SCENE_OPS_DL_LOADBLK_32X32_4B);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_DRAW_32_4B, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILESIZE, BH_SCENE_OPS_DL_TILESIZE_32X32);

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_VTX_4, vtx_quad_phys);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI2_QUAD, BH_SCENE_OPS_DL_TRI2_QUAD_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_POP_MTX, 0U);

    scale_val = (s16)(((s32)gArenaWork_0269 * -0x116 + BH_SCENE_OPS_MINIMAP_ALPHA_ALT_OFF) >> 7);
    radar_scale->x = scale_val;
    radar_scale->y = scale_val;
    radar_scale->z = scale_val;

    {
        void *pos_raw = &radar_pos;

        Render_Routine_003(pos_raw, &radar_rot_a, scale_raw, SceneOps_AddrToPtr((u32)gBhState_0024));
    }
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_MTX_MV_MUL_6, (u32)gBhState_0024 & BH_SCENE_OPS_K0_PHYS_MASK);
    gBhState_0024 += 0x40;

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_OPA_HUD);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETPRIMCOLOR, BH_SCENE_OPS_DL_PRIM_MINIMAP_BG);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_TEX_MOD, BH_SCENE_OPS_DL_COMBINE_TEX_MOD_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SP_TEXTURE_ON, BH_SCENE_OPS_HALF_MASK);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, 0U);

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTIMG_4B_T7, SceneOps_PtrToAddr(gRspSegment_0109) & BH_SCENE_OPS_K0_PHYS_MASK);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_LOAD_4B_7, BH_SCENE_OPS_DL_TMEM_ADDR_MAP_TILE);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADSYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_LOADBLOCK, BH_SCENE_OPS_DL_LOADBLK_64X64_4B);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILE_DRAW_64_4B, BH_SCENE_OPS_DL_TMEM_TILE_MAP_DRAW);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETTILESIZE, BH_SCENE_OPS_DL_TILESIZE_32X32);

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_VTX_4, SceneOps_PtrToAddr(&gGameData_0127) & BH_SCENE_OPS_K0_PHYS_MASK);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_TRI2_QUAD, BH_SCENE_OPS_DL_TRI2_QUAD_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SP_TEXTURE_ON, BH_SCENE_OPS_DL_SP_TEXTURE_SCALE);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SET_GEOMMODE, BH_SCENE_OPS_DL_GEOM_CULL_BACK);

    SceneAnd_025();
    Comms_Routine_035();

    if ((Core_Routine_031(0, BH_SCENE_OPS_BTN_QUICK_ACTION) != 0) && (player->type_id != 0U)) {
        Comms_Routine_033();
    }

    gBhState_0231 = BH_SCENE_OPS_MINIMAP_HUD_R;
    gBhState_0224 = BH_SCENE_OPS_MINIMAP_HUD_R;
    gBhState_0233 = BH_SCENE_OPS_MINIMAP_HUD_G;
    gBhState_0226 = BH_SCENE_OPS_MINIMAP_HUD_G;
    gBhState_0235 = BH_SCENE_OPS_MINIMAP_HUD_B;
    gBhState_0228 = BH_SCENE_OPS_MINIMAP_HUD_B;
    gBhState_0230 = 0;
    gBhState_0237 = BH_SCENE_OPS_MINIMAP_HUD_A;

    if (Comms_Routine_024(
            BH_SCENE_OPS_MINIMAP_COMMS_A0,
            BH_SCENE_OPS_MINIMAP_COMMS_A1,
            BH_SCENE_OPS_MINIMAP_COMMS_A2
        ) != 0) {
        SceneAnd_016();
        if (Comms_Routine_022() != 0) {
            gBhState_0231 = BH_SCENE_OPS_MINIMAP_HUD_R;
            gBhState_0224 = BH_SCENE_OPS_MINIMAP_HUD_R;
            gBhState_0233 = BH_SCENE_OPS_MINIMAP_HUD_G;
            gBhState_0226 = BH_SCENE_OPS_MINIMAP_HUD_G;
            gBhState_0235 = BH_SCENE_OPS_MINIMAP_HUD_B;
            gBhState_0228 = BH_SCENE_OPS_MINIMAP_HUD_B;
            gBhState_0230 = 0;
            gBhState_0237 = BH_SCENE_OPS_MINIMAP_HUD_A;
            SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
            Comms_Routine_020();
        }
    }

    WaveAnd_014();
    if (gArenaWork_0259 >= BH_SCENE_OPS_MENU_FADE_MIN) {
        SceneAnd_029();
    } else {
        gArenaWork_0258 = 0;
    }

    Comms_Routine_043();
    WaveAnd_089();
    SceneAnd_031();

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SP_TEXTURE_OFF, BH_SCENE_OPS_DL_SP_TEXTURE_SCALE);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_COMBINE_DECAL, BH_SCENE_OPS_DL_COMBINE_DECAL_W1);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_0E, 0U);
}

/* Records elapsed CPU cycle count for the current profiler row and advances the row cursor. */
void SceneAnd_033(void) {
    void *rows_raw = &gArenaWork_0275;
    BhSceneOpsProfilerRow *rows = rows_raw;
    u32 count;

    gGameData_0139 = gGameData_0140;
    count = osGetCount();
    gGameData_0140 = count;
    rows[gArenaWork_0274].lanes[gArenaWork_0277] = count - gGameData_0139;

    gArenaWork_0274 += 1U;
    if (gArenaWork_0274 >= (u32)BH_SCENE_OPS_PROF_ROWS) {
        gArenaWork_0274 = 0U;
    }
}

/* Captures the baseline CPU cycle counter at the start of a profiled frame section. */
void SceneAnd_034(void) {
    gGameData_0140 = osGetCount();
}

/* Renders the 32-row horizontal performance profiler bars and advances the active frame lane. */
void SceneAnd_035(void) {
    void *rows_raw = &gArenaWork_0275;
    BhSceneOpsProfilerRow *rows = rows_raw;
    s32 row_idx;
    s32 bar_y_bot;
    s32 bar_y_top;

    if (gBhState_0138 == 0) {
        return;
    }

    Comms_Routine_006();
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_14, BH_SCENE_OPS_DL_CYC_FILL);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_FILL_MODE);

    bar_y_bot = BH_SCENE_OPS_PROF_BAR_Y_BOT;
    bar_y_top = BH_SCENE_OPS_PROF_BAR_Y_TOP;

    for (row_idx = BH_SCENE_OPS_PROF_ROWS - 1; row_idx >= 0; row_idx--) {
        u64 total_cycles = 0ULL;
        u32 width;
        s32 lane_idx;
        s32 color_r;
        s32 color_g;
        s32 color_b;
        s32 fill_color16;
        u32 fill_w0;
        u32 fill_w1;

        for (lane_idx = BH_SCENE_OPS_PROF_LANES - 1; lane_idx >= 0; lane_idx--) {
            total_cycles += (u64)rows[row_idx].lanes[lane_idx];
        }

        total_cycles >>= ((u32)(s32)gBhState_0411 & BH_SCENE_OPS_SHIFT_MASK_64);
        if (total_cycles >= (u64)BH_SCENE_OPS_PROF_CLAMP_THRESH) {
            width = BH_SCENE_OPS_PROF_MAX_WIDTH;
        } else {
            width = (u32)total_cycles;
        }

        color_g = ((row_idx & 2) != 0) ? BH_SCENE_OPS_PROF_COLOR_G : 0;
        color_b = ((row_idx & 1) != 0) ? BH_SCENE_OPS_PROF_COLOR_B : 0;
        color_r = ((row_idx & 4) != 0) ? BH_SCENE_OPS_PROF_COLOR_R : 0;
        fill_color16 = color_r + color_b + color_g;

        SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
        SceneOps_EmitGfxCmd(
            BH_SCENE_OPS_DL_SETFILLCOLOR,
            (((u32)fill_color16) << 16) | ((u32)fill_color16 & BH_SCENE_OPS_HALF_MASK)
        );

        fill_w0 = BH_SCENE_OPS_DL_FILLRECT |
                  (((width + BH_SCENE_OPS_PROF_BAR_X) & BH_SCENE_OPS_FILL_COORD_MASK) << BH_SCENE_OPS_DL_FILLRECT_X_SHIFT) |
                  (((u32)bar_y_bot & BH_SCENE_OPS_FILL_COORD_MASK) << BH_SCENE_OPS_DL_FILLRECT_Y_SHIFT);
        fill_w1 = (((u32)bar_y_top & BH_SCENE_OPS_FILL_COORD_MASK) << BH_SCENE_OPS_DL_FILLRECT_Y_SHIFT) |
                  BH_SCENE_OPS_DL_FILLRECT_XH_WORD;
        SceneOps_EmitGfxCmd(fill_w0, fill_w1);

        bar_y_bot -= BH_SCENE_OPS_PROF_BAR_STEP;
        bar_y_top -= BH_SCENE_OPS_PROF_BAR_STEP;
    }

    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_PIPESYNC, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_H_14, 0U);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SET_GEOMMODE, BH_SCENE_OPS_DL_GEOM_ZBUF);
    SceneOps_EmitGfxCmd(BH_SCENE_OPS_DL_SETOTHERMODE_L, BH_SCENE_OPS_DL_RM_ZB_OPA_SURF);

    rows[0].lanes[gArenaWork_0277] = gGameData_0142 - gGameData_0141;
    gArenaWork_0277 += 1U;
    if (gArenaWork_0277 >= (u32)BH_SCENE_OPS_PROF_LANES) {
        gArenaWork_0277 = 0U;
    }

    for (row_idx = BH_SCENE_OPS_PROF_ROWS - 1; row_idx >= 0; row_idx--) {
        rows[row_idx].lanes[gArenaWork_0277] = 0U;
    }

    gArenaWork_0274 = 1U;
}

/* Resets the HUD indicator palette and threshold state bytes in gArenaWork_0278. */
void SceneAnd_036(void) {
    void *hud_work_raw = &gArenaWork_0278;
    BhSceneOpsHudPaletteWork *hud_work = hud_work_raw;

    hud_work->slot_69 = 0U;
    hud_work->slot_6A = 0U;
    hud_work->slot_6B = 0U;
    hud_work->slot_6C = 0U;
    hud_work->slot_6F = 0x0FU;
    hud_work->slot_70 = 0U;
    hud_work->slot_71 = 0x14U;
    hud_work->slot_72 = 0xE6U;
    hud_work->slot_73 = 0x1EU;
    hud_work->slot_74 = 0x14U;
    hud_work->slot_75 = 0xE6U;
    hud_work->slot_76 = 0x1EU;
    hud_work->slot_6D = 0U;
    hud_work->slot_68 = 0U;
    hud_work->slot_67 = 0U;
    hud_work->slot_6E = 0U;
    hud_work->slot_77 = 0x0AU;
    hud_work->slot_78 = 0x1EU;
    hud_work->slot_79 = 0x96U;
    hud_work->slot_7A = 0x0AU;
    hud_work->slot_7B = 0x1EU;
    hud_work->slot_7C = 0x96U;
    hud_work->slot_7D = 0x0AU;
    hud_work->slot_7E = 0x1EU;
    hud_work->slot_7F = 0x96U;
}
