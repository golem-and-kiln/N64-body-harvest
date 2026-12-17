/* Core sound-effect pool allocation, priority queue insertion, removal, and lookup routines. */
#include "game_api.h"
#include "audio/sfx_manager_core.h"

void Audio_Routine_001(u32 seg_addr) {
    u32 segment_id = seg_addr >> 24;

    switch (segment_id) {
    case BH_AUDIO_SEG_CODE_MAIN:
        Core_Routine_056((s32)seg_addr);
        return;
    case BH_AUDIO_SEG_SFX_DATA:
        Core_Routine_057((s32)seg_addr);
        return;
    case BH_AUDIO_SEG_BANK_ALT:
        Core_Routine_058((s32)seg_addr);
        return;
    default:
        Core_Routine_055((s32)seg_addr);
        return;
    }
}

void Audio_Routine_002(s32 slot_index) {
    s32 *free_slots;
    s32 *voice_active;
    s32 i;

    if (gBhState_0348 == 0) {
        return;
    }

    free_slots = &gBhState_0335;
    if (slot_index == BH_SFX_RESET_ALL) {
        voice_active = &gBhState_0353;
        for (i = 0; i < BH_SFX_MAX_CHANNELS; i++) {
            free_slots[i] = i;
            voice_active[i] = 0;
        }
        gBhConst_0064 = 0;
        return;
    }

    free_slots[slot_index] = slot_index;
    gBhConst_0064 -= 1;
}

u16 *Audio_Routine_003(void) {
    s32 *free_slots;
    void *pool_raw;
    BhSfxEntry **pool;
    BhSfxEntry *entry;
    void *entry_raw;
    s16 slot_idx;

    if (gBhState_0348 == 0) {
        return NULL;
    }
    if ((s32)gBhConst_0064 >= (BH_SFX_MAX_CHANNELS + 1)) {
        return NULL;
    }

    free_slots = &gBhState_0335;
    for (slot_idx = 0; slot_idx < BH_SFX_MAX_CHANNELS; slot_idx++) {
        if (free_slots[slot_idx] != BH_SFX_SLOT_USED) {
            free_slots[slot_idx] = BH_SFX_SLOT_USED;
            break;
        }
    }

    pool_raw = &gBhState_0333;
    pool = pool_raw;
    entry = pool[slot_idx];
    entry->slot_index = slot_idx;
    entry_raw = entry;
    return entry_raw;
}

s16 Audio_Routine_004(s32 entry_word0, s32 entry_word1, s32 entry_word2, s32 entry_word3, u16 *list_head_ptr, u16 *list_tail_ptr) {
    void *head_raw;
    void *tail_raw;
    BhSfxEntry **head_ref;
    BhSfxEntry **tail_ref;
    BhSfxEntry *head;
    BhSfxEntry *new_entry;
    BhSfxEntry *cur;
    BhSfxEntry *prev;
    void *alloc_raw;
    s32 header_words[4];
    s32 next_count;
    s16 saved_slot;
    s16 next_handle;

    if (gBhState_0348 == 0) {
        return -1;
    }

    head_raw = list_head_ptr;
    tail_raw = list_tail_ptr;
    head_ref = head_raw;
    tail_ref = tail_raw;
    head = *head_ref;

    next_count = (s32)gBhConst_0064 + 1;
    gBhConst_0064 = (u32)next_count;
    if (next_count >= (BH_SFX_MAX_CHANNELS + 1)) {
        gBhConst_0064 = (u32)(next_count - 1);
        return -1;
    }

    alloc_raw = Audio_Routine_003();
    new_entry = alloc_raw;
    if (new_entry == NULL) {
        return -1;
    }

    /* Preserve allocated pool slot across template header copy (full 0x38-byte struct is passed by value in N64 ABI). */
    saved_slot = new_entry->slot_index;
    header_words[0] = entry_word0;
    header_words[1] = entry_word1;
    header_words[2] = entry_word2;
    header_words[3] = entry_word3;
    bzero(new_entry, sizeof(*new_entry));
    bcopy(header_words, new_entry, sizeof(header_words));
    new_entry->slot_index = saved_slot;

    if (*tail_ref == NULL) {
        new_entry->next = NULL;
        new_entry->prev = NULL;
        *tail_ref = new_entry;
        *head_ref = new_entry;
    } else {
        cur = head;
        prev = NULL;
        while ((cur != NULL) && ((cur->priority - new_entry->priority) < 0)) {
            prev = cur;
            cur = cur->next;
        }

        if (cur != NULL) {
            if (cur->prev != NULL) {
                cur->prev->next = new_entry;
                new_entry->next = cur;
                new_entry->prev = cur->prev;
                cur->prev = new_entry;
            } else {
                new_entry->next = cur;
                new_entry->prev = NULL;
                cur->prev = new_entry;
                *head_ref = new_entry;
            }
        } else {
            prev->next = new_entry;
            new_entry->next = NULL;
            new_entry->prev = prev;
            *tail_ref = new_entry;
        }
    }

    next_handle = (s16)((s16)gBhConst_0100 + 1);
    new_entry->handle_id = next_handle;
    gBhConst_0100 = (u32)(s32)next_handle;
    return next_handle;
}

