#ifndef ERAS_ERA_GREECE_STATE_H
#define ERAS_ERA_GREECE_STATE_H

#include "common.h"

/* Actor flag bitmasks in BhGreeceActor.flags. */
#define BH_GREECE_FLAG_MODE_0040        0x00000040U
#define BH_GREECE_FLAG_MODE_0100        0x00000100U
#define BH_GREECE_FLAG_ACTIVE_MASK      0x00000600U
#define BH_GREECE_FLAG_MODE_0800        0x00000800U
#define BH_GREECE_FLAG_ATTACK_1000      0x00001000U
#define BH_GREECE_FLAG_PHASE_2000       0x00002000U
#define BH_GREECE_FLAG_PHASE_4000       0x00004000U
#define BH_GREECE_FLAG_ALERT_8000       0x00008000U
#define BH_GREECE_FLAG_RAGE_MASK        0x0000F000U
#define BH_GREECE_FLAG_DISABLED_10000   0x00010000U
#define BH_GREECE_FLAG_INITIALIZED      0x00100000U
#define BH_GREECE_FLAG_ALT_ATTACK       0x08000000U
#define BH_GREECE_FLAG_AIRBORNE         0x40000000U
#define BH_GREECE_FLAG_BOSS_ACTIVE      0x80000000U

/* Status bitmasks in BhGreeceActor.status_47 and BhGreecePlayerView.flags. */
#define BH_GREECE_STATUS_RETREAT        0x01U
#define BH_GREECE_PLAYER_PROTECTED      0x00000002U

/* Fixed-point angle constants (0x10000 = 360 degrees) and scale factors. */
#define BH_GREECE_ANGLE_OCTANT_1        0x2000U
#define BH_GREECE_ANGLE_QUARTER         0x4000U
#define BH_GREECE_ANGLE_HALF            0x8000U
#define BH_GREECE_FIXED16_SCALE         32768.0
#define BH_GREECE_TERRAIN_CLEAR_MASK    0x1000U

/* Animation, part, and distance constants used by Greece enemy tasks. */
#define BH_GREECE_PART_NONE             (-1)
#define BH_GREECE_ANIM_STEP_FIRE        3U
#define BH_GREECE_ANIM_STEP_DONE        4U
#define BH_GREECE_DIST_SQ_FAR           0x225511
#define BH_GREECE_DIST_SQ_MID           0xF4241
#define BH_GREECE_DIST_SQ_SHOCKWAVE     0x127690

/* Special actor archetype IDs handled by Greece_Task_047. */
typedef enum BhGreeceActorTypeId {
    BH_GREECE_TYPE_HEAVY_A = 0x1D,
    BH_GREECE_TYPE_HEAVY_B = 0x1F
} BhGreeceActorTypeId;

/* Grid sequence return codes from WorldGrid_075. */
typedef enum BhGreeceGridStep {
    BH_GREECE_GRID_STEP_2 = 2,
    BH_GREECE_GRID_STEP_3 = 3,
    BH_GREECE_GRID_STEP_4 = 4
} BhGreeceGridStep;

/* Typed function-pointer adapters for helpers whose binary return types are omitted in bh_prototypes.h. */
typedef s32 (*BhGreeceAngleCheckFn)(u8 actor_idx, s16 part_idx, s32 angle_range);
typedef s32 (*BhGreeceFireCheckFn)(u8 actor_idx, s32 mode, s16 yaw_off, s16 pitch_off);
typedef s32 (*BhGreeceMoveQueryFn)(u8 actor_idx, s32 dir, u32 speed);
typedef void *(*BhGreecePartAnimFn)(u8 actor_idx, s16 part_idx);

/* Union for converting a 32-bit guest entity address to a host pointer without pointer casts. */
typedef union BhGreeceAddrConv {
    uintptr_t addr;
    void *ptr;
} BhGreeceAddrConv;

