/* Projectile pool lifecycle, vehicle/actor/prop blast damage, and projectile/trail/spark rendering. */
#include "game_api.h"
#include "player/weapons_and_projectiles_update.h"

STATIC_ASSERT(sizeof(BhWaUpdVec3s) == 6, "BhWaUpdVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhWaUpdGfxCmd) == 8, "BhWaUpdGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWaUpdVtx) == 0x10, "BhWaUpdVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhWaUpdProjSlot) == 0x30, "BhWaUpdProjSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWaUpdOwnerSlot) == 0x24, "BhWaUpdOwnerSlot must be 0x24 bytes");
STATIC_ASSERT(sizeof(BhWaUpdWeaponEntry) == 0x18, "BhWaUpdWeaponEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWaUpdBeamColor) == 0x0B, "BhWaUpdBeamColor must be 0x0B bytes");
STATIC_ASSERT(sizeof(BhWaUpdLightColor) == 3, "BhWaUpdLightColor must be 3 bytes");
STATIC_ASSERT(sizeof(BhWaUpdVehicleSlot) == 0x5C, "BhWaUpdVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWaUpdVehicleType) == 0x70, "BhWaUpdVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWaUpdActorSlot) == 0x50, "BhWaUpdActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWaUpdActorTypeHeight) == 0x68, "BhWaUpdActorTypeHeight must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWaUpdBuildingSlot) == 0x18, "BhWaUpdBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWaUpdSparkSlot) == 8, "BhWaUpdSparkSlot must be 8 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *WeaponsAnd_ResolveGuestAddr(u32 addr) {
    BhWaUpdAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into its 32-bit guest/segment address without casts. */
static u32 WeaponsAnd_EncodeGuestAddr(const void *ptr) {
    BhWaUpdAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends an 8-byte F3DEX display list command to gBhState_0023. */
static void WeaponsAnd_EmitMainGfx(u32 w0, u32 w1) {
    void *cmd_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0023);
    BhWaUpdGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWaUpdGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Appends an 8-byte F3DEX display list command to gBhState_0266. */
static void WeaponsAnd_EmitAltGfx(u32 w0, u32 w1) {
    void *cmd_raw = WeaponsAnd_ResolveGuestAddr((u32)gBhState_0266);
    BhWaUpdGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhWaUpdGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Emits a 16-byte N64 vertex into gBhState_0040 and advances the vertex cursor. */
static void WeaponsAnd_EmitTrailVtx(s16 x, s16 y, s16 z, u8 r, u8 g, u8 b, u8 a) {
    void *vtx_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0040);
    BhWaUpdVtx *vtx = vtx_raw;

    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
    gBhState_0040 += (u32)sizeof(BhWaUpdVtx);
}

/* Invokes AlienHarvesters_141 with its real (player_stats, mode) ABI. */
static void WeaponsAnd_CallHarvester141(void *player_stats, s32 mode) {
    BhWaUpdFnBridge bridge;

    bridge.void_fn = AlienHarvesters_141;
    bridge.harvester141_fn(player_stats, mode);
}

/* Clamps a color channel offset into [0, 255] when flickering beam colors. */
static u8 WeaponsAnd_BoostColorChannel(u8 base, s32 delta) {
    s32 sum = (s32)base + delta;

    return (sum >= 0x100) ? (u8)0xFFU : (u8)(sum & BH_WA_UPD_BYTE_MASK);
}

/* Dispatches attached HUD/beam/trail rendering for a single active projectile. */
static void WeaponsAnd_RenderProjectileAttachment(const BhWaUpdProjSlot *slot, const BhWaUpdWeaponEntry *wpn) {
    s32 wpn_type = slot->weapon_type;
    s32 wpn_flags = wpn->flags_08 >> 8;
    s16 pos_x = (s16)(s32)slot->pos_x;
    s16 pos_y = (s16)(s32)slot->pos_y;
    s16 pos_z = (s16)(s32)slot->pos_z;

    if (((wpn_flags & BH_WA_UPD_WPN_FLAG_M89) != 0) || (wpn_type == BH_WA_UPD_WPN_BEAM_5D)) {
        PlayerControl_088(pos_x, pos_y, pos_z, slot->emitter_param);
    } else if ((wpn_flags & BH_WA_UPD_WPN_FLAG_HUD139) != 0) {
        HudAnd_137(pos_x, pos_y, pos_z, slot->fx_id);
    } else {
        switch ((BhWaUpdWeaponType)wpn_type) {
        case BH_WA_UPD_WPN_BEAM_5C:
            HudAnd_096(slot->fx_id, pos_x, pos_y, pos_z);
            break;
        case BH_WA_UPD_WPN_BEAM_5E:
        case BH_WA_UPD_WPN_BEAM_6F:
            HudAnd_101(slot->fx_id, pos_x, pos_y, pos_z);
            break;
        case BH_WA_UPD_WPN_BEAM_61:
            HudAnd_117(pos_x, pos_y, pos_z, slot->fx_id);
            break;
        case BH_WA_UPD_WPN_BEAM_60:
        case BH_WA_UPD_WPN_BEAM_63:
            HudAnd_122(pos_x, pos_y, pos_z, slot->fx_id);
            break;
        case BH_WA_UPD_WPN_BEAM_5F:
        case BH_WA_UPD_WPN_BEAM_66:
        case BH_WA_UPD_WPN_BEAM_68:
        case BH_WA_UPD_WPN_BEAM_6C:
            HudAnd_137(pos_x, pos_y, pos_z, slot->fx_id);
            break;
        default:
            break;
        }
    }

    if ((wpn_flags & BH_WA_UPD_WPN_FLAG_SMOKE) != 0) {
        if ((wpn_type == BH_WA_UPD_WPN_1D) || (wpn_type == BH_WA_UPD_WPN_2A) || (wpn_type == BH_WA_UPD_WPN_0C)) {
            if ((gBhState_0017 % 3U) == 0U) {
                PlayerControl_079(pos_x, pos_y, pos_z, slot->emitter_param, 2U);
            }
        } else if (wpn_type == BH_WA_UPD_WPN_SMOKE_ALT) {
            PlayerControl_079(pos_x, pos_y, pos_z, slot->emitter_param, 1U);
        } else {
            PlayerControl_079(pos_x, pos_y, pos_z, slot->emitter_param, 0U);
        }
    }
}

/* Emits a 4-vertex translucent beam ribbon quad into gBhState_0266. */
static void WeaponsAnd_RenderBeamRibbon(const BhWaUpdProjSlot *slot) {
    void *beams_raw = &gGameData_0291;
    const BhWaUpdBeamColor *beams = beams_raw;
    const BhWaUpdBeamColor *col = &beams[slot->weapon_type - BH_WA_UPD_BEAM_TABLE_BASE_ID];
    u8 tip_r = col->tip_r;
    u8 tip_g = col->tip_g;
    u8 tip_b = col->tip_b;
    u8 base_r = col->base_r;
    u8 base_g = col->base_g;
    u8 base_b = col->base_b;
    u8 base_a = col->base_a;
    u8 mid_a = col->mid_a;
    s16 sx = (s16)(s32)slot->pos_x;
    s16 sy = (s16)(s32)slot->pos_y;
    s16 sz = (s16)(s32)slot->pos_z;
    s16 ex = (s16)(s32)(slot->pos_x + slot->motion.vel.x);
    s16 ey = (s16)(s32)(slot->pos_y + slot->motion.vel.y);
    s16 ez = (s16)(s32)(slot->pos_z + slot->motion.vel.z);

    if ((gBhState_0017 & 1U) == 0U) {
        tip_r = WeaponsAnd_BoostColorChannel(tip_r, 0x96);
        tip_g = WeaponsAnd_BoostColorChannel(tip_g, 0x96);
        tip_b = WeaponsAnd_BoostColorChannel(tip_b, 0x96);
        base_r = WeaponsAnd_BoostColorChannel(base_r, 0x4B);
        base_g = WeaponsAnd_BoostColorChannel(base_g, 0x4B);
        base_b = WeaponsAnd_BoostColorChannel(base_b, 0x4B);
    }

    WeaponsAnd_EmitTrailVtx(sx, sy, sz, base_r, base_g, base_b, base_a);
    WeaponsAnd_EmitTrailVtx(ex, ey, ez, tip_r, tip_g, tip_b, 0xFFU);
    WeaponsAnd_EmitTrailVtx(sx, sy, sz, base_r, base_r, base_r, mid_a);
    WeaponsAnd_EmitTrailVtx(ex, ey, ez, base_r, base_g, base_b, base_a);

    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_RDPPIPESYNC, 0U);
    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_VTX_BEAM, gBhState_0040 - BH_WA_UPD_BEAM_VTX_BYTES);
    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_QUAD_LINE, BH_WA_UPD_GFX_QUAD_BEAM_A);
    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_QUAD_LINE, BH_WA_UPD_GFX_QUAD_BEAM_B);
}

