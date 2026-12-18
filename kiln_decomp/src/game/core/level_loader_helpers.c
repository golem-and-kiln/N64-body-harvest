/* Level data table DMA loading, localized dialogue/sign table selection, post grid decoding, and frontend overlay loading. */
#include "game_api.h"
#include "core/level_loader_helpers.h"

/* Aligns a ROM stream cursor up to the next 16-byte DMA boundary. */
static u32 Loader_AlignRom16(u32 rom_addr) {
    u32 rem = rom_addr & BH_LOADER_ROM_ALIGN_MASK;

    if (rem != 0U) {
        rom_addr = (rom_addr - rem) + BH_LOADER_ROM_ALIGN_BYTES;
    }
    return rom_addr;
}

/* Returns the status label comparing the last unpacked/DMA byte count against expected_size. */
static const char *Loader_StatusString(u32 expected_size) {
    if ((u32)gBhState_0325 == expected_size) {
        return "OK";
    }
    return "**** ERROR ****";
}

/* Loads and decompresses a packed level table from ROM and logs its size verification. */
static u32 Loader_LoadPackedTable(const char *label, void *dst, u32 rom_cursor, u32 expected_size) {
    void *dma_raw = Loader_DmaAndAlign;
    BhLoaderDmaAlignedFn dma_aligned = dma_raw;
    u32 next_rom;

    osSyncPrintf("%s", label);
    next_rom = dma_aligned(dst, rom_cursor);
    osSyncPrintf("should be %6d, %s\n", expected_size, Loader_StatusString(expected_size));
    return next_rom;
}

/* Loads an uncompressed level table from ROM and logs its size verification. */
static u32 Loader_LoadRawTable(const char *label, void *dst, u32 rom_cursor, u32 size) {
    void *dma_raw = BhGraphics_SubmitCommand;
    BhLoaderDmaRawFn dma_fn = dma_raw;
    u32 next_rom;

    osSyncPrintf("%s", label);
    next_rom = dma_fn(dst, rom_cursor, size);
    osSyncPrintf("should be %6d, %s\n", size, Loader_StatusString(size));
    return next_rom;
}

/* Loads a localized string bank for the active language without advancing past sibling languages. */
static u32 Loader_LoadLocalizedStrings(void *dst, u32 rom_cursor, u32 size, u32 lang_stride, s16 lang_id) {
    void *dma_raw = BhGraphics_SubmitCommand;
    BhLoaderDmaRawFn dma_fn = dma_raw;

    switch (lang_id) {
    case BH_LOADER_LANG_FRENCH:
        return dma_fn(dst, rom_cursor + lang_stride, size);
    case BH_LOADER_LANG_GERMAN:
        return dma_fn(dst, rom_cursor + (lang_stride * 2U), size);
    case BH_LOADER_LANG_ENGLISH:
    default:
        return dma_fn(dst, rom_cursor, size);
    }
}

/* Loads localized dialogue offset entries and advances past all remaining language blocks. */
static u32 Loader_LoadLocalizedOffsets(void *dst, u32 rom_cursor, u32 size, u32 lang_stride, s16 lang_id) {
    void *dma_raw = BhGraphics_SubmitCommand;
    BhLoaderDmaRawFn dma_fn = dma_raw;
    u32 end_rom = dma_fn(dst, rom_cursor, size);

    switch (lang_id) {
    case BH_LOADER_LANG_FRENCH:
        return end_rom + lang_stride;
    case BH_LOADER_LANG_GERMAN:
        return end_rom;
    case BH_LOADER_LANG_ENGLISH:
    default:
        return end_rom + (lang_stride * 2U);
    }
}

