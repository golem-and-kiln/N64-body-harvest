/* Frontend scripted effect event dispatcher and 3D scene/effect display list pass setup. */
#include "game_api.h"
#include "frontend/frontend_render_dispatch.h"

STATIC_ASSERT(sizeof(BhFeDispatchGfxCmd) == 8, "BhFeDispatchGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeDispatchEntry) == 0x10, "BhFeDispatchEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhFeDispatchSlot) == 0x0C, "BhFeDispatchSlot must be 0x0C bytes");
STATIC_ASSERT(offsetof(BhFeCameraView, eye) == 0x10, "BhFeCameraView.eye must be at 0x10");
STATIC_ASSERT(offsetof(BhFeCameraView, at) == 0x1C, "BhFeCameraView.at must be at 0x1C");
STATIC_ASSERT(offsetof(BhFeCameraView, up) == 0x28, "BhFeCameraView.up must be at 0x28");
STATIC_ASSERT(offsetof(BhFeCameraView, fov_y) == 0x3A, "BhFeCameraView.fov_y must be at 0x3A");

/* Converts a 32-bit guest address into a generic pointer without pointer casts. */
static void *Fe_AddrToPtr(u32 addr) {
    BhFeDispatchConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit guest/asset address without pointer casts. */
static u32 Fe_PtrToAddr(void *ptr) {
    BhFeDispatchConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_AddrToPtr(gBhState_0023);
    BhFeDispatchGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhFeDispatchGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Dispatches a scripted frontend effect/state command from the gFeData_0118 event table. */
void Fe_Task_216(u8 event_idx) {
    void *entries_raw = &gFeData_0118;
    BhFeDispatchEntry *entries = entries_raw;
    BhFeDispatchEntry *entry = &entries[event_idx];
    u8 slot_idx;

    switch ((BhFeDispatchOp)entry->op) {
    case BH_FE_OP_START_TRAIL:
        entry->trail_id = Fe_Task_174(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.bytes.dir_x,
            (s8)entry->param_0A.word,
            (s8)entry->param_0C.word,
            (u8)entry->param_0E.word
        );
        break;

    case BH_FE_OP_STOP_TRAIL:
        Fe_Task_176(
            (s8)entries[entry->param_08.word].trail_id,
            entry->param_0A.bytes.val
        );
        break;

    case BH_FE_OP_SPAWN_DEBRIS_A:
        Fe_Task_149(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.bytes.dir_x,
            (s8)entry->param_0A.word,
            (s8)entry->param_0C.word,
            (u8)entry->param_0E.word,
            BH_FE_DISPATCH_DEBRIS_A_LIFE,
            BH_FE_DISPATCH_DEBRIS_A_SPEED,
            BH_FE_DISPATCH_DEBRIS_A_SCALE,
            0xFFU,
            0xFFU,
            0xFFU,
            1U
        );
        break;

    case BH_FE_OP_SET_OVERLAY_QUADS:
        gFeData_0254 = (u8)entry->param_08.word;
        gFeData_0255 = (u8)entry->param_0A.word;
        break;

    case BH_FE_OP_SPAWN_BURST_A:
        if ((s16)gBhConst_0029 != BH_FE_DISPATCH_LANG_GERMAN) {
            Fe_Task_170(
                entry->x,
                entry->y,
                entry->z,
                entry->param_08.bytes.dir_x,
                (s8)entry->param_0A.word,
                (s8)entry->param_0C.word,
                BH_FE_DISPATCH_BURST_AB_SPEED,
                BH_FE_DISPATCH_BURST_A_LIFE,
                (u8)entry->param_0E.word,
                BH_FE_DISPATCH_BURST_A_SPREAD,
                BH_FE_DISPATCH_BURST_A_R,
                1U,
                0U,
                BH_FE_DISPATCH_BURST_ALPHA,
                1U
            );
        }
        break;

    case BH_FE_OP_SPAWN_BURST_B:
        if ((s16)gBhConst_0029 != BH_FE_DISPATCH_LANG_GERMAN) {
            Fe_Task_170(
                entry->x,
                entry->y,
                entry->z,
                entry->param_08.bytes.dir_x,
                (s8)entry->param_0A.word,
                (s8)entry->param_0C.word,
                BH_FE_DISPATCH_BURST_AB_SPEED,
                BH_FE_DISPATCH_BURST_B_LIFE,
                (u8)entry->param_0E.word,
                BH_FE_DISPATCH_BURST_B_SPREAD,
                BH_FE_DISPATCH_BURST_B_R,
                0U,
                BH_FE_DISPATCH_BURST_B_B,
                BH_FE_DISPATCH_BURST_ALPHA,
                0U
            );
        }
        break;

    case BH_FE_OP_CLEAR_RINGS:
        Fe_Task_140(BH_FE_DISPATCH_RING_LIST_ID);
        break;

    case BH_FE_OP_SPAWN_SPARK:
        if (gFeData_0246 == 1U) {
            Fe_Task_183(
                entry->x,
                entry->y,
                entry->z,
                0xFFU,
                BH_FE_DISPATCH_SPARK_ALT_G,
                BH_FE_DISPATCH_SPARK_ALT_B,
                entry->param_08.word,
                entry->param_0A.word,
                entry->param_0C.word,
                (u8)entry->param_0E.word
            );
        } else {
            Fe_Task_183(
                entry->x,
                entry->y,
                entry->z,
                0xFFU,
                BH_FE_DISPATCH_SPARK_STD_G,
                BH_FE_DISPATCH_SPARK_STD_B,
                entry->param_08.word,
                entry->param_0A.word,
                entry->param_0C.word,
                (u8)entry->param_0E.word
            );
        }
        break;

    case BH_FE_OP_SPAWN_EXPLOSION:
        switch ((BhFeExplosionMode)entry->param_0A.word) {
        case BH_FE_EXPLOSION_DEFAULT:
            Fe_Task_203(entry->x, entry->y, entry->z, entry->param_08.uword, 0U, NULL, 0U);
            break;

        case BH_FE_EXPLOSION_VARIANT_A:
            Fe_Task_203(entry->x, entry->y, entry->z, entry->param_08.uword, 0U, &gFeData_0119, 0U);
            break;

        case BH_FE_EXPLOSION_ALT_FLAG:
            Fe_Task_203(entry->x, entry->y, entry->z, entry->param_08.uword, 0U, NULL, 1U);
            break;

        case BH_FE_EXPLOSION_VARIANT_B:
            Fe_Task_203(entry->x, entry->y, entry->z, entry->param_08.uword, 0U, &gFeData_0120, 0U);
            break;

        default:
            break;
        }
        break;

    case BH_FE_OP_SPAWN_COLORED_FX:
        slot_idx = Fe_Task_192(
            entry->x,
            entry->y,
            entry->z,
            BH_FE_DISPATCH_FX_TYPE_00,
            (u16)entry->param_08.word
        );
        Fe_Task_193(
            (s32)slot_idx,
            entry->param_0A.bytes.val,
            entry->param_0C.bytes.val,
            entry->param_0E.bytes.val
        );
        break;

    case BH_FE_OP_SPAWN_DEBRIS_B:
        Fe_Task_142(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.word,
            entry->param_0A.word,
            entry->param_0C.word,
            entry->param_0E.word,
            BH_FE_DISPATCH_FX142_LIFE_SHORT
        );
        break;

    case BH_FE_OP_CLEAR_OVERLAY_QUAD:
        gFeData_0254 = BH_FE_DISPATCH_QUAD_NONE;
        gFeData_0255 = BH_FE_DISPATCH_QUAD_NONE;
        break;

    case BH_FE_OP_SPAWN_FX_0A:
        Fe_Task_192(
            entry->x,
            entry->y,
            entry->z,
            BH_FE_DISPATCH_FX_TYPE_0A,
            (u16)entry->param_08.word
        );
        break;

    case BH_FE_OP_SPAWN_FX_0C:
        Fe_Task_192(
            entry->x,
            entry->y,
            entry->z,
            BH_FE_DISPATCH_FX_TYPE_0C,
            (u16)entry->param_08.word
        );
        break;

    case BH_FE_OP_SPAWN_DEBRIS_C:
        Fe_Task_149(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.bytes.dir_x,
            (s8)entry->param_0A.word,
            (s8)entry->param_0C.word,
            (u8)entry->param_0E.word,
            BH_FE_DISPATCH_DEBRIS_C_LIFE,
            BH_FE_DISPATCH_DEBRIS_A_SPEED,
            BH_FE_DISPATCH_DEBRIS_A_SCALE,
            BH_FE_DISPATCH_DEBRIS_C_RGB_R,
            BH_FE_DISPATCH_DEBRIS_C_RGB_G,
            BH_FE_DISPATCH_DEBRIS_C_RGB_B,
            1U
        );
        break;

    case BH_FE_OP_SET_ALT_SPARK_MODE:
        gFeData_0246 = 1U;
        break;

    case BH_FE_OP_CLR_ALT_SPARK_MODE:
        gFeData_0246 = 0U;
        break;

    case BH_FE_OP_SPAWN_FX_0E:
        Fe_Task_192(
            entry->x,
            entry->y,
            entry->z,
            BH_FE_DISPATCH_FX_TYPE_0E,
            BH_FE_DISPATCH_FX_0E_SIZE
        );
        break;

    case BH_FE_OP_SPAWN_BEAM:
        Fe_Task_179(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.word,
            entry->param_0A.word,
            entry->param_0C.word,
            entry->param_0E.word
        );
        break;

    case BH_FE_OP_SPAWN_BURST_C:
        Fe_Task_170(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.bytes.dir_x,
            (s8)entry->param_0A.word,
            (s8)entry->param_0C.word,
            BH_FE_DISPATCH_BURST_C_SPEED,
            BH_FE_DISPATCH_BURST_C_LIFE,
            (u8)entry->param_0E.word,
            BH_FE_DISPATCH_BURST_C_SPREAD,
            0xFFU,
            0xFFU,
            0xFFU,
            0xFFU,
            0U
        );
        break;

    case BH_FE_OP_SPAWN_FX_0F:
        Fe_Task_192(
            entry->x,
            entry->y,
            entry->z,
            BH_FE_DISPATCH_FX_TYPE_0F,
            (u16)entry->param_08.word
        );
        break;

    case BH_FE_OP_SPAWN_FX_10:
        Fe_Task_192(
            entry->x,
            entry->y,
            entry->z,
            BH_FE_DISPATCH_FX_TYPE_10,
            (u16)entry->param_08.word
        );
        break;

    case BH_FE_OP_ENABLE_MODE_0247_A:
        gFeData_0297 = 0U;
        gFeData_0247 = 1U;
        break;

    case BH_FE_OP_DISABLE_MODE_0247:
        gFeData_0247 = 0U;
        break;

    case BH_FE_OP_SPAWN_FX_11:
        Fe_Task_192(
            entry->x,
            entry->y,
            entry->z,
            BH_FE_DISPATCH_FX_TYPE_11,
            (u16)entry->param_08.word
        );
        break;

    case BH_FE_OP_RESET_FX_STATE:
        Fe_Task_191();
        break;

    case BH_FE_OP_SPAWN_DEBRIS_D:
        gFeData_0248 = 1U;
        Fe_Task_142(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.word,
            entry->param_0A.word,
            entry->param_0C.word,
            entry->param_0E.word,
            BH_FE_DISPATCH_FX142_LIFE_LONG
        );
        break;

    case BH_FE_OP_ENABLE_MODE_0247_B:
        gFeData_0297 = 1U;
        gFeData_0247 = 1U;
        break;

    case BH_FE_OP_SPAWN_DEBRIS_E:
        gFeData_0249 = 1U;
        gFeData_0251 = 0U;
        gFeData_0252 = Fe_Task_142(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.word,
            entry->param_0A.word,
            entry->param_0C.word,
            entry->param_0E.word,
            BH_FE_DISPATCH_FX142_LIFE_MID
        );
        break;

    case BH_FE_OP_SPAWN_DEBRIS_F:
        gFeData_0253 = 1U;
        Fe_Task_149(
            entry->x,
            entry->y,
            entry->z,
            entry->param_08.bytes.dir_x,
            (s8)entry->param_0A.word,
            (s8)entry->param_0C.word,
            (u8)entry->param_0E.word,
            BH_FE_DISPATCH_DEBRIS_F_LIFE,
            BH_FE_DISPATCH_DEBRIS_F_SPEED,
            BH_FE_DISPATCH_DEBRIS_F_SCALE,
            0xFFU,
            0xFFU,
            0xFFU,
            1U
        );
        break;

    default:
        break;
    }
}

/* Sets up the frontend 3D camera matrices, RDP state, and dispatches active particle/spark emitters. */
void Fe_Task_217(void) {
    BhFeDispatchSdkBridge sdk_bridge;
    void *cam_raw;
    const BhFeCameraView *cam;
    void *slots_raw = &gFeData_0272;
    const BhFeDispatchSlot *slots = slots_raw;
    u16 persp_norm = 0U;
    s16 slot_idx;

    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_RDPHALF_1, Fe_PtrToAddr(gRomAsset_0021));
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_LOAD_UCODE, Fe_PtrToAddr(gRomAsset_0020));

    Core_Routine_054(0U);
    Render_Routine_024();
    Render_Routine_025();

    cam_raw = Fe_AddrToPtr(gFeData_0204);
    cam = cam_raw;

    /* bh_sdk.h swaps guRotate/guPerspective relative to the binary libultra addresses. */
    sdk_bridge.sdk_rotate_fn = guRotate;
    sdk_bridge.persp_fn(
        Fe_AddrToPtr((u32)gBhState_0024),
        &persp_norm,
        (f32)cam->fov_y,
        gFeFlt_0034,
        gFeFlt_0035,
        BH_FE_DISPATCH_CAM_FAR_PLANE,
        BH_FE_DISPATCH_CAM_MTX_SCALE
    );

    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_PERSPNORM, (u32)persp_norm);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_MTX_PROJ_LD, (u32)gBhState_0024 & BH_FE_DISPATCH_PHYS_MASK);
    gBhState_0024 += BH_FE_DISPATCH_MTX_BYTES;

    sdk_bridge.sdk_persp_fn = guPerspective;
    sdk_bridge.lookat_fn(
        Fe_AddrToPtr((u32)gBhState_0024),
        cam->eye.x,
        cam->eye.y,
        cam->eye.z,
        cam->at.x,
        cam->at.y,
        cam->at.z,
        cam->up.x,
        cam->up.y,
        cam->up.z
    );

    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_MTX_MV_LOAD, (u32)gBhState_0024 & BH_FE_DISPATCH_PHYS_MASK);
    gBhState_0024 += BH_FE_DISPATCH_MTX_BYTES;

    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_MTX_MV_MUL, Fe_PtrToAddr(&gFeData_0107));
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_RDPPIPESYNC, 0U);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_CLEAR_GEOM, BH_FE_DISPATCH_GFX_ALL_BITS);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_OTHERMODE_H, 0U);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_SET_GEOM, BH_FE_DISPATCH_GFX_GEOM_BITS);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_OTHERMODE_L, BH_FE_DISPATCH_GFX_RMODE_BITS);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_SETCOMBINE_H, BH_FE_DISPATCH_GFX_SETCOMBINE_L);
    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_RDPPIPESYNC, 0U);

    for (slot_idx = 0; slot_idx < BH_FE_DISPATCH_SLOT_COUNT; slot_idx++) {
        u8 kind = slots[slot_idx].kind;

        if (kind == BH_FE_DISPATCH_SLOT_KIND_MODEL) {
            Fe_Task_152((s32)((u32)slot_idx & 0xFFU));
        } else if (kind == BH_FE_DISPATCH_SLOT_KIND_SPARKS) {
            Fe_Task_185();
        }
    }

    Fe_EmitGfxCmd(BH_FE_DISPATCH_GFX_RDPPIPESYNC, 0U);
}