void WeaponsAnd_049(s16 pos_x, s16 pos_y, s16 pos_z, s16 spread, s16 count, s16 weapon_type) {
    BhWaUpdVec3s spawn_pos;
    void *weapons_raw = &gGameData_0348;
    BhWaUpdWeaponEntry *weapons = weapons_raw;
    void *wpn_raw = &weapons[weapon_type];
    s16 *wpn_words = wpn_raw;
    s16 ground_y = (s16)(PlayerControl_012(pos_x, pos_z) >> 8);
    s32 remaining = (s32)count - 1;
    s16 half_spread;

    spawn_pos.x = pos_x;
    spawn_pos.z = pos_z;
    spawn_pos.y = (pos_y < ground_y) ? ground_y : pos_y;

    if (count == 0) {
        return;
    }

    half_spread = (s16)(spread >> 1);
    while (1) {
        s32 rnd_x = Core_Routine_037() & BH_WA_UPD_HALFWORD_MASK;
        s32 rnd_y = Core_Routine_037() & BH_WA_UPD_HALFWORD_MASK;
        s32 rnd_z = Core_Routine_037();
        f32 vel_x = (f32)((rnd_x % spread) - half_spread);
        f32 vel_y = (f32)(((rnd_y % spread) + spread) >> 2);
        f32 vel_z = (f32)((rnd_z % spread) - half_spread);

        WeaponsAnd_048(&spawn_pos.x, wpn_words, NULL, NULL, 0, vel_x, vel_y, vel_z);
        if (remaining == 0) {
            break;
        }
        remaining--;
    }
}

