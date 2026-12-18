/* Warp beacon initialization, teleportation sequence, vehicle knockback, and beacon model rendering. */
#include "game_api.h"
#include "render/scene_and_models_dispatch.h"

STATIC_ASSERT(sizeof(BhSceneDispGfxCmd) == 8, "BhSceneDispGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhSceneDispVtx) == 16, "BhSceneDispVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhSceneDispVec3s) == 6, "BhSceneDispVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhSceneDispCoordXZ) == 4, "BhSceneDispCoordXZ must be 4 bytes");
STATIC_ASSERT(sizeof(BhSceneDispBeaconEntry) == 4, "BhSceneDispBeaconEntry must be 4 bytes");
STATIC_ASSERT(sizeof(BhSceneDispEraBeacons) == 0x18, "BhSceneDispEraBeacons must be 24 bytes");
STATIC_ASSERT(sizeof(BhSceneDispWarpPoint) == 8, "BhSceneDispWarpPoint must be 8 bytes");
STATIC_ASSERT(sizeof(BhSceneDispHitboxSlot) == 0x30, "BhSceneDispHitboxSlot must be 48 bytes");
STATIC_ASSERT(sizeof(BhSceneDispSlot12) == 0x12, "BhSceneDispSlot12 must be 18 bytes");
STATIC_ASSERT(sizeof(BhSceneDispVehicle) == 0x5C, "BhSceneDispVehicle must be 92 bytes");
STATIC_ASSERT(sizeof(BhSceneDispVehicleSpec) == 0x70, "BhSceneDispVehicleSpec must be 112 bytes");
STATIC_ASSERT(sizeof(BhSceneDispCameraState) == 0x44, "BhSceneDispCameraState must be 68 bytes");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *BhSceneDisp_ResolveAddr(u32 addr) {
    BhSceneDispAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhSceneDisp_ExtractAddr(const void *ptr) {
    BhSceneDispAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

/* Returns the 6-beacon block for the specified 1-based era index. */
static BhSceneDispBeaconEntry *BhSceneDisp_GetEraBeacons(s32 era_id) {
    void *raw = &gBhConst_0209;
    BhSceneDispEraBeacons *era1_beacons = raw;

    return era1_beacons[era_id - 1].beacons;
}

/* Returns the active player/vehicle entity pointed to by gBhState_0019. */
static BhSceneDispVehicle *BhSceneDisp_GetPlayerEntity(void) {
    return BhSceneDisp_ResolveAddr(gBhState_0019);
}

/* Tests a world bitmask flag via BhWorld_TestBitmaskPair's binary two-argument ABI. */
static s32 BhSceneDisp_TestWorldBitmask(s32 high_word, u32 bit_index) {
    BhSceneDispAddrConv conv = { 0 };

    conv.ptr = BhWorld_TestBitmaskPair;
    return conv.bitmask_test_fn(high_word, bit_index);
}

/* Launches a cutscene sequence via AlienHarvesters_035's three-argument ABI. */
static void BhSceneDisp_StartCutscene(void *callback, s16 cutscene_id, s32 flag) {
    BhSceneDispAddrConv conv = { 0 };

    conv.ptr = AlienHarvesters_035;
    conv.start_cutscene_fn(callback, cutscene_id, flag);
}

/* Registers a collision hitbox via WeaponsAnd_084's 13-argument binary ABI. */
static s32 BhSceneDisp_RegisterHitbox(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_y,
    s16 half_z,
    void (*on_hit)(s16, s16),
    void (*on_tick)(s32, s16)
) {
    BhSceneDispAddrConv conv = { 0 };

    conv.ptr = WeaponsAnd_084;
    return conv.register_hitbox_fn(
        kind,
        hitbox_id,
        pos_x,
        pos_y,
        pos_z,
        vel_x,
        vel_y,
        vel_z,
        half_x,
        half_y,
        half_z,
        on_hit,
        on_tick
    );
}

/* Appends one 64-bit RSP/RDP command to the primary display list cursor at gBhState_0023. */
static void BhSceneDisp_EmitPrimaryCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhSceneDisp_ResolveAddr(gBhState_0023);
    BhSceneDispGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhSceneDispGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends one 64-bit RSP/RDP command to the secondary display list cursor at gBhState_0266. */
static void BhSceneDisp_EmitSecondaryCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhSceneDisp_ResolveAddr((u32)gBhState_0266);
    BhSceneDispGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhSceneDispGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Evaluates the current model/rotation/scale vectors into gBhState_0024 and emits an RSP matrix command. */
static void BhSceneDisp_PushMatrixCmd(u32 mtx_cmd_word0, BhSceneDispVec3s *pos, BhSceneDispVec3s *rot, BhSceneDispVec3s *scale) {
    BhSceneDispAddrConv conv = { 0 };
    s16 *pos_ptr = (pos != NULL) ? &pos->x : NULL;
    s16 *scale_ptr = (scale != NULL) ? &scale->x : NULL;
    u32 mtx_addr = (u32)gBhState_0024;

    conv.addr = (uintptr_t)mtx_addr;
    Render_Routine_003(pos_ptr, rot, scale_ptr, conv.s32_ptr);
    BhSceneDisp_EmitPrimaryCmd(mtx_cmd_word0, mtx_addr & BH_SCENE_DISP_K0_PHYS_MASK);
    gBhState_0024 += BH_SCENE_DISP_MTX_BYTES;
}

/* Computes world coordinates for a beacon entry, overriding Y for America's elevated first beacon. */
static void BhSceneDisp_GetBeaconWorldPos(const BhSceneDispBeaconEntry *beacon, s32 beacon_idx, s16 *out_x, s16 *out_y, s16 *out_z) {
    s16 pos_x = (s16)(beacon->tile_x << BH_SCENE_DISP_WORLD_SHIFT);
    s16 pos_z = (s16)(beacon->tile_z << BH_SCENE_DISP_WORLD_SHIFT);
    s16 pos_y = (s16)(PlayerControl_012(pos_x, pos_z) >> BH_SCENE_DISP_WORLD_SHIFT);

    if ((gBhState_0004 == BH_SCENE_DISP_ERA_AMERICA) && (beacon_idx == 0)) {
        pos_y = BH_SCENE_DISP_AMERICA_ALT_Y;
    }

    *out_x = pos_x;
    *out_y = pos_y;
    *out_z = pos_z;
}

/* Emits one 16-segment spiral helix strand of 32 vertices into gBhState_0040. */
static void BhSceneDisp_EmitHelixStrand(
    const BhSceneDispVehicle *player,
    u16 start_angle,
    f64 radius_d,
    s32 step_y,
    s32 y_delta_upper,
    u8 bot_r,
    u8 bot_g,
    u8 alpha
) {
    u16 angle = start_angle;
    s32 seg;

    for (seg = 0; seg < BH_SCENE_DISP_HELIX_SEGMENTS; seg++) {
        void *vtx_raw = BhSceneDisp_ResolveAddr(gBhState_0040);
        BhSceneDispVtx *vtx = vtx_raw;
        s32 y_off = ((seg * step_y) - BH_SCENE_DISP_HELIX_Y_OFFSET) & (s32)BH_SCENE_DISP_HALF_MASK;
        u16 pair_angle = (u16)(angle + BH_SCENE_DISP_HELIX_PAIR_STEP);

        vtx->x = (s16)(s32)((((f64)(f32)coss(angle) / BH_SCENE_DISP_TRIG_SCALE) * radius_d) + (f64)player->pos_x);
        vtx->y = (s16)(player->pos_y + y_off);
        vtx->z = (s16)(s32)((((f64)(f32)sins(angle) / BH_SCENE_DISP_TRIG_SCALE) * radius_d) + (f64)player->pos_z);
        vtx->flag = 0U;
        vtx->s = 0;
        vtx->t = 0;
        vtx->r = BH_SCENE_DISP_HELIX_R_INNER;
        vtx->g = BH_SCENE_DISP_HELIX_G_INNER;
        vtx->b = BH_SCENE_DISP_HELIX_B_INNER;
        vtx->a = 0U;

        vtx++;
        vtx->x = (s16)(s32)((((f64)(f32)coss(pair_angle) / BH_SCENE_DISP_TRIG_SCALE) * radius_d) + (f64)player->pos_x);
        vtx->y = (s16)(player->pos_y + ((y_off + y_delta_upper) & (s32)BH_SCENE_DISP_HALF_MASK));
        vtx->z = (s16)(s32)((((f64)(f32)sins(pair_angle) / BH_SCENE_DISP_TRIG_SCALE) * radius_d) + (f64)player->pos_z);
        vtx->flag = 0U;
        vtx->s = 0;
        vtx->t = 0;
        vtx->r = bot_r;
        vtx->g = bot_g;
        vtx->b = BH_SCENE_DISP_HELIX_B_OUTER;
        vtx->a = alpha;

        gBhState_0040 += (u32)(sizeof(BhSceneDispVtx) * 2U);
        angle = (u16)(pair_angle + BH_SCENE_DISP_HELIX_RING_STEP);
    }
}

/* Emits an RSP vertex load and 16 G_LINE3D pairs for one teleport helix strand. */
static void BhSceneDisp_EmitHelixLines(u32 vtx_buf_addr, u8 line_width) {
    s32 idx;

    BhSceneDisp_EmitSecondaryCmd(BH_SCENE_DISP_DL_VTX_HELIX, vtx_buf_addr);
    for (idx = 0; idx < BH_SCENE_DISP_HELIX_LINE_LIMIT; idx += 2) {
        u32 v0 = (u32)(idx * 2) & BH_SCENE_DISP_BYTE_MASK;
        u32 v1 = (u32)((idx * 2) + 2) & BH_SCENE_DISP_BYTE_MASK;

        BhSceneDisp_EmitSecondaryCmd(
            BH_SCENE_DISP_DL_LINE3D,
            (v0 << 16) | (v1 << 8) | ((u32)line_width & BH_SCENE_DISP_BYTE_MASK)
        );
    }
}

/* Triggers beacon activation when the player presses the action button on foot inside a beacon trigger box. */
void SceneAnd_061(s16 hitbox_slot, s16 trigger_idx) {
    const BhSceneDispVehicle *player = BhSceneDisp_GetPlayerEntity();

    (void)hitbox_slot;
    if ((Core_Routine_031(0, BH_SCENE_DISP_BTN_ACTIVATE) != 0) &&
        (player->type_id == 0U) &&
        (gBhState_0415 == 0U) &&
        (gBhState_0433 != 1)) {
        void *slots_raw = &gArenaWork_0739;
        const BhSceneDispHitboxSlot *slots = slots_raw;
        s32 beacon_idx = ((s32)slots[trigger_idx].box_id - BH_SCENE_DISP_HITBOX_BASE_ID) / 2;

        SceneAnd_060(beacon_idx, 1);
    }
}

/* Registers the activation and wave-trigger hitboxes for one warp beacon in the current era. */
void SceneAnd_062(s32 beacon_idx) {
    const BhSceneDispBeaconEntry *beacon = &BhSceneDisp_GetEraBeacons(gBhState_0004)[beacon_idx];
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u16 base_hitbox_id = (u16)((beacon_idx * 2) + BH_SCENE_DISP_HITBOX_BASE_ID);

    BhSceneDisp_GetBeaconWorldPos(beacon, beacon_idx, &pos_x, &pos_y, &pos_z);

    WeaponsAnd_082(BhSceneDisp_RegisterHitbox(
        BH_SCENE_DISP_HITBOX_KIND_MAIN,
        base_hitbox_id,
        pos_x,
        pos_y,
        pos_z,
        0,
        0,
        0,
        BH_SCENE_DISP_HITBOX_MAIN_HALF_X,
        BH_SCENE_DISP_HITBOX_MAIN_HALF_Y,
        BH_SCENE_DISP_HITBOX_HALF_Z,
        SceneAnd_061,
        NULL
    ));

    WeaponsAnd_082(BhSceneDisp_RegisterHitbox(
        BH_SCENE_DISP_HITBOX_KIND_AUX,
        (u16)(base_hitbox_id + 1U),
        pos_x,
        pos_y,
        pos_z,
        0,
        0,
        0,
        BH_SCENE_DISP_HITBOX_AUX_HALF_X,
        BH_SCENE_DISP_HITBOX_AUX_HALF_Y,
        BH_SCENE_DISP_HITBOX_HALF_Z,
        NULL,
        WaveAnd_003
    ));
}

/* Resets the auxiliary beacon slot list and enables/disables all 6 era beacons from gBhState_0026. */
void SceneAnd_063(void) {
    void *slot_raw = &gArenaWork_0290;
    BhSceneDispSlot12 *slot = slot_raw;
    BhSceneDispBeaconEntry *beacons = BhSceneDisp_GetEraBeacons(gBhState_0004);
    s32 rem;
    s32 i;

    for (rem = BH_SCENE_DISP_SLOT12_SCAN_COUNT; rem != 0; rem--) {
        slot->state_0C = BH_SCENE_DISP_SLOT12_FREE;
        slot--;
    }

    gArenaWork_0291 = 0;
    gArenaWork_0292 = 0;
    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */

    for (i = 0; i < BH_SCENE_DISP_BEACONS_PER_ERA; i++) {
        beacons[i].timer = 0U;
        if (i < gBhState_0026) {
            beacons[i].state = BH_SCENE_DISP_BEACON_IDLE_READY;
            SceneAnd_062(i);
        } else {
            beacons[i].state = BH_SCENE_DISP_BEACON_OFF;
        }
    }

    gArenaWork_0297 = BH_SCENE_DISP_BEACON_NONE;
}

/* Starts a player warp-beacon teleport to the specified warp destination index. */
void SceneAnd_064(u8 dest_idx) {
    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    gGameData_0150 = BH_SCENE_DISP_TELEPORT_START;
    gGameData_0151 = dest_idx;
}

/* Begins the arrival phase of a teleport sequence and triggers the teleport sound effect. */
void SceneAnd_065(u8 unused_arg) {
    (void)unused_arg;
    gGameData_0150 = BH_SCENE_DISP_TELEPORT_RISE;
    gArenaWork_0471 = 0;
    AlienHarvesters_023();
    Audio_Routine_059(BH_SCENE_DISP_SFX_TELEPORT);
}

/* Selects the next active beacon destination (or start warp 0 if none) and initiates teleportation. */
void SceneAnd_066(s32 beacon_idx) {
    if (gGameData_0150 == BH_SCENE_DISP_TELEPORT_IDLE) {
        const BhSceneDispBeaconEntry *beacons = BhSceneDisp_GetEraBeacons(gBhState_0004);
        s32 next_dest;

        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        if (beacons[beacon_idx + 1].state >= BH_SCENE_DISP_BEACON_WAIT_RING) {
            next_dest = beacon_idx + 1;
        } else {
            next_dest = BH_SCENE_DISP_BEACON_NONE;
        }
        SceneAnd_064((u8)((next_dest + 1) & (s32)BH_SCENE_DISP_BYTE_MASK));
    }
}

/* Renders the twin spiral teleportation beam helix around the player during warp transitions. */
void SceneAnd_067(s16 phase) {
    if (phase < BH_SCENE_DISP_HELIX_PHASE_MAX) {
        const BhSceneDispVehicle *player = BhSceneDisp_GetPlayerEntity();
        u16 base_angle = (u16)((gBhState_0017 * BH_SCENE_DISP_HELIX_ANGLE_RATE) & BH_SCENE_DISP_HALF_MASK);
        u8 alpha = 0xFFU;
        u32 radius_u = (u32)(((s32)phase * 3) + 4) & BH_SCENE_DISP_HALF_MASK;
        s32 step_y = (0x28 - (s32)phase) & (s32)BH_SCENE_DISP_HALF_MASK;
        u8 bot_r;
        u8 bot_g;
        u8 line_width = BH_SCENE_DISP_HELIX_LINE_DEF;
        f64 radius_d;
        s32 y_delta_upper;

        if (phase < 0) {
            alpha = (u8)((((s32)phase * 0x19) + 0xFA) & (s32)BH_SCENE_DISP_BYTE_MASK);
            radius_u = 4U;
            step_y = 0x32;
            bot_r = (u8)(((s32)phase * 0x19) + 0xFF);
        } else {
            bot_r = (u8)(0xFF - ((s32)phase * 0x10));
        }

        if ((phase >= 0x0B) && (gGameData_0150 != BH_SCENE_DISP_TELEPORT_SETTLE)) {
            radius_u = 0x22U;
            alpha = (u8)((0x28A - ((s32)phase * 0x28)) & (s32)BH_SCENE_DISP_BYTE_MASK);
        }

        if ((phase >= 0x15) && (gGameData_0150 == BH_SCENE_DISP_TELEPORT_SETTLE)) {
            step_y = 4;
            bot_r = 0U;
            alpha = (u8)((0x41A - ((s32)phase * 0x28)) & (s32)BH_SCENE_DISP_BYTE_MASK);
        }

        radius_d = (f64)radius_u;
        y_delta_upper = (step_y * 4) / 10;
        bot_g = (u8)(((s32)bot_r / 2) + 0x7F);

        BhSceneDisp_EmitHelixStrand(player, base_angle, radius_d, step_y, y_delta_upper, bot_r, bot_g, alpha);
        BhSceneDisp_EmitHelixStrand(
            player,
            (u16)((base_angle + BH_SCENE_DISP_HELIX_HALF_TURN) & BH_SCENE_DISP_HALF_MASK),
            radius_d,
            step_y,
            y_delta_upper,
            bot_r,
            bot_g,
            alpha
        );

        BhSceneDisp_EmitSecondaryCmd(BH_SCENE_DISP_DL_SET_OTHER_H_CYC, 0U);
        BhSceneDisp_EmitSecondaryCmd(BH_SCENE_DISP_DL_SET_GEOM, BH_SCENE_DISP_GEOM_HELIX);
        BhSceneDisp_EmitSecondaryCmd(BH_SCENE_DISP_DL_SET_OTHER_L, BH_SCENE_DISP_OM_L_HELIX);
        BhSceneDisp_EmitSecondaryCmd(BH_SCENE_DISP_DL_COMB_HELIX_HI, BH_SCENE_DISP_DL_COMB_HELIX_LO);
        BhSceneDisp_EmitSecondaryCmd(BH_SCENE_DISP_DL_PIPESYNC, 0U);

        if ((phase >= 0x0C) && (gGameData_0150 != BH_SCENE_DISP_TELEPORT_SETTLE)) {
            line_width = (u8)((0x10 - (s32)phase) & (s32)BH_SCENE_DISP_BYTE_MASK);
        }
        if ((phase >= 0x16) && (gGameData_0150 == BH_SCENE_DISP_TELEPORT_SETTLE)) {
            line_width = (u8)((0x1A - (s32)phase) & (s32)BH_SCENE_DISP_BYTE_MASK);
        }
        if (phase < -4) {
            line_width = (u8)(((s32)phase + 0x0A) & (s32)BH_SCENE_DISP_BYTE_MASK);
        }

        BhSceneDisp_EmitHelixLines(gBhState_0040 - BH_SCENE_DISP_HELIX_VTX_STRIDE_A, line_width);
        BhSceneDisp_EmitHelixLines(gBhState_0040 - BH_SCENE_DISP_HELIX_VTX_STRIDE_B, line_width);
    }
}

/* Advances the player teleportation state machine, handling warp-in, camera reset, and arrival FX. */
void SceneAnd_068(void) {
    BhSceneDispVehicle *player = BhSceneDisp_GetPlayerEntity();

    if (BhSceneDisp_TestWorldBitmask(0, BH_SCENE_DISP_WORLD_BIT_RECALL) != 0) {
        SceneAnd_066(BH_SCENE_DISP_BEACON_NONE);
        World_SetBitmaskPair(0, (s32)BH_SCENE_DISP_WORLD_BIT_RECALL);
    }

    gBhState_0415 = BH_SCENE_DISP_STATE_OVERRIDE_2;

    switch ((BhSceneDispTeleportState)gGameData_0150) {
    case BH_SCENE_DISP_TELEPORT_IDLE:
        gBhState_0415 = 0U;
        return;

    case BH_SCENE_DISP_TELEPORT_START:
        AlienHarvesters_023();
        Audio_Routine_059(BH_SCENE_DISP_SFX_TELEPORT);
        gGameData_0150 = BH_SCENE_DISP_TELEPORT_ASCEND;
        return;

    case BH_SCENE_DISP_TELEPORT_ASCEND: {
        s16 timer;

        gArenaWork_0471 -= BH_SCENE_DISP_TELEPORT_STEP;
        player->pos_y = (s16)((player->pos_y - (gArenaWork_0471 * 2)) + 0x80);
        timer = gArenaWork_0471;
        if (timer == 8) {
            DestructiblesAnd_067(BH_SCENE_DISP_FLASH_STEP_1);
        }
        if (timer == 4) {
            DestructiblesAnd_067(BH_SCENE_DISP_FLASH_STEP_2);
        }
        if (timer <= 0) {
            DestructiblesAnd_067(BH_SCENE_DISP_FLASH_MAX);
            gArenaWork_0471 = 0;
            gGameData_0150 = BH_SCENE_DISP_TELEPORT_WARP;
            WaveAnd_046(player->pos_x, player->pos_y, player->pos_z, BH_SCENE_DISP_WAVE_RAD_LEAVE);
        }
        SceneAnd_067((s16)(timer / BH_SCENE_DISP_TELEPORT_STEP));
        gArenaWork_0298 = 0U;
        return;
    }

    case BH_SCENE_DISP_TELEPORT_WARP: {
        u8 step = (u8)((gArenaWork_0298 + 1U) & BH_SCENE_DISP_BYTE_MASK);

        player->pos_y = (s16)((player->pos_y - (gArenaWork_0471 * 2)) + 0x80);
        gArenaWork_0298 = step;
        if ((s32)step < 0x0B) {
            SceneAnd_067((s16)((gArenaWork_0471 / BH_SCENE_DISP_TELEPORT_STEP) - (s32)step));
        } else {
            SceneAnd_067((s16)(((gArenaWork_0471 / BH_SCENE_DISP_TELEPORT_STEP) + (s32)step) - BH_SCENE_DISP_WARP_END_STEP));
        }

        if (step == BH_SCENE_DISP_WARP_MID_STEP) {
            void *warps_raw = &gBhConst_0215;
            const BhSceneDispWarpPoint *warps = warps_raw;
            const BhSceneDispWarpPoint *warp = &warps[((gBhState_0004 - 1) * BH_SCENE_DISP_BEACONS_PER_ERA) + (s32)gGameData_0151];
            s16 dst_x = (s16)(warp->tile_x << BH_SCENE_DISP_WORLD_SHIFT);
            s16 dst_z = (s16)((warp->tile_z + 1) << BH_SCENE_DISP_WORLD_SHIFT);
            s16 dst_yaw = warp->yaw;
            s16 dst_y;
            f32 dst_x_f;
            f32 dst_z_f;
            void *tile_map_raw = &gArenaWork_0088;
            u16 *tile_map = tile_map_raw;
            void *cam_global_raw = &gBhState_0213;
            BhSceneDispCameraState *cam_global = cam_global_raw;
            void *cam_ptr_raw = BhSceneDisp_ResolveAddr(gBhState_0214);
            BhSceneDispCameraState *cam = cam_ptr_raw;
            s16 cos_pitch;

            gBhState_0051 = (gGameData_0151 == 0U) ? 0 : ((s32)gGameData_0151 - 1);
            TerrainCollision_103();

            dst_x_f = (f32)dst_x;
            AlienHarvesters_112(&player->pos_x, dst_x_f);
            dst_z_f = (f32)dst_z;
            AlienHarvesters_114(&player->pos_x, dst_z_f);

            dst_y = (s16)(PlayerControl_012(dst_x, dst_z) >> BH_SCENE_DISP_WORLD_SHIFT);
            if ((gBhState_0004 == BH_SCENE_DISP_ERA_AMERICA) && (gGameData_0151 == 1U)) {
                dst_y = BH_SCENE_DISP_AMERICA_ALT_Y;
            }
            AlienHarvesters_113(&player->pos_x, (f32)dst_y);

            player->move_yaw = dst_yaw;
            gArenaWork_0128 = BH_SCENE_DISP_GRID_BOUND_MIN;
            gArenaWork_0126 = BH_SCENE_DISP_GRID_BOUND_MAX;
            gArenaWork_0129 = BH_SCENE_DISP_GRID_BOUND_MIN;
            gArenaWork_0127 = BH_SCENE_DISP_GRID_BOUND_MAX;

            PlayerControl_001(
                (u8)(((dst_x >> BH_SCENE_DISP_WORLD_SHIFT) + BH_SCENE_DISP_GRID_CENTER_BIAS) & (s32)BH_SCENE_DISP_BYTE_MASK),
                (u8)(((dst_z >> BH_SCENE_DISP_WORLD_SHIFT) + BH_SCENE_DISP_GRID_CENTER_BIAS) & (s32)BH_SCENE_DISP_BYTE_MASK),
                tile_map,
                0U
            );

            cam_global->eye_x = dst_x_f;
            cam_global->eye_y = BH_SCENE_DISP_CAM_EYE_Y_INIT;
            cam_global->target_x = dst_x_f;
            cam_global->eye_z = dst_z_f;
            cam_global->target_z = dst_z_f;
            cam_global->target_y = BH_SCENE_DISP_CAM_TGT_Y_INIT;
            cam_global->spawn_x = dst_x;
            cam_global->spawn_z = dst_z;
            cam_global->prev_x = dst_x;
            cam_global->prev_z = dst_z;
            player->yaw = dst_yaw;

            cos_pitch = coss(cam->cam_pitch);
            cam->eye_x = (f32)((((f64)(f32)coss(BH_SCENE_DISP_CAM_YAW_INIT) / BH_SCENE_DISP_TRIG_SCALE) *
                                (f64)cam->cam_dist * ((f64)(f32)cos_pitch / BH_SCENE_DISP_TRIG_SCALE)) +
                               (f64)cam->target_x);
            cam->eye_y = (f32)((((f64)(f32)sins(cam->cam_pitch) / BH_SCENE_DISP_TRIG_SCALE) *
                                (f64)cam->cam_dist) +
                               (f64)player->pos_y);
            cos_pitch = coss(cam->cam_pitch);
            cam->eye_z = (f32)((((f64)(f32)sins(BH_SCENE_DISP_CAM_YAW_INIT) / BH_SCENE_DISP_TRIG_SCALE) *
                                (f64)cam->cam_dist * ((f64)(f32)cos_pitch / BH_SCENE_DISP_TRIG_SCALE)) +
                               (f64)cam->target_z);
            Audio_Routine_059(BH_SCENE_DISP_SFX_TELEPORT);
        }

        if (step == 0x12U) {
            DestructiblesAnd_067(BH_SCENE_DISP_FLASH_STEP_1);
        }
        if (step == 0x13U) {
            DestructiblesAnd_067(BH_SCENE_DISP_FLASH_STEP_2);
        }
        if ((s32)step >= BH_SCENE_DISP_WARP_END_STEP) {
            DestructiblesAnd_067(BH_SCENE_DISP_FLASH_MAX);
            gGameData_0150 = BH_SCENE_DISP_TELEPORT_RISE;
            WaveAnd_046(player->pos_x, player->pos_y, player->pos_z, BH_SCENE_DISP_WAVE_RAD_ARRIVE);
        }
        return;
    }

    case BH_SCENE_DISP_TELEPORT_RISE:
        gArenaWork_0471 += BH_SCENE_DISP_TELEPORT_STEP;
        player->pos_y = (s16)((player->pos_y - (gArenaWork_0471 * 2)) + 0x80);
        if (gArenaWork_0471 >= BH_SCENE_DISP_TELEPORT_TIMER_MAX) {
            gArenaWork_0471 = BH_SCENE_DISP_TELEPORT_TIMER_MAX;
            gGameData_0150 = BH_SCENE_DISP_TELEPORT_SETTLE;
            gArenaWork_0298 = 0U;
        }
        SceneAnd_067((s16)(gArenaWork_0471 / BH_SCENE_DISP_TELEPORT_STEP));
        return;

    case BH_SCENE_DISP_TELEPORT_SETTLE:
        SceneAnd_067((s16)((s32)gArenaWork_0298 + BH_SCENE_DISP_HELIX_PHASE_MAX));
        if (gArenaWork_0298 == BH_SCENE_DISP_SETTLE_END_STEP) {
            gGameData_0150 = BH_SCENE_DISP_TELEPORT_DONE;
        }
        gArenaWork_0298 += 1U;
        /* fallthrough */

    case BH_SCENE_DISP_TELEPORT_DONE:
        AlienHarvesters_024();
        AlienHarvesters_095();
        gGameData_0150 = BH_SCENE_DISP_TELEPORT_IDLE;
        gArenaWork_0147 = 1;
        break;

    default:
        break;
    }
}

/* Activates the beacon indicated by gBhState_0419, starts its launch sequence, and marks it unlocked. */
void SceneAnd_069(void) {
    u8 beacon_idx = gBhState_0419;
    s32 era = gBhState_0004;
    BhSceneDispBeaconEntry *beacon;

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    if ((era != BH_SCENE_DISP_ERA_SIBERIA) || (beacon_idx != 3U)) {
        Audio_Routine_025();
        gBhState_0484 = (u32)gBhState_0068;
        gBhState_0068 = BH_SCENE_DISP_PAUSE_MODE_LAUNCH;
        era = gBhState_0004;
    }

    beacon = &BhSceneDisp_GetEraBeacons(era)[beacon_idx];
    beacon->state = BH_SCENE_DISP_BEACON_LAUNCH;
    beacon->timer = 0x1EU;
    gBhState_0026 += 1;
    gBhState_0400 = (s8)((u8)gBhState_0400 | (u8)(1U << beacon_idx));
}

/* Emits display list commands and articulated petals for all descending and deployed warp beacons. */
void SceneAnd_070(void) {
    if ((gBhState_0004 != BH_SCENE_DISP_ERA_COMET) && (gBhState_0039 != BH_SCENE_DISP_STATE_OVERRIDE_2)) {
        const BhSceneDispBeaconEntry *beacons = BhSceneDisp_GetEraBeacons(gBhState_0004);
        void *pos_raw = &gBhState_0020;
        BhSceneDispVec3s *pos = pos_raw;
        void *rot_raw = &gBhState_0021;
        BhSceneDispVec3s *rot = rot_raw;
        void *scale_raw = &gBhState_0022;
        BhSceneDispVec3s *scale = scale_raw;
        void *cam_raw = BhSceneDisp_ResolveAddr(gBhState_0214);
        const BhSceneDispCameraState *cam = cam_raw;
        u32 base_dl_addr = BhSceneDisp_ExtractAddr(gRspSegment_0119);
        u32 petal_dl_addr = BhSceneDisp_ExtractAddr(gRspSegment_0120);
        u32 ring_dl_addr = BhSceneDisp_ExtractAddr(gRspSegment_0121);
        s16 beacon_idx;

        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_PIPESYNC, 0U);
        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_CLR_GEOM, 0xFFFFFFFFU);
        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_SET_GEOM, BH_SCENE_DISP_GEOM_BEACON);
        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_SET_OTHER_L, BH_SCENE_DISP_OM_L_BEACON);
        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_SET_OTHER_H_Z, BH_SCENE_DISP_OM_H_Z_ON);
        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_SET_OTHER_H_FLT, BH_SCENE_DISP_OM_H_FILTER_BI);

        for (beacon_idx = 0; beacon_idx < BH_SCENE_DISP_BEACONS_PER_ERA; beacon_idx++) {
            const BhSceneDispBeaconEntry *beacon = &beacons[beacon_idx];
            u8 state = beacon->state;

            if (state == BH_SCENE_DISP_BEACON_DESCEND) {
                void *drop_raw = &gGameData_0152;
                const BhSceneDispCoordXZ *drop = drop_raw;
                s32 ground_y;
                s32 rem_ticks;
                s32 total_y;
                s16 blade;

                drop = &drop[gBhState_0004 - 1];
                gArenaWork_0299 = drop->x;
                gArenaWork_0300 = drop->z;
                ground_y = PlayerControl_012(gArenaWork_0299, gArenaWork_0300);

                pos->x = (s16)(gArenaWork_0299 >> BH_SCENE_DISP_RENDER_SHIFT);
                pos->z = (s16)(gArenaWork_0300 >> BH_SCENE_DISP_RENDER_SHIFT);
                rem_ticks = BH_SCENE_DISP_BEACON_DROP_TICKS - (s32)beacon->timer;
                rot->x = 0;
                rot->z = 0;
                rot->y = (s16)BH_SCENE_DISP_HELIX_HALF_TURN;
                total_y = (s32)(s16)(ground_y >> BH_SCENE_DISP_WORLD_SHIFT) +
                          ((rem_ticks * rem_ticks * 6) / 10) +
                          BH_SCENE_DISP_BEACON_DROP_BASE_Y;
                gArenaWork_0301 = total_y;
                pos->y = (s16)(total_y >> BH_SCENE_DISP_RENDER_SHIFT);
                scale->z = BH_SCENE_DISP_BEACON_DROP_SCALE;
                scale->y = scale->z;
                scale->x = scale->z;

                BhSceneDisp_PushMatrixCmd(BH_SCENE_DISP_DL_MTX_MV_LOAD, pos, rot, scale);
                BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_BRANCH_DL, base_dl_addr);

                for (blade = 0; blade < BH_SCENE_DISP_BEACON_PETALS; blade++) {
                    rot->x = (s16)(blade << BH_SCENE_DISP_BEACON_PETAL_SHIFT);
                    rot->y = (s16)BH_SCENE_DISP_HELIX_HALF_TURN;
                    rot->z = 0;
                    BhSceneDisp_PushMatrixCmd(BH_SCENE_DISP_DL_MTX_MV_MUL, NULL, rot, NULL);

                    pos->x = BH_SCENE_DISP_BEACON_PETAL_RAD;
                    pos->y = 0;
                    pos->z = 0;
                    BhSceneDisp_PushMatrixCmd(BH_SCENE_DISP_DL_MTX_MV_NOPUSH, pos, NULL, NULL);
                    BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_BRANCH_DL, petal_dl_addr);
                    BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_POP_MTX, 0U);
                }
            } else if (state >= BH_SCENE_DISP_BEACON_WAIT_RING) {
                gArenaWork_0299 = (s16)(beacon->tile_x << BH_SCENE_DISP_WORLD_SHIFT);
                gArenaWork_0300 = (s16)(beacon->tile_z << BH_SCENE_DISP_WORLD_SHIFT);
                pos->x = (s16)(gArenaWork_0299 >> BH_SCENE_DISP_RENDER_SHIFT);
                pos->z = (s16)(gArenaWork_0300 >> BH_SCENE_DISP_RENDER_SHIFT);

                if ((PlayerControl_020(
                        gArenaWork_0299,
                        gArenaWork_0300,
                        (s16)cam->eye_x,
                        (s16)cam->eye_z,
                        (s16)(BH_SCENE_DISP_BEACON_FOV_LIMIT - gBhState_0416)) != 0) &&
                    (gArenaWork_0444 == 0)) {
                    u32 lum;
                    s16 petal;

                    gArenaWork_0301 = (PlayerControl_012(gArenaWork_0299, gArenaWork_0300) / 256) + 0x18;
                    if ((gBhState_0004 == BH_SCENE_DISP_ERA_AMERICA) && (beacon_idx == 0)) {
                        gArenaWork_0301 = BH_SCENE_DISP_AMERICA_ALT_Y;
                    }
                    if (state == BH_SCENE_DISP_BEACON_WAIT_RING) {
                        gArenaWork_0301 += (s32)beacon->timer * 0x50;
                    }

                    scale->z = BH_SCENE_DISP_BEACON_OPEN_SCALE;
                    scale->y = scale->z;
                    scale->x = scale->z;
                    pos->y = (s16)(gArenaWork_0301 >> BH_SCENE_DISP_RENDER_SHIFT);
                    BhSceneDisp_PushMatrixCmd(BH_SCENE_DISP_DL_MTX_MV_LOAD, pos, NULL, scale);
                    BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_BRANCH_DL, base_dl_addr);

                    pos->x = 0;
                    pos->z = 0;
                    switch ((BhSceneDispBeaconState)state) {
                    case BH_SCENE_DISP_BEACON_OPEN_PETALS:
                        pos->y = (s16)(((s32)beacon->timer * 0x14) + 0x0E);
                        break;
                    case BH_SCENE_DISP_BEACON_IDLE_READY:
                        pos->y = (s16)(0x78 - ((s32)beacon->timer * 4));
                        break;
                    case BH_SCENE_DISP_BEACON_HOLD_OPEN:
                        pos->y = 0x0C;
                        break;
                    default:
                        pos->y = 0x78;
                        break;
                    }
                    BhSceneDisp_PushMatrixCmd(BH_SCENE_DISP_DL_MTX_MV_MUL, pos, NULL, NULL);
                    BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_COMB_BEACON_HI, BH_SCENE_DISP_DL_COMB_BEACON_LO);

                    if (state == BH_SCENE_DISP_BEACON_IDLE_READY) {
                        lum = (u32)(0xFF - ((s32)beacon->timer * 0x0A)) & BH_SCENE_DISP_BYTE_MASK;
                        BhSceneDisp_EmitPrimaryCmd(
                            BH_SCENE_DISP_DL_SETPRIMCOLOR_HI,
                            (lum << 24) | (lum << 16) | (lum << 8) | 0xFFU
                        );
                    } else if (state == BH_SCENE_DISP_BEACON_HOLD_OPEN) {
                        lum = (u32)((s32)beacon->timer * 0x32) & BH_SCENE_DISP_BYTE_MASK;
                        BhSceneDisp_EmitPrimaryCmd(
                            BH_SCENE_DISP_DL_SETPRIMCOLOR_HI,
                            (lum << 24) | (lum << 16) | (lum << 8) | 0xFFU
                        );
                    } else {
                        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_SETPRIMCOLOR_HI, 0xFFFFFFFFU);
                    }

                    BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_BRANCH_DL, ring_dl_addr);
                    BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_POP_MTX, 0U);

                    for (petal = 0; petal < BH_SCENE_DISP_BEACON_PETALS; petal++) {
                        rot->x = (s16)(petal << BH_SCENE_DISP_BEACON_PETAL_SHIFT);
                        rot->y = 0;
                        rot->z = 0;
                        BhSceneDisp_PushMatrixCmd(BH_SCENE_DISP_DL_MTX_MV_MUL, NULL, rot, NULL);

                        pos->x = BH_SCENE_DISP_BEACON_PETAL_RAD;
                        pos->y = BH_SCENE_DISP_BEACON_PETAL_Y;
                        pos->z = 0;
                        rot->x = 0;
                        if (state == BH_SCENE_DISP_BEACON_EXPAND_ARMS) {
                            f64 angle_d = (((f64)(BH_SCENE_DISP_BEACON_OPEN_TICKS - (s32)beacon->timer) * 1.2) / 50.0) * 16384.0;

                            if (angle_d < 0.0) {
                                rot->y = -1;
                            } else {
                                rot->y = (s16)(u32)angle_d;
                            }
                        } else if ((state == BH_SCENE_DISP_BEACON_WAIT_RING) || (state == BH_SCENE_DISP_BEACON_LAND_FX)) {
                            rot->y = 0;
                        } else {
                            rot->y = BH_SCENE_DISP_BEACON_PETAL_OPEN;
                        }

                        BhSceneDisp_PushMatrixCmd(BH_SCENE_DISP_DL_MTX_MV_NOPUSH, pos, rot, NULL);
                        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_BRANCH_DL, petal_dl_addr);
                        BhSceneDisp_EmitPrimaryCmd(BH_SCENE_DISP_DL_POP_MTX, 0U);
                    }
                }
            }
        }
    }
}

