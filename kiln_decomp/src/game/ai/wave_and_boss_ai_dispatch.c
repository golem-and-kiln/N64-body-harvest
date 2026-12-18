/* Actor sound-effect event dispatch, weapon inventory slot management, and ammo updates. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_dispatch.h"

STATIC_ASSERT(sizeof(BhWaveSoundTable14) == 0x1C, "BhWaveSoundTable14 must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhWaveDispatchActor) == BH_WAVE_ACTOR_SLOT_SIZE, "BhWaveDispatchActor must be 0x50 bytes");
STATIC_ASSERT(offsetof(BhWaveDispatchActor, speed_12) == 0x12, "speed_12 must be at 0x12");
STATIC_ASSERT(offsetof(BhWaveDispatchActor, slot_48) == 0x48, "slot_48 must be at 0x48");
STATIC_ASSERT(offsetof(BhWaveDispatchSfxNode, prev_pos_x) == 0x12, "prev_pos_x must be at 0x12");
STATIC_ASSERT(offsetof(BhWaveDispatchSfxNode, prev_pos_z) == 0x16, "prev_pos_z must be at 0x16");
STATIC_ASSERT(offsetof(BhWaveDispatchPlayerView, vehicle_id) == 0x1A, "vehicle_id must be at 0x1A");
STATIC_ASSERT(sizeof(BhWaveDispatchVehicleWeaponSlot) == BH_WAVE_VEH_SLOT_SIZE, "BhWaveDispatchVehicleWeaponSlot must be 0x70 bytes");

/* Converts a 32-bit guest virtual address into a generic pointer without pointer casts. */
static void *WaveAnd_AddrToPtr(u32 addr) {
    BhWaveDispatchAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts an opaque pointer into a 32-bit owner tag for Audio_Routine_014. */
static s32 WaveAnd_PtrToTag(void *ptr) {
    BhWaveDispatchAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (s32)conv.addr;
}

/* Returns the actor slot at index actor_idx inside gBhState_0007. */
static BhWaveDispatchActor *WaveAnd_GetActor(u8 actor_idx) {
    void *actors_raw = &gBhState_0007;
    BhWaveDispatchActor *actors = actors_raw;

    return &actors[actor_idx];
}

/* Plays an unowned positional sound effect at the actor's coordinates with default pitch. */
static void WaveAnd_PlayWorldSfx(const BhWaveDispatchActor *actor, s16 sound_id) {
    WaveAnd_056(NULL, sound_id, actor->pos_x, actor->pos_y, actor->pos_z);
}

/* Plays an actor-owned positional sound effect with explicit pitch. */
static void WaveAnd_PlayActorSfxPitch(BhWaveDispatchActor *actor, s16 sound_id, f32 pitch) {
    WaveAnd_058(&actor->pos_x, sound_id, actor->pos_x, actor->pos_y, actor->pos_z, pitch);
}

/* Plays an unowned positional sound effect at the actor's coordinates with explicit pitch. */
static void WaveAnd_PlayWorldSfxPitch(const BhWaveDispatchActor *actor, s16 sound_id, f32 pitch) {
    WaveAnd_058(NULL, sound_id, actor->pos_x, actor->pos_y, actor->pos_z, pitch);
}

void WaveAnd_061(s16 pos_x, s16 pos_y, s16 pos_z, s32 impact_type, s16 channel_id) {
    void *table_raw = &gGameData_0333;
    const BhWaveSoundTable14 *src_table = table_raw;
    BhWaveSoundTable14 sound_table = *src_table;
    s16 sound_id = sound_table.ids[impact_type & BH_WAVE_SOUND_INDEX_MASK];

    if ((gBhState_0348 != 0) && (sound_id != BH_WAVE_SOUND_NONE)) {
        f32 owner_base = 0.0f;
        f32 *owner_ptr = &owner_base + channel_id;
        f32 dist = WaveAnd_054(pos_x, pos_y, pos_z);
        s16 pan_angle = WaveAnd_055(pos_x, pos_y, pos_z);

        Audio_Routine_055(owner_ptr, sound_id, dist, pan_angle, BH_WAVE_PITCH_DEFAULT);
    }
}

void WaveAnd_062(u8 actor_idx, s32 event_id) {
    s32 rand_val;
    void *cycle_raw;
    u8 *sfx_cycle;
    BhWaveDispatchActor *actor;

    if (gBhState_0348 == 0) {
        return;
    }

    rand_val = Core_Routine_037() & BH_WAVE_RAND_MASK_U16;
    cycle_raw = &gGameData_0335;
    sfx_cycle = cycle_raw;
    *sfx_cycle = (u8)(*sfx_cycle + 1U);
    actor = WaveAnd_GetActor(actor_idx);

    switch (event_id) {
    case BH_WAVE_EVT_001:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_14B);
        return;
    case BH_WAVE_EVT_002:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0AB);
        return;
    case BH_WAVE_EVT_003:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0DB);
        return;
    case BH_WAVE_EVT_006:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B3);
        return;
    case BH_WAVE_EVT_007:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_151,
            (f32)((f64)((f32)actor->pos_y / BH_WAVE_DIV_1200_F) * 0.689 * 0.8)
        );
        return;
    case BH_WAVE_EVT_025:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_151,
            (f32)((f64)((f32)actor->pos_y / BH_WAVE_DIV_1200_F) * 0.689 * 1.4)
        );
        return;
    case BH_WAVE_EVT_275:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_151,
            (f32)((f64)((f32)actor->pos_y / BH_WAVE_DIV_1200_F) * 0.489 * 0.8)
        );
        return;
    case BH_WAVE_EVT_008:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0E6);
        return;
    case BH_WAVE_EVT_009:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0CC);
        return;
    case BH_WAVE_EVT_00A:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B0);
        return;
    case BH_WAVE_EVT_00B:
        WaveAnd_PlayActorSfxPitch(
            actor,
            (s16)(((s32)*sfx_cycle % BH_WAVE_CYCLE_MOD_2) + BH_WAVE_SFX_0AC),
            BH_WAVE_PITCH_DEFAULT
        );
        return;
    case BH_WAVE_EVT_00C:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B4);
        return;
    case BH_WAVE_EVT_00D:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            (s16)((rand_val % BH_WAVE_RAND_MOD_4) + BH_WAVE_SFX_104),
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_100) / BH_WAVE_DIV_1000_D) + 0.7)
        );
        return;
    case BH_WAVE_EVT_00E:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            (s16)((rand_val % BH_WAVE_RAND_MOD_4) + BH_WAVE_SFX_104),
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_100) / BH_WAVE_DIV_1000_D) + 0.55)
        );
        return;
    case BH_WAVE_EVT_00F:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            (s16)((rand_val % BH_WAVE_RAND_MOD_4) + BH_WAVE_SFX_104),
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_100) / BH_WAVE_DIV_1000_D) + 0.4)
        );
        return;
    case BH_WAVE_EVT_010:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            (s16)((rand_val % BH_WAVE_RAND_MOD_4) + BH_WAVE_SFX_104),
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_100) / BH_WAVE_DIV_1000_D) + 0.2)
        );
        return;
    case BH_WAVE_EVT_011:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            BH_WAVE_SFX_108,
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_300) / BH_WAVE_DIV_1000_D) + 0.5)
        );
        return;
    case BH_WAVE_EVT_015:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0F2, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_019:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_152);
        return;
    case BH_WAVE_EVT_01A:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0DB);
        return;
    case BH_WAVE_EVT_01B:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_17F, 0.6f);
        return;
    case BH_WAVE_EVT_01C:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_01D, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_01D:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_0AE,
            (f32)(((f64)(f32)actor->pos_y / BH_WAVE_DIV_952_D) * 0.75)
        );
        return;
    case BH_WAVE_EVT_01E:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_010, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_01F:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0B8, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_020:
        WaveAnd_PlayWorldSfx(actor, (s16)(((s32)*sfx_cycle % BH_WAVE_CYCLE_MOD_3) + BH_WAVE_SFX_0EE));
        return;
    case BH_WAVE_EVT_021:
        {
            void *owner_raw = &gBhState_0442;
            f32 *owner_f32 = owner_raw;

            Audio_Routine_055(owner_f32, BH_WAVE_SFX_0B7, 0.0f, 0, BH_WAVE_PITCH_DEFAULT);
        }
        return;
    case BH_WAVE_EVT_022:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0CC);
        return;
    case BH_WAVE_EVT_064:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B6);
        return;
    case BH_WAVE_EVT_065:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0B5, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_066:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_0AE,
            (f32)(((f64)(f32)actor->pos_y / BH_WAVE_DIV_952_D) * 0.75)
        );
        return;
    case BH_WAVE_EVT_067:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B1);
        return;
    case BH_WAVE_EVT_069:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_07C);
        return;
    case BH_WAVE_EVT_06A:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B2);
        return;
    case BH_WAVE_EVT_0CB:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_036, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_0CC:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0CC);
        return;
    case BH_WAVE_EVT_0CD:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B0);
        return;
    case BH_WAVE_EVT_0CF:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_08D);
        return;
    case BH_WAVE_EVT_0D0:
        {
            u16 *sfx_node_u16 = Audio_Routine_014(WaveAnd_PtrToTag(actor));

            if (sfx_node_u16 != NULL) {
                void *node_raw = sfx_node_u16;
                BhWaveDispatchSfxNode *sfx_node = node_raw;
                s32 dz = (s32)actor->pos_z - (s32)sfx_node->prev_pos_z;
                s32 dx = (s32)actor->pos_x - (s32)sfx_node->prev_pos_x;
                f32 pitch = (f32)(((f64)(f32)((dz * dz) + (dx * dx)) * BH_WAVE_DIST_SQ_SCALE) + 0.1);

                WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_026, pitch);
                sfx_node->prev_pos_x = actor->pos_x;
                sfx_node->prev_pos_y = actor->pos_y;
                sfx_node->prev_pos_z = actor->pos_z;
                return;
            }
            WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_026, BH_WAVE_PITCH_DEFAULT);
        }
        return;
    case BH_WAVE_EVT_0D2:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0B9, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_0D5:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0B9, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_0D6:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B4);
        return;
    case BH_WAVE_EVT_12D:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0AF, 0.1f);
        return;
    case BH_WAVE_EVT_12E:
        {
            s16 slot_val = actor->slot_48;
            s32 abs_val = (slot_val < 0) ? -(s32)slot_val : (s32)slot_val;
            s32 clamped = BH_WAVE_ABS_CLAMP_MAX - abs_val;
            f32 pitch;

            if (clamped < 0) {
                clamped = 0;
            }
            pitch = (f32)((f64)(f32)(((f64)(f32)clamped * 0.18) / BH_WAVE_DIV_300_D) + 0.1);
            WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0AF, pitch);
        }
        return;
    case BH_WAVE_EVT_12F:
        WaveAnd_056(&actor->pos_x, BH_WAVE_SFX_0B0, actor->pos_x, actor->pos_y, actor->pos_z);
        return;
    case BH_WAVE_EVT_130:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_010,
            (f32)((f64)((f32)actor->pos_y / BH_WAVE_DIV_1900_F) * 0.5)
        );
        return;
    case BH_WAVE_EVT_131:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            BH_WAVE_SFX_0B1,
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_300) / BH_WAVE_DIV_1000_D) + 0.1)
        );
        return;
    case BH_WAVE_EVT_134:
        WaveAnd_PlayWorldSfxPitch(actor, BH_WAVE_SFX_06A, 0.3f);
        return;
    case BH_WAVE_EVT_135:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B2);
        return;
    case BH_WAVE_EVT_136:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B3);
        return;
    case BH_WAVE_EVT_138:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B4);
        return;
    case BH_WAVE_EVT_139:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_010, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_13A:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_07E, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_13B:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_07F, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_13C:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0B7, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_13D:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B4);
        return;
    case BH_WAVE_EVT_191:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_010, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_192:
        WaveAnd_PlayWorldSfxPitch(actor, BH_WAVE_SFX_08E, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_193:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_0AE,
            (f32)(((f64)(f32)actor->pos_y / BH_WAVE_DIV_952_D) * 0.75)
        );
        return;
    case BH_WAVE_EVT_194:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0F3);
        return;
    case BH_WAVE_EVT_196:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0CC);
        return;
    case BH_WAVE_EVT_197:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B2);
        return;
    case BH_WAVE_EVT_19B:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0AF, BH_WAVE_PITCH_DEFAULT);
        return;
    case BH_WAVE_EVT_19C:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_07D);
        return;
    case BH_WAVE_EVT_1F4:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B2);
        return;
    case BH_WAVE_EVT_258:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_180);
        return;
    case BH_WAVE_EVT_259:
        WaveAnd_PlayWorldSfxPitch(actor, BH_WAVE_SFX_0E8, 0.5f);
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_0B4);
        return;
    case BH_WAVE_EVT_25A:
        WaveAnd_PlayWorldSfxPitch(actor, BH_WAVE_SFX_0E8, 0.79f);
        return;
    case BH_WAVE_EVT_261:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_0B9, 1.0f);
        return;
    case BH_WAVE_EVT_262:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_184, 1.0f);
        return;
    case BH_WAVE_EVT_263:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            BH_WAVE_SFX_185,
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_100) / BH_WAVE_DIV_1000_D) + 0.25)
        );
        return;
    case BH_WAVE_EVT_274:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            BH_WAVE_SFX_185,
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_100) / BH_WAVE_DIV_1000_D) + 0.4)
        );
        return;
    case BH_WAVE_EVT_264:
        WaveAnd_PlayWorldSfx(actor, BH_WAVE_SFX_186);
        return;
    case BH_WAVE_EVT_266:
    case BH_WAVE_EVT_267:
    case BH_WAVE_EVT_268:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_187,
            (f32)((f64)((f32)actor->speed_12 / BH_WAVE_DIV_1280_F) + 0.5)
        );
        return;
    case BH_WAVE_EVT_26A:
    case BH_WAVE_EVT_26B:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_184,
            (f32)(((f64)((f32)actor->speed_12 / BH_WAVE_DIV_1280_F) * 0.7) + 0.1)
        );
        return;
    case BH_WAVE_EVT_26C:
        WaveAnd_PlayWorldSfxPitch(actor, BH_WAVE_SFX_185, 0.25f);
        return;
    case BH_WAVE_EVT_269:
        WaveAnd_PlayActorSfxPitch(actor, BH_WAVE_SFX_032, 0.3f);
        return;
    case BH_WAVE_EVT_273:
        WaveAnd_PlayWorldSfxPitch(
            actor,
            BH_WAVE_SFX_0B0,
            (f32)(((f64)(f32)(rand_val % BH_WAVE_RAND_MOD_150) / BH_WAVE_DIV_1000_D) + 0.2)
        );
        return;
    case BH_WAVE_EVT_1FB:
        WaveAnd_PlayActorSfxPitch(
            actor,
            BH_WAVE_SFX_010,
            (f32)(((f64)((f32)actor->speed_12 / BH_WAVE_DIV_1280_F) * 1.6) + 0.2)
        );
        break;
    default:
        break;
    }
}

