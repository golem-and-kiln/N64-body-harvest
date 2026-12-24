/* Aiming reticle, target-lock transition state, billboarded glow/flare display lists, and pause/lock guards. */
#include "game_api.h"
#include "render/scene_and_models_state.h"

STATIC_ASSERT(sizeof(SceneAndModelsBhSceneGfxCmd) == 0x08, "BhSceneGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(SceneAndModelsBhSceneVtx) == 0x10, "BhSceneVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhSceneBillboardBasis) == 0x18, "BhSceneBillboardBasis must be 24 bytes");
STATIC_ASSERT(sizeof(BhSceneBuildingEntry) == 0x18, "BhSceneBuildingEntry must be 24 bytes");
STATIC_ASSERT(sizeof(BhSceneEntityStats) == 0x70, "BhSceneEntityStats must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhSceneWeaponFlagsEntry) == 0x18, "BhSceneWeaponFlagsEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhSceneFlareState) == 0x80, "BhSceneFlareState must be 0x80 bytes");
STATIC_ASSERT(offsetof(BhSceneFlareState, flare_pos) == 0x30, "BhSceneFlareState.flare_pos must be at 0x30");
STATIC_ASSERT(offsetof(BhSceneFlareState, flare_scale) == 0x60, "BhSceneFlareState.flare_scale must be at 0x60");
STATIC_ASSERT(offsetof(BhSceneFlareState, tex_ids) == 0x62, "BhSceneFlareState.tex_ids must be at 0x62");
STATIC_ASSERT(offsetof(BhSceneFlareState, active) == 0x66, "BhSceneFlareState.active must be at 0x66");
STATIC_ASSERT(offsetof(BhSceneFlareState, target_alt_b) == 0x7F, "BhSceneFlareState.target_alt_b must be at 0x7F");
STATIC_ASSERT(offsetof(BhSceneArchetype, reticle_multipass_flag) == 0x55, "BhSceneArchetype.reticle_multipass_flag must be at 0x55");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhScene_AddrToPtr(u32 addr) {
    BhSceneAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhScene_PtrToAddr(void *ptr) {
    BhSceneAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the active aim reticle / flare state block at gArenaWork_0278. */
static BhSceneFlareState *BhScene_GetFlareState(void) {
    void *raw = &gArenaWork_0278;

    return raw;
}

/* Returns the camera-aligned billboard basis vectors at gArenaWork_0344. */
static const BhSceneBillboardBasis *BhScene_GetBillboardBasis(void) {
    void *raw = &gArenaWork_0344;

    return raw;
}

/* Invokes AlienHarvesters_101 via its real binary ABI to retrieve an entity archetype. */
static const BhSceneArchetype *BhScene_LookupArchetype(void *entity) {
    BhSceneArchetypeFnBridge bridge = { 0 };

    bridge.void_fn = AlienHarvesters_101;
    return bridge.lookup_fn(entity);
}

/* Emits one 64-bit RSP/RDP display list command into gBhState_0023. */
static void BhScene_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhScene_AddrToPtr(gBhState_0023);
    SceneAndModelsBhSceneGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(SceneAndModelsBhSceneGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends one 16-byte vertex to gBhState_0040 with zeroed vertex color and flag. */
static void BhScene_PushVertex(f32 x, f32 y, f32 z, s16 s, s16 t) {
    void *vtx_raw = BhScene_AddrToPtr(gBhState_0040);
    SceneAndModelsBhSceneVtx *vtx = vtx_raw;

    vtx->x = (s16)(s32)x;
    vtx->y = (s16)(s32)y;
    vtx->z = (s16)(s32)z;
    vtx->flag = 0U;
    vtx->s = s;
    vtx->t = t;
    vtx->r = 0U;
    vtx->g = 0U;
    vtx->b = 0U;
    vtx->a = 0U;
    gBhState_0040 += (u32)sizeof(SceneAndModelsBhSceneVtx);
}

/* Packs 8-bit RGBA components into a 32-bit RSP color word. */
static u32 BhScene_PackRgba(u32 r, u32 g, u32 b, u32 a) {
    return ((r & BH_SCENE_MASK_U8) << 24) |
           ((g & BH_SCENE_MASK_U8) << 16) |
           ((b & BH_SCENE_MASK_U8) << 8) |
           (a & BH_SCENE_MASK_U8);
}

/* Emits the shared RSP/RDP render mode preamble used by SceneAnd_045 and SceneAnd_046. */
static void BhScene_EmitReticlePreamble(void) {
    BhScene_EmitGfxCmd(BH_SCENE_DL_MTX_PUSH, BhScene_PtrToAddr(&gBhConst_0179) & BH_SCENE_K0_PHYS_MASK);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_CLEAR_GEOM, BH_SCENE_DL_CLEAR_GEOM_VAL);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SET_GEOM, BH_SCENE_DL_SET_GEOM_SHADE);
    BhScene_EmitGfxCmd(BH_SCENE_DL_TEXTURE_ON, BH_SCENE_DL_TEXTURE_SCALE);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SET_OTHER_H_Z, BH_SCENE_DL_OTHER_H_Z_VAL);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SET_OTHER_H_CLUT, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SET_OTHER_H_PERSP, BH_SCENE_DL_OTHER_H_PERSP_ON);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SET_OTHER_L, BH_SCENE_DL_OTHER_L_RETICLE);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SET_OTHER_H_LUT, 0U);
}

