/* Era portal gate animation/sector transitions and comet/apocalypse progression sequences for Body Harvest. */
#include "game_api.h"
#include "player/player_control_and_combat_state.h"

STATIC_ASSERT(sizeof(BhPlayerStateGfxCmd) == 8, "BhPlayerStateGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhPortalEntry) == 0x0A, "BhPortalEntry must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhEraPortalList) == 0x50, "BhEraPortalList must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhEraSectorGateMasks) == 0x0C, "BhEraSectorGateMasks must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhPlayerStateResetSlot) == 0x18, "BhPlayerStateResetSlot must be 0x18 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhPlayerState_AddrToPtr(u32 addr) {
    BhPlayerStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns a pointer to the current era's 8-entry portal table inside gBhConst_0002. */
static BhPortalEntry *BhPlayerState_GetCurrentEraPortals(void) {
    void *table_raw = &gBhConst_0002;
    BhEraPortalList *eras = table_raw;

    return eras[gBhState_0004 - 1].entries;
}

/* Appends an RSP/RDP display list command to gBhState_0023 and optionally advances the write cursor. */
static void BhPlayerState_WriteGfxCmd(u32 word0, u32 word1, s32 advance) {
    void *cmd_raw = BhPlayerState_AddrToPtr(gBhState_0023);
    BhPlayerStateGfxCmd *cmd = cmd_raw;

    if (advance != 0) {
        gBhState_0023 += (u32)sizeof(BhPlayerStateGfxCmd);
    }
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument ABI. */
static s32 BhPlayerState_TestWorldBitmask(s32 high_word, u32 bit_index) {
    BhPlayerStateFnBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.bitmask_test_fn(high_word, bit_index);
}

/* Generates a randomized XZ world coordinate near the active player/vehicle position. */
static void BhPlayerState_SampleJitteredXZ(s16 *out_x, s16 *out_z) {
    void *player_raw = BhPlayerState_AddrToPtr(gBhState_0019);
    const BhPlayerStateEntityPos *player = player_raw;

    *out_x = (s16)(((Core_Routine_037() / BH_COMET_JITTER_DIV) + player->pos_x) - BH_COMET_JITTER_COORD_OFFSET);
    *out_z = (s16)(((Core_Routine_037() / BH_COMET_JITTER_DIV) + player->pos_z) - BH_COMET_JITTER_COORD_OFFSET);
}

/* Computes a faded RGB5551 palette entry or updates global sky channels during comet stages. */
static s32 BhPlayerState_FadeChannel(u8 color, s16 ticks, s32 to_black) {
    if (to_black != 0) {
        return TerrainCollision_099(0, (u8)((s32)color / 2), ticks, BH_COMET_FADE_STAGE3_DURATION);
    }
    return TerrainCollision_099((s32)color / 2, color, ticks, BH_COMET_FADE_STAGE2_DURATION);
}

/* Packs faded R/G/B channels into a 16-bit N64 RGBA5551 palette word. */
static u16 BhPlayerState_PackFadedPaletteColor(u8 r, u8 g, u8 b, s16 ticks, s32 to_black) {
    s32 r5 = BhPlayerState_FadeChannel(r, ticks, to_black);
    s32 g5 = BhPlayerState_FadeChannel(g, ticks, to_black);
    s32 b5 = BhPlayerState_FadeChannel(b, ticks, to_black);

    return (u16)(((r5 << 11) + (g5 << 6) + (b5 * 2)) & 0xFFFF);
}

/* Rebuilds the 256-entry palette, sky gradient, and ambient lighting for an active comet fade stage. */
static void BhPlayerState_UpdateFadePalette(s16 ticks, s32 to_black) {
    void *tilemap_raw = &gArenaWork_0088;
    void *pal_raw = &gArenaWork_0068;
    u16 *palette = pal_raw;
    u8 r;
    u8 g;
    u8 b;
    s32 i;
    s32 sky_top;
    s32 sky_bot;

    PlayerControl_001(gArenaWork_0320, gArenaWork_0321, tilemap_raw, 0U);
    if (ticks == 0) {
        return;
    }

    for (i = 0; i < BH_COMET_PALETTE_ENTRY_COUNT; i++) {
        Render_Routine_019((u8)i, &r, &g, &b);
        palette[i] = BhPlayerState_PackFadedPaletteColor(r, g, b, ticks, to_black);
    }

    Render_Routine_019(gArenaWork_0065, &r, &g, &b);
    sky_top = (s32)BhPlayerState_PackFadedPaletteColor(r, g, b, (s16)(ticks - 1), to_black);
    Render_Routine_019(gArenaWork_0066, &r, &g, &b);
    sky_bot = (s32)BhPlayerState_PackFadedPaletteColor(r, g, b, (s16)(ticks - 1), to_black);
    Render_Routine_018(sky_top, sky_bot);
    Render_Routine_021();

    gBhState_0057 = (s8)BhPlayerState_FadeChannel((u8)gBhConst_0010, ticks, to_black);
    gBhState_0058 = BhPlayerState_FadeChannel((u8)gBhConst_0011, ticks, to_black);
    gBhState_0147 = (u8)BhPlayerState_FadeChannel((u8)gBhConst_0012, ticks, to_black);
}

/* Resets all portal animation states for the active era and triggers initial sector gate checks. */
void PlayerControl_037(void) {
    BhPortalEntry *portals = BhPlayerState_GetCurrentEraPortals();
    s32 i;

    for (i = 0; i < BH_PORTAL_PER_ERA_COUNT; i++) {
        portals[i].anim_state = 0;
    }
    PlayerControl_036();
}

/* Renders visible portal barriers for the active era within the camera frustum. */
void PlayerControl_038(void) {
    BhPortalEntry *portals;
    void *cam_raw;
    const BhPlayerStateCamAnchor *cam;
    s32 i;

    if (gBhState_0004 == BH_PORTAL_ERA_COMET) {
        return;
    }

    BhPlayerState_WriteGfxCmd(BH_PORTAL_GFX_SETOTHERMODE_L_0, BH_PORTAL_GFX_SETOTHERMODE_L_1, 1);
    BhPlayerState_WriteGfxCmd(BH_PORTAL_GFX_CLEARGEOM_0, BH_PORTAL_GFX_GEOM_MODE_BITS, 1);
    BhPlayerState_WriteGfxCmd(BH_PORTAL_GFX_SETCOMBINE_0, BH_PORTAL_GFX_SETCOMBINE_1, 1);
    BhPlayerState_WriteGfxCmd(BH_PORTAL_GFX_PIPESYNC_0, 0U, 1);

    portals = BhPlayerState_GetCurrentEraPortals();
    cam_raw = BhPlayerState_AddrToPtr(gBhState_0214);
    cam = cam_raw;

    for (i = 0; i < BH_PORTAL_PER_ERA_COUNT; i++) {
        const BhPortalEntry *portal = &portals[i];
        s16 world_x;
        s16 world_z;

        if (portal->kind_or_dir == BH_PORTAL_KIND_END) {
            return;
        }

        world_x = (s16)((u32)(u8)portal->tile_x << BH_PORTAL_TILE_TO_WORLD_SHIFT);
        world_z = (s16)((u32)(u8)portal->tile_z << BH_PORTAL_TILE_TO_WORLD_SHIFT);

        if ((PlayerControl_031((s16)(gArenaWork_0159 - BH_PORTAL_CULL_X_MIN_OFF),
                               (s16)(gArenaWork_0160 - BH_PORTAL_CULL_Z_MIN_OFF),
                               (s16)(gArenaWork_0159 + BH_PORTAL_CULL_XZ_MAX_OFF),
                               (s16)(gArenaWork_0160 + BH_PORTAL_CULL_XZ_MAX_OFF),
                               &world_x, &world_z, &world_x, &world_z) != 0) &&
            (PlayerControl_021((s16)((u32)(u8)portal->tile_x << BH_PORTAL_TILE_TO_WORLD_SHIFT),
                               (s16)((u32)(u8)portal->tile_z << BH_PORTAL_TILE_TO_WORLD_SHIFT),
                               BH_PORTAL_VIS_RADIUS, (s16)(s32)cam->pos_x, (s16)(s32)cam->pos_z,
                               BH_PORTAL_CAM_YAW_BASE - gBhState_0416) != 0)) {
            s16 portal_x = (s16)((u32)(u8)portal->tile_x << BH_PORTAL_TILE_TO_WORLD_SHIFT);
            s16 portal_z = (s16)((u32)(u8)portal->tile_z << BH_PORTAL_TILE_TO_WORLD_SHIFT);
            s32 anim_val = portal->anim_state;
            s32 abs_anim = (anim_val < 0) ? -anim_val : anim_val;

            PlayerControl_012(portal_x, portal_z);
            PlayerControl_035(portal_x, portal->pos_y, portal_z, abs_anim & 0xFF,
                              (s16)(((s32)portal->kind_or_dir << BH_PORTAL_RENDER_YAW_SHIFT) +
                                    BH_PORTAL_RENDER_YAW_BIAS));
        }
    }

    BhPlayerState_WriteGfxCmd(BH_PORTAL_GFX_SETGEOM_0, BH_PORTAL_GFX_GEOM_MODE_BITS, 1);
    BhPlayerState_WriteGfxCmd(BH_PORTAL_GFX_PIPESYNC_0, 0U, 0);
}

/* Returns 1 if entity movement to (pos_x, pos_y, pos_z) is clear of open-portal collision barriers, or 0 if blocked. */
s32 PlayerControl_039(s16 pos_x, s16 pos_y, s16 pos_z, s16 *entity_ptr) {
    s32 ground_y = PlayerControl_012(pos_x, pos_z) >> BH_PORTAL_TILE_TO_WORLD_SHIFT;
    BhPortalEntry *portals;
    s32 i;

    if (ground_y < gArenaWork_0009) {
        ground_y = gArenaWork_0009;
    }
    if (entity_ptr != BhPlayerState_AddrToPtr(gBhState_0019)) {
        return 1;
    }

    portals = BhPlayerState_GetCurrentEraPortals();
    for (i = 0; i < BH_PORTAL_PER_ERA_COUNT; i++) {
        const BhPortalEntry *portal = &portals[i];

        if (portal->anim_state == BH_PORTAL_ANIM_OPEN) {
            s32 dx = ABS(((s32)portal->tile_x * BH_PORTAL_TILE_WORLD_SCALE) - (s32)pos_x);
            s32 dz = ABS(((s32)portal->tile_z * BH_PORTAL_TILE_WORLD_SCALE) - (s32)pos_z);
            s32 dy = ABS((s32)portal->pos_y - (s32)pos_y);
            u32 dist_sq = (u32)((dx * dx) + (dz * dz) + (dy * dy));
            s16 dist = (s16)(s32)sqrtf((f32)dist_sq);

            if (((u32)dist < BH_PORTAL_CLEAR_MIN_DIST) ||
                (((u32)dist < BH_PORTAL_CLEAR_MAX_DIST) &&
                 ((ground_y + BH_PORTAL_CLEAR_MIN_Y_MARGIN) < (s32)portal->pos_y))) {
                return 0;
            }
        }
    }

    return 1;
}

/* Advances portal opening animations and switches the active map sector when the player crosses an open portal. */
void PlayerControl_040(void) {
    void *player_raw = BhPlayerState_AddrToPtr(gBhState_0019);
    const BhPlayerStateEntityPos *player = player_raw;
    BhPortalEntry *portals;
    s32 i;

    if (gBhState_0004 == BH_PORTAL_ERA_COMET) {
        return;
    }

    if (gArenaWork_0565 == BH_PORTAL_ERA_COMET) {
        gBhState_0051 = TerrainCollision_106(player->pos_x, player->pos_z);
        TerrainCollision_103();
        AlienHarvesters_095();
    }

    portals = BhPlayerState_GetCurrentEraPortals();
    for (i = 0; i < BH_PORTAL_PER_ERA_COUNT; i++) {
        BhPortalEntry *portal = &portals[i];

        if (portal->kind_or_dir == BH_PORTAL_KIND_END) {
            return;
        }

        if ((portal->anim_state != 0) && (portal->anim_state < BH_PORTAL_ANIM_OPEN)) {
            s8 next_anim = (s8)(portal->anim_state + BH_PORTAL_ANIM_STEP);

            portal->anim_state = (s8)(next_anim - (next_anim % 2));
        }

        if (portal->anim_state >= BH_PORTAL_ANIM_OPEN) {
            s32 portal_x = (s32)portal->tile_x * BH_PORTAL_TILE_WORLD_SCALE;
            s32 dx = ABS((s32)player->pos_x - portal_x);

            if (dx < BH_PORTAL_TRIGGER_DIST) {
                s32 portal_z = (s32)portal->tile_z * BH_PORTAL_TILE_WORLD_SCALE;
                s32 dz = ABS((s32)player->pos_z - portal_z);

                if (dz < BH_PORTAL_TRIGGER_DIST) {
                    if (portal->kind_or_dir == BH_PORTAL_KIND_NS) {
                        gBhState_0051 = (portal_z < (s32)player->pos_z) ? (s32)portal->sector_pos
                                                                        : (s32)portal->sector_neg;
                    } else {
                        gBhState_0051 = (portal_x < (s32)player->pos_x) ? (s32)portal->sector_pos
                                                                        : (s32)portal->sector_neg;
                    }
                    TerrainCollision_103();
                    AlienHarvesters_095();
                    gGameData_0169 = BH_PORTAL_TRANSITION_COOLDOWN;
                }
            }
        }
    }

    if (gGameData_0169 > 0U) {
        gGameData_0169 -= 1U;
    }
}

/* Attempts to open all sector-linked portal gates enabled for the current era and map sector. */
void PlayerControl_041(void) {
    void *masks_raw = &gGameData_0371;
    const BhEraSectorGateMasks *era_masks = masks_raw;
    BhPortalEntry *portals = BhPlayerState_GetCurrentEraPortals();
    s32 gate_idx;

    for (gate_idx = 0; gate_idx < BH_PORTAL_GATE_BIT_COUNT; gate_idx++) {
        u16 sector_mask = era_masks[gBhState_0004 - 1].masks[gBhState_0051];

        /* Retail debug log stub (stripped printf in ROM). */
        osSyncPrintf("%d,%d : %d\n", gBhState_0004, gBhState_0051, (s32)sector_mask);

        if ((sector_mask & (u16)(1U << gate_idx)) != 0U) {
            BhPortalEntry *portal = &portals[gate_idx];

            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf("try to open gate: %d\n", gate_idx);

            if (portal->anim_state != BH_PORTAL_ANIM_OPEN) {
                s8 abs_anim = (portal->anim_state < 0) ? (s8)(-portal->anim_state) : portal->anim_state;
                s16 world_x = (s16)((u32)(u8)portal->tile_x << BH_PORTAL_TILE_TO_WORLD_SHIFT);
                s16 world_y = portal->pos_y;
                s16 world_z = (s16)((u32)(u8)portal->tile_z << BH_PORTAL_TILE_TO_WORLD_SHIFT);

                portal->anim_state = (s8)(abs_anim + 1);
                DestructiblesAnd_031(world_x, world_y, world_z, BH_PORTAL_FX_ARG_100, BH_PORTAL_FX_KIND_3);
                DestructiblesAnd_031(world_x, world_y, world_z, BH_PORTAL_FX_ARG_50, BH_PORTAL_FX_KIND_3);
                HudAnd_070(world_x, world_y, world_z, BH_PORTAL_HUD_PARAM_500,
                           BH_PORTAL_HUD_COLOR_R, BH_PORTAL_HUD_COLOR_G, BH_PORTAL_HUD_COLOR_B);
            }
        }
    }
}

/* Reverses a portal's opening animation counter to close it when not suppressed by gBhState_0433. */
void PlayerControl_042(s32 portal_idx) {
    BhPortalEntry *portals = BhPlayerState_GetCurrentEraPortals();
    BhPortalEntry *portal = &portals[portal_idx & 0xFF];
    s8 anim = portal->anim_state;

    if ((anim > 0) && (gBhState_0433 == 0)) {
        portal->anim_state = (s8)(-anim);
    }
}

/* Resets the comet/apocalypse sequence back to the idle state. */
void PlayerControl_043(void) {
    gArenaWork_0331 = BH_COMET_STAGE_IDLE;
    gGameData_0170 = 0U;
}

/* Advances the comet/apocalypse sequence directly to the impact stage. */
void PlayerControl_044(void) {
    gArenaWork_0331 = BH_COMET_STAGE_IMPACT;
    gGameData_0170 = 0U;
}

/* Steps the comet/apocalypse state machine and spawns tremor, debris, ring, and beam effects. */
void PlayerControl_045(void) {
    u8 stage = gArenaWork_0331;
    s16 fx_x;
    s16 fx_z;
    s16 ground_y;

    if (gGameData_0170 == 0U) {
        if ((stage == BH_COMET_STAGE_IDLE) &&
            ((gBhState_0180 >= (s16)((s32)gBhConst_0184 - 2)) ||
             (BhPlayerState_TestWorldBitmask(0, BH_COMET_BITMASK_TRIGGER) != 0))) {
            gArenaWork_0331 = BH_COMET_STAGE_TREMORS;
            gGameData_0170 = BH_COMET_TIMER_WARNING;
            stage = BH_COMET_STAGE_TREMORS;
        } else if ((stage == BH_COMET_STAGE_TREMORS) &&
                   ((gBhState_0180 >= (s16)((s32)gBhConst_0184 - 1)) ||
                    (BhPlayerState_TestWorldBitmask(0, BH_COMET_BITMASK_TRIGGER) != 0))) {
            gArenaWork_0331 = BH_COMET_STAGE_SKY_SHIFT;
            gGameData_0170 = BH_COMET_TIMER_WARNING;
            stage = BH_COMET_STAGE_SKY_SHIFT;
        } else if ((stage == BH_COMET_STAGE_SKY_SHIFT) &&
                   ((gBhState_0180 >= (s16)gBhConst_0184) ||
                    (BhPlayerState_TestWorldBitmask(0, BH_COMET_BITMASK_TRIGGER) != 0))) {
            void *slots_raw = &gBhState_0065;
            BhPlayerStateResetSlot *slots = slots_raw;
            s16 slot_idx;

            gArenaWork_0331 = BH_COMET_STAGE_IMPACT;
            gGameData_0170 = BH_COMET_TIMER_IMPACT;
            GameLoop_065();
            for (slot_idx = BH_COMET_ACTIVE_SLOT_MAX; slot_idx > 0; slot_idx--) {
                slots[slot_idx].active_00 = 0U;
                VehiclePhysics_153((s32)slot_idx, 1);
            }
            CameraAnd_060();
            stage = BH_COMET_STAGE_IMPACT;
        } else if ((stage == BH_COMET_STAGE_IMPACT) && (gBhState_0004 != BH_PORTAL_ERA_COMET)) {
            void *player_raw = BhPlayerState_AddrToPtr(gBhState_0019);
            const BhPlayerStateEntityPos *player = player_raw;

            Render_Routine_048(BH_COMET_RENDER_FLASH_PARAM, 0);
            WeaponsAnd_051(player_raw);
            WeaponsAnd_051(player_raw);
            DestructiblesAnd_039(player->pos_x, player->pos_y, player->pos_z,
                                 BH_COMET_BLAST_RADIUS, BH_COMET_BLAST_KIND);
            gArenaWork_0331 = BH_COMET_STAGE_AFTERMATH;
            stage = BH_COMET_STAGE_AFTERMATH;
        }
    }

    if ((stage == BH_COMET_STAGE_IMPACT) && (gGameData_0170 == BH_COMET_COMMS_MSG_TICK) &&
        (gBhState_0004 != BH_PORTAL_ERA_COMET)) {
        Comms_Routine_027(BH_COMET_COMMS_MSG_ID);
        stage = gArenaWork_0331;
    }

    if (gGameData_0170 != 0U) {
        gGameData_0170 -= 1U;
    }

    if ((stage == BH_COMET_STAGE_TREMORS) && ((gBhState_0017 % 5U) == 0U)) {
        BhPlayerState_SampleJitteredXZ(&fx_x, &fx_z);
        ground_y = (s16)(PlayerControl_012(fx_x, fx_z) >> BH_PORTAL_TILE_TO_WORLD_SHIFT);
        HudAnd_011(fx_x, ground_y, fx_z, 0, BH_COMET_COLOR_BIAS, 0,
                   0x32U, 0xA0U, (u8)((Core_Routine_037() % 5) + 5), 0xAU, 0xFFU, 0xFFU, 0xFFU);
        stage = gArenaWork_0331;
    }

    if (stage == BH_COMET_STAGE_SKY_SHIFT) {
        u32 frame_tick = gBhState_0017;

        if ((frame_tick % 3U) == 0U) {
            BhPlayerState_SampleJitteredXZ(&fx_x, &fx_z);
            ground_y = (s16)(PlayerControl_012(fx_x, fx_z) >> BH_PORTAL_TILE_TO_WORLD_SHIFT);
            HudAnd_011(fx_x, ground_y, fx_z, 0, BH_COMET_COLOR_BIAS, 0,
                       0x50U, 0xA0U, (u8)((Core_Routine_037() % 10) + 5), 0xAU, 0xFFU, 0xFFU, 0xFFU);
        }
        if ((frame_tick % 9U) == 0U) {
            BhPlayerState_SampleJitteredXZ(&fx_x, &fx_z);
            ground_y = (s16)(PlayerControl_012(fx_x, fx_z) >> BH_PORTAL_TILE_TO_WORLD_SHIFT);
            DestructiblesAnd_036(fx_x, ground_y, fx_z, 0x32, 0U, NULL);
        }
    }

    if ((gArenaWork_0331 == BH_COMET_STAGE_IMPACT) || (gArenaWork_0331 == BH_COMET_STAGE_AFTERMATH)) {
        u32 frame_tick = gBhState_0017;

        if ((frame_tick & 7U) == 0U) {
            s16 ring_xz[2];
            u8 ring_rgb[3];

            BhPlayerState_SampleJitteredXZ(&ring_xz[0], &ring_xz[1]);
            ring_rgb[0] = (u8)((Core_Routine_037() / BH_COMET_COLOR_DIV) + BH_COMET_COLOR_BIAS);
            ring_rgb[1] = (u8)((Core_Routine_037() / BH_COMET_COLOR_DIV) + BH_COMET_COLOR_BIAS);
            ring_rgb[2] = (u8)((Core_Routine_037() / BH_COMET_COLOR_DIV) + BH_COMET_COLOR_BIAS);
            PlayerControl_024(ring_xz, BH_COMET_RING_SIZE_A, BH_COMET_RING_SIZE_B,
                              BH_COMET_RING_STATE, ring_rgb,
                              BH_COMET_RING_EXP_A, BH_COMET_RING_EXP_B, 0U);
        }
        if ((frame_tick % 5U) == 0U) {
            BhPlayerState_SampleJitteredXZ(&fx_x, &fx_z);
            ground_y = (s16)(PlayerControl_012(fx_x, fx_z) >> BH_PORTAL_TILE_TO_WORLD_SHIFT);
            DestructiblesAnd_036(fx_x, ground_y, fx_z,
                                 (s32)(((u32)((Core_Routine_037() % 50) + 0x3C)) & 0xFFFFU), 0U, NULL);
        }
        if ((frame_tick % 10U) == 3U) {
            BhPlayerState_SampleJitteredXZ(&fx_x, &fx_z);
            ground_y = (s16)(PlayerControl_012(fx_x, fx_z) >> BH_PORTAL_TILE_TO_WORLD_SHIFT);
            HudAnd_078(fx_x, ground_y, fx_z, fx_x, (s16)(ground_y + BH_COMET_BEAM_HEIGHT_OFF),
                       fx_z, BH_COMET_BEAM_KIND);
        }
    }
}

/* Updates terrain palette, sky, and ambient lighting fades during comet sequence stages 2-4. */
void PlayerControl_046(void) {
    if (gArenaWork_0331 == BH_COMET_STAGE_IDLE) {
        return;
    }

    if (gArenaWork_0331 == BH_COMET_STAGE_SKY_SHIFT) {
        BhPlayerState_UpdateFadePalette((s16)gGameData_0170, 0);
    }

    if ((gArenaWork_0331 == BH_COMET_STAGE_IMPACT) || (gArenaWork_0331 == BH_COMET_STAGE_AFTERMATH)) {
        BhPlayerState_UpdateFadePalette((s16)gGameData_0170, 1);
    }
}

/* Triggers the standard comet alert/screen-shake countdown timer. */
void PlayerControl_047(void) {
    gGameData_0171 = BH_COMET_ALERT_TIMER_VALUE;
}

/* Triggers the comet alert countdown timer and enables its secondary display flag. */
void PlayerControl_048(void) {
    gGameData_0171 = BH_COMET_ALERT_TIMER_VALUE;
    gGameData_0172 = 1U;
}
