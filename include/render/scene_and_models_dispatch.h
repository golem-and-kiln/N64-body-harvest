#ifndef RENDER_SCENE_AND_MODELS_DISPATCH_H
#define RENDER_SCENE_AND_MODELS_DISPATCH_H

#include "common.h"

/* N64 address masks, fixed-point trig scales, and grid coordinates. */
#define BH_SCENE_DISP_K0_PHYS_MASK       0x1FFFFFFFU
#define BH_SCENE_DISP_BYTE_MASK          0xFFU
#define BH_SCENE_DISP_HALF_MASK          0xFFFFU
#define BH_SCENE_DISP_TRIG_SCALE         32768.0
#define BH_SCENE_DISP_WORLD_SHIFT        8
#define BH_SCENE_DISP_RENDER_SHIFT       2
#define BH_SCENE_DISP_MTX_BYTES          0x40
#define BH_SCENE_DISP_GRID_BOUND_MIN     (-0x6F)
#define BH_SCENE_DISP_GRID_BOUND_MAX     0x6F
#define BH_SCENE_DISP_GRID_CENTER_BIAS   0x77

/* Beacon table dimensions, hitbox encoding, and state machine thresholds. */
#define BH_SCENE_DISP_BEACONS_PER_ERA    6
#define BH_SCENE_DISP_SLOT12_SCAN_COUNT  0x0F
#define BH_SCENE_DISP_SLOT12_FREE        (-1)
#define BH_SCENE_DISP_BEACON_NONE        (-1)
#define BH_SCENE_DISP_HITBOX_BASE_ID     0x1000
#define BH_SCENE_DISP_HITBOX_KIND_MAIN   4U
#define BH_SCENE_DISP_HITBOX_KIND_AUX    5U
#define BH_SCENE_DISP_HITBOX_MAIN_HALF_X 0x19
#define BH_SCENE_DISP_HITBOX_MAIN_HALF_Y 0x19
#define BH_SCENE_DISP_HITBOX_AUX_HALF_X  0x0F
#define BH_SCENE_DISP_HITBOX_AUX_HALF_Y  0x0F
#define BH_SCENE_DISP_HITBOX_HALF_Z      0x50
#define BH_SCENE_DISP_AMERICA_ALT_Y      0x7D0

/* Input masks, world bitmask indices, and audio/comms IDs. */
#define BH_SCENE_DISP_BTN_ACTIVATE       0x8000
#define BH_SCENE_DISP_WORLD_BIT_RECALL   0x27U
#define BH_SCENE_DISP_WORLD_BIT_SIBERIA  0x14U
#define BH_SCENE_DISP_SFX_TELEPORT       0xD7
#define BH_SCENE_DISP_SFX_BEACON_LAND    0x181
#define BH_SCENE_DISP_SFX_BEACON_ARMS    0x17C
#define BH_SCENE_DISP_SFX_BEACON_PULSE   0x17D
#define BH_SCENE_DISP_COMMS_SIBERIA_ALT  0xDEU
#define BH_SCENE_DISP_COMMS_SIBERIA_2    0xDDU
#define BH_SCENE_DISP_COMMS_LAUNCH_DEF   0xD4U
#define BH_SCENE_DISP_COMMS_GREECE_0     0x101U
#define BH_SCENE_DISP_PAUSE_MODE_LAUNCH  0x0A
#define BH_SCENE_DISP_STATE_OVERRIDE_2   2U

/* Teleport helix ring geometry, fade, and line-width constants (SceneAnd_067 - SceneAnd_068). */
#define BH_SCENE_DISP_HELIX_SEGMENTS     16
#define BH_SCENE_DISP_HELIX_ANGLE_RATE   0x640U
#define BH_SCENE_DISP_HELIX_PAIR_STEP    0xFA0U
#define BH_SCENE_DISP_HELIX_RING_STEP    0x1770U
#define BH_SCENE_DISP_HELIX_HALF_TURN    0x8000U
#define BH_SCENE_DISP_HELIX_PHASE_MAX    0x10
#define BH_SCENE_DISP_HELIX_Y_OFFSET     0x96
#define BH_SCENE_DISP_HELIX_R_INNER      0x23U
#define BH_SCENE_DISP_HELIX_G_INNER      0x5AU
#define BH_SCENE_DISP_HELIX_B_INNER      0xA0U
#define BH_SCENE_DISP_HELIX_B_OUTER      0xFFU
#define BH_SCENE_DISP_HELIX_LINE_DEF     6U
#define BH_SCENE_DISP_HELIX_LINE_LIMIT   0x1F
#define BH_SCENE_DISP_HELIX_VTX_STRIDE_A 0x400U
#define BH_SCENE_DISP_HELIX_VTX_STRIDE_B 0x200U
#define BH_SCENE_DISP_TELEPORT_TIMER_MAX 0x40
#define BH_SCENE_DISP_TELEPORT_STEP      4
#define BH_SCENE_DISP_WARP_MID_STEP      0x0AU
#define BH_SCENE_DISP_WARP_END_STEP      0x14
#define BH_SCENE_DISP_SETTLE_END_STEP    0x0AU
#define BH_SCENE_DISP_FLASH_STEP_1       0x50
#define BH_SCENE_DISP_FLASH_STEP_2       0xA0
#define BH_SCENE_DISP_FLASH_MAX          0xFF
#define BH_SCENE_DISP_CAM_EYE_Y_INIT     4000.0f
#define BH_SCENE_DISP_CAM_TGT_Y_INIT     1000.0f
#define BH_SCENE_DISP_CAM_YAW_INIT       0xFA0U
#define BH_SCENE_DISP_WAVE_RAD_LEAVE     2.0f
#define BH_SCENE_DISP_WAVE_RAD_ARRIVE    5.0f

