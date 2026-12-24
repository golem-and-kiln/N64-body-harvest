#ifndef ERAS_ERA_GREECE_UPDATE_H
#define ERAS_ERA_GREECE_UPDATE_H

#include "common.h"

/* Actor state bitmasks in BhGreeceActor.flags. */
#define BH_GREECE_FLAG_ACTIVE_MASK          0x00000600U /* Active state mask checked before explosion spawn */
#define BH_GREECE_FLAG_BIT_1000             0x00001000U /* Primary limb/attack phase bit */
#define BH_GREECE_FLAG_BIT_4000             0x00004000U /* Secondary limb/attack phase bit */
#define BH_GREECE_FLAG_BIT_8000             0x00008000U /* Grandparent status bit set on limb detachment */
#define BH_GREECE_FLAG_INITIALIZED          0x00100000U /* Limb/sub-entity initialization complete bit */
#define BH_GREECE_FLAG_BIT_400000           0x00400000U /* Propagated parent/sibling state flag */

/* Collision status bit at BhGreeceActor.collision_flags (byte 0x47, bit 0x8000 of big-endian word at 0x45). */
#define BH_GREECE_COLLISION_FLAG_80         0x80U

/* Limb task constants, trigger ranges, and timer thresholds. */
#define BH_GREECE_PART_POS_Z_RESET          (-0x96)
#define BH_GREECE_ATTACK_CHANCE_MOD         100
#define BH_GREECE_RANGE_NEAR                0x0320
#define BH_GREECE_RANGE_FAR                 0x07D0
#define BH_GREECE_ANGLE_QUARTER             0x4000
#define BH_GREECE_WORLD_GRID_PERIOD         12U
#define BH_GREECE_SPARK_COLOR_MASK          3U
#define BH_GREECE_SPARK_RAND_RANGE          20
#define BH_GREECE_SPARK_RAND_BIAS           10
#define BH_GREECE_SPARK_SPEED_RANGE         30
#define BH_GREECE_SPARK_SPEED_BASE          0x50
#define BH_GREECE_SPARK_PARAM_8             8U
#define BH_GREECE_SPARK_LIFE_RANGE          10
#define BH_GREECE_SPARK_LIFE_BASE           0x0A
#define BH_GREECE_SPARK_SCALE_RANGE         55
#define BH_GREECE_SPARK_SCALE_BASE          0x23
#define BH_GREECE_SPARK_ALPHA               0xFFU
#define BH_GREECE_PHASE_TIMER_DETACH        2
#define BH_GREECE_PHASE_TIMER_READY         3
#define BH_GREECE_PHASE_TIMER_CAP           0xFA
#define BH_GREECE_PHASE_TIMER_INIT          0x32
#define BH_GREECE_PARENT_PHASE_INIT         0x3C
#define BH_GREECE_PARENT_TIMER_INIT         6
#define BH_GREECE_LIMB_DESTROY_COUNT_MIN    3
#define BH_GREECE_HUD_RADIUS                0x40
#define BH_GREECE_HUD_DURATION              0xC8U
#define BH_GREECE_DETACH_SFX_ID             0x11
#define BH_GREECE_BLAST_KIND                6U

/* Typed function-pointer adapter for CameraAnd_069 (bh_prototypes.h declares void, returns node ptr). */
typedef void *(*BhGreeceFindNodePtrFn)(u8 actor_idx, s16 part_idx);

/* Union for converting a 32-bit guest virtual address to a host pointer without pointer casts. */
typedef union BhGreeceAddrConv {
    uintptr_t addr;
    void *ptr;
} BhGreeceAddrConv;

/* 3-byte RGB color entry from gGameData_0009. */
typedef struct EraGreeceUpdateBhGreeceColor3 {
    u8 r;                           /* 0x00: Red channel */
    u8 g;                           /* 0x01: Green channel */
    u8 b;                           /* 0x02: Blue channel */
} EraGreeceUpdateBhGreeceColor3;

