/* Energy gate rendering, collapsible bridge state, pendulum hazards, directional damage scaling, and projectile spawning. */
#include "game_api.h"
#include "player/weapons_and_projectiles_state.h"

STATIC_ASSERT(sizeof(BhWaStateGfxCmd) == 8, "BhWaStateGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWaStateVec3s) == 6, "BhWaStateVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhWaStateColorRgb) == 3, "BhWaStateColorRgb must be 3 bytes");
STATIC_ASSERT(sizeof(BhWaStateBuilding) == 0x18, "BhWaStateBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWaStateVehicleSpec) == 0x70, "BhWaStateVehicleSpec must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWaStateWeaponSpec) == 0x18, "BhWaStateWeaponSpec must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhWaStateProjectile) == 0x30, "BhWaStateProjectile must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhWaStateTrail) == 0x24, "BhWaStateTrail must be 0x24 bytes");

/* Converts a 32-bit guest virtual address or integer handle into a generic pointer without plain casts. */
static void *WeaponsAnd_StateAddrToPtr(u32 addr) {
    BhWaStateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest/segment address without plain casts. */
static u32 WeaponsAnd_StatePtrToAddr(const void *ptr) {
    BhWaStateAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Extracts a signed 16-bit integer passed in an s16* parameter slot in bh_prototypes.h. */
static s16 WeaponsAnd_PtrArgToS16(const s16 *ptr_arg) {
    BhWaStateAddrConv conv = { 0 };

    conv.const_ptr = ptr_arg;
    return (s16)(u16)conv.addr;
}

/* Appends an 8-byte F3DEX display list command to gBhState_0023. */
static void WeaponsAnd_EmitStateGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = WeaponsAnd_StateAddrToPtr(gBhState_0023);
    BhWaStateGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWaStateGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Builds a model matrix via Render_Routine_003, emits a matrix command, and advances gBhState_0024. */
static void WeaponsAnd_PushStateMatrix(
    BhWaStateVec3s *pos,
    BhWaStateVec3s *rot,
    BhWaStateVec3s *scale,
    u32 mtx_cmd_word0
) {
    void *pos_raw = pos;
    s16 *pos_ptr = pos_raw;
    void *rot_raw = rot;
    void *scale_raw = scale;
    s16 *scale_ptr = scale_raw;
    void *mtx_raw = WeaponsAnd_StateAddrToPtr((u32)gBhState_0024);
    s32 *mtx_ptr = mtx_raw;

    Render_Routine_003(pos_ptr, rot_raw, scale_ptr, mtx_ptr);
    WeaponsAnd_EmitStateGfxCmd(mtx_cmd_word0, (u32)gBhState_0024 & BH_WA_STATE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_WA_STATE_MTX_SIZE_BYTES;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument binary ABI. */
static s32 WeaponsAnd_TestWorldBitmask(s32 high_word, u32 bit_index) {
    BhWaStateFnBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.bitmask_test_fn(high_word, bit_index);
}

/* Registers a collision hitbox via WeaponsAnd_084's 13-argument binary ABI. */
static s32 WeaponsAnd_RegisterStateHitbox(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_y,
    s16 half_z,
    void (*on_hit)(s16, s16),
    void (*on_tick)(s32, s16)
) {
    BhWaStateFnBridge bridge;

    bridge.void_fn = WeaponsAnd_084;
    return bridge.register_hitbox_fn(
        kind,
        hitbox_id,
        pos_x,
        pos_y,
        pos_z,
        vel_x,
        vel_y,
        vel_z,
        half_x,
        half_y,
        half_z,
        on_hit,
        on_tick
    );
}

/* Pushes a gate-wing matrix, invokes the wing display list, and pops the matrix stack. */
static void WeaponsAnd_DrawGateWing(
    BhWaStateVec3s *pos,
    BhWaStateVec3s *scale,
    u32 wing_dl_addr
) {
    WeaponsAnd_PushStateMatrix(pos, NULL, scale, BH_WA_STATE_GFX_MTX_MODEL_PUSH);
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_DL_CALL, wing_dl_addr);
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_POP_MTX, 0U);
}

/* Plays the gate movement sound and emits the stop sound when reaching target_offset. */
static void WeaponsAnd_PlayGateAudio(
    const BhWaStateBuilding *building,
    u8 target_offset
) {
    void *sfx_key_raw = WeaponsAnd_StateAddrToPtr(BH_WA_STATE_SFX_KEY_HANDLE);
    s16 *sfx_key = sfx_key_raw;

    WaveAnd_058(
        sfx_key,
        BH_WA_STATE_SFX_GATE_MOVE,
        building->pos_x,
        building->pos_y,
        building->pos_z,
        BH_WA_STATE_GATE_SFX_PITCH
    );
    if (building->anim_offset == target_offset) {
        WaveAnd_058(
            NULL,
            BH_WA_STATE_SFX_GATE_STOP,
            building->pos_x,
            building->pos_y,
            building->pos_z,
            BH_WA_STATE_GATE_SFX_PITCH
        );
    }
}

void WeaponsAnd_037(void *building_raw) {
    BhWaStateBuilding *building = building_raw;
    void *buildings_raw = &gBhState_0015;
    const BhWaStateBuilding *buildings = buildings_raw;
    void *pos_raw = &gBhState_0020;
    BhWaStateVec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    BhWaStateVec3s *rot = rot_raw;
    void *scale_raw = &gBhState_0022;
    BhWaStateVec3s *scale = scale_raw;
    u32 wing_dl_addr = WeaponsAnd_StatePtrToAddr(gRspSegment_0142) & BH_WA_STATE_PHYS_ADDR_MASK;
    s32 open_offset;
    s16 active_quads;
    s32 quad_rf;
    s32 quad_lf;
    s32 quad_rb;
    s32 quad_lb;

    if ((building->flags & BH_WA_STATE_BLD_FLAG_HIDDEN) != 0U) {
        return;
    }

    if (building->pos_z >= BH_WA_STATE_GATE_Z_MIN) {
        rot->x = BH_WA_STATE_GATE_ROT_FLIP_X;
        rot->y = 0;
        rot->z = 0;
        WeaponsAnd_PushStateMatrix(NULL, rot, NULL, BH_WA_STATE_GFX_MTX_MODEL_PUSH);
        open_offset = (s32)building->anim_offset;
    } else {
        open_offset = 0;
    }

    active_quads = (s16)(~((s32)building->state & BH_WA_STATE_QUADRANT_MASK));

    pos->x = (s16)(-BH_WA_STATE_WING_OFFSET_X - open_offset);
    pos->y = 0;
    pos->z = BH_WA_STATE_WING_OFFSET_Z;
    quad_lf = (s32)active_quads & BH_WA_STATE_QUAD_LEFT_FRONT;
    if (quad_lf != 0) {
        WeaponsAnd_DrawGateWing(pos, NULL, wing_dl_addr);
    }

    pos->z = -BH_WA_STATE_WING_OFFSET_Z;
    quad_lb = (s32)active_quads & BH_WA_STATE_QUAD_LEFT_BACK;
    if (quad_lb != 0) {
        WeaponsAnd_DrawGateWing(pos, NULL, wing_dl_addr);
    }

    pos->x = (s16)(open_offset + BH_WA_STATE_WING_OFFSET_X);
    pos->z = BH_WA_STATE_WING_OFFSET_Z;
    scale->x = -BH_WA_STATE_WING_SCALE;
    scale->y = BH_WA_STATE_WING_SCALE;
    scale->z = BH_WA_STATE_WING_SCALE;
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_SET_GEOM_MODE, BH_WA_STATE_GEOM_ZBUFFER);
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_CLR_GEOM_MODE, BH_WA_STATE_GEOM_CULL_BACK);

    quad_rf = (s32)active_quads & BH_WA_STATE_QUAD_RIGHT_FRONT;
    if (quad_rf != 0) {
        WeaponsAnd_DrawGateWing(pos, scale, wing_dl_addr);
    }

    pos->z = -BH_WA_STATE_WING_OFFSET_Z;
    quad_rb = (s32)active_quads & BH_WA_STATE_QUAD_RIGHT_BACK;
    if (quad_rb != 0) {
        WeaponsAnd_DrawGateWing(pos, scale, wing_dl_addr);
    }

    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_SET_GEOM_MODE, BH_WA_STATE_GEOM_CULL_BACK);
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_CLR_GEOM_MODE, BH_WA_STATE_GEOM_ZBUFFER);

    if (gBhState_0068 == BH_WA_STATE_GAME_PLAYING) {
        s32 building_idx;
        s16 wing_y;

        if ((WeaponsAnd_TestWorldBitmask(0, BH_WA_STATE_BITMASK_D) != 0) &&
            (building->pos_z >= BH_WA_STATE_GATE_Z_MIN)) {
            if ((s32)building->anim_offset < BH_WA_STATE_GATE_OPEN_MAX) {
                building->anim_offset = (u8)(building->anim_offset + BH_WA_STATE_GATE_OPEN_STEP);
                WeaponsAnd_PlayGateAudio(building, BH_WA_STATE_GATE_OPEN_MAX);
            }
        }

        if ((WeaponsAnd_TestWorldBitmask(0, BH_WA_STATE_BITMASK_D) == 0) &&
            (building->pos_z >= BH_WA_STATE_GATE_Z_MIN)) {
            if ((s32)building->anim_offset > 0) {
                building->anim_offset = (u8)(building->anim_offset - BH_WA_STATE_GATE_OPEN_STEP);
                WeaponsAnd_PlayGateAudio(building, 0U);
            }
        }

        building_idx = (s32)(building - buildings);
        wing_y = (s16)(building->pos_y + BH_WA_STATE_GATE_HB_Y_OFFSET);

        if (quad_rf != 0) {
            WeaponsAnd_RegisterStateHitbox(
                BH_WA_STATE_HITBOX_KIND_1,
                (u16)(((building_idx * BH_WA_STATE_BLD_HITBOX_STRIDE) + BH_WA_STATE_QUAD_RIGHT_FRONT) & BH_WA_STATE_HALFWORD_MASK),
                (s16)(building->pos_x + open_offset + BH_WA_STATE_WING_OFFSET_X),
                wing_y,
                (s16)(building->pos_z + BH_WA_STATE_WING_OFFSET_Z),
                0,
                0,
                0,
                BH_WA_STATE_GATE_HB_HALF_X,
                BH_WA_STATE_GATE_HB_HALF_Y,
                BH_WA_STATE_GATE_HB_HALF_Z,
                NULL,
                WeaponsAnd_036
            );
        }
        if (quad_lf != 0) {
            WeaponsAnd_RegisterStateHitbox(
                BH_WA_STATE_HITBOX_KIND_1,
                (u16)(((building_idx * BH_WA_STATE_BLD_HITBOX_STRIDE) + BH_WA_STATE_QUAD_LEFT_FRONT) & BH_WA_STATE_HALFWORD_MASK),
                (s16)((building->pos_x - open_offset) - BH_WA_STATE_WING_OFFSET_X),
                wing_y,
                (s16)(building->pos_z + BH_WA_STATE_WING_OFFSET_Z),
                0,
                0,
                0,
                BH_WA_STATE_GATE_HB_HALF_X,
                BH_WA_STATE_GATE_HB_HALF_Y,
                BH_WA_STATE_GATE_HB_HALF_Z,
                NULL,
                WeaponsAnd_036
            );
        }
        if (quad_rb != 0) {
            WeaponsAnd_RegisterStateHitbox(
                BH_WA_STATE_HITBOX_KIND_1,
                (u16)(((building_idx * BH_WA_STATE_BLD_HITBOX_STRIDE) + BH_WA_STATE_QUAD_RIGHT_BACK) & BH_WA_STATE_HALFWORD_MASK),
                (s16)(building->pos_x + open_offset + BH_WA_STATE_WING_OFFSET_X),
                wing_y,
                (s16)(building->pos_z - BH_WA_STATE_WING_OFFSET_Z),
                0,
                0,
                0,
                BH_WA_STATE_GATE_HB_HALF_X,
                BH_WA_STATE_GATE_HB_HALF_Y,
                BH_WA_STATE_GATE_HB_HALF_Z,
                NULL,
                WeaponsAnd_036
            );
        }
        if (quad_lb != 0) {
            WeaponsAnd_RegisterStateHitbox(
                BH_WA_STATE_HITBOX_KIND_1,
                (u16)(((building_idx * BH_WA_STATE_BLD_HITBOX_STRIDE) + BH_WA_STATE_QUAD_LEFT_BACK) & BH_WA_STATE_HALFWORD_MASK),
                (s16)((building->pos_x - open_offset) - BH_WA_STATE_WING_OFFSET_X),
                wing_y,
                (s16)(building->pos_z - BH_WA_STATE_WING_OFFSET_Z),
                0,
                0,
                0,
                BH_WA_STATE_GATE_HB_HALF_X,
                BH_WA_STATE_GATE_HB_HALF_Y,
                BH_WA_STATE_GATE_HB_HALF_Z,
                NULL,
                WeaponsAnd_036
            );
        }
    }
}

