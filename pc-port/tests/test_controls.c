#include "port/controls.h"
#include "port/menu_mouse.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BH_CHECK(cond)                                                          \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "CHECK FAILED (%s:%d): %s\n", __FILE__, __LINE__, #cond); \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

static void test_profile_parsing(void) {
    BH_CHECK(BhControls_ParseProfile(NULL) == BH_PROFILE_MODERN);
    BH_CHECK(BhControls_ParseProfile("") == BH_PROFILE_MODERN);
    BH_CHECK(BhControls_ParseProfile("Auto") == BH_PROFILE_MODERN);
    BH_CHECK(BhControls_ParseProfile("Retro N64") == BH_PROFILE_CLASSIC);
    BH_CHECK(BhControls_ParseProfile("Classic") == BH_PROFILE_CLASSIC);
    BH_CHECK(BhControls_ParseProfile("Modern Twin Stick") == BH_PROFILE_MODERN);
    BH_CHECK(BhControls_ParseProfile("modern_twin_stick") == BH_PROFILE_MODERN);
    BH_CHECK(BhControls_ParseProfile("Modern") == BH_PROFILE_MODERN);
    BH_CHECK(BhControls_ParseProfile("Mouse & Keyboard") == BH_PROFILE_MKB);
    BH_CHECK(BhControls_ParseProfile("mkb") == BH_PROFILE_MKB);
    BH_CHECK(BhControls_ParseProfile("Custom") == BH_PROFILE_CUSTOM);
    BH_CHECK(strcmp(BhControls_ProfileDisplayName(BH_PROFILE_MKB), "MKB") == 0);
}

static void test_retro_mapping_and_swaps(void) {
    BhControlConfig cfg;
    BhControls_InitDefaultConfig(&cfg);
    cfg.classic_controls = true;

    BhXboxInput in;
    memset(&in, 0, sizeof(in));
    in.a = true;
    in.x = true;
    in.start = true;
    in.lt = 1.0f;         /* Default Z */
    in.back_select = true;/* Default L */
    in.rt = 1.0f;         /* R */
    in.rx = 1.0f;         /* C-Right */
    in.lx = 1.0f;
    in.dpad_up = true;

    BhN64Pad pad;
    BhControls_MapXboxToN64(&in, &cfg, &pad);
    BH_CHECK((pad.buttons & BH_N64_A) != 0);
    BH_CHECK((pad.buttons & BH_N64_B) != 0);
    BH_CHECK((pad.buttons & BH_N64_START) != 0);
    BH_CHECK((pad.buttons & BH_N64_Z) != 0);
    BH_CHECK((pad.buttons & BH_N64_L) != 0);
    BH_CHECK((pad.buttons & BH_N64_R) != 0);
    BH_CHECK((pad.buttons & BH_N64_C_RIGHT) != 0);
    BH_CHECK((pad.buttons & BH_N64_DPAD_UP) != 0);
    BH_CHECK(pad.stick_x == BH_N64_STICK_MAX);
    BH_CHECK(pad.stick_y == 0);

    /* swap_z_and_l flips LT->L and Select->Z */
    memset(&in, 0, sizeof(in));
    in.lt = 1.0f;
    cfg.swap_z_and_l = true;
    BhControls_MapXboxToN64(&in, &cfg, &pad);
    BH_CHECK((pad.buttons & BH_N64_L) != 0);
    BH_CHECK((pad.buttons & BH_N64_Z) == 0);

    memset(&in, 0, sizeof(in));
    in.back_select = true;
    BhControls_MapXboxToN64(&in, &cfg, &pad);
    BH_CHECK((pad.buttons & BH_N64_Z) != 0);
    BH_CHECK((pad.buttons & BH_N64_L) == 0);

    /* swap_left_stick_and_dpad swaps Left Stick <-> N64 D-Pad and D-Pad <-> N64 Analog Stick */
    cfg.swap_z_and_l = false;
    cfg.swap_left_stick_and_dpad = true;
    memset(&in, 0, sizeof(in));
    in.dpad_right = true;
    in.dpad_up = true;
    in.ly = -1.0f;
    BhControls_MapXboxToN64(&in, &cfg, &pad);
    BH_CHECK((pad.buttons & BH_N64_DPAD_DOWN) != 0);
    BH_CHECK(pad.stick_x > 50 && pad.stick_y > 50);
}

