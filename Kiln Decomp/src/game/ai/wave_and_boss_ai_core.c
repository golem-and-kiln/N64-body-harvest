/* Arena collision box containment/vehicle push-out, string/number helpers, and stretchy banner/fade display list rendering. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_core.h"

STATIC_ASSERT(sizeof(BhWaveGfxCmd) == 0x08, "BhWaveGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhWaveCollisionBox) == 0x30, "BhWaveCollisionBox must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWaveBoxHitSlot) == 0x30, "BhWaveBoxHitSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWaveVehicleSlot) == 0x5C, "BhWaveVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWaveVehicleTypeInfo) == 0x70, "BhWaveVehicleTypeInfo must be 0x70 bytes");

/* Converts a 32-bit guest/segment address to a generic pointer without a pointer cast. */
static void *BhWave_AddrToPtr(u32 addr) {
    BhWaveAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer to a 32-bit address word without a pointer cast. */
static u32 BhWave_PtrToAddr(const void *ptr) {
    BhWaveAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void BhWave_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhWave_AddrToPtr(gBhState_0023);
    BhWaveGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWaveGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Checks whether a 16-bit integer world coordinate lies inside an arena collision box. */
static s32 BhWave_PointInBox(const BhWaveCollisionBox *box, s16 pos_x, s16 pos_y, s16 pos_z) {
    s32 center_x = box->pos_x_fixed >> 16;
    s32 center_y = box->pos_y_fixed >> 16;
    s32 center_z = box->pos_z_fixed >> 16;

    if ((pos_x < (center_x - box->half_x)) || (pos_x > (center_x + box->half_x))) {
        return FALSE;
    }
    if ((pos_y < (center_y - box->half_y)) || (pos_y > (center_y + box->half_y))) {
        return FALSE;
    }
    if ((pos_z < (center_z - box->half_z)) || (pos_z > (center_z + box->half_z))) {
        return FALSE;
    }
    return TRUE;
}

/* Invokes a collision box's vehicle callback if a non-null handler address is registered. */
static void BhWave_InvokeBoxCollideCb(const BhWaveCollisionBox *box, s16 *vehicle_s16, s16 box_idx) {
    if (box->collide_cb_addr != 0U) {
        BhWaveAddrConv conv = { 0 };

        conv.addr = (uintptr_t)box->collide_cb_addr;
        conv.collide_fn(vehicle_s16, box_idx);
    }
}

/* Resolves vehicle-vs-box collision when not floor-clamped, using face overlap or corner checks. */
static void BhWave_ResolveBoxContact(
    const BhWaveCollisionBox *box,
    BhWaveVehicleSlot *vehicle,
    s16 *vehicle_s16,
    s16 box_idx,
    s16 box_x,
    s16 box_z,
    s16 box_top_y,
    s16 step_height,
    s32 hit_face,
    s16 pen_neg_z,
    s16 pen_pos_z,
    s16 pen_pos_x,
    s16 pen_neg_x
) {
    static const BhWaveCornerProbe corner_probes[BH_WAVE_CORNER_CHECK_COUNT] = {
        {  1,  1,  BH_WAVE_CORNER_PUSH_STEP,  BH_WAVE_CORNER_PUSH_STEP },
        {  1, -1,  BH_WAVE_CORNER_PUSH_STEP, -BH_WAVE_CORNER_PUSH_STEP },
        { -1,  1, -BH_WAVE_CORNER_PUSH_STEP,  BH_WAVE_CORNER_PUSH_STEP },
        { -1, -1, -BH_WAVE_CORNER_PUSH_STEP, -BH_WAVE_CORNER_PUSH_STEP }
    };
    s32 response = BH_WAVE_RESP_NONE;
    s16 push_x = 0;
    s16 push_z = 0;
    s16 final_push_x = 0;
    s16 final_push_z = 0;

    switch (hit_face) {
    case BH_WAVE_FACE_NEG_Z:
        push_x = 0;
        push_z = pen_neg_z;
        break;
    case BH_WAVE_FACE_POS_Z:
        push_x = 0;
        push_z = (s16)(-pen_pos_z);
        break;
    case BH_WAVE_FACE_POS_X:
        push_x = (s16)(-pen_pos_x);
        push_z = 0;
        break;
    case BH_WAVE_FACE_NEG_X:
        push_x = pen_neg_x;
        push_z = 0;
        break;
    default:
        break;
    }

    if (hit_face > BH_WAVE_FACE_NONE) {
        if ((box_top_y - vehicle->pos_y) < step_height) {
            response = BH_WAVE_RESP_STEP_UP;
        } else {
            response = BH_WAVE_RESP_PUSH_OUT;
            final_push_x = push_x;
            final_push_z = push_z;
        }
    } else {
        s32 corner_idx;

        for (corner_idx = 0; corner_idx < BH_WAVE_CORNER_CHECK_COUNT; corner_idx++) {
            s16 probe_x = (s16)(box_x + (corner_probes[corner_idx].sign_x * box->half_x));
            s16 probe_z = (s16)(box_z + (corner_probes[corner_idx].sign_z * box->half_z));

            if (VehiclePhysics_076(probe_x, probe_z) != 0) {
                if ((box_top_y - vehicle->pos_y) < step_height) {
                    response = BH_WAVE_RESP_STEP_UP;
                } else {
                    response = BH_WAVE_RESP_PUSH_OUT;
                    final_push_x = corner_probes[corner_idx].push_x;
                    final_push_z = corner_probes[corner_idx].push_z;
                }
            }
        }
    }

    switch (response) {
    case BH_WAVE_RESP_NONE:
        break;
    case BH_WAVE_RESP_STEP_UP:
        AlienHarvesters_113(vehicle_s16, (f32)box_top_y);
        vehicle->vel_y = 0.0f;
        AlienHarvesters_108(vehicle_s16, (f32)((f64)box->vel_x_fixed / BH_WAVE_FIXED_16_SCALE));
        AlienHarvesters_110(vehicle_s16, (f32)((f64)box->vel_z_fixed / BH_WAVE_FIXED_16_SCALE));
        BhWave_InvokeBoxCollideCb(box, vehicle_s16, box_idx);
        break;
    case BH_WAVE_RESP_PUSH_OUT:
        AlienHarvesters_111(vehicle_s16, 0.0f);
        AlienHarvesters_108(vehicle_s16, (f32)final_push_x);
        AlienHarvesters_110(vehicle_s16, (f32)final_push_z);
        BhWave_InvokeBoxCollideCb(box, vehicle_s16, box_idx);
        break;
    case BH_WAVE_RESP_CALLBACK_ONLY:
        BhWave_InvokeBoxCollideCb(box, vehicle_s16, box_idx);
        break;
    default:
        break;
    }
}

/* Emits the 7-command RDP texture load sequence for a single 16x16 IA16 glyph. */
static void BhWave_EmitGlyphLoadList(u32 tex_addr) {
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETTIMG_IA16, tex_addr & BH_WAVE_PHYS_ADDR_MASK);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETTILE_LOAD, BH_WAVE_RDP_SETTILE_LOAD_W1);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_LOADSYNC, 0U);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_LOADBLOCK, BH_WAVE_RDP_LOADBLOCK_16X16);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_PIPESYNC, 0U);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETTILE_DRAW, 0U);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETTILESIZE, BH_WAVE_RDP_SETTILESIZE_16X16);
}

