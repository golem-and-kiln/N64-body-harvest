/* UI/dialogue state helpers, skeletal animation clip pool & keyframe interpolation, and fixed-point RSP matrix assembly. */
#include "game_api.h"
#include "render/framebuffer_fx_core.h"

STATIC_ASSERT(sizeof(BhFxAnimTrack) == 4, "BhFxAnimTrack must be 4 bytes");
STATIC_ASSERT(sizeof(BhFxAnimKeyframe) == 0xE, "BhFxAnimKeyframe must be 14 bytes");
STATIC_ASSERT(sizeof(BhFxAnimClip) == 0xE58, "BhFxAnimClip must be 0xE58 bytes");
STATIC_ASSERT(sizeof(BhFxAnimPart) == 0x40, "BhFxAnimPart must be 64 bytes");
STATIC_ASSERT(sizeof(BhFxBoneInitEntry) == 0x10, "BhFxBoneInitEntry must be 16 bytes");
STATIC_ASSERT(sizeof(BhFxFixedMtx) == 0x40, "BhFxFixedMtx must be 64 bytes");
STATIC_ASSERT(sizeof(BhFxRspMtx) == 0x40, "BhFxRspMtx must be 64 bytes");

static void *BhFx_ResolveAddr(s32 addr) {
    BhFxAddrConv conv;

    conv.addr = (uintptr_t)(u32)addr;
    return conv.ptr;
}

static u32 BhFx_ExtractAddress(void *ptr) {
    BhFxAddrConv conv;

    conv.ptr = ptr;
    return (u32)conv.addr;
}

static void BhFx_SubmitDma(void *ram_dst, u32 rom_src, u32 size) {
    void *fn_raw = BhGraphics_SubmitCommand;
    BhFxSubmitDmaFn submit_fn = fn_raw;

    submit_fn(ram_dst, rom_src, size);
}

static BhFxAnimClip *BhFx_AllocAnimClip(void) {
    void *slots_raw = &gBhState_0249;
    BhFxAnimClip **slots = slots_raw;
    void *pool_raw = &gBhState_0250;
    BhFxAnimClip *pool = pool_raw;
    u8 idx = 0;

    do {
        if (slots[idx] == NULL) {
            slots[idx] = &pool[idx];
            return slots[idx];
        }
        idx++;
    } while (idx != BH_FX_ANIM_CLIP_COUNT);

    return NULL;
}

static f32 BhFx_AngleToDegrees(s16 angle) {
    return (f32)(((f64)(f32)angle * BH_FX_ANGLE_HALF_CIRCLE_DEG) / BH_FX_ANGLE_HALF_CIRCLE_UNITS);
}

static s16 BhFx_DegreesToAngle(f32 degrees) {
    return (s16)(s32)(((f64)(degrees * BH_FX_ANGLE_HALF_CIRCLE_UNITS_F)) / BH_FX_ANGLE_HALF_CIRCLE_DEG);
}

static s16 BhFx_LerpS16Angle(s16 current, s16 target, f32 alpha) {
    f32 cur_deg = BhFx_AngleToDegrees(current);
    f32 tgt_deg = BhFx_AngleToDegrees(target);

    return BhFx_DegreesToAngle(((tgt_deg - cur_deg) * alpha) + cur_deg);
}

static f32 BhFx_LerpF32(f32 current, s16 target, f32 alpha) {
    return (((f32)target - current) * alpha) + current;
}

static void BhFx_SnapPartToTarget(BhFxAnimPart *part) {
    part->pos_x = (f32)part->target.pos_x;
    part->pos_y = (f32)part->target.pos_y;
    part->pos_z = (f32)part->target.pos_z;
    part->rot_x = part->target.rot_x;
    part->rot_y = part->target.rot_y;
    part->rot_z = part->target.rot_z;
}

s32 Render_Routine_060(s16 threshold_steps) {
    s32 delta = (gBhState_0212 - gBhState_0243) - ((s32)threshold_steps * BH_FX_BOX_STEP_PX) + BH_FX_BOX_OFFSET_PX;

    return (delta >= BH_FX_BOX_READY_THRESHOLD_PX) ? 1 : 0;
}

void Render_Routine_061(s32 state) {
    gBhState_0248 = state;
}

s32 Render_Routine_062(void) {
    return gBhState_0248;
}

void Render_Routine_063(s32 unused_arg) {
    u8 idx = 0;

    (void)unused_arg;
    do {
        idx++;
    } while (idx != BH_FX_MAX_PARTS);
}

/* Matches void(void) in bh_prototypes.h; original binary returns the allocated BhFxAnimClip slot in $v0. */
void Render_Routine_064(void) {
    (void)BhFx_AllocAnimClip();
}

void Render_Routine_065(s32 clip_addr) {
    void *slots_raw = &gBhState_0249;
    BhFxAnimClip **slots = slots_raw;
    s32 pool_addr = (s32)BhFx_ExtractAddress(&gBhState_0250);
    s32 slot_idx = (clip_addr - pool_addr) / (s32)sizeof(BhFxAnimClip);

    slots[slot_idx] = NULL;
}

