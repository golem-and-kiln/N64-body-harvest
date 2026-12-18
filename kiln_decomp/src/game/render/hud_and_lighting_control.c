/* Display-list model rendering and callback-driven group effect management (bursts and ring controllers). */
#include "game_api.h"
#include "render/hud_and_lighting_control.h"

STATIC_ASSERT(sizeof(BhCtrlGfxCmd) == 0x08, "BhCtrlGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCtrlVec3s) == 0x06, "BhCtrlVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhCtrlModelHeadPayload) == 0x14, "BhCtrlModelHeadPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhCtrlModelTailPayload) == 0x14, "BhCtrlModelTailPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhCtrlGroupHeadPayload) == 0x14, "BhCtrlGroupHeadPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhCtrlGroupTailPayload) == 0x14, "BhCtrlGroupTailPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhCtrlUnitPayload) == 0x14, "BhCtrlUnitPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhCtrlUnit) == 0x1C, "BhCtrlUnit must be 28 bytes");
STATIC_ASSERT(sizeof(BhCtrlVehicleSlot) == 0x5C, "BhCtrlVehicleSlot must be 92 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhCtrl_AddrToPtr(u32 addr) {
    BhCtrlAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without pointer casts. */
static u32 BhCtrl_PtrToAddr(void *ptr) {
    BhCtrlAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Converts a group update callback pointer into a 32-bit guest address without pointer casts. */
static u32 BhCtrl_CallbackToAddr(BhCtrlGroupUpdateFn fn) {
    BhCtrlAddrConv conv = { 0 };

    conv.update_fn = fn;
    return (u32)conv.addr;
}

/* Returns the base pointer to the shared 0x1C-byte effect unit pool at gArenaWork_0024. */
static BhCtrlUnit *BhCtrl_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Returns the base pointer to the 0x5C-byte dynamic vehicle slot table at gBhState_0011. */
static BhCtrlVehicleSlot *BhCtrl_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Appends one 64-bit RSP/RDP display list command pair into gBhState_0023. */
static void BhCtrl_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhCtrl_AddrToPtr(gBhState_0023);
    BhCtrlGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhCtrlGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Allocates and initializes a 2-unit callback-driven group effect in permanent slot 0x15. */
static s16 BhCtrl_CreateGroupEffect(
    BhCtrlGroupUpdateFn callback,
    s16 duration,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z
) {
    s16 unit_idx;

    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    osSyncPrintf("Create group effect\n");
    unit_idx = PlayerControl_075((u8)BH_CTRL_PERM_SLOT_GROUP, BH_CTRL_POOL_PERMANENT);
    if (unit_idx != BH_CTRL_UNIT_INVALID) {
        BhCtrlUnit *units = BhCtrl_GetUnits();
        BhCtrlUnit *head = &units[unit_idx];

        head->data.group_head.callback_addr = BhCtrl_CallbackToAddr(callback);
        head->data.group_head.timer = duration;
        head->data.group_head.pos_x = pos_x;
        head->data.group_head.pos_y = pos_y;
        head->data.group_head.pos_z = pos_z;
    }
    return unit_idx;
}

/* Renders all active display-list model effects linked in permanent slot 0x14. */
void HudAnd_133(void) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    s16 cur_idx = gArenaWork_0395;

    if ((cur_idx == BH_CTRL_UNIT_LIST_EMPTY) || (cur_idx == BH_CTRL_UNIT_LIST_TAIL)) {
        return;
    }

    BhCtrl_EmitGfxCmd(BH_CTRL_GFX_DL, BhCtrl_PtrToAddr(&gBhConst_0183));
    BhCtrl_EmitGfxCmd(BH_CTRL_GFX_DL, BhCtrl_PtrToAddr(&gBhConst_0181));
    BhCtrl_EmitGfxCmd(BH_CTRL_GFX_SETCOMBINE_W0, BH_CTRL_GFX_SETCOMBINE_W1);
    BhCtrl_EmitGfxCmd(BH_CTRL_GFX_SETOTHERMODE_L, BH_CTRL_GFX_SETOTHERMODE_L_W1);
    BhCtrl_EmitGfxCmd(BH_CTRL_GFX_SET_GEOMMODE, BH_CTRL_GFX_GEOMMODE_W1);

    while ((cur_idx != BH_CTRL_UNIT_LIST_EMPTY) && (cur_idx != BH_CTRL_UNIT_LIST_TAIL)) {
        BhCtrlUnit *head = &units[cur_idx];
        BhCtrlUnit *tail = &units[head->next_idx];

        if (PlayerControl_021(
                tail->data.model_tail.pos.x,
                tail->data.model_tail.pos.z,
                BH_CTRL_MODEL_VIS_RADIUS,
                (s16)(s32)(gBhConstFlt_0062 * BH_CTRL_WORLD_SCALE),
                (s16)(s32)(gBhConstFlt_0064 * BH_CTRL_WORLD_SCALE),
                BH_CTRL_CAM_YAW_OFFSET - (s32)gBhState_0416) != 0) {
            Render_Routine_003(
                &tail->data.model_tail.pos.x,
                &tail->data.model_tail.rot,
                NULL,
                BhCtrl_AddrToPtr((u32)gBhState_0024));
            BhCtrl_EmitGfxCmd(BH_CTRL_GFX_MTX_PUSH, (u32)gBhState_0024 & BH_CTRL_K0_PHYS_MASK);
            gBhState_0024 += BH_CTRL_MTX_STRIDE;
            BhCtrl_EmitGfxCmd(BH_CTRL_GFX_DL, head->data.model_head.dl_addr);
            BhCtrl_EmitGfxCmd(BH_CTRL_GFX_POPMTX, 0U);
        }

        cur_idx = tail->next_idx;
    }
}

/* Matches void(void) signature in bh_prototypes.h; binary callers pass (callback, duration, pos_x, pos_y, pos_z) and read s16 unit index in $v0. */
void HudAnd_134(void) {
    (void)BhCtrl_CreateGroupEffect(NULL, 0, 0, 0, 0);
}

/* Stores a signed 16-bit parameter in the tail unit of a group effect. */
void HudAnd_135(s16 unit_idx, s32 param_idx, s16 value) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    BhCtrlUnit *tail = &units[units[unit_idx].next_idx];

    tail->data.group_tail.params[param_idx] = value;
}

