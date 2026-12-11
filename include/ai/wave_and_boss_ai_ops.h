#ifndef AI_WAVE_AND_BOSS_AI_OPS_H
#define AI_WAVE_AND_BOSS_AI_OPS_H

#include "common.h"

/* Fixed-point angle, trigonometry, and math constants for camera control. */
#define BH_WAVE_TRIG_SCALE              32768.0
#define BH_WAVE_ANGLE_QUARTER_TURN      0x4000
#define BH_WAVE_ANGLE_WRAP_POS_THRESH   0x8001
#define BH_WAVE_ANGLE_WRAP_NEG_THRESH   (-0x8000)
#define BH_WAVE_ANGLE_FULL_RANGE        0x10000
#define BH_WAVE_ANGLE_FULL_MASK         0xFFFFU
#define BH_WAVE_DEGREES_FULL_CIRCLE     360

/* Camera follow, orbit, pitch-avoidance, and easing constants. */
#define BH_WAVE_CAM_BLEND_STEP_DEFAULT  0.1f
#define BH_WAVE_CAM_RECENTER_FLAG       4U
#define BH_WAVE_CAM_Z_TARGET_FLAG       0x2000U
#define BH_WAVE_CAM_AIM_LOCK_BLOCKED    4
#define BH_WAVE_CAM_FOLLOW_SNAP_MIN     0x3E9
#define BH_WAVE_CAM_FOLLOW_SNAP_DONE    0xC8
#define BH_WAVE_CAM_FOLLOW_DIVISOR      8
#define BH_WAVE_CAM_ORBIT_STEP          0x16C
#define BH_WAVE_CAM_FOLLOW_DIST_DEFAULT 0xB9
#define BH_WAVE_CAM_FOLLOW_RADIUS       30.0
#define BH_WAVE_CAM_FOLLOW_HEIGHT       0x4B
#define BH_WAVE_CAM_EYE_DIST            100.0
#define BH_WAVE_CAM_YAW_LIMIT           0xE38
#define BH_WAVE_CAM_YAW_CLAMP_POS       0xE39
#define BH_WAVE_CAM_YAW_CLAMP_NEG       (-0xE38)
#define BH_WAVE_CAM_VEHICLE_PITCH_LO    0x71C
#define BH_WAVE_CAM_VEHICLE_PITCH_HI    0x1555
#define BH_WAVE_CAM_VEHICLE_DIST_SHIFT  4
#define BH_WAVE_CAM_RIDER_DIST_DEFAULT  0x73
#define BH_WAVE_CAM_RIDER_HEIGHT_PAD    0x32
#define BH_WAVE_CAM_MIN_WATER_HEIGHT    0x24
#define BH_WAVE_CAM_Z_SNAP_THRESH       0xB7
#define BH_WAVE_CAM_Z_TURN_SPEED_CUR    0x320
#define BH_WAVE_CAM_Z_TURN_ACCEL        0x1F4
#define BH_WAVE_CAM_Z_TURN_SPEED_MAX    0xBB8
#define BH_WAVE_CAM_TURN_SPEED_INIT     0x64
#define BH_WAVE_CAM_TURN_SPEED_MIN      0xB6
#define BH_WAVE_CAM_TURN_SPEED_SCALE    1024.0f
#define BH_WAVE_CAM_FOLLOW_BLEND_FRAC   0.25
#define BH_WAVE_CAM_PITCH_STEP          0x71C
#define BH_WAVE_CAM_MAX_PITCH           0x3C71
#define BH_WAVE_CAM_COLLIDE_HOLD        5
#define BH_WAVE_CAM_CLEARANCE_MIN       50.0f
#define BH_WAVE_CAM_PITCH_SNAP_THRESH   91.02222222222223
#define BH_WAVE_CAM_PITCH_SMOOTH_DIV    12.0
#define BH_WAVE_CAM_COLLIDE_PROBE_MASK  6
#define BH_WAVE_CAM_ZOOM_MODE_0         0U
#define BH_WAVE_CAM_ZOOM_MODE_1         1U

/* World grid and viewport bounds updated by camera tracking. */
#define BH_WAVE_VIEW_TILE_OFFSET        256.0
#define BH_WAVE_VIEW_COORD_MAX          30719.0f
#define BH_WAVE_VIEW_COORD_MIN          (-30208.0f)
#define BH_WAVE_VIEW_TILE_HALF_SPAN     0x780
#define BH_WAVE_VIEW_TILE_COUNT         0x10
#define BH_WAVE_VIEW_TILE_SHIFT         8

/* Easing curve constants for camera pitch and distance transitions. */
#define BH_WAVE_EASE_DECEL_START        0.7
#define BH_WAVE_EASE_DECEL_SCALE        0.25
#define BH_WAVE_EASE_MIN_STEP           0.02

