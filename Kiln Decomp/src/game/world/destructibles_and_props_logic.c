/* Debug/gameplay camera matrix setup, offscreen vehicle shadow rendering, display list bone stripping, and terrain line-of-sight checks. */
#include "game_api.h"
#include "world/destructibles_and_props_logic.h"

STATIC_ASSERT(sizeof(BhDlGfxCmd) == 0x08, "BhDlGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDlControllerPad) == 0x06, "BhDlControllerPad must be 6 bytes");
STATIC_ASSERT(sizeof(BhDlVehicleType) == 0x70, "BhDlVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhDlModelPart) == 0x10, "BhDlModelPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhDlVehicleNameEntry) == 0x08, "BhDlVehicleNameEntry must be 8 bytes");

/* Converts a 32-bit guest virtual address to a host pointer without plain casts. */
static void *BhDl_AddrToPtr(u32 addr) {
    BhDlAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Extracts a 32-bit guest virtual address from a host pointer without plain casts. */
static u32 BhDl_PtrToAddr(void *ptr) {
    BhDlAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Resolves a segmented RSP address using Audio_Routine_001's pointer-returning binary ABI. */
static void *BhDl_ResolveSegmentPtr(u32 seg_addr) {
    BhDlAddrConv bridge = { 0 };

    bridge.seg_to_virt_proto = Audio_Routine_001;
    return bridge.seg_to_virt_fn(seg_addr);
}

/* Appends one 64-bit RSP/RDP display list command to gBhState_0023. */
static void BhDl_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhDl_AddrToPtr(gBhState_0023);
    BhDlGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDlGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Invokes an articulated part's guest render callback with its part index. */
static void BhDl_InvokePartCallback(u32 fn_addr, u8 part_idx) {
    BhDlAddrConv conv = { 0 };

    conv.addr = (uintptr_t)fn_addr;
    conv.part_render_fn(part_idx);
}

/* Writes a 16-bit halfword into a scalar u32-declared global slot without pointer casts. */
static void BhDl_WriteS16Global(u32 *slot_ptr, s16 value) {
    void *raw = slot_ptr;
    s16 *typed = raw;

    *typed = value;
}

/* Reads a 16-bit halfword from a scalar u32-declared global slot without pointer casts. */
static s16 BhDl_ReadS16Global(u32 *slot_ptr) {
    void *raw = slot_ptr;
    const s16 *typed = raw;

    return *typed;
}

/* Writes an 8-bit byte into a scalar u32-declared global slot without pointer casts. */
static void BhDl_WriteU8Global(u32 *slot_ptr, u8 value) {
    void *raw = slot_ptr;
    u8 *typed = raw;

    *typed = value;
}

/* Returns true if a sub-part display list address matches an excluded wheel or shadow mesh segment. */
static s32 BhDl_IsExcludedShadowPartDl(u32 dl_addr) {
    return (dl_addr == BhDl_PtrToAddr(gRspSegment_0092)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0094)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0093)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0095)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0080)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0081)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0082)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0083)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0084)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0085)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0138)) ||
           (dl_addr == BhDl_PtrToAddr(gRspSegment_0118));
}

/* Strips a display list down to VTX/TRI1/TRI2/ENDDL geometry commands into the primary, secondary, or active bone buffer. */
static void *BhDl_StripModelToBones(void *dl_ptr, s32 mode) {
    const BhDlGfxCmd *src = BhDl_ResolveSegmentPtr(BhDl_PtrToAddr(dl_ptr));
    BhDlGfxCmd *dst;
    BhDlGfxCmd *start_ptr;
    s32 bone_count;
    u8 opcode;

    switch ((BhDlStripMode)mode) {
    case BH_DL_STRIP_MODE_PRIMARY: {
        void *buf_raw = &gArenaWork_0870;

        dst = buf_raw;
        gArenaWork_0448 = BhDl_PtrToAddr(buf_raw);
        bone_count = 0;
        break;
    }
    case BH_DL_STRIP_MODE_SECONDARY: {
        void *buf_raw = &gArenaWork_0871;

        dst = buf_raw;
        gArenaWork_0448 = BhDl_PtrToAddr(buf_raw);
        bone_count = 0;
        break;
    }
    case BH_DL_STRIP_MODE_APPEND:
    default:
        dst = BhDl_AddrToPtr(gArenaWork_0447);
        bone_count = gArenaWork_0449;
        break;
    }

    start_ptr = dst;
    do {
        BhDlGfxCmd cmd = *src++;

        opcode = (u8)(cmd.word0 >> BH_DL_GFX_OPCODE_SHIFT);
        if ((opcode == BH_DL_GFX_OP_TRI1) ||
            (opcode == BH_DL_GFX_OP_TRI2) ||
            (opcode == BH_DL_GFX_OP_ENDDL) ||
            (opcode == BH_DL_GFX_OP_VTX)) {
            *dst++ = cmd;
            bone_count += 1;
        }
    } while (opcode != BH_DL_GFX_OP_ENDDL);

    gArenaWork_0447 = BhDl_PtrToAddr(dst);
    gArenaWork_0449 = bone_count;
    if (bone_count >= BH_DL_STRIP_BONE_CAP) {
        osSyncPrintf("ERROR: StripModelToBones array overflow, size %d, max %d\n", bone_count, BH_DL_STRIP_BONE_CAP);
    }

    return start_ptr;
}

