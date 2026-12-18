/* Composite building hitbox setup, bridge/beam/water mesh rendering, and destructible part hit callbacks. */
#include "game_api.h"
#include "player/weapons_and_projectiles_ops.h"

STATIC_ASSERT(sizeof(BhWopGfxCmd) == 8, "BhWopGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWopVtx) == 0x10, "BhWopVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhWopBuildingEntry) == 0x18, "BhWopBuildingEntry must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWopBuildingTypeEntry) == 0x20, "BhWopBuildingTypeEntry must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhWopVehicleView) == 0x5C, "BhWopVehicleView must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhWopHitboxSlot) == 0x30, "BhWopHitboxSlot must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWopWeaponEntry) == 0x18, "BhWopWeaponEntry must be 0x18 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *WeaponsAndOps_GuestAddrToPtr(u32 addr) {
    BhWopAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into its 32-bit guest address without casts. */
static u32 WeaponsAndOps_PtrToGuestAddr(const void *ptr) {
    BhWopAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends an 8-byte F3DEX display list command to the main display list cursor at gBhState_0023. */
static void WeaponsAndOps_EmitMainGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = WeaponsAndOps_GuestAddrToPtr(gBhState_0023);
    BhWopGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWopGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends an 8-byte F3DEX display list command to the overlay display list cursor at gBhState_0266. */
static void WeaponsAndOps_EmitOverlayGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = WeaponsAndOps_GuestAddrToPtr((u32)gBhState_0266);
    BhWopGfxCmd *cmd = cmd_raw;

    gBhState_0266 += (s32)sizeof(BhWopGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Populates an untextured opaque black vertex entry in the dynamic vertex buffer. */
static void WeaponsAndOps_InitOpaqueVtx(BhWopVtx *vtx, s16 x, s16 y, s16 z) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = 0U;
    vtx->g = 0U;
    vtx->b = 0U;
    vtx->a = BH_WOP_VTX_ALPHA_OPAQUE;
}

/* Registers a 3-box composite solid collider for a building structure. */
void WeaponsAnd_025(void *building_ptr) {
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, 0, 0, -0x12C, 0x15D, 0xA5, 0x184, 0x0F);
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, 1, 0, 0x175, 0x380, 0x203, 0x127, 0x0E);
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, 0, 0, 0x17E, 0x82, 0x243, 0x132, 0x0D);
}

/* Matches void(void) in bh_prototypes.h; binary dispatch passes building pointer in gArenaWork_0672. */
void WeaponsAnd_026(void) {
    void *building_raw = WeaponsAndOps_GuestAddrToPtr(gArenaWork_0672);

    WeaponsAnd_014(building_raw, BH_WOP_HITBOX_KIND_SOLID, -0x180, 0, 0x216, 0x54, 0x80, 0x57, 0x0F);
}

/* Checks whether the active save slot name begins with "ASJI" and sets bit 27 in gArenaWork_0031. */
void WeaponsAnd_027(s16 unused_p0, s16 unused_p1) {
    u8 player_name[BH_WOP_PLAYER_NAME_BUF_LEN];

    (void)unused_p0;
    (void)unused_p1;
    Core_Routine_017(gBhState_0157, player_name);
    if ((player_name[0] == BH_WOP_ASJI_TAG_0) &&
        (player_name[1] == BH_WOP_ASJI_TAG_1) &&
        (player_name[2] == BH_WOP_ASJI_TAG_2) &&
        (player_name[3] == BH_WOP_ASJI_TAG_3)) {
        gArenaWork_0031 |= BH_WOP_ARENA_FLAG_ASJI;
    }
}

