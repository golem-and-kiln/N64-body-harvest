/* Indoor cutscene ambient state updates, room object interaction matching, item handoff, and debug placement tools. */
#include "game_api.h"
#include "cutscene/actor_choreography_core.h"

STATIC_ASSERT(sizeof(BhCsBuildingSlot) == 0x18, "BhCsBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCsVehicleTypeInfo) == 0x70, "BhCsVehicleTypeInfo must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhCsObjectEntry) == 0x48, "BhCsObjectEntry must be 0x48 bytes");
STATIC_ASSERT(sizeof(BhCsTriggerEntry) == 0x30, "BhCsTriggerEntry must be 0x30 bytes");

/* Converts a 32-bit guest virtual address stored in a u32 global into a host pointer without pointer casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument signature. */
static s32 Cs_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCsBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

/* Applies era- and stage-specific cutscene action overrides when an interactive trigger fires. */
static void Cs_ApplyInteractiveAction(u8 obj_idx) {
    u32 room_state = gCsData_0168;

    switch (gBhState_0004) {
    case BH_CS_ERA_GREECE:
        if (room_state == BH_CS_ROOM_STATE_4) {
            if (obj_idx == BH_CS_OBJ_ID_9) {
                gCsData_0116 = (gCsData_0116 | BH_CS_FLAG_ACTION_LOCK) & ~BH_CS_FLAG_INTERACTING;
                gCsData_0119 = BH_CS_ACTION_2;
            } else if (obj_idx == BH_CS_OBJ_ID_3) {
                gCsData_0116 = (gCsData_0116 | BH_CS_FLAG_ACTION_LOCK) & ~BH_CS_FLAG_INTERACTING;
                gCsData_0119 = BH_CS_ACTION_1;
            } else if (obj_idx == BH_CS_OBJ_ID_12) {
                gCsData_0116 = (gCsData_0116 | BH_CS_FLAG_ACTION_LOCK) & ~BH_CS_FLAG_INTERACTING;
                gCsData_0119 = BH_CS_ACTION_0;
            }
        }
        break;

    case BH_CS_ERA_JAVA:
        if ((room_state == BH_CS_ROOM_STATE_0) && (obj_idx == BH_CS_OBJ_ID_27)) {
            gCsData_0116 = (gCsData_0116 | BH_CS_FLAG_ACTION_LOCK) & ~BH_CS_FLAG_INTERACTING;
            gCsData_0119 = BH_CS_ACTION_3;
        }
        if ((room_state == BH_CS_ROOM_STATE_3) && (obj_idx == BH_CS_OBJ_ID_25)) {
            gCsData_0119 = BH_CS_ACTION_4;
            gCsData_0116 = (gCsData_0116 | BH_CS_FLAG_ACTION_LOCK) & ~BH_CS_FLAG_INTERACTING;
        }
        if ((room_state == BH_CS_ROOM_STATE_3) && (obj_idx == BH_CS_OBJ_ID_21)) {
            gCsData_0119 = BH_CS_ACTION_5;
            gCsData_0116 = (gCsData_0116 | BH_CS_FLAG_ACTION_LOCK) & ~BH_CS_FLAG_INTERACTING;
        }
        break;

    case BH_CS_ERA_COMET:
        if (obj_idx == BH_CS_OBJ_ID_4) {
            gCsData_0116 = (gCsData_0116 | BH_CS_FLAG_ACTION_LOCK) & ~BH_CS_FLAG_INTERACTING;
            gCsData_0119 = BH_CS_ACTION_7;
        }
        break;

    default:
        break;
    }
}