/* Stores an unsigned auxiliary byte in the tail unit of a group effect. */
void HudAnd_136(s16 unit_idx, u8 value) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    BhCtrlUnit *tail = &units[units[unit_idx].next_idx];

    tail->data.group_tail.aux_flag = value;
}

/* Updates the world position stored in the head unit of a group effect. */
void HudAnd_137(s16 pos_x, s16 pos_y, s16 pos_z, s16 unit_idx) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    BhCtrlUnit *head = &units[unit_idx];

    head->data.group_head.pos_x = pos_x;
    head->data.group_head.pos_y = pos_y;
    head->data.group_head.pos_z = pos_z;
}

/* Steps all active group effects, invoking each callback and freeing expired pairs. */
void HudAnd_138(void) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    s16 cur_idx = gArenaWork_0396;

    if ((cur_idx == BH_CTRL_UNIT_LIST_TAIL) || (cur_idx == BH_CTRL_UNIT_LIST_EMPTY)) {
        PlayerControl_068((u8)BH_CTRL_PERM_SLOT_GROUP, BH_CTRL_POOL_PERMANENT);
        return;
    }

    while ((cur_idx != BH_CTRL_UNIT_LIST_TAIL) && (cur_idx != BH_CTRL_UNIT_LIST_EMPTY)) {
        BhCtrlUnit *head = &units[cur_idx];
        s16 tail_idx = head->next_idx;
        s16 next_group_idx = units[tail_idx].next_idx;
        BhCtrlAddrConv cb_conv = { 0 };

        cb_conv.addr = (uintptr_t)head->data.group_head.callback_addr;
        cb_conv.update_fn(cur_idx, tail_idx);

        if (head->data.group_head.timer != 0) {
            head->data.group_head.timer = (s16)(head->data.group_head.timer - 1);
        } else {
            PlayerControl_078(cur_idx, (s8)BH_CTRL_PERM_SLOT_GROUP, BH_CTRL_POOL_PERMANENT);
        }

        cur_idx = next_group_idx;
    }
}

