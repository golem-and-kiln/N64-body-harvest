/* Dual-bank skeletal keyframe blending, tiled framebuffer extraction, and screen-transition swirl/wobble vertex effects. */
#include "game_api.h"
#include "render/framebuffer_fx_helpers.h"

STATIC_ASSERT(sizeof(BhAnimKeyframe) == 0x0E, "BhAnimKeyframe must be 14 bytes");
STATIC_ASSERT(sizeof(BhAnimChannel) == 0x40, "BhAnimChannel must be 64 bytes");
STATIC_ASSERT(offsetof(BhAnimBank, keyframe_count) == 0x08, "BhAnimBank.keyframe_count offset mismatch");
STATIC_ASSERT(offsetof(BhAnimBank, keyframes) == 0x50, "BhAnimBank.keyframes offset mismatch");
STATIC_ASSERT(offsetof(BhAnimBank, rom_offset) == 0xE50, "BhAnimBank.rom_offset offset mismatch");

static void *Render_HandleFromS32(s32 addr) {
    BhRenderHandle handle = { 0 };

    handle.addr = (uintptr_t)(u32)addr;
    return handle.ptr;
}

static u32 Render_AddrFromPtr(void *ptr) {
    BhRenderHandle handle = { 0 };

    handle.ptr = ptr;
    return (u32)handle.addr;
}

static void Render_SubmitAnimDma(void *ram_dst, u32 rom_src, u32 size) {
    BhRenderFnBridge bridge;

    bridge.void_fn = BhGraphics_SubmitCommand;
    bridge.submit_dma_fn(ram_dst, rom_src, size);
}

static void Render_LatchChannelPose(BhAnimChannel *channel) {
    channel->pos_x = (f32)channel->target.pos_x;
    channel->pos_y = (f32)channel->target.pos_y;
    channel->pos_z = (f32)channel->target.pos_z;
    channel->rot_x = channel->target.rot_x;
    channel->rot_y = channel->target.rot_y;
    channel->rot_z = channel->target.rot_z;
}

void Render_Routine_072(void *bank_ptr, s32 unused_arg) {
    BhAnimBank *bank = bank_ptr;

    (void)unused_arg;
    bank->rom_offset = 0;
}

void Render_Routine_073(void *bank_ptr, s32 channels_addr, s32 channel_count, s32 ticks) {
    BhAnimBank *bank = bank_ptr;
    void *channels_raw = Render_HandleFromS32(channels_addr);
    BhAnimChannel *channels = channels_raw;
    s32 ch_idx = 0;

    if (channel_count == 0) {
        return;
    }

    do {
        s32 rem_ticks = ticks;

        if (rem_ticks != 0) {
            BhAnimChannel *channel = &channels[ch_idx];

            while ((rem_ticks != 0) && (bank->rom_offset != 0)) {
                f32 dur = channel->duration;
                f32 rem_f = (f32)rem_ticks;

                if (rem_f < dur) {
                    rem_ticks = 0;
                    channel->duration = dur - rem_f;
                } else {
                    s32 next_frame = channel->frame_index + 1;

                    channel->frame_index = next_frame;
                    rem_ticks = (s32)(rem_f - dur);
                    if (next_frame == channel->frame_count) {
                        bank->rom_offset = 0;
                    } else {
                        Render_Routine_069(bank, channel, ch_idx & 0xFF);
                    }
                }
            }
        }
        ch_idx = (ch_idx + 1) & 0xFF;
    } while (channel_count != ch_idx);
}

void Render_Routine_074(void *key_a_ptr, void *key_b_ptr, f32 blend, void *out_key_ptr) {
    BhAnimKeyframe *key_a = key_a_ptr;
    BhAnimKeyframe *key_b = key_b_ptr;
    BhAnimKeyframe *out_key = out_key_ptr;
    f32 dur_val;

    out_key->rot_x = (s16)(s32)((f32)key_a->rot_x + ((f32)(key_b->rot_x - key_a->rot_x) * blend));
    out_key->rot_y = (s16)(s32)((f32)key_a->rot_y + ((f32)(key_b->rot_y - key_a->rot_y) * blend));
    out_key->rot_z = (s16)(s32)((f32)key_a->rot_z + ((f32)(key_b->rot_z - key_a->rot_z) * blend));
    out_key->pos_x = (s16)(s32)((f32)key_a->pos_x + ((f32)(key_b->pos_x - key_a->pos_x) * blend));
    out_key->pos_y = (s16)(s32)((f32)key_a->pos_y + ((f32)(key_b->pos_y - key_a->pos_y) * blend));
    out_key->pos_z = (s16)(s32)((f32)key_a->pos_z + ((f32)(key_b->pos_z - key_a->pos_z) * blend));

    dur_val = (f32)key_a->duration + ((f32)((s32)key_b->duration - (s32)key_a->duration) * blend);
    if ((dur_val < 0.0f) || (dur_val >= 4294967296.0f)) {
        out_key->duration = BH_ANIM_DURATION_INVALID;
    } else {
        out_key->duration = (u16)(u32)dur_val;
    }
}