void WeaponsAnd_038(s16 *actor_ptr, s16 weapon_sfx_param) {
    VehiclePhysics_174(BH_WA_STATE_BRIDGE_ZONE_X, BH_WA_STATE_BRIDGE_ZONE_Z);
    VehiclePhysics_034(actor_ptr, -50.0f, 30.0f, 0.0f);
    WeaponsAnd_085(weapon_sfx_param);
    gBhState_0429 = BH_WA_STATE_BRIDGE_RETRACT_INIT;
}

void WeaponsAnd_039(s32 weapon_addr, s16 unused_hitbox_idx) {
    void *weapon_specs_raw = &gGameData_0348;
    const BhWaStateWeaponSpec *weapon_specs = weapon_specs_raw;

    (void)unused_hitbox_idx;
    VehiclePhysics_174(BH_WA_STATE_BRIDGE_ZONE_X, BH_WA_STATE_BRIDGE_ZONE_Z);
    if ((u32)weapon_addr == WeaponsAnd_StatePtrToAddr(&weapon_specs[BH_WA_STATE_WEAPON_TRIGGER_IDX])) {
        gBhState_0429 = BH_WA_STATE_BRIDGE_TIMER_MAX;
        WeaponsAnd_087();
        World_ClearBitmaskPair(0, BH_WA_STATE_BITMASK_F);
        gBhState_0479 |= BH_WA_STATE_BRIDGE_FLAG_ACTIVE;
    }
}

