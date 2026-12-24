/* Cutscene trigger flags, room state save/restore, debug quads, sky backdrop gradients, and interior tile rendering. */
#include "game_api.h"
#include "cutscene/cutscene_engine_ops.h"

STATIC_ASSERT(sizeof(CutsceneEngineOpsBhCsGfxCmd) == 8, "BhCsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineOpsBhCsVtx) == 0x10, "BhCsVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineOpsBhCsSceneObject) == 0x30, "BhCsSceneObject must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhCsSavedObjectState) == 0x1C, "BhCsSavedObjectState must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhCsSavedRoomState) == 0x1D0, "BhCsSavedRoomState must be 0x1D0 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineOpsBhCsActorState) == 0x58, "BhCsActorState must be 0x58 bytes");
STATIC_ASSERT(offsetof(CutsceneEngineOpsBhCsDoorState, frame_dl) == 0x2C, "BhCsDoorState.frame_dl must be at 0x2C");

static const BhCsSkyBandStop sSkyPaletteDay[BH_CS_SKY_BAND_COUNT] = {
    { 0x00, 0x29U, 0x23U, 0xFFU, BH_CS_ALPHA_OPAQUE },
    { 0x3C, 0xA0U, 0xA3U, 0xFFU, BH_CS_ALPHA_OPAQUE },
    { 0x64, 0xFFU, 0xFFU, 0xFFU, BH_CS_ALPHA_OPAQUE },
    { 0x78, 0xB6U, 0x9EU, 0x88U, BH_CS_ALPHA_OPAQUE },
    { 0xF0, 0x7FU, 0x43U, 0x0DU, BH_CS_ALPHA_OPAQUE }
};

static const BhCsSkyBandStop sSkyPaletteAlt[BH_CS_SKY_BAND_COUNT] = {
    { 0x00, 0x5AU, 0x87U, 0xC8U, BH_CS_ALPHA_OPAQUE },
    { 0x3C, 0x5FU, 0x8CU, 0x96U, BH_CS_ALPHA_OPAQUE },
    { 0x64, 0x8CU, 0x96U, 0x69U, BH_CS_ALPHA_OPAQUE },
    { 0x78, 0x05U, 0x64U, 0x0FU, BH_CS_ALPHA_OPAQUE },
    { 0xF0, 0x00U, 0x19U, 0x0FU, BH_CS_ALPHA_OPAQUE }
};

/* Converts a 32-bit guest virtual address stored in a global into a pointer without casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Extracts the 32-bit address of a host pointer without casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Tests a world bitmask flag via BhWorld_TestBitmaskPair's real two-argument ABI. */
static s32 Cs_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    BhCsBitmaskBridge bridge;

    bridge.sdk_decl_fn = BhWorld_TestBitmaskPair;
    return bridge.test_fn(group_idx, bit_idx);
}

/* Appends one 8-byte F3DEX display list command to gBhState_0023. */
static void Cs_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    CutsceneEngineOpsBhCsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(CutsceneEngineOpsBhCsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Allocates one 0x40-byte matrix from gBhState_0024 and returns its 32-bit address. */
static s32 Cs_AllocMtxAddr(void) {
    s32 mtx_addr = gBhState_0024;

    gBhState_0024 += BH_CS_MTX_BYTES;
    return mtx_addr;
}

/* Initializes one vertex in the dynamic vertex buffer. */
static void Cs_SetVtx(CutsceneEngineOpsBhCsVtx *vtx, s16 x, s16 y, s16 z, u8 r, u8 g, u8 b, u8 a) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
}