/* Sets camera projection, look-at matrix, horizon trig, and visible tile culling bounds for the target actor/camera state. */
static void BhDl_ApplyCameraAndBounds(void *target_raw) {
    const BhDlPlayerState *target = target_raw;
    BhDlAddrConv sdk_bridge;
    s32 run_camera_setup = 1;
    f32 cam_y_for_water;
    s32 tile_x;
    s32 tile_z;

    gArenaWork_0153 = BH_DL_CAM_FOV_DEFAULT;

    switch ((BhDlCameraStatus)gArenaWork_0444) {
    case BH_DL_CAM_STATUS_INIT:
        DestructiblesAnd_098();
        DestructiblesAnd_099();
        break;
    case BH_DL_CAM_STATUS_FREE:
    case BH_DL_CAM_STATUS_ORBIT:
        DestructiblesAnd_099();
        break;
    case BH_DL_CAM_STATUS_ACTIVE:
        break;
    default:
        osSyncPrintf("-------- INVALID CAMERA STATUS: %d -------- See Grant\n", (s32)gArenaWork_0444);
        run_camera_setup = 0;
        break;
    }

    if (run_camera_setup != 0) {
        f32 dx = (f32)gArenaWork_0439 - (f32)gArenaWork_0436;
        f32 dy = (f32)gArenaWork_0440 - (f32)gArenaWork_0437;
        f32 dz = (f32)gArenaWork_0441 - (f32)gArenaWork_0438;

        /* bh_sdk.h swaps guPerspective/guRotate relative to the binary's guLookAt/guPerspective routines. */
        sdk_bridge.sdk_persp_fn = guPerspective;
        sdk_bridge.lookat_fn(
            BhDl_AddrToPtr((u32)gBhState_0263 + BH_DL_MTX_LOOKAT_OFFSET),
            (f32)gArenaWork_0436,
            (f32)gArenaWork_0437,
            (f32)gArenaWork_0438,
            (f32)gArenaWork_0439,
            (f32)gArenaWork_0440,
            (f32)gArenaWork_0441,
            0.0f,
            1.0f,
            0.0f
        );
        gArenaWork_0354 = gArenaWork_0439;
        gArenaWork_0355 = gArenaWork_0440;
        gArenaWork_0356 = gArenaWork_0441;
        PlayerControl_065((f32)gArenaWork_0436, (f32)gArenaWork_0437, (f32)gArenaWork_0438);
        gBhState_0149 = (s16)(-Core_Routine_035(sqrtf((dx * dx) + (dz * dz)), -dy));
        gBhState_0150 = Core_Routine_035((f32)(gArenaWork_0441 - gArenaWork_0438), (f32)(gArenaWork_0439 - gArenaWork_0436));
        gBhConstFlt_0065 = (f32)gArenaWork_0440;
    }

    WaveAnd_047(0.0f);
    gArenaWork_0153 = (s16)(s32)((f32)gArenaWork_0153 + gBhConstFlt_0163);
    cam_y_for_water = (gArenaWork_0444 == BH_DL_CAM_STATUS_ACTIVE) ? (f32)gArenaWork_0437 : gBhConstFlt_0063;
    gArenaWork_0140 = ((cam_y_for_water * BH_DL_WORLD_POS_SCALE) < (f32)gArenaWork_0009) ? 1 : 0;

    sdk_bridge.sdk_rotate_fn = guRotate;
    sdk_bridge.persp_fn(
        BhDl_AddrToPtr((u32)gBhState_0263 + BH_DL_MTX_PERSP_OFFSET),
        &gArenaWork_0143,
        (f32)gArenaWork_0153,
        BH_DL_PERSP_ASPECT,
        (f32)gArenaWork_0432,
        (f32)gArenaWork_0433,
        1.0f
    );

    BhDl_EmitGfxCmd(BH_DL_GFX_PERSPNORM, (u32)gArenaWork_0143);
    BhDl_EmitGfxCmd(BH_DL_GFX_MTX_PROJ_LOAD, ((u32)gBhState_0263 + BH_DL_MTX_PERSP_OFFSET) & BH_DL_K0_PHYS_MASK);
    BhDl_EmitGfxCmd(BH_DL_GFX_MTX_PROJ_MUL, ((u32)gBhState_0263 + BH_DL_MTX_LOOKAT_OFFSET) & BH_DL_K0_PHYS_MASK);

    gBhConstFlt_0045 = (f32)((f64)(f32)sins((u16)((gBhState_0416 + BH_DL_QUARTER_TURN) & (s32)BH_DL_HALFWORD_MASK)) / BH_DL_TRIG_SCALE_D);
    gBhConstFlt_0046 = (f32)((f64)(f32)coss((u16)((gBhState_0416 + BH_DL_QUARTER_TURN) & (s32)BH_DL_HALFWORD_MASK)) / BH_DL_TRIG_SCALE_D);

    tile_x = (s32)(target->slot_3C - BH_DL_CULL_TILE_BIAS) >> BH_DL_TILE_SHIFT;
    gArenaWork_0137 = tile_x;
    gArenaWork_0136 = tile_x + BH_DL_CULL_TILE_SPAN;

    tile_z = (s32)(target->slot_3E - BH_DL_CULL_TILE_BIAS) >> BH_DL_TILE_SHIFT;
    gArenaWork_0139 = tile_z;
    gArenaWork_0138 = tile_z + BH_DL_CULL_TILE_SPAN;

    gArenaWork_0133 = tile_x << BH_DL_TILE_SHIFT;
    gArenaWork_0135 = tile_z << BH_DL_TILE_SHIFT;
    gArenaWork_0132 = gArenaWork_0136 << BH_DL_TILE_SHIFT;
    gArenaWork_0134 = gArenaWork_0138 << BH_DL_TILE_SHIFT;
}

