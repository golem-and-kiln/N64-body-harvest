/* Controller input polling, demo playback state, fixed-point trig helpers, and LCG RNG. */
#include "game_api.h"
#include "core/memory_and_pools_helpers.h"

STATIC_ASSERT(sizeof(BhControllerPad) == 6, "BhControllerPad must match 6-byte OSContPad layout");

static s8 Core_ApplyAxisDeadzone(s8 axis, s16 deadzone) {
    if (axis > deadzone) {
        return (s8)(axis - deadzone);
    }
    if (axis < -deadzone) {
        return (s8)(axis + deadzone);
    }
    return 0;
}

void Core_Routine_028(void *unused_ctx) {
    void *cur_raw = &gBhState_0025;
    void *raw_input = &gBhState_0097;
    void *cur_btn_raw = &gBhState_0099;
    void *prev_btn_raw = &gBhState_0103;
    BhControllerPad *cur_pads = cur_raw;
    BhControllerPad *prev_pads = &cur_pads[BH_MAX_CONTROLLERS];
    BhControllerPad *raw_pads = raw_input;
    u16 *cur_buttons = cur_btn_raw;
    u16 *prev_buttons = prev_btn_raw;
    s32 idx;
    s32 cur_stick_dir;
    s32 prev_stick_dir;
    u32 playback_active;

    (void)unused_ctx;

    if (gBhConst_0027 == BH_DEMO_CTRL_STOP_REQ) {
        gBhConst_0027 = 0;
    }
    if (gBhConst_0027 == BH_DEMO_CTRL_START_REQ) {
        gBhConst_0027 &= ~BH_DEMO_CTRL_START_REQ;
        gBhConst_0027 |= (BH_DEMO_FLAG_RECORD_OR_MODE | BH_DEMO_FLAG_PLAYBACK);
        gBhConst_0026 = 0;
        gBhState_0131 = 0;
        gBhState_0129 = 0;
        gBhState_0130 = 0;
        gBhState_0128 = 0;
        gBhState_0114 = 0;
        gBhState_0113 = 0;
        gBhState_0112 = 0;
        gBhState_0111 = 0;
    }

    for (idx = BH_MAX_CONTROLLERS - 1; idx >= 0; idx--) {
        prev_pads[idx] = cur_pads[idx];
        if (!(gBhConst_0027 & BH_DEMO_FLAG_PLAYBACK)) {
            if (gBhState_0056 != 0) {
                cur_pads[idx] = raw_pads[idx];
            } else {
                cur_pads[idx].button = 0;
                cur_pads[idx].stick_x = 0;
                cur_pads[idx].stick_y = 0;
            }
        }
        prev_buttons[idx] = cur_buttons[idx];
        cur_buttons[idx] = cur_pads[idx].button;
    }

    if (gBhState_0109 != 0) {
        if (gBhState_0110 != 0) {
            gBhState_0110 -= 1;
        } else {
            gBhState_0109 = 0;
        }
    }

    cur_stick_dir = (cur_pads[0].stick_x < 0) ? -1 : 1;
    prev_stick_dir = (prev_pads[0].stick_x < 0) ? -1 : 1;
    if (prev_stick_dir != cur_stick_dir) {
        gBhState_0109 = gBhState_0109 + gBhState_0110 + 1;
        gBhState_0110 = BH_STICK_FLICK_DECAY_FRAMES;
    }

    if (gBhConst_0027 != 0) {
        playback_active = gBhConst_0027 & BH_DEMO_FLAG_PLAYBACK;
        if (playback_active != 0) {
            u16 raw_button = raw_pads[0].button;

            if ((raw_button & BH_DEMO_ABORT_BUTTONS) && !(gBhState_0098 & BH_DEMO_ABORT_BUTTONS)) {
                Render_Routine_048(0, 1);
                gBhConst_0027 = 0;
                playback_active = 0;
            }
            gBhState_0098 = raw_button;
        }

        if (playback_active != 0) {
            u32 packed_input = (u32)gBhState_0111;
            BhDemoCmdStream demo_stream;
            s32 next_cmd;

            cur_pads[0].stick_x = (s8)((packed_input >> 24) & 0xFFU);
            cur_pads[0].stick_y = (s8)((packed_input >> 16) & 0xFFU);
            cur_pads[0].button = (u16)(packed_input & 0xFFFFU);
            prev_buttons[0] = cur_buttons[0];
            cur_buttons[0] = cur_pads[0].button;

            if (gBhState_0112 != 0) {
                gBhState_0112 -= 1;
                return;
            }

            demo_stream = (BhDemoCmdStream)(uintptr_t)(u32)gBhState_0082;
            next_cmd = demo_stream[gBhConst_0026];
            gBhConst_0026 += 1;

            if (next_cmd == BH_DEMO_CMD_END) {
                Render_Routine_048(0, 1);
                gBhConst_0027 = 0;
                return;
            }
            if ((next_cmd & 0xFFFF) == BH_DEMO_CMD_HOLD) {
                gBhState_0112 = (((u32)next_cmd >> 16) & 0xFFFFU) - 1U;
                return;
            }
            gBhState_0111 = next_cmd;
        }
    }
}

