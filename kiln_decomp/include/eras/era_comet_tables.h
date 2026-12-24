#ifndef ERAS_ERA_COMET_TABLES_H
#define ERAS_ERA_COMET_TABLES_H

#include "common.h"
#include "types/bh_structs.h"

/* Actor state bitmasks in BhCometActor.flags and BhCometLinkedActor.flags. */
#define BH_COMET_FLAG_DIVING_1000         0x00001000U
#define BH_COMET_FLAG_DETACH_2000         0x00002000U
#define BH_COMET_FLAG_MASK_3000           0x00003000U
#define BH_COMET_FLAG_BURST_DONE_4000     0x00004000U
#define BH_COMET_FLAG_GUARD_8000          0x00008000U
#define BH_COMET_FLAG_INITIALIZED         0x00100000U
#define BH_COMET_FLAG_CLEAR_400000        0x00400000U
#define BH_COMET_FLAG_SPIN_INIT           0x40040000U
#define BH_COMET_FLAG_DYING_SPIN          0x40000000U

/* Sentinel values, handles, and shared table indices. */
#define BH_COMET_ACTOR_NONE               0xFFU
#define BH_COMET_FX_HANDLE_NONE           (-3)
#define BH_COMET_MASK_U8                  0xFFU
#define BH_COMET_FIXED16_SCALE            32768.0
#define BH_COMET_BEAM_SCALE_INV           0.00390625
#define BH_COMET_ANGLE_90_DEG             0x4000
#define BH_COMET_ANGLE_180_DEG            0x8000

/* Scene offset presets passed to SceneAnd_081. */
#define BH_COMET_SCENE109_X               0x0091
#define BH_COMET_SCENE109_Y               (-0x0025)
#define BH_COMET_SCENE109_Z               0x00BB
#define BH_COMET_SCENE111_X               (-0x0096)
#define BH_COMET_SCENE111_Y               (-0x0025)
#define BH_COMET_SCENE111_Z               0x00D4

/* Beam burst, spark, and articulated turret constants. */
#define BH_COMET_BEAM_COUNTER_LIMIT       0x0100
#define BH_COMET_BEAM_SCALE_BIAS          0x0064
#define BH_COMET_BEAM_STEP_INC            2
#define BH_COMET_HUD_PARAM_F              0x0FU
#define BH_COMET_HUD_PARAM_3              3U
#define BH_COMET_HUD_PARAM_28             0x28U
#define BH_COMET_SPARK_TIMER_MOD          8
#define BH_COMET_SPARK_TIMER_BIAS         8
#define BH_COMET_SPARK_RADIUS_A           68.0
#define BH_COMET_SPARK_OFFSET_X_A         7.0
#define BH_COMET_SPARK_OFFSET_Y_A         (-11.0)
#define BH_COMET_SPARK_OFFSET_Z_A         130.0f
#define BH_COMET_SPARK_RADIUS_B           45.0
#define BH_COMET_SPARK_OFFSET_X_B         7.0
#define BH_COMET_SPARK_OFFSET_Y_B         (-20.0)
#define BH_COMET_SPARK_OFFSET_Z_B         328.0f
#define BH_COMET_HUD78_KIND               2

/* Boss phase, wing particle, and detachment constants. */
#define BH_COMET_PHASE_TIMER_INIT_114     0x012C
#define BH_COMET_PHASE_TIMER_TRIGGER_114  0x010E
#define BH_COMET_PHASE_TIMER_INIT_116     0x0064
#define BH_COMET_PHASE_TIMER_TRIGGER_116  0x0050
#define BH_COMET_PHASE_TIMER_DETACH_DONE  2
#define BH_COMET_PHASE_TIMER_SPIN_HOLD    3
#define BH_COMET_SMOKE_VEL_SCALE          128.0f
#define BH_COMET_SMOKE_VEL_Y              0x28
#define BH_COMET_SMOKE_RADIUS             0x28U
#define BH_COMET_SMOKE_KIND               6U
#define BH_COMET_SMOKE_LIFE               8U
#define BH_COMET_SMOKE_COLOR_R            0x78U
#define BH_COMET_SMOKE_COLOR_G            0xFFU
#define BH_COMET_SMOKE_COLOR_B            0x00U
#define BH_COMET_SMOKE_COLOR_A            0xFFU
#define BH_COMET_DEBRIS_SPEED             20.0
#define BH_COMET_DEBRIS_VEL_Y             0x28
#define BH_COMET_DEBRIS_PARAM_A           0x40
#define BH_COMET_DEBRIS_PARAM_B           (-8)
#define BH_COMET_DEBRIS_SCALE             0x64U
#define BH_COMET_DETACH_HOVER_Y           0x0600
#define BH_COMET_DETACH_SPEED             0x0400
#define BH_COMET_BEAM_FORWARD_Z           0x0064
#define BH_COMET_TURRET_ROLL_STEP         0x0BB8
#define BH_COMET_TURRET_PITCH_STEP        0x03E8
#define BH_COMET_TURRET_HUD_PARAM         0x00C8U
#define BH_COMET_TURRET_HUD_MASK          0xFFFFU
#define BH_COMET_TURRET_HUD_COLOR_R       0xF0U
#define BH_COMET_TURRET_HUD_COLOR_G       0x78U
#define BH_COMET_EXPLOSION_KIND           3U
#define BH_COMET_GUN_SLOT_LEFT            2
#define BH_COMET_GUN_SLOT_RIGHT           3
#define BH_COMET_GUN_TYPE_LEFT            0x1FU
#define BH_COMET_GUN_TYPE_RIGHT           0x22U

