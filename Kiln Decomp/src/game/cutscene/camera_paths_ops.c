/* Cutscene comms overlay binding, dialogue tint/RDP display list updates, and 3D vector/matrix math operations. */
#include "game_api.h"
#include "cutscene/camera_paths_ops.h"

STATIC_ASSERT(sizeof(BhCsOpsGfxCmd) == 8, "BhCsOpsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCsOpsMat3x3) == 0x24, "BhCsOpsMat3x3 must be 0x24 bytes");

/* Converts a 32-bit guest address into a host pointer without pointer casts. */
static void *Cs_OpsAddrToPtr(u32 addr) {
    BhCsOpsPtrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer into a 32-bit guest address without pointer casts. */
static u32 Cs_OpsPtrToAddr(void *ptr) {
    BhCsOpsPtrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RDP command to the active display list cursor in gBhState_0023. */
static void Cs_OpsEmitGfxCmd(u32 w0, u32 w1) {
    BhCsOpsGfxCmd *cmd = Cs_OpsAddrToPtr(gBhState_0023);

    gBhState_0023 += (u32)sizeof(BhCsOpsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Computes Euclidean length of a Vec3f using Cs_Task_148 and sqrtf. */
static f32 Cs_OpsVec3fLength(void *vec_ptr) {
    f32 len_sq = Cs_Task_148(vec_ptr);

    if ((f64)len_sq != 0.0) {
        return sqrtf(len_sq);
    }
    return len_sq;
}

void Cs_Task_143(void) {
    gBhConst_0117 = Cs_OpsPtrToAddr(&gCsData_0243);
    gBhConst_0119 = Cs_OpsPtrToAddr(&gCsData_0245);
    gBhConst_0121 = Cs_OpsPtrToAddr(&gCsData_0247);
    gBhState_0357 = Cs_OpsPtrToAddr(&gCsData_0244);
    gBhConst_0126 = 0U;
}

void Cs_Task_144(void) {
    if ((gCsData_0116 & BH_CS_OPS_STATE_ACTIVE) != 0) {
        if (Comms_Routine_018() == 1U) {
            gCsData_0074 = gBhConst_0126;
            gCsData_0208 = 1;
            if ((gCsData_0116 & (BH_CS_OPS_FLAG_END_CALLBACK | BH_CS_OPS_FLAG_BOOK_OPEN)) == 0) {
                gCsData_0116 |= BH_CS_OPS_FLAG_DIALOG_ACTIVE;
            }
        }

        if (Comms_Routine_021() != 0) {
            if (gCsData_0074 != 0U) {
                Comms_Routine_024(BH_CS_OPS_DLG_BG_LOW, BH_CS_OPS_DLG_BG_LOW, BH_CS_OPS_DLG_BG_HIGH);
            } else {
                Comms_Routine_024(BH_CS_OPS_DLG_BG_HIGH, BH_CS_OPS_DLG_BG_LOW, BH_CS_OPS_DLG_BG_HIGH);
            }

            if (Comms_Routine_022() != 0) {
                gBhState_0228 = BH_CS_OPS_DLG_COLOR_FULL;
                gBhState_0226 = gBhState_0228;
                gBhState_0224 = gBhState_0226;

                if (gCsData_0074 != 0U) {
                    gBhState_0231 = BH_CS_OPS_DLG_COLOR_MID;
                    gBhState_0233 = BH_CS_OPS_DLG_COLOR_HIGH;
                    gBhState_0235 = BH_CS_OPS_DLG_COLOR_PEAK;
                    gBhState_0230 = 0;
                } else {
                    gBhState_0231 = BH_CS_OPS_DLG_COLOR_PEAK;
                    gBhState_0233 = BH_CS_OPS_DLG_COLOR_HIGH;
                    gBhState_0235 = BH_CS_OPS_DLG_COLOR_MID;
                    gBhState_0230 = 0;
                }
                gBhState_0237 = BH_CS_OPS_DLG_COLOR_FULL;

                Cs_OpsEmitGfxCmd(BH_CS_OPS_RDP_PIPE_SYNC_W0, 0U);
                Comms_Routine_020();

                if (gCsData_0074 != 0U) {
                    gBhState_0224 = BH_CS_OPS_DLG_COLOR_MID;
                    gBhState_0226 = BH_CS_OPS_DLG_COLOR_HIGH;
                    gBhState_0228 = BH_CS_OPS_DLG_COLOR_PEAK;
                    gBhState_0230 = 0;
                } else {
                    gBhState_0224 = BH_CS_OPS_DLG_COLOR_PEAK;
                    gBhState_0226 = BH_CS_OPS_DLG_COLOR_HIGH;
                    gBhState_0228 = BH_CS_OPS_DLG_COLOR_MID;
                    gBhState_0230 = 0;
                }
                gBhState_0237 = BH_CS_OPS_DLG_COLOR_FULL;
                gBhState_0235 = BH_CS_OPS_DLG_COLOR_FULL;
                gBhState_0233 = gBhState_0235;
                gBhState_0231 = gBhState_0233;

                if (Comms_Routine_018() == BH_CS_OPS_COMMS_NONE) {
                    s32 flags = gCsData_0116 & ~BH_CS_OPS_FLAG_DIALOG_ACTIVE;

                    gCsData_0208 = 0;
                    gCsData_0116 = flags;
                    if ((flags & BH_CS_OPS_FLAG_END_CALLBACK) != 0) {
                        Cs_Task_081();
                        flags = gCsData_0116 & ~BH_CS_OPS_FLAG_END_CALLBACK;
                        gCsData_0116 = flags;
                    }
                    if ((flags & BH_CS_OPS_FLAG_COMM_DONE) != 0) {
                        flags &= ~BH_CS_OPS_FLAG_COMM_DONE;
                        gCsData_0116 = flags;
                    }
                    if ((flags & BH_CS_OPS_FLAG_BOOK_OPEN) != 0) {
                        gCsData_0116 = flags & ~BH_CS_OPS_FLAG_BOOK_OPEN;
                    }
                }

                Cs_OpsEmitGfxCmd(BH_CS_OPS_RDP_PIPE_SYNC_W0, 0U);
                Cs_OpsEmitGfxCmd(BH_CS_OPS_RDP_SET_COMBINE_W0, BH_CS_OPS_RDP_SET_COMBINE_W1);
            }
        }
    }

    gBhState_0212 += 1;
}

void Cs_Task_145(void *mtx_ptr, f32 *vec_ptr, void *out_ptr) {
    const BhCsOpsMat3x3 *mtx = mtx_ptr;
    void *vec_raw = vec_ptr;
    const Vec3f *vec = vec_raw;
    Vec3f *out = out_ptr;

    out->x = (mtx->m[2][0] * vec->z) + ((vec->x * mtx->m[0][0]) + (vec->y * mtx->m[1][0]));
    out->y = (mtx->m[2][1] * vec->z) + ((vec->x * mtx->m[0][1]) + (vec->y * mtx->m[1][1]));
    out->z = (mtx->m[2][2] * vec->z) + ((vec->x * mtx->m[0][2]) + (vec->y * mtx->m[1][2]));
}

void Cs_Task_146(void *lhs_ptr, void *rhs_ptr, f32 *out_ptr) {
    const Vec3f *lhs = lhs_ptr;
    const Vec3f *rhs = rhs_ptr;
    void *out_raw = out_ptr;
    Vec3f *out = out_raw;

    out->x = (lhs->y * rhs->z) - (lhs->z * rhs->y);
    out->y = (lhs->z * rhs->x) - (lhs->x * rhs->z);
    out->z = (lhs->x * rhs->y) - (lhs->y * rhs->x);
}

void Cs_Task_147(f32 divisor, void *vec_ptr, f32 *out_ptr) {
    const Vec3f *vec = vec_ptr;
    void *out_raw = out_ptr;
    Vec3f *out = out_raw;

    out->x = vec->x / divisor;
    out->y = vec->y / divisor;
    out->z = vec->z / divisor;
}

f32 Cs_Task_148(void *vec_ptr) {
    const Vec3f *vec = vec_ptr;

    return (vec->x * vec->x) + (vec->y * vec->y) + (vec->z * vec->z);
}

f32 Cs_Task_149(void) {
    /* bh_prototypes.h declares Cs_Task_149(void); the binary forwards $a0 directly to Cs_Task_148. */
    Vec3f zero = { 0.0f, 0.0f, 0.0f };

    return Cs_OpsVec3fLength(&zero);
}

void Cs_Task_150(f32 *vec_ptr, f32 *out_ptr) {
    void *vec_raw = vec_ptr;
    const Vec3f *vec = vec_raw;
    void *out_raw = out_ptr;
    Vec3f *out = out_raw;
    f32 len = Cs_OpsVec3fLength(vec_raw);

    if ((f64)len == 0.0) {
        osSyncPrintf("ieNormVecF3()  {0,0,0} -> {0,0,0}\n");
        out->x = vec->x;
        out->y = vec->y;
        out->z = vec->z;
        return;
    }

    Cs_Task_147(len, vec_raw, out_ptr);
}

f32 Cs_Task_151(void *lhs_ptr, void *rhs_ptr) {
    const Vec3f *lhs = lhs_ptr;
    const Vec3f *rhs = rhs_ptr;

    return (lhs->x * rhs->x) + (lhs->y * rhs->y) + (lhs->z * rhs->z);
}

void Cs_Task_152(void *lhs_ptr, void *rhs_ptr, void *out_ptr) {
    const Vec3f *lhs = lhs_ptr;
    const Vec3f *rhs = rhs_ptr;
    Vec3f *out = out_ptr;

    out->x = lhs->x - rhs->x;
    out->y = lhs->y - rhs->y;
    out->z = lhs->z - rhs->z;
}

void Cs_Task_153(f32 scale, void *vec_ptr, void *out_ptr) {
    const Vec3f *vec = vec_ptr;
    Vec3f *out = out_ptr;

    out->x = vec->x * scale;
    out->y = vec->y * scale;
    out->z = vec->z * scale;
}

void Cs_Task_154(void) {
    void *view_mtx_raw = &gCsData_0205;
    const BhMatrix4f *view_mtx = view_mtx_raw;
    BhCsOpsMat3x3 rot_mtx;
    Vec3f frustum_edge;
    s16 row;
    s16 col;

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            rot_mtx.m[row][col] = view_mtx->m[col][row];
        }
    }

    frustum_edge.x = -BH_CS_OPS_FRUSTUM_HALF_EXTENT;
    frustum_edge.y = BH_CS_OPS_FRUSTUM_HALF_EXTENT;
    frustum_edge.z = 0.0f;
    Cs_Task_145(&rot_mtx, &frustum_edge.x, &gCsData_0250);

    frustum_edge.x = -frustum_edge.x;
    Cs_Task_145(&rot_mtx, &frustum_edge.x, &gCsData_0251);

    Cs_Task_146(&gCsData_0250, &gCsData_0251, &gCsData_0252);
    Cs_Task_150(&gCsData_0252, &gCsData_0252);
}
