/* Core audio sequence and sound-effect playback scheduling, voice allocation, and channel cleanup. */
#include "game_api.h"
#include "audio/seq_playback_core.h"

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif

static void *bh_raw_handle(uintptr_t raw_val) {
    BhOpaqueHandle handle;

    handle.addr = raw_val;
    return handle.ptr;
}

static s16 bh_enqueue_sfx_by_id(s16 sound_id, s32 timestamp) {
    void *prio_raw = &gBhConst_0092;
    u8 *priority_table = prio_raw;
    void *vol_raw = &gBhConst_0091;
    s16 *volume_table = vol_raw;
    void *cfg_raw = &gBhConst_0094;
    BhSfxConfigTables *sfx_cfg = cfg_raw;
    BhSoundNode node = { 0 };
    void *node_raw = &node;
    BhSoundNodeHeadWords *words = node_raw;
    void *head_raw = &gBhState_0331;
    void *tail_raw = &gBhState_0332;
    u16 sound_idx = (u16)sound_id;

    node.sound_id = sound_idx;
    node.priority = (s16)priority_table[sound_idx];
    node.voice_id = BH_VOICE_PENDING;
    node.state = BH_SND_STATE_IDLE;
    node.wait_frames = 0;
    node.countdown = -1;
    node.active_flag = -1;
    node.volume = volume_table[sound_id];
    node.pan = BH_SFX_DEFAULT_PAN;
    node.pitch = sfx_cfg->default_pitch[sound_idx];
    node.timestamp = timestamp;

    return Audio_Routine_004(words->w[0], words->w[1], words->w[2], words->w[3], head_raw, tail_raw);
}

static void bh_update_ambient_countdown(void) {
    void *countdown_raw = &gBhConst_0073;
    BhHalfwordSlot *countdown = countdown_raw;

    if (countdown->value != -1) {
        countdown->value -= 1;
        if (countdown->value == -1) {
            Audio_Routine_026();
        }
    }
}

void Audio_Routine_042(s32 unused_param) {
    (void)unused_param;
}

void Audio_Routine_043(void) {
    void *fade_raw = &gBhConst_0088;
    BhMusicFadeBlock *fade = fade_raw;
    void *duck_raw = &gBhConst_0089;
    BhSfxDuckingBlock *duck = duck_raw;
    void *footstep_raw = &gBhConst_0109;
    BhHalfwordSlot *footstep_timer = footstep_raw;
    void *param_raw = &gBhConst_0108;
    BhHalfwordSlot *playback_param = param_raw;
    s8 channel;
    s16 pending_idx;
    s16 timer;

    if (gBhState_0348 == 0) {
        return;
    }

    Comms_Routine_011();

    for (channel = 0; channel < BH_MAX_MUSIC_CHANNELS; channel++) {
        if (fade->active[channel] != 0) {
            Audio_Routine_081(channel);
        }
    }

    if (duck->active != 0) {
        Audio_Routine_082();
    }

    bh_update_ambient_countdown();

    if (((gBhState_0039 == 0) || (gBhState_0039 == 1) || (gBhState_0039 == 2)) && (gBhState_0068 == 1)) {
        void *player_raw = bh_raw_handle(gBhState_0019);
        BhPlayerSpatialState *player = player_raw;

        timer = footstep_timer->value;
        if (timer > 0) {
            timer -= 1;
        }
        footstep_timer->value = timer;
        if (timer == 0) {
            void *pitch_raw = &gBhConst_0093;
            BhSurfacePitchBlock *surface_table = pitch_raw;
            void *listener_raw = &gBhState_0416;
            BhListenerPositionBlock *listener = listener_raw;
            u8 surface;
            f32 surface_pitch;
            f32 dx;
            f32 dy;
            f32 dz;
            f32 dist;

            footstep_timer->value = -1;
            surface = Render_Routine_032(player->pos_x, player->pos_z);
            surface_pitch = surface_table->surface_pitch[surface];
            dx = ((f32)player->pos_x / 4.0f) - listener->x;
            dy = ((f32)player->pos_y / 4.0f) - listener->y;
            dz = ((f32)player->pos_z / 4.0f) - listener->z;
            dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
            Audio_Routine_055(player_raw, BH_SFX_FOOTSTEP_GROUND, dist, 0, surface_pitch);
        }

        if ((gBhState_0004 == 3) && (gBhState_0068 == 1) && (gBhState_0039 != 3) &&
            (player->vehicle_type == 3) && (gBhState_0025 & 0x2000)) {
            Audio_Routine_055(player_raw, BH_SFX_LOW_HEALTH_BEEP, 0.0f, 0, -1.0f);
        }
    }

    bh_update_ambient_countdown();

    Audio_Routine_048(bh_raw_handle(gBhState_0336));
    gBhState_0337 = Audio_Routine_047();

    for (pending_idx = 0; pending_idx < gBhState_0337; pending_idx++) {
        void *pending_raw = Audio_Routine_013();
        BhSoundNode *pending = pending_raw;

        if (pending == NULL) {
            break;
        }
        if ((Audio_Routine_044(pending_raw, playback_param->value) != -1) &&
            (pending->sound_id == BH_SFX_FOOTSTEP_WATER)) {
            footstep_timer->value = 1;
        }
    }
}

