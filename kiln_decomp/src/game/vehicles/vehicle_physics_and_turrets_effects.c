/* Building spatial hash grid, offscreen Z-buffer heightmap generation, and roof collision sampling. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_effects.h"

STATIC_ASSERT(sizeof(BhVpteBuilding) == 0x18, "BhVpteBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVpteBuildingType) == 0x20, "BhVpteBuildingType must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhVpteGfxCmd) == 0x08, "BhVpteGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVpteDepthDecodeEntry) == 0x08, "BhVpteDepthDecodeEntry must be 0x08 bytes");

/* Converts a 32-bit guest virtual address to a host pointer without plain pointer casts. */
static void *BhVpte_AddrToPtr(u32 addr) {
    BhVpteAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Extracts the 32-bit guest virtual/segmented address from a pointer without plain casts. */
static u32 BhVpte_PtrToAddr(void *ptr) {
    BhVpteAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a KSEG0 pointer into a 29-bit physical RDRAM address for RSP/RDP commands. */
static u32 BhVpte_PtrToPhys(void *ptr) {
    return BhVpte_PtrToAddr(ptr) & BH_VPTE_PHYS_ADDR_MASK;
}

/* Appends an 8-byte RSP/RDP display list command to gBhState_0023. */
static void BhVpte_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhVpte_AddrToPtr(gBhState_0023);
    BhVpteGfxCmd *cmd = cmd_raw;

    cmd->word0 = word0;
    cmd->word1 = word1;
    gBhState_0023 += (u32)sizeof(BhVpteGfxCmd);
}

/* Invokes DestructiblesAnd_104 using its real 2-argument (dl_ptr, mode) ABI. */
static void *BhVpte_CallStripModelToBones(void *dl_ptr, s32 mode) {
    BhVpteFnBridge bridge;

    bridge.void_ptr_one_fn = DestructiblesAnd_104;
    return bridge.strip_bones_fn(dl_ptr, mode);
}

/* Invokes BhWorld_TestBitmaskPair using its real 2-argument s32-returning ABI. */
static s32 BhVpte_TestBitmaskPair(s32 group_idx, u32 bit_idx) {
    BhVpteFnBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.test_bitmask_fn(group_idx, bit_idx);
}

/* Returns typed pointers to shared building, type, hash, and heightmap tables. */
static BhVpteBuilding *BhVpte_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

static BhVpteBuildingType *BhVpte_GetBuildingTypes(void) {
    void *raw = &gArenaWork_0105;

    return raw;
}

static u16 *BhVpte_GetHashKeys(void) {
    void *raw = &gArenaWork_0676;

    return raw;
}

static u8 *BhVpte_GetHashVals(void) {
    void *raw = &gArenaWork_0678;

    return raw;
}

static u16 *BhVpte_GetHeightmapPool(void) {
    void *raw = &gArenaWork_0117;

    return raw;
}

static u8 *BhVpte_GetHeightmapSlotTags(void) {
    void *raw = &gArenaWork_0706;

    return raw;
}

static u8 *BhVpte_GetHeightmapQueue(void) {
    void *raw = &gArenaWork_0712;

    return raw;
}

u16 VehiclePhysics_169(u8 tile_x, u8 tile_z) {
    return (u16)(((u32)tile_x << BH_VPTE_TILE_SHIFT) + (u32)tile_z);
}

void VehiclePhysics_170(u8 tile_x, u8 tile_z, u8 building_idx) {
    s32 slot = VehiclePhysics_168(tile_x, tile_z);
    u16 key = VehiclePhysics_169(tile_x, tile_z);
    u16 *key_table = BhVpte_GetHashKeys();
    u8 *val_table = BhVpte_GetHashVals();
    s32 step = BH_VPTE_HASH_STEP_INIT;

    gGameData_0279 = 0U;
    for (;;) {
        if (val_table[slot] == BH_VPTE_INDEX_NONE) {
            val_table[slot] = building_idx;
            key_table[slot] = key;
            TerrainCollision_115((s8)tile_x, (s8)tile_z, BH_VPTE_TERRAIN_BUILDING_FLAG, 1);
            return;
        }

        slot = (s32)(((u32)(step + slot)) % (u32)BH_VPTE_HASH_TABLE_SIZE);
        step++;
        gGameData_0279 += 1U;
        if ((s32)gGameData_0279 >= BH_VPTE_MAX_HASH_PROBES) {
            gArenaWork_0702 = (u16)(gArenaWork_0702 + 1U);
            if (gArenaWork_0702 < BH_VPTE_MAX_HASH_WARNINGS) {
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("WARNING: Too many hashing conflicts\n");
            } else {
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                osSyncPrintf("This level data is kaput\n");
                for (;;) {
                }
            }
        }
    }
}

void VehiclePhysics_171(void) {
    u16 *key_table = BhVpte_GetHashKeys();
    u8 *val_table = BhVpte_GetHashVals();
    BhVpteBuilding *buildings = BhVpte_GetBuildings();
    const BhVpteBuildingType *btypes = BhVpte_GetBuildingTypes();
    s32 i;

    for (i = BH_VPTE_HASH_TABLE_SIZE - 1; i >= 0; i--) {
        key_table[i] = BH_VPTE_HASH_KEY_EMPTY;
        val_table[i] = BH_VPTE_INDEX_NONE;
    }

    for (i = BH_VPTE_BUILDING_LAST_IDX; i >= 0; i--) {
        BhVpteBuilding *bld = &buildings[i];

        if ((bld->flags & BH_VPTE_BLD_FLAG_ACTIVE) != 0U) {
            const BhVpteBuildingType *btype = &btypes[bld->type_id];
            s16 half_x;
            s16 half_z;

            if ((bld->flags & BH_VPTE_BLD_FLAG_SWAP_EXTENTS) != 0U) {
                half_x = btype->half_depth;
                half_z = btype->half_width;
            } else {
                half_x = btype->half_width;
                half_z = btype->half_depth;
            }

            if (bld->type_id == BH_VPTE_BLD_TYPE_EMPTY) {
                VehiclePhysics_170(
                    (u8)((s32)bld->pos_x >> BH_VPTE_TILE_SHIFT),
                    (u8)((s32)bld->pos_z >> BH_VPTE_TILE_SHIFT),
                    (u8)i
                );
                bld->flags |= BH_VPTE_BLD_FLAG_INDESTRUCTIBLE;
            } else if (gArenaWork_0685 == bld->type_id) {
                VehiclePhysics_170(
                    (u8)((s32)bld->pos_x >> BH_VPTE_TILE_SHIFT),
                    (u8)((s32)bld->pos_z >> BH_VPTE_TILE_SHIFT),
                    (u8)i
                );
            } else {
                s16 min_tx = (s16)(((s32)bld->pos_x - (s32)half_x) >> BH_VPTE_TILE_SHIFT);
                s16 max_tx = (s16)((((s32)bld->pos_x + (s32)half_x) - 1) >> BH_VPTE_TILE_SHIFT);
                s16 tx;

                for (tx = min_tx; tx <= max_tx; tx++) {
                    s16 min_tz = (s16)(((s32)bld->pos_z - (s32)half_z) >> BH_VPTE_TILE_SHIFT);
                    s16 max_tz = (s16)((((s32)bld->pos_z + (s32)half_z) - 1) >> BH_VPTE_TILE_SHIFT);
                    s16 tz;

                    for (tz = min_tz; tz <= max_tz; tz++) {
                        if (VehiclePhysics_174((s8)tx, (s8)tz) != BH_VPTE_BLD_INVALID) {
                            bld->health = 0;
                        }
                        VehiclePhysics_170((u8)tx, (u8)tz, (u8)i);
                    }
                }
            }
        }
    }
}

void VehiclePhysics_172(s32 building_idx) {
    const BhVpteBuilding *buildings = BhVpte_GetBuildings();
    const BhVpteBuildingType *btypes = BhVpte_GetBuildingTypes();
    const BhVpteBuilding *bld = &buildings[(u8)building_idx];
    const BhVpteBuildingType *btype = &btypes[bld->type_id];
    s16 half_x;
    s16 half_z;
    s32 min_tx;
    s32 max_tx;
    s32 tx;

    if ((bld->flags & BH_VPTE_BLD_FLAG_SWAP_EXTENTS) != 0U) {
        half_x = btype->half_depth;
        half_z = btype->half_width;
    } else {
        half_x = btype->half_width;
        half_z = btype->half_depth;
    }

    min_tx = ((s32)bld->pos_x - (s32)half_x) >> BH_VPTE_TILE_SHIFT;
    max_tx = (((s32)bld->pos_x + (s32)half_x) - 1) >> BH_VPTE_TILE_SHIFT;
    for (tx = min_tx; tx <= max_tx; tx++) {
        s32 min_tz = ((s32)bld->pos_z - (s32)half_z) >> BH_VPTE_TILE_SHIFT;
        s32 max_tz = (((s32)bld->pos_z + (s32)half_z) - 1) >> BH_VPTE_TILE_SHIFT;
        s32 tz;

        for (tz = min_tz; tz <= max_tz; tz++) {
            TerrainCollision_115((s8)tx, (s8)tz, BH_VPTE_TERRAIN_BUILDING_FLAG, 0);
        }
    }
}

u8 VehiclePhysics_173(s8 tile_x, s8 tile_z) {
    u8 ux = (u8)tile_x;
    u8 uz = (u8)tile_z;
    u16 key = VehiclePhysics_169(ux, uz);
    s32 slot = VehiclePhysics_168(ux, uz);
    const u16 *key_table = BhVpte_GetHashKeys();
    const u8 *val_table = BhVpte_GetHashVals();
    s32 step = BH_VPTE_HASH_STEP_INIT;

    for (;;) {
        u8 entry = val_table[slot];

        if (entry == BH_VPTE_INDEX_NONE) {
            return BH_VPTE_INDEX_NONE;
        }
        if (key == key_table[slot]) {
            return entry;
        }
        slot = (s32)(((u32)(step + slot)) % (u32)BH_VPTE_HASH_TABLE_SIZE);
        step++;
    }
}

s16 VehiclePhysics_174(s8 tile_x, s8 tile_z) {
    const BhVpteBuilding *buildings = BhVpte_GetBuildings();
    u8 idx = VehiclePhysics_173(tile_x, tile_z);

    if (idx == BH_VPTE_INDEX_NONE) {
        return BH_VPTE_BLD_INVALID;
    }
    if ((buildings[idx].flags & BH_VPTE_BLD_FLAG_ACTIVE) == 0U) {
        return BH_VPTE_BLD_INVALID;
    }
    return (s16)idx;
}

s16 VehiclePhysics_175(s16 world_x, s16 world_z) {
    const BhVpteBuilding *buildings = BhVpte_GetBuildings();
    const BhVpteBuildingType *btypes = BhVpte_GetBuildingTypes();
    s16 bld_idx = VehiclePhysics_174(
        (s8)((s32)world_x >> BH_VPTE_TILE_SHIFT),
        (s8)((s32)world_z >> BH_VPTE_TILE_SHIFT)
    );
    const BhVpteBuilding *bld;
    const BhVpteBuildingType *btype;
    s16 half_x;
    s16 half_z;

    if (bld_idx == BH_VPTE_BLD_INVALID) {
        return BH_VPTE_BLD_INVALID;
    }

    bld = &buildings[bld_idx];
    if (bld->type_id == BH_VPTE_BLD_TYPE_EMPTY) {
        return bld_idx;
    }

    btype = &btypes[bld->type_id];
    if ((bld->flags & BH_VPTE_BLD_FLAG_SWAP_EXTENTS) != 0U) {
        half_x = btype->half_depth;
        half_z = btype->half_width;
    } else {
        half_x = btype->half_width;
        half_z = btype->half_depth;
    }

    if (((s32)world_x >= ((s32)bld->pos_x - (s32)half_x)) &&
        ((s32)world_x <= ((s32)bld->pos_x + (s32)half_x)) &&
        ((s32)world_z >= ((s32)bld->pos_z - (s32)half_z)) &&
        ((s32)world_z <= ((s32)bld->pos_z + (s32)half_z))) {
        return bld_idx;
    }

    return BH_VPTE_BLD_INVALID;
}

void VehiclePhysics_176(u8 type_id, s32 is_destroyed) {
    const u8 *slot_tags = BhVpte_GetHeightmapSlotTags();
    u8 *queue = BhVpte_GetHeightmapQueue();
    u8 tag = (u8)((u32)type_id + ((is_destroyed != 0) ? BH_VPTE_TAG_DESTROYED_BIT : 0U));
    s32 i;

    for (i = BH_VPTE_HEIGHTMAP_SLOT_COUNT - 1; i >= 0; i--) {
        if (slot_tags[i] == tag) {
            return;
        }
    }

    if ((s32)gArenaWork_0711 == (s32)tag) {
        return;
    }

    for (i = BH_VPTE_HEIGHTMAP_SLOT_COUNT - 1; i >= 0; i--) {
        if (queue[i] == tag) {
            return;
        }
    }

    if (gArenaWork_0709 < BH_VPTE_HEIGHTMAP_SLOT_COUNT) {
        queue[gArenaWork_0709] = tag;
        gArenaWork_0709 = (s16)(gArenaWork_0709 + 1);
    }
}

void VehiclePhysics_177(u8 bld_type_tag, s32 fb_addr) {
    const BhVpteBuildingType *btypes = BhVpte_GetBuildingTypes();
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;
    s32 type_idx = (s32)bld_type_tag & BH_VPTE_TAG_TYPE_MASK;
    const BhVpteBuildingType *btype;
    u32 fb_phys;
    void *mtx_raw;
    s32 *mtx_ptr;
    BhVpteSdkOrthoBridge ortho_bridge;
    u32 fallback_dl;
    void *dl_ptr;

    if (type_idx >= BH_VPTE_MAX_HEIGHTMAP_TYPE) {
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
        osSyncPrintf("ERROR:Trying to generate heightmap for building type %d\n", (s32)bld_type_tag);
        return;
    }

    fb_phys = (u32)fb_addr & BH_VPTE_PHYS_ADDR_MASK;
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_DL, BhVpte_PtrToPhys(&gBhConst_0018));
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SEGMENT, BhVpte_PtrToAddr(&gRomAsset_0023));
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_CLR_GEOM, BH_VPTE_GFX_GEOM_ALL);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SET_GEOM, BH_VPTE_GFX_GEOM_ZBUF_CULL);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETSCISSOR, BH_VPTE_GFX_SCISSOR_64X64);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETCONVERT, 1U);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETCONVERT_K1, 1U);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETCONVERT_K2, BH_VPTE_HEIGHTMAP_INVALID_VAL);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETCONVERT_K3, BH_VPTE_HEIGHTMAP_INVALID_VAL);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETOTHERMODE_H, BH_VPTE_GFX_OMH_FILL_MODE);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETCIMG_16B, fb_phys);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETFILLCOLOR, BH_VPTE_GFX_FILL_Z_MAX);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_RDPPIPESYNC, 0U);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_FILLRECT, 0U);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_RDPPIPESYNC, 0U);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETCIMG_16B, BhVpte_PtrToPhys(&gArenaWork_0868));
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETZIMG, fb_phys);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETOTHERMODE_H, 0U);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETOTHERMODE_L, BH_VPTE_GFX_OML_Z_OPA_SURF);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SETCOMBINE_HI, BH_VPTE_GFX_SETCOMBINE_LO);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_SET_GEOM, BH_VPTE_GFX_GEOM_SHADE_ZBUF);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_TEXTURE, BH_VPTE_GFX_TEX_HALF_SCALE);

    btype = &btypes[type_idx];
    pos->x = 0;
    pos->y = 0;
    gBhState_0488 = (s16)(-btype->height);
    rot->x = 0;
    rot->y = (s16)BH_VPTE_ROT_Y_180;
    rot->z = BH_VPTE_ROT_Z_90;
    scale->x = (s16)(s32)((BH_VPTE_ORTHO_SCALE_NUM / (f64)((s32)btype->half_width * 2)) * BH_VPTE_ORTHO_SCALE_UNIT);
    scale->y = BH_VPTE_SCALE_Y_UNIT;
    gBhState_0408 = (s16)(s32)((BH_VPTE_ORTHO_SCALE_NUM / (f64)((s32)btype->half_depth * 2)) * BH_VPTE_ORTHO_SCALE_UNIT);

    mtx_raw = BhVpte_AddrToPtr((u32)gBhState_0024);
    mtx_ptr = mtx_raw;
    Render_Routine_003(&pos->x, rot, &scale->x, mtx_ptr);
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_VPTE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_VPTE_MTX_BYTES;

    /* Binary 0x8001DB44 (named guLookAt in bh_sdk.h) is guOrtho in libgu. */
    ortho_bridge.sdk_lookat_fn = guLookAt;
    ortho_bridge.ortho_fn(
        BhVpte_AddrToPtr((u32)gBhState_0024),
        -BH_VPTE_ORTHO_HALF_EXTENT,
        BH_VPTE_ORTHO_HALF_EXTENT,
        BH_VPTE_ORTHO_HALF_EXTENT,
        -BH_VPTE_ORTHO_HALF_EXTENT,
        0.0f,
        (f32)btype->height,
        1.0f
    );
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_MTX_MV_NOPUSH, (u32)gBhState_0024 & BH_VPTE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_VPTE_MTX_BYTES;

    fallback_dl = BhVpte_PtrToAddr(&gRspSegment_0078);
    if ((bld_type_tag & BH_VPTE_TAG_DESTROYED_BIT) != 0U) {
        if (btype->model_dl == fallback_dl) {
            dl_ptr = &gRspSegment_0078;
        } else if (btype->destroyed_dl != 0U) {
            dl_ptr = BhVpte_AddrToPtr(btype->destroyed_dl);
        } else {
            dl_ptr = BhVpte_AddrToPtr(btype->model_dl);
        }
    } else if (btype->model_dl == fallback_dl) {
        dl_ptr = &gRspSegment_0078;
    } else {
        dl_ptr = BhVpte_AddrToPtr(btype->model_dl);
    }
    BhVpte_EmitGfxCmd(BH_VPTE_GFX_DL, BhVpte_PtrToAddr(BhVpte_CallStripModelToBones(dl_ptr, 2)));

    if (gArenaWork_0685 == bld_type_tag) {
        void *era_dl_raw = &gGameData_0280;
        const u32 *era_dls = era_dl_raw;

        pos->x = BH_VPTE_SCALE_Y_UNIT;
        pos->y = 0;
        pos->z = 0;
        mtx_raw = BhVpte_AddrToPtr((u32)gBhState_0024);
        mtx_ptr = mtx_raw;
        Render_Routine_003(&pos->x, NULL, NULL, mtx_ptr);
        BhVpte_EmitGfxCmd(BH_VPTE_GFX_MTX_MV_PUSH, (u32)gBhState_0024 & BH_VPTE_PHYS_ADDR_MASK);
        gBhState_0024 += BH_VPTE_MTX_BYTES;
        BhVpte_EmitGfxCmd(BH_VPTE_GFX_DL, era_dls[gBhState_0004]);
        BhVpte_EmitGfxCmd(BH_VPTE_GFX_RDPPIPESYNC, 0U);
        BhVpte_EmitGfxCmd(BH_VPTE_GFX_POPMTX, 0U);
    }
}

