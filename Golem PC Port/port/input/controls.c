#include "port/controls.h"

#include <ctype.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#ifndef BH_CONTROLS_NO_SDL
#include <SDL.h>
#endif

static atomic_flag g_modern_lock = ATOMIC_FLAG_INIT;

static inline void lock_modern(void) {
    while (atomic_flag_test_and_set_explicit(&g_modern_lock, memory_order_acquire)) {
    }
}

static inline void unlock_modern(void) {
    atomic_flag_clear_explicit(&g_modern_lock, memory_order_release);
}

static float clampf_unit(float v) {
    if (v < -1.0f) return -1.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float apply_radial_or_axis_deadzone(float v, float deadzone) {
    float abs_v = fabsf(v);
    if (abs_v <= deadzone) {
        return 0.0f;
    }
    float span = 1.0f - deadzone;
    float norm = (span > 1e-5f) ? ((abs_v - deadzone) / span) : 1.0f;
    if (norm > 1.0f) norm = 1.0f;
    return (v < 0.0f) ? (-norm) : norm;
}

static int8_t scale_stick_component(float axis, float deadzone) {
    float norm = apply_radial_or_axis_deadzone(axis, deadzone);
    if (norm == 0.0f) {
        return 0;
    }
    int scaled = (int)lroundf(norm * (float)BH_N64_STICK_MAX);
    if (scaled > BH_N64_STICK_MAX) scaled = BH_N64_STICK_MAX;
    if (scaled < -BH_N64_STICK_MAX) scaled = -BH_N64_STICK_MAX;
    return (int8_t)scaled;
}

static int stricmp_ascii(const char *a, const char *b) {
    if (!a || !b) return (a == b) ? 0 : (a ? 1 : -1);
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

BhControlProfile BhControls_ParseProfile(const char *profile_name) {
    if (!profile_name || !profile_name[0]) {
        return BH_PROFILE_MODERN;
    }
    if (stricmp_ascii(profile_name, "Classic") == 0 ||
        stricmp_ascii(profile_name, "classic") == 0 ||
        stricmp_ascii(profile_name, "Retro N64") == 0 ||
        stricmp_ascii(profile_name, "retro_n64") == 0 ||
        stricmp_ascii(profile_name, "default") == 0) {
        return BH_PROFILE_CLASSIC;
    }
    if (stricmp_ascii(profile_name, "Modern") == 0 ||
        stricmp_ascii(profile_name, "modern") == 0 ||
        stricmp_ascii(profile_name, "Modern Twin Stick") == 0 ||
        stricmp_ascii(profile_name, "modern_twin_stick") == 0 ||
        stricmp_ascii(profile_name, "twinstick") == 0 ||
        stricmp_ascii(profile_name, "Auto") == 0 ||
        stricmp_ascii(profile_name, "auto") == 0) {
        return BH_PROFILE_MODERN;
    }
    if (stricmp_ascii(profile_name, "MKB") == 0 ||
        stricmp_ascii(profile_name, "mkb") == 0 ||
        stricmp_ascii(profile_name, "Mouse & Keyboard") == 0 ||
        stricmp_ascii(profile_name, "mouse_keyboard") == 0) {
        return BH_PROFILE_MKB;
    }
    if (stricmp_ascii(profile_name, "Custom") == 0 ||
        stricmp_ascii(profile_name, "custom") == 0) {
        return BH_PROFILE_CUSTOM;
    }
    return BH_PROFILE_MODERN;
}

const char *BhControls_ProfileDisplayName(BhControlProfile profile) {
    switch (profile) {
    case BH_PROFILE_CLASSIC: return "Classic";
    case BH_PROFILE_MODERN:  return "Modern";
    case BH_PROFILE_MKB:     return "MKB";
    case BH_PROFILE_CUSTOM:  return "Custom";
    default:                 return "Modern";
    }
}

const char *BhControls_GetN64ActionName(int kb_action) {
    switch (kb_action) {
    case BH_KB_STICK_UP:    return "Analog Stick Up";
    case BH_KB_STICK_DOWN:  return "Analog Stick Down";
    case BH_KB_STICK_LEFT:  return "Analog Stick Left";
    case BH_KB_STICK_RIGHT: return "Analog Stick Right";
    case BH_KB_A:           return "A Button";
    case BH_KB_B:           return "B Button";
    case BH_KB_C_UP:        return "C-Up";
    case BH_KB_C_DOWN:      return "C-Down";
    case BH_KB_C_LEFT:      return "C-Left";
    case BH_KB_C_RIGHT:     return "C-Right";
    case BH_KB_Z:           return "Z Trigger";
    case BH_KB_R:           return "R Shoulder";
    case BH_KB_L:           return "L Shoulder";
    case BH_KB_START:       return "Start";
    case BH_KB_DPAD_UP:     return "D-Pad Up";
    case BH_KB_DPAD_DOWN:   return "D-Pad Down";
    case BH_KB_DPAD_LEFT:   return "D-Pad Left";
    case BH_KB_DPAD_RIGHT:  return "D-Pad Right";
    default:                 return "Unknown";
    }
}

const char *BhControls_BindSourceTypeToStr(uint8_t source_type) {
    switch (source_type) {
    case BH_BIND_GC_BUTTON:  return "gc_button";
    case BH_BIND_GC_AXIS:    return "gc_axis";
    case BH_BIND_JOY_BUTTON: return "joy_button";
    case BH_BIND_JOY_AXIS:   return "joy_axis";
    case BH_BIND_JOY_HAT:    return "joy_hat";
    case BH_BIND_KEY:        return "key";
    case BH_BIND_NONE:
    default:                  return "none";
    }
}

uint8_t BhControls_ParseBindSourceType(const char *str) {
    if (!str) return BH_BIND_NONE;
    if (strcmp(str, "gc_button") == 0)  return BH_BIND_GC_BUTTON;
    if (strcmp(str, "gc_axis") == 0)    return BH_BIND_GC_AXIS;
    if (strcmp(str, "joy_button") == 0) return BH_BIND_JOY_BUTTON;
    if (strcmp(str, "joy_axis") == 0)   return BH_BIND_JOY_AXIS;
    if (strcmp(str, "joy_hat") == 0)    return BH_BIND_JOY_HAT;
    if (strcmp(str, "key") == 0)        return BH_BIND_KEY;
    return BH_BIND_NONE;
}

static const char *gc_button_name(int btn) {
    switch (btn) {
    case 0:  return "Pad A";
    case 1:  return "Pad B";
    case 2:  return "Pad X";
    case 3:  return "Pad Y";
    case 4:  return "Pad Back";
    case 5:  return "Pad Guide";
    case 6:  return "Pad Start";
    case 7:  return "Pad L3";
    case 8:  return "Pad R3";
    case 9:  return "Pad LB";
    case 10: return "Pad RB";
    case 11: return "Pad D-Up";
    case 12: return "Pad D-Down";
    case 13: return "Pad D-Left";
    case 14: return "Pad D-Right";
    default: return "Pad Btn";
    }
}

static const char *gc_axis_name(int axis, int dir) {
    switch (axis) {
    case 0: return (dir < 0) ? "Left Stick Left"  : "Left Stick Right";
    case 1: return (dir < 0) ? "Left Stick Up"    : "Left Stick Down";
    case 2: return (dir < 0) ? "Right Stick Left" : "Right Stick Right";
    case 3: return (dir < 0) ? "Right Stick Up"   : "Right Stick Down";
    case 4: return "Left Trigger";
    case 5: return "Right Trigger";
    default: return (dir < 0) ? "Axis -" : "Axis +";
    }
}

void BhControls_FormatBinding(const BhCustomBinding *b, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    if (!b || b->source_type == BH_BIND_NONE) {
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        return;
    }
    switch (b->source_type) {
    case BH_BIND_GC_BUTTON:
        snprintf(buf, (size_t)buf_size, "%s", gc_button_name(b->index));
        break;
    case BH_BIND_GC_AXIS:
        snprintf(buf, (size_t)buf_size, "%s", gc_axis_name(b->index, b->direction));
        break;
    case BH_BIND_JOY_BUTTON:
        snprintf(buf, (size_t)buf_size, "Joy Btn %d", b->index + 1);
        break;
    case BH_BIND_JOY_AXIS:
        snprintf(buf, (size_t)buf_size, "Joy Axis %d %c", b->index, (b->direction < 0) ? '-' : '+');
        break;
    case BH_BIND_JOY_HAT: {
        const char *h = (b->direction == 1) ? "Up" :
                        (b->direction == 2) ? "Right" :
                        (b->direction == 4) ? "Down" :
                        (b->direction == 8) ? "Left" : "?";
        snprintf(buf, (size_t)buf_size, "Joy Hat %d %s", b->index, h);
        break;
    }
    case BH_BIND_KEY:
#ifndef BH_CONTROLS_NO_SDL
    {
        const char *kname = SDL_GetScancodeName((SDL_Scancode)b->index);
        if (kname && kname[0]) {
            snprintf(buf, (size_t)buf_size, "Key %s", kname);
            break;
        }
    }
#endif
        snprintf(buf, (size_t)buf_size, "Key #%d", b->index);
        break;
    default:
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        break;
    }
}

void BhControls_InitDefaultCustomBindings(BhCustomBinding bindings[BH_KB_COUNT]) {
    if (!bindings) return;
    memset(bindings, 0, sizeof(BhCustomBinding) * BH_KB_COUNT);

    bindings[BH_KB_STICK_UP]    = (BhCustomBinding){ BH_BIND_GC_AXIS,   1, -1 };
    bindings[BH_KB_STICK_DOWN]  = (BhCustomBinding){ BH_BIND_GC_AXIS,   1, +1 };
    bindings[BH_KB_STICK_LEFT]  = (BhCustomBinding){ BH_BIND_GC_AXIS,   0, -1 };
    bindings[BH_KB_STICK_RIGHT] = (BhCustomBinding){ BH_BIND_GC_AXIS,   0, +1 };
    bindings[BH_KB_A]           = (BhCustomBinding){ BH_BIND_GC_BUTTON, 0,  0 };
    bindings[BH_KB_B]           = (BhCustomBinding){ BH_BIND_GC_BUTTON, 2,  0 };
    bindings[BH_KB_C_UP]        = (BhCustomBinding){ BH_BIND_GC_AXIS,   3, -1 };
    bindings[BH_KB_C_DOWN]      = (BhCustomBinding){ BH_BIND_GC_AXIS,   3, +1 };
    bindings[BH_KB_C_LEFT]      = (BhCustomBinding){ BH_BIND_GC_AXIS,   2, -1 };
    bindings[BH_KB_C_RIGHT]     = (BhCustomBinding){ BH_BIND_GC_AXIS,   2, +1 };
    bindings[BH_KB_Z]           = (BhCustomBinding){ BH_BIND_GC_AXIS,   4, +1 };
    bindings[BH_KB_R]           = (BhCustomBinding){ BH_BIND_GC_AXIS,   5, +1 };
    bindings[BH_KB_L]           = (BhCustomBinding){ BH_BIND_GC_BUTTON, 9,  0 };
    bindings[BH_KB_START]       = (BhCustomBinding){ BH_BIND_GC_BUTTON, 6,  0 };
    bindings[BH_KB_DPAD_UP]     = (BhCustomBinding){ BH_BIND_GC_BUTTON, 11, 0 };
    bindings[BH_KB_DPAD_DOWN]   = (BhCustomBinding){ BH_BIND_GC_BUTTON, 12, 0 };
    bindings[BH_KB_DPAD_LEFT]   = (BhCustomBinding){ BH_BIND_GC_BUTTON, 13, 0 };
    bindings[BH_KB_DPAD_RIGHT]  = (BhCustomBinding){ BH_BIND_GC_BUTTON, 14, 0 };
}

void BhControls_InitDefaultConfig(BhControlConfig *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->profile_name, sizeof(cfg->profile_name), "%s", "Auto");
    cfg->classic_controls = false;
    cfg->custom_controls = false;
    snprintf(cfg->input_api, sizeof(cfg->input_api), "%s", "auto");
    cfg->swap_z_and_l = false;
    cfg->swap_left_stick_and_dpad = false;
    cfg->stick_deadzone = 0.15f;
    cfg->c_stick_threshold = 0.45f;
    cfg->trigger_threshold = 0.25f;
    cfg->dpad_axis_threshold = 0.45f;
    cfg->twin_stick_sensitivity = 1.0f;
    cfg->mouse_sensitivity = 1.0f;
    cfg->invert_look_x = false;
    cfg->invert_look_y = false;
    cfg->rumble_enabled = true;
    BhControls_InitDefaultCustomBindings(cfg->custom_bindings);
}

float BhControls_ComputeEffectiveMouseSens(float base_sensitivity, bool aiming) {
    float s = base_sensitivity;
    if (s < 0.05f) s = 0.05f;
    if (s > 5.0f) s = 5.0f;
    return aiming ? (s * 0.80f) : s;
}

void BhControls_MapXboxToN64(const BhXboxInput *in,
                              const BhControlConfig *cfg,
                              BhN64Pad *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!in) return;

    BhControlConfig local_cfg;
    if (!cfg) {
        BhControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

    BhControlProfile prof = BhControls_ParseProfile(cfg->profile_name);
    if (cfg->classic_controls) {
        prof = BH_PROFILE_CLASSIC;
    }
    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.95f) ? cfg->stick_deadzone : 0.15f;

    if (prof == BH_PROFILE_MODERN) {
        uint16_t btns = 0;
        if (in->a)     btns |= BH_N64_A;
        if (in->b)     btns |= BH_N64_B;
        if (in->start) btns |= BH_N64_START;
        if (in->rt >= cfg->trigger_threshold) btns |= BH_N64_Z;
        if (in->lt >= cfg->trigger_threshold) btns |= BH_N64_R;
        if (in->lb)    btns |= BH_N64_L;
        if (in->dpad_up)    btns |= BH_N64_DPAD_UP;
        if (in->dpad_down)  btns |= BH_N64_DPAD_DOWN;
        if (in->dpad_left)  btns |= BH_N64_DPAD_LEFT;
        if (in->dpad_right) btns |= BH_N64_DPAD_RIGHT;
        float c_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
        float rx = cfg->invert_look_x ? -in->rx : in->rx;
        float ry = cfg->invert_look_y ? -in->ry : in->ry;
        if (rx >= c_thresh)  btns |= BH_N64_C_RIGHT;
        if (rx <= -c_thresh) btns |= BH_N64_C_LEFT;
        if (ry >= c_thresh)  btns |= BH_N64_C_UP;
        if (ry <= -c_thresh) btns |= BH_N64_C_DOWN;
        out->stick_x = scale_stick_component(clampf_unit(in->lx), dz);
        out->stick_y = scale_stick_component(clampf_unit(in->ly), dz);
        out->buttons = btns;
        out->errnum = 0;
        return;
    }

    uint16_t btns = 0;

    if (in->a)     btns |= BH_N64_A;
    if (in->x)     btns |= BH_N64_B;
    if (in->start) btns |= BH_N64_START;
    if (in->rt >= cfg->trigger_threshold) btns |= BH_N64_R;

    float c_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
    if (in->rx >= c_thresh || in->b)   btns |= BH_N64_C_RIGHT;
    if (in->rx <= -c_thresh || in->y)  btns |= BH_N64_C_LEFT;
    if (in->ry >= c_thresh || in->lb)  btns |= BH_N64_C_UP;
    if (in->ry <= -c_thresh || in->rb) btns |= BH_N64_C_DOWN;

    bool z_src = (in->lt >= cfg->trigger_threshold);
    bool l_src = in->back_select;
    if (cfg->swap_z_and_l) {
        if (z_src) btns |= BH_N64_L;
        if (l_src) btns |= BH_N64_Z;
    } else {
        if (z_src) btns |= BH_N64_Z;
        if (l_src) btns |= BH_N64_L;
    }

    float d_thresh = (cfg->dpad_axis_threshold > 0.0f) ? cfg->dpad_axis_threshold : 0.45f;
    if (!cfg->swap_left_stick_and_dpad) {
        out->stick_x = scale_stick_component(clampf_unit(in->lx), dz);
        out->stick_y = scale_stick_component(clampf_unit(in->ly), dz);
        if (in->dpad_up)    btns |= BH_N64_DPAD_UP;
        if (in->dpad_down)  btns |= BH_N64_DPAD_DOWN;
        if (in->dpad_left)  btns |= BH_N64_DPAD_LEFT;
        if (in->dpad_right) btns |= BH_N64_DPAD_RIGHT;
    } else {
        int dx = (in->dpad_right ? 1 : 0) - (in->dpad_left ? 1 : 0);
        int dy = (in->dpad_up ? 1 : 0) - (in->dpad_down ? 1 : 0);
        if (dx != 0 && dy != 0) {
            const int8_t diag = (int8_t)lroundf((float)BH_N64_STICK_MAX * 0.70710678f);
            out->stick_x = (dx > 0) ? diag : (int8_t)(-diag);
            out->stick_y = (dy > 0) ? diag : (int8_t)(-diag);
        } else {
            out->stick_x = (int8_t)(dx * BH_N64_STICK_MAX);
            out->stick_y = (int8_t)(dy * BH_N64_STICK_MAX);
        }
        if (in->ly >= d_thresh)  btns |= BH_N64_DPAD_UP;
        if (in->ly <= -d_thresh) btns |= BH_N64_DPAD_DOWN;
        if (in->lx <= -d_thresh) btns |= BH_N64_DPAD_LEFT;
        if (in->lx >= d_thresh)  btns |= BH_N64_DPAD_RIGHT;
    }

    out->buttons = btns;
    out->errnum = 0;
}

