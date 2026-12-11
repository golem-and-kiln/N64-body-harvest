#ifndef CUTSCENE_ACTOR_CHOREOGRAPHY_DISPATCH_H
#define CUTSCENE_ACTOR_CHOREOGRAPHY_DISPATCH_H

#include "common.h"

/* Indoor / cutscene camera mode IDs tracked by gCsData_0221 and gCsData_0220. */
typedef enum BhCsDispatchCamMode {
    BH_CS_DISP_CAM_SIDE_CHASE   = 1,
    BH_CS_DISP_CAM_FIXED_ANGLE  = 2,
    BH_CS_DISP_CAM_ROOM_VIEW    = 3,
    BH_CS_DISP_CAM_INDOOR_ORBIT = 4,
    BH_CS_DISP_CAM_SCRIPTED     = 5,
    BH_CS_DISP_CAM_TRANSITION   = 6
} BhCsDispatchCamMode;

/* Bitflags checked in gCsData_0116 during indoor camera dispatch. */
#define BH_CS_DISP_FLAG_LOCK_ORBIT   0x02
#define BH_CS_DISP_FLAG_ALT_CAM      0x40
#define BH_CS_DISP_FLAG_FORCE_CAM    0x80

/* Sentinel returned by Comms_Routine_034 when no active comms override applies. */
#define BH_CS_DISP_COMMS_NONE        0xFFU

/* Camera target, yaw normalization, and perspective projection parameters. */
#define BH_CS_DISP_EYE_NUDGE         10.0f
#define BH_CS_DISP_TARGET_Y_BASE     50.0f
#define BH_CS_DISP_TARGET_Y_DIV      6.0f
#define BH_CS_DISP_HALF_CIRCLE_DEG   180.0
#define BH_CS_DISP_TRIG_SCALE        32768.0
#define BH_CS_DISP_FULL_CIRCLE_DEG   360.0f
#define BH_CS_DISP_FULL_CIRCLE_INT   360
#define BH_CS_DISP_ANGLE_90_FIXED    0x4000
#define BH_CS_DISP_PERSP_FOVY        40.0f
#define BH_CS_DISP_PERSP_ASPECT      (4.0f / 3.0f)
#define BH_CS_DISP_PERSP_SCALE       1.0f
#define BH_CS_DISP_MTX_SIZE_BYTES    0x40

/* N64 KSEG0-to-physical mask and F3DEX display list command words. */
#define BH_CS_DISP_K0_PHYS_MASK      0x1FFFFFFFU
#define BH_CS_DISP_GFX_PERSPNORM     0xBC00000EU
#define BH_CS_DISP_GFX_MTX_PROJ_LD   0x01030040U
#define BH_CS_DISP_GFX_MTX_PROJ_MUL  0x01010040U

/* 8-byte RSP/RDP display list command entry emitted into gBhState_0023. */
typedef struct BhCsDispatchGfxCmd {
    u32 w0;
    u32 w1;
} BhCsDispatchGfxCmd;

/* Cast-free union for converting 32-bit guest addresses to and from opaque pointers. */
typedef union BhCsDispatchHandle {
    uintptr_t addr;
    void *ptr;
} BhCsDispatchHandle;

/* Typed bridge for libultra matrix helpers whose names are swapped in bh_sdk.h. */
typedef union BhCsDispatchSdkBridge {
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*sdk_persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
} BhCsDispatchSdkBridge;

#endif /* CUTSCENE_ACTOR_CHOREOGRAPHY_DISPATCH_H */
