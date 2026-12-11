#ifndef CORE_GAME_LOOP_AND_MODE_CORE_H
#define CORE_GAME_LOOP_AND_MODE_CORE_H

#include "common.h"
#include "types/bh_structs.h"

/* Core game loop, stage initialization, fog/lighting, and scene render pass constants. */
#define BH_GAMELOOP_K0_PHYS_MASK        0x1FFFFFFFU
#define BH_GAMELOOP_USEC_PER_SEC        1000000ULL
#define BH_GAMELOOP_USEC_PER_MSEC       1000U

#define BH_GAMELOOP_BOUNDS_MIN_X_PAD    0x800
#define BH_GAMELOOP_BOUNDS_MIN_Z_PAD    0x900
#define BH_GAMELOOP_BOUNDS_MAX_PAD      0x700

#define BH_GAMELOOP_WARPS_PER_ERA       6
#define BH_GAMELOOP_WARP_SPECIAL        5
#define BH_GAMELOOP_INVENTORY_COUNT     7
#define BH_GAMELOOP_INV_SLOT0_INIT      2

#define BH_GAMELOOP_AREA_BOUND_MIN      (-0x6F)
#define BH_GAMELOOP_AREA_BOUND_MAX      0x6F
#define BH_GAMELOOP_TILE_MAP_OFFSET     0x10100U
#define BH_GAMELOOP_GRID_CENTER_OFFSET  0x77
#define BH_GAMELOOP_GRID_MASK           0xFF
#define BH_GAMELOOP_COLLISION_PARAM     0x32

#define BH_GAMELOOP_FLAG_EASY_REQ       0x80U
#define BH_GAMELOOP_FLAG_EASY_ACTIVE    0x40U
#define BH_GAMELOOP_EASY_HEALTH         0x28U
#define BH_GAMELOOP_EASY_LIVES          8U
#define BH_GAMELOOP_NORMAL_HEALTH       0x19U
#define BH_GAMELOOP_NORMAL_LIVES        6U

#define BH_GAMELOOP_DEFAULT_FOV         0x2D
#define BH_GAMELOOP_COORD_INIT_F        32767.0f
#define BH_GAMELOOP_CAM_EYE_Y_INIT      4000.0f
#define BH_GAMELOOP_CAM_TGT_Y_INIT      1000.0f
#define BH_GAMELOOP_CAM_DIST_PRE        0x1770
#define BH_GAMELOOP_CAM_PITCH_PRE       0x19U
#define BH_GAMELOOP_CAM_DIST_INIT       0x12C
#define BH_GAMELOOP_CAM_PITCH_INIT      0x71CU
#define BH_GAMELOOP_CAM_YAW_INIT        0xFA0U
#define BH_GAMELOOP_TRIG_SCALE          32768.0
#define BH_GAMELOOP_SHAKE_FLAG          0x80
#define BH_GAMELOOP_SHAKE_SCALE         32.0

#define BH_GAMELOOP_ERA_OP_10           0x10
#define BH_GAMELOOP_ERA_OP_13           0x13
#define BH_GAMELOOP_ERA_OP_0E           0x0E
#define BH_GAMELOOP_ERA_OP_11           0x11

#define BH_GAMELOOP_DEBUG_LOG_FLAG      0x30U
#define BH_GAMELOOP_CAM_MODE_3          3
#define BH_GAMELOOP_MODE_GAMEPLAY       1
#define BH_GAMELOOP_MAIN_MODE_2         2U
#define BH_GAMELOOP_RENDER_OK           0U
#define BH_GAMELOOP_RENDER_ABORT        2U

#define BH_GAMELOOP_SCISSOR_SCALE       4.0f
#define BH_GAMELOOP_SCISSOR_MASK        0xFFFU
#define BH_GAMELOOP_RECT_COORD_MASK     0x3FF

#define BH_GAMELOOP_FOG_SCALE_NUM       0x1F400
#define BH_GAMELOOP_FOG_ALPHA_OPAQUE    0xFFU
#define BH_GAMELOOP_DEFAULT_FOG_POS     0x05000500U
#define BH_GAMELOOP_FLASH_FOG_R         0xBE
#define BH_GAMELOOP_FLASH_FOG_G         0xBE
#define BH_GAMELOOP_FLASH_FOG_B         0xFF

