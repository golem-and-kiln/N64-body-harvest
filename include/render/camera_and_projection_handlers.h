#ifndef RENDER_CAMERA_AND_PROJECTION_HANDLERS_H
#define RENDER_CAMERA_AND_PROJECTION_HANDLERS_H

#include "common.h"

/* Actor, wave, explosion, and articulated-part death/impact constants. */
#define BH_CAM_HND_INVALID_IDX          0xFFU
#define BH_CAM_HND_PART_NONE            (-1)
#define BH_CAM_HND_HUD_NONE             (-3)
#define BH_CAM_HND_ACTOR_MASK           0xFFU
#define BH_CAM_HND_ERA_COMET            5
#define BH_CAM_HND_TYPE_SPECIAL_A       0x0AU
#define BH_CAM_HND_TYPE_PARENT_1A       0x1AU
#define BH_CAM_HND_TRIG_SCALE_D         32768.0
#define BH_CAM_HND_RADIUS_MULT_D        1.5
#define BH_CAM_HND_VEL_SCALE_D          5.0
#define BH_CAM_HND_SPLIT_VEL_D          6.0
#define BH_CAM_HND_SMOKE_DIR_SCALE_F    127.0f
#define BH_CAM_HND_ANGLE_QUARTER        0x4000
#define BH_CAM_HND_ANGLE_HALF           0x8000
#define BH_CAM_HND_YAW_SPIN_STEP        0x5FA
#define BH_CAM_HND_TILT_MAX             0x0FA0
#define BH_CAM_HND_TILT_STEP            0x64
#define BH_CAM_HND_PARENT_RESET_TIMER   0x96
#define BH_CAM_HND_DESTRUCT_RADIUS_DEF  0x28U
#define BH_CAM_HND_TIMER_ONE            1
#define BH_CAM_HND_TIMER_DETACH_MIN     2
#define BH_CAM_HND_TIMER_DROP_STAGE     0x10
#define BH_CAM_HND_TIMER_SPEED_STAGE    0x1E
#define BH_CAM_HND_TIMER_FALL_MIN       0x1F
#define BH_CAM_HND_TIMER_EXPLODE_DELAY  0x3C
#define BH_CAM_HND_TIMER_FALL_START     0x50
#define BH_CAM_HND_TIMER_SPLIT_START    0x5A
#define BH_CAM_HND_TIMER_BOSS_IDLE      0x7D00
#define BH_CAM_HND_TIMER_BOSS_TRIGGER   0x7CCE
#define BH_CAM_HND_TIMER_LONG_WAIT      0x7FFF

/* Actor status flags (BhCamHndActor.flags_20) and state bits (state_47). */
#define BH_CAM_HND_FLAG_CLEAR_40        0x00000040U
#define BH_CAM_HND_FLAG_GROUP_ID_MASK   0x00000007U
#define BH_CAM_HND_FLAG_ACTIVE_MASK     0x00000600U
#define BH_CAM_HND_FLAG_SKIP_HUD_1000   0x00001000U
#define BH_CAM_HND_FLAG_TRIGGER_4000    0x00004000U
#define BH_CAM_HND_FLAG_ALERT_8000      0x00008000U
#define BH_CAM_HND_FLAG_HARVESTER_CALL  0x00080000U
#define BH_CAM_HND_FLAG_DEAD_OR_DYING   0x00100000U
#define BH_CAM_HND_FLAG_SKIP_TIMER_200K 0x00200000U
#define BH_CAM_HND_FLAG_FALLING         0x40000000U

#define BH_CAM_HND_STATE_GROUND_HIT     0x01U
#define BH_CAM_HND_STATE_PLAYER_HIT     0x08U

/* Wave / animation state codes passed to WaveAnd_062. */
typedef enum BhCamHndWaveOp {
    BH_CAM_HND_WAVE_OP_0D = 0x0D,
    BH_CAM_HND_WAVE_OP_0F = 0x0F,
    BH_CAM_HND_WAVE_OP_10 = 0x10,
    BH_CAM_HND_WAVE_OP_12 = 0x12,
    BH_CAM_HND_WAVE_OP_1F = 0x1F,
    BH_CAM_HND_WAVE_OP_BOSS = 0x26C
} BhCamHndWaveOp;

