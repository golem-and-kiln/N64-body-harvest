#ifndef AI_WAVE_AND_BOSS_AI_STATE_H
#define AI_WAVE_AND_BOSS_AI_STATE_H

#include "common.h"
#include "types/bh_structs.h"

/* N64 controller button bitmasks and stick threshold used by camera controls. */
#define BH_WAVE_BTN_C_RIGHT             0x0001U
#define BH_WAVE_BTN_C_LEFT              0x0002U
#define BH_WAVE_BTN_C_DOWN              0x0004U
#define BH_WAVE_BTN_C_UP                0x0008U
#define BH_WAVE_BTN_R_TRIG              0x0010U
#define BH_WAVE_BTN_Z_TRIG              0x2000U
#define BH_WAVE_STICK_DEADZONE          11
#define BH_WAVE_LOCK_BLOCKED_FLAG       4
#define BH_WAVE_CTRL_MASK_RECENTER      8
#define BH_WAVE_CTRL_GROUP_CAM          3

/* On-foot and vehicle camera yaw stepping, damping, and angle constants. */
#define BH_WAVE_CAM_YAW_DEADZONE        2
#define BH_WAVE_CAM_YAW_MIN_STEP        0x100
#define BH_WAVE_CAM_YAW_MAX_OFFSET      0x400
#define BH_WAVE_CAM_YAW_ACCEL_STEP      0x40
#define BH_WAVE_CAM_OCTANT_COUNT        8
#define BH_WAVE_CAM_OCTANT_DEG          45
#define BH_WAVE_CAM_DEG_FULL_CIRCLE     360
#define BH_WAVE_CAM_ANGLE_FULL_RANGE    0x10000
#define BH_WAVE_CAM_QUARTER_TURN        0x4000
#define BH_WAVE_CAM_YAW_SNAP_THRESH     0xB7
#define BH_WAVE_CAM_YAW_BLEND_FRAC      0.25
#define BH_WAVE_CAM_VEL_STOP_THRESH     2.0
#define BH_WAVE_CAM_VEL_DAMP_DIV        12.0
#define BH_WAVE_CAM_TRIG_SCALE          32768.0
#define BH_WAVE_CAM_BLEND_STEP_DEFAULT  0.1f

/* Camera zoom presets, pitch angles, follow distances, and audio/terrain cues. */
typedef enum BhWaveStateCamZoom {
    BH_WAVE_STATE_ZOOM_CLOSE  = 0,
    BH_WAVE_STATE_ZOOM_NORMAL = 1,
    BH_WAVE_STATE_ZOOM_FAR    = 2
} BhWaveStateCamZoom;

#define BH_WAVE_CAM_PITCH_DEFAULT       0x71C
#define BH_WAVE_CAM_PITCH_FAR           0x1555
#define BH_WAVE_CAM_PITCH_VEHICLE_HI    0x2260
#define BH_WAVE_CAM_DIST_NORMAL         0x12C
#define BH_WAVE_CAM_DIST_FAR            0x4E2
#define BH_WAVE_CAM_VEHICLE_DIST_SHIFT  4
#define BH_WAVE_CAM_LEAD_DIST_NORMAL    100.0f
#define BH_WAVE_CAM_LEAD_DIST_FAR       400.0f
#define BH_WAVE_ERA_FORCE_CAM_ID        4
#define BH_WAVE_VEHICLE_FORCE_CAM_ID    0x0FU

#define BH_WAVE_TERRAIN_ZOOM_FAR_ARG    0x44U
#define BH_WAVE_TERRAIN_ZOOM_NORMAL_ARG 0x38U
#define BH_WAVE_SFX_ZOOM_WHOOSH         0xC3
#define BH_WAVE_AUDIO_PITCH_RANGE       500.0
#define BH_WAVE_AUDIO_PAN_CENTER        0x40

