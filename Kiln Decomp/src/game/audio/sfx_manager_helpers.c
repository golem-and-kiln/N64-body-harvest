/* Sound-effect queue queries, debug logging, sequence bank initialization, and channel playback helpers. */

#include "game_api.h"
#include "audio/sfx_manager_helpers.h"

static void *Audio_DecodeHandle(uintptr_t addr) {
    BhSfxOpaqueHandle handle = { 0 };

    handle.addr = addr;
    return handle.ptr;
}

static u32 Audio_EncodeHandle(void *ptr) {
    BhSfxOpaqueHandle handle = { 0 };

    handle.ptr = ptr;
    return (u32)handle.addr;
}

u16 *Audio_Routine_013(void) {
    void *head_raw;
    BhSfxHelperNode *entry;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    head_raw = Audio_DecodeHandle((uintptr_t)gBhState_0331);
    entry = head_raw;
    while (entry != NULL) {
        if (entry->voice_id == BH_AUDIO_VOICE_PENDING) {
            void *result_raw = entry;

            return result_raw;
        }
        entry = entry->next;
    }

    return NULL;
}

u16 *Audio_Routine_014(s32 owner_tag) {
    void *owner_ptr;
    void *head_raw;
    BhSfxHelperNode *entry;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    owner_ptr = Audio_DecodeHandle((uintptr_t)(u32)owner_tag);
    head_raw = Audio_DecodeHandle((uintptr_t)gBhState_0331);
    entry = head_raw;
    while (entry != NULL) {
        if (entry->owner == owner_ptr) {
            void *result_raw = entry;

            return result_raw;
        }
        entry = entry->next;
    }

    return NULL;
}

u16 *Audio_Routine_015(f32 *owner_ptr, s16 sound_id) {
    void *target_owner;
    void *head_raw;
    BhSfxHelperNode *entry;

    if (gBhState_0348 == 0) {
        return NULL;
    }

    target_owner = owner_ptr;
    head_raw = Audio_DecodeHandle((uintptr_t)gBhState_0331);
    entry = head_raw;
    while (entry != NULL) {
        if ((entry->owner == target_owner) && ((s32)entry->sound_id == (s32)sound_id)) {
            void *result_raw = entry;

            return result_raw;
        }
        entry = entry->next;
    }

    return NULL;
}

void Audio_Routine_016(u16 *entry_ptr) {
    void *entry_raw;
    BhSfxHelperNode *entry;
    BhSfxHelperNode *prev;

    if (gBhState_0348 == 0) {
        return;
    }

    entry_raw = entry_ptr;
    entry = entry_raw;
    prev = entry->prev;
    if ((prev != NULL) && (prev->sound_id == entry->sound_id)) {
        /* Matches bh_prototypes.h void signature; prev shares the same sound_id. */
    }
}

void Audio_Routine_017(void) {
    void *sndp;
    void *head_raw;
    BhSfxHelperNode *entry;

    osSyncPrintf("Sounds playing");
    sndp = Audio_DecodeHandle((uintptr_t)gBhState_0336);
    head_raw = Audio_DecodeHandle((uintptr_t)gBhState_0331);

    entry = head_raw;
    while (entry != NULL) {
        if (entry->voice_id >= 0) {
            alSeqpSetSeq(sndp, Audio_DecodeHandle((uintptr_t)(s32)entry->voice_id));
            osSyncPrintf(
                " ID%d obj %lx Slot%d State%d Vol %d T %ld Ct %d\n",
                (s32)entry->sound_id,
                Audio_EncodeHandle(entry->owner),
                (s32)entry->voice_id,
                alSeqGetTicks(sndp),
                (s32)entry->volume,
                entry->timestamp,
                (s32)entry->life_counter
            );
        }
        entry = entry->next;
    }

    osSyncPrintf("\nSounds pending\n");
    entry = head_raw;
    while (entry != NULL) {
        if (entry->voice_id == BH_AUDIO_VOICE_PENDING) {
            osSyncPrintf(
                " Snd ID%d obj %lx Slot%d State%d Vol %d\n",
                (s32)entry->sound_id,
                Audio_EncodeHandle(entry->owner),
                (s32)entry->voice_id,
                alSeqGetTicks(sndp),
                (s32)entry->volume
            );
        }
        entry = entry->next;
    }

    osSyncPrintf("\nSounds to be deleted\n");
    entry = head_raw;
    while (entry != NULL) {
        if (entry->voice_id == BH_AUDIO_VOICE_DELETE) {
            osSyncPrintf(
                " Snd ID%d obj %lx Slot%d State%d Vol %d\n",
                (s32)entry->sound_id,
                Audio_EncodeHandle(entry->owner),
                (s32)entry->voice_id,
                alSeqGetTicks(sndp),
                (s32)entry->volume
            );
        }
        entry = entry->next;
    }

    osSyncPrintf("\n");
}