void DestructiblesAnd_097(s16 *player_ptr, s32 preset_idx) {
    void *raw20 = &gGameData_0020;
    const s16 *table20 = raw20;
    void *raw21 = &gGameData_0021;
    const s16 *table21 = raw21;
    void *raw22 = &gGameData_0022;
    const s16 *table22 = raw22;
    s32 scaled_fov;
    s16 fov_step;

    (void)player_ptr;
    gGameData_0266 = (u32)preset_idx;
    gArenaWork_0144 = (s16)preset_idx;
    BhDl_WriteS16Global(&gGameData_0023, table20[preset_idx]);

    scaled_fov = (s32)(table21[preset_idx] << 16) / BH_DL_DEG_FULL_CIRCLE;
    fov_step = (s16)scaled_fov;
    if (BhDl_ReadS16Global(&gGameData_0013) < scaled_fov) {
        BhDl_WriteS16Global(&gGameData_0013, fov_step);
    }

    gArenaWork_0130 = table22[preset_idx];
    gArenaWork_0131 = fov_step;
    if (gArenaWork_0569 != 0) {
        gArenaWork_0131 = BH_DL_FOV_WIDE_OVERRIDE;
    }
}

void DestructiblesAnd_098(void) {
    void *player_raw = BhDl_AddrToPtr(gBhState_0019);
    const BhDlPlayerView *player = player_raw;

    gArenaWork_0436 = (s16)(player->pos_x >> 2);
    gArenaWork_0437 = (s16)((player->pos_y >> 2) + BH_DL_CAM_INIT_Y_OFFSET);
    gArenaWork_0438 = (s16)((player->pos_z >> 2) + BH_DL_CAM_INIT_Z_OFFSET);
    gArenaWork_0442 = gBhState_0001;
    gArenaWork_0443 = gBhState_0002;
}

