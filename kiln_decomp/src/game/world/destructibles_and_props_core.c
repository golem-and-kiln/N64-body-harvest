/* Effect pool update/sort dispatchers, building fire extinguishing, billboard quad emission, and sun lens-flare rendering. */
#include "game_api.h"
#include "world/destructibles_and_props_core.h"

STATIC_ASSERT(sizeof(BhDpcColorRgb) == 3, "BhDpcColorRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhDpcGfxCmd) == 8, "BhDpcGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDpcVtx) == 16, "BhDpcVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhDpcBuildingSlot) == 0x18, "BhDpcBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhDpcBuildingTypeMaxHp) == 0x20, "BhDpcBuildingTypeMaxHp must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhDpcEffectSlot) == 0x0C, "BhDpcEffectSlot must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhDpcEffectUnit) == 0x1C, "BhDpcEffectUnit must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhDpcBillboardBasis) == 0x18, "BhDpcBillboardBasis must be 0x18 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhDpc_AddrToPtr(u32 addr) {
    BhDpcAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhDpc_PtrToAddr(void *ptr) {
    BhDpcAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the shared 0x1C-byte effect unit pool at gArenaWork_0024. */
static BhDpcEffectUnit *BhDpc_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the dynamic (gArenaWork_0364) or permanent (gArenaWork_0370) effect slot table. */
static BhDpcEffectSlot *BhDpc_GetEffectSlots(s32 is_permanent) {
    void *raw = (is_permanent != 0) ? &gArenaWork_0370 : &gArenaWork_0364;

    return raw;
}

/* Invokes HudAnd_134 with its 5-arg group-effect creation signature through the union bridge. */
static s16 BhDpc_CreateGroupEffect(
    void (*callback)(s16, s16),
    s16 duration,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z
) {
    BhDpcAddrConv bridge = { 0 };

    bridge.void_fn = HudAnd_134;
    return bridge.create_group_fn(callback, duration, pos_x, pos_y, pos_z);
}

/* Invokes PlayerControl_058 with its Vec3f * length signature through the union bridge. */
static f32 BhDpc_Vec3Length(f32 *vec) {
    BhDpcAddrConv bridge = { 0 };

    bridge.f32_void_fn = PlayerControl_058;
    return bridge.vec3_len_fn(vec);
}

/* Appends one 64-bit RSP/RDP display list command to gBhState_0023. */
static void BhDpc_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhDpc_AddrToPtr(gBhState_0023);
    BhDpcGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDpcGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits a 32x32 IA8 texture load and tile setup sequence into gBhState_0023. */
static void BhDpc_EmitIa8TileSetup(u8 *tex_segment) {
    u32 tex_phys = BhDpc_PtrToAddr(tex_segment) & BH_DPC_K0_PHYS_MASK;

    BhDpc_EmitGfxCmd(BH_DPC_GFX_PIPESYNC, 0U);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_SETTIMG_IA8, tex_phys);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_SETTILE_LOAD_IA8, BH_DPC_GFX_SETTILE_LOAD_W1);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_LOADSYNC, 0U);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_LOADBLOCK, BH_DPC_GFX_LOADBLOCK_32X32_IA8);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_PIPESYNC, 0U);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_SETTILE_DRAW_32, BH_DPC_GFX_SETTILE_DRAW_W1);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_SETTILESIZE, BH_DPC_GFX_SETTILESIZE_32X32);
}

/* Writes 4 vertices at gBhConstFlt_0103 + offsets[i] and emits a textured quad draw into gBhState_0023. */
static void BhDpc_EmitTexturedQuad(const Vec3f offsets[BH_DPC_QUAD_VERT_COUNT]) {
    void *vtx_raw = BhDpc_AddrToPtr(gBhState_0040);
    BhDpcVtx *vtx = vtx_raw;
    void *color_raw = BhDpc_AddrToPtr(gArenaWork_0357);
    const BhDpcColorRgb *color = color_raw;
    f32 cx = gBhConstFlt_0103;
    f32 cy = gBhConstFlt_0104;
    f32 cz = gBhConstFlt_0105;
    s16 tc_s_max = (s16)(gArenaWork_0359 << BH_DPC_TEX_COORD_SHIFT);
    s16 tc_t_max = (s16)(gArenaWork_0360 << BH_DPC_TEX_COORD_SHIFT);
    u8 alpha = gArenaWork_0358;
    u32 vtx_phys;
    s32 i;

    for (i = 0; i < BH_DPC_QUAD_VERT_COUNT; i++) {
        vtx[i].x = (s16)(s32)(cx + offsets[i].x);
        vtx[i].y = (s16)(s32)(cy + offsets[i].y);
        vtx[i].z = (s16)(s32)(cz + offsets[i].z);
        vtx[i].flag = 0U;
        vtx[i].s = ((i == 1) || (i == 2)) ? tc_s_max : 0;
        vtx[i].t = ((i == 2) || (i == 3)) ? tc_t_max : 0;
        vtx[i].r = color->r;
        vtx[i].g = color->g;
        vtx[i].b = color->b;
        vtx[i].a = alpha;
    }

    vtx_phys = gBhState_0040 & BH_DPC_K0_PHYS_MASK;
    gBhState_0040 += (u32)(BH_DPC_QUAD_VERT_COUNT * (s32)sizeof(BhDpcVtx));
    BhDpc_EmitGfxCmd(BH_DPC_GFX_VTX_4, vtx_phys);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_TRI2_QUAD, BH_DPC_GFX_TRI2_QUAD_W1);
}

