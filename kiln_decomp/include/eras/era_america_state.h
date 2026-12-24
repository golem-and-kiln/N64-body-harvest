#ifndef ERAS_ERA_AMERICA_STATE_H
#define ERAS_ERA_AMERICA_STATE_H

#include "common.h"

/* Actor flag bitmasks in BhAmericaActor.flags. */
#define BH_AMERICA_FLAG_ACTIVE_MASK     0x00000600U
#define BH_AMERICA_FLAG_INITIALIZED     0x00100000U
#define BH_AMERICA_FLAG_CHARGING        0x00004000U
#define BH_AMERICA_FLAG_AIRBORNE        0x00002000U
#define BH_AMERICA_FLAG_ATTACK_ACTIVE   0x00001000U
#define BH_AMERICA_FLAG_LUNGE_COOLDOWN  0x00000010U
#define BH_AMERICA_FLAG_EMERGED         0x00400000U
#define BH_AMERICA_FLAG_STATE_ACTIVE    0x20000000U
#define BH_AMERICA_FLAG_MODE_0100       0x00000100U
#define BH_AMERICA_FLAG_MODE_0800       0x00000800U
#define BH_AMERICA_FLAG_MODE_0040       0x00000040U

/* Status bitmasks in BhAmericaActor.status_47. */
#define BH_AMERICA_STATUS_RESET_TIMER   0x01U
#define BH_AMERICA_STATUS_PUSH_PLAYER   0x08U

/* Archetype type IDs stored in BhAmericaActor.type_id. */
typedef enum BhAmericaActorTypeId {
    BH_AMERICA_TYPE_SUBMERGED = 8,
    BH_AMERICA_TYPE_SURFACED  = 9
} BhAmericaActorTypeId;

/* AI state machine values stored in BhAmericaActor.ai_state. */
typedef enum BhAmericaAiState {
    BH_AMERICA_AI_RISING     = 0,
    BH_AMERICA_AI_DESCENDING = 1,
    BH_AMERICA_AI_SURFACED   = 2,
    BH_AMERICA_AI_RETREATING = 4,
    BH_AMERICA_AI_LUNGE      = 0x64
} BhAmericaAiState;

/* Kinematic grid step return codes from WorldGrid_075. */
typedef enum BhAmericaGridStep {
    BH_AMERICA_GRID_STEP_2 = 2,
    BH_AMERICA_GRID_STEP_3 = 3,
    BH_AMERICA_GRID_STEP_4 = 4,
    BH_AMERICA_GRID_STEP_5 = 5,
    BH_AMERICA_GRID_STEP_6 = 6,
    BH_AMERICA_GRID_STEP_7 = 7
} BhAmericaGridStep;

/* Fixed-point angle offsets (0x10000 = 360 degrees) and scaling constants. */
#define BH_AMERICA_ANGLE_QUARTER        0x4000U
#define BH_AMERICA_ANGLE_HALF           0x8000U
#define BH_AMERICA_ANGLE_OCTANT_1       0x2000U
#define BH_AMERICA_ANGLE_OCTANT_3       0x6000U
#define BH_AMERICA_FIXED16_SCALE        32768.0
#define BH_AMERICA_SCENE_BLEND_PARAM    0x3D4CCCCD

/* Depth and distance thresholds used by America enemy tasks. */
#define BH_AMERICA_MIN_DEPTH            (-500)
#define BH_AMERICA_DETACH_PART_NONE     (-1)
#define BH_AMERICA_DIST_SQ_MIN          0xC5C11
#define BH_AMERICA_DIST_SQ_MAX          0xCF850
#define BH_AMERICA_DIST_SQ_CLOSE        0x57E40

/* Typed function-pointer adapter for CameraAnd_045 (bh_prototypes.h declares void, binary callers read s32). */
typedef s32 (*BhAmericaMoveQueryFn)(u8 actor_idx, s32 dir, u32 speed);

/* Union for converting a 32-bit guest entity address to a host pointer without pointer casts. */
typedef union BhAmericaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhAmericaAddrConv;

