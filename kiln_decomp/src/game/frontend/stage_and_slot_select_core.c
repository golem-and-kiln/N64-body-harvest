/* Stage/slot select articulated model animation, lighting preset setup, fixed-point matrix assembly, and debug axis rendering. */
#include "game_api.h"
#include "frontend/stage_and_slot_select_core.h"

STATIC_ASSERT(sizeof(BhFeStageGfxCmd) == 8, "BhFeStageGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeStageVtx) == 0x10, "BhFeStageVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(StageAndSlotBhFeRgbColor) == 3, "BhFeRgbColor must be 3 bytes");
STATIC_ASSERT(sizeof(BhFeLightPreset) == 5, "BhFeLightPreset must be 5 bytes");
STATIC_ASSERT(sizeof(BhFeLightSlot) == 0x1C, "BhFeLightSlot must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeLightSlot, enabled) == 0x18, "BhFeLightSlot.enabled must be at 0x18");
STATIC_ASSERT(sizeof(BhFeLightTargetSlot) == 0x2C, "BhFeLightTargetSlot must be 0x2C bytes");
STATIC_ASSERT(sizeof(BhFeAnimKeyframe) == 0x0E, "BhFeAnimKeyframe must be 0x0E bytes");
STATIC_ASSERT(sizeof(BhFeAnimBuffer) == 0x58, "BhFeAnimBuffer must be 0x58 bytes");
STATIC_ASSERT(offsetof(BhFeAnimBuffer, keyframes_addr) == 0x50, "BhFeAnimBuffer.keyframes_addr must be at 0x50");
STATIC_ASSERT(sizeof(BhFeAnimPart) == 0x40, "BhFeAnimPart must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhFePartInitOffset) == 0x10, "BhFePartInitOffset must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeFixedMatrix4x4) == 0x40, "BhFeFixedMatrix4x4 must be 0x40 bytes");

static void *Fe_AddrToPtr(u32 addr) {
    BhFeStageAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 Fe_PtrToAddr(const void *ptr) {
    BhFeStageAddrConv conv = { 0 };
    void *non_const_raw = NULL;

    bcopy(&ptr, &non_const_raw, sizeof(non_const_raw));
    conv.ptr = non_const_raw;
    return (u32)conv.addr;
}

static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    BhFeStageGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeStageGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

static void Fe_InitAxisVertex(BhFeStageVtx *vtx, s16 x, s16 y, s16 z, u8 r, u8 g, u8 b) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = BH_FE_AXIS_COLOR_MAX;
}

static f32 Fe_AngleToDegrees(s16 angle) {
    return (f32)(((f64)(f32)angle * BH_FE_ANGLE_DEG_HALF) / BH_FE_ANGLE_UNIT_HALF);
}

static s16 Fe_DegreesToAngle(f32 degrees) {
    return (s16)(s32)(((f64)(degrees * BH_FE_ANGLE_UNIT_HALF_F)) / BH_FE_ANGLE_DEG_HALF);
}

void Fe_Task_094(void *parts_ptr, u8 part_count) {
    BhFeAnimPart *parts = parts_ptr;
    s32 total_parts = (s32)part_count;
    s32 part_idx = 1;

    if (total_parts == 1) {
        return;
    }

    do {
        BhFeAnimPart *part = &parts[part_idx];
        BhFeRotVec3s rot;
        s32 pos[3];
        void *mtx_raw;
        s32 *mtx;

        rot.s[0] = (s16)(part->rot_y * BH_FE_PART_ANGLE_SCALE);
        rot.s[1] = (s16)(part->rot_z * BH_FE_PART_ANGLE_SCALE);
        rot.s[2] = (s16)(part->rot_x * BH_FE_PART_ANGLE_SCALE);
        pos[0] = (s32)(part->pos_x * BH_FE_FIXED_ONE_F);
        pos[1] = (s32)(part->pos_y * BH_FE_FIXED_ONE_F);
        pos[2] = (s32)(part->pos_z * BH_FE_FIXED_ONE_F);

        if (gFeData_0231 != 0) {
            void *vis_raw = Fe_AddrToPtr((u32)gFeData_0231);
            const s32 *vis_flags = vis_raw;

            if (vis_flags[part_idx] == 0) {
                pos[0] = BH_FE_HIDDEN_POS_FIXED;
                pos[1] = BH_FE_HIDDEN_POS_FIXED;
                pos[2] = BH_FE_HIDDEN_POS_FIXED;
            }
        }

        mtx_raw = Fe_AddrToPtr((u32)gBhState_0024);
        mtx = mtx_raw;
        gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

        if (gFeData_0058 == 1U) {
            Render_Routine_067(pos, rot.u, NULL, mtx);
        } else {
            Fe_Task_103(pos, rot.s, NULL, mtx);
        }

        part_idx = (part_idx + 1) & 0xFF;
    } while (part_idx != total_parts);
}

