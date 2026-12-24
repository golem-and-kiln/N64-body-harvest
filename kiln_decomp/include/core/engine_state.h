#ifndef CORE_ENGINE_STATE_H
#define CORE_ENGINE_STATE_H

#include "common.h"

/* N64 RDRAM KSEG0 base and 4 MB top offset for boot BSS clear. */
#define BH_RDRAM_BASE_KSEG0         0x80000000U
#define BH_RDRAM_END_OFFSET         0x003FFFFFU
#define BH_K0_TO_PHYS_MASK          0x1FFFFFFFU

/* Screen transition grid and timing constants. */
#define BH_FX_GRID_COLS             16
#define BH_FX_GRID_ROWS             12
#define BH_FX_TILE_HEIGHT           20
#define BH_FX_HALF_SCREEN_Y         120
#define BH_FX_FRAME_STEP_CAP        0x80
#define BH_FX_FRAME_STEP_MAX        0x7F
#define BH_FX_WARP_SCALE_MAX        32767.0
#define BH_FX_WARP_RADIUS_SQ        25
#define BH_FX_WARP_CENTER_X_LO      6
#define BH_FX_WARP_CENTER_X_HI      4
#define BH_FX_WARP_CENTER_Y_LO      7
#define BH_FX_WARP_CENTER_Y_HI      1
#define BH_FX_WARP_SPLIT_COL        5
#define BH_FX_WARP_SPLIT_ROW        4
#define BH_FX_WARP_HALF_TILE_X      0x480
#define BH_FX_WARP_HALF_TILE_Y      0x300
#define BH_FX_FALL_GRAVITY          2.8
#define BH_FX_FOV_DEGREES           30.0f
#define BH_FX_HALF_FOV_RAD          0.2617994f
#define BH_FX_NEAR_PLANE            10.0f
#define BH_FX_FAR_PLANE             6000.0f
#define BH_FX_PERSP_SCALE           1.0f

/* F3DEX / RDP display list command words for screen transition quad rendering. */
#define BH_GFX_DP_PIPESYNC_HI       0xE7000000U
#define BH_GFX_DP_TILESYNC_HI       0xE8000000U
#define BH_GFX_DP_LOADSYNC_HI       0xE6000000U
#define BH_GFX_SP_CLEAR_GEOM_HI     0xB6000000U
#define BH_GFX_SP_CLEAR_GEOM_LO     0x00023001U
#define BH_GFX_DP_RENDERMODE_HI     0xB900031DU
#define BH_GFX_DP_RENDERMODE_LO     0x00552048U
#define BH_GFX_SP_TEXTURE_HI        0xBB000001U
#define BH_GFX_SP_TEXTURE_LO        0x80008000U
#define BH_GFX_DP_OTHERMODE_H1_HI   0xBA001301U
#define BH_GFX_DP_OTHERMODE_H1_LO   0x00080000U
#define BH_GFX_DP_OTHERMODE_H2_HI   0xBA000C02U
#define BH_GFX_SP_PERSPNORM_HI      0xBC00000EU
#define BH_GFX_SP_MTX_PROJ_LOAD_HI  0x01030040U
#define BH_GFX_SP_MTX_MV_LOAD_HI    0x01010040U
#define BH_GFX_SP_MTX_MV_MUL_HI     0x01020040U
#define BH_GFX_SP_MTX_MODEL_MUL_HI  0x01000040U
#define BH_GFX_DP_SETTIMG_RGBA16    0xFD10013FU
#define BH_GFX_DP_SETTILE_LOAD_HI   0xF5100000U
#define BH_GFX_DP_SETTILE_LOAD_LO   0x07080200U
#define BH_GFX_DP_SETTILE_DRAW_LO   0x00080200U
#define BH_GFX_DP_LOADTILE_HI       0xF4000000U
#define BH_GFX_DP_LOADTILE_TILE_7   0x07000000U
#define BH_GFX_DP_SETTILESIZE_HI    0xF2000000U
#define BH_GFX_SP_VERTEX_4_HI       0x0400103FU
#define BH_GFX_SP_2TRIANGLES_HI     0xB1000204U
#define BH_GFX_SP_2TRIANGLES_LO     0x00020406U
#define BH_GFX_MTX_SIZE             0x40U

