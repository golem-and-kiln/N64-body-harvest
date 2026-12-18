/* Camera yaw occlusion snapping, signpost rendering/interaction, and 3D positional audio dispatch. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_update.h"

STATIC_ASSERT(sizeof(BhWaveUpdateGfxCmd) == 0x08, "BhWaveUpdateGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhWaveUpdateCamState) == 0x70, "BhWaveUpdateCamState must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWaveSignPostEntry) == 0x03, "BhWaveSignPostEntry must be 0x03 bytes");
STATIC_ASSERT(sizeof(BhWaveUpdateHitboxIdSlot) == 0x30, "BhWaveUpdateHitboxIdSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWaveAmbientSfxTable) == 0x10, "BhWaveAmbientSfxTable must be 0x10 bytes");

/* Converts a 32-bit guest address to a host pointer without a plain pointer cast. */
static void *BhWaveUpdate_AddrToPtr(u32 addr) {
    BhWaveUpdateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer to a 32-bit guest address without a plain pointer cast. */
static u32 BhWaveUpdate_PtrToAddr(const void *ptr) {
    BhWaveUpdateAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list buffer. */
static void BhWaveUpdate_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhWaveUpdate_AddrToPtr(gBhState_0023);
    BhWaveUpdateGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWaveUpdateGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Invokes WaveAnd_029 with its full 7-argument runtime ABI via the union adapter. */
static void BhWaveUpdate_OrbitProbe(
    Vec3f *out_pos,
    Vec3f *origin,
    Vec3f *scratch,
    s16 yaw,
    s16 pitch,
    s16 roll,
    s16 dist
) {
    BhWaveUpdateFnBridge bridge;

    bridge.orbit_6arg_fn = WaveAnd_029;
    bridge.orbit_cam_fn(&out_pos->x, &origin->x, &scratch->x, yaw, (u16)pitch, roll, dist);
}

/* Tests whether the camera orbit probe point has a clear line of sight to cam->look_at. */
static s32 BhWaveUpdate_IsOrbitOccluded(BhWaveUpdateCamState *cam, s16 orbit_angle) {
    Vec3f probe_pos;
    Vec3f scratch_pos;
    s32 look_x = (s32)cam->look_at.x;
    s32 look_y = (s32)cam->look_at.y;
    s32 look_z = (s32)cam->look_at.z;

    BhWaveUpdate_OrbitProbe(
        &probe_pos,
        &cam->look_at,
        &scratch_pos,
        orbit_angle,
        cam->pitch,
        cam->roll,
        cam->dist
    );

    return WeaponsAnd_062(
        (s16)(s32)probe_pos.x,
        (s16)(s32)probe_pos.y,
        (s16)(s32)probe_pos.z,
        &look_x,
        &look_y,
        &look_z,
        BH_WAVE_LOS_TRACE_ARG6,
        BH_WAVE_LOS_TRACE_ARG7
    ) == BH_WAVE_LOS_RESULT_BLOCKED;
}

s16 WaveAnd_049(void *cam_ptr) {
    void *cam_raw = cam_ptr;
    BhWaveUpdateCamState *cam = cam_raw;
    void *player_raw = BhWaveUpdate_AddrToPtr(gBhState_0019);
    const BhWaveUpdatePlayerView *player = player_raw;

    if ((gArenaWork_0780 != 0) && (gArenaWork_0781 == 0)) {
        gArenaWork_0782 = (s16)((u16)player->yaw + BH_WAVE_YAW_HALF_TURN);
    }
    if (gArenaWork_0780 != 0) {
        cam->follow_yaw = gArenaWork_0782;
        return gArenaWork_0782;
    }
    return player->yaw;
}

void WaveAnd_050(f32 *cam_ptr) {
    void *cam_raw = cam_ptr;
    BhWaveUpdateCamState *cam = cam_raw;
    s16 cam_angle = (s16)(BH_WAVE_YAW_QUARTER_TURN - cam->follow_yaw);
    s16 target_angle = (s16)(BH_WAVE_YAW_QUARTER_TURN - gArenaWork_0767);
    s16 snap_angle;
    s32 should_snap;

    if (cam_angle == target_angle) {
        return;
    }

    if (!BhWaveUpdate_IsOrbitOccluded(cam, target_angle)) {
        return;
    }

    {
        s16 base_quadrant = (s16)((cam_angle / BH_WAVE_YAW_QUARTER_TURN) * BH_WAVE_YAW_QUARTER_TURN);

        if (WaveAnd_019(target_angle, cam_angle) < 0) {
            if ((cam_angle < 0) && ((cam_angle % BH_WAVE_YAW_QUARTER_TURN) != 0)) {
                snap_angle = base_quadrant;
            } else {
                snap_angle = (s16)(base_quadrant + BH_WAVE_YAW_QUARTER_TURN);
            }
            should_snap = (WaveAnd_019(target_angle, snap_angle) < 0);
        } else {
            if ((cam_angle <= 0) || ((cam_angle & BH_WAVE_YAW_QUADRANT_MASK) == 0)) {
                snap_angle = (s16)(base_quadrant - BH_WAVE_YAW_QUARTER_TURN);
            } else {
                snap_angle = base_quadrant;
            }
            should_snap = (WaveAnd_019(target_angle, snap_angle) > 0);
        }
    }

    if (should_snap) {
        if (BhWaveUpdate_IsOrbitOccluded(cam, snap_angle)) {
            gArenaWork_0767 = cam->follow_yaw;
            return;
        }
        gArenaWork_0767 = (s16)(BH_WAVE_YAW_QUARTER_TURN - snap_angle);
        if (cam->flags_68 == 0) {
            cam->flags_68 = BH_WAVE_CAM_SNAP_FLAG_ACTIVE;
            gArenaWork_0775 = 0;
            cam->timer_64 = BH_WAVE_CAM_SNAP_TIMER_INIT;
            cam->timer_66 = BH_WAVE_CAM_SNAP_TIMER_INIT;
        }
    } else {
        gArenaWork_0767 = cam->follow_yaw;
    }
}

void WaveAnd_051(void) {
    gBhConst_0127 = 1U;
    gBhConst_0118 = gBhConst_0117;
    gBhConst_0120 = gBhConst_0119;
    gBhConst_0122 = gBhConst_0121;
    gBhState_0358 = gBhState_0357;
    gBhConst_0117 = BhWaveUpdate_PtrToAddr(&gArenaWork_0103);
    gBhState_0357 = BhWaveUpdate_PtrToAddr(&gArenaWork_0104);
}

void WaveAnd_052(void) {
    void *signposts_raw = &gArenaWork_0102;
    const BhWaveSignPostEntry *signposts = signposts_raw;
    void *player_pos_raw = BhWaveUpdate_AddrToPtr(gBhState_0214);
    const BhWaveUpdatePlayerPos *player_pos = player_pos_raw;
    BhWaveUpdateFnBridge bridge;
    s16 idx;

    bridge.weapons_void_fn = WeaponsAnd_084;

    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_MODE_H_ZMODE, BH_WAVE_GFX_OTHERMODE_H_Z_VAL);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_CLEAR_GEOM_MODE, BH_WAVE_GFX_WORDS_ALL_ONES);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_SET_GEOM_MODE, BH_WAVE_GFX_GEOM_SIGNPOST_FLAGS);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_L, BH_WAVE_GFX_OTHERMODE_L_VAL);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_MODE_H_KEY, BH_WAVE_GFX_OTHERMODE_H_KEY_VAL);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_MODE_H_CYC, BH_WAVE_GFX_OTHERMODE_H_CYC_VAL);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_MODE_H_ALPHA, 0U);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_SET_OTHERMODE_H, 0U);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_MODE_H_BLEND, BH_WAVE_GFX_OTHERMODE_H_BLD_VAL);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_0_A, BH_WAVE_GFX_WORDS_ALL_ONES);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_0_B, BH_WAVE_GFX_WORDS_ALL_ONES);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_1_A, BH_WAVE_GFX_LIGHT_WHITE_ALPHA);
    BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_SP_LIGHT_1_B, BH_WAVE_GFX_LIGHT_WHITE_ALPHA);

    for (idx = 0; idx < BH_WAVE_SIGNPOST_COUNT; idx++) {
        const BhWaveSignPostEntry *entry = &signposts[idx];
        s16 world_x;
        s16 world_z;
        s16 ground_y;

        if ((entry->tile_x == 0) && (entry->tile_z == 0)) {
            continue;
        }

        world_x = (s16)(((s32)entry->tile_x * BH_WAVE_SIGN_TILE_SIZE) + BH_WAVE_SIGN_TILE_CENTER);
        world_z = (s16)(((s32)entry->tile_z * BH_WAVE_SIGN_TILE_SIZE) + BH_WAVE_SIGN_TILE_CENTER);
        WeaponsAnd_001(world_x, world_z, &ground_y);

        if ((world_x >= gArenaWork_0133) &&
            (world_x <= gArenaWork_0132) &&
            (world_z >= gArenaWork_0135) &&
            (world_z <= gArenaWork_0134) &&
            (PlayerControl_021(
                world_x,
                world_z,
                BH_WAVE_SIGN_CULL_RADIUS,
                (s16)(s32)player_pos->pos_x,
                (s16)(s32)player_pos->pos_z,
                BH_WAVE_YAW_QUARTER_TURN - gBhState_0416
            ) != 0)) {
            Vec3s pos;
            Vec3s rot;
            Vec3s scale;
            u32 dir = ((u32)entry->flags >> BH_WAVE_SIGN_DIR_SHIFT) & BH_WAVE_SIGN_DIR_MASK;
            u16 sign_id = (u16)(((u32)(idx + BH_WAVE_SIGN_ID_BASE)) & BH_WAVE_SIGN_ID_MASK);
            s16 half_x;
            s16 half_z;

            pos.x = (s16)(world_x >> BH_WAVE_SIGN_WORLD_SHIFT);
            pos.y = (s16)(ground_y >> BH_WAVE_SIGN_WORLD_SHIFT);
            pos.z = (s16)(world_z >> BH_WAVE_SIGN_WORLD_SHIFT);

            rot.x = (s16)(dir * BH_WAVE_SIGN_ROT_QUADRANT);
            rot.y = 0;
            rot.z = 0;

            scale.x = BH_WAVE_SIGN_MODEL_SCALE;
            scale.y = BH_WAVE_SIGN_MODEL_SCALE;
            scale.z = BH_WAVE_SIGN_MODEL_SCALE;

            Render_Routine_003(&pos.x, &rot, &scale.x, BhWaveUpdate_AddrToPtr((u32)gBhState_0024));
            BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_SP_MTX_MUL_PUSH, (u32)gBhState_0024 & BH_WAVE_PHYS_ADDR_MASK);
            gBhState_0024 += BH_WAVE_MTX_SIZE_BYTES;
            BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_DP_PIPE_SYNC, 0U);
            BhWaveUpdate_EmitGfxCmd(BH_WAVE_GFX_SP_DL, BhWaveUpdate_PtrToAddr(gRspSegment_0126));

            if ((dir & 1U) != 0U) {
                half_x = BH_WAVE_SIGN_HITBOX_HALF_NARROW;
                half_z = BH_WAVE_SIGN_HITBOX_HALF_WIDE;
            } else {
                half_x = BH_WAVE_SIGN_HITBOX_HALF_WIDE;
                half_z = BH_WAVE_SIGN_HITBOX_HALF_NARROW;
            }

            bridge.register_hitbox_fn(
                BH_WAVE_SIGN_HITBOX_SOLID,
                sign_id,
                world_x,
                ground_y,
                (s32)world_z,
                0,
                0,
                0,
                half_x,
                half_z,
                BH_WAVE_SIGN_HITBOX_HALF_Y,
                NULL,
                WaveAnd_003
            );

            switch (dir) {
            case BH_WAVE_SIGN_DIR_NORTH:
                world_z = (s16)(world_z + BH_WAVE_SIGN_FRONT_OFFSET);
                break;
            case BH_WAVE_SIGN_DIR_EAST:
                world_x = (s16)(world_x + BH_WAVE_SIGN_FRONT_OFFSET);
                break;
            case BH_WAVE_SIGN_DIR_SOUTH:
                world_z = (s16)(world_z - BH_WAVE_SIGN_FRONT_OFFSET);
                break;
            case BH_WAVE_SIGN_DIR_WEST:
                world_x = (s16)(world_x - BH_WAVE_SIGN_FRONT_OFFSET);
                break;
            default:
                break;
            }

            bridge.register_hitbox_fn(
                BH_WAVE_SIGN_HITBOX_TRIGGER,
                sign_id,
                world_x,
                ground_y,
                (s32)world_z,
                0,
                0,
                0,
                half_x,
                half_z,
                BH_WAVE_SIGN_HITBOX_HALF_Y,
                WaveAnd_053,
                NULL
            );
        }
    }
}

