#ifndef FRONTEND_STAGE_AND_SLOT_SELECT_OPS_H
#define FRONTEND_STAGE_AND_SLOT_SELECT_OPS_H

#include "common.h"

/* Digit display and era transition constants. */
#define BH_FE_OPS_DIGIT_COUNT           4
#define BH_FE_OPS_DIGIT_DIVISOR_INIT    1000
#define BH_FE_OPS_DIGIT_TEX_SHIFT       10
#define BH_FE_OPS_DIGIT_TMEM_STEP       0x80U
#define BH_FE_OPS_YEAR_STEP_PER_YEAR    10
#define BH_FE_OPS_MID_STEP_OFFSET       16
#define BH_FE_OPS_END_STEP_OFFSET       10
#define BH_FE_OPS_MTX_SIZE_BYTES        0x40
#define BH_FE_OPS_PHYS_ADDR_MASK        0x1FFFFFFFU
#define BH_FE_OPS_KSEG0_BASE            0x80000000U

/* Transition camera and model animation constants. */
#define BH_FE_OPS_CAM_Z_STEP_SCALE      4
#define BH_FE_OPS_CAM_ORBIT_RANGE       100
#define BH_FE_OPS_CAM_ORBIT_DIVISOR     200
#define BH_FE_OPS_CAM_ORBIT_RADIUS      500
#define BH_FE_OPS_CAM_ORBIT_BASE_X      (-0xFA)
#define BH_FE_OPS_CAM_PITCH_HALF_TURN   0x8000
#define BH_FE_OPS_CAM_FADE_MAX          0x20
#define BH_FE_OPS_RING_Z_OFFSET         (-0xA0)
#define BH_FE_OPS_POS_Z_PRE_MID_BIAS    (-0x96)
#define BH_FE_OPS_POS_Z_POST_MID_BIAS   (-0x12C)
#define BH_FE_OPS_POS_Z_STEP_SCALE      16
#define BH_FE_OPS_LOOK_RATE_X           200
#define BH_FE_OPS_LOOK_RATE_Y           100
#define BH_FE_OPS_LOOK_RATE_Z           400
#define BH_FE_OPS_BTN_PROMPT_SKIP       0x9000
#define BH_FE_OPS_BTN_PROMPT_DISMISS    0xD000

/* Language selector values stored in gBhConst_0029. */
typedef enum BhFeOpsLangId {
    BH_FE_OPS_LANG_ENGLISH = 0,
    BH_FE_OPS_LANG_FRENCH  = 1,
    BH_FE_OPS_LANG_GERMAN  = 2
} BhFeOpsLangId;

/* Frontend state modes stored in gBhState_0039. */
#define BH_FE_OPS_STATE_ERA_RETURN      3U
#define BH_FE_OPS_STATE_ERA_TRANSITION  4U

/* F3DEX RSP/RDP display list command words used during era transition rendering. */
#define BH_FE_OPS_GFX_MTX_MODEL_MUL     0x01000040U
#define BH_FE_OPS_GFX_MTX_MV_LOAD       0x01010040U
#define BH_FE_OPS_GFX_MTX_MV_MUL        0x01020040U
#define BH_FE_OPS_GFX_MTX_PROJ_LOAD     0x01030040U
#define BH_FE_OPS_GFX_MOVEMEM_BASE      0x03800010U
#define BH_FE_OPS_GFX_DL                0x06000000U
#define BH_FE_OPS_GFX_SETOTHERMODE_L    0xB900031DU
#define BH_FE_OPS_GFX_RENDERMODE_TRANS  0x005041C8U
#define BH_FE_OPS_GFX_SP_PERSPNORM      0xBC00000EU
#define BH_FE_OPS_GFX_RDPLOADSYNC       0xE6000000U
#define BH_FE_OPS_GFX_RDPTILESYNC       0xE8000000U
#define BH_FE_OPS_GFX_LOADBLOCK         0xF3000000U
#define BH_FE_OPS_GFX_LOADBLOCK_DIGIT   0x073FF200U
#define BH_FE_OPS_GFX_SETTILE_DIGIT_IA8 0xF5680000U
#define BH_FE_OPS_GFX_SETTILE_TILE_7    0x07000000U
#define BH_FE_OPS_GFX_SETTIMG_DIGIT_IA8 0xFD68001FU

/* Cast-free conversion union between guest addresses and host pointers. */
typedef union BhFeOpsValConv {
    void *ptr;
    const void *cptr;
    uintptr_t addr;
} BhFeOpsValConv;

/* Typed bridge for libultra matrix helpers (swapped in bh_sdk.h) and variadic text formatting. */
typedef union BhFeOpsFnBridge {
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*sdk_persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*raw_render_fn)(u8 *fmt, void *va0, s32 va1, void *va2);
    void (*fmt_text_fn)(const char *fmt, ...);
} BhFeOpsFnBridge;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhFeOpsGfxCmd {
    u32 word0;
    u32 word1;
} BhFeOpsGfxCmd;

/* Per-era year range and banner texture metadata entry (0x10 bytes). */
typedef struct BhFeOpsStageSpan {
    s32 start_year;     /* 0x00: Starting year for the stage transition */
    s32 end_year_base;  /* 0x04: Inclusive base end year (destination year is +1) */
    u32 era_tex_a;      /* 0x08: Primary era banner texture address */
    u32 era_tex_b;      /* 0x0C: Secondary era banner texture address */
} BhFeOpsStageSpan;

/* 3x3 single-precision matrix used by frontend vector transforms. */
typedef struct BhFeOpsMat3f {
    f32 m[3][3];
} BhFeOpsMat3f;

#endif /* FRONTEND_STAGE_AND_SLOT_SELECT_OPS_H */