/* Packs an RGBA tuple into a 32-bit RDP primitive color word. */
static u32 BhWave_PackRgba(u8 red, u8 green, u8 blue, u8 alpha) {
    return ((u32)red << 24) | ((u32)green << 16) | ((u32)blue << 8) | (u32)alpha;
}

/* Emits primitive color and a scaled textured rectangle for a glyph or stretch slice. */
static void BhWave_EmitTextRect(
    u32 prim_rgba,
    s32 x_lo,
    s32 y_lo,
    s32 x_hi,
    s32 y_hi,
    s32 tex_w,
    s32 tex_h
) {
    s32 dsdx = (s32)((1.0f / ((f32)tex_w / BH_WAVE_TEX_REF_DIM_F)) * BH_WAVE_TEX_STEP_FIXED_SCALE);
    s32 dtdy = (s32)((1.0f / ((f32)tex_h / BH_WAVE_TEX_REF_DIM_F)) * BH_WAVE_TEX_STEP_FIXED_SCALE);
    u32 rect_w0 = BH_WAVE_RDP_CMD_TEXRECT |
                  ((((u32)(x_hi * 4)) & BH_WAVE_RDP_COORD_MASK) << 12) |
                  (((u32)(y_hi * 4)) & BH_WAVE_RDP_COORD_MASK);
    u32 rect_w1 = ((((u32)(x_lo * 4)) & BH_WAVE_RDP_COORD_MASK) << 12) |
                  (((u32)(y_lo * 4)) & BH_WAVE_RDP_COORD_MASK);
    u32 step_w1 = (((u32)dsdx) << 16) | (((u32)dtdy) & 0xFFFFU);

    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETPRIMCOLOR, prim_rgba);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_PIPESYNC, 0U);
    BhWave_EmitGfxCmd(rect_w0, rect_w1);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_RDPHALF_1, 0U);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_RDPHALF_2, step_w1);
}

