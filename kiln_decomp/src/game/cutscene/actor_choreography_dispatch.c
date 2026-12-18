/* Initializes indoor/cutscene camera state and dispatches the active camera mode and projection/look-at matrices. */
#include "game_api.h"
#include "cutscene/actor_choreography_dispatch.h"

STATIC_ASSERT(sizeof(BhCsDispatchGfxCmd) == 8, "BhCsDispatchGfxCmd must be 8 bytes");

static void *Cs_AddrToPtr(u32 addr) {
    BhCsDispatchHandle handle = { 0 };

    handle.addr = (uintptr_t)addr;
    return handle.ptr;
}

static u32 Cs_PtrToAddr(void *ptr) {
    BhCsDispatchHandle handle = { 0 };

    handle.ptr = ptr;
    return (u32)handle.addr;
}

static void Cs_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    BhCsDispatchGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhCsDispatchGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

void Cs_Task_117(void) {
    gCsData_0238 = 0;
    gCsData_0213 = 1;
    gCsFlt_0022 = 1.0f;
    gCsData_0216 = 0;
    gCsData_0208 = 0;
    gCsData_0221 = BH_CS_DISP_CAM_SIDE_CHASE;
    gCsData_0220 = BH_CS_DISP_CAM_SIDE_CHASE;
    gBhState_0392 = 0;
    Cs_Task_126();
    gCsData_0226 = 0;
    gCsData_0239 = 0;
    gCsData_0206 = 0;
    gCsData_0209 = 0;
    gCsData_0211 = 0;
    gCsData_0210 = 0;
    gCsData_0212 = 0;
}

