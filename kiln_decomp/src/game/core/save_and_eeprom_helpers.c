/* EEPROM high-score serialization and save-slot pack/unpack/copy/erase helpers. */
#include "game_api.h"
#include "core/save_and_eeprom_helpers.h"

static const BhHighScoreEntry sDefaultHighScores[BH_HISCORE_ENTRY_COUNT] = {
    { { 'J', 'O', 'H', 'N', ' ', 'W', 0 }, 0, 500000,  4, 0, 0 },
    { { 'S', 'T', 'A', 'C', 'E', 'Y', 0 }, 0, 400000,  8, 0, 0 },
    { { 'A', 'L', 'A', 'N', ' ', 'D', 0 }, 0, 300000, 12, 0, 0 },
    { { 'A', 'D', 'A', 'M', ' ', 'F', 0 }, 0, 200000, 16, 0, 0 },
    { { 'R', 'I', 'K', ' ', ' ', 'R', 0 }, 0, 100000, 20, 0, 0 }
};

static void BhSave_WriteLe16(u8 *dst, u16 value) {
    dst[0] = (u8)value;
    dst[1] = (u8)(value >> 8);
}

static void BhSave_WriteLe24(u8 *dst, u32 value) {
    dst[0] = (u8)value;
    dst[1] = (u8)(value >> 8);
    dst[2] = (u8)(value >> 16);
}

static void BhSave_WriteLe32(u8 *dst, u32 value) {
    dst[0] = (u8)value;
    dst[1] = (u8)(value >> 8);
    dst[2] = (u8)(value >> 16);
    dst[3] = (u8)(value >> 24);
}

static void BhSave_WriteLe64(u8 *dst, u64 value) {
    s32 i;

    for (i = 0; i < BH_SAVE_BITMASK_BYTES; i++) {
        dst[i] = (u8)(value >> (i * 8));
    }
}

static u16 BhSave_ReadLe16(const u8 *src) {
    return (u16)((u32)src[0] | ((u32)src[1] << 8));
}

static u32 BhSave_ReadLe24(const u8 *src) {
    return (u32)src[0]
        | ((u32)src[1] << 8)
        | ((u32)src[2] << 16);
}

static u32 BhSave_ReadLe32(const u8 *src) {
    return (u32)src[0]
        | ((u32)src[1] << 8)
        | ((u32)src[2] << 16)
        | ((u32)src[3] << 24);
}

static u64 BhSave_ReadLe64(const u8 *src) {
    u64 value = 0;
    s32 i;

    for (i = 0; i < BH_SAVE_BITMASK_BYTES; i++) {
        value += (u64)src[i] << (i * 8);
    }
    return value;
}

static void BhSave_FinalizeChecksum(s32 offset, s32 nbytes) {
    void *fn_raw = BhPacket_FinalizeChecksum;
    BhSaveFinalizeChecksumFn finalize_fn = fn_raw;

    finalize_fn(offset, nbytes);
}

static void BhSave_SerializeHighScoreEntries(BhEepromHighScorePacket *pkt, const BhHighScoreEntry *entries) {
    s32 i;
    s32 ch;

    for (i = 0; i < BH_HISCORE_ENTRY_COUNT; i++) {
        const BhHighScoreEntry *src = &entries[i];
        BhEepromHighScoreRecord *dst = &pkt->entries[i];

        for (ch = 0; ch < BH_HISCORE_NAME_LEN; ch++) {
            dst->name[ch] = src->name[ch];
        }
        BhSave_WriteLe32(dst->score_le, (u32)src->score);
        dst->stage = (u8)src->stage;
        BhSave_WriteLe24(dst->extra_le, (u32)src->extra_10);
    }
    BhSave_FinalizeChecksum(BH_EEPROM_HISCORE_OFFSET, BH_EEPROM_HISCORE_DATA_SIZE);
}

void Core_Routine_011(void) {
    void *buf_raw = &gBhState_0077;
    BhEepromSaveBuffer *save_buf = buf_raw;
    void *scores_raw = &gBhState_0164;
    const BhHighScoreEntry *scores = scores_raw;
    void *lang_raw = &gBhConst_0029;
    const s16 *lang_ptr = lang_raw;

    save_buf->hiscore.language = (u8)(*lang_ptr);
    BhSave_SerializeHighScoreEntries(&save_buf->hiscore, scores);
}

void Core_Routine_012(void) {
    void *buf_raw = &gBhState_0077;
    BhEepromSaveBuffer *save_buf = buf_raw;

    save_buf->hiscore.language = BH_HISCORE_DEFAULT_LANG;
    BhSave_SerializeHighScoreEntries(&save_buf->hiscore, sDefaultHighScores);
}

