/* 2D segment intersection, hazard/impact damage, building edge checks, and deferred vehicle collision command queue. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_render.h"

STATIC_ASSERT(sizeof(BhVehRndVec3s) == 6, "BhVehRndVec3s must be 6 bytes");
STATIC_ASSERT(sizeof(BhVehRndFixedVec3) == 12, "BhVehRndFixedVec3 must be 12 bytes");
STATIC_ASSERT(sizeof(BhVehRndCollisionCmd) == 8, "BhVehRndCollisionCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhVehRndEntity) == 0x5C, "BhVehRndEntity must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhVehRndActorSlot) == 0x50, "BhVehRndActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhVehRndVehicleType) == 0x70, "BhVehRndVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhVehRndActorType) == 0x68, "BhVehRndActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhVehRndModeEntry) == 0x0A, "BhVehRndModeEntry must be 0x0A bytes");
STATIC_ASSERT(sizeof(BhVehRndBuildingSlot) == 0x18, "BhVehRndBuildingSlot must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVehRndPropVtx) == 0x10, "BhVehRndPropVtx must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhVehRndPropSlot) == 0x50, "BhVehRndPropSlot must be 0x50 bytes");

/* Converts a 32-bit guest virtual address or sentinel code into a host void pointer without casts. */
static void *BhVehRnd_AddrToPtr(uintptr_t addr) {
    BhVehRndAddrConv conv = { 0 };

    conv.addr = addr;
    return conv.ptr;
}

/* Converts a 32-bit sentinel code into an s16 * return value without plain pointer casts. */
static s16 *BhVehRnd_CodeToS16Ptr(uintptr_t code) {
    BhVehRndAddrConv conv = { 0 };

    conv.addr = code;
    return conv.s16_ptr;
}

/* Converts a host pointer into its 32-bit guest address/word representation without plain pointer casts. */
static u32 BhVehRnd_PtrToWord(const void *ptr) {
    BhVehRndAddrConv conv = { 0 };
    void *raw;

    /* Assign through void * to preserve exact guest pointer bit pattern cleanly. */
    {
        union {
            const void *cptr;
            void *mptr;
        } u;

        u.cptr = ptr;
        raw = u.mptr;
    }
    conv.ptr = raw;
    return (u32)conv.addr;
}

/* Invokes AlienHarvesters_104 with its real f32 horizontal speed return ABI. */
static f32 BhVehRnd_GetHorizSpeed(s16 *entity_words) {
    BhVehRndFnBridge bridge;

    bridge.ah104_void_fn = AlienHarvesters_104;
    return bridge.ah104_f32_fn(entity_words);
}

/* Invokes WorldGrid_041 with its real s32 overlap return ABI. */
static s32 BhVehRnd_CheckActorOverlap(s16 *actor_words, s16 *vehicle_words) {
    BhVehRndFnBridge bridge;

    bridge.wg041_void_fn = WorldGrid_041;
    return bridge.wg041_s32_fn(actor_words, vehicle_words);
}

/* Returns the active player/vehicle slot pointed to by gBhState_0019. */
static BhVehRndEntity *BhVehRnd_GetActivePlayer(void) {
    void *raw = BhVehRnd_AddrToPtr((uintptr_t)gBhState_0019);

    return raw;
}

/* Returns the 0x70-byte vehicle archetype table base at gArenaWork_0017. */
static const BhVehRndVehicleType *BhVehRnd_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the 0x68-byte actor archetype table base at gArenaWork_0010. */
static const BhVehRndActorType *BhVehRnd_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Repels a vehicle away from a 6-byte signed 16-bit target coordinate vector. */
static void BhVehRnd_RepelFromVec3s(s16 *vehicle_words, s16 *target_words) {
    void *target_raw = target_words;
    const BhVehRndVec3s *target = target_raw;

    if ((vehicle_words == NULL) || (target == NULL)) {
        return;
    }
    VehiclePhysics_089(vehicle_words, target->x, target->y, target->z);
}