/* Advances the global rainbow cycle counter and writes the next RGB/alpha color sample. */
static void BhWave_CycleRainbowColorImpl(u8 *rgba_out, s32 step_delta) {
    s32 phase = gArenaWork_0745 % BH_WAVE_RAINBOW_PERIOD;

    if (phase < BH_WAVE_RAINBOW_SEG_1) {
        rgba_out[2] = (u8)BH_WAVE_RAINBOW_MIN_CHANNEL;
        rgba_out[1] = (u8)(phase + BH_WAVE_RAINBOW_MIN_CHANNEL);
        rgba_out[0] = (u8)(BH_WAVE_RAINBOW_PEAK_OFFSET - phase);
    } else if (phase < BH_WAVE_RAINBOW_SEG_2) {
        rgba_out[3] = (u8)(phase + BH_WAVE_RAINBOW_SEG2_LOW);
        rgba_out[0] = (u8)BH_WAVE_RAINBOW_MIN_CHANNEL;
        rgba_out[1] = (u8)(BH_WAVE_RAINBOW_SEG2_HIGH - phase);
    } else {
        rgba_out[1] = (u8)BH_WAVE_RAINBOW_MIN_CHANNEL;
        rgba_out[3] = (u8)(BH_WAVE_RAINBOW_SEG3_HIGH - phase);
        rgba_out[0] = (u8)(phase - BH_WAVE_RAINBOW_FALLOFF_BASE);
    }

    gArenaWork_0745 += step_delta;
}

/* Pulses an RGB color toward white using a cosine wave and advances gGameData_0302. */
static void BhWave_PulseColorTowardWhiteImpl(const u8 *base_rgba, u8 *out_rgba, s32 phase_step) {
    u16 angle = (u16)(gGameData_0302 * BH_WAVE_PULSE_ANGLE_SCALE);
    f64 cos_norm = (f64)(f32)coss(angle) / BH_WAVE_TRIG_SCALE;
    f32 blend;
    s32 channel;

    if (cos_norm >= 0.0) {
        blend = (f32)((f64)(f32)coss(angle) / BH_WAVE_TRIG_SCALE);
    } else {
        blend = (f32)(-((f64)(f32)coss(angle) / BH_WAVE_TRIG_SCALE));
    }

    for (channel = 0; channel < BH_WAVE_RGB_CHANNELS; channel++) {
        u8 base_val = base_rgba[channel];
        f32 delta = (f32)(BH_WAVE_COLOR_CHANNEL_MAX - base_val) * blend;

        out_rgba[channel] = (u8)((s32)delta + (s32)base_val);
    }

    gGameData_0302 += (u32)phase_step;
}

