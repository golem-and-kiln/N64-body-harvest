#ifndef ERAS_ERA_COMET_OPS_H
#define ERAS_ERA_COMET_OPS_H

#include "common.h"

/* Comet boss sequence phases for Comet_Task_028. */
typedef enum BhCometSeqPhase {
    BH_COMET_SEQ_PHASE_INIT       = 0,
    BH_COMET_SEQ_PHASE_DESCENT    = 1,
    BH_COMET_SEQ_PHASE_PRE_IMPACT = 2,
    BH_COMET_SEQ_PHASE_IMPACT     = 3,
    BH_COMET_SEQ_PHASE_TELEPORT   = 4,
    BH_COMET_SEQ_PHASE_RING_BURST = 5,
    BH_COMET_SEQ_PHASE_FINISH     = 6
} BhCometSeqPhase;

/* World objective stage thresholds checked in Comet_Task_029. */
typedef enum BhCometObjectiveStage {
    BH_COMET_OBJ_STAGE_1 = 1,
    BH_COMET_OBJ_STAGE_2 = 2,
    BH_COMET_OBJ_STAGE_3 = 3,
    BH_COMET_OBJ_STAGE_4 = 4,
    BH_COMET_OBJ_STAGE_5 = 5,
    BH_COMET_OBJ_STAGE_6 = 6
} BhCometObjectiveStage;

/* Actor state bitflags tested and updated by Comet era enemy/boss tasks (offset 0x20). */
#define BH_COMET_FLAG_BIT_04          0x00000010U
#define BH_COMET_FLAG_BIT_06          0x00000040U
#define BH_COMET_FLAG_BIT_08          0x00000100U
#define BH_COMET_FLAG_BIT_10          0x00000400U
#define BH_COMET_FLAG_BIT_11          0x00000800U
#define BH_COMET_FLAG_BIT_12          0x00001000U
#define BH_COMET_FLAG_BIT_13          0x00002000U
#define BH_COMET_FLAG_BIT_14          0x00004000U
#define BH_COMET_FLAG_BIT_15          0x00008000U
#define BH_COMET_FLAG_BIT_20          0x00100000U
#define BH_COMET_FLAG_BIT_30          0x40000000U
#define BH_COMET_FLAG_BIT_31          0x80000000U

#define BH_COMET_FLAG_CLEAR_20        0xFFEFFFFFU
#define BH_COMET_FLAG_CLEAR_COMBAT    0xFFFF7EBFU
#define BH_COMET_FLAG_MASK_12_14      (BH_COMET_FLAG_BIT_12 | BH_COMET_FLAG_BIT_14)
#define BH_COMET_FLAG_MASK_14_15      (BH_COMET_FLAG_BIT_14 | BH_COMET_FLAG_BIT_15)
#define BH_COMET_FLAG_MASK_COMBAT     (BH_COMET_FLAG_BIT_06 | BH_COMET_FLAG_BIT_12)
#define BH_COMET_FLAG_MASK_NEAR_CLR   (BH_COMET_FLAG_BIT_06 | BH_COMET_FLAG_BIT_11)
#define BH_COMET_FLAG_MASK_MID_CLR    (BH_COMET_FLAG_BIT_06 | BH_COMET_FLAG_BIT_08 | BH_COMET_FLAG_BIT_11)
#define BH_COMET_FLAG_MASK_RESET_35   (BH_COMET_FLAG_BIT_04 | BH_COMET_FLAG_BIT_06 | BH_COMET_FLAG_BIT_11)

/* Actor slot_47 byte bitmasks and invalid/sentinel values. */
#define BH_COMET_SLOT47_BIT_0         0x01U
#define BH_COMET_SLOT47_MASK_1_3      0x0EU
#define BH_COMET_SLOT47_BIT_3         0x08U
#define BH_COMET_SLOT_INVALID_U8      0xFFU
#define BH_COMET_INDEX_MASK_U8        0xFFU
#define BH_COMET_ANGLE_MASK_U16       0xFFFFU
#define BH_COMET_TRIG_SCALE           32768.0