s16 Audio_Routine_044(u16 *node_ptr, s16 unused_arg) {
    void *node_raw = node_ptr;
    BhSoundNode *node = node_raw;
    void *seqp = bh_raw_handle(gBhState_0336);
    void *bank_raw = bh_raw_handle(gBhState_0349);
    BhSoundBankTable *bank_table = bank_raw;
    void *prio_raw = &gBhConst_0092;
    u8 *priority_table = prio_raw;
    void *voice_flags_raw = &gBhState_0353;
    s32 *voice_pending = voice_flags_raw;
    void *duck_raw = &gBhConst_0089;
    BhSfxDuckingBlock *duck = duck_raw;
    void *div83_raw = &gBhConst_0083;
    BhWordSlot *pitch_div = div83_raw;
    void *div84_raw = &gBhConst_0084;
    BhHalfwordSlot *vol_div_ground = div84_raw;
    void *div85_raw = &gBhConst_0085;
    BhHalfwordSlot *vol_div_water = div85_raw;
    s16 vol_jitter = 0;
    s16 voice_id;
    s16 vol;
    f32 pitch;

    (void)unused_arg;

    if (gBhState_0348 == 0) {
        return 0;
    }

    if (node->wait_frames >= 0) {
        node->wait_frames -= 1;
    }

    voice_id = (s16)__alSdk_80021FE0(seqp, bank_table->entries[node->sound_id]->sound_data);
    if (voice_id < 0) {
        return -1;
    }

    node->voice_id = voice_id;
    voice_pending[voice_id] = 1;
    __alSdk_80022080(seqp, voice_id, priority_table[node->sound_id]);
    alSeqpSetSeq(seqp, bh_raw_handle((uintptr_t)(s32)voice_id));

    pitch = node->pitch;
    switch (node->sound_id) {
    case BH_SFX_RANDOM_PITCH_D3:
        pitch += (f32)Core_Routine_037() / 171000.0f;
        break;
    case BH_SFX_FOOTSTEP_GROUND: {
        f32 rnd = (f32)Core_Routine_037();

        vol_jitter = (s16)(s32)(rnd / (f32)vol_div_ground->value);
        pitch += rnd / (f32)pitch_div->value;
        break;
    }
    case BH_SFX_FOOTSTEP_WATER:
        vol_jitter = (s16)(s32)((f32)Core_Routine_037() / (f32)vol_div_water->value);
        break;
    case BH_SFX_REVERB_EB:
        __alSdk_800220B0(seqp, BH_SFX_REVERB_MIX);
        break;
    default:
        break;
    }
    if ((f64)pitch > 0.1) {
        __alSdk_80022110(seqp, pitch);
    }

    if (duck->active == 1) {
        f32 vol_f = (f32)node->volume;

        vol = (s16)(s32)(((vol_f * duck->base_0c) + ((duck->gain_10 * (vol_f * duck->scale_04)) / duck->denom_08)) * duck->master_scale);
    } else {
        vol = (s16)(s32)((f32)node->volume * duck->master_scale);
    }
    if (vol_jitter < vol) {
        vol -= vol_jitter;
    }

    alSndpPostEvent(seqp, vol);
    __alSdk_800221D0(seqp, node->pan);
    __alSdk_80022230(seqp);
    node->state = BH_SND_STATE_STARTED;

    return node->voice_id;
}

void Audio_Routine_045(u16 *node_ptr) {
    void *node_raw = node_ptr;
    BhSoundNode *node = node_raw;

    if (gBhState_0348 != 0) {
        node->state = BH_SND_STATE_PLAYING;
    }
}

void Audio_Routine_046(s8 channel) {
    void *players_raw = &gBhState_0338;
    BhMusicPlayer **players = players_raw;
    void *fade_raw = &gBhConst_0088;
    BhMusicFadeBlock *fade = fade_raw;
    void *track_raw = &gBhConst_0072;
    s8 *track_ids = track_raw;
    void *flags_raw = &gBhConst_0077;
    s32 *channel_flags = flags_raw;
    void *slot_raw = &gBhConst_0086;
    s8 *channel_slots = slot_raw;
    BhMusicPlayer *player;

    if (gBhState_0348 == 0) {
        return;
    }

    if ((channel < 0) || (channel >= BH_MAX_SEQ_CHANNELS)) {
        Audio_Routine_070();
        return;
    }

    player = players[channel];
    if (player->active_seq == 0) {
        Audio_Routine_076(channel);
        return;
    }

    __alSdk_800222A0(player, channel);
    track_ids[channel] = -1;
    channel_flags[channel] = 0;
    channel_slots[channel] = -1;
    fade->active[channel] = 0;
    fade->timer[channel] = 0.0f;
    fade->duration[channel] = 0.0f;
    fade->base[channel] = 0.0f;
    fade->step[channel] = 0.0f;
}

