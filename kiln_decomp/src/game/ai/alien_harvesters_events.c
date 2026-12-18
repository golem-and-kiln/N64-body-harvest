/* Level vehicle-spawn initialization, patrol setup, and per-frame harvester/vehicle event callbacks. */
#include "game_api.h"
#include "ai/alien_harvesters_events.h"

STATIC_ASSERT(sizeof(BhEventVehicleType) == 0x70, "BhEventVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhEventVehicle) == 0x5C, "BhEventVehicle must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhEventVehicleStartInfo) == 0x12, "BhEventVehicleStartInfo must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhEventTriplet) == 0x06, "BhEventTriplet must be 0x06 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhEvent_AddrToPtr(u32 addr) {
    BhEventAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host data pointer into a 32-bit guest address without casts. */
static u32 BhEvent_PtrToAddr(void *ptr) {
    BhEventAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a callback function pointer into a 32-bit guest address without casts. */
static u32 BhEvent_FnToAddr(BhEventCallbackFn fn) {
    BhEventAddrConv conv = { 0 };

    conv.fn = fn;
    return (u32)conv.addr;
}

/* Calls WeaponsAnd_001 with its true signed s32 return value (-1 when outside buildings). */
static s32 BhEvent_QueryGroundZone(s16 pos_x, s16 pos_z, s16 *out_y) {
    void *fn_raw = WeaponsAnd_001;
    BhEventGroundQueryFn query_fn = fn_raw;

    return query_fn(pos_x, pos_z, out_y);
}

/* Advances the ramp accumulator in gArenaWork_0634/0632 and clears the callback on completion or zero fuel. */
static void BhEvent_StepRamp(s16 accel_step, s16 max_limit, s16 clamp_val) {
    BhEventVehicle *active_vehicle = BhEvent_AddrToPtr(gBhState_0019);

    gArenaWork_0634 += accel_step;
    gArenaWork_0632 += gArenaWork_0634;
    if (gArenaWork_0632 >= max_limit) {
        gArenaWork_0633 = 0;
        gArenaWork_0632 = clamp_val;
        gArenaWork_0583 = 0U;
    }
    if (active_vehicle->fuel_3C == 0) {
        gArenaWork_0633 = 0;
        gArenaWork_0583 = 0U;
    }
}

/* Registers a fuel-gated event callback in gArenaWork_0583 when none is currently active. */
static void BhEvent_TryStartFuelCallback(BhEventCallbackFn callback) {
    BhEventVehicle *active_vehicle = BhEvent_AddrToPtr(gBhState_0019);

    if ((active_vehicle->fuel_3C != 0) && (gArenaWork_0583 == 0U)) {
        gArenaWork_0633 = 1;
        gArenaWork_0583 = BhEvent_FnToAddr(callback);
        gArenaWork_0634 = 0;
    }
}

void AlienHarvesters_121(s16 *vehicle_words, void *start_info_ptr) {
    void *vehicle_raw = vehicle_words;
    BhEventVehicle *vehicle = vehicle_raw;
    BhEventVehicleStartInfo *start_info = start_info_ptr;
    s16 grid_x = start_info->grid_x;
    s16 grid_z = start_info->grid_z;
    s16 offset_x;
    s16 offset_z;
    s32 base_x;
    s32 base_z;

    AlienHarvesters_120((s8)grid_x, (s8)grid_z, &offset_x, &offset_z);

    base_x = (s32)grid_x << BH_EVENT_CELL_SHIFT;
    AlienHarvesters_112(vehicle_words, (f32)(base_x + offset_x));

    base_z = (s32)grid_z << BH_EVENT_CELL_SHIFT;
    AlienHarvesters_114(vehicle_words, (f32)(base_z + offset_z));

    vehicle->patrol_x_40 = (s16)(base_x + offset_x);
    vehicle->patrol_z_42 = (s16)(base_z + offset_z);
    vehicle->grid_x_47 = (s8)grid_x;
    vehicle->timer_45 = BH_EVENT_PATROL_TIMER_INIT;
    vehicle->flags_20 |= BH_EVENT_VEHICLE_FLAG_PATROL;
    vehicle->grid_z_48 = (s8)grid_z;

    switch ((u16)start_info->yaw) {
    case BH_EVENT_YAW_NORTH:
        vehicle->dir_mask_44 = BH_EVENT_DIR_8;
        return;
    case BH_EVENT_YAW_EAST:
        vehicle->dir_mask_44 = BH_EVENT_DIR_1;
        return;
    case BH_EVENT_YAW_SOUTH:
        vehicle->dir_mask_44 = BH_EVENT_DIR_4;
        return;
    default:
        vehicle->dir_mask_44 = BH_EVENT_DIR_2;
        return;
    }
}

void AlienHarvesters_122(void) {
    void *types_raw = &gArenaWork_0017;
    BhEventVehicleType *vehicle_types = types_raw;
    void *triplets_raw = &gArenaWork_0556;
    BhEventTriplet *triplets = triplets_raw;
    void *slot_flags_raw = &gArenaWork_0056;
    s8 *slot_flags = slot_flags_raw;
    void *start_infos_raw = &gArenaWork_0106;
    BhEventVehicleStartInfo *start_infos = start_infos_raw;
    void *vehicles_raw = &gBhState_0011;
    BhEventVehicle *vehicles = vehicles_raw;
    s32 i;
    s16 ground_y;

    gArenaWork_0627 = 0;
    gGameData_0268 = 0U;
    if (gArenaWork_0100 != BH_EVENT_LEVEL_READY_MAGIC) {
        Render_Routine_048(0, 1);
        return;
    }

    for (i = BH_EVENT_VEHICLE_TYPE_COUNT - 1; i >= 0; i--) {
        if ((gBhState_0004 != BH_EVENT_ERA_3) || (i != BH_EVENT_VEHICLE_TYPE_SKIP_IDX)) {
            BhEventVehicleType *type_entry = &vehicle_types[i];
            s32 half_x = type_entry->dim_x_34 >> 1;
            s32 half_z = type_entry->dim_z_36 >> 1;
            f32 dist_sq = (f32)((half_x * half_x) + (half_z * half_z));

            if (type_entry->shape_kind_16 != BH_EVENT_SHAPE_PLANAR) {
                s32 half_y = type_entry->dim_y_38 >> 1;
                dist_sq += (f32)(half_y * half_y);
            }
            type_entry->bound_sq_08 = (s32)dist_sq;
            type_entry->bound_radius_0C = (s16)(s32)sqrtf(dist_sq);
        }
    }

    gArenaWork_0543 = 0;
    gArenaWork_0606 = 0;
    gArenaWork_0638 = 0;
    gArenaWork_0580 = 0;
    gArenaWork_0587 = 0;
    gArenaWork_0569 = 0;
    gArenaWork_0581 = 0;
    gArenaWork_0596 = 0;
    gArenaWork_0597 = 0;
    gArenaWork_0607 = BH_EVENT_INIT_DEFAULT_607;
    gArenaWork_0258 = 0;
    gArenaWork_0633 = 0;
    gArenaWork_0528 = 0U;
    gBhState_0463 = 0;
    gBhState_0394 = 0;
    gArenaWork_0565 = 0;
    gArenaWork_0031 = 0;
    gArenaWork_0639 = 0;
    gArenaWork_0583 = 0U;
    gArenaWork_0603 = 0;
    gArenaWork_0533 = 0U;
    gArenaWork_0604 = 0;
    gArenaWork_0628 = BH_EVENT_INIT_DEFAULT_628;
    gArenaWork_0064 = 0;
    gArenaWork_0609 = 0U;
    gArenaWork_0731 = 0;
    gArenaWork_0564 = 0;
    gArenaWork_0592 = 0;
    gArenaWork_0602 = 0U;
    gArenaWork_0601 = 0U;
    gArenaWork_0554 = 0;
    gArenaWork_0599 = 0U;
    gArenaWork_0555 = 0;
    gArenaWork_0647 = 0;
    gArenaWork_0648 = 0;
    gBhState_0019 = 0U;
    gBhState_0214 = BhEvent_PtrToAddr(&gBhState_0213);
    gArenaWork_0605 = 0;
    gBhConstFlt_0125 = 0.0f;
    gBhConstFlt_0126 = 0.0f;
    gArenaWork_0608 = 0;
    gArenaWork_0526 = 0;
    gArenaWork_0527 = 0;
    gArenaWork_0570 = 0;
    gArenaWork_0259 = 0;
    gArenaWork_0538 = 0U;
    gArenaWork_0144 = 1;
    gArenaWork_0593 = BH_EVENT_INIT_DEFAULT_593;
    gArenaWork_0594 = BH_EVENT_INIT_DEFAULT_594;
    gArenaWork_0623 = 0;
    gArenaWork_0622 = BH_EVENT_INIT_DEFAULT_622;
    gArenaWork_0239 = BH_EVENT_INIT_DEFAULT_239;
    gArenaWork_0571 = 0;
    gArenaWork_0552 = BhEvent_PtrToAddr(&gArenaWork_0553);
    gArenaWork_0541 = 0U;
    gArenaWork_0548 = 0U;
    gArenaWork_0550 = BhEvent_PtrToAddr(&gArenaWork_0551);
    gArenaWork_0161 = 0;
    gArenaWork_0591 = 0;
    gArenaWork_0632 = gArenaWork_0591;
    gBhState_0412 = BH_EVENT_INIT_DEFAULT_412;
    gBhState_0413 = BH_EVENT_INIT_DEFAULT_413;
    gBhState_0414 = BH_EVENT_INIT_DEFAULT_414;

    for (i = BH_EVENT_TRIPLET_COUNT - 1; i >= 0; i--) {
        triplets[i].val_04 = 0;
        triplets[i].val_02 = 0;
        triplets[i].val_00 = 0;
    }

    for (i = BH_EVENT_VEHICLE_SLOT_COUNT - 1; i >= 0; i--) {
        BhEventVehicle *veh = &vehicles[i];
        void *veh_raw = veh;
        s16 *veh_words = veh_raw;
        BhEventVehicleStartInfo *info = &start_infos[i];
        BhEventVehicleType *type_info = &vehicle_types[(u16)info->type_id & BH_EVENT_TYPE_MASK];
        s16 yaw;

        veh->type_id = (u8)info->type_id;
        AlienHarvesters_099(veh_words);
        AlienHarvesters_112(veh_words, (f32)(((s32)info->grid_x << BH_EVENT_CELL_SHIFT) + BH_EVENT_CELL_CENTER));
        AlienHarvesters_114(veh_words, (f32)(((s32)info->grid_z << BH_EVENT_CELL_SHIFT) + BH_EVENT_CELL_CENTER));
        if (BhEvent_QueryGroundZone(veh->pos_x, veh->pos_z, &ground_y) != BH_EVENT_GROUND_NONE) {
            veh->flags_20 |= BH_EVENT_VEHICLE_FLAG_SURFACE;
        }
        AlienHarvesters_113(veh_words, (f32)ground_y);

        yaw = (s16)(BH_EVENT_ANGLE_QUARTER - info->yaw);
        veh->target_yaw_0E = yaw;
        veh->yaw_06 = yaw;
        veh->slot_bits_46 = (u8)(((u32)i & BH_EVENT_SLOT_BITS_MASK) | (veh->slot_bits_46 & BH_EVENT_SLOT_HIGH_MASK));
        slot_flags[i] = (s8)info->extra_0E;

        if ((info->type_id != 0) || (i == 0)) {
            veh->flags_20 |= BH_EVENT_VEHICLE_FLAG_ACTIVE;
        }
        if ((gBhState_0004 == BH_EVENT_ERA_1) && (veh->type_id == BH_EVENT_TYPE_12) && (gBhState_0026 > 0)) {
            veh->flags_20 &= BH_EVENT_VEHICLE_FLAG_CLEAR_15;
        }
        if (((info->spawn_flags & BH_EVENT_SPAWN_FLAG_PATROL) != 0) &&
            ((gBhState_0004 != BH_EVENT_ERA_3) || (veh->type_id != BH_EVENT_TYPE_0D))) {
            AlienHarvesters_121(veh_words, info);
        }

        if (info->fuel_pct == 1) {
            veh->fuel_3C = 1;
        } else {
            f64 base_fuel = (f64)(f32)((s32)type_info->base_fuel_61 << BH_EVENT_CELL_SHIFT);
            f64 fuel_scale = (f64)(f32)info->fuel_pct * BH_EVENT_PERCENT_SCALE;
            veh->fuel_3C = (s16)(s32)(base_fuel * fuel_scale);
        }

        veh->health = (s16)(s32)((f64)(f32)type_info->max_health_3A * ((f64)(f32)info->health_pct * BH_EVENT_PERCENT_SCALE));
    }

    AlienHarvesters_096();
    AlienHarvesters_133(0, 0);
    AlienHarvesters_116();
    if (gBhState_0004 == BH_EVENT_ERA_5) {
        gArenaWork_0031 |= BH_EVENT_ARENA_FLAG_ERA5;
    }
}

void AlienHarvesters_123(void) {
    BhEvent_StepRamp(BH_EVENT_ACCEL_STEP_FAST, BH_EVENT_LIMIT_FAST, BH_EVENT_CLAMP_FAST);
}

void AlienHarvesters_124(void) {
    BhEvent_StepRamp(BH_EVENT_ACCEL_STEP_SLOW, BH_EVENT_LIMIT_SLOW, BH_EVENT_CLAMP_SLOW);
}

void AlienHarvesters_125(void) {
    gArenaWork_0634 += 1;
    if (gArenaWork_0634 >= BH_EVENT_TIMER_LIMIT_16) {
        gArenaWork_0633 = 0;
        gArenaWork_0583 = 0U;
    }
}

void AlienHarvesters_126(void) {
    BhEventVehicle *active_vehicle = BhEvent_AddrToPtr(gBhState_0019);

    gArenaWork_0634 += 1;
    if (gArenaWork_0634 >= BH_EVENT_TIMER_LIMIT_21) {
        gArenaWork_0633 = 0;
        gArenaWork_0583 = 0U;
    }
    active_vehicle->flags_20 |= BH_EVENT_VEHICLE_FLAG_ACTIVE_2;
    gArenaWork_0628 = Render_Routine_040(
        0,
        BH_EVENT_RENDER_END_VAL,
        ((s32)gArenaWork_0634 * BH_EVENT_RENDER_STEP_MUL) & BH_EVENT_PROGRESS_MASK
    );
}

void AlienHarvesters_127(void) {
    BhEvent_TryStartFuelCallback(AlienHarvesters_123);
}

void AlienHarvesters_128(void) {
    BhEvent_TryStartFuelCallback(AlienHarvesters_123);
}

void AlienHarvesters_129(void) {
    BhEvent_TryStartFuelCallback(AlienHarvesters_124);
}

void AlienHarvesters_130(void) {
    if (gArenaWork_0583 == 0U) {
        void *active_raw = BhEvent_AddrToPtr(gBhState_0019);
        s16 *active_words = active_raw;
        BhEventVehicle *active_vehicle = active_raw;

        gArenaWork_0633 = 1;
        gArenaWork_0583 = BhEvent_FnToAddr(AlienHarvesters_126);
        gArenaWork_0634 = 0;
        active_vehicle->flags_20 |= BH_EVENT_VEHICLE_FLAG_ACTIVE_2;
        AlienHarvesters_109(active_words, 1.0f);
        active_vehicle->event_count_2E = (s16)(active_vehicle->event_count_2E + 1);
    }
}

void AlienHarvesters_131(void *type_ptr) {
    BhEventVehicleType *type_info = type_ptr;
    void *table_raw = &gArenaWork_0017;
    const BhEventVehicleType *type_table = table_raw;

    switch (type_info->event_mode_58) {
    case BH_EVENT_MODE_START_1:
        AlienHarvesters_127();
        break;
    case BH_EVENT_MODE_START_3:
        AlienHarvesters_128();
        break;
    case BH_EVENT_MODE_START_5:
        AlienHarvesters_130();
        break;
    case BH_EVENT_MODE_START_7:
        AlienHarvesters_129();
        break;
    default:
        break;
    }

    if ((gBhState_0004 == BH_EVENT_ERA_2) && ((type_info - type_table) == BH_EVENT_ERA2_SPECIAL_TYPE_IDX)) {
        gArenaWork_0638 = BH_EVENT_ERA2_SPECIAL_OFFSET;
    }
}

void AlienHarvesters_132(void *type_ptr) {
    const BhEventVehicleType *type_info = type_ptr;
    u8 mode = type_info->event_mode_58;

    if ((mode == BH_EVENT_MODE_STOP_2) || (mode == BH_EVENT_MODE_STOP_4) || (mode == BH_EVENT_MODE_STOP_8)) {
        gArenaWork_0632 = 0;
        gArenaWork_0634 = 0;
        gArenaWork_0583 = 0U;
    }
}