void WaveAnd_063(s32 param0) {
    (void)param0;
}

void WaveAnd_064(s16 param0) {
    (void)param0;
}

void WaveAnd_065(s32 param0, s32 param1) {
    (void)param0;
    (void)param1;
}

void WaveAnd_066(s32 param0) {
    (void)param0;
}

void WaveAnd_067(void) {
}

void WaveAnd_068(void) {
    const u8 *slots = &gBhState_0172;
    s32 i;

    for (i = 0; i < BH_WAVE_INV_SLOT_COUNT; i++) {
        if (i == (s32)gBhState_0390) {
            osSyncPrintf("select ");
        }
        osSyncPrintf("%d,", (s32)slots[i]);
    }
    osSyncPrintf("\n");
}

void WaveAnd_069(s16 weapon_id) {
    const BhWaveDispatchPlayerView *player = WaveAnd_AddrToPtr(gBhState_0019);
    void *weapon_table_raw = &gBhConst_0197;
    const u32 *weapon_table = weapon_table_raw;
    void *veh_slots_raw = &gArenaWork_0828;
    BhWaveDispatchVehicleWeaponSlot *veh_slots = veh_slots_raw;

    if (player->vehicle_id == 0U) {
        gBhState_0389 = (s16)(weapon_id - 1);
    }
    veh_slots[player->vehicle_id].primary_weapon_id = weapon_table[weapon_id];
}

