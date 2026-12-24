/* Active actor rendering, throttled/per-frame actor simulation, and actor-to-terrain/vehicle/actor collision resolution. */
#include "game_api.h"
#include "world/world_grid_and_sectors_state.h"

STATIC_ASSERT(sizeof(BhWgGfxCmd) == 8, "BhWgGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhWgLodPreset) == 0x12, "BhWgLodPreset must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhWgLookAt) == 0x20, "BhWgLookAt must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhWgActorLodDlRow) == 0x104, "BhWgActorLodDlRow must be 0x104 bytes");
STATIC_ASSERT(sizeof(BhWgPartNode) == 0x10, "BhWgPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(WorldGridAndBhWgActorSlot) == 0x50, "BhWgActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhWgColliderProps) == 0x3C, "BhWgColliderProps must be 0x3C bytes");
STATIC_ASSERT(sizeof(BhWgActorType) == 0x68, "BhWgActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhWgVehicleType) == 0x70, "BhWgVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhWgVehicleSlot) == 0x5C, "BhWgVehicleSlot must be 0x5C bytes");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *BhWg_AddrToPtr(u32 addr) {
    BhWgAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual/segment address without casts. */
static u32 BhWg_PtrToAddr(const void *ptr) {
    BhWgAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Returns the base pointer to the 0x50-byte actor pool at gBhState_0007. */
static WorldGridAndBhWgActorSlot *BhWg_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhWgActorType *BhWg_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x5C-byte vehicle pool at gBhState_0011. */
static BhWgVehicleSlot *BhWg_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static const BhWgVehicleType *BhWg_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part pool at gArenaWork_0002. */
static BhWgPartNode *BhWg_GetPartNodes(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Appends an 8-byte display list command to gBhState_0023. */
static void BhWg_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhWg_AddrToPtr(gBhState_0023);
    BhWgGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhWgGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Invokes guRotateRPY at its binary guLookAtReflect ABI (11 arguments). */
static void BhWg_LookAtReflect(
    void *mtx,
    BhWgLookAt *lookat,
    f32 eye_x,
    f32 eye_y,
    f32 eye_z,
    f32 at_x,
    f32 at_y,
    f32 at_z,
    f32 up_x,
    f32 up_y,
    f32 up_z
) {
    BhWgFnBridge bridge;

    bridge.sdk_rotate_rpy_fn = guRotateRPY;
    bridge.lookat_reflect_fn(mtx, lookat, eye_x, eye_y, eye_z, at_x, at_y, at_z, up_x, up_y, up_z);
}

/* Invokes WorldGrid_056 using its single-argument u8 binary ABI. */
static void BhWg_CallWorldGrid056(u8 actor_idx) {
    BhWgFnBridge bridge;

    bridge.wg056_proto_fn = WorldGrid_056;
    bridge.wg056_u8_fn(actor_idx);
}

/* Invokes a guest-addressed single-argument actor AI callback. */
static void BhWg_CallActorAi(u32 fn_addr, s32 actor_idx) {
    BhWgAddrConv conv = { 0 };

    conv.addr = (uintptr_t)fn_addr;
    conv.ai_fn(actor_idx);
}

/* Invokes a guest-addressed three-argument actor impact callback. */
static void BhWg_CallActorHit(u32 fn_addr, s32 actor_idx, s32 damage, s32 hit_kind) {
    BhWgAddrConv conv = { 0 };

    conv.addr = (uintptr_t)fn_addr;
    conv.hit_fn(actor_idx, damage, hit_kind);
}

/* Emits RDP texture setup commands for pass-1 soldier/humanoid rendering. */
static void BhWg_EmitSoldierTileSetup(u32 timg_addr) {
    BhWg_EmitGfxCmd(BH_WGS_GFX_SETTIMG_CI8_16, timg_addr);
    BhWg_EmitGfxCmd(BH_WGS_GFX_SETTILE_LOAD, BH_WGS_TILE_0_DESC);
    BhWg_EmitGfxCmd(BH_WGS_GFX_RDPLOADSYNC, 0U);
    BhWg_EmitGfxCmd(BH_WGS_GFX_LOADBLOCK, BH_WGS_LOADBLOCK_16X16);
    BhWg_EmitGfxCmd(BH_WGS_GFX_RDPTILESYNC, 0U);
    BhWg_EmitGfxCmd(BH_WGS_GFX_SETTILE_DRAW, BH_WGS_TILE_0_DESC);
}

/* Emits both primary and environment color commands for translucent pass-2 actors. */
static void BhWg_EmitEnergyColors(u32 prim_rgba, u32 env_rgba) {
    BhWg_EmitGfxCmd(BH_WGS_GFX_PRIM_COLOR_0, prim_rgba);
    BhWg_EmitGfxCmd(BH_WGS_GFX_PRIM_COLOR_1, prim_rgba);
    BhWg_EmitGfxCmd(BH_WGS_GFX_ENV_COLOR_0, env_rgba);
    BhWg_EmitGfxCmd(BH_WGS_GFX_ENV_COLOR_1, env_rgba);
}

/* Resolves the collider property descriptor for either an actor (0x68) or vehicle (0x70) entity. */
static BhWgColliderProps *BhWg_GetEntityCollider(s16 *entity_words) {
    void *ent_raw = entity_words;
    const BhWgEntity *ent = ent_raw;

    if (ent->mode_tag_0D == BH_WGS_VEHICLE_MODE_TAG) {
        void *vtypes_raw = &gArenaWork_0017;
        BhWgVehicleType *vtypes = vtypes_raw;
        void *vraw = &vtypes[ent->type_id];

        return vraw;
    } else {
        void *atypes_raw = &gArenaWork_0010;
        BhWgActorType *atypes = atypes_raw;
        void *araw = &atypes[ent->type_id];

        return araw;
    }
}

/* Shared overlap test matching WorldGrid_041's assembly return behavior without UB. */
static s32 BhWg_CheckEntityOverlap(s16 *actor_words, s16 *other_words) {
    void *other_raw = other_words;
    const BhWgEntity *other_ent = other_raw;
    BhWgColliderProps *props_a = BhWg_GetEntityCollider(actor_words);
    BhWgColliderProps *props_b;
    s32 saved_group_a;
    s32 saved_group_b;
    s32 overlap;

    if (other_ent->mode_tag_0D == BH_WGS_VEHICLE_MODE_TAG) {
        void *vtypes_raw = &gArenaWork_0017;
        BhWgVehicleType *vtypes = vtypes_raw;
        void *vraw = &vtypes[other_ent->type_id];

        props_b = vraw;
    } else {
        void *atypes_raw = &gArenaWork_0010;
        BhWgActorType *atypes = atypes_raw;
        void *araw = &atypes[other_ent->type_id];

        props_b = araw;
    }

    saved_group_a = props_a->col_group_08;
    saved_group_b = props_b->col_group_08;
    overlap = WorldGrid_040(actor_words, props_a, other_words, props_b);
    props_a->col_group_08 = saved_group_a;
    props_b->col_group_08 = saved_group_b;
    return overlap;
}

/* Selects the LOD tier (0..3) and animation frame index for a soldier/humanoid actor. */
static s16 BhWg_SelectSoldierLodAndFrame(WorldGridAndBhWgActorSlot *actor, u8 actor_idx, s32 *out_lod) {
    f32 dx = (f32)actor->pos_x - (gBhConstFlt_0062 * BH_WGS_POS_WORLD_SCALE);
    f32 dy = (f32)actor->pos_y - (gBhConstFlt_0063 * BH_WGS_POS_WORLD_SCALE);
    f32 dz = (f32)actor->pos_z - (gBhConstFlt_0064 * BH_WGS_POS_WORLD_SCALE);
    f32 dist = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    s16 frame = BH_WGS_ANIM_FRAME_DEFAULT;
    u32 flags = actor->flags_20;
    u8 subtype;

    if (dist < BH_WGS_LOD_DIST_0) {
        *out_lod = 0;
    } else if (dist < BH_WGS_LOD_DIST_1) {
        *out_lod = 1;
    } else if (dist < BH_WGS_LOD_DIST_2) {
        *out_lod = 2;
    } else {
        *out_lod = 3;
    }

    if ((flags & BH_WGS_ACTOR_FLAG_EXPLODING) != 0U) {
        return frame;
    }

    subtype = actor->subtype_24;
    if (((flags & BH_WGS_ACTOR_FLAG_AIRBORNE) != 0U) ||
        (subtype == BH_WGS_ACTOR_SUBTYPE_3) ||
        (subtype == BH_WGS_ACTOR_SUBTYPE_4) ||
        (subtype == BH_WGS_ACTOR_SUBTYPE_1D)) {
        frame = (s16)((((u32)actor_idx + gBhState_0017) & 0xEU) >> 1) + 0x10;
    } else if ((flags & BH_WGS_ACTOR_FLAG_DYING_1) != 0U) {
        frame = BH_WGS_ANIM_FRAME_DEFAULT;
    } else if (subtype == BH_WGS_ACTOR_SUBTYPE_1) {
        frame = (s16)((((u32)actor_idx + gBhState_0017) & 0x1CU) >> 2) + 0x38;
    } else if ((s32)actor->pos_y < (gArenaWork_0009 - BH_WGS_WATER_SUBMERGE_OFFSET)) {
        frame = (s16)((((u32)actor_idx + gBhState_0017) & 0xEU) >> 1) + 0x30;
    } else if (actor->speed_fixed == 0x40) {
        frame = (s16)((((u32)actor_idx + gBhState_0017) / 3U) & 7U);
    } else if ((((flags & BH_WGS_ACTOR_FLAG_ARMED) != 0U) && ((flags & BH_WGS_ACTOR_FLAG_SHOOT_READY) != 0U)) ||
               (subtype == BH_WGS_ACTOR_SUBTYPE_10)) {
        u8 gun_tick;

        if (gBhState_0068 != BH_WGS_GAME_MODE_PAUSE) {
            actor->gun_anim_36 = (u8)(actor->gun_anim_36 + 1U);
        }
        gun_tick = actor->gun_anim_36;
        if (gun_tick == BH_WGS_ANIM_GUN_DRAW_LIMIT) {
            actor->gun_anim_36 = BH_WGS_ANIM_GUN_DRAW_RESET;
            gun_tick = BH_WGS_ANIM_GUN_DRAW_RESET;
        }
        frame = (s16)(((s32)gun_tick / 2) + 0x18);
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    } else if (actor->speed_fixed == 0) {
        frame = 0;
    } else if ((actor->anim_phase_26 == 0U) || (subtype != 0U)) {
        frame = (s16)((((u32)actor_idx + gBhState_0017) & 0xEU) >> 1) + 8;
    } else {
        frame = (s16)((((u32)actor_idx + gBhState_0017) & 0xEU) >> 1) + 0x28;
    }

    return frame;
}

/* Computes an actor's new turn-rate-scaled avoidance timer after setting target_yaw_2A. */
static s16 BhWg_ComputeTurnTimer(const WorldGridAndBhWgActorSlot *actor, const BhWgActorType *actor_types) {
    s16 turn_rate = actor_types[actor->type_id].turn_rate_42;

    if (turn_rate != 0) {
        s16 delta = (s16)(actor->target_yaw_2A - actor->move_yaw);
        s16 abs_delta = (delta < 0) ? (s16)(-delta) : delta;

        return (s16)((abs_delta / turn_rate) + BH_WGS_TURN_TIME_BIAS);
    }

    return 1;
}

/* Clears negative vertical velocity on landing impact if moving toward the colliding actor. */
static void BhWg_ClampVerticalImpact(WorldGridAndBhWgActorSlot *actor, s16 dy) {
    s32 dy_sign = (dy < 0) ? -1 : 1;
    s32 pitch_sign = (actor->pitch_10 < 0) ? -1 : 1;

    if (pitch_sign == dy_sign) {
        actor->pitch_10 = 0;
    }
}

void WorldGrid_037(void) {
    WorldGridAndBhWgActorSlot *actors = BhWg_GetActors();
    const BhWgActorType *actor_types = BhWg_GetActorTypes();
    void *active_raw = &gArenaWork_0223;
    const u8 *active_indices = active_raw;
    void *render_raw = &gArenaWork_0069;
    const u8 *render_indices = render_raw;
    void *lookat_raw = &gArenaWork_0224;
    BhWgLookAt *lookat_pool = lookat_raw;
    void *cam_raw = BhWg_AddrToPtr(gBhState_0214);
    const BhWgPlayerCamState *cam = cam_raw;
    void *rot_src_raw = &gGameData_0046;
    const Vec3s *rot_src = rot_src_raw;
    void *lod_src_raw = &gGameData_0047;
    const BhWgLodPreset *lod_src = lod_src_raw;
    void *scale_a_raw = &gGameData_0048;
    const Vec3s *scale_a_src = scale_a_raw;
    void *scale_b_raw = &gGameData_0049;
    const Vec3s *scale_b_src = scale_b_raw;
    void *lod_tbl_raw = &gGameData_0039;
    const BhWgActorLodDlRow *lod_dls = lod_tbl_raw;
    void *wobble_scale_raw = &gBhConst_0186;
    Vec3s *wobble_scale = wobble_scale_raw;
    s16 has_pass1 = 0;
    s16 has_pass2 = 0;
    Vec3s rot = *rot_src;
    BhWgLodPreset unused_lod = *lod_src;
    Vec3s scale_a = *scale_a_src;
    Vec3s scale_b = *scale_b_src;
    s32 tex_mode = 0;
    u32 base_timg = BhWg_PtrToAddr(gRspSegment_0114);
    u32 active_count;
    u32 i;
    s32 idx;

    (void)unused_lod;

    BhWg_EmitGfxCmd(BH_WGS_GFX_CLR_GEOM_MODE, BH_WGS_GEOM_ZBUFFER);
    BhWg_EmitGfxCmd(BH_WGS_GFX_SET_OTHERMODE_H, BH_WGS_OTHERMODE_H_INIT);
    BhWg_EmitGfxCmd(BH_WGS_GFX_SET_OTHERMODE_L, BH_WGS_OTHERMODE_L_OPAQUE);
    BhWg_EmitGfxCmd(BH_WGS_GFX_SETCOMBINE_HI, BH_WGS_COMBINE_LO_STD);
    BhWg_EmitGfxCmd(BH_WGS_GFX_TEXTURE, BH_WGS_TEXTURE_SCALE_HALF);

    active_count = gArenaWork_0230;
    for (i = 0U; i < active_count; i++) {
        u8 actor_idx = active_indices[i];
        WorldGridAndBhWgActorSlot *actor = &actors[actor_idx];
        u32 flags = actor->flags_20;

        if (((flags & BH_WGS_ACTOR_FLAG_SLEEPING) == 0U) ||
            ((flags & BH_WGS_ACTOR_FLAG_WALKER_ACTIVE) != 0U)) {
            u8 type_id = actor->type_id;

            if (type_id != 0U) {
                const BhWgActorType *type_info = &actor_types[type_id];

                if ((gBhState_0039 != BH_WGS_SUBSTATE_CUTSCENE) &&
                    (PlayerControl_021(
                        actor->pos_x,
                        actor->pos_z,
                        (u16)(((s32)type_info->radius_0C + 0x100) & BH_WGS_HALFWORD_MASK),
                        (s16)(s32)cam->pos_x,
                        (s16)(s32)cam->pos_z,
                        BH_WGS_QUARTER_TURN - (s32)gBhState_0416
                    ) == 0)) {
                    actor->flags_20 &= ~BH_WGS_ACTOR_FLAG_VISIBLE;
                } else {
                    actor->flags_20 |= BH_WGS_ACTOR_FLAG_VISIBLE;
                    if (type_id == BH_WGS_ACTOR_TYPE_SOLDIER) {
                        has_pass1 = 1;
                    } else if ((type_id == BH_WGS_ACTOR_TYPE_ENERGY_ORB) ||
                               (type_id == BH_WGS_ACTOR_TYPE_PHASE_20)) {
                        has_pass2 = 1;
                    } else {
                        u32 type_flags = type_info->flags_54;

                        if ((type_flags & BH_WGS_TYPE_FLAG_LOOKAT_REFLECT) != 0U) {
                            BhWgLookAt *lookat = &lookat_pool[i];
                            void *mtx_ptr = BhWg_AddrToPtr((u32)gBhState_0024);

                            BhWg_LookAtReflect(
                                mtx_ptr,
                                lookat,
                                gBhConstFlt_0062,
                                gBhConstFlt_0063,
                                gBhConstFlt_0064,
                                (f32)actor->pos_x / BH_WGS_POS_WORLD_SCALE,
                                (f32)actor->pos_y / BH_WGS_POS_WORLD_SCALE,
                                (f32)actor->pos_z / BH_WGS_POS_WORLD_SCALE,
                                0.0f,
                                1.0f,
                                0.0f
                            );
                            BhWg_EmitGfxCmd(BH_WGS_GFX_MOVEMEM_LOOKAT_X, BhWg_PtrToAddr(lookat->light_x));
                            BhWg_EmitGfxCmd(BH_WGS_GFX_MOVEMEM_LOOKAT_Y, BhWg_PtrToAddr(lookat->light_y));
                            BhWg_EmitGfxCmd(BH_WGS_GFX_PRIM_COLOR_0, BH_WGS_COLOR_WHITE);
                            BhWg_EmitGfxCmd(BH_WGS_GFX_PRIM_COLOR_1, BH_WGS_COLOR_WHITE);
                            BhWg_EmitGfxCmd(BH_WGS_GFX_ENV_COLOR_0, BH_WGS_COLOR_GREY_REFLECT);
                            BhWg_EmitGfxCmd(BH_WGS_GFX_ENV_COLOR_1, BH_WGS_COLOR_GREY_REFLECT);
                        }

                        if ((type_flags & BH_WGS_TYPE_FLAG_ZBUFFER) != 0U) {
                            BhWg_EmitGfxCmd(BH_WGS_GFX_SET_GEOM_MODE, BH_WGS_GEOM_ZBUFFER);
                        }
                        if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_DAMAGE_FLASH) != 0U) {
                            GameLoop_009(0xFF, 0x32, 0);
                        }
                        if (type_id == BH_WGS_ACTOR_TYPE_HARVESTER_12) {
                            AlienHarvesters_031((s16)actor_idx);
                        } else {
                            WorldGrid_035((s32)actor_idx);
                        }
                        if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_DAMAGE_FLASH) != 0U) {
                            GameLoop_008();
                        }
                        if ((type_flags & BH_WGS_TYPE_FLAG_ZBUFFER) != 0U) {
                            BhWg_EmitGfxCmd(BH_WGS_GFX_CLR_GEOM_MODE, BH_WGS_GEOM_ZBUFFER);
                        }
                        if (((type_flags & BH_WGS_TYPE_FLAG_HAS_TIMER_FX) != 0U) &&
                            (actor->timer_48 != 0) &&
                            ((actor->flags_20 & BH_WGS_ACTOR_FLAG_EXPLODING) == 0U)) {
                            WorldGrid_034((s32)actor_idx);
                        }
                    }
                }
            }
        }
        active_count = gArenaWork_0230;
    }

    BhWg_EmitGfxCmd(BH_WGS_GFX_MTX_NOPUSH, BhWg_PtrToAddr(&gBhConst_0179) & BH_WGS_PHYS_ADDR_MASK);

    if (has_pass1 != 0) {
        s32 pass1_count = (s32)gArenaWork_0070;

        BhWg_EmitGfxCmd(BH_WGS_GFX_RDPPIPESYNC, 0U);
        BhWg_EmitGfxCmd(BH_WGS_GFX_CLR_GEOM_MODE, BH_WGS_GEOM_LIGHTING);
        BhWg_EmitGfxCmd(BH_WGS_GFX_SET_GEOM_MODE, BH_WGS_GEOM_ZBUFFER);
        BhWg_EmitGfxCmd(BH_WGS_GFX_NUM_LIGHTS_1, BH_WGS_NUM_LIGHTS_VAL);
        BhWg_EmitGfxCmd(BH_WGS_GFX_MOVEMEM_LIGHT_1, BhWg_PtrToAddr(&gGameData_0038));
        BhWg_EmitGfxCmd(BH_WGS_GFX_MOVEMEM_LIGHT_2, BhWg_PtrToAddr(&gGameData_0037));
        BhWg_EmitGfxCmd(BH_WGS_GFX_SET_OTHERMODE_H, 0U);
        BhWg_EmitSoldierTileSetup(base_timg);
        BhWg_EmitGfxCmd(BH_WGS_GFX_SETTILE_ALPHA_LOAD, BH_WGS_TILE_2_DESC);
        BhWg_EmitGfxCmd(BH_WGS_GFX_SETTILESIZE, BH_WGS_TILESIZE_TILE2);
        BhWg_EmitGfxCmd(BH_WGS_GFX_SETTILE_ALPHA_DRAW, BH_WGS_TILE_1_DESC);
        BhWg_EmitGfxCmd(BH_WGS_GFX_SETTILE_DRAW, BH_WGS_TILE_0_DESC);
        BhWg_EmitGfxCmd(BH_WGS_GFX_SETTILESIZE, BH_WGS_TILESIZE_TILE1);

        if (pass1_count > 0) {
            for (idx = 0; idx < pass1_count; idx++) {
                u8 actor_idx = render_indices[idx];
                WorldGridAndBhWgActorSlot *actor = &actors[actor_idx];
                u32 flags = actor->flags_20;

                if (((flags & BH_WGS_ACTOR_FLAG_ACTIVE_PAIR) != 0U) &&
                    (actor->subtype_24 != BH_WGS_ACTOR_SUBTYPE_13) &&
                    ((flags & BH_WGS_ACTOR_FLAG_VISIBLE) != 0U)) {
                    Vec3s pos;
                    s32 lod = 0;
                    s16 frame;
                    u8 subtype = actor->subtype_24;
                    void *mtx_ptr;

                    BhWg_EmitGfxCmd(BH_WGS_GFX_RDPPIPESYNC, 0U);
                    if ((subtype == BH_WGS_ACTOR_SUBTYPE_1) || (subtype == BH_WGS_ACTOR_SUBTYPE_1D)) {
                        if (tex_mode == 0) {
                            BhWg_EmitSoldierTileSetup(BhWg_PtrToAddr(gRspSegment_0116));
                            tex_mode = 1;
                        }
                        BhWg_EmitGfxCmd(BH_WGS_GFX_SETTIMG_CI8_16, BhWg_PtrToAddr(gRspSegment_0115));
                    } else {
                        if (tex_mode == 1) {
                            BhWg_EmitSoldierTileSetup(base_timg);
                            tex_mode = 0;
                        }
                        BhWg_EmitGfxCmd(
                            BH_WGS_GFX_SETTIMG_CI8_16,
                            BhWg_PtrToAddr(&gRspSegment_0113[((s32)actor_idx % BH_WGS_TEX_VARIANT_COUNT) << 9])
                        );
                    }
                    BhWg_EmitGfxCmd(BH_WGS_GFX_RDPLOADSYNC, 0U);
                    BhWg_EmitGfxCmd(BH_WGS_GFX_LOADBLOCK, BH_WGS_LOADBLOCK_16X16);

                    pos.x = actor->pos_x;
                    pos.y = actor->pos_y;
                    pos.z = actor->pos_z;
                    rot.x = (s16)(BH_WGS_QUARTER_TURN - actor->move_yaw);
                    frame = BhWg_SelectSoldierLodAndFrame(actor, actor_idx, &lod);

                    mtx_ptr = BhWg_AddrToPtr((u32)gBhState_0024);
                    if ((subtype == BH_WGS_ACTOR_SUBTYPE_14) ||
                        (subtype == BH_WGS_ACTOR_SUBTYPE_4) ||
                        (subtype == BH_WGS_ACTOR_SUBTYPE_B) ||
                        (subtype == BH_WGS_ACTOR_SUBTYPE_C)) {
                        Render_Routine_003(&pos.x, &rot.x, &scale_a.x, mtx_ptr);
                    } else {
                        Render_Routine_003(&pos.x, &rot.x, &scale_b.x, mtx_ptr);
                    }

                    BhWg_EmitGfxCmd(BH_WGS_GFX_MTX_PUSH, (u32)gBhState_0024 & BH_WGS_PHYS_ADDR_MASK);
                    gBhState_0024 += BH_WGS_MTX_SIZE_BYTES;
                    if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_DAMAGE_FLASH) != 0U) {
                        GameLoop_009(0xFF, 0xFF, 0xFF);
                    }
                    BhWg_EmitGfxCmd(BH_WGS_GFX_DL, lod_dls[lod].dls[frame]);
                    if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_DAMAGE_FLASH) != 0U) {
                        GameLoop_008();
                    }
                    BhWg_EmitGfxCmd(BH_WGS_GFX_POP_MTX, 0U);
                    pass1_count = (s32)gArenaWork_0070;
                }
            }
        }
        BhWg_EmitGfxCmd(BH_WGS_GFX_SET_GEOM_MODE, BH_WGS_GEOM_LIGHTING);
    }

    BhWg_EmitGfxCmd(BH_WGS_GFX_RDPPIPESYNC, 0U);
    BhWg_EmitGfxCmd(BH_WGS_GFX_SET_OTHERMODE_H, 0U);

    if (has_pass2 != 0) {
        s32 pass2_start = (s32)gArenaWork_0070;
        s32 pass2_end = (s32)gArenaWork_0220;

        BhWg_EmitGfxCmd(BH_WGS_GFX_DL, BhWg_PtrToAddr(&gBhConst_0183));
        BhWg_EmitGfxCmd(
            BH_WGS_GFX_SETTIMG_IA_16,
            (BhWg_PtrToAddr(gRspSegment_0110) + ((gBhState_0017 % BH_WGS_WOBBLE_TEX_FRAMES) << 9)) & BH_WGS_PHYS_ADDR_MASK
        );
        BhWg_EmitGfxCmd(BH_WGS_GFX_SET_OTHERMODE_L, BH_WGS_OTHERMODE_L_XLU);
        BhWg_EmitGfxCmd(BH_WGS_GFX_SET_GEOM_MODE, BH_WGS_GEOM_ZBUFFER);

        for (idx = pass2_start; idx < pass2_end; idx++) {
            u8 actor_idx = render_indices[idx];
            WorldGridAndBhWgActorSlot *actor = &actors[actor_idx];
            u32 flags = actor->flags_20;

            if ((actor->type_id != 0U) &&
                ((flags & BH_WGS_ACTOR_FLAG_ACTIVE_PAIR) != 0U) &&
                ((flags & BH_WGS_ACTOR_FLAG_VISIBLE) != 0U)) {
                f32 scale_factor = 1.0f;
                s16 wobble_delta;
                s32 half_delta;
                Vec3s saved_scale;

                if ((flags & BH_WGS_ACTOR_FLAG_EXPLODING) != 0U) {
                    wobble_delta = BH_WGS_WOBBLE_DEATH_SCALE;
                } else if ((flags & BH_WGS_ACTOR_FLAG_DYING_1) != 0U) {
                    wobble_delta = (s16)(actor->state_timer_2C * BH_WGS_WOBBLE_TIMER_MULT);
                } else {
                    u16 wobble_angle = (u16)(((u32)actor_idx + gBhState_0017) << BH_WGS_WOBBLE_ANGLE_SHIFT);

                    wobble_delta = (s16)(s32)(((f64)(f32)sins(wobble_angle) / BH_WGS_TRIG_SCALE) * BH_WGS_WOBBLE_AMPLITUDE);
                }

                saved_scale = *wobble_scale;
                half_delta = (s32)wobble_delta >> 1;
                wobble_scale->y = (s16)(saved_scale.y + wobble_delta);
                wobble_scale->x = (s16)(saved_scale.x - half_delta);
                wobble_scale->z = (s16)(saved_scale.z - half_delta);

                if (actor->type_id == BH_WGS_ACTOR_TYPE_PHASE_20) {
                    scale_factor = (f32)((f64)(3 - (s32)actor->anim_phase_26) * BH_WGS_PHASE20_SCALE_HALF);
                }

                if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_DAMAGE_FLASH) != 0U) {
                    BhWg_EmitEnergyColors(BH_WGS_COLOR_WHITE, BH_WGS_COLOR_FLASH_ENV);
                } else if (actor->type_id == BH_WGS_ACTOR_TYPE_PHASE_20) {
                    BhWg_EmitEnergyColors(BH_WGS_COLOR_PHASE20_PRIM, BH_WGS_COLOR_PHASE20_ENV);
                } else {
                    BhWg_EmitEnergyColors(BH_WGS_COLOR_ENERGY_PRIM, BH_WGS_COLOR_ENERGY_ENV);
                }

                wobble_scale->x = (s16)(s32)((f32)wobble_scale->x * scale_factor);
                wobble_scale->y = (s16)(s32)((f32)wobble_scale->y * scale_factor);
                wobble_scale->z = (s16)(s32)((f32)wobble_scale->z * scale_factor);
                WorldGrid_035((s32)actor_idx);
                *wobble_scale = saved_scale;
            }
            pass2_end = (s32)gArenaWork_0220;
        }

        BhWg_EmitGfxCmd(BH_WGS_GFX_DL, BhWg_PtrToAddr(&gBhConst_0182));
        BhWg_EmitGfxCmd(BH_WGS_GFX_CLR_GEOM_MODE, BH_WGS_GEOM_ZBUFFER);
    }

    for (idx = BH_WGS_ACTOR_RESET_END_IDX; idx > 0; idx--) {
        actors[idx].flags_20 &= ~BH_WGS_ACTOR_FLAG_DAMAGE_FLASH;
    }
}

