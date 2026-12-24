#ifndef ERAS_ERA_JAVA_HANDLERS_H
#define ERAS_ERA_JAVA_HANDLERS_H

#include "common.h"

/* Actor table mask and archetype constants for Java era handlers. */
#define BH_JAVA_ACTOR_INDEX_MASK        0xFFU

/* Actor flag bitmasks in BhJavaActor.flags and BhJavaGroupSlot.flags. */
#define BH_JAVA_FLAG_0010               0x00000010U
#define BH_JAVA_FLAG_0040               0x00000040U
#define BH_JAVA_FLAG_ACTIVE_MASK        0x00000600U
#define BH_JAVA_FLAG_1000               0x00001000U
#define BH_JAVA_FLAG_2000               0x00002000U
#define BH_JAVA_FLAG_3000               0x00003000U
#define BH_JAVA_FLAG_4000               0x00004000U
#define BH_JAVA_FLAG_5000               0x00005000U
#define BH_JAVA_FLAG_6000               0x00006000U
#define BH_JAVA_FLAG_8000               0x00008000U
#define BH_JAVA_FLAG_F000               0x0000F000U
#define BH_JAVA_FLAG_DISABLED_10000     0x00010000U
#define BH_JAVA_FLAG_INITIALIZED        0x00100000U
#define BH_JAVA_FLAG_00400000           0x00400000U
#define BH_JAVA_FLAG_04000000           0x04000000U
#define BH_JAVA_FLAG_08000000           0x08000000U
#define BH_JAVA_FLAG_AIRBORNE           0x40000000U

/* Status and player protection bitmasks. */
#define BH_JAVA_STATUS_01               0x01U
#define BH_JAVA_PLAYER_PROTECTED        0x0002U

/* Wave/SFX IDs passed to WaveAnd_062. */
#define BH_JAVA_WAVE_001C               0x001C
#define BH_JAVA_WAVE_00CF               0x00CF
#define BH_JAVA_WAVE_00D0               0x00D0
#define BH_JAVA_WAVE_00D1               0x00D1
#define BH_JAVA_WAVE_00D3               0x00D3
#define BH_JAVA_WAVE_00D4               0x00D4
#define BH_JAVA_WAVE_0259               0x0259
#define BH_JAVA_WAVE_025D               0x025D
#define BH_JAVA_WAVE_025E               0x025E
#define BH_JAVA_WAVE_0261               0x0261

/* Fixed-16 angle, math, and physics constants. */
#define BH_JAVA_FIXED16_SCALE           32768.0
#define BH_JAVA_ANGLE_QUARTER           0x4000U
#define BH_JAVA_ANGLE_DIFF_THRESHOLD    0x4001
#define BH_JAVA_FALL_ACCEL_STEP         24.0
#define BH_JAVA_WOBBLE_AMPLITUDE        512.0
#define BH_JAVA_WOBBLE_PHASE_SHIFT      11U
#define BH_JAVA_WOBBLE_COS_OFFSET       0x0CU
#define BH_JAVA_REAR_DEBRIS_RADIUS      70.0
#define BH_JAVA_ROLL_CLAMP_LIMIT        0x1388
#define BH_JAVA_ROLL_DECAY_STEP         0x80
#define BH_JAVA_TILT_SCALE_F32          5000.0f
#define BH_JAVA_SHOCKWAVE_DIST_SQ       0x225510
#define BH_JAVA_KNOCKBACK_ANGLE_DIV     549.3164f
#define BH_JAVA_KNOCKBACK_ANGLE_BIAS    8192.0f
#define BH_JAVA_KNOCKBACK_FORCE_DIV     2250000.0f
#define BH_JAVA_KNOCKBACK_FORCE_MULT    0x32
#define BH_JAVA_SHAKE_RANGE             2000
#define BH_JAVA_SHAKE_BIAS              0x03E8

/* WorldGrid_075 sequence milestone return codes. */
enum BhJavaGridStep {
    BH_JAVA_GRID_STEP_1 = 1,
    BH_JAVA_GRID_STEP_2 = 2,
    BH_JAVA_GRID_STEP_3 = 3,
    BH_JAVA_GRID_STEP_4 = 4,
    BH_JAVA_GRID_STEP_7 = 7
};

/* Union for converting a 32-bit guest entity address to a host pointer without casts. */
typedef union BhJavaAddrConv {
    uintptr_t addr;
    void *ptr;
} BhJavaAddrConv;

/* Typed function-pointer adapters for helpers whose binary signature differs in bh_prototypes.h. */
typedef s32 (*BhJavaAngleCheckFn)(u8 actor_idx, s16 part_idx, s32 angle_range);
typedef void (*BhJavaShockwaveFn)(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, s32 extra_arg);