/* Repels a vehicle away from a 12-byte 16.16 fixed-point target coordinate vector. */
static void BhVehRnd_RepelFromFixedPos(s16 *vehicle_words, s16 *target_words) {
    void *target_raw = target_words;
    const BhVehRndFixedVec3 *target = target_raw;

    if ((vehicle_words == NULL) || (target == NULL)) {
        return;
    }
    VehiclePhysics_089(
        vehicle_words,
        (s16)(target->x >> 16),
        (s16)(target->y >> 16),
        (s16)(target->z >> 16)
    );
}

s32 VehiclePhysics_085(f32 box_x0, f32 box_z0, f32 box_x1, f32 box_z1, f32 seg_x0, f32 seg_z0, f32 seg_x1, f32 seg_z1, f32 *out_x, f32 *out_z) {
    if (box_x1 < box_x0) {
        f32 swap_x = box_x0;

        box_x0 = box_x1;
        box_x1 = swap_x;
    }
    if (box_z1 < box_z0) {
        f32 swap_z = box_z0;

        box_z0 = box_z1;
        box_z1 = swap_z;
    }

    if (box_x0 == box_x1) {
        f32 seg_dz;
        f32 hit_z;

        if (seg_x0 == seg_x1) {
            return 0;
        }
        if (!((seg_x0 <= box_x0) && (box_x0 <= seg_x1)) && !((box_x0 <= seg_x0) && (seg_x1 <= box_x0))) {
            return 0;
        }
        seg_dz = seg_z1 - seg_z0;
        if ((f64)seg_dz == 0.0) {
            *out_x = box_x0;
            *out_z = seg_z0;
            return (box_z0 <= seg_z0) && (seg_z0 <= box_z1);
        }
        {
            f32 slope = seg_dz / (seg_x1 - seg_x0);

            hit_z = (slope * box_x0) + (seg_z0 - (slope * seg_x0));
        }
        *out_x = box_x0;
        *out_z = hit_z;
        return (box_z0 <= hit_z) && (hit_z <= box_z1);
    }

    if (seg_z0 == seg_z1) {
        return 0;
    }
    if (!((seg_z0 <= box_z0) && (box_z0 <= seg_z1)) && !((box_z0 <= seg_z0) && (seg_z1 <= box_z0))) {
        return 0;
    }

    {
        f32 seg_dx = seg_x1 - seg_x0;
        f32 hit_x;

        if ((f64)seg_dx == 0.0) {
            *out_x = seg_x0;
            *out_z = box_z0;
            return (box_x0 <= seg_x0) && (seg_x0 <= box_x1);
        }
        {
            f32 slope = (seg_z1 - seg_z0) / seg_dx;

            hit_x = (box_z0 - (seg_z0 - (slope * seg_x0))) / slope;
        }
        *out_x = hit_x;
        *out_z = box_z0;
        return (box_x0 <= hit_x) && (hit_x <= box_x1);
    }
}