/* Draws a horizontally centered string with optional per-slice vertical stretch and rainbow cycling. */
static s32 BhWave_DrawStretchyWordImpl(
    const u8 *text,
    s32 char_width,
    s32 char_height,
    s32 pos_y,
    const u8 *base_rgba,
    s32 stretch_enabled,
    s32 reset_stretch,
    u8 flags
) {
    void *stretch_raw = &gArenaWork_0747;
    s32 *stretch = stretch_raw;
    u8 local_rgba[4] = { 0U, 0U, 0U, 0xFFU };
    s32 done_flag = 1;
    s32 shrink_out = ((u32)flags & BH_WAVE_TEXT_FLAG_SHRINK_OUT) != 0U;
    s32 solid_slice = ((u32)flags & BH_WAVE_TEXT_FLAG_SOLID_SLICE) != 0U;
    s32 wave_per_char = ((u32)flags & BH_WAVE_TEXT_FLAG_WAVE_PER_CHAR) != 0U;
    s32 pulse_color = ((u32)flags & BH_WAVE_TEXT_FLAG_PULSE_COLOR) != 0U;
    s32 total_width = 0;
    s32 char_count = 0;
    s32 cursor_x;
    s32 char_idx;
    s32 stretch_val = 0;

    if (reset_stretch != 0) {
        s32 init_val = shrink_out ? BH_WAVE_STRETCH_MAX_PCT : 0;
        s32 i;

        gArenaWork_0746 = init_val;
        for (i = 0; i < BH_WAVE_STRETCH_ARRAY_LEN; i++) {
            stretch[i] = init_val;
        }
    }

    if (stretch_enabled != 0) {
        s32 i;

        for (i = BH_WAVE_STRETCH_ARRAY_LEN - 2; i >= 0; i--) {
            stretch[i + 1] = stretch[i];
        }
        stretch[0] = gArenaWork_0746;
    }

    if (pulse_color) {
        BhWave_PulseColorTowardWhiteImpl(base_rgba, local_rgba, BH_WAVE_COLOR_STEP_5);
    }

    if (text[0] != 0U) {
        u8 ch = text[0];

        do {
            total_width += char_width + BH_WAVE_STRETCH_CHAR_ADV_PAD;
            if ((ch == BH_WAVE_GLYPH_NARROW_LOWER_I) ||
                (ch == BH_WAVE_GLYPH_NARROW_UPPER_I) ||
                (ch == BH_WAVE_GLYPH_NARROW_ONE)) {
                total_width -= char_width >> 1;
            }
            char_count = (char_count + 1) & 0xFF;
            ch = text[char_count];
        } while (ch != 0U);
    }

    cursor_x = (gBhState_0308 / 2) - (total_width >> 1);

    for (char_idx = 0; char_idx < char_count; char_idx++) {
        u8 ch = text[char_idx];

        if (WaveAnd_008(ch) == 0) {
            cursor_x += char_width + BH_WAVE_STRETCH_CHAR_ADV_PAD;
            continue;
        }

        if ((ch == BH_WAVE_GLYPH_NARROW_LOWER_I) ||
            (ch == BH_WAVE_GLYPH_NARROW_UPPER_I) ||
            (ch == BH_WAVE_GLYPH_NARROW_ONE)) {
            cursor_x -= char_width >> 1;
        }

        if (stretch_enabled != 0) {
            s32 half_width = char_width >> 1;
            s32 center_x = cursor_x + half_width;
            s32 base_stretch_idx = char_idx * 2;
            s32 slice_idx;
            s32 array_idx = base_stretch_idx + BH_WAVE_STRETCH_SLICE_COUNT;
            s32 target_pct = shrink_out ? 0 : BH_WAVE_STRETCH_MAX_PCT;

            for (slice_idx = BH_WAVE_STRETCH_SLICE_COUNT; slice_idx >= 0; slice_idx--, array_idx--) {
                s32 slice_half_w;
                s32 draw_stretch;
                u32 prim_rgba;

                if (array_idx >= BH_WAVE_STRETCH_ARRAY_LEN) {
                    osSyncPrintf("*** DrawStretchyWord() needs a bigger stretch array!! (see John G) ***\n");
                } else {
                    stretch_val = wave_per_char ? stretch[base_stretch_idx + slice_idx] : stretch[slice_idx];

                    if (shrink_out &&
                        wave_per_char &&
                        (stretch_val == BH_WAVE_STRETCH_SFX_PCT) &&
                        (slice_idx == BH_WAVE_STRETCH_SFX_SLICE)) {
                        Audio_Routine_059(BH_WAVE_STRETCH_SFX_ID);
                    }

                    if (stretch_val != target_pct) {
                        done_flag = 0;
                    }
                }

                slice_half_w = half_width - (s32)(((f32)stretch_val / (f32)BH_WAVE_STRETCH_MAX_PCT) * (f32)half_width);
                if (slice_half_w <= 0) {
                    slice_half_w = 1;
                }

                if (stretch_val == target_pct) {
                    prim_rgba = BhWave_PackRgba(base_rgba[0], base_rgba[1], base_rgba[2], (u8)BH_WAVE_COLOR_CHANNEL_MAX);
                } else if (solid_slice) {
                    prim_rgba = BhWave_PackRgba(base_rgba[0], base_rgba[1], base_rgba[2], (u8)BH_WAVE_COLOR_CHANNEL_MAX);
                } else {
                    u8 slice_alpha;

                    BhWave_CycleRainbowColorImpl(local_rgba, BH_WAVE_COLOR_STEP_5);
                    slice_alpha = (u8)(s32)(((f32)(BH_WAVE_STRETCH_SLICE_COUNT - slice_idx) /
                                             (f32)BH_WAVE_STRETCH_SLICE_COUNT) *
                                            (f32)BH_WAVE_COLOR_CHANNEL_MAX);
                    prim_rgba = BhWave_PackRgba(local_rgba[0], local_rgba[1], local_rgba[2], slice_alpha);
                }

                draw_stretch = solid_slice ? 0 : stretch_val;
                BhWave_EmitTextRect(
                    prim_rgba,
                    center_x - slice_half_w,
                    pos_y - draw_stretch,
                    center_x + slice_half_w,
                    (pos_y + char_height) + draw_stretch,
                    slice_half_w * 2,
                    (draw_stretch * 2) + char_height
                );
            }
        } else {
            u32 prim_rgba;

            if (pulse_color) {
                prim_rgba = BhWave_PackRgba(local_rgba[0], local_rgba[1], local_rgba[2], (u8)BH_WAVE_COLOR_CHANNEL_MAX);
            } else {
                prim_rgba = BhWave_PackRgba(base_rgba[0], base_rgba[1], base_rgba[2], (u8)BH_WAVE_COLOR_CHANNEL_MAX);
            }

            BhWave_EmitTextRect(
                prim_rgba,
                cursor_x,
                pos_y,
                cursor_x + char_width,
                pos_y + char_height,
                char_width,
                char_height
            );
        }

        cursor_x += char_width + BH_WAVE_STRETCH_CHAR_ADV_PAD;
    }

    if (stretch_enabled != 0) {
        if (shrink_out) {
            s32 next_pct = gArenaWork_0746 - BH_WAVE_STRETCH_STEP_PCT;

            gArenaWork_0746 = (next_pct < 0) ? 0 : next_pct;
        } else {
            s32 next_pct = gArenaWork_0746 + BH_WAVE_STRETCH_STEP_PCT;

            gArenaWork_0746 = (next_pct > BH_WAVE_STRETCH_MAX_PCT) ? BH_WAVE_STRETCH_MAX_PCT : next_pct;
        }
    }

    return done_flag;
}