void WeaponsAnd_040(void *building_raw) {
    void *buildings_raw = &gBhState_0015;
    const BhWaStateBuilding *buildings = buildings_raw;
    const BhWaStateBuilding *building = building_raw;
    s16 zone_idx = VehiclePhysics_174(BH_WA_STATE_BRIDGE_ZONE_X, BH_WA_STATE_BRIDGE_ZONE_Z);
    const BhWaStateBuilding *target_building = &buildings[zone_idx];
    const void *target_raw = target_building;
    const void *building_const = building_raw;

    WeaponsAnd_014(building_raw, BH_WA_STATE_HITBOX_KIND_6, 0, 0x195, 0x11B, 0x32, 0x0A, 0x36, 0x0F);

    if ((building_const == target_raw) &&
        ((WeaponsAnd_TestWorldBitmask(0, BH_WA_STATE_BITMASK_F) == 0) ||
         ((gBhState_0479 & BH_WA_STATE_BRIDGE_FLAG_ACTIVE) != 0))) {
        void *bridge_angle_raw = &gGameData_0285;
        s16 *bridge_angle = bridge_angle_raw;

        if (gBhState_0429 >= 0) {
            gArenaWork_0688 = 0;
            gArenaWork_0689 = 0;
            gArenaWork_0690 = BH_WA_STATE_BRIDGE_REST_Z;
        }

        if ((gBhState_0479 & BH_WA_STATE_BRIDGE_FLAG_ACTIVE) != 0) {
            s32 timer = gBhState_0429 - 1;

            gBhState_0429 = timer;
            if ((timer < BH_WA_STATE_BRIDGE_RETRACT_INIT) && (*bridge_angle >= BH_WA_STATE_BRIDGE_COLLAPSED_ANG)) {
                WeaponsAnd_087();
                gBhState_0479 &= ~BH_WA_STATE_BRIDGE_FLAG_ACTIVE;
                return;
            }

            if (timer == 0) {
                DestructiblesAnd_034(
                    target_building->pos_x,
                    target_building->pos_y,
                    target_building->pos_z,
                    0xDCU,
                    0U,
                    NULL
                );
                timer = gBhState_0429;
            }

            if (timer < 0) {
                if ((timer > BH_WA_STATE_BRIDGE_RETRACT_INIT) &&
                    (*bridge_angle >= BH_WA_STATE_BRIDGE_COLLAPSED_ANG)) {
                    gArenaWork_0690 = (s16)(gArenaWork_0690 + BH_WA_STATE_BRIDGE_Z_STEP);
                } else {
                    s16 next_angle = (s16)((*bridge_angle + (timer * BH_WA_STATE_BRIDGE_FALL_STEP)) + BH_WA_STATE_BRIDGE_FALL_BASE);

                    *bridge_angle = next_angle;
                    if (next_angle >= BH_WA_STATE_BRIDGE_COLLAPSED_ANG) {
                        DestructiblesAnd_034(
                            (s16)(target_building->pos_x - gArenaWork_0690),
                            target_building->pos_y,
                            target_building->pos_z,
                            0xB4U,
                            0U,
                            NULL
                        );
                    }
                }
            }
        }

        if (*bridge_angle < BH_WA_STATE_BRIDGE_COLLAPSED_ANG) {
            void *pos_raw = &gBhState_0020;
            BhWaStateVec3s *pos = pos_raw;
            void *rot_raw = &gBhState_0021;
            BhWaStateVec3s *rot = rot_raw;
            void *scale_raw = &gBhState_0022;
            BhWaStateVec3s *scale = scale_raw;

            pos->x = gArenaWork_0688;
            pos->y = gArenaWork_0689;
            pos->z = gArenaWork_0690;
            rot->x = 0;
            rot->y = 0;
            rot->z = *bridge_angle;
            scale->x = BH_WA_STATE_BRIDGE_SCALE_X;
            scale->y = BH_WA_STATE_BRIDGE_SCALE_Y;
            scale->z = BH_WA_STATE_BRIDGE_SCALE_Z;
            WeaponsAnd_PushStateMatrix(pos, rot, scale, BH_WA_STATE_GFX_MTX_MODEL_NOPUSH);
            WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_DL_CALL, WeaponsAnd_StatePtrToAddr(gRspSegment_0139));
        }

        {
            s32 base_hitbox_id = (s32)(building - buildings) * BH_WA_STATE_BLD_HITBOX_STRIDE;

            WeaponsAnd_RegisterStateHitbox(
                BH_WA_STATE_HITBOX_KIND_D,
                (u16)((base_hitbox_id + 1) & BH_WA_STATE_HALFWORD_MASK),
                (s16)(building->pos_x + gArenaWork_0669),
                (s16)(building->pos_y + gArenaWork_0670),
                (s16)(building->pos_z + gArenaWork_0671),
                0,
                0,
                0,
                0x3C,
                0x32,
                0x20,
                NULL,
                WeaponsAnd_039
            );
            WeaponsAnd_RegisterStateHitbox(
                BH_WA_STATE_HITBOX_KIND_D,
                (u16)((base_hitbox_id + 2) & BH_WA_STATE_HALFWORD_MASK),
                (s16)(building->pos_x + gArenaWork_0669),
                (s16)(building->pos_y + gArenaWork_0670),
                (s16)(building->pos_z - gArenaWork_0671),
                0,
                0,
                0,
                0x3C,
                0x32,
                0x20,
                NULL,
                WeaponsAnd_039
            );
        }
    }
}

