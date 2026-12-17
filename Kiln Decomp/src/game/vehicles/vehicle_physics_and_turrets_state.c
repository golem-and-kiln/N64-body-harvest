/* Vehicle tether physics, player driving/flight/turret controls, AI tile navigation, collision response, and slope alignment. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_state.h"

STATIC_ASSERT(sizeof(BhVehTetherNode) == 0x18, "BhVehTetherNode must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehEntity) == 0x5C, "BhVehEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVehArchetype) == 0x70, "BhVehArchetype must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVehPartDesc) == 0x10, "BhVehPartDesc must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVehFlightSpec) == 0x0A, "BhVehFlightSpec must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhVehTileNavEntry) == 0x06, "BhVehTileNavEntry must be 0x06 bytes");
STATIC_ASSERT(sizeof(BhVehWeaponRateEntry) == 0x18, "BhVehWeaponRateEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehEnginePitchProfile) == 0x2C, "BhVehEnginePitchProfile must be 0x2C bytes");
STATIC_ASSERT(sizeof(BhVehPlayerState) == 0x3C, "BhVehPlayerState must be 0x3C bytes");

static const BhVehEnginePitchProfile sVehEnginePitchTable[7] = {
    { { 70.0f, 120.0f, 180.0f, 240.0f, 260.0f, 300.0f, 400.0f, 500.0f }, 2.0f, 0.8f, 0.5f },
    { { 90.0f, 170.0f, 250.0f, 400.0f, 500.0f, 700.0f, 900.0f, 1100.0f }, 2.0f, 0.8f, 0.7f },
    { { 90.0f, 140.0f, 200.0f, 300.0f, 400.0f, 500.0f, 600.0f, 700.0f }, 2.0f, 0.8f, 0.7f },
    { { 700.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f }, 2.0f, 0.8f, 0.5f },
    { { 4600.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f }, 2.0f, 0.8f, 0.4f },
    { { 1000.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f }, 2.0f, 0.8f, 0.7f },
    { { 1000.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f, 9999.0f }, 2.0f, 0.8f, 0.7f }
};

/* Converts a 32-bit guest virtual address to a host void pointer without casts. */
static void *BhVehState_AddrToPtr(u32 addr) {
    BhVehStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static BhVehArchetype *BhVehState_GetArchetypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Invokes AlienHarvesters_101 with its entity pointer and BhVehArchetype * return ABI. */
static BhVehArchetype *BhVehState_GetEntityArchetype(s16 *entity_words) {
    void *fn_raw = AlienHarvesters_101;
    BhVehGetArchetypeFn query_fn = fn_raw;
    void *arch_raw = query_fn(entity_words);

    return arch_raw;
}

/* Invokes AlienHarvesters_104 with its f32 horizontal speed return ABI. */
static f32 BhVehState_GetHorizSpeed(s16 *entity_words) {
    void *fn_raw = AlienHarvesters_104;
    BhVehGetHorizSpeedFn speed_fn = fn_raw;

    return speed_fn(entity_words);
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument s32 return ABI. */
static s32 BhVehState_TestBitmaskPair(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhVehTestBitmaskPairFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_089 with its s16 slope-pitch return ABI. */
static s16 BhVehState_QuerySlopePitch(s16 *vehicle_pos, s16 heading, s32 span) {
    void *fn_raw = AlienHarvesters_089;
    BhVehQuerySlopePitchFn slope_fn = fn_raw;

    return slope_fn(vehicle_pos, heading, span);
}

/* Invokes WeaponsAnd_077 with its four-argument binary ABI. */
static void BhVehState_FireWeapon(s16 *actor_words, s32 weapon_slot, void *muzzle_pos, void *target_pos) {
    void *fn_raw = WeaponsAnd_077;
    BhVehFireWeaponFn fire_fn = fn_raw;

    fire_fn(actor_words, weapon_slot, muzzle_pos, target_pos);
}

/* Applies angular roll/pitch banking impulse from vehicle orientation and turn rate. */
static void BhVehState_ApplyBankImpulse(
    BhVehEntity *veh,
    const BhVehArchetype *veh_type,
    s32 use_impulse,
    f64 divisor
) {
    f32 turn_rate = (f32)veh_type->turn_rate_3E * gBhConstFlt_0124;
    f32 roll_mag = (f32)((((f64)(f32)sins((u16)veh->pitch_0A) / BH_VEH_TRIG_SCALE) * (f64)turn_rate) / divisor);
    f32 pitch_mag = (f32)((((f64)(f32)sins((u16)veh->roll_08) / BH_VEH_TRIG_SCALE) * (f64)turn_rate) / divisor);
    f32 roll_fx = (f32)(((f64)(f32)coss((u16)veh->yaw) / BH_VEH_TRIG_SCALE) * (f64)roll_mag);
    f32 roll_fz = (f32)(((f64)(f32)sins((u16)veh->yaw) / BH_VEH_TRIG_SCALE) * (f64)roll_mag);
    f32 pitch_fx = (f32)(((f64)(f32)sins((u16)veh->yaw) / BH_VEH_TRIG_SCALE) * (f64)pitch_mag);
    f32 pitch_fz = (f32)(-((f64)(f32)coss((u16)veh->yaw) / BH_VEH_TRIG_SCALE) * (f64)pitch_mag);

    if (use_impulse != 0) {
        VehiclePhysics_034(&veh->pos_x, roll_fx, 0.0f, roll_fz);
        VehiclePhysics_034(&veh->pos_x, pitch_fx, 0.0f, pitch_fz);
    } else {
        VehiclePhysics_032(&veh->pos_x, roll_fx, 0.0f, roll_fz);
        VehiclePhysics_032(&veh->pos_x, pitch_fx, 0.0f, pitch_fz);
    }
}

/* Applies shared air-brake deceleration when holding B in flying vehicles. */
static void BhVehState_ApplyAirBrakeDrag(void) {
    void *active_raw = BhVehState_AddrToPtr(gBhState_0019);
    BhVehEntity *active_veh = active_raw;

    AlienHarvesters_111(&active_veh->pos_x, (f32)((f64)active_veh->forward_speed_58 * BH_VEH_AIR_BRAKE_DRAG));
    active_veh->vel_x = (f32)((f64)active_veh->vel_x * BH_VEH_AIR_BRAKE_DRAG);
    active_veh->vel_y = (f32)((f64)active_veh->vel_y * BH_VEH_AIR_BRAKE_DRAG);
    active_veh->vel_z = (f32)((f64)active_veh->vel_z * BH_VEH_AIR_BRAKE_DRAG);
}

/* Fires a vehicle turret weapon with recoil kick and projectile spawn. */
static void BhVehState_FireTurretWeapon(
    BhVehEntity *veh,
    const BhVehArchetype *veh_type,
    const BhVehPlayerState *player,
    s32 weapon_slot,
    s16 weapon_id
) {
    void *rates_raw = &gGameData_0350;
    const BhVehWeaponRateEntry *weapon_rates = rates_raw;
    s32 mass_div = ((s32)veh_type->mass_32 >> 7) + 1;
    s16 recoil_impulse;
    f64 kick;
    u16 neg_aim_yaw;
    void *muzzle_pos;
    void *target_pos;

    gArenaWork_0592 = weapon_id;
    recoil_impulse = (s16)((s32)weapon_rates[weapon_id].recoil_00 / mass_div);
    VehiclePhysics_035(
        &veh->pos_x,
        (u16)((s16)((veh->yaw - player->aim_yaw) - BH_VEH_ANGLE_180)),
        0,
        (f32)recoil_impulse
    );
    kick = (f64)(recoil_impulse * 16);
    veh->roll_vel_26 = (s16)(s32)(
        (f64)veh->roll_vel_26 +
        (-((f64)(f32)coss((u16)player->aim_yaw) / BH_VEH_TRIG_SCALE) * kick)
    );
    neg_aim_yaw = (u16)((s32)(-player->aim_yaw) & (s32)BH_VEH_ANGLE_U16_MASK);
    veh->pitch_vel_24 = (s16)(s32)(
        (f64)veh->pitch_vel_24 +
        (((f64)(f32)sins(neg_aim_yaw) / BH_VEH_TRIG_SCALE) * kick)
    );
    muzzle_pos = BhVehState_AddrToPtr(gArenaWork_0550);
    target_pos = (gArenaWork_0548 != 0U) ? BhVehState_AddrToPtr(gArenaWork_0548) : muzzle_pos;
    BhVehState_FireWeapon(&veh->pos_x, weapon_slot, muzzle_pos, target_pos);
}

/* Computes and applies slope correction to yaw and yaw_rate for ground vehicles on sloped tiles. */
static void BhVehState_ApplySlopePull(BhVehEntity *veh, s16 angle_mask_offset) {
    s16 yaw = veh->yaw;
    s16 delta = (s16)(((yaw + angle_mask_offset) & 0x3FFF) - 0x2000);
    s16 clamped = ((delta & 7) != 0) ? (s16)(delta | 8) : delta;

    veh->yaw_rate_22 = (s16)(veh->yaw_rate_22 - (clamped >> 4));
    veh->move_yaw_0E = (s16)(veh->move_yaw_0E + (AlienHarvesters_080(yaw, veh->move_yaw_0E) >> 4));
}

void VehiclePhysics_037(s16 *tail_words, s16 *head_words) {
    void *tail_raw = tail_words;
    const BhVehEntity *tail_ent = tail_raw;
    void *head_raw = head_words;
    const BhVehEntity *head_ent = head_raw;
    void *nodes_raw = &gArenaWork_0650;
    BhVehTetherNode *nodes = nodes_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    BhVehTetherNode *last_node = &nodes[BH_VEH_TETHER_LAST_IDX];
    const BhVehTetherNode *prev_node = &nodes[BH_VEH_TETHER_LOOP_START];
    f32 tail_x = (f32)tail_ent->pos_x;
    f32 tail_y = (f32)tail_ent->pos_y;
    f32 tail_z = (f32)tail_ent->pos_z;
    f32 next_x;
    f32 next_y;
    f32 next_z;
    s32 i;

    last_node->vel_x = (f32)(((f64)last_node->vel_x * BH_VEH_TETHER_DAMPING) +
        (f64)((f32)((f64)tail_x - ((f64)(tail_x - prev_node->pos_x) * BH_VEH_TETHER_PULL_HALF)) - last_node->pos_x));
    last_node->vel_y = (f32)((((f64)last_node->vel_y * BH_VEH_TETHER_DAMPING) +
        (f64)((f32)((f64)tail_y - ((f64)(tail_y - prev_node->pos_y) * BH_VEH_TETHER_PULL_HALF)) - last_node->pos_y)) - BH_VEH_TETHER_GRAVITY);
    last_node->vel_z = (f32)(((f64)last_node->vel_z * BH_VEH_TETHER_DAMPING) +
        (f64)((f32)((f64)tail_z - ((f64)(tail_z - prev_node->pos_z) * BH_VEH_TETHER_PULL_HALF)) - last_node->pos_z));
    last_node->pos_x = tail_x;
    last_node->pos_y = (f32)(tail_ent->pos_y + BH_VEH_TETHER_TAIL_Y_OFF);
    last_node->pos_z = tail_z;

    next_x = last_node->pos_x;
    next_y = last_node->pos_y;
    next_z = last_node->pos_z;

    for (i = BH_VEH_TETHER_LOOP_START; i >= 1; i--) {
        BhVehTetherNode *cur = &nodes[i];
        const BhVehTetherNode *prev = &nodes[i - 1];
        f32 old_x = cur->pos_x;
        f32 old_y = cur->pos_y;
        f32 old_z = cur->pos_z;
        f32 pull_x = (f32)((f64)next_x - ((f64)(next_x - prev->pos_x) * BH_VEH_TETHER_PULL_HALF));
        f32 pull_y = (f32)((f64)next_y - ((f64)(next_y - prev->pos_y) * BH_VEH_TETHER_PULL_HALF));
        f32 pull_z = (f32)((f64)next_z - ((f64)(next_z - prev->pos_z) * BH_VEH_TETHER_PULL_HALF));

        cur->vel_x = (f32)(((f64)cur->vel_x * BH_VEH_TETHER_DAMPING) + (f64)(pull_x - old_x));
        cur->vel_y = (f32)((((f64)cur->vel_y * BH_VEH_TETHER_DAMPING) + (f64)(pull_y - old_y)) - BH_VEH_TETHER_GRAVITY);
        cur->vel_z = (f32)(((f64)cur->vel_z * BH_VEH_TETHER_DAMPING) + (f64)(pull_z - old_z));
        next_x = (f32)((f64)old_x + ((f64)cur->vel_x * BH_VEH_TETHER_VEL_SCALE));
        cur->pos_x = next_x;
        next_y = (f32)((f64)old_y + ((f64)cur->vel_y * BH_VEH_TETHER_VEL_SCALE));
        cur->pos_y = next_y;
        next_z = (f32)((f64)old_z + ((f64)cur->vel_z * BH_VEH_TETHER_VEL_SCALE));
        cur->pos_z = next_z;
    }

    nodes[0].vel_x = (f32)(((f64)nodes[0].vel_x * BH_VEH_TETHER_DAMPING) +
        (f64)((f32)((f64)nodes[1].pos_x - ((f64)(nodes[1].pos_x - (f32)head_ent->pos_x) * BH_VEH_TETHER_PULL_HALF)) - nodes[0].pos_x));
    nodes[0].vel_y = (f32)((((f64)nodes[0].vel_y * BH_VEH_TETHER_DAMPING) +
        (f64)((f32)((f64)nodes[1].pos_y - ((f64)(nodes[1].pos_y - (f32)head_ent->pos_y) * BH_VEH_TETHER_PULL_HALF)) - nodes[0].pos_y)) - BH_VEH_TETHER_GRAVITY);
    nodes[0].vel_z = (f32)(((f64)nodes[0].vel_z * BH_VEH_TETHER_DAMPING) +
        (f64)((f32)((f64)nodes[1].pos_z - ((f64)(nodes[1].pos_z - (f32)head_ent->pos_z) * BH_VEH_TETHER_PULL_HALF)) - nodes[0].pos_z));
    nodes[0].pos_x = (f32)head_ent->pos_x;
    nodes[0].pos_y = (f32)(veh_types[head_ent->type_id].height_38 + head_ent->pos_y);
    nodes[0].pos_z = (f32)head_ent->pos_z;
}

s32 VehiclePhysics_038(s16 *anchor_words, s16 *towed_words) {
    void *anchor_raw = anchor_words;
    const BhVehEntity *anchor = anchor_raw;
    void *towed_raw = towed_words;
    BhVehEntity *towed = towed_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *anchor_type = &veh_types[anchor->type_id];
    const BhVehArchetype *towed_type = BhVehState_GetEntityArchetype(towed_words);
    void *saved_vel_raw = &gArenaWork_0558;
    Vec3f *saved_vel = saved_vel_raw;
    void *nodes_raw = &gArenaWork_0650;
    BhVehTetherNode *nodes = nodes_raw;
    s16 dx;
    s16 dy;
    s16 dz;
    f32 dist;
    f32 rest_ratio;
    f32 anchor_weight;
    f32 towed_weight;
    s16 mid_x;
    s16 mid_y;
    s16 mid_z;
    s32 i;

    if (towed->mode_tag_0C == BH_VEH_DETACH_SENTINEL) {
        if (towed->type_id == BH_VEH_TYPE_ID_11) {
            if (((towed->yaw + BH_VEH_TOW_ANGLE_QUARTER) & (s16)BH_VEH_TOW_SNAP_ANGLE_MASK) != 0) {
                saved_vel->z = towed->vel_z;
            } else {
                saved_vel->x = towed->vel_x;
            }
        } else {
            saved_vel->x = towed->vel_x;
            saved_vel->z = towed->vel_z;
        }
        saved_vel->y = towed->vel_y;
        towed->flags_20 = (u16)(towed->flags_20 | BH_VEH_FLAG_ACTIVE);
    } else {
        AlienHarvesters_108(towed_words, saved_vel->x);
        AlienHarvesters_109(towed_words, saved_vel->y);
        AlienHarvesters_110(towed_words, saved_vel->z);
    }

    dx = (s16)(anchor->pos_x - towed->pos_x);
    dy = (s16)(anchor->pos_y - towed->pos_y);
    dz = (s16)(anchor->pos_z - towed->pos_z);
    dist = (f32)(s32)sqrtf((f32)((dx * dx) + (dy * dy) + (dz * dz)));
    rest_ratio = gBhConstFlt_0121 / dist;
    anchor_weight = (f32)anchor_type->mass_32 / (f32)((u32)anchor_type->mass_32 + (u32)towed_type->mass_32);
    towed_weight = 1.0f - anchor_weight;

    mid_x = (s16)(s32)((f32)anchor->pos_x - ((f32)dx * towed_weight));
    mid_y = (s16)(s32)((f32)anchor->pos_y - ((f32)dy * towed_weight));
    mid_z = (s16)(s32)((f32)anchor->pos_z - ((f32)dz * towed_weight));

    if (gBhConstFlt_0121 <= dist) {
        s16 corr_x;
        s16 corr_y;
        s16 corr_z;

        if ((gBhConstFlt_0121 * 2.0f) <= dist) {
            AlienHarvesters_140();
            return 0;
        }

        VehiclePhysics_034(
            anchor_words,
            (f32)((f64)((mid_x + (s16)(s32)((f32)(s16)(anchor->pos_x - mid_x) * rest_ratio)) - anchor->pos_x) * 0.1),
            (f32)((f64)((mid_y + (s16)(s32)((f32)(s16)(anchor->pos_y - mid_y) * rest_ratio)) - anchor->pos_y) * 0.1),
            (f32)((f64)((mid_z + (s16)(s32)((f32)(s16)(anchor->pos_z - mid_z) * rest_ratio)) - anchor->pos_z) * 0.1)
        );

        corr_x = (s16)((mid_x + (s32)((f32)(s16)(towed->pos_x - mid_x) * rest_ratio)) - towed->pos_x);
        corr_y = (s16)((mid_y + (s32)((f32)(s16)(towed->pos_y - mid_y) * rest_ratio)) - towed->pos_y);
        corr_z = (s16)((mid_z + (s32)((f32)(s16)(towed->pos_z - mid_z) * rest_ratio)) - towed->pos_z);

        if (towed->type_id == BH_VEH_TYPE_ID_11) {
            corr_y = 0;
            if (((towed->yaw + BH_VEH_TOW_ANGLE_QUARTER) & (s16)BH_VEH_TOW_SNAP_ANGLE_MASK) != 0) {
                corr_x = 0;
            } else {
                corr_z = 0;
            }
        }

        VehiclePhysics_034(towed_words, (f32)corr_x, (f32)corr_y, (f32)corr_z);
        towed->vel_x = (f32)((f64)towed->vel_x * BH_VEH_TETHER_DAMPING);
        towed->vel_y = (f32)((f64)towed->vel_y * BH_VEH_TETHER_DAMPING);
        towed->vel_z = (f32)((f64)towed->vel_z * BH_VEH_TETHER_DAMPING);
    }

    for (i = 0; i < 2; i++) {
        VehiclePhysics_037(anchor_words, towed_words);
    }

    for (i = BH_VEH_TETHER_LAST_IDX; i >= 1; i--) {
        f32 min_y = (f32)AlienHarvesters_087((s16)(s32)nodes[i].pos_x, (s16)(s32)nodes[i].pos_z) + BH_VEH_TETHER_MIN_CLEARANCE;

        if (nodes[i].pos_y < min_y) {
            nodes[i].pos_y = min_y;
        }
    }

    if (towed->pos_y >= (anchor->pos_y + BH_VEH_TETHER_MAX_HEIGHT_DIFF)) {
        AlienHarvesters_140();
    }

    return 0;
}

void VehiclePhysics_039(s16 *carrier_words, s16 *towed_words) {
    void *carrier_raw = carrier_words;
    BhVehEntity *carrier = carrier_raw;
    void *towed_raw = towed_words;
    BhVehEntity *towed = towed_raw;
    void *attached_raw = BhVehState_AddrToPtr(gArenaWork_0540);
    s16 *attached_words = attached_raw;

    (void)VehiclePhysics_038(attached_words, towed_words);
    towed->speed_fixed_12 = 0;
    carrier->flags_20 = (u16)(carrier->flags_20 | BH_VEH_FLAG_ACTIVE);
    if ((towed->mode_tag_0C == BH_VEH_DETACH_SENTINEL) && ((towed->flags_20 & BH_VEH_FLAG_AIRBORNE) != 0U)) {
        towed->roll_rate_2A = 0;
        towed->pitch_rate_28 = 0;
        towed->roll_vel_26 = (s16)((s16)(-towed->pitch_0A) >> 1);
        towed->pitch_vel_24 = (s16)((s16)(-towed->roll_08) >> 1);
        towed->yaw_rate_22 = (s16)(s32)((f64)towed->yaw_rate_22 * BH_VEH_TETHER_DAMPING);
    }
}

void VehiclePhysics_040(void) {
    void *active_raw = BhVehState_AddrToPtr(gBhState_0019);
    BhVehEntity *active_veh = active_raw;

    if (active_veh->type_id != BH_VEH_TYPE_ID_13) {
        s16 fuel = active_veh->fuel_3C;

        if (fuel > 0) {
            if (fuel == BH_VEH_FUEL_WARN_TICK) {
                Comms_Routine_041(BH_VEH_COMMS_FUEL_WARN);
                fuel = active_veh->fuel_3C;
            }
            if (fuel == BH_VEH_FUEL_LOW_TICK) {
                Comms_Routine_041(BH_VEH_COMMS_FUEL_EMPTY);
                fuel = active_veh->fuel_3C;
            }
            active_veh->fuel_3C = (s16)(fuel - BH_VEH_FUEL_STEP);
        }
    }
}

void VehiclePhysics_041(s16 *veh_words, s32 *pad_words) {
    void *veh_raw = veh_words;
    BhVehEntity *veh = veh_raw;
    void *pad_raw = pad_words;
    const BhVehPadInput *pad = pad_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *veh_type = &veh_types[veh->type_id];
    void *active_raw = BhVehState_AddrToPtr(gBhState_0019);
    const BhVehEntity *active_veh = active_raw;
    u32 btn_ab;

    if (((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) != 0U) &&
        ((veh_type->flags_4C & BH_VEH_TYPE_FLAG_AIRCRAFT) == 0U)) {
        return;
    }

    if ((((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_FREEZE_VEH) != 0U) &&
        (veh->type_id != BH_VEH_TYPE_ID_13)) {
        gBhConstFlt_0120 = 0.0f;
    } else {
        s32 stick_y = (s32)pad->stick_y;
        s32 abs_stick_y = (stick_y < 0) ? -stick_y : stick_y;

        gBhConstFlt_0120 = (f32)((((f64)(f32)(abs_stick_y * stick_y)) / BH_VEH_STICK_SPEED_DIV) * (f64)(f32)veh_type->accel_48);
    }

    if ((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) == 0U) {
        f32 abs_speed = (veh->forward_speed_58 >= 0.0f) ? veh->forward_speed_58 : -veh->forward_speed_58;

        gBhConstFlt_0120 /= sqrtf((f32)(((f64)abs_speed * BH_VEH_SPEED_SQRT_SCALE) + 1.0));
    }

    gBhConstFlt_0119 = 0.0f;
    VehiclePhysics_040();

    btn_ab = (u32)pad->buttons & BH_VEH_BTN_A_B;
    if ((btn_ab == BH_VEH_BTN_A_B) &&
        (((veh_type->flags_4C & BH_VEH_TYPE_FLAG_LAND_VEHICLE) == 0U) ||
         ((veh_type->flags_4C & BH_VEH_TYPE_FLAG_HANDBRAKE_ALT) != 0U))) {
        f64 abs_speed_x2 = 2.0 * (f64)veh->forward_speed_58;
        u32 speed_u32 = (abs_speed_x2 >= 0.0) ? (u32)abs_speed_x2 : (u32)(-abs_speed_x2);
        s16 rumble_mag = (s16)speed_u32;

        if (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_HANDBRAKE) == 0U) {
            veh->vel_x = (f32)((f64)veh->vel_x +
                (((f64)(f32)coss((u16)veh->move_yaw_0E) / BH_VEH_TRIG_SCALE) * (f64)veh->forward_speed_58));
            veh->vel_z = (f32)((f64)veh->vel_z +
                (((f64)(f32)sins((u16)veh->move_yaw_0E) / BH_VEH_TRIG_SCALE) * (f64)veh->forward_speed_58));
            AlienHarvesters_111(veh_words, 0.0f);
            veh->move_yaw_0E = veh->yaw;
        }

        gArenaWork_0031 = (s32)((u32)gArenaWork_0031 | BH_VEH_ARENA_FLAG_HANDBRAKE);
        {
            void *slots_raw = &gBhState_0011;
            const BhVehEntity *slots = slots_raw;
            void *speeds_raw = &gBhConstFlt_0118;
            f32 *slot_speeds = speeds_raw;
            s32 slot_idx = (s32)(veh - slots);

            slot_speeds[slot_idx] = veh->forward_speed_58;
        }

        if ((veh == active_veh) &&
            ((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) == 0U) &&
            (gArenaWork_0009 != veh->pos_y) &&
            (veh_type->wheel_grip_66 != 0) &&
            (BhVehState_GetHorizSpeed(veh_words) > BH_VEH_SKID_SPEED_THRESH)) {
            if (gArenaWork_0608 == 0) {
                gArenaWork_0608 = 1;
                Core_Routine_005((s32)(u8)((u16)rumble_mag & 0xFFU), BH_VEH_RUMBLE_HOLD_20, BH_VEH_RUMBLE_DECAY_5);
            }
        } else {
            gArenaWork_0608 = 0;
        }
    } else {
        s32 dir_sign = gArenaWork_0598;
        u16 buttons;

        if ((dir_sign == 0) && ((f64)veh->forward_speed_58 < -BH_VEH_HANDBRAKE_SPEED_THRESH)) {
            dir_sign = -1;
        }
        if ((dir_sign == 0) && ((f64)veh->forward_speed_58 > BH_VEH_HANDBRAKE_SPEED_THRESH)) {
            dir_sign = 1;
        }
        if (btn_ab == 0U) {
            gArenaWork_0600 = 0;
            dir_sign = 0;
            gGameData_0268 = 1U;
        }
        gArenaWork_0031 = (s32)((u32)gArenaWork_0031 & ~BH_VEH_ARENA_FLAG_HANDBRAKE);

        buttons = pad->buttons;
        if ((buttons & BH_VEH_BTN_A) != 0U) {
            f64 fwd = (f64)veh->forward_speed_58;

            if (gGameData_0268 == 1U) {
                gArenaWork_0598 = dir_sign;
                Core_Routine_005(BH_VEH_RUMBLE_STRENGTH_40, BH_VEH_RUMBLE_HOLD_5, BH_VEH_RUMBLE_DECAY_3);
                gGameData_0268 = 0U;
                dir_sign = gArenaWork_0598;
            }
            if ((fwd < -BH_VEH_HANDBRAKE_SPEED_THRESH) ||
                (dir_sign >= 0) ||
                (++gArenaWork_0600 > gBhState_0412) ||
                (gArenaWork_0009 == veh->pos_y)) {
                gBhConstFlt_0119 = (f32)((f64)gBhConstFlt_0119 + 1.0);
            } else {
                veh->forward_speed_58 = (f32)(fwd * BH_VEH_BRAKE_DECEL_HALF);
            }
            buttons = pad->buttons;
        }

        gArenaWork_0598 = dir_sign;
        if ((buttons & BH_VEH_BTN_B) != 0U) {
            f64 fwd = (f64)veh->forward_speed_58;

            if ((fwd > BH_VEH_HANDBRAKE_SPEED_THRESH) ||
                (dir_sign <= 0) ||
                (--gArenaWork_0600 < -gBhState_0412) ||
                (gArenaWork_0009 == veh->pos_y)) {
                if (gGameData_0268 == 1U) {
                    Core_Routine_005(BH_VEH_RUMBLE_STRENGTH_20, BH_VEH_RUMBLE_HOLD_5, BH_VEH_RUMBLE_DECAY_3);
                    gGameData_0268 = 0U;
                }
                gBhConstFlt_0119 = (f32)((f64)gBhConstFlt_0119 - 1.0);

                if ((veh == active_veh) &&
                    ((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) == 0U) &&
                    (gArenaWork_0009 != veh->pos_y) &&
                    (veh_type->wheel_grip_66 != 0) &&
                    (fwd > BH_VEH_FAST_SKID_THRESH)) {
                    if (gArenaWork_0608 == 0) {
                        gArenaWork_0608 = 1;
                    }
                } else {
                    gArenaWork_0608 = 0;
                }

                if ((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) != 0U) {
                    if ((veh->pitch_0A < BH_VEH_PITCH_LIMIT_3BB8) && (fwd > BH_VEH_HANDBRAKE_SPEED_THRESH)) {
                        veh->forward_speed_58 = (f32)(fwd * BH_VEH_HANDBRAKE_DRAG);
                    }
                    gBhConstFlt_0119 = 0.0f;
                } else if (fwd > BH_VEH_HANDBRAKE_SPEED_THRESH) {
                    veh->forward_speed_58 = (f32)(fwd * BH_VEH_HANDBRAKE_DRAG);
                }
            } else {
                veh->forward_speed_58 = (f32)(fwd * BH_VEH_BRAKE_DECEL_HALF);
                gArenaWork_0608 = 0;
            }
        }
    }

    if (gArenaWork_0608 != 0) {
        WaveAnd_058(veh_words, BH_VEH_SFX_SKID, veh->pos_x, veh->pos_y, veh->pos_z, -1.0f);
    }

    if ((veh == active_veh) &&
        (gArenaWork_0608 != 0) &&
        (((gBhState_0025 & BH_VEH_BTN_B) == 0U) || ((f64)veh->forward_speed_58 <= BH_VEH_HANDBRAKE_SPEED_THRESH)) &&
        (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_HANDBRAKE) == 0U)) {
        gArenaWork_0608 = 0;
    }

    if (veh->fuel_3C <= 0) {
        gBhConstFlt_0119 = 0.0f;
        if (veh_type->wheel_grip_66 == 0) {
            gBhConstFlt_0120 = 0.0f;
        }
        veh->fuel_3C = 0;
    }

    gBhConstFlt_0119 /= BH_VEH_STEER_DIVISOR;
}

void VehiclePhysics_042(s16 *veh_words, s32 *pad_words) {
    void *veh_raw = veh_words;
    BhVehEntity *veh = veh_raw;
    void *pad_raw = pad_words;
    const BhVehPadInput *pad = pad_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *veh_type = &veh_types[veh->type_id];
    void *specs_raw = &gGameData_0270;
    const BhVehFlightSpec *specs = specs_raw;
    const BhVehFlightSpec *spec = &specs[veh_type->flight_spec_55];
    f32 accel = (f32)veh_type->accel_48;
    s16 altitude;
    s32 stick_y;
    s32 abs_stick_y;
    s32 abs_roll_stick;

    gBhConstFlt_0120 = 0.0f;
    gBhConstFlt_0119 = 0.0f;
    veh->pitch_rate_28 = 0;
    veh->roll_rate_2A = 0;
    VehiclePhysics_040();

    if ((gArenaWork_0565 != 0) || (veh->fuel_3C == 0)) {
        return;
    }
    if (((veh_type->flags_4C & BH_VEH_TYPE_FLAG_NO_WATER_FLY) != 0U) &&
        (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_FREEZE_VEH) != 0U)) {
        return;
    }

    if ((veh->type_id == BH_VEH_TYPE_ON_FOOT) ||
        ((veh_type->flags_4C & BH_VEH_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(1);
    }
    altitude = (s16)(veh->pos_y - AlienHarvesters_088(veh->pos_x, veh->pos_z));
    if ((veh->type_id == BH_VEH_TYPE_ON_FOOT) ||
        ((veh_type->flags_4C & BH_VEH_TYPE_FLAG_AIRCRAFT) != 0U)) {
        VehiclePhysics_179(0);
    }

    if ((gArenaWork_0628 == 0) || (gBhState_0004 != BH_VEH_ERA_3) || (veh->type_id != BH_VEH_TYPE_ID_D)) {
        u16 btns = gBhState_0025;

        if ((btns & BH_VEH_BTN_A) != 0U) {
            Core_Routine_005(BH_VEH_RUMBLE_STRENGTH_30, BH_VEH_RUMBLE_HOLD_5, BH_VEH_RUMBLE_DECAY_3);
            veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_FLAG_AIRBORNE);
            veh->vel_y += (f32)spec->lift_accel_06;
        }
        if ((btns & BH_VEH_BTN_B) != 0U) {
            Core_Routine_005(BH_VEH_RUMBLE_STRENGTH_20, BH_VEH_RUMBLE_HOLD_5, BH_VEH_RUMBLE_DECAY_3);
            veh->vel_y -= (f32)spec->lift_accel_06;
        }
    }

    veh->vel_y = (f32)((f64)veh->vel_y * BH_VEH_AIR_VEL_DRAG);
    if ((altitude >= BH_VEH_FLIGHT_ALT_THRESHOLD) ||
        ((gBhState_0004 == BH_VEH_ERA_3) && (veh->type_id == BH_VEH_TYPE_ID_D))) {
        veh->roll_rate_2A = (s16)(pad->stick_x * 0x50);
        veh->pitch_rate_28 = (s16)(pad->stick_y * (-0x28));
    }

    stick_y = (s32)pad->stick_y;
    abs_stick_y = (stick_y < 0) ? -stick_y : stick_y;
    gBhConstFlt_0120 = (f32)((((f64)(f32)(abs_stick_y * stick_y)) / BH_VEH_STICK_SPEED_DIV) * (f64)accel);

    abs_roll_stick = (gBhState_0409 < 0) ? -(s32)gBhState_0409 : (s32)gBhState_0409;
    if (abs_roll_stick >= BH_VEH_DEADZONE_STICK) {
        veh->pitch_rate_28 = (s16)(veh->pitch_rate_28 + (gBhState_0409 * (-0x3B)));
    }

    if (((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) == 0U) && (veh->vel_y < 0.0f)) {
        veh->vel_y = 0.0f;
    }

    if (((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) != 0U) && ((gBhState_0025 & BH_VEH_BTN_R) == 0U)) {
        BhVehState_ApplyBankImpulse(veh, veh_type, 0, BH_VEH_AIR_TILT_DIV);
    }

    if ((gBhState_0025 & BH_VEH_BTN_B) != 0U) {
        BhVehState_ApplyAirBrakeDrag();
    }

    if (veh->fuel_3C <= 0) {
        void *active_raw = BhVehState_AddrToPtr(gBhState_0019);
        const BhVehEntity *active_veh = active_raw;

        if (veh_types[active_veh->type_id].wheel_grip_66 == 0) {
            gBhConstFlt_0120 = 0.0f;
        }
        gBhConstFlt_0119 = 0.0f;
        veh->fuel_3C = 0;
    }
}

void VehiclePhysics_043(s16 *veh_words, s32 *pad_words) {
    void *veh_raw = veh_words;
    BhVehEntity *veh = veh_raw;
    void *pad_raw = pad_words;
    const BhVehPadInput *pad = pad_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *veh_type = &veh_types[veh->type_id];
    f32 accel = (f32)veh_type->accel_48;

    (void)AlienHarvesters_086(veh->pos_x, veh->pos_z);
    gBhConstFlt_0120 = 0.0f;
    gBhConstFlt_0119 = 0.0f;
    veh->pitch_rate_28 = 0;
    veh->roll_rate_2A = 0;
    VehiclePhysics_040();

    if ((gArenaWork_0565 != 0) || (veh->fuel_3C == 0)) {
        return;
    }
    if (((veh_type->flags_4C & BH_VEH_TYPE_FLAG_NO_WATER_FLY) != 0U) &&
        (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_FREEZE_VEH) != 0U)) {
        return;
    }

    if ((gBhState_0025 & BH_VEH_BTN_A) != 0U) {
        veh->vel_y += BH_VEH_AIR_THRUST_STEP;
    }
    if ((gBhState_0025 & BH_VEH_BTN_B) != 0U) {
        veh->vel_y -= BH_VEH_AIR_THRUST_STEP;
    }

    if ((pad->buttons & BH_VEH_BTN_R) != 0U) {
        veh->pitch_rate_28 = (s16)(pad->stick_y * (-0x50));
    } else {
        s32 stick_y = (s32)pad->stick_y;
        s32 abs_stick_y = (stick_y < 0) ? -stick_y : stick_y;

        veh->vel_y = (f32)((f64)veh->vel_y - ((f64)veh->vel_y * 0.1));
        veh->roll_rate_2A = (s16)(pad->stick_x * 0x50);
        veh->pitch_rate_28 = (s16)(stick_y * (-0x28));
        gBhConstFlt_0120 = (f32)((((f64)(f32)(abs_stick_y * stick_y)) / BH_VEH_STICK_SPEED_DIV) * (f64)accel);
    }

    if (((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) == 0U) && (veh->vel_y < 0.0f)) {
        veh->vel_y = 0.0f;
    }

    BhVehState_ApplyBankImpulse(veh, veh_type, 1, BH_VEH_AIR_TILT_DIV);

    if ((gBhState_0025 & BH_VEH_BTN_B) != 0U) {
        BhVehState_ApplyAirBrakeDrag();
    }

    if (veh->fuel_3C <= 0) {
        void *active_raw = BhVehState_AddrToPtr(gBhState_0019);
        const BhVehEntity *active_veh = active_raw;

        if (veh_types[active_veh->type_id].wheel_grip_66 == 0) {
            gBhConstFlt_0120 = 0.0f;
        }
        gBhConstFlt_0119 = 0.0f;
        veh->fuel_3C = 0;
    }
}

/* Updates turret recoil/weapon firing, engine pitch/gears, and slope traction for the active vehicle. */
static void BhVehState_UpdateTurretsAndDrivetrain(
    BhVehEntity *veh,
    BhVehArchetype *veh_type,
    const BhVehPlayerState *player,
    const BhVehPadInput *pad
) {
    void *parts_raw = &gGameData_0269;
    BhVehPartDesc *parts = parts_raw;
    void *active_raw = BhVehState_AddrToPtr(gBhState_0019);
    const BhVehEntity *active_veh = active_raw;
    u32 type_flags = veh_type->flags_4C;
    s32 run_weapon_fire = 1;
    s16 abs_speed;
    f32 turn_rate_f;
    f32 steer_impulse;
    s16 max_fwd;
    s16 min_rev;
    s16 shift_timer;
    const BhVehEnginePitchProfile *profile;

    if (((type_flags & BH_VEH_TYPE_FLAG_FLIP_RECOIL) != 0U) && (veh->cooldown_1E == 0)) {
        if (gBhState_0394 == 0) {
            u8 part_idx = veh_type->part_idx_primary_63;

            veh_type->recoil_anim_20 = (s16)(-veh_type->recoil_anim_20);
            if (part_idx != 0U) {
                parts[part_idx].pos_x = (s16)(-parts[part_idx].pos_x);
            }
        } else {
            u8 part_idx = veh_type->part_idx_alt_64;

            veh_type->recoil_anim_alt_2C = (s16)(-veh_type->recoil_anim_alt_2C);
            if (part_idx != 0U) {
                parts[part_idx].pos_x = (s16)(-parts[part_idx].pos_x);
            }
        }
    }

    if ((gBhState_0004 == BH_VEH_ERA_1) &&
        (veh->type_id == BH_VEH_TYPE_ID_8) &&
        ((gBhState_0394 == 0) || (gBhState_0394 == 1))) {
        gBhState_0394 = (player->aim_yaw < 0) ? 0 : 1;
    }

    if ((gBhState_0394 == 0) && (veh_type->weapon_primary_1C == BH_VEH_WEAPON_NONE)) {
        gBhState_0394 = 1;
    }
    if ((gBhState_0394 == 1) && (veh_type->weapon_alt_28 == 0)) {
        gBhState_0394 = 0;
    }

    switch (gBhState_0004) {
    case BH_VEH_ERA_1:
        if ((veh->type_id == BH_VEH_TYPE_ID_5) && ((gBhState_0025 & BH_VEH_BTN_Z) != 0U)) {
            s16 aim_heading = (s16)(veh->yaw - player->aim_yaw);
            s32 muzzle_x = 0;
            s32 muzzle_y = 0;
            s32 muzzle_z = 0;
            s16 vx;
            s16 vz;

            WeaponsAnd_071(&veh->pos_x, 0, &muzzle_x, &muzzle_y, &muzzle_z);
            vx = (s16)(s32)(((f64)(f32)coss((u16)aim_heading) / BH_VEH_TRIG_SCALE) * BH_VEH_LASER_SPEED);
            vz = (s16)(s32)(((f64)(f32)sins((u16)aim_heading) / BH_VEH_TRIG_SCALE) * BH_VEH_LASER_SPEED);
            if (gGameData_0277 == 0U) {
                gArenaWork_0612 = HudAnd_059((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, vx, BH_VEH_LASER_TTL, vz);
                gGameData_0277 = 1U;
            } else if (HudAnd_060(gArenaWork_0612, (s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, vx, BH_VEH_LASER_TTL, vz) == BH_VEH_LASER_LOST) {
                gGameData_0277 = 0U;
            }
            run_weapon_fire = 0;
        } else {
            gGameData_0277 = 0U;
        }
        break;

    case BH_VEH_ERA_2:
        break;

    case BH_VEH_ERA_3:
        if (veh->type_id == BH_VEH_TYPE_ID_3) {
            run_weapon_fire = 0;
        }
        break;

    case BH_VEH_ERA_4:
        if ((veh->type_id == BH_VEH_TYPE_ID_D) &&
            (gBhState_0394 == 0) &&
            (BhVehState_TestBitmaskPair(0, 5) != 0)) {
            Core_Routine_030(BH_VEH_BTN_Z);
            if ((pad->buttons & BH_VEH_BTN_Z) != 0U) {
                if ((veh->flags_20 & BH_VEH_FLAG_LOCKED_10) == 0U) {
                    gArenaWork_0565 = 2;
                    gArenaWork_0637 = gArenaWork_0162;
                } else {
                    Comms_Routine_041(BH_VEH_COMMS_LOCKED_A);
                }
            }
            run_weapon_fire = 0;
        } else if ((veh->type_id == BH_VEH_TYPE_ID_E) &&
                   ((gBhState_0025 & BH_VEH_BTN_Z) != 0U) &&
                   (veh->fuel_3C != 0)) {
            veh->fuel_3C = 0;
            gArenaWork_0842 = 0;
            run_weapon_fire = 0;
        } else if ((veh->type_id == BH_VEH_TYPE_ID_5) &&
                   (Core_Routine_031(0, BH_VEH_BTN_Z) != 0) &&
                   (veh->cooldown_1E == 0)) {
            if (gArenaWork_0540 != 0U) {
                AlienHarvesters_140();
            } else if (AlienHarvesters_117(0, NULL) != 0) {
                veh->cooldown_1E = BH_VEH_COOLDOWN_20;
            }
            run_weapon_fire = 0;
        }
        break;

    default:
        break;
    }

    if (run_weapon_fire != 0) {
        if (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_NO_TURRET) == 0U) {
            if (((type_flags & BH_VEH_TYPE_FLAG_HAS_ALT_WEAPON) != 0U) &&
                ((gBhState_0025 & BH_VEH_BTN_R) != 0U)) {
                gArenaWork_0031 = (s32)((u32)gArenaWork_0031 | BH_VEH_ARENA_FLAG_ALT_FIRE_ACTIVE);
                if ((veh->cooldown_1E == 0) && ((gBhState_0025 & BH_VEH_BTN_Z) != 0U)) {
                    BhVehState_FireTurretWeapon(veh, veh_type, player, 1, (s16)veh_type->weapon_alt_28);
                }
            } else {
                gArenaWork_0031 = (s32)((u32)gArenaWork_0031 & ~BH_VEH_ARENA_FLAG_ALT_FIRE_ACTIVE);
            }

            if (((pad->buttons & BH_VEH_BTN_Z) != 0U) &&
                (gBhState_0394 < 2) &&
                (gBhConst_0006 == 0) &&
                (veh->cooldown_1E == 0) &&
                (veh->type_id != BH_VEH_TYPE_ON_FOOT)) {
                s16 weapon_id = (gBhState_0394 == 0)
                    ? (s16)veh_type->weapon_primary_1C
                    : (s16)veh_type->weapon_alt_28;
                s32 weapon_slot = (gBhState_0394 == 0) ? 0 : 1;

                BhVehState_FireTurretWeapon(veh, veh_type, player, weapon_slot, weapon_id);
            }
        } else {
            gArenaWork_0031 = (s32)((u32)gArenaWork_0031 & ~BH_VEH_ARENA_FLAG_ALT_FIRE_ACTIVE);
        }
    }

    if ((veh->flags_20 & BH_VEH_FLAG_DISABLE_DRIVE) != 0U) {
        return;
    }

    if ((veh == active_veh) && (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_HANDBRAKE) != 0U)) {
        f32 speed;

        veh->yaw_rate_22 = (s16)(s32)((f64)gBhConstFlt_0120 * 1.5);
        speed = BhVehState_GetHorizSpeed(&veh->pos_x);
        if (speed < BH_VEH_THROTTLE_SLOPE_THRESH) {
            veh->yaw_rate_22 = (s16)(s32)((f64)veh->yaw_rate_22 * ((f64)speed * BH_VEH_THROTTLE_SLOPE_INV));
        }
    } else if (veh_type->wheel_grip_66 != 0) {
        f32 fwd_speed = veh->forward_speed_58;
        f32 abs_fwd = (fwd_speed >= 0.0f) ? fwd_speed : -fwd_speed;

        veh->yaw_rate_22 = Core_Routine_035(
            (f32)((f64)veh_type->wheel_grip_66 + (2.0 * (f64)fwd_speed)),
            (f32)((f64)gBhConstFlt_0120 * BH_VEH_THROTTLE_ACCEL_SCALE)
        );
        if (abs_fwd < BH_VEH_THROTTLE_SLOPE_THRESH) {
            veh->yaw_rate_22 = (s16)(s32)((f64)veh->yaw_rate_22 * ((f64)abs_fwd * BH_VEH_THROTTLE_SLOPE_INV));
        }
        if (veh->forward_speed_58 < 0.0f) {
            veh->yaw_rate_22 = (s16)(-veh->yaw_rate_22);
        }
    } else if (veh->type_id != BH_VEH_TYPE_ON_FOOT) {
        veh->yaw_rate_22 = (s16)(s32)gBhConstFlt_0120;
    }

    type_flags = veh_type->flags_4C;
    if ((veh->type_id != BH_VEH_TYPE_ON_FOOT) &&
        (gBhState_0453 == 0) &&
        (gBhState_0091 < 0x1E) &&
        (gBhState_0091 >= -0x1D) &&
        ((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) == 0U) &&
        ((type_flags & BH_VEH_TYPE_FLAG_TANK_STEER) == 0U) &&
        ((veh != active_veh) || (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_HANDBRAKE) == 0U))) {
        void *tiles_raw = BhVehState_AddrToPtr((u32)gBhState_0018);
        const u16 *tile_grid = tiles_raw;
        s32 tile_z = (s32)veh->pos_z >> 8;
        s32 tile_x = (s32)veh->pos_x >> 8;
        u16 tile = tile_grid[(tile_z * BH_VEH_TILE_GRID_COLS) + tile_x];

        if (((tile >> BH_VEH_TILE_HIGH_BIT_SHIFT) != 0U) && ((tile & BH_VEH_TILE_BLOCKED_BIT) == 0U)) {
            u32 tile_kind = ((u32)tile >> BH_VEH_TILE_KIND_SHIFT) & BH_VEH_TILE_KIND_MASK;

            switch (tile_kind) {
            case BH_VEH_TILE_SLOPE_14:
                if (veh->speed_fixed_12 >= BH_VEH_TILE_SLOPE_SPEED_MIN) {
                    BhVehState_ApplySlopePull(veh, 0);
                    type_flags = veh_type->flags_4C;
                }
                break;

            case BH_VEH_TILE_SLOPE_10:
            case BH_VEH_TILE_SLOPE_11:
            case BH_VEH_TILE_SLOPE_15:
                if (veh->speed_fixed_12 >= BH_VEH_TILE_SLOPE_SPEED_MIN) {
                    BhVehState_ApplySlopePull(veh, BH_VEH_TOW_ANGLE_QUARTER);
                    type_flags = veh_type->flags_4C;
                }
                break;

            default:
                break;
            }
        }
    }

    abs_speed = (veh->speed_fixed_12 >= 0) ? veh->speed_fixed_12 : (s16)(-veh->speed_fixed_12);
    turn_rate_f = (f32)veh_type->turn_rate_3E;
    steer_impulse = (f32)(
        ((f64)(gBhConstFlt_0123 * gBhConstFlt_0119 * (turn_rate_f * gBhConstFlt_0124) * ((f64)turn_rate_f + BH_VEH_STEER_TURN_BIAS))) /
        ((f64)abs_speed + BH_VEH_STEER_SPEED_BIAS)
    );
    if ((type_flags & BH_VEH_TYPE_FLAG_TANK_STEER) == 0U) {
        if (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_HANDBRAKE) != 0U) {
            VehiclePhysics_035(&veh->pos_x, (u16)veh->yaw, 0, steer_impulse);
        } else {
            AlienHarvesters_107(&veh->pos_x, steer_impulse);
        }
    } else {
        VehiclePhysics_035(&veh->pos_x, (u16)veh->yaw, 0, steer_impulse);
    }

    min_rev = veh_type->min_reverse_speed_42;
    max_fwd = veh_type->max_speed_40;
    if (veh->speed_fixed_12 < min_rev) {
        AlienHarvesters_111(&veh->pos_x, (f32)min_rev);
    }
    if (max_fwd < veh->speed_fixed_12) {
        AlienHarvesters_111(&veh->pos_x, (f32)max_fwd);
    }

    shift_timer = (s16)gGameData_0276;
    veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_FLAG_ACTIVE);
    if (shift_timer != 0) {
        shift_timer--;
    }
    gBhState_0455 = veh->forward_speed_58 * BH_VEH_ENGINE_SPEED_SCALE;
    gBhConstFlt_0071 = (f32)max_fwd;
    gGameData_0276 = (u32)(s32)shift_timer;

    profile = &sVehEnginePitchTable[veh_type->engine_profile_62];
    switch (veh_type->engine_profile_62) {
    case BH_VEH_ENGINE_PROFILE_0:
    case BH_VEH_ENGINE_PROFILE_1:
    case BH_VEH_ENGINE_PROFILE_2: {
        s16 gear = (s16)gGameData_0275;

        gBhState_0454 = gBhState_0455 / profile->gear_scales[gear];
        if ((gBhState_0454 < profile->downshift_pitch) && (gear > 0) && (shift_timer == 0)) {
            gear--;
            shift_timer = BH_VEH_GEAR_SHIFT_DELAY;
        }
        if ((profile->max_pitch < gBhState_0454) && (gear < BH_VEH_MAX_GEAR_INDEX) && (shift_timer == 0)) {
            gear++;
            shift_timer = BH_VEH_GEAR_SHIFT_DELAY;
        }
        gGameData_0275 = (u32)(s32)gear;
        gGameData_0276 = (u32)(s32)shift_timer;
        if (profile->max_pitch < gBhState_0454) {
            gBhState_0454 = profile->max_pitch;
        }
        break;
    }

    case BH_VEH_ENGINE_PROFILE_3:
        gBhState_0454 = gBhState_0455 / profile->gear_scales[(s16)gGameData_0275];
        break;

    case BH_VEH_ENGINE_PROFILE_4:
    case BH_VEH_ENGINE_PROFILE_5:
        gBhState_0454 = (f32)gArenaWork_0632 / profile->gear_scales[(s16)gGameData_0275];
        break;

    case BH_VEH_ENGINE_PROFILE_6:
        gBhState_0454 = 0.0f;
        break;

    default:
        break;
    }

    if (gBhState_0454 < profile->min_pitch) {
        gBhState_0454 = profile->min_pitch;
    }
}