static float eval_binding_analog(const BhRawControllerSnapshot *raw,
                                 const BhCustomBinding *b,
                                 float deadzone,
                                 float trigger_thresh) {
    if (!raw || !b || b->source_type == BH_BIND_NONE) return 0.0f;
    switch (b->source_type) {
    case BH_BIND_GC_BUTTON:
        if (b->index >= 0 && b->index < 24) {
            return raw->gc_buttons[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    case BH_BIND_GC_AXIS:
        if (b->index >= 0 && b->index < 8) {
            float v = raw->gc_axes[b->index];
            bool is_trig = (b->index == 4 || b->index == 5);
            float th = is_trig ? trigger_thresh : deadzone;
            if (b->direction < 0) {
                return (v < -th) ? clampf_unit(-apply_radial_or_axis_deadzone(v, th)) : 0.0f;
            }
            return (v > th) ? clampf_unit(apply_radial_or_axis_deadzone(v, th)) : 0.0f;
        }
        return 0.0f;
    case BH_BIND_JOY_BUTTON:
        if (b->index >= 0 && b->index < 32) {
            return raw->joy_buttons[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    case BH_BIND_JOY_AXIS:
        if (b->index >= 0 && b->index < 16) {
            float v = raw->joy_axes[b->index];
            if (b->direction < 0) {
                return (v < -deadzone) ? clampf_unit(-apply_radial_or_axis_deadzone(v, deadzone)) : 0.0f;
            }
            return (v > deadzone) ? clampf_unit(apply_radial_or_axis_deadzone(v, deadzone)) : 0.0f;
        }
        return 0.0f;
    case BH_BIND_JOY_HAT:
        if (b->index >= 0 && b->index < 4) {
            return (raw->joy_hats[b->index] & (uint8_t)b->direction) ? 1.0f : 0.0f;
        }
        return 0.0f;
    case BH_BIND_KEY:
        if (b->index >= 0 && b->index < 512) {
            return raw->key_down[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    default:
        return 0.0f;
    }
}

void BhControls_MapCustomToN64(const BhRawControllerSnapshot *raw,
                                const BhControlConfig *cfg,
                                BhN64Pad *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!raw) return;

    BhControlConfig local_cfg;
    if (!cfg) {
        BhControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.95f) ? cfg->stick_deadzone : 0.15f;
    float tt = (cfg->trigger_threshold >= 0.0f && cfg->trigger_threshold < 0.95f) ? cfg->trigger_threshold : 0.25f;

    float up    = eval_binding_analog(raw, &cfg->custom_bindings[BH_KB_STICK_UP], dz, tt);
    float down  = eval_binding_analog(raw, &cfg->custom_bindings[BH_KB_STICK_DOWN], dz, tt);
    float left  = eval_binding_analog(raw, &cfg->custom_bindings[BH_KB_STICK_LEFT], dz, tt);
    float right = eval_binding_analog(raw, &cfg->custom_bindings[BH_KB_STICK_RIGHT], dz, tt);

    float sx = clampf_unit(right - left);
    float sy = clampf_unit(up - down);
    int isx = (int)lroundf(sx * (float)BH_N64_STICK_MAX);
    int isy = (int)lroundf(sy * (float)BH_N64_STICK_MAX);
    if (isx > BH_N64_STICK_MAX) isx = BH_N64_STICK_MAX;
    if (isx < -BH_N64_STICK_MAX) isx = -BH_N64_STICK_MAX;
    if (isy > BH_N64_STICK_MAX) isy = BH_N64_STICK_MAX;
    if (isy < -BH_N64_STICK_MAX) isy = -BH_N64_STICK_MAX;
    out->stick_x = (int8_t)isx;
    out->stick_y = (int8_t)isy;

    float btn_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
    uint16_t btns = 0;
    static const uint16_t bit_map[BH_KB_COUNT] = {
        0, 0, 0, 0,
        BH_N64_A, BH_N64_B,
        BH_N64_C_UP, BH_N64_C_DOWN, BH_N64_C_LEFT, BH_N64_C_RIGHT,
        BH_N64_Z, BH_N64_R, BH_N64_L, BH_N64_START,
        BH_N64_DPAD_UP, BH_N64_DPAD_DOWN, BH_N64_DPAD_LEFT, BH_N64_DPAD_RIGHT
    };

    for (int i = BH_KB_A; i < BH_KB_COUNT; i++) {
        const BhCustomBinding *b = &cfg->custom_bindings[i];
        float th = btn_thresh;
        if (b->source_type == BH_BIND_GC_AXIS && (b->index == 4 || b->index == 5)) {
            th = 0.05f;
        } else if (b->source_type == BH_BIND_GC_AXIS || b->source_type == BH_BIND_JOY_AXIS) {
            th = btn_thresh;
        } else {
            th = 0.5f;
        }
        if (eval_binding_analog(raw, b, dz, tt) >= th) {
            btns |= bit_map[i];
        }
    }

    out->buttons = btns;
    out->errnum = 0;
}

#ifndef BH_CONTROLS_NO_SDL
static SDL_GameController *g_controllers[BH_MAX_PADS] = {0};
static SDL_Joystick *g_raw_joysticks[BH_MAX_PADS] = {0};
#endif

static BhN64Pad g_pad_state[BH_MAX_PADS];
static BhXboxInput g_last_xbox[BH_MAX_PADS];
static BhModernInputState g_modern_state;
static bool g_kb_state[BH_KB_COUNT];
static uint8_t g_raw_key_down[512];

static bool g_prev_xb_y = false;
static bool g_prev_xb_select = false;
static bool g_prev_xb_dpad_up = false;
static bool g_prev_xb_dpad_down = false;
static bool g_prev_xb_dpad_left = false;
static bool g_prev_xb_dpad_right = false;
static bool g_prev_key_e = false;
static bool g_prev_key_tab = false;
static bool g_prev_key_z = false;
static bool g_prev_key_x = false;
static bool g_prev_lmb = false;
static bool g_prev_rmb = false;
static atomic_bool g_menu_mode = false;

static int g_capture_action = -1;
static float g_capture_gc_baseline[8] = {0};
static float g_capture_joy_baseline[16] = {0};

static atomic_int g_active_device = BH_INPUT_DEVICE_CONTROLLER;
static atomic_bool g_overlay_open = false;
static float g_mouse_move_accum = 0.0f;
static uint32_t g_mouse_accum_start_ms = 0;
enum {
    BH_QM_CHORD_IDLE = 0,
    BH_QM_CHORD_PENDING_BACK = 1,
    BH_QM_CHORD_PENDING_START = 2,
    BH_QM_CHORD_LATCHED = 3,
    BH_QM_CHORD_PASSTHROUGH = 4
};
#ifndef BH_CONTROLS_NO_SDL
static atomic_flag g_chord_lock = ATOMIC_FLAG_INIT;
static inline void lock_chord(void) {
    while (atomic_flag_test_and_set_explicit(&g_chord_lock, memory_order_acquire)) {
    }
}
static inline void unlock_chord(void) {
    atomic_flag_clear_explicit(&g_chord_lock, memory_order_release);
}
static int g_chord_state = BH_QM_CHORD_IDLE;
static uint32_t g_chord_since_ms = 0u;
static int g_chord_tap_btn = 0;
static uint32_t g_chord_tap_until_ms = 0u;
static uint32_t g_quick_menu_last_trigger_ms = 0u;
static atomic_uint g_last_poll_ms = 0u;
#endif
static atomic_bool g_quick_menu_chord_pending = false;

static uint32_t bh_controls_ticks_ms(void) {
#ifndef BH_CONTROLS_NO_SDL
    return SDL_GetTicks();
#else
    return 0u;
#endif
}

static bool bh_is_hotkey_scancode(int scancode) {
    if (scancode >= 58 && scancode <= 72) return true;
    if (scancode >= 104 && scancode <= 115) return true;
    if (scancode == 226 || scancode == 227 || scancode == 230 || scancode == 231) return true;
    return false;
}

#ifdef BH_CONTROLS_NO_SDL
enum {
    BH_SC_A = 4, BH_SC_C = 6, BH_SC_D = 7, BH_SC_E = 8,
    BH_SC_F = 9, BH_SC_Q = 20, BH_SC_R = 21, BH_SC_S = 22,
    BH_SC_W = 26, BH_SC_X = 27, BH_SC_Z = 29,
    BH_SC_RETURN = 40, BH_SC_ESCAPE = 41, BH_SC_TAB = 43, BH_SC_SPACE = 44,
    BH_SC_RIGHT = 79, BH_SC_LEFT = 80, BH_SC_DOWN = 81, BH_SC_UP = 82
};
#else
#define BH_SC_A SDL_SCANCODE_A
#define BH_SC_C SDL_SCANCODE_C
#define BH_SC_D SDL_SCANCODE_D
#define BH_SC_E SDL_SCANCODE_E
#define BH_SC_F SDL_SCANCODE_F
#define BH_SC_Q SDL_SCANCODE_Q
#define BH_SC_R SDL_SCANCODE_R
#define BH_SC_S SDL_SCANCODE_S
#define BH_SC_W SDL_SCANCODE_W
#define BH_SC_X SDL_SCANCODE_X
#define BH_SC_Z SDL_SCANCODE_Z
#define BH_SC_RETURN SDL_SCANCODE_RETURN
#define BH_SC_ESCAPE SDL_SCANCODE_ESCAPE
#define BH_SC_TAB SDL_SCANCODE_TAB
#define BH_SC_SPACE SDL_SCANCODE_SPACE
#define BH_SC_RIGHT SDL_SCANCODE_RIGHT
#define BH_SC_LEFT SDL_SCANCODE_LEFT
#define BH_SC_DOWN SDL_SCANCODE_DOWN
#define BH_SC_UP SDL_SCANCODE_UP
#endif

static void sample_raw_controller(int port, BhRawControllerSnapshot *snap) {
    memset(snap, 0, sizeof(*snap));
    if (port == 0) {
        memcpy(snap->key_down, g_raw_key_down, sizeof(snap->key_down));
    }
#ifndef BH_CONTROLS_NO_SDL
    SDL_Joystick *joy = NULL;
    SDL_GameController *gc = (port >= 0 && port < BH_MAX_PADS) ? g_controllers[port] : NULL;
    if (gc && SDL_GameControllerGetAttached(gc)) {
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX && b < 24; b++) {
            snap->gc_buttons[b] = SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)b) ? 1 : 0;
        }
        for (int a = 0; a < SDL_CONTROLLER_AXIS_MAX && a < 8; a++) {
            float val = (float)SDL_GameControllerGetAxis(gc, (SDL_GameControllerAxis)a) / 32767.0f;
            snap->gc_axes[a] = clampf_unit(val);
        }
        joy = SDL_GameControllerGetJoystick(gc);
    } else if (port >= 0 && port < BH_MAX_PADS && g_raw_joysticks[port] && SDL_JoystickGetAttached(g_raw_joysticks[port])) {
        joy = g_raw_joysticks[port];
    }

    if (joy && SDL_JoystickGetAttached(joy)) {
        int nb = SDL_JoystickNumButtons(joy);
        for (int b = 0; b < nb && b < 32; b++) {
            snap->joy_buttons[b] = SDL_JoystickGetButton(joy, b) ? 1 : 0;
        }
        int na = SDL_JoystickNumAxes(joy);
        for (int a = 0; a < na && a < 16; a++) {
            float val = (float)SDL_JoystickGetAxis(joy, a) / 32767.0f;
            snap->joy_axes[a] = clampf_unit(val);
        }
        int nh = SDL_JoystickNumHats(joy);
        for (int h = 0; h < nh && h < 4; h++) {
            snap->joy_hats[h] = SDL_JoystickGetHat(joy, h);
        }
    }
    if (port == 0 && (g_chord_state == BH_QM_CHORD_PENDING_BACK ||
                      g_chord_state == BH_QM_CHORD_PENDING_START ||
                      g_chord_state == BH_QM_CHORD_LATCHED)) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_BACK] = 0;
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_START] = 0;
        snap->joy_buttons[6] = 0;
        snap->joy_buttons[7] = 0;
    }
