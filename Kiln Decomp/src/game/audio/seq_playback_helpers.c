/* Vehicle engine pitch modulation and 3D spatial sound-effect playback helpers. */

#include "game_api.h"
#include "audio/seq_playback_helpers.h"

/* Resolves a pointer stored inside a u32 global variable without a pointer cast. */
static void *Audio_ResolveGlobalPtr(u32 addr) {
    BhAddrPtr conv;

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a small integer handle (e.g. voice index) to void * for SDK calls. */
static void *Audio_VoiceHandle(s32 val) {
    BhAddrPtr conv;

    conv.addr = (uintptr_t)val;
    return conv.ptr;
}

/* Computes distance from the active audio listener to an actor position. */
static f32 Audio_ComputeListenerDistance(const BhAudioActor *actor) {
    void *listener_raw = &gBhState_0416;
    const BhListenerState *listener = listener_raw;
    f32 dx = ((f32)actor->pos_x / 4.0f) - listener->pos_x;
    f32 dy = ((f32)actor->pos_y / 4.0f) - listener->pos_y;
    f32 dz = ((f32)actor->pos_z / 4.0f) - listener->pos_z;

    return sqrtf((dx * dx) + (dy * dy) + (dz * dz));
}

void Audio_Routine_054(void *actor_ptr, s16 has_input, s16 throttle) {
    BhAudioActor *actor = actor_ptr;
    void *veh_base_raw = &gArenaWork_0017;
    BhVehicleAudioWork *veh_table = veh_base_raw;
    void *sfx_table_raw = &gBhConst_0095;
    const BhVehicleSfxEntry *veh_sfx_table = sfx_table_raw;
    u8 veh_idx = actor->vehicle_index;
    BhVehicleAudioWork *veh_work = &veh_table[veh_idx];
    const BhVehicleSfxEntry *sfx_entry;
    s16 sound_id;
    f32 min_pitch;
    f32 max_pitch;
    f32 pitch;
    f32 dist;

    if ((gBhState_0348 == 0) || (actor->engine_active <= 0)) {
        return;
    }

    sfx_entry = &veh_sfx_table[(gBhState_0004 * BH_VEH_AUDIO_PER_ERA) + veh_idx];
    sound_id = sfx_entry->engine_sfx_id;
    if (sound_id == BH_SFX_ID_NONE) {
        return;
    }

    if ((sound_id == BH_SFX_ID_ENGINE_ALT) && (actor->state_param < BH_VEH_ALT_MAX_PARAM)) {
        f32 *player_owner = Audio_ResolveGlobalPtr(gBhState_0019);
        s16 abs_param = (actor->state_param < 0) ? (s16)-actor->state_param : actor->state_param;

        dist = Audio_ComputeListenerDistance(actor);
        Audio_Routine_055(
            player_owner,
            BH_SFX_ID_ENGINE_SUB_170,
            (f32)(abs_param * BH_VEH_ALT_DIST_SCALE) + dist,
            0,
            -1.0f
        );
        if (actor->state_param == 0) {
            return;
        }
    }

    sfx_entry = &veh_sfx_table[(gBhState_0004 * BH_VEH_AUDIO_PER_ERA) + actor->vehicle_index];
    max_pitch = sfx_entry->max_pitch;
    min_pitch = sfx_entry->min_pitch;

    if (has_input != 0) {
        switch (veh_work->engine_pitch_mode) {
        case BH_ENGINE_PITCH_DIRECT:
            pitch = sfx_entry->pitch_scale * ((f32)throttle / 1.0f);
            break;
        case BH_ENGINE_PITCH_DIV_24382:
            pitch = sfx_entry->pitch_scale * ((f32)throttle / 24382.0f);
            break;
        case BH_ENGINE_PITCH_LERP_9753:
            pitch = ((max_pitch - min_pitch) * ((f32)throttle / 9753.0f)) + min_pitch;
            break;
        case BH_ENGINE_PITCH_LERP_4500:
            pitch = ((max_pitch - min_pitch) * ((f32)throttle / 4500.0f)) + min_pitch;
            break;
        case BH_ENGINE_PITCH_DIV_25:
            pitch = sfx_entry->pitch_scale * ((f32)throttle / 25.0f);
            break;
        default:
            pitch = sfx_entry->pitch_scale * ((f32)throttle / 1.0f);
            break;
        }
    } else if (!(veh_work->flags & BH_VEH_FLAG_SPEED_PITCH)) {
        u8 pitch_mode = veh_work->engine_pitch_mode;

        if ((pitch_mode == BH_ENGINE_PITCH_LERP_9753) || (pitch_mode == BH_ENGINE_PITCH_LERP_4500)) {
            pitch = max_pitch;
        } else {
            pitch = sfx_entry->pitch_scale * gBhState_0454;
        }
    } else {
        f32 vx = actor->vel_x;
        f32 vz = actor->vel_z;

        pitch = (f32)((f64)sqrtf((vx * vx) + (vz * vz)) / 60.0);
    }

    if (pitch > max_pitch) {
        pitch = max_pitch;
    }
    if (pitch < min_pitch) {
        pitch = min_pitch;
    }
    if ((f64)pitch < 0.1) {
        pitch = 0.1f;
    }

    dist = Audio_ComputeListenerDistance(actor);
    veh_idx = actor->vehicle_index;
    {
        void *owner_raw = &veh_table[veh_idx];
        f32 *owner_ptr = owner_raw;
        s16 final_sound_id = veh_sfx_table[(gBhState_0004 * BH_VEH_AUDIO_PER_ERA) + veh_idx].engine_sfx_id;

        Audio_Routine_055(owner_ptr, final_sound_id, dist, 0, pitch);
    }
}

void Audio_Routine_055(f32 *owner_ptr, s16 sound_id, f32 distance, s16 pan_angle, f32 pitch) {
    void *vols_raw = &gBhConst_0091;
    s16 *sfx_volumes = vols_raw;
    void *pris_raw = &gBhConst_0092;
    u8 *sfx_priorities = pris_raw;
    void *tables_raw = &gBhConst_0094;
    BhSfxTables *sfx_tables = tables_raw;
    void *duck_raw = &gBhConst_0089;
    const BhAudioDuckState *duck = duck_raw;
    BhAudioActor *player;
    BhAudioManagerCtx *audio_mgr;
    void *sndp;
    f32 max_dist;
    s16 target_vol;
    f64 pan_norm;
    s32 pan_int;
    u8 target_pan;

    if ((gBhState_0348 == 0) || (sound_id == BH_SFX_ID_NONE)) {
        return;
    }

    player = Audio_ResolveGlobalPtr(gBhState_0019);

    if (sound_id == BH_SFX_ID_SPECIAL_3E7) {
        if (gBhState_0068 != 6) {
            Render_Routine_032(player->pos_x, player->pos_z);
        }
        sound_id = BH_SFX_ID_ALT_TRIGGER;
        if ((f64)player->state_param < 26.0) {
            BhAudioBankCtx *bank_ctx = Audio_ResolveGlobalPtr(gBhState_0349);

            (*bank_ctx->seq_ref->timer_ref)->tempo_value =
                (s32)(BH_AUDIO_TEMPO_BASE - (player->state_param * BH_AUDIO_TEMPO_STEP));
        }
    }

    if ((gBhState_0068 == 1) && (player->vehicle_index == 3) && (gBhState_0004 == 3) &&
        (sound_id == BH_SFX_ID_SUPPRESS_ERA3)) {
        return;
    }

    if (sound_id == BH_SFX_ID_RANGE_BOOST_B3) {
        if ((gBhState_0039 == 2) || (gBhState_0004 == 5)) {
            sfx_volumes[BH_SFX_ID_RANGE_BOOST_B3] = BH_AUDIO_VOL_OVERRIDE_HIGH;
            sfx_tables->max_distance[BH_SFX_ID_RANGE_BOOST_B3] = 6000.0f;
        } else {
            sfx_volumes[BH_SFX_ID_RANGE_BOOST_B3] = BH_AUDIO_VOL_OVERRIDE_MED;
            sfx_tables->max_distance[BH_SFX_ID_RANGE_BOOST_B3] = 3000.0f;
        }
    }

    if ((sound_id == BH_SFX_ID_PITCH_BOOST_E8) && ((f64)pitch <= 0.8)) {
        sfx_priorities[BH_SFX_ID_PITCH_BOOST_E8] = BH_AUDIO_PRI_OVERRIDE_E8;
        sfx_volumes[BH_SFX_ID_PITCH_BOOST_E8] = BH_AUDIO_VOL_OVERRIDE_HIGH;
    } else {
        sfx_volumes[BH_SFX_ID_PITCH_BOOST_E8] = BH_AUDIO_VOL_OVERRIDE_LOW;
        sfx_priorities[BH_SFX_ID_PITCH_BOOST_E8] = 0;
    }

    if (sound_id == BH_SFX_ID_RANGE_BOOST_17F) {
        if (gBhState_0004 == 5) {
            sfx_tables->max_distance[BH_SFX_ID_RANGE_BOOST_17F] = 1000.0f;
        } else {
            sfx_tables->max_distance[BH_SFX_ID_RANGE_BOOST_17F] = 6000.0f;
        }
    }

    max_dist = sfx_tables->max_distance[sound_id];
    if (distance >= max_dist) {
        return;
    }

    target_vol = (s16)(s32)(((max_dist - distance) / max_dist) * (f32)sfx_volumes[sound_id]);

    if (pan_angle < -BH_AUDIO_PAN_CENTER_MAX) {
        pan_angle = (s16)(-0x8000 - pan_angle);
    } else if (pan_angle >= (BH_AUDIO_PAN_CENTER_MAX + 1)) {
        pan_angle = (s16)(0x8000 - pan_angle);
    }

    pan_norm = (((f64)(f32)pan_angle + 16384.0) / 16384.0) * 64.0;
    pan_int = (pan_norm >= 0.0) ? (s32)pan_norm : -1;
    target_pan = (u8)pan_int;

    if ((f64)pitch < 0.0) {
        if ((f64)pitch == -1.0) {
            pitch = sfx_tables->default_pitch[sound_id];
        } else if ((f64)pitch < -1.0) {
            pitch = (f32)((f64)(sfx_tables->default_pitch[sound_id] + pitch) + 1.0);
        }
    }

    if (owner_ptr != NULL) {
        void *slot_raw = Audio_Routine_015(owner_ptr, sound_id);
        BhSeqVoiceSlot *slot = slot_raw;

        if (slot != NULL) {
            slot->trigger_count = (s8)(slot->trigger_count + 1);
            if (slot->voice_id >= 0) {
                sndp = Audio_ResolveGlobalPtr(gBhState_0336);
                alSeqpSetSeq(sndp, Audio_VoiceHandle((s32)slot->voice_id));

                if (alSeqGetTicks(sndp) == 1) {
                    u8 cur_pan = slot->pan;

                    if ((cur_pan != target_pan) && ((s32)target_pan > 0) &&
                        ((s32)target_pan < BH_AUDIO_PAN_MAX_VALID)) {
                        s16 pan_diff = (s16)((s16)target_pan - (s16)cur_pan);
                        u8 next_pan = target_pan;
                        s32 (*set_pan_fn)(void *, u32) = __alSdk_800221D0;

                        if (pan_diff >= (BH_AUDIO_PAN_STEP + 1)) {
                            next_pan = (u8)(cur_pan + BH_AUDIO_PAN_STEP);
                        } else if (pan_diff < -BH_AUDIO_PAN_STEP) {
                            next_pan = (u8)(cur_pan - BH_AUDIO_PAN_STEP);
                        }
                        set_pan_fn(sndp, (u32)next_pan);
                        slot->pan = next_pan;
                    }

                    if (pitch != slot->pitch) {
                        if (((f64)pitch > 0.1) && ((f64)pitch < 2.0)) {
                            s32 (*set_pitch_fn)(void *, u32) = __alSdk_80022110;
                            BhFloatBits pitch_bits;

                            pitch_bits.f = pitch;
                            set_pitch_fn(sndp, pitch_bits.bits);
                            slot->pitch = pitch;
                        }
                    }

                    if ((target_vol != slot->volume) && (target_vol > 0) &&
                        (target_vol < BH_AUDIO_VOL_MAX)) {
                        s16 cur_vol = slot->volume;
                        s16 vol_diff = (s16)(target_vol - cur_vol);
                        s16 scaled_vol;

                        if (vol_diff >= (BH_AUDIO_VOL_STEP + 1)) {
                            target_vol = (s16)(cur_vol + BH_AUDIO_VOL_STEP);
                        } else if (vol_diff < -BH_AUDIO_VOL_STEP) {
                            target_vol = (s16)(cur_vol - BH_AUDIO_VOL_STEP);
                        }
                        slot->volume = target_vol;

                        if (duck->duck_active == 1) {
                            f32 vol_f = (f32)target_vol;

                            scaled_vol = (s16)(s32)(
                                ((vol_f * duck->scale_min) +
                                 ((duck->scale_delta * (vol_f * duck->scale_base)) /
                                  duck->scale_denom)) *
                                duck->master_vol);
                        } else {
                            scaled_vol = (s16)(s32)((f32)target_vol * duck->master_vol);
                        }
                        alSndpPostEvent(sndp, (s32)scaled_vol);
                    }

                    slot->life_counter = BH_AUDIO_LIFE_DEFAULT;
                    return;
                }

                if (slot->state != BH_AUDIO_SFX_STATE_ACTIVE) {
                    return;
                }
                Audio_Routine_065(slot->voice_id);
            }
        }
    }

    audio_mgr = Audio_ResolveGlobalPtr(gBhState_0338);
    if (Audio_Routine_011((s32)((u32)(u16)sound_id), audio_mgr->current_ticks) == NULL) {
        BhSeqVoiceSlot req;
        s32 req_words[4];
        void *head_raw = &gBhState_0331;
        void *tail_raw = &gBhState_0332;
        u16 *head_ptr = head_raw;
        u16 *tail_ptr = tail_raw;

        bzero(&req, sizeof(req));
        req.sound_id = (u16)sound_id;
        req.volume = target_vol;
        req.distance = distance;
        req.priority = (s16)sfx_priorities[(u16)sound_id];
        req.pan_angle = pan_angle;
        req.pan = (u8)pan_int;
        req.pitch = pitch;
        req.owner = owner_ptr;
        req.trigger_count = 0;
        req.timestamp = audio_mgr->current_ticks;
        req.life_counter = (owner_ptr != NULL) ? BH_AUDIO_LIFE_DEFAULT : BH_AUDIO_LIFE_ONESHOT;
        req.voice_id = BH_AUDIO_VOICE_PENDING;
        req.pending_ticks = 0;

        bcopy(&req, req_words, sizeof(req_words));
        Audio_Routine_004(
            req_words[0],
            req_words[1],
            req_words[2],
            req_words[3],
            head_ptr,
            tail_ptr
        );
    }
}
