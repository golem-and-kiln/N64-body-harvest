#ifndef RENDER_VIEWPORT_AND_GFX_HELPERS_H
#define RENDER_VIEWPORT_AND_GFX_HELPERS_H

#include "common.h"

/* N64 RDRAM KSEG0 base and physical address mask. */
#define BH_RDRAM_KSEG0_BASE          0x80000000U
#define BH_K0_TO_PHYS_MASK           0x1FFFFFFFU

/* Screen dimensions, clipping, and tile grid constants. */
#define BH_SCREEN_WIDTH_LORES        320
#define BH_SCREEN_HEIGHT_LORES       240
#define BH_SCREEN_WIDTH_OVERSCAN     304
#define BH_SCREEN_HEIGHT_OVERSCAN    230
#define BH_SCREEN_CLIP_MAX           319.0f
#define BH_TILE_SIZE_PX              32
#define BH_TILE_SIZE_F               32.0f
#define BH_SKY_BAND_WIDTH            320
#define BH_SKY_BAND_HEIGHT           128
#define BH_SKY_BAND_SCALE_X          2.0f
#define BH_SKY_BAND_SCALE_Y          1.5f
#define BH_SKY_BAND_WRAP_OFFSET      640
#define BH_SKY_SOLID_ERA             2
#define BH_SKY_SOLID_BIT             0x1E
#define BH_SKY_ANGLE_SCALE           8192
#define BH_SKY_PITCH_DIVISOR         36
#define BH_SKY_PLAYER_Y_DIVISOR      15.0f
#define BH_SKY_MIN_TOP_Y             2
#define BH_SKY_DEFAULT_HORIZON_X     0x53C5
#define BH_SKY_DEFAULT_HORIZON_Y     0x0CCF
#define BH_SKY_DEFAULT_CAM_HEIGHT    244.0f

/* Fixed-point and trigonometric interpolation constants. */
#define BH_LERP_PROGRESS_MASK        0xFFFFU
#define BH_LERP_PROGRESS_MAX_D       65535.0
#define BH_TRIG_UNIT_D               32768.0
#define BH_TRIG_QUARTER_TURN         0x4000
#define BH_TRIG_HALF_TURN            0x8000
#define BH_TRIG_THREE_QUARTER_TURN   0xC000
#define BH_OSC_DECAY_OFFSET_D        16384.0
#define BH_OSC_DECAY_SCALE_D         1.5
#define BH_U32_OVERFLOW_D            4294967296.0

/* F3DEX / RDP display list command words and bitfields. */
#define BH_GFX_MTX_SIZE              0x40U
#define BH_GFX_SP_MTX_PROJ_LOAD      0x01030040U
#define BH_GFX_SP_MTX_MV_LOAD        0x01020040U
#define BH_GFX_DP_PIPESYNC           0xE7000000U
#define BH_GFX_DP_TILESYNC           0xE8000000U
#define BH_GFX_DP_LOADSYNC           0xE6000000U
#define BH_GFX_DP_SETOTHERMODE_LUT   0xBA000E02U
#define BH_GFX_DP_TEXLUT_RGBA16      0x00008000U
#define BH_GFX_DP_SETOTHERMODE_CYC   0xBA001402U
#define BH_GFX_DP_CYC_FILL_VAL       0x00300000U
#define BH_GFX_DP_SETOTHERMODE_PERSP 0xBA001301U
#define BH_GFX_DP_TP_NONE            0x00000000U
#define BH_GFX_DP_TP_PERSP           0x00080000U
#define BH_GFX_SP_TEXTURE_ON         0xBB000001U
#define BH_GFX_SP_TEXTURE_OFF        0xBB000000U
#define BH_GFX_SP_TEXTURE_SCALE      0x80008000U
#define BH_GFX_DP_SETCOMBINE_HI      0xFCFFFFFFU
#define BH_GFX_DP_SETCOMBINE_TILE_LO 0xFFFCF279U
#define BH_GFX_DP_SETCOMBINE_END_LO  0xFFFE793CU
#define BH_GFX_DP_SETTIMG_HI         0xFD000000U
#define BH_GFX_DP_SETTIMG_RGBA16_HI  0xFD100000U
#define BH_GFX_DP_SETTILE_HI         0xF5000000U
#define BH_GFX_DP_SETTILE_LOAD_HI    0xF5000100U
#define BH_GFX_DP_SETTILE_LOAD_TILE7 0x07000000U
#define BH_GFX_DP_LOADTLUT_HI        0xF0000000U
#define BH_GFX_DP_LOADTLUT_256_LO    0x073FC000U
#define BH_GFX_DP_LOADTLUT_16_LO     0x0703C000U
#define BH_GFX_DP_LOADBLOCK_HI       0xF3000000U
#define BH_GFX_DP_LOADBLOCK_T7_BASE  0x003FF000U
#define BH_GFX_DP_SETTILESIZE_HI     0xF2000000U
#define BH_GFX_DP_SETTILESIZE_32X32  0x0007C07CU
#define BH_GFX_DP_TEXRECT_HI         0xE4000000U
#define BH_GFX_DP_TEXRECT_RDH        0xB4000000U
#define BH_GFX_DP_TEXRECT_RDH_DSDX   0xB3000000U
#define BH_GFX_DP_SETFILLCOLOR       0xF7000000U
#define BH_GFX_DP_FILLRECT_HI        0xF6000000U
#define BH_GFX_DP_FILLRECT_TOP_HI    0xF6000090U
#define BH_GFX_RECT_BORDER_BOTTOM    38
#define BH_GFX_TEXRECT_SCALE_UNIT    1024.0f