void WorldGrid_038(void) {
    WorldGridAndBhWgActorSlot *actors = BhWg_GetActors();
    const BhWgActorType *actor_types = BhWg_GetActorTypes();
    s32 actor_idx = (s32)(gBhState_0017 & 3U);

    for (; actor_idx < BH_WGS_ACTOR_POOL_LIMIT; actor_idx += 4) {
        WorldGridAndBhWgActorSlot *actor = &actors[actor_idx];
        u8 type_id = actor->type_id;

        if (type_id == 0U) {
            continue;
        }

        {
            u32 flags = actor->flags_20;
            const BhWgActorType *type_info = &actor_types[type_id];

            if (((flags & BH_WGS_ACTOR_FLAG_EXPLODING) != 0U) &&
                ((flags & BH_WGS_ACTOR_FLAG_ACTIVE_PAIR) == 0U)) {
                if ((type_id == BH_WGS_ACTOR_TYPE_SOLDIER) &&
                    ((actor->subtype_24 == BH_WGS_ACTOR_SUBTYPE_3) ||
                     (actor->subtype_24 == BH_WGS_ACTOR_SUBTYPE_4) ||
                     (actor->subtype_24 == BH_WGS_ACTOR_SUBTYPE_1D))) {
                    TerrainCollision_011((u8)actor_idx);
                } else {
                    WorldGrid_018((u8)actor_idx);
                }
            }

            if ((flags & 0x200000U) != 0U) {
                CameraAnd_055(actor_idx & (s32)BH_WGS_BYTE_MASK);
            } else if ((flags & BH_WGS_ACTOR_FLAG_ACTIVE_PAIR) == 0U) {
                u8 zone = actor->era_zone_1B;

                if ((zone == BH_WGS_ZONE_ANY) || (gBhState_0051 == (s32)zone)) {
                    actor->prev_x_2E = actor->pos_x;
                    actor->prev_y_30 = actor->pos_y;
                    actor->prev_z_32 = actor->pos_z;
                    if (actor->hit_flash_37 != 0U) {
                        actor->hit_flash_37 = 0U;
                    }
                    WorldGrid_054((u8)actor_idx);
                    if (((actor->status_47 & BH_WGS_STATUS_CARRIED) == 0U) &&
                        ((actor->flags_20 & BH_WGS_ACTOR_FLAG_NO_GROUND_ALIGN) == 0U)) {
                        WorldGrid_068(actor_idx & (s32)BH_WGS_BYTE_MASK);
                        actor->target_yaw_2A = WorldGrid_065((u8)actor_idx);
                    }
                    if (type_info->ai_fn_4C == 0U) {
                        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                    } else {
                        BhWg_CallActorAi(type_info->ai_fn_4C, actor_idx & (s32)BH_WGS_BYTE_MASK);
                    }
                }

                {
                    s32 dx = (s32)actor->pos_x - (s32)gArenaWork_0159;
                    s32 dz = (s32)actor->pos_z - (s32)gArenaWork_0160;
                    s32 in_view = (dx >= -0x8FF) && (dx < BH_WGS_CULL_VIEW_RANGE) &&
                                  (dz >= -0x8FF) && (dz < BH_WGS_CULL_VIEW_RANGE);

                    if ((in_view ||
                         ((gBhState_0039 == BH_WGS_SUBSTATE_CUTSCENE) && ((s32)type_id >= BH_WGS_ACTOR_TYPE_BOSS_MIN)) ||
                         ((type_info->flags_54 & BH_WGS_TYPE_FLAG_ALWAYS_ACTIVE) != 0U)) &&
                        (WorldGrid_025(actor_idx) == BH_WGS_SLOT_NONE)) {
                        WorldGrid_027(actor_idx & (s32)BH_WGS_BYTE_MASK);
                    }
                }
            }
        }
    }
}

