/* Boot thread message synchronization and chunked PI ROM-to-RDRAM DMA transfer helpers. */
#include "game_api.h"
#include "boot/scheduler_and_threads_helpers.h"

static void Boot_LogPiStatus(u32 status) {
    switch (status) {
        case BH_PI_STATUS_IO_BUSY:
            osSyncPrintf("PI_STATUS_IO_BUSY\n");
            break;
        case BH_PI_STATUS_DMA_BUSY:
            osSyncPrintf("PI_STATUS_DMA_BUSY\n");
            break;
        case BH_PI_STATUS_ERROR:
            osSyncPrintf("PI_STATUS_ERROR\n");
            break;
        default:
            break;
    }
}

static void Boot_DmaRomChunk(SchedulerAndThreadsBhOsIoMesg *io_mesg, void *mesg_queue, u8 *rom_src, u8 *ram_dst, u32 nbytes) {
    osPiStartDma(io_mesg, BH_PI_DMA_PRI_NORMAL, BH_OS_READ,
                 (u32)(uintptr_t)rom_src, ram_dst, nbytes, mesg_queue);
    osRecvMesg(mesg_queue, NULL, BH_OS_MESG_BLOCK);
    Boot_LogPiStatus(osPiGetStatus());
}

void Boot_Routine_017(void) {
    if (gBhConst_0047 == 0) {
        Boot_Routine_016();
    }
    osRecvMesg(&gBhState_0262, &gBhState_0302, BH_OS_MESG_BLOCK);
}

void Boot_Routine_018(void) {
    osSendMesg(&gBhState_0262, NULL, BH_OS_MESG_NOBLOCK);
}

s32 *Boot_Routine_019(void *mesg_queue, s32 *dst_ram, s32 *rom_src, s32 transfer_size) {
    void *ram_raw;
    void *rom_raw;
    u8 *ram_cursor;
    u8 *rom_cursor;
    void *rom_end_raw;
    SchedulerAndThreadsBhOsIoMesg io_mesg;
    s32 block_count;
    s32 block_idx;
    s32 remainder;

    if (gBhState_0305 == BH_PI_DMA_DISABLED) {
        return NULL;
    }

    ram_raw = dst_ram;
    rom_raw = rom_src;
    ram_cursor = ram_raw;
    rom_cursor = rom_raw;
    rom_end_raw = rom_cursor + transfer_size;

    osWritebackDCacheAll();

    block_count = transfer_size / BH_PI_DMA_CHUNK_SIZE;
    for (block_idx = 0; block_idx < block_count; block_idx++) {
        Boot_DmaRomChunk(&io_mesg, mesg_queue, rom_cursor, ram_cursor, BH_PI_DMA_CHUNK_SIZE);
        rom_cursor += BH_PI_DMA_CHUNK_SIZE;
        ram_cursor += BH_PI_DMA_CHUNK_SIZE;
    }

    remainder = transfer_size - (block_count * BH_PI_DMA_CHUNK_SIZE);
    if (remainder != 0) {
        Boot_DmaRomChunk(&io_mesg, mesg_queue, rom_cursor, ram_cursor, (u32)remainder);
    }

    if ((u32)gBhState_0326 == BH_DEBUG_ROM_MAGIC) {
        osSyncPrintf("romsize %6d, ", transfer_size);
    }
    gBhState_0325 = transfer_size;
    return rom_end_raw;
}
