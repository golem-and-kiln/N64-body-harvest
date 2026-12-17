#ifndef AI_ALIEN_HARVESTERS_HELPERS_H
#define AI_ALIEN_HARVESTERS_HELPERS_H

#include "common.h"

/* Anim/event IDs handled by AlienHarvesters_014. */
enum BhHarvesterEventId {
    BH_HARVESTER_EVENT_00 = 0x00, /* Triggers water splash or 0x3E7 sound at anim phase 3 or 8 */
    BH_HARVESTER_EVENT_05 = 0x05, /* Triggers DestructiblesAnd_053 at anim phase 3 */
    BH_HARVESTER_EVENT_2A = 0x2A, /* Triggers sound 0x8D at anim phase 2 */
    BH_HARVESTER_EVENT_30 = 0x30  /* Triggers sound 0x8D at anim phase 1 */
};

/* Transition mode tags stored in BhHarvesterTransitionState.mode. */
enum BhHarvesterTransitionMode {
    BH_TRANSITION_MODE_VEHICLE_EXIT  = 0,
    BH_TRANSITION_MODE_EXIT_POINT    = 1,
    BH_TRANSITION_MODE_BUILDING_DOOR = 2,
    BH_TRANSITION_MODE_INTERIOR      = 3,
    BH_TRANSITION_MODE_PATH_4        = 4,
    BH_TRANSITION_MODE_PATH_5        = 5
};

/* Quantized cardinal door yaw angles in degrees checked in AlienHarvesters_019. */
enum BhHarvesterDoorYawDeg {
    BH_DOOR_YAW_NEG_270 = -270,
    BH_DOOR_YAW_NEG_180 = -180,
    BH_DOOR_YAW_NEG_90  = -90,
    BH_DOOR_YAW_0       = 0,
    BH_DOOR_YAW_90      = 90,
    BH_DOOR_YAW_180     = 180,
    BH_DOOR_YAW_270     = 270,
    BH_DOOR_YAW_360     = 360
};

#define BH_HARVESTER_WILDCARD_CODE      (-1)
#define BH_HARVESTER_WILDCARD_FLOAT     (-1.0f)

#define BH_HARVESTER_STICK_LIMIT        0x3D
#define BH_HARVESTER_STICK_CUBE_SHIFT   8
#define BH_HARVESTER_FLAG_SLOW_TURN     0x0010U

#define BH_HARVESTER_RUMBLE_STRENGTH    0x46
#define BH_HARVESTER_RUMBLE_HOLD        0x0A
#define BH_HARVESTER_RUMBLE_DECAY       0x0A

#define BH_HARVESTER_FLAG_BIT_9         0x0200
#define BH_HARVESTER_FLAG_BIT_12        0x1000

#define BH_HARVESTER_SFX_8D             0x8D
#define BH_HARVESTER_SFX_SPLASH_BASE    0xA0
#define BH_HARVESTER_SFX_3E7            0x3E7
#define BH_HARVESTER_SPLASH_ARG         0x3C
#define BH_HARVESTER_DESTRUCT_RADIUS    0x32U
#define BH_HARVESTER_WATER_EXIT_MARGIN  0x24
#define BH_HARVESTER_EXIT_CAM_DIST      145.0f

#define BH_HARVESTER_PI                 3.141592654
#define BH_HARVESTER_ANGLE_SCALE        32768.0
#define BH_HARVESTER_RAD_TO_DEG_HALF    180.0
#define BH_HARVESTER_ANGLE_QUARTER_TURN 0x4000
#define BH_HARVESTER_ANGLE_HALF_TURN    0x8000
#define BH_HARVESTER_INVALID_COORD      0x7FFF

#define BH_HARVESTER_DOOR_OFFSET        75.0f
#define BH_HARVESTER_DOOR_ACTION_TYPE_3 0x37
#define BH_HARVESTER_DOOR_ACTION_DEFAULT 0x36
#define BH_HARVESTER_DOOR_SUBSTATE      2
#define BH_HARVESTER_GAME_STATE_6       6

/* Union for converting 32-bit guest addresses into host pointers without casts. */
typedef union BhHarvesterPtrConv {
    uintptr_t addr;
    void *ptr;
} BhHarvesterPtrConv;

/* 3-axis 16-bit integer position vector (0x06 bytes). */
typedef struct BhHarvesterPos3s {
    s16 x;
    s16 y;
    s16 z;
} BhHarvesterPos3s;

/* 0x20-byte rule table entry at gGameData_0241 checked by AlienHarvesters_013. */
typedef struct BhHarvesterRuleEntry {
    u8 data_00[0x0C];
    s16 code_0C;
    u8 data_0E[0x02];
    f32 value_10;
    u8 data_14[0x0C];
} BhHarvesterRuleEntry;

/* Rule evaluation context passed to AlienHarvesters_013. */
typedef struct BhHarvesterRuleContext {
    u8 data_000[0x298];
    s32 code_298;
    f32 value_29C;
} BhHarvesterRuleContext;

/* Animation/action state record passed to AlienHarvesters_014. */
typedef struct BhHarvesterAnimTrigger {
    u8 data_00[0x18];
    s32 phase;
    f32 progress;
} BhHarvesterAnimTrigger;

/* Actor/player rotation slice used by AlienHarvesters_015. */
typedef struct BhHarvesterActorYaw {
    u8 data_00[0x0E];
    s16 yaw;
    u8 data_10[0x12];
    s16 state_22;
} BhHarvesterActorYaw;

/* N64 controller pad slice used by AlienHarvesters_015. */
typedef struct BhHarvesterContPad {
    u16 button;
    s8 stick_x;
    s8 stick_y;
} BhHarvesterContPad;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct BhHarvesterVehicleSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    s16 yaw;
    u8 data_08[0x12];
    u8 type_id;
    u8 data_1B[0x41];
} BhHarvesterVehicleSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhHarvesterVehicleTypeInfo {
    u8 data_00[0x5E];
    s8 exit_offset_x;
    s8 exit_offset_y;
    s8 exit_offset_z;
    u8 data_61[0x0F];
} BhHarvesterVehicleTypeInfo;

/* Transition state block at gArenaWork_0458. */
typedef struct BhHarvesterTransitionState {
    s16 mode;
    s16 sub_state;
    s16 transition_flag;
    s16 target_x;
    s16 bound_x;
    s16 target_y;
    s16 bound_y;
    s16 target_z;
    s16 bound_z;
    s16 target_yaw;
    u8 data_14[0x02];
    s16 action_16;
} BhHarvesterTransitionState;

/* Extended transition block at gArenaWork_0463 (gArenaWork_0458 + 0x20). */
typedef struct BhHarvesterTransitionExt {
    u8 data_000[0x08];
    f32 float_008;
    u8 data_00C[0x04];
    f32 float_010;
    u8 data_014[0x40C];
    void *path_ptr_420;
    u8 path_flag_424;
    u8 data_425[0x03];
} BhHarvesterTransitionExt;

/* Building entry returned by VehiclePhysics_120. */
typedef struct BhHarvesterBuildingRef {
    u8 data_00[0x08];
    u8 building_index;
} BhHarvesterBuildingRef;

/* 0x18-byte building metadata table entry in gGameData_0372. */
typedef struct BhHarvesterBuildingMeta {
    s32 active;
    u8 data_04[0x0E];
    s16 entry_type;
    u8 data_14[0x04];
} BhHarvesterBuildingMeta;

#endif /* AI_ALIEN_HARVESTERS_HELPERS_H */