/* Updates one dynamic effect slot (0..9) according to its archetype ID. */
static void BhDpc_UpdateDynamicEffect(u8 slot_idx, u8 effect_type) {
    if (effect_type == BH_DPC_FX_TYPE_FREE) {
        return;
    }

    switch ((BhDpcDynamicEffectType)effect_type) {
    case BH_DPC_FX_SMOKE_TRAIL:
        PlayerControl_082(slot_idx);
        break;
    case BH_DPC_FX_PHOTON_BURST:
        PlayerControl_087((s32)slot_idx);
        break;
    case BH_DPC_FX_ELECTRIC_ARC:
        HudAnd_013((s32)slot_idx);
        break;
    case BH_DPC_FX_SMOKE_PUFFS:
        HudAnd_027((s32)slot_idx);
        break;
    case BH_DPC_FX_SPURT:
        HudAnd_034((s32)slot_idx);
        break;
    case BH_DPC_FX_JET_STREAM:
        HudAnd_052((s32)slot_idx);
        break;
    case BH_DPC_FX_RIBBON_TRAIL:
        HudAnd_107((s32)slot_idx);
        break;
    case BH_DPC_FX_NUKE:
        HudAnd_112(slot_idx);
        break;
    case BH_DPC_FX_LIGHTNING:
        HudAnd_081(slot_idx);
        break;
    case BH_DPC_FX_BEAM_STREAM:
        HudAnd_061((s32)slot_idx);
        break;
    default:
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        if (effect_type >= BH_DPC_PERM_TYPE_MIN) {
            osSyncPrintf("ERROR : Tried to update a dynamic effect with permanent type %d!\n", (s32)effect_type);
        } else {
            osSyncPrintf("ERROR : Tried to update a dynamic effect with invalid type!\n", (s32)effect_type);
        }
        break;
    }
}

/* Updates one permanent effect pool (0x0A..0x1F) according to its archetype ID. */
static void BhDpc_UpdatePermanentEffect(s32 slot_idx, u8 effect_type) {
    if (effect_type == BH_DPC_FX_TYPE_FREE) {
        return;
    }

    switch ((BhDpcPermanentEffectType)effect_type) {
    case BH_DPC_PFX_BLAST_PUFF:
        HudAnd_008();
        break;
    case BH_DPC_PFX_SLOT_0B:
        HudAnd_016((s8)slot_idx);
        break;
    case BH_DPC_PFX_SLOT_0C:
        HudAnd_023();
        break;
    case BH_DPC_PFX_SLOT_0D:
        HudAnd_030();
        break;
    case BH_DPC_PFX_SLOT_0E:
        HudAnd_038();
        break;
    case BH_DPC_PFX_EXPAND_RING:
        HudAnd_042((s8)slot_idx);
        break;
    case BH_DPC_PFX_STARBURST:
        HudAnd_046();
        break;
    case BH_DPC_PFX_SLOT_11:
        HudAnd_072();
        break;
    case BH_DPC_PFX_SCORE_POPUP:
        HudAnd_064();
        break;
    case BH_DPC_PFX_SLOT_13:
        HudAnd_056();
        break;
    case BH_DPC_PFX_SLOT_14:
        HudAnd_068();
        break;
    case BH_DPC_PFX_BARRIER:
        HudAnd_085((s8)slot_idx);
        break;
    case BH_DPC_PFX_FIRE:
        HudAnd_003((s8)slot_idx);
        break;
    case BH_DPC_PFX_SLOT_17:
        HudAnd_089();
        break;
    case BH_DPC_PFX_ELECTRIC_BEAM:
        HudAnd_091();
        break;
    case BH_DPC_PFX_BEAM_TRAIL:
        HudAnd_097();
        break;
    case BH_DPC_PFX_TRIPLE_SPINNER:
        HudAnd_102();
        break;
    case BH_DPC_PFX_MINI_PHOTON:
        HudAnd_118();
        break;
    case BH_DPC_PFX_FIREBALL:
        HudAnd_123();
        break;
    case BH_DPC_PFX_WATER_DROPLET:
        HudAnd_126();
        break;
    case BH_DPC_PFX_MODEL:
        HudAnd_129();
        break;
    case BH_DPC_PFX_SLOT_1F:
        HudAnd_138();
        break;
    default:
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        if ((slot_idx < (s32)BH_DPC_PERM_TYPE_MIN) && (slot_idx >= 0)) {
            osSyncPrintf("ERROR : Tried to update a permanent effect with a normal type %d!\n", slot_idx);
        } else {
            osSyncPrintf("ERROR : Tried to update a permanent effect with invalid type!\n", slot_idx);
        }
        break;
    }
}