void WorldGrid_039(void) {
    WorldGridAndBhWgActorSlot *actors = BhWg_GetActors();
    const BhWgActorType *actor_types = BhWg_GetActorTypes();
    const BhWgVehicleType *vehicle_types = BhWg_GetVehicleTypes();
    BhWgPartNode *parts = BhWg_GetPartNodes();
    void *active_raw = &gArenaWork_0223;
    const u8 *active_indices = active_raw;
    void *player_raw = BhWg_AddrToPtr(gBhState_0019);
    const BhWgEntity *player = player_raw;
    void *player_words_raw = player_raw;
    s16 *player_words = player_words_raw;
    u32 active_count = gArenaWork_0230;
    u8 list_idx = 0U;

    while ((u32)list_idx < active_count) {
        u8 actor_idx = active_indices[list_idx];
        WorldGridAndBhWgActorSlot *actor = &actors[actor_idx];
        u8 type_id = actor->type_id;
        u32 flags;
        const BhWgActorType *type_info;

        if (type_id == 0U) {
            if (WorldGrid_026(list_idx) != 0) {
                list_idx = (u8)((list_idx - 1U) & BH_WGS_BYTE_MASK);
            } else {
                /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            }
            active_count = gArenaWork_0230;
            list_idx = (u8)((list_idx + 1U) & BH_WGS_BYTE_MASK);
            continue;
        }

        flags = actor->flags_20;
        if ((flags & BH_WGS_ACTOR_FLAG_ACTIVE_PAIR) != 0U) {
            actor->prev_x_2E = actor->pos_x;
            actor->prev_y_30 = actor->pos_y;
            actor->prev_z_32 = actor->pos_z;

            if ((flags & BH_WGS_ACTOR_FLAG_SLEEPING) != 0U) {
                if (((gBhState_0017 & 3U) != 0U) && (gBhState_0039 != BH_WGS_SUBSTATE_CUTSCENE)) {
                    active_count = gArenaWork_0230;
                    list_idx = (u8)((list_idx + 1U) & BH_WGS_BYTE_MASK);
                    continue;
                }
                actor->flags_20 &= ~BH_WGS_ACTOR_FLAG_SLEEPING;
            }

            if (actor->hit_flash_37 != 0U) {
                actor->hit_flash_37 = (u8)(actor->hit_flash_37 - 1U);
            }
            if (actor->knockback_x_42 != 0) {
                actor->knockback_x_42 = (s16)(s32)((f64)actor->knockback_x_42 * BH_WGS_KNOCKBACK_DAMPING);
            }
            if (actor->knockback_z_44 != 0) {
                actor->knockback_z_44 = (s16)(s32)((f64)actor->knockback_z_44 * BH_WGS_KNOCKBACK_DAMPING);
            }

            type_info = &actor_types[type_id];
            if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_EXPLODING) == 0U) {
                u32 type_flags = type_info->flags_54;

                if ((type_flags & BH_WGS_TYPE_FLAG_NO_BOB) == 0U) {
                    f32 bob_scale = 0.0f;
                    u16 bob_angle;
                    BhWgPartNode *root_part = &parts[actor->root_part_idx];

                    if (((u32)(type_flags == 0U) & BH_WGS_TYPE_FLAG_DYING_MASK_UNUSED) != 0U) {
                        /* Preserved dead branch from original (!flags & 0x4000) bitwise precedence. */
                        bob_scale = BH_WGS_BOB_DEFAULT_AMP;
                        if (type_info->radius_0C >= (BH_WGS_BOB_EXTRA_BASE_RADIUS + 1)) {
                            bob_scale = (f32)((f64)BH_WGS_BOB_DEFAULT_AMP *
                                              (((f64)(type_info->radius_0C - BH_WGS_BOB_EXTRA_BASE_RADIUS) /
                                                BH_WGS_BOB_EXTRA_RADIUS_DIV) + 1.0));
                        }
                    }

                    root_part->pos_y = (s16)(s32)((f64)root_part->pos_y - ((f64)((f32)actor->bob_offset_4C * bob_scale) * BH_WGS_BOB_SCALE_Y));
                    bob_angle = (u16)((((u32)actor_idx * 9U) + gBhState_0017) << BH_WGS_BOB_ANGLE_SHIFT);
                    actor->bob_offset_4C = (s16)(s32)(((f64)(f32)sins(bob_angle) / BH_WGS_TRIG_SCALE) * BH_WGS_BOB_AMPLITUDE);
                    root_part->pos_y = (s16)(s32)((f64)root_part->pos_y + ((f64)((f32)actor->bob_offset_4C * bob_scale) * BH_WGS_BOB_SCALE_Y));
                }
            }

            if ((actor->era_zone_1B == BH_WGS_ZONE_ANY) ||
                (gBhState_0051 == (s32)actor->era_zone_1B) ||
                ((actor->flags_20 & BH_WGS_ACTOR_FLAG_EXPLODING) != 0U)) {
                u32 type_flags = type_info->flags_54;
                s16 ground_y;
                s32 run_post_step = 1;

                VehiclePhysics_179(((type_flags & BH_WGS_TYPE_FLAG_WATER_LOCK_PAIR) != 0U) ? 1 : 0);
                WorldGrid_053(actor_idx);

                if (((flags & BH_WGS_ACTOR_FLAG_AIRBORNE) != 0U) ||
                    ((type_flags & BH_WGS_TYPE_FLAG_HARVESTER_GRAV) != 0U)) {
                    s32 grav = BH_WGS_FALL_GRAVITY_LAND;

                    if ((gArenaWork_0009 >= (s32)actor->pos_y) && (gBhState_0039 != BH_WGS_SUBSTATE_CUTSCENE)) {
                        grav = BH_WGS_FALL_GRAVITY_WATER;
                    }
                    actor->pitch_10 = (s16)(actor->pitch_10 - grav);

                    if ((type_flags & BH_WGS_TYPE_FLAG_ROLL_FALL) != 0U) {
                        s32 idx_sign = (actor_idx > 0) ? 1 : 0;

                        if (actor->tilt_0A < BH_WGS_FALL_ROLL_CAP) {
                            actor->tilt_0A = (s16)(actor->tilt_0A + BH_WGS_FALL_ROLL_STEP);
                        }
                        actor->roll_08 = (s16)(((s32)actor->tilt_0A * idx_sign) >> 3);
                    }

                    if (((actor->flags_20 & BH_WGS_ACTOR_FLAG_GROUND_SNAP) != 0U) ||
                        (gBhState_0039 == BH_WGS_SUBSTATE_CUTSCENE)) {
                        ground_y = (s16)(PlayerControl_012(actor->pos_x, actor->pos_z) >> 8);
                    } else {
                        WeaponsAnd_001(actor->pos_x, actor->pos_z, &ground_y);
                    }

                    if (((type_flags & BH_WGS_TYPE_FLAG_FLYER) == 0U) &&
                        ((flags & BH_WGS_ACTOR_FLAG_EXPLODING) == 0U)) {
                        ground_y = (s16)(ground_y + type_info->ground_offset_58);
                    }

                    if (((s32)actor->pos_y < gArenaWork_0009) &&
                        (gArenaWork_0009 < (s32)actor->prev_y_30) &&
                        (gBhState_0039 != BH_WGS_SUBSTATE_CUTSCENE)) {
                        DestructiblesAnd_053(
                            actor->pos_x,
                            actor->pos_z,
                            (u16)(((s32)type_info->radius_0C * 2) & BH_WGS_HALFWORD_MASK)
                        );
                    }

                    if ((s32)actor->pos_y < ((s32)ground_y - ((s32)actor->pitch_10 >> 5))) {
                        actor->flags_20 &= ~BH_WGS_ACTOR_FLAG_AIRBORNE;
                        actor->pos_y = ground_y;
                        if ((type_flags & BH_WGS_TYPE_FLAG_KEEP_FALL_VEL) == 0U) {
                            actor->tilt_0A = 0;
                            actor->speed_fixed = 0;
                            actor->pitch_10 = 0;
                            actor->move_yaw = actor->heading_yaw;
                        }
                    }
                } else if ((type_flags & BH_WGS_TYPE_FLAG_DROP_CLAMP) != 0U) {
                    ground_y = (s16)(type_info->ground_offset_58 + (PlayerControl_012(actor->pos_x, actor->pos_z) >> 8));
                    if (actor->pos_y < ground_y) {
                        actor->pos_y = ground_y;
                    }
                } else if ((type_flags & BH_WGS_TYPE_FLAG_WATER_SURFACE) != 0U) {
                    actor->pos_y = (s16)(type_info->ground_offset_58 + gArenaWork_0009);
                } else if (((type_flags & BH_WGS_TYPE_FLAG_FLYER) == 0U) &&
                           ((actor->flags_20 & 0x20100000U) == 0U)) {
                    BhWg_CallWorldGrid056(actor_idx);
                }

                if ((flags & BH_WGS_ACTOR_FLAG_EXPLODING) != 0U) {
                    run_post_step = 0;
                    if ((type_id == BH_WGS_ACTOR_TYPE_SOLDIER) &&
                        ((actor->subtype_24 == BH_WGS_ACTOR_SUBTYPE_3) ||
                         (actor->subtype_24 == BH_WGS_ACTOR_SUBTYPE_4) ||
                         (actor->subtype_24 == BH_WGS_ACTOR_SUBTYPE_1D))) {
                        TerrainCollision_011(actor_idx);
                    }

                    actor->state_timer_2C = (s16)(actor->state_timer_2C - 1);
                    if (((s32)actor->pos_y < (gArenaWork_0009 - BH_WGS_UNDERWATER_DROP_OFFSET)) &&
                        (type_id != BH_WGS_ACTOR_TYPE_LARGE_1A) &&
                        ((type_info->flags_54 & BH_WGS_TYPE_FLAG_WATER_EXEMPT) == 0U)) {
                        if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_WALKER_ACTIVE) != 0U) {
                            AlienHarvesters_053((s8)(actor->flags_20 & BH_WGS_ACTOR_FLAG_HARVESTER_ID));
                        }
                        actor->flags_20 &= ~BH_WGS_ACTOR_FLAG_WALKER_ACTIVE;
                        DestructiblesAnd_035(actor->pos_x, actor->pos_y, actor->pos_z, (u16)type_info->radius_0C, 0U);
                        WorldGrid_018(actor_idx);
                    } else {
                        if (type_info->hit_fn_5C != 0U) {
                            BhWg_CallActorHit(type_info->hit_fn_5C, (s32)actor_idx, 0x28, 0);
                        } else {
                            CameraAnd_076(actor_idx, 0x28, 0, 2);
                        }

                        if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_WALKER_ACTIVE) != 0U) {
                            actor->heading_yaw = actor->move_yaw;
                        }

                        if (actor->state_timer_2C <= 0) {
                            if ((TerrainCollision_117((s8)(actor->pos_x >> 8), (s8)(actor->pos_z >> 8), 0x1000U) == 0) &&
                                (((PlayerControl_012(actor->pos_x, actor->pos_z) >> 8) + BH_WGS_UNDERWATER_DROP_OFFSET) >= (s32)actor->pos_y)) {
                                s16 radius = type_info->radius_0C;

                                if (radius >= BH_WGS_DEATH_EXPLODE_THRESHOLD_HI) {
                                    PlayerControl_017(actor->pos_x, actor->pos_z, 0, 1);
                                } else if (radius >= BH_WGS_DEATH_EXPLODE_THRESHOLD_LO) {
                                    PlayerControl_017(actor->pos_x, actor->pos_z, 0, 0);
                                }
                            }
                            WorldGrid_018(actor_idx);
                        }
                    }
                } else if ((flags & 0x200000U) != 0U) {
                    run_post_step = 0;
                    CameraAnd_055((s32)actor_idx);
                } else {
                    if (((type_info->flags_54 & BH_WGS_TYPE_FLAG_HAS_TIMER_FX) != 0U) && (gBhState_0431 == 0)) {
                        s32 dy = (s32)actor->pos_y - (s32)player->pos_y;
                        s32 dx = ((s32)actor->pos_x - (s32)player->pos_x) * 3 >> 2;
                        s32 dz = ((s32)actor->pos_z - (s32)player->pos_z) * 3 >> 2;
                        s32 dist = (s32)sqrtf((f32)((dx * dx) + (dy * dy) + (dz * dz)));
                        s16 actor_rad = type_info->radius_0C;

                        if (type_id == BH_WGS_ACTOR_TYPE_LARGE_1A) {
                            actor_rad = (s16)(s32)((f64)actor_rad * BH_WGS_AIR_MASS_BLAST_SCALE);
                        }

                        if (dist < ((s32)vehicle_types[player->type_id].radius_0C + (s32)actor_rad)) {
                            s32 safe_dist = (dist == 0) ? 1 : dist;
                            s32 sign_x = (dx > 0) ? 1 : ((dx < 0) ? -1 : 0);
                            s32 abs_dx = (dx < 0) ? -dx : dx;
                            s32 sign_z = (dz > 0) ? 1 : ((dz < 0) ? -1 : 0);
                            s32 abs_dz = (dz < 0) ? -dz : dz;

                            VehiclePhysics_034(
                                player_words,
                                (f32)((1.0 - (f64)(abs_dx / safe_dist)) * (f64)(sign_x * BH_WGS_COLLISION_PUSH_STEP)),
                                0.0f,
                                (f32)((1.0 - (f64)(abs_dz / safe_dist)) * (f64)(sign_z * BH_WGS_COLLISION_PUSH_STEP))
                            );
                            if (actor->timer_48 == 0) {
                                actor->timer_48 = BH_WGS_PLAYER_RAM_TIMER_INIT;
                            }
                            if (player->type_id == 0U) {
                                gArenaWork_0467 |= BH_WGS_ARENA_HIT_FLAG_467;
                            }
                        }

                        if (actor->timer_48 != 0) {
                            WaveAnd_062(actor_idx, 0x15);
                            actor->timer_48 = (s16)(actor->timer_48 - 1);
                        }
                    }

                    if ((gBhState_0004 == BH_WGS_ERA_JAVA) &&
                        (type_id != BH_WGS_ACTOR_TYPE_SOLDIER) &&
                        ((((s32)actor_idx + (s32)gBhState_0017) & BH_WGS_BOSS_CHECK_INTERVAL_MASK) == 0) &&
                        (PlayerControl_034((s16)actor_idx) != 0)) {
                        run_post_step = 0;
                    } else {
                        if (((actor->flags_20 & BH_WGS_ACTOR_FLAG_NO_SHADOW_LOCK) == 0U) &&
                            (type_id != BH_WGS_ACTOR_TYPE_SOLDIER)) {
                            actor->heading_yaw = actor->move_yaw;
                        }
                        if (((actor->status_47 & BH_WGS_STATUS_CARRIED) == 0U) &&
                            ((actor->flags_20 & BH_WGS_ACTOR_FLAG_NO_GROUND_ALIGN) == 0U)) {
                            WorldGrid_068((s32)actor_idx);
                            actor->target_yaw_2A = WorldGrid_065(actor_idx);
                        }
                        if ((flags & BH_WGS_ACTOR_FLAG_FLYING_CHASE) != 0U) {
                            WorldGridAndBhWgActorSlot *linked = &actors[actor->linked_idx_25];
                            s32 diff_x = (s32)actor->pos_x - (s32)linked->pos_x;
                            s32 diff_z = (s32)actor->pos_z - (s32)linked->pos_z;
                            s32 dist_sq = (diff_x * diff_x) + (diff_z * diff_z);

                            if (actor->state_timer_2C > 0) {
                                actor->state_timer_2C = (s16)(actor->state_timer_2C - 1);
                            }

                            if (gBhState_0039 == BH_WGS_SUBSTATE_CUTSCENE) {
                                if ((actor->status_47 & BH_WGS_STATUS_CARRIED) != 0U) {
                                    CameraAnd_064(&actor->pos_x);
                                    WeaponsAnd_055(actor->pos_x, actor->pos_y, actor->pos_z, BH_WGS_FLY_DAMAGE_CUTSCENE);
                                }
                                if (dist_sq >= BH_WGS_FLY_DIST_SQ_CUTSCENE) {
                                    CameraAnd_011((s32)actor_idx);
                                }
                            } else {
                                if ((actor->status_47 & BH_WGS_STATUS_CARRIED) != 0U) {
                                    CameraAnd_064(&actor->pos_x);
                                    WeaponsAnd_055(actor->pos_x, actor->pos_y, actor->pos_z, BH_WGS_FLY_DAMAGE_NORMAL);
                                } else {
                                    actor->speed_fixed = type_info->air_speed_40;
                                }
                                if (dist_sq >= BH_WGS_FLY_DIST_SQ_NORMAL) {
                                    CameraAnd_011((s32)actor_idx);
                                }
                            }
                        } else {
                            BhWg_CallActorAi(type_info->ai_fn_48, (s32)actor_idx);
                        }
                    }
                }

                if (run_post_step == 0) {
                    active_count = gArenaWork_0230;
                    list_idx = (u8)((list_idx + 1U) & BH_WGS_BYTE_MASK);
                    continue;
                }
            }

            if ((type_info->flags_54 & BH_WGS_TYPE_FLAG_FLYER) == 0U) {
                u32 cur_flags = actor->flags_20;

                if (((cur_flags & (BH_WGS_ACTOR_FLAG_FALL_SETTLE | BH_WGS_ACTOR_FLAG_AIRBORNE)) == 0U) &&
                    ((s32)actor->pos_y < ((s32)actor->prev_y_30 - BH_WGS_GROUND_SNAP_MARGIN))) {
                    actor->pos_y = actor->prev_y_30;
                    actor->flags_20 = cur_flags | BH_WGS_ACTOR_FLAG_AIRBORNE;
                }
            }

            if ((gBhState_0039 != BH_WGS_SUBSTATE_CUTSCENE) &&
                ((actor->flags_20 & BH_WGS_ACTOR_FLAG_EXPLODING) == 0U) &&
                (gBhState_0068 != BH_WGS_GAME_MODE_INTERIOR) &&
                (gBhState_0068 != BH_WGS_GAME_MODE_PLAY_ALT) &&
                ((type_info->flags_54 & BH_WGS_TYPE_FLAG_ALWAYS_ACTIVE) == 0U)) {
                s32 off_x = (s32)actor->pos_x - (s32)gArenaWork_0159;
                s32 off_z = (s32)actor->pos_z - (s32)gArenaWork_0160;

                if (((off_x < -BH_WGS_CULL_OFFSCREEN_RANGE) ||
                     (off_x > BH_WGS_CULL_OFFSCREEN_RANGE) ||
                     (off_z < -BH_WGS_CULL_OFFSCREEN_RANGE) ||
                     (off_z > BH_WGS_CULL_OFFSCREEN_RANGE)) &&
                    ((gBhState_0017 & 3U) == 0U)) {
                    if (WorldGrid_026(list_idx) != 0) {
                        list_idx = (u8)((list_idx - 1U) & BH_WGS_BYTE_MASK);
                    } else {
                        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                    }
                    actor->pos_x = actor->prev_x_2E;
                    actor->pos_y = actor->prev_y_30;
                    actor->pos_z = actor->prev_z_32;
                }
            }
        }

        active_count = gArenaWork_0230;
        list_idx = (u8)((list_idx + 1U) & BH_WGS_BYTE_MASK);
    }

    VehiclePhysics_179(0);
}