/* Registers a solid building box plus a secondary trigger hitbox whose callback checks the save-slot tag. */
void WeaponsAnd_028(void *building_ptr) {
    const BhWopBuildingEntry *building = building_ptr;
    void *blds_raw = &gBhState_0015;
    const BhWopBuildingEntry *buildings = blds_raw;
    BhWopFnBridge bridge;
    u16 hitbox_id;

    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, -0xDB, 0, -0x9C, 0x1CC, 0xB8, 0x98, 0x0F);

    hitbox_id = (u16)((((s32)(building - buildings) * BH_WOP_BUILDING_HITBOX_STRIDE) + BH_WOP_HITBOX_PART_5) &
                      BH_WOP_HALFWORD_MASK);
    bridge.void_fn = WeaponsAnd_084;
    bridge.register_hitbox_fn(
        BH_WOP_HITBOX_KIND_4,
        hitbox_id,
        building->pos_x,
        (s16)(building->pos_y + BH_WOP_HITBOX_Y_OFFSET_028),
        (s16)(building->pos_z + BH_WOP_HITBOX_Z_OFFSET_028),
        0,
        0,
        0,
        BH_WOP_HITBOX_EXTENT_028,
        BH_WOP_HITBOX_EXTENT_028,
        BH_WOP_HITBOX_EXTENT_028,
        WeaponsAnd_027,
        NULL
    );
}

/* Registers a 2-box composite solid collider for a building structure. */
void WeaponsAnd_029(void *building_ptr) {
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, -0x2CD, 0, 0x35C, 0x218, 0x2C8, 0x164, 0x0F);
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, 0x3FD, 0, 0xE9, 0xFE, 0x2C8, 0x30B, 0x0E);
}

/* Registers a 4-box composite solid collider for a building structure. */
void WeaponsAnd_030(void *building_ptr) {
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, -0x45, 0, -0x12B, 0x326, 0xE6, 0x1CB, 0x0F);
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, -0x40, 0, 0x296, 0x1A5, 0xE6, 0x66, 0x0D);
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, 0x2D4, 0, -0x4F, 0xA8, 0x26C, 0xB4, 0x0C);
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, 0x2D4, 0, -0x208, 0xA8, 0x26C, 0xB7, 0x0B);
}

/* Registers symmetric left/right solid side hitboxes for a building structure. */
void WeaponsAnd_031(void *building_ptr) {
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, -0xD1, 0x3C, 0, 0x4B, 0x3C, 0x596, 0x0F);
    WeaponsAnd_014(building_ptr, BH_WOP_HITBOX_KIND_SOLID, 0xD1, 0x3C, 0, 0x4B, 0x3C, 0x596, 0x0E);
}

/* Finds the index of the first building entry whose type_id matches gArenaWork_0686, or returns gArenaWork_0686. */
u8 WeaponsAnd_032(void) {
    void *blds_raw = &gBhState_0015;
    const BhWopBuildingEntry *buildings = blds_raw;
    u8 target_type = gArenaWork_0686;
    s32 idx;

    for (idx = 0; idx < BH_WOP_BUILDING_COUNT; idx++) {
        if (buildings[idx].type_id == target_type) {
            return (u8)idx;
        }
    }

    return target_type;
}