s32 WaveAnd_001(s16 pos_x, s16 pos_y, s16 pos_z) {
    void *tail_raw = &gArenaWork_0743;
    const BhWaveCollisionBox *box = tail_raw;
    s32 box_idx;

    for (box_idx = BH_WAVE_COLLISION_BOX_COUNT; box_idx >= 1; box_idx--, box--) {
        if ((box->box_type != BH_WAVE_BOX_TYPE_INACTIVE) &&
            BhWave_PointInBox(box, pos_x, pos_y, pos_z)) {
            return box_idx;
        }
    }

    return -1;
}

s32 WaveAnd_002(s16 pos_x, s16 pos_y, s16 pos_z) {
    void *tail_raw = &gArenaWork_0743;
    const BhWaveCollisionBox *box = tail_raw;
    s32 box_idx;

    for (box_idx = BH_WAVE_COLLISION_BOX_COUNT; box_idx >= 1; box_idx--, box--) {
        if ((box->box_type != BH_WAVE_BOX_TYPE_INACTIVE) &&
            BhWave_PointInBox(box, pos_x, pos_y, pos_z) &&
            (box->hit_cb_addr != 0U)) {
            return box_idx;
        }
    }

    return -1;
}

void WaveAnd_003(s32 unused_a, s16 unused_b) {
    (void)unused_a;
    (void)unused_b;
}

void WaveAnd_004(s16 box_idx, s16 *target_ptr) {
    void *slots_raw = &gArenaWork_0740;
    const BhWaveBoxHitSlot *hit_slots = slots_raw;
    u32 cb_addr = hit_slots[box_idx].hit_cb_addr;

    if (cb_addr != 0U) {
        BhWaveAddrConv conv = { 0 };

        conv.addr = (uintptr_t)cb_addr;
        conv.hit_fn(target_ptr, box_idx);
    }
}