void Cs_Task_024(void) {
    if ((gCsData_0128 == 0) || ((gCsData_0116 & BH_CS_FLAG_BIT_3) != 0) ||
        ((gCsData_0116 & BH_CS_FLAG_BIT_4) != 0)) {
        return;
    }

    gCsData_0128 = 0;
    if (gBhState_0004 == BH_CS_ERA_GREECE) {
        if ((gCsData_0149 == BH_CS_ACT_3) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_GREECE_9) != 0) &&
            (gBhState_0395 == BH_CS_STAGE_GREECE_6)) {
            gBhState_0395 = BH_CS_STAGE_TARGET_FD;
            gCsData_0116 |= BH_CS_FLAG_TRIGGER_FIRED;
        } else if ((gCsData_0149 == BH_CS_ACT_B) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_GREECE_F) != 0) &&
                   (gBhState_0395 == BH_CS_STAGE_GREECE_33)) {
            gBhState_0395 = BH_CS_STAGE_TARGET_FC;
            gCsData_0116 |= BH_CS_FLAG_TRIGGER_FIRED;
        } else if ((gCsData_0149 == BH_CS_ACT_A) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_GREECE_11) != 0) &&
                   (gBhState_0395 == BH_CS_STAGE_GREECE_51)) {
            gBhState_0395 = BH_CS_STAGE_TARGET_FB;
            gCsData_0116 |= BH_CS_FLAG_TRIGGER_FIRED;
        }
    } else if (gBhState_0004 == BH_CS_ERA_AMERICA) {
        if ((gCsData_0149 == BH_CS_ACT_6) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_AMERICA_2B) != 0) &&
            (gBhState_0395 == BH_CS_STAGE_AMERICA_28)) {
            gBhState_0395 = BH_CS_STAGE_TARGET_FD;
            gCsData_0116 |= BH_CS_FLAG_TRIGGER_FIRED;
        }
    } else if (gBhState_0004 == BH_CS_ERA_SIBERIA) {
        if ((gCsData_0149 == BH_CS_ACT_7) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_SIBERIA_D) != 0) &&
            (gBhState_0395 == BH_CS_STAGE_SIBERIA_3C)) {
            gBhState_0395 = BH_CS_STAGE_SIBERIA_45;
            gCsData_0116 |= BH_CS_FLAG_TRIGGER_FIRED;
        }
    }
}

void Cs_Task_025(void) {
}

void Cs_Task_026(void) {
    void *saved_raw = &gBhState_0152;
    const BhCsSavedRoomState *saved = saved_raw;
    void *objs_raw = &gCsData_0169;
    CutsceneEngineOpsBhCsSceneObject *objects = objs_raw;
    void *actor_raw = &gCsData_0193;
    CutsceneEngineOpsBhCsActorState *actor = actor_raw;
    s32 i;

    for (i = 0; i < BH_CS_SAVED_OBJ_COUNT; i++) {
        s32 j;

        for (j = 0; j < BH_CS_OBJ_FLOAT_COUNT; j++) {
            objects[i].state_floats[j] = saved->objects[i].state_floats[j];
        }
        objects[i].state_10 = (s16)saved->objects[i].state_10;
    }

    actor->yaw = (s16)saved->player_yaw;
    actor->pos_x = saved->player_pos_x;
    actor->pos_z = saved->player_pos_z;
}

void Cs_Task_027(void) {
    void *saved_raw = &gBhState_0152;
    BhCsSavedRoomState *saved = saved_raw;
    void *objs_raw = &gCsData_0169;
    const CutsceneEngineOpsBhCsSceneObject *objects = objs_raw;
    void *actor_raw = &gCsData_0193;
    const CutsceneEngineOpsBhCsActorState *actor = actor_raw;
    s32 i;

    saved->has_saved_state = 1;
    for (i = 0; i < BH_CS_SAVED_OBJ_COUNT; i++) {
        s32 j;

        for (j = 0; j < BH_CS_OBJ_FLOAT_COUNT; j++) {
            saved->objects[i].state_floats[j] = objects[i].state_floats[j];
        }
        saved->objects[i].state_10 = (u8)objects[i].state_10;
        saved->objects[i].flags_2E = objects[i].flags_2E;
    }

    saved->player_yaw = (s32)actor->yaw;
    saved->player_pos_x = actor->pos_x;
    saved->player_pos_z = actor->pos_z;
}

void Cs_Task_028(void) {
    void *objs_raw = &gCsData_0169;
    CutsceneEngineOpsBhCsSceneObject *objects = objs_raw;
    s32 i;

    for (i = 0; i < gCsData_0161; i++) {
        if (objects[i].state_0E != BH_CS_OBJ_SLOT_UNSET) {
            objects[i].state_0E = BH_CS_OBJ_SLOT_UNSET;
        }
    }
}