void Render_Routine_075(void *bank_a_ptr, void *bank_b_ptr, void *channel_ptr, u8 track_idx, f32 blend) {
    BhAnimBank *bank_a = bank_a_ptr;
    BhAnimBank *bank_b = bank_b_ptr;
    BhAnimChannel *channel = channel_ptr;
    u32 idx_a = ((u32)bank_a->tracks[track_idx].start_keyframe + (u32)channel->frame_index) & 0xFFFFU;
    u32 idx_b = ((u32)bank_b->tracks[track_idx].start_keyframe + (u32)channel->frame_index) & 0xFFFFU;
    BhAnimKeyframe key_a = bank_a->keyframes[idx_a];
    BhAnimKeyframe key_b = bank_b->keyframes[idx_b];
    BhAnimKeyframe blended;

    Render_Routine_074(&key_a, &key_b, blend, &blended);

    channel->target = blended;
    channel->elapsed_time = 0.0f;
    channel->duration = (f32)blended.duration;
    channel->prev_rot_x = channel->rot_x;
    channel->prev_rot_y = channel->rot_y;
    channel->prev_rot_z = channel->rot_z;
    channel->prev_pos_x = (s16)(s32)channel->pos_x;
    channel->prev_pos_y = (s16)(s32)channel->pos_y;
    channel->prev_pos_z = (s16)(s32)channel->pos_z;
}

s32 Render_Routine_076(void *bank_a_ptr, void *bank_b_ptr, s32 channels_addr, s32 channel_count,
                       s32 rom_offset_a, s32 rom_offset_b, f32 blend, s32 advance_first) {
    BhAnimBank *bank_a = bank_a_ptr;
    BhAnimBank *bank_b = bank_b_ptr;
    void *channels_raw = Render_HandleFromS32(channels_addr);
    BhAnimChannel *channels = channels_raw;
    u32 rom_base = Render_AddrFromPtr(gRomAsset_0015);
    u32 rom_addr_a = ((u32)rom_offset_a & BH_ANIM_ROM_OFFSET_MASK) + rom_base;
    u32 rom_addr_b = ((u32)rom_offset_b & BH_ANIM_ROM_OFFSET_MASK) + rom_base;
    s32 ch_idx = 0;

    bank_a->rom_offset = rom_offset_a;
    Render_SubmitAnimDma(&bank_a->keyframe_count, rom_addr_a, BH_ANIM_BANK_HDR_BYTES);
    Render_SubmitAnimDma(bank_a->keyframes, rom_addr_a + BH_ANIM_BANK_HDR_BYTES,
                         bank_a->keyframe_count * (u32)sizeof(BhAnimKeyframe));

    bank_b->rom_offset = rom_offset_b;
    Render_SubmitAnimDma(&bank_b->keyframe_count, rom_addr_b, BH_ANIM_BANK_HDR_BYTES);
    Render_SubmitAnimDma(bank_b->keyframes, rom_addr_b + BH_ANIM_BANK_HDR_BYTES,
                         bank_b->keyframe_count * (u32)sizeof(BhAnimKeyframe));

    if (channel_count != 0) {
        do {
            BhAnimChannel *channel = &channels[ch_idx];

            channel->frame_index = 0;
            channel->frame_count = (s32)bank_a->tracks[ch_idx].frame_count;
            Render_Routine_075(bank_a, bank_b, channel, (u8)(ch_idx & 0xFF), blend);

            if (advance_first != 0) {
                Render_LatchChannelPose(channel);
                channel->frame_index = channel->frame_index + 1;
                Render_Routine_075(bank_a, bank_b, channel, (u8)(ch_idx & 0xFF), blend);
            }
            ch_idx = (ch_idx + 1) & 0xFF;
        } while (channel_count != ch_idx);
    }

    return rom_offset_a;
}