#define BH_GAMELOOP_PERSP_MTX_OFFSET    0x140U
#define BH_GAMELOOP_LOOKAT_MTX_OFFSET   0x200U
#define BH_GAMELOOP_PERSP_ASPECT        (4.0f / 3.0f)
#define BH_GAMELOOP_PERSP_NEAR          10.0f
#define BH_GAMELOOP_PERSP_FAR           10000.0f

/* RSP/RDP display list command words and operands used by core rendering passes. */
#define BH_GFX_SP_MTX_PROJ_LOAD         0x01010040U
#define BH_GFX_SP_MTX_MV_LOAD           0x01020040U
#define BH_GFX_SP_MTX_PERSP_LOAD        0x01030040U
#define BH_GFX_SP_MOVEMEM_VIEWPORT      0x03800010U
#define BH_GFX_SP_DL                    0x06000000U
#define BH_GFX_DP_CLEAR_GEOM_MODE       0xB6000000U
#define BH_GFX_DP_SET_GEOM_MODE         0xB7000000U
#define BH_GFX_DP_SET_OTHERMODE_L       0xB900031DU
#define BH_GFX_DP_SET_OTHERMODE_H_FOG   0xBA000C02U
#define BH_GFX_DP_SET_OTHERMODE_H_Z     0xBA000E02U
#define BH_GFX_DP_SET_CYCLE_TYPE        0xBA001402U
#define BH_GFX_SP_TEXTURE_ON            0xBB000001U
#define BH_GFX_SP_MOVEWORD_LIGHT0_A     0xBC000404U
#define BH_GFX_SP_MOVEWORD_LIGHT0_B     0xBC000C04U
#define BH_GFX_SP_MOVEWORD_LIGHT1_A     0xBC001404U
#define BH_GFX_SP_MOVEWORD_LIGHT1_B     0xBC001C04U
#define BH_GFX_SP_MOVEWORD_FOG          0xBC000008U
#define BH_GFX_SP_MOVEWORD_PERSPNORM    0xBC00000EU
#define BH_GFX_DP_PIPE_SYNC             0xE7000000U
#define BH_GFX_DP_SET_SCISSOR           0xED000000U
#define BH_GFX_DP_FILL_RECT             0xF6000000U
#define BH_GFX_DP_SET_FILL_COLOR        0xF7000000U
#define BH_GFX_DP_SET_FOG_COLOR         0xF8000000U
#define BH_GFX_DP_SET_COMBINE_WATER_HI  0xFCFFFFFFU
#define BH_GFX_DP_SET_COMBINE_WATER_LO  0xFFFE7838U

#define BH_GFX_GEOM_MODE_WATER          0x00022001U
#define BH_GFX_GEOM_MODE_SHADE          0x00020000U
#define BH_GFX_GEOM_MODE_ZBUF           0x00010204U
#define BH_GFX_GEOM_MODE_INIT           0x00002000U
#define BH_GFX_OTHERMODE_L_SCENE        0xC8112478U
#define BH_GFX_CYCLE_FILL               0x00300000U
#define BH_GFX_CYCLE_2CYCLE             0x00100000U
#define BH_GFX_ZSOURCE_PRIM             0x00008000U
#define BH_GFX_FOG_TEX_MODE             0x00002000U
#define BH_GFX_TEXTURE_SCALE_HALF       0x80008000U
#define BH_GFX_LIGHT_VEC_POS            0x00000004U
#define BH_GFX_LIGHT_VEC_NEG            0x0000FFFCU

/* Era identifiers stored in gBhState_0004. */
typedef enum BhGameLoopEraId {
    BH_GAMELOOP_ERA_GREECE  = 1,
    BH_GAMELOOP_ERA_JAVA    = 2,
    BH_GAMELOOP_ERA_AMERICA = 3,
    BH_GAMELOOP_ERA_SIBERIA = 4,
    BH_GAMELOOP_ERA_COMET   = 5
} BhGameLoopEraId;

/* Frame timer update modes passed to GameLoop_002. */
typedef enum BhGameLoopTimerMode {
    BH_GAMELOOP_TIMER_CONTINUE = 0,
    BH_GAMELOOP_TIMER_SYNC     = 1,
    BH_GAMELOOP_TIMER_RESET    = 2
} BhGameLoopTimerMode;