void WeaponsAnd_050(s16 proj_idx) {
    void *proj_raw = &gArenaWork_0721;
    BhWaUpdProjSlot *proj_list = proj_raw;
    void *owners_raw = &gArenaWork_0723;
    BhWaUpdOwnerSlot *owner_slots = owners_raw;
    void *weapons_raw = &gGameData_0348;
    const BhWaUpdWeaponEntry *weapons = weapons_raw;
    BhWaUpdProjSlot *slot;
    s32 wpn_type;

    if (gArenaWork_0729 == 0) {
        return;
    }

    slot = &proj_list[proj_idx];
    if (slot->owner_slot != BH_WA_UPD_OWNER_NONE) {
        owner_slots[slot->owner_slot].flags_1F |= 1U;
    }

    wpn_type = slot->weapon_type;
    if (gArenaWork_0564 == 0) {
        const BhWaUpdWeaponEntry *wpn = &weapons[wpn_type];
        s32 wpn_flags = wpn->flags_08 >> 8;

        if (((wpn_flags & BH_WA_UPD_WPN_FLAG_M89) != 0) || (wpn_type == BH_WA_UPD_WPN_BEAM_5D)) {
            PlayerControl_089((s8)slot->emitter_param, wpn_type);
            wpn_flags = wpn->flags_08 >> 8;
        }
        if ((wpn_flags & BH_WA_UPD_WPN_FLAG_HUD139) != 0) {
            HudAnd_139(slot->fx_id);
        }

        switch ((BhWaUpdWeaponType)wpn_type) {
        case BH_WA_UPD_WPN_BEAM_61:
            HudAnd_116(slot->fx_id);
            break;
        case BH_WA_UPD_WPN_BEAM_60:
        case BH_WA_UPD_WPN_BEAM_63:
            HudAnd_121(slot->fx_id);
            break;
        case BH_WA_UPD_WPN_BEAM_5C:
            HudAnd_095(slot->fx_id);
            break;
        case BH_WA_UPD_WPN_BEAM_5E:
        case BH_WA_UPD_WPN_BEAM_6F:
            HudAnd_100(slot->fx_id);
            break;
        case BH_WA_UPD_WPN_BEAM_5F:
        case BH_WA_UPD_WPN_BEAM_66:
        case BH_WA_UPD_WPN_BEAM_68:
            HudAnd_139(slot->fx_id);
            break;
        default:
            break;
        }
    }

    gArenaWork_0729--;
    *slot = proj_list[gArenaWork_0729];
    owner_slots[slot->owner_slot].proj_ptr_20 = WeaponsAnd_EncodeGuestAddr(slot);
}

void WeaponsAnd_051(s16 *veh_words) {
    void *veh_raw = veh_words;
    BhWaUpdVehicleSlot *veh = veh_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWaUpdVehicleType *vtypes = vtypes_raw;
    void *player_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0019);
    BhWaUpdVehicleSlot *player_veh = player_raw;
    s16 explosion_id = 0;
    s32 i;

    if ((veh->flags_20 & BH_WA_UPD_VEH_FLAG_ACTIVE) == 0U) {
        return;
    }

    if (veh->type_id != BH_WA_UPD_TYPE_ON_FOOT) {
        explosion_id = DestructiblesAnd_034(
            veh->pos_x,
            veh->pos_y,
            veh->pos_z,
            (u16)(vtypes[veh->type_id].radius_36 * 2),
            (u8)((Core_Routine_037() % 3) + 3),
            NULL
        );
    }

    veh->health_1C = 0;

    if (veh_raw == player_raw) {
        if (((veh->flags_20 & BH_WA_UPD_VEH_FLAG_CRASHING) != 0U) &&
            (veh->type_id != BH_WA_UPD_TYPE_ON_FOOT) &&
            (gBhState_0068 == BH_WA_UPD_GAME_STATE_PLAYING)) {
            veh->timer_3C = 0;
            gArenaWork_0565 = 6;
            gArenaWork_0568 = 2;
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("Aeroplane is crashing\n");
            return;
        }
        if ((veh->type_id == BH_WA_UPD_TYPE_ON_FOOT) && (gBhState_0068 != BH_WA_UPD_GAME_STATE_DEAD)) {
            if (gArenaWork_0009 < player_veh->pos_y) {
                WaveAnd_058(
                    NULL,
                    BH_WA_UPD_EXPLOSION_FX_ID,
                    player_veh->pos_x,
                    player_veh->pos_y,
                    player_veh->pos_z,
                    BH_WA_UPD_EXPLOSION_FX_SCALE
                );
            }
            WaveAnd_023(&gArenaWork_0756);
            Render_Routine_048(0x64, 0);
            SceneAnd_016();
            return;
        }
    } else if ((veh->flags_20 & BH_WA_UPD_VEH_FLAG_EXPLODE_FX) != 0U) {
        TerrainCollision_038(2U);
        for (i = 0; i < 2; i++) {
            f32 scale = (f32)(((f64)(f32)(Core_Routine_037() % 100) / 1000.0) + 0.25);

            WaveAnd_058(NULL, BH_WA_UPD_EXPLOSION_FX_ID, veh->pos_x, veh->pos_y, veh->pos_z, scale);
            HudAnd_018(
                veh->pos_x,
                veh->pos_y,
                veh->pos_z,
                0x10,
                explosion_id,
                (u16)(vtypes[veh->type_id].radius_36 * 2),
                &gRspSegment_0013,
                1U
            );
        }
    }

    if ((gBhState_0004 == BH_WA_UPD_ERA_COMET) &&
        (veh->type_id == BH_WA_UPD_TYPE_SCUD_BOSS) &&
        ((veh->flags_20 & BH_WA_UPD_VEH_FLAG_NO_SCUD) == 0U)) {
        s16 *player_words = player_raw;

        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("Destroy scud END THE GAME\n");
        HudAnd_110(veh->pos_x, veh->pos_y, veh->pos_z, 5);
        if (player_veh->type_id != BH_WA_UPD_TYPE_ON_FOOT) {
            DestructiblesAnd_034(
                player_veh->pos_x,
                player_veh->pos_y,
                player_veh->pos_z,
                (u16)(vtypes[player_veh->type_id].radius_36 * 2),
                (u8)((Core_Routine_037() % 3) + 3),
                NULL
            );
            player_veh->health_1C = 0;
            AlienHarvesters_139(player_words, 0);
            WeaponsAnd_CallHarvester141(WeaponsAnd_ResolveGuestAddr(gBhState_0214), 1);
        }
        WeaponsAnd_051(player_words);
    }

    AlienHarvesters_139(veh_words, 0);
    if ((veh_raw == WeaponsAnd_ResolveGuestAddr(gBhState_0019)) && (veh->type_id != BH_WA_UPD_TYPE_ON_FOOT)) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("Disembark force because destroyed vehicle is not human\n");
        WeaponsAnd_CallHarvester141(WeaponsAnd_ResolveGuestAddr(gBhState_0214), 1);
        gArenaWork_0731 = BH_WA_UPD_DISEMBARK_COOLDOWN;
    }
}