void Cs_Task_057(void) {
    void *player_raw = Cs_AddrToPtr(gBhState_0019);
    BhCsPlayerVehicle *player = player_raw;
    void *vtypes_raw = &gArenaWork_0101;
    const BhCsVehicleTypeInfo *vehicle_types = vtypes_raw;
    void *bld_raw = &gBhState_0015;
    BhCsBuildingByteView *bld_view = bld_raw;
    void *timers_raw = &gBhState_0187;
    u8 *timers = timers_raw;

    if ((gBhState_0004 == BH_CS_ERA_JAVA) &&
        (Cs_TestBitmaskPair(0, BH_CS_WFLAG_JAVA_AMBIENT) != 0) &&
        ((gBhState_0395 == BH_CS_JAVA_STAGE_7E) ||
         (gBhState_0395 == BH_CS_JAVA_STAGE_81) ||
         (gBhState_0395 == BH_CS_JAVA_STAGE_89)) &&
        ((gCsData_0117 % BH_CS_JAVA_SFX_PERIOD) == 0)) {
        Audio_Routine_059(BH_CS_JAVA_SFX_ID);
    }

    if (gBhState_0004 == BH_CS_ERA_AMERICA) {
        if (gBhState_0395 == BH_CS_AMERICA_STAGE_41) {
            bld_view->state_503 = (u8)((bld_view->state_503 & BH_CS_BLD53_CLEAR_MASK) | BH_CS_BLD53_SET_BITS);
        }
    } else if (gBhState_0004 == BH_CS_ERA_SIBERIA) {
        s32 stage = gBhState_0395;

        switch (stage) {
        case BH_CS_SIBERIA_STAGE_1F:
            if (Cs_TestBitmaskPair(0, BH_CS_WFLAG_SIBERIA_HEAL) != 0) {
                u16 max_hp;

                player->health = (s16)(player->health + BH_CS_SIBERIA_HEAL_STEP);
                max_hp = vehicle_types[player->type_id].max_health;
                if ((s32)max_hp < (s32)player->health) {
                    player->health = (s16)max_hp;
                }
            }
            break;

        case BH_CS_SIBERIA_STAGE_20:
            if ((Cs_TestBitmaskPair(0, BH_CS_WFLAG_SIBERIA_LOW_HP) == 0) &&
                ((gCsData_0117 % BH_CS_SIBERIA_DAMAGE_PERIOD) == 0) &&
                (player->health > 0)) {
                s16 next_hp;

                player->flags_20 |= BH_CS_PLAYER_DAMAGE_FLAG;
                next_hp = (s16)(player->health - BH_CS_SIBERIA_DAMAGE_STEP);
                player->health = (next_hp < 0) ? 0 : next_hp;
            }
            break;

        case BH_CS_SIBERIA_STAGE_24:
        case BH_CS_SIBERIA_STAGE_25:
        case BH_CS_SIBERIA_STAGE_2F:
        case BH_CS_SIBERIA_STAGE_30:
        case BH_CS_SIBERIA_STAGE_31:
            if ((gCsData_0117 % BH_CS_SIBERIA_TIMER_PERIOD) == 0) {
                timers[1] = (u8)(timers[1] + 1U);
            }
            break;

        case BH_CS_SIBERIA_STAGE_6E:
            if (Cs_TestBitmaskPair(0, BH_CS_WFLAG_SIBERIA_WARMTH) == 0) {
                World_ClearBitmaskPair(0, BH_CS_WFLAG_SIBERIA_WARMTH);
            }
            break;

        default:
            break;
        }

        if (gBhState_0395 != BH_CS_SIBERIA_STAGE_6E) {
            World_SetBitmaskPair(0, BH_CS_WFLAG_SIBERIA_WARMTH);
        }
    }

    if (gBhState_0004 == BH_CS_ERA_COMET) {
        s32 stage = gBhState_0395;

        if ((stage == BH_CS_COMET_STAGE_1) && ((gCsData_0117 % BH_CS_COMET_STAGE1_SFX_PERIOD) == 0)) {
            Audio_Routine_055(player_raw, BH_CS_COMET_STAGE1_SFX_ID, 0.0f, 0, BH_CS_COMET_STAGE1_SFX_PITCH);
        }
        if ((stage == BH_CS_COMET_STAGE_2) && (Cs_TestBitmaskPair(0, BH_CS_WFLAG_COMET_ALERT) == 0)) {
            Audio_Routine_055(player_raw, BH_CS_COMET_STAGE2_SFX_ID, 0.0f, 0, BH_CS_COMET_STAGE2_SFX_PITCH);
        }
    }

    if (Cs_TestBitmaskPair(0, BH_CS_WFLAG_GLOBAL_TRIGGER) != 0) {
        gCsData_0116 |= BH_CS_FLAG_GLOBAL_FLAG_SET;
    }
}

