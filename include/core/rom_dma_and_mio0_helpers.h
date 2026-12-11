#ifndef CORE_ROM_DMA_AND_MIO0_HELPERS_H
#define CORE_ROM_DMA_AND_MIO0_HELPERS_H

#include "common.h"

/* N64 KSEG0/segment address masks and GBI G_MOVEWORD segment command constants. */
#define BH_N64_PHYS_ADDR_MASK       0x1FFFFFFFU
#define BH_N64_SEG_OFFSET_MASK      0x00FFFFFFU
#define BH_GBI_MOVEWORD_SEGMENT     0xBC000006U

/* G_MW_SEGMENT table byte offsets (segment_id * 4) for fixed RSP segments. */
#define BH_SEG_MW_OFF_PHYS          0x0000U
#define BH_SEG_MW_OFF_MODEL         0x0004U
#define BH_SEG_MW_OFF_SKY_OR_FONT   0x0014U
#define BH_SEG_MW_OFF_FONT_BANK     0x003CU

/* Segment loader budget diagnostics and display-list binding constants. */
#define BH_LOADER_ASSERT_LINE       0x47A
#define BH_LOADER_KB_SCALE          0.0009765625
#define BH_LOADER_MODE_GAMEPLAY     2
#define BH_LOADER_ERA_COMET         5
#define BH_LOADER_EXTRA_SEG_SLOT    6

/* Raw 64-bit RSP/RDP display list command pair. */
typedef struct BhLoaderGfxCmd {
    u32 w0;                     /* 0x00: Upper 32-bit GBI command word */
    u32 w1;                     /* 0x04: Lower 32-bit physical address or payload */
} BhLoaderGfxCmd;

/* Address/pointer bridge union for converting integer RDRAM addresses without casts. */
typedef union BhLoaderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhLoaderAddrConv;

/* Function-pointer adapters for shared declarations that lack full parameter lists. */
typedef void (*BhLoaderSubmitDmaFn)(void *ram_dst, u32 rom_src, u32 size);
typedef s32 *(*BhLoaderLoadSegmentFn)(s32 *dst);

#endif /* CORE_ROM_DMA_AND_MIO0_HELPERS_H */