void WaveAnd_005(void) {
    void *active_raw = &gArenaWork_0535;
    const u8 *active_indices = active_raw;
    void *vehicles_raw = &gBhState_0011;
    BhWaveVehicleSlot *vehicles = vehicles_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWaveVehicleTypeInfo *vehicle_types = vtypes_raw;
    void *box_tail_raw = &gArenaWork_0743;
    const BhWaveCollisionBox *box_tail = box_tail_raw;
    void *x_tail_raw = &gArenaWork_0662;
    const f32 *x_off_tail = x_tail_raw;
    void *z_tail_raw = &gArenaWork_0665;
    const f32 *z_off_tail = z_tail_raw;
    s32 active_idx;

    gArenaWork_0031 &= ~(BH_WAVE_ARENA_FLAG_24 | BH_WAVE_ARENA_FLAG_23);
    if (gArenaWork_0543 == 0) {
        return;
    }

    for (active_idx = (s32)gArenaWork_0543 - 1; active_idx >= 0; active_idx--) {
        BhWaveVehicleSlot *vehicle = &vehicles[active_indices[active_idx]];
        void *vehicle_raw = vehicle;
        s16 *vehicle_s16 = vehicle_raw;
        const BhWaveVehicleTypeInfo *vtype;
        const BhWaveCollisionBox *box;
        s32 computed_footprint;
        s32 box_idx;

        if ((gBhState_0004 == BH_WAVE_ERA_2) && (vehicle->type_id == BH_WAVE_VEHICLE_TYPE_5)) {
            continue;
        }

        vtype = &vehicle_types[vehicle->type_id];
        computed_footprint = 0;
        box = box_tail;

        for (box_idx = BH_WAVE_COLLISION_BOX_COUNT; box_idx >= 1; box_idx--, box--) {
            s16 box_x;
            s16 box_y;
            s16 box_z;
            s16 half_x;
            s16 half_z;
            s16 half_y;
            s16 max_half;
            s32 broad_range;
            s32 dx;
            s32 dz;
            s32 box_top_y;
            s32 box_bot_y;
            s16 min_x;
            s16 max_x;
            s16 min_z;
            s16 max_z;
            const f32 *x_off;
            const f32 *z_off;
            s32 corner;
            s16 pen_pos_z;
            s16 pen_neg_z;
            s16 pen_pos_x;
            s16 pen_neg_x;
            s32 hit_face;
            s16 step_height;

            if ((box->box_type == BH_WAVE_BOX_TYPE_INACTIVE) ||
                (box->box_type >= BH_WAVE_BOX_TYPE_MAX_ACTIVE)) {
                continue;
            }

            box_x = (s16)(box->pos_x_fixed >> 16);
            box_y = (s16)(box->pos_y_fixed >> 16);
            box_z = (s16)(box->pos_z_fixed >> 16);
            half_x = box->half_x;
            half_z = box->half_z;
            half_y = box->half_y;

            max_half = (half_z < half_x) ? half_x : half_z;
            broad_range = max_half + vtype->radius_xz + BH_WAVE_BROAD_PHASE_MARGIN;

            dx = vehicle->pos_x - box_x;
            if (dx < 0) {
                dx = -dx;
            }
            if (dx >= broad_range) {
                continue;
            }

            dz = vehicle->pos_z - box_z;
            if (dz < 0) {
                dz = -dz;
            }
            if (dz >= broad_range) {
                continue;
            }

            box_top_y = box_y + half_y;
            box_bot_y = box_y - half_y;
            if (((vtype->height + vehicle->pos_y) < box_bot_y) || (vehicle->pos_y > box_top_y)) {
                continue;
            }

            hit_face = BH_WAVE_FACE_NONE;
            if (computed_footprint == 0) {
                computed_footprint = 1;
                VehiclePhysics_074(vehicle_s16);
            }

            min_z = BH_WAVE_AABB_SENTINEL_MAX;
            max_z = BH_WAVE_AABB_SENTINEL_MIN;
            max_x = BH_WAVE_AABB_SENTINEL_MIN;
            min_x = BH_WAVE_AABB_SENTINEL_MAX;
            x_off = x_off_tail;
            z_off = z_off_tail;

            for (corner = 0; corner < BH_WAVE_FOOTPRINT_CORNER_COUNT; corner++, x_off--, z_off--) {
                f32 world_x = *x_off + vehicle->pos_x_f;
                f32 world_z = *z_off + vehicle->pos_z_f;

                if ((f32)max_x < world_x) {
                    max_x = (s16)(s32)world_x;
                }
                if (world_x < (f32)min_x) {
                    min_x = (s16)(s32)world_x;
                }
                if (world_z < (f32)min_z) {
                    min_z = (s16)(s32)world_z;
                }
                if ((f32)max_z < world_z) {
                    max_z = (s16)(s32)world_z;
                }
            }

            pen_pos_z = (s16)((max_z - box_z) + half_z);
            pen_neg_z = (s16)(-((min_z - box_z) - half_z));
            pen_pos_x = (s16)((max_x - box_x) + half_x);
            pen_neg_x = (s16)(-((min_x - box_x) - half_x));

            if ((pen_neg_z > 0) && (pen_pos_x > 0) && (pen_pos_z > 0) && (pen_neg_x > 0)) {
                s16 best_pen = BH_WAVE_AABB_SENTINEL_MAX;

                if (pen_neg_z < BH_WAVE_AABB_SENTINEL_MAX) {
                    best_pen = pen_neg_z;
                    hit_face = BH_WAVE_FACE_NEG_Z;
                }
                if (pen_pos_z < best_pen) {
                    best_pen = pen_pos_z;
                    hit_face = BH_WAVE_FACE_POS_Z;
                }
                if (pen_pos_x < best_pen) {
                    best_pen = pen_pos_x;
                    hit_face = BH_WAVE_FACE_POS_X;
                }
                if (pen_neg_x < best_pen) {
                    hit_face = BH_WAVE_FACE_NEG_X;
                }
            }

            if ((hit_face > BH_WAVE_FACE_NONE) && (box->box_type == BH_WAVE_BOX_TYPE_FLOOR_CLAMP)) {
                osSyncPrintf("Hit floor\n");
                AlienHarvesters_113(vehicle_s16, (f32)box_top_y);
                vehicle->vel_y = 0.0f;
                BhWave_InvokeBoxCollideCb(box, vehicle_s16, (s16)box_idx);
                return;
            }

            step_height = (s16)(vtype->height >> 1);
            BhWave_ResolveBoxContact(
                box,
                vehicle,
                vehicle_s16,
                (s16)box_idx,
                box_x,
                box_z,
                (s16)box_top_y,
                step_height,
                hit_face,
                pen_neg_z,
                pen_pos_z,
                pen_pos_x,
                pen_neg_x
            );
        }
    }
}

