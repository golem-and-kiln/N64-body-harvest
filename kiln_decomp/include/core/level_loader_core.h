#ifndef CORE_LEVEL_LOADER_CORE_H
#define CORE_LEVEL_LOADER_CORE_H

#include "common.h"

/* PI DMA and message queue flags for level asset loading. */
#define BH_LOADER_OS_MESG_NOBLOCK        0
#define BH_LOADER_OS_MESG_BLOCK          1
#define BH_LOADER_PI_DMA_PRI_NORMAL      0
#define BH_LOADER_OS_READ                0
#define BH_LOADER_DMA_DISABLED           1
#define BH_LOADER_HEADER_DMA_SIZE        0x18

/* Compressed asset magic, debug logging sentinel, and alignment constants. */
#define BH_LOADER_MIO0_MAGIC             0x4D494F30U
#define BH_LOADER_DEBUG_MAGIC            0xBABEFACEU
#define BH_LOADER_ALIGN4_MASK            3
#define BH_LOADER_ALIGN4_SIZE            4
#define BH_LOADER_ALIGN16_MASK           0xF
#define BH_LOADER_ALIGN16_SIZE           0x10

/* Animation bank layout strides and counts. */
#define BH_LOADER_ANIM_HEADER_CHUNK_SIZE 0xFE00
#define BH_LOADER_ANIM_META_SIZE         4
#define BH_LOADER_ANIM_BANK_STRIDE       0x3800
#define BH_LOADER_ANIM_SUB_STRIDE        0x100
#define BH_LOADER_ANIM_LANG_SLOT_SIZE    (BH_LOADER_ANIM_BANK_STRIDE + BH_LOADER_ANIM_SUB_STRIDE)
#define BH_LOADER_ANIM_FRAME_BANK_COUNT  0xC
#define BH_LOADER_ANIM_FRAME_STRIDE      0x1400
#define BH_LOADER_ANIM_FRAME_TAIL_PAD    0x200
#define BH_LOADER_BYTES_TO_KB            0.0009765625

/* Language indices in gBhConst_0029 selecting per-language animation sub-banks. */
typedef enum BhLoaderLangId {
    BH_LOADER_LANG_ENGLISH = 0,
    BH_LOADER_LANG_FRENCH  = 1,
    BH_LOADER_LANG_GERMAN  = 2
} BhLoaderLangId;

/* Union for converting between pointer handles and integer ROM/RAM addresses without casts. */
typedef union BhLoaderAddrConv {
    uintptr_t addr;
    void *ptr;
} BhLoaderAddrConv;

/* Libultra message header used inside PI I/O request blocks. */
typedef struct BhLoaderOsMesgHdr {
    u16 type;
    u8 pri;
    u8 status;
    void *ret_queue;
} BhLoaderOsMesgHdr;

/* Libultra PI DMA I/O message block passed to osPiStartDma. */
typedef struct BhLoaderOsIoMesg {
    BhLoaderOsMesgHdr hdr;
    void *dram_addr;
    u32 dev_addr;
    u32 size;
    void *pi_handle;
} BhLoaderOsIoMesg;

/* Compressed MIO0-style asset header read from ROM (0x18 bytes). */
typedef struct BhLoaderAssetHeader {
    u32 magic;          /* 0x00: Format identifier ("MIO0" = 0x4D494F30) */
    s32 packed_size;    /* 0x04: Compressed payload byte length */
    s32 unpacked_size;  /* 0x08: Decompressed output byte length */
    s32 match_offset;   /* 0x0C: Offset to 16-bit backref stream */
    s32 literal_offset; /* 0x10: Offset to literal byte stream */
    s32 initial_bits;   /* 0x14: First word of bitstream / trailing DMA word */
} BhLoaderAssetHeader;

#endif /* CORE_LEVEL_LOADER_CORE_H */