#else
    (void)port;
#endif
}

#ifndef BH_CONTROLS_NO_SDL
static void bh_swap_pad_slots(int a, int b) {
    if (a == b || a < 0 || b < 0 || a >= BH_MAX_PADS || b >= BH_MAX_PADS) return;
    SDL_GameController *tmp_gc = g_controllers[a];
    g_controllers[a] = g_controllers[b];
    g_controllers[b] = tmp_gc;
    SDL_Joystick *tmp_joy = g_raw_joysticks[a];
    g_raw_joysticks[a] = g_raw_joysticks[b];
    g_raw_joysticks[b] = tmp_joy;
}

static bool bh_joystick_looks_like_gamepad_open(int device_index, SDL_Joystick **out_joy) {
    if (out_joy) *out_joy = NULL;
    SDL_Joystick *joy = SDL_JoystickOpen(device_index);
    if (!joy) return false;
    if (SDL_JoystickNumButtons(joy) < 6) {
        SDL_JoystickClose(joy);
        return false;
    }
    if (out_joy) *out_joy = joy;
    return true;
}

static bool bh_slot_has_activity(int slot, float trig_act, float stick_act) {
    if (slot < 0 || slot >= BH_MAX_PADS) return false;
    SDL_GameController *gc = g_controllers[slot];
    if (gc && SDL_GameControllerGetAttached(gc)) {
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++) {
            if (SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)b) != 0) return true;
        }
        float lt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
        float rt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
        float lx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float ly = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        float rx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
        float ry = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        if (lt >= trig_act || rt >= trig_act ||
            hypotf(lx, ly) >= stick_act || hypotf(rx, ry) >= stick_act) {
            return true;
        }
        return false;
    }
    SDL_Joystick *joy = g_raw_joysticks[slot];
    if (joy && SDL_JoystickGetAttached(joy)) {
        int nb = SDL_JoystickNumButtons(joy);
        for (int b = 0; b < nb && b < 32; b++) {
            if (SDL_JoystickGetButton(joy, b) != 0) return true;
        }
        int nh = SDL_JoystickNumHats(joy);
        for (int h = 0; h < nh && h < 4; h++) {
            if (SDL_JoystickGetHat(joy, h) != SDL_HAT_CENTERED) return true;
        }
        int na = SDL_JoystickNumAxes(joy);
        for (int a = 0; a + 1 < na && a < 4; a += 2) {
            float ax = (float)SDL_JoystickGetAxis(joy, a) / 32767.0f;
            float ay = (float)SDL_JoystickGetAxis(joy, a + 1) / 32767.0f;
            if (hypotf(ax, ay) >= stick_act) return true;
        }
    }
    return false;
}

