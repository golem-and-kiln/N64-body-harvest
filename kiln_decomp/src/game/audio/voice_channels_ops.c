/* Sequence channel fade updates and global SFX ducking/master volume operations. */
#include "game_api.h"
#include "audio/voice_channels_ops.h"

static void *BhVoiceOps_WordToPtr(u32 value) {
    BhOpaqueWord word;

    word.raw_int = (uintptr_t)value;
    return word.ptr;
}

static void *BhVoiceOps_VoiceToPtr(s16 voice_id) {
    BhOpaqueWord word;

    word.raw_int = (uintptr_t)(s32)voice_id;
    return word.ptr;
}

void Audio_Routine_080(f32 duration, f32 start_level, f32 end_level) {
    void *fade_raw = &gBhConst_0089;
    VoiceChannelsOpsBhGlobalAudioFadeState *global_fade = fade_raw;

    global_fade->timer = duration;
    global_fade->duration = duration;
    global_fade->end_level = end_level / BH_FADE_LEVEL_DIVISOR;
    global_fade->delta_level = (start_level - end_level) / BH_FADE_LEVEL_DIVISOR;
    global_fade->active = BH_AUDIO_FADE_ACTIVE;
}

void Audio_Routine_081(s8 channel) {
    void *active_raw = &gBhConst_0077;
    s32 *channel_active = active_raw;
    void *tracks_raw = &gBhConst_0086;
    s8 *channel_tracks = tracks_raw;
    void *fade_raw = &gBhConst_0088;
    VoiceChannelsOpsBhSeqChannelFadeState *fade = fade_raw;
    void *global_fade_raw = &gBhConst_0089;
    VoiceChannelsOpsBhGlobalAudioFadeState *global_fade = global_fade_raw;
    void *vols_raw = &gBhConst_0090;
    s32 *seq_volumes = vols_raw;
    void *players_raw = &gBhState_0338;
    void **seq_players = players_raw;

    if ((channel_active[channel] == BH_AUDIO_CHANNEL_ACTIVE) && (fade->active[channel] == BH_AUDIO_FADE_ACTIVE)) {
        f32 base_vol = (f32)seq_volumes[channel_tracks[channel]];
        f32 scaled_vol = ((fade->delta_level[channel] * (base_vol * fade->timer[channel])) / fade->duration[channel])
            + (fade->end_level[channel] * base_vol);
        s16 target_vol = (s16)(s32)(scaled_vol * global_fade->seq_master_scale);
        void *fn_raw = __alSdk_80021F70;
        BhSeqSetVolFn set_vol_fn = fn_raw;

        set_vol_fn(seq_players[channel], target_vol);
    }

    fade->timer[channel] -= 1.0f;
    if (fade->timer[channel] == 0.0f) {
        if ((f64)fade->delta_level[channel] > 0.0) {
            Audio_Routine_046(channel);
            return;
        }
        fade->active[channel] = BH_AUDIO_FADE_INACTIVE;
    }
}

void Audio_Routine_082(void) {
    void *global_fade_raw = &gBhConst_0089;
    VoiceChannelsOpsBhGlobalAudioFadeState *global_fade = global_fade_raw;
    void *node_raw;
    VoiceChannelsOpsBhAudioVoiceNode *node;

    if (gBhState_0348 == 0) {
        return;
    }

    node_raw = BhVoiceOps_WordToPtr(gBhState_0331);
    node = node_raw;

    while (node != NULL) {
        s16 voice_id = node->voice_id;

        if ((voice_id >= 0) && (global_fade->active == BH_AUDIO_FADE_ACTIVE)) {
            f32 base_vol = (f32)node->volume;
            f32 scaled_vol = (base_vol * global_fade->end_level)
                + ((global_fade->delta_level * (base_vol * global_fade->timer)) / global_fade->duration);
            s16 target_vol = (s16)(s32)(scaled_vol * global_fade->sfx_master_scale);
            void *sndp = BhVoiceOps_WordToPtr(gBhState_0336);

            alSeqpSetSeq(sndp, BhVoiceOps_VoiceToPtr(voice_id));
            alSndpPostEvent(sndp, (s32)target_vol);
        }
        node = node->next;
    }

    if (global_fade->timer == 0.0f) {
        global_fade->active = BH_AUDIO_FADE_INACTIVE;
    } else {
        global_fade->timer -= 1.0f;
    }
}

void Audio_Routine_083(s16 preset_index) {
    void *presets_raw = &gBhConst_0110;
    const BhSfxVolumePresets *presets_table = presets_raw;
    BhSfxVolumePresets presets = *presets_table;
    void *global_fade_raw = &gBhConst_0089;
    VoiceChannelsOpsBhGlobalAudioFadeState *global_fade = global_fade_raw;
    void *node_raw;
    VoiceChannelsOpsBhAudioVoiceNode *node;

    if (gBhState_0348 == 0) {
        return;
    }

    global_fade->sfx_master_scale = presets.levels[preset_index];
    node_raw = BhVoiceOps_WordToPtr(gBhState_0331);
    node = node_raw;

    while (node != NULL) {
        s16 voice_id = node->voice_id;

        if ((voice_id >= 0) && (global_fade->active == BH_AUDIO_FADE_INACTIVE)) {
            s16 target_vol = (s16)(s32)((f32)node->volume * global_fade->sfx_master_scale);
            void *sndp = BhVoiceOps_WordToPtr(gBhState_0336);

            alSeqpSetSeq(sndp, BhVoiceOps_VoiceToPtr(voice_id));
            alSndpPostEvent(sndp, (s32)target_vol);
        }
        node = node->next;
    }
}