s32 WorldGrid_040(s16 *pos_a_words, void *props_a_raw, s16 *pos_b_words, void *props_b_raw) {
    const BhWgColliderProps *props_a = props_a_raw;
    const BhWgColliderProps *props_b = props_b_raw;
    void *ent_a_raw = pos_a_words;
    void *ent_b_raw = pos_b_words;
    const BhWgEntity *ent_a = ent_a_raw;
    const BhWgEntity *ent_b = ent_b_raw;
    s16 dist_xz;
    s16 height_a;
    s16 height_b;
    s16 base_y_a;
    s16 base_y_b;

    if (((props_a->shape_flags_16 & BH_WGS_SHAPE_MODE_MASK) != BH_WGS_SHAPE_MODE_ALT_DIST) &&
        ((props_b->shape_flags_16 & BH_WGS_SHAPE_MODE_MASK) != BH_WGS_SHAPE_MODE_ALT_DIST)) {
        dist_xz = CameraAnd_013(pos_a_words, pos_b_words);
    } else {
        dist_xz = CameraAnd_012(pos_a_words, pos_b_words);
    }

    if (dist_xz < 0) {
        return 0;
    }

    height_a = props_a->height_38;
    height_b = props_b->height_38;
    base_y_a = ent_a->pos_y;
    base_y_b = ent_b->pos_y;

    if ((props_a->shape_flags_16 & BH_WGS_SHAPE_CENTERED_Y) != 0U) {
        base_y_a = (s16)(base_y_a - height_a);
        height_a = (s16)(height_a * 2);
    }
    if ((props_b->shape_flags_16 & BH_WGS_SHAPE_CENTERED_Y) != 0U) {
        base_y_b = (s16)(base_y_b - height_b);
        height_b = (s16)(height_b * 2);
    }

    if ((dist_xz < (props_a->radius_0C + props_b->radius_0C)) &&
        ((base_y_b + height_b) >= base_y_a) &&
        ((base_y_a + height_a) >= base_y_b)) {
        return 1;
    }

    return 0;
}