static void bh_read_raw_joystick_to_xbox(SDL_Joystick *joy, BhXboxInput *out) {
    if (!joy || !SDL_JoystickGetAttached(joy) || !out) return;
    int nb = SDL_JoystickNumButtons(joy);
    out->a           = (nb > 0) && SDL_JoystickGetButton(joy, 0) != 0;
    out->b           = (nb > 1) && SDL_JoystickGetButton(joy, 1) != 0;
    out->x           = (nb > 2) && SDL_JoystickGetButton(joy, 2) != 0;
    out->y           = (nb > 3) && SDL_JoystickGetButton(joy, 3) != 0;
    out->lb          = (nb > 4) && SDL_JoystickGetButton(joy, 4) != 0;
    out->rb          = (nb > 5) && SDL_JoystickGetButton(joy, 5) != 0;
    out->back_select = (nb > 6) && SDL_JoystickGetButton(joy, 6) != 0;
    out->start       = (nb > 7) && SDL_JoystickGetButton(joy, 7) != 0;

    if (SDL_JoystickNumHats(joy) > 0) {
        Uint8 hat = SDL_JoystickGetHat(joy, 0);
        out->dpad_up    = (hat & SDL_HAT_UP) != 0;
        out->dpad_down  = (hat & SDL_HAT_DOWN) != 0;
        out->dpad_left  = (hat & SDL_HAT_LEFT) != 0;
        out->dpad_right = (hat & SDL_HAT_RIGHT) != 0;
    }

    int na = SDL_JoystickNumAxes(joy);
    if (na > 0) out->lx = clampf_unit((float)SDL_JoystickGetAxis(joy, 0) / 32767.0f);
    if (na > 1) out->ly = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 1) / 32767.0f);
    if (na >= 6) {
        out->lt = clampf_unit(((float)SDL_JoystickGetAxis(joy, 2) / 32767.0f + 1.0f) * 0.5f);
        out->rx = clampf_unit((float)SDL_JoystickGetAxis(joy, 3) / 32767.0f);
        out->ry = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 4) / 32767.0f);
        out->rt = clampf_unit(((float)SDL_JoystickGetAxis(joy, 5) / 32767.0f + 1.0f) * 0.5f);
    } else {
        if (na > 2) out->rx = clampf_unit((float)SDL_JoystickGetAxis(joy, 2) / 32767.0f);
        if (na > 3) out->ry = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 3) / 32767.0f);
    }
}
#endif

void BhControls_PromoteControllerByInstanceId(int instance_id) {
#ifndef BH_CONTROLS_NO_SDL
    int found = -1;
    for (int i = 0; i < BH_MAX_PADS; i++) {
        SDL_Joystick *joy = NULL;
        if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
            joy = SDL_GameControllerGetJoystick(g_controllers[i]);
        } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            joy = g_raw_joysticks[i];
        }
        if (joy && SDL_JoystickInstanceID(joy) == (SDL_JoystickID)instance_id) {
            found = i;
            break;
        }
    }
    if (found > 0 && (!g_controllers[0] || !bh_slot_has_activity(0, 0.30f, 0.30f))) {
        bh_swap_pad_slots(0, found);
    }