/* Script/cutscene constants used by Comet_Task_024..029. */
#define BH_COMET_VEH_PHYSICS_156_ARG  0x86
#define BH_COMET_MUSIC_TRACK_COMET    9
#define BH_COMET_CUTSCENE_MODE_23     0x23
#define BH_COMET_ABORT_MASK           0x9000U
#define BH_COMET_ALPHA_Y_RESET        0x7D00
#define BH_COMET_PLAYER_PITCH_RESET   (-0x8000)
#define BH_COMET_PLAYER_YAW_FINAL     (-0x41E3)
#define BH_COMET_PLAYER_TARGET_X      25216.0f
#define BH_COMET_PLAYER_TARGET_Y      608.0f
#define BH_COMET_PLAYER_TARGET_Z      26782.0f
#define BH_COMET_HARVESTER_TARGET_Y   32000.0f
#define BH_COMET_FALL_ALT_INIT        500U
#define BH_COMET_FALL_SPEED_INIT      13.7f
#define BH_COMET_FALL_DECEL           0.2
#define BH_COMET_FALL_ALT_LIMIT       0x8001
#define BH_COMET_RING_COUNT           6
#define BH_COMET_RING_ANGLE_STEP      0x2AAA
#define BH_COMET_RING_RADIUS_STEP     0x14
#define BH_COMET_IMPACT_CENTER_X      0x6280
#define BH_COMET_IMPACT_CENTER_Y      0x27E
#define BH_COMET_IMPACT_CENTER_Z      0x6966
#define BH_COMET_IMPACT_PRE_Y         0x292
#define BH_COMET_TELEPORT_X_SHIFT     0x2710
#define BH_COMET_FLASH_ALPHA_MAX      0xFF
#define BH_COMET_FLASH_STEP_FAST      0x32
#define BH_COMET_FLASH_STEP_SEQ       0x33
#define BH_COMET_SFX_D7               0xD7
#define BH_COMET_HARV_133_PARAM       0x72
#define BH_COMET_GRID_SEQ_DONE        2

/* World bitmask indices cleared/tested in Comet_Task_025 and Comet_Task_029. */
#define BH_COMET_CLEAR_BIT_START      0x0A
#define BH_COMET_CLEAR_BIT_END        0x11
#define BH_COMET_OBJ4_BIT             0x1E
#define BH_COMET_OBJ5_BIT_0           0x2D
#define BH_COMET_OBJ5_BIT_1           0x2E
#define BH_COMET_OBJ5_BIT_2           0x2F
#define BH_COMET_OBJ5_BIT_3           0x30
#define BH_COMET_OBJ6_BIT             0x1F

/* Combat/AI thresholds and SFX IDs in Comet_Task_030..035. */
#define BH_COMET_QUARTER_TURN         0x4000
#define BH_COMET_ARC_HALF_WIDTH       0x2000
#define BH_COMET_TURRET_RANGE_MAX     0xA8C
#define BH_COMET_TURRET_PITCH_CLAMP   0x3000
#define BH_COMET_TURRET_PITCH_STEP    0x100
#define BH_COMET_TURRET_COOLDOWN_3    0x46
#define BH_COMET_TURRET_COOLDOWN_NORM 0x0C
#define BH_COMET_TURRET_COOLDOWN_IDLE 0x1F
#define BH_COMET_TURRET_BEAM_TICK     0x1E
#define BH_COMET_SFX_ENGINE_IDLE      0x266
#define BH_COMET_SFX_ENGINE_REV_LOW   0x267
#define BH_COMET_SFX_ENGINE_REV_HIGH  0x268
#define BH_COMET_TILT_STEP            0x200
#define BH_COMET_TILT_MIN             (-0x1F40)
#define BH_COMET_TILT_MAX             0x1388
#define BH_COMET_TILT_ACTIVE_MIN      (-0x200)
#define BH_COMET_TILT_ACTIVE_MAX      0x201
#define BH_COMET_DIST_FAR             0x4B1
#define BH_COMET_DIST_MID             0x385
#define BH_COMET_DIST_CLOSE           0x1F5
#define BH_COMET_DIST_FIRE_MAX        0x7D0