void Core_Routine_013(void) {
    void *buf_raw = &gBhState_0077;
    const BhEepromSaveBuffer *save_buf = buf_raw;
    void *scores_raw = &gBhState_0164;
    BhHighScoreEntry *scores = scores_raw;
    void *lang_raw = &gBhConst_0029;
    s16 *lang_ptr = lang_raw;
    s32 i;
    s32 ch;

    while (Core_Routine_010(BH_EEPROM_HISCORE_OFFSET, BH_EEPROM_HISCORE_DATA_SIZE) == 0) {
        Core_Routine_012();
    }

    *lang_ptr = (s16)save_buf->hiscore.language;
    for (i = 0; i < BH_HISCORE_ENTRY_COUNT; i++) {
        const BhEepromHighScoreRecord *src = &save_buf->hiscore.entries[i];
        BhHighScoreEntry *dst = &scores[i];

        for (ch = 0; ch < BH_HISCORE_NAME_LEN; ch++) {
            dst->name[ch] = src->name[ch];
        }
        dst->name[BH_HISCORE_NAME_LEN] = 0;
        dst->score = (s32)BhSave_ReadLe32(src->score_le);
        dst->stage = (s16)src->stage;
        dst->extra_10 = (s32)BhSave_ReadLe24(src->extra_le);
    }
}

void Save_WriteSlotData(s32 slot_index) {
    void *buf_raw = &gBhState_0077;
    BhEepromSaveBuffer *save_buf = buf_raw;
    BhEepromSlotPacket *slot = &save_buf->slots[slot_index];
    void *eras_raw = &gBhState_0207;
    const BhEraProgressEntry *eras = eras_raw;
    u8 *player_name = &gBhState_0162;
    u8 *inventory = &gBhState_0172;
    s16 *ammo = &gBhState_0175;
    void *shifts_raw = &gBhConst_0025;
    const u32 *ammo_shifts = shifts_raw;
    void *keys_raw = &gBhState_0193;
    const BhBitmask64Pair *keys_pair = keys_raw;
    void *conv_raw = &gBhState_0195;
    const BhBitmask64Pair *conv_pair = conv_raw;
    u64 keys_mask;
    u64 conv_mask;
    s32 i;

    for (i = 0; i < BH_SAVE_ERA_COUNT; i++) {
        osSyncPrintf("Save:score %d\n", (u8)eras[i].score);
        BhSave_WriteLe32(slot->eras[i].score_le, (u32)eras[i].score);
        osSyncPrintf("People %d\n", (u8)eras[i].people_saved);
        slot->eras[i].people_saved = (u8)eras[i].people_saved;
        osSyncPrintf("Time %d\n", (u8)eras[i].time);
        BhSave_WriteLe24(slot->eras[i].time_le, (u32)eras[i].time);
    }

    osSyncPrintf("-----Save Info-------\n");
    slot->level_and_completed = (u8)((gBhState_0161 << 4) | gBhState_0004);
    osSyncPrintf("Level:%d, completed %d\n", (u8)gBhState_0004, (u8)gBhState_0161);

    slot->warp_point = (u8)gBhState_0027;
    osSyncPrintf("WarpPointNumber :%d\n", (u8)gBhState_0027);

    BhSave_WriteLe32(slot->game_state_le, (u32)gBhConst_0001);
    osSyncPrintf("Game State %x\n", (u8)gBhConst_0001);

    for (i = 0; i < BH_SAVE_PLAYER_NAME_LEN; i++) {
        slot->player_name[i] = player_name[i];
    }

    osSyncPrintf("Inventory\n{");
    for (i = 0; i < BH_SAVE_INVENTORY_COUNT; i++) {
        slot->inventory[i] = inventory[i];
        osSyncPrintf("SAVING Inventory[%d] = %d,\n", i, inventory[i]);
    }
    osSyncPrintf("}\n");

    keys_mask = ((u64)keys_pair->hi_bits << 32) | (u64)keys_pair->lo_bits;
    osSyncPrintf("\nKeys:\n");
    BhSave_WriteLe64(slot->keys_le, keys_mask);
    osSyncPrintf("(%llX)\n", keys_mask);

    slot->packed_197_198 = (u8)((gBhState_0197 << 4) + gBhState_0198);
    BhSave_WriteLe16(slot->alien_artefacts_le, (u16)gBhState_0167);
    osSyncPrintf("\n*************SAVING AlienArtefacts=%<path/to/n>", (u8)gBhState_0167);

    BhSave_WriteLe16(slot->secondary_count_le, (u16)gBhState_0168);

    conv_mask = ((u64)conv_pair->hi_bits << 32) | (u64)conv_pair->lo_bits;
    osSyncPrintf("\nConversation states:\n");
    BhSave_WriteLe64(slot->conversation_states_le, conv_mask);
    osSyncPrintf("(%llX)\n", conv_mask);

    if (gBhState_0206 == 0U) {
        gBhState_0206 = 1U;
    }
    BhSave_WriteLe32(slot->save_counter_le, gBhState_0206);

    slot->beacon_states = (u8)gBhState_0026;
    osSyncPrintf("beacon states:%d\n", (u8)gBhState_0026);

    BhSave_WriteLe32(slot->complete_set_le, gBhState_0182);
    osSyncPrintf("complete set: %x\n", (u8)gBhState_0182);

    BhSave_WriteLe32(slot->failed_set_le, gBhState_0183);
    osSyncPrintf("failed set: %x\n", (u8)gBhState_0183);

    osSyncPrintf("AMMO SAVE\n{");
    osSyncPrintf("SAVING AMMO to the nearest multiple of 1, 2 or 4\n");
    for (i = 0; i < BH_SAVE_INVENTORY_COUNT; i++) {
        u8 item_id = inventory[i];

        slot->ammo_shifted[i] = (u8)(ammo[item_id] >> ammo_shifts[item_id]);
        osSyncPrintf("SAVING aAmmunition[%d]==%d,", i, (u8)ammo[i]);
    }

    slot->current_objective = gBhState_0005;
    osSyncPrintf("current objective:%d\n", gBhState_0005);

    slot->game_info = gBhState_0210;
    osSyncPrintf("game info:%d\n", gBhState_0210);

    slot->alpha_tank_ammo[0] = (u8)gBhState_0176;
    slot->alpha_tank_ammo[1] = (u8)gBhState_0178;
    slot->alpha_tank_ammo[2] = (u8)gBhState_0179;
    slot->alpha_tank_ammo[3] = (u8)gBhState_0177;
    osSyncPrintf("alpha tank ammos: %d,%d,%d,%d\n",
                 (u8)gBhState_0176, (u8)gBhState_0178, gBhState_0179, (s32)gBhState_0177);
    osSyncPrintf("}\n");

    BhSave_FinalizeChecksum((slot_index * BH_EEPROM_SLOT_SIZE) + BH_EEPROM_SLOTS_OFFSET,
                            BH_EEPROM_SLOT_DATA_SIZE);
    osSyncPrintf("------------------------------\n");
}