/* Leading position fields of the active player/entity work struct at gBhState_0019. */
typedef struct EraAmericaStateBhAmericaPlayerView {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
} EraAmericaStateBhAmericaPlayerView;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraAmericaStateBhAmericaActor {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    s16 rot_y;                      /* 0x06: Yaw angle (fixed 16-bit) */
    s16 slot_08;                    /* 0x08: Reserved pitch/angle field */
    s16 rot_z;                      /* 0x0A: Roll/tilt angle */
    s16 part_root;                  /* 0x0C: Root index in gArenaWork_0002 (-1 if detached) */
    s16 angle_0e;                   /* 0x0E: Secondary yaw copy */
    s16 slot_10;                    /* 0x10: Reserved motion field */
    s16 timer_12;                   /* 0x12: Charge/momentum counter */
    s16 home_x;                     /* 0x14: Anchor/origin X coordinate */
    s16 slot_16;                    /* 0x16: Reserved anchor Y field */
    s16 home_z;                     /* 0x18: Anchor/origin Z coordinate */
    u8 type_id;                     /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b;                     /* 0x1B: Reserved subtype byte */
    s16 health;                     /* 0x1C: Current hit points */
    s16 cooldown_1e;                /* 0x1E: Action cooldown timer */
    u32 flags;                      /* 0x20: Actor state and behavior bitmask */
    u16 slot_24;                    /* 0x24: Reserved state word */
    u8 ai_state;                    /* 0x26: BhAmericaAiState selector or lunge timer */
    u8 slot_27[3];                  /* 0x27..0x29: Reserved AI state bytes */
    s16 angle_2a;                   /* 0x2A: Secondary yaw copy */
    s16 state_timer;                /* 0x2C: Phase countdown timer */
    u8 slot_2e[8];                  /* 0x2E..0x35: Reserved runtime fields */
    u8 anim_frame;                  /* 0x36: Animation frame/reset byte */
    u8 slot_37[5];                  /* 0x37..0x3B: Reserved runtime bytes */
    s8 sub_timer;                   /* 0x3C: Sub-phase counter */
    u8 slot_3d[10];                 /* 0x3D..0x46: Reserved runtime bytes */
    u8 status_47;                   /* 0x47: Behavior status bitmask */
    s16 height_offset;              /* 0x48: Vertical offset relative to terrain */
    u8 slot_4a;                     /* 0x4A: Reserved trailing byte */
    u8 slot_4b;                     /* 0x4B: Secondary reset byte */
    u32 slot_4c;                    /* 0x4C: Reserved trailing word */
} EraAmericaStateBhAmericaActor;

/* 0x10-byte articulated part node in gArenaWork_0002 (rot_z alias at gArenaWork_0004). */
typedef struct EraAmericaStateBhAmericaPart {
    s16 offset_x;                   /* 0x00: Local/joint X offset */
    s16 offset_y;                   /* 0x02: Local/joint Y offset */
    s16 offset_z;                   /* 0x04: Local/joint Z offset */
    u8 data_06[4];                  /* 0x06..0x09: Reserved part attributes */
    u16 rot_z;                      /* 0x0A: Joint roll angle (gArenaWork_0004) */
    s8 child_idx;                   /* 0x0C: Primary child part index */
    s8 sibling_idx;                 /* 0x0D: Sibling/secondary part index */
    u8 data_0e[2];                  /* 0x0E..0x0F: Reserved trailing bytes */
} EraAmericaStateBhAmericaPart;

/* 0x68-byte actor archetype entry in gArenaWork_0010 (gArenaWork_0011 at +0x0C, gArenaWork_0012 at +0x3A). */
typedef struct BhAmericaActorType {
    u8 data_00[0x0C];               /* 0x00..0x0B: Leading archetype fields */
    u16 debris_id;                  /* 0x0C: Destruction effect/debris ID (gArenaWork_0011) */
    u8 data_0e[0x20];               /* 0x0E..0x2D: Intermediate archetype fields */
    s16 param_2e;                   /* 0x2E: Scale/effect parameter A */
    s16 param_30;                   /* 0x30: Scale/effect parameter B */
    u8 data_32[8];                  /* 0x32..0x39: Reserved archetype fields */
    u16 max_health;                 /* 0x3A: Maximum hit points (gArenaWork_0012) */
    u8 data_3c[0x2C];               /* 0x3C..0x67: Trailing archetype fields */
} BhAmericaActorType;

#endif /* ERAS_ERA_AMERICA_STATE_H */
