#ifndef RENDER_CAMERA_AND_PROJECTION_UPDATE_H
#define RENDER_CAMERA_AND_PROJECTION_UPDATE_H

#include "common.h"

/* Actor table bounds, sentinel values, and index masks. */
#define BH_CAM_UPD_ACTOR_MASK          0xFFU
#define BH_CAM_UPD_LAST_ACTOR_IDX      0xFE
#define BH_CAM_UPD_ACTOR_COUNT         0xFF
#define BH_CAM_UPD_WAVE_NONE           0xFFU
#define BH_CAM_UPD_TIMER_RESET         0xFF

/* Distance thresholds, death countdown parameters, and proximity limits. */
#define BH_CAM_UPD_LOS_FAR_DIST        0xFA0
#define BH_CAM_UPD_LOS_NEAR_DIST       0x7D0
#define BH_CAM_UPD_DEATH_TIMER_INIT    0x28
#define BH_CAM_UPD_DEATH_FX_TICK_LO    8
#define BH_CAM_UPD_DEATH_FX_TICK_HI    0x20
#define BH_CAM_UPD_DEATH_FX_MASK       (~3)
#define BH_CAM_UPD_DEATH_STEP_GROUP    1
#define BH_CAM_UPD_DEATH_STEP_DEFAULT  4
#define BH_CAM_UPD_DEATH_FX_PARAM_R    0xC8U
#define BH_CAM_UPD_DEATH_FX_PARAM_G    0xC8U
#define BH_CAM_UPD_DEATH_FX_PARAM_B    0xDCU
#define BH_CAM_UPD_DEATH_FX_PARAM_A    1U
#define BH_CAM_UPD_WANDER_TIMER_SHIFT  10
#define BH_CAM_UPD_WANDER_FLIP_THRESH  0x2000
#define BH_CAM_UPD_FLEE_DIST_HALF      0x258
#define BH_CAM_UPD_FLEE_CONE_ANGLE     0x2000U
#define BH_CAM_UPD_DIST_QUARTER_SHIFT  2

/* Actor status bitmasks in BhCamUpdateActorSlot.flags_20. */
#define BH_CAM_UPD_FLAG_REVERSE_RANGE  0x00000040U
#define BH_CAM_UPD_FLAG_RANGE_MODE     0x00000100U
#define BH_CAM_UPD_FLAG_GROUP_MASK     0x00000600U
#define BH_CAM_UPD_FLAG_LOS_NEAR       0x00000800U
#define BH_CAM_UPD_FLAG_NO_SEPARATE    0x00100000U
#define BH_CAM_UPD_FLAG_DYING          0x00200000U
#define BH_CAM_UPD_FLAG_DEACTIVATING   0x00300000U

/* Actor state bitmasks in BhCamUpdateActorSlot.state_47. */
#define BH_CAM_UPD_STATE_NO_STUCK_CHK  0x01U
#define BH_CAM_UPD_STATE_ALT_BEHAVIOR  0x0EU

/* Archetype flag masks and actor/sub-type filter identifiers. */
#define BH_CAM_UPD_TYPE_FX_ALT_MASK    0x0FU
#define BH_CAM_UPD_TYPE_FX_ALT_VAL     1U

enum BhCamUpdateActorTypeId {
    BH_CAM_UPD_TYPE_HUMAN        = 0x01,
    BH_CAM_UPD_TYPE_PLAYER_UNIT  = 0x02,
    BH_CAM_UPD_TYPE_STATIC_17    = 0x17,
    BH_CAM_UPD_TYPE_STATIC_18    = 0x18,
    BH_CAM_UPD_TYPE_LIMIT_1A     = 0x1A,
    BH_CAM_UPD_TYPE_SPECIAL_20   = 0x20
};

enum BhCamUpdateSubTypeId {
    BH_CAM_UPD_SUBTYPE_CIVILIAN  = 0x01,
    BH_CAM_UPD_SUBTYPE_SPECIAL   = 0x1D
};

/* Union bridging 32-bit guest virtual addresses and opaque host pointers without casts. */
typedef union BhCamUpdateAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCamUpdateAddrConv;

