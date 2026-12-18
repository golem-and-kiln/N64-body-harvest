/* Jet stream, timed beacon orb, and water jet particle creation, update, and display-list rendering. */
#include "game_api.h"
#include "render/hud_and_lighting_update.h"

STATIC_ASSERT(sizeof(BhHudUpdGfxCmd) == 0x08, "BhHudUpdGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhHudUpdEffectSlot) == 0x0C, "BhHudUpdEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhHudUpdUnitPayload) == 0x14, "BhHudUpdUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudUpdUnit) == 0x1C, "BhHudUpdUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhHudUpd_AddrToPtr(u32 addr) {
    BhHudUpdAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhHudUpd_PtrToAddr(const void *ptr) {
    BhHudUpdAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the shared 0x1C-byte effect unit pool at gArenaWork_0024. */
static BhHudUpdUnit *BhHudUpd_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the 30-slot dynamic effect table at gArenaWork_0364. */
static BhHudUpdEffectSlot *BhHudUpd_GetDynEffects(void) {
    void *raw = &gArenaWork_0364;

    return raw;
}

/* Appends one 8-byte RSP/RDP display list command pair into gBhState_0023. */
static void BhHudUpd_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhHudUpd_AddrToPtr(gBhState_0023);
    BhHudUpdGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhHudUpdGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Creates a dynamic jet stream emitter effect slot and head unit, returning the slot index or 0xFB. */
u8 HudAnd_049(s16 pos_x, s16 pos_y, s16 pos_z, s8 vel_x, s8 vel_y, s8 vel_z) {
    u8 slot_idx = PlayerControl_069(BH_HUD_UPD_FX_TYPE_JET_STREAM);

    if (slot_idx != BH_HUD_UPD_FX_SLOT_NONE) {
        BhHudUpdEffectSlot *dyn_effects = BhHudUpd_GetDynEffects();
        BhHudUpdEffectSlot *slot = &dyn_effects[slot_idx];
        s16 head_idx;

        slot->flags = (u8)(slot->flags | BH_HUD_UPD_FX_FLAG_ACTIVE);
        head_idx = PlayerControl_072(slot_idx, BH_HUD_UPD_POOL_DYNAMIC);
        if (head_idx == BH_HUD_UPD_UNIT_INVALID) {
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("EFFECTS WARNING: Failed to create a jet stream - could not allocate any units\n");
            PlayerControl_067(slot_idx);
            return BH_HUD_UPD_FX_SLOT_NONE;
        }

        {
            BhHudUpdUnit *units = BhHudUpd_GetUnits();
            BhHudUpdUnit *head = &units[head_idx];

            head->data.jet_head.active = 1U;
            head->data.jet_head.pos_x = pos_x;
            head->data.jet_head.pos_y = pos_y;
            head->data.jet_head.pos_z = pos_z;
            head->data.jet_head.vel_x = vel_x;
            head->data.jet_head.vel_y = vel_y;
            head->data.jet_head.vel_z = vel_z;
        }
    }

    return slot_idx;
}

/* Updates the emitter world position of an active jet stream effect slot. */
void HudAnd_050(s16 pos_x, s16 pos_y, s16 pos_z, u8 slot_idx) {
    if (slot_idx != BH_HUD_UPD_FX_SLOT_NONE) {
        BhHudUpdEffectSlot *dyn_effects = BhHudUpd_GetDynEffects();
        BhHudUpdEffectSlot *slot = &dyn_effects[slot_idx];

        if (slot->effect_type != BH_HUD_UPD_FX_SLOT_FREE) {
            BhHudUpdUnit *units = BhHudUpd_GetUnits();
            BhHudUpdUnit *head = &units[slot->head_idx];

            head->data.jet_head.pos_y = pos_y;
            head->data.jet_head.pos_z = pos_z;
            head->data.jet_head.pos_x = pos_x;
            return;
        }
    }

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("** WARNING: tried to update a jet stream effect that doesn't exist! **\n");
}

/* Stops emission on a jet stream effect, freeing the slot immediately if no particles remain. */
void HudAnd_051(s8 slot_idx_arg) {
    u8 slot_idx = (u8)slot_idx_arg;

    if (slot_idx < BH_HUD_UPD_DYN_SLOT_CAP) {
        BhHudUpdEffectSlot *dyn_effects = BhHudUpd_GetDynEffects();
        BhHudUpdEffectSlot *slot = &dyn_effects[slot_idx];

        if (slot->effect_type == BH_HUD_UPD_FX_TYPE_JET_STREAM) {
            if (slot->unit_count < BH_HUD_UPD_JET_MIN_UNITS_STOP) {
                PlayerControl_068(slot_idx, BH_HUD_UPD_POOL_DYNAMIC);
                PlayerControl_067(slot_idx);
                return;
            }

            {
                BhHudUpdUnit *units = BhHudUpd_GetUnits();
                units[slot->head_idx].data.jet_head.active = 0U;
            }
        }
    }
}

/* Advances all particles in a jet stream effect, spawns new ones when active, and reclaims spent slots. */
void HudAnd_052(s32 slot_idx_raw) {
    u8 slot_idx = (u8)(slot_idx_raw & BH_HUD_UPD_BYTE_MASK);
    BhHudUpdEffectSlot *dyn_effects = BhHudUpd_GetDynEffects();
    BhHudUpdUnit *units = BhHudUpd_GetUnits();
    BhHudUpdEffectSlot *slot = &dyn_effects[slot_idx];
    BhHudUpdUnit *head = &units[slot->head_idx];
    s16 node_idx = head->next_idx;

    if (((node_idx == BH_HUD_UPD_UNIT_LIST_TAIL) || (node_idx == BH_HUD_UPD_UNIT_LIST_EMPTY)) &&
        (head->data.jet_head.active == 0U)) {
        PlayerControl_068(slot_idx, BH_HUD_UPD_POOL_DYNAMIC);
        PlayerControl_067(slot_idx);
        return;
    }

    while ((node_idx != BH_HUD_UPD_UNIT_LIST_TAIL) && (node_idx != BH_HUD_UPD_UNIT_LIST_EMPTY)) {
        BhHudUpdUnit *node = &units[node_idx];
        BhHudUpdJetParticlePayload *part = &node->data.jet_part;

        if ((s32)part->alpha < BH_HUD_UPD_JET_ALPHA_KILL) {
            if (((s32)slot->unit_count < BH_HUD_UPD_JET_MIN_UNITS_LOOP) &&
                (head->data.jet_head.active == 0U)) {
                PlayerControl_068(slot_idx, BH_HUD_UPD_POOL_DYNAMIC);
                PlayerControl_067(slot_idx);
                return;
            }

            {
                s16 next_idx = node->next_idx;

                PlayerControl_076(node_idx, slot_idx, BH_HUD_UPD_POOL_DYNAMIC);
                node_idx = next_idx;
            }
        } else {
            s16 ground_y;

            if (part->bounced == 0U) {
                part->alpha = (u8)((part->alpha - (Core_Routine_037() % BH_HUD_UPD_JET_FADE_MOD_AIR)) -
                                   BH_HUD_UPD_JET_FADE_BASE_AIR);
                node->scale = (s16)(node->scale + (Core_Routine_037() % BH_HUD_UPD_JET_GROW_MOD_AIR) +
                                    BH_HUD_UPD_JET_GROW_BASE_AIR);
            } else {
                part->alpha = (u8)((part->alpha - (Core_Routine_037() % BH_HUD_UPD_JET_FADE_MOD_GND)) -
                                   BH_HUD_UPD_JET_FADE_BASE_GND);
                node->scale = (s16)(node->scale + (Core_Routine_037() % BH_HUD_UPD_JET_GROW_MOD_GND) +
                                    BH_HUD_UPD_JET_GROW_BASE_GND);
            }

            part->pos_x = (s16)(part->pos_x + part->vel_x);
            part->pos_z = (s16)(part->pos_z + part->vel_z);
            part->pos_y = (s16)(part->pos_y + part->vel_y);
            part->color_r = (u8)(part->color_r - BH_HUD_UPD_JET_COLOR_DECAY);
            part->color_g = (u8)(part->color_g - BH_HUD_UPD_JET_COLOR_DECAY);
            part->color_b = (u8)(part->color_b - BH_HUD_UPD_JET_COLOR_DECAY);

            ground_y = (s16)(PlayerControl_012(part->pos_x, part->pos_z) >> 8);
            if (part->pos_y < ground_y) {
                part->pos_y = ground_y;
                if (part->bounced == 0U) {
                    part->bounced = 1U;
                    part->vel_x = (s8)((part->vel_x + (Core_Routine_037() % BH_HUD_UPD_JET_BOUNCE_MOD)) -
                                       BH_HUD_UPD_JET_BOUNCE_BIAS);
                    part->vel_z = (s8)((part->vel_z + (Core_Routine_037() % BH_HUD_UPD_JET_BOUNCE_MOD)) -
                                       BH_HUD_UPD_JET_BOUNCE_BIAS);
                }
            }

            node_idx = node->next_idx;
        }
    }

    if (head->data.jet_head.active == 1U) {
        HudAnd_048((s32)slot_idx);
    }
}

/* Sets up RDP texture state and renders all billboard particles in a jet stream effect. */
void HudAnd_053(u8 slot_idx) {
    BhHudUpdEffectSlot *dyn_effects = BhHudUpd_GetDynEffects();
    BhHudUpdUnit *units = BhHudUpd_GetUnits();
    s16 node_idx = units[dyn_effects[slot_idx].head_idx].next_idx;

    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_PIPESYNC, 0U);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_COMBINE_JET_W0, BH_HUD_UPD_DL_COMBINE_JET_W1);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_PIPESYNC, 0U);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SETTIMG_IA8, BhHudUpd_PtrToAddr(gRspSegment_0029) & BH_HUD_UPD_K0_PHYS_MASK);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SETTILE_LOAD, BH_HUD_UPD_DL_SETTILE_LOAD_W1);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_LOADSYNC, 0U);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_LOADBLOCK, BH_HUD_UPD_DL_LOADBLOCK_32X32);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_PIPESYNC, 0U);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SETTILE_DRAW, BH_HUD_UPD_DL_SETTILE_DRAW_W1);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SETTILESIZE, BH_HUD_UPD_DL_SETTILESIZE_32X32);

    gArenaWork_0359 = BH_HUD_UPD_JET_TILE_DIM;
    gArenaWork_0360 = BH_HUD_UPD_JET_TILE_DIM;

    while ((node_idx != BH_HUD_UPD_UNIT_LIST_TAIL) && (node_idx != BH_HUD_UPD_UNIT_LIST_EMPTY)) {
        BhHudUpdUnit *node = &units[node_idx];
        BhHudUpdJetParticlePayload *part = &node->data.jet_part;

        gBhConstFlt_0103 = (f32)part->pos_x;
        gArenaWork_0357 = BhHudUpd_PtrToAddr(&part->color_r);
        gArenaWork_0358 = part->alpha;
        gBhConstFlt_0104 = (f32)part->pos_y;
        gBhConstFlt_0105 = (f32)part->pos_z;
        gBhConstFlt_0106 = (f32)node->scale;
        DestructiblesAnd_006();
        node_idx = node->next_idx;
        gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HUD_UPD_VTX_PER_QUAD);
    }
}

