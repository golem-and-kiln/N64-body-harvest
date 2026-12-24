#ifndef CUTSCENE_CAMERA_PATHS_CORE_H
#define CUTSCENE_CAMERA_PATHS_CORE_H

#include "common.h"

/* Indoor cutscene/room camera mode IDs stored in gCsData_0221. */
typedef enum BhCsCameraMode {
    BH_CS_CAM_MODE_SIDE_CHASE   = 1,
    BH_CS_CAM_MODE_FIXED_ANGLE  = 2,
    BH_CS_CAM_MODE_ROOM_VIEW    = 3,
    BH_CS_CAM_MODE_INDOOR_ORBIT = 4,
    BH_CS_CAM_MODE_SCRIPTED     = 5,
    BH_CS_CAM_MODE_TRANSITION   = 6
} BhCsCameraMode;

/* Fixed-point trig scale, angle constants, and indoor camera tuning parameters. */
#define BH_CS_TRIG_SCALE           32768.0
#define BH_CS_CELL_SIZE            96.0f
#define BH_CS_CELL_SIZE_D          96.0
#define BH_CS_CAM_HEIGHT_OFFSET    40.0f
#define BH_CS_CAM_FIXED_HEIGHT     75.0f
#define BH_CS_CAM_LOOK_HEIGHT      50.0f
#define BH_CS_CAM_SMOOTH_DIV       8.0f
#define BH_CS_CAM_MIN_DIST         96.0f
#define BH_CS_CAM_MAX_DIST         192.0f
#define BH_CS_CAM_INIT_DIST        144.0f
#define BH_CS_CAM_INIT_PITCH       0xB60
#define BH_CS_CAM_CLOSE_DIST       100.0f
#define BH_CS_CAM_MIN_NONZERO_DIST 0.5f
#define BH_CS_CAM_LERP_STEP        0.02f
#define BH_CS_CAM_LERP_DONE        1.0f
#define BH_CS_CAM_SNAP_EPSILON     1.0f
#define BH_CS_CAM_DIST_CHANGE_EPS  0.5
#define BH_CS_CAM_ORBIT_RADIUS     130.0
#define BH_CS_CAM_SIDE_Z_OFFSET    48.0f
#define BH_CS_CAM_RAY_RADIUS       10.0f
#define BH_CS_CAM_LOOK_HEIGHT_BASE 0x32
#define BH_CS_CAM_HEIGHT_MASK      0x7F
#define BH_CS_CAM_ANGLE_45         0x2000
#define BH_CS_CAM_ANGLE_90         0x4000
#define BH_CS_CAM_ANGLE_180        0x8000
#define BH_CS_CAM_ANGLE_270        0xC000
#define BH_CS_CAM_ANGLE_FULL       0x10000
#define BH_CS_TURN_CW              1U
#define BH_CS_TURN_RATE_DIV        24.0
#define BH_CS_HALF_DEGREE_UNITS    91.02222222222223
#define BH_CS_INPUT_UNLOCK_FRAMES  8
#define BH_CS_INPUT_LOCK_BIT       2

/* Cast-free pointer/address conversion helper for 32-bit pointer globals. */
typedef union BhCsPtrConv {
    uintptr_t addr;
    void *ptr;
} BhCsPtrConv;

/* 6-byte controller state entry matching N64 OSContPad memory layout at gBhState_0025. */
typedef struct BhCsControllerState {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 err_no;
    u8 status_byte;
} BhCsControllerState;

/* Indoor player spatial record at gCsData_0193 ("PlayerInside"). */
typedef struct BhCsPlayerInside {
    u8 data_00[0x0E]; /* Unreferenced header fields preceding yaw */
    s16 yaw;          /* Player yaw angle at offset 0x0E */
    u8 data_10[0x3C]; /* Unreferenced intermediate state fields */
    f32 real_x;       /* World X coordinate ("PlayerInside.RealXpos") at offset 0x4C */
    f32 slot_50;      /* Intermediate coordinate slot at offset 0x50 */
    f32 real_z;       /* World Z coordinate at offset 0x54 */
} BhCsPlayerInside;

/* Indoor room header referenced by gCsData_0207 for fixed camera placement. */
typedef struct CameraPathsCoreBhCsRoomHeader {
    u8 data_00[0x28];    /* Room script and actor spawn tables */
    u8 cam_grid_x;       /* Fixed room camera grid X cell at offset 0x28 */
    u8 cam_grid_z;       /* Fixed room camera grid Z cell at offset 0x29 */
    u8 data_2A[0x04];    /* Room layout metadata bytes */
    u8 cam_height_packed;/* Packed camera elevation ((val >> 1) & 0x7F) + 0x32 at 0x2E */
} CameraPathsCoreBhCsRoomHeader;

/* Collision raycast result populated by Cs_Task_086 (0x20 bytes). */
typedef struct BhCsRayHitResult {
    u8 data_00[0x0C]; /* Unreferenced ray hit surface coordinates */
    s8 grid_x;        /* Hit tile grid X index at offset 0x0C */
    s8 grid_z;        /* Hit tile grid Z index at offset 0x0D */
    u16 face_flags;   /* Hit wall face bit/ID at offset 0x0E */
    f32 dist_sq;      /* Squared ray length at offset 0x10 */
    u8 actor_type;    /* Hit actor type ID at offset 0x14 */
    u8 data_15[0x03]; /* Alignment bytes */
    s32 hit_actor;    /* Nonzero if ray struck an actor at offset 0x18 */
    s32 hit_wall;     /* Nonzero if ray struck room wall geometry at offset 0x1C */
} BhCsRayHitResult;

#endif /* CUTSCENE_CAMERA_PATHS_CORE_H */
