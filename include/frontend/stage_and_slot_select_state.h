#ifndef FRONTEND_STAGE_AND_SLOT_SELECT_STATE_H
#define FRONTEND_STAGE_AND_SLOT_SELECT_STATE_H

#include "common.h"

/* Billboard basis transpose constants. */
#define BH_FE_BILLBOARD_MTX_DIM         3
#define BH_FE_BILLBOARD_HALF_EXTENT     0.5f

/* Effect list and particle node pool capacities and sentinel IDs. */
#define BH_FE_FX_LIST_CAPACITY          0x96
#define BH_FE_FX_NODE_CAPACITY          0x1C2

#define BH_FE_FX_LIST_FREE              0xFAU
#define BH_FE_FX_LIST_NONE              0xFBU

#define BH_FE_FX_NODE_NONE              (-3)
#define BH_FE_FX_NODE_HEAD              (-4)
#define BH_FE_FX_NODE_TAIL              (-5)
#define BH_FE_FX_LIST_EMPTY             (-6)

/* Orbital/ambient particle spawn constants used in Fe_Task_141. */
#define BH_FE_ORBIT_QUADRANT_MOD        4
#define BH_FE_ORBIT_PHASE_MOD           10
#define BH_FE_ORBIT_PHASE_BASE          1
#define BH_FE_ORBIT_PHASE_VEL_MOD       8
#define BH_FE_ORBIT_PHASE_VEL_BASE      8
#define BH_FE_ORBIT_SIGN_MOD            2
#define BH_FE_ORBIT_VERT_VEL_MOD        15
#define BH_FE_ORBIT_VERT_VEL_BASE       10
#define BH_FE_ORBIT_ALT_FLIP_MIN        0x1A
#define BH_FE_ORBIT_WIDE_RADIUS_MOD     1000
#define BH_FE_ORBIT_STD_RADIUS_MOD      200
#define BH_FE_ORBIT_RADIUS_BASE         25
#define BH_FE_ORBIT_RADIAL_VEL_MOD      20
#define BH_FE_ORBIT_RADIAL_VEL_BIAS     10
#define BH_FE_ORBIT_RADIAL_VEL_STEP     5

/* Active node count cases handled when unlinking a node in Fe_Task_137. */
typedef enum BhFeFxListCountCase {
    BH_FE_LIST_COUNT_EMPTY  = 0,
    BH_FE_LIST_COUNT_SINGLE = 1,
    BH_FE_LIST_COUNT_PAIR   = 2
} BhFeFxListCountCase;

/* Union for cast-free conversion between 32-bit guest addresses and host pointers. */
typedef union BhFeStageAddrConv {
    uintptr_t addr;
    void *ptr;
} BhFeStageAddrConv;

/* Effect list descriptor in gFeData_0272 (0x0C bytes per entry). */
typedef struct BhFeStageFxList {
    u8 type;            /* 0x00: Effect kind (0xFA = free). */
    u8 state_01;        /* 0x01: State byte cleared on allocation. */
    s16 parent_node;    /* 0x02: Optional linked parent node index. */
    u8 count;           /* 0x04: Active node count in this list. */
    u8 slot_05;         /* 0x05: Alignment byte. */
    s16 head;           /* 0x06: Index of first node (-6 when empty). */
    s16 tail;           /* 0x08: Index of last node (-6 when empty). */
    s16 slot_0A;        /* 0x0A: Trailing alignment halfword. */
} BhFeStageFxList;

/* Orbital/ambient particle payload at offset 0x08..0x13 of BhFeStageFxNode. */
typedef struct BhFeStageOrbitData {
    u8 height;          /* 0x08: Initial altitude/height level. */
    s8 sector;          /* 0x09: Quadrant/sector index (0..3). */
    s8 phase_pos;       /* 0x0A: Phase position within sector. */
    s8 phase_vel;       /* 0x0B: Phase velocity step. */
    s8 vert_vel;        /* 0x0C: Vertical velocity step. */
    u8 slot_0D;         /* 0x0D: Alignment byte before radius. */
    s16 radius;         /* 0x0E: Orbital radial distance. */
    s8 radial_vel;      /* 0x10: Radial velocity step. */
    u8 tail_11[3];      /* 0x11..0x13: Remaining bytes in 12-byte payload. */
} BhFeStageOrbitData;

/* Linked particle/effect pool node in gFeData_0284 (0x1C bytes per entry). */
typedef struct BhFeStageFxNode {
    u8 active;                  /* 0x00: Allocation flag (1 = active, 0 = free). */
    u8 slot_01;                 /* 0x01: Alignment byte. */
    s16 scale;                  /* 0x02: Node scale or parameter (initialized to 1). */
    s16 next;                   /* 0x04: Next node index (-5 at tail). */
    s16 prev;                   /* 0x06: Previous node index (-4 at head). */
    BhFeStageOrbitData orbit;   /* 0x08..0x13: Role-specific node payload. */
    u32 extra_words[2];         /* 0x14..0x1B: Trailing 8 bytes of 0x1C-byte record. */
} BhFeStageFxNode;

#endif /* FRONTEND_STAGE_AND_SLOT_SELECT_STATE_H */