void Cs_Task_029(s32 width, s32 depth, s32 center_x, s16 pos_y, s32 center_z, u8 red, u8 green, u8 blue) {
    void *vtx_raw = Cs_AddrToPtr(gBhState_0040);
    CutsceneEngineOpsBhCsVtx *vtx = vtx_raw;
    s32 half_w = width / 2;
    s32 half_d = depth / 2;
    s16 x0 = (s16)(center_x - half_w);
    s16 x1 = (s16)(center_x + half_w);
    s16 z0 = (s16)(center_z - half_d);
    s16 z1 = (s16)(center_z + half_d);
    u32 prim_rgba = ((u32)red << 24) | ((u32)green << 16) | ((u32)blue << 8) | BH_CS_ALPHA_OPAQUE;

    Cs_SetVtx(&vtx[0], x0, pos_y, z0, 0U, 0U, 0U, BH_CS_ALPHA_OPAQUE);
    Cs_SetVtx(&vtx[1], x1, pos_y, z0, 0U, 0U, 0U, BH_CS_ALPHA_OPAQUE);
    Cs_SetVtx(&vtx[2], x0, pos_y, z1, 0U, 0U, 0U, BH_CS_ALPHA_OPAQUE);
    Cs_SetVtx(&vtx[3], x1, pos_y, z1, 0U, 0U, 0U, BH_CS_ALPHA_OPAQUE);

    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETOTHERMODE_H, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_CLEAR_GEOM, BH_CS_QUAD_GEOM_CLEAR_BITS);
    Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_HI, BH_CS_QUAD_COMBINE_PRIM_LO);
    Cs_EmitGfx(BH_CS_GFX_DP_SETPRIMCOLOR, prim_rgba);
    Cs_EmitGfx(BH_CS_GFX_SP_TEXTURE, BH_CS_GFX_SP_TEXTURE_SCALE);
    Cs_EmitGfx(BH_CS_GFX_SP_VTX_QUAD, gBhState_0040 + BH_CS_RDRAM_KSEG0_BASE);
    Cs_EmitGfx(BH_CS_GFX_SP_1TRI, BH_CS_QUAD_TRI_0_1_3);
    Cs_EmitGfx(BH_CS_GFX_SP_1TRI, BH_CS_QUAD_TRI_0_3_2);
    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_SP_SET_GEOM, BH_CS_QUAD_GEOM_SET_ZBUF);

    gBhState_0040 += (u32)(sizeof(CutsceneEngineOpsBhCsVtx) * BH_CS_QUAD_VTX_COUNT);
}

void Cs_Task_030(void) {
}