void Render_Routine_077(void *bank_a_ptr, void *bank_b_ptr, s32 channels_addr, s32 channel_count,
                        f32 blend, f32 dt) {
    BhAnimBank *bank_a = bank_a_ptr;
    BhAnimBank *bank_b = bank_b_ptr;
    void *channels_raw = Render_HandleFromS32(channels_addr);
    BhAnimChannel *channels = channels_raw;
    s32 ch_idx = 0;

    if (channel_count == 0) {
        return;
    }

    do {
        BhAnimChannel *channel = &channels[ch_idx];

        if (channel->frame_count != 0) {
            f32 elapsed = channel->elapsed_time;
            f32 dur = channel->duration;
            f32 alpha = dt / (dur - elapsed);
            s16 start_rx = channel->rot_x;
            s16 start_ry = channel->rot_y;
            s16 start_rz = channel->rot_z;
            f32 start_px = channel->pos_x;
            f32 start_py = channel->pos_y;
            f32 start_pz = channel->pos_z;

            channel->rot_x = (s16)(s32)(((f32)(channel->target.rot_x - start_rx) * alpha) + (f32)start_rx);
            channel->rot_y = (s16)(s32)(((f32)(channel->target.rot_y - start_ry) * alpha) + (f32)start_ry);
            channel->rot_z = (s16)(s32)(((f32)(channel->target.rot_z - start_rz) * alpha) + (f32)start_rz);
            channel->pos_x = (((f32)channel->target.pos_x - start_px) * alpha) + start_px;
            channel->elapsed_time = elapsed + dt;
            channel->pos_y = (((f32)channel->target.pos_y - start_py) * alpha) + start_py;
            channel->pos_z = (((f32)channel->target.pos_z - start_pz) * alpha) + start_pz;

            if (dur <= channel->elapsed_time) {
                s32 next_frame = channel->frame_index + 1;

                channel->frame_index = next_frame;
                Render_LatchChannelPose(channel);
                if (next_frame == channel->frame_count) {
                    channel->frame_count = 0;
                    channel->frame_index = 0;
                    if (ch_idx == 0) {
                        bank_b->rom_offset = 0;
                        bank_a->rom_offset = 0;
                    }
                } else {
                    Render_Routine_075(bank_a, bank_b, channel, (u8)(ch_idx & 0xFF), blend);
                }
            }
        }
        ch_idx = (ch_idx + 1) & 0xFF;
    } while (channel_count != ch_idx);
}

void Render_Routine_078(void *bank_a_ptr, void *bank_b_ptr, s32 channels_addr, s32 channel_count,
                        s32 ticks, f32 blend) {
    BhAnimBank *bank_a = bank_a_ptr;
    BhAnimBank *bank_b = bank_b_ptr;
    void *channels_raw = Render_HandleFromS32(channels_addr);
    BhAnimChannel *channels = channels_raw;
    s32 ch_idx = 0;

    if (channel_count == 0) {
        return;
    }

    do {
        s32 rem_ticks = ticks;

        if (rem_ticks != 0) {
            BhAnimChannel *channel = &channels[ch_idx];

            while ((rem_ticks != 0) && (bank_a->rom_offset != 0)) {
                f32 dur = channel->duration;
                f32 rem_f = (f32)rem_ticks;

                if (rem_f < dur) {
                    rem_ticks = 0;
                    channel->duration = dur - rem_f;
                } else {
                    s32 next_frame = channel->frame_index + 1;

                    channel->frame_index = next_frame;
                    rem_ticks = (s32)(rem_f - dur);
                    if (next_frame == channel->frame_count) {
                        bank_b->rom_offset = 0;
                        bank_a->rom_offset = 0;
                    } else {
                        Render_Routine_075(bank_a, bank_b, channel, (u8)(ch_idx & 0xFF), blend);
                    }
                }
            }
        }
        ch_idx = (ch_idx + 1) & 0xFF;
    } while (channel_count != ch_idx);
}