void WeaponsAnd_041(s16 *phase_ptr) {
    void *pos_raw = &gBhState_0020;
    BhWaStateVec3s *pos = pos_raw;
    void *rot_raw = &gBhState_0021;
    BhWaStateVec3s *rot = rot_raw;
    void *scale_raw = &gBhState_0022;
    BhWaStateVec3s *scale = scale_raw;
    s32 sway_angle = (s32)(
        ((f64)(f32)sins((u16)((((u32)*phase_ptr + gBhState_0017) * BH_WA_STATE_PENDULUM_FREQ) & BH_WA_STATE_HALFWORD_MASK)) /
         BH_WA_STATE_TRIG_SCALE) *
        BH_WA_STATE_PENDULUM_AMP
    );
    f32 pendulum_x = (f32)(
        BH_WA_STATE_PENDULUM_BASE_X -
        (((f64)(f32)coss((u16)(sway_angle & BH_WA_STATE_HALFWORD_MASK)) / BH_WA_STATE_TRIG_SCALE) *
         BH_WA_STATE_PENDULUM_RADIUS)
    );
    f32 pendulum_y = (f32)(
        BH_WA_STATE_PENDULUM_BASE_Y -
        (((f64)(f32)sins((u16)((s16)sway_angle & BH_WA_STATE_HALFWORD_MASK)) / BH_WA_STATE_TRIG_SCALE) *
         BH_WA_STATE_PENDULUM_RADIUS)
    );
    BhWaStateFnBridge sdk_bridge;
    void *align_mtx_raw;

    pos->x = BH_WA_STATE_PENDULUM_PIVOT_X;
    pos->y = BH_WA_STATE_PENDULUM_PIVOT_Y;
    pos->z = 0;
    rot->x = 0;
    rot->y = (s16)sway_angle;
    rot->z = 0;
    WeaponsAnd_PushStateMatrix(pos, rot, NULL, BH_WA_STATE_GFX_MTX_MODEL_PUSH);
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_DL_CALL, WeaponsAnd_StatePtrToAddr(gRspSegment_0148));
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_POP_MTX, 0U);

    pos->x = (s16)(s32)pendulum_x;
    pos->y = (s16)(s32)pendulum_y;
    pos->z = 0;
    WeaponsAnd_PushStateMatrix(pos, NULL, NULL, BH_WA_STATE_GFX_MTX_MODEL_NOPUSH);

    /* bh_sdk.h maps guPosition to the binary's 5-argument guAlign routine. */
    align_mtx_raw = WeaponsAnd_StateAddrToPtr((u32)gBhState_0024);
    sdk_bridge.sdk_pos_fn = guPosition;
    sdk_bridge.align_fn(
        align_mtx_raw,
        0.0f,
        BH_WA_STATE_PENDULUM_ALIGN_Y - pendulum_y,
        -(BH_WA_STATE_PENDULUM_ALIGN_Z - pendulum_x),
        0.0f
    );
    WeaponsAnd_EmitStateGfxCmd(
        BH_WA_STATE_GFX_MTX_MODEL_NOPUSH,
        (u32)gBhState_0024 & BH_WA_STATE_PHYS_ADDR_MASK
    );
    gBhState_0024 += BH_WA_STATE_MTX_SIZE_BYTES;

    scale->x = BH_WA_STATE_PENDULUM_SCALE;
    scale->y = BH_WA_STATE_PENDULUM_SCALE;
    scale->z = BH_WA_STATE_PENDULUM_SCALE;
    WeaponsAnd_PushStateMatrix(NULL, NULL, scale, BH_WA_STATE_GFX_MTX_MODEL_NOPUSH);
    WeaponsAnd_EmitStateGfxCmd(BH_WA_STATE_GFX_DL_CALL, WeaponsAnd_StatePtrToAddr(gRspSegment_0149));
    WeaponsAnd_EmitStateGfxCmd(
        BH_WA_STATE_GFX_MTX_MODEL_LOAD,
        WeaponsAnd_StatePtrToAddr(&gBhConst_0179) & BH_WA_STATE_PHYS_ADDR_MASK
    );
}