void Cs_Task_118(void) {
    BhCsDispatchSdkBridge sdk_bridge;
    void *src_flag_raw = &gCsData_0068;
    void *dst_flag_raw = &gCsData_0069;
    const u8 *src_flag = src_flag_raw;
    u8 *dst_flag = dst_flag_raw;
    void *lookat_f32_raw = &gCsData_0205;
    void *proj_mtx_raw;
    void *view_mtx_raw;
    u16 persp_norm;
    f32 dx;
    f32 dz;
    f32 horiz_dist;
    u8 cam_mode;
    u8 prev_cam_mode;

    gBhState_0392 = BH_CS_DISP_CAM_INDOOR_ORBIT;
    if (((gCsData_0116 & BH_CS_DISP_FLAG_FORCE_CAM) != 0) ||
        ((gCsData_0116 & BH_CS_DISP_FLAG_ALT_CAM) != 0)) {
        if (Cs_Task_003() != BH_CS_DISP_CAM_INDOOR_ORBIT) {
            gCsData_0221 = BH_CS_DISP_CAM_SIDE_CHASE;
        }
        cam_mode = gCsData_0221;
    } else if ((gCsData_0208 != 0) && (gBhConst_0126 == 0) &&
               (Comms_Routine_034() != BH_CS_DISP_COMMS_NONE)) {
        cam_mode = BH_CS_DISP_CAM_ROOM_VIEW;
        gCsData_0221 = BH_CS_DISP_CAM_ROOM_VIEW;
    } else {
        cam_mode = gCsData_0221;
        if ((cam_mode != BH_CS_DISP_CAM_FIXED_ANGLE) &&
            (cam_mode != BH_CS_DISP_CAM_SCRIPTED) &&
            (cam_mode != BH_CS_DISP_CAM_TRANSITION)) {
            cam_mode = gBhState_0392;
            gCsData_0221 = cam_mode;
        }
    }

    if ((gCsData_0220 == BH_CS_DISP_CAM_SIDE_CHASE) &&
        (cam_mode == BH_CS_DISP_CAM_INDOOR_ORBIT)) {
        Cs_Task_126();
        cam_mode = gCsData_0221;
    }

    prev_cam_mode = cam_mode;
    switch (cam_mode) {
    case BH_CS_DISP_CAM_ROOM_VIEW:
        Cs_Task_121();
        prev_cam_mode = gCsData_0221;
        break;
    case BH_CS_DISP_CAM_SIDE_CHASE:
        Cs_Task_122();
        prev_cam_mode = gCsData_0221;
        break;
    case BH_CS_DISP_CAM_INDOOR_ORBIT:
        if ((gCsData_0116 & BH_CS_DISP_FLAG_LOCK_ORBIT) == 0) {
            Cs_Task_127();
            prev_cam_mode = gCsData_0221;
        }
        break;
    case BH_CS_DISP_CAM_FIXED_ANGLE:
        Cs_Task_123();
        /* fallthrough */
    case BH_CS_DISP_CAM_SCRIPTED:
        Cs_Task_133();
        prev_cam_mode = gCsData_0221;
        break;
    case BH_CS_DISP_CAM_TRANSITION:
        /* Cs_Task_137 ignores register args in the binary; bh_prototypes.h declares two floats. */
        Cs_Task_137(0.0f, 0.0f);
        prev_cam_mode = gCsData_0221;
        break;
    default:
        break;
    }

    *dst_flag = *src_flag;
    gCsData_0220 = prev_cam_mode;

    if ((gCsFlt_0011 == gCsFlt_0006) && (gCsFlt_0013 == gCsFlt_0008)) {
        gCsFlt_0006 -= BH_CS_DISP_EYE_NUDGE;
        gCsFlt_0008 -= BH_CS_DISP_EYE_NUDGE;
    }

    dx = gCsFlt_0011 - gCsFlt_0006;
    dz = gCsFlt_0013 - gCsFlt_0008;
    horiz_dist = sqrtf((dx * dx) + (dz * dz));

    if ((gCsData_0208 == 0) &&
        (gCsData_0221 != BH_CS_DISP_CAM_INDOOR_ORBIT) &&
        (gCsData_0221 != BH_CS_DISP_CAM_SCRIPTED)) {
        gCsFlt_0012 = BH_CS_DISP_TARGET_Y_BASE - (horiz_dist / BH_CS_DISP_TARGET_Y_DIV);
    }

    gCsFlt_0005 = (f32)(((f64)(f32)Core_Routine_035(dz, dx) * BH_CS_DISP_HALF_CIRCLE_DEG) /
                        BH_CS_DISP_TRIG_SCALE);
    if (gCsFlt_0005 < 0.0f) {
        gCsFlt_0005 += BH_CS_DISP_FULL_CIRCLE_DEG;
    }
    if (gCsFlt_0005 > BH_CS_DISP_FULL_CIRCLE_DEG) {
        gCsFlt_0005 = (f32)((s32)gCsFlt_0005 % BH_CS_DISP_FULL_CIRCLE_INT);
    }

    gCsData_0192 = (s16)(BH_CS_DISP_ANGLE_90_FIXED - gCsData_0222);
    Cs_Task_031();

    /* bh_sdk.h has guRotate/guPerspective swapped relative to the binary's libultra routines. */
    proj_mtx_raw = Cs_AddrToPtr((u32)gBhState_0024);
    sdk_bridge.sdk_rotate_fn = guRotate;
    sdk_bridge.persp_fn(proj_mtx_raw, &persp_norm, BH_CS_DISP_PERSP_FOVY, BH_CS_DISP_PERSP_ASPECT,
                        (f32)(s32)gCsData_0071, (f32)(s32)gCsData_0070, BH_CS_DISP_PERSP_SCALE);
    Cs_EmitGfxCmd(BH_CS_DISP_GFX_PERSPNORM, Cs_PtrToAddr(&persp_norm));
    Cs_EmitGfxCmd(BH_CS_DISP_GFX_MTX_PROJ_LD, (u32)gBhState_0024 & BH_CS_DISP_K0_PHYS_MASK);
    gBhState_0024 += BH_CS_DISP_MTX_SIZE_BYTES;

    view_mtx_raw = Cs_AddrToPtr((u32)gBhState_0024);
    sdk_bridge.sdk_persp_fn = guPerspective;
    sdk_bridge.lookat_fn(view_mtx_raw, gCsFlt_0006, gCsFlt_0007, gCsFlt_0008,
                         gCsFlt_0011, gCsFlt_0012, gCsFlt_0013, 0.0f, 1.0f, 0.0f);
    guMtxL2F(lookat_f32_raw, view_mtx_raw);
    Cs_EmitGfxCmd(BH_CS_DISP_GFX_MTX_PROJ_MUL, (u32)gBhState_0024 & BH_CS_DISP_K0_PHYS_MASK);
    gBhState_0024 += BH_CS_DISP_MTX_SIZE_BYTES;
}