void WorldGrid_041(s16 *actor_words, s16 *other_words) {
    (void)BhWg_CheckEntityOverlap(actor_words, other_words);
}

s32 WorldGrid_042(s16 *actor_words, s16 wall_yaw) {
    void *actor_raw = actor_words;
    WorldGridAndBhWgActorSlot *actor = actor_raw;
    const BhWgActorType *actor_types = BhWg_GetActorTypes();
    s16 cur_yaw = actor->move_yaw;
    u8 type_id = actor->type_id;
    s16 yaw_diff = (s16)(wall_yaw - cur_yaw);
    s16 ref_yaw;
    s16 ref_diff;
    s32 abs_diff;

    if (((s32)type_id < BH_WGS_ACTOR_TYPE_MIN_ROTATING) ||
        (type_id == BH_WGS_ACTOR_TYPE_PHASE_20)) {
        if (yaw_diff <= 0) {
            actor->move_yaw = (s16)(wall_yaw - BH_WGS_QUARTER_TURN);
            actor->heading_yaw = actor->move_yaw;
            return 1;
        }
        return 0;
    }

    ref_yaw = ((actor->flags_20 & BH_WGS_ACTOR_FLAG_AVOID_MASK) != 0U) ? actor->target_yaw_2A : cur_yaw;
    if ((actor->flags_20 & BH_WGS_ACTOR_FLAG_REBOUND_MASK) != 0U) {
        actor->status_47 |= BH_WGS_STATUS_TURN_PENDING;
    }

    if (((yaw_diff < 0) && (actor->speed_fixed > 0)) ||
        ((yaw_diff > 0) && (actor->speed_fixed < 0))) {
        actor->speed_fixed = 0;
    }

    ref_diff = (s16)(wall_yaw - ref_yaw);
    if (((ref_diff > 0) && (actor->speed_fixed >= 0)) ||
        ((ref_diff < 0) && (actor->speed_fixed < 0))) {
        return 1;
    }

    abs_diff = (s32)ref_yaw - (s32)wall_yaw;
    if (abs_diff < 0) {
        abs_diff = -abs_diff;
    }
    actor->status_47 |= BH_WGS_STATUS_TURN_PENDING;

    if (abs_diff < BH_WGS_QUARTER_TURN) {
        if ((s16)(actor->move_yaw - wall_yaw) < 0) {
            actor->target_yaw_2A = (s16)(wall_yaw + BH_WGS_AVOID_OFFSET);
        } else {
            actor->target_yaw_2A = (s16)(wall_yaw - BH_WGS_AVOID_OFFSET);
        }
    } else {
        s16 opp_yaw = (s16)(wall_yaw + BH_WGS_HALF_TURN);

        if ((s16)(actor->move_yaw - opp_yaw) < 0) {
            actor->target_yaw_2A = (s16)(opp_yaw + BH_WGS_AVOID_OFFSET);
        } else {
            actor->target_yaw_2A = (s16)(opp_yaw - BH_WGS_AVOID_OFFSET);
        }
    }

    actor->turn_timer_34 = BhWg_ComputeTurnTimer(actor, actor_types);
    return 1;
}