/* Spawns a timed beacon orb in permanent slot 9 with an attached dynamic light. */
void HudAnd_054(s16 pos_x, s16 pos_y, s16 pos_z, s16 timer) {
    s16 unit_idx = PlayerControl_072(BH_HUD_UPD_PERM_BEACON_SLOT, BH_HUD_UPD_POOL_PERMANENT);

    if (unit_idx != BH_HUD_UPD_UNIT_INVALID) {
        BhHudUpdUnit *units = BhHudUpd_GetUnits();
        BhHudUpdBeaconPayload *beacon = &units[unit_idx].data.beacon;

        beacon->pos_x = pos_x;
        beacon->pos_y = pos_y;
        beacon->pos_z = pos_z;
        beacon->mode = BH_HUD_UPD_BEACON_MODE_TIMED;
        beacon->timer = timer;
        beacon->light_id = DestructiblesAnd_015(
            pos_x,
            (s16)(pos_y + BH_HUD_UPD_BEACON_LIGHT_Y_UP),
            pos_z,
            BH_HUD_UPD_BEACON_LIGHT_TYPE,
            BH_HUD_UPD_BEACON_LIGHT_RADIUS);
    }
}

/* Spawns a persistent large beacon orb in permanent slot 9 and returns its unit index or -3. */
s16 HudAnd_055(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 unit_idx = PlayerControl_072(BH_HUD_UPD_PERM_BEACON_SLOT, BH_HUD_UPD_POOL_PERMANENT);

    if (unit_idx != BH_HUD_UPD_UNIT_INVALID) {
        BhHudUpdUnit *units = BhHudUpd_GetUnits();
        BhHudUpdBeaconPayload *beacon = &units[unit_idx].data.beacon;

        beacon->pos_x = pos_x;
        beacon->pos_y = pos_y;
        beacon->pos_z = pos_z;
        beacon->timer = 0;
        beacon->mode = BH_HUD_UPD_BEACON_MODE_LARGE;
        beacon->light_id = DestructiblesAnd_015(
            pos_x,
            (s16)(pos_y - BH_HUD_UPD_BEACON_LIGHT_Y_DOWN),
            pos_z,
            BH_HUD_UPD_BEACON_LIGHT_TYPE,
            BH_HUD_UPD_BEACON_LIGHT_RADIUS);
    }

    return unit_idx;
}