s32 VehiclePhysics_086(void) {
    BhVehRndEntity *player = BhVehRnd_GetActivePlayer();
    const BhVehRndVehicleType *veh_types = BhVehRnd_GetVehicleTypes();
    u8 type_id = player->type_id;

    if (((veh_types[type_id].flags_4C & BH_VEH_RND_VTYPE_FLAG_HAZARD_IMMUNE) != 0U) && (type_id != 0U)) {
        return 0;
    }

    if ((gBhState_0068 == BH_VEH_RND_STATE_11) || (gBhState_0068 == BH_VEH_RND_STATE_3)) {
        return 0;
    }

    if ((gBhState_0004 == BH_VEH_RND_ERA_COMET) && (gArenaWork_0639 < BH_VEH_RND_SUBMERGE_MAX)) {
        gArenaWork_0639 = BH_VEH_RND_SUBMERGE_MAX;
    }
    if (gArenaWork_0639 < 0) {
        gArenaWork_0639 = 0;
    }
    if (gArenaWork_0639 > BH_VEH_RND_SUBMERGE_MAX) {
        gArenaWork_0639 = BH_VEH_RND_SUBMERGE_MAX;
    }
    gArenaWork_0639 += 1;

    if (player->type_id == 0U) {
        if (gArenaWork_0639 == BH_VEH_RND_SUBMERGE_MAX) {
            Comms_Routine_041(BH_VEH_RND_COMMS_HAZARD);
            player = BhVehRnd_GetActivePlayer();
        }
    } else if (gArenaWork_0639 < BH_VEH_RND_SUBMERGE_MAX) {
        gArenaWork_0639 = BH_VEH_RND_SUBMERGE_MAX;
    }

    if (gArenaWork_0639 >= BH_VEH_RND_SUBMERGE_ACTIVE) {
        void *player_raw = player;
        s32 *player_s32 = player_raw;

        if (gBhState_0004 != BH_VEH_RND_ERA_COMET) {
            WeaponsAnd_052(player_s32, BH_VEH_RND_DMG_8);
            player = BhVehRnd_GetActivePlayer();
        }
        if (gBhState_0004 == BH_VEH_RND_ERA_COMET) {
            WaveAnd_058(
                &player->pos_x,
                BH_VEH_RND_SFX_HAZARD_FE,
                player->pos_x,
                gArenaWork_0804,
                player->pos_z,
                BH_VEH_RND_SFX_PITCH_HALF
            );
            player = BhVehRnd_GetActivePlayer();
        }

        if (player->type_id == 0U) {
            (void)HudAnd_044(
                BH_VEH_RND_HUD_STAR_SCALE,
                BH_VEH_RND_HUD_STAR_SPREAD,
                BH_VEH_RND_HUD_STAR_LIFE,
                player->pos_x,
                player->pos_y,
                player->pos_z
            );
            if (gBhState_0004 == BH_VEH_RND_ERA_COMET) {
                if ((gBhState_0017 & 7U) == 0U) {
                    player = BhVehRnd_GetActivePlayer();
                    DestructiblesAnd_028(
                        player->pos_x,
                        player->pos_y,
                        player->pos_z,
                        BH_VEH_RND_FOOT_SPARK_RAD,
                        BH_VEH_RND_SPARK_KIND_4,
                        BH_VEH_RND_SPARK_CNT_FOOT,
                        BH_VEH_RND_SPARK_SPEED_FOOT,
                        BH_VEH_RND_SPARK_LIFE_200,
                        BH_VEH_RND_SPARK_R,
                        BH_VEH_RND_SPARK_G,
                        BH_VEH_RND_SPARK_B
                    );
                }
                player_raw = BhVehRnd_GetActivePlayer();
                player_s32 = player_raw;
                WeaponsAnd_052(player_s32, BH_VEH_RND_DMG_8);
                player = BhVehRnd_GetActivePlayer();
            }
        } else if (gBhState_0004 == BH_VEH_RND_ERA_COMET) {
            if ((gBhState_0017 & 7U) == 0U) {
                DestructiblesAnd_028(
                    player->pos_x,
                    (s16)(player->pos_y + BH_VEH_RND_VEH_SPARK_Y_OFF),
                    player->pos_z,
                    BH_VEH_RND_VEH_SPARK_RAD,
                    BH_VEH_RND_SPARK_KIND_4,
                    BH_VEH_RND_SPARK_CNT_VEH,
                    BH_VEH_RND_SPARK_SPEED_VEH,
                    BH_VEH_RND_SPARK_LIFE_200,
                    BH_VEH_RND_SPARK_R,
                    BH_VEH_RND_SPARK_G,
                    BH_VEH_RND_SPARK_B
                );
                player = BhVehRnd_GetActivePlayer();
            }
            player_raw = player;
            player_s32 = player_raw;
            WeaponsAnd_052(player_s32, BH_VEH_RND_DMG_40);
            player = BhVehRnd_GetActivePlayer();
        }
    }

    if (((u32)gArenaWork_0031 & BH_VEH_RND_ARENA_FLAG_HAZARD) != 0U) {
        if (player == NULL) {
            WeaponsAnd_052(NULL, BH_VEH_RND_DMG_4);
            player = BhVehRnd_GetActivePlayer();
        }
        if (gArenaWork_0639 >= BH_VEH_RND_SUBMERGE_ACTIVE) {
            void *player_raw = player;
            s32 *player_s32 = player_raw;

            WeaponsAnd_052(player_s32, BH_VEH_RND_DMG_8);
            player = BhVehRnd_GetActivePlayer();
        }
    }

    if (player->health_1C <= 0) {
        gArenaWork_0470 = BH_VEH_RND_GAMEOVER_STATE_3;
        player->slot_2E = (s16)(player->slot_2E - 5);
        player = BhVehRnd_GetActivePlayer();
        if (player->slot_2E < BH_VEH_RND_MIN_DEPTH_32) {
            player->slot_2E = BH_VEH_RND_MIN_DEPTH_32;
        }
    }

    gGameData_0267 = BH_VEH_RND_TIMER_40;
    return 0;
}