s16 Audio_Routine_047(void) {
    void *head_raw = bh_raw_handle(gBhState_0331);
    BhSoundNode *node = head_raw;
    s16 pending_count = 0;

    if (gBhState_0348 == 0) {
        return -1;
    }

    while (node != NULL) {
        if (node->voice_id == BH_VOICE_PENDING) {
            pending_count += 1;
        }
        node = node->next;
    }

    return pending_count;
}

void Audio_Routine_048(s32 *seqp) {
    void *node_raw = bh_raw_handle(gBhState_0331);
    BhSoundNode *node = node_raw;
    void *head_raw = &gBhState_0331;
    void *tail_raw = &gBhState_0332;
    void *voice_flags_raw = &gBhState_0353;
    s32 *voice_pending = voice_flags_raw;

    if (gBhState_0348 == 0) {
        return;
    }

    while (node != NULL) {
        void *curr_raw = node;
        s16 voice_id = node->voice_id;

        if (voice_id < 0) {
            if (voice_id == BH_VOICE_DELETE) {
                Audio_Routine_005(curr_raw, head_raw, tail_raw);
            } else {
                s16 prev_wait = node->wait_frames;

                node->wait_frames = prev_wait + 1;
                if (prev_wait >= BH_MAX_SFX_PENDING_TICKS) {
                    Audio_Routine_005(curr_raw, head_raw, tail_raw);
                }
            }
        } else {
            alSeqpSetSeq(seqp, bh_raw_handle((uintptr_t)(s32)voice_id));
            if (alSeqGetTicks(seqp) != 0) {
                if (node->owner != NULL) {
                    if (node->countdown >= 0) {
                        node->countdown -= 1;
                    }
                    if (node->countdown == 0) {
                        Audio_Routine_065(node->voice_id);
                    }
                }
                if (node->state == BH_SND_STATE_STARTED) {
                    Audio_Routine_045(curr_raw);
                }
                voice_pending[node->voice_id] = 0;
            } else if ((voice_pending[node->voice_id] == 0) && (alSeqGetTicks(seqp) == 0)) {
                __alSdk_800222D0(seqp, node->voice_id);
                if (node->state == BH_SND_STATE_STARTED) {
                    node->voice_id = BH_VOICE_PENDING;
                    node->state = BH_SND_STATE_IDLE;
                    node->wait_frames = 0;
                } else {
                    Audio_Routine_005(curr_raw, head_raw, tail_raw);
                }
            }
        }
        node = node->next;
    }
}

void Audio_Routine_049(s8 sound_step) {
    void *table_raw = &gBhConst_0098;
    BhEraSoundTable *era_table = table_raw;
    s8 row_idx;

    if (gBhState_0348 != 0) {
        row_idx = (s8)(s32)((f32)sound_step / 3.0f);
        Audio_Routine_059(era_table->rows[gBhState_0004][row_idx]);
    }
}

s32 Audio_Routine_050(void) {
    return -1;
}

void Audio_Routine_051(s32 unused_0, s16 pitch_offset, s32 unused_2) {
    f32 pitch;

    (void)unused_0;
    (void)unused_2;

    if (gBhState_0348 != 0) {
        pitch = 0.689063f + ((f32)pitch_offset / 1100.0f);
        Audio_Routine_055(&pitch, BH_SFX_ENGINE_PITCH, 0.0f, 0, pitch);
    }
}

s16 Audio_Routine_052(void) {
    void *player_raw = bh_raw_handle(gBhState_0019);
    BhPlayerSpatialState *player = player_raw;
    void *horn_raw = &gBhConst_0096;
    BhVehicleHornTable *horn_table = horn_raw;
    s16 sound_id;

    if (gBhState_0348 == 0) {
        return -1;
    }

    sound_id = horn_table->eras[gBhState_0004][player->vehicle_type].sound_id;
    if (sound_id == -1) {
        return -1;
    }

    return bh_enqueue_sfx_by_id(sound_id, 0);
}

s16 Audio_Routine_053(s16 sound_id) {
    void *players_raw = &gBhState_0338;
    BhMusicPlayer **players = players_raw;
    s32 timestamp;

    if (gBhState_0348 == 0) {
        return -1;
    }

    timestamp = players[0]->timestamp;
    if (Audio_Routine_011((s32)(u16)sound_id, timestamp) != NULL) {
        return -1;
    }

    return bh_enqueue_sfx_by_id(sound_id, timestamp);
}

#ifdef __clang__
#pragma clang diagnostic pop
#endif
