#ifndef RENDER_CAMERA_AND_PROJECTION_RENDER_H
#define RENDER_CAMERA_AND_PROJECTION_RENDER_H

#include "common.h"

/* Actor slot, index, and fixed-point math constants. */
#define BH_CAM_RENDER_ACTOR_INDEX_MASK      0xFFU
#define BH_CAM_RENDER_INVALID_PART          (-1)
#define BH_CAM_RENDER_TRIG_SCALE_D          32768.0
#define BH_CAM_RENDER_ANGLE_HALF_TURN       0x8000
#define BH_CAM_RENDER_SLOPE_PROBE_DIST_D    25.0
#define BH_CAM_RENDER_SLOPE_SPAN_F          50.0f
#define BH_CAM_RENDER_BLAST_SCALE_D         1.5
#define BH_CAM_RENDER_BLAST_SATURATE_U16    0xFFFFU
#define BH_CAM_RENDER_TERRAIN_SHIFT         8

/* Actor state flags (BhCamRenderActorSlot.flags) and status bits (status_47). */
#define BH_CAM_RENDER_FLAG_GROUP_MASK       0x00000600U
#define BH_CAM_RENDER_FLAG_GROUP_ID_MASK    0x00000007U
#define BH_CAM_RENDER_FLAG_PROC_PHASE_A     0x00001000U
#define BH_CAM_RENDER_FLAG_PROC_PHASE_B     0x00002000U
#define BH_CAM_RENDER_FLAG_PROC_SKELETON    0x00008000U
#define BH_CAM_RENDER_FLAG_PROC_RESET_MASK  0xFFFF5FFFU
#define BH_CAM_RENDER_FLAG_HARVESTER        0x00080000U
#define BH_CAM_RENDER_FLAG_INITIALIZED      0x00100000U
#define BH_CAM_RENDER_FLAG_FALL_CLR_MASK    0xF7FFFE5FU
#define BH_CAM_RENDER_FLAG_AIRBORNE         0x40000000U

#define BH_CAM_RENDER_STATUS_GROUNDED       0x01U

/* Aerial crash, processor death, shockwave wipe, and falling debris parameters. */
#define BH_CAM_RENDER_CAM_DIST_60           0x3C
#define BH_CAM_RENDER_WAVE_CRASH_INIT       0x0E
#define BH_CAM_RENDER_WAVE_PROC_DEATH       0x11
#define BH_CAM_RENDER_WAVE_FALL_DEBRIS      0x1D
#define BH_CAM_RENDER_CRASH_PITCH_INIT      0x300
#define BH_CAM_RENDER_CRASH_SPEED_INIT      0x280
#define BH_CAM_RENDER_ATTACH_HEIGHT_PAD     0x64
#define BH_CAM_RENDER_ATTACH_MODE_2         2
#define BH_CAM_RENDER_TILT_START_TIMER      0x30
#define BH_CAM_RENDER_TILT_DIVISOR          12
#define BH_CAM_RENDER_PART_RISE_STEP        2
#define BH_CAM_RENDER_TIMER_END_1           1
#define BH_CAM_RENDER_TIMER_END_2           2
#define BH_CAM_RENDER_TIMER_INIT_200        0xC8
#define BH_CAM_RENDER_TIMER_INIT_96         0x60
#define BH_CAM_RENDER_TIMER_INIT_35         0x23
#define BH_CAM_RENDER_TIMER_DETONATE_34     0x22
#define BH_CAM_RENDER_SUBTIMER_50           0x32
#define BH_CAM_RENDER_SPARK_PERIOD_5        5
#define BH_CAM_RENDER_BLAST_PERIOD_10       10
#define BH_CAM_RENDER_JITTER_XZ_MOD         100
#define BH_CAM_RENDER_JITTER_XZ_BIAS        0x32
#define BH_CAM_RENDER_JITTER_Y_MOD          40
#define BH_CAM_RENDER_SPARK_SIZE_MOD        20
#define BH_CAM_RENDER_SPARK_SIZE_BASE       0x14

/* Processor death sequence timing and WorldGrid step constants. */
#define BH_CAM_RENDER_PROC_GRID_COUNT       2U
#define BH_CAM_RENDER_PROC_GRID_DONE        5
#define BH_CAM_RENDER_PROC_GRID_STEP_6      6
#define BH_CAM_RENDER_PROC_FAST_TIMER       0x3F
#define BH_CAM_RENDER_PROC_MID_TIMER        0x6F
#define BH_CAM_RENDER_PROC_SLOW_TIMER       0x97
#define BH_CAM_RENDER_PROC_DELAY_FAST       3
#define BH_CAM_RENDER_PROC_DELAY_MID        5
#define BH_CAM_RENDER_PROC_DELAY_SLOW       10
#define BH_CAM_RENDER_PROC_KIND_MOD         3
#define BH_CAM_RENDER_PROC_XZ_MOD           400
#define BH_CAM_RENDER_PROC_XZ_BIAS          0xC8
#define BH_CAM_RENDER_PROC_Y_MOD            250
#define BH_CAM_RENDER_PROC_SIZE_MOD         70
#define BH_CAM_RENDER_PROC_SIZE_BASE        0x32
#define BH_CAM_RENDER_PROC_SHAKE_A          0x34
#define BH_CAM_RENDER_PROC_SHAKE_B          0x33
#define BH_CAM_RENDER_PROC_SHAKE_VAL        0x80
#define BH_CAM_RENDER_PROC_BLAST_T1         0x34
#define BH_CAM_RENDER_PROC_BLAST_T2         0x0F
#define BH_CAM_RENDER_PROC_BLAST_Y_PAD      0x1E
#define BH_CAM_RENDER_PROC_BLAST_RAD        0x1F4U
#define BH_CAM_RENDER_PROC_BLAST_KIND       0x0AU
#define BH_CAM_RENDER_PROC_SKEL_TIMER       0x2A

