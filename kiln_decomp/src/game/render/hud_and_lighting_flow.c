/* Timed group effect spawners and per-tick callbacks for rings, trails, lightning arcs, and player sparkles. */
#include "game_api.h"
#include "render/hud_and_lighting_flow.h"

STATIC_ASSERT(sizeof(BhHudFlowPayload) == 0x14, "BhHudFlowPayload must be 20 bytes");
STATIC_ASSERT(sizeof(BhHudFlowUnit) == 0x1C, "BhHudFlowUnit must be 28 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *HudFlow_AddrToPtr(u32 addr) {
    BhHudFlowAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the base pointer to the 0x1C-byte shared effect unit pool at gArenaWork_0024. */
static BhHudFlowUnit *HudFlow_GetUnits(void) {
    void *raw = &gArenaWork_0024;

    return raw;
}

/* Invokes HudAnd_134 with its full group-effect creation signature through the union bridge. */
static s16 HudFlow_CreateGroupEffect(
    void (*callback)(s16, s16),
    s16 duration,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z
) {
    BhHudFlowFnBridge bridge;

    bridge.void_fn = HudAnd_134;
    return bridge.create_group_fn(callback, duration, pos_x, pos_y, pos_z);
}

/* Spawns a timed ring-and-glow group effect driven by HudAnd_144 at the given world position. */
s16 HudAnd_145(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 group_id = HudFlow_CreateGroupEffect(HudAnd_144, BH_HLF_DURATION_RING, pos_x, pos_y, pos_z);
    s16 ring_handle;
    s16 glow_handle;

    if (group_id == BH_HLF_UNIT_INVALID) {
        return group_id;
    }

    ring_handle = HudAnd_128(gRspSegment_0130, pos_x, pos_y, pos_z, 0, 0, 0, BH_HLF_DURATION_RING);
    if (ring_handle == BH_HLF_UNIT_INVALID) {
        HudAnd_139(group_id);
        return BH_HLF_UNIT_INVALID;
    }
    HudAnd_135(group_id, BH_HLF_SLOT_RING_HANDLE, ring_handle);

    glow_handle = HudAnd_073(
        pos_x,
        pos_y,
        pos_z,
        BH_HLF_RING_GLOW_RADIUS,
        BH_HLF_RING_GLOW_R,
        BH_HLF_RING_GLOW_G,
        BH_HLF_RING_GLOW_B);
    if (glow_handle == BH_HLF_UNIT_INVALID) {
        HudAnd_139(group_id);
        HudAnd_132(ring_handle);
        return BH_HLF_UNIT_INVALID;
    }
    HudAnd_135(group_id, BH_HLF_SLOT_GLOW_HANDLE, glow_handle);

    return group_id;
}

/* Per-tick group callback that emits a trail segment from the previous point to the current position. */
void HudAnd_146(s16 ctrl_idx, s16 data_idx) {
    BhHudFlowUnit *units = HudFlow_GetUnits();
    BhHudFlowCtrlPayload *ctrl = &units[ctrl_idx].payload.ctrl;
    BhHudFlowTrailPayload *trail = &units[data_idx].payload.trail;

    DestructiblesAnd_074(
        ctrl->pos_x,
        ctrl->pos_y,
        ctrl->pos_z,
        trail->prev_x,
        trail->prev_y,
        trail->prev_z,
        trail->style);

    trail->prev_x = ctrl->pos_x;
    trail->prev_y = ctrl->pos_y;
    trail->prev_z = ctrl->pos_z;
}

/* Spawns an indefinite position-trail group effect driven by HudAnd_146 with the given style. */
s16 HudAnd_147(s16 pos_x, s16 pos_y, s16 pos_z, u8 style) {
    s16 group_id = HudFlow_CreateGroupEffect(HudAnd_146, BH_HLF_DURATION_INDEFINITE, pos_x, pos_y, pos_z);

    if (group_id != BH_HLF_UNIT_INVALID) {
        HudAnd_135(group_id, BH_HLF_SLOT_POS_X, pos_x);
        HudAnd_135(group_id, BH_HLF_SLOT_POS_Y, pos_y);
        HudAnd_135(group_id, BH_HLF_SLOT_POS_Z, pos_z);
        HudAnd_136(group_id, style);
    }

    return group_id;
}

/* Per-tick group callback that fires a 400-unit lightning bolt along the controller's movement delta. */
void HudAnd_148(s16 ctrl_idx, s16 data_idx) {
    BhHudFlowUnit *units = HudFlow_GetUnits();
    BhHudFlowCtrlPayload *ctrl = &units[ctrl_idx].payload.ctrl;
    BhHudFlowArcPayload *arc = &units[data_idx].payload.arc;
    Vec3f dir;

    dir.x = (f32)(ctrl->pos_x - arc->prev_x);
    dir.y = (f32)(ctrl->pos_y - arc->prev_y);
    dir.z = (f32)(ctrl->pos_z - arc->prev_z);

    if ((dir.x != 0.0f) || (dir.y != 0.0f) || (dir.z != 0.0f)) {
        s16 start_x;
        s16 start_y;
        s16 start_z;
        u8 fx_id;

        PlayerControl_059(&dir.x, &dir.x);

        start_x = ctrl->pos_x;
        start_y = ctrl->pos_y;
        start_z = ctrl->pos_z;

        fx_id = HudAnd_078(
            start_x,
            start_y,
            start_z,
            (s16)(s32)((f64)start_x + (BH_HLF_ARC_RAY_LENGTH * (f64)dir.x)),
            (s16)(s32)((f64)start_y + (BH_HLF_ARC_RAY_LENGTH * (f64)dir.y)),
            (s16)(s32)((f64)start_z + (BH_HLF_ARC_RAY_LENGTH * (f64)dir.z)),
            BH_HLF_ARC_SEG_PARAM);

        if ((s16)fx_id != BH_HLF_FX_SLOT_NONE) {
            HudAnd_079((s32)((u32)fx_id & BH_HLF_BYTE_MASK), arc->bolt_passes);
        }

        arc->prev_x = ctrl->pos_x;
        arc->prev_y = ctrl->pos_y;
        arc->prev_z = ctrl->pos_z;
    }
}

/* Spawns an indefinite lightning-arc group effect driven by HudAnd_148 with the given bolt pass count. */
s16 HudAnd_149(s16 pos_x, s16 pos_y, s16 pos_z, s16 bolt_passes) {
    s16 group_id = HudFlow_CreateGroupEffect(HudAnd_148, BH_HLF_DURATION_INDEFINITE, pos_x, pos_y, pos_z);

    if (group_id != BH_HLF_UNIT_INVALID) {
        HudAnd_135(group_id, BH_HLF_SLOT_POS_X, pos_x);
        HudAnd_135(group_id, BH_HLF_SLOT_POS_Y, pos_y);
        HudAnd_135(group_id, BH_HLF_SLOT_POS_Z, pos_z);
        HudAnd_135(group_id, BH_HLF_SLOT_BOLT_PASSES, bolt_passes);
        HudAnd_135(group_id, BH_HLF_SLOT_ARC_LINK, BH_HLF_UNIT_INVALID);
    }

    return group_id;
}

/* Per-tick group callback that tracks a player sparkle sprite and emits periodic spark bursts. */
void HudAnd_150(s16 ctrl_idx, s16 data_idx) {
    BhHudFlowUnit *units = HudFlow_GetUnits();
    BhHudFlowCtrlPayload *ctrl = &units[ctrl_idx].payload.ctrl;
    BhHudFlowSparklePayload *sparkle = &units[data_idx].payload.sparkle;
    void *player_raw = HudFlow_AddrToPtr(gBhState_0019);
    const BhHudFlowEntityPos *player = player_raw;
    s16 timer = ctrl->timer;

    if (sparkle->sprite_slot != BH_HLF_FX_SLOT_NONE) {
        u8 sprite_id = (u8)((u32)(s32)sparkle->sprite_slot & BH_HLF_BYTE_MASK);

        DestructiblesAnd_016(
            sprite_id,
            player->pos_x,
            (s16)(player->pos_y + BH_HLF_SPARKLE_Y_OFFSET),
            player->pos_z);
        DestructiblesAnd_018(
            sprite_id,
            ((s32)timer * BH_HLF_SPARKLE_RATE_MUL) & (s32)BH_HLF_BYTE_MASK);
    }

    if ((timer % BH_HLF_SPARK_MOD_INTERVAL) == 0) {
        if (timer < BH_HLF_SPARK_PHASE_THRESH) {
            HudAnd_011(
                player->pos_x,
                (s16)(player->pos_y + BH_HLF_SPARK_Y_OFFSET),
                player->pos_z,
                BH_HLF_SPARK_DIR_X,
                BH_HLF_SPARK_DIR_Y,
                BH_HLF_SPARK_DIR_Z,
                BH_HLF_SPARK_EARLY_LIFE,
                BH_HLF_SPARK_EARLY_ALPHA,
                BH_HLF_SPARK_EARLY_PARAM8,
                BH_HLF_SPARK_EARLY_COUNT,
                BH_HLF_SPARK_COLOR_R,
                BH_HLF_SPARK_COLOR_G,
                BH_HLF_SPARK_COLOR_B);
            return;
        }

        HudAnd_011(
            player->pos_x,
            (s16)(player->pos_y + BH_HLF_SPARK_Y_OFFSET),
            player->pos_z,
            BH_HLF_SPARK_DIR_X,
            BH_HLF_SPARK_DIR_Y,
            BH_HLF_SPARK_DIR_Z,
            BH_HLF_SPARK_LATE_LIFE,
            BH_HLF_SPARK_LATE_ALPHA,
            BH_HLF_SPARK_LATE_PARAM8,
            BH_HLF_SPARK_LATE_COUNT,
            BH_HLF_SPARK_COLOR_R,
            BH_HLF_SPARK_COLOR_G,
            BH_HLF_SPARK_COLOR_B);
    }
}
