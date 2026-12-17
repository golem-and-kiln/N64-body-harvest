/* Vehicle and harvester sub-part render transform callbacks that apply dynamic offsets, jitter, scale, and terrain slope tilt before issuing Render_Routine_003. */
#include "game_api.h"
#include "ai/alien_harvesters_flow.h"

STATIC_ASSERT(sizeof(BhHarvesterFlowModelPart) == 0x10, "BhHarvesterFlowModelPart must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhHarvesterFlowPlayerSlot) == 0x5C, "BhHarvesterFlowPlayerSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhHarvesterFlowVehicleType) == 0x70, "BhHarvesterFlowVehicleType must be 0x70 bytes");

static void *BhFlow_AddrToPtr(u32 addr) {
    BhHarvesterFlowAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

void AlienHarvesters_145(s32 part_idx) {
    void *parts_raw = &gGameData_0269;
    BhHarvesterFlowModelPart *parts = parts_raw;
    BhHarvesterFlowModelPart *part = &parts[part_idx];
    void *pos_raw = &gBhState_0020;
    Vec3s *pos = pos_raw;

    pos->x = part->pos_x;
    pos->y = part->pos_y;
    pos->z = (s16)(part->pos_z - (gArenaWork_0570 * BH_HARVESTER_FLOW_Z_OFFSET_MULT));
    Render_Routine_003(&pos->x, NULL, NULL, BhFlow_AddrToPtr((u32)gBhState_0024));
}

void AlienHarvesters_146(s32 part_idx) {
    void *parts_raw = &gGameData_0269;
    BhHarvesterFlowModelPart *parts = parts_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;

    rot->x = 0;
    rot->y = (s16)Core_Routine_037();
    rot->z = 0;
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, BhFlow_AddrToPtr((u32)gBhState_0024));
}

void AlienHarvesters_147(u8 part_idx) {
    void *parts_raw = &gGameData_0269;
    BhHarvesterFlowModelPart *parts = parts_raw;
    void *scale_raw = &gBhState_0022;
    Vec3s *scale = scale_raw;

    scale->x = BH_HARVESTER_FLOW_SCALE_UNIFORM_37;
    scale->y = BH_HARVESTER_FLOW_SCALE_UNIFORM_37;
    scale->z = BH_HARVESTER_FLOW_SCALE_UNIFORM_37;
    Render_Routine_003(&parts[part_idx].pos_x, NULL, &scale->x, BhFlow_AddrToPtr((u32)gBhState_0024));
}

void AlienHarvesters_148(s32 part_idx) {
    void *parts_raw = &gGameData_0269;
    BhHarvesterFlowModelPart *parts = parts_raw;
    void *player_raw = BhFlow_AddrToPtr(gBhState_0019);
    BhHarvesterFlowPlayerSlot *player = player_raw;
    void *types_raw = &gArenaWork_0017;
    BhHarvesterFlowVehicleType *vehicle_types = types_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    BhHarvesterFlowSlopeBridge slope_bridge;
    s16 lateral_slope;
    s16 long_slope;

    if ((player->flags_20 & BH_HARVESTER_FLOW_FLAG_SKIP_TILT) != 0U) {
        Render_Routine_003(&parts[part_idx].pos_x, NULL, NULL, BhFlow_AddrToPtr((u32)gBhState_0024));
        return;
    }

    slope_bridge.void_fn = AlienHarvesters_090;
    rot->x = 0;

    lateral_slope = slope_bridge.query_fn(
        &player->pos_x,
        (s16)(player->yaw + BH_HARVESTER_FLOW_ANGLE_90),
        (s32)vehicle_types[player->type_id].slope_span_x
    );
    rot->y = (s16)(lateral_slope + player->roll_offset_08);

    long_slope = slope_bridge.query_fn(
        &player->pos_x,
        player->yaw,
        (s32)vehicle_types[player->type_id].slope_span_z
    );
    rot->z = (s16)(long_slope - player->pitch_offset_0A);

    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, BhFlow_AddrToPtr((u32)gBhState_0024));
}

void AlienHarvesters_149(u8 part_idx) {
    void *parts_raw = &gGameData_0269;
    BhHarvesterFlowModelPart *parts = parts_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;

    rot->x = 0;
    rot->y = 0;
    rot->z = gArenaWork_0571;
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, BhFlow_AddrToPtr((u32)gBhState_0024));
}

void AlienHarvesters_150(s32 part_idx) {
    void *parts_raw = &gGameData_0269;
    BhHarvesterFlowModelPart *parts = parts_raw;
    void *player_raw = BhFlow_AddrToPtr(gBhState_0019);
    BhHarvesterFlowPlayerSlot *player = player_raw;
    void *rot_raw = &gBhState_0021;
    Vec3s *rot = rot_raw;
    s32 pitch_dir = BH_HARVESTER_FLOW_WHEEL_PITCH_STEP;

    if (player->steer_input_12 > 0) {
        pitch_dir = -BH_HARVESTER_FLOW_WHEEL_PITCH_STEP;
    }

    rot->y = 0;
    rot->x = (s16)(pitch_dir * player->wheel_spin_22);
    rot->z = gArenaWork_0571;
    Render_Routine_003(&parts[part_idx].pos_x, rot, NULL, BhFlow_AddrToPtr((u32)gBhState_0024));
}