u32 *Fe_Task_095(void *anim_buf_ptr, void *parts_ptr, u32 *anim_data, s32 snap_to_first, u8 part_count) {
    BhFeAnimBuffer *anim_buf = anim_buf_ptr;
    BhFeAnimPart *parts = parts_ptr;
    u32 kf_idx;
    s32 part_idx;

    anim_buf->source_addr = Fe_PtrToAddr(anim_data);
    bcopy(anim_data, &anim_buf->total_keyframes, BH_FE_ANIM_HEADER_BYTES);

    if (*anim_data != 0U) {
        void *src_kf_raw = anim_data + (BH_FE_ANIM_HEADER_BYTES / sizeof(u32));
        const BhFeAnimKeyframe *src_kf = src_kf_raw;
        void *dst_kf_raw = Fe_AddrToPtr(anim_buf->keyframes_addr);
        BhFeAnimKeyframe *dst_kf = dst_kf_raw;

        for (kf_idx = 0U; kf_idx < *anim_data; kf_idx++) {
            dst_kf[kf_idx] = src_kf[kf_idx];
        }
    }

    if (part_count != 0U) {
        part_idx = 0;
        do {
            BhFeAnimPart *part = &parts[part_idx];

            part->keyframe_index = 0;
            part->keyframe_count = (s32)anim_buf->tracks[part_idx].keyframe_count;
            if (part->keyframe_count >= BH_FE_MAX_PART_KEYFRAMES) {
                osSyncPrintf("ERROR: Too many keyframes for buffers! 100 KF Maximum!\n");
            }

            Fe_Task_102(anim_buf, part, part_idx);

            if (snap_to_first != 0) {
                part->pos_x = (f32)part->target_pos_x;
                part->keyframe_index += 1;
                part->pos_y = (f32)part->target_pos_y;
                part->rot_x = part->target_rot_x;
                part->rot_y = part->target_rot_y;
                part->rot_z = part->target_rot_z;
                part->pos_z = (f32)part->target_pos_z;
                Fe_Task_102(anim_buf, part, part_idx);
            }

            part_idx = (part_idx + 1) & 0xFF;
        } while (part_idx != (s32)part_count);
    }

    return anim_data;
}

void Fe_Task_096(void *input_ptr) {
    const BhFeLightSetupInput *src = input_ptr;
    void *slots_raw = Fe_AddrToPtr(gFeData_0205);
    BhFeLightTargetSlot *slots = slots_raw;
    BhFeLightTargetSlot *dst = &slots[src->slot_idx];

    dst->param_0C = src->param_00;
    dst->param_0E = src->param_02;
    dst->param_10 = src->param_04;
    dst->param_14 = src->param_08;
    dst->param_12 = src->param_06;
    dst->param_16 = src->param_0A;
}

void Fe_Task_097(s32 preset_idx) {
    void *presets_raw = Fe_AddrToPtr(gFeData_0208);
    const BhFeLightPreset *presets = presets_raw;
    const BhFeLightPreset *preset = &presets[preset_idx & 0xFF];
    s32 i;

    if (preset->ambient_idx != BH_FE_LIGHT_INDEX_NONE) {
        void *palette_raw = Fe_AddrToPtr(gFeData_0212);
        const StageAndSlotBhFeRgbColor *palette = palette_raw;
        const StageAndSlotBhFeRgbColor *src_rgb = &palette[preset->ambient_idx];
        void *amb_raw = &gFeData_0225;
        StageAndSlotBhFeRgbColor *amb = amb_raw;

        amb->r = src_rgb->r;
        amb->g = src_rgb->g;
        amb->b = src_rgb->b;
        osSyncPrintf("newAmbientLight r: %d g: %d b: %d\n", (s16)amb->r, (s32)amb->g, (s32)amb->b);
    }

    for (i = 0; i < BH_FE_STAGE_LIGHT_SLOTS; i++) {
        u8 light_idx = preset->light_indices[i];

        if (light_idx != BH_FE_LIGHT_INDEX_NONE) {
            void *lights_raw = Fe_AddrToPtr(gFeData_0211);
            BhFeLightSlot *lights = lights_raw;

            lights[light_idx].enabled = 1;
        }
    }
}

