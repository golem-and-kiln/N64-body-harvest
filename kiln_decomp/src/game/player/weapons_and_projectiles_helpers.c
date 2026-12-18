/* Building display-list rendering and rotated multi-box hitbox registration helpers for Body Harvest. */
#include "game_api.h"
#include "player/weapons_and_projectiles_helpers.h"

STATIC_ASSERT(sizeof(BhWeaponsGfxCmd) == 8, "BhWeaponsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWeaponsBuildingSlot) == 0x18, "BhWeaponsBuildingSlot must be 0x18 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhWeapons_AddrToPtr(u32 addr) {
    BhWeaponsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into its 32-bit guest address without casts. */
static u32 BhWeapons_PtrToAddr(const void *ptr) {
    BhWeaponsAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Appends an 8-byte F3DEX display list command to gBhState_0023. */
static void BhWeapons_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhWeapons_AddrToPtr(gBhState_0023);
    BhWeaponsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWeaponsGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Builds a translation matrix from the active building offset, invokes its display list, and restores the base matrix. */
void WeaponsAnd_013(s32 unused) {
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    u32 base_mtx_phys = BhWeapons_PtrToAddr(&gBhConst_0179) & BH_WEAPONS_PHYS_ADDR_MASK;

    (void)unused;

    pos->x = gArenaWork_0669;
    pos->y = gArenaWork_0670;
    pos->z = gArenaWork_0671;
    Render_Routine_003(&pos->x, NULL, NULL, BhWeapons_AddrToPtr((u32)gBhState_0024));

    BhWeapons_EmitGfxCmd(
        BH_WEAPONS_GFX_SP_MTX_MODEL_MUL,
        (u32)gBhState_0024 & BH_WEAPONS_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_WEAPONS_MTX_SIZE_BYTES;

    BhWeapons_EmitGfxCmd(BH_WEAPONS_GFX_SP_DL, (u32)gArenaWork_0668);
    BhWeapons_EmitGfxCmd(BH_WEAPONS_GFX_SP_MTX_MODEL_LOAD, base_mtx_phys);
}

/* Rotates local offset and half-extents by a building's cardinal facing and registers a hitbox via WeaponsAnd_084. */
void WeaponsAnd_014(
    void *building_raw,
    u8 hitbox_kind,
    s16 off_x,
    s16 off_y,
    s16 off_z,
    s16 half_x,
    s16 half_y,
    s16 half_z,
    s32 part_tag
) {
    const BhWeaponsBuildingSlot *building = building_raw;
    void *buildings_base_raw = &gBhState_0015;
    const BhWeaponsBuildingSlot *buildings_base = buildings_base_raw;
    void *register_raw = WeaponsAnd_084;
    BhWeaponsRegisterHitboxFn register_hitbox = register_raw;
    s16 rot_quadrant = (s16)(building->flags_08 & BH_WEAPONS_BLD_ROT_MASK);
    s32 building_idx;
    u16 hitbox_id;

    VehiclePhysics_121(rot_quadrant, &off_x, &off_z);
    VehiclePhysics_121(rot_quadrant, &half_x, &half_z);

    building_idx = (s32)(building - buildings_base);
    hitbox_id = (u16)(((building_idx * BH_WEAPONS_BLD_HITBOX_STRIDE) + part_tag) & BH_WEAPONS_HALFWORD_MASK);

    register_hitbox(
        hitbox_kind,
        hitbox_id,
        (s16)(building->pos_x + off_x),
        (s16)(building->pos_y + off_y),
        (s16)(building->pos_z + off_z),
        0,
        0,
        0,
        half_x,
        half_z,
        half_y,
        WeaponsAnd_003,
        NULL
    );
}

/* Registers a 3-box composite collider for a building structure. */
void WeaponsAnd_015(void *building_raw) {
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, -5, 0x74, -0xD8, 0xBF, 0x17, 0x0B, 0x0F);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0xB6, 0x74, -0xB0, 0x0E, 0x16, 0x24, 0x0E);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, -0xCD, 0x74, -0x72, 0x0E, 0x16, 0x6F, 0x0D);
}

/* Registers a 2-box composite collider for a building structure. */
void WeaponsAnd_016(void *building_raw) {
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0xCF, 0x99, -0x92, 0x2F, 0x1D, 0x0F, 0x0F);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0xF7, 0x99, -0x44, 0x0C, 0x1D, 0x6A, 0x0E);
}

/* Registers a single solid building hitbox using the active building pointer stored in gArenaWork_0672. */
void WeaponsAnd_017(void) {
    void *building_raw = BhWeapons_AddrToPtr(gArenaWork_0672);

    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0, 0xBE, 0, 0xAA, 0xC8, 0x95, 0x0F);
}

/* Registers a single alt-kind building hitbox using the active building pointer stored in gArenaWork_0672. */
void WeaponsAnd_018(void) {
    void *building_raw = BhWeapons_AddrToPtr(gArenaWork_0672);

    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_ALT, 0, 0x76, 0x62, 0x4B, 0x0A, 0x28, 0x0F);
}

/* Registers a taller alt-kind building hitbox using the active building pointer stored in gArenaWork_0672. */
void WeaponsAnd_019(void) {
    void *building_raw = BhWeapons_AddrToPtr(gArenaWork_0672);

    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_ALT, 0, 0xA8, 0x90, 0x4B, 0x0A, 0x2D, 0x0F);
}

/* Registers an elevated alt-kind box flanked by two solid side boxes for a building structure. */
void WeaponsAnd_020(void *building_raw) {
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_ALT, 0, 0xC0, 0, 0x3C, 0x0A, 0xE7, 0x0F);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0x41, 0x27, 0xDA, 0x14, 0x59, 0x10, 0x0E);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, -0x44, 0x27, 0xDA, 0x14, 0x59, 0x10, 0x0D);
}

/* Registers symmetric left/right solid pillar hitboxes for a building structure. */
void WeaponsAnd_021(void *building_raw) {
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0x78, 0, 0, 0x16, 0xB6, 0x1CF, 0x0F);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, -0x78, 0, 0, 0x16, 0xB6, 0x1CF, 0x0E);
}

/* Registers a 3-box asymmetric solid collider for an elongated building structure. */
void WeaponsAnd_022(void *building_raw) {
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, -0x67A, 0x28, 0, 0x4B, 0x5D, 0x51, 0x0D);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, -0x498, 0, -3, 0x4E, 0x119, 0x35, 0x0F);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0x3A4, 0, -3, 0x4E, 0x119, 0x35, 0x0E);
}

/* Registers three overlapping centered boxes at distinct orientations for a circular/octagonal structure. */
void WeaponsAnd_023(void *building_raw) {
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0, 0, 0, 0x2CF, 0xE2, 0xE3, 0x0F);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0, 0, 0, 0xE3, 0xE2, 0x2CF, 0x0E);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0, 0, 0, 0x1A8, 0xE2, 0x1AA, 0x0D);
}

/* Registers a 4-box composite collider for a large multi-wing building structure. */
void WeaponsAnd_024(void *building_raw) {
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0, 0, 0x2B7, 0x47D, 0x2A8, 0x18A, 0x0F);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0, 0, -0x2F4, 0x47D, 0x2A8, 0x15B, 0x0E);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, -5, 0, 0x2C6, 0xAB, 0x2FC, 0x199, 0x0D);
    WeaponsAnd_014(building_raw, BH_WEAPONS_HITBOX_KIND_SOLID, 0x162, 0x2E9, 0x29D, 0x4B, 0x3A, 0x49, 0x0C);
}
