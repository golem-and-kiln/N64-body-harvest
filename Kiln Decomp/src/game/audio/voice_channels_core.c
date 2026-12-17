/* Core sound-effect voice channel queuing, parameter control, and stopping routines. */
#include "game_api.h"
#include "audio/voice_channels_core.h"

static void *Audio_GetSndPlayer(void) {
    BhAudioOpaqueValue val = {0};

    val.u32_val = gBhState_0336;
    return val.ptr;
}

static void *Audio_VoiceIdToOpaque(s16 voice_id) {
    BhAudioOpaqueValue val = {0};

    val.s32_val = voice_id;
    return val.ptr;
}

static void Audio_EnqueueSoundRequest(s16 sound_id, s16 volume) {
    void *raw_prios = &gBhConst_0092;
    void *raw_pitches = &gBhConst_0094;
    void *raw_head = &gBhState_0331;
    void *raw_tail = &gBhState_0332;
    BhAudioSfxPriorityTable *prio_table = raw_prios;
    BhAudioSfxPitchBlock *pitch_block = raw_pitches;
    u16 *list_head = raw_head;
    u16 *list_tail = raw_tail;
    BhAudioVoicePacket packet = {0};
    u16 sound_index = (u16)sound_id;

    packet.node.sound_id = sound_id;
    packet.node.priority = (s16)prio_table->priorities[sound_index];
    packet.node.voice_id = BH_AUDIO_VOICE_NONE;
    packet.node.active_flag = 0;
    packet.node.state_0C = 0;
    packet.node.enqueue_state = -1;
    packet.node.volume = volume;
    packet.node.pan = BH_AUDIO_PAN_CENTER;
    packet.node.pitch = pitch_block->pitch_table[sound_index];
    packet.node.timer_2C = 0;

    Audio_Routine_004(
        packet.words[0],
        packet.words[1],
        packet.words[2],
        packet.words[3],
        list_head,
        list_tail
    );
}

static void Audio_StopNodeIfUnlocked(BhAudioVoiceNode *node) {
    void *raw_locks = &gBhState_0353;
    BhAudioChannelLockTable *lock_table = raw_locks;
    s16 voice_id = node->voice_id;

    if (voice_id < 0) {
        return;
    }

    if (node->active_flag == 1) {
        if (lock_table->locked[voice_id] != BH_AUDIO_CHANNEL_LOCKED) {
            void *sndp = Audio_GetSndPlayer();
            BhAlSdkStopFn stop_voice = __alSdk_80022320;

            alSeqpSetSeq(sndp, Audio_VoiceIdToOpaque(voice_id));
            stop_voice(sndp);
        }
    } else {
        node->voice_id = BH_AUDIO_VOICE_STOPPED;
    }
}

static void Audio_StopVoiceByHandle(u16 handle_id) {
    u16 *channel_raw = Audio_Routine_008((s32)handle_id);
    void *raw_node = channel_raw;
    BhAudioVoiceNode *node = raw_node;

    if (node == NULL) {
        return;
    }

    if (node->voice_id != BH_AUDIO_VOICE_NONE) {
        Audio_Routine_065(node->voice_id);
        return;
    }
    node->voice_id = BH_AUDIO_VOICE_STOPPED;
}

void Audio_Routine_056(s16 sound_id, s32 unused_a1, s32 unused_a2, s32 unused_a3, u16 volume_scale) {
    void *raw_vols = &gBhConst_0091;
    BhAudioSfxVolumeTable *vol_table = raw_vols;
    s16 scaled_vol;
    s16 volume;

    (void)unused_a1;
    (void)unused_a2;
    (void)unused_a3;

    if (gBhState_0348 == 0) {
        return;
    }

    scaled_vol = (s16)((f32)vol_table->volumes[sound_id] * ((f32)volume_scale / BH_AUDIO_VOLUME_SCALE_DIV));
    if (scaled_vol < BH_AUDIO_VOLUME_BASE_OFFSET) {
        volume = (s16)(scaled_vol + BH_AUDIO_VOLUME_BASE_OFFSET);
    } else {
        volume = BH_AUDIO_VOLUME_MAX;
    }

    Audio_EnqueueSoundRequest(sound_id, volume);
}

void Audio_Routine_057(u8 channel_id) {
    (void)channel_id;
}

void Audio_Routine_058(s16 sound_id) {
    f32 local_tag = 0.0f;
    f32 *owner_tag = &local_tag + sound_id;

    Audio_Routine_055(owner_tag, sound_id, 0.0f, 0, -1.0f);
}

void Audio_Routine_059(s16 sound_id) {
    void *raw_vols = &gBhConst_0091;
    BhAudioSfxVolumeTable *vol_table = raw_vols;

    if ((gBhState_0348 == 0) || (sound_id == BH_AUDIO_SOUND_NONE)) {
        return;
    }

    if (sound_id == BH_AUDIO_SOUND_REMAP_SRC) {
        sound_id = BH_AUDIO_SOUND_REMAP_DST;
    }

    Audio_EnqueueSoundRequest(sound_id, vol_table->volumes[sound_id]);
}

