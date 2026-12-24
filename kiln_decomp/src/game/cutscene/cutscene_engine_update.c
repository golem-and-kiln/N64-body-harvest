/* Fixed-point RSP matrix builders, room object effect dispatch, and per-frame cutscene object update loop. */
#include "game_api.h"
#include "cutscene/cutscene_engine_update.h"

STATIC_ASSERT(sizeof(CutsceneEngineUpdateBhCsGfxCmd) == 8, "BhCsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineUpdateBhCsObjectTypeInfo) == 0x48, "BhCsObjectTypeInfo must be 0x48 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineUpdateBhCsObjectInstance) == 0x30, "BhCsObjectInstance must be 0x30 bytes");

/* Converts a 32-bit guest virtual address integer into an opaque pointer without casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Invokes BhWorld_TestBitmaskPair using its real two-argument ABI. */
static s32 Cs_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCsBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Appends one 8-byte F3DEX display list command to gBhState_0023. */
static void Cs_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    CutsceneEngineUpdateBhCsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(CutsceneEngineUpdateBhCsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Initializes the 4th column/row translation slots, applies optional per-axis scale, and packs into RSP Mtx format. */
static void Cs_FinalizeAndPackMtx(s32 mtx[BH_CS_MTX_DIM][BH_CS_MTX_DIM], const s32 *pos, const s16 *scale, s32 *out_mtx) {
    s32 row;
    s32 out_idx = 0;

    mtx[0][3] = 0;
    mtx[1][3] = 0;
    mtx[2][3] = 0;
    mtx[3][3] = BH_CS_MTX_FIXED_ONE;

    if (pos != NULL) {
        mtx[3][0] = pos[0];
        mtx[3][1] = pos[1];
        mtx[3][2] = pos[2];
    } else {
        mtx[3][0] = 0;
        mtx[3][1] = 0;
        mtx[3][2] = 0;
    }

    if (scale != NULL) {
        s32 col;

        for (col = 0; col < 3; col++) {
            s32 s = scale[col];

            mtx[col][0] = (mtx[col][0] * s) >> BH_CS_MTX_SCALE_SHIFT;
            mtx[col][1] = (mtx[col][1] * s) >> BH_CS_MTX_SCALE_SHIFT;
            mtx[col][2] = (mtx[col][2] * s) >> BH_CS_MTX_SCALE_SHIFT;
        }
    }

    for (row = 0; row < BH_CS_MTX_DIM; row++) {
        s32 pair;

        for (pair = 0; pair < BH_CS_MTX_DIM; pair += 2) {
            u32 word_a = (u32)mtx[row][pair];
            u32 word_b = (u32)mtx[row][pair + 1];

            out_mtx[out_idx] = (s32)((word_a & BH_CS_MTX_HI_MASK) | ((word_b & BH_CS_MTX_HI_MASK) >> BH_CS_MTX_HALF_SHIFT));
            out_mtx[out_idx + BH_CS_MTX_PACKED_HALF_WORDS] =
                (s32)(((word_a & BH_CS_MTX_LO_MASK) << BH_CS_MTX_HALF_SHIFT) | (word_b & BH_CS_MTX_LO_MASK));
            out_idx++;
        }
    }
}

/* Sets the upper 3x3 submatrix of a 4x4 fixed-point matrix to identity. */
static void Cs_SetIdentityUpper3x3(s32 mtx[BH_CS_MTX_DIM][BH_CS_MTX_DIM]) {
    mtx[0][0] = BH_CS_MTX_FIXED_ONE;
    mtx[0][1] = 0;
    mtx[0][2] = 0;
    mtx[1][0] = 0;
    mtx[1][1] = BH_CS_MTX_FIXED_ONE;
    mtx[1][2] = 0;
    mtx[2][0] = 0;
    mtx[2][1] = 0;
    mtx[2][2] = BH_CS_MTX_FIXED_ONE;
}

/* Computes an object's facing-adjusted room effect spawn coordinates relative to room origin. */
static void Cs_CalcFacingEffectOrigin(
    const CutsceneEngineUpdateBhCsObjectInstance *inst,
    const CutsceneEngineUpdateBhCsObjectTypeInfo *type_info,
    s16 *out_x,
    s16 *out_y,
    s16 *out_z,
    s32 *out_dir_x,
    s32 *out_dir_z
) {
    s32 world_x = 0;
    s32 world_z = 0;
    s32 dir_x = 0;
    s32 dir_z = 0;

    switch (inst->facing) {
    case BH_CS_QUADRANT_0:
        dir_x = 1;
        world_x = type_info->effect_x_off + inst->pos_x;
        world_z = type_info->effect_z_off + inst->pos_z;
        break;

    case BH_CS_QUADRANT_1:
        dir_z = 1;
        world_x = type_info->effect_z_off + inst->pos_x;
        world_z = inst->pos_z - type_info->effect_x_off;
        break;

    case BH_CS_QUADRANT_2:
        dir_x = -1;
        world_x = inst->pos_x - type_info->effect_x_off;
        world_z = inst->pos_z - type_info->effect_z_off;
        break;

    case BH_CS_QUADRANT_3:
        dir_z = -1;
        world_x = inst->pos_x - type_info->effect_z_off;
        world_z = type_info->effect_x_off + inst->pos_z;
        break;

    default:
        break;
    }

    *out_x = (s16)(world_x - BH_CS_ROOM_ORIGIN_BIAS);
    *out_y = (s16)(type_info->effect_y_off + inst->pos_y);
    *out_z = (s16)(world_z - BH_CS_ROOM_ORIGIN_BIAS);
    if (out_dir_x != NULL) {
        *out_dir_x = dir_x;
    }
    if (out_dir_z != NULL) {
        *out_dir_z = dir_z;
    }
}

/* Plays a spatialized object sound effect using the instance's position block. */
static void Cs_PlayObjectSfx(CutsceneEngineUpdateBhCsObjectInstance *inst, s16 sfx_id) {
    void *inst_raw = inst;
    f32 *inst_pos_f32 = inst_raw;

    Audio_Routine_055(inst_pos_f32, sfx_id, 0.0f, 0, -1.0f);
}

/* Triggers one-shot or limited-repeat spatialized SFX on an object instance. */
static void Cs_PlayObjectLoopSfx(CutsceneEngineUpdateBhCsObjectInstance *inst, const CutsceneEngineUpdateBhCsObjectTypeInfo *type_info, s16 sfx_id) {
    if ((type_info->flags_40 & BH_CS_OBJ_F40_LIMITED_SFX) != 0U) {
        if ((s32)inst->sfx_count_0C < (s32)type_info->sfx_limit_16) {
            Cs_PlayObjectSfx(inst, sfx_id);
            inst->sfx_count_0C = (u16)(inst->sfx_count_0C + 1U);
        }
    } else {
        Cs_PlayObjectSfx(inst, sfx_id);
    }
}

void Cs_Task_048(s32 *pos, u16 *rot, s16 *scale, s32 *out_mtx) {
    s32 mtx[BH_CS_MTX_DIM][BH_CS_MTX_DIM];

    if (rot != NULL) {
        s32 cos_x = coss(rot[0]);
        s32 sin_x = sins(rot[0]);
        s32 cos_z = coss(rot[2]);
        s32 sin_z = sins(rot[2]);
        s32 cos_y = coss(rot[1]);
        s32 sin_y = sins(rot[1]);
        s32 sx_sz = (sin_x * sin_z) >> BH_CS_MTX_TRIG_SHIFT;
        s32 sx_cz = (sin_x * cos_z) >> BH_CS_MTX_TRIG_SHIFT;

        mtx[0][0] = ((cos_x * cos_y) >> BH_CS_MTX_TRIG_SHIFT) * 2;
        mtx[0][1] = ((cos_x * sin_y) >> BH_CS_MTX_TRIG_SHIFT) * 2;
        mtx[0][2] = sin_x * -2;
        mtx[1][0] = (((-cos_z * sin_y) >> BH_CS_MTX_TRIG_SHIFT) + ((sx_sz * cos_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
        mtx[1][1] = (((cos_z * cos_y) >> BH_CS_MTX_TRIG_SHIFT) + ((sx_sz * sin_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
        mtx[1][2] = ((sin_z * cos_x) >> BH_CS_MTX_TRIG_SHIFT) * 2;
        mtx[2][0] = (((sin_z * sin_y) >> BH_CS_MTX_TRIG_SHIFT) + ((sx_cz * cos_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
        mtx[2][1] = (((-sin_z * cos_y) >> BH_CS_MTX_TRIG_SHIFT) + ((sx_cz * sin_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
        mtx[2][2] = ((cos_x * cos_z) >> BH_CS_MTX_TRIG_SHIFT) * 2;
    } else {
        Cs_SetIdentityUpper3x3(mtx);
    }

    Cs_FinalizeAndPackMtx(mtx, pos, scale, out_mtx);
}

void Cs_Task_049(s32 *pos, u16 *rot, s16 *scale, s32 *out_mtx) {
    s32 mtx[BH_CS_MTX_DIM][BH_CS_MTX_DIM];

    if (rot != NULL) {
        s32 cos_x = coss(rot[0]);
        s32 sin_x = sins(rot[0]);
        s32 cos_z = coss(rot[2]);
        s32 sin_z = sins(rot[2]);
        s32 cos_y = coss(rot[1]);
        s32 sin_y = sins(rot[1]);
        s32 sz_sx = (sin_z * sin_x) >> BH_CS_MTX_TRIG_SHIFT;
        s32 cx_cz = (cos_x * cos_z) >> BH_CS_MTX_TRIG_SHIFT;
        s32 sx_cz = (sin_x * cos_z) >> BH_CS_MTX_TRIG_SHIFT;
        s32 cx_sz = (cos_x * sin_z) >> BH_CS_MTX_TRIG_SHIFT;

        mtx[0][0] = ((cos_x * cos_y) >> BH_CS_MTX_TRIG_SHIFT) * 2;
        mtx[1][0] = (sz_sx - ((cx_cz * sin_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
        mtx[2][0] = (sx_cz + ((cx_sz * sin_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
        mtx[0][1] = sin_y * 2;
        mtx[1][1] = ((cos_z * cos_y) >> BH_CS_MTX_TRIG_SHIFT) * 2;
        mtx[2][1] = ((-sin_z * cos_y) >> BH_CS_MTX_TRIG_SHIFT) * 2;
        mtx[0][2] = ((-sin_x * cos_y) >> BH_CS_MTX_TRIG_SHIFT) * 2;
        mtx[1][2] = (cx_sz + ((sx_cz * sin_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
        mtx[2][2] = (cx_cz - ((sz_sx * sin_y) >> BH_CS_MTX_TRIG_SHIFT)) * 2;
    } else {
        Cs_SetIdentityUpper3x3(mtx);
    }

    Cs_FinalizeAndPackMtx(mtx, pos, scale, out_mtx);
}

void Cs_Task_050(void *dl_ptr, s32 pos_x, s32 pos_y, s32 pos_z, u16 rot_z, u16 rot_x, u16 rot_y, s32 mtx_addr, s32 pop_mtx, s16 scale_val) {
    s32 pos[3];
    u16 rot[3];
    s16 scale[3];
    void *mtx_raw = Cs_AddrToPtr((u32)mtx_addr);
    s32 *mtx_out = mtx_raw;

    pos[0] = pos_x;
    pos[1] = pos_y;
    pos[2] = pos_z;
    rot[0] = rot_x;
    rot[1] = rot_y;
    rot[2] = rot_z;
    scale[0] = scale_val;
    scale[1] = scale_val;
    scale[2] = scale_val;

    Cs_Task_048(pos, rot, scale, mtx_out);
    Cs_EmitGfxCmd(BH_CS_GFX_SP_MTX_PUSH_LOAD, (u32)mtx_addr & BH_CS_K0_PHYS_MASK);
    Cs_EmitGfxCmd(BH_CS_GFX_SP_DL, Cs_PtrToAddr(dl_ptr));
    if (pop_mtx != 0) {
        Cs_EmitGfxCmd(BH_CS_GFX_SP_POPMTX, 0U);
    }
}

void Cs_Task_051(u8 inst_idx, f32 *out_width, f32 *out_depth) {
    void *insts_raw = &gCsData_0169;
    const CutsceneEngineUpdateBhCsObjectInstance *instances = insts_raw;
    const CutsceneEngineUpdateBhCsObjectInstance *inst = &instances[inst_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const CutsceneEngineUpdateBhCsObjectTypeInfo *obj_types = types_raw;
    const CutsceneEngineUpdateBhCsObjectTypeInfo *type_info = &obj_types[inst->type_id];

    if ((inst->facing == BH_CS_QUADRANT_0) || (inst->facing == BH_CS_QUADRANT_2)) {
        *out_width = (f32)type_info->width;
        *out_depth = (f32)type_info->depth;
        return;
    }

    *out_width = (f32)type_info->depth;
    *out_depth = (f32)type_info->width;
}

void Cs_Task_052(s32 inst_idx, u8 type_id) {
    void *insts_raw = &gCsData_0169;
    const CutsceneEngineUpdateBhCsObjectInstance *instances = insts_raw;
    const CutsceneEngineUpdateBhCsObjectInstance *inst = &instances[inst_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const CutsceneEngineUpdateBhCsObjectTypeInfo *obj_types = types_raw;
    const CutsceneEngineUpdateBhCsObjectTypeInfo *type_info = &obj_types[type_id];
    s16 fx_x;
    s16 fx_y;
    s16 fx_z;

    Cs_CalcFacingEffectOrigin(inst, type_info, &fx_x, &fx_y, &fx_z, NULL, NULL);

    if (type_info->effect_type == BH_CS_FX_DEBRIS) {
        (void)Cs_Task_178(BH_CS_FX_DEBRIS_LIFE, BH_CS_FX_DEBRIS_SPREAD, BH_CS_FX_DEBRIS_PARAM, fx_x, fx_y, fx_z);
    } else if (type_info->effect_type == BH_CS_FX_SPLASH) {
        Cs_Task_177(fx_x, fx_y, fx_z);
    }
}

void Cs_Task_053(s32 inst_idx, u8 type_id) {
    void *insts_raw = &gCsData_0169;
    CutsceneEngineUpdateBhCsObjectInstance *instances = insts_raw;
    CutsceneEngineUpdateBhCsObjectInstance *inst = &instances[inst_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const CutsceneEngineUpdateBhCsObjectTypeInfo *obj_types = types_raw;
    const CutsceneEngineUpdateBhCsObjectTypeInfo *type_info = &obj_types[type_id];
    s16 fx_x;
    s16 fx_y;
    s16 fx_z;
    s32 dir_x = 0;
    s32 dir_z = 0;

    Cs_CalcFacingEffectOrigin(inst, type_info, &fx_x, &fx_y, &fx_z, &dir_x, &dir_z);

    switch (type_info->effect_type) {
    case BH_CS_FX_FIRE:
        inst->effect_slot = Cs_Task_171(
            fx_x, fx_y, fx_z,
            BH_CS_FX_FIRE_SIZE, BH_CS_FX_FIRE_FULL_SCALE,
            BH_CS_FX_FIRE_R, BH_CS_FX_FIRE_G, BH_CS_FX_FIRE_B
        );
        break;

    case BH_CS_FX_BURST_SMALL:
        inst->effect_slot = Cs_Task_173(fx_x, fx_y, fx_z, BH_CS_FX_BURST_RADIUS_SMALL);
        break;

    case BH_CS_FX_BURST_LARGE:
        inst->effect_slot = Cs_Task_173(fx_x, fx_y, fx_z, BH_CS_FX_BURST_RADIUS_LARGE);
        break;

    case BH_CS_FX_GLOW:
        inst->effect_slot = (s16)Cs_Task_172(
            fx_x, fx_y, fx_z,
            BH_CS_FX_GLOW_RADIUS,
            BH_CS_FX_GLOW_R1, BH_CS_FX_GLOW_G1, BH_CS_FX_GLOW_B1,
            BH_CS_FX_GLOW_R2, BH_CS_FX_GLOW_G2, BH_CS_FX_GLOW_B2,
            BH_CS_FX_GLOW_ALPHA, BH_CS_FX_GLOW_FLAG
        );
        break;

    case BH_CS_FX_STREAM_SIDE:
        inst->effect_slot = Cs_Task_201(
            fx_x, fx_y, fx_z,
            (s8)(dir_z * BH_CS_FX_STREAM_SPEED), 0, (s8)(dir_x * BH_CS_FX_STREAM_SPEED),
            BH_CS_FX_STREAM_MODE_SIDE
        );
        break;

    case BH_CS_FX_STREAM_DOWN:
        inst->effect_slot = Cs_Task_201(
            fx_x, fx_y, fx_z,
            0, (s8)BH_CS_FX_STREAM_DOWN_VEL, 0,
            BH_CS_FX_STREAM_MODE_DOWN
        );
        break;

    default:
        break;
    }
}

void Cs_Task_054(s32 inst_idx, u8 type_id) {
    void *insts_raw = &gCsData_0169;
    const CutsceneEngineUpdateBhCsObjectInstance *instances = insts_raw;
    const CutsceneEngineUpdateBhCsObjectInstance *inst = &instances[inst_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const CutsceneEngineUpdateBhCsObjectTypeInfo *obj_types = types_raw;
    const CutsceneEngineUpdateBhCsObjectTypeInfo *type_info = &obj_types[type_id];

    switch (type_info->effect_type) {
    case BH_CS_FX_FIRE:
        Cs_Task_188((s8)(inst->effect_slot & 0xFF));
        break;

    case BH_CS_FX_BURST_SMALL:
    case BH_CS_FX_BURST_LARGE:
        Cs_Task_190(inst->effect_slot);
        break;

    case BH_CS_FX_GLOW:
        Cs_Task_189(inst->effect_slot);
        break;

    case BH_CS_FX_STREAM_SIDE:
    case BH_CS_FX_STREAM_DOWN:
        Cs_Task_203((s8)(inst->effect_slot & 0xFF));
        break;

    default:
        break;
    }
}

void Cs_Task_055(s32 inst_idx) {
    void *insts_raw = &gCsData_0169;
    const CutsceneEngineUpdateBhCsObjectInstance *instances = insts_raw;
    const CutsceneEngineUpdateBhCsObjectInstance *inst = &instances[inst_idx];
    u8 type_id = inst->type_id;

    if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) {
        Cs_Task_053(inst_idx, type_id);
        return;
    }

    Cs_Task_054(inst_idx, type_id);
}

void Cs_Task_056(void) {
    void *insts_raw = &gCsData_0169;
    CutsceneEngineUpdateBhCsObjectInstance *instances = insts_raw;
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const CutsceneEngineUpdateBhCsObjectTypeInfo *obj_types = types_raw;
    void *masks_raw = &gBhState_0151;
    const s16 *stage_masks = masks_raw;
    s32 idx;

    if ((gCsData_0116 & BH_CS_FLAG_CAM_PAN_ACTIVE) != 0) {
        if (gCsData_0153 != 0) {
            gCsData_0155 -= 1;
            gCsData_0152 = (gCsData_0152 + BH_CS_CAM_ORBIT_STEP) & BH_CS_CAM_ORBIT_MASK;
            if (gCsData_0155 == 0) {
                gCsData_0116 &= ~BH_CS_FLAG_CAM_PAN_CLEAR_MASK;
                gCsData_0153 = 0;
                Cs_Task_102();
            }
        } else {
            void *cam_target_raw = &gCsData_0157;
            Vec3f *cam_target = cam_target_raw;
            void *cam_step_raw = &gCsData_0154;
            const Vec3f *cam_step = cam_step_raw;

            cam_target->x += cam_step->x;
            cam_target->y += cam_step->y;
            cam_target->z += cam_step->z;
            gCsData_0155 -= 1;
            if (gCsData_0155 == 0) {
                gCsData_0153 = 1;
                gCsData_0155 = BH_CS_CAM_ORBIT_FRAMES;
                gCsData_0152 = 0;
            }
        }
    }

    for (idx = 0; idx < gCsData_0161; idx++) {
        CutsceneEngineUpdateBhCsObjectInstance *inst = &instances[idx];
        u8 type_id = inst->type_id;
        u8 bitmask_ref = inst->bitmask_idx_2D;
        s32 bitmask_idx = (s32)(bitmask_ref & BH_CS_BITMASK_IDX_MASK);

        if (type_id == BH_CS_OBJ_TYPE_WAYPOINT) {
            if (Cs_TestBitmaskPair(0, bitmask_idx) != 0) {
                s32 player_tile_x = (s32)(gCsFlt_0016 / BH_CS_TILE_WORLD_SIZE);
                s32 player_tile_z = (s32)(gCsFlt_0017 / BH_CS_TILE_WORLD_SIZE);

                if ((player_tile_x == (s32)inst->pos_x) && (player_tile_z == (s32)inst->pos_z)) {
                    if ((inst->flags_2C != 0U) && ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) == 0U)) {
                        inst->flags_2E = (u8)(inst->flags_2E | BH_CS_INST_FLAG_ACTIVE);
                        gCsData_0148 = idx;
                        Cs_Task_080(0);
                    }
                } else {
                    inst->flags_2E = (u8)(inst->flags_2E & ~BH_CS_INST_FLAG_ACTIVE);
                }
            }
            continue;
        }

        {
            const CutsceneEngineUpdateBhCsObjectTypeInfo *type_info = &obj_types[type_id];
            f32 anim_delta = 0.0f;
            s16 sfx_id;

            if ((bitmask_idx != 0) && ((bitmask_ref & BH_CS_BITMASK_ENABLE_BIT) != 0U)) {
                if (Cs_TestBitmaskPair(0, bitmask_idx) != 0) {
                    if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) == 0U) {
                        inst->flags_2E = (u8)(inst->flags_2E | BH_CS_INST_FLAG_ACTIVE | BH_CS_INST_FLAG_TRIGGERED);
                    }
                } else if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) {
                    inst->flags_2E = (u8)((inst->flags_2E & ~BH_CS_INST_FLAG_ACTIVE) | BH_CS_INST_FLAG_TRIGGERED);
                }
            }

            if ((inst->flags_2E & BH_CS_INST_FLAG_TRIGGERED) != 0U) {
                u32 flags_40 = type_info->flags_40;

                if ((flags_40 & BH_CS_OBJ_F40_SKIP_EFFECT) == 0U) {
                    if ((flags_40 & BH_CS_OBJ_F40_USE_EFFECT_DISPATCH) != 0U) {
                        Cs_Task_055(idx);
                    } else {
                        Cs_Task_052(idx, type_id);
                    }
                }
            }

            if ((type_info->flags_40 & BH_CS_OBJ_F40_AXIS_MASK) != 0U) {
                if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) {
                    if ((s32)inst->timer_10 < (s32)type_info->init_timer_1E) {
                        anim_delta = type_info->anim_step_20;
                        inst->timer_10 = (u16)(inst->timer_10 + 1U);
                    }
                    if ((type_info->flags_40 & BH_CS_OBJ_F40_RESET_ON_ACTIVE) != 0U) {
                        inst->timer_10 = 0U;
                    }
                    if ((type_info->flags_40 & BH_CS_OBJ_F40_RESET_ON_INACTIVE) != 0U) {
                        anim_delta = 0.0f;
                    }
                } else {
                    if (inst->timer_10 > 0U) {
                        inst->timer_10 = (u16)(inst->timer_10 - 1U);
                        anim_delta = -type_info->anim_step_20;
                    }
                    if ((type_info->flags_40 & BH_CS_OBJ_F40_RESET_ON_INACTIVE) != 0U) {
                        inst->timer_10 = type_info->init_timer_1E;
                    }
                    if ((type_info->flags_40 & BH_CS_OBJ_F40_RESET_ON_ACTIVE) != 0U) {
                        anim_delta = 0.0f;
                    }
                }

                if (anim_delta != 0.0f) {
                    u32 axis_mode = type_info->flags_40 & BH_CS_OBJ_F40_AXIS_MASK;

                    if (((type_info->flags_40 & BH_CS_OBJ_F40_INVERT_ANIM) != 0U) &&
                        ((stage_masks[gBhState_0395] & (1 << idx)) != 0)) {
                        anim_delta = -anim_delta;
                    }

                    switch (axis_mode) {
                    case BH_CS_ANIM_ROT_X:
                        inst->rot_x += anim_delta;
                        break;

                    case BH_CS_ANIM_ROT_Y:
                        inst->rot_y += anim_delta;
                        break;

                    case BH_CS_ANIM_ROT_Z:
                        inst->rot_z += anim_delta;
                        break;

                    case BH_CS_ANIM_POS_X:
                        if ((type_info->flags_40 & BH_CS_OBJ_F40_WORLD_AXIS) != 0U) {
                            inst->offset_x += anim_delta;
                        } else {
                            switch (inst->facing) {
                            case BH_CS_QUADRANT_0:
                                inst->offset_x += anim_delta;
                                break;
                            case BH_CS_QUADRANT_1:
                                inst->offset_z += anim_delta;
                                break;
                            case BH_CS_QUADRANT_2:
                                inst->offset_x -= anim_delta;
                                break;
                            case BH_CS_QUADRANT_3:
                                inst->offset_z -= anim_delta;
                                break;
                            default:
                                break;
                            }
                        }
                        break;

                    case BH_CS_ANIM_POS_Y:
                        inst->offset_y += anim_delta;
                        if (type_id == BH_CS_OBJ_TYPE_ELEVATOR) {
                            f32 world_y = (f32)inst->pos_y + inst->offset_y;

                            if ((world_y > BH_CS_ELEVATOR_MIN_Y) && (world_y < BH_CS_ELEVATOR_MAX_Y)) {
                                Audio_Routine_058(BH_CS_SFX_ELEVATOR_MOVE);
                            }
                        }
                        break;

                    case BH_CS_ANIM_POS_Z:
                        if ((type_info->flags_40 & BH_CS_OBJ_F40_WORLD_AXIS) != 0U) {
                            inst->offset_z += anim_delta;
                        } else {
                            switch (inst->facing) {
                            case BH_CS_QUADRANT_0:
                                inst->offset_z += anim_delta;
                                break;
                            case BH_CS_QUADRANT_1:
                                inst->offset_x -= anim_delta;
                                break;
                            case BH_CS_QUADRANT_2:
                                inst->offset_z -= anim_delta;
                                break;
                            case BH_CS_QUADRANT_3:
                                inst->offset_x += anim_delta;
                                break;
                            default:
                                break;
                            }
                        }
                        break;

                    default:
                        break;
                    }
                } else {
                    if ((type_info->flags_40 & BH_CS_OBJ_F40_TOGGLE_ACTIVE) != 0U) {
                        inst->flags_2E = (u8)(inst->flags_2E ^ BH_CS_INST_FLAG_ACTIVE);
                    }
                    if (((type_info->flags_40 & BH_CS_OBJ_F40_LIMITED_SFX) != 0U) &&
                        ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) &&
                        (inst->state_0E != BH_CS_SLOT_NONE)) {
                        inst->state_0E = BH_CS_SLOT_NONE;
                    }
                    Cs_Task_058(type_id, (u8)idx);
                }
            }

            sfx_id = type_info->sfx_id_14;
            if (sfx_id != BH_CS_SFX_NONE) {
                if ((type_info->flags_40 & BH_CS_OBJ_F40_LOOP_SFX) != 0U) {
                    if (((inst->bitmask_idx_2D & BH_CS_BITMASK_ENABLE_BIT) != 0U) &&
                        (bitmask_idx != 0) &&
                        ((type_info->flags_44 & BH_CS_OBJ_F44_SKIP_BITMASK_SFX) == 0U)) {
                        if (Cs_TestBitmaskPair(0, bitmask_idx) != 0) {
                            Cs_PlayObjectLoopSfx(inst, type_info, sfx_id);
                        }
                    } else if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) {
                        if ((type_info->flags_40 & BH_CS_OBJ_F40_LIMITED_SFX) == 0U) {
                            if ((gBhState_0004 != BH_CS_ERA_GREECE) ||
                                (gCsData_0168 != BH_CS_GREECE_SPECIAL_ROOM) ||
                                (type_id != BH_CS_OBJ_TYPE_GREECE_SPECIAL)) {
                                Cs_PlayObjectSfx(inst, sfx_id);
                            }
                            Cs_Task_058(type_id, (u8)idx);
                        } else if ((s32)inst->sfx_count_0C < (s32)type_info->sfx_limit_16) {
                            Cs_PlayObjectSfx(inst, sfx_id);
                            inst->sfx_count_0C = (u16)(inst->sfx_count_0C + 1U);
                            if (((s32)inst->sfx_count_0C + 1) == (s32)type_info->sfx_limit_16) {
                                Cs_Task_058(type_id, (u8)idx);
                                if ((type_info->flags_40 & BH_CS_OBJ_F40_KEEP_ACTIVE) == 0U) {
                                    inst->sfx_count_0C = 0U;
                                    inst->flags_2E = (u8)(inst->flags_2E & ~BH_CS_INST_FLAG_ACTIVE);
                                }
                            }
                        }
                    } else {
                        if ((gBhState_0004 == BH_CS_ERA_GREECE) &&
                            (gCsData_0168 == BH_CS_GREECE_SPECIAL_ROOM) &&
                            (type_id == BH_CS_OBJ_TYPE_GREECE_SPECIAL)) {
                            Cs_PlayObjectSfx(inst, sfx_id);
                        }
                        Cs_Task_058(type_id, (u8)idx);
                    }
                } else if ((inst->flags_2E & BH_CS_INST_FLAG_TRIGGERED) != 0U) {
                    Audio_Routine_059(sfx_id);
                    Cs_Task_058(type_id, (u8)idx);
                }
            } else {
                Cs_Task_058(type_id, (u8)idx);
            }

            inst->flags_2E = (u8)(inst->flags_2E & ~BH_CS_INST_FLAG_TRIGGERED);
        }
    }
}
