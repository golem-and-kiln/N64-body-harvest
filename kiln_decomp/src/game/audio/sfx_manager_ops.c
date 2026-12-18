/* Music track selection, cyclic track rotation, and audio mode dispatch helpers. */

#include "game_api.h"
#include "audio/sfx_manager_ops.h"

/* Dispatches a primary or alternate-bank track ID based on gBhConst_0048. */
static void Audio_TriggerBankTrack(s8 primary_track, s8 mode) {
    if (gBhConst_0048 == AUDIO_BANK_PRIMARY) {
        Audio_Routine_073(primary_track, mode);
        return;
    }
    Audio_Routine_073((s8)(primary_track + AUDIO_ALT_BANK_OFFSET), mode);
}

void Audio_NoOpStub(void) {
}

void Audio_Routine_024(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_11_BASE, AUDIO_MODE_11);
}

void Audio_Routine_025(void) {
    gBhConst_0065 = (u32)AUDIO_MODE_NONE;
}

void Audio_Routine_026(void) {
    if ((gBhState_0348 != 0) && (gBhConst_0065 != AUDIO_MODE_03)) {
        void *table_raw = &gBhConst_0102;
        const s8 *track_table = table_raw;
        s8 table_idx = (s8)((s32)gBhConst_0103 % AUDIO_ROTATION_026_COUNT);
        s8 track_id = track_table[table_idx];

        gBhConst_0103 += 1U;
        Audio_Routine_073(track_id, AUDIO_MODE_03);
    }
}

void Audio_Routine_027(void) {
    if (gBhConst_0065 != AUDIO_MODE_04) {
        void *table_raw = &gBhConst_0104;
        const s8 *track_table = table_raw;
        s8 table_idx = (s8)((s32)gBhConst_0105 % AUDIO_ROTATION_027_COUNT);
        s8 track_id = (s8)(track_table[table_idx] + AUDIO_ROTATION_027_TRACK_OFFSET);

        gBhConst_0105 += 1U;
        Audio_Routine_073(track_id, AUDIO_MODE_04);
    }
}

void Audio_Routine_028(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_04_BASE, AUDIO_MODE_04);
}

void Audio_SetMusicTrack(s16 track_offset) {
    if (track_offset == 0) {
        Audio_Routine_073((s8)(gBhState_0004 + AUDIO_MUSIC_DEFAULT_BASE), AUDIO_MODE_MUSIC);
        return;
    }
    Audio_Routine_073((s8)(track_offset + AUDIO_MUSIC_EXPLICIT_BASE), AUDIO_MODE_MUSIC);
}

void Audio_Routine_029(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_12_BASE, AUDIO_MODE_12);
}

void Audio_Routine_030(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_01_BASE, AUDIO_MODE_01);
}

void Audio_Routine_031(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_00_BASE, AUDIO_MODE_00);
}

void Audio_Routine_032(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_08_BASE, AUDIO_MODE_08);
}

void Audio_Routine_033(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_09_BASE, AUDIO_MODE_09);
}

void Audio_Routine_034(void) {
    Audio_TriggerBankTrack(AUDIO_TRACK_MODE_10_BASE, AUDIO_MODE_10);
}
