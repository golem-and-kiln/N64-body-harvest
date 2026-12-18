/* Weapon firing, hitscan/projectile spawning, beam tracers, projectile tick updates, and dynamic hitbox slots. */
#include "game_api.h"
#include "player/weapons_and_projectiles_handlers.h"

STATIC_ASSERT(sizeof(BhWhGfxCmd) == 0x08, "BhWhGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWhVtx) == 0x10, "BhWhVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhWhActor) == 0x50, "BhWhActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWhVehicleSlot) == 0x5C, "BhWhVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWhVehicleType) == 0x70, "BhWhVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWhActorType) == 0x68, "BhWhActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWhWeakspotDef) == 0x0C, "BhWhWeakspotDef must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhWhWeaponDef) == 0x18, "BhWhWeaponDef must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWhBuildingSlot) == 0x18, "BhWhBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWhRaycastHit) == 0x14, "BhWhRaycastHit must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhWhProjectile) == 0x30, "BhWhProjectile must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWhTrailSlot) == 0x24, "BhWhTrailSlot must be 0x24 bytes");
STATIC_ASSERT(sizeof(BhWhCooldownSlot) == 0x08, "BhWhCooldownSlot must be 8 bytes");
STATIC_ASSERT(sizeof(BhWhHitboxSlot) == 0x30, "BhWhHitboxSlot must be 0x30 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhWh_AddrToPtr(u32 addr) {
    BhWhAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into its 32-bit guest virtual address without casts. */
static u32 BhWh_PtrToAddr(const void *ptr) {
    BhWhAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Looks up a vehicle or actor's BhWhVehicleType descriptor via AlienHarvesters_101's binary ABI. */
static BhWhVehicleType *BhWh_LookupVehType(s16 *actor_words) {
    void *fn_raw = AlienHarvesters_101;
    BhWhLookupVehTypeFn lookup_fn = fn_raw;

    return lookup_fn(actor_words);
}

/* Spawns a projectile or explosion carrier via WeaponsAnd_048's true binary ABI. */
static BhWhProjectile *BhWh_SpawnProj(
    s16 *base_pos,
    const BhWhWeaponDef *weapon_def,
    s16 off_x,
    s16 off_y,
    s16 off_z,
    f32 vel_x,
    f32 vel_y,
    f32 vel_z
) {
    void *fn_raw = WeaponsAnd_048;
    BhWhSpawnProjFn spawn_fn = fn_raw;
    void *proj_raw = spawn_fn(base_pos, weapon_def, off_x, off_y, off_z, vel_x, vel_y, vel_z);

    return proj_raw;
}

/* Appends one 8-byte display list command to gBhState_0266. */
static void BhWh_EmitTracerGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhWh_AddrToPtr((u32)gBhState_0266);
    BhWhGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhWhGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Appends one 16-byte N64 vertex record to gBhState_0040. */
static void BhWh_EmitTracerVtx(s16 x, s16 y, s16 z, u8 r, u8 g, u8 b, u8 a) {
    void *vtx_raw = BhWh_AddrToPtr(gBhState_0040);
    BhWhVtx *vtx = vtx_raw;

    gBhState_0040 += (u32)sizeof(BhWhVtx);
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

/* Copies the active raycast hit result from gArenaWork_0726 into gArenaWork_0582. */
static void BhWh_CopyHitResult(void) {
    void *src_raw = &gArenaWork_0726;
    const BhWhRaycastHit *src = src_raw;
    void *dst_raw = &gArenaWork_0582;
    BhWhRaycastHit *dst = dst_raw;

    *dst = *src;
}

/* Sign-extends a 32-bit signed coordinate into a (hi, lo) pair and checks segment proximity via WeaponsAnd_064. */
static s32 BhWh_CheckSegmentHit(s32 ax, s32 ay, s32 bx, s32 by, s32 tx, s32 ty) {
    return WeaponsAnd_064(
        (ax < 0) ? -1 : 0, (u32)ax,
        (ay < 0) ? -1 : 0, (u32)ay,
        (bx < 0) ? -1 : 0, (u32)bx,
        (by < 0) ? -1 : 0, (u32)by,
        (tx < 0) ? -1 : 0, (u32)tx,
        (ty < 0) ? -1 : 0, (u32)ty
    );
}

/* Emits beam/muzzle particles and special impact effects for hitscan weapons in WeaponsAnd_075. */
static void BhWh_ComputeHitImpactEffects(
    s16 *actor_words,
    const BhWhWeaponDef *weapon,
    s16 weapon_id,
    s16 muzzle_x,
    s16 muzzle_y,
    s16 muzzle_z,
    const BhWhRaycastHit *hit
) {
    u32 wflags = weapon->flags_08 >> 8;

    if ((wflags & BH_WH_WPN_FLAG_BEAM_EFFECT) != 0U) {
        if ((weapon_id != BH_WH_PROJ_HOMING_2B) && (weapon_id != BH_WH_PROJ_FLARE_4F)) {
            s32 dx = (s32)hit->hit_x - (s32)muzzle_x;
            s32 dz = (s32)hit->hit_z - (s32)muzzle_z;
            s32 dist_sq = (dx * dx) + (dz * dz);
            f32 dir_x = 0.0f;
            f32 dir_z = 0.0f;

            if (dist_sq != 0) {
                s32 dist_i = (s32)sqrtf((f32)dist_sq);

                if (dist_i != 0) {
                    f32 dist_f = (f32)dist_i;

                    dir_x = (f32)dx / dist_f;
                    dir_z = (f32)dz / dist_f;
                }
            }

            if ((weapon_id == BH_WH_PROJ_BEAM_ORANGE_A) || (weapon_id == BH_WH_PROJ_BEAM_ORANGE_B)) {
                HudAnd_011(
                    muzzle_x, muzzle_y, muzzle_z,
                    (s8)(s32)(dir_x * BH_WH_BEAM_DIR_SCALE), 0x7F, (s8)(s32)(dir_z * BH_WH_BEAM_DIR_SCALE),
                    0x28U, 0xA0U, 0x0AU, 6U, 0xFFU, 0x73U, 0x96U
                );
                DestructiblesAnd_028(muzzle_x, muzzle_y, muzzle_z, 0x28, 0x0A, 8, 0x1EU, 0x64U, 0xC8U, 0x50U, 0x64U);
            }
            if ((weapon_id == BH_WH_PROJ_BEAM_YELLOW_A) || (weapon_id == BH_WH_PROJ_BEAM_YELLOW_B)) {
                HudAnd_011(
                    muzzle_x, muzzle_y, muzzle_z,
                    (s8)(s32)(dir_x * BH_WH_BEAM_DIR_SCALE), 0x7F, (s8)(s32)(dir_z * BH_WH_BEAM_DIR_SCALE),
                    0x28U, 0xA0U, 0x0AU, 6U, 0xFFU, 0xFFU, 0x96U
                );
                DestructiblesAnd_028(muzzle_x, muzzle_y, muzzle_z, 0x28, 0x0A, 8, 0x1EU, 0x64U, 0xFFU, 0xFFU, 0x96U);
            }
        }

        if ((weapon_id == BH_WH_PROJ_BEAM_ORANGE_A) || (weapon_id == BH_WH_PROJ_BEAM_ORANGE_B)) {
            DestructiblesAnd_074(muzzle_x, muzzle_y, muzzle_z, hit->hit_x, hit->hit_y, hit->hit_z, 1U);
        } else if ((weapon_id == BH_WH_PROJ_BEAM_YELLOW_A) || (weapon_id == BH_WH_PROJ_BEAM_YELLOW_B)) {
            DestructiblesAnd_074(muzzle_x, muzzle_y, muzzle_z, hit->hit_x, hit->hit_y, hit->hit_z, 2U);
        } else if (weapon_id == BH_WH_PROJ_HOMING_2B) {
            DestructiblesAnd_075(actor_words, (s16)(weapon->aux_param_15 + 1U));
        } else if (weapon_id == BH_WH_PROJ_FLARE_4F) {
            DestructiblesAnd_028(muzzle_x, muzzle_y, muzzle_z, 0x1E, 0x0A, 0, 0x0FU, 0x3CU, 0xFFU, 0xFFU, 0U);
            DestructiblesAnd_074(muzzle_x, muzzle_y, muzzle_z, hit->hit_x, hit->hit_y, hit->hit_z, 4U);
        } else if (weapon_id == BH_WH_PROJ_BEAM_RED_62) {
            DestructiblesAnd_074(muzzle_x, muzzle_y, muzzle_z, hit->hit_x, hit->hit_y, hit->hit_z, 0U);
        }
    } else if ((wflags & BH_WH_WPN_FLAG_SPECIAL_BEAM) != 0U) {
        HudAnd_078(muzzle_x, muzzle_y, muzzle_z, hit->hit_x, hit->hit_y, hit->hit_z, 3);
    } else if (((wflags & BH_WH_WPN_FLAG_HITSCAN_MASK) != 0U) &&
               (weapon_id != BH_WH_PROJ_SUN_LASER_67) &&
               ((Core_Routine_037() % 4) != 0)) {
        WeaponsAnd_073((s32)muzzle_x, (s32)muzzle_y, (s32)muzzle_z, (s32)hit->hit_x, (s32)hit->hit_y, (s32)hit->hit_z);
    }
}

/* Resolves hitscan impact damage, SFX, and explosion effects in WeaponsAnd_075. */
static void BhWh_DispatchHitscanImpact(
    s16 *actor_words,
    const BhWhWeaponDef *weapon,
    s16 weapon_id,
    s32 muzzle_x,
    s32 muzzle_y,
    s32 muzzle_z
) {
    void *hit_raw = &gArenaWork_0726;
    const BhWhRaycastHit *hit = hit_raw;
    void *weapons_raw = &gGameData_0348;
    const BhWhWeaponDef *weapons = weapons_raw;
    void *buildings_raw = &gBhState_0015;
    const BhWhBuildingSlot *buildings = buildings_raw;
    void *actor_types_raw = &gArenaWork_0010;
    const BhWhActorType *actor_types = actor_types_raw;
    void *weakspots_raw = &gGameData_0365;
    const BhWhWeakspotDef *weakspots = weakspots_raw;
    void *mutable_weapon_raw = BhWh_AddrToPtr(BhWh_PtrToAddr(weapon));
    s16 *mutable_weapon_words = mutable_weapon_raw;
    s16 muzzle_sx = (s16)muzzle_x;
    s16 muzzle_sy = (s16)muzzle_y;
    s16 muzzle_sz = (s16)muzzle_z;
    u32 wflags;
    s32 effect_kind = 0;
    s32 dx;
    s32 dz;
    s16 impact_yaw;
    s16 impact_pitch;
    s16 base_damage;
    s32 scaled_damage;

    BhWh_ComputeHitImpactEffects(actor_words, weapon, weapon_id, muzzle_sx, muzzle_sy, muzzle_sz, hit);

    if (hit->hit_kind == BH_WH_HIT_NONE) {
        return;
    }

    wflags = weapon->flags_08 >> 8;
    if ((wflags & BH_WH_WPN_FLAG_HITSCAN_B) != 0U) {
        effect_kind = 7;
    }
    if ((wflags & BH_WH_WPN_FLAG_BEAM_EFFECT) != 0U) {
        effect_kind = 0x0E;
    }

    dx = muzzle_x - (s32)hit->hit_x;
    dz = muzzle_z - (s32)hit->hit_z;
    impact_yaw = (s16)(Core_Routine_035((f32)dx, (f32)dz) + BH_WH_ANGLE_HALF_TURN);
    base_damage = weapon->damage_02;
    impact_pitch = (s16)(Core_Routine_035((f32)(muzzle_y - (s32)hit->hit_y), sqrtf((f32)((dx * dx) + (dz * dz)))) - BH_WH_ANGLE_QUARTER_TURN);
    scaled_damage = (s32)base_damage;

    switch (hit->hit_kind) {
    case BH_WH_HIT_WALL:
        effect_kind += 1;
        if ((wflags & BH_WH_WPN_FLAG_PLAY_HIT_SFX) != 0U) {
            WaveAnd_056(NULL, 0xD4, hit->hit_x, hit->hit_y, hit->hit_z);
        }
        break;
    case BH_WH_HIT_BUILDING: {
        s16 building_idx = (s16)(hit->hit_entity_addr & 0xFFFFU);

        effect_kind += 2;
        if ((VehiclePhysics_154((u8)building_idx, scaled_damage >> 7) != 0) &&
            (gArenaWork_0547 == BhWh_PtrToAddr(&buildings[building_idx]))) {
            gArenaWork_0252 = 8;
        }
        break;
    }
    case BH_WH_HIT_SHIELD_A:
    case BH_WH_HIT_SHIELD_B: {
        s16 shield_idx = (s16)(hit->hit_entity_addr & 0xFFFFU);

        effect_kind += 2;
        WaveAnd_004(shield_idx, mutable_weapon_words);
        break;
    }
    case BH_WH_HIT_PARTICLE: {
        void *target_raw = BhWh_AddrToPtr(hit->hit_entity_addr);
        s16 *target_words = target_raw;

        effect_kind += 2;
        if ((wflags & BH_WH_WPN_FLAG_PLAY_HIT_SFX) != 0U) {
            WaveAnd_056(NULL, 0xD3, hit->hit_x, hit->hit_y, hit->hit_z);
        }
        WorldGrid_014(target_words, weapon->damage_02);
        break;
    }
    case BH_WH_HIT_ACTOR: {
        void *target_raw = BhWh_AddrToPtr(hit->hit_entity_addr);
        s16 *target_words = target_raw;

        effect_kind += 3;
        if ((weapon != &weapons[BH_WH_WPN_IDX_SNIPER_70]) || (gBhState_0019 != hit->hit_entity_addr)) {
            WeaponsAnd_069(target_words, impact_yaw, impact_pitch, weapon->impact_force_06);
            WeaponsAnd_057(target_words, (s16)scaled_damage, hit->hit_x, hit->hit_z);
        }
        if ((wflags & BH_WH_WPN_FLAG_PLAY_HIT_SFX) != 0U) {
            WaveAnd_056(NULL, 0xD3, hit->hit_x, hit->hit_y, hit->hit_z);
        }
        break;
    }
    case BH_WH_HIT_WEAKSPOT: {
        void *target_raw = BhWh_AddrToPtr(hit->hit_entity_addr);
        BhWhActor *target_actor = target_raw;
        const BhWhActorType *atype = &actor_types[target_actor->type_id];

        scaled_damage = (scaled_damage * (s32)weakspots[atype->weakspot_idx].damage_scale) >> 8;
        target_actor->flags_20 |= BH_WH_ACTOR_FLAG_WEAKSPOT_HIT;
        /* fallthrough */
    }
    case BH_WH_HIT_VEHICLE: {
        void *target_raw = BhWh_AddrToPtr(hit->hit_entity_addr);
        s16 *target_words = target_raw;
        const BhWhActor *target_actor = target_raw;
        const BhWhActorType *atype = &actor_types[target_actor->type_id];

        if ((atype->flags_54 & BH_WH_ATYPE_FLAG_ARMORED) != 0U) {
            WaveAnd_056(NULL, 0xD3, hit->hit_x, hit->hit_y, hit->hit_z);
            effect_kind += 3;
        } else if (((gBhState_0004 == BH_WH_ERA_SIBERIA_OR_FIVE) ||
                    ((atype != &actor_types[BH_WH_ATYPE_IDX_TWO]) && (atype != &actor_types[BH_WH_ATYPE_IDX_ONE]))) &&
                   ((target_actor->flags_20 & BH_WH_ACTOR_FLAG_SHIELDED) == 0U) &&
                   (atype != &actor_types[BH_WH_ATYPE_IDX_EIGHTEEN])) {
            effect_kind += 6;
        } else {
            effect_kind = 0;
        }
        WeaponsAnd_057(target_words, (s16)scaled_damage, hit->hit_x, hit->hit_z);
        break;
    }
    case BH_WH_HIT_TERRAIN:
        effect_kind += 4;
        if (hit->surface_tag == 0xFFU) {
            effect_kind = 0x1F;
        } else {
            effect_kind += (s32)hit->surface_tag;
        }
        break;
    default:
        break;
    }

    if (weapon_id == BH_WH_PROJ_FLARE_4F) {
        HudAnd_001(hit->hit_x, hit->hit_y, hit->hit_z, 0x28U, 5U, 0xFFU, 0xEEU, 0U);
        return;
    }

    if (weapon_id == BH_WH_PROJ_SUN_LASER_67) {
        Vec3s fx_pos;
        u8 fx_rgb[3] = { 0xFFU, 0xFFU, 0xFFU };

        HudAnd_001(hit->hit_x, hit->hit_y, hit->hit_z, 0x78U, 5U, 0xFFU, 0xEEU, 0U);
        fx_pos.x = hit->hit_x;
        fx_pos.y = 0;
        fx_pos.z = hit->hit_z;
        TerrainCollision_112(&fx_pos.x, fx_rgb, 0x100, 0x258);
        return;
    }

    if (weapon == &weapons[BH_WH_WPN_IDX_OVERRIDE_16]) {
        HudAnd_001(hit->hit_x, hit->hit_y, hit->hit_z, 0x64U, 0x28U, 0xFFU, 0xEEU, 0U);
        effect_kind = 0x17;
    }
    if (weapon == &weapons[BH_WH_WPN_IDX_HEAVY_15]) {
        effect_kind = 0x1F;
        DestructiblesAnd_036(hit->hit_x, hit->hit_y, hit->hit_z, 0x64, 0U, NULL);
    }
    if (weapon == &weapons[BH_WH_WPN_IDX_HEAVY_90]) {
        effect_kind = 0x1D;
    }
    if (weapon == &weapons[BH_WH_WPN_IDX_SPECIAL_43]) {
        effect_kind = 0x0E;
    }
    if ((weapon == &weapons[BH_WH_WPN_IDX_EXPLOSIVE_56]) || (weapon == &weapons[BH_WH_WPN_IDX_EXPLOSIVE_112])) {
        effect_kind = 0x1E;
    }

    WeaponsAnd_054(hit->hit_x, hit->hit_y, hit->hit_z, (s32)weapon->damage_02, (s32)weapon->radius_04, NULL);
    if ((wflags & BH_WH_WPN_FLAG_SPECIAL_BEAM) != 0U) {
        HudAnd_070(hit->hit_x, hit->hit_y, hit->hit_z, 0xC8, 0x8CU, 0x8CU, 0xC8U);
    } else {
        DestructiblesAnd_054(hit->hit_x, hit->hit_y, hit->hit_z, effect_kind);
    }
}

/* Evaluates actor weakspot hit-segment checks in WeaponsAnd_080; returns updated damage. */
static s32 BhWh_CheckActorWeakspot(
    BhWhActor *actor,
    const BhWhActorType *atype,
    const BhWhProjectile *proj,
    s32 prev_x,
    s32 prev_y,
    s32 prev_z,
    s32 base_damage
) {
    void *weakspots_raw = &gGameData_0365;
    const BhWhWeakspotDef *weakspots = weakspots_raw;
    const BhWhWeakspotDef *wspot;
    void *actor_raw = actor;
    s16 *actor_words = actor_raw;
    s32 ws_x = 0;
    s32 ws_y = 0;
    s32 ws_z = 0;
    s32 cur_x;
    s32 cur_y;
    s32 cur_z;
    s32 radius_sq;
    s32 abs_dx;
    s32 abs_dz;
    s32 seg_dist;

    if (atype->weakspot_idx == BH_WH_NONE) {
        return base_damage;
    }

    wspot = &weakspots[atype->weakspot_idx];
    WeaponsAnd_070(actor_words, wspot->off_x, wspot->off_y, wspot->off_z, &ws_x, &ws_y, &ws_z);

    cur_x = (s32)proj->pos_x;
    cur_y = (s32)proj->pos_y;
    cur_z = (s32)proj->pos_z;
    radius_sq = (s32)wspot->radius * (s32)wspot->radius;

    if (BhWh_CheckSegmentHit(prev_x, prev_z, cur_x, cur_z, ws_x, ws_z) < radius_sq) {
        abs_dx = ABS(prev_x - cur_x);
        abs_dz = ABS(prev_z - cur_z);

        if (abs_dz < abs_dx) {
            seg_dist = BhWh_CheckSegmentHit(prev_x, prev_y, cur_x, cur_y, ws_x, ws_y);
        } else {
            seg_dist = BhWh_CheckSegmentHit(prev_z, prev_y, cur_z, cur_y, ws_z, ws_y);
        }

        if (seg_dist < radius_sq) {
            actor->flags_20 |= BH_WH_ACTOR_FLAG_WEAKSPOT_HIT;
            return (base_damage * (s32)wspot->damage_scale) >> 8;
        }
    }

    return base_damage;
}

/* Emits projectile impact visuals, audio, and shrapnel before releasing the projectile slot. */
static void BhWh_HandleProjectileImpactFx(const BhWhProjectile *proj, const BhWhWeaponDef *weapon, s16 terrain_y, s16 proj_idx) {
    s16 px = (s16)(s32)proj->pos_x;
    s16 py = (s16)(s32)proj->pos_y;
    s16 pz = (s16)(s32)proj->pos_z;
    s16 py_plus_5 = (s16)(s32)(proj->pos_y + 5.0f);
    s16 py_plus_10 = (s16)(s32)(proj->pos_y + 10.0f);

    WeaponsAnd_054(px, terrain_y, pz, (s32)weapon->damage_02, (s32)weapon->radius_04, NULL);
    if (((weapon->flags_08 >> 8) & BH_WH_WPN_FLAG_SKIP_IMPACT_FX) != 0U) {
        return;
    }

    switch (proj->weapon_id) {
    case BH_WH_PROJ_MORTAR_39:
        PlayerControl_018((s16)(px >> 8), (s16)(pz >> 8), 1);
        break;
    case BH_WH_PROJ_ENERGY_C:
    case BH_WH_PROJ_ENERGY_14:
        DestructiblesAnd_054(px, py, pz, 0x17);
        break;
    case BH_WH_PROJ_ENERGY_2A:
        DestructiblesAnd_054(px, py, pz, 0x16);
        break;
    case BH_WH_PROJ_BLAST_LARGE_19:
        DestructiblesAnd_036(px, py, pz, 0xC8, 0U, NULL);
        break;
    case BH_WH_PROJ_HIT_SPARK_12:
        DestructiblesAnd_054(px, py, pz, 0);
        break;
    case BH_WH_PROJ_PLASMA_54:
    case BH_WH_PROJ_PLASMA_55:
    case BH_WH_PROJ_PLASMA_56:
    case BH_WH_PROJ_PLASMA_57:
        DestructiblesAnd_054(px, py, pz, 0x0E);
        break;
    case BH_WH_PROJ_GREEN_SPORE_59: {
        s32 r0 = Core_Routine_037() & 0xFFFF;
        s32 r1 = Core_Routine_037() & 0xFFFF;
        s32 r2 = Core_Routine_037() & 0xFFFF;
        s32 r3 = Core_Routine_037() & 0xFFFF;
        s32 r4 = Core_Routine_037() & 0xFFFF;
        s32 r5 = Core_Routine_037() & 0xFFFF;

        HudAnd_033(
            px, py, pz,
            (s8)((r0 % 50) - 0x19), 0x3C, (s8)((r1 % 50) - 0x19),
            0x32U, 8U,
            (u8)((r2 % 8) + 0x14), (u8)((r3 % 35) + 0x9B),
            0U, (u8)((r4 % 16) + 0xB6),
            (u8)((r5 % 16) + 0x16), (u8)((Core_Routine_037() % 16) + 0xC0)
        );
        DestructiblesAnd_028(px, py, pz, 0x12C, -8, 1, 0x10U, 0xC0U, 0U, 0xBEU, 0x1EU);
        WaveAnd_056(NULL, 0xF4, px, py, pz);
        WaveAnd_056(NULL, 0xAD, px, py, pz);
        break;
    }
    case BH_WH_PROJ_BLAST_SMALL_15:
    case BH_WH_PROJ_BLAST_SMALL_16:
    case BH_WH_PROJ_BLAST_SMALL_17:
    case BH_WH_PROJ_BLAST_SMALL_18:
    case BH_WH_PROJ_FLAME_24:
    case BH_WH_PROJ_BLAST_SMALL_2E:
    case BH_WH_PROJ_BLAST_SMALL_31:
    case BH_WH_PROJ_BLAST_SMALL_34:
        DestructiblesAnd_034(px, py_plus_5, pz, 0x64U, 0U, NULL);
        break;
    case BH_WH_PROJ_BLAST_LARGE_25:
    case BH_WH_PROJ_BLAST_LARGE_26:
    case BH_WH_PROJ_BLAST_LARGE_27:
    case BH_WH_PROJ_BLAST_LARGE_28:
    case BH_WH_PROJ_BLAST_LARGE_29:
    case BH_WH_PROJ_BLAST_LARGE_2F:
    case BH_WH_PROJ_BLAST_LARGE_30:
    case BH_WH_PROJ_BLAST_LARGE_32:
    case BH_WH_PROJ_BLAST_LARGE_33:
    case BH_WH_PROJ_BLAST_LARGE_35:
        DestructiblesAnd_036(px, py_plus_5, pz, 0xC8, 0U, NULL);
        break;
    case BH_WH_PROJ_FLASH_WHITE_23:
    case BH_WH_PROJ_FLASH_WHITE_4A:
    case BH_WH_PROJ_FLASH_WHITE_HI:
        HudAnd_070(px, py_plus_10, pz, 0x2BC, 0xFFU, 0xFFU, 0xFFU);
        break;
    case BH_WH_PROJ_FLASH_RED_20:
        HudAnd_070(px, py_plus_10, pz, 0x1F4, 0xFFU, 0x96U, 0x96U);
        break;
    case BH_WH_PROJ_FLASH_GREEN_21:
        HudAnd_070(px, py_plus_10, pz, 0xC8, 0x96U, 0xFFU, 0x96U);
        break;
    case BH_WH_PROJ_FLASH_BLUE_22:
        HudAnd_070(px, py_plus_10, pz, 0x15E, 0x96U, 0x96U, 0xFFU);
        break;
    case BH_WH_PROJ_FLASH_PURPLE_5D:
        HudAnd_070(px, py_plus_10, pz, 0x96, 0xFFU, 0x96U, 0xFFU);
        break;
    case BH_WH_PROJ_ACID_A:
        DestructiblesAnd_034(px, py_plus_10, pz, 0x97U, 0U, NULL);
        break;
    case BH_WH_PROJ_SHELL_61:
    case BH_WH_PROJ_SHELL_6D:
        DestructiblesAnd_034(px, py_plus_5, pz, 0x96U, 0U, NULL);
        WaveAnd_059(0xE8, px, py_plus_10, pz);
        break;
    case BH_WH_PROJ_ACID_60:
        DestructiblesAnd_034(px, py_plus_5, pz, 0x97U, 0U, NULL);
        break;
    case BH_WH_PROJ_ACID_63:
        DestructiblesAnd_034(px, py_plus_5, pz, 0xBFU, 0U, NULL);
        break;
    case BH_WH_PROJ_FLASH_CYAN_5F:
        HudAnd_070(px, py_plus_10, pz, 0xAA, 0x32U, 0xC8U, 0xF5U);
        break;
    case BH_WH_PROJ_FLASH_ROSE_68:
        HudAnd_070(px, py_plus_10, pz, 0x320, 0xFFU, 0x64U, 0x78U);
        break;
    case BH_WH_PROJ_SHOCKWAVE_1D:
    case BH_WH_PROJ_SHOCKWAVE_1F:
        WeaponsAnd_049(px, py, pz, 0x50, 0x10, (proj->weapon_id == BH_WH_PROJ_SHOCKWAVE_1D) ? 0x14 : 0x1E);
        break;
    case BH_WH_PROJ_CLUSTER_66: {
        void *weapons_raw = &gGameData_0348;
        const BhWhWeaponDef *weapons = weapons_raw;
        s32 spawn_y = PlayerControl_012(px, pz) >> 8;
        Vec3s spawn_pos;
        s32 count;

        if ((f32)spawn_y < proj->pos_y) {
            spawn_y = (s32)proj->pos_y;
        }
        spawn_pos.x = px;
        spawn_pos.y = (s16)(spawn_y + 0x0A);
        spawn_pos.z = pz;

        for (count = 0; count < BH_WH_SHRAPNEL_COUNT; count++) {
            u16 rand_ang = (u16)(Core_Routine_037() & 0xFFFF);
            f32 vx = (f32)(((f64)(f32)coss(rand_ang) / BH_WH_TRIG_SCALE) * BH_WH_SHRAPNEL_SPEED);
            f32 vz = (f32)(((f64)(f32)sins(rand_ang) / BH_WH_TRIG_SCALE) * BH_WH_SHRAPNEL_SPEED);
            BhWhProjectile *frag = BhWh_SpawnProj(
                &spawn_pos.x, &weapons[BH_WH_WPN_IDX_SHRAPNEL_95], 0, 0, 0, vx, 0.0f, vz
            );

            if (frag != NULL) {
                frag->owner_addr = proj->owner_addr;
            }
        }
        break;
    }
    case BH_WH_PROJ_BLAST_MED_5B:
    case BH_WH_PROJ_BLAST_MED_5C:
    case BH_WH_PROJ_BLAST_MED_5E:
    case BH_WH_PROJ_BLAST_MED_6F:
        DestructiblesAnd_034(px, py_plus_10, pz, 0x96U, 0U, NULL);
        break;
    case BH_WH_PROJ_SHELL_64:
    case BH_WH_PROJ_SPREAD_ALT_6A:
        DestructiblesAnd_034(px, py_plus_10, pz, 0x32U, 0U, NULL);
        WaveAnd_059(0xE8, px, py_plus_10, pz);
        break;
    case BH_WH_PROJ_AMBER_SPORE_65: {
        s32 r0 = Core_Routine_037() & 0xFFFF;
        s32 r1 = Core_Routine_037() & 0xFFFF;
        s32 r2 = Core_Routine_037() & 0xFFFF;
        s32 r3 = Core_Routine_037() & 0xFFFF;
        s32 r4 = Core_Routine_037() & 0xFFFF;
        s32 r5 = Core_Routine_037() & 0xFFFF;

        HudAnd_033(
            px, py, pz,
            (s8)((r0 % 50) - 0x19), 0x3C, (s8)((r1 % 50) - 0x19),
            0x32U, 8U,
            (u8)((r2 % 8) + 0x14), (u8)((r3 % 35) + 0x9B),
            0xA0U, (u8)((r4 % 16) + 0xA0),
            (u8)((r5 % 16) + 0x16), (u8)((Core_Routine_037() % 16) + 0xC0)
        );
        DestructiblesAnd_028(px, py, pz, 0x12C, -8, 1, 0x10U, 0xC0U, 0xA0U, 0xA0U, 0x1EU);
        WaveAnd_056(NULL, 0xF4, px, py, pz);
        WaveAnd_056(NULL, 0xAD, px, py, pz);
        break;
    }
    default:
        break;
    }

    WeaponsAnd_050(proj_idx);
}

/* Advances projectile trail history rings and ticks active weapon cooldown timers. */
static void BhWh_UpdateTrailsAndCooldowns(void) {
    void *trail_tail_raw = &gArenaWork_0725;
    BhWhTrailSlot *trail = trail_tail_raw;
    void *cd_cur_raw = &gArenaWork_0733;
    BhWhCooldownSlot *cd_cur = cd_cur_raw;
    void *cd_end_raw = &gArenaWork_0734;
    const BhWhCooldownSlot *cd_end = cd_end_raw;
    s32 rem_trails;

    for (rem_trails = BH_WH_TRAIL_SLOT_COUNT; rem_trails != 0; rem_trails--) {
        if ((trail->life_and_flags & BH_WH_TRAIL_FLAG_ACTIVE) != 0U) {
            s32 hist_idx;

            for (hist_idx = BH_WH_TRAIL_HIST_LEN - 1; hist_idx >= 1; hist_idx--) {
                trail->pos_x[hist_idx] = trail->pos_x[hist_idx - 1];
                trail->pos_y[hist_idx] = trail->pos_y[hist_idx - 1];
                trail->pos_z[hist_idx] = trail->pos_z[hist_idx - 1];
            }

            if ((trail->life_and_flags & BH_WH_TRAIL_FLAG_FADING) != 0U) {
                u32 timer = (u32)trail->life_and_flags >> 2;

                trail->life_and_flags = (u16)(((timer - 1U) << 2) | (trail->life_and_flags & BH_WH_TRAIL_FLAG_MASK));
                if (timer == 0U) {
                    trail->life_and_flags = (u16)(trail->life_and_flags & ~BH_WH_TRAIL_FLAG_MASK);
                    gArenaWork_0730 -= 1;
                }
            } else {
                void *owner_raw = BhWh_AddrToPtr(trail->proj_addr);
                const BhWhProjectile *owner = owner_raw;

                trail->pos_x[0] = (s16)(s32)owner->pos_x;
                trail->pos_y[0] = (s16)(s32)owner->pos_y;
                trail->pos_z[0] = (s16)(s32)owner->pos_z;
            }
        }
        trail--;
    }

    do {
        if (cd_cur->timer_06 != 0) {
            cd_cur->timer_06 -= 1;
        }
        cd_cur++;
    } while (cd_cur != cd_end);
}

/* True binary implementation of WeaponsAnd_076 (fires weapon at a Vec3s target and binds target to proj->0x18). */
static void BhWh_FireAtTargetVec3sImpl(s16 *actor_words, s32 weapon_slot, const Vec3s *target_pos) {
    void *proj_raw = WeaponsAnd_074(actor_words, weapon_slot, (s32)target_pos->x, (s32)target_pos->y, (s32)target_pos->z);

    if (proj_raw != NULL) {
        BhWhProjectile *proj = proj_raw;

        proj->motion.homing.target_addr = BhWh_PtrToAddr(target_pos);
    }
}

/* True binary implementation of WeaponsAnd_077 (fires weapon at a Vec3s target and binds an explicit owner/target ptr). */
static void BhWh_FireAtTargetWithOwnerImpl(s16 *actor_words, s32 weapon_slot, const Vec3s *target_pos, void *owner_ptr) {
    void *proj_raw = WeaponsAnd_074(actor_words, weapon_slot, (s32)target_pos->x, (s32)target_pos->y, (s32)target_pos->z);

    if (proj_raw != NULL) {
        BhWhProjectile *proj = proj_raw;

        proj->motion.homing.target_addr = BhWh_PtrToAddr(owner_ptr);
    }
}

/* True binary implementation of WeaponsAnd_078 (fires at a recent target-trail point and locks player target). */
static void BhWh_FireAtTrailImpl(s16 *actor_words, s32 weapon_slot, s32 trail_offset) {
    void *trail_raw = &gArenaWork_0556;
    const Vec3s *trail_pts = trail_raw;
    void *stats_raw = BhWh_AddrToPtr(gBhState_0214);
    const BhWhPlayerStats *stats = stats_raw;
    s16 idx = (s16)(gArenaWork_0555 - (trail_offset & 0xFF));
    const Vec3s *pt;
    void *proj_raw;

    if (idx < 0) {
        idx = (s16)(idx + BH_WH_TRAIL_RING_LEN);
    }
    pt = &trail_pts[idx];
    proj_raw = WeaponsAnd_074(actor_words, weapon_slot, (s32)pt->x, (s32)pt->y, (s32)pt->z);
    if (proj_raw != NULL) {
        BhWhProjectile *proj = proj_raw;

        proj->motion.homing.target_addr = stats->lock_target_addr;
    }
}

/* True binary implementation of WeaponsAnd_084 (allocates or updates a 0x30-byte world hitbox slot). */
static s32 BhWh_RegisterHitboxImpl(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_y,
    s16 half_z,
    void (*on_hit)(s16, s16),
    void (*on_tick)(s32, s16)
) {
    void *slots_raw = &gArenaWork_0738;
    BhWhHitboxSlot *slots = slots_raw;
    BhWhHitboxSlot *slot;
    void *on_hit_raw = on_hit;
    void *on_tick_raw = on_tick;
    s32 slot_idx = WeaponsAnd_083(kind, hitbox_id);
    s16 abs_hx = (half_x < 0) ? (s16)(-half_x) : half_x;
    s16 abs_hy = (half_y < 0) ? (s16)(-half_y) : half_y;
    s16 abs_hz = (half_z < 0) ? (s16)(-half_z) : half_z;

    if (slot_idx == BH_WH_NONE) {
        slot_idx = WeaponsAnd_081();
    }

    slot = &slots[slot_idx];
    slot->pos_x_fixed = (s32)pos_x << 16;
    slot->pos_y_fixed = (s32)pos_y << 16;
    slot->pos_z_fixed = (s32)pos_z << 16;
    slot->half_x = abs_hx;
    slot->half_y = abs_hy;
    slot->half_z = abs_hz;
    slot->vel_x = vel_x;
    slot->vel_y = vel_y;
    slot->vel_z = vel_z;
    slot->on_hit_addr = BhWh_PtrToAddr(on_hit_raw);
    slot->on_tick_addr = BhWh_PtrToAddr(on_tick_raw);
    slot->kind = kind;
    slot->hitbox_id = hitbox_id;
    return slot_idx;
}

void WeaponsAnd_073(s32 start_x, s32 start_y, s32 start_z, s32 end_x, s32 end_y, s32 end_z) {
    s32 half_dx = (end_x - start_x) >> 1;
    s32 half_dy = (end_y - start_y) >> 1;
    s32 half_dz = (end_z - start_z) >> 1;
    f32 length = sqrtf((f32)((half_dx * half_dx) + (half_dy * half_dy) + (half_dz * half_dz))) * 2.0f;

    if (length != 0.0f) {
        f32 dir_x = (f32)half_dx / length;
        f32 dir_y = (f32)half_dy / length;
        f32 dir_z = (f32)half_dz / length;
        s32 start_trim_i = (s32)(((f32)(Core_Routine_037() % BH_WH_TRACER_RAND_PCT_MOD) * length) / BH_WH_TRACER_PCT_DIVISOR);
        f32 start_trim = (f32)start_trim_i;
        s32 seg_start_x = (s32)((f32)start_x + (dir_x * start_trim));
        s32 seg_start_y = (s32)((f32)start_y + (dir_y * start_trim));
        s32 seg_start_z = (s32)((f32)start_z + (dir_z * start_trim));
        s32 end_trim_i = (s32)(((f32)(Core_Routine_037() % BH_WH_TRACER_RAND_PCT_MOD) * length) / BH_WH_TRACER_PCT_DIVISOR);
        f32 end_trim = (f32)end_trim_i;
        s32 seg_end_x = (s32)((f32)end_x - (dir_x * end_trim));
        s32 seg_end_y = (s32)((f32)end_y - (dir_y * end_trim));
        s32 seg_end_z = (s32)((f32)end_z - (dir_z * end_trim));
        f32 mid_dist = (f32)(s32)((f64)((length - (f32)start_trim_i) - end_trim) * BH_WH_TRACER_MID_RATIO);
        u32 vtx_addr;

        BhWh_EmitTracerGfxCmd(BH_WH_GFX_SETOTHERMODE_L, BH_WH_GFX_RENDERMODE_TRACER);
        BhWh_EmitTracerGfxCmd(BH_WH_GFX_SETOTHERMODE_H, 0U);
        BhWh_EmitTracerGfxCmd(BH_WH_GFX_SETCOMBINE_TRACER_W0, BH_WH_GFX_SETCOMBINE_TRACER_W1);
        BhWh_EmitTracerGfxCmd(BH_WH_GFX_CLR_GEOM_MODE, BH_WH_GEOM_FOG);

        BhWh_EmitTracerVtx(
            (s16)seg_start_x, (s16)seg_start_y, (s16)seg_start_z,
            BH_WH_TRACER_START_R, BH_WH_TRACER_START_G, 0U, 0U
        );
        BhWh_EmitTracerVtx(
            (s16)(s32)((f32)seg_start_x + (dir_x * mid_dist)),
            (s16)(s32)((f32)seg_start_y + (dir_y * mid_dist)),
            (s16)(s32)((f32)seg_start_z + (dir_z * mid_dist)),
            BH_WH_TRACER_MID_R, BH_WH_TRACER_MID_G, 0U, BH_WH_TRACER_MID_A
        );
        BhWh_EmitTracerVtx(
            (s16)seg_end_x, (s16)seg_end_y, (s16)seg_end_z,
            BH_WH_TRACER_END_R, BH_WH_TRACER_END_G, 0U, 0U
        );

        vtx_addr = gBhState_0040 - (u32)(3U * sizeof(BhWhVtx));
        BhWh_EmitTracerGfxCmd(BH_WH_GFX_RDPPIPESYNC, 0U);
        BhWh_EmitTracerGfxCmd(BH_WH_GFX_VTX_TRACER_3, vtx_addr);
        BhWh_EmitTracerGfxCmd(BH_WH_GFX_LINE3D, BH_WH_LINE3D_0_TO_1);
        BhWh_EmitTracerGfxCmd(BH_WH_GFX_LINE3D, BH_WH_LINE3D_1_TO_2);
    }
}

void *WeaponsAnd_074(s16 *actor_words, s32 weapon_slot, s32 target_x, s32 target_y, s32 target_z) {
    void *actor_raw = actor_words;
    BhWhActor *actor = actor_raw;
    const BhWhVehicleType *veh_type = BhWh_LookupVehType(actor_words);
    void *weapons_raw = &gGameData_0348;
    const BhWhWeaponDef *weapons = weapons_raw;
    void *weapon_table_raw = &gGameData_0348;
    BhWhWeaponDef *mutable_weapons = weapon_table_raw;
    const BhWhWeaponDef *weapon_def;
    s16 weapon_id;
    s32 rumble_power;
    void *shot_proj;

    if ((actor->fire_cooldown > 0) && (gArenaWork_0564 == 0)) {
        return NULL;
    }

    weapon_id = (weapon_slot == 0) ? (s16)veh_type->weapon_slot_primary : (s16)veh_type->weapon_slot_alt;

    if ((BhWh_PtrToAddr(actor) == gBhState_0019) && (gArenaWork_0564 == 0)) {
        void *ammo_map_raw = &gBhState_0172;
        const u8 *ammo_map = ammo_map_raw;
        void *ammo_counts_raw = &gBhState_0175;
        s16 *ammo_counts = ammo_counts_raw;
        s16 *ammo_ptr = &ammo_counts[ammo_map[gBhState_0390]];
        s16 ammo = *ammo_ptr;

        if (ammo > 0) {
            *ammo_ptr = (s16)(ammo - 1);
        } else if (ammo != BH_WH_AMMO_INFINITE) {
            return NULL;
        }
    }

    weapon_def = &weapons[weapon_id];

    if (((weapon_id == BH_WH_PROJ_SPREAD_PRIMARY) || (weapon_id == BH_WH_PROJ_SPREAD_ALT_6A)) &&
        (gArenaWork_0564 == 0)) {
        s32 muzzle_x = 0;
        s32 muzzle_y = 0;
        s32 muzzle_z = 0;
        s32 dx;
        s32 dy;
        s32 dz;
        s16 spread_range;
        s32 pellet_count;
        u32 saved_flag;

        rumble_power = (s32)weapon_def->damage_02 * 4;
        WeaponsAnd_071(actor_words, weapon_slot, &muzzle_x, &muzzle_y, &muzzle_z);
        dx = target_x - muzzle_x;
        dy = target_y - muzzle_y;
        dz = target_z - muzzle_z;
        spread_range = (s16)((s32)sqrtf((f32)((dx * dx) + (dy * dy) + (dz * dz))) / 5);

        pellet_count = (weapon_def == &weapons[BH_WH_WPN_IDX_SPREAD_ALT])
                           ? BH_WH_SPREAD_RAYS_SMALL
                           : BH_WH_SPREAD_RAYS_LARGE;

        saved_flag = (mutable_weapons[BH_WH_WPN_IDX_SPREAD_ALT].flags_08 >> 8) & BH_WH_WPN_FLAG_PELLET_MASK;
        mutable_weapons[BH_WH_WPN_IDX_SPREAD_ALT].flags_08 ^= (saved_flag << 8);

        if (pellet_count != 0) {
            s32 half_xz = (s32)spread_range / 2;
            s32 half_y = (s32)spread_range / 4;
            s32 i;

            for (i = 0; i < pellet_count; i++) {
                s32 jx = (Core_Routine_037() % spread_range) - half_xz;
                s32 jy = (Core_Routine_037() % half_xz) - half_y;
                s32 jz = (Core_Routine_037() % spread_range) - half_xz;

                actor->fire_cooldown = 0;
                WeaponsAnd_075(actor_words, weapon_slot, target_x + jx, target_y + jy, target_z + jz);
            }
        }

        actor->fire_cooldown = 0;
        mutable_weapons[BH_WH_WPN_IDX_SPREAD_ALT].flags_08 |= (BH_WH_WPN_FLAG_PELLET_MASK << 8);
        shot_proj = WeaponsAnd_075(actor_words, weapon_slot, target_x, target_y, target_z);
    } else {
        rumble_power = (s32)weapon_def->damage_02;
        shot_proj = WeaponsAnd_075(actor_words, weapon_slot, target_x, target_y, target_z);
    }

    if ((gArenaWork_0564 == 0) && (BhWh_PtrToAddr(actor) == gBhState_0019)) {
        if (actor->type_id != 0U) {
            rumble_power = rumble_power / 2;
        }
        if (weapon_def == &weapons[BH_WH_WPN_IDX_ALPHA_CHAINGUN]) {
            s32 strength = (rumble_power * 3) / 4;
            s32 decay = rumble_power / 16;

            if (strength > BH_WH_RUMBLE_STRENGTH_MAX) {
                strength = BH_WH_RUMBLE_STRENGTH_MAX;
            }
            if (decay > BH_WH_RUMBLE_DECAY_CAP) {
                decay = BH_WH_RUMBLE_DECAY_CAP;
            }
            Core_Routine_005(strength & 0xFF, BH_WH_RUMBLE_HOLD_FRAMES, (BH_WH_RUMBLE_DECAY_BASE - decay) & 0xFF);
            osSyncPrintf("alpha chaingun\n");
        } else {
            s32 strength = rumble_power * 3;
            s32 decay = rumble_power / 4;

            if (strength > BH_WH_RUMBLE_STRENGTH_MAX) {
                strength = BH_WH_RUMBLE_STRENGTH_MAX;
            }
            if (decay > BH_WH_RUMBLE_DECAY_CAP) {
                decay = BH_WH_RUMBLE_DECAY_CAP;
            }
            Core_Routine_005(strength & 0xFF, BH_WH_RUMBLE_HOLD_FRAMES, (BH_WH_RUMBLE_DECAY_BASE - decay) & 0xFF);
        }
    }

    return shot_proj;
}

void *WeaponsAnd_075(s16 *actor_words, s32 weapon_slot, s32 target_x, s32 target_y, s32 target_z) {
    void *actor_raw = actor_words;
    BhWhActor *actor = actor_raw;
    const BhWhVehicleType *veh_type = BhWh_LookupVehType(actor_words);
    void *weapons_raw = &gGameData_0348;
    const BhWhWeaponDef *weapons = weapons_raw;
    void *hit_raw = &gArenaWork_0726;
    const BhWhRaycastHit *hit = hit_raw;
    s32 prev_state_flag = gBhState_0067;
    s16 weapon_id;
    const BhWhWeaponDef *weapon;
    s32 muzzle_x = 0;
    s32 muzzle_y = 0;
    s32 muzzle_z = 0;
    s16 off_x;
    s16 off_y;
    s16 off_z;
    u32 wflags;
    f32 dx_f;
    f32 dy_f;
    f32 dz_f;
    f32 dist_sq_f;
    f32 inv_dist;
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    BhWhProjectile *proj;

    if (gArenaWork_0564 != 0) {
        gArenaWork_0031 &= BH_WH_ARENA_FLAG_RAY_CLEAR_MASK;
    }

    weapon_id = (weapon_slot == 0) ? (s16)veh_type->weapon_slot_primary : (s16)veh_type->weapon_slot_alt;
    if ((gArenaWork_0564 == 0) && (actor->fire_cooldown > 0)) {
        return NULL;
    }

    if ((BhWh_PtrToAddr(actor) == gBhState_0019) && (gArenaWork_0291 != 0)) {
        weapon = &weapons[BH_WH_WPN_IDX_OVERRIDE_16];
    } else {
        weapon = &weapons[weapon_id];
    }

    if (weapon == &weapons[BH_WH_WPN_IDX_DEFAULT]) {
        return NULL;
    }

    WeaponsAnd_071(actor_words, weapon_slot, &muzzle_x, &muzzle_y, &muzzle_z);
    off_x = (s16)(muzzle_x - (s32)actor->pos_x);
    off_y = (s16)(muzzle_y - (s32)actor->pos_y);
    off_z = (s16)(muzzle_z - (s32)actor->pos_z);

    if (BhWh_PtrToAddr(actor) == gBhState_0019) {
        if ((muzzle_y < gArenaWork_0009) && (((weapon->flags_08 >> 8) & BH_WH_WPN_FLAG_ALLOW_UNDERWATER) == 0U)) {
            gArenaWork_0031 |= BH_WH_ARENA_FLAG_WATER_BLOCKED;
            return NULL;
        }
        gArenaWork_0031 &= ~BH_WH_ARENA_FLAG_WATER_BLOCKED;
    }

    if (gArenaWork_0564 == 0) {
        if (weapon_id == BH_WH_PROJ_MORTAR_39) {
            Vec3s mortar_pos;

            mortar_pos.x = (s16)target_x;
            mortar_pos.y = (s16)(target_y + 0x700);
            mortar_pos.z = (s16)target_z;
            proj = BhWh_SpawnProj(&mortar_pos.x, weapon, 0, 0, 0, 0.0f, 0.0f, 0.0f);
            if (proj != NULL) {
                proj->life_timer = 0x64;
            }
            return NULL;
        }

        actor->fire_cooldown = (s16)weapon->cooldown_14;
        if (BhWh_PtrToAddr(actor) == gBhState_0019) {
            u8 cd = weapon->cooldown_14;

            gArenaWork_0570 = ((s32)cd < BH_WH_PLAYER_COOLDOWN_CAP) ? (s16)cd : (s16)BH_WH_PLAYER_COOLDOWN_CAP;
        }

        if (GameLoop_003((s16)muzzle_x, (s16)muzzle_z) != 0) {
            s16 sfx_id = weapon->sfx_id_0C;

            if ((sfx_id != 0) && (sfx_id < BH_WH_SFX_LOCAL_MAX)) {
                WaveAnd_056(NULL, sfx_id, (s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z);
            }
        }
        if (weapon->sfx_id_0C >= BH_WH_SFX_LOCAL_MAX) {
            WaveAnd_056(
                BhWh_AddrToPtr(BhWh_PtrToAddr(weapon)),
                weapon->sfx_id_0C,
                (s16)muzzle_x,
                (s16)muzzle_y,
                (s16)muzzle_z
            );
        }
    }

    wflags = weapon->flags_08 >> 8;
    if ((wflags & BH_WH_WPN_FLAG_FIXED_RANGE) != 0U) {
        target_x = muzzle_x;
        target_y = 0;
        target_z = muzzle_z;
    } else {
        f32 range_scale;
        f32 ray_dist;

        dx_f = (f32)(target_x - muzzle_x);
        dy_f = (f32)(target_y - muzzle_y);
        dz_f = (f32)(target_z - muzzle_z);
        dist_sq_f = (dx_f * dx_f) + (dy_f * dy_f) + (dz_f * dz_f);
        if (dist_sq_f < BH_WH_RAY_DIST_MIN_SQ) {
            return NULL;
        }
        ray_dist = sqrtf(dist_sq_f);
        range_scale = (weapon->range_00 >= BH_WH_RAY_RANGE_CAP)
                          ? (BH_WH_RAY_RANGE_CAP_F / ray_dist)
                          : ((f32)weapon->range_00 / ray_dist);
        target_x = (s32)((f32)muzzle_x + (dx_f * range_scale));
        target_y = (s32)((f32)muzzle_y + (dy_f * range_scale));
        target_z = (s32)((f32)muzzle_z + (dz_f * range_scale));
        wflags = weapon->flags_08 >> 8;
    }

    if (((wflags & BH_WH_WPN_FLAG_HITSCAN_MASK) != 0U) && (weapon->spread_10 != 0) && (gArenaWork_0564 == 0)) {
        s16 jitter = weapon->spread_10;

        target_x = (target_x + (Core_Routine_037() % jitter)) - (jitter >> 1);
        target_y = (target_y + (Core_Routine_037() % jitter)) - (jitter >> 1);
        target_z = (target_z + (Core_Routine_037() % jitter)) - (jitter >> 1);
    }

    if ((BhWh_PtrToAddr(actor) == gBhState_0019) && (weapon == &weapons[BH_WH_WPN_IDX_MULTI_RAY_20])) {
        AlienHarvesters_003(actor_words);
    }

    if (gArenaWork_0564 == 0) {
        if (weapon_id == BH_WH_PROJ_PING_4B) {
            HudAnd_054((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 0x96);
            return NULL;
        }
        if ((weapon_id == BH_WH_PROJ_MELEE_PLAYER_6B) || (weapon_id == BH_WH_PROJ_MELEE_VEH_6E)) {
            WeaponsAnd_054(actor->pos_x, actor->pos_y, actor->pos_z, (s32)weapon->damage_02, (s32)weapon->radius_04, actor_words);
            if (weapon_id == BH_WH_PROJ_MELEE_PLAYER_6B) {
                HudAnd_141(actor->pos_x, actor->pos_y, actor->pos_z);
                return NULL;
            }
            {
                void *veh_base_raw = &gBhState_0011;
                const BhWhVehicleSlot *veh_base = veh_base_raw;
                void *veh_raw = actor_words;
                const BhWhVehicleSlot *veh = veh_raw;

                HudAnd_143((s32)(veh - veh_base));
            }
            return NULL;
        }

        wflags = weapon->flags_08 >> 8;
        if ((wflags & BH_WH_WPN_FLAG_SPARK_RING) != 0U) {
            HudAnd_090((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, hit->hit_x, hit->hit_y, hit->hit_z);
            WaveAnd_060((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 7);
        } else if ((weapon == &weapons[BH_WH_WPN_IDX_EXPLOSIVE_56]) || (weapon == &weapons[BH_WH_WPN_IDX_EXPLOSIVE_112])) {
            DestructiblesAnd_027((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 0x64U);
        } else if ((weapon == &weapons[BH_WH_WPN_IDX_LASER_93]) ||
                   (weapon == &weapons[BH_WH_WPN_IDX_LASER_32]) ||
                   (weapon == &weapons[BH_WH_WPN_IDX_LASER_33]) ||
                   (weapon == &weapons[BH_WH_WPN_IDX_LASER_34]) ||
                   (weapon == &weapons[BH_WH_WPN_IDX_LASER_35])) {
            DestructiblesAnd_027((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 0xC8U);
        } else if ((weapon == &weapons[BH_WH_WPN_IDX_SPARK_104]) || (weapon == &weapons[BH_WH_WPN_IDX_SPARK_102])) {
            DestructiblesAnd_027((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 0xFFU);
            DestructiblesAnd_028((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 0x46, 0x0A, 8, 0x1EU, 0x64U, 0xFFU, 0xFFU, 0xFFU);
        } else if (weapon_id == BH_WH_PROJ_SUN_LASER_67) {
            WeaponsAnd_060((s16)muzzle_x, muzzle_y, (s16)muzzle_z, target_x, target_y, target_z);
        } else if ((weapon_id == BH_WH_PROJ_BLAST_LARGE_2F) ||
                   (weapon_id == BH_WH_PROJ_BLAST_LARGE_30) ||
                   (weapon_id == BH_WH_PROJ_BLAST_LARGE_33)) {
            DestructiblesAnd_036((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 0x3C, 0U, NULL);
        } else if (weapon_id == BH_WH_PROJ_FLAME_24) {
            DestructiblesAnd_036((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 4, 0U, NULL);
        }

        wflags = weapon->flags_08 >> 8;
        if ((wflags & BH_WH_WPN_FLAG_SPAWN_MUZZLE_FX) != 0U) {
            WeaponsAnd_059((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z);
            wflags = weapon->flags_08 >> 8;
        }
        if ((wflags & BH_WH_WPN_FLAG_ON_FOOT_DUST) != 0U) {
            void *player_raw = BhWh_AddrToPtr(gBhState_0019);
            const BhWhActor *player = player_raw;

            if (player->type_id == 0U) {
                DestructiblesAnd_027((s16)muzzle_x, (s16)muzzle_y, (s16)muzzle_z, 0x32U);
            }
        }
    }

    wflags = weapon->flags_08 >> 8;
    if (((wflags & BH_WH_WPN_FLAG_HITSCAN_MASK) != 0U) ||
        ((gArenaWork_0564 != 0) && ((wflags & BH_WH_WPN_FLAG_MULTI_RAY_OR_GRAV) == 0U))) {
        WeaponsAnd_067(
            BhWh_AddrToPtr(BhWh_PtrToAddr(weapon)),
            actor_words,
            (s16)muzzle_x,
            (s16)muzzle_y,
            (s16)muzzle_z,
            target_x,
            target_y,
            target_z
        );
        if (gArenaWork_0564 != 0) {
            BhWh_CopyHitResult();
            return NULL;
        }

        BhWh_DispatchHitscanImpact(actor_words, weapon, weapon_id, muzzle_x, muzzle_y, muzzle_z);

        if ((prev_state_flag != 0) && (gBhState_0067 == 0)) {
            void *alert_raw = &gArenaWork_0539;
            Vec3s *alert_pos = alert_raw;

            gArenaWork_0541 = BhWh_PtrToAddr(&gArenaWork_0539);
            alert_pos->x = actor->pos_x;
            alert_pos->y = actor->pos_y;
            alert_pos->z = actor->pos_z;
        }
        return NULL;
    }

    dx_f = (f32)(target_x - muzzle_x);
    dy_f = (f32)(target_y - muzzle_y);
    dz_f = (f32)(target_z - muzzle_z);
    inv_dist = (f32)weapon->speed_13 / sqrtf((dx_f * dx_f) + (dz_f * dz_f) + (dy_f * dy_f));
    vel_x = dx_f * inv_dist;
    vel_y = dy_f * inv_dist;
    vel_z = dz_f * inv_dist;

    if (gArenaWork_0564 != 0) {
        proj = BhWh_SpawnProj(actor_words, &weapons[BH_WH_WPN_IDX_MULTI_RAY_20], off_x, off_y, off_z, vel_x, vel_y, vel_z);
    } else {
        proj = BhWh_SpawnProj(actor_words, weapon, off_x, off_y, off_z, vel_x, vel_y, vel_z);
    }

    if (proj == NULL) {
        return NULL;
    }

    if (((weapon->flags_08 >> 8) & BH_WH_WPN_FLAG_SPREAD_FAN) != 0U) {
        if (BhWh_PtrToAddr(actor) == gBhState_0019) {
            void *stats_raw = BhWh_AddrToPtr(gBhState_0214);
            const BhWhPlayerStats *stats = stats_raw;
            u16 rel_yaw = (u16)(actor->yaw_06 - stats->aim_yaw);
            s16 cos_yaw = coss(rel_yaw);
            s16 sin_yaw = sins(rel_yaw);
            s16 cos_pitch = coss((u16)(gArenaWork_0638 + BH_WH_ANGLE_PITCH_COS_OFFSET));
            s16 sin_pitch = sins((u16)(gArenaWork_0638 + BH_WH_ANGLE_PITCH_SIN_OFFSET));
            f64 speed_d = (f64)weapon->speed_13;

            proj->motion.linear.vel_x = (f32)(((f64)(f32)cos_pitch / BH_WH_TRIG_SCALE) * ((f64)(f32)cos_yaw / BH_WH_TRIG_SCALE) * speed_d);
            proj->motion.linear.vel_y = (f32)(((f64)(f32)sin_pitch / BH_WH_TRIG_SCALE) * speed_d);
            proj->motion.linear.vel_z = (f32)(((f64)(f32)cos_pitch / BH_WH_TRIG_SCALE) * ((f64)(f32)sin_yaw / BH_WH_TRIG_SCALE) * speed_d);
        } else {
            proj->motion.linear.vel_x = vel_x;
            proj->motion.linear.vel_z = vel_z;
            proj->motion.linear.vel_y = vel_y + (inv_dist * BH_WH_ALT_ARC_VEL_SCALE);
        }
    }

    if (gArenaWork_0564 != 0) {
        WeaponsAnd_072(proj, 0);
        BhWh_CopyHitResult();
        return NULL;
    }

    return (weapon->homing_turn_0E != 0) ? proj : NULL;
}

/* Matches void * signature in bh_prototypes.h; binary callers pass (actor_words, weapon_slot, target_pos). */
void WeaponsAnd_076(void *target_raw) {
    BhWh_FireAtTargetVec3sImpl(NULL, 0, target_raw);
}

/* Matches 2-arg signature in bh_prototypes.h; binary callers pass (actor_words, weapon_slot, target_pos, owner_ptr). */
void WeaponsAnd_077(s16 *actor_words, s32 weapon_slot) {
    Vec3s default_target = { 0, 0, 0 };

    BhWh_FireAtTargetWithOwnerImpl(actor_words, weapon_slot, &default_target, NULL);
}

/* Matches 1-arg signature in bh_prototypes.h; binary callers pass (actor_words, weapon_slot, trail_offset). */
void WeaponsAnd_078(s32 trail_offset) {
    BhWh_FireAtTrailImpl(NULL, 0, trail_offset);
}

s16 WeaponsAnd_079(void) {
    s16 idx = (s16)gArenaWork_0729;
    s16 ret = idx;

    while (idx != 0) {
        idx--;
        WeaponsAnd_050(idx);
        ret = idx;
    }
    return ret;
}

void WeaponsAnd_080(void) {
    void *projs_raw = &gArenaWork_0721;
    BhWhProjectile *projs = projs_raw;
    void *weapons_raw = &gGameData_0348;
    const BhWhWeaponDef *weapons = weapons_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWhVehicleType *vtypes = vtypes_raw;
    void *veh_list_raw = &gArenaWork_0535;
    const u8 *veh_indices = veh_list_raw;
    void *vehs_raw = &gBhState_0011;
    const BhWhVehicleSlot *vehicles = vehs_raw;
    void *actor_types_raw = &gArenaWork_0010;
    const BhWhActorType *actor_types = actor_types_raw;
    void *actors_raw = &gBhState_0007;
    BhWhActor *actors = actors_raw;
    void *hboxes_raw = &gArenaWork_0738;
    const BhWhHitboxSlot *hitboxes = hboxes_raw;
    s32 proj_idx;

    if (gArenaWork_0731 != 0) {
        gArenaWork_0731 -= 1;
    }

    VehiclePhysics_179(1);

    for (proj_idx = gArenaWork_0729 - 1; proj_idx >= 0; proj_idx--) {
        BhWhProjectile *proj = &projs[proj_idx];
        const BhWhWeaponDef *weapon = &weapons[proj->weapon_id];

        if (proj->life_timer != 0) {
            s32 prev_x = (s32)proj->pos_x;
            s32 prev_y = (s32)proj->pos_y;
            s32 prev_z = (s32)proj->pos_z;
            s32 alive = 1;
            s16 shielded_actor_idx = BH_WH_NONE;
            s16 max_turn = weapon->homing_turn_0E;
            s32 step_x;
            s32 step_y;
            s32 step_z;
            f32 step_fx;
            f32 step_fy;
            f32 step_fz;
            s16 terrain_y;
            s32 base_damage;
            s32 hitbox_idx;

            if ((proj->pos_y < (f32)gArenaWork_0009) && ((gBhState_0017 & 1U) == 0U)) {
                HudAnd_125((s16)prev_x, (s16)prev_y, (s16)prev_z);
            }

            if (max_turn != 0) {
                void *target_raw = BhWh_AddrToPtr(proj->motion.homing.target_addr);
                const BhWhActor *target = target_raw;
                s16 yaw_delta;
                s16 clamped_turn;
                f32 ramp;

                if ((f64)proj->ramp_scale < 1.0) {
                    proj->ramp_scale = (f32)((f64)proj->ramp_scale + 0.1);
                }

                yaw_delta = AlienHarvesters_080(
                    proj->motion.homing.yaw,
                    Core_Routine_035(proj->pos_x - (f32)target->pos_x, proj->pos_z - (f32)target->pos_z)
                );
                clamped_turn = yaw_delta;
                if (yaw_delta > max_turn) {
                    clamped_turn = max_turn;
                }
                if (clamped_turn < -max_turn) {
                    clamped_turn = (s16)(-max_turn);
                }
                proj->motion.homing.yaw = (s16)(proj->motion.homing.yaw + clamped_turn);

                if ((f64)proj->ramp_scale >= 1.0) {
                    s32 adx = Render_Routine_012((s16)(s32)(proj->pos_x - (f32)target->pos_x));
                    s32 adz = Render_Routine_012((s16)(s32)(proj->pos_z - (f32)target->pos_z));
                    s16 target_y = target->pos_y;
                    s16 ground_plus = (s16)((PlayerControl_012((s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z) >> 8) + 0x32);
                    s16 aim_y = (target_y < ground_plus) ? ground_plus : target_y;
                    f32 eta = (f32)(s32)sqrtf((f32)(adx + adz)) / (f32)proj->motion.homing.speed;

                    if (eta > 0.0f) {
                        f32 cur_vy = (f32)proj->motion.homing.vel_y;
                        f32 desired_vy = ((f32)aim_y - proj->pos_y) / eta;
                        f32 slew = (f32)weapon->pitch_slew_12;

                        if ((cur_vy + slew) <= desired_vy) {
                            proj->motion.homing.vel_y = (s16)(s32)(cur_vy + slew);
                        } else if (desired_vy <= (cur_vy - slew)) {
                            proj->motion.homing.vel_y = (s16)(s32)(cur_vy - slew);
                        } else {
                            proj->motion.homing.vel_y = (s16)(s32)desired_vy;
                        }
                    }
                }

                ramp = proj->ramp_scale;
                step_x = (s32)(((f64)(f32)coss((u16)proj->motion.homing.yaw) / BH_WH_TRIG_SCALE) *
                               (f64)proj->motion.homing.speed * (f64)ramp);
                step_y = (s32)((f32)proj->motion.homing.vel_y * ramp);
                step_z = (s32)(((f64)(f32)sins((u16)proj->motion.homing.yaw) / BH_WH_TRIG_SCALE) *
                               (f64)proj->motion.homing.speed * (f64)proj->ramp_scale);
            } else {
                f32 ramp;

                if ((f64)proj->ramp_scale < 1.0) {
                    proj->ramp_scale = (f32)((f64)proj->ramp_scale + 0.05);
                }
                ramp = proj->ramp_scale;
                step_x = (s32)(proj->motion.linear.vel_x * ramp);
                step_y = (s32)(proj->motion.linear.vel_y * ramp);
                step_z = (s32)(proj->motion.linear.vel_z * ramp);
            }

            proj->life_timer = (s16)(proj->life_timer - 1);
            step_fx = (f32)step_x;
            step_fy = (f32)step_y;
            step_fz = (f32)step_z;
            proj->pos_x += step_fx;
            proj->pos_y += step_fy;
            proj->pos_z += step_fz;

            if (proj->life_timer == 0) {
                alive = 0;
            }
            if (((weapon->flags_08 >> 8) & BH_WH_WPN_FLAG_MULTI_RAY_OR_GRAV) != 0U) {
                proj->motion.linear.vel_y -= BH_WH_GRAVITY_STEP_Y;
            }
            if (proj->motion.linear.vel_y > BH_WH_MAX_FALL_VEL_Y) {
                proj->motion.linear.vel_y = BH_WH_MAX_FALL_VEL_Y;
            }

            terrain_y = (s16)(PlayerControl_012((s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z) >> 8);
            if (proj->pos_y < (f32)terrain_y) {
                proj->pos_y = (f32)terrain_y;
                alive = 0;
                if (((proj->weapon_id == BH_WH_PROJ_SHOCKWAVE_1D) || (proj->weapon_id == BH_WH_PROJ_CRATER_1A)) &&
                    (gArenaWork_0564 == 0)) {
                    PlayerControl_018((s16)((s16)(s32)proj->pos_x >> 8), (s16)((s16)(s32)proj->pos_z >> 8), 1);
                    DestructiblesAnd_039((s16)(s32)proj->pos_x, (s16)(s32)proj->pos_y, (s16)(s32)proj->pos_z, 0xB4, 6U);
                }
            }

            if ((alive != 0) && (((weapon->flags_08 >> 8) & BH_WH_WPN_FLAG_ALLOW_UNDERWATER) == 0U) &&
                (proj->pos_y < (f32)gArenaWork_0009)) {
                alive = 0;
            }
            if ((alive != 0) && (((weapon->flags_08 >> 8) & BH_WH_WPN_FLAG_CLAMP_WATER_Y) != 0U) &&
                (proj->pos_y > (f32)gArenaWork_0009)) {
                proj->pos_y = (f32)gArenaWork_0009;
            }

            base_damage = (s32)weapon->damage_02;
            if (TerrainCollision_104((s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z, 0) != 0) {
                alive = 0;
            }

            if (alive != 0) {
                s32 veh_slot;

                for (veh_slot = gArenaWork_0543 - 1; (veh_slot >= 0) && (alive != 0); veh_slot--) {
                    const BhWhVehicleSlot *veh = &vehicles[veh_indices[veh_slot]];

                    if ((veh->flags_20 & BH_WH_VEH_FLAG_ACTIVE) != 0U) {
                        const BhWhVehicleType *vtype = &vtypes[veh->type_id];
                        s32 mdist = Render_Routine_012((s16)(s32)((f32)veh->pos_x - proj->pos_x)) +
                                    Render_Routine_012((s16)(s32)((f32)veh->pos_z - proj->pos_z));

                        if ((vtype->col_flags_16 & BH_WH_COL_SHAPE_MASK) == 0U) {
                            mdist += Render_Routine_012((s16)(s32)((f32)veh->pos_y - proj->pos_y));
                        }

                        if ((mdist < vtype->col_dist_limit) &&
                            (BhWh_PtrToAddr(veh) != proj->owner_addr) &&
                            (((vtype->col_flags_16 & BH_WH_COL_SHAPE_MASK) != BH_WH_COL_SHAPE_BOX_HEIGHT) ||
                             ((proj->pos_y >= (f32)veh->pos_y) &&
                              (proj->pos_y <= (f32)(veh->pos_y + vtype->col_height_38)) &&
                              (VehiclePhysics_074(BhWh_AddrToPtr(BhWh_PtrToAddr(veh))),
                               VehiclePhysics_076((s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z) != 0)))) {
                            s16 hit_yaw = (s16)(Core_Routine_035(step_fx, step_fz) + BH_WH_ANGLE_HALF_TURN);
                            s16 hit_pitch = (s16)(Core_Routine_035(step_fy, sqrtf((f32)((step_x * step_x) + (step_z * step_z)))) +
                                                  BH_WH_ANGLE_QUARTER_TURN);
                            void *veh_mut = BhWh_AddrToPtr(BhWh_PtrToAddr(veh));

                            alive = 0;
                            WeaponsAnd_069(veh_mut, hit_yaw, hit_pitch, weapon->impact_force_06);
                            WeaponsAnd_057(veh_mut, (s16)base_damage, (s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z);
                        }
                    }
                }
            }

            if (alive != 0) {
                hitbox_idx = WaveAnd_002((s16)(s32)proj->pos_x, (s16)(s32)proj->pos_y, (s16)(s32)proj->pos_z);
                if (hitbox_idx != BH_WH_NONE) {
                    if (hitboxes[hitbox_idx].kind != BH_WH_HITBOX_KIND_SHIELD_SKIP) {
                        osSyncPrintf("shoot force here\n");
                        WaveAnd_004((s16)hitbox_idx, BhWh_AddrToPtr(BhWh_PtrToAddr(weapon)));
                    }
                    if (hitboxes[hitbox_idx].kind != BH_WH_HITBOX_KIND_PASS_THROUGH) {
                        alive = 0;
                    }
                } else {
                    s16 bld_top_y = 0;
                    u8 bld_idx = WeaponsAnd_001((s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z, &bld_top_y);

                    if (bld_idx != 0xFFU) {
                        void *buildings_raw = &gBhState_0015;
                        const BhWhBuildingSlot *buildings = buildings_raw;
                        const BhWhBuildingSlot *bld = &buildings[bld_idx];

                        if (((s32)bld->pos_y < (s32)proj->pos_y) && ((s32)proj->pos_y < (s32)bld_top_y)) {
                            alive = 0;
                            if ((BhWh_PtrToAddr(bld) == gArenaWork_0547) &&
                                (VehiclePhysics_154(bld_idx, base_damage >> 7) != 0)) {
                                gArenaWork_0252 = 8;
                            }
                        }
                    }

                    if (alive != 0) {
                        s32 seg_x = (s32)proj->pos_x;
                        s32 seg_y = (s32)proj->pos_y;
                        s32 seg_z = (s32)proj->pos_z;
                        f32 hit_t = 0.0f;

                        if (WeaponsAnd_061((s16)prev_x, (s16)prev_y, (s16)prev_z, &seg_x, &seg_y, &seg_z, &hit_t) != NULL) {
                            alive = 0;
                            proj->pos_x = (f32)(prev_x + (s32)((f32)(seg_x - prev_x) * hit_t));
                            proj->pos_y = (f32)(prev_y + (s32)((f32)(seg_y - prev_y) * hit_t));
                            proj->pos_z = (f32)(prev_z + (s32)((f32)(seg_z - prev_z) * hit_t));
                        }
                    }
                }
            }

            if (alive != 0) {
                s32 actor_idx;
                void *owner_ptr = BhWh_AddrToPtr(proj->owner_addr);

                for (actor_idx = BH_WH_ACTOR_LAST_INDEX; (actor_idx >= 0) && (alive != 0); actor_idx--) {
                    BhWhActor *actor = &actors[actor_idx];
                    void *actor_words_raw = actor;
                    s16 *actor_words = actor_words_raw;

                    if ((actor_words != owner_ptr) &&
                        (WeaponsAnd_044(actor_words) != 0) &&
                        ((WeaponsAnd_043(owner_ptr) == 0) || (WeaponsAnd_043(actor_words) == 0))) {
                        const BhWhActorType *atype = &actor_types[actor->type_id];
                        s32 mdist = Render_Routine_012((s16)(s32)((f32)actor->pos_x - proj->pos_x)) +
                                    Render_Routine_012((s16)(s32)((f32)actor->pos_z - proj->pos_z));
                        s16 min_y;

                        if ((atype->col_flags_16 & BH_WH_COL_SHAPE_MASK) == 0U) {
                            mdist += Render_Routine_012((s16)(s32)((f32)actor->pos_y - proj->pos_y));
                        }
                        min_y = actor->pos_y;
                        if ((atype->col_flags_16 & BH_WH_COL_FLAG_OFFSET_Y) != 0U) {
                            min_y = (s16)(min_y - atype->col_height_38);
                        }

                        if ((mdist < atype->col_dist_limit) &&
                            ((f32)min_y < proj->pos_y) &&
                            (proj->pos_y < (f32)(actor->pos_y + atype->col_height_38))) {
                            if ((actor->type_id >= BH_WH_ACTOR_TYPE_SPECIAL_MIN) &&
                                (actor->type_id < BH_WH_ACTOR_TYPE_SPECIAL_MAX) &&
                                (((actor->flags_20 & BH_WH_ACTOR_FLAG_SHIELDED) != 0U) ||
                                 ((u32)gGameData_0012 == BhWh_PtrToAddr(actor)))) {
                                shielded_actor_idx = (s16)actor_idx;
                            } else {
                                alive = 0;
                                shielded_actor_idx = BH_WH_NONE;
                                base_damage = BhWh_CheckActorWeakspot(
                                    actor, atype, proj, prev_x, prev_y, prev_z, base_damage
                                );
                                WeaponsAnd_057(actor_words, (s16)base_damage, (s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z);
                            }
                        }
                    }
                }
            }

            if (shielded_actor_idx != BH_WH_NONE) {
                void *shield_words_raw = &actors[shielded_actor_idx];

                alive = 0;
                WeaponsAnd_057(shield_words_raw, 0, (s16)(s32)proj->pos_x, (s16)(s32)proj->pos_z);
            }

            if (alive == 0) {
                BhWh_HandleProjectileImpactFx(proj, weapon, terrain_y, (s16)proj_idx);
            }
        }
    }

    BhWh_UpdateTrailsAndCooldowns();
    VehiclePhysics_179(0);
}

s32 WeaponsAnd_081(void) {
    void *slots_raw = &gArenaWork_0738;
    BhWhHitboxSlot *slots = slots_raw;
    s32 best_idx = BH_WH_NONE;
    u32 best_time = 0xFFFFFFFFU;
    s32 i;

    for (i = BH_WH_HITBOX_SLOT_LAST; i >= 0; i--) {
        if (slots[i].timestamp < best_time) {
            best_time = slots[i].timestamp;
            best_idx = i;
        }
        if (slots[i].kind == 0U) {
            slots[i].timestamp = gBhState_0017;
            return i;
        }
    }

    if (best_idx >= 0) {
        slots[best_idx].timestamp = gBhState_0017;
    }
    return best_idx;
}

void WeaponsAnd_082(s32 slot_idx) {
    void *slots_raw = &gArenaWork_0738;
    BhWhHitboxSlot *slots = slots_raw;

    slots[slot_idx].timestamp = 0xFFFFFFFFU;
}

s32 WeaponsAnd_083(u8 kind, u16 hitbox_id) {
    void *slots_raw = &gArenaWork_0738;
    const BhWhHitboxSlot *slots = slots_raw;
    s32 i;

    for (i = BH_WH_HITBOX_SLOT_LAST; i >= 0; i--) {
        if ((kind == slots[i].kind) && (hitbox_id == slots[i].hitbox_id)) {
            return i;
        }
    }
    return BH_WH_NONE;
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass 13 args and read s32 slot index in $v0. */
void WeaponsAnd_084(void) {
    (void)BhWh_RegisterHitboxImpl(0U, 0U, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL);
}