#else
    (void)instance_id;
#endif
}

#ifndef BH_CONTROLS_NO_SDL
static void bh_step_quick_menu_chord(bool raw_back, bool raw_start, uint32_t now_ms, bool *out_back, bool *out_start) {
    const bool any_down = raw_back || raw_start;
    const bool both_down = raw_back && raw_start;
    bool eff_back = false;
    bool eff_start = false;

    if (g_chord_state == BH_QM_CHORD_LATCHED) {
        if (!any_down) {
            g_chord_state = BH_QM_CHORD_IDLE;
        }
    } else if (both_down) {
        g_chord_state = BH_QM_CHORD_LATCHED;
        g_chord_tap_btn = 0;
        g_chord_tap_until_ms = 0u;
        if ((now_ms - g_quick_menu_last_trigger_ms) >= 400u) {
            g_quick_menu_last_trigger_ms = now_ms;
            atomic_store(&g_quick_menu_chord_pending, true);
            fprintf(stderr, "[QuickMenu] Select+Start chord triggered\n");
        }
    } else if (g_chord_state == BH_QM_CHORD_IDLE) {
        if (raw_back) {
            g_chord_state = BH_QM_CHORD_PENDING_BACK;
            g_chord_since_ms = now_ms;
        } else if (raw_start) {
            g_chord_state = BH_QM_CHORD_PENDING_START;
            g_chord_since_ms = now_ms;
        }
    } else if (g_chord_state == BH_QM_CHORD_PENDING_BACK) {
        if (!raw_back) {
            g_chord_state = BH_QM_CHORD_IDLE;
            g_chord_tap_btn = 1;
            g_chord_tap_until_ms = now_ms + 75u;
        } else if ((now_ms - g_chord_since_ms) >= 110u) {
            g_chord_state = BH_QM_CHORD_PASSTHROUGH;
            eff_back = true;
        }
    } else if (g_chord_state == BH_QM_CHORD_PENDING_START) {
        if (!raw_start) {
            g_chord_state = BH_QM_CHORD_IDLE;
            g_chord_tap_btn = 2;
            g_chord_tap_until_ms = now_ms + 75u;
        } else if ((now_ms - g_chord_since_ms) >= 110u) {
            g_chord_state = BH_QM_CHORD_PASSTHROUGH;
            eff_start = true;
        }
    } else if (g_chord_state == BH_QM_CHORD_PASSTHROUGH) {
        if (!any_down) {
            g_chord_state = BH_QM_CHORD_IDLE;
        } else {
            eff_back = raw_back;
            eff_start = raw_start;
        }
    }

    if (g_chord_tap_btn != 0) {
        if ((int32_t)(g_chord_tap_until_ms - now_ms) > 0 && g_chord_state != BH_QM_CHORD_LATCHED) {
            if (g_chord_tap_btn == 1) eff_back = true;
            if (g_chord_tap_btn == 2) eff_start = true;
        } else {
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
        }
    }

    if (out_back) *out_back = eff_back;
    if (out_start) *out_start = eff_start;
}
#endif

bool BhControls_CheckQuickMenuChord(void) {
    if (atomic_exchange(&g_quick_menu_chord_pending, false)) {
        return true;
    }
#ifndef BH_CONTROLS_NO_SDL
    const uint32_t now_ms = bh_controls_ticks_ms();
    const uint32_t last_poll = (uint32_t)atomic_load_explicit(&g_last_poll_ms, memory_order_acquire);
    if (atomic_load(&g_overlay_open) || (now_ms - last_poll) > 100u) {
        bool any_back = false;
        bool any_start = false;
        for (int i = 0; i < BH_MAX_PADS; i++) {
            if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
                if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_BACK)) any_back = true;
                if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_START)) any_start = true;
            } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
                int nb = SDL_JoystickNumButtons(g_raw_joysticks[i]);
                if (nb >= 8) {
                    if (SDL_JoystickGetButton(g_raw_joysticks[i], 6)) any_back = true;
                    if (SDL_JoystickGetButton(g_raw_joysticks[i], 7)) any_start = true;
                }
            }
        }
        bool eb = false, es = false;
        lock_chord();
        bh_step_quick_menu_chord(any_back, any_start, now_ms, &eb, &es);
        unlock_chord();
        return atomic_exchange(&g_quick_menu_chord_pending, false);
    }
#endif
    return false;
}

void BhControls_Init(void) {
    memset(g_pad_state, 0, sizeof(g_pad_state));
    memset(g_last_xbox, 0, sizeof(g_last_xbox));
    memset(g_kb_state, 0, sizeof(g_kb_state));
    memset(g_raw_key_down, 0, sizeof(g_raw_key_down));
    lock_modern();
    memset(&g_modern_state, 0, sizeof(g_modern_state));
    g_modern_state.mouse_norm_x = 0.5f;
    g_modern_state.mouse_norm_y = 0.5f;
    unlock_modern();
    atomic_store_explicit(&g_menu_mode, false, memory_order_release);
    g_capture_action = -1;
#ifndef BH_CONTROLS_NO_SDL
    g_chord_state = BH_QM_CHORD_IDLE;
    g_chord_tap_btn = 0;
    g_chord_tap_until_ms = 0u;
#endif
    atomic_store(&g_quick_menu_chord_pending, false);

#ifndef BH_CONTROLS_NO_SDL
    for (int i = 0; i < BH_MAX_PADS; i++) {
        g_controllers[i] = NULL;
        g_raw_joysticks[i] = NULL;
        g_pad_state[i].errnum = (i == 0) ? 0 : 1;
    }
    int n = SDL_NumJoysticks();
    int slot = 0;
    for (int i = 0; i < n && slot < BH_MAX_PADS; i++) {
        if (SDL_IsGameController(i)) {
            g_controllers[slot] = SDL_GameControllerOpen(i);
            if (g_controllers[slot]) {
                g_pad_state[slot].errnum = 0;
                slot++;
            }
        }
    }
    for (int i = 0; i < n && slot < BH_MAX_PADS; i++) {
        if (!SDL_IsGameController(i)) {
            SDL_Joystick *raw = NULL;
            if (bh_joystick_looks_like_gamepad_open(i, &raw) && raw) {
                g_raw_joysticks[slot] = raw;
                g_pad_state[slot].errnum = 0;
                slot++;
            }
        }
    }
#endif
    atomic_store(&g_overlay_open, false);
    g_mouse_move_accum = 0.0f;
    g_mouse_accum_start_ms = 0u;
    atomic_store(&g_active_device,
                 BhControls_HasAnyConnectedController() ? BH_INPUT_DEVICE_CONTROLLER : BH_INPUT_DEVICE_MKB);
}

void BhControls_FlushMouseDelta(void) {
    lock_modern();
    g_modern_state.mouse_dx = 0.0f;
    g_modern_state.mouse_dy = 0.0f;
    unlock_modern();
}

void BhControls_SetOverlayOpen(bool open) {
    atomic_store(&g_overlay_open, open);
    if (open) {
        g_mouse_move_accum = 0.0f;
    }
}

void BhControls_SetActiveInputDevice(BhInputDevice device) {
    int prev = atomic_exchange(&g_active_device, (int)device);
    if (prev != (int)device) {
        g_mouse_move_accum = 0.0f;
        BhControls_FlushMouseDelta();
    }
}

BhInputDevice BhControls_GetActiveInputDevice(void) {
    return (BhInputDevice)atomic_load(&g_active_device);
}

void BhControls_NoteControllerActivity(void) {
    if (atomic_load(&g_overlay_open)) return;
    BhControls_SetActiveInputDevice(BH_INPUT_DEVICE_CONTROLLER);
}

void BhControls_NoteMkbActivity(void) {
    if (atomic_load(&g_overlay_open)) return;
    BhControls_SetActiveInputDevice(BH_INPUT_DEVICE_MKB);
}

BhControlProfile BhControls_GetEffectiveProfile(const BhControlConfig *cfg) {
    if (!cfg) {
        return (BhControls_GetActiveInputDevice() == BH_INPUT_DEVICE_MKB)
            ? BH_PROFILE_MKB
            : BH_PROFILE_MODERN;
    }
    if (cfg->custom_controls || stricmp_ascii(cfg->profile_name, "Custom") == 0) {
        return BH_PROFILE_CUSTOM;
    }
    if (BhControls_GetActiveInputDevice() == BH_INPUT_DEVICE_MKB) {
        return BH_PROFILE_MKB;
    }
    return cfg->classic_controls ? BH_PROFILE_CLASSIC : BH_PROFILE_MODERN;
}

const char *BhControls_ActiveModeDisplayName(const BhControlConfig *cfg) {
    BhControlProfile eff = BhControls_GetEffectiveProfile(cfg);
    switch (eff) {
    case BH_PROFILE_CUSTOM:  return "Custom";
    case BH_PROFILE_MKB:     return "MKB (Mouse & Keyboard)";
    case BH_PROFILE_CLASSIC: return "Classic (Controller)";
    case BH_PROFILE_MODERN:
    default:                 return "Modern (Controller)";
    }
}