void Audio_Routine_060(s16 voice_id, s16 volume) {
    void *raw_cfg = &gBhConst_0089;
    BhAudioConfig *audio_cfg = raw_cfg;
    void *sndp;
    s16 scaled_vol;

    if ((gBhState_0348 == 0) || (voice_id < 0) || (audio_cfg->sfx_muted != 0)) {
        return;
    }

    scaled_vol = (s16)(s32)((f32)volume * audio_cfg->sfx_volume_scale);
    sndp = Audio_GetSndPlayer();
    alSeqpSetSeq(sndp, Audio_VoiceIdToOpaque(voice_id));
    if (alSeqGetTicks(sndp) == BH_AUDIO_PLAYER_STATE_PLAYING) {
        alSndpPostEvent(sndp, scaled_vol);
    }
}

void Audio_Routine_061(s16 voice_id, f32 pitch) {
    BhAlSdkPitchFn set_pitch = __alSdk_80022110;
    void *sndp;

    if ((gBhState_0348 == 0) || (voice_id < 0)) {
        return;
    }

    sndp = Audio_GetSndPlayer();
    alSeqpSetSeq(sndp, Audio_VoiceIdToOpaque(voice_id));
    set_pitch(sndp, (f64)pitch);
}

void Audio_Routine_062(s16 voice_id, u8 pan) {
    BhAlSdkPanFn set_pan = __alSdk_800221D0;
    void *sndp;

    if ((gBhState_0348 == 0) || (voice_id < 0)) {
        return;
    }

    sndp = Audio_GetSndPlayer();
    alSeqpSetSeq(sndp, Audio_VoiceIdToOpaque(voice_id));
    if (alSeqGetTicks(sndp) == BH_AUDIO_PLAYER_STATE_PLAYING) {
        set_pan(sndp, (s32)pan);
    }
}

void Audio_Routine_063(s16 alias_id) {
    void *raw_aliases = &gBhConst_0099;
    BhAudioSfxAliasTable *alias_table = raw_aliases;

    if ((gBhState_0348 == 0) || (alias_id == BH_AUDIO_SOUND_NONE) || (alias_id >= BH_AUDIO_ALIAS_TABLE_LIMIT)) {
        return;
    }

    Audio_Routine_059(alias_table->sound_ids[alias_id]);
}

void Audio_Routine_064(s32 sound_id) {
    u16 *channel_raw;
    void *raw_node;
    BhAudioVoiceNode *node;

    if (gBhState_0348 == 0) {
        return;
    }

    channel_raw = Audio_Routine_007(sound_id & 0xFF);
    if (channel_raw == NULL) {
        return;
    }

    raw_node = channel_raw;
    node = raw_node;
    if (node->voice_id < 0) {
        node->voice_id = BH_AUDIO_VOICE_STOPPED;
        return;
    }

    if (node->active_flag == 1) {
        Audio_StopNodeIfUnlocked(node);
    } else {
        BhAudioVoiceNode *target = node;

        Audio_Routine_016(channel_raw);
        if ((node->prev != NULL) && (node->prev->sound_id == node->sound_id)) {
            target = node->prev;
        }
        Audio_StopNodeIfUnlocked(target);
    }
}

void Audio_Routine_065(s16 voice_id) {
    void *raw_tracker = &gBhConst_0067;
    BhAudioVoiceTracker *tracker = raw_tracker;
    BhAlSdkStopFn stop_voice = __alSdk_80022320;
    u16 *channel_raw;
    void *sndp;

    if ((gBhState_0348 == 0) || (voice_id < 0)) {
        return;
    }

    channel_raw = Audio_Routine_006(voice_id);
    if (channel_raw != NULL) {
        void *raw_node = channel_raw;
        BhAudioVoiceNode *node = raw_node;

        node->active_flag = 0;
        node->timer_2C = 0;
    }

    sndp = Audio_GetSndPlayer();
    alSeqpSetSeq(sndp, Audio_VoiceIdToOpaque(voice_id));
    if (voice_id == tracker->current_voice_id) {
        tracker->current_voice_id = BH_AUDIO_VOICE_NONE;
    }
    stop_voice(sndp);
}

void Audio_Routine_066(s16 handle_id) {
    if (gBhState_0348 == 0) {
        return;
    }

    Audio_StopVoiceByHandle((u16)handle_id);
}

void Audio_Routine_067(s16 handle_id) {
    if ((gBhState_0348 == 0) || (handle_id == BH_AUDIO_VOICE_NONE)) {
        return;
    }

    Audio_StopVoiceByHandle((u16)handle_id);
}
