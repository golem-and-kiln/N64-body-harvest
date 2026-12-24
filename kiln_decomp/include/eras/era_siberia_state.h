#ifndef ERAS_ERA_SIBERIA_STATE_H
#define ERAS_ERA_SIBERIA_STATE_H

#include "common.h"

/* Actor state bitflags tested and updated by Siberia enemy tasks (offset 0x20). */
#define BH_SIBERIA_FLAG_ACTIVE_MASK         0x00000600U
#define BH_SIBERIA_FLAG_ATTACK_A            0x00001000U
#define BH_SIBERIA_FLAG_ATTACK_B            0x00002000U
#define BH_SIBERIA_FLAG_ATTACK_C            0x00004000U
#define BH_SIBERIA_FLAG_ATTACK_D            0x00008000U
#define BH_SIBERIA_FLAG_INITIALIZED         0x00100000U
#define BH_SIBERIA_FLAG_SPAWN_SUPPRESS      0x08000000U

#define BH_SIBERIA_FLAG_MASK_AC             (BH_SIBERIA_FLAG_ATTACK_A | BH_SIBERIA_FLAG_ATTACK_C)
#define BH_SIBERIA_FLAG_MASK_AD             (BH_SIBERIA_FLAG_ATTACK_A | BH_SIBERIA_FLAG_ATTACK_D)
#define BH_SIBERIA_FLAG_MASK_CD             (BH_SIBERIA_FLAG_ATTACK_C | BH_SIBERIA_FLAG_ATTACK_D)
#define BH_SIBERIA_FLAG_MASK_ABC            (BH_SIBERIA_FLAG_ATTACK_A | BH_SIBERIA_FLAG_ATTACK_B | BH_SIBERIA_FLAG_ATTACK_C)
#define BH_SIBERIA_FLAG_MASK_ALL            (BH_SIBERIA_FLAG_MASK_ABC | BH_SIBERIA_FLAG_ATTACK_D)

/* Spawn, music, and building-state setup constants (Siberia_Task_036..037). */
#define BH_SIBERIA_SPAWN_GROUP_COUNT        3
#define BH_SIBERIA_ACTOR_KIND_09            9U
#define BH_SIBERIA_ACTOR_INVALID            0xFFU
#define BH_SIBERIA_EVENT_KIND_03            3U
#define BH_SIBERIA_MUSIC_TRACK_0C           0x0C
#define BH_SIBERIA_SPAWN_BUILDING_IDX       0x96
#define BH_SIBERIA_BLDG_FLAG_MASK_F03F      0xF03FU
#define BH_SIBERIA_BLDG_FLAG_SET_0400       0x0400U
#define BH_SIBERIA_BLDG_STATE_6E            0x6EU

/* Distance, timing, and angle constants for Siberia enemy AI tasks. */
#define BH_SIBERIA_PLAYER_FLAGS_VEHICLE     0x0002U
#define BH_SIBERIA_CAM_QUERY_800            0x0800U
#define BH_SIBERIA_CAM_QUERY_808            0x0808U
#define BH_SIBERIA_ACTOR_ACTIVE_MASK_03     0x00000003U
#define BH_SIBERIA_DIST_SQ_ON_FOOT          0x186A0
#define BH_SIBERIA_DIST_SQ_VEHICLE          0x493E0
#define BH_SIBERIA_DIST_SQ_MIN_ATTACK       0x30D40
#define BH_SIBERIA_DIST_SQ_HOME_FAR         0xF4241
#define BH_SIBERIA_DIST_SQ_HOME_MID         0x27101
#define BH_SIBERIA_ABS_DIST_MAX             0x15F90
#define BH_SIBERIA_ABS_DIST_MIN             0x09C5
#define BH_SIBERIA_FIXED16_SCALE            32768.0
#define BH_SIBERIA_ANGLE_OCTANT_1           0x2000U
#define BH_SIBERIA_ANGLE_QUARTER            0x4000U
#define BH_SIBERIA_ANGLE_OCTANT_3           0x6000U
#define BH_SIBERIA_ANGLE_HALF               0x8000U
#define BH_SIBERIA_KNOCKBACK_SPEED          200.0f
#define BH_SIBERIA_BURST_PERIOD_BASE        0xEC77
#define BH_SIBERIA_BURST_PERIOD_STEP        0x1388