void WeaponsAnd_042(void *building_raw) {
    const BhWaStateBuilding *building = building_raw;
    void *color_raw = &gGameData_0286;
    const BhWaStateColorRgb *src_color = color_raw;
    u8 color_rgb[3];

    color_rgb[0] = src_color->r;
    color_rgb[1] = src_color->g;
    color_rgb[2] = src_color->b;

    if ((gBhState_0017 % BH_WA_STATE_BEACON_PERIOD) == 0U) {
        s16 coords[2];

        coords[0] = building->pos_x;
        coords[1] = building->pos_z;
        PlayerControl_024(coords, 0x1E, 0x1F4, 0xFFU, color_rgb, 0x50, 0x0A, 0U);
    }

    if (gBhState_0068 == BH_WA_STATE_GAME_PLAYING) {
        HudAnd_078(
            building->pos_x,
            (s16)(building->pos_y + 0x14E),
            building->pos_z,
            building->pos_x,
            (s16)(building->pos_y + 0x7D0),
            building->pos_z,
            1
        );
    }
}

s32 WeaponsAnd_043(s16 *target_ptr) {
    void *entry_raw = &gGameData_0287;
    const u32 *entry = entry_raw;
    u32 target_addr = WeaponsAnd_StatePtrToAddr(target_ptr);
    s32 idx;

    for (idx = BH_WA_STATE_SPECIAL_PTR_COUNT - 1; idx >= 0; idx--) {
        if (target_addr == *entry) {
            return -1;
        }
        entry--;
    }

    return 0;
}

s32 WeaponsAnd_044(s16 *actor_ptr) {
    void *actor_raw = actor_ptr;
    const BhWaStateActor *actor = actor_raw;

    if (actor->state_1a == 0U) {
        return 0;
    }
    if ((actor->flags_20 & BH_WA_STATE_ACTOR_FLAG_IGNORED) != 0U) {
        return 0;
    }
    if (actor->phase_1b == BH_WA_STATE_ACTOR_PHASE_ANY) {
        return 1;
    }

    return (gBhState_0051 == (s32)actor->phase_1b) ? 1 : 0;
}

s16 WeaponsAnd_045(void *actor_raw, s16 hit_x, s16 hit_z, s16 impact_sfx_arg) {
    const BhWaStateActor *actor = actor_raw;
    BhWaStateFnBridge bridge;
    void *profile_raw;
    const BhWaStateDamageProfile *dmg_profile;
    void *player_raw = WeaponsAnd_StateAddrToPtr(gBhState_0019);
    const BhWaStateActor *player = player_raw;
    s16 rel_angle;
    s32 sector;

    bridge.void_fn = AlienHarvesters_101;
    profile_raw = bridge.damage_profile_fn();
    dmg_profile = profile_raw;

    rel_angle = (s16)((Core_Routine_035((f32)(actor->pos_x - hit_x), (f32)(actor->pos_z - hit_z)) - actor->yaw) + BH_WA_STATE_DAMAGE_SECTOR_BIAS);

    if ((actor->kind_0c == BH_WA_STATE_ACTOR_KIND_VEHICLE) &&
        (actor->state_1a == BH_WA_STATE_ACTOR_STATE_SHIELD) &&
        (gBhState_0004 == BH_WA_STATE_GAME_PLAYING) &&
        (gArenaWork_0734 != 0)) {
        return 0;
    }

    if ((actor_raw == player_raw) && (player->state_1a == 0U)) {
        gArenaWork_0468 = Core_Routine_035((f32)(actor->pos_x - hit_x), (f32)(actor->pos_z - hit_z));
        gArenaWork_0467 |= 2;
        DestructiblesAnd_048(impact_sfx_arg);
        gArenaWork_0071 = 8;
    }

    sector = (s32)rel_angle >> 14;
    if (sector == BH_WA_STATE_DAMAGE_SECTOR_REAR) {
        return dmg_profile->rear_pct;
    }
    if (sector == BH_WA_STATE_DAMAGE_SECTOR_FRONT) {
        return dmg_profile->front_pct;
    }

    return dmg_profile->side_pct;
}

