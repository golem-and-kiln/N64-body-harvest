/* Frontend billboard basis setup, camera anchor tracking, and doubly-linked particle pool management. */
#include "game_api.h"
#include "frontend/stage_and_slot_select_state.h"

STATIC_ASSERT(sizeof(BhFeStageFxList) == 0x0C, "BhFeStageFxList must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhFeStageOrbitData) == 0x0C, "BhFeStageOrbitData must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhFeStageFxNode) == 0x1C, "BhFeStageFxNode must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhFeStageFxNode, orbit) == 0x08, "BhFeStageFxNode.orbit must be at 0x08");

/* Converts a 32-bit guest address into a generic pointer without pointer casts. */
static void *Fe_StageAddrToPtr(u32 addr) {
    BhFeStageAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the frontend effect list table. */
static BhFeStageFxList *Fe_GetStageFxLists(void) {
    void *raw = &gFeData_0272;

    return raw;
}

/* Returns the base pointer to the frontend effect node pool. */
static BhFeStageFxNode *Fe_GetStageFxNodes(void) {
    void *raw = &gFeData_0284;

    return raw;
}

/* Builds orthogonal billboard basis vectors from a fixed-point N64 matrix. */
void Fe_Task_130(s32 p0) {
    f32 mtx4[4][4];
    f32 mtx3[BH_FE_BILLBOARD_MTX_DIM][BH_FE_BILLBOARD_MTX_DIM];
    f32 corner_offset[BH_FE_BILLBOARD_MTX_DIM];
    s16 row;
    s16 col;

    guMtxL2F(mtx4, Fe_StageAddrToPtr((u32)p0));

    for (row = 0; row < BH_FE_BILLBOARD_MTX_DIM; row++) {
        for (col = 0; col < BH_FE_BILLBOARD_MTX_DIM; col++) {
            mtx3[row][col] = mtx4[col][row];
        }
    }

    corner_offset[0] = -BH_FE_BILLBOARD_HALF_EXTENT;
    corner_offset[1] = BH_FE_BILLBOARD_HALF_EXTENT;
    corner_offset[2] = 0.0f;

    Fe_Task_120(mtx3, corner_offset, &gFeData_0256);
    corner_offset[0] = -corner_offset[0];
    Fe_Task_120(mtx3, corner_offset, &gFeData_0257);
    Fe_Task_121(&gFeData_0256, &gFeData_0257, &gFeData_0258);
    Fe_Task_125(&gFeData_0258, &gFeData_0258);
}

/* Stores float and truncated s16 3D position vectors into frontend anchor globals. */
void Fe_Task_131(void *p0, void *p1) {
    const Vec3f *float_src = p0;
    const Vec3f *short_src = p1;
    void *dst_raw = &gFeData_0263;
    Vec3f *float_dst = dst_raw;

    float_dst->x = float_src->x;
    float_dst->y = float_src->y;
    float_dst->z = float_src->z;

    gFeData_0264 = (s16)(s32)short_src->x;
    gFeData_0265 = (s16)(s32)short_src->y;
    gFeData_0266 = (s16)(s32)short_src->z;
}

/* Allocates a free effect list slot of the given type, or returns BH_FE_FX_LIST_NONE. */
u8 Fe_Task_132(s32 p0) {
    BhFeStageFxList *lists = Fe_GetStageFxLists();
    u8 alloc_idx;
    s32 scan_idx;

    if ((s32)gFeData_0282 >= BH_FE_FX_LIST_CAPACITY) {
        return BH_FE_FX_LIST_NONE;
    }

    alloc_idx = gFeData_0283;
    gFeData_0282 = (u8)(gFeData_0282 + 1U);
    gFeData_0283 = (u8)BH_FE_FX_LIST_CAPACITY;

    lists[alloc_idx].type = (u8)p0;
    lists[alloc_idx].state_01 = 0U;
    lists[alloc_idx].count = 0U;
    lists[alloc_idx].head = BH_FE_FX_LIST_EMPTY;
    lists[alloc_idx].tail = BH_FE_FX_LIST_EMPTY;

    for (scan_idx = (s32)alloc_idx; scan_idx < BH_FE_FX_LIST_CAPACITY; scan_idx++) {
        if (lists[scan_idx].type == BH_FE_FX_LIST_FREE) {
            gFeData_0283 = (u8)scan_idx;
            break;
        }
    }

    return alloc_idx;
}

/* Releases an effect list slot and updates the next-free hint if lower. */
void Fe_Task_133(u8 p0) {
    BhFeStageFxList *list = &Fe_GetStageFxLists()[p0];

    if (list->type != BH_FE_FX_LIST_FREE) {
        list->type = BH_FE_FX_LIST_FREE;
        gFeData_0282 = (u8)(gFeData_0282 - 1U);
        if ((s32)p0 < (s32)gFeData_0283) {
            gFeData_0283 = p0;
        }
    }
}

/* Allocates a node from the pool and appends it to the specified effect list. */
s16 Fe_Task_134(u8 p0) {
    BhFeStageFxList *list = &Fe_GetStageFxLists()[p0];
    BhFeStageFxNode *nodes = Fe_GetStageFxNodes();
    s16 node_idx;
    s16 scan_idx;

    if (gFeData_0288 >= BH_FE_FX_NODE_CAPACITY) {
        return BH_FE_FX_NODE_NONE;
    }

    node_idx = gFeData_0289;
    nodes[node_idx].active = 1U;
    nodes[node_idx].scale = 1;
    nodes[node_idx].next = BH_FE_FX_NODE_TAIL;

    if (list->count == 0U) {
        list->head = node_idx;
        nodes[node_idx].prev = BH_FE_FX_NODE_HEAD;
    } else {
        s16 prev_tail = list->tail;

        nodes[node_idx].prev = prev_tail;
        nodes[prev_tail].next = node_idx;
    }

    list->tail = node_idx;
    list->count = (u8)(list->count + 1U);
    gFeData_0288 += 1;
    gFeData_0289 = BH_FE_FX_NODE_CAPACITY;

    for (scan_idx = node_idx; scan_idx < BH_FE_FX_NODE_CAPACITY; scan_idx++) {
        if (nodes[scan_idx].active == 0U) {
            gFeData_0289 = scan_idx;
            break;
        }
    }

    return node_idx;
}

/* Allocates three linked nodes in an effect list, rolling back if any allocation fails. */
s16 Fe_Task_135(s32 p0) {
    u8 list_id = (u8)p0;
    s16 node0 = Fe_Task_134(list_id);
    s16 node1;

    if (node0 == BH_FE_FX_NODE_NONE) {
        return BH_FE_FX_NODE_NONE;
    }

    node1 = Fe_Task_134(list_id);
    if (node1 == BH_FE_FX_NODE_NONE) {
        Fe_Task_137(node0, list_id);
        return BH_FE_FX_NODE_NONE;
    }

    if (Fe_Task_134(list_id) == BH_FE_FX_NODE_NONE) {
        Fe_Task_137(node0, list_id);
        Fe_Task_137(node1, list_id);
        return BH_FE_FX_NODE_NONE;
    }

    return node0;
}

/* Allocates two linked nodes in an effect list, rolling back if the second fails. */
s16 Fe_Task_136(u8 p0) {
    s16 node0 = Fe_Task_134(p0);

    if (node0 == BH_FE_FX_NODE_NONE) {
        return BH_FE_FX_NODE_NONE;
    }

    if (Fe_Task_134(p0) == BH_FE_FX_NODE_NONE) {
        Fe_Task_137(node0, p0);
        return BH_FE_FX_NODE_NONE;
    }

    return node0;
}

/* Unlinks a node from an effect list and returns it to the free node pool. */
void Fe_Task_137(s16 p0, u8 p1) {
    BhFeStageFxNode *nodes = Fe_GetStageFxNodes();
    BhFeStageFxNode *node = &nodes[p0];
    BhFeStageFxList *list = &Fe_GetStageFxLists()[p1];

    if (node->active == 0U) {
        return;
    }

    switch (list->count) {
    case BH_FE_LIST_COUNT_EMPTY:
        list->head = BH_FE_FX_LIST_EMPTY;
        list->tail = BH_FE_FX_LIST_EMPTY;
        return;

    case BH_FE_LIST_COUNT_SINGLE:
        list->head = BH_FE_FX_LIST_EMPTY;
        list->tail = BH_FE_FX_LIST_EMPTY;
        break;

    case BH_FE_LIST_COUNT_PAIR:
        if (node->prev == BH_FE_FX_NODE_HEAD) {
            list->head = node->next;
            nodes[list->head].prev = BH_FE_FX_NODE_HEAD;
            nodes[list->head].next = BH_FE_FX_NODE_TAIL;
        } else if (node->next == BH_FE_FX_NODE_TAIL) {
            list->tail = node->prev;
            nodes[list->head].prev = BH_FE_FX_NODE_HEAD;
            nodes[list->head].next = BH_FE_FX_NODE_TAIL;
        }
        break;

    default:
        if (node->prev == BH_FE_FX_NODE_HEAD) {
            s16 next_idx = node->next;

            list->head = next_idx;
            nodes[next_idx].prev = BH_FE_FX_NODE_HEAD;
        } else {
            s16 prev_idx = node->prev;
            s16 next_idx = node->next;

            if (next_idx == BH_FE_FX_NODE_TAIL) {
                list->tail = prev_idx;
                nodes[prev_idx].next = BH_FE_FX_NODE_TAIL;
            } else {
                nodes[next_idx].prev = prev_idx;
                nodes[prev_idx].next = next_idx;
            }
        }
        break;
    }

    node->active = 0U;
    list->count = (u8)(list->count - 1U);
    gFeData_0288 -= 1;
    if (p0 < gFeData_0289) {
        gFeData_0289 = p0;
    }
}

/* Unlinks and frees a three-node tuple starting at p0 in list p1. */
void Fe_Task_138(s16 p0, s8 p1) {
    u8 list_id = (u8)p1;

    if ((p0 >= 0) && (p0 < BH_FE_FX_NODE_CAPACITY) && ((s32)list_id < BH_FE_FX_LIST_CAPACITY)) {
        BhFeStageFxNode *nodes = Fe_GetStageFxNodes();
        s16 node1 = nodes[p0].next;
        s16 node2;

        Fe_Task_137(p0, list_id);
        node2 = nodes[node1].next;
        Fe_Task_137(node1, list_id);
        Fe_Task_137(node2, list_id);
    }
}

/* Unlinks and frees a two-node tuple starting at p0 in list p1. */
void Fe_Task_139(s16 p0, s8 p1) {
    u8 list_id = (u8)p1;

    if ((p0 >= 0) && (p0 < BH_FE_FX_NODE_CAPACITY) && ((s32)list_id < BH_FE_FX_LIST_CAPACITY)) {
        s16 node1 = Fe_GetStageFxNodes()[p0].next;

        Fe_Task_137(p0, list_id);
        Fe_Task_137(node1, list_id);
    }
}

/* Unlinks and frees all nodes belonging to the given effect list. */
void Fe_Task_140(u8 p0) {
    BhFeStageFxList *list = &Fe_GetStageFxLists()[p0];

    while (list->count > 0U) {
        Fe_Task_137(list->head, p0);
    }
}

/* Spawns and randomizes an orbital/ambient particle node in list p0 with initial height p1. */
void Fe_Task_141(s32 p0, u8 p1) {
    u8 list_id = (u8)p0;
    s16 node_idx;

    if (list_id == BH_FE_FX_LIST_NONE) {
        return;
    }

    node_idx = Fe_Task_134(list_id);
    if (node_idx != BH_FE_FX_NODE_NONE) {
        BhFeStageOrbitData *orbit = &Fe_GetStageFxNodes()[node_idx].orbit;
        s8 radial_vel;

        orbit->sector = (s8)(Core_Routine_037() % BH_FE_ORBIT_QUADRANT_MOD);
        orbit->phase_pos = (s8)((Core_Routine_037() % BH_FE_ORBIT_PHASE_MOD) + BH_FE_ORBIT_PHASE_BASE);
        orbit->phase_vel = (s8)((Core_Routine_037() % BH_FE_ORBIT_PHASE_VEL_MOD) + BH_FE_ORBIT_PHASE_VEL_BASE);
        if ((Core_Routine_037() % BH_FE_ORBIT_SIGN_MOD) == 1) {
            orbit->phase_vel = (s8)-orbit->phase_vel;
        }

        orbit->vert_vel = (s8)((Core_Routine_037() % BH_FE_ORBIT_VERT_VEL_MOD) + BH_FE_ORBIT_VERT_VEL_BASE);
        if (((s32)p1 >= BH_FE_ORBIT_ALT_FLIP_MIN) && ((Core_Routine_037() % BH_FE_ORBIT_SIGN_MOD) == 1)) {
            orbit->vert_vel = (s8)-orbit->vert_vel;
        }

        orbit->height = p1;
        if ((gFeData_0247 == 1U) || (gFeData_0249 == 1U)) {
            orbit->radius = (s16)((Core_Routine_037() % BH_FE_ORBIT_WIDE_RADIUS_MOD) + BH_FE_ORBIT_RADIUS_BASE);
        } else {
            orbit->radius = (s16)((Core_Routine_037() % BH_FE_ORBIT_STD_RADIUS_MOD) + BH_FE_ORBIT_RADIUS_BASE);
        }

        radial_vel = (s8)((Core_Routine_037() % BH_FE_ORBIT_RADIAL_VEL_MOD) - BH_FE_ORBIT_RADIAL_VEL_BIAS);
        if (radial_vel < 0) {
            orbit->radial_vel = (s8)(radial_vel - BH_FE_ORBIT_RADIAL_VEL_STEP);
        } else {
            orbit->radial_vel = (s8)(radial_vel + BH_FE_ORBIT_RADIAL_VEL_STEP);
        }
    }
}
