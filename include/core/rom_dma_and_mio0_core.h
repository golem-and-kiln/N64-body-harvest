#ifndef CORE_ROM_DMA_AND_MIO0_CORE_H
#define CORE_ROM_DMA_AND_MIO0_CORE_H

#include "common.h"

/* 16-byte ROM alignment constants and inside-texture MIO0 budget limit (200 KB). */
#define BH_ROM_ALIGN16_MASK            0xFU
#define BH_ROM_ALIGN16_SIZE            0x10U
#define BH_INSIDE_TEXTURE_LIMIT_BYTES  0x30D41U

/* Address conversion union bridging u32 ROM/RAM offsets, pointers, and overlay entrypoints. */
typedef union BhLoaderAddrConv {
    uintptr_t addr;
    void *ptr;
    u8 *u8_ptr;
    const u32 *cu32_ptr;
    s32 (*ovl_entry)(s32 state);
} BhLoaderAddrConv;

/* Typed function-pointer adapters for shared loader routines with incomplete prototypes. */
typedef void (*BhLoaderSubmitDmaFn)(void *ram_dst, u32 rom_src, u32 size);
typedef u32 (*BhLoaderDmaMio0Fn)(void *ram_dst, u32 rom_src);

#endif /* CORE_ROM_DMA_AND_MIO0_CORE_H */