void Render_Routine_066(void *parts_ptr, s16 *init_offsets, s32 part_count) {
    BhFxAnimPart *parts = parts_ptr;
    void *init_raw = init_offsets;
    BhFxBoneInitEntry *entries = init_raw;
    u8 idx = 1;

    parts[0].rot_x = 0;
    parts[0].rot_y = 0;
    parts[0].rot_z = 0;
    parts[0].pos_x = 0.0f;
    parts[0].pos_y = 0.0f;
    parts[0].pos_z = 0.0f;

    if (part_count != 1) {
        do {
            parts[idx].pos_x = (f32)entries->pos_x;
            parts[idx].pos_y = (f32)entries->pos_y;
            parts[idx].pos_z = (f32)entries->pos_z;
            parts[idx].rot_x = 0;
            parts[idx].rot_y = 0;
            parts[idx].rot_z = 0;
            entries++;
            idx++;
        } while ((s32)idx != part_count);
    }
}

void Render_Routine_067(s32 *pos, u16 *rot, void *scale_ptr, s32 *mtx_out) {
    void *mtx_raw = &gBhState_0251;
    BhFxFixedMtx *mtx = mtx_raw;
    void *out_raw = mtx_out;
    BhFxRspMtx *out_mtx = out_raw;
    s32 row;

    mtx->m[0][3] = 0;
    mtx->m[1][3] = 0;
    mtx->m[2][3] = 0;
    mtx->m[3][3] = BH_FX_FIXED16_IDENTITY;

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
        s32 cx = coss(rot[0]);
        s32 sx = sins(rot[0]);
        s32 cz = coss(rot[2]);
        s32 sz = sins(rot[2]);
        s32 cy = coss(rot[1]);
        s32 sy = sins(rot[1]);
        s32 sx_sz = (sx * sz) >> BH_FX_TRIG_SHIFT;
        s32 sx_cz = (sx * cz) >> BH_FX_TRIG_SHIFT;

        mtx->m[0][2] = (-sx) * 2;
        mtx->m[0][0] = ((cx * cy) >> BH_FX_TRIG_SHIFT) * 2;
        mtx->m[0][1] = ((cx * sy) >> BH_FX_TRIG_SHIFT) * 2;
        mtx->m[1][0] = ((((-cz) * sy) >> BH_FX_TRIG_SHIFT) + ((sx_sz * cy) >> BH_FX_TRIG_SHIFT)) * 2;
        mtx->m[1][1] = (((cz * cy) >> BH_FX_TRIG_SHIFT) + ((sx_sz * sy) >> BH_FX_TRIG_SHIFT)) * 2;
        mtx->m[1][2] = ((sz * cx) >> BH_FX_TRIG_SHIFT) * 2;
        mtx->m[2][0] = (((sz * sy) >> BH_FX_TRIG_SHIFT) + ((sx_cz * cy) >> BH_FX_TRIG_SHIFT)) * 2;
        mtx->m[2][1] = ((((-sz) * cy) >> BH_FX_TRIG_SHIFT) + ((sx_cz * sy) >> BH_FX_TRIG_SHIFT)) * 2;
        mtx->m[2][2] = ((cx * cz) >> BH_FX_TRIG_SHIFT) * 2;
    } else {
        mtx->m[0][0] = BH_FX_FIXED16_IDENTITY;
        mtx->m[0][1] = 0;
        mtx->m[0][2] = 0;
        mtx->m[1][0] = 0;
        mtx->m[1][1] = BH_FX_FIXED16_IDENTITY;
        mtx->m[1][2] = 0;
        mtx->m[2][0] = 0;
        mtx->m[2][1] = 0;
        mtx->m[2][2] = BH_FX_FIXED16_IDENTITY;
    }

    if (scale_ptr != NULL) {
        Vec3s *scale = scale_ptr;
        s16 axes[3];

        axes[0] = scale->x;
        axes[1] = scale->y;
        axes[2] = scale->z;
        for (row = 0; row < 3; row++) {
            mtx->m[row][0] = (mtx->m[row][0] * axes[row]) >> BH_FX_SCALE_SHIFT;
            mtx->m[row][1] = (mtx->m[row][1] * axes[row]) >> BH_FX_SCALE_SHIFT;
            mtx->m[row][2] = (mtx->m[row][2] * axes[row]) >> BH_FX_SCALE_SHIFT;
        }
    }

    for (row = 0; row < 4; row++) {
        u32 c0 = (u32)mtx->m[row][0];
        u32 c1 = (u32)mtx->m[row][1];
        u32 c2 = (u32)mtx->m[row][2];
        u32 c3 = (u32)mtx->m[row][3];

        out_mtx->int_part[row][0] = (s32)((c0 & 0xFFFF0000U) + ((c1 & 0xFFFF0000U) >> 16));
        out_mtx->frac_part[row][0] = (s32)((c0 << 16) + (c1 & 0xFFFFU));
        out_mtx->int_part[row][1] = (s32)((c2 & 0xFFFF0000U) + ((c3 & 0xFFFF0000U) >> 16));
        out_mtx->frac_part[row][1] = (s32)((c2 << 16) + (c3 & 0xFFFFU));
    }
}