/* Dispatch codes handled by GameLoop_001. */
typedef enum BhGameLoopDispatchOp {
    BH_GAMELOOP_OP_7 = 7,
    BH_GAMELOOP_OP_8 = 8
} BhGameLoopDispatchOp;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhGameLoopGfxCmd {
    u32 w0;                     /* 0x00: Upper command word */
    u32 w1;                     /* 0x04: Lower command word */
} BhGameLoopGfxCmd;

/* Minimal callback/event object passed to GameLoop_004. */
typedef struct BhGameLoopDispatchObj {
    u8 data_00[9];              /* 0x00..0x08: Leading object bytes */
    u8 slot_09;                 /* 0x09: Sub-handler argument forwarded to GameLoop_079 */
} BhGameLoopDispatchObj;

/* 8-byte warp/spawn table entry; gBhConst_0215 anchors Era 1 index 0. */
typedef struct BhGameLoopWarpPoint {
    s16 tile_x;                 /* 0x00: Initial grid tile X */
    s16 tile_z;                 /* 0x02: Initial grid tile Z */
    u8 stage_index;             /* 0x04: Start-point / stage index */
    u8 slot_05;                 /* 0x05: Reserved byte */
    s16 yaw;                    /* 0x06: Initial player/vehicle yaw */
} BhGameLoopWarpPoint;

/* Initial vehicle/player spawn block anchored at gArenaWork_0106. */
typedef struct BhGameLoopStartInfo {
    s16 tile_x;                 /* 0x00: Spawn grid tile X */
    s16 tile_z;                 /* 0x02: Spawn grid tile Z */
    s16 slot_04;                /* 0x04: Intermediate spawn halfword */
    s16 slot_06;                /* 0x06: Intermediate spawn halfword */
    s16 yaw;                    /* 0x08: Spawn heading angle */
} BhGameLoopStartInfo;

/* 8-byte per-era progress record anchored at gBhState_0207. */
typedef struct BhGameLoopEraProgress {
    s32 score;                  /* 0x00: Recorded era score */
    u16 time_seconds;           /* 0x04: Elapsed time in seconds */
    u16 humans_saved;           /* 0x06: Saved humans count */
} BhGameLoopEraProgress;

/* 0x44-byte active player/camera state block anchored at gBhState_0213 and pointed to by gBhState_0214. */
typedef struct BhGameLoopPlayerState {
    f32 cam_eye_x;              /* 0x00: Camera eye X */
    f32 cam_eye_y;              /* 0x04: Camera eye Y */
    f32 cam_eye_z;              /* 0x08: Camera eye Z */
    f32 cam_target_x;           /* 0x0C: Camera target X */
    f32 cam_target_y;           /* 0x10: Camera target Y */
    f32 cam_target_z;           /* 0x14: Camera target Z */
    s16 spawn_x;                /* 0x18: Initial world X */
    s16 spawn_z;                /* 0x1A: Initial world Z */
    s16 cam_dist;               /* 0x1C: Orbit camera distance */
    u16 cam_pitch;              /* 0x1E: Orbit camera pitch angle */
    u8 data_20[0x10];           /* 0x20..0x2F: Intermediate player state bytes */
    s32 score;                  /* 0x30: Active score */
    s16 slot_34;                /* 0x34: Cleared auxiliary halfword */
    s16 slot_36;                /* 0x36: Cleared auxiliary halfword */
    u32 vehicle_ptr;            /* 0x38: 32-bit guest pointer to vehicle pool */
    s16 prev_x;                 /* 0x3C: Previous world X */
    s16 prev_z;                 /* 0x3E: Previous world Z */
    u8 data_40[4];              /* 0x40..0x43: Trailing state bytes */
} BhGameLoopPlayerState;

/* Leading fields of the active player/vehicle view pointed to by gBhState_0019. */
typedef struct BhGameLoopPlayerView {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Heading angle */
} BhGameLoopPlayerView;

/* Union for converting between 32-bit virtual addresses and pointers without plain casts. */
typedef union BhGameLoopAddrConv {
    uintptr_t addr;
    void *ptr;
    s32 *s32_ptr;
} BhGameLoopAddrConv;

#endif /* CORE_GAME_LOOP_AND_MODE_CORE_H */