/* Function-pointer adapters for callees whose bh_prototypes.h stubs omit arguments. */
typedef void (*BhCometVoidFn)(void);
typedef void (*BhCometStartCutsceneFn)(BhCometVoidFn callback, s16 mode, s32 flag);
typedef s8 (*BhCometRegisterHookFn)(BhCometVoidFn hook_fn);
typedef s32 (*BhCometUnregisterHookFn)(BhCometVoidFn hook_fn);
typedef s32 (*BhCometBitmaskTestFn)(s32 high_word, s32 bit_index);

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhCometAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCometAddrConv;

/* 0x50-byte actor slot entry at gBhState_0007. */
typedef struct EraCometOpsBhCometActor {
    s16 pos_x;          /* 0x00: World X position */
    s16 pos_y;          /* 0x02: World Y position */
    s16 pos_z;          /* 0x04: World Z position */
    s16 yaw;            /* 0x06: World yaw angle */
    s16 slot_08;        /* 0x08: Lateral/turn state checked against zero */
    s16 slot_0A;        /* 0x0A: Pitch/tilt response value */
    s16 root_part_idx;  /* 0x0C: Root index into gArenaWork_0002 part table */
    s16 base_yaw;       /* 0x0E: Target/base yaw passed to WorldGrid_060 */
    s16 slot_10;        /* 0x10: Cleared when grounded */
    s16 speed_12;       /* 0x12: Signed forward speed */
    u8 data_14[6];      /* 0x14..0x19: Remaining position/state bytes */
    u8 aux_idx;         /* 0x1A: Index into 0x68-byte gArenaWork_0010 table */
    u8 slot_1B;         /* 0x1B: Reserved actor byte */
    s16 slot_1C;        /* 0x1C: Damage/health metric compared against aux slot_3A / 4 */
    s16 cooldown;       /* 0x1E: Frame countdown timer */
    u32 flags;          /* 0x20: Actor state bitmask */
    u8 data_24[2];      /* 0x24..0x25: Actor state bytes */
    u8 timer_26;        /* 0x26: AI phase countdown timer */
    u8 data_27[3];      /* 0x27..0x29: Actor bytes */
    s16 slot_2A;        /* 0x2A: Reserved angle/state slot */
    s16 age_counter;    /* 0x2C: Previous speed / recoil / countdown counter */
    u8 data_2E[8];      /* 0x2E..0x35: Actor bytes */
    u8 anim_step;       /* 0x36: Sequence step index */
    u8 slot_37;         /* 0x37: Reserved actor byte */
    u8 data_38[4];      /* 0x38..0x3B: Actor bytes */
    s8 phase_timer;     /* 0x3C: Stun/ground contact frame counter */
    s8 init_flag;       /* 0x3D: Burst/attack timer or counter */
    u8 data_3E[9];      /* 0x3E..0x46: Actor bytes */
    u8 slot_47;         /* 0x47: Contact/status bitfield */
    u8 data_48[8];      /* 0x48..0x4F: Trailing actor bytes */
} EraCometOpsBhCometActor;

/* 0x10-byte articulated part entry at gArenaWork_0002. */
typedef struct EraCometOpsBhCometPart {
    s16 pos_x;          /* 0x00: Local X offset */
    s16 pos_y;          /* 0x02: Local Y offset */
    s16 pos_z;          /* 0x04: Local Z offset */
    u16 yaw_06;         /* 0x06: Joint yaw angle */
    u16 rot_08;         /* 0x08: Secondary joint angle */
    u16 yaw_0A;         /* 0x0A: Joint rotation angle */
    s8 child_c;         /* 0x0C: Linked child part index C */
    s8 child_d;         /* 0x0D: Linked child part index D */
    s16 state_0E;       /* 0x0E: Part state flag */
} EraCometOpsBhCometPart;