void WeaponsAnd_052(s32 *veh_words_s32, s16 damage) {
    void *veh_raw = veh_words_s32;
    BhWaUpdVehicleSlot *veh = veh_raw;
    s16 *veh_words = veh_raw;
    void *player_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0019);
    const BhWaUpdVehicleSlot *player_veh = player_raw;

    if (gBhState_0453 == 0) {
        damage = (s16)(damage >> 1);
    }
    if ((veh_raw == player_raw) && ((gBhState_0210 & BH_WA_UPD_PLAYER_FLAG_DMG_AMP) != 0U)) {
        damage = (s16)(s32)((f32)(damage + 1) * gBhConstFlt_0048);
    }

    if ((damage <= 0) ||
        (gBhState_0434 == 1) ||
        ((veh_raw == player_raw) && (gBhState_0433 == 1)) ||
        (veh->health_1C <= 0)) {
        return;
    }

    if (veh_raw == player_raw) {
        s32 rumble = damage * 5;

        if (rumble >= 0x100) {
            rumble = 0xFF;
        }
        Core_Routine_005(rumble & BH_WA_UPD_BYTE_MASK, BH_WA_UPD_RUMBLE_HOLD_FRAMES, BH_WA_UPD_RUMBLE_DECAY_STEP);
        if (player_veh->type_id == BH_WA_UPD_TYPE_ON_FOOT) {
            gArenaWork_0071 = BH_WA_UPD_HIT_INDICATOR_TICKS;
        } else {
            gArenaWork_0022 = BH_WA_UPD_HIT_INDICATOR_TICKS;
        }
    }

    veh->flags_20 = (u16)(veh->flags_20 | BH_WA_UPD_VEH_FLAG_HIT_FLASH);
    if (WeaponsAnd_EncodeGuestAddr(veh_raw) == gArenaWork_0546) {
        gArenaWork_0253 = BH_WA_UPD_HIT_INDICATOR_TICKS;
    }

    if ((veh_raw == player_raw) &&
        (player_veh->type_id == BH_WA_UPD_TYPE_ON_FOOT) &&
        ((gArenaWork_0467 & BH_WA_UPD_PLAYER_FLAG_SHIELD) != 0) &&
        (gArenaWork_0639 < BH_WA_UPD_SHIELD_MAX)) {
        gArenaWork_0639 = (s16)(s32)((f32)gArenaWork_0639 + (((f32)damage / (f32)veh->health_1C) * 200.0f));
        if (gArenaWork_0639 >= BH_WA_UPD_SHIELD_OVERFLOW) {
            veh->health_1C = 0;
        } else if (gArenaWork_0639 >= BH_WA_UPD_SHIELD_ACTIVE_MIN) {
            veh->health_1C = (s16)(s32)(((f32)(gArenaWork_0639 - BH_WA_UPD_SHIELD_MAX) / 200.0f) * (f32)veh->health_1C);
        }
    } else {
        veh->health_1C = (s16)(veh->health_1C - damage);
    }

    if (veh->health_1C <= 0) {
        WeaponsAnd_051(veh_words);
    }
}

void WeaponsAnd_053(s16 *veh_words, s16 damage) {
    void *veh_raw = veh_words;
    const BhWaUpdVehicleSlot *veh = veh_raw;
    s32 *veh_s32 = veh_raw;

    if (((veh->flags_20 & BH_WA_UPD_VEH_FLAG_INVULN) == 0U) &&
        ((veh_raw != WeaponsAnd_ResolveGuestAddr(gBhState_0019)) || (gArenaWork_0001 != 0))) {
        WeaponsAnd_052(veh_s32, damage);
    }
}

