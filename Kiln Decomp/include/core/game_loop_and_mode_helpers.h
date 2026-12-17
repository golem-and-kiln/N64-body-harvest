#ifndef CORE_GAME_LOOP_AND_MODE_HELPERS_H
#define CORE_GAME_LOOP_AND_MODE_HELPERS_H

#include "common.h"

/* N64 KSEG0 physical address mask and frame-arena layout offsets. */
#define BH_LOOP_K0_PHYS_MASK          0x1FFFFFFFU
#define BH_LOOP_MTX_PERSP_OFFSET      0x180U
#define BH_LOOP_MTX_LOOKAT_OFFSET     0x200U
#define BH_LOOP_GFX_LIST_OFFSET       0x280U
#define BH_LOOP_LINE_LIST_OFFSET      0xE380U
#define BH_LOOP_VTX_LIST_OFFSET       0xF500U
#define BH_LOOP_MTX_LIST_OFFSET       0x1E280U

/* Frame-arena pool capacities and warning thresholds. */
#define BH_LOOP_GFX_CMD_WARN          0x1AB9
#define BH_LOOP_GFX_CMD_CAP           0x1C20
#define BH_LOOP_LINE_CMD_CAP          0x230
#define BH_LOOP_VTX_WARN              0xE1B
#define BH_LOOP_VTX_CAP               0xED8
#define BH_LOOP_MTX_WARN              0x115
#define BH_LOOP_MTX_CAP               0x122
#define BH_LOOP_GFX_STATUS_OK         0U
#define BH_LOOP_GFX_STATUS_WARN       1U
#define BH_LOOP_GFX_STATUS_OVERFLOW   2U

/* F3DEX / RDP display list command words emitted in the main frame loop. */
#define BH_LOOP_GFX_SP_DL             0x06000000U
#define BH_LOOP_GFX_SP_DL_PUSH_MODEL  0x06010000U
#define BH_LOOP_GFX_SP_MTX_MV_LOAD    0x01010040U
#define BH_LOOP_GFX_SP_MTX_MV_MUL     0x01020040U
#define BH_LOOP_GFX_SP_MTX_PROJ_LOAD  0x01030040U
#define BH_LOOP_GFX_SP_LOAD_UCODE     0xAF0007FFU
#define BH_LOOP_GFX_DP_RDPHALF_1      0xB4000000U
#define BH_LOOP_GFX_SP_CLEAR_GEOM     0xB6000000U
#define BH_LOOP_GFX_SP_SET_GEOM       0xB7000000U
#define BH_LOOP_GFX_SP_GEOM_MODE_VAL  0x00000204U
#define BH_LOOP_GFX_DP_ENDDL          0xB8000000U
#define BH_LOOP_GFX_DP_RENDERMODE_HI  0xB900031DU
#define BH_LOOP_GFX_DP_RENDERMODE_LO  0xC8107858U
#define BH_LOOP_GFX_SP_PERSP_NORM     0xBC00000EU
#define BH_LOOP_GFX_DP_PIPESYNC       0xE7000000U
#define BH_LOOP_GFX_DP_FULLSYNC       0xE9000000U
#define BH_LOOP_GFX_DP_SETSCISSOR     0xED000000U
#define BH_LOOP_GFX_DP_SETCOMBINE_HI  0xFCFFFFFFU
#define BH_LOOP_GFX_DP_SETCOMBINE_LO  0xFFFE7838U
#define BH_LOOP_GFX_DP_SETCIMG_RGBA16 0xFF10013FU

/* Perspective, trig, controller, and gameplay timing constants. */
#define BH_LOOP_PERSP_ASPECT          (4.0f / 3.0f)
#define BH_LOOP_TRIG_SCALE            32768.0
#define BH_LOOP_QUARTER_TURN          0x4000
#define BH_LOOP_WORLD_BOUND_LIMIT     0x6C00
#define BH_LOOP_TARGET_STEP_SCALE     4
#define BH_LOOP_SPAWN_ALT_OFFSET      0xC8
#define BH_LOOP_POS_SCALE             0.25
#define BH_LOOP_EXIT_TIMER_INIT       0x3C
#define BH_LOOP_EXIT_SFX_TICK         0x1E
#define BH_LOOP_EXIT_FADE_START       0x14
#define BH_LOOP_EXIT_FADE_STEP        13
#define BH_LOOP_EXIT_FADE_BASE        0x104
#define BH_LOOP_EXIT_FADE_MAX         0xFF
#define BH_LOOP_PROFILE_FRAMES_INIT   0x64
#define BH_LOOP_PROFILE_COOLDOWN      0x12C
#define BH_LOOP_FALL_TIMER_CAP        0x12C
#define BH_LOOP_ACTOR_SCAN_COUNT      0xFE
#define BH_LOOP_RADAR_RANGE           0xA00
#define BH_LOOP_DEBUG_RNG_SEED        0xFACADEU