/* Toggles checkerboard parity bits in the loaded level post heightmap grid. */
static void Loader_DecodePostGridParity(void) {
    void *post_raw = &gArenaWork_0088;
    u16 *post_grid = post_raw;
    u32 row;

    for (row = 0U; row < BH_POST_GRID_DIM; row++) {
        u16 row_parity = (u16)((row & 1U) << BH_POST_ROW_PARITY_SHIFT);
        u32 row_base = row * BH_POST_GRID_STRIDE;
        u32 col;

        for (col = 0U; col < BH_POST_GRID_DIM; col++) {
            u16 col_parity = (u16)((col & 1U) << BH_POST_COL_PARITY_SHIFT);
            post_grid[row_base + col] ^= (u16)(col_parity ^ row_parity);
        }
    }
}

void Loader_LoadLevelTables(u8 level_id) {
    void *dma_aligned_raw = Loader_DmaAndAlign;
    BhLoaderDmaAlignedFn dma_aligned = dma_aligned_raw;
    void *dma_raw = BhGraphics_SubmitCommand;
    BhLoaderDmaRawFn dma_fn = dma_raw;
    void *set_pri_raw = __osInsertTimer;
    BhLoaderSetThreadPriFn set_thread_pri = set_pri_raw;
    void *missions_raw = &gArenaWork_0097;
    u8 *missions_bytes = missions_raw;
    s16 lang_id = (s16)gBhConst_0029;
    u32 rom_cursor;
    u32 free_tree_structs;
    u8 mission_tag;

    rom_cursor = (u32)Core_Routine_050((s32)level_id);
    osWritebackDCacheAll();

    rom_cursor = Loader_LoadPackedTable("         postData:", &gArenaWork_0088, rom_cursor, BH_TABLE_SIZE_POST_DATA);
    rom_cursor = Loader_LoadPackedTable("      texBlockMap:", &gArenaWork_0089, rom_cursor, BH_TABLE_SIZE_TEX_BLOCK_MAP);
    rom_cursor = Loader_LoadPackedTable(" landscapeColours:", &gArenaWork_0109, rom_cursor, BH_TABLE_SIZE_LANDSCAPE_COLS);
    rom_cursor = Loader_LoadPackedTable(" landscapePalette:", &gArenaWork_0110, rom_cursor, BH_TABLE_SIZE_LANDSCAPE_PAL);

    set_thread_pri(NULL, BH_LOADER_THREAD_PRI_BOOST);

    osSyncPrintf("      treeStructs:");
    rom_cursor = dma_aligned(&gArenaWork_0091, rom_cursor);
    free_tree_structs = ((BH_TABLE_SIZE_TREE_STRUCTS - (u32)gBhState_0325) >> BH_LOADER_TREE_STRUCT_SHIFT) - 1U;
    osSyncPrintf("should be %6d, Free structs:%d\n", BH_TABLE_SIZE_TREE_STRUCTS, (s32)free_tree_structs);

    rom_cursor = Loader_LoadPackedTable("            trees:", &gArenaWork_0092, rom_cursor, BH_TABLE_SIZE_TREES);
    osWritebackDCacheAll();

    rom_cursor = Loader_LoadRawTable("          treeGfx:                                ", &gArenaWork_0093, rom_cursor, BH_TABLE_SIZE_TREE_GFX);

    rom_cursor = Loader_LoadRawTable(" WaterTableHeight:                                ", &gArenaWork_0009, rom_cursor, BH_TABLE_SIZE_WATER_HEIGHT);
    gArenaWork_0009 <<= BH_TABLE_SIZE_WATER_SHIFT;

    rom_cursor = Loader_LoadRawTable("    BuildingTypes:                                ", &gArenaWork_0105, rom_cursor, BH_TABLE_SIZE_BUILDING_TYPES);
    rom_cursor = Loader_LoadRawTable("        Buildings:                                ", &gBhState_0015, rom_cursor, BH_TABLE_SIZE_BUILDINGS);

    rom_cursor += BH_LOADER_TRIGGER_HDR_BYTES;
    osSyncPrintf("     triggerArray:                                ");
    rom_cursor = dma_fn(&gArenaWork_0094, rom_cursor, BH_TABLE_SIZE_TRIGGERS);
    osSyncPrintf("should be %6d, %s\n", BH_TABLE_SIZE_TRIGGERS, Loader_StatusString(BH_TABLE_CHECK_TRIGGERS));

    rom_cursor = Loader_LoadRawTable("      nextTrigger:                                ", &gArenaWork_0095, rom_cursor, BH_TABLE_SIZE_NEXT_TRIGGER);
    rom_cursor = Loader_LoadRawTable("    levelWaveData:                                ", &gArenaWork_0096, rom_cursor, BH_TABLE_SIZE_WAVE_DATA);
    rom_cursor = Loader_LoadRawTable("VehicleStartInfos:                                ", &gArenaWork_0106, rom_cursor, BH_TABLE_SIZE_VEH_START_INFOS);

    osSyncPrintf("         Missions:                                ");
    rom_cursor = dma_fn(&gArenaWork_0097, rom_cursor, BH_TABLE_SIZE_MISSIONS);
    osSyncPrintf("should be %6d, %s, ", BH_TABLE_SIZE_MISSIONS, Loader_StatusString(BH_TABLE_SIZE_MISSIONS));
    mission_tag = missions_bytes[0];
    if ((mission_tag == BH_MISSION_TAG_A8) || (mission_tag == BH_MISSION_TAG_90) || (mission_tag == BH_MISSION_TAG_B0)) {
        osSyncPrintf("data verified\n");
    } else {
        osSyncPrintf("**** DATA BAD ****\n");
    }

    rom_cursor = Loader_AlignRom16(rom_cursor);
    rom_cursor = Loader_LoadPackedTable("  terrainTextures:", &gArenaWork_0098, rom_cursor, BH_TABLE_SIZE_TERRAIN_TEX);
    rom_cursor = Loader_LoadPackedTable("      terrainCMAP:", &gArenaWork_0099, rom_cursor, BH_TABLE_SIZE_TERRAIN_CMAP);

    rom_cursor = Loader_AlignRom16(rom_cursor);
    rom_cursor = Loader_LoadPackedTable("      skyBackDrop:", &gArenaWork_0065, rom_cursor, BH_TABLE_SIZE_SKY_BACKDROP);
    rom_cursor = Loader_LoadPackedTable("  skyBackDropCMAP:", &gArenaWork_0067, rom_cursor, BH_TABLE_SIZE_SKY_CMAP);

    rom_cursor = Loader_AlignRom16(rom_cursor);
    rom_cursor = Loader_LoadRawTable("        typeArray:                                ", &gArenaWork_0010, rom_cursor, BH_TABLE_SIZE_TYPE_ARRAY);

    osSyncPrintf("     LandVehicles:                                ");
    rom_cursor = dma_fn(&gArenaWork_0017, rom_cursor, BH_TABLE_SIZE_LAND_VEHICLES);
    osSyncPrintf("should be %6d, %s, ", BH_TABLE_SIZE_LAND_VEHICLES, Loader_StatusString(BH_TABLE_SIZE_LAND_VEHICLES));
    if (gArenaWork_0100 == BH_LOADER_LAND_VEHICLE_MAGIC) {
        osSyncPrintf("data verified\n");
    } else {
        osSyncPrintf("**** DATA BAD ****\n");
    }

    rom_cursor = Loader_AlignRom16(rom_cursor);
    rom_cursor = Loader_LoadRawTable("     SignPostData:                                ", &gArenaWork_0102, rom_cursor, BH_TABLE_SIZE_SIGNPOST_DATA);

    rom_cursor = Loader_AlignRom16(rom_cursor);
    osSyncPrintf("      SignStrings:  %d version                              ", (s32)lang_id);
    rom_cursor = Loader_LoadLocalizedStrings(&gArenaWork_0103, rom_cursor, BH_TABLE_SIZE_SIGN_STRINGS,
                                             BH_TABLE_STRIDE_SIGN_LANG, lang_id);
    osSyncPrintf("should be %6d, %s\n", BH_TABLE_SIZE_SIGN_STRINGS, Loader_StatusString(BH_TABLE_SIZE_SIGN_STRINGS));

    osSyncPrintf("    signs_dialogue_offsets:    ");
    rom_cursor = Loader_LoadLocalizedOffsets(&gArenaWork_0104, rom_cursor, BH_TABLE_SIZE_SIGN_OFFSETS,
                                             BH_TABLE_STRIDE_SIGN_LANG, lang_id);
    osSyncPrintf("should be %6d, %s\n", BH_TABLE_SIZE_SIGN_OFFSETS, Loader_StatusString(BH_TABLE_SIZE_SIGN_OFFSETS));

    rom_cursor = Loader_AlignRom16(rom_cursor);
    osSyncPrintf("    commsMessages:                                ");
    rom_cursor = Loader_LoadLocalizedStrings(&gBhState_0354, rom_cursor, BH_TABLE_SIZE_COMMS_MSGS,
                                             BH_TABLE_STRIDE_COMMS_LANG, lang_id);
    osSyncPrintf("should be %6d, %s\n", BH_TABLE_SIZE_COMMS_MSGS, Loader_StatusString(BH_TABLE_SIZE_COMMS_MSGS));

    osSyncPrintf("    comms_dialogue_offsets:    ");
    rom_cursor = Loader_LoadLocalizedOffsets(&gBhState_0356, rom_cursor, BH_TABLE_SIZE_COMMS_OFFSETS,
                                             BH_TABLE_STRIDE_COMMS_LANG, lang_id);
    osSyncPrintf("should be %6d, %s\n", BH_TABLE_SIZE_COMMS_OFFSETS, Loader_StatusString(BH_TABLE_SIZE_COMMS_OFFSETS));

    rom_cursor = Loader_AlignRom16(rom_cursor);
    rom_cursor = Loader_LoadRawTable("commsSentenceInfo:                                ", &gBhState_0355, rom_cursor, BH_TABLE_SIZE_COMMS_SENTENCES);

    rom_cursor = Loader_AlignRom16(rom_cursor);
    rom_cursor = Loader_LoadRawTable("            Doors:                                ", &gBhState_0203, rom_cursor, BH_TABLE_SIZE_DOORS);

    Loader_LoadRawTable("         BCPoints:                                ", &gBhState_0205, rom_cursor, BH_TABLE_SIZE_BC_POINTS);

    Loader_DecodePostGridParity();
}

