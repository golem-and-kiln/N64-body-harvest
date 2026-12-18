/* Segment asset bank DMA loading, memory budget diagnostics, RSP segment binding, and segmented pointer resolution. */
#include "game_api.h"
#include "core/rom_dma_and_mio0_helpers.h"

static void loader_emit_segment_cmd(u32 seg_offset, u32 kseg_addr) {
    BhLoaderAddrConv dl_conv = {0};
    BhLoaderGfxCmd *cmd;

    dl_conv.addr = (uintptr_t)gBhState_0023;
    cmd = dl_conv.ptr;
    gBhState_0023 += (u32)sizeof(BhLoaderGfxCmd);
    cmd->w0 = BH_GBI_MOVEWORD_SEGMENT | ((seg_offset & 0xFFFFU) << 8);
    cmd->w1 = kseg_addr & BH_N64_PHYS_ADDR_MASK;
}

static void *loader_resolve_segment_addr(s32 segmented_addr, u32 segment_base) {
    BhLoaderAddrConv conv = {0};

    conv.addr = (uintptr_t)(((u32)segmented_addr & BH_N64_SEG_OFFSET_MASK) + segment_base);
    return conv.ptr;
}

s32 *Loader_LoadTextureBank(s32 *segment_dst) {
    void *dma_fn_raw = BhGraphics_SubmitCommand;
    BhLoaderSubmitDmaFn submit_dma = dma_fn_raw;
    BhLoaderAddrConv rom_conv = {0};
    BhLoaderAddrConv dst_conv = {0};
    void *dst_raw = segment_dst;
    u8 *dst_bytes = dst_raw;
    void *end_raw;
    u32 bank_size = (u32)(gRomAsset_0009 - gRomAsset_0008);

    rom_conv.ptr = gRomAsset_0008;
    dst_conv.ptr = segment_dst;
    gBhState_0329 = (u32)dst_conv.addr;

    submit_dma(segment_dst, (u32)rom_conv.addr, bank_size);

    end_raw = dst_bytes + bank_size;
    return end_raw;
}

void BhDebug_LogSegmentLoad(void) {
    /* bh_prototypes.h declares BhDebug_LogSegmentLoad(void); all callers pass gBhConst_0062. */
    osSyncPrintf("------------------------------\n");
    osSyncPrintf("Start of model segment: %8x\n", gBhConst_0062);
}

void Core_Routine_051(s32 *segment_end) {
    BhLoaderAddrConv end_conv = {0};
    BhLoaderAddrConv zbuf_conv = {0};
    s32 free_bytes;

    end_conv.ptr = segment_end;
    zbuf_conv.ptr = &gArenaWork_0118;
    free_bytes = (s32)((u32)zbuf_conv.addr - (u32)end_conv.addr);

    if (free_bytes <= 0) {
        Core_Routine_044("free>0", "src/loader.c", BH_LOADER_ASSERT_LINE);
    }

    osSyncPrintf("------------------------------\n");
    osSyncPrintf("End of model segment: %8x\n", (u32)end_conv.addr);
    osSyncPrintf("    Start of ZBuffer: %8x\n", (u32)zbuf_conv.addr);
    osSyncPrintf("                Free: %x, (%.2fK)\n", (u32)free_bytes, (f64)free_bytes * BH_LOADER_KB_SCALE);
    osSyncPrintf("------------------------------\n");
}

static s32 *loader_begin_model_segment(void) {
    void *load_fn_raw = BhAsset_LoadOverlaySegment;
    BhLoaderLoadSegmentFn load_overlay_segment = load_fn_raw;
    BhLoaderAddrConv base_conv = {0};

    base_conv.addr = (uintptr_t)gBhConst_0062;
    BhDebug_LogSegmentLoad();
    return load_overlay_segment(base_conv.ptr);
}

void Core_Routine_052(void) {
    s32 *cursor = loader_begin_model_segment();

    cursor = Loader_LoadFontBank(cursor);
    cursor = Loader_LoadTextureBank(cursor);
    Core_Routine_051(cursor);
}

void Loader_VerifyModelBudget(u8 bank_id) {
    s32 *cursor = loader_begin_model_segment();

    cursor = Loader_LoadResidentSprites(cursor);
    cursor = Loader_LoadSharedAssets(bank_id, cursor);
    Core_Routine_051(cursor);
}

void Core_Routine_053(u8 bank_id) {
    s32 *cursor = loader_begin_model_segment();

    cursor = Loader_LoadSkyAssets(cursor);
    cursor = Loader_LoadParticleBank(bank_id, cursor);
    cursor = Loader_LoadFontBank(cursor);
    Core_Routine_051(cursor);
}

void Core_Routine_054(u8 bank_id) {
    void *seg_table_raw = &gBhConst_0061;
    const u32 *segment_indices = seg_table_raw;

    loader_emit_segment_cmd(BH_SEG_MW_OFF_PHYS, 0U);
    loader_emit_segment_cmd(BH_SEG_MW_OFF_MODEL, gBhConst_0062);
    loader_emit_segment_cmd(BH_SEG_MW_OFF_SKY_OR_FONT, gBhState_0328);
    loader_emit_segment_cmd(BH_SEG_MW_OFF_FONT_BANK, gBhState_0330);
    loader_emit_segment_cmd(segment_indices[bank_id] * 4U, gBhState_0329);

    if ((gBhState_0039 == BH_LOADER_MODE_GAMEPLAY) && (gBhState_0004 != BH_LOADER_ERA_COMET)) {
        loader_emit_segment_cmd(segment_indices[BH_LOADER_EXTRA_SEG_SLOT] * 4U, gBhState_0329);
    }

    Render_Routine_023();
}

void *Core_Routine_055(s32 segmented_addr) {
    return loader_resolve_segment_addr(segmented_addr, gBhState_0329);
}

void *Core_Routine_056(s32 segmented_addr) {
    return loader_resolve_segment_addr(segmented_addr, gBhConst_0062);
}

void *Core_Routine_057(s32 segmented_addr) {
    return loader_resolve_segment_addr(segmented_addr, gBhState_0328);
}

void *Core_Routine_058(s32 segmented_addr) {
    return loader_resolve_segment_addr(segmented_addr, gBhState_0330);
}