void Fe_Task_098(void *anim_buf_ptr, void *parts_ptr, f32 dt, u8 part_count) {
    BhFeAnimBuffer *anim_buf = anim_buf_ptr;
    BhFeAnimPart *parts = parts_ptr;
    s32 total_parts = (s32)part_count;
    s32 part_idx;

    if (total_parts == 0) {
        return;
    }

    part_idx = 0;
    do {
        BhFeAnimPart *part = &parts[part_idx];

        if (part->keyframe_count != 0) {
            f32 t = dt / (part->duration - part->elapsed_time);
            f32 target_rx_deg = Fe_AngleToDegrees(part->target_rot_x);
            f32 target_ry_deg = Fe_AngleToDegrees(part->target_rot_y);
            f32 target_rz_deg = Fe_AngleToDegrees(part->target_rot_z);
            f32 cur_rx_deg = Fe_AngleToDegrees(part->rot_x);
            f32 cur_ry_deg = Fe_AngleToDegrees(part->rot_y);
            f32 cur_rz_deg = Fe_AngleToDegrees(part->rot_z);
            f32 next_rx_deg = ((target_rx_deg - cur_rx_deg) * t) + cur_rx_deg;
            f32 next_ry_deg = ((target_ry_deg - cur_ry_deg) * t) + cur_ry_deg;
            f32 next_rz_deg = ((target_rz_deg - cur_rz_deg) * t) + cur_rz_deg;
            f32 cur_px = part->pos_x;
            f32 cur_py = part->pos_y;
            f32 cur_pz = part->pos_z;
            f32 target_pz = (f32)part->target_pos_z;

            part->rot_x = Fe_DegreesToAngle(next_rx_deg);
            part->rot_y = Fe_DegreesToAngle(next_ry_deg);
            part->rot_z = Fe_DegreesToAngle(next_rz_deg);
            part->pos_x = (((f32)part->target_pos_x - cur_px) * t) + cur_px;
            part->pos_y = (((f32)part->target_pos_y - cur_py) * t) + cur_py;
            part->elapsed_time += dt;
            part->pos_z = ((target_pz - cur_pz) * t) + cur_pz;

            if (part->duration <= part->elapsed_time) {
                s32 next_kf = part->keyframe_index + 1;

                part->pos_x = (f32)part->target_pos_x;
                part->pos_z = target_pz;
                part->keyframe_index = next_kf;
                part->rot_x = part->target_rot_x;
                part->rot_y = part->target_rot_y;
                part->pos_y = (f32)part->target_pos_y;
                part->rot_z = part->target_rot_z;

                if (next_kf == part->keyframe_count) {
                    part->keyframe_count = 0;
                    part->keyframe_index = 0;
                    if (part_idx == 0) {
                        anim_buf->source_addr = 0U;
                    }
                } else {
                    Fe_Task_102(anim_buf, part, part_idx);
                }
            }
        }

        part_idx = (part_idx + 1) & 0xFF;
    } while (part_idx != total_parts);
}

void Fe_Task_099(void) {
    void *ptrs_raw = &gFeData_0237;
    u32 *ptrs = ptrs_raw;
    void *bufs_raw = &gFeData_0238;
    BhFeAnimBuffer *bufs = bufs_raw;
    s32 i;

    for (i = 0; i < BH_FE_ANIM_BUFFER_COUNT; i++) {
        ptrs[i] = 0U;
        bufs[i].keyframes_addr = 0U;
    }
}

void Fe_Task_100(u32 keyframe_count) {
    void *ptrs_raw = &gFeData_0237;
    u32 *ptrs = ptrs_raw;
    void *bufs_raw = &gFeData_0238;
    BhFeAnimBuffer *bufs = bufs_raw;
    s32 i;

    for (i = 0; i < BH_FE_ANIM_BUFFER_COUNT; i++) {
        if (ptrs[i] == 0U) {
            ptrs[i] = Fe_PtrToAddr(&bufs[i]);
            bufs[i].keyframes_addr = gFeData_0240;
            gFeData_0240 += keyframe_count * (u32)sizeof(BhFeAnimKeyframe);
            return;
        }
    }

    osSyncPrintf("ERROR: No free animation buffers! See Frank. \n");
}

void Fe_Task_101(s32 buf_addr) {
    if (buf_addr != 0) {
        void *ptrs_raw = &gFeData_0237;
        u32 *ptrs = ptrs_raw;
        void *bufs_raw = &gFeData_0238;
        BhFeAnimBuffer *bufs = bufs_raw;
        s32 slot_idx = (buf_addr - (s32)Fe_PtrToAddr(bufs)) / (s32)sizeof(BhFeAnimBuffer);

        ptrs[slot_idx] = 0U;
        bufs[slot_idx].keyframes_addr = 0U;
    }
}

