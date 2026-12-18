/* Comet era mission script dispatch, barrier force-field setup/rendering/collision, and crystal destruction timers. */
#include "game_api.h"
#include "eras/era_comet_core.h"

STATIC_ASSERT(sizeof(BhCometEffectPairSlot) == 0x1C, "BhCometEffectPairSlot must be 0x1C bytes");
STATIC_ASSERT(offsetof(BhCometEffectPairSlot, partner_idx) == 0x14, "partner_idx must be at offset 0x14");
STATIC_ASSERT(sizeof(BhCometBuildingSlot) == 0x18, "BhCometBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCometBarrierEntry) == 0x0C, "BhCometBarrierEntry must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhCometGfxCmd) == 8, "BhCometGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCometVtx) == 16, "BhCometVtx must be 16 bytes");

/* Converts a 32-bit guest virtual address stored in a global into a pointer without casts. */
static void *Comet_AddrToPtr(u32 addr) {
    BhCometAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 Comet_PtrToAddr(void *ptr) {
    BhCometAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument signature. */
static s32 Comet_TestWorldFlag(s32 high_word, s32 bit_index) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCometBitmaskTestFn test_fn = fn_raw;

    return test_fn(high_word, bit_index);
}

/* Invokes AlienHarvesters_035 with its cutscene callback, mode, and flag parameters. */
static void Comet_StartCutscene(BhCometCutsceneCallbackFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhCometStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook. */
static void Comet_RegisterOverlayTask(BhCometVoidFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhCometRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002. */
static void Comet_UnregisterOverlayTask(BhCometVoidFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhCometUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Registers a barrier collision hitbox via WeaponsAnd_084's 13-argument signature. */
static s32 Comet_RegisterBarrierHitbox(
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 half_x,
    s16 half_z
) {
    void *fn_raw = WeaponsAnd_084;
    BhCometRegisterHitboxFn register_fn = fn_raw;

    return register_fn(
        BH_COMET_BARRIER_HITBOX_KIND,
        hitbox_id,
        pos_x,
        pos_y,
        pos_z,
        0,
        0,
        0,
        half_x,
        BH_COMET_BARRIER_HITBOX_HALF_Y,
        half_z,
        NULL,
        NULL
    );
}

/* Appends an 8-byte display list command to the global display list cursor. */
static void Comet_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = Comet_AddrToPtr(gBhState_0023);
    BhCometGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhCometGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Appends one barrier force-field vertex to the dynamic vertex buffer. */
static void Comet_EmitBarrierVtx(s16 x, s16 y, s16 z, u8 red, u8 blue) {
    void *vtx_raw = Comet_AddrToPtr(gBhState_0040);
    BhCometVtx *vtx = vtx_raw;

    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->flag = 0U;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = red;
    vtx->g = BH_COMET_COLOR_GREEN;
    vtx->b = blue;
    vtx->a = BH_COMET_COLOR_ALPHA;
    gBhState_0040 += (u32)sizeof(BhCometVtx);
}

/* Starts a crystal-destruction countdown if the crystal's bitmask flag is not yet set. */
static void Comet_TriggerCrystalDestruction(s32 flag_bit, s32 stage_value) {
    if (Comet_TestWorldFlag(0, flag_bit) == 0) {
        gBhState_0027 = stage_value;
        World_ClearBitmaskPair(0, flag_bit);
        gCometData_0060 = BH_COMET_CRYSTAL_TIMER_TICKS;
        Comet_RegisterOverlayTask(Comet_Task_007);
    }
}

void Comet_DispatchScriptOp(s16 op_id, s32 op_arg) {
    if ((op_id >= 0) && (op_id < BH_COMET_OP_TABLE_COUNT)) {
        void *table_raw = &gCometData_0002;
        BhCometScriptOpFn *op_table = table_raw;

        (void)op_arg;
        op_table[op_id](op_id);
        return;
    }

    switch (op_id) {
    case BH_COMET_OP_START_BOSS_SEQUENCE:
        osSyncPrintf("hello there\n", op_id);
        Comet_StartCutscene(Comet_Task_028, BH_COMET_CUTSCENE_MODE_24, 0);
        return;
    case BH_COMET_OP_START_TASK_74:
        Comet_Task_074();
        return;
    case BH_COMET_OP_ADVANCE_OBJECTIVE:
        World_Routine_006();
        return;
    case BH_COMET_OP_UPDATE_OBJECTIVE:
        Comet_Task_029();
        return;
    default:
        osSyncPrintf("Unwritten Comet Function %d\n", op_id);
        return;
    }
}

s16 Comet_Task_001(s16 pos_x, s16 pos_y, s16 pos_z, s16 radius, s16 height) {
    s16 primary_idx = HudAnd_083(
        pos_x,
        pos_y,
        pos_z,
        (s16)(radius / 2),
        height,
        height,
        BH_COMET_PAIR_SPAWN_KIND,
        BH_COMET_PAIR_LAYER_PRIMARY
    );

    if (primary_idx != BH_COMET_PAIR_INVALID) {
        s16 secondary_height = (s16)((height / 3) * 2);
        s16 secondary_idx;

        HudAnd_084(primary_idx);
        secondary_idx = HudAnd_083(
            pos_x,
            pos_y,
            pos_z,
            radius,
            secondary_height,
            secondary_height,
            BH_COMET_PAIR_SPAWN_KIND,
            BH_COMET_PAIR_LAYER_SECONDARY
        );

        if (secondary_idx != BH_COMET_PAIR_INVALID) {
            void *slots_raw = &gArenaWork_0024;
            BhCometEffectPairSlot *slots = slots_raw;

            slots[primary_idx].partner_idx = secondary_idx;
            slots[secondary_idx].partner_idx = primary_idx;
            return primary_idx;
        }

        PlayerControl_076(primary_idx, BH_COMET_PAIR_CATEGORY, BH_COMET_PAIR_RELEASE_FLAG);
        return BH_COMET_PAIR_INVALID;
    }

    return primary_idx;
}

void Comet_Task_002(s16 slot_idx) {
    if (slot_idx != BH_COMET_PAIR_INVALID) {
        void *slots_raw = &gArenaWork_0024;
        const BhCometEffectPairSlot *slots = slots_raw;
        s16 partner_idx = slots[slot_idx].partner_idx;

        PlayerControl_078(slot_idx, BH_COMET_PAIR_CATEGORY, BH_COMET_PAIR_RELEASE_FLAG);
        PlayerControl_078(partner_idx, BH_COMET_PAIR_CATEGORY, BH_COMET_PAIR_RELEASE_FLAG);
    }
}

void Comet_Task_003(void) {
    static const BhCometPillarEffectDesc pillar_groups[BH_COMET_PILLAR_GROUP_COUNT] = {
        {
            BH_COMET_FLAG_PILLAR_NW,
            &gCometData_0054,
            BH_COMET_PILLAR_X_WEST,
            BH_COMET_PILLAR_PROBE_Z_NORTH,
            BH_COMET_PILLAR_Z_NORTH,
            { 0xC3, 0xCB, 0xD0, 0xC9, 0xCA }
        },
        {
            BH_COMET_FLAG_PILLAR_NE,
            &gCometData_0055,
            BH_COMET_PILLAR_X_EAST,
            BH_COMET_PILLAR_PROBE_Z_NORTH,
            BH_COMET_PILLAR_Z_NORTH,
            { 0xC4, 0xCE, 0xD1, 0xCC, 0xCD }
        },
        {
            BH_COMET_FLAG_PILLAR_SW,
            &gCometData_0056,
            BH_COMET_PILLAR_X_WEST,
            BH_COMET_PILLAR_PROBE_Z_SOUTH,
            BH_COMET_PILLAR_Z_SOUTH,
            { 0x43, 0x3F, 0x45, 0x4D, 0x44 }
        },
        {
            BH_COMET_FLAG_PILLAR_SE,
            &gCometData_0057,
            BH_COMET_PILLAR_X_EAST,
            BH_COMET_PILLAR_PROBE_Z_SOUTH,
            BH_COMET_PILLAR_Z_SOUTH,
            { 0x40, 0x47, 0x4E, 0x46, 0x48 }
        }
    };
    static const BhCometVehicleTriggerDesc single_triggers[BH_COMET_SINGLE_TRIGGER_COUNT] = {
        { BH_COMET_FLAG_CRYSTAL_0, 0xF6 },
        { BH_COMET_FLAG_CRYSTAL_1, 0x65 },
        { BH_COMET_FLAG_CRYSTAL_2, 0x5D },
        { BH_COMET_FLAG_CRYSTAL_3, 0xAF }
    };
    s32 i;
    s32 v;

    osSyncPrintf("create alien effects\n");

    for (i = 0; i < BH_COMET_PILLAR_GROUP_COUNT; i++) {
        const BhCometPillarEffectDesc *desc = &pillar_groups[i];

        if (Comet_TestWorldFlag(0, desc->flag_bit) == 0) {
            s16 pos_y = (s16)(PlayerControl_012(desc->pos_x, desc->probe_z) >> 8);

            *desc->effect_slot = Comet_Task_001(
                desc->pos_x,
                pos_y,
                desc->pos_z,
                BH_COMET_PILLAR_EFFECT_RADIUS,
                BH_COMET_PILLAR_EFFECT_HEIGHT
            );
        } else {
            *desc->effect_slot = -1;
            for (v = 0; v < BH_COMET_PILLAR_VEHICLE_COUNT; v++) {
                VehiclePhysics_156(desc->vehicle_ids[v]);
            }
        }
    }

    gCometData_0001 = 0;

    for (i = 0; i < BH_COMET_SINGLE_TRIGGER_COUNT; i++) {
        if (Comet_TestWorldFlag(0, single_triggers[i].flag_bit) != 0) {
            VehiclePhysics_156(single_triggers[i].vehicle_id);
        }
    }

    if (gBhState_0026 != 0) {
        void *bld_raw = &gBhState_0015;
        BhCometBuildingSlot *buildings = bld_raw;
        u8 bld_idx = WeaponsAnd_032();

        gArenaWork_0030 = Comet_PtrToAddr(&buildings[bld_idx]);
        buildings[bld_idx].pos_y = BH_COMET_BOSS_BUILDING_Y;
    }
}

void Comet_Task_004(s16 barrier_idx) {
    void *barriers_raw = &gCometData_0003;
    const BhCometBarrierEntry *barriers = barriers_raw;
    const BhCometBarrierEntry *barrier = &barriers[barrier_idx];
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;
    s16 length = barrier->length;
    s16 orientation = barrier->orientation;
    s16 half_neg_len = (s16)((-(s32)length) / 2);
    s16 step = (s16)(length / 4);
    s16 offset_x = 0;
    s16 offset_z = 0;
    u32 tick_mod10 = gBhState_0017 % BH_COMET_BARRIER_WAVE_HALF_PERIOD;
    u32 phase = (gBhState_0017 * BH_COMET_BARRIER_PHASE_TICK_STEP) & BH_COMET_BARRIER_PHASE_MASK;
    s16 wave_offset;
    s16 base_y = BH_COMET_BARRIER_BASE_Y;
    s16 row;

    pos->x = (s16)(barrier->pos_x / 4);
    pos->y = (s16)(barrier->pos_y / 4);
    pos->z = (s16)(barrier->pos_z / 4);
    scale->x = BH_COMET_BARRIER_SCALE;
    scale->y = BH_COMET_BARRIER_SCALE;
    scale->z = BH_COMET_BARRIER_SCALE;

    Render_Routine_003(&pos->x, NULL, &scale->x, Comet_AddrToPtr((u32)gBhState_0024));
    Comet_EmitGfxCmd(BH_COMET_GFX_MTX_MODEL_LOAD, (u32)gBhState_0024 & BH_COMET_PHYS_ADDR_MASK);
    gBhState_0024 += BH_COMET_MTX_SIZE_BYTES;

    if (orientation == 0) {
        offset_z = half_neg_len;
    } else {
        offset_x = half_neg_len;
    }

    if (tick_mod10 == (gBhState_0017 % BH_COMET_BARRIER_WAVE_FULL_PERIOD)) {
        wave_offset = (s16)tick_mod10;
    } else {
        wave_offset = (s16)(BH_COMET_BARRIER_WAVE_HALF_PERIOD - tick_mod10);
    }

    for (row = 0; row < BH_COMET_BARRIER_ROWS; row++) {
        s16 top_y = (s16)(base_y + wave_offset + BH_COMET_BARRIER_HALF_HEIGHT);
        s16 bot_y = (s16)((base_y - wave_offset) - BH_COMET_BARRIER_HALF_HEIGHT);
        s16 col;
        s16 tri_vtx;

        for (col = 0; col < BH_COMET_BARRIER_COLS; col++) {
            f64 red_val = BH_COMET_COLOR_BASE -
                (((f64)(f32)sins((u16)phase) / BH_COMET_TRIG_FIXED_SCALE) * BH_COMET_COLOR_AMPLITUDE);
            u8 red = (u8)(u32)red_val;
            f64 blue_val = (((f64)(f32)coss((u16)phase) / BH_COMET_TRIG_FIXED_SCALE) * BH_COMET_COLOR_AMPLITUDE) +
                BH_COMET_COLOR_BASE;
            u8 blue = (u8)(u32)blue_val;
            u32 spark_interval;

            phase = (phase + BH_COMET_BARRIER_PHASE_COL_STEP) & BH_COMET_BARRIER_PHASE_MASK;

            Comet_EmitBarrierVtx(offset_x, top_y, offset_z, red, blue);
            Comet_EmitBarrierVtx(offset_x, bot_y, offset_z, red, blue);

            if (orientation == 0) {
                offset_z = (s16)(offset_z + step);
            } else {
                offset_x = (s16)(offset_x + step);
            }

            spark_interval = (u32)((Core_Routine_037() % BH_COMET_SPARK_MOD_RAND) + BH_COMET_SPARK_MOD_BASE);
            if ((gBhState_0017 % spark_interval) == 0U) {
                HudAnd_011(
                    (s16)(barrier->pos_x + offset_x),
                    (s16)(barrier->pos_y + base_y),
                    (s16)(barrier->pos_z + offset_z),
                    0,
                    0x7F,
                    0,
                    0x28U,
                    0xFFU,
                    0x14U,
                    0x14U,
                    red,
                    BH_COMET_COLOR_GREEN,
                    blue
                );
            }
        }

        base_y = (s16)(base_y + BH_COMET_BARRIER_ROW_STEP_Y);
        if (orientation == 0) {
            offset_z = half_neg_len;
        } else {
            offset_x = half_neg_len;
        }

        Comet_EmitGfxCmd(
            BH_COMET_GFX_VTX_BARRIER_ROW,
            gBhState_0040 - (u32)(BH_COMET_BARRIER_VTX_PER_ROW * (u32)sizeof(BhCometVtx))
        );
        phase = (phase + BH_COMET_BARRIER_PHASE_ROW_STEP) & BH_COMET_BARRIER_PHASE_MASK;

        for (tri_vtx = 0; tri_vtx < BH_COMET_BARRIER_TRIS_LIMIT; tri_vtx += 2) {
            u32 base_idx = (u32)tri_vtx * 2U;
            u32 v0 = base_idx & 0xFFU;
            u32 v1 = (base_idx + 2U) & 0xFFU;
            u32 v2 = (base_idx + 4U) & 0xFFU;
            u32 v3 = (base_idx + 6U) & 0xFFU;

            Comet_EmitGfxCmd(BH_COMET_GFX_TRI1, (v0 << 16) | (v1 << 8) | v2);
            Comet_EmitGfxCmd(BH_COMET_GFX_TRI1, (v1 << 16) | (v2 << 8) | v3);
        }
    }
}

void Comet_Task_005(void) {
    void *barriers_raw = &gCometData_0003;
    const BhCometBarrierEntry *barriers = barriers_raw;
    s16 i;

    Comet_EmitGfxCmd(BH_COMET_GFX_PIPE_SYNC, 0U);
    Comet_EmitGfxCmd(BH_COMET_GFX_CLEAR_GEOM, BH_COMET_GFX_GEOM_CULL_BACK);

    for (i = 0; i < BH_COMET_BARRIER_COUNT; i++) {
        const BhCometBarrierEntry *barrier = &barriers[i];

        if ((barrier->active == 1U) &&
            (PlayerControl_022(barrier->pos_x, barrier->pos_z, BH_COMET_BARRIER_RENDER_RANGE, BH_COMET_BARRIER_RENDER_RANGE) != 0)) {
            Comet_Task_004(i);
        }
    }

    Comet_EmitGfxCmd(BH_COMET_GFX_SET_GEOM, BH_COMET_GFX_GEOM_CULL_BACK);
}

void Comet_Task_006(void) {
    void *barriers_raw = &gCometData_0003;
    BhCometBarrierEntry *barriers = barriers_raw;
    void *hitboxes_raw = &gCometData_0004;
    s32 *hitbox_ids = hitboxes_raw;
    void *player_raw = Comet_AddrToPtr(gBhState_0019);
    const BhCometPlayerPosView *player = player_raw;
    s16 i;

    for (i = 0; i < BH_COMET_BARRIER_COUNT; i++) {
        s32 flag_bit = (s32)i + BH_COMET_BARRIER_FLAG_OFFSET;

        barriers[i].active = (Comet_TestWorldFlag(0, flag_bit) != 0) ? 1U : 0U;

        if (barriers[i].active == 1U) {
            s16 pos_x = barriers[i].pos_x;
            s16 pos_z = barriers[i].pos_z;
            s32 dx = (s32)player->pos_x - (s32)pos_x;
            s32 dz = (s32)player->pos_z - (s32)pos_z;
            u16 hitbox_id = (u16)((s32)i + BH_COMET_BARRIER_HITBOX_ID_BASE);

            if (((dx * dx) + (dz * dz)) < BH_COMET_BARRIER_SFX_DIST_SQ) {
                WaveAnd_058(&barriers[i].pos_x, BH_COMET_BARRIER_SFX_ID, pos_x, barriers[i].pos_y, pos_z, 1.0f);
            }

            if (barriers[i].orientation == 0) {
                hitbox_ids[i] = Comet_RegisterBarrierHitbox(
                    hitbox_id,
                    barriers[i].pos_x,
                    barriers[i].pos_y,
                    barriers[i].pos_z,
                    BH_COMET_BARRIER_HITBOX_HALF_NEAR,
                    BH_COMET_BARRIER_HITBOX_HALF_FAR
                );
            } else {
                hitbox_ids[i] = Comet_RegisterBarrierHitbox(
                    hitbox_id,
                    barriers[i].pos_x,
                    barriers[i].pos_y,
                    barriers[i].pos_z,
                    BH_COMET_BARRIER_HITBOX_HALF_FAR,
                    BH_COMET_BARRIER_HITBOX_HALF_NEAR
                );
            }
        } else {
            WeaponsAnd_085((s16)hitbox_ids[i]);
        }
    }
}

void Comet_Task_007(void) {
    gCometData_0060 -= 1;
    if (gCometData_0060 < 0) {
        Comms_Routine_027(BH_COMET_COMM_MSG_CRYSTAL_DOWN);
        Comet_UnregisterOverlayTask(Comet_Task_007);
    }
}

void Comet_Task_008(void) {
    Comet_TriggerCrystalDestruction(BH_COMET_FLAG_CRYSTAL_0, BH_COMET_CRYSTAL_STAGE_1);
}

void Comet_Task_009(void) {
    Comet_TriggerCrystalDestruction(BH_COMET_FLAG_CRYSTAL_1, BH_COMET_CRYSTAL_STAGE_2);
}

void Comet_Task_010(void) {
    Comet_TriggerCrystalDestruction(BH_COMET_FLAG_CRYSTAL_2, BH_COMET_CRYSTAL_STAGE_3);
}

void Comet_Task_011(void) {
    Comet_TriggerCrystalDestruction(BH_COMET_FLAG_CRYSTAL_3, BH_COMET_CRYSTAL_STAGE_4);
}