void DestructiblesAnd_099(void) {
    void *pad_raw = &gBhState_0025;
    const BhDlControllerPad *pads = pad_raw;
    const BhDlControllerPad *debug_pad = &pads[BH_DL_PAD_DEBUG_INDEX];
    u16 buttons = debug_pad->button;

    if ((buttons & BH_DL_PAD_BTN_LOCKOUT) != 0U) {
        return;
    }

    if (gArenaWork_0444 == BH_DL_CAM_STATUS_ORBIT) {
        /* Original mode-4 debug orbit reads 3 uninitialized stack target halfwords; zero-init cleanly. */
        s16 orbit_target_x = 0;
        s16 orbit_target_y = 0;
        s16 orbit_target_z = 0;
        s16 cos_pitch;
        s32 orbit_dist;

        gArenaWork_0443 = (s16)(gArenaWork_0443 - (debug_pad->stick_x * 0x10));
        gArenaWork_0442 = (s16)(gArenaWork_0442 + (debug_pad->stick_y * 8));
        if ((buttons & BH_DL_PAD_BTN_DIST_DEC) != 0U) {
            gGameData_0239 = (u32)((s32)gGameData_0239 + BH_DL_CAM_DIST_STEP);
        }
        if ((buttons & BH_DL_PAD_BTN_DIST_INC) != 0U) {
            gGameData_0239 = (u32)((s32)gGameData_0239 - BH_DL_CAM_DIST_STEP);
        }

        gArenaWork_0439 = orbit_target_x;
        gArenaWork_0440 = orbit_target_y;
        gArenaWork_0441 = orbit_target_z;
        orbit_dist = (s32)gGameData_0239;

        cos_pitch = coss((u16)gArenaWork_0442);
        gArenaWork_0436 = (s16)(s32)((((f64)(f32)coss((u16)gArenaWork_0443) / BH_DL_TRIG_SCALE_D) *
            (((f64)(f32)cos_pitch / BH_DL_TRIG_SCALE_D) * (f64)orbit_dist)) + (f64)gArenaWork_0439);
        gArenaWork_0437 = (s16)(s32)((((f64)(f32)sins((u16)gArenaWork_0442) / BH_DL_TRIG_SCALE_D) *
            (f64)orbit_dist) + (f64)gArenaWork_0440);
        cos_pitch = coss((u16)gArenaWork_0442);
        gArenaWork_0438 = (s16)(s32)((((f64)(f32)sins((u16)gArenaWork_0443) / BH_DL_TRIG_SCALE_D) *
            (((f64)(f32)cos_pitch / BH_DL_TRIG_SCALE_D) * (f64)orbit_dist)) + (f64)gArenaWork_0441);
        return;
    }

    if ((buttons & BH_DL_PAD_BTN_ROTATE) != 0U) {
        gArenaWork_0443 = (s16)(gArenaWork_0443 + (debug_pad->stick_x * 0x10));
        gArenaWork_0442 = (s16)(gArenaWork_0442 + (debug_pad->stick_y * 8));
    } else {
        s16 sin_yaw = sins((u16)gArenaWork_0443);
        s16 cos_yaw;

        gArenaWork_0436 = (s16)(s32)((f64)gArenaWork_0436 +
            (((f64)(-(debug_pad->stick_y >> 2)) * ((f64)(f32)coss((u16)gArenaWork_0443) / BH_DL_TRIG_SCALE_D)) +
             ((f64)(debug_pad->stick_x >> 2) * ((f64)(f32)sin_yaw / BH_DL_TRIG_SCALE_D))));
        cos_yaw = coss((u16)gArenaWork_0443);
        gArenaWork_0438 = (s16)(s32)((f64)gArenaWork_0438 +
            (((f64)(-(debug_pad->stick_y >> 2)) * ((f64)(f32)sins((u16)gArenaWork_0443) / BH_DL_TRIG_SCALE_D)) -
             ((f64)(debug_pad->stick_x >> 2) * ((f64)(f32)cos_yaw / BH_DL_TRIG_SCALE_D))));
    }

    if ((buttons & BH_DL_PAD_BTN_DIST_INC) != 0U) {
        gArenaWork_0437 = (s16)(gArenaWork_0437 + 1);
    }
    if ((buttons & BH_DL_PAD_BTN_DIST_DEC) != 0U) {
        gArenaWork_0437 = (s16)(gArenaWork_0437 - 1);
    }

    {
        s16 cos_pitch = coss((u16)gArenaWork_0442);

        gArenaWork_0439 = (s16)(s32)((f64)gArenaWork_0436 -
            (((f64)(f32)coss((u16)gArenaWork_0443) / BH_DL_TRIG_SCALE_D) *
             (((f64)(f32)cos_pitch / BH_DL_TRIG_SCALE_D) * BH_DL_ORBIT_DIST_D)));
        gArenaWork_0440 = (s16)(s32)((f64)gArenaWork_0437 -
            (((f64)(f32)sins((u16)gArenaWork_0442) / BH_DL_TRIG_SCALE_D) * BH_DL_ORBIT_DIST_D));
        cos_pitch = coss((u16)gArenaWork_0442);
        gArenaWork_0441 = (s16)(s32)((f64)gArenaWork_0438 -
            (((f64)(f32)sins((u16)gArenaWork_0443) / BH_DL_TRIG_SCALE_D) *
             (((f64)(f32)cos_pitch / BH_DL_TRIG_SCALE_D) * BH_DL_ORBIT_DIST_D)));
    }

    if ((debug_pad->button & BH_DL_PAD_BTN_LOG) != 0U) {
        osSyncPrintf(
            "%d,%d,%d,  %d,%d\n",
            (s32)gArenaWork_0436,
            (s32)gArenaWork_0437,
            (s32)gArenaWork_0438,
            (s32)gArenaWork_0442,
            (s32)gArenaWork_0443
        );
    }
}