void WorldGrid_043(s16 *actor_words, s16 min_yaw, s16 max_yaw) {
    void *actor_raw = actor_words;
    WorldGridAndBhWgActorSlot *actor = actor_raw;
    const BhWgActorType *actor_types = BhWg_GetActorTypes();
    u8 type_id = actor->type_id;
    s16 cur_yaw;
    s16 diff_min;
    s16 diff_max;
    s16 abs_min;
    s16 abs_max;
    s16 chosen_yaw;
    s16 signed_diff;

    if (((s32)type_id < BH_WGS_ACTOR_TYPE_MIN_ROTATING) ||
        (type_id == BH_WGS_ACTOR_TYPE_PHASE_20)) {
        actor->move_yaw = (s16)(((s32)min_yaw + (s32)max_yaw) / 2);
        if (max_yaw >= min_yaw) {
            actor->move_yaw = (s16)(actor->move_yaw + BH_WGS_HALF_TURN);
        }
        actor->heading_yaw = actor->move_yaw;
        return;
    }

    cur_yaw = actor->move_yaw;
    diff_min = (s16)(cur_yaw - min_yaw);
    diff_max = (s16)(max_yaw - cur_yaw);
    abs_min = (diff_min < 0) ? (s16)(-diff_min) : diff_min;
    abs_max = (diff_max < 0) ? (s16)(-diff_max) : diff_max;

    if (abs_min < abs_max) {
        chosen_yaw = min_yaw;
        signed_diff = diff_min;
    } else {
        chosen_yaw = max_yaw;
        signed_diff = diff_max;
    }

    if (signed_diff < 0) {
        (void)WorldGrid_042(actor_words, chosen_yaw);
    }

    actor->speed_fixed = 0;
    if (chosen_yaw == min_yaw) {
        actor->target_yaw_2A = (s16)(chosen_yaw - BH_WGS_RETREAT_OFFSET);
    } else {
        actor->target_yaw_2A = (s16)(chosen_yaw + BH_WGS_RETREAT_OFFSET);
    }
    actor->status_47 |= BH_WGS_STATUS_TURN_PENDING;
    actor->turn_timer_34 = BhWg_ComputeTurnTimer(actor, actor_types);
}