void Fe_Task_102(void *anim_buf_ptr, void *part_ptr, s32 part_idx) {
    const BhFeAnimBuffer *anim_buf = anim_buf_ptr;
    BhFeAnimPart *part = part_ptr;
    s32 kf_index = part->keyframe_index;

    if (kf_index < part->keyframe_count) {
        u16 pool_index = (u16)(anim_buf->tracks[part_idx & 0xFF].start_keyframe + kf_index);
        void *pool_raw = Fe_AddrToPtr(anim_buf->keyframes_addr);
        const BhFeAnimKeyframe *pool = pool_raw;
        const BhFeAnimKeyframe *kf = &pool[pool_index];

        part->target_pos_x = kf->pos_x;
        part->target_pos_y = kf->pos_y;
        part->target_pos_z = kf->pos_z;
        part->target_rot_x = kf->rot_x;
        part->target_rot_y = kf->rot_y;
        part->target_rot_z = kf->rot_z;
        part->elapsed_time = 0.0f;
        part->target_duration = kf->duration;
        part->duration = (f32)kf->duration;
    }
}

void Fe_Task_103(s32 *pos, s16 *rot, void *scale_ptr, s32 *out_mtx) {
    void *mtx_raw = &gFeData_0241;
    BhFeFixedMatrix4x4 *mtx = mtx_raw;
    s32 *src_words = mtx_raw;
    s32 pair_idx;

    mtx->m[0][3] = 0;
    mtx->m[1][3] = 0;
    mtx->m[2][3] = 0;
    mtx->m[3][3] = BH_FE_FIXED_ONE;

    if (pos != NULL) {
        mtx->m[3][0] = pos[0];
        mtx->m[3][1] = pos[1];
        mtx->m[3][2] = pos[2];
    } else {
        mtx->m[3][0] = 0;
        mtx->m[3][1] = 0;
        mtx->m[3][2] = 0;
    }

    if (rot != NULL) {
        s32 cos_x = coss((u16)rot[0]);
        s32 sin_x = sins((u16)rot[0]);
        s32 cos_z = coss((u16)rot[2]);
        s32 sin_z = sins((u16)rot[2]);
        s32 cos_y = coss((u16)rot[1]);
        s32 sin_y = sins((u16)rot[1]);
        s32 sin_z_sin_x = (sin_z * sin_x) >> 15;
        s32 cos_x_cos_z = (cos_x * cos_z) >> 15;
        s32 sin_x_cos_z = (sin_x * cos_z) >> 15;
        s32 cos_x_sin_z = (cos_x * sin_z) >> 15;

        mtx->m[0][0] = ((cos_x * cos_y) >> 15) * 2;
        mtx->m[1][0] = (sin_z_sin_x - ((cos_x_cos_z * sin_y) >> 15)) * 2;
        mtx->m[2][0] = (sin_x_cos_z + ((cos_x_sin_z * sin_y) >> 15)) * 2;
        mtx->m[0][1] = sin_y * 2;
        mtx->m[1][1] = ((cos_z * cos_y) >> 15) * 2;
        mtx->m[2][1] = ((-sin_z * cos_y) >> 15) * 2;
        mtx->m[0][2] = ((-sin_x * cos_y) >> 15) * 2;
        mtx->m[1][2] = (cos_x_sin_z + ((sin_x_cos_z * sin_y) >> 15)) * 2;
        mtx->m[2][2] = (cos_x_cos_z - ((sin_z_sin_x * sin_y) >> 15)) * 2;
    } else {
        mtx->m[0][0] = BH_FE_FIXED_ONE;
        mtx->m[1][0] = 0;
        mtx->m[2][0] = 0;
        mtx->m[0][1] = 0;
        mtx->m[1][1] = BH_FE_FIXED_ONE;
        mtx->m[2][1] = 0;
        mtx->m[0][2] = 0;
        mtx->m[1][2] = 0;
        mtx->m[2][2] = BH_FE_FIXED_ONE;
    }

    if (scale_ptr != NULL) {
        const s16 *scale = scale_ptr;
        s32 row;
        s32 col;

        for (row = 0; row < 3; row++) {
            for (col = 0; col < 3; col++) {
                mtx->m[row][col] = (mtx->m[row][col] * scale[row]) >> 8;
            }
        }
    }

    for (pair_idx = 0; pair_idx < BH_FE_MTX_PACKED_PAIRS; pair_idx++) {
        u32 word_a = (u32)src_words[pair_idx * 2];
        u32 word_b = (u32)src_words[(pair_idx * 2) + 1];

        out_mtx[pair_idx] = (s32)((word_a & 0xFFFF0000U) | (word_b >> 16));
        out_mtx[pair_idx + BH_FE_MTX_PACKED_PAIRS] = (s32)((word_a << 16) | (word_b & 0x0000FFFFU));
    }
}