/* Union for converting between 32-bit guest virtual addresses and pointers without casts. */
typedef union BhWaveOpsPtrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
} BhWaveOpsPtrConv;

/* 3-axis floating-point vector (0x0C bytes). */
typedef struct BhWaveVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhWaveVec3f;

/* 3-axis signed 16-bit vector (0x06 bytes). */
typedef struct BhWaveVec3s {
    s16 x;
    s16 y;
    s16 z;
} BhWaveVec3s;

/* Controller input block anchored at gBhState_0025 (0x04 bytes). */
typedef struct BhWaveContPad {
    u16 button;          /* 0x00 */
    s8 stick_x;          /* 0x02 */
    s8 stick_y;          /* 0x03 */
} BhWaveContPad;

/* Player actor state referenced by gBhState_0019 (0x1C bytes prefix). */
typedef struct BhWavePlayerActor {
    s16 pos_x;           /* 0x00 */
    s16 pos_y;           /* 0x02 */
    s16 pos_z;           /* 0x04 */
    s16 prev_yaw;        /* 0x06 */
    u8 data_08[0x06];    /* 0x08 */
    s16 yaw;             /* 0x0E */
    u8 data_10[0x0A];    /* 0x10 */
    u8 type_id;          /* 0x1A */
    u8 data_1B;          /* 0x1B */
} BhWavePlayerActor;

/* Mounted vehicle/rider state referenced by gBhState_0214 (0x38 bytes prefix). */
typedef struct BhWaveRiderState {
    u8 data_00[0x36];    /* 0x00 */
    s16 yaw_offset;      /* 0x36 */
} BhWaveRiderState;

/* Vehicle/entity camera parameter entry anchored at gArenaWork_0018 (0x70 bytes). */
typedef struct BhWaveVehicleStats {
    s16 follow_dist_half; /* 0x00 (gArenaWork_0018) */
    u8 data_02[0x2A];     /* 0x02 */
    s16 height_offset;    /* 0x2C (gArenaWork_0832) */
    u8 data_2E[0x22];     /* 0x2E */
    u8 pitch_primary;     /* 0x50 (gArenaWork_0837) */
    u8 pitch_alt;         /* 0x51 (gArenaWork_0838) */
    u8 data_52[0x1E];     /* 0x52 */
} BhWaveVehicleStats;

/* Primary camera rig structure passed to WaveAnd_025..036 (0x70 bytes). */
typedef struct BhWaveCameraRig {
    BhWaveVec3f eye_pos;   /* 0x00 */
    BhWaveVec3f look_at;   /* 0x0C */
    BhWaveVec3f offset_18; /* 0x18 */
    BhWaveVec3f goal_eye;  /* 0x24 */
    BhWaveVec3f goal_look; /* 0x30 */
    BhWaveVec3f vel;       /* 0x3C */
    s16 cur_yaw;           /* 0x48 */
    s16 cur_pitch;         /* 0x4A */
    s16 cur_roll;          /* 0x4C */
    s16 cur_dist;          /* 0x4E */
    s16 target_yaw;        /* 0x50 */
    s16 target_pitch;      /* 0x52 */
    s16 target_roll;       /* 0x54 */
    s16 target_dist;       /* 0x56 */
    s16 orbit_yaw;         /* 0x58 */
    s16 aim_yaw;           /* 0x5A */
    s16 aim_pitch;         /* 0x5C */
    s16 follow_yaw;        /* 0x5E */
    s16 slot_60;           /* 0x60 */
    s16 turn_speed_max;    /* 0x62 */
    s16 turn_speed_cur;    /* 0x64 */
    s16 turn_accel;        /* 0x66 */
    s32 turn_active;       /* 0x68 */
    u8 zoom_mode;          /* 0x6C */
    u8 data_6D[0x03];      /* 0x6D */
} BhWaveCameraRig;

/* Camera snapshot and world-tile streaming state structure (0x40 bytes). */
typedef struct BhWaveCameraView {
    BhWaveVec3f eye_pos; /* 0x00 */
    BhWaveVec3f look_at; /* 0x0C */
    s16 look_x_int;      /* 0x18 */
    s16 look_z_int;      /* 0x1A */
    s16 cur_dist;        /* 0x1C */
    s16 cur_pitch;       /* 0x1E */
    s16 fov_scale;       /* 0x20 */
    u8 data_22[0x1A];    /* 0x22 */
    s16 grid_x;          /* 0x3C */
    s16 grid_z;          /* 0x3E */
} BhWaveCameraView;

/* Function-pointer adapter for camera ops whose bh_prototypes.h entry takes (void). */
typedef void (*BhWaveCamOpFn)(f32 *cam_words);

#endif /* AI_WAVE_AND_BOSS_AI_OPS_H */
