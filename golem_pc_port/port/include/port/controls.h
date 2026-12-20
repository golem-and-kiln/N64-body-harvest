#ifndef BH_PORT_CONTROLS_H
#define BH_PORT_CONTROLS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BH_MAX_PADS 4
#define BH_N64_STICK_MAX 85

/* N64 controller button bitmasks (OSContPad.button) */
#define BH_N64_C_RIGHT    0x0001u
#define BH_N64_C_LEFT     0x0002u
#define BH_N64_C_DOWN     0x0004u
#define BH_N64_C_UP       0x0008u
#define BH_N64_R          0x0010u
#define BH_N64_L          0x0020u
#define BH_N64_DPAD_RIGHT 0x0100u
#define BH_N64_DPAD_LEFT  0x0200u
#define BH_N64_DPAD_DOWN  0x0400u
#define BH_N64_DPAD_UP    0x0800u
#define BH_N64_START      0x1000u
#define BH_N64_Z          0x2000u
#define BH_N64_B          0x4000u
#define BH_N64_A          0x8000u

typedef enum {
    BH_PROFILE_CLASSIC = 0,
    BH_PROFILE_RETRO_N64 = 0,
    BH_PROFILE_MODERN = 1,
    BH_PROFILE_MODERN_TWIN_STICK = 1,
    BH_PROFILE_MKB = 2,
    BH_PROFILE_MOUSE_KEYBOARD = 2,
    BH_PROFILE_CUSTOM = 3,
    BH_PROFILE_COUNT = 4
} BhControlProfile;

typedef enum {
    BH_INPUT_DEVICE_CONTROLLER = 0,
    BH_INPUT_DEVICE_MKB = 1
} BhInputDevice;

typedef enum {
    BH_KB_STICK_UP = 0,
    BH_KB_STICK_DOWN = 1,
    BH_KB_STICK_LEFT = 2,
    BH_KB_STICK_RIGHT = 3,
    BH_KB_A = 4,
    BH_KB_B = 5,
    BH_KB_C_UP = 6,
    BH_KB_C_DOWN = 7,
    BH_KB_C_LEFT = 8,
    BH_KB_C_RIGHT = 9,
    BH_KB_Z = 10,
    BH_KB_R = 11,
    BH_KB_L = 12,
    BH_KB_START = 13,
    BH_KB_DPAD_UP = 14,
    BH_KB_DPAD_DOWN = 15,
    BH_KB_DPAD_LEFT = 16,
    BH_KB_DPAD_RIGHT = 17,
    BH_KB_COUNT = 18
} BhKbAction;

typedef enum {
    BH_BIND_NONE = 0,
    BH_BIND_GC_BUTTON = 1,
    BH_BIND_GC_AXIS = 2,
    BH_BIND_JOY_BUTTON = 3,
    BH_BIND_JOY_AXIS = 4,
    BH_BIND_JOY_HAT = 5,
    BH_BIND_KEY = 6
} BhBindSourceType;

typedef struct {
    uint8_t source_type;
    int16_t index;
    int8_t direction;
} BhCustomBinding;

typedef struct {
    char profile_name[32];
    bool classic_controls;
    bool custom_controls;
    char input_api[16];
    bool swap_z_and_l;
    bool swap_left_stick_and_dpad;
    float stick_deadzone;
    float c_stick_threshold;
    float trigger_threshold;
    float dpad_axis_threshold;
    float twin_stick_sensitivity;
    float mouse_sensitivity;
    bool invert_look_x;
    bool invert_look_y;
    bool rumble_enabled;
    BhCustomBinding custom_bindings[BH_KB_COUNT];
} BhControlConfig;

typedef struct {
    float lx;
    float ly;
    float rx;
    float ry;
    float lt;
    float rt;
    bool a;
    bool b;
    bool x;
    bool y;
    bool lb;
    bool rb;
    bool start;
    bool back_select;
    bool dpad_up;
    bool dpad_down;
    bool dpad_left;
    bool dpad_right;
    bool l3;
    bool r3;
} BhXboxInput;

typedef struct {
    uint16_t buttons;
    int8_t stick_x;
    int8_t stick_y;
    uint8_t errnum;
} BhN64Pad;

typedef struct {
    uint8_t gc_buttons[24];
    float gc_axes[8];
    uint8_t joy_buttons[32];
    float joy_axes[16];
    uint8_t joy_hats[4];
    uint8_t key_down[512];
} BhRawControllerSnapshot;

typedef struct {
    float yaw_vel;
    float pitch_vel;
    float accel_ramp;
    float last_dir_x;
    float last_dir_y;
} BhTwinStickCamState;