/* Updates all active beacon orbs in permanent slot 9, detonating timed orbs when their countdown hits zero. */
void HudAnd_056(void) {
    s16 unit_idx = gArenaWork_0384;

    if ((unit_idx == BH_HUD_UPD_UNIT_LIST_TAIL) || (unit_idx == BH_HUD_UPD_UNIT_LIST_EMPTY)) {
        PlayerControl_068(BH_HUD_UPD_PERM_BEACON_SLOT, BH_HUD_UPD_POOL_PERMANENT);
        return;
    }

    while ((unit_idx != BH_HUD_UPD_UNIT_LIST_TAIL) && (unit_idx != BH_HUD_UPD_UNIT_LIST_EMPTY)) {
        BhHudUpdUnit *units = BhHudUpd_GetUnits();
        BhHudUpdUnit *unit = &units[unit_idx];
        BhHudUpdBeaconPayload *beacon = &unit->data.beacon;

        if (beacon->mode == BH_HUD_UPD_BEACON_MODE_LARGE) {
            unit_idx = unit->next_idx;
        } else if (beacon->timer == 0) {
            s16 next_idx;

            WeaponsAnd_054(
                beacon->pos_x,
                beacon->pos_y,
                beacon->pos_z,
                BH_HUD_UPD_BEACON_BLAST_KIND,
                BH_HUD_UPD_BEACON_BLAST_FORCE,
                NULL);
            DestructiblesAnd_039(
                beacon->pos_x,
                beacon->pos_y,
                beacon->pos_z,
                BH_HUD_UPD_BEACON_SHOCK_RADIUS,
                BH_HUD_UPD_BEACON_SHOCK_FLAGS);
            DestructiblesAnd_023(beacon->light_id);
            next_idx = unit->next_idx;
            PlayerControl_076(unit_idx, BH_HUD_UPD_PERM_BEACON_SLOT, BH_HUD_UPD_POOL_PERMANENT);
            unit_idx = next_idx;
        } else {
            beacon->timer = (s16)(beacon->timer - 1);
            unit_idx = unit->next_idx;
            WaveAnd_058(
                &beacon->pos_x,
                BH_HUD_UPD_BEACON_HUM_SFX,
                beacon->pos_x,
                beacon->pos_y,
                beacon->pos_z,
                -1.0f);
        }
    }
}