/* Typed function-pointer adapters for helpers whose binary signatures differ from bh_prototypes.h. */
typedef void (*BhCamHndWorldGridUpdateFn)(u8 actor_idx);
typedef void *(*BhCamHndResolvePartFn)(u8 actor_idx, s16 part_idx);
typedef s16 (*BhCamHndSpawnDestructFn)(s16 pos_x, s16 pos_y, s16 pos_z, u16 radius, u8 kind);

/* Union converting 32-bit guest pointers stored in u32 globals into host pointers without casts. */
typedef union BhCamHndAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCamHndAddrConv;

/* 0x50-byte actor runtime slot anchored at gBhState_0007. */
typedef struct BhCamHndActor {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing yaw angle */
    s16 pitch_08;               /* 0x08: Pitch angle */
    s16 tilt_0A;                /* 0x0A: Roll / tilt angle */
    s16 part_root;              /* 0x0C: Root articulated part index in gArenaWork_0002 */
    s16 move_yaw;               /* 0x0E: Movement / spin yaw angle */
    s16 pitch_10;               /* 0x10: Vertical pitch velocity / offset */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate navigation fields */
    u8 type_id;                 /* 0x1A: Actor archetype index into gArenaWork_0010 */
    u8 sub_actor_1B;            /* 0x1B: First linked child grid actor index, or 0xFF */
    s16 health_1C;              /* 0x1C: Remaining hit points / link counter */
    u8 sub_actor_1E;            /* 0x1E: Second linked child grid actor index, or 0xFF */
    u8 slot_1F;                 /* 0x1F: Reserved alignment byte */
    u32 flags_20;               /* 0x20: Actor status and death-sequence flags */
    u8 count_24;                /* 0x24: Child / debris burst counter */
    u8 parent_idx;              /* 0x25: Linked parent actor slot index, or 0xFF */
    u8 stage_26;                /* 0x26: Sub-stage / damage lookup index */
    u8 data_27[3];              /* 0x27..0x29: Intermediate runtime bytes */
    s16 desired_yaw_2A;         /* 0x2A: Target reverse yaw angle */
    s16 timer_2C;               /* 0x2C: Sequence countdown timer */
    u8 data_2E[10];             /* 0x2E..0x37: Intermediate runtime fields */
    s16 hud_handle_38;          /* 0x38: Attached HUD marker handle, or -1 / -3 */
    u8 data_3A[0x0D];           /* 0x3A..0x46: Intermediate runtime fields */
    u8 state_47;                /* 0x47: Impact and player-damage behavior flags */
    u8 data_48[8];              /* 0x48..0x4F: Trailing actor runtime bytes */
} BhCamHndActor;

/* 0x10-byte articulated part entry anchored at gArenaWork_0002 (gArenaWork_0005 at +0x0C). */
typedef struct BhCamHndPart {
    s16 offset_x;               /* 0x00: Local X offset */
    s16 offset_y;               /* 0x02: Local Y offset */
    s16 offset_z;               /* 0x04: Local Z offset */
    u8 data_06[6];              /* 0x06..0x0B: Intermediate part transform fields */
    s8 child_idx;               /* 0x0C: Primary child part index (gArenaWork_0005) */
    s8 sibling_idx;             /* 0x0D: Next sibling part index, or -1 */
    s16 active_flag;            /* 0x0E: Active animation flag */
} BhCamHndPart;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010 (gArenaWork_0011 at +0x0C). */
typedef struct BhCamHndActorType {
    u8 data_00[0x0C];           /* 0x00..0x0B: Leading archetype fields */
    s16 radius_0C;              /* 0x0C: Blast / debris radius (gArenaWork_0011) */
    u8 data_0E[0x5A];           /* 0x0E..0x67: Remaining archetype fields */
} BhCamHndActorType;

/* 0x18-byte damage table entry anchored at gGameData_0358. */
typedef struct BhCamHndDamageEntry {
    s16 amount;                 /* 0x00: Damage value passed to WeaponsAnd_053 */
    u8 data_02[0x16];           /* 0x02..0x17: Remaining table fields */
} BhCamHndDamageEntry;

/* 3-byte RGB color triplet anchored at gGameData_0009. */
typedef struct BhCamHndRgbColor {
    u8 r;                       /* 0x00: Red channel */
    u8 g;                       /* 0x01: Green channel */
    u8 b;                       /* 0x02: Blue channel */
} BhCamHndRgbColor;

#endif /* RENDER_CAMERA_AND_PROJECTION_HANDLERS_H */