/* Spawns a timed sparkle group effect anchored above the active player/vehicle entity. */
void DestructiblesAnd_001(void) {
    s16 group_id = BhDpc_CreateGroupEffect(HudAnd_150, BH_DPC_SPARKLE_DURATION, 0, 0, 0);

    if (group_id != BH_DPC_UNIT_INVALID) {
        void *entity_raw = BhDpc_AddrToPtr(gBhState_0019);
        const BhDpcEntityPos *entity = entity_raw;
        u8 sprite_id = DestructiblesAnd_015(
            entity->pos_x,
            (s16)(entity->pos_y + BH_DPC_SPARKLE_Y_OFFSET),
            entity->pos_z,
            BH_DPC_SPARKLE_KIND,
            BH_DPC_SPARKLE_SCALE
        );

        HudAnd_135(group_id, BH_DPC_SPARKLE_SLOT_SPRITE, (s16)sprite_id);
    }
}

/* Advances fire-extinguishing progress and slow health regeneration on a burning building. */
void DestructiblesAnd_002(s32 bld_idx_raw) {
    u8 bld_idx = (u8)((u32)bld_idx_raw & BH_DPC_BYTE_MASK);
    void *buildings_raw = &gBhState_0015;
    BhDpcBuildingSlot *buildings = buildings_raw;
    BhDpcBuildingSlot *bld = &buildings[bld_idx];
    void *btypes_raw = &gArenaWork_0019;
    const BhDpcBuildingTypeMaxHp *btypes = btypes_raw;
    BhDpcEffectUnit *units = BhDpc_GetUnits();
    s16 regen_cap = (s16)(btypes[bld->type_id].max_health >> 2);
    s16 unit_idx = gArenaWork_0386;

    if ((bld->flags & BH_DPC_BLD_FLAG_BURNING) == 0U) {
        return;
    }

    while ((unit_idx != BH_DPC_UNIT_LIST_TAIL) && (unit_idx != BH_DPC_UNIT_LIST_EMPTY)) {
        BhDpcEffectUnit *head = &units[unit_idx];

        if ((s32)bld_idx == (s32)head->data.bld_fire.building_idx) {
            u8 progress = head->data.bld_fire.extinguish_prog;

            if ((s32)progress >= BH_DPC_BLD_EXTINGUISH_DONE) {
                PlayerControl_078(unit_idx, BH_DPC_BLD_FIRE_SLOT, BH_DPC_BLD_FIRE_POOL_PERM);
                bld->health = (s8)regen_cap;
                bld->flags &= ~BH_DPC_BLD_FLAG_BURNING;
            } else {
                head->data.bld_fire.extinguish_prog = (u8)(progress + BH_DPC_BLD_EXTINGUISH_STEP);
            }
            unit_idx = BH_DPC_UNIT_LIST_TAIL;
        } else {
            BhDpcEffectUnit *tail = &units[head->next_unit];

            unit_idx = tail->next_unit;
        }
    }

    if ((gBhState_0017 & BH_DPC_BLD_REGEN_TICK_MASK) == 0U) {
        s8 cur_hp = bld->health;

        if (regen_cap >= (s16)cur_hp) {
            bld->health = (s8)(cur_hp + 1);
        }
    }
}