void WaveAnd_006(s32 value, u8 *out_buf) {
    s16 num_digits = 0;
    s32 remaining = value;
    s16 digit_pos;

    if (value > 0) {
        do {
            num_digits = (s16)(num_digits + 1);
            remaining = (s32)((f32)remaining / BH_WAVE_DECIMAL_BASE_F);
        } while (remaining > 0);
    }

    for (digit_pos = 0; digit_pos < num_digits; digit_pos++) {
        s32 pow10 = 1;
        s16 step;
        s32 scaled;
        s32 digit;

        for (step = 0; step < digit_pos; step++) {
            pow10 *= BH_WAVE_DECIMAL_BASE;
        }

        scaled = (s32)((f32)value / (f32)pow10);
        digit = scaled - ((s32)((f32)scaled / BH_WAVE_DECIMAL_BASE_F) * BH_WAVE_DECIMAL_BASE);
        out_buf[(num_digits - digit_pos) - 1] = (u8)(digit + BH_WAVE_GLYPH_DIGIT_ZERO);
    }

    out_buf[num_digits] = 0U;
}

void WaveAnd_007(u8 *src_a, s8 *src_b, u8 *dst) {
    s16 len_a = 0;
    s16 idx_b = 0;
    u8 ch;

    if (src_a[0] != 0U) {
        ch = src_a[0];
        do {
            dst[len_a] = ch;
            len_a = (s16)(len_a + 1);
            ch = src_a[len_a];
        } while (ch != 0U);
    }

    do {
        ch = (u8)src_b[idx_b];
        dst[len_a + idx_b] = ch;
        idx_b = (s16)(idx_b + 1);
    } while (ch != 0U);
}