/* Beacon drop, landing, and petal articulation constants (SceneAnd_070 - SceneAnd_072). */
#define BH_SCENE_DISP_BEACON_PETALS      8
#define BH_SCENE_DISP_BEACON_PETAL_SHIFT 0x0D
#define BH_SCENE_DISP_BEACON_PETAL_RAD   0x1B
#define BH_SCENE_DISP_BEACON_PETAL_Y     0xC9
#define BH_SCENE_DISP_BEACON_DROP_SCALE  0x14
#define BH_SCENE_DISP_BEACON_OPEN_SCALE  0x18
#define BH_SCENE_DISP_BEACON_DROP_TICKS  0x5E
#define BH_SCENE_DISP_BEACON_DROP_BASE_Y 0x5A
#define BH_SCENE_DISP_BEACON_OPEN_TICKS  0x32
#define BH_SCENE_DISP_BEACON_PETAL_OPEN  0x4CCC
#define BH_SCENE_DISP_BEACON_PUSH_PAD    0x50
#define BH_SCENE_DISP_BEACON_PUSH_FORCE  6.0f
#define BH_SCENE_DISP_BEACON_FOV_LIMIT   0x4000
#define BH_SCENE_DISP_BEACON_RING_RAD_A  0x1E
#define BH_SCENE_DISP_BEACON_RING_RAD_B  0x1F4
#define BH_SCENE_DISP_BEACON_RING_LIFE   0x50
#define BH_SCENE_DISP_BEACON_RING_STEP   0x0A
#define BH_SCENE_DISP_BEACON_MARKER_Z    0x2710
#define BH_SCENE_DISP_BEACON_MARKER_Y    0x8C
#define BH_SCENE_DISP_BEACON_MARKER_SIZE 0x46U

/* F3DEX / RDP display list command words for teleport helix lines and beacon models. */
#define BH_SCENE_DISP_DL_MTX_MV_NOPUSH   0x01000040U
#define BH_SCENE_DISP_DL_MTX_MV_LOAD     0x01020040U
#define BH_SCENE_DISP_DL_MTX_MV_MUL      0x01040040U
#define BH_SCENE_DISP_DL_VTX_HELIX       0x040081FFU
#define BH_SCENE_DISP_DL_BRANCH_DL       0x06000000U
#define BH_SCENE_DISP_DL_LINE3D          0xB5000000U
#define BH_SCENE_DISP_DL_CLR_GEOM        0xB6000000U
#define BH_SCENE_DISP_DL_SET_GEOM        0xB7000000U
#define BH_SCENE_DISP_DL_SET_OTHER_L     0xB900031DU
#define BH_SCENE_DISP_DL_SET_OTHER_H_Z   0xBA000C02U
#define BH_SCENE_DISP_DL_SET_OTHER_H_FLT 0xBA000E02U
#define BH_SCENE_DISP_DL_SET_OTHER_H_CYC 0xBA001402U
#define BH_SCENE_DISP_DL_POP_MTX         0xBD000000U
#define BH_SCENE_DISP_DL_PIPESYNC        0xE7000000U
#define BH_SCENE_DISP_DL_SETPRIMCOLOR_HI 0xFA00FFFFU
#define BH_SCENE_DISP_DL_COMB_HELIX_HI   0xFCFFFFFFU
#define BH_SCENE_DISP_DL_COMB_HELIX_LO   0xFFFE793CU
#define BH_SCENE_DISP_DL_COMB_BEACON_HI  0xFC323864U
#define BH_SCENE_DISP_DL_COMB_BEACON_LO  0xFF73FFFFU
#define BH_SCENE_DISP_GEOM_HELIX         0x00000205U
#define BH_SCENE_DISP_GEOM_BEACON        0x00032205U
#define BH_SCENE_DISP_OM_L_HELIX         0x00407858U
#define BH_SCENE_DISP_OM_L_BEACON        0xC8112078U
#define BH_SCENE_DISP_OM_H_Z_ON          0x00002000U
#define BH_SCENE_DISP_OM_H_FILTER_BI     0x00008000U