void VehiclePhysics_178(s32 unused_param) {
    const BhVpteBuildingType *btypes = BhVpte_GetBuildingTypes();
    u16 *pool = BhVpte_GetHeightmapPool();
    u8 *slot_tags = BhVpte_GetHeightmapSlotTags();
    u8 *queue = BhVpte_GetHeightmapQueue();
    void *lut_raw = &gGameData_0282;
    const BhVpteDepthDecodeEntry *depth_lut = lut_raw;

    (void)unused_param;

    if (gArenaWork_0710 != 0) {
        gArenaWork_0710 = (s16)(gArenaWork_0710 - 1);
        if (gArenaWork_0710 == 0) {
            u16 *slot_buf = &pool[(s32)gArenaWork_0708 << BH_VPTE_HEIGHTMAP_SLOT_SHIFT];
            s16 height_scale = btypes[(u32)gArenaWork_0711 & (u32)BH_VPTE_TAG_TYPE_MASK].height;
            s32 i;

            for (i = 0; i < BH_VPTE_HEIGHTMAP_SAMPLES; i++) {
                u16 depth_raw = slot_buf[i];
                const BhVpteDepthDecodeEntry *band = &depth_lut[(s32)depth_raw >> BH_VPTE_DEPTH_BAND_SHIFT];
                s32 mantissa = ((s32)depth_raw >> BH_VPTE_DEPTH_MANTISSA_SHIFT) & BH_VPTE_DEPTH_MANTISSA_MASK;
                s32 z_val = (band->bias + (mantissa << band->shift)) >> BH_VPTE_DEPTH_RESULT_SHIFT;
                f64 height_f = (1.0 - ((f64)z_val / BH_VPTE_DEPTH_MAX_NORM)) * (f64)height_scale;

                if ((height_f >= 0.0) && (height_f < BH_VPTE_F64_TO_U32_LIMIT)) {
                    slot_buf[i] = (u16)(u32)height_f;
                } else {
                    slot_buf[i] = BH_VPTE_HEIGHTMAP_INVALID_VAL;
                }
            }

            slot_tags[gArenaWork_0708] = (u8)gArenaWork_0711;
            gArenaWork_0708 = (s16)(gArenaWork_0708 + 1);
            if (gArenaWork_0708 >= BH_VPTE_HEIGHTMAP_SLOT_COUNT) {
                gArenaWork_0708 = 0;
            }
            gArenaWork_0711 = (s16)BH_VPTE_INDEX_NONE;
        }
    }

    if ((gArenaWork_0709 != 0) && (gArenaWork_0710 == 0)) {
        s16 start_slot = gArenaWork_0708;
        s16 slot = start_slot;
        s32 i;

        gArenaWork_0711 = (s16)queue[0];
        do {
            u8 tag = slot_tags[slot];

            if ((tag == BH_VPTE_INDEX_NONE) ||
                ((btypes[tag].flags_1A & BH_VPTE_BTYPE_FLAG_RENDERED) == 0U)) {
                break;
            }
            slot = (s16)(slot + 1);
            if (slot >= BH_VPTE_HEIGHTMAP_SLOT_COUNT) {
                slot = 0;
            }
        } while (slot != start_slot);

        gArenaWork_0708 = slot;
        VehiclePhysics_177(
            (u8)gArenaWork_0711,
            (s32)BhVpte_PtrToAddr(&pool[(s32)gArenaWork_0708 << BH_VPTE_HEIGHTMAP_SLOT_SHIFT])
        );

        for (i = 0; i < (BH_VPTE_HEIGHTMAP_SLOT_COUNT - 1); i++) {
            queue[i] = queue[i + 1];
        }
        queue[BH_VPTE_HEIGHTMAP_SLOT_COUNT - 1] = BH_VPTE_INDEX_NONE;

        gArenaWork_0710 = BH_VPTE_HEIGHTMAP_RENDER_DELAY;
        gArenaWork_0709 = (s16)(gArenaWork_0709 - 1);
    }
}

