#ifndef ERAS_ERA_COMET_HANDLERS_H
#define ERAS_ERA_COMET_HANDLERS_H

#include "common.h"
#include "types/bh_structs.h"

/* Actor table masks, flags, and state values for Comet era handlers. */
#define BH_COMET_ACTOR_INVALID             0xFFU
#define BH_COMET_ACTOR_TYPE_SPECIAL        0x12U
#define BH_COMET_FLAG_TARGET_LOCKED        0x00001000U
#define BH_COMET_FLAG_BUSY_MASK            0x0005E000U
#define BH_COMET_FLAG_LEAP_PENDING         0x00400000U
#define BH_COMET_FLAG_SPAWN_INIT           0x08000100U
#define BH_COMET_FLAG_TELEPORTING          0x20000000U
#define BH_COMET_FLAG_TELEPORT_CLEAR_MASK  0xDFBFFFFFU
#define BH_COMET_FLAG_BOSS_ACTIVE          0x40000000U

/* Comet intro/boss sequence frame milestones in gArenaWork_0020. */
enum BhCometSequenceFrame {
    BH_COMET_SEQ_START              = 0x00,
    BH_COMET_SEQ_BA_SPAWN           = 0x39,
    BH_COMET_SEQ_SET_STATE_3        = 0x50,
    BH_COMET_SEQ_PREPARE_BEAM       = 0x5A,
    BH_COMET_SEQ_HIDE_PREPARE_BEAM  = 0x8C,
    BH_COMET_SEQ_START_CHARGE       = 0xAA,
    BH_COMET_SEQ_BEAM_ACTIVE        = 0xAB,
    BH_COMET_SEQ_SPAWN_SUB_ACTOR    = 0xC7,
    BH_COMET_SEQ_FIRE_BEAM          = 0xC9
};

/* Actor state_24 values written during Comet sequences. */
enum BhCometActorState {
    BH_COMET_STATE_INTRO_INIT  = 2,
    BH_COMET_STATE_INTRO_READY = 3,
    BH_COMET_STATE_BA_ACTIVE   = 5
};

/* Beam, particle, explosion, and audio constants for Comet_Task_072..074. */
#define BH_COMET_BEAM_SCALE_INIT       0x19
#define BH_COMET_BEAM_SCALE_STEP       0x10
#define BH_COMET_BEAM_SCALE_DECAY      4
#define BH_COMET_BEAM_SCALE_MAX        0x100
#define BH_COMET_BEAM_SCALE_LIMIT      0x101
#define BH_COMET_BEAM_WIDTH_UNIT       0xC8
#define BH_COMET_BEAM_PREPARE_Y_OFFSET 0x32
#define BH_COMET_BEAM_CHARGE_BASE      0x1E
#define BH_COMET_BEAM_CHARGE_BIAS      0x37
#define BH_COMET_BEAM_CHARGE_Y_MULT    0xBE
#define BH_COMET_BEAM_Y_FIXED_SCALE    0.00390625
#define BH_COMET_BEAM_COS_DIVISOR      30.0f
#define BH_COMET_BEAM_PARAM_00C8       0x00C8U
#define BH_COMET_BEAM_PARAM_C800       0xC800U
#define BH_COMET_BEAM_COLOR_ALPHA      0xFFU
#define BH_COMET_BEAM_LIFE             0x6EU
#define BH_COMET_SPARK_JITTER_MOD      15
#define BH_COMET_SPARK_JITTER_BIAS     0x1E
#define BH_COMET_SPARK_RAY_LEN         1000.0
#define BH_COMET_TRIG_SCALE            32768.0
#define BH_COMET_SFX_BEAM_CHARGE       0x0189
#define BH_COMET_SFX_BEAM_FIRE         0x018A
#define BH_COMET_SFX_PITCH_DEFAULT     (-1.0f)
#define BH_COMET_WAVE_BEAM_CHARGE      0x025F
#define BH_COMET_WAVE_BEAM_FIRE        0x0260
#define BH_COMET_COMMS_MSG_BEAM_DONE   0x00DDU
#define BH_COMET_INTRO_SPAWN_X         (-0x2AD8)

/* Arena boundary limits and turn headings for Comet_Task_078 and Comet_Task_079. */
#define BH_COMET_BOUND_MIN_X           (-0x2C00)
#define BH_COMET_BOUND_MAX_X           (-0x1EFF)
#define BH_COMET_BOUND_MIN_Z           (-0x0D00)
#define BH_COMET_BOUND_MAX_Z           0x0E01
#define BH_COMET_HEADING_EAST          0x4000
#define BH_COMET_HEADING_WEST          (-0x4000)
#define BH_COMET_HEADING_SOUTH         (-0x8000)
#define BH_COMET_HEADING_NORTH         0

/* Grid leap, terrain event, and explosion ring constants for Comet_Task_081 and Comet_Task_082. */
#define BH_COMET_CELL_CENTER_OFFSET    0x80
#define BH_COMET_TELEPORT_Y_OFFSET     (-0x8000)
#define BH_COMET_EVENT_KIND_TELEPORT   2U
#define BH_COMET_EVENT_DELAY_PRE       8
#define BH_COMET_EVENT_DELAY_POST      9
#define BH_COMET_LEAP_DIST_MIN         0x03E8
#define BH_COMET_LEAP_DIST_RANGE       500
#define BH_COMET_RING_SCALE_MULT       1.5
#define BH_COMET_RING_COLOR_R          0xC8U
#define BH_COMET_RING_COLOR_G          0xC8U
#define BH_COMET_RING_COLOR_B          0xDCU
#define BH_COMET_RING_KIND_DEPART      3U
#define BH_COMET_RING_KIND_ARRIVE      2U
#define BH_COMET_HIT_VAL_INIT          0xFF

