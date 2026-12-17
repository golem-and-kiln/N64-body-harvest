/* Sound-effect state helpers, rotating house-offset SFX trigger, and audio dispatch stubs. */

#include "game_api.h"
#include "audio/sfx_manager_state.h"

void Audio_Routine_035(void) {
    if (gBhConst_0048 == SFX_MODE_VARIANT_ONE) {
        Audio_Routine_073(SFX_ID_VARIANT_ONE, SFX_CHAN_VARIANT);
        return;
    }
    Audio_Routine_073(SFX_ID_VARIANT_DEFAULT, SFX_CHAN_VARIANT);
}

void Audio_Routine_036(void) {
    Audio_Routine_073(SFX_ID_EVENT_036, SFX_CHAN_EVENT_036);
}

void Audio_Routine_037(void) {
    if (gBhState_0348 != 0) {
        Audio_Routine_026();
    }
}

void Audio_Routine_038(void) {
    if (gBhState_0348 != 0) {
        void *counter_raw = &gBhConst_0107;
        u8 *counter_ptr = counter_raw;
        void *table_raw = &gBhConst_0106;
        s8 *offset_table = table_raw;
        u8 counter = *counter_ptr;
        s8 house_offset = (s8)(counter % SFX_HOUSE_OFFSET_COUNT);
        s8 table_offset;

        *counter_ptr = (u8)(counter + 1U);
        osSyncPrintf("house offset %d\n", house_offset);
        table_offset = offset_table[house_offset];
        Audio_Routine_073((s8)(table_offset + SFX_HOUSE_SOUND_BASE), SFX_HOUSE_SOUND_CHANNEL);
    }
}

void Audio_Routine_039(void) {
    Audio_Routine_073(SFX_ID_EVENT_039, SFX_CHAN_EVENT_039);
}

void Audio_Routine_040(s32 sfx_param) {
    (void)sfx_param;
}

void Audio_Routine_041(s32 state) {
    if (gBhState_0348 != 0) {
        gBhState_0352 = state;
    }
}
