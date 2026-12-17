#ifndef WORLD_BUILDINGS_AND_DOORS_HELPERS_H
#define WORLD_BUILDINGS_AND_DOORS_HELPERS_H

#include "common.h"

/* Actor slot sentinels and archetype identifiers. */
#define BH_BLD_ACTOR_NONE               0xFFU
#define BH_BLD_TARGET_PLAYER            0x100
#define BH_BLD_ACTOR_TYPE_PLAYER        0U
#define BH_BLD_ACTOR_TYPE_HUMAN         1U
#define BH_BLD_ACTOR_TYPE_HARVESTER     0x19U

/* Actor status bitflags stored in BhBldActorSlot.flags (offset 0x20). */
#define BH_BLD_FLAG_PLAYER_NO_GRAB      0x0080U
#define BH_BLD_FLAG_COLLISION_100       0x00000100U
#define BH_BLD_FLAG_ACTIVE_MASK         0x00000600U
#define BH_BLD_FLAG_CARRIED             0x00001000U
#define BH_BLD_FLAG_ABDUCTING           0x00002000U
#define BH_BLD_FLAG_BEAM_HOLD           0x00004000U
#define BH_BLD_FLAG_HARVESTER_BUSY      0x00008000U
#define BH_BLD_FLAG_ALL_TRANSIT         0x0000F000U
#define BH_BLD_FLAG_DESTROYED           0x00100000U
#define BH_BLD_FLAG_DEAD_OR_GONE        0x00300000U
#define BH_BLD_FLAG_HARVESTER_LOCK      0x00308000U
#define BH_BLD_FLAG_LOCKED_08000000     0x08000000U
#define BH_BLD_FLAG_BLOCKED_MASK        0x08000100U
#define BH_BLD_FLAG_INACTIVE_40000000   0x40000000U
#define BH_BLD_FLAG_TRIGGER_80000000    0x80000000U

/* Global, building, and auxiliary bitmasks. */
#define BH_BLD_GLOBAL_FLAG_NO_ABDUCT    0x0002
#define BH_BLD_SLOT_MASK_1C             0x1CU
#define BH_BLD_SLOT_MASK_1F             0x1FU
#define BH_BLD_AUX_FLAG_CAM_TRACK       0x08U
#define BH_BLD_BUILDING_FLAG_OPEN       0x1000U

/* Capture and behavior states stored in BhBldActorSlot.action_state (offset 0x24). */
#define BH_BLD_STATE_IDLE_1             1U
#define BH_BLD_STATE_CAPTURED_3         3U
#define BH_BLD_STATE_CAPTURED_4         4U
#define BH_BLD_STATE_ACTIVE_MIN         5
#define BH_BLD_STATE_ACTIVE_MAX         0x0F
#define BH_BLD_STATE_SPEC_B             0x0BU
#define BH_BLD_STATE_SPEC_C             0x0CU
#define BH_BLD_STATE_SPEC_14            0x14U
#define BH_BLD_STATE_CAPTURED_1D        0x1DU

/* Abduction timing, movement, audio, and particle constants. */
#define BH_BLD_ABDUCT_ACTIVE            1
#define BH_BLD_CAPTURE_SPEED_96         0x60
#define BH_BLD_IDLE_SPEED_224           0xE0
#define BH_BLD_BASE_COOLDOWN            0x4B0
#define BH_BLD_SPEED_FACTOR_SCALE       5
#define BH_BLD_BEAM_Z_OFFSET            (-0x32)
#define BH_BLD_BEAM_DURATION_FRAMES     0x10
#define BH_BLD_BEAM_FADE_DENOM          15
#define BH_BLD_BEAM_FADE_SHIFT          6
#define BH_BLD_FADE_DURATION            0x3C
#define BH_BLD_STEP_TICKS_FAST          4
#define BH_BLD_STEP_TICKS_NORMAL        1
#define BH_BLD_MOVE_DIST_SHIFT          4
#define BH_BLD_TILE_SHIFT_BITS          8
#define BH_BLD_CARRY_TIMER_DEFAULT      0x1E
#define BH_BLD_POST_DROP_COOLDOWN       0x32
#define BH_BLD_LOCK_TIMER_TICKS         0xC8
#define BH_BLD_MAX_PHASE_COUNT          4U
#define BH_BLD_SFX_RELEASE_2            2
#define BH_BLD_SFX_ALERT_B              0x0B
#define BH_BLD_SFX_CAPTURE_194          0x194
#define BH_BLD_SFX_CAPTURE_263          0x263
#define BH_BLD_SFX_CAPTURE_274          0x274
#define BH_BLD_DEBRIS_RADIUS            0xC8
#define BH_BLD_SPARK_COUNT              0x1E
#define BH_BLD_SPARK_TYPE               4
#define BH_BLD_SPARK_LIFE               0x14
#define BH_BLD_SPARK_RAND_MOD           120
#define BH_BLD_SPARK_RAND_BIAS          0x3C
#define BH_BLD_SPARK_VEL_Y              0x7F
#define BH_BLD_SPARK_GRAVITY_BASE       0x28
#define BH_BLD_SPARK_GRAVITY_MOD        90
#define BH_BLD_SPARK_COLOR_FF           0xFFU
#define BH_BLD_GRID_CMD_MODE            2U
#define BH_BLD_GRID_CMD_COUNT           3