/* Full two-argument implementation of VehiclePhysics_044 (bh_prototypes.h declares void(void)). */
static void BhVehState_UpdatePlayerAndTurretControlImpl(void *player_raw, void *pad_raw) {
    const BhVehPlayerState *player = player_raw;
    const BhVehPadInput *pad = pad_raw;
    void *veh_raw = BhVehState_AddrToPtr(player->vehicle_ptr);
    BhVehEntity *veh = veh_raw;
    BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    BhVehArchetype *veh_type = &veh_types[veh->type_id];
    u32 type_flags;
    u16 airborne_bit;

    if ((gArenaWork_0565 != 0) || (gArenaWork_0633 != 0) || (gArenaWork_0147 == 0)) {
        return;
    }

    gBhConstFlt_0119 = 0.0f;
    gBhConstFlt_0120 = 0.0f;
    type_flags = veh_type->flags_4C;

    if ((type_flags & BH_VEH_TYPE_FLAG_FLYER) != 0U) {
        if (((veh->flags_20 & BH_VEH_FLAG_AIRBORNE) == 0U) &&
            ((pad->buttons & BH_VEH_BTN_A) != 0U) &&
            (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_FREEZE_VEH) == 0U)) {
            veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_FLAG_AIRBORNE);
            veh->alt_timer_2E++;
            AlienHarvesters_109(&veh->pos_x, 1.0f);
            type_flags = veh_type->flags_4C;
        }
    }

    airborne_bit = veh->flags_20 & BH_VEH_FLAG_AIRBORNE;
    if ((veh_type->weapon_primary_1C != BH_VEH_WEAPON_NONE) &&
        (((airborne_bit != 0U) && ((type_flags & BH_VEH_TYPE_FLAG_AIRCRAFT) != 0U)) ||
         ((veh->pos_y <= gArenaWork_0009) && ((type_flags & BH_VEH_TYPE_FLAG_LAND_VEHICLE) != 0U)) ||
         ((gArenaWork_0009 < veh->pos_y) && (airborne_bit == 0U) && ((type_flags & BH_VEH_TYPE_FLAG_GROUND_CTL) != 0U)) ||
         (((gArenaWork_0009 - veh->pos_y) < ((s16)veh_type->height_38 >> 1)) && ((type_flags & BH_VEH_TYPE_FLAG_GROUND_CTL) != 0U)))) {
        if (veh->type_id != BH_VEH_TYPE_ON_FOOT) {
            if ((type_flags & BH_VEH_TYPE_FLAG_FLYER) != 0U) {
                if (veh->pos_y < gArenaWork_0009) {
                    VehiclePhysics_043(&veh->pos_x, pad_raw);
                } else {
                    VehiclePhysics_042(&veh->pos_x, pad_raw);
                }
            } else {
                VehiclePhysics_041(&veh->pos_x, pad_raw);
            }
        } else if (((u32)gArenaWork_0031 & BH_VEH_ARENA_FLAG_NO_ONFOOT) == 0U) {
            void *pad_u16_raw = pad_raw;
            u16 *pad_u16 = pad_u16_raw;

            AlienHarvesters_025(&veh->pos_x, pad_u16);
        }

        if ((veh->type_id == BH_VEH_TYPE_ON_FOOT) &&
            (gArenaWork_0009 >= veh->pos_y) &&
            (((u32)gArenaWork_0467 & BH_VEH_FLAG_467_NO_ASCEND) == 0U)) {
            veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_FLAG_AIRBORNE);
            if ((gBhState_0025 & BH_VEH_BTN_B) != 0U) {
                veh->alt_timer_2E = (s16)(veh->alt_timer_2E + 0x0A);
            }
            if ((gBhState_0025 & BH_VEH_BTN_A) != 0U) {
                veh->alt_timer_2E = (s16)(veh->alt_timer_2E - 0x0A);
            }
        }

        if (((veh_type->flags_4C & BH_VEH_TYPE_FLAG_AIRCRAFT) != 0U) &&
            (gArenaWork_0607 < veh->alt_timer_2E)) {
            veh->alt_timer_2E = (s16)gArenaWork_0607;
        }
    }

    BhVehState_UpdateTurretsAndDrivetrain(veh, veh_type, player, pad);
}