void Render_Routine_079(s16 *fb_src, void *tile_dst) {
    s16 *dst = tile_dst;
    s32 tile_row;

    for (tile_row = 0; tile_row < BH_FB_TILE_ROWS; tile_row++) {
        s32 tile_col;

        for (tile_col = 0; tile_col < BH_FB_TILE_COLS; tile_col++) {
            s32 y;

            for (y = 0; y < BH_FB_TILE_HEIGHT; y++) {
                s32 src_y = (tile_row * BH_FB_TILE_HEIGHT) + y;
                s32 src_x = tile_col * BH_FB_TILE_WIDTH;
                const s16 *row_ptr = &fb_src[(src_y * BH_FB_WIDTH) + src_x];
                s32 x;

                for (x = 0; x < BH_FB_TILE_WIDTH; x++) {
                    *dst++ = row_ptr[x];
                }
            }
        }
    }
}

/*
 * Matches void(void) signature in bh_prototypes.h; MIPS callers pass (src_words, dst_words)
 * to copy one full 320x240 16-bit framebuffer (0x9600 32-bit words = 153600 bytes).
 */
void BhMemory_CopyFramebufferWords(void) {
    return;
}

void Render_Routine_080(s16 col, s16 row, s16 corner_dx, s16 corner_dy) {
    s16 x = gBhState_0253;
    s16 y = gBhState_0254;
    s32 r_sq = (x * x) + (y * y);
    s32 half_diag_sq = ((gBhState_0259 * gBhState_0259) + (gBhState_0260 * gBhState_0260)) / 4;
    s32 swirl_raw = ((gBhState_0252 * 2 * (half_diag_sq - r_sq)) + (gBhState_0252 * r_sq)) /
                    BH_RENDER_FX_SWIRL_DIVISOR;
    u16 angle = (u16)(swirl_raw & 0xFFFF);
    s16 cos_1 = coss(angle);
    s16 sin_1 = sins(angle);
    s32 rot_x = (s32)((((f64)(f32)sin_1 / BH_RENDER_FX_TRIG_UNIT) * (f64)y) +
                      (((f64)(f32)cos_1 / BH_RENDER_FX_TRIG_UNIT) * (f64)x));
    s16 sin_2 = sins(angle);
    s16 cos_2 = coss(angle);
    f32 scale;
    s32 rot_y;

    (void)col;
    (void)row;
    (void)corner_dx;
    (void)corner_dy;

    if (swirl_raw >= BH_RENDER_FX_SWIRL_CAP) {
        swirl_raw = BH_RENDER_FX_SWIRL_MAX;
    }

    scale = (f32)((BH_RENDER_FX_SCALE_MAX - (f64)(f32)swirl_raw) / BH_RENDER_FX_SCALE_MAX);
    gBhState_0253 = (s16)(s32)((f32)rot_x * scale);
    rot_y = (s32)((((f64)(f32)cos_2 / BH_RENDER_FX_TRIG_UNIT) * (f64)y) +
                  (-((f64)(f32)sin_2 / BH_RENDER_FX_TRIG_UNIT) * (f64)x));
    gBhState_0254 = (s16)(s32)((f32)rot_y * scale);
}

void Render_Routine_081(s16 col, s16 row, s16 corner_dx, s16 corner_dy) {
    s16 step = gBhState_0252;
    s16 cos_spin = coss((u16)(((u32)(s32)step << BH_RENDER_FX_SPIN_SHIFT) & 0xFFFFU));
    s16 sin_wobble = sins((u16)((step * BH_RENDER_FX_WOBBLE_MUL) & 0xFFFF));
    f64 radius = (f64)(step / BH_RENDER_FX_WOBBLE_DIVISOR);
    s16 cos_wobble;

    (void)col;
    (void)row;
    (void)corner_dx;
    (void)corner_dy;

    gBhState_0253 = (s16)(s32)((((f64)(f32)sin_wobble / BH_RENDER_FX_TRIG_UNIT) * radius) +
                               ((f64)gBhState_0253 * ((f64)(f32)cos_spin / BH_RENDER_FX_TRIG_UNIT)));
    cos_wobble = coss((u16)((step * BH_RENDER_FX_WOBBLE_MUL) & 0xFFFF));
    gBhState_0254 = (s16)(s32)((f64)gBhState_0254 +
                               (radius * ((f64)(f32)cos_wobble / BH_RENDER_FX_TRIG_UNIT)));
    gBhState_0255 = (s16)(step * -2);
}