/* Checks active vehicles against a landing beacon footprint and destroys the first colliding vehicle. */
s16 SceneAnd_071(s16 pos_x, s16 pos_z) {
    s16 count = gArenaWork_0543;

    if (count != 0) {
        void *indices_raw = &gArenaWork_0535;
        const u8 *active_indices = indices_raw;
        void *vehicles_raw = &gBhState_0011;
        BhSceneDispVehicle *vehicles = vehicles_raw;
        s16 idx = (s16)(count - 1);

        for (;;) {
            BhSceneDispVehicle *veh = &vehicles[active_indices[idx]];

            VehiclePhysics_074(&veh->pos_x);
            if (VehiclePhysics_076(pos_x, pos_z) != 0) {
                WeaponsAnd_051(&veh->pos_x);
                return idx;
            }
            if (idx == 0) {
                return 0;
            }
            idx--;
        }
    }
    return 0;
}

/* Updates all 6 era warp beacons: launch comms, drop trajectory, vehicle knockback, and idle ring pulses. */
void SceneAnd_072(void) {
    void *color_raw = &gGameData_0154;
    const u8 *src_color = color_raw;
    u8 ring_color[3];

    ring_color[0] = src_color[0];
    ring_color[1] = src_color[1];
    ring_color[2] = src_color[2];

    if (gBhState_0004 != BH_SCENE_DISP_ERA_COMET) {
        BhSceneDispBeaconEntry *beacons = BhSceneDisp_GetEraBeacons(gBhState_0004);
        s16 beacon_idx;

        Core_Routine_030(BH_SCENE_DISP_BTN_ACTIVATE);
        if ((s32)gBhState_0415 > 0) {
            gBhState_0415 -= 1U;
        }

        for (beacon_idx = 0; beacon_idx < BH_SCENE_DISP_BEACONS_PER_ERA; beacon_idx++) {
            BhSceneDispBeaconEntry *beacon = &beacons[beacon_idx];

            switch ((BhSceneDispBeaconState)beacon->state) {
            case BH_SCENE_DISP_BEACON_LAUNCH:
                if (beacon->timer == 0x19U) {
                    if ((BhSceneDisp_TestWorldBitmask(0, BH_SCENE_DISP_WORLD_BIT_SIBERIA) != 0) &&
                        (gBhState_0004 == BH_SCENE_DISP_ERA_SIBERIA)) {
                        Comms_Routine_027(BH_SCENE_DISP_COMMS_SIBERIA_ALT);
                    } else if ((gBhState_0004 == BH_SCENE_DISP_ERA_SIBERIA) && (gBhState_0051 == 2)) {
                        Comms_Routine_027(BH_SCENE_DISP_COMMS_SIBERIA_2);
                        Audio_Routine_026();
                    } else {
                        Comms_Routine_027(BH_SCENE_DISP_COMMS_LAUNCH_DEF);
                        Audio_Routine_026();
                    }
                }
                if (beacon->timer == 0U) {
                    beacon->state = BH_SCENE_DISP_BEACON_PREP_DROP;
                }
                if (beacon->timer == 0x0AU) {
                    void *cutscene_raw = &gGameData_0153;
                    const u8 *cutscene_ids = cutscene_raw;

                    BhSceneDisp_StartCutscene(NULL, (s16)cutscene_ids[gBhState_0004], 0);
                }
                break;

            case BH_SCENE_DISP_BEACON_PREP_DROP: {
                void *beacon_pos_raw = &gArenaWork_0293;
                BhSceneDispVec3s *beacon_pos = beacon_pos_raw;
                void *drop_raw = &gGameData_0152;
                const BhSceneDispCoordXZ *drop_coords = drop_raw;
                const BhSceneDispCoordXZ *drop = &drop_coords[gBhState_0004 - 1];

                beacon_pos->x = (s16)(beacon->tile_x << BH_SCENE_DISP_WORLD_SHIFT);
                beacon_pos->z = (s16)(beacon->tile_z << BH_SCENE_DISP_WORLD_SHIFT);
                gArenaWork_0294 = (s16)(PlayerControl_012(beacon_pos->x, beacon_pos->z) >> BH_SCENE_DISP_WORLD_SHIFT);
                beacon->state = BH_SCENE_DISP_BEACON_DESCEND;
                beacon->timer = 0x64U;
                DestructiblesAnd_034(
                    drop->x,
                    (s16)((PlayerControl_012(drop->x, drop->z) >> BH_SCENE_DISP_WORLD_SHIFT) + BH_SCENE_DISP_BEACON_MARKER_Y),
                    drop->z,
                    BH_SCENE_DISP_BEACON_MARKER_SIZE,
                    0U,
                    NULL
                );
                gArenaWork_0295 = PlayerControl_080(gArenaWork_0299, BH_SCENE_DISP_BEACON_MARKER_Z, gArenaWork_0300, 0U);
                break;
            }

            case BH_SCENE_DISP_BEACON_DESCEND:
                PlayerControl_079(gArenaWork_0299, gArenaWork_0302, gArenaWork_0300, gArenaWork_0295, 0U);
                if (beacon->timer == 0U) {
                    beacon->state = BH_SCENE_DISP_BEACON_WAIT_RING;
                    beacon->timer = 0x3CU;
                }
                break;

            case BH_SCENE_DISP_BEACON_WAIT_RING: {
                void *indices_raw = &gArenaWork_0535;
                const u8 *active_indices = indices_raw;
                void *vehicles_raw = &gBhState_0011;
                BhSceneDispVehicle *vehicles = vehicles_raw;
                void *specs_raw = &gArenaWork_0018;
                const BhSceneDispVehicleSpec *veh_specs = specs_raw;
                s16 veh_count = gArenaWork_0543;
                s16 wx = (s16)(beacon->tile_x << BH_SCENE_DISP_WORLD_SHIFT);
                s16 wz = (s16)(beacon->tile_z << BH_SCENE_DISP_WORLD_SHIFT);
                s32 i;

                PlayerControl_079(gArenaWork_0299, gArenaWork_0302, gArenaWork_0300, gArenaWork_0295, 0U);

                for (i = 0; i < (s32)veh_count; i++) {
                    BhSceneDispVehicle *veh = &vehicles[active_indices[i]];
                    s32 push_radius = (s32)veh_specs[veh->type_id].radius + BH_SCENE_DISP_BEACON_PUSH_PAD;
                    s32 dx = (s32)wx - (s32)veh->pos_x;
                    s32 dz = (s32)wz - (s32)veh->pos_z;

                    if (dx < 0) {
                        dx = -dx;
                    }
                    if (dz < 0) {
                        dz = -dz;
                    }
                    if ((dx <= push_radius) && (dz <= push_radius)) {
                        u32 dist_sq = (u32)(dx * dx) + (u32)(dz * dz);

                        if ((s32)sqrtf((f32)dist_sq) < push_radius) {
                            VehiclePhysics_035(
                                &veh->pos_x,
                                (u16)Core_Routine_035((f32)dx, (f32)dz),
                                0,
                                BH_SCENE_DISP_BEACON_PUSH_FORCE
                            );
                        }
                    }
                }

                if (beacon->timer == 0U) {
                    beacon->state = BH_SCENE_DISP_BEACON_LAND_FX;
                    beacon->timer = 0x28U;
                    gArenaWork_0296 = 0;
                    SceneAnd_062((s32)beacon_idx);
                    WaveAnd_058(
                        NULL,
                        BH_SCENE_DISP_SFX_BEACON_LAND,
                        wx,
                        (s16)(PlayerControl_012(wx, wz) >> BH_SCENE_DISP_WORLD_SHIFT),
                        wz,
                        0.5f
                    );
                    SceneAnd_071(wx, wz);
                    if ((gBhState_0004 == BH_SCENE_DISP_ERA_GREECE) && (gBhState_0051 == 0)) {
                        Comms_Routine_027(BH_SCENE_DISP_COMMS_GREECE_0);
                    }
                }
                break;
            }

            case BH_SCENE_DISP_BEACON_LAND_FX:
                if (beacon->timer == 0U) {
                    s16 wx = (s16)(beacon->tile_x << BH_SCENE_DISP_WORLD_SHIFT);
                    s16 wz = (s16)(beacon->tile_z << BH_SCENE_DISP_WORLD_SHIFT);

                    beacon->state = BH_SCENE_DISP_BEACON_EXPAND_ARMS;
                    beacon->timer = BH_SCENE_DISP_BEACON_OPEN_TICKS;
                    WaveAnd_058(
                        NULL,
                        BH_SCENE_DISP_SFX_BEACON_ARMS,
                        wx,
                        (s16)(PlayerControl_012(wx, wz) >> BH_SCENE_DISP_WORLD_SHIFT),
                        wz,
                        0.25f
                    );
                }
                break;

            case BH_SCENE_DISP_BEACON_EXPAND_ARMS:
                if (beacon->timer == 0U) {
                    beacon->state = BH_SCENE_DISP_BEACON_LOCK_READY;
                    beacon->timer = 0x14U;
                    if ((gArenaWork_0296 == 0) && (gArenaWork_0297 == BH_SCENE_DISP_BEACON_NONE)) {
                        gArenaWork_0297 = (s32)beacon_idx;
                    }
                }
                break;

            case BH_SCENE_DISP_BEACON_LOCK_READY:
            case BH_SCENE_DISP_BEACON_IDLE_READY:
                if (beacon->timer == 0U) {
                    beacon->state = BH_SCENE_DISP_BEACON_OPEN_PETALS;
                    beacon->timer = 5U;
                }
                break;

            case BH_SCENE_DISP_BEACON_OPEN_PETALS:
                if (beacon->timer == 0U) {
                    s16 wx = (s16)(beacon->tile_x << BH_SCENE_DISP_WORLD_SHIFT);
                    s16 wz = (s16)(beacon->tile_z << BH_SCENE_DISP_WORLD_SHIFT);
                    s16 ring_xz[2];

                    WaveAnd_058(
                        NULL,
                        BH_SCENE_DISP_SFX_BEACON_PULSE,
                        wx,
                        (s16)(PlayerControl_012(wx, wz) >> BH_SCENE_DISP_WORLD_SHIFT),
                        wz,
                        0.3f
                    );
                    ring_xz[0] = wx;
                    ring_xz[1] = wz;
                    PlayerControl_024(
                        ring_xz,
                        BH_SCENE_DISP_BEACON_RING_RAD_A,
                        BH_SCENE_DISP_BEACON_RING_RAD_B,
                        0xFFU,
                        ring_color,
                        BH_SCENE_DISP_BEACON_RING_LIFE,
                        BH_SCENE_DISP_BEACON_RING_STEP,
                        0U
                    );
                    beacon->state = BH_SCENE_DISP_BEACON_HOLD_OPEN;
                    beacon->timer = 5U;
                }
                break;

            case BH_SCENE_DISP_BEACON_HOLD_OPEN:
                if (beacon->timer == 0U) {
                    beacon->state = BH_SCENE_DISP_BEACON_IDLE_READY;
                    beacon->timer = 0x19U;
                }
                break;

            default:
                break;
            }

            beacon->timer = (u8)(beacon->timer - 1U);
        }
    }
}