/* Grid step return codes from WorldGrid_075. */
typedef enum BhCometGridStep {
    BH_COMET_GRID_STEP_HOOK   = 4,
    BH_COMET_GRID_STEP_DONE_9 = 9,
    BH_COMET_GRID_STEP_DETACH = 13,
    BH_COMET_GRID_STEP_DONE_E = 14
} BhCometGridStep;

/* Function-pointer adapter for World_RegisterOverlayHook (bh_prototypes.h omits callback arg). */
typedef void (*BhCometOverlayTaskFn)(void);
typedef s8 (*BhCometRegisterHookFn)(BhCometOverlayTaskFn task_fn);

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraCometTablesBhCometActor {
    s16 pos_x;             /* 0x00: World X coordinate */
    s16 pos_y;             /* 0x02: World Y coordinate */
    s16 pos_z;             /* 0x04: World Z coordinate */
    s16 yaw;               /* 0x06: Facing yaw angle */
    s16 pitch;             /* 0x08: Pitch angle */
    s16 roll;              /* 0x0A: Roll angle */
    s16 root_part_idx;     /* 0x0C: Root index in gArenaWork_0002 part table */
    s16 target_yaw;        /* 0x0E: Target/movement yaw angle */
    s16 hover_offset_y;    /* 0x10: Vertical offset/velocity */
    s16 speed;             /* 0x12: Forward speed */
    u8 slot_14[6];         /* 0x14..0x19: Intermediate actor state bytes */
    u8 type_id;            /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1B[5];         /* 0x1B..0x1F: Intermediate actor state bytes */
    u32 flags;             /* 0x20: Actor state bitmask */
    u8 slot_24;            /* 0x24: State byte */
    u8 parent_idx;         /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 slot_26[6];         /* 0x26..0x2B: Intermediate actor state bytes */
    s16 phase_timer;       /* 0x2C: Phase countdown timer */
    u8 slot_2E[8];         /* 0x2E..0x35: Intermediate actor state bytes */
    u8 anim_phase;         /* 0x36: Substate / animation phase byte */
    u8 slot_37;            /* 0x37: State byte */
    s16 fx_handle;         /* 0x38: Persistent HUD beam effect handle */
    u8 slot_3A[0x16];      /* 0x3A..0x4F: Trailing actor state bytes */
} EraCometTablesBhCometActor;

/* 0x50-byte grandparent boss view in gBhState_0007 storing child turret indices in bytes 0..3. */
typedef struct EraCometTablesBhCometLinkedActor {
    u8 links[4];           /* 0x00..0x03: Linked sub-actor slot indices (0xFF when detached) */
    u8 slot_04[0x1C];      /* 0x04..0x1F: Intermediate actor bytes */
    u32 flags;             /* 0x20: Actor state bitmask */
    u8 slot_24;            /* 0x24: State byte */
    u8 parent_idx;         /* 0x25: Linked parent actor index */
    u8 slot_26[0x2A];      /* 0x26..0x4F: Trailing actor bytes */
} EraCometTablesBhCometLinkedActor;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct EraCometTablesBhCometPartNode {
    u8 slot_00[6];         /* 0x00..0x05: Local offset fields */
    u16 rot_z;             /* 0x06: Joint Z rotation angle */
    u8 slot_08[4];         /* 0x08..0x0B: Secondary rotation fields */
    s8 child_idx;          /* 0x0C: Child part index */
    s8 sibling_idx;        /* 0x0D: Sibling part index */
    u16 slot_0E;           /* 0x0E: Trailing part flags */
} EraCometTablesBhCometPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct EraCometTablesBhCometActorType {
    u32 model_addr;        /* 0x00: Guest address of HUD debris model */
    u8 slot_04[8];         /* 0x04..0x0B: Intermediate archetype fields */
    u16 explosion_scale;   /* 0x0C: Explosion radius / debris parameter */
    u8 slot_0E[0x5A];      /* 0x0E..0x67: Trailing archetype fields */
} EraCometTablesBhCometActorType;

/* Runtime state view pointed to by gGameData_0007. */
typedef struct BhCometCamView {
    u8 slot_00[0x3C];      /* 0x00..0x3B: Leading camera/vehicle fields */
    s16 slot_3C;           /* 0x3C: Cleared when boss phase 114 initializes */
} BhCometCamView;

void Comet_Task_108(u8 actor_idx);
void Comet_Task_109(s32 actor_idx);
void Comet_Task_110(u8 actor_idx);
void Comet_Task_111(s32 actor_idx);
void Comet_Task_112(u8 actor_idx);
void Comet_Task_113(s32 actor_idx);
void Comet_Task_114(u8 actor_idx);
void Comet_Task_115(s32 actor_idx);
void Comet_Task_116(u8 actor_idx, s16 part_idx);
void Comet_Task_117(u8 actor_idx, s32 slot_idx, u8 type_id);
void Comet_Task_118(u8 actor_idx);
void Comet_Task_119(u8 actor_idx);

#endif /* ERAS_ERA_COMET_TABLES_H */
