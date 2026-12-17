#ifndef PLAYER_PLAYER_CONTROL_AND_COMBAT_STATE_H
#define PLAYER_PLAYER_CONTROL_AND_COMBAT_STATE_H

#include "common.h"

/* Era and portal table dimensions (5 eras, 8 portals per era, 6 sectors per era). */
#define BH_PORTAL_ERA_COUNT            5
#define BH_PORTAL_PER_ERA_COUNT        8
#define BH_PORTAL_SECTOR_COUNT         6
#define BH_PORTAL_GATE_BIT_COUNT       16
#define BH_PORTAL_ERA_COMET            5

/* Portal animation, direction/kind, and spatial trigger thresholds. */
#define BH_PORTAL_ANIM_OPEN            0x50
#define BH_PORTAL_ANIM_STEP            4
#define BH_PORTAL_KIND_NS              1
#define BH_PORTAL_KIND_END             2
#define BH_PORTAL_TILE_TO_WORLD_SHIFT  8U
#define BH_PORTAL_TILE_WORLD_SCALE     256
#define BH_PORTAL_TRIGGER_DIST         0xFA
#define BH_PORTAL_TRANSITION_COOLDOWN  0x1E
#define BH_PORTAL_CLEAR_MIN_DIST       0xFAU
#define BH_PORTAL_CLEAR_MAX_DIST       0x1F4U
#define BH_PORTAL_CLEAR_MIN_Y_MARGIN   0xC8

/* Portal culling and render parameters (PlayerControl_038). */
#define BH_PORTAL_CULL_X_MIN_OFF       0x800
#define BH_PORTAL_CULL_Z_MIN_OFF       0x900
#define BH_PORTAL_CULL_XZ_MAX_OFF      0x700
#define BH_PORTAL_VIS_RADIUS           0xA0U
#define BH_PORTAL_CAM_YAW_BASE         0x4000
#define BH_PORTAL_RENDER_YAW_SHIFT     14
#define BH_PORTAL_RENDER_YAW_BIAS      0x4000

/* Portal opening explosion and flash particle parameters (PlayerControl_041). */
#define BH_PORTAL_FX_ARG_100           0x64
#define BH_PORTAL_FX_ARG_50            0x32
#define BH_PORTAL_FX_KIND_3            3
#define BH_PORTAL_HUD_PARAM_500        0x1F4
#define BH_PORTAL_HUD_COLOR_R          0xC8U
#define BH_PORTAL_HUD_COLOR_G          0xC8U
#define BH_PORTAL_HUD_COLOR_B          0xFAU

/* F3DEX / RDP display list commands emitted around portal rendering. */
#define BH_PORTAL_GFX_SETOTHERMODE_L_0 0xB900031DU
#define BH_PORTAL_GFX_SETOTHERMODE_L_1 0x0C1849F0U
#define BH_PORTAL_GFX_CLEARGEOM_0      0xB6000000U
#define BH_PORTAL_GFX_SETGEOM_0        0xB7000000U
#define BH_PORTAL_GFX_GEOM_MODE_BITS   0x00030000U
#define BH_PORTAL_GFX_SETCOMBINE_0     0xFCFFFFFFU
#define BH_PORTAL_GFX_SETCOMBINE_1     0xFFFE7838U
#define BH_PORTAL_GFX_PIPESYNC_0       0xE7000000U

/* Comet / apocalypse progression timers, thresholds, and FX constants (PlayerControl_043..048). */
#define BH_COMET_BITMASK_TRIGGER       0x33U
#define BH_COMET_TIMER_WARNING         0x40
#define BH_COMET_TIMER_IMPACT          0x96
#define BH_COMET_COMMS_MSG_TICK        0x28
#define BH_COMET_COMMS_MSG_ID          0xE5U
#define BH_COMET_ACTIVE_SLOT_MAX       0xFE
#define BH_COMET_RENDER_FLASH_PARAM    0x64
#define BH_COMET_BLAST_RADIUS          0xFA
#define BH_COMET_BLAST_KIND            6U
#define BH_COMET_JITTER_COORD_OFFSET   0x404
#define BH_COMET_JITTER_DIV            32
#define BH_COMET_COLOR_DIV             512
#define BH_COMET_COLOR_BIAS            0x7F
#define BH_COMET_RING_SIZE_A           0x1E
#define BH_COMET_RING_SIZE_B           0x1F4
#define BH_COMET_RING_STATE            0xFFU
#define BH_COMET_RING_EXP_A            0x50
#define BH_COMET_RING_EXP_B            0x0A
#define BH_COMET_BEAM_HEIGHT_OFF       0xBB8
#define BH_COMET_BEAM_KIND             0x0D
#define BH_COMET_FADE_STAGE2_DURATION  0x40
#define BH_COMET_FADE_STAGE3_DURATION  0x96
#define BH_COMET_PALETTE_ENTRY_COUNT   0x100
#define BH_COMET_ALERT_TIMER_VALUE     0x4B