void SceneAnd_037(void) {
    gGameData_0114 = BH_SCENE_FADE_IDLE;
    gGameData_0115 = 0U;
    gGameData_0116 = BH_SCENE_LOCK_NONE;
    gGameData_0117 = 0U;
    SceneAnd_036();
}

s32 SceneAnd_038(u8 current, u8 target, s32 step) {
    s32 cur_val = (s32)current & (s32)BH_SCENE_MASK_U8;
    s32 tgt_val = (s32)target & (s32)BH_SCENE_MASK_U8;
    s32 step_val = step & (s32)BH_SCENE_MASK_U8;

    if (tgt_val < cur_val) {
        if ((cur_val < step_val) || ((cur_val - tgt_val) < step_val)) {
            return tgt_val;
        }
        return (cur_val - step_val) & (s32)BH_SCENE_MASK_U8;
    }

    if (cur_val < tgt_val) {
        if (((0xFF - step_val) < cur_val) || ((tgt_val - cur_val) < step_val)) {
            return tgt_val;
        }
        return (cur_val + step_val) & (s32)BH_SCENE_MASK_U8;
    }

    return cur_val;
}

s32 SceneAnd_039(void) {
    void *bldg_raw = BhScene_AddrToPtr(gArenaWork_0547);
    const BhSceneBuildingEntry *bldg = bldg_raw;
    void *base_raw = &gBhState_0015;
    const BhSceneBuildingEntry *base = base_raw;
    void *mask_raw = &gArenaWork_0209;
    const u32 *bldg_mask = mask_raw;
    s16 bldg_idx = (s16)(bldg - base);
    s32 word_idx = (s32)bldg_idx >> BH_SCENE_BLDG_WORD_SHIFT;
    s32 bit_idx = (s32)bldg_idx & BH_SCENE_BLDG_BIT_MASK;

    return (bldg_mask[word_idx] & (1U << bit_idx)) != 0U;
}

void SceneAnd_040(void) {
    if (((gBhState_0025 & BH_SCENE_PAUSE_INPUT_MASK) != 0U) &&
        (gBhState_0068 != BH_SCENE_MODE_PAUSED) &&
        (gBhState_0068 != BH_SCENE_MODE_MAP) &&
        (gBhState_0415 == 0U) &&
        (Comms_Routine_021() == 0) &&
        (gBhState_0433 == 0)) {
        void *player_raw = BhScene_AddrToPtr(gBhState_0019);
        const BhScenePlayerEntity *player = player_raw;

        gArenaWork_0566 = gArenaWork_0565;
        gBhState_0484 = (u32)gBhState_0068;
        gArenaWork_0565 = BH_SCENE_MODE_PAUSED;
        gBhState_0068 = BH_SCENE_MODE_ACTIVE_PAUSE;
        gArenaWork_0259 = (s16)BH_SCENE_MASK_U8;
        gArenaWork_0258 = 0;
        gBhState_0463 = gBhState_0394;
        gArenaWork_0577 = player->yaw_06;
        gArenaWork_0250 = gBhState_0390;
        Audio_Routine_059(BH_SCENE_PAUSE_SFX_ID);
    }
}

