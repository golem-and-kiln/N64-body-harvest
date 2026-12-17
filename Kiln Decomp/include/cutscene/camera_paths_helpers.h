#ifndef CUTSCENE_CAMERA_PATHS_HELPERS_H
#define CUTSCENE_CAMERA_PATHS_HELPERS_H

#include "common.h"

/* Sector counts, angle conversion, and indoor grid constants for camera pathing. */
#define BH_CS_DEG_TO_ANGLE16        182.04444444444445
#define BH_CS_FULL_CIRCLE_DEG       360.0f
#define BH_CS_SECTOR12_HALF_DEG     15.0f
#define BH_CS_SECTOR12_STEP_DEG     30.0f
#define BH_CS_SECTOR12_COUNT        12
#define BH_CS_SECTOR8_HALF_DEG      22.5
#define BH_CS_SECTOR8_STEP_DEG      45.0f
#define BH_CS_SECTOR8_COUNT         8
#define BH_CS_SECTOR_INVALID        0xFFU

#define BH_CS_DIST_HIGH_THRESH      155.0f
#define BH_CS_TILE_WORLD_SIZE       96.0f
#define BH_CS_RAY_STEP_DIST         10.0f
#define BH_CS_CELL_OPEN             0xFFU
#define BH_CS_CELL_WALL             1U

#define BH_CS_YAW_STEP_FINE         0xB6
#define BH_CS_YAW_QUARTER_TURN      0x4000
#define BH_CS_YAW_HALF_TURN         0x7FFF
#define BH_CS_YAW_SIGNED_MAX        0x8000
#define BH_CS_YAW_WRAP_PERIOD       0x10000

#define BH_CS_CAM_MODE_DEBUG        6
#define BH_CS_MINIMAP_DIM           200

/* Controller button mask bits used by the cutscene debug camera controller. */
#define BH_CS_DBG_BTN_YAW_POS       0x0001U
#define BH_CS_DBG_BTN_YAW_NEG       0x0002U
#define BH_CS_DBG_BTN_PITCH_NEG     0x0004U
#define BH_CS_DBG_BTN_PITCH_POS     0x0008U
#define BH_CS_DBG_BTN_PRINT         0x0020U
#define BH_CS_DBG_BTN_X_NEG         0x0100U
#define BH_CS_DBG_BTN_X_POS         0x0200U
#define BH_CS_DBG_BTN_YZ_NEG        0x0400U
#define BH_CS_DBG_BTN_YZ_POS        0x0800U
#define BH_CS_DBG_BTN_Z_MOD         0x2000U
#define BH_CS_DBG_BTN_DIST_NEG      0x4000U
#define BH_CS_DBG_BTN_DIST_POS      0x8000U

/* Return codes from Cs_Task_132 indicating which yaw turn direction is clear. */
typedef enum BhCsTurnDirection {
    BH_CS_TURN_BLOCKED = 0,
    BH_CS_TURN_CW      = 1,
    BH_CS_TURN_CCW     = 2
} BhCsTurnDirection;

/* Wall face indices returned by Cs_Task_086 raycasts in Cs_Task_141. */
typedef enum BhCsWallHitFace {
    BH_CS_WALL_FACE_NONE  = 0,
    BH_CS_WALL_FACE_LEFT  = 1,
    BH_CS_WALL_FACE_RIGHT = 2,
    BH_CS_WALL_FACE_FRONT = 3,
    BH_CS_WALL_FACE_BACK  = 4
} BhCsWallHitFace;

/* Union for converting between pointer values and 32-bit guest addresses without casts. */
typedef union BhCsPtrConv {
    uintptr_t addr;
    void *ptr;
} BhCsPtrConv;

/* 2-byte signed grid cell offset pair used by the 8- and 12-sector camera rings. */
typedef struct BhCsGridOffset {
    s8 dx;
    s8 dz;
} BhCsGridOffset;

/* 0x14-byte cutscene camera keyframe entry in the table pointed to by gCsData_0242. */
typedef struct BhCsCameraKeyframe {
    Vec3f look_at;
    s32 yaw;
    s16 pitch;
    s16 dist;
} BhCsCameraKeyframe;

/* Indoor player state slice containing facing yaw and world XZ position. */
typedef struct BhCsInsidePlayerState {
    u8 data_00[0x0E];
    s16 yaw_0E;
    u8 data_10[0x3C];
    f32 pos_x_4C;
    f32 pos_y_50;
    f32 pos_z_54;
} BhCsInsidePlayerState;

/* 0x20-byte wall raycast output populated by Cs_Task_086. */
typedef struct BhCsWallRayHit {
    f32 data_00[3];
    u8 tile_x;
    u8 tile_z;
    u8 hit_face;
    u8 data_0F;
    f32 dist_sq_10;
    u32 data_14;
    s32 data_18;
    s32 hit_flag;
} BhCsWallRayHit;

#endif /* CUTSCENE_CAMERA_PATHS_HELPERS_H */