/* 0x68-byte auxiliary actor definition entry at gArenaWork_0010. */
typedef struct BhCometAuxWork {
    u8 data_00[0x0C];   /* 0x00..0x0B: Leading aux bytes */
    s16 slot_0C;        /* 0x0C: Base score/debris scale (alias gArenaWork_0011) */
    u8 data_0E[0x2C];   /* 0x0E..0x39: Aux fields */
    u16 slot_3A;        /* 0x3A: Max value / 4 smoke threshold */
    u8 data_3C[2];      /* 0x3C..0x3D: Aux bytes */
    s16 slot_3E;        /* 0x3E: Acceleration/deceleration step */
    s16 slot_40;        /* 0x40: Top speed / scale parameter */
    u8 data_42[0x16];   /* 0x42..0x57: Aux fields */
    s16 slot_58;        /* 0x58: Ground clearance offset */
    u8 data_5A[0x0E];   /* 0x5A..0x67: Trailing aux bytes */
} BhCometAuxWork;

/* 0x18-byte building/prop table entry at gBhState_0015. */
typedef struct BhCometBuilding {
    s16 pos_x;          /* 0x00: World X position (gBhState_0015) */
    s16 pos_y;          /* 0x02: World Y position (gBhState_0034) */
    s16 pos_z;          /* 0x04: World Z position (gBhState_0035) */
    u8 data_06[0x12];   /* 0x06..0x17: Remaining building fields */
} BhCometBuilding;

/* View of the active player/vehicle record referenced by gBhState_0019. */
typedef struct EraCometOpsBhCometPlayer {
    s16 pos_x;          /* 0x00: World X position */
    s16 pos_y;          /* 0x02: World Y position */
    s16 pos_z;          /* 0x04: World Z position */
    s16 yaw;            /* 0x06: Facing yaw */
    u8 data_08[6];      /* 0x08..0x0D: Intermediate fields */
    s16 angle_0E;       /* 0x0E: Orientation angle */
    u8 data_10[0x20];   /* 0x10..0x2F: Intermediate fields */
    f32 vel_x;          /* 0x30: Linear velocity X */
    f32 vel_y;          /* 0x34: Linear velocity Y */
    f32 vel_z;          /* 0x38: Linear velocity Z */
} EraCometOpsBhCometPlayer;

/* View of the camera/world orientation record referenced by gGameData_0007. */
typedef struct BhCometCameraState {
    u8 data_00[6];      /* 0x00..0x05: Leading camera bytes */
    s16 yaw_06;         /* 0x06: Camera yaw */
    u8 data_08[2];      /* 0x08..0x09: Intermediate bytes */
    s16 slot_0A;        /* 0x0A: Reset on teleport */
} BhCometCameraState;

/* Sequence phase and frame timer pair at gArenaWork_0007. */
typedef struct BhCometSeqState {
    s16 phase;          /* 0x00: Active phase index */
    s16 timer;          /* 0x02: Frame counter within phase */
} BhCometSeqState;

/* Effect slot pair stored at gArenaWork_0028 (followed by gArenaWork_0029). */
typedef struct BhCometEffectSlots {
    u8 slot_00;         /* 0x00: First effect handle */
    u8 slot_01;         /* 0x01: Second effect handle */
} BhCometEffectSlots;

/* 12-byte debris color ramp table passed to DestructiblesAnd_036. */
typedef struct BhCometDebrisPalette {
    u8 data[12];        /* 0x00..0x0B: Packed RGB ramp entries */
} BhCometDebrisPalette;

#endif /* ERAS_ERA_COMET_OPS_H */