void SceneAnd_041(void) {
    BhSceneFlareState *flare = BhScene_GetFlareState();
    void *player_raw = BhScene_AddrToPtr(gBhState_0019);
    const BhScenePlayerEntity *player = player_raw;
    s16 fade_state;
    s16 lock_state;

    if (((gBhState_0025 & BH_SCENE_AIM_INPUT_MASK) != 0U) || (player->type_id != 0U)) {
        fade_state = (s16)gGameData_0114;
        if (fade_state != BH_SCENE_FADE_ACTIVE) {
            gGameData_0114 = BH_SCENE_FADE_IN;
            flare->target_inner_alpha = BH_SCENE_ALPHA_INNER_ON;
            flare->target_outer_alpha = BH_SCENE_ALPHA_OUTER_ON;
            fade_state = BH_SCENE_FADE_IN;
        }
    } else {
        fade_state = (s16)gGameData_0114;
        if (fade_state != BH_SCENE_FADE_IDLE) {
            gGameData_0114 = BH_SCENE_FADE_OUT;
            flare->target_inner_alpha = 0U;
            flare->target_outer_alpha = 0U;
            fade_state = BH_SCENE_FADE_OUT;
        }
    }

    if (fade_state == BH_SCENE_FADE_IN) {
        s16 fade_alpha = (s16)((s16)gGameData_0115 + BH_SCENE_FADE_STEP_IN);

        gGameData_0115 = (u32)(s32)fade_alpha;
        if (fade_alpha >= BH_SCENE_FADE_DONE_THRESH) {
            gGameData_0114 = BH_SCENE_FADE_ACTIVE;
            fade_state = BH_SCENE_FADE_ACTIVE;
            gGameData_0115 = BH_SCENE_MASK_U8;
        }
    }

    if (fade_state == BH_SCENE_FADE_OUT) {
        s16 fade_alpha = (s16)((s16)gGameData_0115 - BH_SCENE_FADE_STEP_OUT);

        gGameData_0115 = (u32)(s32)fade_alpha;
        if (fade_alpha < BH_SCENE_FADE_STEP_OUT) {
            gGameData_0114 = BH_SCENE_FADE_IDLE;
            gGameData_0115 = 0U;
        }
    }

    if (((gArenaWork_0548 != 0U) ||
         ((gArenaWork_0547 != 0U) && (SceneAnd_039() != 0)) ||
         (gArenaWork_0567 == BH_SCENE_TARGET_KIND_BOSS)) &&
        ((s16)gGameData_0114 == BH_SCENE_FADE_ACTIVE)) {
        lock_state = (s16)gGameData_0116;
        if (lock_state == BH_SCENE_LOCK_NONE) {
            gGameData_0116 = BH_SCENE_LOCK_COUNTDOWN;
            gGameData_0117 = (u32)BH_SCENE_LOCK_COUNTDOWN_TICKS;
            gArenaWork_0280 = Audio_Routine_053(BH_SCENE_LOCK_SFX_ID);
            flare->target_outer_r = BH_SCENE_COLOR_LOCK_R;
            flare->target_outer_g = BH_SCENE_COLOR_LOCK_G;
            flare->target_outer_b = BH_SCENE_COLOR_LOCK_B;
            flare->target_alt_r = BH_SCENE_COLOR_LOCK_R;
            flare->target_alt_g = BH_SCENE_COLOR_LOCK_G;
            flare->target_alt_b = BH_SCENE_COLOR_LOCK_B;
            flare->outer_r = BH_SCENE_COLOR_LOCK_R;
            flare->outer_g = BH_SCENE_COLOR_LOCK_G;
            flare->outer_b = BH_SCENE_COLOR_LOCK_B;
            flare->alt_r = BH_SCENE_COLOR_LOCK_R;
            flare->alt_g = BH_SCENE_COLOR_LOCK_G;
            flare->alt_b = BH_SCENE_COLOR_LOCK_B;
            flare->target_outer_alpha = BH_SCENE_ALPHA_OUTER_LOCK;
            lock_state = (s16)gGameData_0116;
        }
        if (lock_state == BH_SCENE_LOCK_COUNTDOWN) {
            s16 countdown = (s16)((s16)gGameData_0117 - 1);

            gGameData_0117 = (u32)(s32)countdown;
            if (countdown == 0) {
                gGameData_0116 = BH_SCENE_LOCK_ENGAGED;
                WaveAnd_057(0);
                flare->target_roll_speed = (u8)BH_SCENE_MASK_U8;
                flare->pulse_mode = BH_SCENE_PULSE_GROW;
            }
        }
    } else {
        gGameData_0116 = BH_SCENE_LOCK_NONE;
        if (gGameData_0143 == (u32)BH_SCENE_LOCK_COUNTDOWN) {
            Audio_Routine_067(gArenaWork_0280);
        }
        flare->target_outer_r = BH_SCENE_COLOR_OUTER_IDLE_R;
        flare->target_outer_g = BH_SCENE_COLOR_OUTER_IDLE_G;
        flare->target_outer_b = BH_SCENE_COLOR_OUTER_IDLE_B;
        flare->target_alt_r = BH_SCENE_COLOR_ALT_IDLE_R;
        flare->target_alt_g = BH_SCENE_COLOR_ALT_IDLE_G;
        flare->target_alt_b = BH_SCENE_COLOR_ALT_IDLE_B;
        flare->target_outer_alpha = BH_SCENE_ALPHA_OUTER_ON;
        flare->pulse_mode = BH_SCENE_PULSE_SETTLE;
    }

    flare->alt_r = (u8)SceneAnd_038(flare->alt_r, flare->target_alt_r, BH_SCENE_COLOR_STEP_FAST);
    flare->alt_g = (u8)SceneAnd_038(flare->alt_g, flare->target_alt_g, BH_SCENE_COLOR_STEP_FAST);
    flare->alt_b = (u8)SceneAnd_038(flare->alt_b, flare->target_alt_b, BH_SCENE_COLOR_STEP_FAST);
    flare->outer_alpha = (u8)SceneAnd_038(flare->outer_alpha, flare->target_outer_alpha, BH_SCENE_ALPHA_STEP_SLOW);
    flare->inner_alpha = (u8)SceneAnd_038(flare->inner_alpha, flare->target_inner_alpha, BH_SCENE_ALPHA_STEP_SLOW);
    flare->level_68 = (u8)SceneAnd_038(flare->level_68, flare->target_level_67, BH_SCENE_ALPHA_STEP_SLOW);

    lock_state = (s16)gGameData_0116;
    if (lock_state == BH_SCENE_LOCK_COUNTDOWN) {
        flare->roll_angle = (u8)(flare->roll_angle + BH_SCENE_ROLL_STEP_LOCK);
    } else {
        if (lock_state == BH_SCENE_LOCK_ENGAGED) {
            flare->roll_angle = (u8)SceneAnd_038(flare->roll_angle, flare->target_roll_speed, BH_SCENE_COLOR_STEP_FAST);
        } else {
            flare->outer_r = (u8)SceneAnd_038(flare->outer_r, flare->target_outer_r, BH_SCENE_COLOR_STEP_FAST);
            flare->outer_g = (u8)SceneAnd_038(flare->outer_g, flare->target_outer_g, BH_SCENE_COLOR_STEP_FAST);
            flare->outer_b = (u8)SceneAnd_038(flare->outer_b, flare->target_outer_b, BH_SCENE_COLOR_STEP_FAST);
            flare->roll_angle = (u8)(flare->roll_angle + BH_SCENE_ROLL_STEP_IDLE);
        }
        lock_state = (s16)gGameData_0116;
    }

    gGameData_0143 = (u32)(u8)lock_state;
}