/* Wheel rolling constants for Comet_Task_083. */
#define BH_COMET_SPEED_DIVISOR         32
#define BH_COMET_PI                    3.141592654
#define BH_COMET_ANGLE_FULL_F32        65536.0f
#define BH_COMET_ANGLE_FULL_F64        65536.0
#define BH_COMET_WHEEL_CIRC_LARGE      628.3185308
#define BH_COMET_WHEEL_CIRC_MEDIUM     402.123859712
#define BH_COMET_WHEEL_CIRC_SMALL      270.176968244
#define BH_COMET_WHEEL_COUNT_CHAIN     6

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* Function-pointer types for overlay hook registration and terrain event callbacks. */
typedef void (*BhCometVoidFn)(void);
typedef s8 (*BhCometRegisterHookFn)(BhCometVoidFn hook_fn);
typedef s32 (*BhCometUnregisterHookFn)(BhCometVoidFn hook_fn);
typedef void (*BhCometEventCallbackFn)(void *event_ptr);

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraCometHandlersBhCometActor {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
    s16 yaw;                     /* 0x06: Facing yaw angle */
    u8 slot_08[4];               /* 0x08..0x0B: Intermediate actor fields */
    s16 root_part_idx;           /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 aim_yaw;                 /* 0x0E: Target/aim yaw angle */
    s16 slot_10;                 /* 0x10..0x11: Unidentified halfword field */
    s16 speed;                   /* 0x12: Forward speed */
    u8 slot_14[6];               /* 0x14..0x19: Intermediate actor fields */
    u8 type_id;                  /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1B[5];               /* 0x1B..0x1F: Intermediate actor fields */
    u32 flags;                   /* 0x20: Actor state bitmask */
    u8 state_24;                 /* 0x24: Sequence/behavior substate byte */
    u8 parent_idx;               /* 0x25: Linked parent actor index */
    u8 slot_26[8];               /* 0x26..0x2D: Intermediate actor fields */
    s16 home_x;                  /* 0x2E: Saved origin X coordinate */
    s16 home_y;                  /* 0x30: Saved origin Y coordinate */
    s16 home_z;                  /* 0x32: Saved origin Z coordinate */
    u8 slot_34[6];               /* 0x34..0x39: Intermediate actor fields */
    s16 hit_val_3A;              /* 0x3A: Combat/countdown value set on teleport */
    u8 slot_3C[0x14];            /* 0x3C..0x4F: Trailing actor fields */
} EraCometHandlersBhCometActor;

/* 0x10-byte articulated part/wheel node entry in gArenaWork_0002. */
typedef struct EraCometHandlersBhCometPartNode {
    s16 pos_x;                   /* 0x00: Local X offset / half-track width */
    s16 pos_y;                   /* 0x02: Local Y offset */
    s16 pos_z;                   /* 0x04: Local Z offset */
    s16 rot_z;                   /* 0x06: Local Z rotation angle */
    s16 rot_x;                   /* 0x08: Local X rotation angle */
    u16 rot_y;                   /* 0x0A: Local Y/wheel roll rotation angle */
    s8 child_idx;                /* 0x0C: Child part index */
    s8 sibling_idx;              /* 0x0D: Sibling part index */
    u16 slot_0E;                 /* 0x0E: Alignment/trailing halfword */
} EraCometHandlersBhCometPartNode;

/* 0x68-byte actor archetype descriptor in gArenaWork_0010. */
typedef struct BhCometActorTypeInfo {
    u8 slot_00[0x0C];            /* 0x00..0x0B: Leading archetype fields */
    s16 explosion_scale;         /* 0x0C: Effect ring / explosion radius scale */
    u8 slot_0E[0x4A];            /* 0x0E..0x57: Intermediate archetype fields */
    s16 spawn_y_offset;          /* 0x58: Vertical offset above terrain on leap */
    u8 slot_5A[0x0E];            /* 0x5A..0x67: Trailing archetype fields */
} BhCometActorTypeInfo;

/* World position header of the active player/vehicle record pointed to by gBhState_0019. */
typedef struct BhCometPlayerEntity {
    s16 pos_x;                   /* 0x00: World X coordinate */
    s16 pos_y;                   /* 0x02: World Y coordinate */
    s16 pos_z;                   /* 0x04: World Z coordinate */
} BhCometPlayerEntity;

/* 16-byte deferred terrain event passed to TerrainCollision_044. */
typedef struct BhCometTerrainEvent {
    u8 kind;                     /* 0x00: Event type identifier */
    s8 grid_x;                   /* 0x01: Target grid cell X */
    s8 grid_z;                   /* 0x02: Target grid cell Z */
    u8 slot_03;                  /* 0x03: Alignment byte */
    u32 trigger_tick;            /* 0x04: Scheduled frame tick */
    u8 actor_index;              /* 0x08: Target actor index */
    u8 slot_09[3];               /* 0x09..0x0B: Alignment bytes */
    BhCometEventCallbackFn callback; /* 0x0C: Deferred event handler */
} BhCometTerrainEvent;

#endif /* ERAS_ERA_COMET_HANDLERS_H */
