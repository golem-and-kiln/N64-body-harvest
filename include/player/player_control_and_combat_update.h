#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_UPDATE_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_UPDATE_H

#include "common.h"
#include "types/bh_structs.h"

/* Sky fade and palette transition constants (PlayerControl_049..PlayerControl_051). */
#define BH_FADE_PALETTE_SIZE           256
#define BH_FADE_STAGE_THRESHOLD        0x3D
#define BH_FADE_STAGE1_STEPS           60.0f
#define BH_FADE_STAGE2_STEPS           15.0f
#define BH_FADE_STAGE2_BASE            0x3C
#define BH_FADE_HALF_TURN_F            32768.0f
#define BH_FADE_HALF_TURN_D            32768.0
#define BH_FADE_HALFWORD_MASK          0xFFFFU
#define BH_FADE_WAVE_STOP_TIMER        0x24
#define BH_FADE_WAVE_ACTOR_ALL         0xFFU
#define BH_FADE_WAVE_EVENT_ID          0x21
#define BH_FADE_GAMEPLAY_STATE         1
#define BH_FADE_RGB555_R_SHIFT         11
#define BH_FADE_RGB555_G_SHIFT         6
#define BH_FADE_RGB555_B_SHIFT         1

/* Lightning flash and thunder effect constants (PlayerControl_052..PlayerControl_053). */
#define BH_LIGHTNING_IDLE_TICK         (-1)
#define BH_LIGHTNING_BURST_TICKS       8
#define BH_LIGHTNING_BURST_LAST_OFFSET 7
#define BH_LIGHTNING_BURST_MIN_COUNT   2
#define BH_LIGHTNING_COORD_SHIFT       7
#define BH_LIGHTNING_DIST_ATTEN_512    0.001953125
#define BH_LIGHTNING_DIST_ATTEN_256    0.00390625
#define BH_LIGHTNING_FOG_BASE          200.0f
#define BH_LIGHTNING_FOG_DIST_SCALE    100.0f
#define BH_LIGHTNING_FOG_TICK_STEP     0x0F
#define BH_LIGHTNING_SKY_BASE          28.0f
#define BH_LIGHTNING_SKY_DIST_SCALE    10.0f
#define BH_LIGHTNING_FOG_NEAR_STEP     0x32
#define BH_LIGHTNING_SFX_ID            0xE8
#define BH_LIGHTNING_SFX_DIST_MUL      5
#define BH_LIGHTNING_SFX_VOL_BASE      0.2
#define BH_LIGHTNING_SFX_VOL_MIN       0.1
#define BH_LIGHTNING_SFX_VOL_DEFAULT   0.1f
#define BH_LIGHTNING_SFX_PAN_MIN       (-0x4000)
#define BH_LIGHTNING_SFX_PAN_MAX       (-0x8000)
#define BH_LIGHTNING_ERA_AUDIO_ALT     3
#define BH_LIGHTNING_SKY_MODE_HALF     2U
#define BH_LIGHTNING_SKY_MODE_DARK     3U

/* Union for converting between 32-bit guest addresses, callbacks, and host pointers without casts. */
typedef void (*BhPlayerOverlayFn)(void);
typedef s8 (*BhPlayerRegisterHookFn)(BhPlayerOverlayFn hook_fn);
typedef s32 (*BhPlayerUnregisterHookFn)(BhPlayerOverlayFn hook_fn);

typedef union BhPlayerUpdateAddrConv {
    uintptr_t addr;
    void *ptr;
} BhPlayerUpdateAddrConv;

/* Leading world position fields of the active player/vehicle record at gBhState_0019. */
typedef struct BhPlayerUpdatePosView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
} BhPlayerUpdatePosView;

/* 4-byte per-era fog near/far range entry in gBhConst_0009. */
typedef struct BhPlayerUpdateFogRange {
    s16 near_dist;      /* 0x00: Near fog plane distance */
    s16 far_dist;       /* 0x02: Far fog plane distance */
} BhPlayerUpdateFogRange;

/* 3x3 column-major floating-point transform matrix used by PlayerControl_054. */
typedef struct BhPlayerMat3f {
    f32 m[3][3];        /* 0x00..0x23: 3 basis column vectors */
} BhPlayerMat3f;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_UPDATE_H */