void Audio_Routine_018(s8 seq_index, s8 channel) {
    void *seq_file_raw;
    BhAudioSeqFile *seq_file;
    void *bufs_raw;
    s32 **seq_buffers;
    s16 dma_size;

    if (gBhState_0348 == 0) {
        return;
    }

    seq_file_raw = Audio_DecodeHandle((uintptr_t)gBhState_0344);
    seq_file = seq_file_raw;
    bufs_raw = &gBhState_0341;
    seq_buffers = bufs_raw;

    dma_size = (s16)seq_file->entries[seq_index].length;
    if ((dma_size & 1) != 0) {
        dma_size += 1;
    }

    Boot_Routine_010(seq_file->entries[seq_index].rom_offset, seq_buffers[channel], (s32)dma_size);
}

void Audio_Routine_019(void) {
    void *fx_src_raw = &gBhConst_0101;
    const BhAudioFxParams *fx_src = fx_src_raw;
    BhAudioFxParams fx_params;
    void *heap_cur_raw = &gArenaWork_0082;
    void *heap_end_raw = &gArenaWork_0083;
    u8 *heap_cur = heap_cur_raw;
    u8 *heap_end = heap_end_raw;
    s32 bank_size;
    void *rom_16_raw = gRomAsset_0016;
    void *rom_18_raw = gRomAsset_0018;
    void *bank_buf_raw;
    BhAudioBankFile *bank_file;
    BhAudioSynthInitConfig synth_cfg = { 0 };
    void *synth_cfg_raw = &synth_cfg;
    void *seqp_cfgs_raw = &gBhState_0347;
    BhAudioSeqpConfig *seqp_cfgs = seqp_cfgs_raw;
    void *players_raw = &gBhState_0338;
    BhAudioSeqPlayer **seq_players = players_raw;
    void *seq_states_raw = &gBhState_0339;
    void **seq_states = seq_states_raw;
    void *seqp_new_raw = __alSdk_80020BB0;
    BhAlSeqpNewFn seqp_new = seqp_new_raw;
    BhAudioSndpConfig sndp_cfg;
    void *sndp_new_raw = __alSdk_800212F4;
    BhAlSndpNewFn sndp_new = sndp_new_raw;
    void *sndp;
    void *sfx_pool_raw = &gBhState_0333;
    void **sfx_pool = sfx_pool_raw;
    void *hdr_buf_raw;
    BhAudioSeqFile *hdr_buf;
    s16 table_size;
    void *seq_file_raw;
    BhAudioSeqFile *seq_file;
    s16 max_seq_len;
    s16 seq_count;
    void *seq_bufs_raw = &gBhState_0341;
    void **seq_buffers = seq_bufs_raw;
    s32 i;

    fx_params = *fx_src;
    gBhState_0348 = 1;

    while (heap_cur < heap_end) {
        *heap_cur = 0;
        heap_cur += 1;
    }

    alSeqNewMarker(&gBhState_0351, &gArenaWork_0082, BH_AUDIO_HEAP_SIZE);

    bank_size = (s32)(gRomAsset_0017 - gRomAsset_0016);
    bank_buf_raw = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, bank_size);
    gBhState_0345 = Audio_EncodeHandle(bank_buf_raw);
    gBhState_0346 = gBhState_0345;
    Boot_Routine_010(rom_16_raw, bank_buf_raw, bank_size);
    alSeqFileNew(bank_buf_raw, gRomAsset_0017);

    bank_file = bank_buf_raw;
    gBhState_0349 = bank_file->bank_table;
    gBhState_0350 = bank_file->bank_data;

    synth_cfg.max_v_voices = BH_AUDIO_SYNTH_VVOICES;
    synth_cfg.max_p_voices = BH_AUDIO_SYNTH_PVOICES;
    synth_cfg.max_updates = BH_AUDIO_SYNTH_UPDATES;
    synth_cfg.dma_proc = NULL;
    synth_cfg.fx_type = BH_AUDIO_FX_CUSTOM;
    synth_cfg.output_rate = osAiSetFrequency(BH_AUDIO_SAMPLE_RATE);
    synth_cfg.heap = &gBhState_0351;
    synth_cfg.params = &fx_params;
    Boot_InitMainWork(synth_cfg_raw, BH_AUDIO_THREAD_PRI);

    for (i = 0; i < BH_AUDIO_SEQ_PLAYER_COUNT; i++) {
        void *player_raw;
        BhAudioSeqPlayer *player;

        seqp_cfgs[i].max_voices = BH_AUDIO_SEQP_VOICES;
        seqp_cfgs[i].max_events = BH_AUDIO_SEQP_EVENTS;
        seqp_cfgs[i].max_channels = BH_AUDIO_SEQP_CHANNELS;
        seqp_cfgs[i].heap = &gBhState_0351;
        seqp_cfgs[i].init_osc = NULL;
        seqp_cfgs[i].update_osc = NULL;
        seqp_cfgs[i].stop_osc = NULL;
        seqp_cfgs[i].debug_flags = BH_AUDIO_SEQP_DEBUG_FLAGS;

        player_raw = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, BH_AUDIO_SEQP_STRUCT_SIZE);
        player = player_raw;
        seq_players[i] = player;
        seqp_new(player, &seqp_cfgs[i]);
        player->active_seq = 0;

        seq_states[i] = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, BH_AUDIO_SEQ_STATE_SIZE);
    }

    sndp_cfg.max_sounds = BH_AUDIO_SNDP_MAX_SOUNDS;
    sndp_cfg.max_events = BH_AUDIO_SNDP_MAX_EVENTS;
    sndp_cfg.heap = &gBhState_0351;
    sndp = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, BH_AUDIO_SNDP_STRUCT_SIZE);
    gBhState_0336 = Audio_EncodeHandle(sndp);
    sndp_new(sndp, &sndp_cfg);

    for (i = 0; i < BH_AUDIO_SFX_POOL_COUNT; i++) {
        sfx_pool[i] = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, BH_AUDIO_SFX_ENTRY_SIZE);
    }

    gBhState_0332 = 0;
    gBhState_0331 = 0;
    Audio_Routine_002(BH_AUDIO_RESET_ALL_SLOTS);

    hdr_buf_raw = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, BH_AUDIO_SEQ_FILE_HDR_SIZE);
    gBhState_0343 = Audio_EncodeHandle(hdr_buf_raw);
    Boot_Routine_010(rom_18_raw, hdr_buf_raw, BH_AUDIO_SEQ_HDR_DMA_SIZE);

    hdr_buf = hdr_buf_raw;
    table_size = (s16)((hdr_buf->seq_count * (s32)sizeof(BhAudioSeqFileEntry)) + 4);
    seq_file_raw = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, (s32)table_size);
    gBhState_0344 = Audio_EncodeHandle(seq_file_raw);
    Boot_Routine_010(rom_18_raw, seq_file_raw, (s32)table_size);
    alSeqNew(seq_file_raw, (s32)Audio_EncodeHandle(rom_18_raw));

    seq_file = seq_file_raw;
    seq_count = seq_file->seq_count;
    max_seq_len = 0;
    if (seq_count > 0) {
        for (i = 0; i < seq_count; i++) {
            s32 entry_len = seq_file->entries[i].length;

            if ((s32)max_seq_len < entry_len) {
                max_seq_len = (s16)entry_len;
            }
        }
    }

    if ((max_seq_len & 1) != 0) {
        max_seq_len += 1;
    }

    for (i = 0; i < BH_AUDIO_SEQ_PLAYER_COUNT; i++) {
        seq_buffers[i] = alHeapDBAlloc(NULL, 0, &gBhState_0351, 1, (s32)max_seq_len);
    }

    gBhState_0165 = BH_AUDIO_DEFAULT_STATE_0165;
    gBhState_0166 = BH_AUDIO_DEFAULT_STATE_0166;
}