/* Apocalypse / comet sequence stages stored in gArenaWork_0331. */
typedef enum BhCometStage {
    BH_COMET_STAGE_IDLE      = 0,
    BH_COMET_STAGE_TREMORS   = 1,
    BH_COMET_STAGE_SKY_SHIFT = 2,
    BH_COMET_STAGE_IMPACT    = 3,
    BH_COMET_STAGE_AFTERMATH = 4
} BhCometStage;

/* Union for converting between 32-bit guest virtual addresses and pointers without casts. */
typedef union BhPlayerStateAddrConv {
    uintptr_t addr;
    void *ptr;
} BhPlayerStateAddrConv;

/* Typed function-pointer bridge for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef s32 (*BhPlayerStateBitmaskTestFn)(s32 high_word, u32 bit_index);

typedef union BhPlayerStateFnBridge {
    void (*void_fn)(void);
    BhPlayerStateBitmaskTestFn bitmask_test_fn;
} BhPlayerStateFnBridge;

/* 64-bit RSP/RDP display list command entry. */
typedef struct BhPlayerStateGfxCmd {
    u32 word0;          /* 0x00: High command word */
    u32 word1;          /* 0x04: Low command word */
} BhPlayerStateGfxCmd;

/* 0x0A-byte portal/gate record stored in the per-era table at gBhConst_0002. */
typedef struct BhPortalEntry {
    s16 tile_x;         /* 0x00: Portal map tile X coordinate */
    s16 pos_y;          /* 0x02: Portal world Y coordinate */
    s16 tile_z;         /* 0x04: Portal map tile Z coordinate */
    s8 anim_state;      /* 0x06: Opening/closing animation counter (0x50 = open) */
    u8 sector_neg;      /* 0x07: Destination sector index on negative side of gate */
    u8 sector_pos;      /* 0x08: Destination sector index on positive side of gate */
    u8 kind_or_dir;     /* 0x09: Gate orientation (1 = N/S, 2 = end-of-list sentinel) */
} BhPortalEntry;

/* 0x50-byte per-era list of 8 portal entries. */
typedef struct BhEraPortalList {
    BhPortalEntry entries[BH_PORTAL_PER_ERA_COUNT];
} BhEraPortalList;

/* 0x0C-byte per-era bitmask table of sector-to-gate open flags at gGameData_0371. */
typedef struct BhEraSectorGateMasks {
    u16 masks[BH_PORTAL_SECTOR_COUNT];
} BhEraSectorGateMasks;

/* Leading world position fields of the active player/vehicle record at gBhState_0019. */
typedef struct BhPlayerStateEntityPos {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
} BhPlayerStateEntityPos;

/* Leading floating-point position fields of the camera/player anchor at gBhState_0214. */
typedef struct BhPlayerStateCamAnchor {
    f32 pos_x;          /* 0x00: Anchor world X coordinate */
    f32 pos_y;          /* 0x04: Anchor world Y coordinate */
    f32 pos_z;          /* 0x08: Anchor world Z coordinate */
} BhPlayerStateCamAnchor;

/* 0x18-byte dynamic entity state record anchored at gBhState_0065. */
typedef struct BhPlayerStateResetSlot {
    u8 active_00;       /* 0x00: Active flag cleared during comet impact reset */
    u8 data_01[0x17];   /* 0x01..0x17: Trailing entity slot fields */
} BhPlayerStateResetSlot;

#endif /* PLAYER_PLAYER_CONTROL_AND_COMBAT_STATE_H */