static void test_deadzone_and_sensitivity(void) {
    BhControlConfig cfg;
    BhControls_InitDefaultConfig(&cfg);
    cfg.stick_deadzone = 0.20f;

    BhXboxInput in;
    memset(&in, 0, sizeof(in));
    in.lx = 0.10f;
    in.ly = -0.19f;
    BhN64Pad pad;
    BhControls_MapXboxToN64(&in, &cfg, &pad);
    BH_CHECK(pad.stick_x == 0 && pad.stick_y == 0);

    in.lx = 0.60f;
    BhControls_MapXboxToN64(&in, &cfg, &pad);
    BH_CHECK(pad.stick_x > 35 && pad.stick_x < 50);

    float hip = BhControls_ComputeEffectiveMouseSens(2.0f, false);
    float ads = BhControls_ComputeEffectiveMouseSens(2.0f, true);
    BH_CHECK(fabsf(hip - 2.0f) < 1e-4f);
    BH_CHECK(fabsf(ads - 1.6f) < 1e-4f);
}

static void test_custom_bindings(void) {
    BhControlConfig cfg;
    BhControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Custom");
    cfg.custom_bindings[BH_KB_A] = (BhCustomBinding){ BH_BIND_KEY, 44, 0 }; /* Space */
    cfg.custom_bindings[BH_KB_Z] = (BhCustomBinding){ BH_BIND_JOY_BUTTON, 7, 0 };

    BhRawControllerSnapshot raw;
    memset(&raw, 0, sizeof(raw));
    raw.key_down[44] = 1;
    raw.joy_buttons[7] = 1;
    raw.gc_axes[1] = -1.0f; /* Up */

    BhN64Pad pad;
    BhControls_MapCustomToN64(&raw, &cfg, &pad);
    BH_CHECK((pad.buttons & BH_N64_A) != 0);
    BH_CHECK((pad.buttons & BH_N64_Z) != 0);
    BH_CHECK(pad.stick_y == BH_N64_STICK_MAX);
}

static void test_menu_mouse_projection_and_suppression(void) {
    float nx = 0.0f, ny = 0.0f;

    /* 4:3 (1280x960) full-frame mapping */
    BhMenuMouse_WindowToN64(640.0f, 480.0f, 1280, 960, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);

    /* 16:9 (1920x1080) centered 4:3 box spans x=[240..1680] */
    BhMenuMouse_WindowToN64(960.0f, 540.0f, 1920, 1080, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);
    BhMenuMouse_WindowToN64(240.0f, 0.0f, 1920, 1080, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 0.0f) < 1e-3f);
    BhMenuMouse_WindowToN64(1680.0f, 1080.0f, 1920, 1080, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 240.0f) < 1e-3f);

    /* Virtual 4:3 UI point (232, 172) in 1280x720 (box x=[160..1120]) */
    const float opts_mx = 160.0f + (232.0f / 320.0f) * 960.0f;
    const float opts_my = (172.0f / 240.0f) * 720.0f;
    BhMenuMouse_WindowToN64(opts_mx, opts_my, 1280, 720, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 232.0f) < 1e-3f && fabsf(ny - 172.0f) < 1e-3f);

    /* 21:9 (2560x1080) centered 4:3 box spans x=[560..2000] */
    BhMenuMouse_WindowToN64(560.0f, 540.0f, 2560, 1080, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);
    BhMenuMouse_WindowToN64(2000.0f, 540.0f, 2560, 1080, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);

    /* Non-widescreen (Original 4:3 pillarboxed inside 16:9 / 21:9) uses the same centered 4:3 box */
    BhMenuMouse_WindowToN64(240.0f, 0.0f, 1920, 1080, false, &nx, &ny);
    BH_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 0.0f) < 1e-3f);
    BhMenuMouse_WindowToN64(1680.0f, 1080.0f, 1920, 1080, false, &nx, &ny);
    BH_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 240.0f) < 1e-3f);
    BhMenuMouse_WindowToN64(560.0f, 540.0f, 2560, 1080, false, &nx, &ny);
    BH_CHECK(fabsf(nx - 0.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);
    BhMenuMouse_WindowToN64(2000.0f, 540.0f, 2560, 1080, false, &nx, &ny);
    BH_CHECK(fabsf(nx - 320.0f) < 1e-3f && fabsf(ny - 120.0f) < 1e-3f);

    /* Tall / portrait window (1080x1920, aspect < 4/3) letterboxes 4:3 box into y=[555..1365] */
    BhMenuMouse_WindowToN64(540.0f, 555.0f, 1080, 1920, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 0.0f) < 1e-3f);
    BhMenuMouse_WindowToN64(540.0f, 1365.0f, 1080, 1920, true, &nx, &ny);
    BH_CHECK(fabsf(nx - 160.0f) < 1e-3f && fabsf(ny - 240.0f) < 1e-3f);

    /* Menu mode suppresses LMB->Z and RMB->R in Mouse & Keyboard profile */
    BhControlConfig cfg;
    BhControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Mouse & Keyboard");
    BhControls_Init();
    BhControls_FeedMouseButton(1, true);
    BhControls_FeedMouseButton(3, true);

    BhControls_SetMenuMode(true);
    BH_CHECK(BhControls_IsMenuMode() == true);
    BhControls_Poll(&cfg);
    BhN64Pad pad;
    BhControls_GetN64Pad(0, &pad);
    BH_CHECK((pad.buttons & (BH_N64_Z | BH_N64_R)) == 0);

    BhControls_SetMenuMode(false);
    BH_CHECK(BhControls_IsMenuMode() == false);
    BhControls_Poll(&cfg);
    BhControls_GetN64Pad(0, &pad);
    BH_CHECK((pad.buttons & BH_N64_Z) != 0);
    BH_CHECK((pad.buttons & BH_N64_R) != 0);
    BhControls_Shutdown();

    /* Scancode-to-keyboard-key table mapping ('1'..'9','0','A'..'Z','-',' ','.',BS,Enter,Esc) */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(30) == 0);   /* '1' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(38) == 8);   /* '9' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(39) == 9);   /* '0' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(4) == 10);   /* 'A' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(29) == 35);  /* 'Z' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(45) == 36);  /* '-' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(44) == 37);  /* ' ' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(55) == 38);  /* '.' */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(42) == 39);  /* Backspace */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(40) == 40);  /* Return -> END */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(88) == 40);  /* KP_Enter -> END */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(41) == -2);  /* Escape -> Back */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(89) == 0);   /* KP_1 */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(97) == 8);   /* KP_9 */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(98) == 9);   /* KP_0 */
    BH_CHECK(BhMenuMouse_ScancodeToKbKey(58) == -1);  /* F1 -> unmapped */
}