/* Active player/vehicle work structure pointed to by gBhState_0019. */
typedef struct EraGreeceStateBhGreecePlayerView {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    u8 data_06[0x14];               /* 0x06..0x19: Intermediate transform and physics fields */
    u8 vehicle_type;                /* 0x1A: Active vehicle ID (0 when on foot) */
    u8 slot_1b;                     /* 0x1B: Reserved subtype byte */
    u8 data_1c[4];                  /* 0x1C..0x1F: Reserved status bytes */
    u32 flags;                      /* 0x20: Player/vehicle state flags */
    s16 shake_x;                    /* 0x22: Knockback angular velocity X */
    s16 shake_y;                    /* 0x24: Knockback angular velocity Y */
    s16 shake_z;                    /* 0x26: Knockback angular velocity Z */
} EraGreeceStateBhGreecePlayerView;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraGreeceStateBhGreeceActor {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    s16 rot_y;                      /* 0x06: Yaw angle (fixed 16-bit) */
    s16 rot_x;                      /* 0x08: Pitch angle */
    s16 rot_z;                      /* 0x0A: Roll/tilt angle */
    s16 part_root;                  /* 0x0C: Root index in gArenaWork_0002 */
    s16 angle_0e;                   /* 0x0E: Secondary yaw/orientation angle */
    s16 vel_y;                      /* 0x10: Vertical velocity / dive counter */
    s16 timer_12;                   /* 0x12: Momentum / charge timer */
    s16 home_x;                     /* 0x14: Anchor X or side flag */
    s16 home_y;                     /* 0x16: Anchor Y coordinate */
    s16 home_z;                     /* 0x18: Anchor Z coordinate */
    u8 type_id;                     /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b;                     /* 0x1B: Reserved subtype byte */
    s16 health;                     /* 0x1C: Current hit points */
    s16 cooldown_1e;                /* 0x1E: Action cooldown timer */
    u32 flags;                      /* 0x20: Actor state and behavior bitmask */
    u8 slot_24;                     /* 0x24: Reserved state byte */
    u8 parent_actor_idx;            /* 0x25: Linked controller/parent slot index */
    u8 active_part;                 /* 0x26: Active articulated part or attack countdown */
    u8 slot_27[3];                  /* 0x27..0x29: Reserved runtime bytes */
    s16 angle_2a;                   /* 0x2A: Secondary yaw/steering angle */
    s16 state_timer;                /* 0x2C: Phase countdown timer */
    s16 slot_2e;                    /* 0x2E: Reserved runtime word */
    s16 water_level_30;             /* 0x30: Water surface threshold height */
    u8 slot_32[4];                  /* 0x32..0x35: Reserved runtime bytes */
    u8 anim_step;                   /* 0x36: Sequence animation step index */
    u8 slot_37;                     /* 0x37: Reserved runtime byte */
    s16 roll_rate;                  /* 0x38: Banking rate for aerial dive */
    u8 slot_3a[2];                  /* 0x3A..0x3B: Reserved runtime bytes */
    s8 sub_timer;                   /* 0x3C: Sub-phase countdown timer */
    u8 slot_3d[10];                 /* 0x3D..0x46: Reserved runtime bytes */
    u8 status_47;                   /* 0x47: Behavior status bitmask */
    u8 slot_48[3];                  /* 0x48..0x4A: Reserved runtime bytes */
    u8 slot_4b;                     /* 0x4B: Secondary reset flag */
    u8 slot_4c[2];                  /* 0x4C..0x4D: Reserved trailing bytes */
    u8 attack_ready;                /* 0x4E: Attack enable flag */
    u8 slot_4f;                     /* 0x4F: Reserved trailing byte */
} EraGreeceStateBhGreeceActor;

/* 0x50-byte controller slot view storing four child actor indices at 0x00..0x03. */
typedef struct BhGreeceGroupSlot {
    u8 sub_actors[4];               /* 0x00..0x03: Linked sub-actor slot indices */
    u8 data_04[0x1C];               /* 0x04..0x1F: Intermediate slot fields */
    u32 flags;                      /* 0x20: Shared controller state flags */
    u8 data_24[0x2C];               /* 0x24..0x4F: Trailing slot fields */
} BhGreeceGroupSlot;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct EraGreeceStateBhGreecePart {
    s16 offset_x;                   /* 0x00: Local/joint X offset */
    s16 offset_y;                   /* 0x02: Local/joint Y offset */
    s16 offset_z;                   /* 0x04: Local/joint Z offset */
    s16 rot_x;                      /* 0x06: Joint pitch angle */
    u8 data_08[2];                  /* 0x08..0x09: Reserved part attributes */
    s16 rot_z;                      /* 0x0A: Joint roll angle */
    s8 child_idx;                   /* 0x0C: Primary child part index */
    s8 sibling_idx;                 /* 0x0D: Sibling/secondary part index */
    s16 active_flag;                /* 0x0E: Nonzero while part animation is active */
} EraGreeceStateBhGreecePart;

/* 0x10-byte animation frame descriptor table entry at gGreeceData_0006. */
typedef struct BhGreeceAnimFrame {
    u8 data_00[0x10];               /* 0x00..0x0F: Opaque keyframe payload passed to WorldGrid_072 */
} BhGreeceAnimFrame;

/* 0x68-byte actor archetype entry in gArenaWork_0010 (gArenaWork_0011 at +0x0C). */
typedef struct BhGreeceActorType {
    u8 data_00[0x0C];               /* 0x00..0x0B: Leading archetype fields */
    s16 debris_id;                  /* 0x0C: Destruction/effect scale ID (gArenaWork_0011) */
    u8 data_0e[0x1E];               /* 0x0E..0x2B: Intermediate archetype fields */
    s16 muzzle_x;                   /* 0x2C: Muzzle local X offset */
    s16 muzzle_y;                   /* 0x2E: Muzzle local Y offset */
    s16 muzzle_z;                   /* 0x30: Muzzle local Z offset */
    u8 data_32[0x36];               /* 0x32..0x67: Trailing archetype fields */
} BhGreeceActorType;

/* 3-byte RGB color triplet entry in gGameData_0009. */
typedef struct BhGreeceRgbColor {
    u8 r;                           /* 0x00: Red channel */
    u8 g;                           /* 0x01: Green channel */
    u8 b;                           /* 0x02: Blue channel */
} BhGreeceRgbColor;

#endif /* ERAS_ERA_GREECE_STATE_H */