s32 WaveAnd_008(u8 ch) {
    void *digits_raw = &gGameData_0294;
    const u32 *digit_textures = digits_raw;
    void *letters_raw = &gGameData_0295;
    const u32 *letter_textures = letters_raw;
    s32 letter_idx;
    s32 digit_idx;

    if (ch == BH_WAVE_GLYPH_SPACE) {
        return 0;
    }

    switch (ch) {
    case BH_WAVE_GLYPH_SPECIAL_E9:
        BhWave_EmitGlyphLoadList(BhWave_PtrToAddr(gRspSegment_0132));
        return 1;
    case BH_WAVE_GLYPH_SPECIAL_E8:
        BhWave_EmitGlyphLoadList(BhWave_PtrToAddr(gRspSegment_0133));
        return 1;
    case BH_WAVE_GLYPH_AMPERSAND:
        BhWave_EmitGlyphLoadList(BhWave_PtrToAddr(gRspSegment_0131));
        return 1;
    case BH_WAVE_GLYPH_COLON:
        BhWave_EmitGlyphLoadList(BhWave_PtrToAddr(gRspSegment_0134));
        return 1;
    default:
        break;
    }

    if ((ch >= BH_WAVE_GLYPH_UPPER_A) && (ch < BH_WAVE_GLYPH_UPPER_Z_END)) {
        letter_idx = (s32)ch - BH_WAVE_GLYPH_UPPER_A;
    } else {
        letter_idx = (s32)ch - BH_WAVE_GLYPH_LOWER_A;
    }

    if ((letter_idx >= 0) && (letter_idx < BH_WAVE_GLYPH_ALPHA_COUNT)) {
        u32 tex_addr = letter_textures[letter_idx];

        if (tex_addr != 0U) {
            BhWave_EmitGlyphLoadList(tex_addr);
            return 1;
        }
        return 0;
    }

    digit_idx = (s32)ch - BH_WAVE_GLYPH_DIGIT_ZERO;
    if ((digit_idx >= 0) && (digit_idx < BH_WAVE_GLYPH_DIGIT_COUNT)) {
        u32 tex_addr = digit_textures[digit_idx];

        if (tex_addr != 0U) {
            BhWave_EmitGlyphLoadList(tex_addr);
            return 1;
        }
    }

    return 0;
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass (rgba_out, step_delta). */
void WaveAnd_009(void) {
    u8 fallback_rgba[4] = { 0U, 0U, 0U, (u8)BH_WAVE_COLOR_CHANNEL_MAX };

    BhWave_CycleRainbowColorImpl(fallback_rgba, 0);
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass (base_rgba, out_rgba, phase_step). */
void WaveAnd_010(void) {
    static const u8 default_base[4] = { 0U, 0U, 0U, (u8)BH_WAVE_COLOR_CHANNEL_MAX };
    u8 out_rgba[4] = { 0U, 0U, 0U, (u8)BH_WAVE_COLOR_CHANNEL_MAX };

    BhWave_PulseColorTowardWhiteImpl(default_base, out_rgba, 0);
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass 8 text layout arguments and read s32 return. */
void WaveAnd_011(void) {
    static const u8 empty_text[1] = { 0U };
    static const u8 default_rgba[4] = { 0U, 0U, 0U, (u8)BH_WAVE_COLOR_CHANNEL_MAX };

    (void)BhWave_DrawStretchyWordImpl(empty_text, 0, 0, 0, default_rgba, 0, 0, 0U);
}

void WaveAnd_012(s16 alpha) {
    u32 fill_rect_w0 = BH_WAVE_RDP_CMD_FILLRECT |
                       (((u32)gBhState_0308 & BH_WAVE_RDP_SCREEN_DIM_MASK) << 14) |
                       (((u32)gBhState_0309 & BH_WAVE_RDP_SCREEN_DIM_MASK) << 2);

    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_PIPESYNC, 0U);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_MODE_H_CYCLE_FILL, 0U);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_CLEARGEOM, BH_WAVE_RDP_CLEARGEOM_MASK);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETOTHERMODE_L, BH_WAVE_RDP_MODE_L_ALPHA_BLEND);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_MODE_H_TEXTFILT, 0U);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETCOMBINE_PRIM, BH_WAVE_RDP_COMBINE_PRIM_W1);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_SETPRIMCOLOR, (u32)alpha & (u32)BH_WAVE_COLOR_CHANNEL_MAX);
    BhWave_EmitGfxCmd(BH_WAVE_RDP_CMD_PIPESYNC, 0U);
    BhWave_EmitGfxCmd(fill_rect_w0, 0U);
}