/* Shockwave sweep constants for CameraAnd_088. */
#define BH_CAM_RENDER_WIPE_FLASH_TIMER      0x28
#define BH_CAM_RENDER_WIPE_SWEEP_START      0x10
#define BH_CAM_RENDER_WIPE_SWEEP_END        0x50
#define BH_CAM_RENDER_WIPE_VEH_RANGE        0x2000
#define BH_CAM_RENDER_WIPE_VEH_DAMAGE       0x7FFF
#define BH_CAM_RENDER_WIPE_SLOT_STRIDE      0x40
#define BH_CAM_RENDER_WIPE_SLOT_LIMIT       0x100
#define BH_CAM_RENDER_WIPE_SLOT_NONE        0xFF
#define BH_CAM_RENDER_WIPE_Y_MOD            700

/* Detached limb / falling debris constants for CameraAnd_089 and CameraAnd_090. */
#define BH_CAM_RENDER_DETACH_VY             0x14
#define BH_CAM_RENDER_SCENE_RANGE           0x190
#define BH_CAM_RENDER_SCENE_SCALE_BITS      0x3CA3D70A
#define BH_CAM_RENDER_FALL_ROLL_STEP        0x96
#define BH_CAM_RENDER_FALL_PITCH_STEP       0x20
#define BH_CAM_RENDER_FALL_BURST_MOD        3
#define BH_CAM_RENDER_FALL_BURST_BASE       3
#define BH_CAM_RENDER_FALL_XZ_MOD           128
#define BH_CAM_RENDER_FALL_XZ_BIAS          0x40
#define BH_CAM_RENDER_FALL_Y_MOD            64
#define BH_CAM_RENDER_FALL_Y_BIAS           0x20
#define BH_CAM_RENDER_FALL_WATER_TICKS      2
#define BH_CAM_RENDER_FALL_SPLASH_RAD       0xFF
#define BH_CAM_RENDER_FALL_BLAST_MULT       3
#define BH_CAM_RENDER_FALL_END_TIMER        4

/* Union bridging 32-bit guest virtual addresses and opaque host pointers without casts. */
typedef union BhCamRenderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCamRenderAddrConv;

/* 0x50-byte dynamic actor runtime slot in gBhState_0007. */
typedef struct BhCamRenderActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing heading angle */
    s16 slot_08;                /* 0x08: Reserved orientation halfword */
    s16 roll;                   /* 0x0A: Roll angle */
    s16 part_root;              /* 0x0C: Root index in gArenaWork_0002 */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 pitch;                  /* 0x10: Pitch angle */
    s16 speed;                  /* 0x12: Forward speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate target fields */
    u8 type_id;                 /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1B;                 /* 0x1B: Reserved alignment byte */
    u8 data_1C[4];              /* 0x1C..0x1F: Health and cooldown fields */
    u32 flags;                  /* 0x20: Actor state and behavior bitmask */
    u8 slot_24;                 /* 0x24: Reserved state byte */
    u8 parent_idx;              /* 0x25: Linked parent actor slot index */
    u8 effect_state;            /* 0x26: Particle spawn / child counter byte */
    u8 data_27[5];              /* 0x27..0x2B: Intermediate navigation bytes */
    s16 state_timer;            /* 0x2C: Sequence countdown timer */
    u8 data_2E[8];              /* 0x2E..0x35: Intermediate runtime bytes */
    u8 anim_step;               /* 0x36: Sequence animation step index */
    u8 slot_37;                 /* 0x37: Reserved runtime byte */
    s16 slope_or_burst_timer;   /* 0x38: Terrain slope angle or debris burst timer */
    s16 sub_timer;              /* 0x3A: Sub-phase / water impact countdown */
    u8 attached_id_3C;          /* 0x3C: Attached effect/player handle */
    u8 data_3D[10];             /* 0x3D..0x46: Intermediate runtime bytes */
    u8 status_47;               /* 0x47: Grounded / contact status bitmask */
    u8 data_48[8];              /* 0x48..0x4F: Trailing actor fields */
} BhCamRenderActorSlot;

/* 0x5C-byte dynamic vehicle slot in gBhState_0011. */
typedef struct BhCamRenderVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[0x14];           /* 0x06..0x19: Orientation and status fields */
    u8 type_id;                 /* 0x1A: Vehicle archetype ID (0 when inactive) */
    u8 data_1B[0x41];           /* 0x1B..0x5B: Remaining vehicle slot fields */
} BhCamRenderVehicleSlot;

/* 0x10-byte articulated part node in gArenaWork_0002 (gArenaWork_0005 at +0x0C). */
typedef struct BhCamRenderPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u8 data_06[4];              /* 0x06..0x09: Intermediate rotation fields */
    u16 rot_z;                  /* 0x0A: Joint roll/Z rotation */
    s8 child_idx;               /* 0x0C: Child part index (-1 when detached/none) */
    u8 data_0D[3];              /* 0x0D..0x0F: Sibling index and flags */
} BhCamRenderPartNode;

/* 0x68-byte actor archetype record in gArenaWork_0010 (gArenaWork_0011 at +0x0C). */
typedef struct BhCamRenderActorType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 effect_scale_0C;        /* 0x0C: Destruction / blast scale parameter */
    u8 data_0E[0x5A];           /* 0x0E..0x67: Remaining archetype fields */
} BhCamRenderActorType;

/* 3-byte RGB color triplet entry in gGameData_0009. */
typedef struct BhCamRenderRgbColor {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhCamRenderRgbColor;

#endif /* RENDER_CAMERA_AND_PROJECTION_RENDER_H */
