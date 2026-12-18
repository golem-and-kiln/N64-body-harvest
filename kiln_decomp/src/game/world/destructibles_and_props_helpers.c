/* Frame effects render dispatch, smoke/spark particle pool management, and debug transform dump helpers. */
#include "game_api.h"
#include "world/destructibles_and_props_helpers.h"

STATIC_ASSERT(sizeof(BhDpGfxCmd) == 0x08, "BhDpGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDpEffectSlot) == 0x0C, "BhDpEffectSlot must be 12 bytes");
STATIC_ASSERT(sizeof(BhDpParticle) == 0x14, "BhDpParticle must be 20 bytes");
STATIC_ASSERT(sizeof(BhDpParticleBehavior) == 0x08, "BhDpParticleBehavior must be 8 bytes");
STATIC_ASSERT(sizeof(BhDpParticleColor) == 0x04, "BhDpParticleColor must be 4 bytes");
STATIC_ASSERT(sizeof(BhDpDebugTransform) == 0x24, "BhDpDebugTransform must be 36 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhDp_AddrToPtr(u32 addr) {
    BhDpAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without casts. */
static u32 BhDp_PtrToAddr(const void *ptr) {
    BhDpAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument s32 return ABI. */
static s32 BhDp_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    BhDpAddrConv conv = { 0 };

    conv.void_fn = BhWorld_TestBitmaskPair;
    return conv.bitmask_test_fn(group_idx, bit_idx);
}

/* Appends one 8-byte RSP/RDP command pair to the secondary display list cursor at gBhState_0266. */
static void BhDp_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhDp_AddrToPtr((u32)gBhState_0266);
    BhDpGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhDpGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Returns the base array of 0x14-byte smoke/spark particle records at gArenaWork_0415. */
static BhDpParticle *BhDp_GetParticles(void) {
    void *raw = &gArenaWork_0415;

    return raw;
}

/* Dispatches a single dynamic effect slot by archetype ID. */
static void BhDp_DrawDynamicEffect(u8 slot_idx, u8 effect_type) {
    switch (effect_type) {
    case BH_DP_FX_SMOKE_TRAIL:
        PlayerControl_084(slot_idx);
        break;
    case BH_DP_FX_PHOTON_BURST:
        PlayerControl_090(slot_idx);
        break;
    case BH_DP_FX_ELECTRIC_ARC:
        HudAnd_014(slot_idx);
        break;
    case BH_DP_FX_SMOKE_PUFFS:
        HudAnd_028(slot_idx);
        break;
    case BH_DP_FX_SPURT:
        HudAnd_035(slot_idx);
        break;
    case BH_DP_FX_JET_STREAM:
        HudAnd_053(slot_idx);
        break;
    case BH_DP_FX_RIBBON_TRAIL:
        HudAnd_108(slot_idx);
        break;
    case BH_DP_FX_NUKE:
        HudAnd_114(slot_idx);
        break;
    case BH_DP_FX_LIGHTNING:
        HudAnd_082(slot_idx);
        break;
    case BH_DP_FX_BEAM_STREAM:
        HudAnd_062(slot_idx);
        break;
    default:
        /* Retail debug log stub (stripped printf in ROM). */
        if (effect_type >= BH_DP_EFFECT_PERM_MIN) {
            osSyncPrintf("ERROR : Call to draw an effect of permanent type %d.\n", (s32)effect_type);
        } else {
            osSyncPrintf("ERROR : Call to draw an effect of unknown type %d.\n", (s32)effect_type);
        }
        break;
    }
}

/* Dispatches a single permanent effect slot by archetype ID. */
static void BhDp_DrawPermanentEffect(u8 effect_type) {
    switch (effect_type) {
    case BH_DP_PFX_BLAST_PUFF:
        HudAnd_009();
        break;
    case BH_DP_PFX_EXPAND_RING:
        HudAnd_043();
        break;
    case BH_DP_PFX_STARBURST:
        HudAnd_047();
        break;
    case BH_DP_PFX_SCORE_POPUP:
        HudAnd_066();
        break;
    case BH_DP_PFX_BARRIER:
        HudAnd_087();
        break;
    case BH_DP_PFX_FIRE:
        HudAnd_004();
        break;
    case BH_DP_PFX_ELECTRIC_BEAM:
        HudAnd_093();
        break;
    case BH_DP_PFX_BEAM_TRAIL:
        HudAnd_098(effect_type);
        break;
    case BH_DP_PFX_TRIPLE_SPINNER:
        HudAnd_104();
        break;
    case BH_DP_PFX_MINI_PHOTON:
        HudAnd_119();
        break;
    case BH_DP_PFX_FIREBALL:
        HudAnd_124();
        break;
    case BH_DP_PFX_WATER_DROPLET:
        HudAnd_127();
        break;
    case BH_DP_PFX_MODEL:
        HudAnd_133();
        break;
    default:
        /* Retail debug log stub (stripped printf in ROM). */
        if (effect_type < BH_DP_EFFECT_PERM_MIN) {
            osSyncPrintf("ERROR : Call to draw a permanent effect of normal type %d.\n", (s32)effect_type);
        } else {
            osSyncPrintf("ERROR : Call to draw a permanent effect of unknown type %d.\n", (s32)effect_type);
        }
        break;
    }
}

/* Renders all active dynamic, permanent, particle, and HUD effects for the current frame. */
void DestructiblesAnd_013(void) {
    void *order_raw = &gArenaWork_0429;
    const u8 *render_order = order_raw;
    void *dyn_raw = &gArenaWork_0364;
    const BhDpEffectSlot *dyn_slots = dyn_raw;
    void *perm_raw = &gArenaWork_0370;
    const BhDpEffectSlot *perm_slots = perm_raw;
    s32 i;

    gArenaWork_0351 = 0;
    HudAnd_024();
    HudAnd_058();
    DestructiblesAnd_009();
    DestructiblesAnd_093();

    BhDp_EmitGfxCmd(BH_DP_GFX_DP_PIPESYNC, 0U);
    BhDp_EmitGfxCmd(BH_DP_GFX_SP_CLEAR_GEOM, BH_DP_GFX_GEOM_ALL);
    BhDp_EmitGfxCmd(BH_DP_GFX_DP_SETOTHERMODE_H_14, 0U);
    BhDp_EmitGfxCmd(BH_DP_GFX_SP_SET_GEOM, BH_DP_GFX_GEOM_EFFECTS);
    BhDp_EmitGfxCmd(BH_DP_GFX_DP_SETOTHERMODE_L, BH_DP_GFX_RENDERMODE_EFFECTS);
    BhDp_EmitGfxCmd(BH_DP_GFX_DP_SETCOMBINE_HI, BH_DP_GFX_DP_SETCOMBINE_LO);
    BhDp_EmitGfxCmd(BH_DP_GFX_DP_PIPESYNC, 0U);

    DestructiblesAnd_026();
    HudAnd_039();

    for (i = 0; i < BH_DP_DYN_SLOT_COUNT; i++) {
        u8 slot_idx = render_order[i];

        if (gArenaWork_0412 >= BH_DP_VTX_MAX_LIMIT) {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf("AAARRRGH! EFFECTS HAVE REACHED MAX VERTICES - ABORT DRAWING THIS FRAME\n");
        } else if (gBhState_0483 != 0U) {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf("AAARRRGH! CAN'T DRAW EFFECTS - ABOUT TO OVERFLOW\n");
        } else if (slot_idx != BH_DP_SLOT_SKIP) {
            u8 effect_type = dyn_slots[slot_idx].effect_type;

            if (effect_type != BH_DP_EFFECT_TYPE_SKIP) {
                BhDp_DrawDynamicEffect(slot_idx, effect_type);
            }
        }
    }

    for (i = 0; i < BH_DP_PERM_SLOT_COUNT; i++) {
        if (gArenaWork_0412 >= BH_DP_VTX_MAX_LIMIT) {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf("AAARRRGH! EFFECTS HAVE REACHED MAX VERTICES - ABORT DRAWING THIS FRAME\n");
        } else if (gBhState_0483 != 0U) {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf("AAARRRGH! CAN'T DRAW EFFECTS - ABOUT TO OVERFLOW\n");
        } else {
            BhDp_DrawPermanentEffect(perm_slots[i].effect_type);
        }
    }

    if ((gBhState_0004 == BH_DP_MODE_GAME) && (BhDp_TestBitmaskPair(0, BH_DP_BIT_NO_HUD_OVERLAY) == 0)) {
        DestructiblesAnd_065();
    } else if ((gBhState_0004 == BH_DP_MODE_ALT) && (gBhState_0039 != BH_DP_SUBMODE_SKIP)) {
        DestructiblesAnd_066();
    }

    HudAnd_017();
    HudAnd_077();

    if ((s32)gGameData_0005 >= BH_DP_STAGE_OVERLAY_MIN) {
        DestructiblesAnd_068();
    }

    if (gArenaWork_0412 >= BH_DP_VTX_LOAD_MED_THRESH) {
        gArenaWork_0411 = BH_DP_LOAD_MED;
        return;
    }
    if (gArenaWork_0412 >= BH_DP_VTX_MAX_LIMIT) {
        gArenaWork_0411 = BH_DP_LOAD_HIGH;
        return;
    }
    gArenaWork_0411 = BH_DP_LOAD_NORMAL;
}

/* Clears all 80 smoke/spark particle slots and resets pool counters. */
void DestructiblesAnd_014(void) {
    BhDpParticle *particles = BhDp_GetParticles();
    s32 i;

    for (i = 0; i < BH_DP_PARTICLE_POOL_SIZE; i++) {
        particles[i].scale = 0;
    }

    gArenaWork_0420 = 0U;
    gArenaWork_0421 = 0U;
}

/* Allocates and initializes a smoke/spark particle slot, returning its index or 0xFF if full. */
u8 DestructiblesAnd_015(s16 pos_x, s16 pos_y, s16 pos_z, u8 kind, u16 scale) {
    BhDpParticle *particles = BhDp_GetParticles();
    void *beh_raw = &gGameData_0212;
    const BhDpParticleBehavior *behaviors = beh_raw;
    void *col_raw = &gGameData_0213;
    const BhDpParticleColor *colors = col_raw;
    u8 active_count = gArenaWork_0420;
    u8 slot_idx;
    BhDpParticle *particle;
    const BhDpParticleBehavior *behavior;
    const BhDpParticleColor *color;
    s32 scan_idx;

    if (((s32)active_count >= BH_DP_PARTICLE_POOL_SIZE) || (scale == 0U)) {
        return BH_DP_PARTICLE_NONE;
    }

    slot_idx = gArenaWork_0421;
    particle = &particles[slot_idx];
    behavior = &behaviors[kind];

    particle->kind = kind;
    particle->pos_x = pos_x;
    particle->pos_y = pos_y;
    particle->pos_z = pos_z;
    particle->delay = 0U;
    particle->scale = (s16)scale;
    particle->scale_delta = behavior->scale_delta;
    particle->vel_y = behavior->vel_y;
    particle->fade_rate = behavior->fade_rate;

    if (kind == BH_DP_PARTICLE_KIND_PALETTE) {
        particle->frame = 0U;
    } else {
        particle->frame = (u8)(Core_Routine_037() % (s32)behavior->frame_count);
    }

    color = &colors[kind];
    particle->alpha = color->alpha;
    particle->color_r = color->color_r;
    particle->color_g = color->color_g;
    particle->color_b = color->color_b;

    for (scan_idx = (s32)slot_idx; scan_idx < BH_DP_PARTICLE_POOL_SIZE; scan_idx++) {
        if (particles[scan_idx].scale == 0) {
            gArenaWork_0421 = (u8)scan_idx;
            break;
        }
    }

    gArenaWork_0420 = (u8)(active_count + 1U);
    return slot_idx;
}

/* Updates the world XYZ position of an active particle slot. */
void DestructiblesAnd_016(u8 slot_idx, s16 pos_x, s16 pos_y, s16 pos_z) {
    if (slot_idx != BH_DP_PARTICLE_NONE) {
        BhDpParticle *particle = &BhDp_GetParticles()[slot_idx];

        particle->pos_x = pos_x;
        particle->pos_y = pos_y;
        particle->pos_z = pos_z;
    }
}

/* Sets the RGB color channels of an active particle slot. */
void DestructiblesAnd_017(u8 slot_idx, s32 color_r, s32 color_g, s32 color_b) {
    if (slot_idx != BH_DP_PARTICLE_NONE) {
        BhDpParticle *particle = &BhDp_GetParticles()[slot_idx];

        particle->color_r = (u8)((u32)color_r & BH_DP_BYTE_MASK);
        particle->color_g = (u8)((u32)color_g & BH_DP_BYTE_MASK);
        particle->color_b = (u8)((u32)color_b & BH_DP_BYTE_MASK);
    }
}

/* Sets the scale of an active particle slot (low 8 bits). */
void DestructiblesAnd_018(u8 slot_idx, s32 scale) {
    if (slot_idx != BH_DP_PARTICLE_NONE) {
        BhDp_GetParticles()[slot_idx].scale = (s16)((u32)scale & BH_DP_BYTE_MASK);
    }
}

/* Sets the alpha opacity of an active particle slot. */
void DestructiblesAnd_019(u8 slot_idx, u8 alpha) {
    if (slot_idx != BH_DP_PARTICLE_NONE) {
        BhDp_GetParticles()[slot_idx].alpha = alpha;
    }
}

/* Sets the per-tick alpha fade rate of an active particle slot. */
void DestructiblesAnd_020(u8 slot_idx, s8 fade_rate) {
    if (slot_idx != BH_DP_PARTICLE_NONE) {
        BhDp_GetParticles()[slot_idx].fade_rate = fade_rate;
    }
}

/* Sets the per-tick scale delta and vertical velocity of an active particle slot. */
void DestructiblesAnd_021(u8 slot_idx, s8 scale_delta, s8 vel_y) {
    if (slot_idx != BH_DP_PARTICLE_NONE) {
        BhDpParticle *particle = &BhDp_GetParticles()[slot_idx];

        particle->scale_delta = scale_delta;
        particle->vel_y = vel_y;
    }
}

/* Sets the initial delay ticks before an active particle slot starts updating. */
void DestructiblesAnd_022(s32 slot_idx, s32 delay) {
    u8 idx = (u8)((u32)slot_idx & BH_DP_BYTE_MASK);

    if (idx != BH_DP_PARTICLE_NONE) {
        BhDp_GetParticles()[idx].delay = (u8)((u32)delay & BH_DP_BYTE_MASK);
    }
}

/* Frees a particle slot and updates the free-slot search hint and active count. */
void DestructiblesAnd_023(u8 slot_idx) {
    if (slot_idx != BH_DP_PARTICLE_NONE) {
        BhDp_GetParticles()[slot_idx].scale = 0;
        if (slot_idx < gArenaWork_0421) {
            gArenaWork_0421 = slot_idx;
        }
        gArenaWork_0420 = (u8)(gArenaWork_0420 - 1U);
    }
}

/* Retail debug stub that records and logs the 36-byte debug transform block at gBhConstFlt_0108. */
void DestructiblesAnd_024(s16 check_num) {
    void *xform_raw = &gBhConstFlt_0108;
    const BhDpDebugTransform *xform = xform_raw;

    /* Retail debug log stub (stripped printf in ROM). */
    osSyncPrintf("CheckNum: %d\n", (s32)check_num);
    gArenaWork_0430 = BhDp_PtrToAddr(xform_raw);

    osSyncPrintf(
        "further info: %d,%d,%d,%d,%d,%d,%d,%d\n",
        (s32)xform->info_0c[0], (s32)xform->info_0c[1],
        (s32)xform->info_0c[2], (s32)xform->info_0c[3],
        (s32)xform->info_0c[4], (s32)xform->info_0c[5],
        (s32)xform->info_0c[6], (s32)xform->info_0c[7]);
    osSyncPrintf(
        "further info: %d,%d,%d,%d,%d,%d,%d,%d\n",
        (s32)xform->info_14[0], (s32)xform->info_14[1],
        (s32)xform->info_14[2], (s32)xform->info_14[3],
        (s32)xform->info_14[4], (s32)xform->info_14[5],
        (s32)xform->info_14[6], (s32)xform->info_14[7]);
    osSyncPrintf(
        "further info: %d,%d,%d,%d,%d,%d,%d,%d\n",
        (s32)xform->info_1c[0], (s32)xform->info_1c[1],
        (s32)xform->info_1c[2], (s32)xform->info_1c[3],
        (s32)xform->info_1c[4], (s32)xform->info_1c[5],
        (s32)xform->info_1c[6], (s32)xform->info_1c[7]);
    osSyncPrintf(
        "trans[X] = %d,%d,%d,%d : %f\n",
        (s32)xform->trans.b[0], (s32)xform->trans.b[1],
        (s32)xform->trans.b[2], (s32)xform->trans.b[3],
        (f64)xform->trans.f[0]);
    osSyncPrintf(
        "trans[Y] = %d,%d,%d,%d : %f\n",
        (s32)xform->trans.b[4], (s32)xform->trans.b[5],
        (s32)xform->trans.b[6], (s32)xform->trans.b[7],
        (f64)xform->trans.f[1]);
    osSyncPrintf(
        "trans[Z] = %d,%d,%d,%d : ",
        (s32)xform->trans.b[8], (s32)xform->trans.b[9],
        (s32)xform->trans.b[10], (s32)xform->trans.b[11]);
    osSyncPrintf(" %f\n", (f64)xform->trans.f[2]);
    osSyncPrintf("---------------------------\n");
}
