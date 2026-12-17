/* Beam slot allocation/decay, energy shield dome management and rendering, and ambient flock cluster spawning. */
#include "game_api.h"
#include "world/destructibles_and_props_handlers.h"

STATIC_ASSERT(sizeof(BhDestrHndGfxCmd) == 0x08, "BhDestrHndGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDestrHndBeamSlot) == 0x18, "BhDestrHndBeamSlot must be 24 bytes");
STATIC_ASSERT(sizeof(BhShieldEntry) == 0x03, "BhShieldEntry must be 3 bytes");
STATIC_ASSERT(sizeof(BhShieldVehicleSlot) == 0x5C, "BhShieldVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhShieldVehicleSpec) == 0x70, "BhShieldVehicleSpec must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhShieldBuildingSlot) == 0x18, "BhShieldBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhShieldBuildingSpec) == 0x20, "BhShieldBuildingSpec must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhFlockNode) == 0x1C, "BhFlockNode must be 28 bytes");
STATIC_ASSERT(sizeof(BhFlockCluster) == 0x1EC, "BhFlockCluster must be 0x1EC bytes");
STATIC_ASSERT(offsetof(BhFlockCluster, node_count) == 0x1E6, "BhFlockCluster.node_count must be at 0x1E6");

/* Converts a 32-bit guest virtual address integer into a generic pointer without casts. */
static void *BhDestrHnd_AddrToPtr(u32 addr) {
    BhDestrHndAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit guest virtual address integer without casts. */
static u32 BhDestrHnd_PtrToAddr(void *ptr) {
    BhDestrHndAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Appends one 64-bit RSP/RDP display list command to gBhState_0023. */
static void BhDestrHnd_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhDestrHnd_AddrToPtr(gBhState_0023);
    BhDestrHndGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDestrHndGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Finds a free beam slot in gArenaWork_0340 or evicts the oldest active slot. */
static BhDestrHndBeamSlot *BhDestrHnd_AllocBeamSlot(void) {
    void *slots_raw = &gArenaWork_0340;
    BhDestrHndBeamSlot *slots = slots_raw;
    const void *max_age_raw = &gGameData_0202;
    const u8 *max_age_ptr = max_age_raw;
    s32 i;

    for (i = 0; i < BH_BEAM_POOL_COUNT; i++) {
        if (slots[i].kind == BH_DESTR_BEAM_FREE) {
            return &slots[i];
        }
    }

    {
        u8 best_age = *max_age_ptr;
        u8 best_idx = 0U;

        for (i = 0; i < BH_BEAM_POOL_COUNT; i++) {
            if ((s32)best_age >= (s32)slots[i].age) {
                best_idx = (u8)i;
                best_age = (u8)slots[i].age;
            }
        }

        return &slots[best_idx];
    }
}

/* Sets or clears the shield-active flag bit on a vehicle or building slot. */
static void BhDestrHnd_SetTargetShieldFlag(u8 kind, u8 slot_idx, s32 enable) {
    if (kind == BH_SHIELD_TARGET_VEHICLE) {
        void *vehicles_raw = &gBhState_0011;
        BhShieldVehicleSlot *vehicles = vehicles_raw;

        if (enable != 0) {
            vehicles[slot_idx].shield_flags =
                (u16)(vehicles[slot_idx].shield_flags | BH_SHIELD_VEH_FLAG_ACTIVE);
        } else {
            vehicles[slot_idx].shield_flags =
                (u16)(vehicles[slot_idx].shield_flags & ~BH_SHIELD_VEH_FLAG_ACTIVE);
        }
    } else if (kind == BH_SHIELD_TARGET_BUILDING) {
        void *buildings_raw = &gBhState_0015;
        BhShieldBuildingSlot *buildings = buildings_raw;

        if (enable != 0) {
            buildings[slot_idx].flags_08 |= BH_SHIELD_BLDG_FLAG_ACTIVE;
        } else {
            buildings[slot_idx].flags_08 &= ~BH_SHIELD_BLDG_FLAG_ACTIVE;
        }
    }
}

/* Shifts subsequent entries down over a removed shield slot and decrements gArenaWork_0338. */
static s32 BhDestrHnd_CompactShieldEntry(s32 removed_idx) {
    void *shields_raw = &gArenaWork_0339;
    BhShieldEntry *shields = shields_raw;
    s32 new_count = (s32)gArenaWork_0338 - 1;
    s32 j = removed_idx;

    while (j < new_count) {
        shields[j] = shields[j + 1];
        j++;
    }

    gArenaWork_0338 = (s16)new_count;
    return j;
}

/* Advances every active beam slot's age countdown and frees expired slots in gArenaWork_0340. */
void DestructiblesAnd_073(void) {
    void *slots_raw = &gArenaWork_0340;
    BhDestrHndBeamSlot *slots = slots_raw;
    s32 i;

    for (i = 0; i < BH_BEAM_POOL_COUNT; i++) {
        s16 kind = slots[i].kind;

        if ((kind == BH_DESTR_BEAM_SEGMENT) || (kind == BH_DESTR_BEAM_TARGETED)) {
            slots[i].age = (s16)(slots[i].age - 1);
            if (slots[i].age <= 0) {
                slots[i].kind = BH_DESTR_BEAM_FREE;
            }
        }
    }
}

/* Allocates a segment beam slot in gArenaWork_0340 and triggers terrain lighting along the beam. */
void DestructiblesAnd_074(
    s16 start_x,
    s16 start_y,
    s16 start_z,
    s16 end_x,
    s16 end_y,
    s16 end_z,
    u8 beam_kind
) {
    const void *light_raw = &gGameData_0237;
    const u8 *light_src = light_raw;
    const void *lifetimes_raw = &gGameData_0201;
    const u8 *lifetimes = lifetimes_raw;
    u8 light_rgb[BH_BEAM_LIGHT_RGB_BYTES];
    s16 start_xz[BH_BEAM_XZ_COORD_COUNT];
    s16 end_xz[BH_BEAM_XZ_COORD_COUNT];
    BhDestrHndBeamSlot *slot = BhDestrHnd_AllocBeamSlot();

    light_rgb[0] = light_src[0];
    light_rgb[1] = light_src[1];
    light_rgb[2] = light_src[2];

    start_xz[0] = start_x;
    start_xz[1] = start_z;
    end_xz[0] = end_x;
    end_xz[1] = end_z;

    slot->alt_blend = 0;
    slot->beam_kind = beam_kind;
    slot->kind = BH_DESTR_BEAM_SEGMENT;
    slot->age = (s16)lifetimes[beam_kind];
    slot->start_x = start_x;
    slot->start_y = start_y;
    slot->mid.seg.start_z = start_z;
    slot->mid.seg.end_x = end_x;
    slot->end_y = end_y;
    slot->end_z = end_z;

    TerrainCollision_111(start_xz, end_xz, light_rgb);
}

/* Allocates a targeted beam slot in gArenaWork_0340 pointing at an actor or muzzle record. */
void DestructiblesAnd_075(s16 *target_ptr, s16 unused_param) {
    BhDestrHndBeamSlot *slot = BhDestrHnd_AllocBeamSlot();

    (void)unused_param;
    slot->age = BH_BEAM_TARGETED_AGE;
    slot->mid.target_ptr = BhDestrHnd_PtrToAddr(target_ptr);
    slot->kind = BH_DESTR_BEAM_TARGETED;
}

/* No-op destructibles handler stub kept for table/caller compatibility. */
void DestructiblesAnd_076(s32 param0, s32 param1) {
    (void)param0;
    (void)param1;
}

/* Resets the active energy shield count in gArenaWork_0338 to zero. */
void DestructiblesAnd_077(void) {
    gArenaWork_0338 = 0;
}

/* Builds RSP/RDP display list commands and model matrices for all active energy shield domes. */
void DestructiblesAnd_078(void) {
    const void *shields_raw = &gArenaWork_0339;
    const BhShieldEntry *shields = shields_raw;
    const void *vehicles_raw = &gBhState_0011;
    const BhShieldVehicleSlot *vehicles = vehicles_raw;
    const void *veh_specs_raw = &gArenaWork_0018;
    const BhShieldVehicleSpec *veh_specs = veh_specs_raw;
    const void *buildings_raw = &gBhState_0015;
    const BhShieldBuildingSlot *buildings = buildings_raw;
    const void *bldg_specs_raw = &gArenaWork_0845;
    const BhShieldBuildingSpec *bldg_specs = bldg_specs_raw;
    s32 anim_phase = (s32)((gBhState_0017 * 4U) & 0xFFU);
    s32 i;

    BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_PIPESYNC, 0U);
    BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_SETOTHERMODE_L, BH_SHIELD_GFX_RENDERMODE_VAL);
    BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_SETGEOMMODE, BH_SHIELD_GFX_SETGEOM_VAL);

    for (i = 0; i < (s32)gArenaWork_0338; i = (i + 1) & 0xFF) {
        const BhShieldEntry *entry = &shields[i];
        u8 kind = entry->kind;
        s16 pos[3];
        s16 rot[3];
        s16 scale[3];
        s16 base_size;
        s16 alpha_base = BH_SHIELD_FLASH_TICKS;
        s32 pulse_off;
        s32 abs_pulse;
        s32 prim_alpha;
        s32 tex_frame;
        u32 tex_addr;
        void *mtx_raw;
        s32 *mtx_ptr;

        if (kind == BH_SHIELD_TARGET_NONE) {
            continue;
        }

        pulse_off = BH_SHIELD_PULSE_HALF_PERIOD - (anim_phase / 2);
        if (kind == BH_SHIELD_TARGET_VEHICLE) {
            const BhShieldVehicleSlot *veh = &vehicles[entry->slot_idx];

            pos[0] = veh->pos_x;
            pos[1] = veh->pos_y;
            pos[2] = veh->pos_z;
            base_size = (s16)(veh_specs[veh->type_id].shield_radius * BH_SHIELD_VEH_SIZE_SCALE);
        } else {
            const BhShieldBuildingSlot *bld = &buildings[entry->slot_idx];

            pos[0] = bld->pos_x;
            pos[1] = bld->pos_y;
            pos[2] = bld->pos_z;
            base_size = (s16)(bldg_specs[bld->type_id].shield_radius * BH_SHIELD_BLDG_SIZE_SCALE);
        }

        if (entry->flash_timer != 0U) {
            alpha_base = (s16)entry->flash_timer;
        }

        prim_alpha = (s32)((f64)alpha_base * BH_SHIELD_ALPHA_MUL);
        BhDestrHnd_EmitGfxCmd(
            BH_SHIELD_GFX_SETPRIMCOLOR,
            ((u32)prim_alpha & 0xFFU) | BH_SHIELD_GFX_PRIM_RGB_BASE
        );

        abs_pulse = (pulse_off < 0) ? -pulse_off : pulse_off;
        scale[0] = (s16)((abs_pulse * 2) + base_size);
        scale[1] = (s16)((abs_pulse * 2) + base_size);
        scale[2] = (s16)((abs_pulse * 2) + base_size);

        if (entry->flash_timer != 0U) {
            s32 expand_factor = BH_SHIELD_FLASH_TICKS - (s32)entry->flash_timer;

            scale[0] = (s16)(scale[0] + ((expand_factor * (s32)scale[0]) / BH_SHIELD_FLASH_SCALE_DIV));
            scale[1] = (s16)(scale[1] + ((expand_factor * (s32)scale[1]) / BH_SHIELD_FLASH_SCALE_DIV));
            scale[2] = (s16)(scale[2] + ((expand_factor * (s32)scale[2]) / BH_SHIELD_FLASH_SCALE_DIV));
        }

        rot[0] = (s16)(anim_phase << 8);
        rot[1] = 0;
        rot[2] = 0;

        gBhState_0024 += BH_SHIELD_MTX_STRIDE;
        mtx_raw = BhDestrHnd_AddrToPtr((u32)gBhState_0024);
        mtx_ptr = mtx_raw;
        Render_Routine_003(pos, rot, scale, mtx_ptr);

        tex_frame = (anim_phase / 4) % BH_SHIELD_TEX_FRAME_COUNT;
        tex_addr = BhDestrHnd_PtrToAddr(&gRspSegment_0101[tex_frame * BH_SHIELD_TEX_FRAME_BYTES]);

        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_SETTIMG, tex_addr);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_SETTILE_LOAD, BH_SHIELD_GFX_SETTILE_LOAD_W1);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_LOADSYNC, 0U);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_LOADBLOCK, BH_SHIELD_GFX_LOADBLOCK_W1);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_PIPESYNC, 0U);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_SETTILE_DRAW, BH_SHIELD_GFX_SETTILE_DRAW_W1);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_SETTILESIZE, BH_SHIELD_GFX_SETTILESIZE_W1);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_TEXTURE_ON, BH_SHIELD_GFX_TEXTURE_SCALE);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_PIPESYNC, 0U);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_SETCOMBINE_W0, BH_SHIELD_GFX_SETCOMBINE_W1);
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_MTX, (u32)gBhState_0024 & BH_SHIELD_K0_PHYS_MASK);
        gBhState_0024 += BH_SHIELD_MTX_STRIDE;
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_DL, BhDestrHnd_PtrToAddr(gRspSegment_0102));
        BhDestrHnd_EmitGfxCmd(BH_SHIELD_GFX_POPMTX, 0U);
    }
}