void DestructiblesAnd_100(void) {
    void *raw21 = &gGameData_0021;
    s16 *table21 = raw21;
    void *raw22 = &gGameData_0022;
    s16 *table22 = raw22;
    void *raw20 = &gGameData_0020;
    s16 *table20 = raw20;
    void *player_raw = BhDl_AddrToPtr(gBhState_0019);
    BhDlPlayerView *player = player_raw;

    WaveAnd_020((s32)BhDl_PtrToAddr(&gArenaWork_0756));

    table21[0] = 0;
    table21[1] = 0x000A;
    table21[2] = 0x0032;
    table21[3] = 0x001E;
    table21[4] = 0;
    table21[5] = 0x000A;

    table22[0] = 0x0578;
    table22[1] = 0x0514;
    table22[2] = 0x041A;
    table22[3] = 0x041A;
    table22[4] = 0;
    table22[5] = 0x041A;

    table20[0] = 0;
    table20[1] = 0x012C;
    table20[2] = 0x012C;
    table20[3] = 0x05DC;
    table20[4] = 0;
    table20[5] = 0x03E8;

    gArenaWork_0146 = 0;
    gArenaWork_0156 = 0;
    if (player->vehicle_id == 0U) {
        player->vehicle_yaw = player->yaw;
    }

    gArenaWork_0432 = BH_DL_CAM_NEAR_DEFAULT;
    gArenaWork_0433 = BH_DL_CAM_FAR_DEFAULT;
    BhDl_WriteU8Global(&gGameData_0019, 0U);
    BhDl_WriteS16Global(&gGameData_0014, BH_DL_PRESET_VAL_500);
    BhDl_WriteS16Global(&gGameData_0016, BH_DL_PRESET_VAL_64);
    BhDl_WriteS16Global(&gGameData_0015, BH_DL_PRESET_VAL_500);
    BhDl_WriteS16Global(&gGameData_0017, BH_DL_PRESET_VAL_64);
    BhDl_WriteU8Global(&gGameData_0018, 0U);
}

/* Matches void(void) signature in bh_prototypes.h; internal caller DestructiblesAnd_102 passes explicit target pointer. */
void DestructiblesAnd_101(void) {
    void *override_raw = &gArenaWork_0485;
    void *target_raw = (gArenaWork_0495 > 0) ? override_raw : BhDl_AddrToPtr(gBhState_0214);

    BhDl_ApplyCameraAndBounds(target_raw);
}

void DestructiblesAnd_102(void) {
    TerrainCollision_119((u16)(s16)(-gBhState_0149));
    if (gArenaWork_0495 > 0) {
        BhDl_ApplyCameraAndBounds(&gArenaWork_0485);
        GameLoop_013();
        return;
    }

    if ((gArenaWork_0444 == BH_DL_CAM_STATUS_GAMEPLAY) && (gArenaWork_0027 != 0)) {
        WaveAnd_020((s32)BhDl_PtrToAddr(&gArenaWork_0756));
    }
    WaveAnd_021();
    if (gArenaWork_0444 != BH_DL_CAM_STATUS_GAMEPLAY) {
        BhDl_ApplyCameraAndBounds(BhDl_AddrToPtr(gBhState_0214));
    }
    GameLoop_013();
}

void DestructiblesAnd_103(void) {
    WaveAnd_022(&gArenaWork_0756);
}

void *DestructiblesAnd_104(void *dl_ptr) {
    return BhDl_StripModelToBones(dl_ptr, BH_DL_STRIP_MODE_APPEND);
}