void WeaponsAnd_054(s16 pos_x, s16 pos_y, s16 pos_z, s32 damage, s32 radius, s16 *ignore_entity) {
    s32 scaled_radius = radius >> 2;
    u32 radius_sq;
    f32 falloff_scale;
    void *veh_base_raw = &gBhState_0011;
    BhWaUpdVehicleSlot *vehicles = veh_base_raw;
    void *vtypes_raw = &gArenaWork_0017;
    const BhWaUpdVehicleType *vtypes = vtypes_raw;
    void *active_raw = &gArenaWork_0535;
    const u8 *active_indices = active_raw;
    void *ignore_raw = ignore_entity;
    void *actor_end_raw = &gBhState_0443;
    BhWaUpdActorSlot *actor = actor_end_raw;
    void *actor_heights_raw = &gArenaWork_0814;
    const BhWaUpdActorTypeHeight *actor_heights = actor_heights_raw;
    void *bldg_end_raw = &gBhState_0472;
    const BhWaUpdBuildingSlot *bldg = bldg_end_raw;
    s32 hit_entity_addr = 0;
    s32 idx;

    if (scaled_radius == 0) {
        return;
    }

    radius_sq = (u32)scaled_radius * (u32)scaled_radius;
    falloff_scale = (f32)damage / (f32)radius_sq;

    for (idx = (s32)gArenaWork_0543 - 1; idx >= 0; idx--) {
        BhWaUpdVehicleSlot *veh = &vehicles[active_indices[idx]];
        void *veh_raw = veh;
        s16 *veh_words = veh_raw;

        if (((veh->flags_20 & BH_WA_UPD_VEH_FLAG_TARGETABLE) != 0U) && (veh_raw != ignore_raw)) {
            s32 dx = (s32)(pos_x - veh->pos_x) >> 2;
            s32 dy = (s32)(pos_y - veh->pos_y) >> 2;
            s32 dz = (s32)(pos_z - veh->pos_z) >> 2;
            u32 dist_sq = (u32)((dx * dx) + (dy * dy) + (dz * dz));

            if (dist_sq <= radius_sq) {
                s32 dist = (s32)sqrtf((f32)dist_sq);
                f32 diff = (f32)(scaled_radius - dist);
                s32 hit_dmg = (s32)(diff * falloff_scale * diff);

                if (hit_dmg != 0) {
                    const BhWaUpdVehicleType *vtype = &vtypes[veh->type_id];
                    s32 los_res = WeaponsAnd_066(
                        ignore_entity,
                        pos_x,
                        pos_y,
                        pos_z,
                        veh->pos_x,
                        (s16)(veh->pos_y + vtype->aim_height_38),
                        veh->pos_z,
                        &hit_entity_addr
                    );

                    if (los_res == BH_WA_UPD_LOS_QUARTER_DMG) {
                        hit_dmg >>= 2;
                    } else if (WeaponsAnd_ResolveGuestAddr((u32)hit_entity_addr) != veh_raw) {
                        hit_dmg >>= 1;
                    }

                    if (los_res != BH_WA_UPD_LOS_BLOCKED) {
                        void *player_raw = WeaponsAnd_ResolveGuestAddr(gBhState_0019);
                        f32 impulse_scale;

                        if ((damage == BH_WA_UPD_SPECIAL_DMG_10001) &&
                            (veh->type_id == BH_WA_UPD_TYPE_CIVILIAN) &&
                            (gBhState_0004 == BH_WA_UPD_ERA_JAVA)) {
                            gArenaWork_0734 = 1;
                        } else {
                            gArenaWork_0734 = 0;
                        }

                        if ((veh_raw != player_raw) || (gArenaWork_0731 == 0)) {
                            if (hit_dmg > BH_WA_UPD_MAX_DAMAGE) {
                                hit_dmg = BH_WA_UPD_MAX_DAMAGE;
                            }
                            WeaponsAnd_046(veh_words, (s16)hit_dmg, pos_x, pos_z);
                        }

                        impulse_scale = -(((f32)(hit_dmg << 5) / (f32)(dist + 1)) * 2.0f) / (f32)vtype->mass_32;
                        if (veh->type_id == BH_WA_UPD_TYPE_ON_FOOT) {
                            BhWaUpdVehicleSlot *player_veh = player_raw;

                            VehiclePhysics_034(
                                veh_words,
                                (f32)((f64)((f32)dx * impulse_scale) / 100.0),
                                (f32)((f64)(-impulse_scale) / 10.0),
                                (f32)((f64)((f32)dz * impulse_scale) / 100.0)
                            );
                            player_veh->pitch_0A = BH_WA_UPD_MAX_DAMAGE;
                            player_veh->slot_08 = 0;
                            player_veh->rot_22 = 0;
                            player_veh->rot_26 = 0;
                            player_veh->rot_24 = 0;
                            AlienHarvesters_111(player_raw, 0.0f);
                            gArenaWork_0031 |= BH_WA_UPD_ARENA_FLAG_TUMBLE;
                            player_veh->flags_20 = (u16)(player_veh->flags_20 | BH_WA_UPD_VEH_FLAG_CRASHING);
                            AlienHarvesters_109(player_raw, 1.0f);
                        } else {
                            VehiclePhysics_034(
                                veh_words,
                                (f32)((f64)((f32)dx * impulse_scale) / 10.0),
                                (f32)dy * impulse_scale,
                                (f32)((f64)((f32)dz * impulse_scale) / 10.0)
                            );
                        }
                    }
                }
            }
        }
    }

    for (idx = BH_WA_UPD_ACTOR_SCAN_MAX_IDX; idx >= 0; idx--, actor--) {
        void *actor_raw = actor;
        s16 *actor_words = actor_raw;

        if ((actor_raw != ignore_raw) &&
            ((gBhState_0004 == BH_WA_UPD_ERA_STATE_5) || (actor->type_id != BH_WA_UPD_TYPE_CIVILIAN)) &&
            ((actor->group_1B == BH_WA_UPD_ACTOR_GROUP_ANY) || (gBhState_0051 == (s32)actor->group_1B)) &&
            (actor->type_id != BH_WA_UPD_TYPE_ON_FOOT)) {
            s32 dx = (s32)(pos_x - actor->pos_x) >> 2;
            s32 dy = (s32)(pos_y - actor->pos_y) >> 2;
            s32 dz = (s32)(pos_z - actor->pos_z) >> 2;
            u32 dist_sq = (u32)((dx * dx) + (dy * dy) + (dz * dz));

            if (dist_sq <= radius_sq) {
                s32 dist = (s32)sqrtf((f32)dist_sq);
                f32 diff = (f32)(scaled_radius - dist);
                s32 hit_dmg = (s32)(diff * falloff_scale * diff);

                if (hit_dmg != 0) {
                    s16 target_y = (s16)(actor->pos_y + actor_heights[actor->type_id].height_00);
                    s32 los_res = WeaponsAnd_066(
                        ignore_entity,
                        pos_x,
                        pos_y,
                        pos_z,
                        actor->pos_x,
                        target_y,
                        actor->pos_z,
                        &hit_entity_addr
                    );

                    if (los_res == BH_WA_UPD_LOS_QUARTER_DMG) {
                        hit_dmg >>= 2;
                    } else if (WeaponsAnd_ResolveGuestAddr((u32)hit_entity_addr) != actor_raw) {
                        hit_dmg >>= 1;
                    }

                    if (los_res != BH_WA_UPD_LOS_BLOCKED) {
                        if (hit_dmg > BH_WA_UPD_MAX_DAMAGE) {
                            hit_dmg = BH_WA_UPD_MAX_DAMAGE;
                        }
                        WeaponsAnd_057(actor_words, (s16)hit_dmg, pos_x, pos_z);
                    }
                }
            }
        }
    }

    for (idx = BH_WA_UPD_BLDG_SCAN_MAX_IDX; idx >= 0; idx--, bldg--) {
        if (bldg->health_0F > 0) {
            s32 dx = (s32)(pos_x - bldg->pos_x) >> 2;
            s32 dy = (s32)(pos_y - bldg->pos_y) >> 2;
            s32 dz = (s32)(pos_z - bldg->pos_z) >> 2;
            u32 dist_sq = (u32)((dx * dx) + (dy * dy) + (dz * dz));

            if (dist_sq <= radius_sq) {
                if (damage >= BH_WA_UPD_DESTROY_PROP_DMG) {
                    VehiclePhysics_156(idx & BH_WA_UPD_BYTE_MASK);
                } else {
                    s32 dist = (s32)sqrtf((f32)dist_sq);
                    f32 diff = (f32)(scaled_radius - dist);
                    s32 prop_dmg = (s32)(diff * falloff_scale * diff) >> 7;

                    if ((prop_dmg != 0) &&
                        (VehiclePhysics_154((u8)(idx & BH_WA_UPD_BYTE_MASK), prop_dmg) != 0) &&
                        (WeaponsAnd_EncodeGuestAddr(bldg) == gArenaWork_0547)) {
                        gArenaWork_0252 = BH_WA_UPD_HIT_INDICATOR_TICKS;
                    }
                }
            }
        }
    }
}