/* Steps shield fade-out timers in gArenaWork_0339 and removes shields whose fade reaches 1. */
void DestructiblesAnd_079(void) {
    void *shields_raw = &gArenaWork_0339;
    BhShieldEntry *shields = shields_raw;
    s16 i;

    for (i = 0; i < gArenaWork_0338; i++) {
        u8 timer = shields[i].flash_timer;

        if (timer != 0U) {
            timer = (u8)(timer - 1U);
            shields[i].flash_timer = timer;
        }

        if (timer == 1U) {
            BhDestrHnd_SetTargetShieldFlag(shields[i].kind, shields[i].slot_idx, 0);
            (void)BhDestrHnd_CompactShieldEntry((s32)i);
        }
    }
}

/* Allocates an energy shield entry in gArenaWork_0339 for a vehicle or building if not already shielded. */
void DestructiblesAnd_080(s32 target_kind, u8 slot_idx) {
    u8 kind = (u8)((u32)target_kind & 0xFFU);
    const void *vehicles_raw = &gBhState_0011;
    const BhShieldVehicleSlot *vehicles = vehicles_raw;
    const void *buildings_raw = &gBhState_0015;
    const BhShieldBuildingSlot *buildings = buildings_raw;
    void *shields_raw = &gArenaWork_0339;
    BhShieldEntry *shields = shields_raw;
    s16 count;

    if ((kind == BH_SHIELD_TARGET_VEHICLE) &&
        ((vehicles[slot_idx].shield_flags & BH_SHIELD_VEH_FLAG_ACTIVE) != 0U)) {
        return;
    }

    if ((kind == BH_SHIELD_TARGET_BUILDING) &&
        ((buildings[slot_idx].flags_08 & BH_SHIELD_BLDG_FLAG_ACTIVE) != 0U)) {
        return;
    }

    count = gArenaWork_0338;
    if (count >= BH_SHIELD_MAX_SLOTS) {
        osSyncPrintf("Error: too many shields allocated\n");
        return;
    }

    shields[count].kind = kind;
    shields[count].slot_idx = slot_idx;
    shields[count].flash_timer = 0U;
    gArenaWork_0338 = (s16)(count + 1);

    BhDestrHnd_SetTargetShieldFlag(kind, slot_idx, 1);
}