s32 BhAudio_GetChannelMetric(s32 slot_id) {
    s8 channel = (s8)slot_id;
    void *players_raw;
    BhAudioSeqPlayer **seq_players;

    if (gBhState_0348 == 0) {
        return 0;
    }

    players_raw = &gBhState_0338;
    seq_players = players_raw;
    return seq_players[channel]->active_seq;
}

void Audio_Routine_020(s8 track_id, s8 channel) {
    void *players_raw;
    BhAudioSeqPlayer **seq_players;
    BhAudioSeqPlayer *player;
    void *seq_states_raw;
    void **seq_states;
    void *seq_bufs_raw;
    void **seq_buffers;
    void *fade_raw;
    const BhAudioChanFade *fade;
    void *global_raw;
    const BhAudioGlobalScale *global_scale;
    void *vols_raw;
    const s32 *track_volumes;
    void *tracks_raw;
    s8 *channel_tracks;
    void *active_raw;
    s32 *channel_active;
    void *set_bank_raw = __alSdk_80021430;
    BhAlSeqpSetBankFn seqp_set_bank = set_bank_raw;
    void *seq_new_buf_raw = __alSdk_800219CC;
    BhAlSeqNewBufFn seq_new_buf = seq_new_buf_raw;
    void *seqp_set_seq_raw = __alSdk_80021F30;
    BhAlSeqpSetSeqFn seqp_set_seq = seqp_set_seq_raw;
    void *seqp_set_vol_raw = __alSdk_80021F70;
    BhAlSeqpSetVolFn seqp_set_vol = seqp_set_vol_raw;
    void *seqp_play_raw = __alSdk_80021FB0;
    BhAlSeqpPlayFn seqp_play = seqp_play_raw;
    f32 master_scale;
    f32 base_vol;
    f32 scaled_vol;
    s16 target_vol;

    if ((gBhState_0348 == 0) || (BhAudio_GetChannelMetric((s32)channel) != 0)) {
        return;
    }

    Audio_Routine_018(track_id, channel);

    players_raw = &gBhState_0338;
    seq_players = players_raw;
    player = seq_players[channel];
    seqp_set_bank(player, Audio_DecodeHandle((uintptr_t)(u32)gBhState_0350));

    seq_states_raw = &gBhState_0339;
    seq_states = seq_states_raw;
    seq_bufs_raw = &gBhState_0341;
    seq_buffers = seq_bufs_raw;
    seq_new_buf(seq_states[channel], seq_buffers[channel]);
    seqp_set_seq(player, seq_states[channel]);

    fade_raw = &gBhConst_0088;
    fade = fade_raw;
    global_raw = &gBhConst_0089;
    global_scale = global_raw;
    vols_raw = &gBhConst_0090;
    track_volumes = vols_raw;

    base_vol = (f32)track_volumes[track_id];
    master_scale = (gBhConst_0065 != BH_AUDIO_TRACK_MODE_MUSIC)
        ? global_scale->seq_master_scale
        : global_scale->sfx_master_scale;

    if (fade->active[channel] == 0) {
        scaled_vol = base_vol;
    } else {
        scaled_vol = ((fade->delta_level[channel] * (base_vol * fade->timer[channel])) / fade->duration[channel])
            + (fade->end_level[channel] * base_vol);
    }
    target_vol = (s16)(s32)(scaled_vol * master_scale);

    tracks_raw = &gBhConst_0086;
    channel_tracks = tracks_raw;
    channel_tracks[channel] = track_id;

    seqp_set_vol(player, target_vol);
    seqp_play(player);

    active_raw = &gBhConst_0077;
    channel_active = active_raw;
    channel_active[channel] = 1;
}