/* Ticks all active dynamic (0..29) and permanent (0..21) effect pools. */
void DestructiblesAnd_003(void) {
    const BhDpcEffectSlot *dyn_slots = BhDpc_GetEffectSlots(0);
    const BhDpcEffectSlot *perm_slots = BhDpc_GetEffectSlots(1);
    s32 i;

    for (i = 0; i < BH_DPC_DYN_SLOT_COUNT; i++) {
        BhDpc_UpdateDynamicEffect((u8)i, dyn_slots[i].effect_type);
    }

    for (i = 0; i < BH_DPC_PERM_SLOT_COUNT; i++) {
        BhDpc_UpdatePermanentEffect(i, perm_slots[i].effect_type);
    }
}

/* Emits a randomized burst of 1..3 spurt particles for a dynamic spurt effect slot. */
void DestructiblesAnd_004(s32 slot_idx_raw) {
    u8 slot_idx = (u8)((u32)slot_idx_raw & BH_DPC_BYTE_MASK);
    const BhDpcEffectSlot *dyn_slots = BhDpc_GetEffectSlots(0);
    u8 burst_count = (u8)((Core_Routine_037() % BH_DPC_SPURT_BURST_MOD) + 1);
    u8 i;

    for (i = 0U; i < burst_count; i++) {
        if ((s32)dyn_slots[slot_idx].unit_count < BH_DPC_SPURT_MAX_UNITS) {
            HudAnd_032((s32)slot_idx);
        }
    }
}

/* Emits an axis-aligned horizontal (XZ) textured quad centered at gBhConstFlt_0103. */
void DestructiblesAnd_005(void) {
    f32 s = gBhConstFlt_0106;
    Vec3f offsets[BH_DPC_QUAD_VERT_COUNT];

    offsets[0].x = s;
    offsets[0].y = 0.0f;
    offsets[0].z = s;
    offsets[1].x = -s;
    offsets[1].y = 0.0f;
    offsets[1].z = s;
    offsets[2].x = -s;
    offsets[2].y = 0.0f;
    offsets[2].z = -s;
    offsets[3].x = s;
    offsets[3].y = 0.0f;
    offsets[3].z = -s;
    BhDpc_EmitTexturedQuad(offsets);
}

/* Emits a camera-facing billboard textured quad using the basis vectors at gArenaWork_0344. */
void DestructiblesAnd_006(void) {
    void *basis_raw = &gArenaWork_0344;
    const BhDpcBillboardBasis *basis = basis_raw;
    f32 s = gBhConstFlt_0106;
    Vec3f offsets[BH_DPC_QUAD_VERT_COUNT];

    offsets[0].x = s * basis->diag_a.x;
    offsets[0].y = s * basis->diag_a.y;
    offsets[0].z = s * basis->diag_a.z;
    offsets[1].x = s * basis->diag_b.x;
    offsets[1].y = s * basis->diag_b.y;
    offsets[1].z = s * basis->diag_b.z;
    offsets[2].x = -offsets[0].x;
    offsets[2].y = -offsets[0].y;
    offsets[2].z = -offsets[0].z;
    offsets[3].x = -offsets[1].x;
    offsets[3].y = -offsets[1].y;
    offsets[3].z = -offsets[1].z;
    BhDpc_EmitTexturedQuad(offsets);
}

/* Emits an axis-aligned vertical (XY) textured quad centered at gBhConstFlt_0103. */
void DestructiblesAnd_007(void) {
    f32 s = gBhConstFlt_0106;
    Vec3f offsets[BH_DPC_QUAD_VERT_COUNT];

    offsets[0].x = s;
    offsets[0].y = s;
    offsets[0].z = 0.0f;
    offsets[1].x = -s;
    offsets[1].y = s;
    offsets[1].z = 0.0f;
    offsets[2].x = -s;
    offsets[2].y = -s;
    offsets[2].z = 0.0f;
    offsets[3].x = s;
    offsets[3].y = -s;
    offsets[3].z = 0.0f;
    BhDpc_EmitTexturedQuad(offsets);
}

/* Emits an axis-aligned vertical (YZ) textured quad centered at gBhConstFlt_0103. */
void DestructiblesAnd_008(void) {
    f32 s = gBhConstFlt_0106;
    Vec3f offsets[BH_DPC_QUAD_VERT_COUNT];

    offsets[0].x = 0.0f;
    offsets[0].y = s;
    offsets[0].z = s;
    offsets[1].x = 0.0f;
    offsets[1].y = s;
    offsets[1].z = -s;
    offsets[2].x = 0.0f;
    offsets[2].y = -s;
    offsets[2].z = -s;
    offsets[3].x = 0.0f;
    offsets[3].y = -s;
    offsets[3].z = s;
    BhDpc_EmitTexturedQuad(offsets);
}