/* Immediately removes all shield entries matching (target_kind, slot_idx) and clears target flags. */
void DestructiblesAnd_081(s32 target_kind, u8 slot_idx) {
    u8 kind = (u8)((u32)target_kind & 0xFFU);
    void *shields_raw = &gArenaWork_0339;
    BhShieldEntry *shields = shields_raw;
    s16 i;

    osSyncPrintf("removing shield : %d\n", (s32)slot_idx);

    for (i = 0; i <= gArenaWork_0338; i++) {
        if ((shields[i].kind == kind) && (shields[i].slot_idx == slot_idx)) {
            s32 tail_idx;

            BhDestrHnd_SetTargetShieldFlag(kind, slot_idx, 0);
            tail_idx = BhDestrHnd_CompactShieldEntry((s32)i);
            if ((tail_idx + 1) < BH_SHIELD_MAX_SLOTS) {
                shields[tail_idx + 1].slot_idx = 0U;
                shields[tail_idx + 1].kind = 0U;
                shields[tail_idx + 1].flash_timer = 0U;
            }
            osSyncPrintf("shield remove\n");
        }
    }
}

/* Starts the 100-tick fade-out animation on the shield entry matching (target_kind, slot_idx). */
void DestructiblesAnd_082(u8 target_kind, s32 slot_idx) {
    u8 slot = (u8)((u32)slot_idx & 0xFFU);
    void *shields_raw = &gArenaWork_0339;
    BhShieldEntry *shields = shields_raw;
    s16 i;

    osSyncPrintf("removing shield : %d\n", (s32)slot);

    for (i = 0; i < gArenaWork_0338; i++) {
        if ((shields[i].kind == target_kind) && (shields[i].slot_idx == slot)) {
            shields[i].flash_timer = BH_SHIELD_FLASH_TICKS;
            return;
        }
    }
}