typedef struct {
    float move_x;
    float move_y;
    float right_stick_x;
    float right_stick_y;
    float mouse_dx;
    float mouse_dy;
    float mouse_norm_x;
    float mouse_norm_y;
    bool fire_held;
    bool aim_held;
    bool jump_held;
    bool crouch_held;
    bool use_held;
    bool reload_held;
    bool pause_held;
    bool switch_weapon_gadget_edge;
    bool objectives_edge;
    bool menu_accept_edge;
    bool menu_back_edge;
    bool recenter_edge;
    bool mouse_lmb_held;
    bool mouse_rmb_held;
    int weapon_cycle_delta;
    int gadget_cycle_delta;
} BhModernInputState;

void BhControls_Init(void);
void BhControls_Shutdown(void);
void BhControls_InitDefaultConfig(BhControlConfig *cfg);
void BhControls_InitDefaultCustomBindings(BhCustomBinding bindings[BH_KB_COUNT]);

BhControlProfile BhControls_ParseProfile(const char *profile_name);
const char *BhControls_ProfileDisplayName(BhControlProfile profile);
void BhControls_SetOverlayOpen(bool open);
void BhControls_SetActiveInputDevice(BhInputDevice device);
BhInputDevice BhControls_GetActiveInputDevice(void);
void BhControls_NoteControllerActivity(void);
void BhControls_NoteMkbActivity(void);
BhControlProfile BhControls_GetEffectiveProfile(const BhControlConfig *cfg);
const char *BhControls_ActiveModeDisplayName(const BhControlConfig *cfg);
void BhControls_FlushMouseDelta(void);
const char *BhControls_GetN64ActionName(int kb_action);
const char *BhControls_BindSourceTypeToStr(uint8_t source_type);
uint8_t BhControls_ParseBindSourceType(const char *str);
void BhControls_FormatBinding(const BhCustomBinding *b, char *buf, int buf_size);

float BhControls_ComputeEffectiveMouseSens(float base_sensitivity, bool aiming);
void BhControls_ApplyRadialDeadzone(float x, float y, float deadzone, float *out_x, float *out_y);
void BhControls_StepTwinStickCameraVel(float rx,
                                       float ry,
                                       float sensitivity,
                                       bool aiming,
                                       float zoom,
                                       bool invert_x,
                                       bool invert_y,
                                       float dt_scale,
                                       BhTwinStickCamState *state,
                                       float *out_yaw_vel,
                                       float *out_pitch_vel);
bool BhControls_ShouldCaptureRelativeMouse(BhControlProfile profile,
                                           bool overlay_open,
                                           bool window_focused,
                                           bool in_gameplay,
                                           bool in_any_menu);
void BhControls_OnGameplayResume(void);
bool BhControls_ConsumeRecenterEdge(void);
void BhControls_SetVehicleDrivingMode(bool in_ground_vehicle);
bool BhControls_IsVehicleDrivingMode(void);
bool BhControls_MapXboxToN64WithMenu(const BhXboxInput *in,
                                     const BhControlConfig *cfg,
                                     bool menu_mode,
                                     BhN64Pad *out);
void BhControls_MapXboxToN64(const BhXboxInput *in, const BhControlConfig *cfg, BhN64Pad *out);
void BhControls_MapCustomToN64(const BhRawControllerSnapshot *raw, const BhControlConfig *cfg, BhN64Pad *out);

void BhControls_SetKeyboardBit(int key_action, bool pressed);
void BhControls_SetKeyScancode(int scancode, bool pressed);
void BhControls_FeedMouseMotion(float dx, float dy, float norm_x, float norm_y);
void BhControls_FeedMouseButton(int button, bool pressed);
void BhControls_FeedMouseWheel(int wheel_y);
void BhControls_SetMenuMode(bool in_menu);
bool BhControls_IsMenuMode(void);

void BhControls_BeginCapture(int kb_action);
void BhControls_CancelCapture(void);
bool BhControls_IsCapturing(int *out_kb_action);
bool BhControls_PollCapture(BhControlConfig *cfg);

void BhControls_Poll(const BhControlConfig *cfg);
void BhControls_GetN64Pad(int port, BhN64Pad *out);
void BhControls_GetLastXboxInput(int port, BhXboxInput *out);
void BhControls_PeekModernInput(BhModernInputState *out);
void BhControls_ConsumeModernInput(BhModernInputState *out);
bool BhControls_HasAnyConnectedController(void);
bool BhControls_CheckQuickMenuChord(void);
bool BhControls_CheckFastForwardChord(void);
bool BhControls_CheckSaveStateChord(void);
bool BhControls_CheckLoadStateChord(void);
void BhControls_PromoteControllerByInstanceId(int instance_id);
void BhControls_GetControllerName(int port, char *buf, int buf_size);
void BhControls_SetRumble(int port, float low_freq, float high_freq, uint32_t duration_ms);

#ifdef __cplusplus
}
#endif

#endif /* BH_PORT_CONTROLS_H */
