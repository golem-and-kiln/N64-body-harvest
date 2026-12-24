#ifndef ERAS_ERA_COMET_UPDATE_H
#define ERAS_ERA_COMET_UPDATE_H

#include "common.h"

/* Actor state bitmasks in BhCometActor.flags. */
#define BH_COMET_FLAG_MODE_0040         0x00000040U /* Close-range combat mode bit */
#define BH_COMET_FLAG_MODE_0100         0x00000100U /* Pursuit / ranged mode bit */
#define BH_COMET_FLAG_ACTIVE_MASK       0x00000600U /* Active/alive bitmask tested on death/spawn */
#define BH_COMET_FLAG_MODE_0800         0x00000800U /* Mid-range hover mode bit */
#define BH_COMET_FLAG_BIT_1000          0x00001000U /* Primary attack / dive sequence bit */
#define BH_COMET_FLAG_BIT_2000          0x00002000U /* Charge / wing-sweep sequence bit */
#define BH_COMET_FLAG_BIT_4000          0x00004000U /* Secondary barrage / multi-part attack bit */
#define BH_COMET_FLAG_BIT_7000          0x00007000U /* Combined 0x1000 | 0x2000 | 0x4000 attack mask */
#define BH_COMET_FLAG_INITIALIZED       0x00100000U /* Actor spawned and initialized bit */
#define BH_COMET_FLAG_ALT_GRID_TABLE    0x04000000U /* Selects alternate keyframe table in Comet_Task_050 */
#define BH_COMET_FLAG_PITCH_BOOST       0x80000000U /* Boosts phase_timer pitch recoil in Comet_Task_053 */

/* Archetype flag bitmask in BhCometActorType.type_flags. */
#define BH_COMET_TYPE_FLAG_TRAIL_FX     0x02000000U /* Enables paired trail effect cleanup on death */

/* Actor status bitmasks in BhCometActor.status_flags. */
#define BH_COMET_STATUS_PATH_ALT        0x01U       /* Selects WorldGrid_057 over WorldGrid_058 */

/* Fixed-point angle constants (0x10000 = 360 degrees) and sentinel values. */
#define BH_COMET_ANGLE_OCTANT           0x2000
#define BH_COMET_ANGLE_QUARTER          0x4000
#define BH_COMET_ANGLE_HALF             0x8000
#define BH_COMET_FIXED16_SCALE          32768.0
#define BH_COMET_ACTOR_NONE             0xFFU
#define BH_COMET_SPECIAL_TYPE_27        0x1BU
#define BH_COMET_TRAIL_FX_NONE          (-5)
#define BH_COMET_HUD_FX_NONE            (-3)

/* Kinematic grid step return codes from WorldGrid_075. */
typedef enum BhCometGridStep {
    BH_COMET_GRID_STEP_0  = 0,
    BH_COMET_GRID_STEP_2  = 2,
    BH_COMET_GRID_STEP_3  = 3,
    BH_COMET_GRID_STEP_4  = 4,
    BH_COMET_GRID_STEP_5  = 5,
    BH_COMET_GRID_STEP_6  = 6,
    BH_COMET_GRID_STEP_7  = 7,
    BH_COMET_GRID_STEP_10 = 10,
    BH_COMET_GRID_STEP_13 = 13
} BhCometGridStep;

/* Typed function-pointer adapter for CameraAnd_045 (bh_prototypes.h declares void, callers read s32). */
typedef s32 (*BhCometMoveQueryFn)(u8 actor_idx, s32 dir, u32 speed);

/* Typed function-pointer adapter for CameraAnd_030 (bh_prototypes.h declares void, callers read s16). */
typedef s16 (*BhCometAimPitchFn)(s16 x0, s16 y0, s16 z0, s16 x1, s16 y1, s16 z1);

/* Union for converting a 32-bit guest entity address to a host pointer without pointer casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* Leading position fields of the active player/vehicle struct at gBhState_0019. */
typedef struct EraCometUpdateBhCometPlayerView {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
} EraCometUpdateBhCometPlayerView;

