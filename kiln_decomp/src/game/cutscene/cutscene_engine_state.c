/* Interior room tile traversal orders, object render passes, debug bounds overlays, and articulated sub-part display list emission. */
#include "game_api.h"
#include "cutscene/cutscene_engine_state.h"

STATIC_ASSERT(sizeof(BhCsStateGfxCmd) == 8, "BhCsStateGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCsStateObjectTypeInfo) == 0x48, "BhCsStateObjectTypeInfo must be 0x48 bytes");
STATIC_ASSERT(sizeof(BhCsStateObjectInstance) == 0x30, "BhCsStateObjectInstance must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhCsStatePowerupInfo) == 0x0C, "BhCsStatePowerupInfo must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhCsStateEraTriggerRow) == 0x2C, "BhCsStateEraTriggerRow must be 0x2C bytes");
STATIC_ASSERT(sizeof(BhCsStateVec3f) == 0x0C, "BhCsStateVec3f must be 0x0C bytes");

/* Converts a 32-bit guest virtual address integer into a host pointer without casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsStateAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Tests a world bitmask pair via BhWorld_TestBitmaskPair's real two-argument ABI. */
static s32 Cs_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    BhCsStateBitmaskBridge bridge;

    bridge.sdk_decl_fn = BhWorld_TestBitmaskPair;
    return bridge.test_fn(group_idx, bit_idx);
}