/* Era identifiers stored in gBhState_0004. */
typedef enum BhSceneDispEraId {
    BH_SCENE_DISP_ERA_GREECE  = 1,
    BH_SCENE_DISP_ERA_JAVA    = 2,
    BH_SCENE_DISP_ERA_AMERICA = 3,
    BH_SCENE_DISP_ERA_SIBERIA = 4,
    BH_SCENE_DISP_ERA_COMET   = 5
} BhSceneDispEraId;

/* Player beacon teleport sequence states stored in gGameData_0150. */
typedef enum BhSceneDispTeleportState {
    BH_SCENE_DISP_TELEPORT_IDLE   = 0,
    BH_SCENE_DISP_TELEPORT_START  = 1,
    BH_SCENE_DISP_TELEPORT_ASCEND = 2,
    BH_SCENE_DISP_TELEPORT_WARP   = 3,
    BH_SCENE_DISP_TELEPORT_RISE   = 4,
    BH_SCENE_DISP_TELEPORT_SETTLE = 5,
    BH_SCENE_DISP_TELEPORT_DONE   = 6
} BhSceneDispTeleportState;

/* Per-beacon activation and animation states stored in BhSceneDispBeaconEntry.state. */
typedef enum BhSceneDispBeaconState {
    BH_SCENE_DISP_BEACON_OFF         = 0,
    BH_SCENE_DISP_BEACON_LAUNCH      = 1,
    BH_SCENE_DISP_BEACON_PREP_DROP   = 2,
    BH_SCENE_DISP_BEACON_DESCEND     = 3,
    BH_SCENE_DISP_BEACON_WAIT_RING   = 4,
    BH_SCENE_DISP_BEACON_LAND_FX     = 5,
    BH_SCENE_DISP_BEACON_EXPAND_ARMS = 6,
    BH_SCENE_DISP_BEACON_LOCK_READY  = 7,
    BH_SCENE_DISP_BEACON_IDLE_READY  = 8,
    BH_SCENE_DISP_BEACON_OPEN_PETALS = 9,
    BH_SCENE_DISP_BEACON_HOLD_OPEN   = 10
} BhSceneDispBeaconState;