/* Sorts active dynamic effect slots (0..29) by camera distance into gArenaWork_0429 (farthest first). */
void DestructiblesAnd_009(void) {
    const BhDpcEffectSlot *dyn_slots = BhDpc_GetEffectSlots(0);
    const BhDpcEffectUnit *units = BhDpc_GetUnits();
    void *cam_pos_raw = &gArenaWork_0353;
    const Vec3f *cam_pos = cam_pos_raw;
    void *order_raw = &gArenaWork_0429;
    u8 *render_order = order_raw;
    f32 distances[BH_DPC_DYN_SLOT_COUNT];
    s32 back_idx = BH_DPC_DYN_SLOT_COUNT - 1;
    s32 i;

    for (i = 0; i < BH_DPC_DYN_SLOT_COUNT; i++) {
        const BhDpcEffectSlot *slot = &dyn_slots[i];
        u8 effect_type = slot->effect_type;

        render_order[i] = BH_DPC_SORT_EMPTY;
        if (effect_type == BH_DPC_FX_TYPE_FREE) {
            distances[i] = BH_DPC_DIST_FREE;
        } else if ((slot->flags & BH_DPC_FX_FLAG_SORTABLE) == 0U) {
            distances[i] = BH_DPC_DIST_UNSORTED;
        } else {
            s16 unit_idx;

            switch ((BhDpcDynamicEffectType)effect_type) {
            case BH_DPC_FX_SMOKE_TRAIL:
            case BH_DPC_FX_PHOTON_BURST:
                unit_idx = slot->anchor_unit;
                break;
            case BH_DPC_FX_JET_STREAM:
                unit_idx = slot->head_unit;
                break;
            default:
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("EFFECTS WARNING : Trying to sort unsortable effect\n");
                distances[i] = BH_DPC_DIST_FREE;
                unit_idx = BH_DPC_UNIT_LIST_EMPTY;
                break;
            }

            if (unit_idx != BH_DPC_UNIT_LIST_EMPTY) {
                const BhDpcEffectUnit *unit = &units[unit_idx];
                f32 dx = (f32)unit->data.pos.pos_x - (cam_pos->x * BH_DPC_WORLD_POS_SCALE);
                f32 dz = (f32)unit->data.pos.pos_z - (cam_pos->z * BH_DPC_WORLD_POS_SCALE);

                distances[i] = sqrtf((dx * dx) + (dz * dz));
            }
        }
    }

    for (i = 0; i < BH_DPC_DYN_SLOT_COUNT; i++) {
        f32 dist = distances[i];

        if (dist == BH_DPC_DIST_FREE) {
            continue;
        }

        if (dist == BH_DPC_DIST_UNSORTED) {
            render_order[back_idx] = (u8)i;
            back_idx = (back_idx - 1) & (s32)BH_DPC_BYTE_MASK;
        } else {
            s32 j;

            for (j = 0; j < BH_DPC_DYN_SLOT_COUNT; j++) {
                u8 existing = render_order[j];

                if (existing == BH_DPC_SORT_EMPTY) {
                    render_order[j] = (u8)i;
                    break;
                }

                if (distances[existing] < dist) {
                    if (j < back_idx) {
                        s32 k = back_idx;

                        do {
                            s32 prev_k = (k - 1) & (s32)BH_DPC_BYTE_MASK;

                            render_order[k] = render_order[prev_k];
                            k = prev_k;
                        } while (j < k);
                    }
                    render_order[j] = (u8)i;
                    break;
                }
            }
        }
    }
}

