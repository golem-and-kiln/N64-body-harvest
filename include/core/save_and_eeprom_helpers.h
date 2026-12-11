#ifndef CORE_SAVE_AND_EEPROM_HELPERS_H
#define CORE_SAVE_AND_EEPROM_HELPERS_H

#include "common.h"

/* EEPROM buffer geometry and packet sizes (in bytes). */
#define BH_EEPROM_BUFFER_SIZE        0x1BD
#define BH_EEPROM_MASTER_DATA_SIZE   0x1B9
#define BH_EEPROM_HISCORE_OFFSET     4
#define BH_EEPROM_HISCORE_DATA_SIZE  0x47
#define BH_EEPROM_HISCORE_PKT_SIZE   0x4B
#define BH_EEPROM_SLOTS_OFFSET       0x4F
#define BH_EEPROM_SLOT_SIZE          0x7A
#define BH_EEPROM_SLOT_DATA_SIZE     0x76
#define BH_EEPROM_SLOT_COUNT         3

/* High-score table and save-slot array dimensions. */
#define BH_HISCORE_ENTRY_COUNT       5
#define BH_HISCORE_NAME_LEN          6
#define BH_HISCORE_DEFAULT_LANG      0xFFU
#define BH_SAVE_ERA_COUNT            6
#define BH_SAVE_PLAYER_NAME_LEN      6
#define BH_SAVE_INVENTORY_COUNT      7
#define BH_SAVE_BITMASK_BYTES        8
#define BH_SAVE_TANK_AMMO_COUNT      4

/* Default new-slot values and language/state bitflags. */
#define BH_SAVE_DEFAULT_LEVEL        1
#define BH_SAVE_DEFAULT_GAME_STATE   0x7BU
#define BH_SAVE_DEFAULT_FIRST_ITEM   2
#define BH_SAVE_DEFAULT_FIRST_KEY    1
#define BH_LANG_DISABLE_FLAG2_ID     2
#define BH_GAME_STATE_FLAG_2         0x02U
#define BH_GAME_STATE_AUDIO_MASK     0x60U
#define BH_GAME_STATE_AUDIO_SHIFT    5
#define BH_GAME_STATE_COMMS_MASK     0x18U
#define BH_GAME_STATE_COMMS_SHIFT    3
#define BH_START_POINT_COLS          6

/* Typed bridge for calling BhPacket_FinalizeChecksum with its offset/length signature. */
typedef void (*BhSaveFinalizeChecksumFn)(s32 offset, s32 nbytes);

/* In-memory high-score table entry at gBhState_0164 (0x14 bytes). */
typedef struct BhHighScoreEntry {
    u8 name[BH_HISCORE_NAME_LEN + 1];
    u8 reserved_07;
    s32 score;
    s16 stage;
    u16 reserved_0E;
    s32 extra_10;
} BhHighScoreEntry;

/* Serialized high-score entry inside the EEPROM packet (0x0E bytes). */
typedef struct BhEepromHighScoreRecord {
    u8 name[BH_HISCORE_NAME_LEN];
    u8 score_le[4];
    u8 stage;
    u8 extra_le[3];
} BhEepromHighScoreRecord;

/* High-score packet in the EEPROM buffer at offset 0x04 (0x4B bytes). */
typedef struct BhEepromHighScorePacket {
    u8 version;
    u8 header_flags;
    u8 checksum_lo;
    u8 checksum_hi;
    u8 language;
    BhEepromHighScoreRecord entries[BH_HISCORE_ENTRY_COUNT];
} BhEepromHighScorePacket;

/* In-memory per-era progress record at gBhState_0207 (8 bytes). */
typedef struct BhEraProgressEntry {
    s32 score;
    u16 time;
    u16 people_saved;
} BhEraProgressEntry;

/* Serialized per-era progress record inside a save slot (8 bytes). */
typedef struct BhEepromEraRecord {
    u8 score_le[4];
    u8 people_saved;
    u8 time_le[3];
} BhEepromEraRecord;

/* 64-bit bitmask stored as big-endian high/low 32-bit halves in RAM. */
typedef struct BhBitmask64Pair {
    u32 hi_bits;
    u32 lo_bits;
} BhBitmask64Pair;

/* Level/checkpoint start-point lookup entry in gBhConst_0166 (8 bytes). */
typedef struct BhStartPointEntry {
    u8 start_point;
    u8 trailing_01[7];
} BhStartPointEntry;

/* Serialized save-slot packet inside the EEPROM buffer (0x7A bytes). */
typedef struct BhEepromSlotPacket {
    u8 version;
    u8 header_flags;
    u8 checksum_lo;
    u8 checksum_hi;
    BhEepromEraRecord eras[BH_SAVE_ERA_COUNT];
    u8 level_and_completed;
    u8 warp_point;
    u8 game_state_le[4];
    u8 player_name[BH_SAVE_PLAYER_NAME_LEN];
    u8 inventory[BH_SAVE_INVENTORY_COUNT];
    u8 keys_le[BH_SAVE_BITMASK_BYTES];
    u8 packed_197_198;
    u8 alien_artefacts_le[2];
    u8 secondary_count_le[2];
    u8 conversation_states_le[BH_SAVE_BITMASK_BYTES];
    u8 save_counter_le[4];
    u8 beacon_states;
    u8 complete_set_le[4];
    u8 failed_set_le[4];
    u8 ammo_shifted[BH_SAVE_INVENTORY_COUNT];
    u8 current_objective;
    u8 game_info;
    u8 alpha_tank_ammo[BH_SAVE_TANK_AMMO_COUNT];
    u8 reserved_76[4];
} BhEepromSlotPacket;

/* Full 445-byte EEPROM save buffer anchored at gBhState_0077. */
typedef struct BhEepromSaveBuffer {
    u8 version;
    u8 header_flags;
    u8 checksum_lo;
    u8 checksum_hi;
    BhEepromHighScorePacket hiscore;
    BhEepromSlotPacket slots[BH_EEPROM_SLOT_COUNT];
} BhEepromSaveBuffer;

STATIC_ASSERT(sizeof(BhHighScoreEntry) == 0x14, "BhHighScoreEntry size mismatch");
STATIC_ASSERT(sizeof(BhEepromHighScoreRecord) == 0x0E, "BhEepromHighScoreRecord size mismatch");
STATIC_ASSERT(sizeof(BhEepromHighScorePacket) == BH_EEPROM_HISCORE_PKT_SIZE, "BhEepromHighScorePacket size mismatch");
STATIC_ASSERT(sizeof(BhEraProgressEntry) == 8, "BhEraProgressEntry size mismatch");
STATIC_ASSERT(sizeof(BhEepromEraRecord) == 8, "BhEepromEraRecord size mismatch");
STATIC_ASSERT(sizeof(BhStartPointEntry) == 8, "BhStartPointEntry size mismatch");
STATIC_ASSERT(sizeof(BhEepromSlotPacket) == BH_EEPROM_SLOT_SIZE, "BhEepromSlotPacket size mismatch");
STATIC_ASSERT(sizeof(BhEepromSaveBuffer) == BH_EEPROM_BUFFER_SIZE, "BhEepromSaveBuffer size mismatch");

#endif /* CORE_SAVE_AND_EEPROM_HELPERS_H */