/* Matches void(void) in bh_prototypes.h; binary callers pass (player_state_ptr, pad_ptr). */
void VehiclePhysics_044(void) {
    BhVehState_UpdatePlayerAndTurretControlImpl(BhVehState_AddrToPtr(gBhState_0214), &gBhState_0025);
}

void VehiclePhysics_045(s16 *veh_words) {
    void *veh_raw = veh_words;
    BhVehEntity *veh = veh_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *veh_type = &veh_types[veh->type_id];
    void *tile_nav_raw = &gGameData_0273;
    const BhVehTileNavEntry *tile_nav = tile_nav_raw;
    s16 dx = (s16)(veh->pos_x - veh->target_x_40);
    s16 dz = (s16)(veh->pos_z - veh->target_z_42);
    s16 abs_dx = (dx < 0) ? (s16)(-dx) : dx;
    s16 abs_dz = (dz < 0) ? (s16)(-dz) : dz;
    s16 target_heading;
    s16 heading_diff;
    s16 abs_diff;
    s32 turn_step;
    s16 target_speed;

    veh->flags_20 = (u16)(veh->flags_20 | BH_VEH_FLAG_ACTIVE);
    Audio_Routine_054(veh_raw, 1, 1);

    if ((abs_dx < BH_VEH_NAV_ARRIVAL_DIST) && (abs_dz < BH_VEH_NAV_ARRIVAL_DIST)) {
        s8 tile_x = veh->tile_x_47;
        s8 tile_z = veh->tile_z_48;
        s32 tile_info = TerrainCollision_117(tile_x, tile_z, 0xFFFFU);
        u8 tile_kind = (u8)(((u32)tile_info >> BH_VEH_TILE_KIND_SHIFT) & 0x1FU);
        s32 flip_x = ((tile_info & (s32)BH_VEH_NAV_FLIP_X_BIT) == 0) ^ ((tile_x & 1) == 0);
        s32 flip_z = ((tile_info & (s32)BH_VEH_NAV_FLIP_Z_BIT) == 0) ^ ((tile_z & 1) == 0);
        u8 raw_mask = tile_nav[tile_kind].dir_mask;
        u8 exit_mask = 0U;
        u8 chosen_dir;
        s16 sub_x;
        s16 sub_z;

        if (flip_x != 0) {
            if ((raw_mask & BH_VEH_NAV_DIR_EAST_BIT) != 0U) {
                exit_mask |= BH_VEH_NAV_DIR_WEST_BIT;
            }
            if ((raw_mask & BH_VEH_NAV_DIR_WEST_BIT) != 0U) {
                exit_mask |= BH_VEH_NAV_DIR_EAST_BIT;
            }
        } else {
            exit_mask = raw_mask & BH_VEH_NAV_EW_MASK;
        }

        if (flip_z != 0) {
            if ((raw_mask & BH_VEH_NAV_DIR_NORTH_BIT) != 0U) {
                exit_mask |= BH_VEH_NAV_DIR_SOUTH_BIT;
            }
            if ((raw_mask & BH_VEH_NAV_DIR_SOUTH_BIT) != 0U) {
                exit_mask |= BH_VEH_NAV_DIR_NORTH_BIT;
            }
        } else {
            exit_mask |= raw_mask & BH_VEH_NAV_NS_MASK;
        }

        chosen_dir = exit_mask;
        if ((exit_mask & veh->nav_dir_44) != 0U) {
            if ((Core_Routine_037() >= BH_VEH_NAV_RAND_THRESH) &&
                ((tile_kind == BH_VEH_NAV_TILE_SPECIAL_F) ||
                 (tile_kind == BH_VEH_NAV_TILE_SPECIAL_12) ||
                 (tile_kind == BH_VEH_NAV_TILE_SPECIAL_13))) {
                if ((veh->nav_dir_44 & BH_VEH_NAV_NS_MASK) != 0U) {
                    chosen_dir &= BH_VEH_NAV_EW_MASK;
                }
                if ((veh->nav_dir_44 & BH_VEH_NAV_EW_MASK) != 0U) {
                    chosen_dir &= BH_VEH_NAV_NS_MASK;
                }
            } else {
                chosen_dir = veh->nav_dir_44;
            }
        } else if ((veh->nav_dir_44 & BH_VEH_NAV_NS_MASK) != 0U) {
            chosen_dir &= BH_VEH_NAV_EW_MASK;
        } else {
            chosen_dir &= BH_VEH_NAV_NS_MASK;
        }

        if (chosen_dir == 0U) {
            if ((veh->nav_dir_44 & BH_VEH_NAV_NS_MASK) != 0U) {
                chosen_dir = (u8)((~veh->nav_dir_44) & BH_VEH_NAV_NS_MASK);
            } else {
                chosen_dir = (u8)((~veh->nav_dir_44) & BH_VEH_NAV_EW_MASK);
            }
        }

        if ((chosen_dir & BH_VEH_NAV_NS_MASK) == BH_VEH_NAV_NS_MASK) {
            chosen_dir = (Core_Routine_037() >= BH_VEH_NAV_RAND_HALF)
                ? BH_VEH_NAV_DIR_NORTH_BIT
                : BH_VEH_NAV_DIR_SOUTH_BIT;
        } else if ((chosen_dir & BH_VEH_NAV_EW_MASK) == BH_VEH_NAV_EW_MASK) {
            chosen_dir = (Core_Routine_037() >= BH_VEH_NAV_RAND_HALF)
                ? BH_VEH_NAV_DIR_EAST_BIT
                : BH_VEH_NAV_DIR_WEST_BIT;
        }

        if (tile_kind == BH_VEH_NAV_TILE_ROAD_B) {
            if ((chosen_dir & BH_VEH_NAV_DIR_WEST_BIT) != 0U) {
                while (((u32)TerrainCollision_117(tile_x, tile_z, 0x3C0U) >> BH_VEH_TILE_KIND_SHIFT) == BH_VEH_NAV_TILE_ROAD_B) {
                    tile_x--;
                }
                veh->nav_flags_46 = (u8)((veh->nav_flags_46 & BH_VEH_NAV_FLAG_CLEAR_TOP) | BH_VEH_NAV_FLAG_STRAIGHT);
                if ((tile_x + 2) < veh->tile_x_47) {
                    tile_x++;
                }
            } else {
                while (((u32)TerrainCollision_117(tile_x, tile_z, 0x3C0U) >> BH_VEH_TILE_KIND_SHIFT) == BH_VEH_NAV_TILE_ROAD_B) {
                    tile_x++;
                }
                veh->nav_flags_46 = (u8)((veh->nav_flags_46 & BH_VEH_NAV_FLAG_CLEAR_TOP) | BH_VEH_NAV_FLAG_STRAIGHT);
                if (veh->tile_x_47 < (tile_x - 2)) {
                    tile_x--;
                }
            }
        } else if (tile_kind == BH_VEH_NAV_TILE_ROAD_A) {
            if ((chosen_dir & BH_VEH_NAV_DIR_NORTH_BIT) != 0U) {
                while (((u32)TerrainCollision_117(tile_x, tile_z, 0x3C0U) >> BH_VEH_TILE_KIND_SHIFT) == BH_VEH_NAV_TILE_ROAD_A) {
                    tile_z--;
                }
                veh->nav_flags_46 = (u8)((veh->nav_flags_46 & BH_VEH_NAV_FLAG_CLEAR_TOP) | BH_VEH_NAV_FLAG_STRAIGHT);
                if ((tile_z + 2) < veh->tile_z_48) {
                    tile_z++;
                }
            } else {
                while (((u32)TerrainCollision_117(tile_x, tile_z, 0x3C0U) >> BH_VEH_TILE_KIND_SHIFT) == BH_VEH_NAV_TILE_ROAD_A) {
                    tile_z++;
                }
                veh->nav_flags_46 = (u8)((veh->nav_flags_46 & BH_VEH_NAV_FLAG_CLEAR_TOP) | BH_VEH_NAV_FLAG_STRAIGHT);
                if (veh->tile_z_48 < (tile_z - 2)) {
                    tile_z--;
                }
            }
        } else if (tile_kind == BH_VEH_NAV_TILE_DIAGONAL) {
            s8 step_x = 0;
            s8 step_z = 0;

            switch (veh->nav_dir_44) {
            case BH_VEH_NAV_DIR_NORTH:
                step_z = -1;
                step_x = (flip_x != 0) ? -1 : 1;
                break;
            case BH_VEH_NAV_DIR_SOUTH:
                step_z = 1;
                step_x = (flip_x != 0) ? -1 : 1;
                break;
            case BH_VEH_NAV_DIR_EAST:
                step_x = 1;
                step_z = (flip_z != 0) ? -1 : 1;
                break;
            case BH_VEH_NAV_DIR_WEST:
                step_x = -1;
                step_z = (flip_z != 0) ? -1 : 1;
                break;
            default:
                break;
            }

            while (((u32)TerrainCollision_117(tile_x, tile_z, 0x3C0U) >> BH_VEH_TILE_KIND_SHIFT) == BH_VEH_NAV_TILE_DIAGONAL) {
                tile_x = (s8)(tile_x + step_x);
                tile_z = (s8)(tile_z + step_z);
            }
            veh->nav_flags_46 = (u8)((veh->nav_flags_46 & BH_VEH_NAV_FLAG_CLEAR_TOP) | BH_VEH_NAV_FLAG_STRAIGHT);
        } else {
            if (chosen_dir == BH_VEH_NAV_DIR_NORTH_BIT) {
                tile_z--;
            } else if (chosen_dir == BH_VEH_NAV_DIR_EAST_BIT) {
                tile_x++;
            } else if (chosen_dir == BH_VEH_NAV_DIR_SOUTH_BIT) {
                tile_z++;
            } else if (chosen_dir == BH_VEH_NAV_DIR_WEST_BIT) {
                tile_x--;
            }
            veh->nav_flags_46 = (u8)((veh->nav_flags_46 & BH_VEH_NAV_FLAG_CLEAR_TOP) | BH_VEH_NAV_FLAG_CORNER);
        }

        AlienHarvesters_120(tile_x, tile_z, &sub_x, &sub_z);
        if (chosen_dir == BH_VEH_NAV_DIR_NORTH_BIT) {
            sub_x = (s16)(sub_x + BH_VEH_NAV_TILE_OFFSET);
        } else if (chosen_dir == BH_VEH_NAV_DIR_SOUTH_BIT) {
            sub_x = (s16)(sub_x - BH_VEH_NAV_TILE_OFFSET);
        } else if (chosen_dir == BH_VEH_NAV_DIR_EAST_BIT) {
            sub_z = (s16)(sub_z + BH_VEH_NAV_TILE_OFFSET);
        } else if (chosen_dir == BH_VEH_NAV_DIR_WEST_BIT) {
            sub_z = (s16)(sub_z - BH_VEH_NAV_TILE_OFFSET);
        }

        if (veh->nav_dir_44 == BH_VEH_NAV_DIR_NORTH_BIT) {
            sub_x = (s16)(sub_x + BH_VEH_NAV_TILE_OFFSET);
        } else if (veh->nav_dir_44 == BH_VEH_NAV_DIR_SOUTH_BIT) {
            sub_x = (s16)(sub_x - BH_VEH_NAV_TILE_OFFSET);
        } else if (veh->nav_dir_44 == BH_VEH_NAV_DIR_EAST_BIT) {
            sub_z = (s16)(sub_z + BH_VEH_NAV_TILE_OFFSET);
        } else if (veh->nav_dir_44 == BH_VEH_NAV_DIR_WEST_BIT) {
            sub_z = (s16)(sub_z - BH_VEH_NAV_TILE_OFFSET);
        }

        veh->tile_x_47 = tile_x;
        veh->tile_z_48 = tile_z;
        veh->nav_dir_44 = chosen_dir;
        veh->target_x_40 = (s16)(((s32)tile_x << 8) + sub_x);
        veh->target_z_42 = (s16)(((s32)tile_z << 8) + sub_z);
    }

    target_heading = Core_Routine_035((f32)(veh->target_x_40 - veh->pos_x), (f32)(veh->target_z_42 - veh->pos_z));
    heading_diff = AlienHarvesters_080(target_heading, veh->yaw);
    abs_diff = (heading_diff < 0) ? (s16)(-heading_diff) : heading_diff;

    veh->speed_pct_45 = ((veh->nav_flags_46 >> 6) == 1U)
        ? BH_VEH_NAV_SPEED_FAST
        : BH_VEH_NAV_SPEED_NORMAL;

    if (abs_diff >= BH_VEH_NAV_ANG_DIFF_HIGH) {
        turn_step = BH_VEH_NAV_TURN_STEP_SHARP;
        veh->speed_pct_45 = BH_VEH_NAV_SPEED_SHARP;
    } else if (abs_diff < BH_VEH_NAV_ANG_DIFF_LOW) {
        turn_step = BH_VEH_NAV_TURN_STEP_SMALL;
    } else if (abs_diff < BH_VEH_NAV_ANG_DIFF_MID) {
        turn_step = BH_VEH_NAV_TURN_STEP_MED;
        veh->speed_pct_45 = BH_VEH_NAV_SPEED_SLOW_20;
    } else {
        turn_step = BH_VEH_NAV_TURN_STEP_LARGE;
        veh->speed_pct_45 = BH_VEH_NAV_SPEED_SLOW_10;
    }

    if (abs_diff < BH_VEH_NAV_TURN_SNAP_THRESH) {
        veh->yaw = target_heading;
    }
    if (heading_diff > 0) {
        veh->yaw = (s16)(veh->yaw + turn_step);
    } else if (heading_diff < 0) {
        veh->yaw = (s16)(veh->yaw - turn_step);
    }

    target_speed = (s16)(((s32)veh_type->max_speed_40 * (s32)veh->speed_pct_45) / 100);
    if ((veh->flags_20 & BH_VEH_FLAG_HALF_SPEED) != 0U) {
        target_speed = (s16)(s32)((f64)target_speed * BH_VEH_BRAKE_DECEL_HALF);
    }

    if (target_speed < veh->speed_fixed_12) {
        AlienHarvesters_107(veh_words, -1.0f);
    }
    if (veh->speed_fixed_12 < target_speed) {
        AlienHarvesters_107(veh_words, 2.0f);
        if (veh->speed_pct_45 >= BH_VEH_NAV_BOOST_SPEED_PCT) {
            AlienHarvesters_107(veh_words, 1.0f);
        }
    }
}

