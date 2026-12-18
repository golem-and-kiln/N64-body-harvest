/* ROM-to-RDRAM asset DMA helpers, MIO0 compressed block probing/decompression, animation bank sizing, and level asset loader thread. */
#include "game_api.h"
#include "core/level_loader_core.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

STATIC_ASSERT(sizeof(BhLoaderAssetHeader) == BH_LOADER_HEADER_DMA_SIZE, "BhLoaderAssetHeader must be 0x18 bytes");

static s32 BhLoader_HandleToWord(void *ptr) {
    BhLoaderAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (s32)conv.addr;
}

static u32 BhLoader_HandleToU32(void *ptr) {
    BhLoaderAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

static void *BhLoader_WordToHandle(s32 addr) {
    BhLoaderAddrConv conv = { 0 };

    conv.addr = (uintptr_t)(u32)addr;
    return conv.ptr;
}

static s32 BhLoader_Align4(s32 size) {
    s32 rem = size & BH_LOADER_ALIGN4_MASK;

    if (rem != 0) {
        size = (size - rem) + BH_LOADER_ALIGN4_SIZE;
    }
    return size;
}

static s32 BhLoader_Align16(s32 addr) {
    s32 rem = addr & BH_LOADER_ALIGN16_MASK;

    if (rem != 0) {
        addr = (addr - rem) + BH_LOADER_ALIGN16_SIZE;
    }
    return addr;
}

static s32 *BhLoader_DmaRomBlock(s32 *dst_ram, s32 *rom_src, s32 transfer_size) {
    return Boot_Routine_019(&gBhState_0292, dst_ram, rom_src, transfer_size);
}

static s32 *BhLoader_AdvanceBytes(s32 *ptr, s32 byte_offset) {
    void *raw = ptr;
    u8 *bytes = raw;
    void *next_raw = &bytes[byte_offset];

    return next_raw;
}

/* Matches void(void) signature in bh_prototypes.h; MIPS callers pass (dst_ram, rom_src, size) to Boot_Routine_019(&gBhState_0292, ...). */
void BhGraphics_SubmitCommand(void) {
    return;
}

void Core_Routine_046(s32 *rom_addr, s32 *dst_buf) {
    BhLoaderOsIoMesg io_mesg;

    osWritebackDCacheAll();
    osPiStartDma(&io_mesg, BH_LOADER_PI_DMA_PRI_NORMAL, BH_LOADER_OS_READ,
                 BhLoader_HandleToU32(rom_addr), dst_buf,
                 BH_LOADER_HEADER_DMA_SIZE, &gBhState_0292);
    osRecvMesg(&gBhState_0292, NULL, BH_LOADER_OS_MESG_BLOCK);
}

s32 Core_Routine_047(s32 rom_addr) {
    BhLoaderAssetHeader header;
    void *hdr_raw = &header;
    s32 *hdr_words = hdr_raw;
    void *rom_raw = BhLoader_WordToHandle(rom_addr);
    s32 *rom_ptr = rom_raw;

    Core_Routine_046(rom_ptr, hdr_words);
    if (header.magic != BH_LOADER_MIO0_MAGIC) {
        return 0;
    }
    return rom_addr + BhLoader_Align4(header.packed_size);
}

s32 Core_Routine_048(s32 rom_addr, s32 fallback_size) {
    s32 next_addr = Core_Routine_047(rom_addr);

    if (next_addr == 0) {
        return rom_addr + fallback_size;
    }
    return next_addr;
}

s32 *Loader_DmaAligned(void *dst_ram, s32 *rom_src, s32 *scratch_buf) {
    BhLoaderAssetHeader header;
    void *hdr_raw = &header;
    s32 *hdr_words = hdr_raw;
    s32 aligned_size;

    if (gBhState_0305 == BH_LOADER_DMA_DISABLED) {
        return NULL;
    }

    Core_Routine_046(rom_src, hdr_words);
    if (header.magic != BH_LOADER_MIO0_MAGIC) {
        if ((u32)gBhState_0326 == BH_LOADER_DEBUG_MAGIC) {
            osSyncPrintf("header ID wrong, ");
        }
        return NULL;
    }

    if ((u32)gBhState_0326 == BH_LOADER_DEBUG_MAGIC) {
        osSyncPrintf("packed %6d, unpacked %6d, ", header.packed_size, header.unpacked_size);
    }

    aligned_size = BhLoader_Align4(header.packed_size);
    BhLoader_DmaRomBlock(scratch_buf, rom_src, aligned_size);
    Comms_Routine_037(scratch_buf, dst_ram);
    gBhState_0325 = header.unpacked_size;
    return BhLoader_AdvanceBytes(rom_src, aligned_size);
}

/* Matches void(void) signature in bh_prototypes.h; MIPS callers pass (dst_ram, rom_src) to Loader_DmaAligned(..., &gArenaWork_0117). */
void Loader_DmaAndAlign(void) {
    return;
}

s32 Core_Routine_049(s32 *dst_ram, s32 *rom_src, s32 fallback_size) {
    s32 *next_rom = Loader_DmaAligned(dst_ram, rom_src, &gArenaWork_0117);

    if (next_rom == NULL) {
        next_rom = BhLoader_DmaRomBlock(dst_ram, rom_src, fallback_size);
    }
    return BhLoader_HandleToWord(next_rom);
}

s32 Core_Routine_050(s32 index) {
    void *table_raw = &gBhConst_0053;
    const s32 *table = table_raw;

    return table[index & 0xFF];
}

s32 Loader_ComputeAnimBufferSize(u8 bank_index) {
    static const s32 kAnimSubBlockSizes[] = {
        BH_LOADER_ANIM_META_SIZE,
        BH_LOADER_ANIM_BANK_STRIDE,
        BH_LOADER_ANIM_SUB_STRIDE,
        BH_LOADER_ANIM_BANK_STRIDE,
        BH_LOADER_ANIM_SUB_STRIDE,
        BH_LOADER_ANIM_BANK_STRIDE,
        BH_LOADER_ANIM_SUB_STRIDE,
        BH_LOADER_ANIM_SUB_STRIDE
    };
    s32 rom_cursor = BhLoader_HandleToWord(gRomAsset_0006);
    u8 remaining = (u8)(bank_index - 1);
    s32 block_idx;
    s32 frame_idx;

    while (remaining != 0) {
        rom_cursor = BhLoader_Align16(rom_cursor);
        rom_cursor = Core_Routine_048(rom_cursor, BH_LOADER_ANIM_HEADER_CHUNK_SIZE);
        rom_cursor = BhLoader_Align16(rom_cursor);

        for (block_idx = 0; block_idx < (s32)ARRAY_COUNT(kAnimSubBlockSizes); block_idx++) {
            rom_cursor = Core_Routine_048(rom_cursor, kAnimSubBlockSizes[block_idx]);
        }

        for (frame_idx = 0; frame_idx < BH_LOADER_ANIM_FRAME_BANK_COUNT; frame_idx++) {
            rom_cursor = BhLoader_Align16(rom_cursor);
            rom_cursor = Core_Routine_047(Core_Routine_047(rom_cursor));
        }

        remaining = (u8)(remaining - 1);
    }

    return BhLoader_Align16(rom_cursor);
}

s32 Loader_LoadAnimationBanks(s32 *header_dst, s32 *lang_bank_dst, s32 *tail_dst, void *frame_dst_base, u8 bank_index, s32 *sub_bank_dst) {
    s32 meta_word = 0;
    /* Original MIPS stack slot at 0x28($sp) was uninitialized; bound to meta_word for safe C99 execution. */
    s32 *meta_ptr = &meta_word;
    s32 rom_addr = Loader_ComputeAnimBufferSize(bank_index);
    void *rom_raw = BhLoader_WordToHandle(rom_addr);
    s32 *rom_cursor = rom_raw;
    void *frame_raw = frame_dst_base;
    u8 *frame_cursor = frame_raw;
    s32 frame_idx;

    rom_cursor = BhLoader_DmaRomBlock(header_dst, rom_cursor, BH_LOADER_ANIM_HEADER_CHUNK_SIZE);
    rom_cursor = BhLoader_WordToHandle(BhLoader_Align16(BhLoader_HandleToWord(rom_cursor)));
    rom_cursor = BhLoader_DmaRomBlock(meta_ptr, rom_cursor, BH_LOADER_ANIM_META_SIZE);

    switch ((s16)gBhConst_0029) {
    case BH_LOADER_LANG_FRENCH:
        rom_cursor = BhLoader_AdvanceBytes(rom_cursor, BH_LOADER_ANIM_LANG_SLOT_SIZE);
        rom_cursor = BhLoader_DmaRomBlock(lang_bank_dst, rom_cursor, BH_LOADER_ANIM_BANK_STRIDE);
        rom_cursor = BhLoader_DmaRomBlock(sub_bank_dst, rom_cursor, BH_LOADER_ANIM_SUB_STRIDE);
        rom_cursor = BhLoader_AdvanceBytes(rom_cursor, BH_LOADER_ANIM_LANG_SLOT_SIZE);
        break;
    case BH_LOADER_LANG_GERMAN:
        rom_cursor = BhLoader_AdvanceBytes(rom_cursor, BH_LOADER_ANIM_LANG_SLOT_SIZE * 2);
        rom_cursor = BhLoader_DmaRomBlock(lang_bank_dst, rom_cursor, BH_LOADER_ANIM_BANK_STRIDE);
        rom_cursor = BhLoader_DmaRomBlock(sub_bank_dst, rom_cursor, BH_LOADER_ANIM_SUB_STRIDE);
        break;
    case BH_LOADER_LANG_ENGLISH:
    default:
        rom_cursor = BhLoader_DmaRomBlock(lang_bank_dst, rom_cursor, BH_LOADER_ANIM_BANK_STRIDE);
        rom_cursor = BhLoader_DmaRomBlock(sub_bank_dst, rom_cursor, BH_LOADER_ANIM_SUB_STRIDE);
        rom_cursor = BhLoader_AdvanceBytes(rom_cursor, BH_LOADER_ANIM_LANG_SLOT_SIZE * 2);
        break;
    }

    rom_cursor = BhLoader_DmaRomBlock(tail_dst, rom_cursor, BH_LOADER_ANIM_SUB_STRIDE);

    for (frame_idx = 0; frame_idx < BH_LOADER_ANIM_FRAME_BANK_COUNT; frame_idx++) {
        rom_cursor = BhLoader_WordToHandle(BhLoader_Align16(BhLoader_HandleToWord(rom_cursor)));
        rom_cursor = Loader_DmaAligned(frame_cursor, rom_cursor, &gArenaWork_0118);
        frame_cursor += BH_LOADER_ANIM_FRAME_STRIDE;
        rom_cursor = Loader_DmaAligned(frame_cursor, rom_cursor, &gArenaWork_0118);
        frame_cursor += BH_LOADER_ANIM_FRAME_TAIL_PAD;
    }

    return *meta_ptr;
}

s32 Loader_PollCancelMessage(void) {
    if (osRecvMesg(&gBhState_0293, NULL, BH_LOADER_OS_MESG_NOBLOCK) != -1) {
        Boot_Routine_006();
        return 1;
    }
    return 0;
}

void Loader_LoadLevelAssets(s32 unused_arg) {
    u32 anim_start = BhLoader_HandleToU32(gRomAsset_0015);
    u32 anim_end = BhLoader_HandleToU32(gRomAsset_0016);
    u32 anim_size = anim_end - anim_start;

    (void)unused_arg;

    osSyncPrintf("\n\nLoading level %d\n\n", gBhState_0004);
    gBhState_0326 = (s32)BH_LOADER_DEBUG_MAGIC;
    Loader_LoadLevelTables(gBhState_0160);
    gBhState_0326 = 0;
    Loader_LoadGameOverlay();
    Loader_LoadEraOverlay(gBhState_0160);
    Loader_VerifyModelBudget(gBhState_0160);
    Loader_LoadCommonModels();
    osSyncPrintf("------------------------------\n");
    osSyncPrintf("  Start of anim data: %x\n", anim_start);
    osSyncPrintf("    End of anim data: %x\n", anim_end);
    osSyncPrintf("                Size: %x (%.2fK)\n", anim_size, (f64)anim_size * BH_LOADER_BYTES_TO_KB);
    osSendMesg(&gBhState_0293, NULL, BH_LOADER_OS_MESG_NOBLOCK);
    __osInsertTimer(0, 0);

    for (;;) {
    }
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