void BhControls_Shutdown(void) {
#ifndef BH_CONTROLS_NO_SDL
    for (int i = 0; i < BH_MAX_PADS; i++) {
        if (g_controllers[i]) {
            SDL_GameControllerClose(g_controllers[i]);
            g_controllers[i] = NULL;
        }
        if (g_raw_joysticks[i]) {
            SDL_JoystickClose(g_raw_joysticks[i]);
            g_raw_joysticks[i] = NULL;
        }
    }
#endif
}

void BhControls_SetKeyboardBit(int key_action, bool pressed) {
    if (key_action >= 0 && key_action < BH_KB_COUNT) {
        g_kb_state[key_action] = pressed;
    }
}

void BhControls_SetKeyScancode(int scancode, bool pressed) {
    if (scancode >= 0 && scancode < 512) {
        g_raw_key_down[scancode] = pressed ? 1 : 0;
        if (pressed && scancode > 0 && !bh_is_hotkey_scancode(scancode)) {
            BhControls_NoteMkbActivity();
        }
    }
}

void BhControls_FeedMouseMotion(float dx, float dy, float norm_x, float norm_y) {
    float abs_delta = fabsf(dx) + fabsf(dy);
    if (!atomic_load(&g_overlay_open) && abs_delta > 0.0f) {
        if (abs_delta >= 3.0f) {
            g_mouse_move_accum = 0.0f;
            BhControls_NoteMkbActivity();
        } else {
            uint32_t now = bh_controls_ticks_ms();
            if (g_mouse_move_accum <= 0.0f || (now - g_mouse_accum_start_ms) > 250u) {
                g_mouse_move_accum = 0.0f;
                g_mouse_accum_start_ms = now;
            }
            g_mouse_move_accum += abs_delta;
            if (g_mouse_move_accum >= 6.0f) {
                g_mouse_move_accum = 0.0f;
                BhControls_NoteMkbActivity();
            }
        }
    }
    lock_modern();
    g_modern_state.mouse_dx += dx;
    g_modern_state.mouse_dy += dy;
    if (norm_x >= 0.0f && norm_x <= 1.0f) g_modern_state.mouse_norm_x = norm_x;
    if (norm_y >= 0.0f && norm_y <= 1.0f) g_modern_state.mouse_norm_y = norm_y;
    unlock_modern();
}

void BhControls_FeedMouseButton(int button, bool pressed) {
    if (pressed) {
        BhControls_NoteMkbActivity();
    }
    lock_modern();
    if (button == 1) {
        g_modern_state.mouse_lmb_held = pressed;
        if (pressed && !g_prev_lmb) {
            g_modern_state.menu_accept_edge = true;
        }
        g_prev_lmb = pressed;
    } else if (button == 3) {
        g_modern_state.mouse_rmb_held = pressed;
        if (pressed && !g_prev_rmb) {
            g_modern_state.menu_back_edge = true;
        }
        g_prev_rmb = pressed;
    }
    unlock_modern();
}

void BhControls_FeedMouseWheel(int wheel_y) {
    if (wheel_y == 0) return;
    BhControls_NoteMkbActivity();
    int dir = (wheel_y > 0) ? 1 : -1;
    bool q_held = (g_raw_key_down[BH_SC_Q] != 0);
    lock_modern();
    if (q_held) {
        g_modern_state.gadget_cycle_delta += dir;
    } else {
        g_modern_state.weapon_cycle_delta += dir;
    }
    unlock_modern();
}

void BhControls_SetMenuMode(bool in_menu) {
    atomic_store_explicit(&g_menu_mode, in_menu, memory_order_release);
}

bool BhControls_IsMenuMode(void) {
    return atomic_load_explicit(&g_menu_mode, memory_order_acquire);
}

void BhControls_BeginCapture(int kb_action) {
    if (kb_action < 0 || kb_action >= BH_KB_COUNT) return;
    g_capture_action = kb_action;
    BhRawControllerSnapshot snap;
    sample_raw_controller(0, &snap);
    memcpy(g_capture_gc_baseline, snap.gc_axes, sizeof(g_capture_gc_baseline));
    memcpy(g_capture_joy_baseline, snap.joy_axes, sizeof(g_capture_joy_baseline));
}

void BhControls_CancelCapture(void) {
    g_capture_action = -1;
}

bool BhControls_IsCapturing(int *out_kb_action) {
    if (out_kb_action) *out_kb_action = g_capture_action;
    return g_capture_action >= 0;
}

bool BhControls_PollCapture(BhControlConfig *cfg) {
    if (!cfg || g_capture_action < 0 || g_capture_action >= BH_KB_COUNT) {
        return false;
    }

    BhRawControllerSnapshot snap;
    sample_raw_controller(0, &snap);

    if (snap.key_down[BH_SC_ESCAPE]) {
        g_capture_action = -1;
        return false;
    }

    BhCustomBinding found = { BH_BIND_NONE, 0, 0 };
    bool matched = false;

    for (int b = 0; b < 24 && !matched; b++) {
        if (snap.gc_buttons[b]) {
            found = (BhCustomBinding){ BH_BIND_GC_BUTTON, (int16_t)b, 0 };
            matched = true;
        }
    }
    for (int a = 0; a < 8 && !matched; a++) {
        float v = snap.gc_axes[a];
        float base = g_capture_gc_baseline[a];
        if (fabsf(v) >= 0.65f && fabsf(v - base) >= 0.40f) {
            found = (BhCustomBinding){ BH_BIND_GC_AXIS, (int16_t)a, (v < 0.0f) ? (int8_t)-1 : (int8_t)+1 };
            matched = true;
        }
    }
    for (int h = 0; h < 4 && !matched; h++) {
        if (snap.joy_hats[h] != 0) {
            int8_t dir = (int8_t)(snap.joy_hats[h] & 0x0Fu);
            if (dir & 1) dir = 1;
            else if (dir & 2) dir = 2;
            else if (dir & 4) dir = 4;
            else if (dir & 8) dir = 8;
            if (dir != 0) {
                found = (BhCustomBinding){ BH_BIND_JOY_HAT, (int16_t)h, dir };
                matched = true;
            }
        }
    }
    for (int b = 0; b < 32 && !matched; b++) {
        if (snap.joy_buttons[b]) {
            found = (BhCustomBinding){ BH_BIND_JOY_BUTTON, (int16_t)b, 0 };
            matched = true;
        }
    }
    for (int a = 0; a < 16 && !matched; a++) {
        float v = snap.joy_axes[a];
        float base = g_capture_joy_baseline[a];
        if (fabsf(v) >= 0.65f && fabsf(v - base) >= 0.40f) {
            found = (BhCustomBinding){ BH_BIND_JOY_AXIS, (int16_t)a, (v < 0.0f) ? (int8_t)-1 : (int8_t)+1 };
            matched = true;
        }
    }
    for (int k = 4; k < 512 && !matched; k++) {
        if (k == BH_SC_ESCAPE) continue;
        if (snap.key_down[k]) {
            found = (BhCustomBinding){ BH_BIND_KEY, (int16_t)k, 0 };
            matched = true;
        }
    }

    if (matched) {
        cfg->custom_bindings[g_capture_action] = found;
        g_capture_action = -1;
        return true;
    }
    return false;
}

