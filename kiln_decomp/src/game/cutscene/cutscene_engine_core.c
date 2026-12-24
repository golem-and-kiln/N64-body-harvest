/* Indoor room initialization, exit-door checks, object placement/animation setup, and dynamic room lighting. */
#include "game_api.h"
#include "cutscene/cutscene_engine_core.h"

STATIC_ASSERT(sizeof(BhCsRoomDoorInfo) == 0x38, "BhCsRoomDoorInfo must be 0x38 bytes");
STATIC_ASSERT(sizeof(BhCsRoomAuxRecord) == 0x20, "BhCsRoomAuxRecord must be 0x20 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineCoreBhCsObjectTypeInfo) == 0x48, "BhCsObjectTypeInfo must be 0x48 bytes");
STATIC_ASSERT(sizeof(BhCsObjectBank) == 0x900, "BhCsObjectBank must be 0x900 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineCoreBhCsObjectInstance) == 0x30, "BhCsObjectInstance must be 0x30 bytes");
STATIC_ASSERT(sizeof(CutsceneEngineCoreBhCsActorState) == 0x58, "BhCsActorState must be 0x58 bytes");
STATIC_ASSERT(sizeof(BhCsRoomScript) == 0xE9, "BhCsRoomScript must be 0xE9 bytes");
STATIC_ASSERT(sizeof(BhCsBuildingFlagsSlot) == 0x18, "BhCsBuildingFlagsSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCsEraCharSizeRow) == 0x1E, "BhCsEraCharSizeRow must be 0x1E bytes");
STATIC_ASSERT(sizeof(BhCsRoomLightState) == 0x20, "BhCsRoomLightState must be 0x20 bytes");

/* Converts a 32-bit guest virtual address stored in a u32 global into a host pointer without casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Stores a host pointer as a 32-bit guest virtual address without pointer casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument signature. */
static s32 Cs_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCsBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

s32 Cs_OverlayEntry(s32 entry_arg) {
    (void)entry_arg;
    Cs_Task_019();
    return 0;
}

void Cs_Task_001(f32 *unused_param) {
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsRoomDoorInfo *door = door_raw;
    void *actor_raw = &gCsData_0193;
    const CutsceneEngineCoreBhCsActorState *actor = actor_raw;

    (void)unused_param;
    if ((gCsData_0126 != 0) &&
        ((Core_Routine_031(0, BH_CS_BTN_ACTION_MASK) != 0) || (door->mode == BH_CS_DOOR_MODE_AUTO_EXIT))) {
        s32 door_x = (s32)door->door_x + gCsData_0125;
        s32 half_width = (s32)door->door_width / 2;

        if (Cs_Task_091(
                actor->pos_x - BH_CS_DOOR_POS_BIAS,
                actor->pos_z - BH_CS_DOOR_POS_BIAS,
                (f32)(door_x - half_width),
                (f32)(door_x + half_width),
                BH_CS_DOOR_MIN_Z,
                BH_CS_DOOR_MAX_Z) != 0) {
            s32 yaw_deg = (s32)(((f64)(f32)(gCsData_0194 & 0xFFFF) * BH_CS_DEG_HALF_CIRCLE) / BH_CS_FIXED16_HALF_CIRCLE);

            if (Cs_Task_073(0U, yaw_deg) != 0) {
                gCsData_0116 |= BH_CS_FLAG_EXIT_DOOR;
            }
        }
    }
}

s32 Cs_Task_002(void) {
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsRoomDoorInfo *door = door_raw;

    return (s32)door->door_x + gCsData_0125;
}

u8 Cs_Task_003(void) {
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsRoomDoorInfo *door = door_raw;

    return door->mode;
}

void Cs_Task_004(s32 *out_x, s32 *out_z) {
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsRoomDoorInfo *door = door_raw;

    *out_x = door->spawn_x + gCsData_0125;
    *out_z = door->spawn_z;
}

f32 Cs_Task_005(void) {
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsRoomDoorInfo *door = door_raw;

    return gCsFlt_0014 / door->scale_x;
}

f32 Cs_Task_006(void) {
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsRoomDoorInfo *door = door_raw;

    return gCsFlt_0014 / door->scale_z;
}

void Cs_Task_007(s32 *out_x, s32 *out_z, s32 obj_slot_idx) {
    void *insts_raw = &gCsData_0169;
    const CutsceneEngineCoreBhCsObjectInstance *instances = insts_raw;
    const CutsceneEngineCoreBhCsObjectInstance *inst = &instances[obj_slot_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const CutsceneEngineCoreBhCsObjectTypeInfo *obj_types = types_raw;
    const CutsceneEngineCoreBhCsObjectTypeInfo *type_info = &obj_types[inst->type_id];

    *out_x = (s32)inst->pos_x;
    *out_z = (s32)inst->pos_z;

    switch (inst->rot_quadrant) {
    case BH_CS_QUADRANT_0:
        *out_x += type_info->walk_to_x_off;
        *out_z += type_info->walk_to_z_off;
        break;

    case BH_CS_QUADRANT_1:
        *out_x += type_info->walk_to_z_off;
        *out_z -= type_info->walk_to_x_off;
        break;

    case BH_CS_QUADRANT_2:
        *out_x -= type_info->walk_to_x_off;
        *out_z -= type_info->walk_to_z_off;
        break;

    case BH_CS_QUADRANT_3:
        *out_x -= type_info->walk_to_z_off;
        *out_z += type_info->walk_to_x_off;
        break;

    default:
        break;
    }
}

void Cs_Task_008(void *room_data) {
    BhCsRoomScript *room = room_data;
    void *exit_mode_raw = &gCsData_0066;
    u8 *exit_mode_byte = exit_mode_raw;
    void *era_base_raw = &gCsData_0013;
    const s32 *era_room_bases = era_base_raw;
    void *obj_bank_raw = &gCsData_0011;
    BhCsObjectBank *obj_banks = obj_bank_raw;
    void *aux12_raw = &gCsData_0012;
    BhCsRoomAuxRecord *aux12_table = aux12_raw;
    void *aux15_raw = &gCsData_0015;
    BhCsRoomAuxRecord *aux15_table = aux15_raw;
    void *door_table_raw = &gCsData_0016;
    BhCsRoomDoorInfo *door_table = door_table_raw;
    void *grid_dst_raw = &gCsData_0176;
    u8 *grid_dst = grid_dst_raw;
    void *insts_raw = &gCsData_0169;
    CutsceneEngineCoreBhCsObjectInstance *instances = insts_raw;
    void *stage_saved_raw = &gBhState_0154;
    const u32 *stage_saved_bits = stage_saved_raw;
    void *stage_masks_raw = &gBhState_0153;
    const s16 *stage_obj_masks = stage_masks_raw;
    void *blds_raw = &gBhState_0016;
    const BhCsBuildingFlagsSlot *building_flags = blds_raw;
    void *char_dims_raw = &gCsData_0017;
    const BhCsEraCharSizeRow *era_char_dims = char_dims_raw;
    s32 room_idx;
    s32 raw_idx;
    s32 out_idx;
    s32 grid_idx;
    u8 room_table_idx;

    gCsData_0130 = Cs_PtrToAddr(room);
    *exit_mode_byte = room->exit_mode;
    gCsData_0207 = Cs_PtrToAddr(room);

    room_table_idx = room->room_table_idx;
    gCsData_0168 = (u32)room_table_idx;
    room_idx = era_room_bases[gBhState_0004] + (s32)room_table_idx;

    gCsData_0121 = Cs_PtrToAddr(&obj_banks[room_idx]);
    gCsData_0122 = Cs_PtrToAddr(&aux12_table[room_idx]);
    gCsData_0123 = Cs_PtrToAddr(&aux15_table[room_idx]);
    gCsData_0124 = Cs_PtrToAddr(&door_table[room_idx]);

    gCsData_0110 = (s32)room->room_flag_e4;
    gCsData_0111 = (s32)room->room_flag_e5;

    for (grid_idx = 0; grid_idx < BH_CS_ROOM_GRID_SIZE; grid_idx++) {
        grid_dst[grid_idx] = room->grid[grid_idx];
    }

    gCsData_0161 = (s32)room->obj_count;
    out_idx = 0;

    for (raw_idx = 0; raw_idx < gCsData_0161; raw_idx++) {
        CutsceneEngineCoreBhCsObjectInstance *inst = &instances[out_idx];
        void *types_raw = Cs_AddrToPtr(gCsData_0121);
        CutsceneEngineCoreBhCsObjectTypeInfo *obj_types = types_raw;
        u8 spec = room->obj_spec[raw_idx];
        u8 type_id = spec & BH_CS_SPEC_TYPE_MASK;
        u8 grid_x = room->grid_x[raw_idx];
        u8 grid_z = room->grid_z[raw_idx];
        CutsceneEngineCoreBhCsObjectTypeInfo *type_info = &obj_types[type_id];
        s32 stage_id = gBhState_0395;
        s32 bit_idx;
        u32 obj_flags;

        inst->type_id = type_id;
        inst->rot_quadrant = (u8)((spec & BH_CS_SPEC_ROT_MASK) >> BH_CS_SPEC_ROT_SHIFT);
        inst->flags_2C = room->item_flags[raw_idx];
        inst->slot_0C = 0U;
        inst->slot_0E = -1;
        inst->flags_2E = (u8)(inst->flags_2E & ~BH_CS_INST_FLAG_ACTIVE);
        inst->bitmask_idx_2D = room->bitmask_ref[raw_idx];

        if ((stage_saved_bits[stage_id / 32] & (1U << ((u32)(stage_id % 32) & 0x1FU))) != 0U) {
            if ((stage_obj_masks[stage_id] & (s32)(1U << (u32)out_idx)) != 0) {
                inst->flags_2E |= BH_CS_INST_FLAG_ACTIVE;
                inst->slot_0C = type_info->init_state_16;
            }
        } else if ((spec & BH_CS_SPEC_ACTIVE_BIT) != 0U) {
            inst->flags_2E |= BH_CS_INST_FLAG_ACTIVE;
        }

        bit_idx = (s32)(inst->bitmask_idx_2D & BH_CS_BITMASK_IDX_MASK);
        if ((type_info->flags_40 & BH_CS_OBJ_FLAG_AUTO_MASK) != 0U) {
            Cs_Task_009(0, (s32)type_id, out_idx);
            if ((type_info->flags_40 & BH_CS_OBJ_FLAG_FORCE_HIDDEN) != 0U) {
                inst->flags_2E |= BH_CS_INST_FLAG_ACTIVE | BH_CS_INST_FLAG_HIDDEN;
            } else {
                if ((bit_idx < BH_CS_BITMASK_VALID_LIMIT) && (bit_idx != 0)) {
                    if ((Cs_TestBitmaskPair(bit_idx >> 31, bit_idx) != 0) &&
                        ((inst->bitmask_idx_2D & BH_CS_BITMASK_FLAG_BIT) != 0U)) {
                        inst->flags_2E |= BH_CS_INST_FLAG_ACTIVE;
                    } else {
                        inst->flags_2E = (u8)(inst->flags_2E & ~BH_CS_INST_FLAG_ACTIVE);
                    }
                }
                if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) {
                    World_ClearBitmaskPair(bit_idx >> 31, bit_idx);
                    if ((type_info->flags_40 & BH_CS_OBJ_FLAG_HIDE_IF_ON) != 0U) {
                        inst->flags_2E |= BH_CS_INST_FLAG_HIDDEN;
                    }
                } else if ((type_info->flags_40 & BH_CS_OBJ_FLAG_HIDE_IF_OFF) != 0U) {
                    inst->flags_2E |= BH_CS_INST_FLAG_HIDDEN;
                }
            }
        } else {
            if ((bit_idx < BH_CS_BITMASK_VALID_LIMIT) && (bit_idx != 0)) {
                if (Cs_TestBitmaskPair(bit_idx >> 31, bit_idx) != 0) {
                    if ((inst->bitmask_idx_2D & BH_CS_BITMASK_FLAG_BIT) != 0U) {
                        inst->flags_2E |= BH_CS_INST_FLAG_ACTIVE;
                    }
                } else {
                    inst->flags_2E = (u8)(inst->flags_2E & ~BH_CS_INST_FLAG_ACTIVE);
                }
            }
            if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) {
                World_ClearBitmaskPair(bit_idx >> 31, bit_idx);
                Cs_Task_009(type_info->init_timer_1E, (s32)type_id, out_idx);
            } else {
                Cs_Task_009(0, (s32)type_id, out_idx);
            }
        }

        switch (type_id) {
        case BH_CS_OBJ_TYPE_LARGE_PROP:
            inst->pos_y = (s16)type_info->base_y_1C;
            switch (inst->rot_quadrant) {
            case BH_CS_QUADRANT_0:
                inst->pos_x = (s16)(((s32)type_info->width / 2) + ((s8)grid_x * BH_CS_TILE_WORLD_SIZE) + BH_CS_TILE_WORLD_SIZE);
                inst->pos_z = (s16)(((s32)type_info->depth / 2) + ((s8)grid_z * BH_CS_TILE_WORLD_SIZE) + BH_CS_TILE_WORLD_SIZE);
                break;

            case BH_CS_QUADRANT_1:
                inst->pos_x = (s16)(((s32)type_info->depth / 2) + ((s8)grid_x * BH_CS_TILE_WORLD_SIZE) + BH_CS_TILE_WORLD_SIZE);
                inst->pos_z = (s16)(((s32)type_info->width / 2) + ((s32)grid_z * BH_CS_TILE_WORLD_SIZE) + BH_CS_TILE_WORLD_SIZE);
                break;

            case BH_CS_QUADRANT_2:
                inst->pos_x = (s16)((((s8)grid_x * BH_CS_TILE_WORLD_SIZE) - ((s32)type_info->width / 2)) + (BH_CS_TILE_WORLD_SIZE * 2));
                inst->pos_z = (s16)((((s8)grid_z * BH_CS_TILE_WORLD_SIZE) - ((s32)type_info->depth / 2)) + (BH_CS_TILE_WORLD_SIZE * 2));
                break;

            case BH_CS_QUADRANT_3:
                inst->pos_x = (s16)((((s8)grid_x * BH_CS_TILE_WORLD_SIZE) - ((s32)type_info->depth / 2)) + (BH_CS_TILE_WORLD_SIZE * 2));
                inst->pos_z = (s16)((((s8)grid_z * BH_CS_TILE_WORLD_SIZE) - ((s32)type_info->width / 2)) + (BH_CS_TILE_WORLD_SIZE * 2));
                break;

            default:
                break;
            }
            obj_flags = type_info->flags_40;
            break;

        case BH_CS_OBJ_TYPE_WAYPOINT:
            inst->pos_x = (s16)(grid_x + 1);
            inst->pos_z = (s16)(grid_z + 1);
            inst->pos_y = 0;
            obj_flags = type_info->flags_40;
            break;

        case BH_CS_OBJ_TYPE_CHARACTER:
            gCsData_0149 = (building_flags[gBhState_0204].flags_08 >> BH_CS_BLD_MODE_SHIFT) & BH_CS_BLD_MODE_MASK;
            inst->pos_x = (s16)((grid_x * BH_CS_SUBTILE_SCALE) + BH_CS_TILE_WORLD_SIZE);
            inst->pos_y = (s16)type_info->base_y_1C;
            inst->pos_z = (s16)((grid_z * BH_CS_SUBTILE_SCALE) + BH_CS_TILE_WORLD_SIZE);
            type_info->width = (u16)era_char_dims[gBhState_0004 - 1].chars[gCsData_0149].width;
            type_info->depth = (u16)era_char_dims[gBhState_0004 - 1].chars[gCsData_0149].depth;
            osSyncPrintf("Char in the house:%d, x = %d, z = %d\n", (s32)(u8)gCsData_0149, (s32)inst->pos_x, (s32)inst->pos_z);
            Cs_Task_112(gBhState_0160, gCsData_0151);
            obj_flags = type_info->flags_40;
            break;

        default:
            obj_flags = type_info->flags_40;
            if (type_info->model_id_00 == 0U) {
                out_idx -= 1;
            } else {
                if ((obj_flags & BH_CS_OBJ_FLAG_COUNTABLE) != 0U) {
                    u32 is_active = inst->flags_2E & BH_CS_INST_FLAG_ACTIVE;

                    if ((obj_flags & BH_CS_OBJ_FLAG_ALT_COUNTER) != 0U) {
                        gCsData_0141 += 1;
                        if (is_active != 0U) {
                            gCsData_0142 += 1;
                            if ((type_info->flags_40 & BH_CS_OBJ_FLAG_PULSE_LIGHT) != 0U) {
                                gCsData_0138 += 1;
                            }
                        }
                    } else {
                        gCsData_0137 += 1;
                        if (is_active != 0U) {
                            gCsData_0136 += 1;
                            if ((type_info->flags_40 & BH_CS_OBJ_FLAG_PULSE_LIGHT) != 0U) {
                                gCsData_0138 += 1;
                            }
                        }
                    }
                }
                if ((type_info->flags_40 & BH_CS_OBJ_FLAG_LARGE_GRID) != 0U) {
                    inst->pos_x = (s16)(((s8)grid_x * BH_CS_TILE_WORLD_SIZE) + BH_CS_TILE_WORLD_HALF);
                    inst->pos_y = (s16)type_info->base_y_1C;
                    inst->pos_z = (s16)(((s8)grid_z * BH_CS_TILE_WORLD_SIZE) + BH_CS_TILE_WORLD_HALF);
                } else {
                    inst->pos_x = (s16)((grid_x * BH_CS_SUBTILE_SCALE) + BH_CS_TILE_WORLD_SIZE);
                    inst->pos_z = (s16)((grid_z * BH_CS_SUBTILE_SCALE) + BH_CS_TILE_WORLD_SIZE);
                    inst->pos_y = (s16)type_info->base_y_1C;
                }
                osSyncPrintf("Object in the house:%d, x = %d, z = %d\n", (s32)type_id, (s32)inst->pos_x, (s32)inst->pos_z);
                obj_flags = type_info->flags_40;
            }
            break;
        }

        if ((obj_flags & BH_CS_OBJ_FLAG_POST_INIT_A) != 0U) {
            Cs_Task_053(out_idx, type_id);
        }
        if ((inst->flags_2E & BH_CS_INST_FLAG_ACTIVE) != 0U) {
            if (((type_info->flags_40 & BH_CS_OBJ_FLAG_AUTO_MASK) == 0U) &&
                ((type_info->flags_40 & BH_CS_OBJ_FLAG_POST_INIT_B) != 0U)) {
                Cs_Task_053(out_idx, type_id);
            }
        }
        Cs_Task_041(out_idx);
        out_idx += 1;
    }

    gCsData_0161 = out_idx;
    if ((gCsData_0137 == 0) && (gCsData_0141 == 0)) {
        gCsData_0137 = 1;
        gCsData_0136 = 1;
    }
    Cs_Task_010();
}

void Cs_Task_009(s16 frame_offset, s32 type_id, s32 inst_idx) {
    s32 slot_idx = inst_idx & 0xFF;
    void *insts_raw = &gCsData_0169;
    CutsceneEngineCoreBhCsObjectInstance *instances = insts_raw;
    CutsceneEngineCoreBhCsObjectInstance *inst = &instances[slot_idx];
    void *types_raw = Cs_AddrToPtr(gCsData_0121);
    const CutsceneEngineCoreBhCsObjectTypeInfo *obj_types = types_raw;
    const CutsceneEngineCoreBhCsObjectTypeInfo *type_info = &obj_types[type_id & 0xFF];
    void *masks_raw = &gBhState_0151;
    const s16 *stage_masks = masks_raw;

    inst->timer_10 = frame_offset;
    inst->offset_x = 0.0f;
    inst->offset_y = 0.0f;
    inst->offset_z = 0.0f;
    inst->rot_x = 0.0f;
    inst->rot_y = 0.0f;
    inst->rot_z = 0.0f;

    if ((type_info->flags_40 & BH_CS_OBJ_FLAG_ANIM_MASK) != 0U) {
        u32 flags = type_info->flags_40;
        f32 step = type_info->anim_step_20;
        f32 delta;

        inst->offset_x = (f32)type_info->init_pos_x_2C;
        inst->offset_y = (f32)type_info->init_pos_y_2E;
        inst->offset_z = (f32)type_info->init_pos_z_30;
        inst->rot_x = (f32)type_info->init_rot_x_26;
        inst->rot_y = (f32)type_info->init_rot_y_28;
        inst->rot_z = (f32)type_info->init_rot_z_2A;

        if (((flags & BH_CS_OBJ_FLAG_INVERT_STEP) != 0U) &&
            ((stage_masks[gBhState_0395] & (s32)(1U << (u32)slot_idx)) != 0)) {
            step = -step;
        }
        delta = step * (f32)frame_offset;

        switch (flags & BH_CS_OBJ_FLAG_AXIS_MASK) {
        case BH_CS_ANIM_ROT_X:
            inst->rot_x += delta;
            break;

        case BH_CS_ANIM_ROT_Y:
            inst->rot_y += delta;
            break;

        case BH_CS_ANIM_ROT_Z:
            inst->rot_z += delta;
            break;

        case BH_CS_ANIM_POS_X:
            if ((flags & BH_CS_OBJ_FLAG_WORLD_AXIS) == 0U) {
                switch (inst->rot_quadrant) {
                case BH_CS_QUADRANT_0:
                    inst->offset_x += delta;
                    break;

                case BH_CS_QUADRANT_1:
                    inst->offset_z += delta;
                    break;

                case BH_CS_QUADRANT_2:
                    inst->offset_x -= delta;
                    break;

                case BH_CS_QUADRANT_3:
                    inst->offset_z -= delta;
                    break;

                default:
                    break;
                }
            } else {
                inst->offset_x += delta;
            }
            break;

        case BH_CS_ANIM_POS_Y:
            inst->offset_y += delta;
            break;

        case BH_CS_ANIM_POS_Z:
            if ((flags & BH_CS_OBJ_FLAG_WORLD_AXIS) == 0U) {
                switch (inst->rot_quadrant) {
                case BH_CS_QUADRANT_0:
                    inst->offset_z += delta;
                    break;

                case BH_CS_QUADRANT_1:
                    inst->offset_x -= delta;
                    break;

                case BH_CS_QUADRANT_2:
                    inst->offset_z -= delta;
                    break;

                case BH_CS_QUADRANT_3:
                    inst->offset_x += delta;
                    break;

                default:
                    break;
                }
            } else {
                inst->offset_z += delta;
            }
            break;

        default:
            break;
        }
    }
}

s32 *Cs_Task_010(void) {
    void *light_raw = &gCsData_0002;
    BhCsRoomLightState *lights = light_raw;
    s32 light_mode = gCsData_0147;
    s16 intensity;

    if ((light_mode & BH_CS_LIGHT_RED_FLASH) != 0) {
        s32 red_level = gCsData_0143 + gCsData_0144;

        gCsData_0143 = red_level;
        if (red_level >= BH_CS_LIGHT_RED_CEILING) {
            Audio_Routine_059(BH_CS_LIGHT_RED_SFX_ID);
            red_level = BH_CS_LIGHT_RED_MAX_LEVEL;
            gCsData_0143 = BH_CS_LIGHT_RED_MAX_LEVEL;
            gCsData_0144 = -gCsData_0144;
        }
        if (red_level < BH_CS_LIGHT_MIN_LEVEL) {
            red_level = BH_CS_LIGHT_MIN_LEVEL;
            gCsData_0143 = BH_CS_LIGHT_MIN_LEVEL;
            gCsData_0144 = -gCsData_0144;
        }

        lights->ambient.col[0] = (u8)red_level;
        lights->ambient.col[1] = 0U;
        lights->ambient.col[2] = 0U;
        lights->ambient.col_copy[0] = (u8)red_level;
        lights->ambient.col_copy[1] = 0U;
        lights->ambient.col_copy[2] = 0U;
        lights->diffuse.col[0] = (u8)red_level;
        lights->diffuse.col[1] = 0U;
        lights->diffuse.col[2] = 0U;
        lights->diffuse.col_copy[0] = (u8)red_level;
        lights->diffuse.col_copy[1] = 0U;
        lights->diffuse.col_copy[2] = 0U;
        return &gCsData_0143;
    }

    if ((light_mode & BH_CS_LIGHT_FLICKER_OFF) != 0) {
        intensity = BH_CS_LIGHT_MIN_LEVEL;
    } else {
        if (gCsData_0137 > 0) {
            s32 remaining = (BH_CS_LIGHT_MAX_BASE - (gCsData_0141 * BH_CS_LIGHT_OBJ_WEIGHT)) & 0xFF;

            intensity = (s16)(((remaining / gCsData_0137) * gCsData_0136) +
                              (gCsData_0142 * BH_CS_LIGHT_OBJ_WEIGHT) +
                              gCsData_0139 +
                              BH_CS_LIGHT_MIN_LEVEL);
        } else {
            intensity = (s16)((gCsData_0142 * BH_CS_LIGHT_OBJ_WEIGHT) +
                              gCsData_0139 +
                              BH_CS_LIGHT_MIN_LEVEL);
        }
        if (intensity >= (BH_CS_LIGHT_MAX_INTENSITY + 1)) {
            intensity = BH_CS_LIGHT_MAX_INTENSITY;
        }
    }

    lights->ambient.col[0] = (u8)intensity;
    lights->ambient.col[1] = (u8)intensity;
    lights->ambient.col[2] = (u8)intensity;
    lights->ambient.col_copy[0] = (u8)intensity;
    lights->ambient.col_copy[1] = (u8)intensity;
    lights->ambient.col_copy[2] = (u8)intensity;
    lights->diffuse.col[0] = (u8)intensity;
    lights->diffuse.col[1] = (u8)intensity;
    lights->diffuse.col[2] = (u8)intensity;
    lights->diffuse.col_copy[0] = (u8)intensity;
    lights->diffuse.col_copy[1] = (u8)intensity;
    lights->diffuse.col_copy[2] = (u8)intensity;
    return NULL;
}

void Cs_Task_011(void) {
    void *seq_raw = &gCsData_0001;
    const s32 *flicker_seq = seq_raw;

    if ((gBhState_0004 == BH_CS_ERA_SIBERIA) &&
        (Cs_TestBitmaskPair(0, BH_CS_WFLAG_SIBERIA_LOW_HP) == 0) &&
        (gBhState_0395 == BH_CS_SIBERIA_STAGE_1E)) {
        World_ClearBitmaskPair(0, BH_CS_WFLAG_SIBERIA_ALERT);
    }

    if (((gBhState_0004 == BH_CS_ERA_SIBERIA) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_SIBERIA_ALERT) != 0)) ||
        ((gBhState_0004 == BH_CS_ERA_AMERICA) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_AMERICA_ALARM) != 0))) {
        if ((gCsData_0147 & BH_CS_LIGHT_RED_FLASH) == 0) {
            osSyncPrintf("RED FLASH Light Activated\n");
            gCsData_0147 = BH_CS_LIGHT_RED_FLASH;
            gCsData_0143 = BH_CS_LIGHT_MIN_LEVEL;
            gCsData_0144 = BH_CS_LIGHT_RED_STEP;
        }
        Cs_Task_010();
        return;
    }

    if ((gBhState_0004 == BH_CS_ERA_SIBERIA) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_SIBERIA_WARMTH) != 0)) {
        if ((gCsData_0147 & BH_CS_LIGHT_FLICKER_MASK) == 0) {
            gCsData_0147 = BH_CS_LIGHT_FLICKER_OFF;
            gCsData_0146 = flicker_seq[0];
            gCsData_0145 = 1;
            Cs_Task_010();
        }
        if (gCsData_0146 == 0) {
            s32 next_duration;

            if ((gCsData_0147 & BH_CS_LIGHT_FLICKER_ON) != 0) {
                gCsData_0147 = BH_CS_LIGHT_FLICKER_OFF;
            } else {
                gCsData_0147 = BH_CS_LIGHT_FLICKER_ON;
            }
            next_duration = flicker_seq[gCsData_0145];
            gCsData_0145 += 1;
            gCsData_0146 = next_duration;
            if (next_duration == -1) {
                gCsData_0145 = 1;
                gCsData_0146 = flicker_seq[0];
            }
            Cs_Task_010();
            return;
        }
        gCsData_0146 -= 1;
        return;
    }

    if (gCsData_0147 != BH_CS_LIGHT_NORMAL) {
        Cs_Task_010();
    }
    gCsData_0147 = BH_CS_LIGHT_NORMAL;

    if (gCsData_0138 > 0) {
        s32 next_pulse = gCsData_0139 + gCsData_0140;

        gCsData_0139 = next_pulse;
        if (gCsData_0140 < 0) {
            if (next_pulse < -BH_CS_LIGHT_PULSE_LIMIT) {
                gCsData_0139 = -BH_CS_LIGHT_PULSE_LIMIT;
                gCsData_0140 = 1;
            }
        } else if (gCsData_0139 >= (BH_CS_LIGHT_PULSE_LIMIT + 1)) {
            gCsData_0139 = BH_CS_LIGHT_PULSE_LIMIT;
            gCsData_0140 = -1;
        }
        Cs_Task_010();
    }
}
