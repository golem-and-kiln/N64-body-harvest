/* Arena force/collision box pool reset, debug wireframe rendering, and entity overlap queries. */
#include "game_api.h"
#include "player/weapons_and_projectiles_render.h"

STATIC_ASSERT(sizeof(BhForceGfxCmd) == 8, "BhForceGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhForceVtx) == 0x10, "BhForceVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhForceBox) == 0x30, "BhForceBox must be 0x30 bytes");

/* 12 wireframe cube edges connecting the 8 AABB corner vertices. */
static const u32 sBhForceBoxEdges[12] = {
    BH_FORCE_LINE3D_EDGE(0, 1),
    BH_FORCE_LINE3D_EDGE(1, 3),
    BH_FORCE_LINE3D_EDGE(3, 2),
    BH_FORCE_LINE3D_EDGE(2, 0),
    BH_FORCE_LINE3D_EDGE(4, 5),
    BH_FORCE_LINE3D_EDGE(5, 7),
    BH_FORCE_LINE3D_EDGE(7, 6),
    BH_FORCE_LINE3D_EDGE(6, 4),
    BH_FORCE_LINE3D_EDGE(7, 3),
    BH_FORCE_LINE3D_EDGE(6, 2),
    BH_FORCE_LINE3D_EDGE(5, 1),
    BH_FORCE_LINE3D_EDGE(4, 0)
};

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhForce_AddrToPtr(u32 addr) {
    BhForceAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into its 32-bit guest address without casts. */
static u32 BhForce_PtrToAddr(const void *ptr) {
    BhForceAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 25-slot force/collision box array at gArenaWork_0738. */
static BhForceBox *BhForce_GetBoxes(void) {
    void *raw = &gArenaWork_0738;

    return raw;
}

/* Appends a 64-bit F3DEX command to the primary display list cursor at gBhState_0023. */
static void BhForce_EmitMainGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhForce_AddrToPtr(gBhState_0023);
    BhForceGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhForceGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends a 64-bit F3DEX command to the overlay display list cursor at gBhState_0266. */
static void BhForce_EmitOverlayGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhForce_AddrToPtr((u32)gBhState_0266);
    BhForceGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhForceGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Invokes a force box's overlap callback if present and callbacks are enabled. */
static void BhForce_InvokeCollideCallback(const BhForceBox *box, s16 *target_ptr, s16 box_idx, s32 skip_callbacks) {
    if ((skip_callbacks == 0) && (box->collide_cb_addr != 0U)) {
        BhForceAddrConv conv = { 0 };

        conv.addr = (uintptr_t)box->collide_cb_addr;
        conv.collide_fn(target_ptr, box_idx);
    }
}

/* Returns non-zero if force_type represents a solid/blocking force volume. */
static s32 BhForce_IsSolidType(u8 force_type) {
    return (force_type == BH_FORCE_TYPE_SOLID_5) ||
           (force_type == BH_FORCE_TYPE_BARRIER_7) ||
           (force_type == BH_FORCE_TYPE_SOLID_11);
}

/* Writes the 8 corner vertices of a force box AABB into the display vertex buffer. */
static void BhForce_WriteBoxVertices(BhForceVtx *vtx_buf, const BhForceBox *box) {
    s16 cx = (s16)(box->pos_x_fixed >> BH_FORCE_FIXED_SHIFT);
    s16 cy = (s16)(box->pos_y_fixed >> BH_FORCE_FIXED_SHIFT);
    s16 cz = (s16)(box->pos_z_fixed >> BH_FORCE_FIXED_SHIFT);
    s16 x_pos = (s16)(cx + box->half_x);
    s16 x_neg = (s16)(cx - box->half_x);
    s16 y_pos = (s16)(cy + box->half_y);
    s16 y_neg = (s16)(cy - box->half_y);
    s16 z_pos = (s16)(cz + box->half_z);
    s16 z_neg = (s16)(cz - box->half_z);
    s32 i;

    for (i = 0; i < BH_FORCE_BOX_VTX_COUNT; i++) {
        BhForceVtx *vtx = &vtx_buf[i];

        vtx->x = ((i & BH_FORCE_VTX_BIT_X_NEG) != 0) ? x_neg : x_pos;
        vtx->y = ((i & BH_FORCE_VTX_BIT_Y_NEG) != 0) ? y_neg : y_pos;
        vtx->z = ((i & BH_FORCE_VTX_BIT_Z_NEG) != 0) ? z_neg : z_pos;
        vtx->flag = 0;
        vtx->s = 0;
        vtx->t = 0;
        vtx->r = ((i & BH_FORCE_VTX_BIT_X_NEG) != 0) ? BH_FORCE_COLOR_MAX : 0U;
        vtx->g = ((i & BH_FORCE_VTX_BIT_Z_NEG) != 0) ? BH_FORCE_COLOR_MAX : 0U;
        vtx->b = ((i & BH_FORCE_VTX_BIT_Y_NEG) != 0) ? BH_FORCE_COLOR_MAX : 0U;
        vtx->a = BH_FORCE_COLOR_MAX;
    }
}

void WeaponsAnd_085(s16 slot_idx) {
    BhForceBox *boxes = BhForce_GetBoxes();

    boxes[slot_idx].force_type = BH_FORCE_TYPE_INACTIVE;
}

s32 WeaponsAnd_086(void) {
    BhForceBox *boxes = BhForce_GetBoxes();
    s32 i;

    for (i = BH_FORCE_BOX_LAST_INDEX; i >= 0; i--) {
        boxes[i].force_type = BH_FORCE_TYPE_INACTIVE;
    }

    return 0;
}

s32 WeaponsAnd_087(void) {
    BhForceBox *boxes = BhForce_GetBoxes();
    s32 i;

    for (i = BH_FORCE_BOX_LAST_INDEX; i >= 0; i--) {
        if (boxes[i].alloc_tick != BH_FORCE_PERSISTENT_TICK) {
            boxes[i].force_type = BH_FORCE_TYPE_INACTIVE;
        }
    }

    return 0;
}

void WeaponsAnd_088(void) {
    BhForceBox *boxes = BhForce_GetBoxes();
    s32 i;

    if (gBhState_0001 != BH_FORCE_DEBUG_DISPLAY_MODE) {
        return;
    }

    BhForce_EmitMainGfxCmd(
        BH_FORCE_GFX_MTX_MODEL_LOAD,
        BhForce_PtrToAddr(&gBhConst_0179) & BH_FORCE_PHYS_ADDR_MASK
    );

    for (i = 0; i < BH_FORCE_BOX_COUNT; i++) {
        const BhForceBox *box = &boxes[i];
        void *vtx_raw;
        BhForceVtx *vtx_buf;
        u32 edge_idx;

        if (box->force_type == BH_FORCE_TYPE_INACTIVE) {
            continue;
        }

        vtx_raw = BhForce_AddrToPtr(gBhState_0040);
        vtx_buf = vtx_raw;
        BhForce_WriteBoxVertices(vtx_buf, box);

        BhForce_EmitOverlayGfxCmd(BH_FORCE_GFX_VTX_8, gBhState_0040);
        for (edge_idx = 0; edge_idx < ARRAY_COUNT(sBhForceBoxEdges); edge_idx++) {
            BhForce_EmitOverlayGfxCmd(BH_FORCE_GFX_LINE3D, sBhForceBoxEdges[edge_idx]);
        }

        gBhState_0040 += BH_FORCE_BOX_VTX_BYTES;
    }
}

s32 WeaponsAnd_089(
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 height,
    s16 *target_ptr,
    s32 skip_callbacks,
    s16 *out_top_y_ptr
) {
    BhForceBox *boxes = BhForce_GetBoxes();
    void *out_top_y_raw = out_top_y_ptr;
    s32 *out_top_y = out_top_y_raw;
    s16 top_probe_y = (s16)(pos_y + height);
    s32 hit_flags = 0;
    s32 i;

    for (i = BH_FORCE_BOX_LAST_INDEX; i >= 0; i--) {
        const BhForceBox *box = &boxes[i];
        s32 box_x;
        s32 box_y;
        s32 box_z;
        u8 force_type;

        if (box->force_type == BH_FORCE_TYPE_INACTIVE) {
            continue;
        }

        box_x = box->pos_x_fixed >> BH_FORCE_FIXED_SHIFT;
        if ((pos_x < (box_x - box->half_x)) || (pos_x > (box_x + box->half_x))) {
            continue;
        }

        box_y = box->pos_y_fixed >> BH_FORCE_FIXED_SHIFT;
        if ((top_probe_y < (box_y - box->half_y)) || (pos_y > (box_y + box->half_y))) {
            continue;
        }

        box_z = box->pos_z_fixed >> BH_FORCE_FIXED_SHIFT;
        if ((pos_z < (box_z - box->half_z)) || (pos_z > (box_z + box->half_z))) {
            continue;
        }

        BhForce_InvokeCollideCallback(box, target_ptr, (s16)i, skip_callbacks);

        force_type = box->force_type;
        if (BhForce_IsSolidType(force_type) != 0) {
            hit_flags |= BH_FORCE_HIT_SOLID;
        }
        if (force_type == BH_FORCE_TYPE_PLATFORM_6) {
            s32 box_top_y = (box->pos_y_fixed >> BH_FORCE_FIXED_SHIFT) + box->half_y;

            if (top_probe_y >= box_top_y) {
                hit_flags |= BH_FORCE_HIT_PLATFORM_TOP;
                if (*out_top_y < box_top_y) {
                    *out_top_y = box_top_y;
                }
            }
        }
        if (force_type == BH_FORCE_TYPE_BARRIER_7) {
            hit_flags |= BH_FORCE_HIT_BARRIER_EXTRA;
        }
    }

    return hit_flags;
}

s32 WeaponsAnd_090(s16 *box_ptr, s16 *target_ptr, s32 skip_callbacks) {
    BhForceBox *boxes = BhForce_GetBoxes();
    void *box_raw = box_ptr;
    const BhForceBox *box = box_raw;
    s16 box_idx = (s16)(box - boxes);
    s32 hit_flags = 0;
    u8 force_type;

    BhForce_InvokeCollideCallback(box, target_ptr, box_idx, skip_callbacks);

    force_type = box->force_type;
    if (BhForce_IsSolidType(force_type) != 0) {
        hit_flags = BH_FORCE_HIT_SOLID;
    }
    if (force_type == BH_FORCE_TYPE_PLATFORM_6) {
        hit_flags |= BH_FORCE_HIT_PLATFORM_TOP;
    }
    if (force_type == BH_FORCE_TYPE_BARRIER_7) {
        hit_flags |= BH_FORCE_HIT_FLAG_4;
    }

    return hit_flags;
}
