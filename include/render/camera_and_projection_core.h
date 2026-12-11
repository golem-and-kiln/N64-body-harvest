#ifndef RENDER_CAMERA_AND_PROJECTION_CORE_H
#define RENDER_CAMERA_AND_PROJECTION_CORE_H

#include "common.h"

/* Actor, vehicle, and world grid constants for steering, collision avoidance, and chase separation. */
#define BH_CAM_INVALID_BLD_U8           0xFFU
#define BH_CAM_INVALID_OBS_IDX          (-1)
#define BH_CAM_VEHICLE_MODE_TAG         (-2)
#define BH_CAM_PROBE_DIR_COUNT          8
#define BH_CAM_PROBE_ANGLE_SHIFT        13
#define BH_CAM_FINE_ANGLE_SHIFT         10
#define BH_CAM_FINE_ANGLE_PAD           0x400
#define BH_CAM_ANGLE_HALF_TURN          0x8000
#define BH_CAM_ANGLE_QUARTER_TURN       0x4000
#define BH_CAM_ANGLE_EIGHTH_TURN        0x2000
#define BH_CAM_TRIG_SCALE_D             32768.0
#define BH_CAM_WANDER_DIST_D            2000.0

/* Actor status flags (BhCamActorSlot.flags_20) and state bits (state_47). */
#define BH_CAM_ACT_FLAG_TYPE3_A         0x00002020U
#define BH_CAM_ACT_FLAG_TYPE3_CLR       0x00000800U
#define BH_CAM_ACT_FLAG_GROUP_MASK      0x00000600U
#define BH_CAM_ACT_FLAG_GROUP_ID_MASK   0x00000007U
#define BH_CAM_ACT_FLAG_STEER_PUSH      0x00040000U
#define BH_CAM_ACT_FLAG_CALL_HARV       0x00080000U
#define BH_CAM_ACT_FLAG_NO_SEPARATE     0x00100000U
#define BH_CAM_ACT_FLAG_CLEAR_24        0x01000000U
#define BH_CAM_ACT_FLAG_BLD_BLOCKED     0x02000000U
#define BH_CAM_ACT_FLAG_SEPARATE        0x40000000U

#define BH_CAM_STATE_INIT_DONE          0x01U
#define BH_CAM_STATE_PLAYER_TARGET      0x08U

/* Archetype behavior flags (BhCamActorType.flags_54). */
#define BH_CAM_TYPE_FLAG_NO_AVOID       0x00000001U
#define BH_CAM_TYPE_FLAG_TILE_DETOUR    0x00000010U
#define BH_CAM_TYPE_FLAG_WANDER_ARC     0x00001000U

/* Grid tile, prop lookup, and obstacle avoidance thresholds. */
#define BH_CAM_TILE_SHIFT               8
#define BH_CAM_TILE_HALF                0x80
#define BH_CAM_SUBCELL_QUARTER          0x40
#define BH_CAM_SUBCELL_STEP             0x80
#define BH_CAM_SUBCELL_FAR              0x180
#define BH_CAM_GRID_SCAN_DIM            3
#define BH_CAM_ERA_PROP_STRIDE          16
#define BH_CAM_PROP_BILLBOARD_MIN       0x0E
#define BH_CAM_PROP_BILLBOARD_SPECIAL   0x0E
#define BH_CAM_ACTOR_TYPE_16            0x16U
#define BH_CAM_ACTOR_TYPE_03            3U
#define BH_CAM_ACTOR_TYPE_19            0x19U
#define BH_CAM_BLD_TYPE_1F              0x1FU
#define BH_CAM_MODE_PAUSE_CHECK         2U
#define BH_CAM_TERRAIN_FLAG_800         0x800U
#define BH_CAM_TERRAIN_HEIGHT_MARGIN    0x32
#define BH_CAM_SPEED_PROD_LIMIT         0x7A121
#define BH_CAM_SPEED_SCALE_LIMIT        0x4001
#define BH_CAM_FALLBACK_TIMER           6
#define BH_CAM_WANDER_TIMER_NUM         0x5DC
#define BH_CAM_WANDER_TURN_SCALE_F      32.0f
#define BH_CAM_WANDER_MAX_RATIO_F       10.0f
#define BH_CAM_SEPARATE_SCALE_F         4.0f
#define BH_CAM_KNOCKBACK_ANGLE          0x2000
#define BH_CAM_KNOCKBACK_SPEED_F        20.0f
#define BH_CAM_RNG_FLIP_THRESH          0xFBF5
#define BH_CAM_RNG_HALF_THRESH          0x8000

/* Cardinal tile blockage bitmask for CameraAnd_004 / CameraAnd_005. */
#define BH_CAM_DIR_NORTH                0x01
#define BH_CAM_DIR_EAST                 0x02
#define BH_CAM_DIR_SOUTH                0x04
#define BH_CAM_DIR_WEST                 0x08
#define BH_CAM_DIR_CLEAR_EW_MASK        (~(BH_CAM_DIR_EAST | BH_CAM_DIR_WEST))
#define BH_CAM_DIR_CLEAR_NS_MASK        (~(BH_CAM_DIR_NORTH | BH_CAM_DIR_SOUTH))

