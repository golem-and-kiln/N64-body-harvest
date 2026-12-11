#ifndef ERAS_ERA_JAVA_DISPATCH_H
#define ERAS_ERA_JAVA_DISPATCH_H

#include "common.h"

/* Structure strides for Java era actor, part, enemy definition, and table entries. */
#define BH_JAVA_ACTOR_STRIDE            0x50U
#define BH_JAVA_PART_STRIDE             0x10U
#define BH_JAVA_ENEMY_DEF_STRIDE        0x68U
#define BH_JAVA_TRACK_ENTRY_STRIDE      0x18U
#define BH_JAVA_ANIM_FRAME_STRIDE       0x10U
#define BH_JAVA_COLOR_RGB_STRIDE        3U

/* Actor state bitflags in BhJavaActor.flags (offset 0x20). */
#define BH_JAVA_FLAG_STOP_CHASE         0x00000010U
#define BH_JAVA_FLAG_SUBMERGED          0x00000100U
#define BH_JAVA_FLAG_ACTIVE_MASK        0x00000600U
#define BH_JAVA_FLAG_LOCK_HEIGHT        0x00001000U
#define BH_JAVA_FLAG_ATTACK_2000        0x00002000U
#define BH_JAVA_FLAG_SKIP_UPDATE        0x00004000U
#define BH_JAVA_FLAG_ARTICULATED        0x00008000U
#define BH_JAVA_FLAG_CLEAR_ATTACK_MASK  (BH_JAVA_FLAG_ATTACK_2000 | BH_JAVA_FLAG_ARTICULATED)
#define BH_JAVA_FLAG_INIT_DONE          0x00100000U
#define BH_JAVA_FLAG_AIRBORNE           0x40000000U
#define BH_JAVA_FLAG_HUD_ACTIVE         0x80000000U
#define BH_JAVA_BUILDING_QUERY_FLAG     ((s32)0x80000000U)

/* Track entry bitmasks and actor slot masks. */
#define BH_JAVA_SLOT_MASK_LOW6          0x3FU
#define BH_JAVA_SLOT_MASK_MID4          0x3CU
#define BH_JAVA_TRACK_SHIFT             12U
#define BH_JAVA_TRACK_BIT_ACTIVE        0x01U
#define BH_JAVA_TRACK_BIT_STOP_A        0x04U
#define BH_JAVA_TRACK_BIT_STOP_B        0x10U
#define BH_JAVA_GROUND_FLAG_STEP        0x01U

/* Fixed-point trig, math, distance, and task timing constants for Java era enemies. */
#define BH_JAVA_TRIG_SCALE              32768.0
#define BH_JAVA_QUARTER_TURN            0x4000
#define BH_JAVA_ANGLE_MASK              0xFFFFU
#define BH_JAVA_DEBRIS_RADIUS_SCALE     0.75
#define BH_JAVA_SCENE_SCALE_BITS        0x3D4CCCCD
#define BH_JAVA_WAVE_PULSE_SPEED        2.0f
#define BH_JAVA_DIST_SQ_HOME            0x57E40
#define BH_JAVA_TIMER_ARMED             0x7FFF
#define BH_JAVA_BLAST_DELAY_TICKS       0x4C
#define BH_JAVA_BLAST_RETRY_TICKS       0x4B
#define BH_JAVA_SPARK_PERIOD            25
#define BH_JAVA_SPIN_STEP_MIN           (-9)
#define BH_JAVA_SPIN_STEP_MAX           0x0A
#define BH_JAVA_SPIN_YAW_STEP           0xC8
#define BH_JAVA_PART_Y_OFFSET           (-166.0)
#define BH_JAVA_PART_X_OFFSET           0x17
#define BH_JAVA_ANIM_STEP_DRAW_LIMIT    4
#define BH_JAVA_ANIM_STEP_FIRE          3
#define BH_JAVA_ANIM_STEP_PLAY_LIMIT    5
#define BH_JAVA_HOVER_HEIGHT_DEFAULT    0x1C2
#define BH_JAVA_HOVER_HEIGHT_ATTACK     0x190
#define BH_JAVA_PROBE_COUNT             3
#define BH_JAVA_PROBE_SPACING           256.0
#define BH_JAVA_QUERY_INVALID           (-1)

/* Function pointer types for routines whose binary ABI returns s32 in $v0. */
typedef s32 (*BhJavaFireCheckFn)(u8 actor_id, s32 mode, s16 yaw_off, s16 pitch_off);
typedef s32 (*BhJavaGroundQueryFn)(s16 pos_x, s16 pos_z, s16 *out_y);

/* Union for converting a 32-bit guest address into a pointer without casts. */
typedef union BhJavaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhJavaAddrConv;

