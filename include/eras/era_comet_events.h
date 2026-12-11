#ifndef ERAS_ERA_COMET_EVENTS_H
#define ERAS_ERA_COMET_EVENTS_H

#include "common.h"
#include "types/bh_structs.h"

/* Actor and articulated part table strides in bytes. */
#define BH_COMET_ACTOR_STRIDE          0x50U
#define BH_COMET_PART_STRIDE           0x10U

/* Sentinel index and actor state flag bitmasks. */
#define BH_COMET_ACTOR_NONE            0xFFU
#define BH_COMET_FLAG_DETACHED         0x00002000U
#define BH_COMET_FLAG_LINK_BIT_15      0x00008000U
#define BH_COMET_FLAG_LINK_BIT_16      0x00010000U
#define BH_COMET_FLAG_LINK_BIT_17      0x00020000U
#define BH_COMET_FLAG_INITIALIZED      0x00100000U
#define BH_COMET_FLAG_LINK0_BIT_22     0x00400000U

/* HUD marker parameters and attachment/spin thresholds. */
#define BH_COMET_HUD_FX_SCALE          0x00C8U
#define BH_COMET_HUD_FX_PARAM          0xFFFFU
#define BH_COMET_ATTACH_MIN_TIMER      3
#define BH_COMET_SPIN_STEP_ROLL        0x0BB8
#define BH_COMET_SPIN_STEP_PITCH       0x03E8

/* Linked-slot selectors and articulated sibling chain depths. */
enum BhCometLinkedSlot {
    BH_COMET_LINK_SLOT_1 = 1,
    BH_COMET_LINK_SLOT_2 = 2
};

enum BhCometSiblingHopCount {
    BH_COMET_SIBLING_HOPS_1 = 1,
    BH_COMET_SIBLING_HOPS_2 = 2
};

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhCometEventActor {
    s16 pos_x;                     /* 0x00: World X coordinate */
    s16 pos_y;                     /* 0x02: World Y coordinate */
    s16 pos_z;                     /* 0x04: World Z coordinate */
    s16 yaw;                       /* 0x06: Facing yaw angle */
    s16 rot_x;                     /* 0x08: Pitch/tilt rotation angle */
    s16 rot_y;                     /* 0x0A: Roll/bank rotation angle */
    s16 root_part_idx;             /* 0x0C: Root index in gArenaWork_0002 part table */
    u8 slot_0E[0x12];              /* 0x0E..0x1F: Intermediate actor fields */
    u32 flags;                     /* 0x20: Actor state bitmask */
    u8 slot_24;                    /* 0x24: State byte */
    u8 parent_idx;                 /* 0x25: Linked parent actor index in gBhState_0007 */
    u8 slot_26[6];                 /* 0x26..0x2B: Intermediate actor fields */
    s16 phase_timer;               /* 0x2C: Phase countdown timer */
    u8 slot_2E[0x0A];              /* 0x2E..0x37: Intermediate actor fields */
    s16 fx_handle;                 /* 0x38: Persistent HUD marker effect handle */
    u8 slot_3A[0x16];              /* 0x3A..0x4F: Trailing actor fields */
} BhCometEventActor;

/* 0x50-byte linked-slot view in gBhState_0007 storing child actor indices at 0x00..0x02. */
typedef struct BhCometLinkedActor {
    u8 link_0;                     /* 0x00: First linked actor slot index */
    u8 link_1;                     /* 0x01: Second linked actor slot index (0xFF when detached) */
    u8 link_2;                     /* 0x02: Third linked actor slot index (0xFF when detached) */
    u8 slot_03[0x1D];              /* 0x03..0x1F: Intermediate linked actor bytes */
    u32 flags;                     /* 0x20: Linked actor state bitmask */
    u8 slot_24[0x2C];              /* 0x24..0x4F: Trailing linked actor bytes */
} BhCometLinkedActor;

/* 0x10-byte articulated part node entry in gArenaWork_0002. */
typedef struct BhCometPartNode {
    u8 slot_00[0x0C];              /* 0x00..0x0B: Local transform fields */
    s8 child_idx;                  /* 0x0C: Child part index */
    s8 sibling_idx;                /* 0x0D: Sibling part index */
    u16 slot_0E;                   /* 0x0E: Trailing part flags/state */
} BhCometPartNode;

/* Parameterization for updating an attached comet boss/event subsystem. */
typedef struct BhCometEventConfig {
    const void *offset_src;        /* Source Vec3s local attachment offset */
    u8 clear_link_slot;            /* Linked slot index cleared on init */
    u32 clear_flag_mask;           /* Grandparent flag mask cleared on init */
    u8 hud_r;                      /* HUD effect red component */
    u8 hud_g;                      /* HUD effect green component */
    u8 hud_b;                      /* HUD effect blue component */
    u8 sibling_hops;               /* Sibling hops from child part to target part */
    u8 apply_spin;                 /* Non-zero to spin actor when detached */
} BhCometEventConfig;

void Comet_Task_120(u8 actor_idx, void *unused);
void Comet_Task_121(u8 actor_idx, void *unused);

#endif /* ERAS_ERA_COMET_EVENTS_H */