/* Destroys a persistent beacon orb unit and releases its attached dynamic light. */
void HudAnd_057(s16 unit_idx) {
    if (unit_idx != BH_HUD_UPD_UNIT_INVALID) {
        BhHudUpdUnit *units = BhHudUpd_GetUnits();

        DestructiblesAnd_023(units[unit_idx].data.beacon.light_id);
        PlayerControl_076(unit_idx, BH_HUD_UPD_PERM_BEACON_SLOT, BH_HUD_UPD_POOL_PERMANENT);
    }
}

/* Renders all active beacon orbs in permanent slot 9 using their shared 3D display list. */
void HudAnd_058(void) {
    s16 unit_idx = gArenaWork_0384;
    BhHudUpdUnit *units = BhHudUpd_GetUnits();

    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_PIPESYNC, 0U);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SETOTHERMODE_H_14, 0U);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SETOTHERMODE_H_0E, 0U);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SETOTHERMODE_L, BH_HUD_UPD_DL_OTHER_L_BEACON);
    BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_SET_GEOMMODE, BH_HUD_UPD_DL_GEOM_BEACON);

    while ((unit_idx != BH_HUD_UPD_UNIT_LIST_EMPTY) && (unit_idx != BH_HUD_UPD_UNIT_LIST_TAIL)) {
        BhHudUpdUnit *unit = &units[unit_idx];
        BhHudUpdBeaconPayload *beacon = &unit->data.beacon;
        s16 pos_vec[3];
        s16 rot_vec[3];
        s16 scale_vec[3];

        BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_PIPESYNC, 0U);

        if (beacon->mode == BH_HUD_UPD_BEACON_MODE_LARGE) {
            rot_vec[0] = 0;
            rot_vec[1] = 0;
            rot_vec[2] = BH_HUD_UPD_BEACON_ROT_Z_FLIP;
            scale_vec[0] = BH_HUD_UPD_BEACON_SCALE_LARGE;
            scale_vec[1] = BH_HUD_UPD_BEACON_SCALE_LARGE;
            scale_vec[2] = BH_HUD_UPD_BEACON_SCALE_LARGE;
        } else {
            rot_vec[0] = 0;
            rot_vec[1] = 0;
            rot_vec[2] = 0;
            scale_vec[0] = BH_HUD_UPD_BEACON_SCALE_SMALL;
            scale_vec[1] = BH_HUD_UPD_BEACON_SCALE_SMALL;
            scale_vec[2] = BH_HUD_UPD_BEACON_SCALE_SMALL;
        }

        pos_vec[0] = beacon->pos_x;
        pos_vec[1] = beacon->pos_y;
        pos_vec[2] = beacon->pos_z;

        Render_Routine_003(pos_vec, rot_vec, scale_vec, BhHudUpd_AddrToPtr((u32)gBhState_0024));
        BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_MTX, (u32)gBhState_0024 & BH_HUD_UPD_K0_PHYS_MASK);
        gBhState_0024 += BH_HUD_UPD_BEACON_MTX_STRIDE;
        BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_DL, BhHudUpd_PtrToAddr(gRspSegment_0103));
        BhHudUpd_EmitGfxCmd(BH_HUD_UPD_DL_POPMTX, 0U);

        unit_idx = unit->next_idx;
        gArenaWork_0412 = (s16)(gArenaWork_0412 + BH_HUD_UPD_BEACON_VTX_STEP);
    }
}