/* Builds cable/line geometry connecting adjacent bridge/pylon segments around the active vehicle. */
void WeaponsAnd_033(void) {
    void *blds_raw = &gBhState_0015;
    const BhWopBuildingEntry *buildings = blds_raw;
    void *types_raw = &gArenaWork_0105;
    const BhWopBuildingTypeEntry *bldg_types = types_raw;
    u32 target_seg = WeaponsAndOps_PtrToGuestAddr(gRspSegment_0145);
    void *vehicle_raw;
    const BhWopVehicleView *vehicle;
    const BhWopBuildingEntry *bldg_fwd;
    const BhWopBuildingEntry *bldg_back;
    void *vtx_raw;
    BhWopVtx *vtx;
    s8 tile_x;
    s32 tile_z_fwd;
    s32 tile_z_back;
    s16 zone_idx;

    if ((gBhState_0479 & BH_WOP_STATE_FLAG_BIT3) != 0) {
        return;
    }

    gBhState_0479 |= BH_WOP_STATE_FLAG_BIT3;
    vehicle_raw = VehiclePhysics_061();
    vehicle = vehicle_raw;

    gBhConstFlt_0153 = gBhConstFlt_0154;
    gBhConstFlt_0154 = vehicle->val_54;

    tile_x = (s8)(vehicle->pos_x >> BH_WOP_TILE_SHIFT);
    tile_z_fwd = (s32)vehicle->pos_z >> BH_WOP_TILE_SHIFT;
    for (;;) {
        tile_z_fwd++;
        zone_idx = VehiclePhysics_174(tile_x, (s8)tile_z_fwd);
        if (zone_idx != BH_WOP_ZONE_NONE) {
            bldg_fwd = &buildings[zone_idx];
            if (bldg_types[bldg_fwd->type_id].seg_addr == target_seg) {
                break;
            }
        }
    }

    tile_z_back = (s32)vehicle->pos_z >> BH_WOP_TILE_SHIFT;
    for (;;) {
        tile_z_back--;
        zone_idx = VehiclePhysics_174(tile_x, (s8)tile_z_back);
        if (zone_idx != BH_WOP_ZONE_NONE) {
            bldg_back = &buildings[zone_idx];
            if (bldg_types[bldg_back->type_id].seg_addr == target_seg) {
                break;
            }
        }
    }

    gArenaWork_0687 = (s16)(s32)((f32)gArenaWork_0687 + (gBhConstFlt_0153 - gBhConstFlt_0154));

    vtx_raw = WeaponsAndOps_GuestAddrToPtr(gBhState_0040);
    vtx = vtx_raw;

    WeaponsAndOps_InitOpaqueVtx(
        &vtx[0],
        (s16)(bldg_fwd->pos_x + BH_WOP_BEAM_X_FWD),
        (s16)(bldg_fwd->pos_y + BH_WOP_BEAM_Y_TOP),
        (s16)(bldg_fwd->pos_z + BH_WOP_BEAM_Z_OFF)
    );
    WeaponsAndOps_InitOpaqueVtx(
        &vtx[1],
        (s16)(bldg_back->pos_x + BH_WOP_BEAM_X_BACK),
        (s16)(bldg_back->pos_y + BH_WOP_BEAM_Y_TOP),
        (s16)(bldg_back->pos_z - BH_WOP_BEAM_Z_OFF)
    );
    WeaponsAndOps_InitOpaqueVtx(
        &vtx[2],
        (s16)(bldg_fwd->pos_x + BH_WOP_BEAM_X_FWD),
        (s16)(bldg_fwd->pos_y + BH_WOP_BEAM_Y_MID),
        (s16)(bldg_fwd->pos_z + BH_WOP_BEAM_Z_OFF)
    );
    WeaponsAndOps_InitOpaqueVtx(
        &vtx[3],
        (s16)(vehicle->pos_x + BH_WOP_BEAM_VEH_X_OFF),
        (s16)(vehicle->pos_y + BH_WOP_BEAM_VEH_Y_OFF),
        vehicle->pos_z
    );
    WeaponsAndOps_InitOpaqueVtx(
        &vtx[4],
        (s16)(bldg_back->pos_x + BH_WOP_BEAM_X_BACK),
        (s16)(bldg_back->pos_y + BH_WOP_BEAM_Y_MID),
        (s16)(bldg_back->pos_z - BH_WOP_BEAM_Z_OFF)
    );

    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_END_DL, 0U);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_SET_COMBINE_HI, BH_WOP_GFX_SET_COMBINE_LO);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_SET_RENDER_MODE, BH_WOP_GFX_RENDER_MODE_LO);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_SET_OTHER_MODE_H, BH_WOP_GFX_OTHER_MODE_H_LO);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_SET_GEOM_MODE, BH_WOP_GFX_GEOM_SHADE);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_VTX_5_BEAM, gBhState_0040);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_LINE3D, BH_WOP_GFX_LINE_0_1);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_LINE3D, BH_WOP_GFX_LINE_2_3);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_LINE3D, BH_WOP_GFX_LINE_3_4);
    WeaponsAndOps_EmitOverlayGfxCmd(BH_WOP_GFX_END_DL, 0U);

    gBhState_0040 += BH_WOP_BEAM_VTX_BYTES;
}