/* Union for converting 32-bit guest addresses into host pointers without casts. */
typedef union BhBldPtrConv {
    uintptr_t addr;
    void *ptr;
} BhBldPtrConv;

/* Active player/vehicle dynamic entity slice referenced by gBhState_0019. */
typedef struct BhBldPlayerEntity {
    u8 data_00[0x1A];               /* 0x00..0x19: Leading entity coordinates and state */
    u8 type_id;                     /* 0x1A: Active entity type (0 = player on foot) */
    u8 data_1B[0x05];               /* 0x1B..0x1F: Intermediate entity fields */
    u16 flags_20;                   /* 0x20: Active entity status flags */
} BhBldPlayerEntity;

/* 0x50-byte dynamic actor/character slot entry in gBhState_0007. */
typedef struct BhBldActorSlot {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    u8 data_06[0x08];               /* 0x06..0x0D: Facing and auxiliary orientation bytes */
    s16 pitch_0E;                   /* 0x0E: Orientation field passed to WorldGrid_060 */
    s16 slot_10;                    /* 0x10: Auxiliary actor halfword */
    s16 speed_12;                   /* 0x12: Active movement speed mirror */
    s16 target_x_14;                /* 0x14: Target anchor X coordinate */
    s16 slot_16;                    /* 0x16: Auxiliary actor halfword */
    s16 target_z_18;                /* 0x18: Target anchor Z coordinate */
    u8 type_id;                     /* 0x1A: Archetype index into gArenaWork_0817 table */
    u8 carrier_slot_1B;             /* 0x1B: Linked carrier or passenger slot index */
    s16 health;                     /* 0x1C: Current actor hit points */
    u8 child_slot_1E;               /* 0x1E: Attached actor slot index, or 0xFF */
    u8 slot_1F;                     /* 0x1F: Reserved byte */
    u32 flags;                      /* 0x20: Actor status and state bitflags */
    u8 action_state;                /* 0x24: Current behavior or capture state */
    u8 linked_slot;                 /* 0x25: Linked abductor/target slot, or 0xFF */
    u8 step_count_26;               /* 0x26: Abduction / phase counter */
    u8 data_27[0x05];               /* 0x27..0x2B: Intermediate state bytes */
    s16 cooldown_timer;             /* 0x2C: Abduction beam or action cooldown timer */
    u8 data_2E[0x08];               /* 0x2E..0x35: Intermediate actor fields */
    u8 state_36;                    /* 0x36: Sub-state byte cleared on release */
    u8 slot_37;                     /* 0x37: Reserved byte */
    s16 target_slot;                /* 0x38: Target actor index, or 0x100 for player */
    s16 timer_3A;                   /* 0x3A: Lockout or transition countdown timer */
    u8 data_3C[0x0B];               /* 0x3C..0x46: Intermediate actor fields */
    u8 aux_flags_47;                /* 0x47: Auxiliary flags (bit 3 triggers camera update) */
    s16 move_speed_48;              /* 0x48: Configured movement speed */
    u8 data_4A[0x06];               /* 0x4A..0x4F: Trailing actor fields */
} BhBldActorSlot;

/* 0x68-byte actor archetype tail slice anchored at gArenaWork_0817 (archetype +0x51). */
typedef struct BhBldArchetypeTail {
    u8 speed_factor;                /* 0x00: Cooldown scale factor (0x4B0 - speed_factor * 5) */
    u8 data_01[0x67];               /* 0x01..0x67: Remaining archetype bytes */
} BhBldArchetypeTail;

/* 0x18-byte building flags slice anchored at gBhState_0016 (building +0x08). */
typedef struct BhBldBuildingFlags {
    u32 flags;                      /* 0x00: Building state bitflags (bit 12 = open/passable) */
    u8 data_04[0x14];               /* 0x04..0x17: Remaining building entry bytes */
} BhBldBuildingFlags;

#endif /* WORLD_BUILDINGS_AND_DOORS_HELPERS_H */