/* Union bridging 32-bit guest virtual addresses and opaque host pointers without casts. */
typedef union BhCamAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCamAddrConv;

/* 0x50-byte dynamic actor runtime slot in gBhState_0007. */
typedef struct BhCamActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    u8 data_08[4];              /* 0x08..0x0B: Intermediate orientation fields */
    s8 slot_0C;                 /* 0x0C: Leading mode byte */
    s8 mode_tag_0D;             /* 0x0D: -2 identifies a vehicle slot using gArenaWork_0017 */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 pitch_10;               /* 0x10: Vertical pitch / slope offset */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    s16 target_pos_x;           /* 0x14: Wander / navigation target X */
    s16 slot_16;                /* 0x16: Intermediate target field */
    s16 target_pos_z;           /* 0x18: Wander / navigation target Z */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010 or gArenaWork_0017 */
    u8 slot_1B;                 /* 0x1B: Reserved alignment byte */
    u8 data_1C[4];              /* 0x1C..0x1F: Intermediate actor state */
    u32 flags_20;               /* 0x20: Active, collision, and steering flags */
    u8 slot_24;                 /* 0x24: Leading action byte */
    u8 slot_25;                 /* 0x25: Current scene/zone slot index */
    u8 slot_26;                 /* 0x26: Pending scene/zone transition slot index */
    u8 slot_27;                 /* 0x27: Reserved byte */
    s8 grid_x_28;               /* 0x28: Cached detour tile X, or -1 if none */
    s8 grid_z_29;               /* 0x29: Cached detour tile Z, or -1 if none */
    s16 desired_yaw_2A;         /* 0x2A: Desired steering heading angle */
    u8 data_2C[8];              /* 0x2C..0x33: Intermediate navigation state */
    s16 timer_34;               /* 0x34: Steering / wander countdown timer */
    s16 slot_36;                /* 0x36: Intermediate halfword */
    s16 slot_38;                /* 0x38: Zone/target slot index for type 3 actors */
    u8 data_3A[0x0D];           /* 0x3A..0x46: Intermediate actor fields */
    u8 state_47;                /* 0x47: Steering initialization and target state flags */
    u8 data_48[2];              /* 0x48..0x49: Intermediate state bytes */
    u8 block_building_4A;       /* 0x4A: Index of building blocking detour probe */
    u8 data_4B[5];              /* 0x4B..0x4F: Trailing actor fields */
} BhCamActorSlot;

/* 0x68-byte actor archetype record in gArenaWork_0010 (radius_0C aligns with gArenaWork_0011). */
typedef struct BhCamActorType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 radius_0C;              /* 0x0C: Collision / separation bounding radius */
    u8 data_0E[0x24];           /* 0x0E..0x31: Intermediate archetype fields */
    u16 speed_scale_32;         /* 0x32: Speed threshold scale */
    u8 data_34[0x0C];           /* 0x34..0x3F: Intermediate archetype fields */
    s16 turn_rate_40;           /* 0x40: Turn rate / wander timer divisor */
    s16 timer_div_42;           /* 0x42: Wander duration divisor */
    u8 data_44[0x10];           /* 0x44..0x53: Intermediate archetype fields */
    u32 flags_54;               /* 0x54: Archetype navigation capability flags */
    s16 height_58;              /* 0x58: Clearance height subtracted during tile detour checks */
    u8 data_5A[0x0E];           /* 0x5A..0x67: Trailing archetype fields */
} BhCamActorType;

/* 0x70-byte vehicle archetype record in gArenaWork_0017. */
typedef struct BhCamVehicleType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading vehicle archetype fields */
    s16 radius_0C;              /* 0x0C: Vehicle separation bounding radius */
    u8 data_0E[0x62];           /* 0x0E..0x6F: Remaining vehicle archetype fields */
} BhCamVehicleType;

/* 0x18-byte building record in gBhState_0015. */
typedef struct BhCamBuildingSlot {
    u8 data_00[2];              /* 0x00..0x01: Leading building fields */
    s16 slot_02;                /* 0x02: Building zone / ownership identifier */
    u8 data_04[2];              /* 0x04..0x05: Intermediate building bytes */
    u8 type_06;                 /* 0x06: Building type identifier */
    u8 data_07[0x11];           /* 0x07..0x17: Remaining building fields */
} BhCamBuildingSlot;

/* 4-byte billboard prop span pair in gGameData_0341 and gGameData_0342. */
typedef struct BhCamSpanPair {
    s16 start;                  /* 0x00: First endpoint coordinate offset */
    s16 end;                    /* 0x02: Second endpoint coordinate offset */
} BhCamSpanPair;

/* 0x50-byte world obstacle/prop pool slot in gArenaWork_0851. */
typedef struct BhCamObstacleSlot {
    s32 words[0x14];            /* 0x00..0x4F: Packed obstacle record passed to WorldGrid helpers */
} BhCamObstacleSlot;

#endif /* RENDER_CAMERA_AND_PROJECTION_CORE_H */