void VehiclePhysics_046(s16 *veh_words, s32 hit_dx, s32 hit_dz, f32 torque_scale) {
    void *veh_raw = veh_words;
    BhVehEntity *veh = veh_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *veh_type = &veh_types[veh->type_id];
    u16 rel_angle = (u16)((Core_Routine_035((f32)hit_dx, (f32)hit_dz) - veh->yaw) & (s32)BH_VEH_ANGLE_U16_MASK);
    f32 tan_rel = (f32)(((f64)(f32)sins(rel_angle) / BH_VEH_TRIG_SCALE) /
                        ((f64)(f32)coss(rel_angle) / BH_VEH_TRIG_SCALE));
    f32 aspect_ratio = (f32)veh_type->half_width_36 / (f32)veh_type->wheelbase_34;
    f32 cos_pitch = (f32)((f64)(f32)coss((u16)veh->move_pitch_10) / BH_VEH_TRIG_SCALE);
    f32 vel_x = (f32)((cos_pitch * ((f64)(f32)coss((u16)veh->move_yaw_0E) / BH_VEH_TRIG_SCALE) * (f64)veh->speed_fixed_12) +
                      (f64)veh->vel_x);
    f32 vel_z = (f32)((cos_pitch * ((f64)(f32)sins((u16)veh->move_yaw_0E) / BH_VEH_TRIG_SCALE) * (f64)veh->speed_fixed_12) +
                      (f64)veh->vel_z);
    s16 slip_angle = AlienHarvesters_080(Core_Routine_035(vel_x, vel_z), veh->yaw);
    f32 yaw_impulse;

    if (tan_rel < 0.0f) {
        aspect_ratio = -aspect_ratio;
    }

    yaw_impulse = (aspect_ratio < tan_rel)
        ? (f32)((f64)slip_angle * ((f64)torque_scale * BH_VEH_BRAKE_DECEL_HALF))
        : (-(f32)((f64)slip_angle * ((f64)torque_scale * BH_VEH_BRAKE_DECEL_HALF)));

    veh->yaw_rate_22 = (s16)(s32)((f32)veh->yaw_rate_22 + yaw_impulse);
}