/* 0x50-byte actor slot entry in gBhState_0007 (type_id alias at gBhState_0008). */
typedef struct EraCometUpdateBhCometActor {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    s16 yaw;                        /* 0x06: Facing yaw angle */
    s16 slot_08;                    /* 0x08: Reserved pitch/angle field */
    s16 roll;                       /* 0x0A: Banking/roll angle */
    s16 root_part_idx;              /* 0x0C: Root index into gArenaWork_0002 part table */
    u8 slot_0e[4];                  /* 0x0E..0x11: Reserved actor fields */
    s16 speed;                      /* 0x12: Forward speed / movement counter */
    u8 slot_14[6];                  /* 0x14..0x19: Reserved actor fields */
    u8 type_id;                     /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b[3];                  /* 0x1B..0x1D: Reserved actor fields */
    s16 cooldown;                   /* 0x1E: Attack / action cooldown timer */
    u32 flags;                      /* 0x20: Actor state and behavior bitmask */
    u8 slot_24;                     /* 0x24: Reserved actor field */
    u8 parent_idx;                  /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 child_count;                 /* 0x26: Active spawned child counter */
    u8 slot_27[5];                  /* 0x27..0x2B: Reserved actor fields */
    s16 phase_timer;                /* 0x2C: Phase / sequence countdown timer */
    u8 slot_2e[8];                  /* 0x2E..0x35: Reserved actor fields */
    u8 anim_phase;                  /* 0x36: Substate / animation phase byte */
    u8 slot_37;                     /* 0x37: Reserved actor field */
    s16 fx_handle;                  /* 0x38: Persistent HUD/beam effect handle */
    s16 aim_pitch;                  /* 0x3A: Smoothed turret/head elevation angle */
    s8 trail_fx_a;                  /* 0x3C: Primary trail effect handle */
    s8 trail_fx_b;                  /* 0x3D: Secondary trail effect handle */
    u8 slot_3e[9];                  /* 0x3E..0x46: Reserved actor fields */
    u8 status_flags;                /* 0x47: Behavior status bitmask */
    u8 slot_48[3];                  /* 0x48..0x4A: Reserved actor fields */
    u8 burst_step;                  /* 0x4B: Secondary burst counter */
    u8 slot_4c[2];                  /* 0x4C..0x4D: Reserved actor fields */
    s8 has_los;                     /* 0x4E: Line-of-sight / active engagement flag */
    u8 slot_4f;                     /* 0x4F: Reserved trailing byte */
} EraCometUpdateBhCometActor;

/* 0x10-byte articulated part node in gArenaWork_0002 (child_idx alias at gArenaWork_0005). */
typedef struct EraCometUpdateBhCometPart {
    s16 offset_x;                   /* 0x00: Local/joint X offset */
    s16 offset_y;                   /* 0x02: Local/joint Y offset */
    s16 offset_z;                   /* 0x04: Local/joint Z offset */
    u16 rot_z;                      /* 0x06: Joint yaw/spin angle */
    s16 rot_x;                      /* 0x08: Joint roll angle */
    s16 rot_y;                      /* 0x0A: Joint pitch angle */
    s8 child_idx;                   /* 0x0C: Primary child part index */
    s8 sibling_idx;                 /* 0x0D: Sibling/secondary part index */
    u16 slot_0e;                    /* 0x0E: Reserved trailing halfword */
} EraCometUpdateBhCometPart;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct EraCometUpdateBhCometActorType {
    u8 slot_00[0x0C];               /* 0x00..0x0B: Leading archetype fields */
    s16 explosion_scale;            /* 0x0C: Explosion radius / debris ID (gArenaWork_0011) */
    u8 slot_0e[0x12];               /* 0x0E..0x1F: Intermediate archetype fields */
    Vec3s target_offset;            /* 0x20..0x25: Aim target offset (z alias at gArenaWork_0036) */
    u8 slot_26[6];                  /* 0x26..0x2B: Intermediate archetype fields */
    Vec3s probe_offset;             /* 0x2C..0x31: Collision probe offset (z alias at gArenaWork_0037) */
    u8 slot_32[6];                  /* 0x32..0x37: Intermediate archetype fields */
    s16 body_height;                /* 0x38: Vertical center offset for HUD effect updates */
    u8 slot_3a[0x1A];               /* 0x3A..0x53: Intermediate archetype fields */
    u32 type_flags;                 /* 0x54: Archetype capability flags (gArenaWork_0038) */
    s16 hover_height;               /* 0x58: Base hover height above terrain (gArenaWork_0015) */
    u8 slot_5a[0x0E];               /* 0x5A..0x67: Trailing archetype fields */
} EraCometUpdateBhCometActorType;

#endif /* ERAS_ERA_COMET_UPDATE_H */