void BhControls_Poll(const BhControlConfig *cfg) {
#ifndef BH_CONTROLS_NO_SDL
    atomic_store_explicit(&g_last_poll_ms, (unsigned int)bh_controls_ticks_ms(), memory_order_release);
    int n = SDL_NumJoysticks();
    for (int i = 0; i < BH_MAX_PADS; i++) {
        if (g_controllers[i] && !SDL_GameControllerGetAttached(g_controllers[i])) {
            SDL_GameControllerClose(g_controllers[i]);
            g_controllers[i] = NULL;
        }
        if (g_raw_joysticks[i] && !SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            SDL_JoystickClose(g_raw_joysticks[i]);
            g_raw_joysticks[i] = NULL;
        }
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int j = 0; j < n; j++) {
            const bool is_gc = (SDL_IsGameController(j) == SDL_TRUE);
            if ((pass == 0 && !is_gc) || (pass == 1 && is_gc)) {
                continue;
            }
            bool already = false;
            SDL_JoystickID jid = SDL_JoystickGetDeviceInstanceID(j);
            for (int i = 0; i < BH_MAX_PADS; i++) {
                SDL_Joystick *joy = NULL;
                if (g_controllers[i]) joy = SDL_GameControllerGetJoystick(g_controllers[i]);
                else if (g_raw_joysticks[i]) joy = g_raw_joysticks[i];
                if (joy && SDL_JoystickInstanceID(joy) == jid) {
                    already = true;
                    break;
                }
            }
            if (!already) {
                if (is_gc && !g_controllers[0] && g_raw_joysticks[0]) {
                    for (int k = 1; k < BH_MAX_PADS; k++) {
                        if (!g_controllers[k] && !g_raw_joysticks[k]) {
                            bh_swap_pad_slots(0, k);
                            break;
                        }
                    }
                }
                for (int i = 0; i < BH_MAX_PADS; i++) {
                    if (!g_controllers[i] && !g_raw_joysticks[i]) {
                        if (is_gc) {
                            g_controllers[i] = SDL_GameControllerOpen(j);
                        } else {
                            SDL_Joystick *raw = NULL;
                            if (bh_joystick_looks_like_gamepad_open(j, &raw) && raw) {
                                g_raw_joysticks[i] = raw;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
#endif

    BhControlConfig local_cfg;
    if (!cfg) {
        BhControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

#ifndef BH_CONTROLS_NO_SDL
    {
        const float trig_act = fmaxf(cfg->trigger_threshold, 0.30f);
        const float stick_act = fmaxf(cfg->stick_deadzone + 0.12f, 0.30f);
        const bool slot0_active = bh_slot_has_activity(0, trig_act, stick_act);
        bool any_pad_active = slot0_active;
        for (int i = 1; i < BH_MAX_PADS; i++) {
            if (bh_slot_has_activity(i, trig_act, stick_act)) {
                any_pad_active = true;
                if (!slot0_active) {
                    bh_swap_pad_slots(0, i);
                }
                break;
            }
        }
        if (!atomic_load(&g_overlay_open) && any_pad_active) {
            BhControls_NoteControllerActivity();
        }
    }
#endif

    BhControlProfile prof = BhControls_GetEffectiveProfile(cfg);
    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.95f) ? cfg->stick_deadzone : 0.15f;
    float tt = (cfg->trigger_threshold >= 0.0f && cfg->trigger_threshold < 0.95f) ? cfg->trigger_threshold : 0.25f;

    for (int p = 0; p < BH_MAX_PADS; p++) {
        BhXboxInput xb;
        memset(&xb, 0, sizeof(xb));

#ifndef BH_CONTROLS_NO_SDL
        SDL_GameController *gc = g_controllers[p];
        if (gc && SDL_GameControllerGetAttached(gc)) {
            xb.a           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A) != 0;
            xb.b           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B) != 0;
            xb.x           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_X) != 0;
            xb.y           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_Y) != 0;
            xb.lb          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
            xb.rb          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;
            xb.back_select = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_BACK) != 0;
            xb.start       = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_START) != 0;
            xb.dpad_up     = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
            xb.dpad_down   = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
            xb.dpad_left   = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
            xb.dpad_right  = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;

            xb.lt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
            xb.rt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
            xb.lx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            xb.ly = -(float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            xb.rx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
            xb.ry = -(float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        } else if (g_raw_joysticks[p] && SDL_JoystickGetAttached(g_raw_joysticks[p])) {
            bh_read_raw_joystick_to_xbox(g_raw_joysticks[p], &xb);
        }
        if (p == 0) {
            bool eb = false, es = false;
            lock_chord();
            bh_step_quick_menu_chord(xb.back_select, xb.start, bh_controls_ticks_ms(), &eb, &es);
            unlock_chord();
            xb.back_select = eb;
            xb.start = es;
        } else if (xb.back_select && xb.start) {
            const uint32_t now_ms = bh_controls_ticks_ms();
            xb.back_select = false;
            xb.start = false;
            lock_chord();
            g_chord_state = BH_QM_CHORD_LATCHED;
            if ((now_ms - g_quick_menu_last_trigger_ms) >= 400u) {
                g_quick_menu_last_trigger_ms = now_ms;
                atomic_store(&g_quick_menu_chord_pending, true);
                fprintf(stderr, "[QuickMenu] Select+Start chord triggered (pad %d)\n", p);
            }
            unlock_chord();
        }
#endif

        if (p == 0 && prof == BH_PROFILE_CUSTOM) {
            if (g_kb_state[BH_KB_A])       xb.a = true;
            if (g_kb_state[BH_KB_B])       xb.x = true;
            if (g_kb_state[BH_KB_C_RIGHT]) xb.b = true;
            if (g_kb_state[BH_KB_C_LEFT])  xb.y = true;
            if (g_kb_state[BH_KB_C_UP])    xb.lb = true;
            if (g_kb_state[BH_KB_C_DOWN])  xb.rb = true;
            if (g_kb_state[BH_KB_Z])       xb.lt = 1.0f;
            if (g_kb_state[BH_KB_R])       xb.rt = 1.0f;
            if (g_kb_state[BH_KB_L])       xb.back_select = true;
            if (g_kb_state[BH_KB_START])   xb.start = true;
            if (g_kb_state[BH_KB_DPAD_UP])    xb.dpad_up = true;
            if (g_kb_state[BH_KB_DPAD_DOWN])  xb.dpad_down = true;
            if (g_kb_state[BH_KB_DPAD_LEFT])  xb.dpad_left = true;
            if (g_kb_state[BH_KB_DPAD_RIGHT]) xb.dpad_right = true;
            if (g_kb_state[BH_KB_STICK_LEFT])  xb.lx -= 1.0f;
            if (g_kb_state[BH_KB_STICK_RIGHT]) xb.lx += 1.0f;
            if (g_kb_state[BH_KB_STICK_UP])    xb.ly += 1.0f;
            if (g_kb_state[BH_KB_STICK_DOWN])  xb.ly -= 1.0f;
        }

        g_last_xbox[p] = xb;

        if (prof == BH_PROFILE_CUSTOM) {
            BhRawControllerSnapshot snap;
            sample_raw_controller(p, &snap);
            BhControls_MapCustomToN64(&snap, cfg, &g_pad_state[p]);
            if (p == 0) {
                BhXboxInput kb_only;
                memset(&kb_only, 0, sizeof(kb_only));
                kb_only.a = g_kb_state[BH_KB_A];
                kb_only.x = g_kb_state[BH_KB_B];
                kb_only.b = g_kb_state[BH_KB_C_RIGHT];
                kb_only.y = g_kb_state[BH_KB_C_LEFT];
                kb_only.lb = g_kb_state[BH_KB_C_UP];
                kb_only.rb = g_kb_state[BH_KB_C_DOWN];
                kb_only.lt = g_kb_state[BH_KB_Z] ? 1.0f : 0.0f;
                kb_only.rt = g_kb_state[BH_KB_R] ? 1.0f : 0.0f;
                kb_only.back_select = g_kb_state[BH_KB_L];
                kb_only.start = g_kb_state[BH_KB_START];
                kb_only.dpad_up = g_kb_state[BH_KB_DPAD_UP];
                kb_only.dpad_down = g_kb_state[BH_KB_DPAD_DOWN];
                kb_only.dpad_left = g_kb_state[BH_KB_DPAD_LEFT];
                kb_only.dpad_right = g_kb_state[BH_KB_DPAD_RIGHT];
                if (g_kb_state[BH_KB_STICK_LEFT])  kb_only.lx -= 1.0f;
                if (g_kb_state[BH_KB_STICK_RIGHT]) kb_only.lx += 1.0f;
                if (g_kb_state[BH_KB_STICK_UP])    kb_only.ly += 1.0f;
                if (g_kb_state[BH_KB_STICK_DOWN])  kb_only.ly -= 1.0f;
                BhN64Pad kb_pad;
                BhControls_MapXboxToN64(&kb_only, cfg, &kb_pad);
                g_pad_state[0].buttons |= kb_pad.buttons;
                if (g_pad_state[0].stick_x == 0) g_pad_state[0].stick_x = kb_pad.stick_x;
                if (g_pad_state[0].stick_y == 0) g_pad_state[0].stick_y = kb_pad.stick_y;
            }
        } else if (prof == BH_PROFILE_MOUSE_KEYBOARD && p == 0) {
            float mx = (g_raw_key_down[BH_SC_D] ? 1.0f : 0.0f) - (g_raw_key_down[BH_SC_A] ? 1.0f : 0.0f);
            float my = (g_raw_key_down[BH_SC_W] ? 1.0f : 0.0f) - (g_raw_key_down[BH_SC_S] ? 1.0f : 0.0f);
            float len = sqrtf(mx * mx + my * my);
            if (len > 1.0f) {
                mx /= len;
                my /= len;
            }
            BhN64Pad mkb_pad;
            memset(&mkb_pad, 0, sizeof(mkb_pad));
            mkb_pad.stick_x = (int8_t)lroundf(mx * (float)BH_N64_STICK_MAX);
            mkb_pad.stick_y = (int8_t)lroundf(my * (float)BH_N64_STICK_MAX);
            if (g_raw_key_down[BH_SC_UP])     mkb_pad.buttons |= BH_N64_DPAD_UP;
            if (g_raw_key_down[BH_SC_DOWN])   mkb_pad.buttons |= BH_N64_DPAD_DOWN;
            if (g_raw_key_down[BH_SC_LEFT])   mkb_pad.buttons |= BH_N64_DPAD_LEFT;
            if (g_raw_key_down[BH_SC_RIGHT])  mkb_pad.buttons |= BH_N64_DPAD_RIGHT;
            if (g_raw_key_down[BH_SC_SPACE])  mkb_pad.buttons |= BH_N64_A;
            if (g_raw_key_down[BH_SC_F])      mkb_pad.buttons |= BH_N64_B;
            if (g_raw_key_down[BH_SC_C])      mkb_pad.buttons |= BH_N64_C_DOWN;
            if (g_raw_key_down[BH_SC_RETURN]) mkb_pad.buttons |= BH_N64_A | BH_N64_START;
            if (g_raw_key_down[BH_SC_ESCAPE]) mkb_pad.buttons |= BH_N64_START;
            const bool menu_mode = atomic_load_explicit(&g_menu_mode, memory_order_acquire);
            if (!menu_mode) {
                if (g_modern_state.mouse_lmb_held) mkb_pad.buttons |= BH_N64_Z;
                if (g_modern_state.mouse_rmb_held) mkb_pad.buttons |= BH_N64_R;
            }
            g_pad_state[0] = mkb_pad;

            lock_modern();
            g_modern_state.move_x = mx;
            g_modern_state.move_y = my;
            g_modern_state.right_stick_x = 0.0f;
            g_modern_state.right_stick_y = 0.0f;
            g_modern_state.fire_held = g_modern_state.mouse_lmb_held;
            g_modern_state.aim_held = g_modern_state.mouse_rmb_held;
            g_modern_state.jump_held = (g_raw_key_down[BH_SC_SPACE] != 0);
            g_modern_state.crouch_held = (g_raw_key_down[BH_SC_C] != 0);
            g_modern_state.use_held = (g_raw_key_down[BH_SC_F] != 0);
            g_modern_state.reload_held = (g_raw_key_down[BH_SC_R] != 0);
            g_modern_state.pause_held = (g_raw_key_down[BH_SC_ESCAPE] != 0);

            bool key_e = (g_raw_key_down[BH_SC_E] != 0);
            bool key_tab = (g_raw_key_down[BH_SC_TAB] != 0);
            bool key_z = (g_raw_key_down[BH_SC_Z] != 0);
            bool key_x = (g_raw_key_down[BH_SC_X] != 0);
            if (key_e && !g_prev_key_e)     g_modern_state.switch_weapon_gadget_edge = true;
            if (key_tab && !g_prev_key_tab) g_modern_state.objectives_edge = true;
            if (key_z && !g_prev_key_z) {
                if (g_raw_key_down[BH_SC_Q]) g_modern_state.gadget_cycle_delta -= 1;
                else                          g_modern_state.weapon_cycle_delta -= 1;
            }
            if (key_x && !g_prev_key_x) {
                if (g_raw_key_down[BH_SC_Q]) g_modern_state.gadget_cycle_delta += 1;
                else                          g_modern_state.weapon_cycle_delta += 1;
            }
            unlock_modern();
            g_prev_key_e = key_e;
            g_prev_key_tab = key_tab;
            g_prev_key_z = key_z;
            g_prev_key_x = key_x;
        } else {
            BhControlConfig map_cfg = *cfg;
            map_cfg.classic_controls = (prof == BH_PROFILE_CLASSIC);
            snprintf(map_cfg.profile_name, sizeof(map_cfg.profile_name), "%s",
                     (prof == BH_PROFILE_CLASSIC) ? "Classic" : "Modern");
            BhControls_MapXboxToN64(&xb, &map_cfg, &g_pad_state[p]);

            if (p == 0 && prof == BH_PROFILE_MODERN) {
                lock_modern();
                g_modern_state.move_x = apply_radial_or_axis_deadzone(clampf_unit(xb.lx), dz);
                g_modern_state.move_y = apply_radial_or_axis_deadzone(clampf_unit(xb.ly), dz);
                g_modern_state.right_stick_x = apply_radial_or_axis_deadzone(clampf_unit(xb.rx), dz);
                g_modern_state.right_stick_y = apply_radial_or_axis_deadzone(clampf_unit(xb.ry), dz);
                g_modern_state.fire_held = (xb.rt >= tt);
                g_modern_state.aim_held = (xb.lt >= tt);
                g_modern_state.jump_held = xb.a;
                g_modern_state.crouch_held = xb.b;
                g_modern_state.use_held = xb.x;
                g_modern_state.reload_held = xb.x;
                g_modern_state.pause_held = xb.start;

                if (xb.y && !g_prev_xb_y)                g_modern_state.switch_weapon_gadget_edge = true;
                if (xb.back_select && !g_prev_xb_select) g_modern_state.objectives_edge = true;
                if (xb.dpad_up && !g_prev_xb_dpad_up)       g_modern_state.weapon_cycle_delta += 1;
                if (xb.dpad_down && !g_prev_xb_dpad_down)   g_modern_state.weapon_cycle_delta -= 1;
                if (xb.dpad_right && !g_prev_xb_dpad_right) g_modern_state.gadget_cycle_delta += 1;
                if (xb.dpad_left && !g_prev_xb_dpad_left)   g_modern_state.gadget_cycle_delta -= 1;
                unlock_modern();
                g_prev_xb_y = xb.y;
                g_prev_xb_select = xb.back_select;
                g_prev_xb_dpad_up = xb.dpad_up;
                g_prev_xb_dpad_down = xb.dpad_down;
                g_prev_xb_dpad_left = xb.dpad_left;
                g_prev_xb_dpad_right = xb.dpad_right;
            }
        }
    }
}

void BhControls_GetN64Pad(int port, BhN64Pad *out) {
    if (!out) return;
    if (port < 0 || port >= BH_MAX_PADS) {
        memset(out, 0, sizeof(*out));
        out->errnum = 1;
        return;
    }
    *out = g_pad_state[port];
}

void BhControls_GetLastXboxInput(int port, BhXboxInput *out) {
    if (!out) return;
    if (port < 0 || port >= BH_MAX_PADS) {
        memset(out, 0, sizeof(*out));
        return;
    }
    *out = g_last_xbox[port];
}

void BhControls_PeekModernInput(BhModernInputState *out) {
    if (!out) return;
    lock_modern();
    *out = g_modern_state;
    unlock_modern();
}

void BhControls_ConsumeModernInput(BhModernInputState *out) {
    if (!out) return;
    lock_modern();
    *out = g_modern_state;
    g_modern_state.mouse_dx = 0.0f;
    g_modern_state.mouse_dy = 0.0f;
    g_modern_state.switch_weapon_gadget_edge = false;
    g_modern_state.objectives_edge = false;
    g_modern_state.menu_accept_edge = false;
    g_modern_state.menu_back_edge = false;
    g_modern_state.weapon_cycle_delta = 0;
    g_modern_state.gadget_cycle_delta = 0;
    unlock_modern();
}

bool BhControls_HasAnyConnectedController(void) {
#ifndef BH_CONTROLS_NO_SDL
    for (int i = 0; i < BH_MAX_PADS; i++) {
        if ((g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) ||
            (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i]))) {
            return true;
        }
    }
#endif
    return false;
}