void VehiclePhysics_087(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehRndEntity *vehicle = veh_raw;
    s32 *veh_s32 = veh_raw;
    const BhVehRndVehicleType *veh_types = BhVehRnd_GetVehicleTypes();
    void *mode_raw = &gGameData_0270;
    const BhVehRndModeEntry *mode_table = mode_raw;
    u8 mode_idx = veh_types[vehicle->type_id].mode_table_idx_55;
    s16 speed_val = vehicle->speed_fixed;
    s16 abs_speed = (speed_val < 0) ? (s16)(-speed_val) : speed_val;
    f32 dmg_scale = BH_VEH_RND_IMPACT_MULT_LIGHT;

    if ((mode_idx != 0U) && (mode_table[mode_idx].pitch_speed_thresh_02 > 0)) {
        dmg_scale = BH_VEH_RND_IMPACT_MULT_HEAVY;
    }

    WeaponsAnd_052(veh_s32, (s16)(s32)(sqrtf((f32)(abs_speed + 1)) * dmg_scale));
    vehicle->rot_vel_yaw_22 = (s16)(vehicle->rot_vel_yaw_22 + (Core_Routine_037() & BH_VEH_RND_WOBBLE_MASK));
    vehicle->ang_vel_x_26 = (s16)(vehicle->ang_vel_x_26 + (Core_Routine_037() & BH_VEH_RND_WOBBLE_MASK));
    vehicle->ang_vel_y_24 = (s16)(vehicle->ang_vel_y_24 + (Core_Routine_037() & BH_VEH_RND_WOBBLE_MASK));
}

s32 VehiclePhysics_088(s16 pos_x, s16 pos_y, s16 pos_z, s16 height) {
    s16 bld_idx = VehiclePhysics_174((s8)(pos_x >> 8), (s8)(pos_z >> 8));
    void *blds_raw = &gBhState_0015;
    const BhVehRndBuildingSlot *buildings = blds_raw;
    const BhVehRndBuildingSlot *bld;
    s16 coord;
    s16 sub_cell;

    if (bld_idx == -1) {
        return 0;
    }

    bld = &buildings[bld_idx];
    if ((bld->era_06 != BH_VEH_RND_BLD_GLOBAL_ERA) && (gArenaWork_0685 != bld->era_06)) {
        return 0;
    }

    if ((pos_y + height) < bld->pos_y) {
        return 0;
    }

    coord = ((bld->flags_08 & BH_VEH_RND_BLD_FLAG_AXIS_X) != 0U) ? pos_x : pos_z;
    sub_cell = (s16)((coord & BH_VEH_RND_BYTE_MASK) >> 2);
    return (sub_cell < BH_VEH_RND_BLD_EDGE_MIN) || (sub_cell >= BH_VEH_RND_BLD_EDGE_MAX);
}