/* Matches 4-arg prototype in bh_prototypes.h; binary callers pass 5th arg radius on stack (default 0x100). */
void WeaponsAnd_055(s16 pos_x, s16 pos_y, s16 pos_z, s32 damage) {
    WeaponsAnd_054(pos_x, pos_y, pos_z, damage, BH_WA_UPD_DEFAULT_BLAST_RADIUS, NULL);
}

void WeaponsAnd_056(void) {
    void *proj_end_raw = &gArenaWork_0722;
    BhWaUpdProjSlot *proj = proj_end_raw;
    void *owner_end_raw = &gArenaWork_0725;
    BhWaUpdOwnerSlot *owner = owner_end_raw;
    s32 i;

    for (i = BH_WA_UPD_PROJ_POOL_CAP - 1; i >= 0; i--, proj--) {
        proj->motion.vel.x = 0.0f;
        proj->motion.vel.y = 0.0f;
        proj->motion.vel.z = 0.0f;
        proj->data_28 = 0;
        proj->weapon_type = 0;
        proj->data_24 = 0;
    }

    for (i = BH_WA_UPD_OWNER_SLOT_CAP - 1; i >= 0; i--, owner--) {
        owner->flags_1F = (u8)(owner->flags_1F & (u8)(~0x03U));
    }

    gGameData_0288 = 0U;
    gArenaWork_0730 = 0;
    gArenaWork_0729 = 0;
    gArenaWork_0734 = 0;
}