void VehiclePhysics_179(s32 mode) {
    gArenaWork_0717 = mode;
}

s16 VehiclePhysics_180(s16 world_x, s16 world_z, s16 *out_height, s16 building_idx) {
    const BhVpteBuilding *buildings = BhVpte_GetBuildings();
    BhVpteBuildingType *btypes = BhVpte_GetBuildingTypes();
    const u16 *pool = BhVpte_GetHeightmapPool();
    const u8 *slot_tags = BhVpte_GetHeightmapSlotTags();
    const BhVpteBuilding *bld = &buildings[building_idx];
    u8 type_id = bld->type_id;
    s32 terrain_h = PlayerControl_012(world_x, world_z) >> BH_VPTE_TILE_SHIFT;
    u8 lookup_type = (type_id == BH_VPTE_BLD_TYPE_EMPTY) ? gArenaWork_0685 : type_id;
    u8 tag_offset = (((bld->flags >> BH_VPTE_BLD_FLAG_SHIFT) & 4U) != 0U) ? BH_VPTE_TAG_DESTROYED_BIT : 0U;
    u8 target_tag = (u8)(tag_offset + lookup_type);
    s32 slot_idx;
    BhVpteBuildingType *btype;
    s32 use_bridge_wall = 0;
    f32 grid_x;
    f32 grid_z;
    u8 cur_type;

    for (slot_idx = BH_VPTE_HEIGHTMAP_SLOT_COUNT - 1; slot_idx >= 0; slot_idx--) {
        if (slot_tags[slot_idx] == target_tag) {
            break;
        }
    }

    if ((gArenaWork_0685 == type_id) && (gBhState_0050 >= BH_VPTE_RADAR_THRESHOLD_ANGLE)) {
        *out_height = BH_VPTE_RADAR_DEFAULT_HEIGHT;
        return building_idx;
    }

    btype = &btypes[lookup_type];
    btype->flags_1A = (u8)(btype->flags_1A | BH_VPTE_BTYPE_FLAG_RENDERED);

    if (type_id == BH_VPTE_BLD_TYPE_EMPTY) {
        grid_x = BH_VPTE_WALL_EMPTY_GRID_X;
        if ((bld->flags & BH_VPTE_BLD_FLAG_SWAP_EXTENTS) != 0U) {
            grid_z = (f32)((s32)(world_x & BH_VPTE_COORD_BYTE_MASK) >> BH_VPTE_SUBTILE_SHIFT);
        } else {
            grid_z = (f32)((s32)(world_z & BH_VPTE_COORD_BYTE_MASK) >> BH_VPTE_SUBTILE_SHIFT);
        }
    } else {
        u32 rot = bld->flags & BH_VPTE_BLD_FLAG_ROT_MASK;
        f32 local_x = (f32)((s32)world_x - (s32)bld->pos_x);
        f32 local_z = (f32)((s32)world_z - (s32)bld->pos_z);
        f32 abs_x;
        f32 abs_z;
        f32 half_w_f;
        f32 half_d_f;

        switch (rot) {
            case BH_VPTE_ROT_0:
                local_x = -local_x;
                break;
            case BH_VPTE_ROT_90: {
                f32 prev_x = local_x;

                local_x = local_z;
                local_z = prev_x;
                break;
            }
            case BH_VPTE_ROT_180:
                local_z = -local_z;
                break;
            case BH_VPTE_ROT_270: {
                f32 prev_z = local_z;

                local_z = -local_x;
                local_x = -prev_z;
                break;
            }
            default:
                break;
        }

        abs_x = (local_x >= 0.0f) ? local_x : -local_x;
        half_w_f = (f32)btype->half_width;
        if (half_w_f < abs_x) {
            *out_height = (s16)terrain_h;
            return BH_VPTE_BLD_INVALID;
        }

        abs_z = (local_z >= 0.0f) ? local_z : -local_z;
        half_d_f = (f32)btype->half_depth;
        if (half_d_f < abs_z) {
            *out_height = (s16)terrain_h;
            return BH_VPTE_BLD_INVALID;
        }

        grid_x = (f32)(((f64)local_x * (BH_VPTE_GRID_HALF_SPAN / (f64)half_w_f)) + BH_VPTE_GRID_HALF_SPAN);
        grid_z = (f32)(((f64)local_z * (BH_VPTE_GRID_HALF_SPAN / (f64)half_d_f)) + BH_VPTE_GRID_HALF_SPAN);

        if ((gArenaWork_0685 == type_id) &&
            (((s32)(world_z & BH_VPTE_COORD_BYTE_MASK) >> BH_VPTE_SUBTILE_SHIFT) < BH_VPTE_BRIDGE_WALL_SUBTILE_MAX)) {
            use_bridge_wall = 1;
        }
    }

    if ((f64)grid_x > BH_VPTE_GRID_MAX_COORD_D) {
        grid_x = BH_VPTE_GRID_MAX_COORD;
    }
    if ((f64)grid_z > BH_VPTE_GRID_MAX_COORD_D) {
        grid_z = BH_VPTE_GRID_MAX_COORD;
    }

    if (slot_idx == -1) {
        *out_height = (s16)(bld->pos_y + btype->height);
        if ((s32)*out_height < terrain_h) {
            *out_height = (s16)terrain_h;
            return BH_VPTE_BLD_INVALID;
        }
        return building_idx;
    }

    *out_height = (s16)pool[
        (slot_idx << BH_VPTE_HEIGHTMAP_SLOT_SHIFT) +
        (s32)(s16)grid_x +
        ((s32)(s16)grid_z << BH_VPTE_HEIGHTMAP_STRIDE_SHIFT)
    ];

    cur_type = bld->type_id;
    if ((gArenaWork_0686 == cur_type) && (gBhState_0068 == BH_VPTE_GAME_STATE_3)) {
        f64 gz_d = (f64)grid_z;

        if (gz_d > BH_VPTE_SLOPE_GRID_Z_MIN) {
            *out_height = (s16)(s32)(((BH_VPTE_SLOPE_GRID_Z_TOP - gz_d) * BH_VPTE_SLOPE_HEIGHT_SCALE) +
                                     BH_VPTE_SLOPE_HEIGHT_BASE);
            cur_type = bld->type_id;
        }
    }

    if (gArenaWork_0717 != 0) {
        switch (gBhState_0004) {
            case BH_VPTE_ERA_1:
                if ((btypes[cur_type].model_dl == BhVpte_PtrToAddr(&gRspSegment_0135)) &&
                    (grid_x > BH_VPTE_ERA1_DOOR_X_MIN) &&
                    (grid_x < BH_VPTE_ERA1_DOOR_X_MAX) &&
                    (grid_z > BH_VPTE_ERA1_DOOR_Z_MIN)) {
                    *out_height = 0;
                    cur_type = bld->type_id;
                }
                break;
            case BH_VPTE_ERA_2: {
                u32 model_dl = btypes[cur_type].model_dl;

                if ((model_dl == BhVpte_PtrToAddr(&gRspSegment_0141)) &&
                    (grid_x > BH_VPTE_ERA2_DOOR_X_MIN) &&
                    (grid_x < BH_VPTE_ERA2_DOOR_X_MAX) &&
                    (grid_z > BH_VPTE_ERA2_DOOR_Z_MIN)) {
                    if ((VehiclePhysics_174(BH_VPTE_ERA2_GATE_TILE_X, BH_VPTE_ERA2_GATE_TILE_Z) != building_idx) ||
                        (BhVpte_TestBitmaskPair(0, BH_VPTE_ERA2_GATE_BIT_IDX) != 0)) {
                        *out_height = 0;
                    }
                    cur_type = bld->type_id;
                } else if ((model_dl == BhVpte_PtrToAddr(&gRspSegment_0144)) &&
                           (grid_x > BH_VPTE_ERA2_ALT_X_MIN) &&
                           (grid_x < BH_VPTE_ERA2_ALT_X_MAX) &&
                           (grid_z > BH_VPTE_ERA2_ALT_Z_MIN)) {
                    *out_height = 0;
                    cur_type = bld->type_id;
                }
                break;
            }
            case BH_VPTE_ERA_3:
                if ((btypes[cur_type].model_dl == BhVpte_PtrToAddr(&gRspSegment_0151)) &&
                    (grid_x > BH_VPTE_ERA3_DOOR_X_MIN) &&
                    (grid_x < BH_VPTE_ERA3_DOOR_X_MAX)) {
                    *out_height = 0;
                    cur_type = bld->type_id;
                }
                break;
            default:
                break;
        }
    }

    if ((cur_type == BH_VPTE_BLD_TYPE_EMPTY) || (use_bridge_wall != 0)) {
        s16 end_pos_idx = 0;
        s16 end_neg_idx = 0;
        const BhVpteBuilding *bld_pos;
        const BhVpteBuilding *bld_neg;
        s16 span_len;
        s16 dist_from_mid;
        s16 slope_angle;

        (void)VehiclePhysics_117(world_x, world_z, &end_pos_idx, &end_neg_idx);
        bld_pos = &buildings[end_pos_idx];
        bld_neg = &buildings[end_neg_idx];

        if (bld_pos->pos_x == bld_neg->pos_x) {
            s32 dz = (s32)bld_neg->pos_z - (s32)bld_pos->pos_z;

            span_len = (s16)((dz >= 0) ? dz : -dz);
            dist_from_mid = (s16)(((dz >> 1) + (s32)bld_pos->pos_z) - (s32)world_z);
        } else {
            s32 dx = (s32)bld_neg->pos_x - (s32)bld_pos->pos_x;

            span_len = (s16)((dx >= 0) ? dx : -dx);
            dist_from_mid = (s16)(((dx >> 1) + (s32)bld_pos->pos_x) - (s32)world_x);
        }

        slope_angle = VehiclePhysics_144(
            (s16)((s32)world_x >> BH_VPTE_TILE_SHIFT),
            (s16)((s32)world_z >> BH_VPTE_TILE_SHIFT)
        );
        *out_height = (s16)(*out_height - VehiclePhysics_118(
            slope_angle,
            (s16)(((s32)span_len - BH_VPTE_BRIDGE_GAP_OFFSET) >> 1),
            dist_from_mid
        ));
    }

    if (*out_height != 0) {
        *out_height = (s16)(*out_height + bld->pos_y);
        if ((s32)*out_height < terrain_h) {
            *out_height = (s16)terrain_h;
            return BH_VPTE_BLD_INVALID;
        }
        if (((btype->flags_1A & BH_VPTE_BTYPE_FLAG_HEIGHTMAP_EXACT) == 0U) &&
            (gArenaWork_0717 == 0) &&
            (*out_height != 0)) {
            *out_height = (s16)(btype->height + bld->pos_y);
        }
        return building_idx;
    }

    *out_height = (s16)(PlayerControl_012(world_x, world_z) >> BH_VPTE_TILE_SHIFT);
    return BH_VPTE_BLD_INVALID;
}
