/* World prop grid streaming, tree sway and billboard fall animations, and prop display list rendering. */
#include "game_api.h"
#include "core/game_loop_and_mode_render.h"

STATIC_ASSERT(sizeof(BhPropGfxCmd) == 8, "BhPropGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhPropVtx) == 16, "BhPropVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhPropMtx) == 0x40, "BhPropMtx must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhPropSlot) == 0x50, "BhPropSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhPropAnimSlot) == 0x0A, "BhPropAnimSlot must be 10 bytes");
STATIC_ASSERT(sizeof(BhPropBillboardDef) == 0x0C, "BhPropBillboardDef must be 12 bytes");
STATIC_ASSERT(offsetof(BhPropSlot, sector_slot) == 2, "BhPropSlot.sector_slot must be at 0x02");
STATIC_ASSERT(offsetof(BhPropSlot, gfx_addr) == 8, "BhPropSlot.gfx_addr must be at 0x08");
STATIC_ASSERT(offsetof(BhPropSlot, render) == 0x10, "BhPropSlot.render must be at 0x10");

/* Converts a 32-bit guest virtual address integer into an opaque pointer without plain casts. */
static void *GameLoop_PropPtrFromAddr(u32 addr) {
    BhPropAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Extracts the KSEG0 physical address from an opaque pointer without plain casts. */
static u32 GameLoop_PropPhysFromPtr(const void *ptr) {
    BhPropAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr & BH_PROP_K0_PHYS_MASK;
}

/* Appends one 64-bit RSP/RDP command pair to the global frame display list buffer. */
static void GameLoop_EmitPropGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = GameLoop_PropPtrFromAddr(gBhState_0023);
    BhPropGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhPropGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Returns the era- and type-specific billboard prop definition record. */
static const BhPropBillboardDef *GameLoop_GetBillboardDef(s8 type_id) {
    void *def_raw = &gGameData_0028;
    const BhPropBillboardDef *def_table = def_raw;
    s32 table_idx = ((gBhState_0004 - 1) * 2) + ((s32)type_id - BH_PROP_TYPE_BILLBOARD_BASE);

    return &def_table[table_idx];
}

/* Initializes the four vertices of a billboard quad prop along a ground span. */
static void GameLoop_InitBillboardQuad(BhPropSlot *slot, s8 type_id, s8 sub_idx, s32 base_x, s32 base_z) {
    void *span_x_raw = &gGameData_0341;
    void *span_z_raw = &gGameData_0342;
    const BhPropSpanPair *span_x = span_x_raw;
    const BhPropSpanPair *span_z = span_z_raw;
    const BhPropBillboardDef *prop_def = GameLoop_GetBillboardDef(type_id);
    s32 world_x = base_x - BH_PROP_WORLD_ORIGIN_OFFSET;
    s32 world_z = base_z - BH_PROP_WORLD_ORIGIN_OFFSET;
    s16 x0 = (s16)(span_x[sub_idx].start + world_x);
    s16 z0 = (s16)(span_z[sub_idx].start + world_z);
    s16 x1 = (s16)(span_x[sub_idx].end + world_x);
    s16 z1 = (s16)(span_z[sub_idx].end + world_z);
    s16 ground_y0 = (s16)(PlayerControl_012(x0, z0) >> BH_PROP_SUBCELL_SHIFT);
    s16 ground_y1 = (s16)(PlayerControl_012(x1, z1) >> BH_PROP_SUBCELL_SHIFT);
    u8 shade_r = (u8)BH_PROP_SHADE_DIM;
    u8 shade_g = (u8)BH_PROP_SHADE_DIM;
    u8 shade_b = (u8)BH_PROP_SHADE_DIM;
    s16 max_s = (s16)((u32)(s32)prop_def->tex_s_shift << BH_PROP_TEX_COORD_SHIFT);
    s16 max_t = (s16)(((u32)(s32)prop_def->tex_t_shift << BH_PROP_TEX_COORD_SHIFT) - BH_PROP_TEX_COORD_BIAS);

    if ((sub_idx == 0) || (sub_idx == 3)) {
        shade_r = (u8)BH_PROP_SHADE_FULL;
        shade_g = (u8)BH_PROP_SHADE_FULL;
        shade_b = (u8)BH_PROP_SHADE_FULL;
    }

    slot->gfx_addr = prop_def->tex_addr;

    slot->render.vtx[0].x = x0;
    slot->render.vtx[0].y = (s16)(prop_def->height + ground_y0);
    slot->render.vtx[0].z = z0;
    slot->render.vtx[0].flag = 0;
    slot->render.vtx[0].s = 0;
    slot->render.vtx[0].t = 0;
    slot->render.vtx[0].r = shade_r;
    slot->render.vtx[0].g = shade_g;
    slot->render.vtx[0].b = shade_b;
    slot->render.vtx[0].a = (u8)BH_PROP_SHADE_FULL;

    slot->render.vtx[1].x = x0;
    slot->render.vtx[1].y = ground_y0;
    slot->render.vtx[1].z = z0;
    slot->render.vtx[1].flag = 0;
    slot->render.vtx[1].s = 0;
    slot->render.vtx[1].t = max_t;
    slot->render.vtx[1].r = shade_r;
    slot->render.vtx[1].g = shade_g;
    slot->render.vtx[1].b = shade_b;
    slot->render.vtx[1].a = (u8)BH_PROP_SHADE_FULL;

    slot->render.vtx[2].x = x1;
    slot->render.vtx[2].y = (s16)(prop_def->height + ground_y1);
    slot->render.vtx[2].z = z1;
    slot->render.vtx[2].flag = 0;
    slot->render.vtx[2].s = max_s;
    slot->render.vtx[2].t = 0;
    slot->render.vtx[2].r = shade_r;
    slot->render.vtx[2].g = shade_g;
    slot->render.vtx[2].b = shade_b;
    slot->render.vtx[2].a = (u8)BH_PROP_SHADE_FULL;

    slot->render.vtx[3].x = x1;
    slot->render.vtx[3].y = ground_y1;
    slot->render.vtx[3].z = z1;
    slot->render.vtx[3].flag = 0;
    slot->render.vtx[3].s = max_s;
    slot->render.vtx[3].t = max_t;
    slot->render.vtx[3].r = shade_r;
    slot->render.vtx[3].g = shade_g;
    slot->render.vtx[3].b = shade_b;
    slot->render.vtx[3].a = (u8)BH_PROP_SHADE_FULL;
}

/* Checks whether a prop's sub-cell lies inside the active 16x16 fine cell window. */
static s32 GameLoop_IsPropCellVisible(const BhPropSlot *slot, s32 cell_x, s32 cell_z, s32 sector_x, s32 sector_z) {
    s32 slot_idx = (s32)slot->sector_slot;
    s32 sub_z = (s32)slot->cell_idx >> 2;
    s32 sub_x = (s32)slot->cell_idx & 3;
    s32 col = slot_idx % BH_PROP_GRID_COLS;

    if (slot_idx < BH_PROP_GRID_COLS) {
        if (sub_z < (cell_z - (sector_z * 4))) {
            return FALSE;
        }
    } else if (slot_idx >= (BH_PROP_GRID_COLS * (BH_PROP_GRID_ROWS - 1))) {
        if (sub_z >= ((cell_z - ((sector_z + 4) * 4)) + BH_PROP_SECTOR_CELLS)) {
            return FALSE;
        }
    }

    if (col == 0) {
        if (sub_x < (cell_x - (sector_x * 4))) {
            return FALSE;
        }
    } else if (col == (BH_PROP_GRID_COLS - 1)) {
        if (sub_x >= ((cell_x - ((sector_x + 4) * 4)) + BH_PROP_SECTOR_CELLS)) {
            return FALSE;
        }
    }

    return TRUE;
}

/* Advances the 5x5 sector grid along X or Z, recycling edge props and spawning newly entered sectors. */
static void GameLoop_ScrollSectorGrid(s32 target_x, s32 target_z) {
    void *pool_raw = &gArenaWork_0851;
    BhPropSlot *pool = pool_raw;
    s32 i;

    while (target_x < gArenaWork_0215) {
        for (i = 0; i < BH_PROP_POOL_COUNT; i++) {
            s8 slot_idx = pool[i].sector_slot;

            if (slot_idx != -1) {
                if ((slot_idx % BH_PROP_GRID_COLS) == (BH_PROP_GRID_COLS - 1)) {
                    GameLoop_082((s8)i);
                } else {
                    pool[i].sector_slot = (s8)(slot_idx + 1);
                }
            }
        }
        gArenaWork_0215--;
        for (i = 0; i < BH_PROP_GRID_ROWS; i++) {
            GameLoop_085((s16)(i * BH_PROP_GRID_COLS), (s16)gArenaWork_0215, (s16)(gArenaWork_0216 + i));
        }
    }

    while (gArenaWork_0215 < target_x) {
        for (i = 0; i < BH_PROP_POOL_COUNT; i++) {
            s8 slot_idx = pool[i].sector_slot;

            if (slot_idx != -1) {
                if ((slot_idx % BH_PROP_GRID_COLS) == 0) {
                    GameLoop_082((s8)i);
                } else {
                    pool[i].sector_slot = (s8)(slot_idx - 1);
                }
            }
        }
        gArenaWork_0215++;
        for (i = 0; i < BH_PROP_GRID_ROWS; i++) {
            GameLoop_085((s16)((i * BH_PROP_GRID_COLS) + 4), (s16)(gArenaWork_0215 + 4), (s16)(gArenaWork_0216 + i));
        }
    }

    while (target_z < gArenaWork_0216) {
        for (i = 0; i < BH_PROP_POOL_COUNT; i++) {
            s8 slot_idx = pool[i].sector_slot;

            if (slot_idx != -1) {
                if (slot_idx >= (BH_PROP_GRID_COLS * (BH_PROP_GRID_ROWS - 1))) {
                    GameLoop_082((s8)i);
                } else {
                    pool[i].sector_slot = (s8)(slot_idx + BH_PROP_GRID_COLS);
                }
            }
        }
        gArenaWork_0216--;
        for (i = 0; i < BH_PROP_GRID_COLS; i++) {
            GameLoop_085((s16)i, (s16)(gArenaWork_0215 + i), (s16)gArenaWork_0216);
        }
    }

    while (gArenaWork_0216 < target_z) {
        for (i = 0; i < BH_PROP_POOL_COUNT; i++) {
            s8 slot_idx = pool[i].sector_slot;

            if (slot_idx != -1) {
                if (slot_idx < BH_PROP_GRID_COLS) {
                    GameLoop_082((s8)i);
                } else {
                    pool[i].sector_slot = (s8)(slot_idx - BH_PROP_GRID_COLS);
                }
            }
        }
        gArenaWork_0216++;
        for (i = 0; i < BH_PROP_GRID_COLS; i++) {
            GameLoop_085((s16)(20 + i), (s16)(gArenaWork_0215 + i), (s16)(gArenaWork_0216 + 4));
        }
    }
}

/* Populates prop pool slots for one 4x4 sub-cell sector at (sector_x, sector_z) into grid slot sector_slot. */
void GameLoop_085(s16 sector_slot, s16 sector_x, s16 sector_z) {
    void *default_rot_raw = &gGameData_0033;
    void *default_scale_raw = &gGameData_0034;
    void *sector_map_raw = &gArenaWork_0092;
    void *sector_data_raw = &gArenaWork_0091;
    void *pool_raw = &gArenaWork_0851;
    void *dl_table_raw = &gArenaWork_0093;
    void *sub_x_raw = &gGameData_0339;
    void *sub_z_raw = &gGameData_0340;
    void *rot_flags_raw = &gGameData_0031;
    const Vec3s *default_rot = default_rot_raw;
    const Vec3s *default_scale = default_scale_raw;
    const u8 *sector_map = sector_map_raw;
    const u16 *sector_data = sector_data_raw;
    BhPropSlot *pool = pool_raw;
    const u32 *dl_table = dl_table_raw;
    const s16 *sub_off_x = sub_x_raw;
    const s16 *sub_off_z = sub_z_raw;
    const s16 *rot_flags = rot_flags_raw;
    Vec3s rot = *default_rot;
    Vec3s scale = *default_scale;
    s16 map_x = (s16)(sector_x + BH_PROP_SECTOR_GRID_HALF);
    s16 map_z = (s16)(sector_z + BH_PROP_SECTOR_GRID_HALF);
    u8 sector_id;
    const u16 *cell_words;
    s32 cell_idx;

    if (gArenaWork_0213 == BH_PROP_POOL_COUNT) {
        return;
    }
    if ((map_x < 0) || (map_x >= BH_PROP_SECTOR_GRID_DIM) || (map_z < 0) || (map_z >= BH_PROP_SECTOR_GRID_DIM)) {
        return;
    }

    sector_id = sector_map[(map_z * BH_PROP_SECTOR_GRID_DIM) + map_x];
    if (sector_id == BH_PROP_SECTOR_EMPTY) {
        return;
    }

    cell_words = &sector_data[(u32)sector_id * BH_PROP_SECTOR_CELLS];
    for (cell_idx = 0; cell_idx < BH_PROP_SECTOR_CELLS; cell_idx++) {
        u16 packed = cell_words[cell_idx];
        s8 sub_idx = 0;

        while (packed != 0) {
            s8 type_id = (s8)(packed & 0xFU);

            if (type_id != 0) {
                u8 pool_idx = GameLoop_081();
                BhPropSlot *slot;
                s32 base_x;
                s32 base_z;
                s16 pos_x;
                s16 pos_z;

                if (pool_idx == BH_PROP_POOL_INVALID) {
                    break;
                }

                slot = &pool[pool_idx];
                slot->type_id = type_id;
                slot->sub_idx = sub_idx;
                slot->cell_idx = (s8)cell_idx;
                slot->sector_slot = (s8)sector_slot;

                base_x = (((s32)map_x * 4) + (cell_idx & 3)) << BH_PROP_SUBCELL_SHIFT;
                base_z = (((s32)map_z * 4) + (cell_idx >> 2)) << BH_PROP_SUBCELL_SHIFT;
                pos_x = (s16)((sub_off_x[sub_idx] + base_x) - BH_PROP_WORLD_ORIGIN_OFFSET);
                pos_z = (s16)((sub_off_z[sub_idx] + base_z) - BH_PROP_WORLD_ORIGIN_OFFSET);
                slot->pos_x = pos_x;
                slot->pos_z = pos_z;

                if (type_id < BH_PROP_TYPE_BILLBOARD_BASE) {
                    Vec3s pos;
                    s32 hash_xz;
                    s32 hash_z;
                    s16 scale_xz;
                    void *mtx_raw = &slot->render.mtx;
                    s32 *mtx_out = mtx_raw;

                    pos.x = pos_x;
                    pos.y = (s16)(PlayerControl_012(pos_x, pos_z) >> BH_PROP_SUBCELL_SHIFT);
                    pos.z = pos_z;

                    slot->gfx_addr = dl_table[type_id];

                    hash_xz = (s32)(s16)((((u32)((s32)pos.z * (s32)pos.x) * BH_PROP_LCG_MUL) + BH_PROP_LCG_ADD) >> 16);
                    hash_z = (s32)(s16)((((u32)(s32)pos.z * BH_PROP_LCG_MUL) + BH_PROP_LCG_ADD) >> 16);
                    scale_xz = (s16)(((hash_xz / 256) % 32) + BH_PROP_MESH_SCALE_BASE);
                    scale.x = scale_xz;
                    scale.z = scale_xz;
                    scale.y = (s16)(((hash_z / 256) % 32) + BH_PROP_MESH_SCALE_BASE);

                    if (rot_flags[(gBhState_0004 * 16) + type_id] == BH_PROP_ROT_MODE_SUBIDX) {
                        rot.x = (s16)((u32)(s32)sub_idx << 14);
                    }
                    Render_Routine_003(&pos.x, &rot, &scale.x, mtx_out);
                } else {
                    GameLoop_InitBillboardQuad(slot, type_id, sub_idx, base_x, base_z);
                }
            }

            sub_idx++;
            packed = (u16)(packed >> 4);
        }
    }
}

/* Clears the prop free-list and spawns the initial 5x5 sector grid centered on (center_x, center_z). */
void GameLoop_086(s16 center_x, s16 center_z) {
    void *free_list_raw = &gArenaWork_0211;
    void *pool_raw = &gArenaWork_0851;
    void *grid_off_x_raw = &gGameData_0343;
    void *grid_off_z_raw = &gGameData_0344;
    s8 *free_list = free_list_raw;
    BhPropSlot *pool = pool_raw;
    const s32 *grid_off_x = grid_off_x_raw;
    const s32 *grid_off_z = grid_off_z_raw;
    s32 base_sector_x;
    s32 base_sector_z;
    s32 i;

    gArenaWork_0213 = 0;
    gArenaWork_0214 = 0;

    for (i = 0; i < BH_PROP_POOL_COUNT; i++) {
        free_list[i] = (s8)i;
        pool[i].sector_slot = -1;
    }

    base_sector_x = ((s32)(center_x - BH_PROP_SECTOR_ORIGIN_BIAS) >> BH_PROP_SUBCELL_SHIFT) >> 2;
    base_sector_z = ((s32)(center_z - BH_PROP_SECTOR_ORIGIN_BIAS) >> BH_PROP_SUBCELL_SHIFT) >> 2;
    gArenaWork_0215 = base_sector_x;
    gArenaWork_0216 = base_sector_z;

    for (i = 0; i < BH_PROP_VISIBLE_SECTORS; i++) {
        GameLoop_085((s16)i, (s16)(grid_off_x[i] + base_sector_x), (s16)(grid_off_z[i] + base_sector_z));
    }
}

/* Animates a swaying 3D tree/prop matrix while preserving its world translation words. */
void GameLoop_087(s32 anim_idx) {
    void *anim_raw = &gArenaWork_0212;
    void *pool_raw = &gArenaWork_0851;
    const BhPropAnimSlot *anim_table = anim_raw;
    BhPropSlot *pool = pool_raw;
    const BhPropAnimSlot *anim = &anim_table[anim_idx];
    u32 sway_angle = ((u32)anim->timer * BH_PROP_SWAY_SPEED) & 0xFFFFU;

    if ((s32)sway_angle < (s32)anim->duration) {
        BhPropSlot *slot = &pool[anim->prop_idx];
        u32 saved_trans_xy = slot->render.mtx.trans_xy;
        u32 saved_trans_zw = slot->render.mtx.trans_zw;
        s16 sin_val = sins((u16)anim->angle);
        s16 cos_val = coss((u16)anim->angle);
        BhPropSdkBridge sdk_bridge;
        BhMatrix4f scale_mtx;
        s16 tx = (s16)(saved_trans_xy >> 16);
        s16 tz = (s16)(saved_trans_zw >> 16);
        s32 hash_xz;
        s32 hash_z;
        f32 scale_xz;
        f32 scale_y;

        /* bh_sdk.h maps guOrtho to binary 0x8001E074, which is libgu guRotate. */
        sdk_bridge.sdk_ortho_fn = guOrtho;
        sdk_bridge.rotate_fn(
            &slot->render.mtx,
            (f32)sway_angle,
            (f32)((f64)(f32)sin_val / BH_PROP_TRIG_SCALE),
            0.0f,
            (f32)(-((f64)(f32)cos_val / BH_PROP_TRIG_SCALE))
        );

        hash_xz = (s32)(s16)((((u32)(s32)tx * (u32)(s32)tz * BH_PROP_LCG_MUL) + BH_PROP_LCG_ADD) >> 16);
        hash_z = (s32)(s16)((((u32)(s32)tz * BH_PROP_LCG_MUL) + BH_PROP_LCG_ADD) >> 16);
        scale_xz = (f32)(((hash_xz % 64) + BH_PROP_SWAY_SCALE_BASE) / 256);
        scale_y = (f32)(((hash_z % 64) + BH_PROP_SWAY_SCALE_BASE) / 256);
        guScale(&scale_mtx, scale_xz, scale_y, scale_xz);

        slot->render.mtx.trans_xy = saved_trans_xy;
        slot->render.mtx.trans_zw = saved_trans_zw;
    }
}

/* Animates a falling billboard prop quad by pitching its top two vertices toward the ground. */
void GameLoop_088(s32 anim_idx) {
    void *anim_raw = &gArenaWork_0212;
    void *pool_raw = &gArenaWork_0851;
    void *fall_dirs_raw = &gGameData_0035;
    const BhPropAnimSlot *anim_table = anim_raw;
    BhPropSlot *pool = pool_raw;
    const BhPropFallDir *src_dirs = fall_dirs_raw;
    const BhPropAnimSlot *anim = &anim_table[anim_idx];
    BhPropSlot *slot = &pool[anim->prop_idx];
    const BhPropBillboardDef *prop_def = GameLoop_GetBillboardDef(slot->type_id);
    u32 fall_angle = (u32)anim->timer * BH_PROP_FALL_SPEED;
    BhPropFallDir fall_dirs[4];
    s32 dir_idx;

    for (dir_idx = 0; dir_idx < 4; dir_idx++) {
        fall_dirs[dir_idx] = src_dirs[dir_idx];
    }

    if ((s32)fall_angle < (s32)anim->duration) {
        u16 masked_angle = (u16)(fall_angle & 0xFFFFU);
        u16 quadrant = (u16)(((u32)(u16)(anim->angle + BH_PROP_QUADRANT_BIAS) & 0xFFFFU) >> 14);
        const BhPropFallDir *dir = &fall_dirs[quadrant];
        f64 sin_frac = (f64)(f32)sins(masked_angle) / BH_PROP_TRIG_SCALE;
        f64 cos_frac = (f64)(f32)coss(masked_angle) / BH_PROP_TRIG_SCALE;
        f64 radius = (f64)prop_def->height;
        s16 base0_x = slot->render.vtx[1].x;
        s16 base0_y = slot->render.vtx[1].y;
        s16 base0_z = slot->render.vtx[1].z;
        s16 base2_x = slot->render.vtx[3].x;
        s16 base2_y = slot->render.vtx[3].y;
        s16 base2_z = slot->render.vtx[3].z;

        slot->render.vtx[0].x = (s16)(s32)((sin_frac * (f64)(dir->dx * prop_def->height)) + (f64)base0_x);
        slot->render.vtx[0].z = (s16)(s32)((sin_frac * (f64)(dir->dz * prop_def->height)) + (f64)base0_z);
        slot->render.vtx[0].y = (s16)(s32)((cos_frac * radius) + (f64)base0_y);

        slot->render.vtx[2].x = (s16)(s32)((sin_frac * (f64)(dir->dx * prop_def->height)) + (f64)base2_x);
        slot->render.vtx[2].z = (s16)(s32)((sin_frac * (f64)(dir->dz * prop_def->height)) + (f64)base2_z);
        slot->render.vtx[2].y = (s16)(s32)((cos_frac * radius) + (f64)base2_y);
    }
}

/* Updates prop animations, scrolls the 5x5 prop grid, and emits mesh and billboard display lists. */
void GameLoop_089(void) {
    void *anim_raw = &gArenaWork_0212;
    void *pool_raw = &gArenaWork_0851;
    BhPropAnimSlot *anim_table = anim_raw;
    const BhPropSlot *pool = pool_raw;
    s32 cell_x = (s32)(gArenaWork_0159 - BH_PROP_SECTOR_ORIGIN_BIAS) >> BH_PROP_SUBCELL_SHIFT;
    s32 sector_x = cell_x >> 2;
    s32 cell_z = (s32)(gArenaWork_0160 - BH_PROP_SECTOR_ORIGIN_BIAS) >> BH_PROP_SUBCELL_SHIFT;
    s32 sector_z = cell_z >> 2;
    u32 base_mtx_phys = GameLoop_PropPhysFromPtr(&gBhConst_0179);
    s8 prev_type;
    s32 i;

    for (i = 0; i < gArenaWork_0214; i++) {
        if (anim_table[i].anim_kind == BH_PROP_ANIM_SWAY) {
            GameLoop_087(i);
        } else if (anim_table[i].anim_kind == BH_PROP_ANIM_FALL) {
            GameLoop_088(i);
        }
        anim_table[i].timer++;
        if (anim_table[i].timer >= BH_PROP_ANIM_MAX_TICKS) {
            GameLoop_084(i);
            i--;
        }
    }

    GameLoop_ScrollSectorGrid(sector_x, sector_z);

    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_MTX_MV_LOAD, base_mtx_phys);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_PIPE_SYNC, 0U);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_OTHERMODE_H_ZSRC, BH_PROP_GFX_ZSRC_PRIM);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_CLEAR_GEOM, BH_PROP_GFX_GEOM_SHADE);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_OTHERMODE_H_PERSP, BH_PROP_GFX_TEX_PERSP_ON);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_COMBINE_HI, BH_PROP_GFX_DP_SET_COMBINE_LO);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_RENDERMODE, BH_PROP_GFX_RM_MESH);

    for (i = 0; i < BH_PROP_POOL_COUNT; i++) {
        const BhPropSlot *slot = &pool[i];

        if ((slot->type_id < BH_PROP_TYPE_BILLBOARD_BASE) && (slot->sector_slot != -1)) {
            if (GameLoop_IsPropCellVisible(slot, cell_x, cell_z, sector_x, sector_z)) {
                const void *mtx_raw = &pool[i].render;

                GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_MTX_MV_LOAD, base_mtx_phys);
                GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_MTX_MV_MUL, GameLoop_PropPhysFromPtr(mtx_raw));
                GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_DL, slot->gfx_addr);
            }
        }
    }

    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_PIPE_SYNC, 0U);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_OTHERMODE_H_ZSRC, 0U);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_OTHERMODE_H_ALPHA, BH_PROP_GFX_ALPHA_COMP_EN);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_RENDERMODE, BH_PROP_GFX_RM_BILLBOARD);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_COMBINE_CUT_HI, BH_PROP_GFX_DP_SET_COMBINE_CUT_LO);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_CLEAR_GEOM, BH_PROP_GFX_GEOM_MESH_RESET);

    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_TILE_LOAD_CMD, BH_PROP_GFX_TILE_LOAD_DESC);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_TILE_MIP0_CMD, BH_PROP_GFX_TILE_MIP0_DESC);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_TILE_SIZE, BH_PROP_GFX_TILE_MIP0_SIZE);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_TILE_MIP1_CMD, BH_PROP_GFX_TILE_MIP1_DESC);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_TILE_SIZE, BH_PROP_GFX_TILE_MIP1_SIZE);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_TILE_MIP2_CMD, BH_PROP_GFX_TILE_MIP2_DESC);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_TILE_SIZE, BH_PROP_GFX_TILE_MIP2_SIZE);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_TILE_MIP3_CMD, BH_PROP_GFX_TILE_MIP3_DESC);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_TILE_SIZE, BH_PROP_GFX_TILE_MIP3_SIZE);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_TILE_MIP4_CMD, BH_PROP_GFX_TILE_MIP4_DESC);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_TILE_SIZE, BH_PROP_GFX_TILE_MIP4_SIZE);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_TILE_MIP5_CMD, BH_PROP_GFX_TILE_MIP5_DESC);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_TILE_SIZE, BH_PROP_GFX_TILE_MIP5_SIZE);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_TEXTURE_ON_MIP, BH_PROP_GFX_TEX_SCALE_HALF);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_MTX_MV_LOAD, base_mtx_phys);

    prev_type = -1;
    for (i = 0; i < BH_PROP_POOL_COUNT; i++) {
        const BhPropSlot *slot = &pool[i];

        if ((slot->type_id >= BH_PROP_TYPE_BILLBOARD_BASE) && (slot->sector_slot != -1)) {
            if (GameLoop_IsPropCellVisible(slot, cell_x, cell_z, sector_x, sector_z)) {
                const void *vtx_raw = &pool[i].render;

                if (prev_type != slot->type_id) {
                    const BhPropBillboardDef *prop_def = GameLoop_GetBillboardDef(slot->type_id);

                    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_TIMG_CI8, slot->gfx_addr);
                    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_LOAD_SYNC, 0U);
                    if (prop_def->alpha_cutout != 0) {
                        GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_LOAD_BLOCK, BH_PROP_GFX_LOAD_CUTOUT_T0);
                        GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_OTHERMODE_H_ALPHA, BH_PROP_GFX_ALPHA_COMP_EN);
                        GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_COMBINE_CUT_HI, BH_PROP_GFX_DP_SET_COMBINE_CUT_LO);
                    } else {
                        GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_LOAD_BLOCK, BH_PROP_GFX_LOAD_SOLID_T0);
                        GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_OTHERMODE_H_ALPHA, 0U);
                        GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_COMBINE_SOL_HI, BH_PROP_GFX_DP_SET_COMBINE_SOL_LO);
                    }
                    prev_type = slot->type_id;
                }

                GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_VTX_4, GameLoop_PropPhysFromPtr(vtx_raw));
                GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_TRI2, BH_PROP_GFX_SP_TRI2_INDICES);
            }
        }
    }

    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_SET_GEOM, BH_PROP_GFX_GEOM_END_FLAGS);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_PIPE_SYNC, 0U);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_RENDERMODE, BH_PROP_GFX_RM_MESH);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_PIPE_SYNC, 0U);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_SP_TEXTURE_OFF, BH_PROP_GFX_TEX_SCALE_HALF);
    GameLoop_EmitPropGfxCmd(BH_PROP_GFX_DP_SET_COMBINE_HI, BH_PROP_GFX_DP_SET_COMBINE_LO);
}