void Fe_Task_104(void *parts_ptr, s16 *init_pos, u8 part_count) {
    BhFeAnimPart *parts = parts_ptr;
    void *init_raw = init_pos;
    const BhFePartInitOffset *init_entry = init_raw;
    s32 part_idx;

    parts[0].rot_x = 0;
    parts[0].rot_y = 0;
    parts[0].rot_z = 0;
    parts[0].keyframe_count = 0;
    parts[0].keyframe_index = 0;
    parts[0].target_rot_x = 0;
    parts[0].target_rot_y = 0;
    parts[0].target_rot_z = 0;
    parts[0].target_pos_x = 0;
    parts[0].target_pos_y = 0;
    parts[0].target_pos_z = 0;
    parts[0].target_duration = 0U;
    parts[0].pos_x = 0.0f;
    parts[0].pos_y = 0.0f;
    parts[0].pos_z = 0.0f;
    parts[0].elapsed_time = 0.0f;
    parts[0].duration = 0.0f;

    if (part_count == 1U) {
        return;
    }

    part_idx = 1;
    do {
        BhFeAnimPart *part = &parts[part_idx];

        part->pos_x = (f32)init_entry->pos_x;
        part->pos_y = (f32)init_entry->pos_y;
        part->pos_z = (f32)init_entry->pos_z;
        part->rot_x = 0;
        part->rot_y = 0;
        part->rot_z = 0;
        part->target_duration = 0U;
        part->keyframe_count = 0;
        part->keyframe_index = 0;
        part->elapsed_time = 0.0f;
        part->duration = 0.0f;

        init_entry++;
        part_idx = (part_idx + 1) & 0xFF;
    } while (part_idx != (s32)part_count);
}

void Fe_Task_105(void) {
    void *vtx_raw = Fe_AddrToPtr(gBhState_0040);
    BhFeStageVtx *verts = vtx_raw;

    Fe_InitAxisVertex(&verts[0], 0, 0, 0, 0U, 0U, BH_FE_AXIS_COLOR_MAX);
    Fe_InitAxisVertex(&verts[1], BH_FE_AXIS_LENGTH, 0, 0, 0U, 0U, BH_FE_AXIS_COLOR_MAX);
    Fe_InitAxisVertex(&verts[2], 0, 0, 0, BH_FE_AXIS_COLOR_MAX, 0U, 0U);
    Fe_InitAxisVertex(&verts[3], 0, BH_FE_AXIS_LENGTH, 0, BH_FE_AXIS_COLOR_MAX, 0U, 0U);
    Fe_InitAxisVertex(&verts[4], 0, 0, 0, 0U, BH_FE_AXIS_COLOR_MAX, 0U);
    Fe_InitAxisVertex(&verts[5], 0, 0, BH_FE_AXIS_LENGTH, 0U, BH_FE_AXIS_COLOR_MAX, 0U);

    Fe_EmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_GFX_CLEAR_GEOM_MODE, BH_FE_GFX_CLEAR_GEOM_ALL);
    Fe_EmitGfxCmd(BH_FE_GFX_SET_GEOM_MODE, BH_FE_GFX_GEOM_SHADE);
    Fe_EmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L, BH_FE_GFX_RENDERMODE_AXIS);
    Fe_EmitGfxCmd(BH_FE_GFX_SETCOMBINE_SHADE_HI, BH_FE_GFX_SETCOMBINE_SHADE_LO);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_VTX_6, gBhState_0040 + BH_FE_KSEG0_BASE);
    gBhState_0040 += BH_FE_AXIS_VTX_BUFFER_BYTES;

    Fe_EmitGfxCmd(BH_FE_GFX_SP_LINE3D, BH_FE_GFX_LINE_X_AXIS);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_LINE3D, BH_FE_GFX_LINE_Y_AXIS);
    Fe_EmitGfxCmd(BH_FE_GFX_SP_LINE3D, BH_FE_GFX_LINE_Z_AXIS);
}