/* 0x50-byte actor table entry in gBhState_0007. */
typedef struct BhJavaActor {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    s16 roll_08;                /* 0x08: Bank/roll angle */
    s16 anim_yaw;               /* 0x0A: Auxiliary spinning angle */
    s16 part_index;             /* 0x0C: Root index in gArenaWork_0002 */
    s16 aim_yaw;                /* 0x0E: Secondary aim/body yaw angle */
    s16 vel_y;                  /* 0x10: Vertical velocity */
    s16 speed;                  /* 0x12: Forward speed (alias gBhState_0052) */
    s16 target_x;               /* 0x14: Home X coordinate or parity flag */
    s16 slot_16;                /* 0x16: Unidentified actor halfword */
    s16 target_z;               /* 0x18: Home Z coordinate */
    u8 type_id;                 /* 0x1A: Enemy definition index in gArenaWork_0010 */
    u8 slot_1b;                 /* 0x1B: Unidentified actor byte */
    s16 health;                 /* 0x1C: Actor hit points */
    s16 cooldown_1e;            /* 0x1E: Attack/action cooldown timer */
    u32 flags;                  /* 0x20: Actor state bitmask */
    u8 slot_24;                 /* 0x24: Unidentified actor byte */
    u8 slot_25;                 /* 0x25: Unidentified actor byte */
    u8 timer_26;                /* 0x26: Chase lock countdown timer */
    u8 slot_27;                 /* 0x27: Unidentified actor byte */
    u32 slot_28;                /* 0x28: Unidentified actor word */
    s16 timer_2c;               /* 0x2C: Primary task countdown timer */
    s16 slot_2e;                /* 0x2E: Unidentified actor halfword */
    s16 slot_30;                /* 0x30: Water-level descent threshold */
    s16 slot_32;                /* 0x32: Unidentified actor halfword */
    u16 slot_34;                /* 0x34: Unidentified actor halfword */
    u8 anim_step;               /* 0x36: Articulated attack animation step */
    u8 slot_37;                 /* 0x37: Unidentified actor byte */
    s16 spin_step;              /* 0x38: Signed angular spin step */
    s16 slot_3a;                /* 0x3A: Unidentified actor halfword */
    s16 slot_3c;                /* 0x3C: Unidentified actor halfword */
    u8 data_3e[9];              /* 0x3E..0x46: Unidentified actor bytes */
    u8 ground_flags_47;         /* 0x47: Ground/collision state bits */
    u8 data_48[4];              /* 0x48..0x4B: Unidentified actor bytes */
    s16 anim_4c;                /* 0x4C: Attack telegraph counter */
    s16 slot_4e;                /* 0x4E: Unidentified actor halfword */
} BhJavaActor;

/* Track-indexed view of BhJavaActor exposing byte 0x39 without endianness assumptions. */
typedef struct BhJavaTrackActor {
    u8 data_00[0x39];           /* 0x00..0x38: Preceding actor fields */
    u8 track_idx;               /* 0x39: Index into gBhState_0016 track table */
    u8 data_3a[0x16];           /* 0x3A..0x4F: Trailing actor fields */
} BhJavaTrackActor;

/* 0x10-byte articulated part entry in gArenaWork_0002. */
typedef struct BhJavaArenaPart {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    s16 rot_x;                  /* 0x06: Local X rotation */
    s16 rot_y;                  /* 0x08: Local Y rotation */
    u16 rot_z;                  /* 0x0A: Local Z rotation */
    u8 child_idx;               /* 0x0C: Child part index (alias gArenaWork_0005) */
    s8 next_idx;                /* 0x0D: Sibling part index */
    s16 state_0e;               /* 0x0E: Active animation flag (0 when idle) */
} BhJavaArenaPart;

/* 0x68-byte enemy definition entry in gArenaWork_0010. */
typedef struct BhJavaEnemyDef {
    u8 data_00[0x0C];           /* 0x00..0x0B: Unidentified enemy definition bytes */
    s16 radius_base;            /* 0x0C: Base explosion/effect radius (alias gArenaWork_0011) */
    u8 data_0e[0x12];           /* 0x0E..0x1F: Unidentified enemy definition bytes */
    s16 target_off_x;           /* 0x20: Cleared attack offset X */
    s16 target_off_y;           /* 0x22: Computed attack offset Y */
    s16 target_off_z;           /* 0x24: Computed attack offset Z */
    u8 data_26[0x32];           /* 0x26..0x57: Unidentified enemy definition bytes */
    s16 height_offset;          /* 0x58: Ground clearance offset */
    u8 data_5a[0x0E];           /* 0x5A..0x67: Trailing enemy definition bytes */
} BhJavaEnemyDef;

/* 0x18-byte track state entry in gBhState_0016. */
typedef struct BhJavaTrackEntry {
    u32 flags;                  /* 0x00: Track state bitflags */
    u8 data_04[0x14];           /* 0x04..0x17: Remaining track entry fields */
} BhJavaTrackEntry;

/* View of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhJavaPlayerTarget {
    s16 pos_x;                  /* 0x00: World X position */
    s16 pos_y;                  /* 0x02: World Y position */
    s16 pos_z;                  /* 0x04: World Z position */
} BhJavaPlayerTarget;

/* 3-byte RGB particle/effect color entry in gJavaData_0015. */
typedef struct BhJavaColorRgb {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhJavaColorRgb;

/* 0x10-byte articulated animation frame entry in gJavaData_0016. */
typedef struct BhJavaAnimFrame16 {
    u8 data_00[0x10];           /* 0x00..0x0F: Frame payload passed to WorldGrid_072 */
} BhJavaAnimFrame16;

#endif /* ERAS_ERA_JAVA_DISPATCH_H */