/* Frees a group effect unit pair if its handle is valid. */
void HudAnd_139(s16 unit_idx) {
    if (unit_idx != BH_CTRL_UNIT_INVALID) {
        PlayerControl_078(unit_idx, (s8)BH_CTRL_PERM_SLOT_GROUP, BH_CTRL_POOL_PERMANENT);
    }
}

/* Per-tick callback for a stationary rising green flame/smoke burst and wave pulse. */
void HudAnd_140(s16 head_idx, s16 tail_idx) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    BhCtrlUnit *head = &units[head_idx];

    (void)tail_idx;
    if ((head->data.group_head.timer & 1) != 0) {
        u16 arc_angle = (u16)((BH_CTRL_CAM_YAW_OFFSET -
                               ((s32)(u16)head->data.group_head.timer << BH_CTRL_BURST_ARC_SHIFT)) &
                              (s32)BH_CTRL_HALFWORD_MASK);
        s16 arc_y = (s16)(s32)((((f64)(f32)sins(arc_angle) / BH_CTRL_TRIG_SCALE) * BH_CTRL_BURST_ARC_HEIGHT) +
                               (f64)head->data.group_head.pos_y);
        s32 puff_id = DestructiblesAnd_031(
            head->data.group_head.pos_x,
            arc_y,
            head->data.group_head.pos_z,
            BH_CTRL_BURST_PUFF_SCALE,
            (s8)(BH_CTRL_BURST_PUFF_LIFE_BASE - head->data.group_head.timer));
        s32 color_g = ((Core_Routine_037() % BH_CTRL_BURST_PUFF_G_MOD) + BH_CTRL_BURST_PUFF_G_BASE) &
                      (s32)BH_CTRL_BYTE_MASK;

        DestructiblesAnd_017((u8)puff_id, (s32)BH_CTRL_BYTE_MASK, color_g, 0);
        WaveAnd_046(
            head->data.group_head.pos_x,
            head->data.group_head.pos_y,
            head->data.group_head.pos_z,
            (f32)(head->data.group_head.timer >> 1));
    }
}

/* Spawns a stationary rising burst group effect at a world position. */
void HudAnd_141(s16 pos_x, s16 pos_y, s16 pos_z) {
    if (BhCtrl_CreateGroupEffect(HudAnd_140, BH_CTRL_BURST_DURATION, pos_x, pos_y, pos_z) != BH_CTRL_UNIT_INVALID) {
        Audio_Routine_059(BH_CTRL_SFX_BURST);
    }
}

/* Per-tick callback for a vehicle-tracked rising magenta smoke burst and wave pulse. */
void HudAnd_142(s16 head_idx, s16 tail_idx) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    BhCtrlVehicleSlot *vehicles = BhCtrl_GetVehicles();
    BhCtrlUnit *head = &units[head_idx];
    BhCtrlUnit *tail = &units[tail_idx];
    BhCtrlVehicleSlot *veh = &vehicles[tail->data.group_tail.params[BH_CTRL_SLOT_VEHICLE_IDX]];

    head->data.group_head.pos_y = (s16)(veh->pos_y + BH_CTRL_VEH_BURST_Y_OFFSET);
    head->data.group_head.pos_x = veh->pos_x;
    head->data.group_head.pos_z = veh->pos_z;

    if ((head->data.group_head.timer % BH_CTRL_VEH_BURST_INTERVAL) == 0) {
        s32 puff_id = DestructiblesAnd_031(
            head->data.group_head.pos_x,
            head->data.group_head.pos_y,
            head->data.group_head.pos_z,
            BH_CTRL_VEH_BURST_PUFF_SCALE,
            (s8)(BH_CTRL_BURST_PUFF_LIFE_BASE - head->data.group_head.timer));
        s32 color_r = ((Core_Routine_037() & BH_CTRL_VEH_BURST_R_MASK) + BH_CTRL_VEH_BURST_R_BASE) &
                      (s32)BH_CTRL_BYTE_MASK;

        DestructiblesAnd_017((u8)puff_id, color_r, 0, (s32)BH_CTRL_BYTE_MASK);
        WaveAnd_046(
            head->data.group_head.pos_x,
            head->data.group_head.pos_y,
            head->data.group_head.pos_z,
            (f32)(head->data.group_head.timer >> 1));
    }
}