s32 VehiclePhysics_047(s16 *veh_a_words, s16 *veh_b_words, s32 hit_dx, s32 hit_dz) {
    void *veh_a_raw = veh_a_words;
    const BhVehEntity *veh_a = veh_a_raw;
    void *veh_b_raw = veh_b_words;
    const BhVehEntity *veh_b = veh_b_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *type_a = &veh_types[veh_a->type_id];
    const BhVehArchetype *type_b = &veh_types[veh_b->type_id];
    s16 dir_a;
    s16 dir_b;
    f32 spd_a;
    f32 spd_b;
    f32 rel_vx;
    f32 rel_vz;
    f32 rel_speed;
    f32 mass_ratio_a;
    s16 push_angle;

    switch (gBhState_0004) {
    case BH_VEH_ERA_1:
        if (veh_a->type_id == BH_VEH_TYPE_ID_11) {
            AlienHarvesters_139(veh_a_words, 0);
            return 0;
        }
        if (veh_b->type_id == BH_VEH_TYPE_ID_11) {
            AlienHarvesters_139(veh_b_words, 0);
            return 0;
        }
        break;

    case BH_VEH_ERA_4:
        if ((veh_a->type_id == BH_VEH_TYPE_ID_11) &&
            (veh_b->type_id != BH_VEH_TYPE_ID_12) &&
            (gArenaWork_0627 == 0)) {
            WeaponsAnd_046(veh_b_words, (s16)(veh_a->speed_fixed_12 * BH_VEH_COLLISION_DAMAGE_MULT), veh_a->pos_x, veh_a->pos_z);
        }
        break;

    default:
        break;
    }

    dir_a = AlienHarvesters_105(veh_a_words);
    dir_b = AlienHarvesters_105(veh_b_words);
    spd_a = BhVehState_GetHorizSpeed(veh_a_words);
    spd_b = BhVehState_GetHorizSpeed(veh_b_words);

    rel_vx = (f32)((((f64)(f32)coss((u16)dir_a) / BH_VEH_TRIG_SCALE) * (f64)spd_a) -
                   (((f64)(f32)coss((u16)dir_b) / BH_VEH_TRIG_SCALE) * (f64)spd_b));
    rel_vz = (f32)((((f64)(f32)sins((u16)dir_a) / BH_VEH_TRIG_SCALE) * (f64)spd_a) -
                   (((f64)(f32)sins((u16)dir_b) / BH_VEH_TRIG_SCALE) * (f64)spd_b));
    rel_speed = sqrtf((rel_vx * rel_vx) + (rel_vz * rel_vz));
    mass_ratio_a = (f32)type_a->mass_32 / (f32)((u32)type_a->mass_32 + (u32)type_b->mass_32);

    if ((type_a->hull_class_16 == BH_VEH_HULL_CLASS_RIGID) ||
        (type_b->hull_class_16 == BH_VEH_HULL_CLASS_RIGID)) {
        push_angle = Core_Routine_035((f32)(veh_b->pos_x - veh_a->pos_x), (f32)(veh_b->pos_z - veh_a->pos_z));
        VehiclePhysics_035(veh_a_words, (u16)push_angle, 0, (f32)(-((f64)((1.0f - mass_ratio_a) * rel_speed) * BH_VEH_COLLISION_IMPULSE_SCALE)));
        VehiclePhysics_035(veh_b_words, (u16)push_angle, 0, (f32)((f64)(rel_speed * mass_ratio_a) * BH_VEH_COLLISION_IMPULSE_SCALE));
    } else {
        f32 inv_a = 1.0f - mass_ratio_a;
        f32 torque = (f32)((f64)rel_speed * BH_VEH_COLLISION_TORQUE_SCALE);

        push_angle = Core_Routine_035(rel_vx, rel_vz);
        VehiclePhysics_035(veh_a_words, (u16)push_angle, 0, (f32)(-((f64)(inv_a * rel_speed) * BH_VEH_COLLISION_IMPULSE_SCALE)));
        VehiclePhysics_035(veh_b_words, (u16)push_angle, 0, (f32)((f64)(rel_speed * mass_ratio_a) * BH_VEH_COLLISION_IMPULSE_SCALE));
        VehiclePhysics_046(veh_a_words, hit_dx, hit_dz, inv_a * torque * BH_VEH_COLLISION_SLIP_SCALE);
        VehiclePhysics_046(
            veh_b_words,
            (veh_a->pos_x + hit_dx) - veh_b->pos_x,
            (veh_a->pos_z + hit_dz) - veh_b->pos_z,
            torque * mass_ratio_a * BH_VEH_COLLISION_SLIP_SCALE
        );
    }

    return 1;
}