/* Camera shake and controller rumble pak envelope constants. */
#define BH_WAVE_RUMBLE_DEFAULT_ATTACK   4
#define BH_WAVE_RUMBLE_DEFAULT_DECAY    4
#define BH_WAVE_RUMBLE_DEFAULT_HOLD     0x1E
#define BH_WAVE_RUMBLE_DIST_ATTEN_DIV   50000.0f
#define BH_WAVE_RUMBLE_MIN_ACTIVE       1.0
#define BH_WAVE_RUMBLE_IMPULSE_MIN      0.4
#define BH_WAVE_RUMBLE_IMPULSE_DECAY    0.125
#define BH_WAVE_RUMBLE_APPROACH_DIV     10.0
#define BH_WAVE_RUMBLE_PAK_SCALE        50.0f
#define BH_WAVE_RUMBLE_PAK_HOLD         0x14
#define BH_WAVE_RUMBLE_PAK_DECAY        0x0A
#define BH_WAVE_WORLD_TO_CAM_DIV        4

/* Pointer-to-address conversion union avoiding plain pointer casts. */
typedef union BhWaveStateAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWaveStateAddrConv;

/* Controller input state anchored at gBhState_0025 (0x04 bytes). */
typedef struct BhWaveStateContPad {
    u16 button;                 /* 0x00: Active controller button bitmask */
    s8 stick_x;                 /* 0x02: Analog stick X axis */
    s8 stick_y;                 /* 0x03: Analog stick Y axis */
} BhWaveStateContPad;

/* Active player/vehicle state view referenced by gBhState_0019 (0x1C bytes prefix). */
typedef struct BhWaveStatePlayerView {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 vehicle_yaw;            /* 0x06: Active vehicle heading angle */
    u8 data_08[0x12];           /* 0x08..0x19: Intermediate player/vehicle fields */
    u8 vehicle_id;              /* 0x1A: Active vehicle table index (0 on foot) */
    u8 align_1B;                /* 0x1B: Trailing alignment byte */
} BhWaveStatePlayerView;

/* 0x70-byte vehicle camera specification entry anchored at gArenaWork_0832. */
typedef struct BhWaveStateVehicleSpec {
    s16 cam_height_offset;      /* 0x00: Vertical camera target offset */
    u8 data_02[0x22];           /* 0x02..0x23: Preceding vehicle parameters */
    u8 cam_dist_near;           /* 0x24: Normal zoom distance (in 16-unit steps) */
    u8 cam_dist_far;            /* 0x25: Far zoom distance (in 16-unit steps) */
    u8 data_26[0x4A];           /* 0x26..0x6F: Remaining vehicle parameters */
} BhWaveStateVehicleSpec;

/* Gameplay camera state block anchored at gArenaWork_0756 (0x70 bytes). */
typedef struct BhWaveStateCamera {
    Vec3f eye;                  /* 0x00: Camera eye position */
    Vec3f look_at;              /* 0x0C: Camera look-at position */
    Vec3f up;                   /* 0x18: Camera up vector */
    Vec3f target_pos;           /* 0x24: Follow target world position */
    Vec3f anchor_pos;           /* 0x30: Player/vehicle anchor position */
    Vec3f velocity;             /* 0x3C: Camera target velocity */
    s16 yaw;                    /* 0x48: Current yaw angle */
    s16 pitch;                  /* 0x4A: Current pitch angle */
    s16 roll;                   /* 0x4C: Current roll angle */
    s16 dist;                   /* 0x4E: Current orbit distance */
    s16 target_yaw;             /* 0x50: Desired yaw angle */
    s16 target_pitch;           /* 0x52: Desired pitch angle */
    s16 target_roll;            /* 0x54: Desired roll angle */
    s16 target_dist;            /* 0x56: Desired orbit distance */
    u8 data_58[8];              /* 0x58..0x5F: Intermediate camera state */
    s16 vehicle_yaw;            /* 0x60: Tracked vehicle yaw */
    u8 data_62[0x0A];           /* 0x62..0x6B: Trailing orbit parameters */
    u8 zoom_mode;               /* 0x6C: BhWaveStateCamZoom preset */
    u8 data_6D[3];              /* 0x6D..0x6F: Trailing camera state bytes */
} BhWaveStateCamera;

#endif /* AI_WAVE_AND_BOSS_AI_STATE_H */