/* Spawns a burst group effect bound to a dynamic vehicle slot index. */
void HudAnd_143(s32 veh_idx) {
    BhCtrlVehicleSlot *vehicles = BhCtrl_GetVehicles();
    BhCtrlVehicleSlot *veh = &vehicles[veh_idx];
    s16 group_idx = BhCtrl_CreateGroupEffect(
        HudAnd_142,
        BH_CTRL_BURST_DURATION,
        veh->pos_x,
        veh->pos_y,
        veh->pos_z);

    if (group_idx != BH_CTRL_UNIT_INVALID) {
        Audio_Routine_059(BH_CTRL_SFX_BURST);
        HudAnd_135(group_idx, BH_CTRL_SLOT_VEHICLE_IDX, (s16)veh_idx);
    }
}

/* Per-tick callback coordinating a spinning ring model, pulsing glow corona, and final blast damage. */
void HudAnd_144(s16 head_idx, s16 tail_idx) {
    BhCtrlUnit *units = BhCtrl_GetUnits();
    BhCtrlUnit *head = &units[head_idx];
    BhCtrlUnit *tail = &units[tail_idx];
    s16 model_handle = tail->data.group_tail.params[BH_CTRL_SLOT_MODEL_HANDLE];
    s16 glow_handle;

    if (model_handle != BH_CTRL_UNIT_INVALID) {
        s16 spin_yaw = (s16)((u32)(u16)head->data.group_head.timer << BH_CTRL_RING_SPIN_SHIFT);

        HudAnd_131(model_handle, spin_yaw, 0, 0);
        HudAnd_130(
            model_handle,
            head->data.group_head.pos_x,
            head->data.group_head.pos_y,
            head->data.group_head.pos_z);
    }

    glow_handle = tail->data.group_tail.params[BH_CTRL_SLOT_GLOW_HANDLE];
    if (glow_handle != BH_CTRL_UNIT_INVALID) {
        u16 pulse_angle = (u16)(((u32)(u16)head->data.group_head.timer << BH_CTRL_RING_GLOW_PULSE_SHIFT) &
                                BH_CTRL_HALFWORD_MASK);
        f64 glow_scale = (((f64)(f32)sins(pulse_angle) / BH_CTRL_TRIG_SCALE) * BH_CTRL_RING_GLOW_AMP) +
                         BH_CTRL_RING_GLOW_BASE;

        HudAnd_074(
            glow_handle,
            head->data.group_head.pos_x,
            (s16)(head->data.group_head.pos_y + BH_CTRL_RING_GLOW_Y_OFFSET),
            head->data.group_head.pos_z);
        HudAnd_075(glow_handle, (s32)(u16)glow_scale);
    }

    if (head->data.group_head.timer == BH_CTRL_RING_GLOW_DETACH_TICK) {
        HudAnd_076(tail->data.group_tail.params[BH_CTRL_SLOT_GLOW_HANDLE]);
        tail->data.group_tail.params[BH_CTRL_SLOT_GLOW_HANDLE] = BH_CTRL_UNIT_INVALID;
    }

    if (head->data.group_head.timer == BH_CTRL_RING_BURST_TICK) {
        DestructiblesAnd_039(
            head->data.group_head.pos_x,
            head->data.group_head.pos_y,
            head->data.group_head.pos_z,
            BH_CTRL_RING_BLAST_RADIUS,
            BH_CTRL_RING_BLAST_KIND);
        WeaponsAnd_054(
            head->data.group_head.pos_x,
            head->data.group_head.pos_y,
            head->data.group_head.pos_z,
            BH_CTRL_RING_DAMAGE_RANGE,
            BH_CTRL_RING_DAMAGE_AMOUNT,
            NULL);
    }
}