void WeaponsAnd_046(s16 *actor_ptr, s16 base_damage, s16 hit_x, s16 hit_z) {
    s16 scaled_damage = (s16)(s32)(
        (f64)base_damage *
        (1.0 - ((f64)WeaponsAnd_045(actor_ptr, hit_x, hit_z, base_damage) / 100.0))
    );

    if (scaled_damage > 0) {
        WeaponsAnd_053(actor_ptr, scaled_damage);
    }
}

s16 WeaponsAnd_047(void *projectile_raw) {
    const BhWaStateProjectile *proj = projectile_raw;
    void *weapon_specs_raw = &gGameData_0348;
    const BhWaStateWeaponSpec *weapon_specs = weapon_specs_raw;
    void *trails_raw = &gArenaWork_0723;
    BhWaStateTrail *trails = trails_raw;
    BhWaStateTrail *trail;
    s32 slot_idx;
    s32 found_idx = 0;
    s32 sample_idx;

    if (gArenaWork_0730 >= BH_WA_STATE_TRAIL_MAX_SLOTS) {
        return -1;
    }
    if ((((s32)weapon_specs[proj->weapon_type].flags_08 >> 8) & 0x10) == 0) {
        return -1;
    }

    gArenaWork_0730 += 1;
    for (slot_idx = BH_WA_STATE_TRAIL_MAX_SLOTS - 1; slot_idx >= 0; slot_idx--) {
        if ((trails[slot_idx].flags_1f & BH_WA_STATE_TRAIL_FLAG_ACTIVE) == 0U) {
            found_idx = slot_idx;
            break;
        }
    }

    trail = &trails[found_idx];
    for (sample_idx = BH_WA_STATE_TRAIL_POINT_COUNT; sample_idx >= 1; sample_idx--) {
        trail->pos_x[sample_idx] = (s16)(s32)proj->pos_x;
        trail->pos_y[sample_idx] = (s16)(s32)proj->pos_y;
        trail->pos_z[sample_idx] = (s16)(s32)proj->pos_z;
    }

    trail->state_1e = 0U;
    trail->flags_1f = (u8)((trail->flags_1f & BH_WA_STATE_TRAIL_INIT_MASK) | BH_WA_STATE_TRAIL_INIT_BITS);
    trail->owner_addr = WeaponsAnd_StatePtrToAddr(projectile_raw);
    trail->flags_1f = (u8)((trail->flags_1f | BH_WA_STATE_TRAIL_FLAG_ACTIVE) & BH_WA_STATE_TRAIL_FLAG_BIT0);

    return (s16)found_idx;
}

