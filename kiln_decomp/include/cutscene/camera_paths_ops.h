#ifndef CUTSCENE_CAMERA_PATHS_OPS_H
#define CUTSCENE_CAMERA_PATHS_OPS_H

#include "common.h"

/* Cutscene state flags in gCsData_0116 used by dialogue/camera overlay updates. */
#define BH_CS_OPS_STATE_ACTIVE         0x0001
#define BH_CS_OPS_FLAG_DIALOG_ACTIVE   0x0002
#define BH_CS_OPS_FLAG_END_CALLBACK    0x0008
#define BH_CS_OPS_FLAG_BOOK_OPEN       0x0400
#define BH_CS_OPS_FLAG_COMM_DONE       0x1000

/* Dialogue box tint and text color channel values for Comms_Routine_024 and color globals. */
#define BH_CS_OPS_COMMS_NONE           0xFFFFU
#define BH_CS_OPS_DLG_BG_LOW           0x32
#define BH_CS_OPS_DLG_BG_HIGH          0x78
#define BH_CS_OPS_DLG_COLOR_MID        0x7F
#define BH_CS_OPS_DLG_COLOR_HIGH       0xC8
#define BH_CS_OPS_DLG_COLOR_PEAK       0xDC
#define BH_CS_OPS_DLG_COLOR_FULL       0xFF

/* RDP display list commands emitted around dialogue portrait/text rendering. */
#define BH_CS_OPS_RDP_PIPE_SYNC_W0     0xE7000000U
#define BH_CS_OPS_RDP_SET_COMBINE_W0   0xFC121824U
#define BH_CS_OPS_RDP_SET_COMBINE_W1   0xFF33FFFFU

/* Half-unit view-frustum ray offset used to derive the frustum normal in Cs_Task_154. */
#define BH_CS_OPS_FRUSTUM_HALF_EXTENT  0.5f

/* Union for converting between pointer values and 32-bit guest addresses without casts. */
typedef union BhCsOpsPtrConv {
    uintptr_t addr;
    void *ptr;
} BhCsOpsPtrConv;

/* 64-bit RSP/RDP display list command pair written to the cursor in gBhState_0023. */
typedef struct BhCsOpsGfxCmd {
    u32 w0; /* 0x00: Upper 32-bit GBI command word */
    u32 w1; /* 0x04: Lower 32-bit GBI payload word */
} BhCsOpsGfxCmd;

/* 3x3 single-precision floating-point matrix used by cutscene vector transforms. */
typedef struct BhCsOpsMat3x3 {
    f32 m[3][3]; /* 0x00: 3x3 column/row matrix elements */
} BhCsOpsMat3x3;

#endif /* CUTSCENE_CAMERA_PATHS_OPS_H */