void SceneAnd_042(s32 slot_idx) {
    BhSceneFlareState *flare = BhScene_GetFlareState();
    const BhSceneBillboardBasis *basis = BhScene_GetBillboardBasis();
    u32 idx = (u32)slot_idx & BH_SCENE_MASK_U8;
    f32 scale = (f32)((f64)(u32)flare->flare_scale * BH_SCENE_FLARE_SCALE_UNIT);
    f32 ax = scale * basis->axis_a.x;
    f32 ay = scale * basis->axis_a.y;
    f32 az = scale * basis->axis_a.z;
    f32 bx = scale * basis->axis_b.x;
    f32 by = scale * basis->axis_b.y;
    f32 bz = scale * basis->axis_b.z;
    const BhSceneVec3f *pos = &flare->flare_pos[idx];
    u32 tex_phys = (BhScene_PtrToAddr(gRspSegment_0023) + ((u32)flare->tex_ids[idx] << BH_SCENE_TEX_STRIDE_SHIFT)) &
                   BH_SCENE_K0_PHYS_MASK;
    u32 vtx_start = gBhState_0040;

    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTIMG_IA8, tex_phys);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTILE_LOAD, BH_SCENE_DL_SETTILE_LOAD_W1);
    BhScene_EmitGfxCmd(BH_SCENE_DL_LOADSYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_LOADBLOCK, BH_SCENE_DL_LOADBLOCK_16X16);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTILE_DRAW_16, BH_SCENE_DL_SETTILE_DRAW_W1);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTILESIZE, BH_SCENE_DL_TILESIZE_16X16);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);

    BhScene_PushVertex(pos->x + ax, pos->y + ay, pos->z + az, 0, 0);
    BhScene_PushVertex(pos->x + bx, pos->y + by, pos->z + bz, BH_SCENE_QUAD_TC_MAX, 0);
    BhScene_PushVertex(pos->x - ax, pos->y - ay, pos->z - az, BH_SCENE_QUAD_TC_MAX, BH_SCENE_QUAD_TC_MAX);
    BhScene_PushVertex(pos->x - bx, pos->y - by, pos->z - bz, 0, BH_SCENE_QUAD_TC_MAX);

    BhScene_EmitGfxCmd(BH_SCENE_DL_VTX_4, vtx_start & BH_SCENE_K0_PHYS_MASK);
    BhScene_EmitGfxCmd(BH_SCENE_DL_TRI2_QUAD_HI, BH_SCENE_DL_TRI2_QUAD_LO);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
}