/* Function-pointer ABI bridges for prototypes declared with empty parameter lists in bh_prototypes.h. */
typedef s32 (*BhSceneDispBitmaskTestFn)(s32 high_word, u32 bit_index);
typedef void (*BhSceneDispStartCutsceneFn)(void *callback, s16 cutscene_id, s32 flag);
typedef s32 (*BhSceneDispRegisterHitboxFn)(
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

/* Union converting between 32-bit guest addresses, host pointers, and function pointers. */
typedef union BhSceneDispAddrConv {
    uintptr_t addr;
    void *ptr;
    s32 *s32_ptr;
    BhSceneDispBitmaskTestFn bitmask_test_fn;
    BhSceneDispStartCutsceneFn start_cutscene_fn;
    BhSceneDispRegisterHitboxFn register_hitbox_fn;
} BhSceneDispAddrConv;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhSceneDispGfxCmd {
    u32 word0; /* 0x00: Upper display list command word */
    u32 word1; /* 0x04: Lower display list command word / address */
} BhSceneDispGfxCmd;

/* 16-byte N64 F3DEX vertex record emitted into gBhState_0040. */
typedef struct BhSceneDispVtx {
    s16 x;    /* 0x00: World X coordinate */
    s16 y;    /* 0x02: World Y coordinate */
    s16 z;    /* 0x04: World Z coordinate */
    u16 flag; /* 0x06: Vertex flag */
    s16 s;    /* 0x08: S texture coordinate */
    s16 t;    /* 0x0A: T texture coordinate */
    u8 r;     /* 0x0C: Red color channel */
    u8 g;     /* 0x0D: Green color channel */
    u8 b;     /* 0x0E: Blue color channel */
    u8 a;     /* 0x0F: Alpha channel */
} BhSceneDispVtx;

/* 6-byte signed 16-bit 3D vector matching gBhState_0020..0022 and gArenaWork_0293. */
typedef struct BhSceneDispVec3s {
    s16 x; /* 0x00: X component */
    s16 y; /* 0x02: Y component */
    s16 z; /* 0x04: Z component */
} BhSceneDispVec3s;

/* 4-byte world XZ tile coordinate pair in gGameData_0152. */
typedef struct BhSceneDispCoordXZ {
    s16 x; /* 0x00: Drop origin world X */
    s16 z; /* 0x02: Drop origin world Z */
} BhSceneDispCoordXZ;

/* 4-byte beacon table entry (6 per era, 0x18 bytes per era; Era 1 starts at gBhConst_0209). */
typedef struct BhSceneDispBeaconEntry {
    s8 tile_x; /* 0x00: World X tile coordinate (shifted left 8) */
    s8 tile_z; /* 0x01: World Z tile coordinate (shifted left 8) */
    u8 state;  /* 0x02: Current beacon state (BhSceneDispBeaconState) */
    u8 timer;  /* 0x03: Phase countdown timer */
} BhSceneDispBeaconEntry;

/* 0x18-byte per-era block of 6 warp beacons. */
typedef struct BhSceneDispEraBeacons {
    BhSceneDispBeaconEntry beacons[BH_SCENE_DISP_BEACONS_PER_ERA];
} BhSceneDispEraBeacons;

/* 8-byte warp destination table entry (6 per era; Era 1 starts at gBhConst_0215). */
typedef struct BhSceneDispWarpPoint {
    s16 tile_x;     /* 0x00: Destination grid tile X */
    s16 tile_z;     /* 0x02: Destination grid tile Z */
    u8 stage_index; /* 0x04: Stage index */
    u8 slot_05;     /* 0x05: Reserved byte */
    s16 yaw;        /* 0x06: Destination player yaw */
} BhSceneDispWarpPoint;

/* 0x30-byte hitbox registration slot anchored at gArenaWork_0739. */
typedef struct BhSceneDispHitboxSlot {
    s16 box_id;       /* 0x00: Encoded beacon hitbox ID */
    u8 data_02[0x2E]; /* 0x02..0x2F: Trailing hitbox slot fields */
} BhSceneDispHitboxSlot;

/* 0x12-byte auxiliary scene slot cleared backwards from gArenaWork_0290. */
typedef struct BhSceneDispSlot12 {
    u8 data_00[0x0C]; /* 0x00..0x0B: Leading slot bytes */
    s16 state_0C;     /* 0x0C: Occupancy flag (-1 when free) */
    u8 data_0E[4];    /* 0x0E..0x11: Trailing slot bytes */
} BhSceneDispSlot12;

/* 0x5C-byte vehicle slot anchored at gBhState_0011 and pointed to by gBhState_0019. */
typedef struct BhSceneDispVehicle {
    s16 pos_x;        /* 0x00: World X coordinate */
    s16 pos_y;        /* 0x02: World Y coordinate */
    s16 pos_z;        /* 0x04: World Z coordinate */
    s16 yaw;          /* 0x06: Heading yaw angle */
    u8 data_08[6];    /* 0x08..0x0D: Intermediate vehicle fields */
    s16 move_yaw;     /* 0x0E: Movement / warp yaw angle */
    u8 data_10[0x0A]; /* 0x10..0x19: Intermediate vehicle fields */
    u8 type_id;       /* 0x1A: Vehicle archetype ID (0 when on foot) */
    u8 data_1B[0x41]; /* 0x1B..0x5B: Trailing vehicle fields */
} BhSceneDispVehicle;

/* 0x70-byte vehicle archetype specification anchored at gArenaWork_0018. */
typedef struct BhSceneDispVehicleSpec {
    s16 radius;       /* 0x00: Vehicle collision/push radius */
    u8 data_02[0x6E]; /* 0x02..0x6F: Remaining archetype fields */
} BhSceneDispVehicleSpec;

/* 0x44-byte active player/camera state anchored at gBhState_0213 and pointed to by gBhState_0214. */
typedef struct BhSceneDispCameraState {
    f32 eye_x;        /* 0x00: Camera eye X */
    f32 eye_y;        /* 0x04: Camera eye Y */
    f32 eye_z;        /* 0x08: Camera eye Z */
    f32 target_x;     /* 0x0C: Camera look-at X */
    f32 target_y;     /* 0x10: Camera look-at Y */
    f32 target_z;     /* 0x14: Camera look-at Z */
    s16 spawn_x;      /* 0x18: Active warp spawn X */
    s16 spawn_z;      /* 0x1A: Active warp spawn Z */
    s16 cam_dist;     /* 0x1C: Orbit camera distance */
    u16 cam_pitch;    /* 0x1E: Orbit camera pitch angle */
    u8 data_20[0x1C]; /* 0x20..0x3B: Intermediate camera/player fields */
    s16 prev_x;       /* 0x3C: Previous world X */
    s16 prev_z;       /* 0x3E: Previous world Z */
    u8 data_40[4];    /* 0x40..0x43: Trailing state bytes */
} BhSceneDispCameraState;

#endif /* RENDER_SCENE_AND_MODELS_DISPATCH_H */