void VehiclePhysics_089(s16 *vehicle_words, s16 target_x, s16 target_y, s16 target_z) {
    void *veh_raw = vehicle_words;
    BhVehRndEntity *vehicle = veh_raw;
    f32 dx = (f32)(vehicle->pos_x - target_x);
    f32 dy = (f32)(vehicle->pos_y - target_y);
    f32 dz = (f32)(vehicle->pos_z - target_z);
    f32 dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));

    if (dist != 0.0f) {
        f32 nx = dx / dist;
        f32 ny = dy / dist;
        f32 nz = dz / dist;

        if ((vehicle->flags_20 & BH_VEH_RND_FLAG_GROUNDED) == 0U) {
            ny = 0.0f;
        } else if (ny > 0.0f) {
            ny *= 2.0f;
        }

        vehicle->vel_x = 0.0f;
        vehicle->vel_y = 0.0f;
        vehicle->vel_z = 0.0f;
        VehiclePhysics_034(
            vehicle_words,
            nx * BH_VEH_RND_REPEL_IMPULSE_GAIN,
            ny * BH_VEH_RND_REPEL_IMPULSE_GAIN,
            nz * BH_VEH_RND_REPEL_IMPULSE_GAIN
        );
    }
}

/* Matches 1-arg signature in bh_prototypes.h; internal callers use BhVehRnd_RepelFromVec3s. */
void VehiclePhysics_090(s16 *target_words) {
    BhVehRnd_RepelFromVec3s(NULL, target_words);
}

/* Matches 1-arg signature in bh_prototypes.h; internal callers use BhVehRnd_RepelFromFixedPos. */
void VehiclePhysics_091(s16 *target_words) {
    BhVehRnd_RepelFromFixedPos(NULL, target_words);
}

void VehiclePhysics_092(s16 *vehicle_words, s32 prop_idx) {
    void *veh_raw = vehicle_words;
    const BhVehRndEntity *vehicle = veh_raw;
    s16 target_x;
    s16 target_y;
    s16 target_z;

    if (prop_idx == -1) {
        target_x = (s16)(vehicle->pos_x + 1);
        target_y = vehicle->pos_y;
        target_z = vehicle->pos_z;
    } else {
        void *props_raw = &gArenaWork_0851;
        const BhVehRndPropSlot *props = props_raw;
        const BhVehRndPropSlot *prop = &props[prop_idx];

        if (prop->type_id >= BH_VEH_RND_PROP_BILLBOARD_MIN) {
            target_x = (s16)((prop->vtx[3].x + prop->vtx[1].x) / 2);
            target_y = (s16)((prop->vtx[3].y + prop->vtx[1].y) / 2);
            target_z = (s16)((prop->vtx[3].z + prop->vtx[1].z) / 2);
        } else {
            target_x = prop->pos_x;
            target_z = prop->pos_z;
            target_y = (s16)(PlayerControl_012(target_x, target_z) >> 8);
        }
    }

    VehiclePhysics_089(vehicle_words, target_x, target_y, target_z);
}

void VehiclePhysics_093(void) {
    gArenaWork_0544 = 0;
}

void VehiclePhysics_094(s8 cmd_type, s16 *arg_ptr) {
    void *queue_raw = &gArenaWork_0542;
    BhVehRndCollisionCmd *queue = queue_raw;
    BhVehRndCollisionCmd *entry = &queue[gArenaWork_0544];

    entry->cmd_type = (u8)cmd_type;
    gArenaWork_0544 += 1;
    entry->arg_word = BhVehRnd_PtrToWord(arg_ptr);
}

