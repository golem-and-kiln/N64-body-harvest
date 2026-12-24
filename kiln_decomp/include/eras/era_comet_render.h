#ifndef ERAS_ERA_COMET_RENDER_H
#define ERAS_ERA_COMET_RENDER_H

#include "common.h"

/* Actor table and archetype array strides. */
#define BH_COMET_ACTOR_STRIDE            0x50U
#define BH_COMET_PART_STRIDE             0x10U
#define BH_COMET_TYPE_STRIDE             0x68U

/* Sentinel and bitmask constants for comet actors. */
#define BH_COMET_ACTOR_NONE              0xFFU
#define BH_COMET_FLAG_GROUND_ALIGNED     0x20000000U
#define BH_COMET_ANIM_FLAG_BUSY          0x01U

/* Fixed-point angle and trigonometric scaling constants. */
#define BH_COMET_ANGLE_MASK              0xFFFFU
#define BH_COMET_ANGLE_90_DEG            0x4000
#define BH_COMET_FIXED16_SCALE           32768.0
#define BH_COMET_TILT_STEP_MAX           0x200
#define BH_COMET_CAM_PITCH_OFFSET        0xFA0
#define BH_COMET_SPEED_RECOIL            0x280

/* Terrain sampling offsets (in world units) for pitch and roll alignment. */
#define BH_COMET_SAMPLE_FRONT_DIST       173.0
#define BH_COMET_SAMPLE_BACK_DIST        (-360.0)
#define BH_COMET_SAMPLE_PITCH_SPAN       533.0
#define BH_COMET_SAMPLE_PITCH_FRONT_WT   173
#define BH_COMET_SAMPLE_PITCH_BACK_WT    360
#define BH_COMET_SAMPLE_PITCH_DIVISOR    533
#define BH_COMET_SAMPLE_ROLL_HALF        197.0
#define BH_COMET_SAMPLE_ROLL_SPAN        394.0
#define BH_COMET_SAMPLE_ROLL_WT          197
#define BH_COMET_SAMPLE_ROLL_DIVISOR     394

/* Phase timers, sight range, and attack sequence thresholds. */
#define BH_COMET_TIMER_TIMEOUT           0x51
#define BH_COMET_TIMER_FAST_TIMEOUT      0x29
#define BH_COMET_TIMER_ALT_TIMEOUT       0x33
#define BH_COMET_SIGHT_RANGE             0x800U
#define BH_COMET_GUN_BURST_COUNT         4U
#define BH_COMET_TAIL_PITCH_BASE         110.0f
#define BH_COMET_TAIL_PITCH_SPAN         80.0f
#define BH_COMET_PHASE_MIN               2
#define BH_COMET_PHASE_MAX               0x0B
#define BH_COMET_PHASE_MOD_DIVISOR       3U

/* Articulated sequence step indices and limits for boss/enemy render tasks. */
#define BH_COMET_SEQ87_PART_COUNT        2U
#define BH_COMET_SEQ87_END_FRAME         0x0C
#define BH_COMET_SEQ87_LINK_COUNT        1U
#define BH_COMET_SEQ87_LINK_END          9
#define BH_COMET_SEQ90_BURST_LIMIT       8
#define BH_COMET_SEQ90_PART_COUNT        2U
#define BH_COMET_SEQ90_END_FRAME         9
#define BH_COMET_SEQ90_HIT_STEP_A        3
#define BH_COMET_SEQ90_HIT_STEP_B        5
#define BH_COMET_SEQ90_HIT_STEP_C        7
#define BH_COMET_SEQ93_PART_COUNT        2U
#define BH_COMET_SEQ93_END_FRAME         8
#define BH_COMET_SEQ93_HIT_STEP_A        2
#define BH_COMET_SEQ93_HIT_STEP_B        4
#define BH_COMET_SEQ93_HIT_STEP_C        6
#define BH_COMET_SEQ93_PITCH_OFFSET_A    0x1770
#define BH_COMET_SEQ93_PITCH_OFFSET_B    0x1388

/* Ripple, dust particle, and wave parameters in Comet_Task_095. */
#define BH_COMET_RIPPLE_SCALE            3.0f
#define BH_COMET_SPARK_DIR_SCALE         127.0f
#define BH_COMET_SPARK_VEL_Y             0x28
#define BH_COMET_SPARK_RADIUS            0x64
#define BH_COMET_SPARK_COUNT             0x4B
#define BH_COMET_SPARK_LIFE              0x0A
#define BH_COMET_SPARK_KIND              6
#define BH_COMET_SPARK_COLOR_R           0xFF
#define BH_COMET_SPARK_COLOR_G           0xFF
#define BH_COMET_SPARK_COLOR_B           0xFF
#define BH_COMET_WAVE_PARAM              0x25C

