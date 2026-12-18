/* Articulated building/turret engagement handlers, stage timer ticks, and debug variable inspector. */
#include "game_api.h"
#include "world/buildings_and_doors_handlers.h"

STATIC_ASSERT(sizeof(BhBdHandlersActor) == 0x50, "BhBdHandlersActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhBdHandlersPartNode) == 0x10, "BhBdHandlersPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhBdHandlersActorType) == 0x68, "BhBdHandlersActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhBdHandlersVehicleSpec) == 0x70, "BhBdHandlersVehicleSpec must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhBdDebugVarEntry) == 0x1C, "BhBdDebugVarEntry must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhBdDebugLabelEntry) == 8, "BhBdDebugLabelEntry must be 8 bytes");
STATIC_ASSERT(sizeof(BhBdHandlersContPad) == 6, "BhBdHandlersContPad must be 6 bytes");

/* Converts a 32-bit guest virtual address into a host pointer without casts. */
static void *BhBdHandlers_AddrToPtr(u32 addr) {
    BhBdHandlersAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the 0x50-byte actor slot table anchored at gBhState_0007. */
static BhBdHandlersActor *BhBdHandlers_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the 0x10-byte articulated part table anchored at gArenaWork_0002. */
static BhBdHandlersPartNode *BhBdHandlers_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the 0x68-byte actor archetype table anchored at gArenaWork_0010. */
static BhBdHandlersActorType *BhBdHandlers_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the 0x70-byte vehicle specification table anchored at gArenaWork_0017. */
static BhBdHandlersVehicleSpec *BhBdHandlers_GetVehicleSpecs(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Resolves the active player/vehicle record from a 32-bit virtual address global. */
static BhBdHandlersPlayerView *BhBdHandlers_GetPlayerView(u32 addr) {
    void *raw = BhBdHandlers_AddrToPtr(addr);

    return raw;
}

/* Invokes CameraAnd_045 using its binary s32 return convention. */
static s32 BhBdHandlers_QueryAttackReady(u8 actor_idx, s32 mode, u32 period) {
    void *fn_raw = CameraAnd_045;
    BhBdHandlersAttackQueryFn fn = fn_raw;

    return fn(actor_idx, mode, period);
}

/* Invokes Render_Routine_057 using its variadic binary formatting ABI. */
static BhBdHandlersFormatTextFn BhBdHandlers_GetFormatter(void) {
    void *fn_raw = Render_Routine_057;

    return fn_raw;
}

/* Resolves a debug variable descriptor and target memory address from gGameData_0089. */
static void *BhBdHandlers_ResolveDebugVar(s16 entry_idx, u32 veh_player_addr, const BhBdDebugVarEntry **out_entry) {
    void *entries_raw = &gGameData_0089;
    const BhBdDebugVarEntry *entries = entries_raw;
    const BhBdDebugVarEntry *entry = &entries[entry_idx];
    u32 field_offset = entry->field_addr - entry->base_addr;

    *out_entry = entry;
    if (entry_idx < BH_BDH_DVAR_VEH_END) {
        const BhBdHandlersPlayerView *player = BhBdHandlers_GetPlayerView(veh_player_addr);
        void *specs_raw = &gArenaWork_0017;
        u8 *specs_bytes = specs_raw;

        return specs_bytes + (player->vehicle_type * sizeof(BhBdHandlersVehicleSpec)) + field_offset;
    }
    if (entry_idx < BH_BDH_DVAR_GLOBAL_A_END) {
        return BhBdHandlers_AddrToPtr(entry->base_addr);
    }
    if (entry_idx < BH_BDH_DVAR_SUB_TABLE_END) {
        void *actor_sel_raw = &gGameData_0086;
        const u8 *actor_sel = actor_sel_raw;
        const BhBdHandlersActorType *types = BhBdHandlers_GetActorTypes();
        s8 sub_idx = types[*actor_sel].sub_table_idx_50;
        void *sub_raw = &gArenaWork_0797;
        u8 *sub_bytes = sub_raw;

        return sub_bytes + ((s32)sub_idx * 0x16) + (s32)field_offset;
    }
    if (entry_idx < BH_BDH_DVAR_ACTOR_TYPE_END) {
        void *actor_sel_raw = &gGameData_0086;
        const u8 *actor_sel = actor_sel_raw;
        void *types_raw = &gArenaWork_0010;
        u8 *types_bytes = types_raw;

        return types_bytes + (*actor_sel * sizeof(BhBdHandlersActorType)) + field_offset;
    }
    if (entry_idx < BH_BDH_DVAR_GLOBAL_B_END) {
        return BhBdHandlers_AddrToPtr(entry->base_addr);
    }
    if (entry_idx < BH_BDH_DVAR_SURFACE_END) {
        void *surf_sel_raw = &gGameData_0088;
        const u8 *surf_sel = surf_sel_raw;
        void *surf_raw = &gBhConst_0216;
        u8 *surf_bytes = surf_raw;

        return surf_bytes + (*surf_sel * 0x10U) + field_offset;
    }

    {
        const BhBdHandlersPlayerView *player = BhBdHandlers_GetPlayerView(gBhState_0019);
        const BhBdHandlersVehicleSpec *specs = BhBdHandlers_GetVehicleSpecs();
        u8 mode_idx = specs[player->vehicle_type].mode_table_idx_55;
        void *mode_raw = &gGameData_0270;
        u8 *mode_bytes = mode_raw;

        return mode_bytes + (mode_idx * 0x0AU) + field_offset;
    }
}

/* Reads a debug variable's integer representation and optional secondary field. */
static s32 BhBdHandlers_ReadDebugVar(const void *field_raw, u32 field_type, s32 *out_extra) {
    switch ((BhBdDebugVarType)field_type) {
    case BH_BDH_DVAR_U8: {
        const u8 *val_ptr = field_raw;
        return (s32)(*val_ptr);
    }
    case BH_BDH_DVAR_S8: {
        const s8 *val_ptr = field_raw;
        return (s32)(*val_ptr);
    }
    case BH_BDH_DVAR_S16:
    case BH_BDH_DVAR_ANGLE_S16: {
        const s16 *val_ptr = field_raw;
        return (s32)(*val_ptr);
    }
    case BH_BDH_DVAR_F32_MILLI: {
        const f32 *val_ptr = field_raw;
        return (s32)(f32)((f64)(*val_ptr) * BH_BDH_DVAR_MILLI_SCALE_F64);
    }
    case BH_BDH_DVAR_PAIR_S8: {
        const BhBdDebugPairS8 *pair = field_raw;
        *out_extra = (s32)pair->first;
        return (s32)pair->second;
    }
    case BH_BDH_DVAR_PAIR_S16: {
        const BhBdDebugPairS16 *pair = field_raw;
        *out_extra = (s32)pair->first;
        return (s32)pair->second;
    }
    case BH_BDH_DVAR_S32:
    default: {
        const s32 *val_ptr = field_raw;
        return *val_ptr;
    }
    }
}

void BuildingsAnd_073(u8 actor_idx) {
    BhBdHandlersActor *actor = &BhBdHandlers_GetActors()[actor_idx];

    if (((actor->flags & BH_BDH_FLAG_ENGAGED) != 0U) && (actor->state_timer >= BH_BDH_ENGAGE_MIN_TIMER)) {
        CameraAnd_064(&actor->pos_x);
    }

    if (actor->state_timer == BH_BDH_ENGAGE_CHECK_TIMER) {
        BhBdHandlersPlayerView *player = BhBdHandlers_GetPlayerView(gBhState_0019);
        const BhBdHandlersVehicleSpec *specs = BhBdHandlers_GetVehicleSpecs();
        const BhBdHandlersActorType *types = BhBdHandlers_GetActorTypes();
        s32 dist = ((s32)CameraAnd_013(&player->pos_x, &actor->pos_x) -
                    (s32)specs[player->vehicle_type].radius_0C) -
                   (s32)types[actor->type_id].radius_0C;

        if ((CameraAnd_014(actor_idx, (u16)BH_BDH_TERRAIN_MASK_800) != 0) &&
            (dist < BH_BDH_ENGAGE_MAX_DIST)) {
            actor->flags |= BH_BDH_FLAG_ENGAGED;
        }
    }
}

void BuildingsAnd_074(u8 actor_idx) {
    u8 idx = (u8)(actor_idx & BH_BDH_INDEX_MASK_U8);
    BhBdHandlersActor *actor = &BhBdHandlers_GetActors()[idx];
    s32 move_res;

    if (actor->state_48 != 0) {
        actor->pos_y = actor->state_48;
        actor->state_48 = 0;
    }

    move_res = BuildingsAnd_072(idx, BH_BDH_PATROL_RANGE_PARAM_A, BH_BDH_PATROL_RANGE_PARAM_B);
    if ((actor->status_flags & BH_BDH_STATUS_CAM_UPDATE) != 0U) {
        CameraAnd_064(&actor->pos_x);
    }

    if ((actor->flags & BH_BDH_FLAG_PATROL_MODE) != 0U) {
        if ((move_res != 0) && ((actor->status_flags & BH_BDH_STATUS_COLLIDED) == 0U)) {
            actor->speed_12 = BhBdHandlers_GetActorTypes()[actor->type_id].cruise_speed_40;
        }
        WorldGrid_060(idx, &actor->base_yaw);

        if ((actor->flags & BH_BDH_FLAG_PART_STEP_BUSY) != 0U) {
            const BhBdHandlersPartNode *parts = BhBdHandlers_GetParts();
            s8 child_idx = parts[actor->root_part_idx].child_idx;
            s16 joint_pair[2];

            joint_pair[0] = (s16)child_idx;
            joint_pair[1] = (s16)parts[child_idx].sibling_idx;
            if (WorldGrid_075(idx, BH_BDH_GRID_NODE_COUNT, BH_BDH_GRID_STEP_MODE, joint_pair, &gGameData_0083) ==
                BH_BDH_GRID_DONE) {
                actor->flags &= ~BH_BDH_FLAG_PART_STEP_BUSY;
            }
        }
    } else {
        BuildingsAnd_073(idx);
    }

    if (((actor->flags & BH_BDH_FLAG_ENGAGED) != 0U) && ((gBhState_0017 & 1U) != 0U)) {
        actor->flags |= BH_BDH_FLAG_ALERT_LOCKED;
    }
}

void BuildingsAnd_075(u8 actor_idx, s32 timer_step) {
    BhBdHandlersActor *actor = &BhBdHandlers_GetActors()[actor_idx & BH_BDH_INDEX_MASK_U8];

    actor->state_timer = (s16)(actor->state_timer - timer_step);
    if (actor->state_timer < 0) {
        actor->state_timer = BH_BDH_TIMER_RESET_25;
    }

    if (actor->era_slot_3D == -1) {
        actor->phase_26 = BH_BDH_PHASE_RESET_4;
        actor->flags |= BH_BDH_FLAG_STAGE_ACTIVE;
        actor->era_slot_3D = 0;
    }

    if (actor->phase_26 == 0U) {
        actor->flags &= ~BH_BDH_FLAG_STAGE_ACTIVE;
    }
}

void BuildingsAnd_076(u8 actor_idx) {
    WaveAnd_062(actor_idx, BH_BDH_SFX_STAGE_TICK);
    BuildingsAnd_075(actor_idx, 1);
}

void BuildingsAnd_077(u8 actor_idx) {
    BhBdHandlersActor *actors = BhBdHandlers_GetActors();
    BhBdHandlersActor *actor = &actors[actor_idx & BH_BDH_INDEX_MASK_U8];

    if ((actors[actor->partner_idx].flags & BH_BDH_FLAG_ACTIVE_MASK) != 0U) {
        CameraAnd_064(&actor->pos_x);
    }
}

void BuildingsAnd_078(u8 actor_idx) {
    u8 idx = (u8)(actor_idx & BH_BDH_INDEX_MASK_U8);
    BhBdHandlersActor *actors = BhBdHandlers_GetActors();
    BhBdHandlersActor *actor = &actors[idx];
    const BhBdHandlersPartNode *parts = BhBdHandlers_GetParts();
    u8 child_part = (u8)parts[actor->root_part_idx].child_idx;

    BuildingsAnd_077(idx);
    actor->pos_y = actors[actor->partner_idx].pos_y;

    if ((CameraAnd_033(idx, (s16)child_part, BH_BDH_PART_QUERY_MASK) == 0) && (actor->cooldown_1E == 0)) {
        const BhBdHandlersPartNode *part = &parts[child_part];
        BhBdHandlersActorType *atype = &BhBdHandlers_GetActorTypes()[actor->type_id];

        atype->offset_x_20 = (s16)(s32)(((f64)(f32)sins(part->yaw_06) / BH_BDH_TRIG_SCALE_F64) *
                                        BH_BDH_SIN_COS_AMP_F64);
        atype->offset_z_24 = (s16)(s32)(((f64)(f32)coss(part->yaw_06) / BH_BDH_TRIG_SCALE_F64) *
                                        BH_BDH_SIN_COS_AMP_F64);
        CameraAnd_042(idx, 0, (s16)(CameraAnd_044(BH_BDH_AIM_RAND_BASE, BH_BDH_AIM_RAND_RANGE) - (s16)part->yaw_06));

        actor->burst_count_24 += 1U;
        if (actor->burst_count_24 == BH_BDH_BURST_SHOT_COUNT) {
            actor->burst_count_24 = 0U;
            actor->cooldown_1E = (s16)(BH_BDH_BURST_COOLDOWN_BASE -
                                       (gBhState_0004 * BH_BDH_BURST_COOLDOWN_ERA_MULT));
        } else {
            actor->cooldown_1E = BH_BDH_BURST_STEP_DELAY;
        }
    }

    if (actor->cooldown_1E != 0) {
        actor->cooldown_1E -= 1;
    }
}

void BuildingsAnd_079(u8 actor_idx) {
    u8 idx = (u8)(actor_idx & BH_BDH_INDEX_MASK_U8);
    BhBdHandlersActor *actor = &BhBdHandlers_GetActors()[idx];
    BhBdHandlersPartNode *parts = BhBdHandlers_GetParts();
    s16 root_part_idx = actor->root_part_idx;
    BhBdHandlersPartNode *root_part = &parts[root_part_idx];
    s8 part_a_idx = root_part->child_idx;
    BhBdHandlersPartNode *part_a = &parts[part_a_idx];
    s8 part_b_idx = part_a->child_idx;
    s8 part_c_idx = parts[part_b_idx].sibling_idx;
    s8 part_d_idx = parts[part_c_idx].sibling_idx;
    BhBdHandlersActorType *atype = &BhBdHandlers_GetActorTypes()[actor->type_id];
    BhBdHandlersPlayerView *player = BhBdHandlers_GetPlayerView(gBhState_0019);
    s16 probe[3];
    s32 out_vec[3];
    s16 dist_to_player;
    s16 burst_limit;

    WorldGrid_060(idx, &actor->base_yaw);
    root_part->yaw_06 = (u16)actor->yaw;
    part_a->yaw_06 = (u16)(-actor->yaw);
    CameraAnd_036(idx, (s16)part_a_idx);

    probe[0] = BH_BDH_PROBE_OFFSET_X;
    probe[1] = BH_BDH_PROBE_OFFSET_Y;
    probe[2] = BH_BDH_PROBE_OFFSET_Z;
    SceneAnd_080(part_a_idx, probe, out_vec);
    probe[0] = (s16)out_vec[0];
    probe[1] = (s16)out_vec[1];
    probe[2] = (s16)out_vec[2];
    SceneAnd_080((s8)root_part_idx, probe, out_vec);

    atype->offset_x_20 = (s16)out_vec[0];
    atype->offset_y_22 = (s16)out_vec[1];
    atype->offset_z_24 = (s16)out_vec[2];

    dist_to_player = CameraAnd_012(&player->pos_x, &actor->pos_x);
    burst_limit = (gBhState_0004 == BH_BDH_ERA_GREECE) ? BH_BDH_BURST_LIMIT_GREECE : BH_BDH_BURST_LIMIT_DEFAULT;

    if ((CameraAnd_014(idx, (u16)BH_BDH_TERRAIN_MASK_1000) != 0) &&
        (dist_to_player < BH_BDH_FAR_ENGAGE_DIST)) {
        actor->phase_26 += 1U;
        if ((burst_limit + BH_BDH_BURST_PHASE_BIAS) < (s32)actor->phase_26) {
            actor->cooldown_1E = BH_BDH_BURST_PHASE_BIAS;
            actor->flags &= ~BH_BDH_FLAG_ENGAGED;
            actor->phase_26 = 0U;
        }
        if (BhBdHandlers_QueryAttackReady(idx, 0, BH_BDH_BURST_ATTACK_PARAM) != 0) {
            actor->state_36 = 0U;
            actor->cooldown_1E = BH_BDH_ATTACK_COOLDOWN;
            actor->flags |= BH_BDH_FLAG_ENGAGE_MASK;
        }
    } else {
        if (actor->cooldown_1E < BH_BDH_BURST_PHASE_BIAS) {
            actor->cooldown_1E = BH_BDH_BURST_PHASE_BIAS;
        }
        actor->phase_26 = BH_BDH_BURST_PHASE_BIAS;
    }

    if ((actor->flags & BH_BDH_FLAG_STEP_OR_ATTACK) != 0U) {
        s16 joint_pair[2];

        joint_pair[0] = ((actor->flags & BH_BDH_FLAG_ALT_BRANCH) != 0U) ? (s16)part_b_idx : (s16)part_c_idx;
        joint_pair[1] = (s16)part_d_idx;
        if (WorldGrid_075(idx, BH_BDH_GRID_NODE_COUNT, BH_BDH_GRID_STEP_MODE, joint_pair, &gGameData_0085) ==
            BH_BDH_GRID_DONE) {
            actor->flags &= ~BH_BDH_FLAG_ATTACK_ACTIVE;
        }
    }

    if (actor->cooldown_1E != 0) {
        actor->cooldown_1E -= 1;
    }
}

void BuildingsAnd_080(s32 actor_idx) {
    BuildingsAnd_018((u8)(actor_idx & BH_BDH_INDEX_MASK_U8));
}

void BuildingsAnd_081(s32 actor_idx) {
    BuildingsAnd_019(actor_idx & BH_BDH_INDEX_MASK_U8);
}

s16 BuildingsAnd_082(s16 entry_idx, s16 row_y) {
    const BhBdDebugVarEntry *entry;
    const void *field_raw = BhBdHandlers_ResolveDebugVar(entry_idx, gBhState_0019, &entry);
    BhBdHandlersFormatTextFn emit_fmt = BhBdHandlers_GetFormatter();
    void *menu_id_raw = &gGameData_0087;
    const s16 *menu_id = menu_id_raw;
    s32 extra_val = 0;
    s32 val;

    emit_fmt("%@%s%@",
             BH_BDH_DVAR_FMT_COL,
             (s32)row_y,
             BhBdHandlers_AddrToPtr(entry->name_addr),
             BH_BDH_DVAR_FMT_WIDTH,
             (s32)row_y);

    val = BhBdHandlers_ReadDebugVar(field_raw, entry->field_type, &extra_val);

    if (((gArenaWork_0236 == 0) || (gArenaWork_0236 == 1)) &&
        ((*menu_id == BH_BDH_MENU_ID_A) || (*menu_id == BH_BDH_MENU_ID_B))) {
        void *labels_raw = &gBhConst_0210;
        const BhBdDebugLabelEntry *labels = labels_raw;

        emit_fmt("%s", BhBdHandlers_AddrToPtr(labels[val].label_addr));
        return 0;
    }

    switch ((BhBdDebugVarType)entry->field_type) {
    case BH_BDH_DVAR_U8:
    case BH_BDH_DVAR_S8:
    case BH_BDH_DVAR_S16:
    case BH_BDH_DVAR_S32:
    case BH_BDH_DVAR_F32_MILLI:
        emit_fmt("%d", val);
        return 0;
    case BH_BDH_DVAR_ANGLE_S16:
        emit_fmt("%f", ((f64)val * BH_BDH_DVAR_ANGLE_DEG_HALF_F64) / BH_BDH_DVAR_ANGLE_MAX_F64);
        return 0;
    case BH_BDH_DVAR_PAIR_S8:
        emit_fmt("%d, %d", extra_val, val);
        return 0;
    default:
        return 0;
    }
}

void BuildingsAnd_083(s16 entry_idx) {
    const BhBdDebugVarEntry *entry;
    void *field_raw = BhBdHandlers_ResolveDebugVar(entry_idx, gBhState_0486, &entry);
    void *pads_raw = &gBhState_0025;
    const BhBdHandlersContPad *pads = pads_raw;
    const BhBdHandlersContPad *pad = &pads[1];
    s32 extra_val = 0;
    s32 val = BhBdHandlers_ReadDebugVar(field_raw, entry->field_type, &extra_val);
    s16 step_shift = entry->step_shift;

    if ((pad->button & BH_BDH_BTN_STEP_DEC) != 0U) {
        val -= 1;
    }
    if ((pad->button & BH_BDH_BTN_STEP_INC) != 0U) {
        val += 1;
    }

    if (entry->field_type == (u32)BH_BDH_DVAR_PAIR_S8) {
        extra_val += (s32)pad->stick_x >> step_shift;
        val -= (s32)pad->stick_y >> step_shift;
        if (extra_val < entry->min_val) {
            extra_val = entry->min_val;
        }
        if (entry->max_val < extra_val) {
            extra_val = entry->max_val;
        }
    } else {
        val += ((s32)pad->stick_y >> step_shift) +
               ((s32)pad->stick_x >> (step_shift + BH_BDH_STICK_X_SHIFT_ADD));
    }

    if (val < entry->min_val) {
        val = entry->min_val;
    }
    if (entry->max_val < val) {
        val = entry->max_val;
    }

    switch ((BhBdDebugVarType)entry->field_type) {
    case BH_BDH_DVAR_U8:
    case BH_BDH_DVAR_S8: {
        u8 *dst = field_raw;
        *dst = (u8)val;
        break;
    }
    case BH_BDH_DVAR_S16:
    case BH_BDH_DVAR_ANGLE_S16: {
        s16 *dst = field_raw;
        *dst = (s16)val;
        break;
    }
    case BH_BDH_DVAR_F32_MILLI: {
        f32 *dst = field_raw;
        *dst = (f32)((f64)val / BH_BDH_DVAR_MILLI_SCALE_F64);
        break;
    }
    case BH_BDH_DVAR_PAIR_S8: {
        BhBdDebugPairS8 *dst = field_raw;
        dst->first = (s8)extra_val;
        dst->second = (s8)val;
        break;
    }
    case BH_BDH_DVAR_S32:
    case BH_BDH_DVAR_PAIR_S16:
    default: {
        s32 *dst = field_raw;
        *dst = val;
        break;
    }
    }
}

void BuildingsAnd_084(s16 start_idx, s16 count) {
    s16 i;
    s16 cur = start_idx;

    for (i = 0; i < count; i += 1) {
        BuildingsAnd_082(cur, (s16)(i + 1));
        cur += 1;
    }
    gArenaWork_0237 = (s32)count;
}