/* 3D signed 16-bit vector matching actor local offset and rotation layouts. */
typedef struct EraGreeceUpdateBhGreeceVec3s {
    s16 x;                          /* 0x00: X component */
    s16 y;                          /* 0x02: Y component */
    s16 z;                          /* 0x04: Z component */
} EraGreeceUpdateBhGreeceVec3s;

/* Leading position fields of the active player/vehicle entity pointed to by gBhState_0019. */
typedef struct EraGreeceUpdateBhGreecePlayerView {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
} EraGreeceUpdateBhGreecePlayerView;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct EraGreeceUpdateBhGreeceActor {
    s16 pos_x;                      /* 0x00: World X coordinate */
    s16 pos_y;                      /* 0x02: World Y coordinate */
    s16 pos_z;                      /* 0x04: World Z coordinate */
    s16 yaw;                        /* 0x06: Facing yaw angle */
    u8 slot_08[4];                  /* 0x08..0x0B: Reserved actor bytes */
    s16 root_part_idx;              /* 0x0C: Root index into gArenaWork_0002 part table */
    u8 slot_0e[6];                  /* 0x0E..0x13: Reserved actor bytes */
    EraGreeceUpdateBhGreeceVec3s local_offset;     /* 0x14..0x19: Local attachment offset vector */
    u8 type_id;                     /* 0x1A: Index into gArenaWork_0010 archetype table */
    u8 slot_1b[3];                  /* 0x1B..0x1D: Reserved actor bytes */
    s16 timer;                      /* 0x1E: General countdown timer */
    u32 flags;                      /* 0x20: Actor state bitmask (gBhState_0030) */
    u8 slot_24;                     /* 0x24: Reserved actor byte */
    u8 parent_idx;                  /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 slot_26[6];                  /* 0x26..0x2B: Reserved actor bytes */
    s16 phase_timer;                /* 0x2C: Phase/detachment countdown timer */
    u8 slot_2e[8];                  /* 0x2E..0x35: Reserved actor bytes */
    u8 phase_substate;              /* 0x36: Substate byte cleared when attack triggers */
    u8 slot_37[0x10];               /* 0x37..0x46: Reserved actor bytes */
    u8 collision_flags;             /* 0x47: Collision flags byte (bit 0x80 == 0x8000 at 0x45) */
    u8 slot_48[8];                  /* 0x48..0x4F: Trailing reserved actor bytes */
} EraGreeceUpdateBhGreeceActor;

/* 0x10-byte articulated part node in gArenaWork_0002 (pos_z alias at gArenaWork_0043). */
typedef struct EraGreeceUpdateBhGreecePartNode {
    s16 pos_x;                      /* 0x00: Local X offset */
    s16 pos_y;                      /* 0x02: Local Y offset */
    s16 pos_z;                      /* 0x04: Local Z offset */
    u16 rot_z;                      /* 0x06: Local Z/spin rotation angle */
    s16 rot_x;                      /* 0x08: Local X/roll rotation angle */
    u16 rot_y;                      /* 0x0A: Local Y/pitch rotation angle */
    s8 child_idx;                   /* 0x0C: Child part index */
    s8 sibling_idx;                 /* 0x0D: Sibling part index */
    u16 slot_0e;                    /* 0x0E: Alignment/trailing halfword */
} EraGreeceUpdateBhGreecePartNode;

/* 0x68-byte actor archetype entry in gArenaWork_0010 (explosion_scale alias at gArenaWork_0011). */
typedef struct EraGreeceUpdateBhGreeceActorType {
    u8 slot_00[0x0C];               /* 0x00..0x0B: Leading archetype fields */
    u16 explosion_scale;            /* 0x0C: Explosion/blast scale (gArenaWork_0011) */
    u8 slot_0e[0x5A];               /* 0x0E..0x67: Trailing archetype fields */
} EraGreeceUpdateBhGreeceActorType;

#endif /* ERAS_ERA_GREECE_UPDATE_H */
