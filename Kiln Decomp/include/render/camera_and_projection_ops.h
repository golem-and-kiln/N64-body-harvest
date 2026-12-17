#ifndef RENDER_CAMERA_AND_PROJECTION_OPS_H
#define RENDER_CAMERA_AND_PROJECTION_OPS_H

#include "common.h"

/* Actor proximity, vision-cone detection, and articulated turret yaw/pitch tracking constants. */
#define BH_CAM_OPS_PROXIMITY_RANGE          0x1800
#define BH_CAM_OPS_ACTOR_INDEX_MASK         0xFFU
#define BH_CAM_OPS_VISION_CONE_STEP         0xC8U
#define BH_CAM_OPS_TURRET_YAW_LIMIT         0x2000
#define BH_CAM_OPS_PITCH_MAX                0x071C
#define BH_CAM_OPS_PITCH_MIN                (-0x1555)
#define BH_CAM_OPS_TRACK_ERR_MULT           2

/* Actor alert/detection flags in BhCamOpsActorSlot.flags. */
#define BH_CAM_OPS_ACTOR_FLAG_ALERT         0x08000100U
#define BH_CAM_OPS_ACTOR_FLAG_RANGE_ALERT   0x00000100U

/* Union converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhCamOpsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCamOpsAddrConv;

/* 0x50-byte dynamic actor runtime slot in gBhState_0007. */
typedef struct BhCamOpsActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    u8 data_08[0x12];           /* 0x08..0x19: Intermediate actor motion and state fields */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010 */
    u8 data_1B[0x05];           /* 0x1B..0x1F: Alignment and status counters */
    u32 flags;                  /* 0x20: Actor state and alert bitmask */
    u8 data_24[0x2C];           /* 0x24..0x4F: Trailing navigation and visibility fields */
} BhCamOpsActorSlot;

/* Leading world position slice of the active player or vehicle entity pointed to by gBhState_0019. */
typedef struct BhCamOpsEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
} BhCamOpsEntity;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct BhCamOpsPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    s16 rot_z;                  /* 0x06: Local yaw/Z rotation angle */
    s16 rot_x;                  /* 0x08: Local X rotation angle */
    s16 rot_y;                  /* 0x0A: Local pitch/Y rotation angle */
    u8 data_0C[0x04];           /* 0x0C..0x0F: Child/sibling indices and flags */
} BhCamOpsPartNode;

/* 0x68-byte actor archetype record in gArenaWork_0010. */
typedef struct BhCamOpsActorType {
    u8 data_00[0x42];           /* 0x00..0x41: Leading archetype attributes */
    s16 aim_turn_rate;          /* 0x42: Per-tick turret/part angular step rate (gArenaWork_0014) */
    u8 data_44[0x0D];           /* 0x44..0x50: Intermediate archetype attributes */
    u8 vision_cone_scale;       /* 0x51: Vision half-angle scale multiplied by 0xC8 (gArenaWork_0817) */
    u8 data_52[0x16];           /* 0x52..0x67: Trailing archetype attributes */
} BhCamOpsActorType;

#endif /* RENDER_CAMERA_AND_PROJECTION_OPS_H */