/* Function-pointer types for cross-module calls whose prototype signature differs. */
typedef s8 (*BhCometWorldGridStepFn)(s32 actor_idx, u8 part_count, s32 end_frame, s16 *part_indices, const void *anim_table);
typedef s16 (*BhCometCalcAimPitchFn)(s16 pos_x, s16 pos_y, s16 pos_z);

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraCometRenderBhCometActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    s16 yaw;                     /* 0x06: Facing yaw angle */
    s16 roll;                    /* 0x08: Terrain-aligned roll angle */
    s16 pitch;                   /* 0x0A: Terrain-aligned pitch angle */
    s16 root_part_idx;           /* 0x0C: Root index in gArenaWork_0002 part table */
    u8 slot_0E[4];               /* 0x0E..0x11: Intermediate actor state bytes */
    s16 speed;                   /* 0x12: Forward speed / recoil velocity */
    u8 slot_14[6];               /* 0x14..0x19: Intermediate actor state bytes */
    u8 type_id;                  /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1B[3];               /* 0x1B..0x1D: Intermediate actor state bytes */
    s16 timer_1E;                /* 0x1E: General frame countdown timer */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 slot_24;                  /* 0x24: State byte */
    u8 parent_idx;               /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 attack_step;              /* 0x26: Gun burst remaining shot counter */
    u8 slot_27[5];               /* 0x27..0x2B: Intermediate actor state bytes */
    s16 phase_timer;             /* 0x2C: Phase / visibility polling timer */
    u8 slot_2E[8];               /* 0x2E..0x35: Intermediate actor state bytes */
    u8 phase_substate;           /* 0x36: Substate index (gBhState_0033) */
    u8 slot_37[0x10];            /* 0x37..0x46: Intermediate actor state bytes */
    u8 anim_flags;               /* 0x47: Animation busy flags */
    u8 slot_48[3];               /* 0x48..0x4A: Intermediate actor state bytes */
    u8 burst_step;               /* 0x4B: Current articulated sequence step */
    u8 slot_4C[4];               /* 0x4C..0x4F: Trailing actor bytes */
} EraCometRenderBhCometActor;

/* 0x50-byte pair/triplet-link actor view in gBhState_0007 storing linked indices at 0x00..0x02. */
typedef struct EraCometRenderBhCometLinkedActor {
    u8 link_0;                   /* 0x00: First linked actor/part slot */
    u8 link_1;                   /* 0x01: Second linked actor/part slot (0xFF when gone) */
    u8 link_2;                   /* 0x02: Third linked actor/part slot (0xFF when gone) */
    u8 slot_03[0x4D];            /* 0x03..0x4F: Remaining actor slot bytes */
} EraCometRenderBhCometLinkedActor;

/* 0x10-byte articulated part/bone entry in gArenaWork_0002. */
typedef struct EraCometRenderBhCometPartNode {
    s16 pos_x;                   /* 0x00: Local X offset */
    s16 pos_y;                   /* 0x02: Local Y offset */
    s16 pos_z;                   /* 0x04: Local Z offset */
    s16 rot_z;                   /* 0x06: Local Z rotation angle */
    s16 rot_x;                   /* 0x08: Local X rotation angle */
    s16 rot_y;                   /* 0x0A: Local Y rotation angle */
    s8 child_idx;                /* 0x0C: Child part index (gArenaWork_0005) */
    s8 sibling_idx;              /* 0x0D: Sibling part index */
    u16 slot_0E;                 /* 0x0E: Trailing part flags/state */
} EraCometRenderBhCometPartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010. */
typedef struct EraCometRenderBhCometActorTypeInfo {
    u8 slot_00[0x20];            /* 0x00..0x1F: Leading archetype fields */
    Vec3s muzzle_offset;         /* 0x20: Local transformed joint/muzzle offset */
    u8 slot_26[0x32];            /* 0x26..0x57: Intermediate archetype fields */
    s16 ground_offset;           /* 0x58: Vertical ground clearance (gArenaWork_0015) */
    u8 slot_5A[0x0E];            /* 0x5A..0x67: Trailing archetype fields */
} EraCometRenderBhCometActorTypeInfo;

/* 0x10-byte keyframe entry in the animation table at gCometData_0034. */
typedef struct BhCometAnimFrame16 {
    u8 slot_00[0x0A];            /* 0x00..0x09: Leading keyframe fields */
    s16 pitch_0A;                /* 0x0A: Keyframe pitch rotation */
    u8 slot_0C[4];               /* 0x0C..0x0F: Trailing keyframe fields */
} BhCometAnimFrame16;

void Comet_Task_084(u8 actor_idx);
s32 Comet_Task_085(s32 actor_id);
void Comet_Task_086(u8 actor_idx);
s32 Comet_Task_087(u8 actor_a, u8 actor_b);
s32 Comet_Task_088(s32 actor_id);
void Comet_Task_089(u8 actor_idx);
s32 Comet_Task_090(u8 actor_a, u8 actor_b);
s32 Comet_Task_091(s32 actor_id);
void Comet_Task_092(u8 actor_idx);
s32 Comet_Task_093(u8 actor_a, u8 actor_b);
s32 Comet_Task_094(s32 actor_id);
void Comet_Task_095(u8 actor_idx);

#endif /* ERAS_ERA_COMET_RENDER_H */