/* Allocates a dynamic water jet effect slot and spawns its initial particle unit. */
u8 HudAnd_059(s16 pos_x, s16 pos_y, s16 pos_z, s16 vel_x, s16 vel_y, s16 vel_z) {
    /* PlayerControl_070 wraps PlayerControl_069(9) in asm; call PlayerControl_069 to read its return value. */
    u8 slot_idx = PlayerControl_069(BH_HUD_UPD_FX_TYPE_WATER_JET);

    if (slot_idx != BH_HUD_UPD_FX_SLOT_NONE) {
        /* PlayerControl_073 wraps PlayerControl_072(slot_idx, 0) in asm; call PlayerControl_072 directly. */
        s16 unit_idx = PlayerControl_072(slot_idx, BH_HUD_UPD_POOL_DYNAMIC);

        if (unit_idx == BH_HUD_UPD_UNIT_INVALID) {
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("EFFECTS WARNING: Failed to create a water jet - could not allocate any units\n");
            PlayerControl_067(slot_idx);
            return BH_HUD_UPD_FX_SLOT_NONE;
        }

        {
            BhHudUpdUnit *units = BhHudUpd_GetUnits();
            BhHudUpdWaterJetPayload *jet = &units[unit_idx].data.water_jet;

            jet->pos_x = pos_x;
            jet->pos_y = pos_y;
            jet->pos_z = pos_z;
            jet->vel_x = vel_x;
            jet->vel_y = vel_y;
            jet->vel_z = vel_z;
        }
    }

    return slot_idx;
}

/* Spawns an additional water jet particle into an active water jet slot, returning -13 if invalid. */
s32 HudAnd_060(u8 slot_idx, s16 pos_x, s16 pos_y, s16 pos_z, s16 vel_x, s16 vel_y, s16 vel_z) {
    if (slot_idx < BH_HUD_UPD_DYN_SLOT_CAP) {
        BhHudUpdEffectSlot *dyn_effects = BhHudUpd_GetDynEffects();

        if (dyn_effects[slot_idx].effect_type == BH_HUD_UPD_FX_TYPE_WATER_JET) {
            s16 unit_idx = PlayerControl_072(slot_idx, BH_HUD_UPD_POOL_DYNAMIC);

            if (unit_idx != BH_HUD_UPD_UNIT_INVALID) {
                BhHudUpdUnit *units = BhHudUpd_GetUnits();
                BhHudUpdWaterJetPayload *jet = &units[unit_idx].data.water_jet;

                jet->pos_x = pos_x;
                jet->pos_y = pos_y;
                jet->pos_z = pos_z;
                jet->vel_x = vel_x;
                jet->vel_y = vel_y;
                jet->vel_z = vel_z;
            }
            return 0;
        }
    }

    return BH_HUD_UPD_WATER_JET_ERR;
}