s32 WorldGrid_044(s16 *entity_a_words, s16 *entity_b_words) {
    void *a_raw = entity_a_words;
    void *b_raw = entity_b_words;
    WorldGridAndBhWgActorSlot *actor_a = a_raw;
    WorldGridAndBhWgActorSlot *actor_b = b_raw;
    const BhWgEntity *ent_a = a_raw;
    const BhWgEntity *ent_b = b_raw;
    const BhWgActorType *actor_types = BhWg_GetActorTypes();
    void *player_raw = BhWg_AddrToPtr(gBhState_0019);
    s32 result = 1;
    s16 impact_yaw = Core_Routine_035(
        (f32)(-(s32)(ent_a->pos_z - ent_b->pos_z)),
        (f32)(ent_a->pos_x - ent_b->pos_x)
    );

    if (ent_a->mode_tag_0D != BH_WGS_VEHICLE_MODE_TAG) {
        u8 type_a = ent_a->type_id;

        if (type_a != BH_WGS_ACTOR_TYPE_BOSS_MIN) {
            if (b_raw == player_raw) {
                u32 flags_a = ent_a->flags_20;

                if (((flags_a & BH_WGS_ACTOR_FLAG_NO_PLAYER_COL) != 0U) &&
                    ((flags_a & BH_WGS_TYPE_FLAG_NO_BOB) == 0U)) {
                    return 1;
                }
            }
            if ((actor_types[type_a].flags_54 & BH_WGS_TYPE_FLAG_FLYER) != 0U) {
                BhWg_ClampVerticalImpact(actor_a, (s16)(ent_b->pos_y - ent_a->pos_y));
            }
            result = WorldGrid_042(entity_a_words, impact_yaw);
        }
    }

    if (ent_b->mode_tag_0D != BH_WGS_VEHICLE_MODE_TAG) {
        u8 type_b = ent_b->type_id;

        if (type_b != BH_WGS_ACTOR_TYPE_BOSS_MIN) {
            if ((a_raw == player_raw) &&
                ((ent_b->flags_20 & BH_WGS_ACTOR_FLAG_NO_PLAYER_COL) != 0U) &&
                ((ent_a->flags_20 & BH_WGS_TYPE_FLAG_NO_BOB) == 0U)) {
                return 1;
            }
            if ((actor_types[type_b].flags_54 & BH_WGS_TYPE_FLAG_FLYER) != 0U) {
                BhWg_ClampVerticalImpact(actor_b, (s16)(ent_a->pos_y - ent_b->pos_y));
            }
            (void)WorldGrid_042(entity_b_words, (s16)(impact_yaw + BH_WGS_HALF_TURN));
        }
    }

    return result;
}

void WorldGrid_045(u8 actor_idx) {
    WorldGridAndBhWgActorSlot *actor = &BhWg_GetActors()[actor_idx];
    u32 flags = actor->flags_20;

    actor->pos_x = actor->prev_x_2E;
    actor->pos_y = actor->prev_y_30;
    actor->pos_z = actor->prev_z_32;
    if (((flags & BH_WGS_ACTOR_FLAG_WALKER_ACTIVE) != 0U) &&
        ((flags & BH_WGS_ACTOR_FLAG_ACTIVE_PAIR) != 0U)) {
        AlienHarvesters_050((s8)(flags & BH_WGS_ACTOR_FLAG_HARVESTER_ID), actor->pos_x, actor->pos_z);
    }
    actor->ground_y_16 = actor->pos_y;
}

void WorldGrid_046(u8 actor_idx) {
    WorldGridAndBhWgActorSlot *actor = &BhWg_GetActors()[actor_idx];
    u32 flags = actor->flags_20;

    actor->pos_x = actor->prev_x_2E;
    actor->pos_z = actor->prev_z_32;
    if (((flags & BH_WGS_ACTOR_FLAG_WALKER_ACTIVE) != 0U) &&
        ((flags & BH_WGS_ACTOR_FLAG_ACTIVE_PAIR) != 0U)) {
        AlienHarvesters_050((s8)(flags & BH_WGS_ACTOR_FLAG_HARVESTER_ID), actor->pos_x, actor->pos_z);
    }
}

void WorldGrid_047(void *entity_a_raw, void *entity_b_raw) {
    BhWgEntity *ent_a = entity_a_raw;
    BhWgEntity *ent_b = entity_b_raw;
    s16 *a_words = entity_a_raw;
    s16 *b_words = entity_b_raw;
    const BhWgColliderProps *props_a = BhWg_GetEntityCollider(a_words);
    const BhWgColliderProps *props_b = BhWg_GetEntityCollider(b_words);
    s32 sum_radii = (s32)props_a->radius_0C + (s32)props_b->radius_0C;
    s32 dx = (s32)ent_a->pos_x - (s32)ent_b->pos_x;
    s32 dy = (s32)ent_a->pos_y - (s32)ent_b->pos_y;
    s32 dz = (s32)ent_a->pos_z - (s32)ent_b->pos_z;
    s32 dist = (s32)sqrtf((f32)((dx * dx) + (dy * dy) + (dz * dz)));
    f32 push_scale;
    f32 push_x;
    f32 push_y;
    f32 push_z;

    if (dist == 0) {
        dist = 1;
    }

    push_scale = (f32)sum_radii / (f32)(dist * 2);
    push_x = (f32)dx * push_scale;
    push_y = (f32)dy * push_scale;
    push_z = (f32)dz * push_scale;

    ent_a->pos_x = (s16)(s32)((f32)ent_a->pos_x + push_x);
    ent_a->pos_y = (s16)(s32)((f32)ent_a->pos_y + push_y);
    ent_a->pos_z = (s16)(s32)((f32)ent_a->pos_z + push_z);
    ent_b->pos_x = (s16)(s32)((f32)ent_b->pos_x - push_x);
    ent_b->pos_y = (s16)(s32)((f32)ent_b->pos_y - push_y);
    ent_b->pos_z = (s16)(s32)((f32)ent_b->pos_z - push_z);
}