void SceneAnd_043(void) {
    BhSceneFlareState *flare = BhScene_GetFlareState();
    f32 sum_x = (f32)((f64)(flare->axis_a.x + flare->axis_b.x) * BH_SCENE_HALF_SCALE);
    f32 sum_y = (f32)((f64)(flare->axis_a.y + flare->axis_b.y) * BH_SCENE_HALF_SCALE);
    f32 sum_z = (f32)((f64)(flare->axis_a.z + flare->axis_b.z) * BH_SCENE_HALF_SCALE);
    f32 diff_x = (f32)((f64)(flare->axis_a.x - flare->axis_b.x) * BH_SCENE_HALF_SCALE);
    f32 diff_y = (f32)((f64)(flare->axis_a.y - flare->axis_b.y) * BH_SCENE_HALF_SCALE);
    f32 diff_z = (f32)((f64)(flare->axis_a.z - flare->axis_b.z) * BH_SCENE_HALF_SCALE);
    u32 vtx_start;

    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTIMG_IA8, BhScene_PtrToAddr(gRspSegment_0056) & BH_SCENE_K0_PHYS_MASK);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTILE_LOAD, BH_SCENE_DL_SETTILE_LOAD_W1);
    BhScene_EmitGfxCmd(BH_SCENE_DL_LOADSYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_LOADBLOCK, BH_SCENE_DL_LOADBLOCK_32X32);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTILE_DRAW_32, BH_SCENE_DL_SETTILE_DRAW_W1);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SETTILESIZE, BH_SCENE_DL_TILESIZE_32X32);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);

    vtx_start = gBhState_0040;
    BhScene_PushVertex(flare->base_pos.x + flare->axis_a.x, flare->base_pos.y + flare->axis_a.y, flare->base_pos.z + flare->axis_a.z, 0, 0);
    BhScene_PushVertex(flare->base_pos.x + sum_x, flare->base_pos.y + sum_y, flare->base_pos.z + sum_z, BH_SCENE_GRID_TC_MAX, 0);
    BhScene_PushVertex(flare->base_pos.x + flare->axis_b.x, flare->base_pos.y + flare->axis_b.y, flare->base_pos.z + flare->axis_b.z, 0, 0);
    BhScene_PushVertex(flare->base_pos.x + diff_x, flare->base_pos.y + diff_y, flare->base_pos.z + diff_z, 0, BH_SCENE_GRID_TC_MAX);
    BhScene_PushVertex(flare->base_pos.x, flare->base_pos.y, flare->base_pos.z, BH_SCENE_GRID_TC_MAX, BH_SCENE_GRID_TC_MAX);
    BhScene_PushVertex(flare->base_pos.x - diff_x, flare->base_pos.y - diff_y, flare->base_pos.z - diff_z, 0, BH_SCENE_GRID_TC_MAX);
    BhScene_PushVertex(flare->base_pos.x - flare->axis_b.x, flare->base_pos.y - flare->axis_b.y, flare->base_pos.z - flare->axis_b.z, 0, 0);
    BhScene_PushVertex(flare->base_pos.x - sum_x, flare->base_pos.y - sum_y, flare->base_pos.z - sum_z, BH_SCENE_GRID_TC_MAX, 0);
    BhScene_PushVertex(flare->base_pos.x - flare->axis_a.x, flare->base_pos.y - flare->axis_a.y, flare->base_pos.z - flare->axis_a.z, 0, 0);

    BhScene_EmitGfxCmd(BH_SCENE_DL_VTX_9, vtx_start & BH_SCENE_K0_PHYS_MASK);
    BhScene_EmitGfxCmd(BH_SCENE_DL_TRI2_GRID0_HI, BH_SCENE_DL_TRI2_GRID0_LO);
    BhScene_EmitGfxCmd(BH_SCENE_DL_TRI2_GRID1_HI, BH_SCENE_DL_TRI2_GRID1_LO);
    BhScene_EmitGfxCmd(BH_SCENE_DL_TRI2_GRID2_HI, BH_SCENE_DL_TRI2_GRID2_LO);
    BhScene_EmitGfxCmd(BH_SCENE_DL_TRI2_GRID3_HI, BH_SCENE_DL_TRI2_GRID3_LO);
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
}

s32 SceneAnd_044(void) {
    void *player_raw = BhScene_AddrToPtr(gBhState_0019);
    const BhScenePlayerEntity *player = player_raw;
    void *stats_raw = &gArenaWork_0828;
    const BhSceneEntityStats *stats = stats_raw;
    void *wflags_raw = &gGameData_0351;
    const BhSceneWeaponFlagsEntry *wflags = wflags_raw;
    s32 weapon_id;

    if ((s16)gGameData_0114 == BH_SCENE_FADE_IDLE) {
        return 0;
    }

    weapon_id = stats[player->type_id].weapon_param;
    if (weapon_id == 0) {
        return 0;
    }

    if ((wflags[weapon_id].flags_00 & BH_SCENE_WEAPON_NO_RETICLE_BIT) != 0U) {
        return 0;
    }

    if ((gArenaWork_0031 & BH_SCENE_ARENA_FLAG_MASK_OFF) != 0) {
        return 0;
    }

    if ((gBhState_0068 == BH_SCENE_MODE_PAUSED) || (gBhState_0068 == BH_SCENE_MODE_MAP)) {
        return 0;
    }

    return 1;
}

void SceneAnd_045(void) {
    BhSceneFlareState *flare = BhScene_GetFlareState();

    if ((flare->active == 1U) && (SceneAnd_044() != 0)) {
        u32 prim_rgba = BhScene_PackRgba(
            flare->core_r,
            flare->core_g,
            flare->core_b,
            (u32)flare->inner_alpha >> 1);

        BhScene_EmitReticlePreamble();
        BhScene_EmitGfxCmd(BH_SCENE_DL_SETCOMBINE_HI, BH_SCENE_DL_SETCOMBINE_LO);
        BhScene_EmitGfxCmd(BH_SCENE_DL_SETPRIMCOLOR, prim_rgba);
        BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
        SceneAnd_043();
    }
}

