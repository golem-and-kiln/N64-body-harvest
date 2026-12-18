/* Sequence voice channel allocation, crossfading, and playback mode management for Body Harvest. */
#include "game_api.h"
#include "audio/voice_channels_helpers.h"

static s32 BhVoice_GetChannelMetric(s8 channel) {
    void *fn_raw = BhAudio_GetChannelMetric;
    BhChannelMetricFn metric_fn = fn_raw;

    return metric_fn(channel);
}

static void BhVoice_SetSeqVolume(void *seq_player, s16 volume) {
    void *fn_raw = __alSdk_80021F70;
    BhSeqSetVolFn set_vol_fn = fn_raw;

    set_vol_fn(seq_player, volume);
}

static void BhVoice_StopSoundSlot(void *snd_player) {
    void *fn_raw = __alSdk_80022320;
    BhSndStopFn stop_fn = fn_raw;

    stop_fn(snd_player);
}

static void BhVoice_SetChannelMidiVolume(void *seq_player, u8 midi_channel, u8 volume) {
    void *fn_raw = __alSdk_80022370;
    BhSeqSetChlVolFn set_chl_vol_fn = fn_raw;

    set_chl_vol_fn(seq_player, midi_channel, volume);
}

static s8 *BhVoice_GetModePtr(void) {
    void *raw = &gBhConst_0065;

    return raw;
}

static s16 *BhVoice_GetModeTimerPtr(void) {
    void *raw = &gBhConst_0073;

    return raw;
}

static s8 *BhVoice_GetPendingTracks(void) {
    void *raw = &gBhConst_0072;

    return raw;
}

static s32 *BhVoice_GetChannelActiveFlags(void) {
    void *raw = &gBhConst_0077;

    return raw;
}

static s8 *BhVoice_GetChannelTracks(void) {
    void *raw = &gBhConst_0086;

    return raw;
}

static s32 *BhVoice_GetChannelStartTimes(void) {
    void *raw = &gBhConst_0087;

    return raw;
}

static BhSeqChannelFadeState *BhVoice_GetChannelFadeState(void) {
    void *raw = &gBhConst_0088;

    return raw;
}

static BhGlobalAudioFadeState *BhVoice_GetGlobalFadeState(void) {
    void *raw = &gBhConst_0089;

    return raw;
}

static s32 *BhVoice_GetSeqVolumeTable(void) {
    void *raw = &gBhConst_0090;

    return raw;
}

static BhSeqPlayerState **BhVoice_GetSeqPlayers(void) {
    void *raw = &gBhState_0338;

    return raw;
}

static void BhVoice_TransitionMode(s8 track_id, s8 new_mode, s32 allow_fade) {
    s8 *mode_ptr = BhVoice_GetModePtr();

    if (*mode_ptr != new_mode) {
        s8 channel;

        *mode_ptr = new_mode;
        if (allow_fade && (Audio_Routine_074() == 1)) {
            channel = Audio_Routine_075();
            Audio_Routine_079(channel, BH_DEFAULT_FADE_FRAMES, 0.0f, BH_DEFAULT_FADE_VOLUME);
            Audio_Routine_077(track_id, channel);
            return;
        }
        if (!allow_fade) {
            Audio_Routine_074();
        }
        Audio_Routine_077(track_id, Audio_Routine_075());
    }
}

void Audio_Routine_068(s32 unused_param) {
    (void)unused_param;
}

void Audio_Routine_069(s8 channel, s16 volume) {
    if ((gBhState_0348 != 0) && (BhVoice_GetChannelMetric(channel) == 1)) {
        BhSeqPlayerState **seq_players = BhVoice_GetSeqPlayers();

        BhVoice_SetSeqVolume(seq_players[channel], volume);
    }
}