/* Controller buttons, vehicle flags, and arena bitmasks. */
#define BH_LOOP_BTN_DEBUG_POS         0x0200U
#define BH_LOOP_BTN_Z_TRIG            0x2000U
#define BH_LOOP_CONT_MASK_ALL         0xDF3F
#define BH_LOOP_CONT_MASK_ALT         0xDF03
#define BH_LOOP_CONT_MASK_CLEAR       0x1000
#define BH_LOOP_CONT_PAD_1            1
#define BH_LOOP_CONT_FLAG_Z           0x10
#define BH_LOOP_ACTOR_FLAG_HIDDEN     0x100000U
#define BH_LOOP_VEH_FLAG_MOUNTED      0x0001U
#define BH_LOOP_VEH_FLAG_ON_GROUND    0x0002U
#define BH_LOOP_ARENA_FLAG_WATER      0x0004
#define BH_LOOP_ARENA_FLAG_TARGET_CAM 0x00040000
#define BH_LOOP_ARENA_FLAG_UNLUCKY    0x08000000
#define BH_LOOP_PROF_ENABLE_MASK      0x2000U
#define BH_LOOP_MESG_BLOCK            1

/* Game loop mode values dispatched via gBhState_0068. */
typedef enum BhGameLoopMode {
    BH_LOOP_MODE_MENU      = 0,
    BH_LOOP_MODE_PLAY      = 1,
    BH_LOOP_MODE_PAUSE     = 2,
    BH_LOOP_MODE_INTERIOR  = 3,
    BH_LOOP_MODE_TRANSIT   = 6,
    BH_LOOP_MODE_CUTSCENE  = 9,
    BH_LOOP_MODE_BANNER    = 10,
    BH_LOOP_MODE_PLAY_ALT  = 11,
    BH_LOOP_MODE_EXITING   = 12,
    BH_LOOP_MODE_ENDED     = 15,
    BH_LOOP_MODE_SUBSCREEN = 16
} BhGameLoopMode;

/* Era identifiers read from gBhState_0004. */
typedef enum BhLoopEraId {
    BH_LOOP_ERA_GREECE  = 1,
    BH_LOOP_ERA_JAVA    = 2,
    BH_LOOP_ERA_AMERICA = 3,
    BH_LOOP_ERA_SIBERIA = 4,
    BH_LOOP_ERA_COMET   = 5
} BhLoopEraId;

/* Stage exit outcome codes stored in gBhState_0208. */
typedef enum BhLoopExitOutcome {
    BH_LOOP_EXIT_NONE  = -1,
    BH_LOOP_EXIT_CLEAR = 2
} BhLoopExitOutcome;

/* Overlay/engine state values in gBhState_0039. */
typedef enum BhLoopEngineState {
    BH_LOOP_STATE_ACTIVE_2 = 2,
    BH_LOOP_STATE_EXIT_3   = 3
} BhLoopEngineState;

/* Union for converting between 32-bit guest addresses and host pointers without plain casts. */
typedef union BhLoopAddrConv {
    uintptr_t addr;
    void *ptr;
    s16 *s16_ptr;
    u32 *u32_ptr;
    s32 *s32_ptr;
    const void *const_ptr;
} BhLoopAddrConv;

/* Function-pointer bridge for binary callees whose declared prototypes differ from call sites. */
typedef union BhLoopFnBridge {
    void (*void_fn)(void);
    void (*s16_fn)(s16 arg);
    void (*s32_fn)(s32 arg);
    void (*veh_phys_update_fn)(void *player_state, void *pad);
    void (*render_text_proto_fn)(u8 *p0, void *p1, s32 p2, void *p3);
    void (*format_text_fn)(const char *fmt, ...);
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*debug_cb_reg_fn)(void (*cb)(void));
} BhLoopFnBridge;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhLoopGfxCmd {
    u32 word0;
    u32 word1;
} BhLoopGfxCmd;