void Cs_Task_058(u8 obj_idx, u8 trigger_idx) {
    void *objs_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsObjectEntry *objects = objs_raw;
    void *entries_raw = &gCsData_0169;
    const BhCsTriggerEntry *entries = entries_raw;
    const BhCsObjectEntry *obj;
    s32 item_slot;

    if ((gCsData_0116 & BH_CS_FLAG_GIVE_CONTENTS) == 0) {
        return;
    }

    if (gCsData_0148 != (s32)trigger_idx) {
        if (gCsData_0148 == 0) {
            gCsData_0116 &= ~BH_CS_FLAG_GIVE_CONTENTS;
        }
        return;
    }

    osSyncPrintf("Give Obj Contents\n");
    obj = &objects[obj_idx];
    item_slot = (s32)(entries[trigger_idx].flags_2C & BH_CS_ITEM_SLOT_MASK) >> BH_CS_ITEM_SLOT_SHIFT;

    if ((obj->flags_40 & BH_CS_OBJ_FLAG_ROOM_ITEM) != 0U) {
        gCsData_0116 = (gCsData_0116 & ~BH_CS_FLAG_GIVE_CONTENTS) | BH_CS_FLAG_ITEM_GIVEN;
        if (item_slot != BH_CS_ITEM_SLOT_NONE) {
            void *room_raw = Cs_AddrToPtr(gCsData_0130);
            const BhCsRoomData *room = room_raw;

            gCsData_0131 = room->items[item_slot].item_a;
            gCsData_0132 = room->items[item_slot].item_b;
        }
        return;
    }

    gCsData_0116 &= ~BH_CS_FLAG_GIVE_CONTENTS;
    if ((obj->flags_40 & BH_CS_OBJ_FLAG_BOOK) != 0U) {
        osSyncPrintf("startBookIndex = %d\n", gCsData_0246);
        Comms_Routine_027((u16)((item_slot + gCsData_0246) - BH_CS_BOOK_INDEX_BIAS));
        gCsData_0116 |= BH_CS_FLAG_BOOK_OPEN;
        return;
    }

    Cs_Task_080(BH_CS_SEARCH_ACTIVATE_ARG);
}

void Cs_Task_059(void) {
}

u8 Cs_Task_060(u8 dir_mask, s32 entry_idx) {
    void *entries_raw = &gCsData_0169;
    const BhCsTriggerEntry *entries = entries_raw;
    u8 mapped = 0U;

    switch (entries[entry_idx].direction) {
    case BH_CS_DIR_NORTH:
        mapped = dir_mask;
        break;

    case BH_CS_DIR_EAST:
        if ((dir_mask & BH_CS_PAD_BIT_2) != 0U) {
            mapped |= BH_CS_PAD_BIT_1;
        }
        if ((dir_mask & BH_CS_PAD_BIT_3) != 0U) {
            mapped |= BH_CS_PAD_BIT_0;
        }
        if ((dir_mask & BH_CS_PAD_BIT_0) != 0U) {
            mapped |= BH_CS_PAD_BIT_2;
        }
        if ((dir_mask & BH_CS_PAD_BIT_1) != 0U) {
            mapped |= BH_CS_PAD_BIT_3;
        }
        break;

    case BH_CS_DIR_SOUTH:
        if ((dir_mask & BH_CS_PAD_BIT_2) != 0U) {
            mapped |= BH_CS_PAD_BIT_3;
        }
        if ((dir_mask & BH_CS_PAD_BIT_3) != 0U) {
            mapped |= BH_CS_PAD_BIT_2;
        }
        if ((dir_mask & BH_CS_PAD_BIT_0) != 0U) {
            mapped |= BH_CS_PAD_BIT_1;
        }
        if ((dir_mask & BH_CS_PAD_BIT_1) != 0U) {
            mapped |= BH_CS_PAD_BIT_0;
        }
        break;

    case BH_CS_DIR_WEST:
        if ((dir_mask & BH_CS_PAD_BIT_2) != 0U) {
            mapped |= BH_CS_PAD_BIT_0;
        }
        if ((dir_mask & BH_CS_PAD_BIT_3) != 0U) {
            mapped |= BH_CS_PAD_BIT_1;
        }
        if ((dir_mask & BH_CS_PAD_BIT_0) != 0U) {
            mapped |= BH_CS_PAD_BIT_3;
        }
        if ((dir_mask & BH_CS_PAD_BIT_1) != 0U) {
            mapped |= BH_CS_PAD_BIT_2;
        }
        break;

    default:
        break;
    }

    return mapped;
}