s32 VehiclePhysics_095(s16 *vehicle_words) {
    void *veh_raw = vehicle_words;
    BhVehRndEntity *vehicle = veh_raw;
    void *queue_raw = &gArenaWork_0542;
    const BhVehRndCollisionCmd *queue = queue_raw;
    const BhVehRndVehicleType *veh_types = BhVehRnd_GetVehicleTypes();
    const BhVehRndActorType *actor_types = BhVehRnd_GetActorTypes();
    s32 cmd_count = gArenaWork_0544;
    s32 needs_craft_reset = 0;
    s32 idx;

    for (idx = 0; idx < cmd_count; idx++) {
        const BhVehRndCollisionCmd *cmd = &queue[idx];
        void *arg_raw = BhVehRnd_AddrToPtr((uintptr_t)cmd->arg_word);
        s16 *arg_words = arg_raw;

        switch ((BhVehRndCollisionCmdId)cmd->cmd_type) {
        case BH_VEH_RND_CMD_REPEL_VEC3S:
            if (arg_words != NULL) {
                BhVehRnd_RepelFromVec3s(vehicle_words, arg_words);
            }
            break;

        case BH_VEH_RND_CMD_REPEL_DIRECT:
            if (arg_words != NULL) {
                const BhVehRndVec3s *pos = arg_raw;

                VehiclePhysics_089(vehicle_words, pos->x, pos->y, pos->z);
            }
            break;

        case BH_VEH_RND_CMD_REPEL_FIXED16:
            if (arg_words != NULL) {
                BhVehRnd_RepelFromFixedPos(vehicle_words, arg_words);
            }
            break;

        case BH_VEH_RND_CMD_REPEL_PROP:
            if (cmd->arg_word != 0U) {
                VehiclePhysics_092(vehicle_words, (s32)cmd->arg_word);
            }
            break;

        case BH_VEH_RND_CMD_CLEAR_FLAGS:
            vehicle->flags_20 = (u16)(vehicle->flags_20 & (u16)(~cmd->arg_word));
            break;

        case BH_VEH_RND_CMD_SET_FLAGS:
            vehicle->flags_20 = (u16)(vehicle->flags_20 | (u16)cmd->arg_word);
            break;

        case BH_VEH_RND_CMD_SNAP_SURFACE:
            vehicle->flags_20 = (u16)((vehicle->flags_20 | BH_VEH_RND_FLAG_SURFACE_SNAP) & ~BH_VEH_RND_FLAG_GROUNDED);
            AlienHarvesters_113(vehicle_words, (f32)(s32)cmd->arg_word);
            if (vehicle->vel_y < 0.0f) {
                vehicle->vel_y = 0.0f;
            }
            if ((gBhState_0004 == BH_VEH_RND_ERA_GREECE) && (vehicle->type_id == BH_VEH_RND_VEH_TYPE_CRAFT_0E)) {
                needs_craft_reset = 1;
                AlienHarvesters_136(vehicle_words);
            }
            break;

        case BH_VEH_RND_CMD_CLEAR_SURFACE_BIT:
            vehicle->flags_20 = (u16)(vehicle->flags_20 & ~BH_VEH_RND_FLAG_SURFACE_SNAP);
            gArenaWork_0031 |= BH_VEH_RND_ARENA_FLAG_200000;
            break;

        case BH_VEH_RND_CMD_SNAP_Y_ZERO_VEL:
            AlienHarvesters_113(vehicle_words, (f32)(s32)cmd->arg_word);
            vehicle->vel_y = 0.0f;
            if ((gBhState_0004 == BH_VEH_RND_ERA_GREECE) && (vehicle->type_id == BH_VEH_RND_VEH_TYPE_CRAFT_0E)) {
                needs_craft_reset = 1;
                AlienHarvesters_136(vehicle_words);
            }
            break;

        case BH_VEH_RND_CMD_ACTOR_IMPACT:
            {
                f32 horiz_speed = BhVehRnd_GetHorizSpeed(vehicle_words);
                u16 veh_mass = veh_types[vehicle->type_id].mass_32;
                u16 eff_mass = (veh_mass >= BH_VEH_RND_IMPACT_MASS_THRESH) ? veh_mass : BH_VEH_RND_IMPACT_MASS_MIN;
                const BhVehRndActorSlot *target_actor = arg_raw;

                if (((f64)BhVehRnd_GetHorizSpeed(vehicle_words) > BH_VEH_RND_IMPACT_SPEED_MIN_D) &&
                    (actor_types[target_actor->type_id].speed_scale_32 < BH_VEH_RND_IMPACT_ACTOR_MASS_MAX)) {
                    (void)CameraAnd_063(
                        arg_words,
                        (s16)(s32)(((f64)((f32)eff_mass * horiz_speed)) / BH_VEH_RND_IMPACT_DMG_DIV_D),
                        AlienHarvesters_105(vehicle_words)
                    );
                }

                CameraAnd_003(
                    arg_words,
                    vehicle_words,
                    (s16)(veh_types[vehicle->type_id].mass_32 * vehicle->speed_fixed),
                    vehicle->move_yaw
                );
                if (gBhState_0109 >= BH_VEH_RND_SHIELD_TIMER_MIN) {
                    CameraAnd_003(
                        arg_words,
                        vehicle_words,
                        BH_VEH_RND_SHIELD_IMPULSE,
                        (s16)(-target_actor->move_yaw)
                    );
                }
                if (target_actor->type_id >= BH_VEH_RND_ACTOR_TYPE_NON_SOLID_MAX) {
                    AlienHarvesters_111(vehicle_words, (f32)((f64)vehicle->forward_speed * 0.5));
                }
            }
            break;

        case BH_VEH_RND_CMD_ACTOR_CRUSH:
            (void)CameraAnd_063(arg_words, BH_VEH_RND_CRUSH_DAMAGE, vehicle->yaw);
            break;

        default:
            break;
        }
    }

    return needs_craft_reset;
}

