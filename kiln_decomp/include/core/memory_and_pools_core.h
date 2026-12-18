#ifndef CORE_MEMORY_AND_POOLS_CORE_H
#define CORE_MEMORY_AND_POOLS_CORE_H

#include "common.h"

#define BH_SAVE_BUFFER_SIZE        0x1BD
#define BH_SAVE_PACKET_DATA_SIZE   0x1B9
#define BH_SAVE_SLOT_SIZE          0x7A
#define BH_SAVE_SLOT_COUNT         3
#define BH_SAVE_ERA_COUNT          6
#define BH_SAVE_PLAYER_NAME_LEN    6
#define BH_SAVE_LEVEL_MASK         0x0F
#define BH_SAVE_HISCORE_PKT_SIZE   0x4B

#define BH_EEPROM_MESG_BLOCK       1
#define BH_INPUT_DECAY_STEP        0x0A

/* EEPROM service loop command codes stored in gBhState_0127. */
typedef enum BhSaveCommand {
    BH_SAVE_CMD_NONE           = 0,
    BH_SAVE_CMD_SAVE_SLOT      = 1,
    BH_SAVE_CMD_ERASE_SLOT     = 3,
    BH_SAVE_CMD_SCRUB_GAMENOTE = 4,
    BH_SAVE_CMD_COPY_SLOT      = 5,
    BH_SAVE_CMD_SAVE_HISCORES  = 6
} BhSaveCommand;

typedef void (*BhPacketFinalizeChecksumFn)(s32 offset, s32 nbytes);
typedef s32 (*BhPfsRequestOneChannelFn)(void *pad_data);

/* Per-era progress record inside a save slot (8 bytes). */
typedef struct BhSaveEraRecord {
    u8 score_le[4];
    u8 people_saved;
    u8 time_le[3];
} BhSaveEraRecord;

/* Individual save slot packet inside the EEPROM buffer (0x7A bytes). */
typedef struct BhSaveSlotPacket {
    u8 version;
    u8 header_flags;
    u8 checksum_lo;
    u8 checksum_hi;
    BhSaveEraRecord eras[BH_SAVE_ERA_COUNT];
    u8 level_and_completed;
    u8 warp_point;
    u8 game_state_le[4];
    u8 player_name[BH_SAVE_PLAYER_NAME_LEN];
    u8 slot_bytes_40[0x0D];
    u8 data_9C[4]; /* 32-bit little-endian slot field read by Core_Routine_019 */
    u8 slot_bytes_51[0x29];
} BhSaveSlotPacket;

/* Full 445-byte EEPROM save buffer anchored at gBhState_0077. */
typedef struct BhSaveBuffer {
    u8 version;
    u8 header_flags;
    u8 checksum_lo;
    u8 checksum_hi;
    u8 hiscore_packet[BH_SAVE_HISCORE_PKT_SIZE];
    BhSaveSlotPacket slots[BH_SAVE_SLOT_COUNT];
} BhSaveBuffer;

STATIC_ASSERT(sizeof(BhSaveEraRecord) == 8, "BhSaveEraRecord size mismatch");
STATIC_ASSERT(sizeof(BhSaveSlotPacket) == BH_SAVE_SLOT_SIZE, "BhSaveSlotPacket size mismatch");
STATIC_ASSERT(sizeof(BhSaveBuffer) == BH_SAVE_BUFFER_SIZE, "BhSaveBuffer size mismatch");

#endif /* CORE_MEMORY_AND_POOLS_CORE_H */