void Cs_Task_061(u8 obj_idx) {
    void *bld_raw = &gBhState_0015;
    const BhCsBuildingSlot *buildings = bld_raw;
    void *objs_raw = Cs_AddrToPtr(gCsData_0121);
    BhCsObjectEntry *objects = objs_raw;
    u32 bld_mode = (buildings[gBhState_0204].flags_08 >> BH_CS_BLD_MODE_SHIFT) & BH_CS_BLD_MODE_MASK;
    s32 use_radial = 0;

    switch (gBhState_0004) {
    case BH_CS_ERA_GREECE:
    case BH_CS_ERA_AMERICA:
        if (gCsData_0168 == BH_CS_ROOM_STATE_5) {
            use_radial = 1;
        }
        break;

    case BH_CS_ERA_JAVA:
        if (((gCsData_0168 == BH_CS_ROOM_STATE_0) && (bld_mode == BH_CS_BLD_MODE_9)) ||
            ((gCsData_0168 == BH_CS_ROOM_STATE_1) && (bld_mode == BH_CS_BLD_MODE_5)) ||
            (gCsData_0168 == BH_CS_ROOM_STATE_5)) {
            use_radial = 1;
        }
        break;

    case BH_CS_ERA_SIBERIA:
        if (((gCsData_0168 == BH_CS_ROOM_STATE_0) && (bld_mode == BH_CS_BLD_MODE_2)) ||
            ((gCsData_0168 == BH_CS_ROOM_STATE_1) && (bld_mode == BH_CS_BLD_MODE_8)) ||
            ((gCsData_0168 == BH_CS_ROOM_STATE_2) &&
             ((bld_mode == BH_CS_BLD_MODE_10) || (bld_mode == BH_CS_BLD_MODE_6))) ||
            (gCsData_0168 == BH_CS_ROOM_STATE_5)) {
            use_radial = 1;
        }
        break;

    case BH_CS_ERA_COMET:
        use_radial = 1;
        break;

    default:
        break;
    }

    if (use_radial != 0) {
        objects[obj_idx].flags_40 = (objects[obj_idx].flags_40 & ~BH_CS_OBJ_FLAG_04) | BH_CS_OBJ_FLAG_02;
    } else {
        objects[obj_idx].flags_40 = (objects[obj_idx].flags_40 | BH_CS_OBJ_FLAG_04) & ~BH_CS_OBJ_FLAG_02;
    }
}

void Cs_Task_062(void) {
    void *objs_raw = Cs_AddrToPtr(gCsData_0121);
    const BhCsObjectEntry *objects = objs_raw;
    void *entries_raw = &gCsData_0169;
    const BhCsTriggerEntry *entries = entries_raw;
    void *actor_raw = &gCsData_0193;
    const BhCsActorState *actor = actor_raw;
    void *masks_raw = &gBhState_0151;
    s16 *stage_masks = masks_raw;
    s32 matched = 0;
    s32 entry_idx;

    for (entry_idx = 0; entry_idx < gCsData_0161; entry_idx++) {
        const BhCsTriggerEntry *entry = &entries[entry_idx];
        u8 obj_idx = entry->obj_idx;
        const BhCsObjectEntry *obj = &objects[obj_idx];

        if ((((obj->flags_44 & BH_CS_OBJ_STATE_INACTIVE) != 0U) ||
             (Core_Routine_031(0, BH_CS_BTN_ACTION_MASK) != 0)) &&
            (gCsData_0116 == BH_CS_STATE_ACTIVE)) {
            if (obj_idx == BH_CS_SPECIAL_OBJ_ID) {
                Cs_Task_061(obj_idx);
            }

            switch (obj->flags_40 & BH_CS_OBJ_FLAG_MATCH_MASK) {
            case BH_CS_MATCH_BOX:
                matched = Cs_Task_074(entry_idx, (s32)actor->pos_x, (s32)actor->pos_z);
                if (matched != 0) {
                    s32 yaw_deg = (s32)(((f64)(u16)actor->yaw * BH_CS_DEG_HALF_CIRCLE) / BH_CS_FIXED16_HALF_CIRCLE);

                    matched = Cs_Task_073(entry->direction, yaw_deg);
                }
                break;

            case BH_CS_MATCH_RADIAL:
                matched = Cs_Task_072(entry_idx, (s32)entry->pos_x, (s32)entry->pos_z,
                                      (s32)actor->pos_x, (s32)actor->pos_z);
                if (matched != 0) {
                    matched = Cs_Task_090(entry->pos_x, entry->pos_z,
                                          (s16)(s32)actor->pos_x, (s16)(s32)actor->pos_z,
                                          (s32)((u16)actor->yaw), BH_CS_RADIAL_ANGLE_WINDOW);
                }
                break;

            case BH_CS_MATCH_PAD:
                if ((gCsData_0164 != 0) && (entry_idx == (s32)gCsData_0167)) {
                    u32 dir_bit = 1U << (((u32)gCsData_0166 + BH_CS_PAD_SHIFT_BIAS) & BH_CS_PAD_SHIFT_MASK);

                    if ((dir_bit & (u32)Cs_Task_060(obj->dir_mask_3C, entry_idx)) != 0U) {
                        matched = 1;
                        if ((dir_bit & BH_CS_PAD_PAIR_MASK) != 0U) {
                            stage_masks[gBhState_0395] |= (s16)(1 << entry_idx);
                        }
                    }
                }
                break;

            default:
                break;
            }

            if (matched != 0) {
                s32 item_slot = (s32)(entry->flags_2C & BH_CS_ITEM_SLOT_MASK) >> BH_CS_ITEM_SLOT_SHIFT;
                s32 bit_idx;

                if ((((obj->flags_40 & BH_CS_OBJ_FLAG_NO_SEARCH_ALT) != 0U) &&
                     ((entry->flags_2E & BH_CS_ENTRY_FLAG_2E_BIT0) != 0U)) ||
                    (((obj->flags_40 & BH_CS_OBJ_FLAG_BOOK) != 0U) && (item_slot == 0))) {
                    osSyncPrintf("NO SEARCH\n");
                    Audio_NoOpStub();
                    return;
                }

                bit_idx = (s32)(entry->bitmask_idx_2D & BH_CS_ENTRY_BITMASK_MASK);
                if (Cs_TestBitmaskPair(0, bit_idx) != 0) {
                    gCsData_0148 = entry_idx;
                    gCsData_0116 |= BH_CS_FLAG_INTERACTING;
                    Cs_ApplyInteractiveAction(obj_idx);
                    Cs_Task_103(entry_idx, (s32)entry->pos_x, (s32)entry->pos_z, (s32)obj_idx, gCsData_0168);
                    return;
                }

                if ((obj->flags_44 & BH_CS_OBJ_STATE_INACTIVE) == 0U) {
                    gCsData_0148 = entry_idx;
                    gCsData_0116 |= BH_CS_FLAG_INTERACTING;
                    Cs_Task_103(entry_idx, (s32)entry->pos_x, (s32)entry->pos_z, (s32)obj_idx, gCsData_0168);
                }
                return;
            }
        }

        Audio_NoOpStub();
    }
}