/* Level loop states and overlay/comms dispatch IDs used by Render_Routine_049. */
#define BH_FINAL_ERA_ID              5
#define BH_MAIN_MODE_LOADING         5
#define BH_MAIN_MODE_GAMEPLAY        0
#define BH_SUBSTATE_LOADING          7
#define BH_FRONTEND_RETURN_STATE     3
#define BH_EXIT_TARGET_FRONTEND      4
#define BH_COMMS_ENDING_MODE         3
#define BH_OVL_STATE_ERA_TRANSITION  2
#define BH_OVL_STATE_GAME_OVER_A     3
#define BH_OVL_STATE_GAME_OVER_B     5
#define BH_OVL_STATE_ENDING          6
#define BH_OVL_STATE_GAMEPLAY        8
#define BH_MS_PER_SECOND             1000U

/* Stage exit outcome codes written by Render_Routine_048 into gBhState_0208. */
typedef enum BhStageExitMode {
    BH_STAGE_EXIT_FAIL = 0,     /* Player failed or demo ended; show game over / return to frontend */
    BH_STAGE_EXIT_QUIT = 1,     /* User exited stage directly back to frontend */
    BH_STAGE_EXIT_CLEAR = 2     /* Era completed; record stats and advance or trigger ending */
} BhStageExitMode;

/* Union for converting between 32-bit N64 addresses and pointers without plain casts. */
typedef union BhViewportAddrConv {
    uintptr_t addr;
    void *ptr;
} BhViewportAddrConv;

/* Function-pointer bridge for SDK matrix routines whose symbol names in bh_sdk.h are shifted. */
typedef union BhViewportSdkBridge {
    void (*sdk_lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye,
                          f32 x_at, f32 y_at, f32 z_at,
                          f32 x_up, f32 y_up, f32 z_up);
    void (*sdk_ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
    void (*ortho_fn)(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
    void (*rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
} BhViewportSdkBridge;

/* Function-pointer adapter for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef s32 (*BhViewportBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhViewportGfxCmd {
    u32 w0;
    u32 w1;
} BhViewportGfxCmd;

/* Leading world position fields of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhViewportPlayerPos {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
} BhViewportPlayerPos;

/* Unpacked 8-bit RGB sky/backdrop color triplet stored in gBhState_0145 / gBhState_0146. */
typedef struct BhViewportSkyRgb {
    u8 r;                       /* 0x00: Red channel (5-bit scaled) */
    u8 g;                       /* 0x01: Green channel (5-bit scaled) */
    u8 b;                       /* 0x02: Blue channel (5-bit scaled) */
    u8 alpha_byte;              /* 0x03: Trailing byte slot */
} BhViewportSkyRgb;

/* Per-era fog/sky color entry in gBhConst_0013 (4 bytes). */
typedef struct BhEraFogColorEntry {
    u8 r;                       /* 0x00: Fog/sky red component */
    u8 g;                       /* 0x01: Fog/sky green component */
    u8 b;                       /* 0x02: Fog/sky blue component */
    u8 fog_param;               /* 0x03: Era fog density/flag byte */
} BhEraFogColorEntry;

/* Per-era fog near/far distance pair in gBhConst_0009 (4 bytes). */
typedef struct BhEraFogRangeEntry {
    s16 near_dist;              /* 0x00: Fog near distance */
    s16 far_dist;               /* 0x02: Fog far distance */
} BhEraFogRangeEntry;

/* Camera/listener state block anchored at gBhState_0416 (0x14 bytes). */
typedef struct BhViewportCameraState {
    s16 mode;                   /* 0x00: Listener/camera mode */
    s16 slot_02;                /* 0x02: Alignment halfword */
    f32 pos_x;                  /* 0x04: Listener X coordinate */
    f32 pos_y;                  /* 0x08: Listener Y coordinate */
    f32 pos_z;                  /* 0x0C: Listener Z coordinate */
    f32 horizon_height;         /* 0x10: Camera/horizon height parameter */
} BhViewportCameraState;

/* Frontend/menu transition state block anchored at gBhState_0213 (0x44 bytes). */
typedef struct BhFrontendTransitionState {
    u8 data_00[0x30];           /* 0x00: Preceding frontend state bytes */
    s32 state_30;               /* 0x30: Active menu substate (cleared on exit) */
    u8 data_34[0x0C];           /* 0x34: Intermediate frontend state bytes */
    s32 state_40;               /* 0x40: Return screen mode (3 on frontend return) */
} BhFrontendTransitionState;

/* Active player progress record pointed to by gBhState_0214. */
typedef struct BhPlayerRunStats {
    u8 data_00[0x30];           /* 0x00: Player run state fields */
    s32 score;                  /* 0x30: Current accumulated score */
} BhPlayerRunStats;

/* In-memory per-era progress record in gBhState_0207 (8 bytes). */
typedef struct BhViewportEraProgress {
    s32 score;                  /* 0x00: Best/recorded era score */
    u16 time;                   /* 0x04: Elapsed era time in seconds */
    u16 people_saved;           /* 0x06: Humans saved in this era */
} BhViewportEraProgress;

#endif /* RENDER_VIEWPORT_AND_GFX_HELPERS_H */