void SceneAnd_046(s16 pos_x, s16 pos_y, s16 pos_z, s16 roll_bias) {
    BhSceneFlareState *flare = BhScene_GetFlareState();
    const BhSceneBillboardBasis *basis = BhScene_GetBillboardBasis();
    void *player_raw = BhScene_AddrToPtr(gBhState_0019);
    const BhScenePlayerEntity *player = player_raw;
    void *cam_raw = BhScene_AddrToPtr(gBhState_0214);
    const BhSceneCameraState *cam = cam_raw;
    void *mpos_raw = &gBhState_0020;
    BhSceneVec3s *model_pos = mpos_raw;
    void *mrot_raw = &gBhState_0021;
    BhSceneVec3s *model_rot = mrot_raw;
    void *mscale_raw = &gBhState_0022;
    BhSceneVec3s *model_scale = mscale_raw;
    void *mtx_raw = BhScene_AddrToPtr((u32)gBhState_0024);
    s32 *mtx_ptr = mtx_raw;
    f32 fx = (f32)pos_x;
    f32 fy = (f32)pos_y;
    f32 fz = (f32)pos_z;
    f32 pdx;
    f32 pdy;
    f32 pdz;
    f32 cam_dx;
    f32 cam_dy;
    f32 cam_dz;
    f32 cam_dist;
    f32 sixth_dist;
    f32 eye_dx;
    f32 eye_dz;
    s32 dist_xz;
    s16 uniform_scale;
    u8 pulse_val;

    (void)roll_bias;
    flare->active = 1U;
    flare->base_pos.x = fx;
    flare->base_pos.y = fy;
    flare->base_pos.z = fz;

    BhScene_EmitReticlePreamble();
    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);

    if (flare->pulse_mode == BH_SCENE_PULSE_GROW) {
        flare->pulse_scale = (u8)(flare->pulse_scale + BH_SCENE_PULSE_STEP);
        pulse_val = flare->pulse_scale;
    } else if (flare->pulse_mode == BH_SCENE_PULSE_SHRINK) {
        flare->pulse_scale = (u8)(flare->pulse_scale - BH_SCENE_PULSE_STEP);
        pulse_val = flare->pulse_scale;
    } else {
        pulse_val = flare->pulse_scale;
        if (pulse_val < BH_SCENE_PULSE_SETTLE_LOW) {
            flare->pulse_scale = (u8)(pulse_val + BH_SCENE_PULSE_SETTLE_STEP);
            pulse_val = flare->pulse_scale;
        } else if (pulse_val >= BH_SCENE_PULSE_SETTLE_HIGH) {
            flare->pulse_scale = (u8)(pulse_val - BH_SCENE_PULSE_SETTLE_STEP);
            pulse_val = flare->pulse_scale;
        }
    }

    if ((pulse_val >= BH_SCENE_PULSE_MAX) && (flare->pulse_mode == BH_SCENE_PULSE_GROW)) {
        flare->pulse_mode = BH_SCENE_PULSE_SHRINK;
    }
    if ((pulse_val < BH_SCENE_PULSE_MIN) && (flare->pulse_mode == BH_SCENE_PULSE_SHRINK)) {
        flare->pulse_mode = BH_SCENE_PULSE_GROW;
    }

    BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_DL_SETCOMBINE_HI, BH_SCENE_DL_SETCOMBINE_LO);
    BhScene_EmitGfxCmd(
        BH_SCENE_DL_SETPRIMCOLOR,
        BhScene_PackRgba(flare->core_r, flare->core_g, flare->core_b, flare->inner_alpha));

    pdx = (f32)(player->pos_x - pos_x);
    pdy = (f32)(player->pos_y - pos_y);
    pdz = (f32)(player->pos_z - pos_z);
    (void)sqrtf((pdx * pdx) + (pdy * pdy) + (pdz * pdz));

    cam_dx = (gBhConstFlt_0062 * BH_SCENE_WORLD_SCALE) - fx;
    cam_dy = (gBhConstFlt_0063 * BH_SCENE_WORLD_SCALE) - fy;
    cam_dz = (gBhConstFlt_0064 * BH_SCENE_WORLD_SCALE) - fz;
    cam_dist = sqrtf((cam_dx * cam_dx) + (cam_dy * cam_dy) + (cam_dz * cam_dz));
    flare->flare_scale = (u16)(u32)cam_dist;

    sixth_dist = cam_dist / BH_SCENE_BILLBOARD_DIV;
    flare->axis_a.x = sixth_dist * basis->axis_a.x;
    flare->axis_a.y = sixth_dist * basis->axis_a.y;
    flare->axis_a.z = sixth_dist * basis->axis_a.z;
    flare->axis_b.x = sixth_dist * basis->axis_b.x;
    flare->axis_b.y = sixth_dist * basis->axis_b.y;
    flare->axis_b.z = sixth_dist * basis->axis_b.z;
    flare->corner_pos.x = flare->base_pos.x + flare->axis_b.x;
    flare->corner_pos.y = flare->base_pos.y + flare->axis_b.y;
    flare->corner_pos.z = flare->base_pos.z + flare->axis_b.z;

    SceneAnd_043();

    BhScene_EmitGfxCmd(
        BH_SCENE_DL_SETPRIMCOLOR,
        BhScene_PackRgba(flare->outer_r, flare->outer_g, flare->outer_b, flare->outer_alpha));

    eye_dx = cam->eye_x - fx;
    eye_dz = cam->eye_z - fz;
    dist_xz = (s32)sqrtf((f32)((s32)((f32)(s32)(eye_dx * eye_dx) + (eye_dz * eye_dz))));

    model_pos->x = pos_x;
    model_pos->y = pos_y;
    model_pos->z = pos_z;
    model_rot->x = Core_Routine_035(cam->at_z - cam->eye_z, cam->at_x - cam->eye_x);
    model_rot->y = (s16)((u32)flare->roll_angle << 8);
    model_rot->z = (s16)(BH_SCENE_CAM_PITCH_OFFSET - Core_Routine_035(cam->at_y - fy, (f32)dist_xz));

    uniform_scale = (s16)(s32)((f32)(u32)flare->pulse_scale + sixth_dist);
    model_scale->x = uniform_scale;
    model_scale->y = uniform_scale;
    model_scale->z = uniform_scale;

    Render_Routine_003(&model_pos->x, model_rot, &model_scale->x, mtx_ptr);
    BhScene_EmitGfxCmd(BH_SCENE_DL_MTX_NOPUSH, (u32)gBhState_0024 & BH_SCENE_K0_PHYS_MASK);
    gBhState_0024 += BH_SCENE_MTX_BYTE_SIZE;
    BhScene_EmitGfxCmd(BH_SCENE_DL_BRANCH_DL, BhScene_PtrToAddr(gRspSegment_0057));
}

