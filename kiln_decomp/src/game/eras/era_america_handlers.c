/* America era actor destruction cleanup and proximity-triggered sliding gate update/rendering. */
#include "game_api.h"
#include "eras/era_america_handlers.h"

STATIC_ASSERT(sizeof(EraAmericaHandlersBhAmericaActorSlot) == 0x50, "BhAmericaActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhAmericaActorTypeInfo) == 0x68, "BhAmericaActorTypeInfo must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhAmericaGfxCmd) == 8, "BhAmericaGfxCmd must be 8 bytes");

/* Converts a 32-bit guest virtual address into a void pointer without plain casts. */
static void *America_AddrToPtr(u32 addr) {
    BhAmericaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer back into a 32-bit guest/segment address without plain casts. */
static u32 America_PtrToAddr(void *ptr) {
    BhAmericaAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the absolute value of a signed 32-bit integer. */
static s32 America_AbsS32(s32 value) {
    return (value >= 0) ? value : -value;
}

/* Appends an 8-byte F3DEX display list command to the global display list cursor. */
static void America_EmitGfxCmd(u32 w0, u32 w1) {
    void *dl_raw = America_AddrToPtr(gBhState_0023);
    BhAmericaGfxCmd *cmd = dl_raw;

    gBhState_0023 += (u32)sizeof(BhAmericaGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Plays a gate sound effect anchored at the gate center coordinates. */
static void America_PlayGateSfx(s16 *sound_key, s16 sfx_id) {
    WaveAnd_058(
        sound_key,
        sfx_id,
        BH_AMERICA_GATE_CENTER_X,
        BH_AMERICA_GATE_Y,
        BH_AMERICA_GATE_Z,
        BH_AMERICA_GATE_SFX_PITCH
    );
}

/* Clamps the gate at a travel endpoint and triggers camera shake + stop SFX. */
static void America_FinishGateTravel(s16 new_state, s16 new_offset, f32 shake_intensity) {
    gAmericaData_0031 = (u32)(s32)new_state;
    gAmericaData_0032 = (u32)(s32)new_offset;
    WaveAnd_046(BH_AMERICA_GATE_CENTER_X, BH_AMERICA_GATE_Y, BH_AMERICA_GATE_Z, shake_intensity);
    America_PlayGateSfx(NULL, BH_AMERICA_GATE_SFX_STOP);
}

/* Builds a model matrix, pushes it, and calls the shared gate-half display list. */
static void America_DrawGateHalf(Vec3s *pos, void *rot, Vec3s *scale) {
    Render_Routine_003(&pos->x, rot, &scale->x, America_AddrToPtr((u32)gBhState_0024));
    America_EmitGfxCmd(BH_AMERICA_GFX_MTX_MODEL_LOAD, (u32)gBhState_0024 & BH_AMERICA_PHYS_ADDR_MASK);
    gBhState_0024 += (s32)BH_AMERICA_MTX_SIZE_BYTES;
    America_EmitGfxCmd(BH_AMERICA_GFX_DL_PUSH, America_PtrToAddr(gRspSegment_0001));
}

/* Registers one sliding gate half's collision box via WeaponsAnd_084's full 13-arg signature. */
static void America_RegisterGateHitbox(u16 hitbox_id, s16 pos_x) {
    void *fn_raw = WeaponsAnd_084;
    BhAmericaRegisterHitboxFn register_hitbox = fn_raw;

    register_hitbox(
        BH_AMERICA_HITBOX_KIND_SOLID,
        hitbox_id,
        pos_x,
        BH_AMERICA_GATE_Y,
        BH_AMERICA_GATE_Z,
        0,
        0,
        0,
        BH_AMERICA_GATE_HALF_X,
        BH_AMERICA_GATE_HALF_Y,
        BH_AMERICA_GATE_HALF_Z,
        NULL,
        WaveAnd_003
    );
}

void America_Task_072(s32 actor_idx) {
    void *actors_raw = &gBhState_0007;
    EraAmericaHandlersBhAmericaActorSlot *actors = actors_raw;
    EraAmericaHandlersBhAmericaActorSlot *actor = &actors[(u32)actor_idx & BH_AMERICA_ACTOR_INDEX_MASK];

    if ((actor->flags & BH_AMERICA_ACTOR_FLAG_DEAD) == 0U) {
        void *types_raw = &gArenaWork_0011;
        const BhAmericaActorTypeInfo *actor_types = types_raw;
        u16 debris_scale = (u16)(actor_types[actor->type_id].radius * 2);

        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            debris_scale,
            BH_AMERICA_DEBRIS_KIND_DEFAULT
        );
    }

    actor->state_timer = 0;
}

void America_Task_073(void) {
    void *player_raw;
    const BhAmericaPlayerPosView *player;
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    BhAmericaRot3u16 *rot = rot_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;
    s16 *sound_key = America_AddrToPtr(BH_AMERICA_GATE_SFX_KEY);
    s16 gate_offset = (s16)gAmericaData_0032;
    s16 gate_state = (s16)gAmericaData_0031;

    if ((gate_offset >= BH_AMERICA_GATE_OPEN_OFFSET) && (gate_state == BH_AMERICA_GATE_STATE_RETRACTING)) {
        America_FinishGateTravel(
            BH_AMERICA_GATE_STATE_OPEN,
            BH_AMERICA_GATE_OPEN_OFFSET,
            BH_AMERICA_GATE_SHAKE_OPEN
        );
        gate_offset = (s16)gAmericaData_0032;
    }

    gate_state = (s16)gAmericaData_0031;
    if ((gate_offset <= 0) && (gate_state == BH_AMERICA_GATE_STATE_CLOSING)) {
        America_FinishGateTravel(BH_AMERICA_GATE_STATE_CLOSED, 0, BH_AMERICA_GATE_SHAKE_CLOSE);
        gate_state = (s16)gAmericaData_0031;
        gate_offset = (s16)gAmericaData_0032;
    }

    player_raw = America_AddrToPtr(gBhState_0019);
    player = player_raw;

    if ((America_AbsS32(player->pos_x - BH_AMERICA_GATE_CENTER_X) < BH_AMERICA_GATE_TRIGGER_RANGE) &&
        (America_AbsS32(player->pos_z - BH_AMERICA_GATE_Z) < BH_AMERICA_GATE_TRIGGER_RANGE)) {
        if (gate_state != BH_AMERICA_GATE_STATE_CLOSED) {
            gAmericaData_0031 = BH_AMERICA_GATE_STATE_CLOSING;
            gate_state = (s16)gAmericaData_0031;
        }
    } else if (gate_state != BH_AMERICA_GATE_STATE_OPEN) {
        gAmericaData_0031 = BH_AMERICA_GATE_STATE_RETRACTING;
        gate_state = (s16)gAmericaData_0031;
    }

    if (gate_state == BH_AMERICA_GATE_STATE_RETRACTING) {
        gAmericaData_0032 = (u32)(s32)(s16)(gate_offset + BH_AMERICA_GATE_OPEN_STEP);
        America_PlayGateSfx(sound_key, BH_AMERICA_GATE_SFX_MOVE);
        gate_state = (s16)gAmericaData_0031;
        gate_offset = (s16)gAmericaData_0032;
    }

    if (gate_state == BH_AMERICA_GATE_STATE_CLOSING) {
        gAmericaData_0032 = (u32)(s32)(s16)(gate_offset - BH_AMERICA_GATE_CLOSE_STEP);
        America_PlayGateSfx(sound_key, BH_AMERICA_GATE_SFX_MOVE);
        gate_offset = (s16)gAmericaData_0032;
    }

    pos->x = (s16)((BH_AMERICA_GATE_CENTER_X - gate_offset) / 4);
    pos->y = BH_AMERICA_GATE_RENDER_Y;
    pos->z = BH_AMERICA_GATE_LEFT_RENDER_Z;
    scale->x = BH_AMERICA_GATE_SCALE_X;
    scale->y = BH_AMERICA_GATE_SCALE_YZ;
    scale->z = BH_AMERICA_GATE_SCALE_YZ;
    America_DrawGateHalf(pos, NULL, scale);

    pos->x = (s16)((BH_AMERICA_GATE_CENTER_X + gate_offset) / 4);
    pos->y = BH_AMERICA_GATE_RENDER_Y;
    pos->z = BH_AMERICA_GATE_RIGHT_RENDER_Z;
    rot->x = BH_AMERICA_GATE_FLIP_YAW;
    rot->y = 0;
    rot->z = 0;
    America_DrawGateHalf(pos, rot, scale);

    America_RegisterGateHitbox(BH_AMERICA_GATE_HITBOX_LEFT_ID, (s16)(BH_AMERICA_GATE_HITBOX_LEFT_X - gate_offset));
    America_RegisterGateHitbox(BH_AMERICA_GATE_HITBOX_RIGHT_ID, (s16)(BH_AMERICA_GATE_HITBOX_RIGHT_X + gate_offset));
}