s16 *VehiclePhysics_096(s16 *vehicle_words, s32 check_only) {
    void *veh_raw = vehicle_words;
    const BhVehRndEntity *vehicle = veh_raw;
    void *actors_raw = &gBhState_0007;
    const BhVehRndActorSlot *actors = actors_raw;
    void *vehicles_raw = &gBhState_0011;
    const BhVehRndEntity *vehicles = vehicles_raw;
    void *scan_start_raw = &gBhState_0443;
    BhVehRndActorSlot *actor = scan_start_raw;
    const BhVehRndActorType *actor_types = BhVehRnd_GetActorTypes();
    s32 remaining;

    for (remaining = BH_VEH_RND_ACTOR_SCAN_MAX_IDX; remaining >= 0; remaining--, actor--) {
        u32 flags = actor->flags_20;
        u8 actor_type_id = actor->type_id;
        void *actor_raw = actor;
        s16 *actor_words = actor_raw;

        if (((flags & BH_VEH_RND_ACTOR_ACTIVE_MASK) == 0U) ||
            (((flags & BH_VEH_RND_ACTOR_DEAD_BIT) != 0U) &&
             (actor_type_id != BH_VEH_RND_ACTOR_TYPE_1A) &&
             (actor_type_id != BH_VEH_RND_ACTOR_TYPE_1B))) {
            continue;
        }

        if ((actor_types[actor_type_id].flags_54 & BH_VEH_RND_ATYPE_FLAG_SOLID) == 0U) {
            continue;
        }

        if ((BhVehRnd_CheckActorOverlap(actor_words, vehicle_words) == 0) ||
            (VehiclePhysics_082(vehicle_words, actor_words) == 0)) {
            continue;
        }

        if ((actor_type_id < BH_VEH_RND_ACTOR_TYPE_NON_SOLID_MAX) || (actor_type_id == BH_VEH_RND_ACTOR_TYPE_20)) {
            if (check_only == 0) {
                s32 actor_idx = (s32)(actor - actors);
                s32 vehicle_idx = (s32)(vehicle - vehicles);

                (void)WorldGrid_064((u8)(actor_idx & BH_VEH_RND_BYTE_MASK), vehicle_idx & BH_VEH_RND_BYTE_MASK);
            }
            continue;
        }

        if (check_only == 0) {
            VehiclePhysics_094(BH_VEH_RND_CMD_ACTOR_IMPACT, actor_words);
        }
        if ((vehicle->flags_20 & BH_VEH_RND_FLAG_GROUNDED) == 0U) {
            return BhVehRnd_CodeToS16Ptr(BH_VEH_RND_HIT_RET_UNGROUNDED);
        }
        if (check_only == 0) {
            VehiclePhysics_094(BH_VEH_RND_CMD_REPEL_VEC3S, actor_words);
        }
        return BhVehRnd_CodeToS16Ptr(BH_VEH_RND_HIT_RET_GROUNDED);
    }

    return NULL;
}