void DestructiblesAnd_105(void) {
    void *player_raw = BhDl_AddrToPtr(gBhState_0019);
    BhDlPlayerView *player = player_raw;
    void *veh_types_raw = &gArenaWork_0017;
    const BhDlVehicleType *veh_types = veh_types_raw;
    void *shadow_buf_raw = &gArenaWork_0869;
    u8 *shadow_bufs = shadow_buf_raw;
    void *name_tbl_raw = &gBhConst_0137;
    const BhDlVehicleNameEntry *name_tbl = name_tbl_raw;
    u8 saved_vehicle_id = player->vehicle_id;
    s32 override_idx = gBhState_0212 - BH_DL_SHADOW_OVERRIDE_BASE;
    s32 mtx_push_depth = 0;
    s32 use_override = 0;
    u8 active_vehicle_id;

    if ((override_idx < BH_DL_SHADOW_VEHICLE_MAX) && (override_idx > 0)) {
        const BhDlVehicleType *ovr = &veh_types[override_idx];

        if ((ovr->dl_addr != 0U) && (override_idx != BH_DL_SHADOW_SKIP_VEHICLE)) {
            gArenaWork_0446 = BhDl_PtrToAddr(&shadow_bufs[override_idx << BH_DL_SHADOW_TEX_STRIDE_SHIFT]);
            player->pitch_08 = 0;
            player->roll_0A = 0;
            player->vehicle_yaw = 0;
            player->vehicle_id = (u8)override_idx;
            osSyncPrintf(
                "Generating shadow for (%d), %s",
                ovr->name_idx_18,
                BhDl_AddrToPtr(name_tbl[ovr->name_idx_18].name_addr)
            );
            active_vehicle_id = player->vehicle_id;
            use_override = 1;
        }
    }

    if (use_override == 0) {
        gArenaWork_0446 = BhDl_PtrToAddr(&gArenaWork_0869);
        active_vehicle_id = player->vehicle_id;
        if ((active_vehicle_id == 0U) || (active_vehicle_id == (u8)BH_DL_SHADOW_SKIP_VEHICLE)) {
            return;
        }
    }

    {
        const BhDlVehicleType *veh_spec = &veh_types[active_vehicle_id];
        void *pos_raw = &gBhState_0020;
        Vec3s *pos = pos_raw;
        void *rot_raw = &gBhState_0021;
        Vec3s *rot = rot_raw;
        void *scale_raw = &gBhState_0022;
        Vec3s *scale = scale_raw;
        void *parts_raw = &gGameData_0269;
        const BhDlModelPart *parts = parts_raw;
        BhDlAddrConv sdk_bridge;
        u16 persp_norm;
        u8 part_count;
        u8 part_idx;

        BhDl_EmitGfxCmd(BH_DL_GFX_SEGMENT_0, BhDl_PtrToAddr(gRomAsset_0022));
        BhDl_EmitGfxCmd(BH_DL_GFX_CLR_GEOM, BH_DL_GFX_GEOM_ALL);
        BhDl_EmitGfxCmd(BH_DL_GFX_SET_GEOM, BH_DL_GFX_GEOM_ZBUF_CULL);
        BhDl_EmitGfxCmd(BH_DL_GFX_DL, BhDl_PtrToAddr(&gBhConst_0018) & BH_DL_K0_PHYS_MASK);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETSCISSOR, BH_DL_GFX_SCISSOR_32X32);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K0, 1U);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K1, 1U);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K2, BH_DL_HALFWORD_MASK);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K3, BH_DL_HALFWORD_MASK);
        BhDl_EmitGfxCmd(BH_DL_GFX_DL, BhDl_PtrToAddr(&gBhConst_0180) & BH_DL_K0_PHYS_MASK);
        BhDl_EmitGfxCmd(BH_DL_GFX_RDPPIPESYNC, 0U);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETOTHERMODE_H_14, BH_DL_GFX_OMH_FILL_MODE);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCIMG_32B_8B, gArenaWork_0446 & BH_DL_K0_PHYS_MASK);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETFILLCOLOR, 0U);
        BhDl_EmitGfxCmd(BH_DL_GFX_RDPPIPESYNC, 0U);
        BhDl_EmitGfxCmd(BH_DL_GFX_FILLRECT_32X32, 0U);
        BhDl_EmitGfxCmd(BH_DL_GFX_RDPPIPESYNC, 0U);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETOTHERMODE_H_14, 0U);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETOTHERMODE_L, BH_DL_GFX_OML_SHADOW_OPA);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCOMBINE_SOLID_HI, BH_DL_GFX_SETCOMBINE_SOLID_LO);
        BhDl_EmitGfxCmd(BH_DL_GFX_CLR_GEOM, BH_DL_GFX_GEOM_SHADOW_PASS);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETPRIMCOLOR, BH_DL_GFX_PRIM_SHADOW_GRAY);
        BhDl_EmitGfxCmd(BH_DL_GFX_TEXTURE, BH_DL_GFX_TEX_HALF_SCALE);

        pos->x = 0;
        pos->y = 0;
        pos->z = BH_DL_SHADOW_CAM_Z;
        rot->x = (s16)(-player->pitch_08);
        rot->y = 0;
        rot->z = (s16)(player->roll_0A + BH_DL_QUARTER_TURN);
        scale->x = (s16)(s32)(BH_DL_SHADOW_SCALE_NUM /
            (f64)((f32)(veh_spec->shadow_extent_x * 2) + (f32)veh_spec->shadow_bias_65));
        scale->z = (s16)(s32)(BH_DL_SHADOW_SCALE_NUM /
            (f64)((f32)(veh_spec->shadow_extent_z * 2) + (f32)veh_spec->shadow_bias_65));
        scale->y = (s16)(-((s32)(scale->z + scale->x) >> 1));

        Render_Routine_003(&pos->x, &rot->x, &scale->x, BhDl_AddrToPtr((u32)gBhState_0024));
        BhDl_EmitGfxCmd(BH_DL_GFX_MTX_6_LOAD, (u32)gBhState_0024 & BH_DL_K0_PHYS_MASK);
        gBhState_0024 += (s32)BH_DL_SHADOW_MTX_BYTES;

        /* bh_sdk.h declares guRotate at the binary's guPerspective entry point. */
        sdk_bridge.sdk_rotate_fn = guRotate;
        sdk_bridge.persp_fn(
            BhDl_AddrToPtr((u32)gBhState_0024),
            &persp_norm,
            BH_DL_SHADOW_FOV,
            BH_DL_SHADOW_ASPECT,
            BH_DL_SHADOW_NEAR,
            BH_DL_SHADOW_FAR,
            1.0f
        );
        BhDl_EmitGfxCmd(BH_DL_GFX_PERSPNORM, (u32)persp_norm);
        BhDl_EmitGfxCmd(BH_DL_GFX_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_DL_K0_PHYS_MASK);
        gBhState_0024 += (s32)BH_DL_SHADOW_MTX_BYTES;

        if ((override_idx < BH_DL_SHADOW_LOG_MAX) && (override_idx > 0) && (veh_types[override_idx].dl_addr != 0U)) {
            osSyncPrintf(".");
        }

        if (player->vehicle_id != 0U) {
            void *stripped = BhDl_StripModelToBones(BhDl_AddrToPtr(veh_spec->dl_addr), BH_DL_STRIP_MODE_PRIMARY);

            BhDl_EmitGfxCmd(BH_DL_GFX_DL, BhDl_PtrToAddr(stripped));
        } else {
            void *player_s16_raw = player_raw;

            BhDl_EmitGfxCmd(BH_DL_GFX_SET_GEOM, BH_DL_GFX_GEOM_LIGHTING);
            AlienHarvesters_029(player_s16_raw);
            BhDl_EmitGfxCmd(BH_DL_GFX_CLR_GEOM, BH_DL_GFX_GEOM_LIGHTING);
        }

        if ((override_idx < BH_DL_SHADOW_LOG_MAX) && (override_idx > 0) && (veh_types[override_idx].dl_addr != 0U)) {
            osSyncPrintf(".");
        }

        part_count = veh_spec->part_count;
        part_idx = veh_spec->first_part_idx;
        if (part_count != 0U) {
            const BhDlModelPart *part = &parts[part_idx];
            u32 remaining = (u32)part_count;

            do {
                u32 part_dl_addr = part->dl_addr;
                s16 part_flags;

                BhDl_InvokePartCallback(part->render_fn_addr, part_idx);
                if ((part->flags & BH_DL_PART_FLAG_PUSH_MTX) != 0) {
                    BhDl_EmitGfxCmd(BH_DL_GFX_MTX_MV_PUSH, (u32)gBhState_0024 & BH_DL_K0_PHYS_MASK);
                    mtx_push_depth += 1;
                } else {
                    BhDl_EmitGfxCmd(BH_DL_GFX_MTX_MV_NOPUSH, (u32)gBhState_0024 & BH_DL_K0_PHYS_MASK);
                }
                gBhState_0024 += (s32)BH_DL_SHADOW_MTX_BYTES;

                if ((part_idx != veh_spec->skip_part_a) && (part_idx != veh_spec->skip_part_b)) {
                    if ((part->flags & BH_DL_PART_FLAG_MIRROR_X) != 0) {
                        BhDl_EmitGfxCmd(BH_DL_GFX_CLR_GEOM, BH_DL_GFX_GEOM_SHADE_CULL);
                        scale->x = BH_DL_MIRROR_SCALE_NEG;
                        scale->y = BH_DL_MIRROR_SCALE_POS;
                        scale->z = BH_DL_MIRROR_SCALE_POS;
                        Render_Routine_003(NULL, NULL, &scale->x, BhDl_AddrToPtr((u32)gBhState_0024));
                        BhDl_EmitGfxCmd(BH_DL_GFX_MTX_MV_NOPUSH, (u32)gBhState_0024 & BH_DL_K0_PHYS_MASK);
                        gBhState_0024 += (s32)BH_DL_SHADOW_MTX_BYTES;
                    } else {
                        BhDl_EmitGfxCmd(BH_DL_GFX_CLR_GEOM, BH_DL_GFX_GEOM_CULL_BACK);
                        BhDl_EmitGfxCmd(BH_DL_GFX_SET_GEOM, BH_DL_GFX_GEOM_LIGHT_Z);
                    }

                    if (BhDl_IsExcludedShadowPartDl(part_dl_addr) == 0) {
                        void *stripped_part = BhDl_StripModelToBones(
                            BhDl_AddrToPtr(part_dl_addr),
                            BH_DL_STRIP_MODE_APPEND
                        );

                        BhDl_EmitGfxCmd(BH_DL_GFX_DL, BhDl_PtrToAddr(stripped_part));
                    }
                }

                part_flags = part->flags;
                part_idx += 1U;
                part += 1;
                if (((part_flags & BH_DL_PART_FLAG_POP_MTX) != 0) && (mtx_push_depth > 0)) {
                    mtx_push_depth -= 1;
                    BhDl_EmitGfxCmd(BH_DL_GFX_POPMTX, 0U);
                }
                remaining -= 1U;
            } while (remaining != 0U);
        }

        while (mtx_push_depth > 0) {
            mtx_push_depth -= 1;
            BhDl_EmitGfxCmd(BH_DL_GFX_POPMTX, 0U);
        }

        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K0, 4U);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K1, 4U);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K2, 0xFFFCU);
        BhDl_EmitGfxCmd(BH_DL_GFX_SETCONVERT_K3, 0xFFFCU);
        BhDl_EmitGfxCmd(BH_DL_GFX_SET_GEOM, BH_DL_GFX_GEOM_FOG);

        player->vehicle_id = saved_vehicle_id;
        if ((override_idx < BH_DL_SHADOW_LOG_MAX) && (override_idx > 0) && (veh_types[override_idx].dl_addr != 0U)) {
            osSyncPrintf(".OK\n");
        }
    }
}