/* Returns 1 if an active shield entry exists for (target_kind, slot_idx), or 0 otherwise. */
s32 DestructiblesAnd_083(s32 target_kind, u8 slot_idx) {
    u8 kind = (u8)((u32)target_kind & 0xFFU);
    const void *shields_raw = &gArenaWork_0339;
    const BhShieldEntry *shields = shields_raw;
    s16 i;

    for (i = 0; i < gArenaWork_0338; i++) {
        if ((shields[i].kind == kind) && (shields[i].slot_idx == slot_idx)) {
            return 1;
        }
    }

    return 0;
}

/* Spawns an ambient flock/swarm cluster in gArenaWork_0341 for Greece or America stages. */
void DestructiblesAnd_084(s16 pos_x, s16 pos_y, s16 pos_z, s16 node_count) {
    void *clusters_raw = &gArenaWork_0341;
    BhFlockCluster *clusters = clusters_raw;
    const void *rate_raw = &gBhConst_0032;
    const u8 *rate_ptr = rate_raw;
    s32 slot_idx = 0;
    s32 j;
    u16 move_angle;
    f64 move_speed;

    if (pos_x >= (BH_FLOCK_COORD_BOUND + 1)) {
        pos_x = BH_FLOCK_COORD_BOUND;
    }
    if (pos_x < -BH_FLOCK_COORD_BOUND) {
        pos_x = -BH_FLOCK_COORD_BOUND;
    }
    if (pos_z >= (BH_FLOCK_COORD_BOUND + 1)) {
        pos_z = BH_FLOCK_COORD_BOUND;
    }
    if (pos_z < -BH_FLOCK_COORD_BOUND) {
        pos_z = -BH_FLOCK_COORD_BOUND;
    }

    if (((gBhState_0004 != BH_FLOCK_ERA_GREECE) && (gBhState_0004 != BH_FLOCK_ERA_AMERICA)) ||
        (gBhState_0039 == BH_FLOCK_SKIP_SUBMODE)) {
        return;
    }

    while (clusters[slot_idx].node_count != 0) {
        slot_idx++;
    }

    if (node_count != 0) {
        for (j = (s32)node_count - 1; j >= 0; j--) {
            BhFlockNode *node = &clusters[slot_idx].nodes[j];
            s32 height;
            s32 min_y;

            node->pos_x = (Core_Routine_037() * 2) + ((s32)pos_x << BH_FLOCK_FIXED_SHIFT);
            node->pos_z = (Core_Routine_037() * 2) + ((s32)pos_z << BH_FLOCK_FIXED_SHIFT);
            height = PlayerControl_012(
                (s16)(node->pos_x >> BH_FLOCK_FIXED_SHIFT),
                (s16)(node->pos_z >> BH_FLOCK_FIXED_SHIFT)
            );
            node->pos_y = height;
            min_y = (gArenaWork_0009 + BH_FLOCK_WATER_Y_OFFSET) << BH_FLOCK_FIXED_SHIFT;
            if (height < min_y) {
                node->pos_y = ((Core_Routine_037() % BH_FLOCK_WATER_Y_JITTER_MOD) +
                               gArenaWork_0009 + BH_FLOCK_WATER_Y_OFFSET) << BH_FLOCK_FIXED_SHIFT;
            }
            node->vel_x = 0;
            node->vel_y = 0;
            node->vel_z = 0;
            node->phase_18 = (s16)((u32)Core_Routine_037() & BH_FLOCK_PHASE_MASK);
        }
    }

    move_angle = (u16)Core_Routine_037();
    move_speed = (f64)(f32)((u32)(*rate_ptr) * BH_FLOCK_SPEED_SCALE);

    clusters[slot_idx].leader.pos_x = (s32)pos_x << BH_FLOCK_FIXED_SHIFT;
    clusters[slot_idx].leader.pos_y = (s32)pos_y << BH_FLOCK_FIXED_SHIFT;
    clusters[slot_idx].leader.pos_z = (s32)pos_z << BH_FLOCK_FIXED_SHIFT;
    clusters[slot_idx].leader.vel_x =
        (s32)(((f64)(f32)coss(move_angle) / BH_FLOCK_TRIG_SCALE) * move_speed);
    clusters[slot_idx].leader.vel_y = 0;
    clusters[slot_idx].leader.vel_z =
        (s32)(((f64)(f32)sins(move_angle) / BH_FLOCK_TRIG_SCALE) * move_speed);
    clusters[slot_idx].timer_1DC = 0;
    clusters[slot_idx].lifetime_1E0 = BH_FLOCK_DEFAULT_LIFETIME;
    clusters[slot_idx].radius_1E8 = BH_FLOCK_DEFAULT_RADIUS;
    clusters[slot_idx].node_count = node_count;
    clusters[slot_idx].seed_1E4 = (s16)Core_Routine_037();
}
