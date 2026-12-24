/* Cutscene/room interactive object debug tuning, trigger/cone collision checks, and powerup/artefact pickup handling. */
#include "game_api.h"
#include "cutscene/actor_choreography_helpers.h"

STATIC_ASSERT(sizeof(BhCsObjectInstance) == 0x30, "BhCsObjectInstance must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhCsObjectTypeInfo) == 0x48, "BhCsObjectTypeInfo must be 0x48 bytes");
STATIC_ASSERT(sizeof(BhCsArtefactRoomRow) == 6, "BhCsArtefactRoomRow must be 6 bytes");
STATIC_ASSERT(sizeof(BhCsPowerupInfo) == 0x0C, "BhCsPowerupInfo must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhCsEraTriggerRow) == 0x2C, "BhCsEraTriggerRow must be 0x2C bytes");
STATIC_ASSERT(sizeof(ActorChoreographyHelpersBhCsVehicleTypeInfo) == 0x70, "BhCsVehicleTypeInfo must be 0x70 bytes");

/* Converts a 32-bit guest virtual address stored in a global into a pointer without casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a pointer or RSP segment symbol to its 32-bit address value without casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the placed interactive object array at gCsData_0169. */
static BhCsObjectInstance *Cs_GetObjectInstances(void) {
    void *raw = &gCsData_0169;

    return raw;
}

/* Returns the object type descriptor array pointed to by gCsData_0121. */
static BhCsObjectTypeInfo *Cs_GetObjectTypes(void) {
    return Cs_AddrToPtr(gCsData_0121);
}

/* Invokes Cs_Task_055 with its real two-argument (object index, type ID) ABI. */
static void Cs_CallTask055(s32 obj_idx, s32 type_id) {
    void *fn_raw = Cs_Task_055;
    BhCsUpdateObjectFn update_fn = fn_raw;

    update_fn(obj_idx, type_id);
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument ABI. */
static s32 Cs_CallTestBitmaskPair(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCsBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Finds a matching era/room slot in an artefact or secondary pickup table and computes its mask bit. */
static s32 Cs_FindEraItemBit(const BhCsArtefactRoomRow *table, u32 *out_bit_idx) {
    s32 era = gBhState_0004;
    s16 room_id = (s16)gBhState_0395;
    s16 slot;

    for (slot = 0; slot < BH_CS_ARTEFACT_SLOTS_PER_ERA; slot++) {
        if (table[era - 1].room_ids[slot] == room_id) {
            *out_bit_idx = (u32)(((era - 1) * BH_CS_ARTEFACT_SLOTS_PER_ERA) + slot) & BH_CS_BITMASK_LOW_SHIFT;
            return 1;
        }
    }
    return 0;
}

/* Logs and updates the pressure-plate dimensions/offset in Cs_Task_070. */
static void Cs_LogPlateDimensions(const BhCsObjectTypeInfo *type_info) {
    osSyncPrintf("Obj:%d Offset:%d Width:%d\n", (u8)gCsData_0135, type_info->plate_offset, type_info->plate_width);
}

/* Logs the sub-box collision size in Cs_Task_069. */
static void Cs_LogSubBoxSize(const BhCsObjectTypeInfo *type_info) {
    osSyncPrintf("Obj:%d SubWidth:%d SubDepth:%d\n", (u8)gCsData_0135, (s16)type_info->sub_width, (s16)type_info->sub_depth);
}

/* Logs the sub-box collision X/Z offset in Cs_Task_069. */
static void Cs_LogSubBoxOffset(const BhCsObjectTypeInfo *type_info) {
    osSyncPrintf("Obj:%d SubXOff:%d SubZOff:%d\n", (u8)gCsData_0135, type_info->sub_x_offset, type_info->sub_z_offset);
}

/* Clamps the active player's health to its vehicle archetype maximum. */
static void Cs_ClampPlayerHealth(BhCsPlayerView *player, const ActorChoreographyHelpersBhCsVehicleTypeInfo *veh_types) {
    u16 max_hp = veh_types[player->type_id].max_health;

    if ((s32)max_hp < (s32)player->health) {
        player->health = (s16)max_hp;
    }
}

void Cs_Task_069(void) {
    BhCsObjectInstance *objects = Cs_GetObjectInstances();
    BhCsObjectTypeInfo *obj_types = Cs_GetObjectTypes();
    BhCsObjectTypeInfo *type_info;
    u16 buttons;

    if (gCsData_0134 != 0) {
        osSyncPrintf("Changed Debug State To SUB BOX COLL\n");
    }

    buttons = gBhState_0092;
    type_info = &obj_types[objects[gCsData_0135].type_id];

    if ((buttons & BH_CS_BTN_D_LEFT) != 0U) {
        type_info->sub_width = (u8)(type_info->sub_width - 1U);
        Cs_LogSubBoxSize(type_info);
    }
    if ((buttons & BH_CS_BTN_D_RIGHT) != 0U) {
        type_info->sub_width = (u8)(type_info->sub_width + 1U);
        Cs_LogSubBoxSize(type_info);
    }
    if ((buttons & BH_CS_BTN_D_UP) != 0U) {
        type_info->sub_depth = (u8)(type_info->sub_depth + 1U);
        Cs_LogSubBoxSize(type_info);
    }
    if ((buttons & BH_CS_BTN_D_DOWN) != 0U) {
        type_info->sub_depth = (u8)(type_info->sub_depth - 1U);
        Cs_LogSubBoxSize(type_info);
    }
    if ((buttons & BH_CS_BTN_C_LEFT) != 0U) {
        type_info->sub_x_offset = (s16)(type_info->sub_x_offset - 1);
        Cs_LogSubBoxOffset(type_info);
    }
    if ((buttons & BH_CS_BTN_C_RIGHT) != 0U) {
        type_info->sub_x_offset = (s16)(type_info->sub_x_offset + 1);
        Cs_LogSubBoxOffset(type_info);
    }
    if ((buttons & BH_CS_BTN_C_UP) != 0U) {
        type_info->sub_z_offset = (s16)(type_info->sub_z_offset + 1);
        Cs_LogSubBoxOffset(type_info);
    }
    if ((buttons & BH_CS_BTN_C_DOWN) != 0U) {
        type_info->sub_z_offset = (s16)(type_info->sub_z_offset - 1);
        Cs_LogSubBoxOffset(type_info);
    }
}

void Cs_Task_070(void) {
    BhCsObjectInstance *objects = Cs_GetObjectInstances();
    BhCsObjectTypeInfo *obj_types = Cs_GetObjectTypes();
    BhCsObjectTypeInfo *type_info;
    u16 buttons;

    if (gCsData_0134 != 0) {
        osSyncPrintf("Changed Debug State To PAD\n");
    }

    type_info = &obj_types[objects[gCsData_0135].type_id];
    if ((type_info->flags_40 & BH_CS_OBJ_FLAG_HAS_PLATE) != 0U) {
        Core_Routine_030((s32)BH_CS_BTN_START);
        buttons = gBhState_0092;
        if ((buttons & BH_CS_BTN_START) != 0U) {
            type_info->plate_width = (s16)type_info->width;
            type_info->plate_offset = 0;
            osSyncPrintf("Obj:%d PAD RESET\n", (u8)gCsData_0135);
        }
        if ((buttons & BH_CS_BTN_D_LEFT) != 0U) {
            type_info->plate_width = (s16)(type_info->plate_width - 1);
            Cs_LogPlateDimensions(type_info);
        }
        if ((buttons & BH_CS_BTN_D_RIGHT) != 0U) {
            type_info->plate_width = (s16)(type_info->plate_width + 1);
            Cs_LogPlateDimensions(type_info);
        }
        if ((buttons & BH_CS_BTN_D_UP) != 0U) {
            type_info->plate_offset = (s16)(type_info->plate_offset + 1);
            Cs_LogPlateDimensions(type_info);
        }
        if ((buttons & BH_CS_BTN_D_DOWN) != 0U) {
            type_info->plate_offset = (s16)(type_info->plate_offset - 1);
            Cs_LogPlateDimensions(type_info);
        }
    }
}

void Cs_Task_071(void) {
    BhCsObjectInstance *objects = Cs_GetObjectInstances();
    BhCsObjectTypeInfo *obj_types = Cs_GetObjectTypes();
    BhCsObjectInstance *obj;
    s32 modified = FALSE;

    if (gCsData_0134 != 0) {
        osSyncPrintf("Changed Debug State To GFX Off Change\n");
    }

    obj = &objects[gCsData_0135];
    if ((obj->active_flags & BH_CS_INST_ACTIVE) != 0U) {
        u16 buttons = gBhState_0092;
        u8 type_id = obj->type_id;
        BhCsObjectTypeInfo *type_info = &obj_types[type_id];

        if ((buttons & BH_CS_BTN_C_UP) != 0U) {
            modified = TRUE;
            type_info->gfx_y_offset = (s16)(type_info->gfx_y_offset + 1);
            osSyncPrintf("Obj:%d ID:%d YOff:%d\n", (u8)gCsData_0135, (s16)type_id, type_info->gfx_y_offset);
        }
        if ((buttons & BH_CS_BTN_C_DOWN) != 0U) {
            modified = TRUE;
            type_info->gfx_y_offset = (s16)(type_info->gfx_y_offset - 1);
            osSyncPrintf("Obj:%d ID:%d YOff:%d\n", (u8)gCsData_0135, (s16)type_id, type_info->gfx_y_offset);
        }
        if ((buttons & BH_CS_BTN_D_LEFT) != 0U) {
            modified = TRUE;
            type_info->gfx_x_offset = (s16)(type_info->gfx_x_offset + 1);
            osSyncPrintf("Obj:%d ID:%d XOff:%d\n", (u8)gCsData_0135, (s16)type_id, type_info->gfx_x_offset);
        }
        if ((buttons & BH_CS_BTN_D_RIGHT) != 0U) {
            modified = TRUE;
            type_info->gfx_x_offset = (s16)(type_info->gfx_x_offset - 1);
            osSyncPrintf("Obj:%d ID:%d XOff:%d\n", (u8)gCsData_0135, (s16)type_id, type_info->gfx_x_offset);
        }
        if ((buttons & BH_CS_BTN_D_UP) != 0U) {
            modified = TRUE;
            type_info->gfx_z_offset = (s16)(type_info->gfx_z_offset + 1);
            osSyncPrintf("Obj:%d ID:%d ZOff:%d\n", (u8)gCsData_0135, (s16)type_id, type_info->gfx_z_offset);
        }
        if ((buttons & BH_CS_BTN_D_DOWN) != 0U) {
            modified = TRUE;
            type_info->gfx_z_offset = (s16)(type_info->gfx_z_offset - 1);
            osSyncPrintf("Obj:%d ID:%d ZOff:%d\n", (u8)gCsData_0135, (s16)type_id, type_info->gfx_z_offset);
        }

        if ((modified != FALSE) && ((type_info->flags_40 & BH_CS_OBJ_FLAG_REFRESH_GFX) != 0U)) {
            obj->active_flags = (u8)(obj->active_flags & (u8)~BH_CS_INST_ACTIVE);
            Cs_CallTask055(gCsData_0135, (s32)type_id);
            obj->active_flags = (u8)(obj->active_flags | BH_CS_INST_ACTIVE);
            Cs_CallTask055(gCsData_0135, (s32)type_id);
        }
    }
}

s32 Cs_Task_072(s32 obj_idx, s32 origin_x, s32 origin_z, s32 target_x, s32 target_z) {
    BhCsObjectInstance *objects = Cs_GetObjectInstances();
    BhCsObjectTypeInfo *obj_types = Cs_GetObjectTypes();
    BhCsObjectInstance *obj = &objects[obj_idx];
    BhCsObjectTypeInfo *type_info = &obj_types[obj->type_id];
    s32 margin = ((type_info->flags_40 & BH_CS_OBJ_FLAG_WIDE_MARGIN) != 0U) ? BH_CS_MARGIN_WIDE : BH_CS_MARGIN_DEFAULT;
    f32 width = 0.0f;
    f32 depth = 0.0f;
    f32 half_w;
    f32 half_d;
    f32 pad_total;

    Cs_Task_051((u8)obj_idx, &width, &depth);
    half_w = width / 2.0f;
    half_d = depth / 2.0f;
    pad_total = (f32)margin + BH_CS_COLL_MARGIN_BASE + BH_CS_COLL_MARGIN_EXTRA;

    if (Cs_Task_091(
            (f32)target_x,
            (f32)target_z,
            (f32)origin_x - (half_w + pad_total),
            (f32)origin_x + half_w + pad_total,
            (f32)origin_z - (half_d + pad_total),
            (f32)origin_z + half_d + pad_total) != 0) {
        s32 cone_angle = (s16)(s32)(((f64)((f32)type_info->fov_deg * BH_CS_HALF_CIRCLE_SCALE)) / BH_CS_HALF_CIRCLE_DEG);

        if (Cs_Task_090(
                (s16)target_z,
                (s16)target_x,
                (s16)origin_z,
                (s16)origin_x,
                (s32)obj->rot_quadrant << BH_CS_ROT_QUADRANT_SHIFT,
                cone_angle) != 0) {
            return 1;
        }
    }

    return 0;
}

s32 Cs_Task_073(u8 rot_quadrant, s32 angle_deg) {
    switch (rot_quadrant) {
    case BH_CS_QUADRANT_0:
        if ((angle_deg >= BH_CS_QUAD0_MIN_DEG) && (angle_deg < BH_CS_QUAD0_MAX_DEG)) {
            return 1;
        }
        return 0;

    case BH_CS_QUADRANT_1:
        if ((angle_deg >= BH_CS_QUAD1_MIN_DEG) && (angle_deg < BH_CS_QUAD1_MAX_DEG)) {
            return 1;
        }
        return 0;

    case BH_CS_QUADRANT_2:
        if ((angle_deg >= BH_CS_QUAD2_MIN_DEG) && (angle_deg < BH_CS_QUAD2_MAX_DEG)) {
            return 1;
        }
        return 0;

    case BH_CS_QUADRANT_3:
        if ((angle_deg >= BH_CS_QUAD3_MIN_DEG) || (angle_deg < BH_CS_QUAD3_MAX_DEG)) {
            return 1;
        }
        return 0;

    default:
        return 0;
    }
}

s32 Cs_Task_074(s32 obj_idx, s32 target_x, s32 target_z) {
    BhCsObjectInstance *objects = Cs_GetObjectInstances();
    BhCsObjectTypeInfo *obj_types = Cs_GetObjectTypes();
    BhCsObjectInstance *obj = &objects[obj_idx];
    BhCsObjectTypeInfo *type_info = &obj_types[obj->type_id];
    u8 rot_quadrant = obj->rot_quadrant;
    s32 half_depth = (s32)type_info->depth / 2;
    s32 plate_offset = (s32)type_info->plate_offset;
    s32 plate_width = (s32)type_info->plate_width;
    s32 box_w = 0;
    s32 box_d = 0;
    s32 center_x = 0;
    s32 center_z = 0;
    s32 half_w;
    s32 half_d;

    switch (rot_quadrant) {
    case BH_CS_QUADRANT_0:
        box_w = plate_width;
        box_d = BH_CS_PLATE_DEPTH_FIXED;
        center_x = (s32)obj->pos_x + plate_offset;
        center_z = (s32)obj->pos_z + half_depth + BH_CS_PLATE_DEPTH_FIXED;
        break;

    case BH_CS_QUADRANT_1:
        box_w = BH_CS_PLATE_DEPTH_FIXED;
        box_d = plate_width;
        center_z = (s32)obj->pos_z - plate_offset;
        center_x = (s32)obj->pos_x + half_depth + BH_CS_PLATE_DEPTH_FIXED;
        break;

    case BH_CS_QUADRANT_2:
        box_w = plate_width;
        box_d = BH_CS_PLATE_DEPTH_FIXED;
        center_x = (s32)obj->pos_x - plate_offset;
        center_z = ((s32)obj->pos_z - half_depth) - BH_CS_PLATE_DEPTH_FIXED;
        break;

    case BH_CS_QUADRANT_3:
        box_w = BH_CS_PLATE_DEPTH_FIXED;
        box_d = plate_width;
        center_z = (s32)obj->pos_z + plate_offset;
        center_x = ((s32)obj->pos_x - half_depth) - BH_CS_PLATE_DEPTH_FIXED;
        break;

    default:
        osSyncPrintf("ERROR: Invalid Base Rot\n", rot_quadrant);
        break;
    }

    half_w = box_w / 2;
    half_d = box_d / 2;
    if (Cs_Task_091(
            (f32)target_x,
            (f32)target_z,
            (f32)(center_x - half_w),
            (f32)(center_x + half_w),
            (f32)(center_z - half_d),
            (f32)(center_z + half_d)) != 0) {
        return 1;
    }

    return 0;
}

void Cs_Task_075(void) {
    gCsData_0116 &= ~BH_CS_STATE_FLAG_04;
}

s32 Cs_Task_076(s32 item_type) {
    void *table_raw = &gCsData_0018;
    const BhCsArtefactRoomRow *artefact_rooms = table_raw;
    u32 bit_idx = 0;

    if (item_type != BH_CS_ITEM_ALIEN_ARTEFACT) {
        return 0;
    }

    if ((Cs_FindEraItemBit(artefact_rooms, &bit_idx) != 0) &&
        (((u32)(u16)gBhState_0167 & (1U << bit_idx)) != 0U)) {
        return 1;
    }

    return 0;
}

s32 Cs_Task_077(s32 item_type) {
    void *table_raw = &gCsData_0019;
    const BhCsArtefactRoomRow *secondary_rooms = table_raw;
    u32 bit_idx = 0;

    if (item_type != BH_CS_ITEM_SECONDARY_PICKUP) {
        return 0;
    }

    if ((Cs_FindEraItemBit(secondary_rooms, &bit_idx) != 0) &&
        (((u32)(u16)gBhState_0168 & (1U << bit_idx)) != 0U)) {
        return 1;
    }

    return 0;
}

void Cs_Task_078(s32 item_type) {
    void *table_raw = &gCsData_0018;
    const BhCsArtefactRoomRow *artefact_rooms = table_raw;
    u32 bit_idx = 0;

    if (item_type != BH_CS_ITEM_ALIEN_ARTEFACT) {
        return;
    }

    if (Cs_FindEraItemBit(artefact_rooms, &bit_idx) != 0) {
        gBhState_0167 = (s16)((u16)gBhState_0167 | (u16)(1U << bit_idx));
    }
}

void Cs_Task_079(s32 item_type) {
    void *table_raw = &gCsData_0019;
    const BhCsArtefactRoomRow *secondary_rooms = table_raw;
    u32 bit_idx = 0;

    if (item_type != BH_CS_ITEM_SECONDARY_PICKUP) {
        return;
    }

    if (Cs_FindEraItemBit(secondary_rooms, &bit_idx) != 0) {
        gBhState_0168 = (s16)((u16)gBhState_0168 | (u16)(1U << bit_idx));
    }
}

void Cs_Task_080(s32 play_sfx) {
    BhCsObjectInstance *objects = Cs_GetObjectInstances();
    BhCsObjectTypeInfo *obj_types = Cs_GetObjectTypes();
    void *room_masks_raw = &gBhState_0151;
    s16 *room_masks = room_masks_raw;
    s32 obj_search_idx = gCsData_0148;
    BhCsObjectInstance *obj = &objects[obj_search_idx];
    BhCsObjectTypeInfo *type_info = &obj_types[obj->type_id];
    s32 pickup_triggered = FALSE;
    u8 flags_2c;

    if ((type_info->flags_40 & BH_CS_OBJ_FLAG_TRACK_COUNT) != 0U) {
        if ((obj->active_flags & BH_CS_INST_ACTIVE) != 0U) {
            if ((type_info->flags_40 & BH_CS_OBJ_FLAG_ALT_COUNTER) != 0U) {
                gCsData_0142++;
            } else {
                gCsData_0136++;
            }
            if ((type_info->flags_40 & BH_CS_OBJ_FLAG_ACTIVE_TIMER) != 0U) {
                gCsData_0138++;
            }
        } else {
            if ((type_info->flags_40 & BH_CS_OBJ_FLAG_ALT_COUNTER) != 0U) {
                gCsData_0142--;
            } else {
                gCsData_0136--;
            }
            if ((type_info->flags_40 & BH_CS_OBJ_FLAG_ACTIVE_TIMER) != 0U) {
                gCsData_0138--;
                if (gCsData_0138 == 0) {
                    gCsData_0139 = 0;
                }
            }
        }

        if (gCsData_0147 == 1) {
            (void)Cs_Task_010();
            obj_search_idx = gCsData_0148;
            obj = &objects[obj_search_idx];
        }
    }

    flags_2c = obj->flags_2c;
    switch (flags_2c & BH_CS_INST_KIND_MASK) {
    case BH_CS_OBJ_KIND_TRIGGER:
        if ((obj->active_flags & BH_CS_INST_ACTIVE) != 0U) {
            s32 trigger_id = (s32)(flags_2c & BH_CS_INST_SUBTYPE_MASK) >> BH_CS_INST_SUBTYPE_SHIFT;

            room_masks[gBhState_0395] = (s16)(room_masks[gBhState_0395] | (s16)(1U << ((u32)obj_search_idx & BH_CS_BITMASK_LOW_SHIFT)));
            if (Cs_CallTestBitmaskPair(trigger_id >> 31, trigger_id) == 0) {
                World_ClearBitmaskPair(trigger_id >> 31, trigger_id);
                if (trigger_id < BH_CS_TRIGGER_DIRECT_LIMIT) {
                    void *era_table_raw = &gCsData_0010;
                    const BhCsEraTriggerRow *era_table = era_table_raw;
                    s32 era = gBhState_0004;

                    if (era_table[era].entries[trigger_id] != 0) {
                        pickup_triggered = TRUE;
                        gCsData_0116 |= BH_CS_STATE_FLAG_10;
                        Cs_Task_083(gCsData_0148);
                    }
                    if ((era != BH_CS_ERA_GREECE) || (trigger_id != BH_CS_TRIGGER_GREECE_SKIP)) {
                        Cs_Task_236(trigger_id);
                    }
                } else if (Comms_Routine_003() != 0) {
                    gCsData_0116 |= BH_CS_STATE_FLAG_100;
                    gCsData_0120 = 1;
                }
            }
        }
        break;

    case BH_CS_OBJ_KIND_POWERUP:
        if ((obj->active_flags & BH_CS_INST_ACTIVE) != 0U) {
            s32 powerup_type = (s32)(flags_2c & BH_CS_INST_SUBTYPE_MASK) >> BH_CS_INST_SUBTYPE_SHIFT;
            u32 obj_bit_mask = 1U << ((u32)obj_search_idx & BH_CS_BITMASK_LOW_SHIFT);

            if (((s32)room_masks[gBhState_0395] & (s32)obj_bit_mask) == 0) {
                if ((Cs_Task_076(powerup_type) == 0) && (Cs_Task_077(powerup_type) == 0)) {
                    void *powerup_table_raw = &gCsData_0009;
                    const BhCsPowerupInfo *powerup_table = powerup_table_raw;
                    const BhCsPowerupInfo *powerup_info = &powerup_table[powerup_type];
                    void *veh_types_raw = &gArenaWork_0017;
                    const ActorChoreographyHelpersBhCsVehicleTypeInfo *veh_types = veh_types_raw;
                    BhCsPlayerView *player = Cs_AddrToPtr(gBhState_0019);

                    osSyncPrintf("PowerUp:%d, ObjSearchIndex=%d \n", (u8)powerup_type, (s16)gCsData_0148);
                    osSyncPrintf("AlienArtefacts=%d \n", (u8)gBhState_0167);
                    osSyncPrintf("EnteredRoom=%d \n", (u8)gBhState_0395);

                    Cs_Task_078(powerup_type);
                    Cs_Task_079(powerup_type);

                    if ((gBhState_0004 != BH_CS_ERA_JAVA) ||
                        (powerup_info->segment_addr != Cs_PtrToAddr(gRspSegment_0032))) {
                        gCsData_0116 |= BH_CS_STATE_FLAG_10;
                        Cs_Task_083(gCsData_0148);
                    }

                    if (powerup_info->persistent_flag == 1U) {
                        room_masks[gBhState_0395] = (s16)(room_masks[gBhState_0395] | (s16)(1U << ((u32)gCsData_0148 & BH_CS_BITMASK_LOW_SHIFT)));
                    }

                    pickup_triggered = TRUE;
                    if (powerup_type == BH_CS_POWERUP_HEALTH_QUARTER) {
                        player->health = (s16)(player->health + ((s32)veh_types[player->type_id].max_health / 4));
                        Cs_ClampPlayerHealth(player, veh_types);
                    } else if (powerup_type == BH_CS_POWERUP_HEALTH_FULL) {
                        player->health = (s16)veh_types[player->type_id].max_health;
                        Cs_ClampPlayerHealth(player, veh_types);
                    } else {
                        (void)Comms_Routine_008((s16)powerup_type);
                        osSyncPrintf("\n\n\n GIVING DELAYED POWERUP TYPE=%d\n", (u8)powerup_type);
                    }

                    Cs_Task_235(powerup_type);
                }
            }
        }
        break;

    case BH_CS_OBJ_KIND_SCRIPT:
        play_sfx = Cs_Task_084(obj_search_idx);
        break;

    default:
        break;
    }

    if (play_sfx != 0) {
        if (pickup_triggered != FALSE) {
            Audio_Routine_059(BH_CS_SFX_PICKUP);
        } else {
            Audio_NoOpStub();
        }
    }
}