s32 Cs_Task_063(void) {
    return gCsData_0119;
}

void Cs_Task_064(void) {
    gCsData_0116 &= ~BH_CS_FLAG_ACTION_LOCK;
}

void Cs_Task_065(void) {
    Core_Routine_030(BH_CS_DBG_BTN_NEXT_OBJ);
    if ((gBhState_0092 & BH_CS_DBG_BTN_NEXT_OBJ) != 0U) {
        gCsData_0135 += 1;
        if (gCsData_0161 == gCsData_0135) {
            gCsData_0135 = 0;
        }
        osSyncPrintf("Active Debug Object:%d\n", gCsData_0135);
    }

    Core_Routine_030(BH_CS_DBG_BTN_PREV_OBJ);
    if ((gBhState_0092 & BH_CS_DBG_BTN_PREV_OBJ) != 0U) {
        gCsData_0135 -= 1;
        if (gCsData_0135 < 0) {
            gCsData_0135 = gCsData_0161 - 1;
        }
        osSyncPrintf("Active Debug Object:%d\n", gCsData_0135);
    }

    gCsData_0134 = 0;
    Core_Routine_030(BH_CS_DBG_BTN_CYCLE_MODE);
    if ((gBhState_0092 & BH_CS_DBG_BTN_CYCLE_MODE) != 0U) {
        gCsData_0133 += 1;
        gCsData_0134 = 1;
    }

    switch (gCsData_0133) {
    case BH_CS_DBG_PAD:
        Cs_Task_070();
        break;
    case BH_CS_DBG_MAIN_BOX_COLL:
        Cs_Task_068();
        break;
    case BH_CS_DBG_MODE_3:
        Cs_Task_069();
        break;
    case BH_CS_DBG_MODE_4:
        Cs_Task_071();
        break;
    case BH_CS_DBG_DOOR_WALKTO:
        Cs_Task_067();
        break;
    case BH_CS_DBG_OBJ_WALKTO:
        Cs_Task_066();
        break;
    default:
        gCsData_0133 = BH_CS_DBG_NONE;
        break;
    }
}