void SceneAnd_047(void *target_ptr) {
    const BhSceneArchetype *archetype = BhScene_LookupArchetype(target_ptr);
    BhSceneFlareState *flare = BhScene_GetFlareState();
    const BhScenePlayerEntity *target = target_ptr;
    void *cam_raw = BhScene_AddrToPtr(gBhState_0214);
    const BhSceneCameraState *cam = cam_raw;
    u8 fade_alpha = (u8)(s16)gGameData_0115;
    u8 base_r = BH_SCENE_COLOR_BASE_R;
    u8 base_g = BH_SCENE_COLOR_BASE_G;
    u8 base_b = BH_SCENE_COLOR_BASE_B;

    gArenaWork_0279 = 0;
    flare->active = 0U;

    if (SceneAnd_044() != 0) {
        s32 clamped_145;
        s16 dx;
        s16 dy;
        s16 dz;
        s32 dist_sq;
        s32 smooth_dist;
        s32 alpha_step;
        s32 passes;

        if (((gArenaWork_0547 != 0U) && (SceneAnd_039() != 0)) ||
            (gArenaWork_0567 == BH_SCENE_TARGET_KIND_ALT_A) ||
            (gArenaWork_0567 == BH_SCENE_TARGET_KIND_ALT_B)) {
            base_r = (u8)BH_SCENE_MASK_U8;
            base_g = 0U;
            base_b = 0U;
        }

        clamped_145 = (s32)gGameData_0145;
        if (clamped_145 < 0) {
            clamped_145 = 0;
        }
        if (clamped_145 >= (BH_SCENE_TIMER_MAX_145 + 1)) {
            clamped_145 = BH_SCENE_TIMER_MAX_145;
        }
        gGameData_0145 = (u32)clamped_145;

        if ((s32)gGameData_0144 > 0) {
            gGameData_0144 = (u32)((s32)gGameData_0144 - 1);
        }

        gGameData_0118 = (u32)(s32)target->pos_x;
        gGameData_0120 = (u32)(s32)target->pos_y;
        gGameData_0122 = (u32)(s32)target->pos_z;

        dx = (s16)(s32)(cam->eye_x - (f32)target->pos_x);
        dy = (s16)(s32)(cam->eye_y - (f32)target->pos_y);
        dz = (s16)(s32)(cam->eye_z - (f32)target->pos_z);
        dist_sq = Render_Routine_012(dy) + ((s32)dx * (s32)dx) + ((s32)dz * (s32)dz);
        smooth_dist = (((s32)sqrtf((f32)dist_sq) - (s32)gGameData_0146) / 2) + (s32)gGameData_0146;
        gGameData_0146 = (u32)smooth_dist;

        switch ((BhSceneFadeState)(s16)gGameData_0114) {
            case BH_SCENE_FADE_ACTIVE:
                BhScene_EmitGfxCmd(
                    BH_SCENE_DL_SETPRIMCOLOR_LOD,
                    BhScene_PackRgba(base_r, base_g, base_b, BH_SCENE_MASK_U8));
                break;

            case BH_SCENE_FADE_IN:
                if (fade_alpha < BH_SCENE_FADE_MID_THRESH) {
                    u32 gray = (((u32)fade_alpha * BH_SCENE_MASK_U8) / BH_SCENE_FADE_MID_DIV) & BH_SCENE_MASK_U8;

                    BhScene_EmitGfxCmd(BH_SCENE_DL_SETPRIMCOLOR_LOD, BhScene_PackRgba(gray, gray, gray, gray));
                } else {
                    f32 t = (f32)(BH_SCENE_MASK_U8 - (u32)fade_alpha) / BH_SCENE_FADE_TAIL_DIV;
                    u32 blend_r = (u32)((f32)base_r + ((f32)(BH_SCENE_MASK_U8 - (u32)base_r) * t));
                    u32 blend_g = (u32)((f32)base_g + ((f32)(BH_SCENE_MASK_U8 - (u32)base_g) * t));
                    u32 blend_b = (u32)((f32)base_b + ((f32)(BH_SCENE_MASK_U8 - (u32)base_b) * t));

                    BhScene_EmitGfxCmd(
                        BH_SCENE_DL_SETPRIMCOLOR_LOD,
                        BhScene_PackRgba(blend_r, blend_g, blend_b, BH_SCENE_MASK_U8));
                }
                break;

            case BH_SCENE_FADE_OUT:
                BhScene_EmitGfxCmd(
                    BH_SCENE_DL_SETPRIMCOLOR_LOD,
                    BhScene_PackRgba(base_r, base_g, base_b, fade_alpha));
                break;

            case BH_SCENE_FADE_IDLE:
            default:
                break;
        }

        alpha_step = (BH_SCENE_DIST_BIAS - smooth_dist) / BH_SCENE_DIST_ALPHA_DIV;
        passes = BH_SCENE_PASS_COUNT_MULTI;
        do {
            s16 pass_alpha;

            if (((s16)gGameData_0114 != BH_SCENE_FADE_IN) || (fade_alpha >= BH_SCENE_FADE_BLEND_THRESH)) {
                pass_alpha = (s16)((s32)BH_SCENE_MASK_U8 - alpha_step);
            } else {
                pass_alpha = (s16)(((s32)fade_alpha * 2) - alpha_step);
            }

            SceneAnd_046(
                (s16)(s32)gGameData_0118,
                (s16)(s32)gGameData_0120,
                (s16)(s32)gGameData_0122,
                pass_alpha);

            if (archetype->reticle_multipass_flag != 0U) {
                passes -= 1;
            } else {
                passes = 1;
            }
        } while (passes >= 2);

        if (((gArenaWork_0548 != 0U) || (gArenaWork_0546 != 0U) || (gArenaWork_0547 != 0U)) &&
            ((s16)gGameData_0114 == BH_SCENE_FADE_ACTIVE)) {
            u32 lock_rgba;

            if ((s16)gGameData_0116 != BH_SCENE_LOCK_ENGAGED) {
                lock_rgba = BhScene_PackRgba(
                    BH_SCENE_MASK_U8,
                    BH_SCENE_MASK_U8,
                    BH_SCENE_MASK_U8,
                    (u32)((s32)BH_SCENE_MASK_U8 - ((s16)gGameData_0117 * BH_SCENE_COLOR_FLASH_STEP)));
            } else {
                u32 pulse = (gBhState_0017 & 7U) * BH_SCENE_COLOR_PULSE_STEP;

                lock_rgba = BhScene_PackRgba(
                    BH_SCENE_MASK_U8,
                    (pulse * 2U) + BH_SCENE_COLOR_PULSE_BASE,
                    pulse + BH_SCENE_COLOR_PULSE_BASE,
                    BH_SCENE_MASK_U8);
            }
            BhScene_EmitGfxCmd(BH_SCENE_DL_SETPRIMCOLOR_LOD, lock_rgba);
        }

        BhScene_EmitGfxCmd(BH_SCENE_DL_SET_OTHER_H_Z, BH_SCENE_DL_OTHER_H_Z_VAL);
        BhScene_EmitGfxCmd(BH_SCENE_DL_TEXTURE_ON, BH_SCENE_DL_TEXTURE_SCALE);
        BhScene_EmitGfxCmd(BH_SCENE_DL_PIPESYNC, 0U);
        BhScene_EmitGfxCmd(BH_SCENE_DL_SET_OTHER_L, BH_SCENE_DL_OTHER_L_SCENE);
        BhScene_EmitGfxCmd(BH_SCENE_DL_SET_GEOM, BH_SCENE_DL_SET_GEOM_SCENE);
    }
}

s32 SceneAnd_048(void) {
    if (gArenaWork_0269 == 0) {
        return 1;
    }
    return 0;
}