void Audio_Routine_070(void) {
    void *state_0066_raw;
    s16 *state_0066_ptr;
    void *state_0067_raw;
    s16 *state_0067_ptr;
    void *state_0068_raw;
    s16 *state_0068_ptr;
    void *state_0069_raw;
    s8 *state_0069_ptr;
    void *state_0075_raw;
    s16 *state_0075_ptr;
    void *seq_slot_raw;
    void **seq_slot_ptr;
    void *head_raw;
    u16 *head_ptr;
    void *tail_raw;
    u16 *tail_ptr;
    s8 *mode_ptr;
    s16 *mode_timer_ptr;
    s8 *pending_tracks;
    s32 *channel_active;
    s16 seq_idx;
    s8 channel;

    if (gBhState_0348 == 0) {
        return;
    }

    state_0066_raw = &gBhConst_0066;
    state_0066_ptr = state_0066_raw;
    state_0067_raw = &gBhConst_0067;
    state_0067_ptr = state_0067_raw;
    state_0068_raw = &gBhConst_0068;
    state_0068_ptr = state_0068_raw;
    state_0069_raw = &gBhConst_0069;
    state_0069_ptr = state_0069_raw;
    state_0075_raw = &gBhConst_0075;
    state_0075_ptr = state_0075_raw;
    seq_slot_raw = &gBhState_0336;
    seq_slot_ptr = seq_slot_raw;
    head_raw = &gBhState_0331;
    head_ptr = head_raw;
    tail_raw = &gBhState_0332;
    tail_ptr = tail_raw;
    mode_ptr = BhVoice_GetModePtr();
    mode_timer_ptr = BhVoice_GetModeTimerPtr();
    pending_tracks = BhVoice_GetPendingTracks();
    channel_active = BhVoice_GetChannelActiveFlags();

    *state_0066_ptr = 0;
    *state_0069_ptr = 0;
    gBhConst_0070 = 0;
    gBhConst_0071 = 0;
    gBhConst_0074 = 0;
    *state_0075_ptr = 0;
    gBhConst_0076 = 0;
    gBhConst_0081 = 0;
    gBhConst_0080 = 0;
    gBhConst_0082 = 0;
    gBhConst_0078 = 0;
    gBhConst_0034 = 0;
    gBhConst_0079 = 0;
    *state_0067_ptr = -1;
    *state_0068_ptr = 0;
    *mode_ptr = -1;

    for (seq_idx = 0; seq_idx < BH_SEQ_SLOT_COUNT; seq_idx++) {
        BhOpaqueWord seq_arg;

        seq_arg.raw_int = (uintptr_t)(s32)seq_idx;
        alSeqpSetSeq(*seq_slot_ptr, seq_arg.ptr);
        if (alSeqGetTicks(*seq_slot_ptr) != 0) {
            void *node_raw = Audio_Routine_006(seq_idx);
            BhActiveSoundNode *node = node_raw;

            if (node == NULL) {
                BhSoundRequest req = {0};
                void *req_raw = &req;
                s32 *req_words = req_raw;

                req.voice_id = seq_idx;
                Audio_Routine_004(req_words[0], req_words[1], req_words[2], req_words[3], head_ptr, tail_ptr);
            } else {
                node->active_state = 0;
            }
            BhVoice_StopSoundSlot(*seq_slot_ptr);
        }
    }

    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        channel_active[channel] = 1;
        Audio_Routine_046(channel);
        pending_tracks[channel] = -1;
        *mode_timer_ptr = -1;
    }
}

void Audio_Routine_071(s32 unused_param) {
    s8 *mode_ptr = BhVoice_GetModePtr();

    (void)unused_param;
    if ((gBhState_0348 != 0) && (gBhState_0068 == 1)) {
        if (*mode_ptr != BH_AUDIO_MODE_4) {
            if (gBhState_0039 == 2) {
                Audio_Routine_028();
                return;
            }
            Audio_Routine_027();
            return;
        }
        *BhVoice_GetModeTimerPtr() = BH_MODE_4_HOLD_FRAMES;
    }
}

void Audio_Routine_072(s32 seq_index) {
    if (gBhState_0348 != 0) {
        BhSeqPlayerState **seq_players = BhVoice_GetSeqPlayers();

        BhVoice_SetChannelMidiVolume(seq_players[0], (u8)(seq_index & 0xFF), 0);
    }
}