/* Active player/vehicle work structure pointed to by gBhState_0019. */
typedef struct BhJavaPlayerView {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    u8 slot_06[0x1A];   /* 0x06..0x1F: Intermediate transform and physics fields */
    u16 flags;          /* 0x20: Player/vehicle status flags */
    s16 shake_x;        /* 0x22: Knockback angular velocity X */
    s16 shake_y;        /* 0x24: Knockback angular velocity Y */
    s16 shake_z;        /* 0x26: Knockback angular velocity Z */
} BhJavaPlayerView;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraJavaHandlersBhJavaActor {
    s16 pos_x;          /* 0x00: World X coordinate */
    s16 pos_y;          /* 0x02: World Y coordinate */
    s16 pos_z;          /* 0x04: World Z coordinate */
    s16 yaw;            /* 0x06: Facing yaw angle */
    s16 rot_x;          /* 0x08: Pitch angle */
    s16 rot_z;          /* 0x0A: Roll/tilt angle */
    s16 part_root;      /* 0x0C: Root index in gArenaWork_0002 */
    s16 aim_yaw;        /* 0x0E: Target/aim yaw angle */
    s16 vel_y;          /* 0x10: Vertical velocity / dive counter */
    s16 speed;          /* 0x12: Forward speed */
    s16 home_x;         /* 0x14: Anchor X coordinate */
    s16 home_y;         /* 0x16: Anchor Y coordinate */
    s16 home_z;         /* 0x18: Anchor Z coordinate */
    u8 type_id;         /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b;         /* 0x1B: Reserved subtype byte */
    s16 health;         /* 0x1C: Current hit points */
    s16 cooldown;       /* 0x1E: Action cooldown timer */
    u32 flags;          /* 0x20: Actor state bitmask */
    u8 slot_24;         /* 0x24: Reserved state byte */
    u8 parent_idx;      /* 0x25: Linked controller/parent slot index */
    u8 attack_counter;  /* 0x26: Attack step counter */
    u8 slot_27;         /* 0x27: Reserved runtime byte */
    s16 slot_28;        /* 0x28: Reserved runtime halfword */
    s16 locked_yaw;     /* 0x2A: Locked yaw snapshot */
    s16 state_timer;    /* 0x2C: Phase/sequence timer */
    u8 slot_2e[8];      /* 0x2E..0x35: Intermediate actor fields */
    u8 anim_step;       /* 0x36: Sequence animation step index */
    u8 slot_37;         /* 0x37: Reserved runtime byte */
    u8 slot_38[0x0F];   /* 0x38..0x46: Intermediate actor fields */
    u8 status_47;       /* 0x47: Behavior status bitmask */
    s16 prev_speed;     /* 0x48: Previous frame speed snapshot */
    u8 slot_4a[6];      /* 0x4A..0x4F: Trailing actor fields */
} EraJavaHandlersBhJavaActor;

/* 0x50-byte group controller slot view in gBhState_0007. */
typedef struct BhJavaGroupSlot {
    u8 sub_actors[4];   /* 0x00..0x03: Linked sub-actor slot indices */
    u8 slot_04[0x1C];   /* 0x04..0x1F: Intermediate slot fields */
    u32 flags;          /* 0x20: Shared controller state flags */
    u8 slot_24[8];      /* 0x24..0x2B: Intermediate slot fields */
    s16 state_timer;    /* 0x2C: Shared phase timer */
    u8 slot_2e[0x22];   /* 0x2E..0x4F: Trailing slot fields */
} BhJavaGroupSlot;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct BhJavaPart {
    s16 offset_x;       /* 0x00: Local X offset */
    s16 offset_y;       /* 0x02: Local Y offset */
    s16 offset_z;       /* 0x04: Local Z offset */
    u16 rot_06;         /* 0x06: Joint rotation A */
    u16 rot_08;         /* 0x08: Joint rotation B */
    s16 rot_0a;         /* 0x0A: Joint tilt/roll angle */
    s8 child_idx;       /* 0x0C: Primary child part index */
    s8 sibling_idx;     /* 0x0D: Sibling part index */
    u16 slot_0e;        /* 0x0E: Trailing halfword */
} BhJavaPart;

/* 0x68-byte actor archetype descriptor in gArenaWork_0010. */
typedef struct BhJavaActorType {
    u8 slot_00[0x20];   /* 0x00..0x1F: Leading archetype fields */
    s16 target_off_x;   /* 0x20: Transformed target offset X */
    s16 target_off_y;   /* 0x22: Transformed target offset Y */
    s16 target_off_z;   /* 0x24: Transformed target offset Z */
    u8 slot_26[0x0E];   /* 0x26..0x33: Intermediate archetype fields */
    s16 spread_x;       /* 0x34: Debris spawn box width X */
    s16 spread_z;       /* 0x36: Debris spawn box depth Z */
    s16 spread_y;       /* 0x38: Debris spawn box height Y */
    u8 slot_3a[4];      /* 0x3A..0x3D: Intermediate archetype fields */
    s16 speed_margin;   /* 0x3E: Speed deceleration margin */
    s16 max_speed;      /* 0x40: Maximum forward speed */
    u8 slot_42[0x16];   /* 0x42..0x57: Intermediate archetype fields */
    s16 hover_height;   /* 0x58: Base vertical offset above terrain */
    u8 slot_5a[0x0E];   /* 0x5A..0x67: Trailing archetype fields */
} BhJavaActorType;

/* 0x68-byte debris scale descriptor table at gArenaWork_0011 (+0x0C in archetype table). */
typedef struct BhJavaDebrisInfo {
    u16 debris_scale;   /* 0x00: Debris effect radius/scale */
    u8 slot_02[0x66];   /* 0x02..0x67: Remaining archetype entry bytes */
} BhJavaDebrisInfo;

/* 3-byte RGB color triplet entry in gGameData_0009. */
typedef struct BhJavaRgbColor {
    u8 r;               /* 0x00: Red channel */
    u8 g;               /* 0x01: Green channel */
    u8 b;               /* 0x02: Blue channel */
} BhJavaRgbColor;

#endif /* ERAS_ERA_JAVA_HANDLERS_H */