void Core_Routine_029(s32 button_mask, s32 pad_idx) {
    void *cur_raw = &gBhState_0025;
    void *cur_btn_raw = &gBhState_0099;
    void *prev_btn_raw = &gBhState_0103;
    BhControllerPad *cur_pads = cur_raw;
    u16 *cur_buttons = cur_btn_raw;
    u16 *prev_buttons = prev_btn_raw;
    u16 mask = (u16)button_mask;

    if ((cur_buttons[pad_idx] & mask) && (prev_buttons[pad_idx] & mask)) {
        cur_pads[pad_idx].button &= (u16)~mask;
        if (pad_idx == 0) {
            gBhState_0111 &= (s32)(~(u32)mask);
        }
    }
}

void Core_Routine_030(s32 button_mask) {
    void *cur_raw = &gBhState_0025;
    void *cur_btn_raw = &gBhState_0099;
    void *prev_btn_raw = &gBhState_0103;
    BhControllerPad *cur_pads = cur_raw;
    u16 *cur_buttons = cur_btn_raw;
    u16 *prev_buttons = prev_btn_raw;
    u16 mask = (u16)button_mask;
    s32 idx;

    if (!(gBhConst_0027 & BH_DEMO_FLAG_PLAYBACK)) {
        for (idx = 0; idx < BH_MAX_CONTROLLERS; idx++) {
            if ((cur_buttons[idx] & mask) && (prev_buttons[idx] & mask)) {
                cur_pads[idx].button &= (u16)~mask;
            }
        }
        gBhState_0111 &= (s32)(~(u32)mask);
    }
}

s32 Core_Routine_031(s32 pad_idx, s32 button_mask) {
    void *cur_raw = &gBhState_0025;
    void *prev_btn_raw = &gBhState_0103;
    BhControllerPad *cur_pads = cur_raw;
    u16 *prev_buttons = prev_btn_raw;
    u16 mask = (u16)button_mask;

    if ((cur_pads[pad_idx].button & mask) == 0) {
        return FALSE;
    }
    return (prev_buttons[pad_idx] & mask) == 0;
}

void Core_Routine_032(s16 deadzone) {
    void *raw_input = &gBhState_0097;
    BhControllerPad *raw_pads = raw_input;
    s32 idx;

    if (!(gBhState_0025 & BH_CONT_BUTTON_R_TRIG)) {
        for (idx = 0; idx < BH_MAX_CONTROLLERS; idx++) {
            raw_pads[idx].stick_x = Core_ApplyAxisDeadzone(raw_pads[idx].stick_x, deadzone);
            raw_pads[idx].stick_y = Core_ApplyAxisDeadzone(raw_pads[idx].stick_y, deadzone);
        }
    }
}

s16 Core_Routine_033(f32 value) {
    f32 neg_val = -value;
    f32 abs_val = (neg_val < value) ? value : neg_val;
    void *lut_raw = &gBhConst_0164;
    const u16 *asin_lut = lut_raw;
    s32 idx;

    if ((f64)abs_val > 1.0) {
        return 0;
    }
    if (value < 0.0f) {
        idx = (s32)(neg_val * BH_TRIG_LUT_SCALE);
        return (s16)(-(s32)asin_lut[idx]);
    }
    idx = (s32)(value * BH_TRIG_LUT_SCALE);
    return (s16)asin_lut[idx];
}

s16 Core_Routine_034(f32 slope) {
    f32 abs_val = slope;
    s32 sign = 1;
    f64 abs_d;
    void *lut_raw = &gBhConst_0165;
    const u16 *atan_lut = lut_raw;
    s32 idx;

    if (abs_val < 0.0f) {
        abs_val = -abs_val;
        sign = -1;
    }

    abs_d = (f64)abs_val;
    if (abs_d > 1.0) {
        idx = (s32)((f32)(1.0 / abs_d) * BH_TRIG_LUT_SCALE);
        return (s16)((BH_ANGLE_90_DEG - (s32)atan_lut[idx]) * sign);
    }
    if (abs_d == 1.0) {
        return (s16)(sign * BH_ANGLE_45_DEG);
    }
    idx = (s32)(abs_val * BH_TRIG_LUT_SCALE);
    return (s16)((s32)atan_lut[idx] * sign);
}

s16 Core_Routine_035(f32 dx, f32 dy) {
    if (dx == 0.0f) {
        s32 sign = (dy < 0.0f) ? -1 : 1;
        return (s16)(sign * BH_ANGLE_90_DEG);
    }
    if (dx >= 0.0f) {
        return Core_Routine_034(dy / dx);
    }
    return (s16)(Core_Routine_034(dy / dx) + BH_ANGLE_180_DEG);
}

void Core_Routine_036(u32 seed) {
    gBhState_0132 = seed;
}

s32 Core_Routine_037(void) {
    u32 next_seed = (gBhState_0132 * BH_RNG_LCG_MULT) + BH_RNG_LCG_INC;

    gBhState_0132 = next_seed;
    return (s32)((next_seed >> 16) & 0xFFFFU);
}