/* 0x50-byte dynamic actor runtime slot in gBhState_0007. */
typedef struct BhCamUpdateActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x08];           /* 0x06..0x0D: Orientation and mode fields */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 slot_10;                /* 0x10: Vertical pitch / slope offset */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    s16 target_x;               /* 0x14: Navigation target X coordinate */
    s16 slot_16;                /* 0x16: Intermediate target field */
    s16 target_z;               /* 0x18: Navigation target Z coordinate */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010 */
    u8 data_1B[0x05];           /* 0x1B..0x1F: Intermediate actor state */
    u32 flags_20;               /* 0x20: Active, movement, and death flags */
    u8 sub_type_24;             /* 0x24: Actor sub-type identifier */
    u8 data_25[0x05];           /* 0x25..0x29: Zone and grid fields */
    s16 desired_yaw_2A;         /* 0x2A: Desired steering heading angle */
    s16 timer_2C;               /* 0x2C: Deactivation / death countdown timer */
    u8 data_2E[0x0C];           /* 0x2E..0x39: Intermediate navigation state */
    s16 timer_3A;               /* 0x3A: Stuck / wander countdown timer */
    u8 data_3C[0x02];           /* 0x3C..0x3D: Intermediate halfword */
    u8 wave_idx_3E;             /* 0x3E: Spawn wave slot index (0xFF if none) */
    u8 data_3F[0x08];           /* 0x3F..0x46: Intermediate actor bytes */
    u8 state_47;                /* 0x47: Behavior and stuck-check state flags */
    u8 data_48[0x06];           /* 0x48..0x4D: Intermediate state bytes */
    s8 los_clear_4E;            /* 0x4E: Line-of-sight flag (1 clear, 0 blocked) */
    u8 slot_4F;                 /* 0x4F: Trailing actor byte */
} BhCamUpdateActorSlot;

/* 0x50-byte stride slice anchored at gBhState_0053 (actor offset +0x3A). */
typedef struct BhCamUpdateTimerSlice {
    s16 timer_3A;               /* 0x00 (actor +0x3A): Stuck / wander countdown timer */
    u8 data_02[0x4E];           /* 0x02..0x4F: Remaining stride to next actor slot */
} BhCamUpdateTimerSlice;

/* Leading slice of the active player or vehicle entity pointed to by gBhState_0019. */
typedef struct BhCamUpdatePlayer {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Intermediate entity fields */
    u8 type_id;                 /* 0x1A: Vehicle/player archetype index */
    u8 slot_1B;                 /* 0x1B: Reserved alignment byte */
} BhCamUpdatePlayer;

/* 0x68-byte actor archetype record in gArenaWork_0010. */
typedef struct BhCamUpdateActorType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 slot_0C;                /* 0x0C: Bounding radius / effect parameter */
    u8 data_0E[0x08];           /* 0x0E..0x15: Intermediate archetype fields */
    u8 flags_16;                /* 0x16: Archetype effect selection flags */
    u8 data_17[0x21];           /* 0x17..0x37: Intermediate archetype fields */
    s16 slot_38;                /* 0x38: Alternate effect parameter for death FX */
    u8 data_3A[0x04];           /* 0x3A..0x3D: Intermediate archetype fields */
    s16 speed_step_3E;          /* 0x3E: Acceleration / deceleration step */
    s16 move_speed_40;          /* 0x40: Target forward movement speed */
    u8 data_42[0x26];           /* 0x42..0x67: Trailing archetype fields */
} BhCamUpdateActorType;

/* 0x70-byte stride slice anchored at gArenaWork_0018 (vehicle archetype +0x0C). */
typedef struct BhCamUpdateVehicleRadiusSlice {
    s16 radius_0C;              /* 0x00 (vehicle +0x0C): Vehicle proximity radius */
    u8 data_02[0x6E];           /* 0x02..0x6F: Remaining stride to next vehicle type */
} BhCamUpdateVehicleRadiusSlice;

/* 0x14-byte level wave record anchored at gArenaWork_0096. */
typedef struct BhCamUpdateWaveSlot {
    u8 data_00[0x11];           /* 0x00..0x10: Leading wave entry fields */
    u8 active_flag_11;          /* 0x11: Wave state byte updated on actor deactivation */
    u8 data_12[0x02];           /* 0x12..0x13: Trailing wave entry bytes */
} BhCamUpdateWaveSlot;

#endif /* RENDER_CAMERA_AND_PROJECTION_UPDATE_H */