/* Appends one 8-byte RSP/RDP display list command pair to gBhState_0023. */
static void Cs_EmitGfx(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    BhCsStateGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhCsStateGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Allocates one 0x40-byte matrix slot from gBhState_0024 and returns its guest address. */
static s32 Cs_AllocMtxAddr(void) {
    s32 mtx_addr = gBhState_0024;

    gBhState_0024 += BH_CS_STATE_MTX_BYTES;
    return mtx_addr;
}

/* Converts a floating-point degree angle to a 16-bit fixed-point binary angle. */
static u16 Cs_DegToFixed16(f32 deg) {
    return (u16)(s16)(s32)(((f64)deg * BH_CS_STATE_ANGLE_HALF_FIXED_F) / BH_CS_STATE_ANGLE_HALF_DEG_D);
}

/* Computes the frustum-culling bounding radius from an object's width and depth. */
static u16 Cs_ComputeObjCullRadius(const BhCsStateObjectTypeInfo *type_info) {
    f32 width = (f32)type_info->width;
    f32 depth = (f32)type_info->depth;
    s32 half_max = (depth < width) ? (s32)(width / 2.0f) : (s32)(depth / 2.0f);

    return (u16)(u32)((f64)half_max * BH_CS_STATE_CULL_RADIUS_SCALE);
}

/* Emits display list commands and matrices for a single room object instance. */
static void Cs_RenderObjectInstance(const BhCsStateObjectInstance *inst,
                                    const BhCsStateObjectTypeInfo *type_info,
                                    void *model_ptr) {
    s32 base_x = ((s32)inst->pos_x - BH_CS_STATE_TILE_OFFSET) << BH_CS_STATE_FIXED16_SHIFT;
    s32 base_y = (s32)inst->pos_y << BH_CS_STATE_FIXED16_SHIFT;
    s32 base_z = ((s32)inst->pos_z - BH_CS_STATE_TILE_OFFSET) << BH_CS_STATE_FIXED16_SHIFT;
    u16 quad_yaw = (u16)(inst->rot_quadrant << BH_CS_STATE_ROT_QUAD_SHIFT);
    u32 flags_40 = type_info->flags_40;

    if ((flags_40 & BH_CS_STATE_OBJ_F40_ARTICULATED) != 0U) {
        u16 rots[6];
        s32 pos[6];
        s16 scales[6];

        rots[0] = quad_yaw;
        rots[1] = 0U;
        rots[2] = 0U;
        rots[3] = Cs_DegToFixed16(inst->rot_y);
        rots[4] = Cs_DegToFixed16(inst->rot_z);
        rots[5] = Cs_DegToFixed16(inst->rot_x);

        pos[0] = base_x;
        pos[1] = base_y;
        pos[2] = base_z;
        pos[3] = (s32)(inst->offset_x * BH_CS_STATE_FIXED16_F);
        pos[4] = (s32)(inst->offset_y * BH_CS_STATE_FIXED16_F);
        pos[5] = (s32)(inst->offset_z * BH_CS_STATE_FIXED16_F);

        scales[0] = BH_CS_STATE_ROOT_SCALE;
        scales[1] = BH_CS_STATE_ROOT_SCALE;
        scales[2] = BH_CS_STATE_ROOT_SCALE;
        scales[3] = BH_CS_STATE_LEAF_SCALE;
        scales[4] = BH_CS_STATE_LEAF_SCALE;
        scales[5] = BH_CS_STATE_LEAF_SCALE;

        Cs_Task_047(1, rots, pos, scales, model_ptr);
    } else if ((((flags_40 & BH_CS_STATE_OBJ_F40_ALT_IF_ON) != 0U) &&
                ((inst->flags_2E & BH_CS_STATE_INST_FLAG_ACTIVE) != 0U)) ||
               (((flags_40 & BH_CS_STATE_OBJ_F40_ALT_IF_OFF) != 0U) &&
                ((inst->flags_2E & BH_CS_STATE_INST_FLAG_ACTIVE) == 0U))) {
        s32 primary_mtx = Cs_AllocMtxAddr();
        s32 secondary_mtx;

        Cs_Task_050(model_ptr,
                    (s32)(inst->offset_x * BH_CS_STATE_FIXED16_F) + base_x,
                    (s32)(inst->offset_y * BH_CS_STATE_FIXED16_F) + base_y,
                    (s32)(inst->offset_z * BH_CS_STATE_FIXED16_F) + base_z,
                    0U, quad_yaw, 0U, primary_mtx, 0, BH_CS_STATE_ROOT_SCALE);

        secondary_mtx = Cs_AllocMtxAddr();
        Cs_Task_050(Cs_AddrToPtr(type_info->alt_model_04),
                    (s32)type_info->init_pos_x_2C << BH_CS_STATE_FIXED16_SHIFT,
                    (s32)type_info->init_pos_y_2E << BH_CS_STATE_FIXED16_SHIFT,
                    (s32)type_info->init_pos_z_30 << BH_CS_STATE_FIXED16_SHIFT,
                    0U, 0U, 0U, secondary_mtx, 1, BH_CS_STATE_LEAF_SCALE);

        Cs_EmitGfx(BH_CS_STATE_GFX_SP_POPMTX, 0U);
    } else {
        s32 mtx_addr = Cs_AllocMtxAddr();

        Cs_Task_050(model_ptr,
                    (s32)(inst->offset_x * BH_CS_STATE_FIXED16_F) + base_x,
                    (s32)(inst->offset_y * BH_CS_STATE_FIXED16_F) + base_y,
                    (s32)(inst->offset_z * BH_CS_STATE_FIXED16_F) + base_z,
                    Cs_DegToFixed16(inst->rot_x),
                    (u16)(quad_yaw + Cs_DegToFixed16(inst->rot_y)),
                    Cs_DegToFixed16(inst->rot_z),
                    mtx_addr, 1, BH_CS_STATE_ROOT_SCALE);
    }
}

void Cs_Task_036(void) {
    s32 col;
    s32 row;

    for (col = 0; col < gCsData_0110; col++) {
        for (row = 0; row < gCsData_0111; row++) {
            Cs_Task_032(col, row);
        }
    }
}

void Cs_Task_037(void) {
    s32 row;
    s32 col;

    for (row = gCsData_0111 - 1; row >= 0; row--) {
        for (col = 0; col < gCsData_0110; col++) {
            Cs_Task_032(col, row);
        }
    }
}

void Cs_Task_038(void) {
    s32 row;
    s32 col;

    for (row = gCsData_0111 - 1; row >= 0; row--) {
        for (col = gCsData_0110 - 1; col >= 0; col--) {
            Cs_Task_032(col, row);
        }
    }
}

void Cs_Task_039(void) {
    s32 row;
    s32 col;

    for (row = 0; row < gCsData_0111; row++) {
        for (col = 0; col < gCsData_0110; col++) {
            Cs_Task_032(col, row);
        }
    }
}

void Cs_Task_040(void) {
    s32 row;
    s32 col;

    for (row = 0; row < gCsData_0111; row++) {
        for (col = gCsData_0110 - 1; col >= 0; col--) {
            Cs_Task_032(col, row);
        }
    }
}

void Cs_Task_041(s32 obj_idx) {
    void *insts_raw = &gCsData_0169;
    const BhCsStateObjectInstance *instances = insts_raw;
    const BhCsStateObjectInstance *inst;
    s16 base_x;
    s16 base_z;
    s16 pos_y;
    s16 x_pos;
    s16 x_neg;
    s16 z_pos;
    s16 z_neg;

    if (gBhState_0004 != BH_CS_STATE_ERA_SIBERIA) {
        return;
    }

    inst = &instances[obj_idx];
    if ((inst->type_id != BH_CS_STATE_OBJ_FORCEFIELD) ||
        (gBhState_0395 != BH_CS_STATE_STAGE_SIBERIA_20)) {
        return;
    }

    if (Cs_TestBitmaskPair(BH_CS_STATE_WFLAG_GROUP_0, BH_CS_STATE_WFLAG_FORCEFIELD_OFF) != 0) {
        return;
    }

    base_x = (s16)(inst->pos_x - BH_CS_STATE_TILE_OFFSET);
    base_z = (s16)(inst->pos_z - BH_CS_STATE_TILE_OFFSET);
    pos_y = (s16)(s32)(inst->offset_y +
                       (f32)(inst->pos_y - BH_CS_STATE_TILE_OFFSET) +
                       BH_CS_STATE_FORCEFIELD_Y_OFFSET);
    x_pos = (s16)(base_x + BH_CS_STATE_FORCEFIELD_HALF_SPAN);
    x_neg = (s16)(base_x - BH_CS_STATE_FORCEFIELD_HALF_SPAN);
    z_pos = (s16)(base_z + BH_CS_STATE_FORCEFIELD_HALF_SPAN);
    z_neg = (s16)(base_z - BH_CS_STATE_FORCEFIELD_HALF_SPAN);

    gCsData_0005 = (u32)Cs_Task_172(x_pos, pos_y, z_pos,
                                    BH_CS_STATE_FORCEFIELD_P3, 0U, BH_CS_STATE_FORCEFIELD_P5,
                                    0U, 0U, BH_CS_STATE_FORCEFIELD_P8,
                                    0U, BH_CS_STATE_FORCEFIELD_P10, BH_CS_STATE_FORCEFIELD_P11);
    gCsData_0006 = (u32)Cs_Task_172(x_neg, pos_y, z_neg,
                                    BH_CS_STATE_FORCEFIELD_P3, 0U, BH_CS_STATE_FORCEFIELD_P5,
                                    0U, 0U, BH_CS_STATE_FORCEFIELD_P8,
                                    0U, BH_CS_STATE_FORCEFIELD_P10, BH_CS_STATE_FORCEFIELD_P11);
    gCsData_0007 = (u32)Cs_Task_172(x_pos, pos_y, z_neg,
                                    BH_CS_STATE_FORCEFIELD_P3, 0U, BH_CS_STATE_FORCEFIELD_P5,
                                    0U, 0U, BH_CS_STATE_FORCEFIELD_P8,
                                    0U, BH_CS_STATE_FORCEFIELD_P10, BH_CS_STATE_FORCEFIELD_P11);
    gCsData_0008 = (u32)Cs_Task_172(x_neg, pos_y, z_pos,
                                    BH_CS_STATE_FORCEFIELD_P3, 0U, BH_CS_STATE_FORCEFIELD_P5,
                                    0U, 0U, BH_CS_STATE_FORCEFIELD_P8,
                                    0U, BH_CS_STATE_FORCEFIELD_P10, BH_CS_STATE_FORCEFIELD_P11);
}

void Cs_Task_042(void) {
    void *insts_raw = &gCsData_0169;
    const BhCsStateObjectInstance *instances = insts_raw;
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsStateObjectTypeInfo *obj_types = types_raw;
    s32 i;

    Cs_EmitGfx(BH_CS_STATE_GFX_COMBINE_TEX_HI, BH_CS_STATE_GFX_COMBINE_TEX_LO);
    Cs_EmitGfx(BH_CS_STATE_GFX_SET_OTHR_H_LUT, BH_CS_STATE_GFX_LUT_RGBA16);

    for (i = 0; i < gCsData_0161; i++) {
        const BhCsStateObjectInstance *inst = &instances[i];
        const BhCsStateObjectTypeInfo *type_info = &obj_types[inst->type_id];

        if ((type_info->flags_44 & BH_CS_STATE_OBJ_F44_TRANSPARENT) != 0U) {
            u16 radius = Cs_ComputeObjCullRadius(type_info);

            if (Cs_Task_093((s16)(inst->pos_x - BH_CS_STATE_TILE_OFFSET),
                            inst->pos_y,
                            (s16)(inst->pos_z - BH_CS_STATE_TILE_OFFSET),
                            radius,
                            BH_CS_STATE_FRUSTUM_SECTOR) != 0) {
                Cs_RenderObjectInstance(inst, type_info, Cs_AddrToPtr(type_info->model_id_00));
            }
        }
    }
}

void Cs_Task_043(void) {
    void *insts_raw = &gCsData_0169;
    const BhCsStateObjectInstance *instances = insts_raw;
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsStateObjectTypeInfo *obj_types = types_raw;
    void *pal_table_raw = Cs_AddrToPtr(gCsData_0123);
    const u32 *pal_table = pal_table_raw;
    void *pal_base_raw = &gCsData_0108;
    u16 *pal_base = pal_base_raw;
    s32 i;

    Cs_EmitGfx(BH_CS_STATE_GFX_COMBINE_TEX_HI, BH_CS_STATE_GFX_COMBINE_TEX_LO);
    Cs_EmitGfx(BH_CS_STATE_GFX_SET_OTHR_H_LUT, 0U);

    if (gCsFlt_0005 < BH_CS_STATE_YAW_180) {
        if (gCsFlt_0005 < BH_CS_STATE_YAW_90) {
            if (gCsFlt_0005 < BH_CS_STATE_YAW_45) {
                Cs_Task_039();
            } else {
                Cs_Task_036();
            }
        } else if (gCsFlt_0005 < BH_CS_STATE_YAW_135) {
            Cs_Task_035();
        } else {
            Cs_Task_037();
        }
    } else if (gCsFlt_0005 < BH_CS_STATE_YAW_270) {
        if (gCsFlt_0005 < BH_CS_STATE_YAW_225) {
            Cs_Task_038();
        } else {
            Cs_Task_033();
        }
    } else if (gCsFlt_0005 < BH_CS_STATE_YAW_315) {
        Cs_Task_034();
    } else {
        Cs_Task_040();
    }

    Cs_EmitGfx(BH_CS_STATE_GFX_SET_OTHR_H_LUT, BH_CS_STATE_GFX_LUT_RGBA16);

    for (i = 0; i < gCsData_0161; i++) {
        const BhCsStateObjectInstance *inst = &instances[i];
        u8 type_id = inst->type_id;
        const BhCsStateObjectTypeInfo *type_info = &obj_types[type_id];

        if ((type_info->flags_44 & BH_CS_STATE_OBJ_F44_TRANSPARENT) == 0U) {
            if (type_id == BH_CS_STATE_OBJ_CHARACTER) {
                u16 radius = Cs_ComputeObjCullRadius(type_info);

                if (Cs_Task_093((s16)(inst->pos_x - BH_CS_STATE_TILE_OFFSET),
                                inst->pos_y,
                                (s16)(inst->pos_z - BH_CS_STATE_TILE_OFFSET),
                                radius,
                                BH_CS_STATE_FRUSTUM_SECTOR) != 0) {
                    Cs_Task_116((s16)(inst->pos_x - BH_CS_STATE_TILE_OFFSET),
                                inst->pos_y,
                                (s16)(inst->pos_z - BH_CS_STATE_TILE_OFFSET),
                                (s16)(inst->rot_quadrant << BH_CS_STATE_ROT_QUAD_SHIFT));
                }
            } else {
                u32 model_addr = (((type_info->flags_40 & BH_CS_STATE_OBJ_F40_MODEL_ALT) != 0U) &&
                                  ((inst->flags_2E & BH_CS_STATE_INST_FLAG_ACTIVE) != 0U))
                                     ? type_info->alt_model_04
                                     : type_info->model_id_00;
                void *model_ptr = Cs_AddrToPtr(model_addr);

                if (model_ptr != NULL) {
                    u16 radius = Cs_ComputeObjCullRadius(type_info);

                    if (Cs_Task_093((s16)(inst->pos_x - BH_CS_STATE_TILE_OFFSET),
                                    inst->pos_y,
                                    (s16)(inst->pos_z - BH_CS_STATE_TILE_OFFSET),
                                    radius,
                                    BH_CS_STATE_FRUSTUM_SECTOR) != 0) {
                        if (type_id == BH_CS_STATE_OBJ_LARGE_PROP) {
                            s32 pal_idx = (s32)(inst->flags_2C & BH_CS_STATE_ITEM_INDEX_MASK) >>
                                          BH_CS_STATE_ITEM_INDEX_SHIFT;
                            s32 mtx_addr;

                            Cs_EmitGfx(BH_CS_STATE_GFX_SET_OTHR_H_LUT, 0U);
                            Cs_EmitGfx(BH_CS_STATE_GFX_MOVEWORD_SEG_6,
                                       Cs_PtrToAddr(&pal_base[pal_table[pal_idx]]));

                            mtx_addr = Cs_AllocMtxAddr();
                            Cs_Task_050(model_ptr,
                                        (s32)(inst->offset_x * BH_CS_STATE_FIXED16_F) +
                                            (((s32)inst->pos_x - BH_CS_STATE_TILE_OFFSET) << BH_CS_STATE_FIXED16_SHIFT),
                                        (s32)(inst->offset_y * BH_CS_STATE_FIXED16_F) +
                                            ((s32)inst->pos_y << BH_CS_STATE_FIXED16_SHIFT),
                                        (s32)(inst->offset_z * BH_CS_STATE_FIXED16_F) +
                                            (((s32)inst->pos_z - BH_CS_STATE_TILE_OFFSET) << BH_CS_STATE_FIXED16_SHIFT),
                                        0U, (u16)(inst->rot_quadrant << BH_CS_STATE_ROT_QUAD_SHIFT), 0U,
                                        mtx_addr, 1, BH_CS_STATE_ROOT_SCALE);

                            Cs_EmitGfx(BH_CS_STATE_GFX_SET_OTHR_H_LUT, BH_CS_STATE_GFX_LUT_RGBA16);
                        } else {
                            Cs_RenderObjectInstance(inst, type_info, model_ptr);
                        }
                    }
                }
            }

            if (i == gCsData_0135) {
                s32 dbg_mode = gCsData_0133;

                if ((dbg_mode == BH_CS_STATE_DBG_PRESSURE_PLATE) &&
                    ((type_info->flags_40 & BH_CS_STATE_OBJ_F40_WALK_TO) != 0U)) {
                    Cs_Task_046(i);
                }
                if ((dbg_mode == BH_CS_STATE_DBG_BOUNDS_A) || (dbg_mode == BH_CS_STATE_DBG_BOUNDS_B)) {
                    Cs_Task_045(i);
                }
                if (dbg_mode == BH_CS_STATE_DBG_WALK_TO) {
                    Cs_Task_044(i);
                }
            }
        }
    }

    if (gCsData_0133 == BH_CS_STATE_DBG_DOOR_SPAWN) {
        void *door_raw = Cs_AddrToPtr(gCsData_0124);
        const BhCsStateRoomDoorInfo *door = door_raw;

        Cs_Task_029(BH_CS_STATE_DBG_WALK_SIZE,
                    BH_CS_STATE_DBG_WALK_SIZE,
                    door->spawn_x + gCsData_0125,
                    BH_CS_STATE_DBG_WALK_Y,
                    door->spawn_z,
                    BH_CS_STATE_DBG_COLOR_BRIGHT,
                    BH_CS_STATE_DBG_COLOR_BRIGHT,
                    0U);
    }

    if ((gCsData_0116 & BH_CS_STATE_FLAG_SHOW_PICKUP) != 0) {
        void *pickup_raw = &gCsData_0157;
        const BhCsStateVec3f *pickup_pos = pickup_raw;
        s32 item_idx = (s32)(gCsData_0156 & BH_CS_STATE_ITEM_INDEX_MASK) >>
                       BH_CS_STATE_ITEM_INDEX_SHIFT;

        if ((gCsData_0156 & BH_CS_STATE_ITEM_KIND_MASK) == BH_CS_STATE_ITEM_KIND_POWERUP) {
            void *powerups_raw = &gCsData_0009;
            const BhCsStatePowerupInfo *powerups = powerups_raw;
            const BhCsStatePowerupInfo *powerup = &powerups[item_idx];

            if (powerup->render_as_model != 0U) {
                s32 mtx_addr;

                Cs_EmitGfx(BH_CS_STATE_GFX_COMBINE_SHADE_HI, BH_CS_STATE_GFX_COMBINE_SHADE_LO);
                mtx_addr = Cs_AllocMtxAddr();
                Cs_Task_050(Cs_AddrToPtr(powerup->model_dl),
                            (s32)(pickup_pos->x * BH_CS_STATE_FIXED16_F),
                            (s32)(pickup_pos->y * BH_CS_STATE_FIXED16_F),
                            (s32)(pickup_pos->z * BH_CS_STATE_FIXED16_F),
                            0U, (u16)gCsData_0152, 0U, mtx_addr, 1, BH_CS_STATE_ROOT_SCALE);
                Cs_EmitGfx(BH_CS_STATE_GFX_COMBINE_TEX_HI, BH_CS_STATE_GFX_COMBINE_TEX_LO);
            } else {
                Cs_Task_221((s16)(s32)pickup_pos->x,
                            (s16)(s32)pickup_pos->y,
                            (s16)(s32)pickup_pos->z,
                            BH_CS_STATE_PICKUP_SPRITE_SCALE,
                            (u8)item_idx);
            }
        } else {
            void *era_table_raw = &gCsData_0010;
            const BhCsStateEraTriggerRow *era_table = era_table_raw;
            s32 mtx_addr = Cs_AllocMtxAddr();

            Cs_Task_050(Cs_AddrToPtr(era_table[gBhState_0004].entries[item_idx]),
                        (s32)(pickup_pos->x * BH_CS_STATE_FIXED16_F),
                        (s32)(pickup_pos->y * BH_CS_STATE_FIXED16_F),
                        (s32)(pickup_pos->z * BH_CS_STATE_FIXED16_F),
                        0U, (u16)gCsData_0152, 0U, mtx_addr, 1, BH_CS_STATE_ROOT_SCALE);
        }

        Cs_EmitGfx(BH_CS_STATE_GFX_MOVEWORD_SEG_0, BH_CS_STATE_GFX_SEG0_BASE_VAL);
        Cs_EmitGfx(BH_CS_STATE_GFX_MOVEMEM_L0, Cs_PtrToAddr(&gCsData_0003));
        Cs_EmitGfx(BH_CS_STATE_GFX_MOVEMEM_L1, Cs_PtrToAddr(&gCsData_0004));
        Cs_EmitGfx(BH_CS_STATE_GFX_MOVEMEM_L2, Cs_PtrToAddr(&gCsData_0002));
    }
}

void Cs_Task_044(s32 obj_idx) {
    void *insts_raw = &gCsData_0169;
    const BhCsStateObjectInstance *instances = insts_raw;
    const BhCsStateObjectInstance *inst = &instances[obj_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsStateObjectTypeInfo *obj_types = types_raw;
    const BhCsStateObjectTypeInfo *type_info = &obj_types[inst->type_id];
    s16 target_x = inst->pos_x;
    s16 target_z = inst->pos_z;

    switch (inst->rot_quadrant) {
    case BH_CS_STATE_QUADRANT_NORTH:
        target_x = (s16)(target_x + type_info->walk_to_x_off);
        target_z = (s16)(target_z + type_info->walk_to_z_off);
        break;

    case BH_CS_STATE_QUADRANT_EAST:
        target_x = (s16)(target_x + type_info->walk_to_z_off);
        target_z = (s16)(target_z - type_info->walk_to_x_off);
        break;

    case BH_CS_STATE_QUADRANT_SOUTH:
        target_x = (s16)(target_x - type_info->walk_to_x_off);
        target_z = (s16)(target_z - type_info->walk_to_z_off);
        break;

    case BH_CS_STATE_QUADRANT_WEST:
        target_x = (s16)(target_x - type_info->walk_to_z_off);
        target_z = (s16)(target_z + type_info->walk_to_x_off);
        break;

    default:
        break;
    }

    Cs_Task_029(BH_CS_STATE_DBG_WALK_SIZE,
                BH_CS_STATE_DBG_WALK_SIZE,
                (s32)target_x - BH_CS_STATE_TILE_OFFSET,
                BH_CS_STATE_DBG_WALK_Y,
                (s32)target_z - BH_CS_STATE_TILE_OFFSET,
                BH_CS_STATE_DBG_COLOR_BRIGHT,
                BH_CS_STATE_DBG_COLOR_BRIGHT,
                0U);
}

void Cs_Task_045(s32 obj_idx) {
    void *insts_raw = &gCsData_0169;
    const BhCsStateObjectInstance *instances = insts_raw;
    const BhCsStateObjectInstance *inst = &instances[obj_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsStateObjectTypeInfo *obj_types = types_raw;
    const BhCsStateObjectTypeInfo *type_info = &obj_types[inst->type_id];
    s16 pos_x = inst->pos_x;
    s16 pos_z = inst->pos_z;
    s32 box_w = 0;
    s32 box_d = 0;
    s32 ext_x = 0;
    s32 ext_z = 0;
    s32 ext_w = 0;
    s32 ext_d = 0;

    switch (inst->rot_quadrant) {
    case BH_CS_STATE_QUADRANT_NORTH:
        box_w = (s32)type_info->width;
        box_d = (s32)type_info->depth;
        ext_x = (s32)type_info->sub_x_offset;
        ext_z = (s32)type_info->sub_z_offset;
        ext_w = (s32)type_info->sub_width;
        ext_d = (s32)type_info->sub_depth;
        break;

    case BH_CS_STATE_QUADRANT_EAST:
        box_w = (s32)type_info->depth;
        box_d = (s32)type_info->width;
        ext_x = (s32)type_info->sub_z_offset;
        ext_z = -(s32)type_info->sub_x_offset;
        ext_w = (s32)type_info->sub_depth;
        ext_d = (s32)type_info->sub_width;
        break;

    case BH_CS_STATE_QUADRANT_SOUTH:
        box_w = (s32)type_info->width;
        box_d = (s32)type_info->depth;
        ext_x = -(s32)type_info->sub_x_offset;
        ext_z = -(s32)type_info->sub_z_offset;
        ext_w = (s32)type_info->sub_width;
        ext_d = (s32)type_info->sub_depth;
        break;

    case BH_CS_STATE_QUADRANT_WEST:
        box_w = (s32)type_info->depth;
        box_d = (s32)type_info->width;
        ext_x = -(s32)type_info->sub_z_offset;
        ext_z = (s32)type_info->sub_x_offset;
        ext_w = (s32)type_info->sub_depth;
        ext_d = (s32)type_info->sub_width;
        break;

    default:
        break;
    }

    Cs_Task_029(box_w, box_d,
                (s32)pos_x - BH_CS_STATE_TILE_OFFSET,
                BH_CS_STATE_DBG_BOUNDS_Y,
                (s32)pos_z - BH_CS_STATE_TILE_OFFSET,
                0U, BH_CS_STATE_DBG_COLOR_BRIGHT, 0U);

    if ((type_info->flags_40 & BH_CS_STATE_OBJ_F40_EXT_BOX) != 0U) {
        Cs_Task_029(ext_w, ext_d,
                    ((s32)pos_x + ext_x) - BH_CS_STATE_TILE_OFFSET,
                    BH_CS_STATE_DBG_EXT_Y,
                    ((s32)pos_z + ext_z) - BH_CS_STATE_TILE_OFFSET,
                    0U, 0U, BH_CS_STATE_DBG_COLOR_BRIGHT);
    }
}

void Cs_Task_046(s32 obj_idx) {
    void *insts_raw = &gCsData_0169;
    const BhCsStateObjectInstance *instances = insts_raw;
    const BhCsStateObjectInstance *inst = &instances[obj_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsStateObjectTypeInfo *obj_types = types_raw;
    const BhCsStateObjectTypeInfo *type_info = &obj_types[inst->type_id];
    s32 half_depth = (s32)type_info->depth / 2;
    s16 plate_off = type_info->plate_offset;
    s16 plate_width = type_info->plate_width;
    s32 quad_w = 0;
    s32 quad_d = 0;
    s32 quad_x = 0;
    s32 quad_z = 0;

    switch (inst->rot_quadrant) {
    case BH_CS_STATE_QUADRANT_NORTH:
        quad_w = (s32)plate_width;
        quad_d = BH_CS_STATE_DBG_PLATE_THICKNESS;
        quad_x = (s32)inst->pos_x + (s32)plate_off;
        quad_z = (s32)inst->pos_z + half_depth + BH_CS_STATE_DBG_PLATE_THICKNESS;
        break;

    case BH_CS_STATE_QUADRANT_EAST:
        quad_w = BH_CS_STATE_DBG_PLATE_THICKNESS;
        quad_d = (s32)plate_width;
        quad_x = (s32)inst->pos_x + half_depth + BH_CS_STATE_DBG_PLATE_THICKNESS;
        quad_z = (s32)inst->pos_z - (s32)plate_off;
        break;

    case BH_CS_STATE_QUADRANT_SOUTH:
        quad_w = (s32)plate_width;
        quad_d = BH_CS_STATE_DBG_PLATE_THICKNESS;
        quad_x = (s32)inst->pos_x - (s32)plate_off;
        quad_z = ((s32)inst->pos_z - half_depth) - BH_CS_STATE_DBG_PLATE_THICKNESS;
        break;

    case BH_CS_STATE_QUADRANT_WEST:
        quad_w = BH_CS_STATE_DBG_PLATE_THICKNESS;
        quad_d = (s32)plate_width;
        quad_x = ((s32)inst->pos_x - half_depth) - BH_CS_STATE_DBG_PLATE_THICKNESS;
        quad_z = (s32)inst->pos_z + (s32)plate_off;
        break;

    default:
        break;
    }

    Cs_Task_029(quad_w, quad_d,
                quad_x - BH_CS_STATE_TILE_OFFSET,
                BH_CS_STATE_DBG_PLATE_Y,
                quad_z - BH_CS_STATE_TILE_OFFSET,
                BH_CS_STATE_DBG_COLOR_BRIGHT, 0U, 0U);
}

void Cs_Task_047(s32 part_count, u16 *rot_parts, s32 *pos_parts, s16 *scale_parts, void *dl_addr) {
    s32 count = part_count & BH_CS_STATE_PART_COUNT_MASK;
    u32 mtx_bytes = (u32)(((count << BH_CS_STATE_PART_SHIFT) + BH_CS_STATE_PART_ALIGN_ADD) &
                          BH_CS_STATE_PART_ALIGN_MASK);
    void *mtx_buf_raw;
    s32 *mtx_buf;
    void *root_mtx_raw;
    s32 *root_mtx;
    s32 *pos_cursor;
    u16 *rot_cursor;
    s16 *scale_cursor;
    s32 *mtx_cursor;
    s32 i;

    /* Reserve space in the display list for segment 7 child matrices right after the two setup commands. */
    mtx_buf_raw = Cs_AddrToPtr(gBhState_0023 + ((u32)sizeof(BhCsStateGfxCmd) * 2U));
    Cs_EmitGfx(BH_CS_STATE_GFX_MOVEWORD_SEG_7, osVirtualToPhysical(mtx_buf_raw));
    Cs_EmitGfx(BH_CS_STATE_GFX_SP_DL_SEG7, BH_CS_STATE_SEG7_BASE + mtx_bytes);
    gBhState_0023 = Cs_PtrToAddr(mtx_buf_raw) + mtx_bytes;

    root_mtx_raw = Cs_AddrToPtr((u32)gBhState_0024);
    root_mtx = root_mtx_raw;
    Cs_Task_048(pos_parts, rot_parts, scale_parts, root_mtx);
    Cs_EmitGfx(BH_CS_STATE_GFX_SP_MTX_PUSH_LOAD, (u32)gBhState_0024 & BH_CS_STATE_K0_PHYS_MASK);
    gBhState_0024 += BH_CS_STATE_MTX_BYTES;

    mtx_buf = mtx_buf_raw;
    pos_cursor = pos_parts + BH_CS_STATE_PART_VEC_STRIDE;
    rot_cursor = rot_parts + BH_CS_STATE_PART_VEC_STRIDE;
    scale_cursor = scale_parts + BH_CS_STATE_PART_VEC_STRIDE;
    mtx_cursor = mtx_buf;

    for (i = 0; i < count; i++) {
        Cs_Task_049(pos_cursor, rot_cursor, scale_cursor, mtx_cursor);
        pos_cursor += BH_CS_STATE_PART_VEC_STRIDE;
        rot_cursor += BH_CS_STATE_PART_VEC_STRIDE;
        scale_cursor += BH_CS_STATE_PART_VEC_STRIDE;
        mtx_cursor += BH_CS_STATE_MTX_S32_STRIDE;
    }

    Cs_EmitGfx(BH_CS_STATE_GFX_SP_DL, Cs_PtrToAddr(dl_addr));
    Cs_EmitGfx(BH_CS_STATE_GFX_SP_POPMTX, 0U);
}
