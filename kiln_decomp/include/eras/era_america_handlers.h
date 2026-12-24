#ifndef ERAS_ERA_AMERICA_HANDLERS_H
#define ERAS_ERA_AMERICA_HANDLERS_H

#include "common.h"
#include "types/bh_structs.h"

/* Actor table indexing and destruction debris constants for America_Task_072. */
#define BH_AMERICA_ACTOR_INDEX_MASK     0xFFU
#define BH_AMERICA_ACTOR_FLAG_DEAD      0x00100000U
#define BH_AMERICA_DEBRIS_KIND_DEFAULT  2U

/* Sliding gate geometry, trigger bounds, and animation constants for America_Task_073. */
#define BH_AMERICA_GATE_CENTER_X        0x47FE
#define BH_AMERICA_GATE_Y               0x0320
#define BH_AMERICA_GATE_Z               0x1644
#define BH_AMERICA_GATE_TRIGGER_RANGE   0x04B0
#define BH_AMERICA_GATE_OPEN_OFFSET     0x00F0
#define BH_AMERICA_GATE_OPEN_STEP       4
#define BH_AMERICA_GATE_CLOSE_STEP      0x0C
#define BH_AMERICA_GATE_RENDER_Y        0x00C8
#define BH_AMERICA_GATE_LEFT_RENDER_Z   0x0591
#define BH_AMERICA_GATE_RIGHT_RENDER_Z  0x0593
#define BH_AMERICA_GATE_SCALE_X         0x0200
#define BH_AMERICA_GATE_SCALE_YZ        0x0100
#define BH_AMERICA_GATE_FLIP_YAW        0x8000U
#define BH_AMERICA_GATE_HITBOX_LEFT_ID  0x0064U
#define BH_AMERICA_GATE_HITBOX_RIGHT_ID 0x0065U
#define BH_AMERICA_GATE_HITBOX_LEFT_X   0x4727
#define BH_AMERICA_GATE_HITBOX_RIGHT_X  0x48D5
#define BH_AMERICA_GATE_HALF_X          0x00D8
#define BH_AMERICA_GATE_HALF_Y          0x0016
#define BH_AMERICA_GATE_HALF_Z          0x016C
#define BH_AMERICA_HITBOX_KIND_SOLID    1U

/* Sound, camera-shake, and F3DEX display list constants for America_Task_073. */
#define BH_AMERICA_GATE_SFX_STOP        0x00E9
#define BH_AMERICA_GATE_SFX_MOVE        0x0138
#define BH_AMERICA_GATE_SFX_KEY         0x0064U
#define BH_AMERICA_GATE_SFX_PITCH       0.333f
#define BH_AMERICA_GATE_SHAKE_OPEN      1.0f
#define BH_AMERICA_GATE_SHAKE_CLOSE     3.0f
#define BH_AMERICA_GFX_MTX_MODEL_LOAD   0x01020040U
#define BH_AMERICA_GFX_DL_PUSH          0x06000000U
#define BH_AMERICA_PHYS_ADDR_MASK       0x1FFFFFFFU
#define BH_AMERICA_MTX_SIZE_BYTES       0x40U

/* Gate state machine values stored in gAmericaData_0031. */
enum BhAmericaGateState {
    BH_AMERICA_GATE_STATE_OPEN       = 0,
    BH_AMERICA_GATE_STATE_RETRACTING = 1,
    BH_AMERICA_GATE_STATE_CLOSED     = 2,
    BH_AMERICA_GATE_STATE_CLOSING    = 3
};

/* Union for converting 32-bit guest addresses to/from host pointers without plain casts. */
typedef union BhAmericaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhAmericaAddrConv;

/* Real 13-argument signature for hitbox/collider registration (WeaponsAnd_084). */
typedef s32 (*BhAmericaRegisterHitboxFn)(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_y,
    s16 half_z,
    void (*on_hit)(s16, s16),
    void (*on_tick)(s32, s16)
);

/* Leading world position of the active player/vehicle record at gBhState_0019. */
typedef struct BhAmericaPlayerPosView {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
} BhAmericaPlayerPosView;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraAmericaHandlersBhAmericaActorSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x14];
    u8 type_id;
    u8 data_1b;
    s16 health;
    u16 data_1e;
    u32 flags;
    u8 data_24[0x08];
    s16 state_timer;
    u8 data_2e[0x22];
} EraAmericaHandlersBhAmericaActorSlot;

/* 0x68-byte actor archetype descriptor in gArenaWork_0011. */
typedef struct BhAmericaActorTypeInfo {
    s16 radius;
    u8 data_02[0x66];
} BhAmericaActorTypeInfo;

/* 3-axis 16-bit Euler rotation vector used by Render_Routine_003. */
typedef struct BhAmericaRot3u16 {
    u16 x;
    u16 y;
    u16 z;
} BhAmericaRot3u16;

/* 8-byte F3DEX display list command pair. */
typedef struct BhAmericaGfxCmd {
    u32 w0;
    u32 w1;
} BhAmericaGfxCmd;

#endif /* ERAS_ERA_AMERICA_HANDLERS_H */