void Loader_LoadFrontendOverlay(void) {
    BhLoaderAddrConv fn_addr;
    BhLoaderAddrConv ovl_data_addr;
    BhLoaderAddrConv ovl_bss_start;
    BhLoaderAddrConv ovl_bss_end;
    BhLoaderAddrConv rom_start;
    BhLoaderAddrConv rom_end;
    void *dma_raw = BhGraphics_SubmitCommand;
    BhLoaderDmaRawFn dma_fn = dma_raw;
    s32 icache_size;
    s32 dcache_size;
    u32 rom_size;
    size_t bss_size;

    fn_addr.overlay_entry = BhOverlay_InvokeActiveEntry;
    ovl_data_addr.ptr = &gOvlSlotData_0002;
    ovl_bss_start.ptr = &gOvlSlotData_0004;
    ovl_bss_end.ptr = &gOvlSlotData_0005;
    rom_start.ptr = gRomAsset_0001;
    rom_end.ptr = gRomAsset_0002;

    icache_size = (s32)(ovl_data_addr.addr - fn_addr.addr);
    dcache_size = (s32)(ovl_bss_start.addr - ovl_data_addr.addr);
    rom_size = (u32)(rom_end.addr - rom_start.addr);
    bss_size = (size_t)(ovl_bss_end.addr - ovl_bss_start.addr);

    osInvalICache(fn_addr.ptr, icache_size);
    osInvalDCache(&gOvlSlotData_0002, dcache_size);
    dma_fn(fn_addr.ptr, (u32)rom_start.addr, rom_size);
    bzero(&gOvlSlotData_0004, bss_size);
}