static void test_smart_control_filter(void) {
    BhControlConfig cfg;
    BhControls_InitDefaultConfig(&cfg);
    BhControls_Init();
    BhControls_SetOverlayOpen(false);
    BhControls_SetActiveInputDevice(BH_INPUT_DEVICE_CONTROLLER);

    BH_CHECK(BhControls_GetEffectiveProfile(&cfg) == BH_PROFILE_MODERN);
    cfg.classic_controls = true;
    BH_CHECK(BhControls_GetEffectiveProfile(&cfg) == BH_PROFILE_CLASSIC);
    cfg.classic_controls = false;

    BhControls_SetKeyScancode(58, true); /* F1 */
    BhControls_SetKeyScancode(65, true); /* F8 */
    BhControls_SetKeyScancode(226, true); /* LAlt */
    BH_CHECK(BhControls_GetActiveInputDevice() == BH_INPUT_DEVICE_CONTROLLER);

    BhControls_SetOverlayOpen(true);
    BhControls_SetKeyScancode(26, true);
    BhControls_FeedMouseButton(1, true);
    BhControls_SetOverlayOpen(false);
    BH_CHECK(BhControls_GetActiveInputDevice() == BH_INPUT_DEVICE_CONTROLLER);
    BhControls_SetKeyScancode(26, false);
    BhControls_FeedMouseButton(1, false);

    BhControls_SetKeyScancode(26, true); /* W */
    BH_CHECK(BhControls_GetEffectiveProfile(&cfg) == BH_PROFILE_MKB);
    BhControls_SetKeyScancode(26, false);
    BhControls_NoteControllerActivity();
    BH_CHECK(BhControls_GetEffectiveProfile(&cfg) == BH_PROFILE_MODERN);

    cfg.custom_controls = true;
    BH_CHECK(BhControls_GetEffectiveProfile(&cfg) == BH_PROFILE_CUSTOM);
    BhControls_Shutdown();
}

int main(void) {
    test_profile_parsing();
    test_retro_mapping_and_swaps();
    test_deadzone_and_sensitivity();
    test_custom_bindings();
    test_menu_mouse_projection_and_suppression();
    test_smart_control_filter();
    printf("[test_controls] All Body Harvest control mapping unit tests passed.\n");
    return 0;
}