void Cs_Task_031(void) {
    void *vtx_raw = Cs_AddrToPtr(gBhState_0040);
    CutsceneEngineOpsBhCsVtx *vtx = vtx_raw;
    s16 dx = (s16)(s32)(BH_CS_SKY_TARGET_X - gCsFlt_0011);
    s16 dz = (s16)(s32)(BH_CS_SKY_TARGET_Z - gCsFlt_0013);
    s16 horiz_dist = (s16)(s32)sqrtf((f32)((dx * dx) + (dz * dz)));
    s16 pitch_angle = Core_Routine_035((f32)horiz_dist, BH_CS_SKY_TARGET_Y - gCsFlt_0012);
    s16 base_y = (s16)(BH_CS_SKY_BASE_Y_OFFSET - (pitch_angle / BH_CS_SKY_PITCH_DIVISOR));
    const BhCsSkyBandStop *palette =
        ((gBhState_0004 == BH_CS_ERA_GREECE) || (gBhState_0004 == BH_CS_ERA_AMERICA))
            ? sSkyPaletteDay
            : sSkyPaletteAlt;
    BhCsGuOrthoBridge ortho_bridge;
    s32 mtx_addr;
    s32 i;

    for (i = 0; i < BH_CS_SKY_BAND_COUNT; i++) {
        s16 row_y = (s16)(base_y + palette[i].y_offset);

        Cs_SetVtx(&vtx[i * 2], 0, row_y, BH_CS_SKY_VTX_Z,
                  palette[i].r, palette[i].g, palette[i].b, palette[i].a);
        Cs_SetVtx(&vtx[(i * 2) + 1], BH_CS_SKY_RIGHT_X, row_y, BH_CS_SKY_VTX_Z,
                  palette[i].r, palette[i].g, palette[i].b, palette[i].a);
    }

    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfx(BH_CS_GFX_DP_SETOTHERMODE_L, BH_CS_SKY_OM_L_NO_AA);
    Cs_EmitGfx(BH_CS_GFX_DP_SETCOMBINE_HI, BH_CS_SKY_COMBINE_SHADE_LO);
    Cs_EmitGfx(BH_CS_GFX_SP_CLEAR_GEOM, BH_CS_SKY_GEOM_CLEAR_ALL);
    Cs_EmitGfx(BH_CS_GFX_SP_SET_GEOM, BH_CS_SKY_GEOM_SHADE_SMOOTH);

    /* Binary 0x8001DB44 (named guLookAt in bh_sdk.h) is guOrtho in libgu. */
    ortho_bridge.sdk_lookat_fn = guLookAt;
    ortho_bridge.ortho_fn(Cs_AddrToPtr((u32)gBhState_0024),
                          0.0f, BH_CS_SKY_SCREEN_W, BH_CS_SKY_SCREEN_H, 0.0f,
                          BH_CS_SKY_ORTHO_NEAR, BH_CS_SKY_ORTHO_FAR, BH_CS_SKY_ORTHO_SCALE);

    Cs_EmitGfx(BH_CS_GFX_SP_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    mtx_addr = gBhState_0024 + BH_CS_MTX_BYTES;
    gBhState_0024 = mtx_addr;
    Render_Routine_003(NULL, NULL, NULL, Cs_AddrToPtr((u32)mtx_addr));

    Cs_EmitGfx(BH_CS_GFX_SP_MTX_MV_LOAD, (u32)gBhState_0024 & BH_CS_K0_PHYS_MASK);
    gBhState_0024 += BH_CS_MTX_BYTES;

    if ((gCsData_0067 == 0U) || (gCsData_0221 != BH_CS_SKY_CAM_MODE_ORBIT)) {
        Cs_EmitGfx(BH_CS_GFX_SP_VTX_SKY, gBhState_0040 + BH_CS_RDRAM_KSEG0_BASE);
        Cs_EmitGfx(BH_CS_GFX_SP_2TRIS_0123, BH_CS_SKY_2TRI_012_123);
        Cs_EmitGfx(BH_CS_GFX_SP_2TRIS_2345, BH_CS_SKY_2TRI_234_345);
        Cs_EmitGfx(BH_CS_GFX_SP_2TRIS_4567, BH_CS_SKY_2TRI_456_567);
        Cs_EmitGfx(BH_CS_GFX_SP_2TRIS_6789, BH_CS_SKY_2TRI_678_789);
    }

    Cs_EmitGfx(BH_CS_GFX_DP_PIPESYNC, 0U);
    gBhState_0040 += (u32)(sizeof(CutsceneEngineOpsBhCsVtx) * BH_CS_SKY_VTX_COUNT);
    Cs_EmitGfx(BH_CS_GFX_DP_SETOTHERMODE_L, BH_CS_SKY_OM_L_AA_ZB_OPA);
    Cs_EmitGfx(BH_CS_GFX_SP_SET_GEOM, BH_CS_SKY_GEOM_RESTORE);
}

void Cs_Task_032(s32 col, s32 row) {
    void *grid_raw = &gCsData_0176;
    const u8 *tile_grid = grid_raw;
    u8 tile = tile_grid[(gCsData_0110 * row) + col];
    s16 pos_x;
    s32 base_z;
    s16 pos_z;
    void *pal_table_raw;
    const u32 *pal_table;
    void *pal_base_raw;
    u16 *pal_base;
    void *mesh_table_raw;
    const u32 *mesh_table;
    void *door_raw;
    const CutsceneEngineOpsBhCsDoorState *door;
    s32 tile_type;
    u16 rot_y;

    if (tile == BH_CS_TILE_EMPTY) {
        return;
    }

    pos_x = (s16)((col * BH_CS_TILE_SIZE) + BH_CS_TILE_HALF);
    base_z = row * BH_CS_TILE_SIZE;
    pos_z = (s16)(base_z + BH_CS_TILE_HALF);
    if (Cs_Task_093(pos_x, BH_CS_TILE_HEIGHT, pos_z,
                    BH_CS_TILE_FRUSTUM_RADIUS, BH_CS_TILE_FRUSTUM_SECTOR) == 0) {
        return;
    }

    pal_table_raw = Cs_AddrToPtr(gCsData_0123);
    pal_table = pal_table_raw;
    pal_base_raw = &gCsData_0108;
    pal_base = pal_base_raw;
    Cs_EmitGfx(BH_CS_GFX_SP_SEGMENT_6,
               Cs_PtrToAddr(&pal_base[pal_table[(s32)(tile & BH_CS_TILE_PAL_MASK) >> BH_CS_TILE_PAL_SHIFT]]));

    mesh_table_raw = Cs_AddrToPtr(gCsData_0122);
    mesh_table = mesh_table_raw;
    door_raw = Cs_AddrToPtr(gCsData_0124);
    door = door_raw;
    tile_type = (s32)(tile & BH_CS_TILE_TYPE_MASK) >> BH_CS_TILE_TYPE_SHIFT;
    rot_y = (u16)((tile & BH_CS_TILE_ROT_MASK) << BH_CS_TILE_ROT_SHIFT);

    if ((tile_type == BH_CS_TILE_TYPE_DOOR) && (door->anim_type != BH_CS_DOOR_ANIM_NONE)) {
        u16 rot_parts[6] = { 0 };
        s32 pos_parts[6] = { 0 };
        s16 scale_parts[6];

        rot_parts[0] = rot_y;
        pos_parts[0] = (s32)((u32)pos_x << BH_CS_FIXED16_SHIFT);
        pos_parts[2] = (s32)((u32)pos_z << BH_CS_FIXED16_SHIFT);
        scale_parts[0] = BH_CS_DOOR_ROOT_SCALE;
        scale_parts[1] = BH_CS_DOOR_ROOT_SCALE;
        scale_parts[2] = BH_CS_DOOR_ROOT_SCALE;

        switch (door->anim_type) {
        case BH_CS_DOOR_ANIM_ROTATE:
            rot_parts[3] = (u16)(s16)(s32)(((f64)((f32)gCsData_0129 * BH_CS_FIXED16_SCALE_F)) /
                                            BH_CS_ANGLE_HALF_CIRCLE_D);
            pos_parts[3] = (s32)((u32)door->offset_x << BH_CS_FIXED16_SHIFT);
            pos_parts[5] = (s32)((u32)door->offset_z << BH_CS_FIXED16_SHIFT);
            break;

        case BH_CS_DOOR_ANIM_SLIDE_X:
            pos_parts[3] = (s32)((u32)(door->offset_x + gCsData_0129) << BH_CS_FIXED16_SHIFT);
            pos_parts[5] = (s32)((u32)door->offset_z << BH_CS_FIXED16_SHIFT);
            break;

        case BH_CS_DOOR_ANIM_SLIDE_Y:
            pos_parts[3] = (s32)((u32)door->offset_x << BH_CS_FIXED16_SHIFT);
            pos_parts[4] = (s32)((u32)gCsData_0129 << BH_CS_FIXED16_SHIFT);
            pos_parts[5] = (s32)((u32)door->offset_z << BH_CS_FIXED16_SHIFT);
            break;

        default:
            osSyncPrintf("Invalid Door Animation Type\n");
            break;
        }

        scale_parts[3] = BH_CS_DOOR_LEAF_SCALE;
        scale_parts[4] = BH_CS_DOOR_LEAF_SCALE;
        scale_parts[5] = BH_CS_DOOR_LEAF_SCALE;

        Cs_Task_047(BH_CS_DOOR_PART_COUNT, rot_parts, pos_parts, scale_parts,
                    Cs_AddrToPtr(mesh_table[tile_type]));

        if (door->frame_dl != 0U) {
            s32 frame_mtx = Cs_AllocMtxAddr();

            Cs_EmitGfx(BH_CS_GFX_DP_SETOTHERMODE_H_TEX, BH_CS_DOOR_TEXLUT_RGBA16);
            Cs_Task_050(Cs_AddrToPtr(door->frame_dl),
                        (s32)((u32)pos_x << BH_CS_FIXED16_SHIFT), 0,
                        (s32)((u32)(base_z - BH_CS_TILE_HALF) << BH_CS_FIXED16_SHIFT),
                        0U, rot_y, 0U, frame_mtx, BH_CS_DOOR_MTX_FLAG, BH_CS_DOOR_ROOT_SCALE);
            Cs_EmitGfx(BH_CS_GFX_DP_SETOTHERMODE_H_TEX, 0U);
        }
    } else {
        s32 tile_mtx = Cs_AllocMtxAddr();

        Cs_Task_050(Cs_AddrToPtr(mesh_table[tile_type]),
                    (s32)((u32)pos_x << BH_CS_FIXED16_SHIFT), 0,
                    (s32)((u32)pos_z << BH_CS_FIXED16_SHIFT),
                    0U, rot_y, 0U, tile_mtx, BH_CS_DOOR_MTX_FLAG, BH_CS_DOOR_ROOT_SCALE);
    }
}

void Cs_Task_033(void) {
    s32 col;
    s32 row;

    for (col = gCsData_0110 - 1; col >= 0; col--) {
        for (row = gCsData_0111 - 1; row >= 0; row--) {
            Cs_Task_032(col, row);
        }
    }
}

void Cs_Task_034(void) {
    s32 col;
    s32 row;

    for (col = gCsData_0110 - 1; col >= 0; col--) {
        for (row = 0; row < gCsData_0111; row++) {
            Cs_Task_032(col, row);
        }
    }
}

void Cs_Task_035(void) {
    s32 col;
    s32 row;

    for (col = 0; col < gCsData_0110; col++) {
        for (row = gCsData_0111 - 1; row >= 0; row--) {
            Cs_Task_032(col, row);
        }
    }
}