s32 WorldGrid_048(u8 actor_idx, s32 start_active_idx, u8 commit_move) {
    WorldGridAndBhWgActorSlot *actors = BhWg_GetActors();
    const BhWgActorType *actor_types = BhWg_GetActorTypes();
    BhWgVehicleSlot *vehicles = BhWg_GetVehicles();
    void *active_actors_raw = &gArenaWork_0223;
    const u8 *active_actors = active_actors_raw;
    void *visible_veh_raw = &gArenaWork_0537;
    const u8 *visible_vehicles = visible_veh_raw;
    void *player_raw = BhWg_AddrToPtr(gBhState_0019);
    WorldGridAndBhWgActorSlot *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    const BhWgActorType *type_info;
    u32 list_idx = (u32)start_active_idx & BH_WGS_BYTE_MASK;
    s32 moved;
    s32 did_resolve = 0;
    s32 hit_wall = 0;
    s32 hit_obj = 0;
    s16 wall_min = 0;
    s16 wall_max = 0;
    s16 obj_min = 0;
    s16 obj_max = 0;
    u8 ram_veh_idx = BH_WGS_SURFACE_NONE;
    s32 vis_idx;

    if ((actor->status_47 & BH_WGS_STATUS_COL_DISABLED) != 0U) {
        return 0;
    }

    gArenaWork_0218 += 1;
    if (gArenaWork_0218 >= BH_WGS_MAX_COLLISION_RECURSION) {
        actor->status_47 |= BH_WGS_STATUS_COL_DISABLED;
        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
    }

    type_info = &actor_types[type_id];
    moved = (actor->pos_x != actor->prev_x_2E) ||
            (actor->pos_y != actor->prev_y_30) ||
            (actor->pos_z != actor->prev_z_32) ||
            (commit_move == 0U);

    if (moved) {
        u32 type_flags = type_info->flags_54;

        if ((type_flags & BH_WGS_TYPE_FLAG_TERRAIN_WALL) != 0U) {
            hit_wall = CameraAnd_002((s32)actor_idx, &wall_min, &wall_max);
            type_flags = type_info->flags_54;
        }

        if ((type_flags & BH_WGS_TYPE_FLAG_OBJ_COL) != 0U) {
            if ((type_flags & BH_WGS_TYPE_FLAG_WATER_LOCK_PAIR) != 0U) {
                VehiclePhysics_179(1);
            }
            hit_obj = CameraAnd_001(actor_idx, &obj_min, &obj_max, &ram_veh_idx);
            if ((type_info->flags_54 & BH_WGS_TYPE_FLAG_WATER_LOCK_PAIR) != 0U) {
                VehiclePhysics_179(0);
            }
            if (ram_veh_idx != BH_WGS_SURFACE_NONE) {
                s16 speed = actor->speed_fixed;
                s16 abs_speed = (speed < 0) ? (s16)(-speed) : speed;

                if (ram_veh_idx != 0U) {
                    VehiclePhysics_154(
                        ram_veh_idx,
                        ((s32)type_info->ram_damage_52 * ((s32)abs_speed + 1)) / BH_WGS_RAM_DAMAGE_DIVISOR
                    );
                }
            }
        }

        if ((hit_wall != 0) || (hit_obj != 0)) {
            s16 min_yaw;
            s16 max_yaw;

            if (hit_wall == 0) {
                wall_min = obj_min;
                wall_max = obj_max;
            }
            min_yaw = wall_min;
            max_yaw = wall_max;
            if (hit_obj != 0) {
                if ((s16)(obj_min - min_yaw) < 0) {
                    min_yaw = obj_min;
                }
                if ((s16)(obj_max - max_yaw) > 0) {
                    max_yaw = obj_max;
                }
            }
            wall_min = min_yaw;
            wall_max = max_yaw;
            WorldGrid_043(&actor->pos_x, min_yaw, max_yaw);
            if (commit_move == 0U) {
                if ((gBhState_0004 != BH_WGS_ERA_SPACE_STATION) ||
                    ((type_id != BH_WGS_ACTOR_TYPE_PAIR_GUARD_9) && (type_id != 8U))) {
                    return 1;
                }
            } else {
                WorldGrid_045(actor_idx);
                did_resolve = 1;
            }
            actor->status_47 |= BH_WGS_STATUS_STEP_BLOCKED;
        }
    }

    if (((type_info->flags_54 & BH_WGS_TYPE_FLAG_VEHICLE_COL) != 0U) &&
        moved &&
        (gArenaWork_0545 > 0)) {
        for (vis_idx = 0; vis_idx < (s32)gArenaWork_0545; vis_idx = (vis_idx + 1) & (s32)BH_WGS_BYTE_MASK) {
            u8 veh_idx = visible_vehicles[vis_idx];
            BhWgVehicleSlot *veh = &vehicles[veh_idx];
            void *veh_raw = veh;
            s16 *veh_words = veh_raw;

            if ((veh_raw == player_raw) &&
                ((gArenaWork_0565 == BH_WGS_ARENA_STATE_6) ||
                 (gBhState_0431 != 0) ||
                 ((actor->flags_20 & BH_WGS_ACTOR_FLAG_EXPLODING) != 0U))) {
                continue;
            }

            if (BhWg_CheckEntityOverlap(&actor->pos_x, veh_words) != 0) {
                VehiclePhysics_074(veh_words);
                if (VehiclePhysics_082(veh_words, &actor->pos_x) != 0) {
                    s32 col_res;

                    if (((s32)type_id < BH_WGS_ACTOR_TYPE_MIN_ROTATING) ||
                        (type_id == BH_WGS_ACTOR_TYPE_PHASE_20)) {
                        WorldGrid_064(actor_idx, (s32)veh_idx);
                        continue;
                    }

                    col_res = WorldGrid_044(&actor->pos_x, veh_words);
                    if (commit_move == 0U) {
                        if ((gBhState_0004 != BH_WGS_ERA_SPACE_STATION) ||
                            ((type_id != BH_WGS_ACTOR_TYPE_PAIR_GUARD_9) && (type_id != 8U))) {
                            return 1;
                        }
                    } else if (gArenaWork_0233 == (s32)veh_idx) {
                        /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                        actor->status_47 |= BH_WGS_STATUS_COL_DISABLED;
                    } else {
                        gArenaWork_0233 = (s32)veh_idx;
                        did_resolve = 1;
                        if (col_res != 0) {
                            WorldGrid_045(actor_idx);
                        }
                    }

                    if (veh_raw == player_raw) {
                        actor->status_47 |= BH_WGS_STATUS_HIT_PLAYER;
                        if (gBhState_0109 >= BH_WGS_HARVESTER_MIN_TICKS) {
                            CameraAnd_003(&actor->pos_x, veh_words, BH_WGS_HARVESTER_ATTACH_ANGLE, actor->move_yaw);
                        }
                    }
                }
            }
        }
    }

    if (((actor->status_47 & BH_WGS_STATUS_COL_DISABLED) == 0U) &&
        ((type_info->flags_54 & BH_WGS_TYPE_FLAG_ACTOR_COL) != 0U)) {
        for (; list_idx < gArenaWork_0230; list_idx = (list_idx + 1U) & BH_WGS_BYTE_MASK) {
            u8 other_idx = active_actors[list_idx];
            WorldGridAndBhWgActorSlot *other = &actors[other_idx];
            u8 other_type_id = other->type_id;
            const BhWgActorType *other_type = &actor_types[other_type_id];

            if (((other_type->flags_54 & BH_WGS_TYPE_FLAG_ACTOR_COL) == 0U) ||
                (actor_idx == other_idx) ||
                ((other->status_47 & BH_WGS_STATUS_COL_DISABLED) != 0U)) {
                continue;
            }

            if ((((other_type_id == BH_WGS_ACTOR_TYPE_LARGE_1A) ||
                  (((s32)other_type_id >= BH_WGS_ACTOR_TYPE_BOSS_MIN) &&
                   ((s32)other_type_id < BH_WGS_ACTOR_TYPE_BOSS_MAX))) &&
                 ((actor->flags_20 & BH_WGS_ACTOR_FLAG_FLYING_CHASE) != 0U)) ||
                (((type_id == BH_WGS_ACTOR_TYPE_LARGE_1A) ||
                  (((s32)type_id >= BH_WGS_ACTOR_TYPE_BOSS_MIN) &&
                   ((s32)type_id < BH_WGS_ACTOR_TYPE_BOSS_MAX))) &&
                 ((other->flags_20 & BH_WGS_ACTOR_FLAG_FLYING_CHASE) != 0U))) {
                continue;
            }

            if (BhWg_CheckEntityOverlap(&actor->pos_x, &other->pos_x) != 0) {
                if (((type_id == BH_WGS_ACTOR_TYPE_SPECIAL_16) &&
                     ((other_type->flags_54 & BH_WGS_TYPE_FLAG_SPECIAL_COLLIDE) != 0U)) ||
                    ((other_type_id == BH_WGS_ACTOR_TYPE_SPECIAL_16) &&
                     ((other_type->flags_54 & BH_WGS_TYPE_FLAG_SPECIAL_COLLIDE) != 0U))) {
                    if (type_id == BH_WGS_ACTOR_TYPE_SPECIAL_16) {
                        CameraAnd_064(&other->pos_x);
                    } else {
                        CameraAnd_064(&actor->pos_x);
                    }
                    continue;
                }

                (void)WorldGrid_044(&actor->pos_x, &other->pos_x);
                if (commit_move == 0U) {
                    return 1;
                }

                did_resolve = 1;
                if (((actor->flags_20 & BH_WGS_ACTOR_FLAG_AIRBORNE) != 0U) &&
                    (((actor->pos_y < other->pos_y) && (actor->pitch_10 > 0)) ||
                     ((other->pos_y < actor->pos_y) && (actor->pitch_10 < 0)))) {
                    actor->pitch_10 = 0;
                }
                WorldGrid_045(actor_idx);

                if (((other->flags_20 & BH_WGS_ACTOR_FLAG_AIRBORNE) != 0U) &&
                    (((other->pos_y < actor->pos_y) && (other->pitch_10 > 0)) ||
                     ((actor->pos_y < other->pos_y) && (other->pitch_10 < 0)))) {
                    other->pitch_10 = 0;
                }
                WorldGrid_045(other_idx);

                gArenaWork_0232 = (s32)actor_idx;
                (void)WorldGrid_048(other_idx, 0, commit_move);
                gArenaWork_0232 = BH_WGS_SLOT_NONE;
                if (gArenaWork_0232 == (s32)other_idx) {
                    /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
                    actor->status_47 |= BH_WGS_STATUS_COL_DISABLED;
                }
            }
        }
    }

    if (did_resolve != 0) {
        (void)WorldGrid_048(actor_idx, 0, commit_move);
    }

    gArenaWork_0218 -= 1;
    return did_resolve;
}