void Audio_Routine_073(s8 track_id, s8 mode) {
    s8 *mode_ptr = BhVoice_GetModePtr();
    s16 *mode_timer_ptr = BhVoice_GetModeTimerPtr();

    if ((gBhState_0348 == 0) || ((mode != BH_AUDIO_MODE_16) && (*mode_ptr == BH_AUDIO_MODE_16))) {
        return;
    }

    switch (mode) {
        case BH_AUDIO_MODE_0:
        case BH_AUDIO_MODE_1:
        case BH_AUDIO_MODE_8:
        case BH_AUDIO_MODE_9:
        case BH_AUDIO_MODE_10:
        case BH_AUDIO_MODE_11:
        case BH_AUDIO_MODE_13:
            *mode_timer_ptr = -1;
            BhVoice_TransitionMode(track_id, mode, TRUE);
            break;

        case BH_AUDIO_MODE_2:
            *mode_timer_ptr = -1;
            if (*mode_ptr != BH_AUDIO_MODE_2) {
                BhVoice_TransitionMode(track_id, BH_AUDIO_MODE_2, TRUE);
            } else {
                void *alt_flag_raw = &gBhConst_0048;
                u8 *alt_flag_ptr = alt_flag_raw;
                s8 *pending_tracks = BhVoice_GetPendingTracks();

                if (*alt_flag_ptr == 1) {
                    if ((track_id >= BH_TRACK_BAND_ALT_A_START) && (track_id < BH_TRACK_BAND_ALT_A_END)) {
                        Audio_Routine_078(BH_TRACK_BAND_ALT_A_START, BH_TRACK_BAND_ALT_A_END);
                    } else {
                        Audio_Routine_078(BH_TRACK_BAND_MIN, BH_TRACK_BAND_ALT_A_START);
                    }
                } else if ((track_id >= BH_TRACK_BAND_ALT_B_START) && (track_id < BH_TRACK_BAND_ALT_B_END)) {
                    Audio_Routine_078(BH_TRACK_BAND_ALT_B_START, BH_TRACK_BAND_ALT_B_END);
                } else {
                    Audio_Routine_078(BH_TRACK_BAND_MIN, BH_TRACK_BAND_ALT_B_START);
                }
                pending_tracks[Audio_Routine_075()] = track_id;
            }
            break;

        case BH_AUDIO_MODE_3:
        case BH_AUDIO_MODE_4:
            BhVoice_TransitionMode(track_id, mode, TRUE);
            break;

        case BH_AUDIO_MODE_5:
        case BH_AUDIO_MODE_6:
        case BH_AUDIO_MODE_12:
        case BH_AUDIO_MODE_15:
        case BH_AUDIO_MODE_16:
            *mode_timer_ptr = -1;
            BhVoice_TransitionMode(track_id, mode, FALSE);
            break;

        default:
            break;
    }
}

s32 Audio_Routine_074(void) {
    s32 *channel_active = BhVoice_GetChannelActiveFlags();
    BhSeqChannelFadeState *fade = BhVoice_GetChannelFadeState();
    s32 started_fade = 0;
    s8 channel;

    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        if (channel_active[channel] == 1) {
            if (((f64)fade->delta_level[channel] > 0.0) && (fade->active[channel] >= 2)) {
                return 1;
            }
            started_fade = 1;
            Audio_Routine_079(channel, BH_DEFAULT_FADE_FRAMES, BH_DEFAULT_FADE_VOLUME, 0.0f);
        }
    }
    return started_fade;
}