/* Renders a rotating bridge/gate segment using gArenaWork_0687 yaw and invokes WeaponsAnd_033. */
void WeaponsAnd_034(void *building_ptr) {
    const BhWopBuildingEntry *building = building_ptr;
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    void *mtx_raw = WeaponsAndOps_GuestAddrToPtr((u32)gBhState_0024);
    s32 *mtx_ptr = mtx_raw;
    s16 yaw_step;

    if ((building->flags & BH_WOP_ROT_MASK) == 1U) {
        gArenaWork_0669 = BH_WOP_BRIDGE_OFFSET_X;
        gArenaWork_0671 = BH_WOP_BRIDGE_OFFSET_Z;
    } else {
        gArenaWork_0669 = BH_WOP_BRIDGE_OFFSET_X;
        gArenaWork_0671 = BH_WOP_BRIDGE_OFFSET_Z;
    }

    WeaponsAndOps_EmitMainGfxCmd(BH_WOP_GFX_SET_GEOM_MODE, BH_WOP_GFX_GEOM_LIGHTING);

    pos->x = gArenaWork_0669;
    pos->y = gArenaWork_0670;
    pos->z = gArenaWork_0671;

    yaw_step = ((building->flags & BH_WOP_ROT_MASK) == 1U) ? gArenaWork_0687 : (s16)(-gArenaWork_0687);
    rot->x = 0;
    rot->y = (s16)(yaw_step << BH_WOP_ROT_Y_SHIFT);
    rot->z = 0;

    Render_Routine_003(&pos->x, rot_raw, NULL, mtx_ptr);
    WeaponsAndOps_EmitMainGfxCmd(
        BH_WOP_GFX_MTX_MODEL_NOPUSH,
        (u32)gBhState_0024 & BH_WOP_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_WOP_MTX_SIZE_BYTES;

    WeaponsAndOps_EmitMainGfxCmd(
        BH_WOP_GFX_DL_CALL,
        WeaponsAndOps_PtrToGuestAddr(gRspSegment_0146)
    );
    WeaponsAndOps_EmitMainGfxCmd(
        BH_WOP_GFX_MTX_MODEL_LOAD,
        WeaponsAndOps_PtrToGuestAddr(&gBhConst_0179) & BH_WOP_PHYS_ADDR_MASK
    );

    WeaponsAnd_033();
}

/* Generates a 5x5 animated sinusoidal vertex mesh relative to a building and submits its display list. */
void WeaponsAnd_035(s16 *building_ptr) {
    void *bld_raw = building_ptr;
    const BhWopBuildingEntry *building = bld_raw;
    s32 row;
    s32 y_off = BH_WOP_GRID_COORD_START;
    s32 tex_t = 0;

    for (row = BH_WOP_GRID_MAX_INDEX; row >= 0; row--) {
        s32 col;
        s32 x_off = BH_WOP_GRID_COORD_START;
        s16 tex_s = BH_WOP_GRID_TEX_MAX;

        for (col = BH_WOP_GRID_MAX_INDEX; col >= 0; col--) {
            void *vtx_raw = WeaponsAndOps_GuestAddrToPtr(gBhState_0040);
            BhWopVtx *vtx = vtx_raw;
            s32 phase_shift = col << BH_WOP_GRID_PHASE_SHIFT;
            f32 sin_y = (f32)sins((u16)((gBhState_0017 * BH_WOP_GRID_FREQ_Y) - (u32)phase_shift));
            f32 sin_z = (f32)sins((u16)((gBhState_0017 * BH_WOP_GRID_FREQ_Z) - (u32)phase_shift));
            f64 col_f = (f64)col;

            gBhState_0040 += (u32)sizeof(BhWopVtx);

            vtx->x = (s16)(building->pos_x + gArenaWork_0669 + x_off + BH_WOP_GRID_X_BIAS);
            vtx->y = (s16)(s32)(
                ((((f64)sin_y / BH_WOP_TRIG_SCALE) * BH_WOP_GRID_AMP_Y) * col_f) +
                (f64)(building->pos_y + gArenaWork_0670 + y_off)
            );
            vtx->z = (s16)(s32)(
                ((((f64)sin_z / BH_WOP_TRIG_SCALE) * BH_WOP_GRID_AMP_Z) * col_f) +
                (f64)(building->pos_z + gArenaWork_0671)
            );
            vtx->s = tex_s;
            vtx->t = (s16)tex_t;

            tex_s = (s16)(tex_s - BH_WOP_GRID_TEX_STEP);
            x_off -= BH_WOP_GRID_COORD_STEP;
        }

        y_off -= BH_WOP_GRID_COORD_STEP;
        tex_t += BH_WOP_GRID_TEX_STEP;
    }

    WeaponsAndOps_EmitMainGfxCmd(
        BH_WOP_GFX_MTX_MODEL_LOAD,
        WeaponsAndOps_PtrToGuestAddr(&gBhConst_0179) & BH_WOP_PHYS_ADDR_MASK
    );
    WeaponsAndOps_EmitMainGfxCmd(
        BH_WOP_GFX_VTX_25_GRID,
        gBhState_0040 - BH_WOP_GRID_VTX_BYTES
    );
    WeaponsAndOps_EmitMainGfxCmd(
        BH_WOP_GFX_DL_CALL,
        WeaponsAndOps_PtrToGuestAddr(gRspSegment_0106)
    );
}

/* Handles a specific weapon hit on a multi-part destructible building hitbox and clears bitmask 0xE once both part groups are hit. */
void WeaponsAnd_036(s32 weapon_addr, s16 hitbox_idx) {
    void *entry_raw = WeaponsAndOps_GuestAddrToPtr((u32)weapon_addr);
    const BhWopWeaponEntry *entry = entry_raw;
    void *table_raw = &gGameData_0348;
    const BhWopWeaponEntry *weapon_table = table_raw;
    void *boxes_raw = &gArenaWork_0738;
    const BhWopHitboxSlot *boxes = boxes_raw;
    const BhWopHitboxSlot *slot = &boxes[hitbox_idx];
    void *blds_raw = &gBhState_0015;
    BhWopBuildingEntry *buildings = blds_raw;
    s16 box_id = slot->box_id;
    BhWopBuildingEntry *building = &buildings[(s32)box_id >> BH_WOP_BOX_BUILDING_SHIFT];

    if ((s32)(entry - weapon_table) != BH_WOP_WEAPON_INDEX_TARGET) {
        return;
    }

    building->part_mask |= (u8)(box_id & BH_WOP_BOX_PART_MASK);
    DestructiblesAnd_034(
        (s16)(slot->fixed_x >> 16),
        (s16)(slot->fixed_y >> 16),
        (s16)(slot->fixed_z >> 16),
        BH_WOP_HIT_FX_ARG_3,
        BH_WOP_HIT_FX_ARG_4,
        NULL
    );
    WeaponsAnd_085(hitbox_idx);

    if (building->pos_z < BH_WOP_MAX_ACTIVE_Z) {
        u8 part_mask = building->part_mask;

        if (((part_mask & BH_WOP_PART_GROUP_LOW) != 0U) &&
            ((part_mask & BH_WOP_PART_GROUP_HIGH) != 0U)) {
            World_ClearBitmaskPair(0, BH_WOP_BITMASK_INDEX_14);
        }
    }
}