/* Kinematic grid step return codes from WorldGrid_075. */
typedef enum BhSiberiaGridStep {
    BH_SIBERIA_GRID_STEP_0 = 0,
    BH_SIBERIA_GRID_STEP_2 = 2,
    BH_SIBERIA_GRID_STEP_3 = 3,
    BH_SIBERIA_GRID_STEP_4 = 4,
    BH_SIBERIA_GRID_STEP_5 = 5,
    BH_SIBERIA_GRID_STEP_6 = 6
} BhSiberiaGridStep;

/* Typed function-pointer adapters for overlay hook registration. */
typedef void (*BhSiberiaVoidFn)(void);
typedef s8 (*BhSiberiaRegisterHookFn)(BhSiberiaVoidFn hook_fn);
typedef void (*BhSiberiaEventCallbackFn)(s32 event_arg);

/* Union for converting a 32-bit guest pointer address into a host pointer without casts. */
typedef union BhSiberiaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhSiberiaAddrConv;

/* 8-byte spawn coordinate pair in gSiberiaData_0007. */
typedef struct BhSiberiaSpawnPoint {
    s32 pos_x;                          /* 0x00: Initial actor X coordinate */
    s32 pos_z;                          /* 0x04: Initial actor Z coordinate */
} BhSiberiaSpawnPoint;

/* 16-byte terrain/world event descriptor passed to TerrainCollision_044. */
typedef struct EraSiberiaStateBhSiberiaCollisionEvent {
    u8 kind;                            /* 0x00: Collision callback kind */
    u8 data_01[3];                      /* 0x01..0x03: Alignment bytes */
    u32 timer_04;                       /* 0x04: Event timer field */
    u8 actor_index;                     /* 0x08: Target actor slot index */
    u8 data_09[3];                      /* 0x09..0x0B: Alignment bytes */
    BhSiberiaEventCallbackFn callback;  /* 0x0C: Callback invoked on trigger */
} EraSiberiaStateBhSiberiaCollisionEvent;

/* 0x18-byte building slot entry anchored at gBhState_0015. */
typedef struct EraSiberiaStateBhSiberiaBuildingSlot {
    s16 pos_x;                          /* 0x00: World X coordinate */
    s16 pos_y;                          /* 0x02: World Y coordinate */
    s16 pos_z;                          /* 0x04: World Z coordinate */
    u8 type_id;                         /* 0x06: Building archetype index */
    u8 data_07;                         /* 0x07: Status byte */
    u16 flags_08;                       /* 0x08: Leading building flags */
    u16 flags_0A;                       /* 0x0A: Secondary building flags (0xE1A at slot 0x96) */
    u8 data_0C[6];                      /* 0x0C..0x11: Intermediate building bytes */
    u8 state_12;                        /* 0x12: Stage state byte (0xE22 at slot 0x96) */
    u8 data_13[5];                      /* 0x13..0x17: Trailing building bytes */
} EraSiberiaStateBhSiberiaBuildingSlot;

/* Active player/vehicle work record referenced by gBhState_0019. */
typedef struct EraSiberiaStateBhSiberiaPlayerView {
    s16 pos_x;                          /* 0x00: World X coordinate */
    s16 pos_y;                          /* 0x02: World Y coordinate */
    s16 pos_z;                          /* 0x04: World Z coordinate */
    u8 data_06[0x14];                   /* 0x06..0x19: Intermediate transform fields */
    u8 vehicle_type;                    /* 0x1A: Active vehicle type (0 when on foot) */
    u8 data_1B[5];                      /* 0x1B..0x1F: Intermediate status bytes */
    u16 flags_20;                       /* 0x20: Player/vehicle status bitmask */
} EraSiberiaStateBhSiberiaPlayerView;