void Audio_Routine_005(u16 *entry_ptr, u16 *list_head_ptr, u16 *list_tail_ptr) {
    void *entry_raw;
    void *head_raw;
    void *tail_raw;
    BhSfxEntry *entry;
    BhSfxEntry **head_ref;
    BhSfxEntry **tail_ref;
    BhSfxEntry *next_entry;

    if ((gBhState_0348 == 0) || (entry_ptr == NULL)) {
        return;
    }

    entry_raw = entry_ptr;
    head_raw = list_head_ptr;
    tail_raw = list_tail_ptr;
    entry = entry_raw;
    head_ref = head_raw;
    tail_ref = tail_raw;

    Audio_Routine_002((s32)entry->slot_index);

    if (entry == *head_ref) {
        next_entry = entry->next;
        *head_ref = next_entry;
        if (next_entry != NULL) {
            next_entry->prev = NULL;
        } else {
            *tail_ref = NULL;
        }
        return;
    }

    entry->prev->next = entry->next;
    if (entry != *tail_ref) {
        entry->next->prev = entry->prev;
        return;
    }
    *tail_ref = entry->prev;
}

u16 *Audio_Routine_006(s16 voice_id) {
    BhSfxEntry *entry;
    void *result_raw;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    entry = (BhSfxEntry *)(uintptr_t)gBhState_0331;
    while (entry != NULL) {
        if (entry->voice_id == voice_id) {
            result_raw = entry;
            return result_raw;
        }
        entry = entry->next;
    }

    return NULL;
}

u16 *Audio_Routine_007(s32 sound_id) {
    BhSfxEntry *entry;
    void *result_raw;
    u16 target_id;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    target_id = (u16)((u32)sound_id & 0xFFFFU);
    entry = (BhSfxEntry *)(uintptr_t)gBhState_0332;
    while (entry != NULL) {
        if (entry->sound_id == target_id) {
            result_raw = entry;
            return result_raw;
        }
        entry = entry->prev;
    }

    return NULL;
}

u16 *Audio_Routine_008(s32 handle_id) {
    BhSfxEntry *entry;
    void *result_raw;
    s32 target_handle;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    target_handle = handle_id & 0xFFFF;
    entry = (BhSfxEntry *)(uintptr_t)gBhState_0332;
    while (entry != NULL) {
        if ((s32)entry->handle_id == target_handle) {
            result_raw = entry;
            return result_raw;
        }
        entry = entry->prev;
    }

    return NULL;
}

u16 *Audio_Routine_009(void) {
    BhSfxEntry *entry;
    void *result_raw;
    u16 sound_id;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    entry = (BhSfxEntry *)(uintptr_t)gBhState_0331;
    while (entry != NULL) {
        sound_id = entry->sound_id;
        if ((sound_id >= BH_SFX_SCAN_009_MIN) && (sound_id < BH_SFX_SCAN_009_MAX) && (entry->voice_id != BH_SFX_VOICE_PENDING)) {
            result_raw = entry;
            return result_raw;
        }
        entry = entry->next;
    }

    return NULL;
}

u16 *Audio_Routine_010(void) {
    BhSfxEntry *entry;
    void *result_raw;
    u16 sound_id;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    entry = (BhSfxEntry *)(uintptr_t)gBhState_0331;
    while (entry != NULL) {
        sound_id = entry->sound_id;
        if ((sound_id >= BH_SFX_SCAN_010_MIN) && (sound_id < BH_SFX_SCAN_010_MAX)) {
            result_raw = entry;
            return result_raw;
        }
        entry = entry->next;
    }

    return NULL;
}

u16 *Audio_Routine_011(s32 sound_id, s32 current_time) {
    BhSfxEntry *entry;
    void *result_raw;
    u16 target_id;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    target_id = (u16)((u32)sound_id & 0xFFFFU);
    entry = (BhSfxEntry *)(uintptr_t)gBhState_0331;
    while (entry != NULL) {
        if ((entry->sound_id == target_id) && ((current_time - entry->timestamp) < BH_SFX_RECENT_WINDOW)) {
            result_raw = entry;
            return result_raw;
        }
        entry = entry->next;
    }

    return NULL;
}

s32 Audio_Routine_012(void) {
    BhSfxEntry *entry;
    u16 sound_id;

    if (gBhState_0348 == 0) {
        return 0;
    }

    entry = (BhSfxEntry *)(uintptr_t)gBhState_0331;
    while (entry != NULL) {
        sound_id = entry->sound_id;
        if ((sound_id >= BH_SFX_SCAN_012_MIN) && (sound_id < BH_SFX_SCAN_012_MAX) && (entry->voice_id != BH_SFX_VOICE_PENDING)) {
            return 1;
        }
        entry = entry->next;
    }

    return 0;
}