void WaveAnd_053(s16 unused_arg, s16 box_idx) {
    void *box_ids_raw = &gArenaWork_0739;
    const BhWaveUpdateHitboxIdSlot *box_ids = box_ids_raw;
    void *signposts_raw = &gArenaWork_0102;
    const BhWaveSignPostEntry *signposts = signposts_raw;
    s16 sign_idx = (s16)(box_ids[box_idx].box_id - BH_WAVE_SIGN_ID_BASE);
    const BhWaveSignPostEntry *entry = &signposts[sign_idx];
    s16 world_x = (s16)(((s32)entry->tile_x * BH_WAVE_SIGN_TILE_SIZE) + BH_WAVE_SIGN_TILE_CENTER);
    s16 world_z = (s16)(((s32)entry->tile_z * BH_WAVE_SIGN_TILE_SIZE) + BH_WAVE_SIGN_TILE_CENTER);

    (void)unused_arg;

    if (Core_Routine_031(0, BH_WAVE_SIGN_INTERACT_BTN) != 0) {
        void *player_raw = BhWaveUpdate_AddrToPtr(gBhState_0019);
        const BhWaveUpdatePlayerView *player = player_raw;

        if (player->vehicle_id == 0U) {
            u32 dir = ((u32)entry->flags >> BH_WAVE_SIGN_DIR_SHIFT) & BH_WAVE_SIGN_DIR_MASK;

            switch (dir) {
            case BH_WAVE_SIGN_DIR_NORTH:
                if ((world_z < player->pos_z) &&
                    (player->pos_x >= (world_x - BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->pos_x <= (world_x + BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->yaw >= BH_WAVE_SIGN_YAW_NORTH_MIN) &&
                    (player->yaw < BH_WAVE_SIGN_YAW_NORTH_MAX)) {
                    /* Facing check preserved for directional match; interaction proceeds below. */
                }
                break;
            case BH_WAVE_SIGN_DIR_EAST:
                if ((world_x < player->pos_x) &&
                    (player->pos_z >= (world_z - BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->pos_z <= (world_z + BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->yaw >= BH_WAVE_SIGN_YAW_EAST_MIN) &&
                    (player->yaw >= BH_WAVE_SIGN_YAW_EAST_MAX)) {
                    /* Facing check preserved for directional match; interaction proceeds below. */
                }
                break;
            case BH_WAVE_SIGN_DIR_SOUTH:
                if ((player->pos_z < world_z) &&
                    (player->pos_x >= (world_x - BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->pos_x <= (world_x + BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->yaw < BH_WAVE_SIGN_YAW_SOUTH_MAX) &&
                    (player->yaw >= BH_WAVE_SIGN_YAW_SOUTH_MIN)) {
                    /* Facing check preserved for directional match; interaction proceeds below. */
                }
                break;
            case BH_WAVE_SIGN_DIR_WEST:
                if ((player->pos_x < world_x) &&
                    (player->pos_z >= (world_z - BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->pos_z <= (world_z + BH_WAVE_SIGN_FACE_HALF_WIDTH)) &&
                    (player->yaw >= 0)) {
                    /* Facing check preserved for directional match; interaction proceeds below. */
                }
                break;
            default:
                break;
            }

            if ((Core_Routine_031(0, BH_WAVE_SIGN_INTERACT_BTN) != 0) &&
                (player->vehicle_id == 0U) &&
                (SceneAnd_048() != 0)) {
                WaveAnd_051();
                Comms_Routine_027((u16)sign_idx);
            }
        }
    }
}

f32 WaveAnd_054(s16 pos_x, s16 pos_y, s16 pos_z) {
    f32 dx;
    f32 dy;
    f32 dz;

    if (gBhState_0348 == 0) {
        return 0.0f;
    }

    if (gArenaWork_0495 > 0) {
        void *rig_raw = &gArenaWork_0485;
        const BhWaveUpdateCamRigState *rig = rig_raw;

        dx = (f32)pos_x - rig->eye_x;
        dy = (f32)pos_y - rig->eye_y;
        dz = (f32)pos_z - rig->eye_z;
    } else {
        void *cam_raw = &gArenaWork_0756;
        const BhWaveUpdateCamState *cam = cam_raw;

        dx = (f32)pos_x - cam->eye.x;
        dy = (f32)pos_y - cam->eye.y;
        dz = (f32)pos_z - cam->eye.z;
    }

    return sqrtf((dx * dx) + (dy * dy) + (dz * dz));
}

/* Dispatches a 3D sound effect using world distance and relative camera pan. */
static void BhWaveUpdate_DispatchAudio3D(
    f32 *pos_f32,
    s16 sound_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    f32 pitch_scale
) {
    f32 dist = WaveAnd_054(pos_x, pos_y, pos_z);
    s16 pan = WaveAnd_055(pos_x, pos_y, pos_z);

    Audio_Routine_055(pos_f32, sound_id, dist, pan, pitch_scale);
}

s16 WaveAnd_055(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 src_angle;
    s16 look_angle;
    s16 dz_delta;
    f32 dx;
    f32 dz;
    f32 look_dx;
    f32 look_dz;
    f32 look_dist;

    (void)pos_y;

    if (gBhState_0348 == 0) {
        return 0;
    }

    if (gArenaWork_0495 > 0) {
        void *rig_raw = &gArenaWork_0485;
        const BhWaveUpdateCamRigState *rig = rig_raw;

        dx = (f32)pos_x - rig->eye_x;
        dz = (f32)pos_z - rig->eye_z;
        look_dx = (f32)rig->tile_look_x - rig->eye_x;
        look_dz = (f32)rig->tile_look_z - rig->eye_z;
        dz_delta = (s16)((s32)rig->eye_z - (s32)rig->tile_look_z);
    } else {
        void *cam_raw = &gArenaWork_0756;
        const BhWaveUpdateCamState *cam = cam_raw;

        dx = (f32)pos_x - cam->eye.x;
        dz = (f32)pos_z - cam->eye.z;
        look_dx = cam->look_at.x - cam->eye.x;
        look_dz = cam->look_at.z - cam->eye.z;
        dz_delta = (s16)((s32)cam->look_at.z - (s32)cam->eye.z);
    }

    src_angle = (s16)(BH_WAVE_YAW_QUARTER_TURN - Core_Routine_033(dx / sqrtf((dx * dx) + (dz * dz))));
    look_dist = sqrtf((look_dx * look_dx) + (look_dz * look_dz));
    if (look_dist == 0.0f) {
        return 0;
    }

    look_angle = Core_Routine_033(look_dx / look_dist);
    if (dz_delta < 0) {
        return (s16)((BH_WAVE_YAW_QUARTER_TURN - look_angle) - src_angle);
    }
    if (dz_delta > 0) {
        return (s16)(src_angle - (BH_WAVE_YAW_QUARTER_TURN - look_angle));
    }
    return 0;
}

void WaveAnd_056(s16 *pos_ptr, s16 sound_id, s16 pos_x, s16 pos_y, s16 pos_z) {
    if (gBhState_0348 != 0) {
        void *pos_raw = pos_ptr;
        f32 *pos_f32 = pos_raw;

        BhWaveUpdate_DispatchAudio3D(pos_f32, sound_id, pos_x, pos_y, pos_z, BH_WAVE_AUDIO_DEFAULT_PITCH);
    }
}

void WaveAnd_057(s32 unused_arg) {
    (void)unused_arg;
}

void WaveAnd_058(s16 *pos_ptr, s16 sound_id, s16 pos_x, s16 pos_y, s16 pos_z, f32 pitch_scale) {
    if (gBhState_0348 != 0) {
        void *pos_raw = pos_ptr;
        f32 *pos_f32 = pos_raw;

        BhWaveUpdate_DispatchAudio3D(pos_f32, sound_id, pos_x, pos_y, pos_z, pitch_scale);
    }
}

void WaveAnd_059(s16 sound_id, s16 pos_x, s16 pos_y, s16 pos_z) {
    if (gBhState_0348 != 0) {
        BhWaveUpdate_DispatchAudio3D(NULL, sound_id, pos_x, pos_y, pos_z, BH_WAVE_AUDIO_DEFAULT_PITCH);
    }
}

void WaveAnd_060(s16 pos_x, s16 pos_y, s16 pos_z, s32 sound_idx) {
    void *sfx_table_raw = &gGameData_0332;
    const BhWaveAmbientSfxTable *sfx_table_src = sfx_table_raw;
    BhWaveAmbientSfxTable sfx_table = *sfx_table_src;
    s16 sound_id = sfx_table.ids[(u32)sound_idx & BH_WAVE_AUDIO_INDEX_MASK];

    BhWaveUpdate_DispatchAudio3D(NULL, sound_id, pos_x, pos_y, pos_z, BH_WAVE_AUDIO_DEFAULT_PITCH);
}