void VehiclePhysics_048(s16 *veh_words) {
    void *veh_raw = veh_words;
    const BhVehEntity *veh = veh_raw;
    const BhVehArchetype *veh_types = BhVehState_GetArchetypes();
    const BhVehArchetype *veh_type = &veh_types[veh->type_id];
    void *specs_raw = &gGameData_0270;
    const BhVehFlightSpec *specs = specs_raw;
    const BhVehFlightSpec *spec = &specs[veh_type->flight_spec_55];

    if ((veh_type->flags_4C & BH_VEH_TYPE_FLAG_AIRCRAFT) != 0U) {
        s16 slope_pitch = BhVehState_QuerySlopePitch(veh_words, veh->yaw, (s32)veh_type->half_width_36);
        s16 pitch = veh->pitch_0A;
        s16 pitch_limit = spec->pitch_limit_08;

        if (pitch_limit < (s16)(pitch - slope_pitch)) {
            void *veh_s32_raw = veh_words;
            s32 *veh_s32 = veh_s32_raw;

            WeaponsAnd_052(veh_s32, (s16)((s32)((pitch - slope_pitch) - pitch_limit) >> 2));
        }

        if ((gBhState_0004 == BH_VEH_ERA_4) && (veh->type_id == BH_VEH_TYPE_ID_E)) {
            AlienHarvesters_136(veh_words);
        }
    }
}
