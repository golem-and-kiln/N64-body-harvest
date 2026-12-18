/* Player/vehicle/building transition helpers, anim event triggers, turn input scaling, and flag helpers. */
#include "game_api.h"
#include "ai/alien_harvesters_helpers.h"

STATIC_ASSERT(sizeof(BhHarvesterPos3s) == 6, "BhHarvesterPos3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhHarvesterRuleEntry) == 0x20, "BhHarvesterRuleEntry must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhHarvesterContPad) == 4, "BhHarvesterContPad must be 4 bytes");
STATIC_ASSERT(sizeof(BhHarvesterVehicleSlot) == 0x5C, "BhHarvesterVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhHarvesterVehicleTypeInfo) == 0x70, "BhHarvesterVehicleTypeInfo must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhHarvesterTransitionState) == 0x18, "BhHarvesterTransitionState must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhHarvesterBuildingMeta) == 0x18, "BhHarvesterBuildingMeta must be 0x18 bytes");

/* Converts a 32-bit guest address into a generic pointer without pointer casts. */
static void *BhHarvester_AddrToPtr(u32 addr) {
    BhHarvesterPtrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

s32 AlienHarvesters_013(s32 entry_idx, void *ctx_raw) {
    void *table_raw = &gGameData_0241;
    const BhHarvesterRuleEntry *entries = table_raw;
    const BhHarvesterRuleEntry *entry = &entries[entry_idx];
    const BhHarvesterRuleContext *ctx = ctx_raw;
    s16 entry_code = entry->code_0C;
    f32 entry_value = entry->value_10;

    if ((ctx->code_298 == entry_code && ctx->value_29C == entry_value) ||
        (entry_value == BH_HARVESTER_WILDCARD_FLOAT && entry_code < ctx->code_298) ||
        (entry_value == BH_HARVESTER_WILDCARD_FLOAT && entry_code == BH_HARVESTER_WILDCARD_CODE)) {
        return 1;
    }

    return 0;
}

void AlienHarvesters_014(s16 *pos_words, s32 event_id, void *trigger_raw) {
    void *pos_raw = pos_words;
    const BhHarvesterPos3s *pos = pos_raw;
    const BhHarvesterAnimTrigger *trigger = trigger_raw;
    void *player_raw = BhHarvester_AddrToPtr(gBhState_0019);
    s16 *player_words = player_raw;
    const BhHarvesterPos3s *player_pos = player_raw;

    switch (event_id) {
    case BH_HARVESTER_EVENT_05:
        if (trigger->phase == 3 && trigger->progress == 1.0f) {
            DestructiblesAnd_053(pos->x, pos->z, BH_HARVESTER_DESTRUCT_RADIUS);
        }
        break;

    case BH_HARVESTER_EVENT_30:
        if (trigger->phase == 1 && trigger->progress == 1.0f) {
            WaveAnd_058(player_words, BH_HARVESTER_SFX_8D, player_pos->x, player_pos->y, player_pos->z, -1.0f);
        }
        break;

    case BH_HARVESTER_EVENT_2A:
        if (trigger->phase == 2 && trigger->progress == 1.0f) {
            WaveAnd_058(player_words, BH_HARVESTER_SFX_8D, player_pos->x, player_pos->y, player_pos->z, -1.0f);
        }
        break;

    case BH_HARVESTER_EVENT_00:
        if ((trigger->phase == 3 || trigger->phase == 8) && trigger->progress == 1.0f) {
            s16 player_y = player_pos->y;

            if (player_y < gArenaWork_0009) {
                s16 splash_sfx = (s16)((Core_Routine_037() & 1) + BH_HARVESTER_SFX_SPLASH_BASE);

                WaveAnd_058(player_words, splash_sfx, player_pos->x, player_pos->y, player_pos->z, -1.0f);
                DestructiblesAnd_033(
                    player_pos->x,
                    (s16)(gArenaWork_0009 + 3),
                    player_pos->z,
                    BH_HARVESTER_SPLASH_ARG,
                    1U
                );
                return;
            }
            WaveAnd_058(player_words, BH_HARVESTER_SFX_3E7, player_pos->x, player_y, player_pos->z, -1.0f);
        }
        break;

    default:
        break;
    }
}

void AlienHarvesters_015(s16 *actor_words, u16 *pad_words) {
    void *actor_raw = actor_words;
    BhHarvesterActorYaw *actor = actor_raw;
    void *pad_raw = pad_words;
    const BhHarvesterContPad *pad = pad_raw;
    s8 stick_x;
    s16 yaw_step;

    actor->state_22 = 0;
    AlienHarvesters_111(actor_words, 0.0f);

    stick_x = pad->stick_x;
    if (stick_x >= BH_HARVESTER_STICK_LIMIT + 1) {
        stick_x = BH_HARVESTER_STICK_LIMIT;
    }
    if (stick_x < -BH_HARVESTER_STICK_LIMIT) {
        stick_x = -BH_HARVESTER_STICK_LIMIT;
    }

    yaw_step = (s16)((s32)(stick_x * stick_x * stick_x) >> BH_HARVESTER_STICK_CUBE_SHIFT);
    if ((gBhState_0025 & BH_HARVESTER_FLAG_SLOW_TURN) == 0) {
        yaw_step = (s16)(yaw_step * 2);
    }

    actor->yaw = (s16)(actor->yaw + yaw_step);
}

void AlienHarvesters_016(s16 unused_param) {
    (void)unused_param;
    gArenaWork_0467 |= BH_HARVESTER_FLAG_BIT_12;
    Core_Routine_005(BH_HARVESTER_RUMBLE_STRENGTH, BH_HARVESTER_RUMBLE_HOLD, BH_HARVESTER_RUMBLE_DECAY);
}

void AlienHarvesters_017(s16 exit_x, s16 exit_y, s16 exit_z) {
    void *trans_raw = &gArenaWork_0458;
    BhHarvesterTransitionState *transition = trans_raw;
    void *ext_raw = &gArenaWork_0463;
    BhHarvesterTransitionExt *ext = ext_raw;

    if (gBhState_0433 != 0) {
        return;
    }

    gBhState_0433 = 1;
    transition->mode = BH_TRANSITION_MODE_EXIT_POINT;
    transition->transition_flag = 0;
    transition->target_x = exit_x;
    transition->target_y = exit_y;
    transition->target_z = exit_z;
    ext->float_008 = 0.0f;
    ext->float_010 = 0.0f;

    osSyncPrintf("attempt to exit to point %d,%d,%d\n", (s32)exit_x, (s32)exit_y, (s32)exit_z);
    gBhConstFlt_0109 = BH_HARVESTER_EXIT_CAM_DIST;

    if ((gArenaWork_0009 - BH_HARVESTER_WATER_EXIT_MARGIN) >= exit_y) {
        AlienHarvesters_005();
        return;
    }
    AlienHarvesters_006();
}

void AlienHarvesters_018(s16 entry_arg0, s16 vehicle_idx, s16 entry_arg2, s16 *ref_pos_words) {
    void *vehicles_raw = &gBhState_0011;
    const BhHarvesterVehicleSlot *vehicles = vehicles_raw;
    void *types_raw = &gArenaWork_0017;
    const BhHarvesterVehicleTypeInfo *vehicle_types = types_raw;
    const BhHarvesterVehicleSlot *vehicle = &vehicles[vehicle_idx];
    const BhHarvesterVehicleTypeInfo *vtype = &vehicle_types[vehicle->type_id];
    void *trans_raw = &gArenaWork_0458;
    BhHarvesterTransitionState *transition = trans_raw;
    void *ref_raw = ref_pos_words;
    const BhHarvesterPos3s *ref_pos = ref_raw;
    f32 angle_rad;
    f32 sin_yaw;
    f32 cos_yaw;
    f32 offset_x;
    f32 offset_z;
    s16 offset_y;
    s16 rot_x;
    s32 rot_z;
    s16 target_x;
    s16 target_z;
    s16 dx;
    s16 dz;

    gBhState_0433 = 1;
    gBhState_0434 = 1;

    transition->mode = BH_TRANSITION_MODE_VEHICLE_EXIT;
    transition->transition_flag = 0;

    offset_x = (f32)vtype->exit_offset_x;
    offset_y = (s16)vtype->exit_offset_y;
    offset_z = (f32)vtype->exit_offset_z;

    angle_rad = (f32)(((f64)vehicle->yaw * BH_HARVESTER_PI) / BH_HARVESTER_ANGLE_SCALE);
    sin_yaw = sinf(angle_rad);
    cos_yaw = cosf(angle_rad);

    rot_x = (s16)(s32)((offset_x * sin_yaw) - (cos_yaw * offset_z));
    rot_z = (s32)((sin_yaw * offset_z) + (offset_x * cos_yaw));

    target_x = (s16)(vehicle->pos_x + rot_x);
    target_z = (s16)(vehicle->pos_z + rot_z);

    transition->target_x = target_x;
    transition->target_y = (s16)(vehicle->pos_y + offset_y);
    transition->target_z = target_z;

    dx = (s16)(ref_pos->x - target_x);
    dz = (s16)(ref_pos->z - target_z);
    transition->target_yaw = (s16)(Core_Routine_035((f32)dx, (f32)dz) + BH_HARVESTER_ANGLE_HALF_TURN);

    gArenaWork_0480 = entry_arg0;
    gArenaWork_0481 = vehicle_idx;
    gArenaWork_0482 = entry_arg2;
}

void AlienHarvesters_019(s32 unused_param) {
    void *trans_raw = &gArenaWork_0458;
    BhHarvesterTransitionState *transition = trans_raw;
    void *meta_raw = &gGameData_0372;
    const BhHarvesterBuildingMeta *meta_table = meta_raw;
    const BhHarvesterBuildingRef *bld_ref;
    const BhHarvesterBuildingMeta *meta;
    s16 door_x;
    s16 door_y;
    s16 door_z;
    s16 door_yaw;
    s16 target_yaw = 0;
    f32 offset_x = 0.0f;
    f32 offset_z = 0.0f;
    s32 yaw_deg;

    (void)unused_param;

    gBhState_0433 = 1;
    transition->mode = BH_TRANSITION_MODE_BUILDING_DOOR;
    transition->transition_flag = 0;
    transition->sub_state = BH_HARVESTER_DOOR_SUBSTATE;

    if (gArenaWork_0495 > 0) {
        return;
    }

    bld_ref = VehiclePhysics_120(gBhState_0474, gBhState_0477);
    meta = &meta_table[bld_ref->building_index];
    if (meta->active == 0) {
        if (gArenaWork_0495 <= 0) {
            gBhState_0068 = BH_HARVESTER_GAME_STATE_6;
            gBhState_0433 = 0;
        }
        return;
    }

    if (meta->entry_type == 3) {
        transition->action_16 = BH_HARVESTER_DOOR_ACTION_TYPE_3;
    } else {
        transition->action_16 = BH_HARVESTER_DOOR_ACTION_DEFAULT;
    }

    VehiclePhysics_122(gBhState_0475, gBhState_0478, &door_x, &door_y, &door_z, &door_yaw);
    yaw_deg = (s32)(((f64)door_yaw * BH_HARVESTER_RAD_TO_DEG_HALF) / BH_HARVESTER_ANGLE_SCALE);

    switch (yaw_deg) {
    case BH_DOOR_YAW_0:
    case BH_DOOR_YAW_360:
        target_yaw = BH_HARVESTER_ANGLE_QUARTER_TURN;
        offset_x = 0.0f;
        offset_z = -BH_HARVESTER_DOOR_OFFSET;
        break;

    case BH_DOOR_YAW_NEG_90:
    case BH_DOOR_YAW_270:
        target_yaw = (s16)(-BH_HARVESTER_ANGLE_HALF_TURN);
        offset_x = BH_HARVESTER_DOOR_OFFSET;
        offset_z = 0.0f;
        break;

    case BH_DOOR_YAW_NEG_180:
    case BH_DOOR_YAW_180:
        target_yaw = (s16)(-BH_HARVESTER_ANGLE_QUARTER_TURN);
        offset_x = 0.0f;
        offset_z = BH_HARVESTER_DOOR_OFFSET;
        break;

    case BH_DOOR_YAW_NEG_270:
    case BH_DOOR_YAW_90:
        target_yaw = 0;
        offset_x = -BH_HARVESTER_DOOR_OFFSET;
        offset_z = 0.0f;
        break;

    default:
        osSyncPrintf("UNKNOWN DOOR YAW! = %3.2f\n", (f64)yaw_deg);
        break;
    }

    transition->target_x = (s16)(door_x + (s32)offset_x);
    transition->target_z = (s16)(door_z + (s32)offset_z);
    transition->bound_x = BH_HARVESTER_INVALID_COORD;
    transition->bound_y = BH_HARVESTER_INVALID_COORD;
    transition->bound_z = BH_HARVESTER_INVALID_COORD;
    transition->target_y = door_y;
    transition->target_yaw = target_yaw;
}

void AlienHarvesters_020(void) {
    const BhHarvesterBuildingRef *bld_ref = VehiclePhysics_120(gBhState_0474, gBhState_0477);
    void *meta_raw = &gGameData_0372;
    const BhHarvesterBuildingMeta *meta_table = meta_raw;

    gArenaWork_0784 = 1;
    if (meta_table[bld_ref->building_index].active != 0) {
        gBhState_0433 = 1;
        gArenaWork_0458 = BH_TRANSITION_MODE_INTERIOR;
    }
}

void AlienHarvesters_021(s16 mode) {
    void *trans_raw = &gArenaWork_0458;
    BhHarvesterTransitionState *transition = trans_raw;
    void *ext_raw = &gArenaWork_0463;
    BhHarvesterTransitionExt *ext = ext_raw;

    switch (mode) {
    case BH_TRANSITION_MODE_PATH_4:
        if (gBhState_0433 == 0 && mode != transition->mode) {
            gBhState_0433 = 1;
            transition->mode = mode;
            ext->path_ptr_420 = &gGameData_0240;
            ext->path_flag_424 = 0;
            transition->target_x = BH_HARVESTER_INVALID_COORD;
            transition->target_y = BH_HARVESTER_INVALID_COORD;
            transition->target_z = BH_HARVESTER_INVALID_COORD;
        }
        return;

    case BH_TRANSITION_MODE_PATH_5:
        gBhState_0433 = 1;
        transition->mode = mode;
        break;

    default:
        break;
    }
}

void AlienHarvesters_022(void) {
}

void AlienHarvesters_023(void) {
    gArenaWork_0467 |= BH_HARVESTER_FLAG_BIT_9;
}

void AlienHarvesters_024(void) {
    gArenaWork_0467 &= ~BH_HARVESTER_FLAG_BIT_9;
}