void WeaponsAnd_057(s16 *actor_words, s16 damage, s16 src_x, s16 src_z) {
    void *actor_raw = actor_words;
    const BhWaUpdActorSlot *actor = actor_raw;
    s16 resist_pct = WeaponsAnd_045(actor_raw, src_x, src_z, damage);

    if (actor->state_0C == BH_WA_UPD_ACTOR_DETACH_STATE) {
        WeaponsAnd_046(actor_words, damage, src_x, src_z);
        return;
    }

    if (actor->type_id != BH_WA_UPD_TYPE_ON_FOOT) {
        s32 scaled_dmg = (s32)((f64)damage * (1.0 - ((f64)resist_pct / 100.0)));

        if (scaled_dmg != 0) {
            s16 angle = Core_Routine_035((f32)(actor->pos_x - src_x), (f32)(actor->pos_z - src_z));

            CameraAnd_063(actor_words, (s16)scaled_dmg, angle);
            gArenaWork_0251 = BH_WA_UPD_HIT_INDICATOR_TICKS;
        }
    }
}

void WeaponsAnd_058(void) {
    void *proj_raw = &gArenaWork_0721;
    const BhWaUpdProjSlot *proj_list = proj_raw;
    void *weapons_raw = &gGameData_0348;
    const BhWaUpdWeaponEntry *weapons = weapons_raw;
    void *dl_table_raw = &gGameData_0289;
    const u32 *dl_table = dl_table_raw;
    void *lights_raw = &gGameData_0293;
    const BhWaUpdLightColor *light_colors = lights_raw;
    void *pos_raw = &gBhState_0020;
    BhWaUpdVec3s *scratch_pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    BhWaUpdVec3s *scratch_rot = rot_raw;
    void *sparks_raw = &gArenaWork_0733;
    BhWaUpdSparkSlot *sparks = sparks_raw;
    s32 i;

    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_RDPPIPESYNC, 0U);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_SETCOMBINE, BH_WA_UPD_COMBINE_PROJ_MAIN);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_SET_OTHER_LO, BH_WA_UPD_OTHER_LO_PROJ_MAIN);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_SET_OTHER_HI, BH_WA_UPD_OTHER_HI_Z_NONE);
    PlayerControl_064();

    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_SETCOMBINE, BH_WA_UPD_COMBINE_PROJ_ALT);
    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_CLR_GEOM, BH_WA_UPD_GEOM_CLR_LIGHTING);
    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_SET_OTHER_LO, BH_WA_UPD_OTHER_LO_PROJ_ALT);
    WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_SET_OTHER_HI, BH_WA_UPD_OTHER_HI_ALT_VAL);

    for (i = gArenaWork_0729 - 1; i >= 0; i--) {
        const BhWaUpdProjSlot *slot = &proj_list[i];
        const BhWaUpdWeaponEntry *wpn = &weapons[slot->weapon_type];
        u8 render_kind = wpn->render_kind_16;
        s8 light_val;

        if ((gBhState_0068 != BH_WA_UPD_GAME_STATE_PLAYING) &&
            (gBhState_0068 != BH_WA_UPD_GAME_STATE_DEAD) &&
            (gBhState_0068 != BH_WA_UPD_GAME_STATE_3) &&
            (gBhState_0068 != BH_WA_UPD_GAME_STATE_B)) {
            continue;
        }

        WeaponsAnd_RenderProjectileAttachment(slot, wpn);

        if (render_kind == BH_WA_UPD_RENDER_BEAM_RIBBON) {
            WeaponsAnd_RenderBeamRibbon(slot);
        } else if ((render_kind != 0U) && (((wpn->flags_08 >> 8) & BH_WA_UPD_WPN_FLAG_M89) == 0)) {
            scratch_pos->x = (s16)((s16)(s32)slot->pos_x >> 2);
            scratch_pos->y = (s16)((s16)(s32)slot->pos_y >> 2);
            scratch_pos->z = (s16)((s16)(s32)slot->pos_z >> 2);

            if (wpn->is_ballistic_0E != 0) {
                scratch_rot->x = (s16)(BH_WA_UPD_QUARTER_TURN - slot->motion.dir.x);
                scratch_rot->y = 0;
                scratch_rot->z = (s16)(-Core_Routine_035((f32)slot->motion.dir.z, (f32)slot->motion.dir.y));
            } else {
                scratch_rot->x = (s16)(slot->rot_x_1C << 8);
                scratch_rot->y = (s16)(slot->rot_y_1D << 8);
                scratch_rot->z = 0;
            }

            Render_Routine_003(
                &scratch_pos->x,
                scratch_rot,
                &gBhConst_0186,
                WeaponsAnd_ResolveGuestAddr((u32)gBhState_0024)
            );
            WeaponsAnd_EmitMainGfx(
                BH_WA_UPD_GFX_MTX_NOPUSH,
                (u32)gBhState_0024 & BH_WA_UPD_PHYS_ADDR_MASK
            );
            gBhState_0024 += BH_WA_UPD_MTX_SIZE_BYTES;
            WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_DL, dl_table[render_kind]);
        }

        light_val = (s8)(wpn->flags_08 & BH_WA_UPD_BYTE_MASK);
        if (light_val != 0) {
            const BhWaUpdLightColor *col = &light_colors[light_val & 7];
            s32 intensity = light_val & 0xF8;
            u8 light_rgb[3];
            s16 light_xz[2];

            light_rgb[0] = (u8)(((s32)col->r * intensity) >> 9);
            light_rgb[1] = (u8)(((s32)col->g * intensity) >> 9);
            light_rgb[2] = (u8)(((s32)col->b * intensity) >> 9);
            light_xz[0] = (s16)(s32)slot->pos_x;
            light_xz[1] = (s16)(s32)slot->pos_z;
            TerrainCollision_112(light_xz, light_rgb, 0x100, 0x258);
        }
    }

    if (((gArenaWork_0031 & BH_WA_UPD_ARENA_FLAG_TRAIL) != 0) &&
        (gBhState_0068 == BH_WA_UPD_GAME_STATE_PLAYING) &&
        (gBhState_0004 == BH_WA_UPD_ERA_SIBERIA)) {
        if (SceneAnd_044() != 0) {
            void *trail_end_raw = &gArenaWork_0737;
            const BhWaUpdVec3s *trail_rev = trail_end_raw;
            void *trail_fwd_raw = &gArenaWork_0736;
            const BhWaUpdVec3s *trail_fwd = trail_fwd_raw;

            for (i = BH_WA_UPD_TRAIL_MAX_IDX; i >= 0; i--, trail_rev--) {
                u8 shade = (u8)(0x80 - (i * 4));

                WeaponsAnd_EmitTrailVtx(trail_rev->x, trail_rev->y, trail_rev->z, shade, shade, shade, 0x40U);
            }

            WeaponsAnd_EmitAltGfx(BH_WA_UPD_GFX_VTX_TRAIL, gBhState_0040 - BH_WA_UPD_TRAIL_VTX_BYTES);
            for (i = BH_WA_UPD_TRAIL_SEG_MAX_IDX; i >= 0; i--, trail_fwd++) {
                if ((trail_fwd[0].x != BH_WA_UPD_TRAIL_SENTINEL) &&
                    (trail_fwd[-1].x != BH_WA_UPD_TRAIL_SENTINEL)) {
                    u32 v_idx = (u32)(i * 2);

                    WeaponsAnd_EmitAltGfx(
                        BH_WA_UPD_GFX_QUAD_LINE,
                        ((v_idx & BH_WA_UPD_BYTE_MASK) << 16) |
                        (((v_idx + 2U) & BH_WA_UPD_BYTE_MASK) << 8) |
                        4U
                    );
                }
            }
        }
    }

    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_RDPPIPESYNC, 0U);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_SETCOMBINE, BH_WA_UPD_COMBINE_SPARKS);

    for (i = 0; i < BH_WA_UPD_SPARK_POOL_CAP; i++) {
        BhWaUpdSparkSlot *spark = &sparks[i];

        if (spark->timer != 0) {
            s32 fade = (spark->timer << 6) - 1;
            s16 scale_val = (s16)(fade * 3);
            u32 col = (u32)((0xFF - fade) & BH_WA_UPD_BYTE_MASK);
            BhWaUpdVec3s scale_vec;

            scale_vec.x = scale_val;
            scale_vec.y = scale_val;
            scale_vec.z = scale_val;
            WeaponsAnd_EmitMainGfx(
                BH_WA_UPD_GFX_SETPRIMCOLOR,
                0xFF000000U | (col << 16) | (col << 8) | col
            );
            Render_Routine_003(
                &spark->x,
                NULL,
                &scale_vec.x,
                WeaponsAnd_ResolveGuestAddr((u32)gBhState_0024)
            );
            WeaponsAnd_EmitMainGfx(
                BH_WA_UPD_GFX_MTX_PUSH,
                (u32)gBhState_0024 & BH_WA_UPD_PHYS_ADDR_MASK
            );
            gBhState_0024 += BH_WA_UPD_MTX_SIZE_BYTES;
            WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_DL, WeaponsAnd_EncodeGuestAddr(gRspSegment_0102));
            WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_POP_MTX, 0U);
        }
    }

    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_SET_GEOM, BH_WA_UPD_GEOM_SET_END);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_TEXTURE, BH_WA_UPD_TEXTURE_RESET);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_RDPPIPESYNC, 0U);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_SET_OTHER_LO, BH_WA_UPD_OTHER_LO_END);
    WeaponsAnd_EmitMainGfx(BH_WA_UPD_GFX_SET_OTHER_LO_ALT, 0U);
}

void WeaponsAnd_059(s16 pos_x, s16 pos_y, s16 pos_z) {
    void *sparks_raw = &gArenaWork_0733;
    BhWaUpdSparkSlot *sparks = sparks_raw;
    BhWaUpdSparkSlot *slot = &sparks[gGameData_0288];
    u32 next_idx = gGameData_0288 + 1U;

    slot->x = pos_x;
    slot->y = pos_y;
    slot->z = pos_z;
    slot->timer = BH_WA_UPD_SPARK_INIT_TIMER;
    gGameData_0288 = (next_idx == BH_WA_UPD_SPARK_POOL_CAP) ? 0U : next_idx;
}

void WeaponsAnd_060(s16 start_x, s32 start_y, s16 start_z, s32 end_x, s32 end_y, s32 end_z) {
    s32 dx = end_x - (s32)start_x;
    s32 dz = end_z - (s32)start_z;
    s16 yaw = Core_Routine_035((f32)dz, (f32)dx);
    s16 pitch = Core_Routine_035(sqrtf((f32)((dx * dx) + (dz * dz))), (f32)(-(end_y - start_y)));

    HudAnd_128(gRspSegment_0164, start_x, (s16)start_y, start_z, yaw, 0, pitch, 1);
}
