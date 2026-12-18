/* Overlay/asset DMA loading, segment pointer tracking, and MIO0 common-model streaming. */
#include "game_api.h"
#include "core/rom_dma_and_mio0_core.h"

static void *BhLoader_ResolveAddress(u32 addr) {
    BhLoaderAddrConv conv;

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

static u32 BhLoader_ExtractAddress(void *ptr) {
    BhLoaderAddrConv conv;

    conv.ptr = ptr;
    return (u32)conv.addr;
}

static u8 *BhLoader_OvlEntryBytes(void) {
    BhLoaderAddrConv conv;

    conv.ovl_entry = BhOverlay_InvokeActiveEntry;
    return conv.u8_ptr;
}

static void BhLoader_SubmitDma(void *ram_dst, u32 rom_src, u32 size) {
    void *fn_raw = BhGraphics_SubmitCommand;
    BhLoaderSubmitDmaFn submit_fn = fn_raw;

    submit_fn(ram_dst, rom_src, size);
}

static u32 BhLoader_DmaMio0(void *ram_dst, u32 rom_src) {
    void *fn_raw = Loader_DmaAndAlign;
    BhLoaderDmaMio0Fn dma_fn = fn_raw;

    return dma_fn(ram_dst, rom_src);
}

static u32 BhLoader_Align16(u32 addr) {
    u32 rem = addr & BH_ROM_ALIGN16_MASK;

    if (rem != 0U) {
        return (addr - rem) + BH_ROM_ALIGN16_SIZE;
    }
    return addr;
}

static s32 *BhLoader_LoadSegmentRange(s32 *ram_dst, u32 *segment_ptr_out, u32 rom_start, u32 rom_size) {
    void *dst_raw = ram_dst;
    u8 *dst_bytes = dst_raw;
    void *end_raw;

    *segment_ptr_out = BhLoader_ExtractAddress(ram_dst);
    BhLoader_SubmitDma(ram_dst, rom_start, rom_size);
    end_raw = dst_bytes + rom_size;
    return end_raw;
}

void Loader_LoadGameOverlay(void) {
    u8 *code_start = BhLoader_OvlEntryBytes();
    void *data_start_raw = &gOvlSlotData_0007;
    u8 *data_start = data_start_raw;
    void *data_end_raw = &gArenaWork_0077;
    u8 *data_end = data_end_raw;
    u32 rom_start = BhLoader_ExtractAddress(gRomAsset_0002);
    u32 rom_size = (u32)(gRomAsset_0003 - gRomAsset_0002);

    osInvalICache(code_start, (s32)(data_start - code_start));
    osInvalDCache(data_start, (s32)(data_end - data_start));
    BhLoader_SubmitDma(code_start, rom_start, rom_size);
}

void Loader_LoadEraOverlay(u8 era_id) {
    BhLoaderAddrConv rom_starts_conv;
    BhLoaderAddrConv rom_ends_conv;
    BhLoaderAddrConv ram_starts_conv;
    BhLoaderAddrConv ram_ends_conv;
    s32 slot_idx = (s32)era_id - 1;
    u32 rom_start;
    u32 rom_size;
    u32 ram_start;
    u32 ram_end;

    osSyncPrintf("Loading level %d code\n", (u32)era_id);

    rom_starts_conv.ptr = &gBhConst_0057;
    rom_ends_conv.ptr = &gBhConst_0058;
    ram_starts_conv.ptr = &gBhConst_0059;
    ram_ends_conv.ptr = &gBhConst_0060;

    rom_start = rom_starts_conv.cu32_ptr[slot_idx];
    rom_size = rom_ends_conv.cu32_ptr[slot_idx] - rom_start;
    ram_start = ram_starts_conv.cu32_ptr[slot_idx];

    BhLoader_SubmitDma(BhLoader_ResolveAddress(ram_start), rom_start, rom_size);
    osSyncPrintf("%x from %x size %x\n", ram_start, rom_start, rom_size);

    ram_end = ram_ends_conv.cu32_ptr[era_id];
    gBhState_0327 = ram_end;
    osSyncPrintf("end %x\n", ram_end);
    gBhConst_0062 = gBhState_0327;
}

void Loader_LoadCutsceneOverlay(void) {
    u8 *code_start = BhLoader_OvlEntryBytes();
    void *data_start_raw = &gOvlSlotData_0001;
    u8 *data_start = data_start_raw;
    void *bss_start_raw = &gOvlSlotData_0003;
    u8 *bss_start = bss_start_raw;
    void *bss_end_raw = &gOvlSlotData_0006;
    u8 *bss_end = bss_end_raw;
    u32 rom_start = BhLoader_ExtractAddress(gRomAsset_0003);
    u32 rom_size = (u32)(gRomAsset_0004 - gRomAsset_0003);

    osInvalICache(code_start, (s32)(data_start - code_start));
    osInvalDCache(data_start, (s32)(bss_start - data_start));
    BhLoader_SubmitDma(code_start, rom_start, rom_size);
    bzero(bss_start, (size_t)(bss_end - bss_start));
}

void Loader_LoadEraBank(u8 era_id, void *ram_dst) {
    BhLoaderAddrConv rom_table_conv;
    s32 slot_idx = (s32)era_id - 1;
    u32 rom_start;
    s32 *rom_end_ptr;
    u32 rom_end;

    rom_table_conv.ptr = &gBhConst_0056;
    rom_start = rom_table_conv.cu32_ptr[slot_idx];
    rom_end_ptr = Loader_DmaAligned(ram_dst, BhLoader_ResolveAddress(rom_start), BhLoader_ResolveAddress(gBhState_0328));
    rom_end = BhLoader_ExtractAddress(rom_end_ptr);

    if ((rom_end - rom_start) >= BH_INSIDE_TEXTURE_LIMIT_BYTES) {
        osSyncPrintf(" ******************************************\n");
        osSyncPrintf(" *\n * WARNING: inside textures too large\n *\n");
        osSyncPrintf(" ******************************************\n");
    }
}

void Loader_ResetSegmentPtr(void) {
    gBhConst_0062 = BhLoader_ExtractAddress(&gOvlSlotData_0008);
}

void Loader_LoadCommonModels(void) {
    u32 rom_addr = BhLoader_Align16(BhLoader_ExtractAddress(gRomAsset_0005));

    rom_addr = BhLoader_DmaMio0(&gArenaWork_0108, BhLoader_DmaMio0(&gArenaWork_0107, rom_addr));
    rom_addr = BhLoader_Align16(rom_addr);
    rom_addr = BhLoader_DmaMio0(&gArenaWork_0087, BhLoader_DmaMio0(&gArenaWork_0085, rom_addr));
    rom_addr = BhLoader_Align16(rom_addr);
    BhLoader_DmaMio0(&gArenaWork_0112, BhLoader_DmaMio0(&gArenaWork_0111, rom_addr));
}

/*
 * NOTE: In the binary, BhAsset_LoadOverlaySegment receives ram_dst (callers pass gBhConst_0062),
 * stores it to gBhConst_0062, DMAs gRomAsset_0009..gRomAsset_0010, and returns ram_dst + size;
 * bh_prototypes.h declares void(void).
 */
void BhAsset_LoadOverlaySegment(void) {
    void *ram_dst = BhLoader_ResolveAddress(gBhConst_0062);
    u32 rom_start = BhLoader_ExtractAddress(gRomAsset_0009);
    u32 rom_size = (u32)(gRomAsset_0010 - gRomAsset_0009);

    BhLoader_SubmitDma(ram_dst, rom_start, rom_size);
}

s32 *Loader_LoadResidentSprites(s32 *ram_dst) {
    return BhLoader_LoadSegmentRange(
        ram_dst,
        &gBhState_0328,
        BhLoader_ExtractAddress(gRomAsset_0010),
        (u32)(gRomAsset_0011 - gRomAsset_0010)
    );
}

s32 *Loader_LoadSharedAssets(u8 bank_idx, s32 *ram_dst) {
    BhLoaderAddrConv rom_starts_conv;
    BhLoaderAddrConv rom_ends_conv;
    u32 rom_start;
    u32 rom_size;

    rom_starts_conv.ptr = &gBhConst_0051;
    rom_ends_conv.ptr = &gBhConst_0052;
    rom_start = rom_starts_conv.cu32_ptr[bank_idx];
    rom_size = rom_ends_conv.cu32_ptr[bank_idx] - rom_start;

    return BhLoader_LoadSegmentRange(ram_dst, &gBhState_0329, rom_start, rom_size);
}

s32 *Loader_LoadFontBank(s32 *ram_dst) {
    return BhLoader_LoadSegmentRange(
        ram_dst,
        &gBhState_0330,
        BhLoader_ExtractAddress(gRomAsset_0011),
        (u32)(gRomAsset_0012 - gRomAsset_0011)
    );
}

s32 *Loader_LoadSkyAssets(s32 *ram_dst) {
    return BhLoader_LoadSegmentRange(
        ram_dst,
        &gBhState_0328,
        BhLoader_ExtractAddress(gRomAsset_0013),
        (u32)(gRomAsset_0014 - gRomAsset_0013)
    );
}

s32 *Loader_LoadParticleBank(u8 era_id, s32 *ram_dst) {
    BhLoaderAddrConv rom_starts_conv;
    BhLoaderAddrConv rom_ends_conv;
    s32 slot_idx = (s32)era_id - 1;
    u32 rom_start;
    u32 rom_size;

    rom_starts_conv.ptr = &gBhConst_0054;
    rom_ends_conv.ptr = &gBhConst_0055;
    rom_start = rom_starts_conv.cu32_ptr[slot_idx];
    rom_size = rom_ends_conv.cu32_ptr[slot_idx] - rom_start;

    return BhLoader_LoadSegmentRange(ram_dst, &gBhState_0329, rom_start, rom_size);
}