void *WeaponsAnd_048(
    s16 *origin_ptr,
    s16 *weapon_ptr,
    s16 *offset_x_arg,
    s16 *offset_y_arg,
    s16 offset_z,
    f32 vel_x,
    f32 vel_y,
    f32 vel_z
) {
    void *origin_raw = origin_ptr;
    const BhWaStateActor *origin = origin_raw;
    void *weapon_raw = weapon_ptr;
    const BhWaStateWeaponSpec *weapon = weapon_raw;
    void *weapon_specs_raw = &gGameData_0348;
    const BhWaStateWeaponSpec *weapon_specs = weapon_specs_raw;
    void *vehicle_specs_raw = &gArenaWork_0017;
    const BhWaStateVehicleSpec *vehicle_specs = vehicle_specs_raw;
    void *projectiles_raw = &gArenaWork_0721;
    BhWaStateProjectile *projectiles = projectiles_raw;
    s16 offset_x = WeaponsAnd_PtrArgToS16(offset_x_arg);
    s16 offset_y = WeaponsAnd_PtrArgToS16(offset_y_arg);
    s16 spawn_x = (s16)(origin->pos_x + offset_x);
    s16 spawn_y = (s16)(origin->pos_y + offset_y);
    s16 spawn_z = (s16)(origin->pos_z + offset_z);
    s16 yaw_angle = 0;
    u16 pitch_angle;
    BhWaStateProjectile *proj;
    s32 flag_bits;

    if ((ABS(vel_x) > 0.0f) || (ABS(vel_z) > 0.0f)) {
        yaw_angle = Core_Routine_035(vel_x, vel_z);
    }

    if ((origin->kind_0c == BH_WA_STATE_ACTOR_KIND_VEHICLE) &&
        (vehicle_specs[origin->state_1a].launch_pitch_50 != BH_WA_STATE_LAUNCH_PITCH_NONE)) {
        f32 horiz_speed;
        s16 sin_pitch;

        pitch_angle = (u16)((u32)vehicle_specs[origin->state_1a].launch_pitch_50 << 8);
        horiz_speed = sqrtf((vel_x * vel_x) + (vel_z * vel_z));
        sin_pitch = sins(pitch_angle);
        vel_y = (f32)(
            (((f64)(f32)sin_pitch / BH_WA_STATE_TRIG_SCALE) * (f64)horiz_speed) /
            ((f64)(f32)sins((u16)((BH_WA_STATE_ANGLE_90_FIXED - (s16)pitch_angle) & BH_WA_STATE_HALFWORD_MASK)) /
             BH_WA_STATE_TRIG_SCALE)
        );
    } else {
        pitch_angle = (u16)Core_Routine_035(sqrtf((vel_x * vel_x) + (vel_z * vel_z)), vel_y);
    }

    if (gArenaWork_0729 >= BH_WA_STATE_PROJECTILE_MAX_SLOTS) {
        return NULL;
    }

    proj = &projectiles[gArenaWork_0729];
    gArenaWork_0729 += 1;
    proj->pos_x = (f32)spawn_x;
    proj->pos_y = (f32)spawn_y;
    proj->pos_z = (f32)spawn_z;

    if (weapon->guided_mode_0e != 0) {
        proj->gravity_0c = ((((s32)weapon->flags_08 >> 8) & BH_WA_STATE_GUIDED_GRAVITY_FLAG) != 0) ? 1.0f : 0.0f;
        proj->motion.guided.yaw_10 = yaw_angle;
        proj->motion.guided.pitch_12 = (s16)(s32)vel_y;
        proj->motion.guided.step_14 = (s16)weapon->step_rate_13;
        proj->motion.guided.vel_z = 0.0f;
    } else {
        void *player_raw = WeaponsAnd_StateAddrToPtr(gBhState_0019);
        const BhWaStateActor *player = player_raw;

        proj->gravity_0c = ((((s32)weapon->flags_08 >> 8) & BH_WA_STATE_BALLISTIC_GRAVITY_FLG) != 0) ? 1.0f : 0.0f;
        proj->motion.ballistic.vel_x = vel_x;
        proj->motion.ballistic.vel_y = vel_y;
        proj->motion.ballistic.vel_z = vel_z;
        proj->motion.ballistic.pitch_byte_1d = (s8)((s32)(s16)(BH_WA_STATE_ANGLE_90_FIXED - (s16)pitch_angle) >> 8);
        proj->motion.ballistic.yaw_byte_1c = (s8)((BH_WA_STATE_ANGLE_90_FIXED - (s32)yaw_angle) >> 8);

        if ((origin_raw == player_raw) && ((s32)weapon->step_rate_13 < 0x32)) {
            s16 cos_pitch = coss(player->yaw_10);
            s16 cos_yaw = coss(player->pitch_0e);
            s16 sin_pitch = sins(player->yaw_10);
            s16 sin_yaw = sins(player->pitch_0e);

            proj->motion.ballistic.vel_x = (f32)(
                (f64)proj->motion.ballistic.vel_x +
                ((((f64)(f32)cos_yaw / BH_WA_STATE_TRIG_SCALE) *
                  ((f64)(f32)cos_pitch / BH_WA_STATE_TRIG_SCALE) *
                  (f64)player->speed_58) +
                 (f64)player->vel_x)
            );
            proj->motion.ballistic.vel_y = (f32)(
                (f64)proj->motion.ballistic.vel_y +
                ((((f64)(f32)sin_pitch / BH_WA_STATE_TRIG_SCALE) *
                  (f64)player->speed_58) +
                 (f64)player->vel_y)
            );
            proj->motion.ballistic.vel_z = (f32)(
                (f64)proj->motion.ballistic.vel_z +
                ((((f64)(f32)sin_yaw / BH_WA_STATE_TRIG_SCALE) *
                  ((f64)(f32)cos_pitch / BH_WA_STATE_TRIG_SCALE) *
                  (f64)player->speed_58) +
                 (f64)player->vel_z)
            );
        }
    }

    proj->weapon_type = (u32)(weapon - weapon_specs);
    proj->owner_addr = WeaponsAnd_StatePtrToAddr(origin_raw);
    proj->life_28 = (s16)((s32)weapon->lifetime_00 / (s32)weapon->step_rate_13);

    if ((((s32)weapon_specs[proj->weapon_type].flags_08 >> 8) & BH_WA_STATE_WEAPON_FLAG_TRAIL) != 0) {
        proj->trail_idx_2a = WeaponsAnd_047(proj);
    }

    proj->aux_handle_2e = 0U;
    proj->fx_handle_2c = 0;

    flag_bits = (s32)weapon->flags_08 >> 8;
    if ((flag_bits & BH_WA_STATE_FLAG_SPAWN_FX_A) != 0) {
        switch (proj->weapon_type) {
        case BH_WA_PROJ_TYPE_0C:
            proj->aux_handle_2e = PlayerControl_080(
                (s16)(s32)proj->pos_x,
                (s16)(s32)proj->pos_y,
                (s16)(s32)proj->pos_z,
                2U
            );
            DestructiblesAnd_028(spawn_x, spawn_y, spawn_z, 0x0F, 3, 1, 0x1EU, 0xFFU, 0xE1U, 0xDCU, 0xA0U);
            break;
        case BH_WA_PROJ_TYPE_1D:
        case BH_WA_PROJ_TYPE_2A:
            proj->aux_handle_2e = PlayerControl_080(
                (s16)(s32)proj->pos_x,
                (s16)(s32)proj->pos_y,
                (s16)(s32)proj->pos_z,
                2U
            );
            break;
        case BH_WA_PROJ_TYPE_5B:
            proj->aux_handle_2e = PlayerControl_080(
                (s16)(s32)proj->pos_x,
                (s16)(s32)proj->pos_y,
                (s16)(s32)proj->pos_z,
                1U
            );
            break;
        default:
            proj->aux_handle_2e = PlayerControl_080(
                (s16)(s32)proj->pos_x,
                (s16)(s32)proj->pos_y,
                (s16)(s32)proj->pos_z,
                0U
            );
            break;
        }
    } else if ((flag_bits & BH_WA_STATE_FLAG_SPAWN_FX_B) != 0) {
        if (proj->weapon_type == BH_WA_PROJ_TYPE_6D) {
            proj->fx_handle_2c = HudAnd_147(
                (s16)(s32)proj->pos_x,
                (s16)(s32)proj->pos_y,
                (s16)(s32)proj->pos_z,
                5U
            );
        } else {
            proj->fx_handle_2c = HudAnd_147(
                (s16)(s32)proj->pos_x,
                (s16)(s32)proj->pos_y,
                (s16)(s32)proj->pos_z,
                6U
            );
            switch (proj->weapon_type) {
            case BH_WA_PROJ_TYPE_26: {
                f32 half_vx = vel_x / 2.0f;
                f32 half_vy = vel_y / 2.0f;
                f32 half_vz = vel_z / 2.0f;
                s16 back_x = (s16)(s32)(proj->pos_x - half_vx);
                s16 back_y = (s16)(s32)(proj->pos_y - half_vy);
                s16 back_z = (s16)(s32)(proj->pos_z - half_vz);
                s16 fwd_x = (s16)(s32)(proj->pos_x + half_vx);
                s16 fwd_y = (s16)(s32)(proj->pos_y + half_vy);
                s16 fwd_z = (s16)(s32)(proj->pos_z + half_vz);

                DestructiblesAnd_028(back_x, back_y, back_z, 0x32, 6, 2, 0x19U, 0xFFU, 0xE1U, 0xDCU, 0xA0U);
                DestructiblesAnd_027(back_x, back_y, back_z, 0x64U);
                HudAnd_011(
                    back_x,
                    back_y,
                    back_z,
                    (s8)(s32)(-vel_x / 2.0f),
                    -0x28,
                    (s8)(s32)(-vel_z / 2.0f),
                    0x1EU,
                    0xB4U,
                    0x1EU,
                    6U,
                    0xFFU,
                    0xFFU,
                    0x64U
                );
                DestructiblesAnd_028(fwd_x, fwd_y, fwd_z, 0x32, 6, 2, 0x19U, 0xFFU, 0xE1U, 0xDCU, 0xA0U);
                DestructiblesAnd_027(fwd_x, fwd_y, fwd_z, 0x64U);
                proj->pos_x = (f32)fwd_x;
                proj->pos_y = (f32)fwd_y;
                proj->pos_z = (f32)fwd_z;
                break;
            }
            case BH_WA_PROJ_TYPE_27: {
                s16 fx_x = (s16)(s32)proj->pos_x;
                s16 fx_y = (s16)(s32)proj->pos_y;
                s16 fx_z = (s16)(s32)proj->pos_z;

                DestructiblesAnd_028(fx_x, fx_y, fx_z, 0x32, 6, 2, 0x19U, 0xFFU, 0xE1U, 0xDCU, 0xA0U);
                HudAnd_011(
                    fx_x,
                    fx_y,
                    fx_z,
                    (s8)(s32)(-vel_x / 2.0f),
                    0,
                    (s8)(s32)(-vel_z / 2.0f),
                    0x14U,
                    0xB4U,
                    0x1EU,
                    6U,
                    0xFFU,
                    0xFFU,
                    0x64U
                );
                DestructiblesAnd_027(fx_x, fx_y, fx_z, 0x64U);
                break;
            }
            case BH_WA_PROJ_TYPE_28:
            default:
                break;
            }
        }
    } else if ((flag_bits & BH_WA_STATE_FLAG_SPAWN_FX_C) != 0) {
        proj->aux_handle_2e = PlayerControl_086(
            (s16)(s32)proj->pos_x,
            (s16)(s32)proj->pos_y,
            (s16)(s32)proj->pos_z,
            (((s32)weapon->spawn_param_16 * 0x0C) + 0x1E) & 0xFF,
            weapon->spawn_param_16,
            0U
        );
    } else {
        s16 fx_x = (s16)(s32)proj->pos_x;
        s16 fx_y = (s16)(s32)proj->pos_y;
        s16 fx_z = (s16)(s32)proj->pos_z;

        switch (proj->weapon_type) {
        case BH_WA_PROJ_TYPE_5C:
            proj->fx_handle_2c = HudAnd_094(fx_x, fx_y, fx_z);
            break;
        case BH_WA_PROJ_TYPE_5E:
        case BH_WA_PROJ_TYPE_6F:
            proj->fx_handle_2c = HudAnd_099(fx_x, fx_y, fx_z, 0x78U, 0xFAU, 0xB4U);
            break;
        case BH_WA_PROJ_TYPE_61:
            proj->fx_handle_2c = HudAnd_115(fx_x, fx_y, fx_z);
            break;
        case BH_WA_PROJ_TYPE_60:
            proj->fx_handle_2c = HudAnd_120(fx_x, fx_y, fx_z, 0x46);
            break;
        case BH_WA_PROJ_TYPE_63:
            proj->fx_handle_2c = HudAnd_120(fx_x, fx_y, fx_z, 0x8C);
            break;
        case BH_WA_PROJ_TYPE_5F:
            proj->fx_handle_2c = HudAnd_149(fx_x, fx_y, fx_z, 1);
            break;
        case BH_WA_PROJ_TYPE_68:
            proj->fx_handle_2c = HudAnd_149(fx_x, fx_y, fx_z, 3);
            break;
        case BH_WA_PROJ_TYPE_66:
            proj->fx_handle_2c = HudAnd_149(fx_x, fx_y, fx_z, 4);
            break;
        case BH_WA_PROJ_TYPE_6C:
            proj->fx_handle_2c = HudAnd_145(fx_x, fx_y, fx_z);
            break;
        default:
            break;
        }
    }

    if ((proj->aux_handle_2e == BH_WA_STATE_AUX_CREATE_FAILED) ||
        (proj->fx_handle_2c == BH_WA_STATE_FX_CREATE_FAILED)) {
        osSyncPrintf("Couldn't create a bullet of type %d\n", (s32)proj->weapon_type);
        gArenaWork_0729 -= 1;
        return NULL;
    }

    return proj;
}
