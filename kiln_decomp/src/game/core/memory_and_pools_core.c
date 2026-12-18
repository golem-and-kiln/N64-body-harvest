/* EEPROM save-slot queries, GameNote scrubbing/restoration, and the controller/EEPROM service thread loop. */
#include "game_api.h"
#include "core/memory_and_pools_core.h"

static u32 BhSave_ReadLe32(const u8 *bytes) {
    return (u32)bytes[0]
        | ((u32)bytes[1] << 8)
        | ((u32)bytes[2] << 16)
        | ((u32)bytes[3] << 24);
}

static void BhSave_FinalizeChecksum(s32 offset, s32 nbytes) {
    void *fn_raw = BhPacket_FinalizeChecksum;
    BhPacketFinalizeChecksumFn finalize_fn = fn_raw;

    finalize_fn(offset, nbytes);
}

static void BhSave_FinalizeAndSyncEeprom(void) {
    BhSave_FinalizeChecksum(0, BH_SAVE_PACKET_DATA_SIZE);
    if (gBhState_0115 != 0) {
        osEepromLongRead(&gBhState_0083, 0, &gBhState_0077, BH_SAVE_BUFFER_SIZE);
    }
}

s32 Core_Routine_016(s32 slot_index) {
    void *buf_raw = &gBhState_0077;
    const BhSaveBuffer *save_buf = buf_raw;

    return save_buf->slots[slot_index].level_and_completed & BH_SAVE_LEVEL_MASK;
}

void Core_Routine_017(s32 slot_index, void *out_name) {
    void *buf_raw = &gBhState_0077;
    const BhSaveBuffer *save_buf = buf_raw;
    const BhSaveSlotPacket *slot = &save_buf->slots[slot_index];
    u8 *dst = out_name;
    s32 i;

    for (i = 0; i < BH_SAVE_PLAYER_NAME_LEN; i++) {
        dst[i] = slot->player_name[i];
    }
    dst[BH_SAVE_PLAYER_NAME_LEN] = 0;
}

s32 Core_Routine_018(s32 slot_index) {
    void *buf_raw = &gBhState_0077;
    const BhSaveBuffer *save_buf = buf_raw;
    const BhSaveSlotPacket *slot = &save_buf->slots[slot_index];
    u32 total = 0;
    s32 era;

    for (era = 0; era < BH_SAVE_ERA_COUNT; era++) {
        total += BhSave_ReadLe32(slot->eras[era].score_le);
    }
    return (s32)total;
}

s32 Core_Routine_019(s32 slot_index) {
    void *buf_raw = &gBhState_0077;
    const BhSaveBuffer *save_buf = buf_raw;

    return (s32)BhSave_ReadLe32(save_buf->slots[slot_index].data_9C);
}

void Core_Routine_020(void) {
    Core_Routine_011();
    Save_WriteSlotData(gBhState_0157);
    BhSave_FinalizeAndSyncEeprom();
}

void Core_Routine_021(void) {
    Core_Routine_011();
    BhSave_FinalizeAndSyncEeprom();
}

void Core_Routine_022(void) {
    Core_Routine_015(gBhState_0157);
    BhSave_FinalizeAndSyncEeprom();
}

void Core_Routine_023(void) {
    void *buf_raw = &gBhState_0077;
    u8 *buf_bytes = buf_raw;
    s32 i;
    s32 slot;

    osSyncPrintf("SCRUB GAMENOTE\n");
    for (i = 0; i < BH_SAVE_BUFFER_SIZE; i++) {
        buf_bytes[i] = 0;
    }
    Core_Routine_012();
    for (slot = 0; slot < BH_SAVE_SLOT_COUNT; slot++) {
        Core_Routine_015(slot);
    }
    BhSave_FinalizeAndSyncEeprom();
}

void Core_Routine_024(void) {
    if (gBhState_0115 != 0) {
        osEepromLongWrite(&gBhState_0083, 0, &gBhState_0077, BH_SAVE_BUFFER_SIZE);
    }
    osSyncPrintf("RESTORE GAMENOTE\n");
    if (Core_Routine_010(0, BH_SAVE_PACKET_DATA_SIZE) == 0) {
        Core_Routine_023();
    }
}

void Core_Routine_025(void) {
    osPfsRepairId(&gBhState_0083);
}

void Core_Routine_026(void) {
    void *fn_raw = __osPfsRequestOneChannel;
    BhPfsRequestOneChannelFn request_fn = fn_raw;

    request_fn(&gBhState_0097);
}

void Core_Routine_027(s32 unused) {
    void *mesg = NULL;

    (void)unused;
    Save_InitEepromManager();
    Boot_Routine_017();
    osPfsRepairId(&gBhState_0083);

    for (;;) {
        osRecvMesg(&gBhState_0083, &mesg, BH_EEPROM_MESG_BLOCK);
        Core_Routine_026();
        Boot_Routine_018();
        Core_Routine_006();
        Core_Routine_032(BH_INPUT_DECAY_STEP);

        switch (gBhState_0127) {
            case BH_SAVE_CMD_SAVE_SLOT:
                if (gBhState_0126 != 0) {
                    Core_Routine_020();
                }
                gBhState_0127 = BH_SAVE_CMD_NONE;
                break;
            case BH_SAVE_CMD_SAVE_HISCORES:
                if (gBhState_0126 != 0) {
                    Core_Routine_021();
                }
                gBhState_0127 = BH_SAVE_CMD_NONE;
                break;
            case BH_SAVE_CMD_ERASE_SLOT:
                Core_Routine_022();
                gBhState_0127 = BH_SAVE_CMD_NONE;
                break;
            case BH_SAVE_CMD_SCRUB_GAMENOTE:
                Core_Routine_023();
                Core_Routine_013();
                gBhState_0127 = BH_SAVE_CMD_NONE;
                break;
            case BH_SAVE_CMD_COPY_SLOT:
                Core_Routine_014(gBhState_0158, gBhState_0159);
                gBhState_0127 = BH_SAVE_CMD_NONE;
                break;
            default:
                break;
        }

        Boot_Routine_017();
        osPfsRepairId(&gBhState_0083);
    }
}