void BhControls_GetControllerName(int port, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    buf[0] = '\0';
#ifndef BH_CONTROLS_NO_SDL
    if (port >= 0 && port < BH_MAX_PADS) {
        if (g_controllers[port] && SDL_GameControllerGetAttached(g_controllers[port])) {
            const char *name = SDL_GameControllerName(g_controllers[port]);
            snprintf(buf, (size_t)buf_size, "%s", (name && name[0]) ? name : "Gamepad");
            return;
        }
        if (g_raw_joysticks[port] && SDL_JoystickGetAttached(g_raw_joysticks[port])) {
            const char *name = SDL_JoystickName(g_raw_joysticks[port]);
            snprintf(buf, (size_t)buf_size, "%s (Generic HID/USB)", (name && name[0]) ? name : "Joystick");
            return;
        }
    }
#else
    (void)port;
#endif
    snprintf(buf, (size_t)buf_size, "%s", "None");
}

void BhControls_SetRumble(int port, float low_freq, float high_freq, uint32_t duration_ms) {
#ifndef BH_CONTROLS_NO_SDL
    if (port < 0 || port >= BH_MAX_PADS || !g_controllers[port]) return;
    uint16_t lo = (uint16_t)(clampf_unit(low_freq < 0.0f ? 0.0f : low_freq) * 65535.0f);
    uint16_t hi = (uint16_t)(clampf_unit(high_freq < 0.0f ? 0.0f : high_freq) * 65535.0f);
    SDL_GameControllerRumble(g_controllers[port], lo, hi, duration_ms);
#else
    (void)port; (void)low_freq; (void)high_freq; (void)duration_ms;
#endif
}