/* Double-buffered frame buffer address pair anchored at gBhState_0269. */
typedef struct BhLoopFrameBufferPair {
    u32 addrs[2];
} BhLoopFrameBufferPair;

/* N64 controller input snapshot at gBhState_0025 (4 bytes). */
typedef struct BhLoopContPad {
    u16 button;
    s8 stick_x;
    s8 stick_y;
} BhLoopContPad;

/* Player control / camera state record pointed to by gBhState_0214 (0x40 bytes). */
typedef struct BhLoopPlayerState {
    f32 pos_x;          /* 0x00: Smoothed player/camera X position */
    f32 pos_y;          /* 0x04: Smoothed player/camera Y position */
    f32 pos_z;          /* 0x08: Smoothed player/camera Z position */
    f32 prev_x;         /* 0x0C: Previous frame X position */
    f32 prev_y;         /* 0x10: Previous frame Y position */
    f32 prev_z;         /* 0x14: Previous frame Z position */
    u8 data_18[0x1C];   /* 0x18..0x33: Intermediate player state fields */
    s16 vehicle_idx;    /* 0x34: Mounted vehicle slot index */
    s16 mount_state_36; /* 0x36: Mount state flag */
    u32 vehicle_ptr;    /* 0x38: 32-bit guest address of active vehicle slot */
    s16 slot_3C;        /* 0x3C: Saved viewport/horizon parameter A */
    s16 slot_3E;        /* 0x3E: Saved viewport/horizon parameter B */
} BhLoopPlayerState;

/* Active player/vehicle entity slot pointed to by gBhState_0019 (0x40 bytes). */
typedef struct BhLoopVehicleSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw;            /* 0x06: Current heading yaw */
    u8 data_08[0x06];   /* 0x08..0x0D: Intermediate slot bytes */
    s16 target_yaw;     /* 0x0E: Target heading yaw */
    u8 data_10[0x0A];   /* 0x10..0x19: Intermediate slot bytes */
    u8 type_id;         /* 0x1A: Vehicle archetype index in gArenaWork_0017 */
    u8 slot_1B;         /* 0x1B: Reserved slot byte */
    u16 health;         /* 0x1C: Current hull/health points */
    u8 data_1E[0x02];   /* 0x1E..0x1F: Intermediate slot bytes */
    u16 flags_20;       /* 0x20: Active, grounded, and mounted status flags */
    s16 slot_22;        /* 0x22: Motion/airborne counter */
    u8 data_24[0x0C];   /* 0x24..0x2F: Intermediate slot bytes */
    f32 vel_x;          /* 0x30: Linear X velocity */
    f32 vel_y;          /* 0x34: Linear Y velocity */
    f32 vel_z;          /* 0x38: Linear Z velocity */
    s16 fuel_3C;        /* 0x3C: Remaining fuel or lifetime timer */
    u8 data_3E[0x02];   /* 0x3E..0x3F: Trailing slot bytes */
} BhLoopVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhLoopVehicleType {
    u8 data_00[0x3A];   /* 0x00..0x39: Leading archetype fields */
    u16 health_3A;      /* 0x3A: Default starting hull/health */
    u8 data_3C[0x25];   /* 0x3C..0x60: Intermediate archetype fields */
    u8 fuel_init_61;    /* 0x61: Base fuel scale byte (shifted left 8) */
    u8 data_62[0x0E];   /* 0x62..0x6F: Trailing archetype bytes */
} BhLoopVehicleType;

/* 0x50-byte actor slot entry scanned backward from gBhState_0443. */
typedef struct BhLoopActorSlot {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 data_06[0x14];   /* 0x06..0x19: Intermediate actor fields */
    u8 type_id;         /* 0x1A: Actor kind / archetype ID */
    u8 data_1B[0x05];   /* 0x1B..0x1F: Intermediate actor fields */
    u32 flags_20;       /* 0x20: Status bitmask (bit 0x100000 hides from radar) */
    u8 state_24;        /* 0x24: Substate byte */
    u8 data_25[0x2B];   /* 0x25..0x4F: Trailing actor fields */
} BhLoopActorSlot;

/* Target/muzzle 3D integer position record pointed to by gArenaWork_0550. */
typedef struct BhLoopTargetPos {
    s16 pos_x;          /* 0x00: Target world X */
    s16 pos_y;          /* 0x02: Target world Y */
    s16 pos_z;          /* 0x04: Target world Z */
} BhLoopTargetPos;

#endif /* CORE_GAME_LOOP_AND_MODE_HELPERS_H */