void DestructiblesAnd_106(void) {
    BhDl_EmitGfxCmd(BH_DL_GFX_RDPPIPESYNC, 0U);
    BhDl_EmitGfxCmd(BH_DL_GFX_SETOTHERMODE_L, BH_DL_GFX_OML_SHADOW_DECAL);
    BhDl_EmitGfxCmd(BH_DL_GFX_SETBLENDCOLOR, BH_DL_GFX_BLEND_ALPHA_150);
    BhDl_EmitGfxCmd(BH_DL_GFX_CLR_GEOM, BH_DL_GFX_GEOM_ZBUF_SHADE);
    BhDl_EmitGfxCmd(BH_DL_GFX_SET_GEOM, BH_DL_GFX_GEOM_LIGHT_Z);
    BhDl_EmitGfxCmd(BH_DL_GFX_SETOTHERMODE_H_0C, BH_DL_GFX_GEOM_LIGHT_Z);
    BhDl_EmitGfxCmd(BH_DL_GFX_SETPRIMCOLOR, BH_DL_GFX_PRIM_ALPHA_64);
    BhDl_EmitGfxCmd(BH_DL_GFX_TEXTURE_ON, BH_DL_GFX_TEX_HALF_SCALE);
    gArenaWork_0445 = 0;
}

s32 DestructiblesAnd_107(s16 target_x, s32 target_y, s16 target_z) {
    void *player_raw = BhDl_AddrToPtr(gBhState_0214);
    const BhDlPlayerState *player = player_raw;
    s32 cur_x = (s32)player->pos_x << BH_DL_TILE_SHIFT;
    s32 cur_y = (s32)player->pos_y << BH_DL_TILE_SHIFT;
    s32 cur_z = (s32)player->pos_z << BH_DL_TILE_SHIFT;
    s32 dx = ((s32)target_x << BH_DL_TILE_SHIFT) - cur_x;
    s32 dz = ((s32)target_z << BH_DL_TILE_SHIFT) - cur_z;
    s32 abs_dx = (dx < 0) ? -dx : dx;
    s32 abs_dz = (dz < 0) ? -dz : dz;
    s32 steps_fp;
    s32 step_x = 0;
    s32 step_y = 0;
    s32 step_z = 0;
    s32 step_count;

    if (abs_dz < abs_dx) {
        steps_fp = abs_dx >> BH_DL_TILE_SHIFT;
        if (steps_fp != 0) {
            s32 dir_x = (dx < 0) ? -BH_DL_LOS_STEP_ONE : BH_DL_LOS_STEP_ONE;

            step_x = dir_x << BH_DL_TILE_SHIFT;
            step_z = (dz << BH_DL_TILE_SHIFT) / steps_fp;
            step_y = (((target_y << BH_DL_TILE_SHIFT) - cur_y) << BH_DL_TILE_SHIFT) / steps_fp;
        }
    } else {
        steps_fp = abs_dz >> BH_DL_TILE_SHIFT;
        if (steps_fp != 0) {
            s32 dir_z = (dz < 0) ? -BH_DL_LOS_STEP_ONE : BH_DL_LOS_STEP_ONE;

            step_x = (dx << BH_DL_TILE_SHIFT) / steps_fp;
            step_y = (((target_y << BH_DL_TILE_SHIFT) - cur_y) << BH_DL_TILE_SHIFT) / steps_fp;
            step_z = dir_z << BH_DL_TILE_SHIFT;
        }
    }

    step_count = steps_fp >> BH_DL_TILE_SHIFT;
    while (step_count > 0) {
        cur_z += step_z;
        cur_x += step_x;
        cur_y += step_y;
        if (cur_y < PlayerControl_012((s16)(cur_x >> BH_DL_TILE_SHIFT), (s16)(cur_z >> BH_DL_TILE_SHIFT))) {
            return 1;
        }
        step_count -= 1;
    }

    return 0;
}

s16 DestructiblesAnd_108(s16 unused_s16, f32 unused_f32) {
    (void)unused_s16;
    (void)unused_f32;
    return (s16)((gArenaWork_0144 * 4) + BH_DL_FOV_BASE_OFFSET);
}