/* Emits a 5-vertex camera-billboarded diamond fan with separate outer and center RGB colors. */
void DestructiblesAnd_010(f32 *center_pos, void *outer_rgb, u8 *inner_rgb, u16 radius, u8 alpha) {
    void *center_raw = center_pos;
    const Vec3f *center = center_raw;
    const BhDpcColorRgb *outer_color = outer_rgb;
    void *inner_raw = inner_rgb;
    const BhDpcColorRgb *inner_color = inner_raw;
    void *basis_raw = &gArenaWork_0344;
    const BhDpcBillboardBasis *basis = basis_raw;
    void *vtx_raw = BhDpc_AddrToPtr(gBhState_0040);
    BhDpcVtx *vtx = vtx_raw;
    f32 scale = (f32)radius;
    f32 ax = scale * basis->diag_a.x;
    f32 ay = scale * basis->diag_a.y;
    f32 az = scale * basis->diag_a.z;
    f32 bx = scale * basis->diag_b.x;
    f32 by = scale * basis->diag_b.y;
    f32 bz = scale * basis->diag_b.z;
    u32 vtx_phys;

    vtx[0].x = (s16)(s32)(center->x + ax);
    vtx[0].y = (s16)(s32)(center->y + ay);
    vtx[0].z = (s16)(s32)(center->z + az);
    vtx[0].flag = 0U;
    vtx[0].s = 0;
    vtx[0].t = 0;
    vtx[0].r = outer_color->r;
    vtx[0].g = outer_color->g;
    vtx[0].b = outer_color->b;
    vtx[0].a = alpha;

    vtx[1].x = (s16)(s32)(center->x + bx);
    vtx[1].y = (s16)(s32)(center->y + by);
    vtx[1].z = (s16)(s32)(center->z + bz);
    vtx[1].flag = 0U;
    vtx[1].s = BH_DPC_FAN_OUTER_TC;
    vtx[1].t = 0;
    vtx[1].r = outer_color->r;
    vtx[1].g = outer_color->g;
    vtx[1].b = outer_color->b;
    vtx[1].a = alpha;

    vtx[2].x = (s16)(s32)(center->x - ax);
    vtx[2].y = (s16)(s32)(center->y - ay);
    vtx[2].z = (s16)(s32)(center->z - az);
    vtx[2].flag = 0U;
    vtx[2].s = BH_DPC_FAN_OUTER_TC;
    vtx[2].t = BH_DPC_FAN_OUTER_TC;
    vtx[2].r = outer_color->r;
    vtx[2].g = outer_color->g;
    vtx[2].b = outer_color->b;
    vtx[2].a = alpha;

    vtx[3].x = (s16)(s32)(center->x - bx);
    vtx[3].y = (s16)(s32)(center->y - by);
    vtx[3].z = (s16)(s32)(center->z - bz);
    vtx[3].flag = 0U;
    vtx[3].s = 0;
    vtx[3].t = BH_DPC_FAN_OUTER_TC;
    vtx[3].r = outer_color->r;
    vtx[3].g = outer_color->g;
    vtx[3].b = outer_color->b;
    vtx[3].a = alpha;

    vtx[4].x = (s16)(s32)center->x;
    vtx[4].y = (s16)(s32)center->y;
    vtx[4].z = (s16)(s32)center->z;
    vtx[4].flag = 0U;
    vtx[4].s = BH_DPC_FAN_CENTER_TC;
    vtx[4].t = BH_DPC_FAN_CENTER_TC;
    vtx[4].r = inner_color->r;
    vtx[4].g = inner_color->g;
    vtx[4].b = inner_color->b;
    vtx[4].a = alpha;

    vtx_phys = gBhState_0040 & BH_DPC_K0_PHYS_MASK;
    gBhState_0040 += (u32)(BH_DPC_FAN_VERT_COUNT * (s32)sizeof(BhDpcVtx));
    BhDpc_EmitGfxCmd(BH_DPC_GFX_VTX_5, vtx_phys);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_TRI2_FAN_0, BH_DPC_GFX_TRI2_FAN_0_W1);
    BhDpc_EmitGfxCmd(BH_DPC_GFX_TRI2_FAN_1, BH_DPC_GFX_TRI2_FAN_1_W1);
}