/* 0x50-byte actor slot entry anchored at gBhState_0007. */
typedef struct EraSiberiaStateBhSiberiaActor {
    s16 pos_x;                          /* 0x00: World X coordinate */
    s16 pos_y;                          /* 0x02: World Y coordinate */
    s16 pos_z;                          /* 0x04: World Z coordinate */
    s16 yaw;                            /* 0x06: Facing yaw angle */
    s16 roll_08;                        /* 0x08: Lateral roll angle */
    s16 roll_0A;                        /* 0x0A: Longitudinal roll/tilt angle */
    s16 root_part_idx;                  /* 0x0C: Root index in gArenaWork_0002 */
    s16 base_yaw;                       /* 0x0E: Base target yaw angle */
    s16 slot_10;                        /* 0x10: Reserved motion field */
    s16 speed_12;                       /* 0x12: Forward speed */
    s16 home_x;                         /* 0x14: Anchor X coordinate */
    s16 home_y;                         /* 0x16: Anchor Y coordinate */
    s16 home_z;                         /* 0x18: Anchor Z coordinate */
    u8 type_id;                         /* 0x1A: Index into 0x68-byte gArenaWork_0010 */
    u8 slot_1B;                         /* 0x1B: Subtype byte */
    u8 data_1C[2];                      /* 0x1C..0x1D: Intermediate actor bytes */
    s16 cooldown;                       /* 0x1E: Action cooldown timer */
    u32 flags;                          /* 0x20: Actor state bitmask */
    u8 data_24[6];                      /* 0x24..0x29: Intermediate actor bytes */
    s16 angle_2A;                       /* 0x2A: Secondary yaw angle */
    s16 state_timer;                    /* 0x2C: Destruction/phase countdown timer */
    u8 data_2E[8];                      /* 0x2E..0x35: Intermediate actor bytes */
    u8 anim_step;                       /* 0x36: Animation sequence step */
    u8 data_37[0x14];                   /* 0x37..0x4A: Intermediate actor bytes */
    u8 sub_phase;                       /* 0x4B: Secondary sequence phase */
    u8 data_4C[2];                      /* 0x4C..0x4D: Trailing actor bytes */
    s8 slot_4E;                         /* 0x4E: Attack readiness marker */
    u8 data_4F;                         /* 0x4F: Trailing alignment byte */
} EraSiberiaStateBhSiberiaActor;

/* 0x10-byte articulated part entry anchored at gArenaWork_0002. */
typedef struct BhSiberiaPart {
    s16 pos_x;                          /* 0x00: Local X offset */
    s16 pos_y;                          /* 0x02: Local Y offset */
    s16 pos_z;                          /* 0x04: Local Z offset */
    u8 data_06[4];                      /* 0x06..0x09: Intermediate rotation fields */
    u16 yaw_0A;                         /* 0x0A: Joint yaw angle (gArenaWork_0004) */
    s8 child_c;                         /* 0x0C: Primary linked child part index */
    s8 child_d;                         /* 0x0D: Secondary linked child part index */
    s16 state_0E;                       /* 0x0E: Part state flag (gArenaWork_0045) */
} BhSiberiaPart;

/* 0x68-byte actor archetype entry anchored at gArenaWork_0010. */
typedef struct BhSiberiaActorType {
    u8 data_00[0x0C];                   /* 0x00..0x0B: Leading archetype fields */
    u16 debris_id;                      /* 0x0C: Destruction debris ID (gArenaWork_0011) */
    u8 data_0E[0x20];                   /* 0x0E..0x2D: Intermediate archetype fields */
    s16 param_2E;                       /* 0x2E: Effect parameter A */
    s16 param_30;                       /* 0x30: Effect parameter B */
    u8 data_32[0x36];                   /* 0x32..0x67: Trailing archetype fields */
} BhSiberiaActorType;

#endif /* ERAS_ERA_SIBERIA_STATE_H */