void Audio_Routine_021(s8 track_id) {
    Audio_Routine_073(track_id, BH_AUDIO_TRACK_MODE_2);
}

void Audio_Routine_022(s16 track_select) {
    if (gBhConst_0048 == BH_AUDIO_BANK_PRIMARY) {
        if (track_select == 0) {
            Audio_Routine_073((s8)(track_select + BH_AUDIO_TRACK_22_ZERO_ID), BH_AUDIO_TRACK_MODE_2);
        }
        if (track_select == BH_AUDIO_TRACK_22_CASE_THREE) {
            Audio_Routine_073(BH_AUDIO_TRACK_22_ALT_ID, BH_AUDIO_TRACK_MODE_2);
        }
        return;
    }

    Audio_Routine_073((s8)(track_select + BH_AUDIO_TRACK_22_FALLBACK_BASE), BH_AUDIO_TRACK_MODE_2);
}

void Audio_Routine_023(s16 track_select) {
    if (gBhConst_0048 == BH_AUDIO_BANK_PRIMARY) {
        if (track_select == 0) {
            Audio_Routine_073((s8)(track_select + BH_AUDIO_TRACK_23_BASE), BH_AUDIO_TRACK_MODE_2);
            Audio_Routine_073(BH_AUDIO_TRACK_23_BASE, BH_AUDIO_TRACK_MODE_2);
        }
        return;
    }

    {
        s32 track_id = (s32)track_select + BH_AUDIO_TRACK_23_BASE;

        Audio_Routine_073((s8)track_id, BH_AUDIO_TRACK_MODE_2);
        if (track_id == BH_AUDIO_TRACK_23_BASE) {
            Audio_Routine_073((s8)track_id, BH_AUDIO_TRACK_MODE_2);
        }
    }
}