/* Computes sun/light glare screen-flash opacity and emits lens-flare billboard sprites along the camera ray. */
void DestructiblesAnd_011(f32 *light_pos, f32 cam_dist, s8 intensity_pct, s32 unused_arg) {
    void *light_raw = light_pos;
    const Vec3f *light = light_raw;
    void *cam_dir_init_raw = &gArenaWork_0352;
    const Vec3f *cam_dir_init = cam_dir_init_raw;
    void *cam_pos_raw = &gArenaWork_0353;
    const Vec3f *cam_pos = cam_pos_raw;
    Vec3f cam_dir;
    Vec3f to_cam;
    f32 to_cam_len;
    f32 dot_val;
    f64 half_angle_deg;
    f32 angle_deg;
    f64 angle_deg_d;
    u8 glare_alpha = 0U;
    u8 cur_flash;

    (void)unused_arg;

    gArenaWork_0359 = BH_DPC_FLARE_TILE_DIM;
    gArenaWork_0360 = BH_DPC_FLARE_TILE_DIM;

    cam_dir = *cam_dir_init;
    PlayerControl_059(&cam_dir.x, &cam_dir.x);

    to_cam.x = (cam_pos->x * BH_DPC_WORLD_POS_SCALE) - light->x;
    to_cam.y = (cam_pos->y * BH_DPC_WORLD_POS_SCALE) - light->y;
    to_cam.z = (cam_pos->z * BH_DPC_WORLD_POS_SCALE) - light->z;
    to_cam_len = BhDpc_Vec3Length(&to_cam.x);
    PlayerControl_059(&to_cam.x, &to_cam.x);

    dot_val = PlayerControl_060(&to_cam.x, &cam_dir.x);
    half_angle_deg =
        ((f64)(f32)(s16)(BH_DPC_FLARE_QUARTER_TURN - Core_Routine_033(dot_val)) * BH_DPC_FLARE_TRIG_HALF_DEG) /
        BH_DPC_FLARE_TRIG_SCALE;
    if (half_angle_deg <= BH_DPC_FLARE_TRIG_HALF_DEG) {
        angle_deg = (f32)(BH_DPC_FLARE_TRIG_HALF_DEG - half_angle_deg);
    } else {
        angle_deg = (f32)(-(BH_DPC_FLARE_TRIG_HALF_DEG - half_angle_deg));
    }

    angle_deg_d = (f64)angle_deg;
    if (angle_deg_d < BH_DPC_FLARE_CONE_FULL_DEG) {
        glare_alpha = BH_DPC_FLARE_ALPHA_OPAQUE;
    } else if (angle_deg_d < BH_DPC_FLARE_CONE_MID_DEG) {
        glare_alpha = (u8)(u32)((f64)(f32)(BH_DPC_FLARE_CONE_MID_DEG - angle_deg_d) * BH_DPC_FLARE_MID_SLOPE);
    }

    if ((cam_dist <= BH_DPC_FLARE_DIST_NEAR) && (angle_deg < BH_DPC_FLARE_CONE_NEAR_DEG)) {
        glare_alpha = BH_DPC_FLARE_ALPHA_OPAQUE;
    }

    if ((cam_dist > BH_DPC_FLARE_DIST_MID) && (cam_dist <= BH_DPC_FLARE_DIST_MAX)) {
        glare_alpha = (u8)(u32)((f32)glare_alpha *
            (f32)(BH_DPC_FLARE_DIST_INV_SPAN * (f64)(BH_DPC_FLARE_DIST_FALLOFF_F - cam_dist)));
    } else if (cam_dist > BH_DPC_FLARE_DIST_MAX) {
        glare_alpha = 0U;
    }

    if ((s32)intensity_pct != -1) {
        glare_alpha = (u8)(u32)(((f32)glare_alpha * (f32)intensity_pct) / BH_DPC_FLARE_PCT_DIV);
    }

    cur_flash = (u8)gGameData_0005;
    if ((s32)cur_flash < (s32)glare_alpha) {
        gGameData_0005 = (s8)glare_alpha;
        cur_flash = glare_alpha;
    }
    if ((s32)cur_flash >= BH_DPC_FLARE_FLASH_CAP_CHECK) {
        gGameData_0005 = (s8)BH_DPC_FLARE_FLASH_MAX;
    }

    if ((angle_deg < BH_DPC_FLARE_CONE_MAX_DEG) &&
        (angle_deg_d > BH_DPC_FLARE_CONE_FULL_DEG) &&
        (cam_dist < BH_DPC_FLARE_DIST_MAX)) {
        Vec3f proj;
        Vec3f axis_pt;
        Vec3f flare_ray;
        u16 base_fade = (u16)(u32)((BH_DPC_FLARE_DIST_FALLOFF_BASE - (f64)cam_dist) / BH_DPC_FLARE_ALPHA_SCALE_DIV);
        u16 flare_alpha;
        u16 base_radius;
        f32 base_radius_f;
        void *flt_scales_raw = &gGameFlt_0041;
        const f32 *lens_scales = flt_scales_raw;
        void *flt_offsets_raw = &gGameFlt_0042;
        const f32 *lens_offsets = flt_offsets_raw;
        void *colors_raw = &gGameData_0228;
        const BhDpcColorRgb *lens_colors = colors_raw;
        BhDpcColorRgb disc_color;
        s32 i;

        PlayerControl_063(2.0f * dot_val, &cam_dir.x, &proj.x);
        PlayerControl_061(&to_cam.x, &proj.x, &to_cam.x);
        PlayerControl_063(to_cam_len, &to_cam.x, &axis_pt.x);

        axis_pt.x += cam_pos->x * BH_DPC_WORLD_POS_SCALE;
        axis_pt.y += cam_pos->y * BH_DPC_WORLD_POS_SCALE;
        axis_pt.z += cam_pos->z * BH_DPC_WORLD_POS_SCALE;

        flare_ray.x = light->x - axis_pt.x;
        flare_ray.y = light->y - axis_pt.y;
        flare_ray.z = light->z - axis_pt.z;

        BhDpc_EmitGfxCmd(BH_DPC_GFX_PIPESYNC, 0U);
        BhDpc_EmitGfxCmd(BH_DPC_GFX_SETCOMBINE_FLARE_W0, BH_DPC_GFX_SETCOMBINE_FLARE_W1);
        BhDpc_EmitGfxCmd(BH_DPC_GFX_SETOTHERMODE_L, BH_DPC_GFX_RM_FLARE);
        BhDpc_EmitIa8TileSetup(gRspSegment_0026);

        if (angle_deg_d < BH_DPC_FLARE_CONE_MID_DEG) {
            flare_alpha = (u16)(u32)((f32)base_fade * (BH_DPC_FLARE_INV_255 * (f32)(BH_DPC_FLARE_ALPHA_OPAQUE - glare_alpha)));
        } else {
            flare_alpha = (u16)(u32)((f32)base_fade / (angle_deg / BH_DPC_FLARE_CONE_NORM_DIV));
        }

        if ((u32)flare_alpha >= BH_DPC_FLARE_ALPHA_LIMIT) {
            flare_alpha = (u16)BH_DPC_FLARE_ALPHA_OPAQUE;
        }

        base_radius = (u16)(u32)(cam_dist / BH_DPC_FLARE_BASE_RADIUS_DIV);
        base_radius_f = (f32)base_radius;

        for (i = 0; i < BH_DPC_FLARE_DISC_COUNT; i++) {
            u16 disc_radius = (u16)(u32)(lens_scales[i] * base_radius_f);
            f32 offset_t = lens_offsets[i];

            disc_color = lens_colors[i];
            gBhConstFlt_0103 = light->x - (offset_t * (flare_ray.x / BH_DPC_FLARE_RAY_QUARTER));
            gBhConstFlt_0104 = light->y - (offset_t * (flare_ray.y / BH_DPC_FLARE_RAY_QUARTER));
            gBhConstFlt_0105 = light->z - (offset_t * (flare_ray.z / BH_DPC_FLARE_RAY_QUARTER));
            gArenaWork_0357 = BhDpc_PtrToAddr(&disc_color);
            gBhConstFlt_0106 = (f32)disc_radius;
            gArenaWork_0358 = (u8)(flare_alpha & BH_DPC_BYTE_MASK);
            DestructiblesAnd_006();
        }

        BhDpc_EmitIa8TileSetup(gRspSegment_0027);

        gBhConstFlt_0103 = (f32)((f64)light->x + ((f64)(flare_ray.x / BH_DPC_FLARE_RAY_THIRD) * BH_DPC_FLARE_HALO_OFFSET_0));
        gBhConstFlt_0104 = (f32)((f64)light->y + ((f64)(flare_ray.y / BH_DPC_FLARE_RAY_THIRD) * BH_DPC_FLARE_HALO_OFFSET_0));
        gBhConstFlt_0105 = (f32)((f64)light->z + ((f64)(flare_ray.z / BH_DPC_FLARE_RAY_THIRD) * BH_DPC_FLARE_HALO_OFFSET_0));
        gArenaWork_0357 = BhDpc_PtrToAddr(&gArenaWork_0348);
        gBhConstFlt_0106 = (f32)(u16)(u32)(base_radius_f * 1.0f);
        gArenaWork_0358 = (u8)(flare_alpha & BH_DPC_BYTE_MASK);
        DestructiblesAnd_006();

        gBhConstFlt_0103 = light->x + ((flare_ray.x / BH_DPC_FLARE_RAY_THIRD) * BH_DPC_FLARE_HALO_OFFSET_1);
        gBhConstFlt_0104 = light->y + ((flare_ray.y / BH_DPC_FLARE_RAY_THIRD) * BH_DPC_FLARE_HALO_OFFSET_1);
        gBhConstFlt_0105 = light->z + ((flare_ray.z / BH_DPC_FLARE_RAY_THIRD) * BH_DPC_FLARE_HALO_OFFSET_1);
        gBhConstFlt_0106 = (f32)(u16)(u32)((f64)base_radius_f * BH_DPC_FLARE_HALO_SCALE_1);
        DestructiblesAnd_006();
    }
}

/* Resets the frame vertex counter and renders all active ground and water splatter decals. */
void DestructiblesAnd_012(void) {
    gArenaWork_0412 = 0;
    HudAnd_031();
}