void Cs_Task_066(void) {
    static const BhCsDebugStep kWalkOffSteps[BH_CS_DBG_STEP_COUNT] = {
        { BH_CS_DBG_BTN_DPAD_RIGHT,  1,  0, 0 },
        { BH_CS_DBG_BTN_DPAD_LEFT,  -1,  0, 0 },
        { BH_CS_DBG_BTN_DPAD_UP,     0,  1, 0 },
        { BH_CS_DBG_BTN_DPAD_DOWN,   0, -1, 0 }
    };
    void *entries_raw = &gCsData_0169;
    const BhCsTriggerEntry *entries = entries_raw;
    void *objs_raw = Cs_AddrToPtr(gCsData_0121);
    BhCsObjectEntry *objects = objs_raw;
    BhCsObjectEntry *obj = &objects[entries[gCsData_0135].obj_idx];
    u16 buttons = gBhState_0092;
    s32 i;

    if (gCsData_0134 != 0) {
        osSyncPrintf("Changed Debug State To CHANGE OBJ WALKTO POS\n");
    }

    for (i = 0; i < BH_CS_DBG_STEP_COUNT; i++) {
        if ((buttons & kWalkOffSteps[i].mask) != 0U) {
            obj->walk_to_x_off = (s16)(obj->walk_to_x_off + kWalkOffSteps[i].dx);
            obj->walk_to_z_off = (s16)(obj->walk_to_z_off + kWalkOffSteps[i].dz);
            osSyncPrintf("WalkToXOff:%d WalkToZOff:%d\n", (s32)obj->walk_to_x_off, (s32)obj->walk_to_z_off);
        }
    }
}

void Cs_Task_067(void) {
    static const BhCsDebugStep kDoorWalkSteps[BH_CS_DBG_STEP_COUNT] = {
        { BH_CS_DBG_BTN_DPAD_RIGHT, -1,  0, 0 },
        { BH_CS_DBG_BTN_DPAD_LEFT,   1,  0, 0 },
        { BH_CS_DBG_BTN_DPAD_UP,     0, -1, 0 },
        { BH_CS_DBG_BTN_DPAD_DOWN,   0,  1, 0 }
    };
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    BhCsDoorState *door = door_raw;
    u16 buttons = gBhState_0092;
    s32 i;

    if (gCsData_0134 != 0) {
        osSyncPrintf("Changed Debug State To CHANGE DOOR WALKTO POS\n");
    }

    for (i = 0; i < BH_CS_DBG_STEP_COUNT; i++) {
        if ((buttons & kDoorWalkSteps[i].mask) != 0U) {
            door->walk_to_x += (s32)kDoorWalkSteps[i].dx;
            door->walk_to_z += (s32)kDoorWalkSteps[i].dz;
            osSyncPrintf("WalkToXPos:%d WalkToZPos:%d\n", door->walk_to_x, door->walk_to_z);
        }
    }
}

void Cs_Task_068(void) {
    static const BhCsDebugStep kBoxSizeSteps[BH_CS_DBG_STEP_COUNT] = {
        { BH_CS_DBG_BTN_DPAD_RIGHT, -1,  0, 0 },
        { BH_CS_DBG_BTN_DPAD_LEFT,   1,  0, 0 },
        { BH_CS_DBG_BTN_DPAD_UP,     0,  1, 0 },
        { BH_CS_DBG_BTN_DPAD_DOWN,   0, -1, 0 }
    };
    void *entries_raw = &gCsData_0169;
    const BhCsTriggerEntry *entries = entries_raw;
    void *objs_raw = Cs_AddrToPtr(gCsData_0121);
    BhCsObjectEntry *objects = objs_raw;
    BhCsObjectEntry *obj = &objects[entries[gCsData_0135].obj_idx];
    u16 buttons = gBhState_0092;
    s32 i;

    if (gCsData_0134 != 0) {
        osSyncPrintf("Changed Debug State To MAIN BOX COLL\n");
    }

    for (i = 0; i < BH_CS_DBG_STEP_COUNT; i++) {
        if ((buttons & kBoxSizeSteps[i].mask) != 0U) {
            obj->width = (u16)(obj->width + kBoxSizeSteps[i].dx);
            obj->depth = (u16)(obj->depth + kBoxSizeSteps[i].dz);
            osSyncPrintf("Obj:%d Width:%d Depth:%d\n", gCsData_0135, (s32)obj->width, (s32)obj->depth);
        }
    }
}