s32 WaveAnd_070(s32 weapon_id, s32 ammo_delta) {
    s32 slot_idx = weapon_id & BH_WAVE_SOUND_INDEX_MASK;
    s16 *ammo = &gBhState_0175;
    void *max_ammo_raw = &gGameData_0336;
    const s16 *max_ammo = max_ammo_raw;
    s16 cur_ammo = ammo[slot_idx];
    s16 cap_ammo = max_ammo[slot_idx];
    s32 delta = ammo_delta & BH_WAVE_AMMO_DELTA_MASK;

    if (cur_ammo == cap_ammo) {
        return 0;
    }
    if (cur_ammo == BH_WAVE_AMMO_UNLIMITED) {
        return 1;
    }
    if (delta == BH_WAVE_AMMO_UNLIMITED) {
        ammo[slot_idx] = cap_ammo;
    }

    ammo[slot_idx] = (s16)(ammo[slot_idx] + delta);
    if (ammo[slot_idx] > cap_ammo) {
        ammo[slot_idx] = cap_ammo;
    }
    return 1;
}

s32 WaveAnd_071(s32 weapon_id, s16 ammo_delta) {
    u8 *slots = &gBhState_0172;
    s32 i;
    s32 result;

    if (WaveAnd_073(weapon_id) != 0) {
        return (s32)(s16)WaveAnd_070(weapon_id & BH_WAVE_SOUND_INDEX_MASK, (s32)ammo_delta & BH_WAVE_AMMO_DELTA_MASK);
    }

    if (slots[BH_WAVE_INV_SLOT_COUNT - 1] != 0U) {
        if (slots[0] != (u8)BH_WAVE_WEAPON_DEFAULT) {
            osSyncPrintf("No space left in inventory for the new item.\n");
            return 0;
        }
        for (i = 0; i < (BH_WAVE_INV_SLOT_COUNT - 1); i++) {
            slots[i] = slots[i + 1];
        }
        slots[BH_WAVE_INV_SLOT_COUNT - 1] = 0U;
    }

    i = BH_WAVE_INV_SLOT_COUNT - 1;
    while (i > 0) {
        u8 prev_item = slots[i - 1];

        if (weapon_id < (s32)prev_item) {
            slots[i] = prev_item;
            i -= 1;
        } else if (prev_item != 0U) {
            break;
        } else {
            i -= 1;
        }
    }
    slots[i] = (u8)weapon_id;

    result = WaveAnd_070(weapon_id & BH_WAVE_SOUND_INDEX_MASK, (s32)ammo_delta & BH_WAVE_AMMO_DELTA_MASK);
    WaveAnd_068();
    return result;
}

void WaveAnd_072(s32 weapon_id) {
    u8 *slots = &gBhState_0172;
    s32 i;

    for (i = 0; i < BH_WAVE_INV_SLOT_COUNT; i++) {
        if (weapon_id == (s32)slots[i]) {
            break;
        }
    }

    if (i == BH_WAVE_INV_SLOT_COUNT) {
        return;
    }

    for (; i < (BH_WAVE_INV_SLOT_COUNT - 1); i++) {
        slots[i] = slots[i + 1];
    }
    slots[BH_WAVE_INV_SLOT_COUNT - 1] = 0U;

    WaveAnd_097(0);
    WaveAnd_090();
    WaveAnd_068();
}