void Core_Routine_014(s32 src_slot, s32 dst_slot) {
    void *buf_raw = &gBhState_0077;
    BhEepromSaveBuffer *save_buf = buf_raw;
    void *src_raw = save_buf->slots[src_slot].eras;
    void *dst_raw = save_buf->slots[dst_slot].eras;
    const u8 *src_bytes = src_raw;
    u8 *dst_bytes = dst_raw;
    s32 i;

    for (i = 0; i < BH_EEPROM_SLOT_DATA_SIZE; i++) {
        dst_bytes[i] = src_bytes[i];
    }

    BhSave_FinalizeChecksum((dst_slot * BH_EEPROM_SLOT_SIZE) + BH_EEPROM_SLOTS_OFFSET,
                            BH_EEPROM_SLOT_DATA_SIZE);
    BhSave_FinalizeChecksum(0, BH_EEPROM_MASTER_DATA_SIZE);
    if (gBhState_0115 != 0) {
        osEepromLongRead(&gBhState_0083, 0, &gBhState_0077, BH_EEPROM_BUFFER_SIZE);
    }
}

void Core_Routine_015(s32 slot_index) {
    void *buf_raw = &gBhState_0077;
    BhEepromSaveBuffer *save_buf = buf_raw;
    BhEepromSlotPacket *slot = &save_buf->slots[slot_index];
    s32 i;

    for (i = 0; i < BH_SAVE_ERA_COUNT; i++) {
        BhSave_WriteLe32(slot->eras[i].score_le, 0U);
        slot->eras[i].people_saved = 0;
        BhSave_WriteLe24(slot->eras[i].time_le, 0U);
    }

    slot->level_and_completed = BH_SAVE_DEFAULT_LEVEL;
    slot->warp_point = 0;
    BhSave_WriteLe32(slot->game_state_le, BH_SAVE_DEFAULT_GAME_STATE);

    slot->player_name[0] = 'E';
    slot->player_name[1] = 'm';
    slot->player_name[2] = 'p';
    slot->player_name[3] = 't';
    slot->player_name[4] = 'y';
    slot->player_name[5] = 0;

    slot->inventory[0] = BH_SAVE_DEFAULT_FIRST_ITEM;
    for (i = 1; i < BH_SAVE_INVENTORY_COUNT; i++) {
        slot->inventory[i] = 0;
    }

    slot->keys_le[0] = BH_SAVE_DEFAULT_FIRST_KEY;
    for (i = 1; i < BH_SAVE_BITMASK_BYTES; i++) {
        slot->keys_le[i] = 0;
    }

    slot->packed_197_198 = 0;
    slot->alien_artefacts_le[0] = 0;
    slot->alien_artefacts_le[1] = 0;
    slot->secondary_count_le[0] = 0;
    slot->secondary_count_le[1] = 0;

    for (i = 0; i < BH_SAVE_BITMASK_BYTES; i++) {
        slot->conversation_states_le[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        slot->save_counter_le[i] = 0;
    }
    slot->beacon_states = 0;
    for (i = 0; i < 4; i++) {
        slot->complete_set_le[i] = 0;
        slot->failed_set_le[i] = 0;
    }
    for (i = 0; i < BH_SAVE_INVENTORY_COUNT; i++) {
        slot->ammo_shifted[i] = 0;
    }

    slot->current_objective = 0;
    slot->game_info = 0;
    for (i = 0; i < BH_SAVE_TANK_AMMO_COUNT; i++) {
        slot->alpha_tank_ammo[i] = 0;
    }

    BhSave_FinalizeChecksum((slot_index * BH_EEPROM_SLOT_SIZE) + BH_EEPROM_SLOTS_OFFSET,
                            BH_EEPROM_SLOT_DATA_SIZE);
}

void Save_ReadSlotData(s32 slot_index) {
    void *buf_raw = &gBhState_0077;
    const BhEepromSaveBuffer *save_buf = buf_raw;
    const BhEepromSlotPacket *slot = &save_buf->slots[slot_index];
    void *eras_raw = &gBhState_0207;
    BhEraProgressEntry *eras = eras_raw;
    u8 *player_name = &gBhState_0162;
    u8 *inventory = &gBhState_0172;
    s16 *ammo = &gBhState_0175;
    void *shifts_raw = &gBhConst_0025;
    const u32 *ammo_shifts = shifts_raw;
    void *lang_raw = &gBhConst_0029;
    const s16 *lang_ptr = lang_raw;
    void *keys_raw = &gBhState_0193;
    BhBitmask64Pair *keys_pair = keys_raw;
    void *conv_raw = &gBhState_0195;
    BhBitmask64Pair *conv_pair = conv_raw;
    void *starts_raw = &gBhConst_0166;
    const BhStartPointEntry *start_table = starts_raw;
    s32 pkt_offset = (slot_index * BH_EEPROM_SLOT_SIZE) + BH_EEPROM_SLOTS_OFFSET;

    if (Core_Routine_010(pkt_offset, BH_EEPROM_SLOT_DATA_SIZE) != 0) {
        u64 keys_mask;
        u64 conv_mask;
        s32 i;

        for (i = 0; i < BH_SAVE_ERA_COUNT; i++) {
            eras[i].score = (s32)BhSave_ReadLe32(slot->eras[i].score_le);
            osSyncPrintf("Restore:Score %d\n", (u8)eras[i].score);
            eras[i].people_saved = (u16)slot->eras[i].people_saved;
            osSyncPrintf("People:%d\n", (u32)eras[i].people_saved);
            eras[i].time = (u16)BhSave_ReadLe24(slot->eras[i].time_le);
            osSyncPrintf("Time:%d\n", (u32)eras[i].time);
        }

        osSyncPrintf("-----Restore Info------\n");
        gBhState_0004 = (s32)(slot->level_and_completed & 0x0FU);
        gBhState_0161 = (s32)(slot->level_and_completed >> 4);
        osSyncPrintf("Level:%d, completed %d\n", (u8)gBhState_0004, (u8)gBhState_0161);

        gBhState_0027 = (s32)(slot->warp_point & 0x0FU);
        osSyncPrintf("Warp point:%d\n", (u8)gBhState_0027);

        gBhConst_0001 = (s32)BhSave_ReadLe32(slot->game_state_le);
        if (*lang_ptr == BH_LANG_DISABLE_FLAG2_ID) {
            gBhConst_0001 = (s32)((u32)gBhConst_0001 & ~BH_GAME_STATE_FLAG_2);
        }
        Audio_Routine_083((s16)(((u32)gBhConst_0001 & BH_GAME_STATE_AUDIO_MASK) >> BH_GAME_STATE_AUDIO_SHIFT));
        Comms_Routine_010((s16)(((u32)gBhConst_0001 & BH_GAME_STATE_COMMS_MASK) >> BH_GAME_STATE_COMMS_SHIFT));
        osSyncPrintf("game state: %x\n", (u8)gBhConst_0001);

        for (i = 0; i < BH_SAVE_PLAYER_NAME_LEN; i++) {
            player_name[i] = slot->player_name[i];
        }
        gBhState_0163 = 0;

        osSyncPrintf("Inventory\n{");
        for (i = 0; i < BH_SAVE_INVENTORY_COUNT; i++) {
            inventory[i] = slot->inventory[i];
            osSyncPrintf("%d,", (u32)inventory[i]);
        }
        osSyncPrintf("}\n");

        osSyncPrintf("\nKeys:\n");
        keys_mask = BhSave_ReadLe64(slot->keys_le);
        keys_pair->hi_bits = (u32)(keys_mask >> 32);
        keys_pair->lo_bits = (u32)keys_mask;
        osSyncPrintf("(%llX)\n", keys_mask);

        gBhState_0197 = (u8)(slot->packed_197_198 >> 4);
        gBhState_0198 = (u16)(slot->packed_197_198 & 0x0FU);
        gBhState_0167 = (s16)BhSave_ReadLe16(slot->alien_artefacts_le);
        osSyncPrintf("\n******************LOADING AlienArtefacts=%<path/to/n>", (u8)gBhState_0167);
        gBhState_0168 = (s16)BhSave_ReadLe16(slot->secondary_count_le);

        osSyncPrintf("\nConversation states:\n");
        conv_mask = BhSave_ReadLe64(slot->conversation_states_le);
        conv_pair->hi_bits = (u32)(conv_mask >> 32);
        conv_pair->lo_bits = (u32)conv_mask;
        osSyncPrintf("(%llX)\n", conv_mask);

        gBhState_0206 = BhSave_ReadLe32(slot->save_counter_le);
        gBhState_0026 = (s32)slot->beacon_states;
        osSyncPrintf("beacon states:%d\n", slot->beacon_states);
        if (gBhState_0026 < gBhState_0027) {
            gBhState_0026 = gBhState_0027;
        }
        osSyncPrintf("Start point:%d\n", (u8)gBhState_0026);
        gBhState_0051 = (s32)start_table[(gBhState_0004 * BH_START_POINT_COLS) + gBhState_0026].start_point;

        gBhState_0182 = BhSave_ReadLe32(slot->complete_set_le);
        osSyncPrintf("complete set: %x\n", (u8)gBhState_0182);

        gBhState_0181 = 0;
        gBhState_0183 = BhSave_ReadLe32(slot->failed_set_le);
        osSyncPrintf("failed set: %x\n", (u8)gBhState_0183);

        osSyncPrintf("AMMO LOAD\n{");
        for (i = 0; i < BH_SAVE_INVENTORY_COUNT; i++) {
            u8 item_id = inventory[i];

            ammo[item_id] = (s16)((u32)slot->ammo_shifted[i] << ammo_shifts[item_id]);
            osSyncPrintf("LOADING aAmmunition[%d]==%d\n", i, (u8)ammo[i]);
        }

        gBhState_0005 = slot->current_objective;
        osSyncPrintf("current objective : %d\n", (u32)gBhState_0005);
        osSyncPrintf("game info: %x\n", gBhState_0210);
        gBhState_0210 = slot->game_info;
        osSyncPrintf("game info: %x\n", (u32)gBhState_0210);

        gBhState_0176 = (s16)slot->alpha_tank_ammo[0];
        gBhState_0178 = (s16)slot->alpha_tank_ammo[1];
        gBhState_0179 = (s16)slot->alpha_tank_ammo[2];
        gBhState_0177 = (s16)slot->alpha_tank_ammo[3];
        osSyncPrintf("alpha tank ammos: %d,%d,%d,%d\n",
                     (u8)gBhState_0176, (u8)gBhState_0178, gBhState_0179, (s32)gBhState_0177);
        osSyncPrintf("}\n");
    } else {
        osSyncPrintf("CALLING RECURSIVELY");
        Core_Routine_015(slot_index);
        Save_ReadSlotData(slot_index);
        gBhState_0206 = 0U;
    }

    gBhState_0157 = slot_index;
}