/* Boot thread IDs, priorities, manager capacities, and VI timing registers. */
#define BH_BOOT_THREAD_ID           1
#define BH_BOOT_THREAD_PRI          10
#define BH_SCHED_THREAD_ID          6
#define BH_SCHED_THREAD_PRI         8
#define BH_MAIN_THREAD_ID           3
#define BH_MAIN_THREAD_PRI          4
#define BH_ENGINE_THREAD_ID         7
#define BH_ENGINE_THREAD_PRI        5
#define BH_VI_MANAGER_PRI           0xFE
#define BH_PI_MANAGER_PRI           0x96
#define BH_PI_CMD_QUEUE_SIZE        8
#define BH_RENDER_INIT_ARG0         9
#define BH_RENDER_INIT_ARG1         5
#define BH_TV_TYPE_PAL              0
#define BH_TV_TYPE_MPAL             2
#define BH_VI_ACTIVE_BURST_VAL      0x36DU
#define BH_VI_PAL_TIMING_REG        0x00330251U

/* Union for converting 32-bit guest addresses to and from opaque pointers. */
typedef union BhCoreHandle {
    u32 u32_val;
    s32 s32_val;
    uintptr_t addr;
    void *ptr;
} BhCoreHandle;

/* Typed bridge for SDK/helper routines whose declared prototypes differ from call sites. */
typedef union BhCoreFnBridge {
    void (*void_fn)(void);
    void (*copy_fb_fn)(void *src, void *dst);
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*sdk_persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
    void (*vi_feat_fn)(u32 func);
    void (*vi_swap_fn)(void *frame_buf_ptr);
    void (*s32_entry_fn)(s32 arg);
    void (*thread_entry_fn)(void *arg);
} BhCoreFnBridge;

/* Screen transition effect descriptor entry in gBhConst_0046 (0x20 bytes on N64). */
typedef struct BhScreenFxDesc {
    void (*vertex_fn)(s16 col, s16 row, s16 corner_dx, s16 corner_dy);
    s16 initial_intensity;
    s16 reserved_06;
    f32 initial_speed;
    f32 speed_accel;
    s16 end_intensity;
    s16 reserved_12;
    u32 reserved_14[3];
} BhScreenFxDesc;

/* Active screen transition descriptor pointer and velocity state (0x80059CDC..0x80059CE0). */
typedef struct BhScreenFxRunner {
    BhScreenFxDesc *desc;
    f32 step_speed;
} BhScreenFxRunner;

/* Falling/drifting tile motion state pointed to by gBhState_0258. */
typedef struct BhTileMotionState {
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 vel_x;
    f32 vel_y;
} BhTileMotionState;

/* 8-byte RSP/RDP display list command pair. */
typedef struct EngineStateBhGfxCmd {
    u32 word0;
    u32 word1;
} EngineStateBhGfxCmd;

/* 16-byte N64 vertex structure (Vtx_t layout). */
typedef struct BhVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhVtx;

/* Minimal OSThread header fields cleared before osCreateThread. */
typedef struct BhBootThreadHead {
    struct BhBootThreadHead *next;
    s32 priority;
    struct BhBootThreadHead **queue;
} BhBootThreadHead;

/* VI configuration registers at offset 0x52C..0x530 of gBhConst_0142. */
typedef struct BhBootViConfig {
    u32 entries[0x52C / 4];
    u32 burst_reg;
    u32 width_reg;
} BhBootViConfig;

/* 8-byte framebuffer clearing quad-halfword unit. */
typedef struct BhFbQuadHalfword {
    s16 h[4];
} BhFbQuadHalfword;

#endif /* CORE_ENGINE_STATE_H */