s8 Audio_Routine_075(void) {
    s8 *mode_ptr = BhVoice_GetModePtr();
    s8 *pending_tracks = BhVoice_GetPendingTracks();
    s32 *channel_active = BhVoice_GetChannelActiveFlags();
    s8 *channel_tracks = BhVoice_GetChannelTracks();
    s32 *channel_start_times = BhVoice_GetChannelStartTimes();
    BhSeqChannelFadeState *fade = BhVoice_GetChannelFadeState();
    BhGlobalAudioFadeState *global_fade = BhVoice_GetGlobalFadeState();
    s32 *seq_volumes = BhVoice_GetSeqVolumeTable();
    BhSeqPlayerState **seq_players = BhVoice_GetSeqPlayers();
    s8 best_channel = -1;
    s8 checked_count = 0;
    s16 lowest_volume = BH_SEQ_VOLUME_MAX;
    s32 max_age = -1;
    s32 cur_ticks;
    s8 channel;

    if (*mode_ptr != BH_AUDIO_MODE_2) {
        for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
            if ((pending_tracks[channel] != -1) && (channel_active[channel] == 0)) {
                Audio_Routine_076(channel);
            }
            if ((channel_active[channel] == 1) && (BhVoice_GetChannelMetric(channel) == 0)) {
                Audio_Routine_046(channel);
            }
        }
    }

    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        if ((pending_tracks[channel] != -1) && (*mode_ptr != BH_AUDIO_MODE_2)) {
            Audio_Routine_076(channel);
            return channel;
        }
        if ((BhVoice_GetChannelMetric(channel) == 0) && (channel_active[channel] == 0) && (pending_tracks[channel] == -1)) {
            Audio_Routine_076(channel);
            return channel;
        }
        checked_count++;
    }

    if (checked_count != BH_VOICE_CHANNEL_COUNT) {
        osSyncPrintf("Error: GetFreeSeqPlayer2 - Tell Ciaran\n");
        return -1;
    }

    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        if ((channel_active[channel] == 1) && (BhVoice_GetChannelMetric(channel) == 0)) {
            Audio_Routine_046(channel);
            return channel;
        }
    }

    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        if ((channel_active[channel] == 0) && (BhVoice_GetChannelMetric(channel) != 0)) {
            Audio_Routine_076(channel);
            return channel;
        }
    }

    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        if ((channel_active[channel] == 1) && (BhVoice_GetChannelMetric(channel) == 1)) {
            s16 cur_volume;

            if (fade->active[channel] == 1) {
                f32 base_vol = (f32)seq_volumes[channel_tracks[channel]];
                f32 scaled = ((fade->delta_level[channel] * (base_vol * fade->timer[channel])) / fade->duration[channel])
                    + (fade->end_level[channel] * base_vol);

                cur_volume = (s16)(s32)(scaled * global_fade->seq_master_scale);
            } else {
                cur_volume = (s16)(s32)((f32)seq_volumes[channel_tracks[channel]] * global_fade->seq_master_scale);
            }
            if (cur_volume < lowest_volume) {
                lowest_volume = cur_volume;
                best_channel = channel;
            }
        }
    }

    if (best_channel != -1) {
        Audio_Routine_046(best_channel);
        return best_channel;
    }

    cur_ticks = seq_players[0]->cur_ticks;
    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        s32 start_ticks = channel_start_times[channel];
        s32 age;

        if (cur_ticks >= start_ticks) {
            age = cur_ticks - start_ticks;
        } else if (cur_ticks >= 0) {
            age = (cur_ticks + BH_SEQ_TICK_WRAP_MAX) - start_ticks;
        } else {
            age = (BH_SEQ_TICK_WRAP_MAX - start_ticks) - cur_ticks;
        }

        if (max_age < age) {
            max_age = age;
            best_channel = channel;
        }
    }

    if (best_channel != -1) {
        Audio_Routine_046(best_channel);
        return best_channel;
    }

    osSyncPrintf("Error:GetFreeSeqPlayer - Tell Ciaran\n");
    return -1;
}

void Audio_Routine_076(s8 channel) {
    s8 *pending_tracks = BhVoice_GetPendingTracks();
    s32 *channel_active = BhVoice_GetChannelActiveFlags();
    s8 *channel_tracks = BhVoice_GetChannelTracks();
    BhSeqChannelFadeState *fade = BhVoice_GetChannelFadeState();

    pending_tracks[channel] = -1;
    channel_active[channel] = 0;
    channel_tracks[channel] = -1;
    fade->active[channel] = 0;
    fade->timer[channel] = 0.0f;
    fade->duration[channel] = 0.0f;
    fade->end_level[channel] = 0.0f;
    fade->delta_level[channel] = 0.0f;
}

void Audio_Routine_077(s8 track_id, s8 channel) {
    BhSeqPlayerState **seq_players = BhVoice_GetSeqPlayers();
    s32 *channel_start_times = BhVoice_GetChannelStartTimes();
    s8 *pending_tracks = BhVoice_GetPendingTracks();

    channel_start_times[channel] = seq_players[0]->cur_ticks;
    pending_tracks[channel] = track_id;
}

void Audio_Routine_078(s8 min_track, s8 max_track) {
    s8 *channel_tracks = BhVoice_GetChannelTracks();
    s8 channel;

    for (channel = 0; channel < BH_VOICE_CHANNEL_COUNT; channel++) {
        s8 track = channel_tracks[channel];

        if ((track >= min_track) && (track < max_track)) {
            Audio_Routine_046(channel);
        }
    }
}

void Audio_Routine_079(s8 channel, f32 duration, f32 target_level, f32 start_level) {
    BhSeqChannelFadeState *fade = BhVoice_GetChannelFadeState();

    fade->timer[channel] = duration;
    fade->duration[channel] = duration;
    fade->end_level[channel] = start_level / BH_FADE_STEP_DIVISOR;
    fade->delta_level[channel] = (target_level - start_level) / BH_FADE_STEP_DIVISOR;
    fade->active[channel] = 1;
}
