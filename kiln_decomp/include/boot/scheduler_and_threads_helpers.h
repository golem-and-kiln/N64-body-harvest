#ifndef BOOT_SCHEDULER_AND_THREADS_HELPERS_H
#define BOOT_SCHEDULER_AND_THREADS_HELPERS_H

#include "common.h"

#define BH_OS_MESG_NOBLOCK   0
#define BH_OS_MESG_BLOCK     1
#define BH_PI_DMA_PRI_NORMAL 0
#define BH_OS_READ           0
#define BH_PI_DMA_CHUNK_SIZE 0x800
#define BH_PI_DMA_DISABLED   1
#define BH_DEBUG_ROM_MAGIC   0xBABEFACEU

typedef enum BhPiStatusFlag {
    BH_PI_STATUS_DMA_BUSY = 1,
    BH_PI_STATUS_IO_BUSY  = 2,
    BH_PI_STATUS_ERROR    = 4
} BhPiStatusFlag;

typedef struct BhOsMesgHdr {
    u16 type;
    u8 pri;
    u8 status;
    void *ret_queue;
} BhOsMesgHdr;

typedef struct SchedulerAndThreadsBhOsIoMesg {
    BhOsMesgHdr hdr;
    void *dram_addr;
    u32 dev_addr;
    u32 size;
    void *pi_handle;
} SchedulerAndThreadsBhOsIoMesg;

#endif /* BOOT_SCHEDULER_AND_THREADS_HELPERS_H */