void Render_Routine_068(s32 parts_addr, s32 part_count) {
    BhFxAnimPart *parts = BhFx_ResolveAddr(parts_addr);
    u8 idx = 1;

    if (part_count != 1) {
        do {
            BhFxAnimPart *part = &parts[idx];
            s32 pos[3];
            u16 rot[3];
            s32 *mtx_out;

            pos[0] = (s32)(part->pos_x * BH_FX_FIXED16_SCALE);
            pos[1] = (s32)(part->pos_y * BH_FX_FIXED16_SCALE);
            pos[2] = (s32)(part->pos_z * BH_FX_FIXED16_SCALE);
            rot[0] = (u16)((u16)part->rot_y * BH_FX_ROT_SCALE_FACTOR);
            rot[1] = (u16)((u16)part->rot_z * BH_FX_ROT_SCALE_FACTOR);
            rot[2] = (u16)((u16)part->rot_x * BH_FX_ROT_SCALE_FACTOR);

            mtx_out = BhFx_ResolveAddr(gBhState_0024);
            gBhState_0024 += (s32)sizeof(BhFxRspMtx);

            Render_Routine_067(pos, rot, NULL, mtx_out);
            idx++;
        } while ((s32)idx != part_count);
    }
}

void Render_Routine_069(void *clip_ptr, void *part_ptr, s32 part_index) {
    BhFxAnimClip *clip = clip_ptr;
    BhFxAnimPart *part = part_ptr;

    if (part->frame_index < part->frame_count) {
        u8 track_idx = (u8)part_index;
        u16 keyframe_idx = (u16)(clip->tracks[track_idx].start_index + (u16)part->frame_index);
        const BhFxAnimKeyframe *kf = &clip->keyframes[keyframe_idx];

        part->target = *kf;
        part->elapsed_time = 0.0f;
        part->keyframe_end_time = (f32)kf->duration;
    }
}

s32 Render_Routine_070(void *clip_ptr, s32 parts_addr, s32 part_count, s32 asset_id, s32 advance_first) {
    BhFxAnimClip *clip = clip_ptr;
    BhFxAnimPart *parts = BhFx_ResolveAddr(parts_addr);
    u32 rom_base = BhFx_ExtractAddress(gRomAsset_0015);
    u32 rom_addr = ((u32)asset_id & BH_FX_ROM_OFFSET_MASK) + rom_base;
    u8 part_idx = 0;

    clip->asset_id = asset_id;
    BhFx_SubmitDma(&clip->total_keyframes, rom_addr, BH_FX_ANIM_HEADER_SIZE);
    BhFx_SubmitDma(clip->keyframes, rom_addr + BH_FX_ANIM_HEADER_SIZE,
                   (u32)clip->total_keyframes * (u32)sizeof(BhFxAnimKeyframe));

    if (part_count != 0) {
        do {
            BhFxAnimPart *part = &parts[part_idx];

            part->frame_index = 0;
            part->frame_count = (s32)clip->tracks[part_idx].frame_count;
            Render_Routine_069(clip, part, (s32)part_idx);
            if (advance_first != 0) {
                BhFx_SnapPartToTarget(part);
                part->frame_index++;
                Render_Routine_069(clip, part, (s32)part_idx);
            }
            part_idx++;
        } while ((s32)part_idx != part_count);
    }

    return asset_id;
}

void Render_Routine_071(void *clip_ptr, s32 parts_addr, s32 part_count, f32 dt) {
    BhFxAnimClip *clip = clip_ptr;
    BhFxAnimPart *parts = BhFx_ResolveAddr(parts_addr);
    u8 part_idx = 0;

    if (part_count != 0) {
        do {
            BhFxAnimPart *part = &parts[part_idx];

            if (part->frame_count != 0) {
                f32 alpha = dt / (part->keyframe_end_time - part->elapsed_time);

                part->rot_x = BhFx_LerpS16Angle(part->rot_x, part->target.rot_x, alpha);
                part->rot_y = BhFx_LerpS16Angle(part->rot_y, part->target.rot_y, alpha);
                part->rot_z = BhFx_LerpS16Angle(part->rot_z, part->target.rot_z, alpha);
                part->pos_x = BhFx_LerpF32(part->pos_x, part->target.pos_x, alpha);
                part->pos_y = BhFx_LerpF32(part->pos_y, part->target.pos_y, alpha);
                part->pos_z = BhFx_LerpF32(part->pos_z, part->target.pos_z, alpha);
                part->elapsed_time += dt;

                if (part->keyframe_end_time <= part->elapsed_time) {
                    s32 next_frame = part->frame_index + 1;

                    BhFx_SnapPartToTarget(part);
                    part->frame_index = next_frame;
                    if (next_frame == part->frame_count) {
                        part->frame_count = 0;
                        part->frame_index = 0;
                        if (part_idx == 0) {
                            clip->asset_id = 0;
                        }
                    } else {
                        Render_Routine_069(clip, part, (s32)part_idx);
                    }
                }
            }
            part_idx++;
        } while ((s32)part_idx != part_count);
    }
}
