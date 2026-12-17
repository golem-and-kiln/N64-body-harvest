/* Building visibility/turret rendering, twin boss turrets, building collapse/damage updates, and spatial structure queries. */
#include "game_api.h"
#include "vehicles/vehicle_physics_and_turrets_flow.h"

STATIC_ASSERT(sizeof(BhVpfGfxCmd) == 0x08, "BhVpfGfxCmd must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVpfVec3i) == 0x0C, "BhVpfVec3i must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhVpfBuilding) == 0x18, "BhVpfBuilding must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVpfBuildingType) == 0x20, "BhVpfBuildingType must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhVpfBuildingAttach) == 0x14, "BhVpfBuildingAttach must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhVpfPartArchetype) == 0x18, "BhVpfPartArchetype must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhVpfBuildingAction) == 0x14, "BhVpfBuildingAction must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhVpfBuildingAnchor) == 0x0C, "BhVpfBuildingAnchor must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhVpfDoorEntry) == 0x08, "BhVpfDoorEntry must be 0x08 bytes");
STATIC_ASSERT(sizeof(BhVpfEraZoneTable) == 0x200, "BhVpfEraZoneTable must be 0x200 bytes");
STATIC_ASSERT(sizeof(BhVpfActorSlot) == 0x50, "BhVpfActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhVpfTurretSlot) == 0x5C, "BhVpfTurretSlot must be 0x5C bytes");

/* Converts a 32-bit guest virtual address to a host pointer without plain casts. */
static void *BhVpf_GuestToHost(u32 addr) {
    BhVpfAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer to a 32-bit guest virtual address without plain casts. */
static u32 BhVpf_HostToGuest(const void *ptr) {
    BhVpfAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument s32 return ABI. */
static s32 BhVpf_TestBitmaskPair(s32 group_idx, u32 bit_idx) {
    BhVpfFnBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.test_bitmask_fn(group_idx, bit_idx);
}

/* Invokes VehiclePhysics_128 returning an unsigned building index (0..254). */
static u8 BhVpf_FindBuildingByZ(s16 z_coord) {
    BhVpfFnBridge bridge;

    bridge.find_bld_s8_fn = VehiclePhysics_128;
    return bridge.find_bld_u8_fn(z_coord);
}

/* Invokes WeaponsAnd_084 with its 13-argument hitbox registration ABI. */
static void BhVpf_RegisterHitbox(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s16 half_x,
    s16 half_z,
    s16 half_y,
    void (*on_hit)(s16)
) {
    BhVpfFnBridge bridge;

    bridge.void_fn = WeaponsAnd_084;
    bridge.register_hitbox_fn(kind, hitbox_id, pos_x, pos_y, pos_z, 0, 0, 0, half_x, half_z, half_y, on_hit, NULL);
}

/* Appends an 8-byte display list command to gBhState_0023. */
static void BhVpf_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhVpf_GuestToHost(gBhState_0023);
    BhVpfGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhVpfGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Emits a matrix command referencing gBhState_0024 and advances the matrix buffer cursor. */
static void BhVpf_EmitMtxCmd(u32 mtx_word0) {
    BhVpf_EmitGfxCmd(mtx_word0, (u32)gBhState_0024 & BH_VPF_PHYS_ADDR_MASK);
    gBhState_0024 += BH_VPF_MTX_SIZE_BYTES;
}

/* Returns the base pointer of the gBhState_0015 building array. */
static BhVpfBuilding *BhVpf_GetBuildings(void) {
    void *raw = &gBhState_0015;

    return raw;
}

/* Returns the base pointer of the gArenaWork_0105 building archetype array. */
static BhVpfBuildingType *BhVpf_GetBuildingTypes(void) {
    void *raw = &gArenaWork_0105;

    return raw;
}

/* Returns a typed Vec3s view of the shared gBhState_0020 translation vector. */
static Vec3s *BhVpf_GetPosVec(void) {
    void *raw = &gBhState_0020;

    return raw;
}

/* Returns a typed Vec3s view of the shared gBhState_0021 rotation vector. */
static Vec3s *BhVpf_GetRotVec(void) {
    void *raw = &gBhState_0021;

    return raw;
}

/* Returns a typed Vec3s view of the shared gBhState_0022 scale vector. */
static Vec3s *BhVpf_GetScaleVec(void) {
    void *raw = &gBhState_0022;

    return raw;
}

/* Clears matching radar/marker building indices as each referenced building is drawn. */
static void BhVpf_ClearMatchedMarker(s32 bld_idx, s16 *marker_a, s16 *marker_b, s16 *marker_c) {
    if (*marker_a == bld_idx) {
        *marker_a = BH_VPF_NONE_S16;
    }
    if (*marker_c == bld_idx) {
        *marker_c = BH_VPF_NONE_S16;
    }
    if (*marker_b == bld_idx) {
        *marker_b = BH_VPF_NONE_S16;
    }
}

/* Applies animated door/part transform offsets when the active door part matches part_id. */
static void BhVpf_ApplyPartAnimation(
    const BhVpfPartArchetype *part_type,
    s32 part_id,
    Vec3s *pos,
    Vec3s *rot
) {
    if (gBhState_0038 != part_id) {
        if (part_type->anim_mode == BH_VPF_ANIM_DOOR_SWING) {
            rot->x = (s16)BH_VPF_ANGLE_180;
        }
        return;
    }

    switch (part_type->anim_mode) {
        case BH_VPF_ANIM_YAW_NEG:
            rot->x = (s16)(-(s32)((f64)gBhConstFlt_0151 * BH_VPF_DOOR_YAW_SCALE));
            break;
        case BH_VPF_ANIM_YAW_POS:
            rot->x = (s16)(s32)((f64)gBhConstFlt_0151 * BH_VPF_DOOR_YAW_SCALE);
            break;
        case BH_VPF_ANIM_DOOR_SWING:
            rot->x = (s16)((s32)((f64)gBhConstFlt_0151 * BH_VPF_DOOR_YAW_SCALE) + BH_VPF_ANGLE_180);
            break;
        case BH_VPF_ANIM_SLIDE_NEG:
            pos->x = (s16)(s32)((f64)pos->x - ((f64)(gBhConstFlt_0151 * (f32)part_type->half_x) * BH_VPF_DOOR_SLIDE_SCALE));
            break;
        case BH_VPF_ANIM_SLIDE_POS:
            pos->x = (s16)(s32)((f64)pos->x + ((f64)(gBhConstFlt_0151 * (f32)part_type->half_x) * BH_VPF_DOOR_SLIDE_SCALE));
            break;
        case BH_VPF_ANIM_TILT_LIFT:
            rot->z = (s16)(-(s32)(gBhConstFlt_0151 * BH_VPF_DOOR_TILT_SCALE));
            pos->y = (s16)(s32)((f32)part_type->height * gBhConstFlt_0151);
            break;
        case BH_VPF_ANIM_ROLL_9304:
            rot->z = (s16)(u32)(gBhConstFlt_0151 * BH_VPF_DOOR_ROLL_SCALE);
            break;
        default:
            break;
    }
}

/* Renders all attached sub-parts/doors/turrets belonging to a building instance. */
static void BhVpf_RenderBuildingAttachments(BhVpfBuilding *bld, s32 bld_idx, u8 bld_u8) {
    void *attach_end_raw = &gBhState_0473;
    BhVpfBuildingAttach *attach = attach_end_raw;
    void *part_types_raw = &gGameData_0372;
    const BhVpfPartArchetype *part_types = part_types_raw;
    Vec3s *pos = BhVpf_GetPosVec();
    Vec3s *rot = BhVpf_GetRotVec();
    Vec3s *scale = BhVpf_GetScaleVec();
    s32 part_slot = BH_VPF_NONE_S32;
    u32 is_destroyed = (bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 4U;
    s32 i;

    for (i = 0; i < BH_VPF_ATTACH_COUNT; i++, attach--) {
        const BhVpfPartArchetype *part_type = &part_types[attach->part_type];
        s16 part_flags;
        s16 box_x;
        s16 box_y;
        s16 box_z;
        s16 half_x;
        s16 half_z;
        u8 hitbox_kind;
        s32 is_paired;
        s32 has_flap;
        s32 flip_yaw;
        s32 part_id;
        u32 prim_rgba;

        if ((s32)bld->type_id != attach->building_type) {
            continue;
        }

        part_slot += 1;
        hitbox_kind = BH_VPF_PART_HITBOX_KIND_A;
        part_flags = (is_destroyed != 0U) ? 1 : part_type->flags;

        box_x = attach->off_x;
        box_y = (s16)(attach->off_y + ((s32)part_type->height >> 1));
        box_z = attach->off_z;
        VehiclePhysics_121((s16)(bld->flags & BH_VPF_BLD_FLAG_ROT_MASK), &box_x, &box_z);

        is_paired = part_flags & BH_VPF_PART_FLAG_PAIRED;
        half_x = (s16)((s32)part_type->half_x >> (is_paired == 0));
        half_z = (s16)part_type->half_z;
        VehiclePhysics_121(attach->yaw_step, &half_x, &half_z);
        VehiclePhysics_121((s16)(bld->flags & BH_VPF_BLD_FLAG_ROT_MASK), &half_x, &half_z);

        if ((part_flags & BH_VPF_PART_FLAG_HITBOX_KIND_B) != 0) {
            hitbox_kind = BH_VPF_PART_HITBOX_KIND_B;
        }

        if ((bld->part_states[part_slot] == BH_VPF_PART_STATE_HIDDEN) &&
            ((VehiclePhysics_134((s16)bld_idx) == 0) || (part_slot != 0))) {
            is_destroyed = (bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 4U;
            continue;
        }

        if ((bld->part_states[part_slot] != BH_VPF_PART_STATE_ALT_TEX) && (is_destroyed == 0U)) {
            u16 hitbox_id = (u16)(((s32)bld_u8 * BH_VPF_RING_BUF_LEN + part_slot) & BH_VPF_HALFWORD_MASK);
            void (*hit_cb)(s16) = ((part_flags & BH_VPF_PART_FLAG_CB_ALT) != 0) ? VehiclePhysics_136 : VehiclePhysics_137;

            BhVpf_RegisterHitbox(
                hitbox_kind,
                hitbox_id,
                (s16)(bld->pos_x + box_x),
                (s16)(bld->pos_y + box_y),
                (s16)(bld->pos_z + box_z),
                half_x,
                half_z,
                (s16)((s32)part_type->height >> 1),
                hit_cb
            );
        }

        if (part_type->model_dl == 0U) {
            is_destroyed = (bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 4U;
            continue;
        }

        pos->x = attach->off_x;
        pos->y = attach->off_y;
        pos->z = attach->off_z;
        rot->x = (s16)(attach->yaw_step << 14);
        rot->y = 0;
        rot->z = 0;
        part_id = ((s32)bld_u8 * BH_VPF_RING_BUF_LEN) + part_slot;
        if (attach->part_type == BH_VPF_PART_SUBTYPE_FLIP) {
            rot->x = (s16)((u16)rot->x + BH_VPF_ANGLE_180);
        }

        BhVpf_EmitGfxCmd(BH_VPF_GFX_CLR_GEOM, BH_VPF_GFX_GEOM_LIGHTING);
        Render_Routine_003(&pos->x, rot, NULL, BhVpf_GuestToHost((u32)gBhState_0024));
        BhVpf_EmitMtxCmd(BH_VPF_GFX_MTX_PUSH);

        has_flap = part_flags & BH_VPF_PART_FLAG_HAS_FLAP;
        if (part_type->overlay_dl != 0U) {
            if ((part_type->overlay_dl != BhVpf_HostToGuest(gRspSegment_0105)) ||
                ((gBhState_0038 == part_id) && (gBhConstFlt_0151 != 0.0f))) {
                BhVpf_EmitGfxCmd(BH_VPF_GFX_SETCOMBINE_HI, BH_VPF_GFX_SETCOMBINE_LINE_LO);
                BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, part_type->overlay_dl);
            }
        }

        if ((part_flags & BH_VPF_PART_FLAG_FULL_X_NEG) != 0) {
            pos->x = (s16)(-(s32)part_type->half_x);
        } else if ((part_flags & BH_VPF_PART_FLAG_HALF_X_POS) != 0) {
            pos->x = (s16)((s32)part_type->half_x >> 1);
        } else if ((part_flags & BH_VPF_PART_FLAG_HALF_X_NEG) != 0) {
            pos->x = (s16)((-(s32)part_type->half_x) >> 1);
        } else {
            pos->x = 0;
        }
        pos->y = (has_flap != 0) ? BH_VPF_PART_FLAP_Y : 0;
        pos->z = BH_VPF_PART_BASE_Z;

        rot->x = 0;
        rot->y = 0;
        rot->z = 0;
        BhVpf_ApplyPartAnimation(part_type, part_id, pos, rot);

        flip_yaw = part_flags & BH_VPF_PART_FLAG_FLIP_YAW;
        if (flip_yaw != 0) {
            rot->x = (s16)((u16)rot->x + BH_VPF_ANGLE_180);
        }

        if (bld->part_states[part_slot] == BH_VPF_PART_STATE_ALT_TEX) {
            BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, BhVpf_HostToGuest(gRspSegment_0127));
        }
        prim_rgba = ((u32)attach->color_r << 24) | ((u32)attach->color_g << 16) | ((u32)attach->color_b << 8);
        BhVpf_EmitGfxCmd(BH_VPF_GFX_SET_PRIMCOLOR, prim_rgba);

        Render_Routine_003(&pos->x, rot, NULL, BhVpf_GuestToHost((u32)gBhState_0024));
        BhVpf_EmitMtxCmd(BH_VPF_GFX_MTX_PUSH);

        if (((bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 4U) != 0U) {
            BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, BhVpf_HostToGuest(gRspSegment_0104));
            BhVpf_EmitGfxCmd(BH_VPF_GFX_POPMTX, 0U);
        } else {
            if ((gBhConstFlt_0151 != 0.0f) && (gBhState_0038 == part_id)) {
                BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, part_type->active_dl);
            } else {
                BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, part_type->model_dl);
            }
            BhVpf_EmitGfxCmd(BH_VPF_GFX_POPMTX, 0U);

            if (is_paired != 0) {
                rot->x = (flip_yaw != 0) ? (s16)BH_VPF_ANGLE_180 : 0;
                rot->y = 0;
                rot->z = 0;
                if (part_type->anim_mode == BH_VPF_ANIM_DOOR_SWING) {
                    rot->x = (s16)(BH_VPF_ANGLE_180 - (s32)((f64)gBhConstFlt_0151 * BH_VPF_DOOR_YAW_SCALE));
                }

                scale->x = -BH_VPF_SCALE_UNIT;
                scale->y = BH_VPF_SCALE_UNIT;
                scale->z = BH_VPF_SCALE_UNIT;
                pos->x = (s16)(-pos->x);
                pos->y = 0;
                pos->z = BH_VPF_PART_BASE_Z;

                Render_Routine_003(&pos->x, rot, &scale->x, BhVpf_GuestToHost((u32)gBhState_0024));
                BhVpf_EmitMtxCmd(BH_VPF_GFX_MTX_NOPUSH);
                BhVpf_EmitGfxCmd(BH_VPF_GFX_CLR_GEOM, BH_VPF_GFX_GEOM_CULL_BACK);
                BhVpf_EmitGfxCmd(BH_VPF_GFX_SET_GEOM, BH_VPF_GFX_GEOM_CULL_FRONT);
                BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, part_type->model_dl);
                BhVpf_EmitGfxCmd(BH_VPF_GFX_CLR_GEOM, BH_VPF_GFX_GEOM_CULL_FRONT);
                BhVpf_EmitGfxCmd(BH_VPF_GFX_SET_GEOM, BH_VPF_GFX_GEOM_CULL_BACK);
            }

            if (has_flap != 0) {
                pos->x = 0;
                pos->y = BH_VPF_DOOR_FLAP_Y;
                pos->z = BH_VPF_DOOR_FLAP_Z;
                rot->x = 0;
                rot->y = 0;
                rot->z = (s16)(BH_VPF_ANGLE_FULL - (s32)(gBhConstFlt_0151 * BH_VPF_DOOR_FLAP_SCALE));

                Render_Routine_003(&pos->x, rot, NULL, BhVpf_GuestToHost((u32)gBhState_0024));
                BhVpf_EmitMtxCmd(BH_VPF_GFX_MTX_NOPUSH);
                BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, BhVpf_HostToGuest(gRspSegment_0128));
            }
        }

        BhVpf_EmitGfxCmd(BH_VPF_GFX_SET_PRIMCOLOR, 0U);
        BhVpf_EmitGfxCmd(BH_VPF_GFX_POPMTX, 0U);
        is_destroyed = (bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 4U;
    }

    if ((is_destroyed == 0U) && (((bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 1U) != 0U)) {
        const BhVpfBuildingType *btypes = BhVpf_GetBuildingTypes();
        u8 action_idx = btypes[bld->type_id].action_id;

        if (action_idx != BH_VPF_BLD_ACTION_NONE) {
            void *actions_raw = &gGameData_0376;
            const BhVpfBuildingAction *actions = actions_raw;
            const BhVpfBuildingAction *action = &actions[action_idx];

            gArenaWork_0672 = BhVpf_HostToGuest(bld);
            gArenaWork_0667 = action->param_0F;
            gArenaWork_0668 = action->param_10;
            gArenaWork_0669 = action->pos_x;
            gArenaWork_0670 = action->pos_y;
            gArenaWork_0671 = action->pos_z;
            VehiclePhysics_121((s16)(bld->flags & BH_VPF_BLD_FLAG_ROT_MASK), &gArenaWork_0669, &gArenaWork_0671);

            if (action_idx == BH_VPF_BLD_ACTION_SPECIAL_A) {
                gArenaWork_0670 = BH_VPF_BLD_ACTION_A_Y;
                switch (bld->flags & BH_VPF_BLD_FLAG_ROT_MASK) {
                    case BH_VPF_ROT_0:
                        gArenaWork_0669 = -9;
                        gArenaWork_0671 = 5;
                        break;
                    case BH_VPF_ROT_1:
                        gArenaWork_0669 = -5;
                        gArenaWork_0671 = -9;
                        break;
                    case BH_VPF_ROT_2:
                        gArenaWork_0669 = 9;
                        gArenaWork_0671 = -5;
                        break;
                    case BH_VPF_ROT_3:
                        gArenaWork_0669 = 5;
                        gArenaWork_0671 = 9;
                        break;
                    default:
                        break;
                }
            }
            {
                BhVpfAddrConv fn_conv = { 0 };

                fn_conv.addr = (uintptr_t)action->action_fn_addr;
                fn_conv.action_fn(bld);
            }
        }
    }
}

/* Renders a building instance, its attachments, action trigger, and anchor offsets. */
static void BhVpf_RenderBuildingInstance(
    BhVpfBuilding *bld,
    s32 bld_idx,
    u8 bld_u8,
    s16 *marker_a,
    s16 *marker_b,
    s16 *marker_c,
    u32 base_mtx_phys
) {
    const BhVpfBuildingType *btypes = BhVpf_GetBuildingTypes();
    Vec3s *pos = BhVpf_GetPosVec();
    Vec3s *rot = BhVpf_GetRotVec();
    void *anchors_end_raw = &gBhState_0480;
    const BhVpfBuildingAnchor *anchor = anchors_end_raw;
    u8 btype_id;
    s32 i;

    BhVpf_ClearMatchedMarker(bld_idx, marker_a, marker_b, marker_c);

    pos->x = (s16)(bld->pos_x >> 2);
    pos->y = (s16)(bld->pos_y >> 2);
    pos->z = (s16)(bld->pos_z >> 2);
    rot->y = 0;
    rot->z = 0;
    rot->x = (s16)(bld->flags << 14);
    if (gArenaWork_0032 == bld_u8) {
        pos->x = (s16)(pos->x + gArenaWork_0033);
        pos->y = (s16)(pos->y + (s16)gArenaWork_0034);
        pos->z = (s16)(pos->z + gArenaWork_0035);
    }

    Render_Routine_003(&pos->x, rot, &gBhConst_0186, BhVpf_GuestToHost((u32)gBhState_0024));
    BhVpf_EmitMtxCmd(BH_VPF_GFX_MTX_LOAD);

    btype_id = bld->type_id;
    if (gArenaWork_0685 == btype_id) {
        void *dl_279_raw = &gGameData_0279;
        void *dl_280_raw = &gGameData_0280;
        void *dl_281_raw = &gGameData_0281;
        const u32 *dl_279 = dl_279_raw;
        const u32 *dl_280 = dl_280_raw;
        const u32 *dl_281 = dl_281_raw;
        s16 marker_r = (s16)((bld->scale_0D << 7) - BH_VPF_PART_SLIDE_TAG_MASK);

        BhVpf_EmitGfxCmd(BH_VPF_GFX_CLR_GEOM, BH_VPF_GFX_GEOM_LIGHTING);
        BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, dl_279[gBhState_0004]);

        if (gBhState_0050 == BH_VPF_RADAR_ANGLE_90) {
            pos->x = marker_r;
            pos->y = (s16)(s32)(((f64)(f32)sins((u16)gBhState_0050) / BH_VPF_TRIG_SCALE) * (f64)marker_r);
        } else {
            pos->x = (s16)(s32)(((f64)(f32)coss((u16)gBhState_0050) / BH_VPF_TRIG_SCALE) * (f64)marker_r);
            pos->y = (s16)(s32)(((f64)(f32)sins((u16)gBhState_0050) / BH_VPF_TRIG_SCALE) * (f64)marker_r);
        }
        pos->z = 0;

        Render_Routine_003(&pos->x, NULL, NULL, BhVpf_GuestToHost((u32)gBhState_0024));
        BhVpf_EmitMtxCmd(BH_VPF_GFX_MTX_PUSH);
        BhVpf_EmitGfxCmd(BH_VPF_GFX_TEXTURE_MARKER, ((u32)bld->scale_0D << 28) | BH_VPF_GFX_TEX_MARKER_LO);
        BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, dl_280[gBhState_0004]);
        if (gBhState_0050 != BH_VPF_RADAR_ANGLE_90) {
            BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, dl_281[gBhState_0004]);
        }
        BhVpf_EmitGfxCmd(BH_VPF_GFX_POPMTX, 0U);
        BhVpf_EmitGfxCmd(BH_VPF_GFX_SETOTHERMODE_H, BH_VPF_GFX_OMH_TEX_PERSP);
    } else {
        if (gArenaWork_0686 == btype_id) {
            BhVpf_EmitGfxCmd(BH_VPF_GFX_CLR_GEOM, BH_VPF_GFX_GEOM_LIGHTING);
            BhVpf_EmitGfxCmd(BH_VPF_GFX_SETCOMBINE_HI, BH_VPF_GFX_SETCOMBINE_SOLID_LO);
            BhVpf_EmitGfxCmd(BH_VPF_GFX_TEXTURE, BH_VPF_GFX_TEX_HALF_SCALE);
        } else {
            BhVpf_EmitGfxCmd(BH_VPF_GFX_SET_GEOM, BH_VPF_GFX_GEOM_LIGHTING);
        }

        {
            u32 dl_addr = btypes[btype_id].model_dl;

            if ((((bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 4U) != 0U) && (btypes[btype_id].destroyed_dl != 0U)) {
                dl_addr = btypes[btype_id].destroyed_dl;
            }
            BhVpf_EmitGfxCmd(BH_VPF_GFX_DL, dl_addr);
        }
    }

    BhVpf_RenderBuildingAttachments(bld, bld_idx, bld_u8);
    BhVpf_EmitGfxCmd(BH_VPF_GFX_MTX_LOAD, base_mtx_phys);

    for (i = 0; i < BH_VPF_ANCHOR_COUNT; i++, anchor--) {
        if ((s32)bld->type_id == anchor->building_type) {
            gArenaWork_0669 = anchor->off_x;
            gArenaWork_0671 = anchor->off_z;
        }
    }
}

/* Registers radar/spawned building markers and renders a building instance. */
static void BhVpf_PrepareAndRenderBuilding(
    BhVpfBuilding *bld,
    s32 bld_idx,
    u8 bld_u8,
    u8 *radar_queue,
    s16 *radar_count,
    s16 *marker_a,
    s16 *marker_b,
    s16 *marker_c,
    u32 base_mtx_phys
) {
    u8 *recent_end = &gArenaWork_0707;
    s32 is_destroyed = (s32)((bld->flags >> BH_VPF_BLD_FLAG_SHIFT) & 4U);
    u8 target_tag = (u8)(((is_destroyed != 0) ? BH_VPF_PART_SLIDE_TAG_MASK : 0) + (s32)bld->type_id);
    s32 found = 0;
    s32 i;

    if (bld->health < bld->prev_health) {
        GameLoop_009(0xFF, 0xFF, 0xFF);
    }

    if (bld->type_id == gArenaWork_0685) {
        radar_queue[*radar_count] = (u8)bld_idx;
        *radar_count += 1;
    }

    for (i = 0; i < BH_VPF_RECENT_TAG_COUNT; i++) {
        if (recent_end[-i] == target_tag) {
            found = 1;
            break;
        }
    }
    if (found == 0) {
        VehiclePhysics_176(bld->type_id, is_destroyed);
    }

    BhVpf_RenderBuildingInstance(bld, bld_idx, bld_u8, marker_a, marker_b, marker_c, base_mtx_phys);
}

void VehiclePhysics_145(void) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    const BhVpfBuildingType *btypes = BhVpf_GetBuildingTypes();
    void *player_raw = BhVpf_GuestToHost(gBhState_0019);
    const BhVpfPlayerEntity *player = player_raw;
    s16 cam_x_bound = (s16)(gArenaWork_0159 - BH_VPF_CAM_CULL_MARGIN);
    s16 cam_z_bound = (s16)(gArenaWork_0160 - BH_VPF_CAM_CULL_MARGIN);
    s32 search_z_calc = (s32)cam_z_bound - BH_VPF_CAM_PRELOAD_Z;
    s16 search_z = (search_z_calc < BH_VPF_HALFWORD_MIN) ? (s16)BH_VPF_HALFWORD_MIN : (s16)search_z_calc;
    BhVpfBuilding *bld = &buildings[BhVpf_FindBuildingByZ(search_z)];
    u8 radar_queue[BH_VPF_RING_BUF_LEN];
    u8 extra_queue[BH_VPF_RING_BUF_LEN];
    s16 marker_a;
    s16 marker_b;
    s16 marker_c;
    s16 radar_count = 0;
    s32 drew_unlock_bld = 0;
    u32 base_mtx_phys = BhVpf_HostToGuest(&gBhConst_0179) & BH_VPF_PHYS_ADDR_MASK;
    s32 i;

    marker_a = VehiclePhysics_117(player->pos_x, player->pos_z, &marker_b, &marker_c);
    if ((gBhState_0004 == BH_VPF_GAME_MODE_TIME_TRIAL) && ((gArenaWork_0031 & BH_VPF_ARENA_FLAG_UNLOCK_ALL) != 0)) {
        gArenaWork_0032 = (u8)VehiclePhysics_174(BH_VPF_UNLOCK_FIND_ARG_A, BH_VPF_UNLOCK_FIND_ARG_B);
        gArenaWork_0033 = 0;
        gArenaWork_0034 = 0;
        gArenaWork_0035 = 0;
    }

    gBhState_0479 &= ~8;
    for (i = 0; i < BH_VPF_RING_BUF_LEN; i++) {
        radar_queue[i] = BH_VPF_NONE_U8;
        extra_queue[i] = BH_VPF_NONE_U8;
    }

    if (BhVpf_TestBitmaskPair(0, BH_VPF_BITMASK_SKIP_RADAR) == 0) {
        s16 radar_x;
        s16 radar_z;

        if ((gBhState_0068 == BH_VPF_SUBSTATE_CAM_B) || (gBhState_0068 == BH_VPF_SUBSTATE_CAM_3)) {
            void *rig_raw = &gArenaWork_0485;
            const BhVpfCameraRig *rig = rig_raw;

            radar_x = (s16)(rig->pos_x >> 6);
            radar_z = (s16)(rig->pos_z >> 6);
        } else {
            void *cam_raw = BhVpf_GuestToHost(gBhState_0214);
            const BhVpfCameraRig *cam = cam_raw;

            radar_x = (s16)(cam->pos_x >> 8);
            radar_z = (s16)(cam->pos_z >> 8);
        }
        gBhState_0050 = VehiclePhysics_144(radar_x, radar_z);
    }

    BhVpf_EmitGfxCmd(BH_VPF_GFX_SETOTHERMODE_H, BH_VPF_GFX_OMH_TEX_PERSP);
    BhVpf_EmitGfxCmd(BH_VPF_GFX_SET_GEOM, BH_VPF_GFX_GEOM_CULL_BACK);

    while (VehiclePhysics_143(&bld->pos_x, cam_z_bound) != 0) {
        if (((bld->flags & BH_VPF_BLD_FLAG_ACTIVE) != 0U) && (bld->type_id != BH_VPF_BLD_TYPE_EMPTY)) {
            if ((VehiclePhysics_141(&bld->pos_x) != 0) || (bld->pos_z >= cam_z_bound)) {
                s32 bld_idx = (s32)(bld - buildings);
                u8 bld_u8 = (u8)bld_idx;

                if (VehiclePhysics_142(&bld->pos_x, cam_x_bound) != 0) {
                    const BhVpfBuildingType *btype = &btypes[bld->type_id];
                    s16 ext_x;
                    s16 ext_z;
                    s16 in_view;

                    if ((bld->flags & BH_VPF_BLD_FLAG_SWAP_EXTENTS) != 0U) {
                        ext_x = btype->half_depth;
                        ext_z = btype->half_width;
                    } else {
                        ext_x = btype->half_width;
                        ext_z = btype->half_depth;
                    }

                    in_view = (s16)PlayerControl_022(
                        (s16)(bld->pos_x - ext_x),
                        (s16)(bld->pos_z - ext_z),
                        (ext_x * 2) & BH_VPF_HALFWORD_MASK,
                        (ext_z * 2) & BH_VPF_HALFWORD_MASK
                    );
                    if (VehiclePhysics_141(&bld->pos_x) != 0) {
                        in_view = 1;
                    }

                    if ((bld->type_id == gArenaWork_0685) || (in_view != 0)) {
                        if ((gArenaWork_0032 != BH_VPF_NONE_U8) && (gArenaWork_0032 == bld_u8)) {
                            drew_unlock_bld = 1;
                        }
                        BhVpf_PrepareAndRenderBuilding(
                            bld, bld_idx, bld_u8, radar_queue, &radar_count,
                            &marker_a, &marker_b, &marker_c, base_mtx_phys
                        );
                    }
                }

                if (bld->health < bld->prev_health) {
                    GameLoop_008();
                    bld->prev_health = bld->health;
                }
            }
        }
        bld += 1;
    }

    if ((marker_a != BH_VPF_NONE_S16) && (buildings[marker_a].type_id != BH_VPF_BLD_TYPE_EMPTY)) {
        BhVpf_RenderBuildingInstance(
            &buildings[marker_a], marker_a, (u8)marker_a,
            &marker_a, &marker_b, &marker_c, base_mtx_phys
        );
    }
    if ((marker_c != BH_VPF_NONE_S16) && (buildings[marker_c].type_id != BH_VPF_BLD_TYPE_EMPTY)) {
        BhVpf_RenderBuildingInstance(
            &buildings[marker_c], marker_c, (u8)marker_c,
            &marker_a, &marker_b, &marker_c, base_mtx_phys
        );
    }
    if ((marker_b != BH_VPF_NONE_S16) && (buildings[marker_b].type_id != BH_VPF_BLD_TYPE_EMPTY)) {
        BhVpf_RenderBuildingInstance(
            &buildings[marker_b], marker_b, (u8)marker_b,
            &marker_a, &marker_b, &marker_c, base_mtx_phys
        );
    }

    if ((gArenaWork_0032 != BH_VPF_NONE_U8) && (drew_unlock_bld == 0)) {
        u8 unlock_idx = gArenaWork_0032;
        BhVpfBuilding *unlock_bld = &buildings[unlock_idx];

        if (unlock_bld->type_id != BH_VPF_BLD_TYPE_EMPTY) {
            BhVpf_PrepareAndRenderBuilding(
                unlock_bld, (s32)unlock_idx, unlock_idx, radar_queue, &radar_count,
                &marker_a, &marker_b, &marker_c, base_mtx_phys
            );
        }
    }

    if (radar_count != BH_VPF_NONE_S16) {
        s16 extra_count = 0;

        for (i = BH_VPF_RING_BUF_LEN - 1; i >= 0; i--) {
            u8 bld_u8 = radar_queue[i];

            if (bld_u8 != BH_VPF_NONE_U8) {
                BhVpfBuilding *radar_bld = &buildings[bld_u8];
                u8 cand;
                s32 j;

                VehiclePhysics_117(radar_bld->pos_x, radar_bld->pos_z, &marker_b, &marker_c);
                cand = (marker_b != (s16)bld_u8) ? (u8)marker_b : (u8)marker_c;
                for (j = BH_VPF_RING_BUF_LEN - 1; j >= 0; j--) {
                    if (cand == radar_queue[j]) {
                        cand = BH_VPF_NONE_U8;
                    }
                }
                if (cand != BH_VPF_NONE_U8) {
                    extra_queue[extra_count] = cand;
                    extra_count += 1;
                }
            }
        }
        marker_b = BH_VPF_NONE_S16;
        marker_c = BH_VPF_NONE_S16;
    }

    for (i = BH_VPF_RING_BUF_LEN - 1; i >= 0; i--) {
        u8 extra_idx = extra_queue[i];

        if (extra_idx != BH_VPF_NONE_U8) {
            extra_queue[i] = BH_VPF_NONE_U8;
            BhVpf_RenderBuildingInstance(
                &buildings[extra_idx], (s32)extra_idx, extra_idx,
                &marker_a, &marker_b, &marker_c, base_mtx_phys
            );
        }
    }

    {
        BhVpfBuildingType *btype_end = BhVpf_GetBuildingTypes() + (BH_VPF_BLD_TYPE_COUNT - 1);

        for (i = 0; i < BH_VPF_BLD_TYPE_COUNT; i++, btype_end--) {
            btype_end->flags_1A &= (u8)(~BH_VPF_BTYPE_FLAG_RENDERED);
        }
    }

    BhVpf_EmitGfxCmd(BH_VPF_GFX_MTX_LOAD, base_mtx_phys);
    BhVpf_EmitGfxCmd(BH_VPF_GFX_ENDDL, 0U);
    BhVpf_EmitGfxCmd(BH_VPF_GFX_SETOTHERMODE_H, BH_VPF_GFX_OMH_TEX_PERSP);
}

void VehiclePhysics_146(void) {
    void *player_raw = BhVpf_GuestToHost(gBhState_0019);
    const BhVpfPlayerEntity *player = player_raw;

    if ((player->pos_x >= BH_VPF_BOSS_X_MIN) && (player->pos_x < BH_VPF_BOSS_X_MAX) &&
        (player->pos_z >= BH_VPF_BOSS_Z_MIN) && (player->pos_z < BH_VPF_BOSS_Z_MAX) &&
        (BhVpf_TestBitmaskPair(0, BH_VPF_BITMASK_BOSS_ACTIVE) == 0)) {
        s16 bld_idx = VehiclePhysics_174(BH_VPF_BOSS_BLD_TYPE_A, BH_VPF_BOSS_BLD_TYPE_B);

        if (bld_idx != BH_VPF_NONE_S16) {
            BhVpfBuilding *buildings = BhVpf_GetBuildings();
            const BhVpfBuilding *base_bld = &buildings[bld_idx];
            void *turret_raw = &gBhState_0460;
            BhVpfTurretSlot *turret = turret_raw;
            void *timers_raw = &gGameData_0283;
            s8 *cooldowns = timers_raw;
            s8 *burst_timers = &gArenaWork_0719;
            void *periods_raw = &gArenaWork_0720;
            s8 *periods = periods_raw;
            s32 i;

            gArenaWork_0533 = 0U;
            for (i = 0; i < BH_VPF_TURRET_PAIR_COUNT; i++, turret++) {
                s16 *turret_words = &turret->pos_x;
                s32 aim_offset_x = (i == 0) ? BH_VPF_TURRET_OFF_X_LEFT : BH_VPF_TURRET_OFF_X_RIGHT;
                s8 cooldown;

                turret->type_id = BH_VPF_TURRET_TYPE_12;
                AlienHarvesters_099(turret_words);
                AlienHarvesters_112(turret_words, (f32)(base_bld->pos_x + aim_offset_x));
                AlienHarvesters_113(turret_words, (f32)(base_bld->pos_y + BH_VPF_TURRET_OFF_Y));
                AlienHarvesters_114(turret_words, (f32)(base_bld->pos_z + BH_VPF_TURRET_OFF_Z));

                cooldown = cooldowns[i];
                turret->move_yaw = BH_VPF_TURRET_PITCH_INIT;
                turret->state_46 = (u8)((turret->state_46 & BH_VPF_TURRET_STATE_LOW_MASK) | BH_VPF_TURRET_STATE_LOW_FILL);
                turret->flags_20 = (u16)((turret->flags_20 | BH_VPF_TURRET_FLAG_ACTIVE) & BH_VPF_TURRET_FLAG_CLEAR_BIT0);
                cooldowns[i] = (s8)(cooldown - 1);
                turret->yaw = turret->move_yaw;

                if (cooldown <= 0) {
                    cooldowns[i] = (s8)((Core_Routine_037() & BH_VPF_TURRET_TIMER_MASK) + BH_VPF_TURRET_TIMER_BIAS);
                    burst_timers[i] = (s8)((Core_Routine_037() & BH_VPF_TURRET_BURST_MASK) + BH_VPF_TURRET_BURST_BIAS);
                    periods[i] = (s8)((Core_Routine_037() & BH_VPF_TURRET_MOD_MASK) + BH_VPF_TURRET_MOD_BIAS);
                }

                if (burst_timers[i] > 0) {
                    s8 period = periods[i];

                    burst_timers[i] = (s8)(burst_timers[i] - 1);
                    if ((gBhState_0017 % (u32)period) < (u32)(period >> 1)) {
                        s32 side_bias = (i == 0) ? BH_VPF_TURRET_AIM_OFF_LEFT : BH_VPF_TURRET_AIM_OFF_RIGHT;
                        s16 target_x = (s16)((side_bias + player->pos_x + (Core_Routine_037() & BH_VPF_TURRET_AIM_SPREAD_MASK)) - BH_VPF_TURRET_AIM_SPREAD_BIAS);
                        s16 clamped_z = (player->pos_z < BH_VPF_BOSS_Z_AIM_CLAMP) ? BH_VPF_BOSS_Z_AIM_CLAMP : player->pos_z;
                        s16 target_z = (s16)((clamped_z + (Core_Routine_037() & BH_VPF_TURRET_AIM_SPREAD_MASK)) - BH_VPF_TURRET_AIM_SPREAD_BIAS);

                        gArenaWork_0533 = (i == 0) ? BhVpf_HostToGuest(&gBhState_0461) : BhVpf_HostToGuest(&gBhState_0462);
                        WeaponsAnd_074(turret_words, 0, target_x, AlienHarvesters_088(target_x, target_z), target_z);
                    }
                } else {
                    burst_timers[i] = (s8)(burst_timers[i] - 1);
                }
            }
        }
    }
}

void VehiclePhysics_147(void) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    const BhVpfBuildingType *btypes = BhVpf_GetBuildingTypes();
    void *sorted_raw = &gArenaWork_0703;
    u8 *sorted_ids = sorted_raw;
    s32 i;

    VehiclePhysics_146();

    if ((f64)gBhConstFlt_0152 != 0.0) {
        if ((f64)gBhConstFlt_0151 < 1.0) {
            gBhConstFlt_0151 += gBhConstFlt_0152;
        } else {
            void *door_raw = VehiclePhysics_129();
            BhVpfDoorEntry *door = door_raw;
            void *doors_base_raw = &gGameData_0374;
            BhVpfDoorEntry *doors_base = doors_base_raw;

            gBhConstFlt_0151 = 1.0f;
            gBhConstFlt_0152 = -BH_VPF_DOOR_OPEN_STEP;
            if ((gBhState_0004 == BH_VPF_ERA_1) && (door == &doors_base[4])) {
                door->state_04 = (gBhState_0476 == 0) ? 2U : 3U;
            }
            if ((door != NULL) && (gBhState_0476 == 0)) {
                VehiclePhysics_131(&door->id_00);
            }
        }
        if ((f64)gBhConstFlt_0151 <= 0.0) {
            gBhConstFlt_0151 = 0.0f;
            gBhConstFlt_0152 = 0.0f;
        }
    }

    if (gArenaWork_0715 != 0) {
        gArenaWork_0715 -= 1;
    }

    if ((gBhState_0004 == BH_VPF_ERA_1) &&
        (BhVpf_TestBitmaskPair(0, BH_VPF_BITMASK_BRIDGE_READY_A) != 0) &&
        (BhVpf_TestBitmaskPair(0, BH_VPF_BITMASK_BRIDGE_READY_B) != 0) &&
        (BhVpf_TestBitmaskPair(0, BH_VPF_BITMASK_BRIDGE_DONE) == 0)) {
        BhEra_DispatchOp(BH_VPF_ERA_OP_BRIDGE, 0);
        World_ClearBitmaskPair(0, BH_VPF_BITMASK_BRIDGE_DONE);
    }

    for (i = 0; i < BH_VPF_BUILDING_CAP; i++) {
        u8 bld_id = sorted_ids[i];
        BhVpfBuilding *bld = &buildings[bld_id];
        const BhVpfBuildingType *btype;

        if ((bld->flags & BH_VPF_BLD_FLAG_ACTIVE) == 0U) {
            continue;
        }

        btype = &btypes[bld->type_id];
        if (((bld->flags & BH_VPF_BLD_FLAG_PENDING_REVEAL) != 0U) &&
            ((bld->flags & BH_VPF_BLD_FLAG_REVEAL_SUPPRESS) == 0U) &&
            (VehiclePhysics_127(bld_id) != 0)) {
            TerrainCollision_027(bld_id);
            bld->flags &= ~BH_VPF_BLD_FLAG_PENDING_REVEAL;
        }

        if (bld->anim_timer >= 2U) {
            bld->anim_timer = (u8)(bld->anim_timer - 1U);
            if (bld->health <= 0) {
                s16 pos_x = bld->pos_x;
                s16 pos_z = bld->pos_z;
                s16 ground_y = (s16)(PlayerControl_012(pos_x, pos_z) >> BH_VPF_TERRAIN_SHIFT);
                s16 max_extent = (btype->half_depth < btype->half_width) ? btype->half_width : btype->half_depth;
                f32 dir_x = (f32)(pos_x / 4) - gBhConstFlt_0062;
                f32 dir_y = 0.0f;
                f32 dir_z = (f32)(pos_z / 4) - gBhConstFlt_0064;

                bld->pos_y = (s16)(bld->pos_y + (((s32)(bld->pos_y - ground_y) - btype->height) / (s32)bld->anim_timer));
                guNormalize(&dir_x, &dir_y, &dir_z);

                if ((gBhState_0017 & 7U) == 0U) {
                    DestructiblesAnd_028(
                        pos_x, ground_y, pos_z, (s16)(max_extent * 2),
                        0x14, 0, 0x28U, 0xC8U,
                        BH_VPF_DEBRIS_R_BROWN, BH_VPF_DEBRIS_G_BROWN, BH_VPF_DEBRIS_B_BROWN
                    );
                }
                if ((gBhState_0017 & 3U) == 0U) {
                    WaveAnd_046(pos_x, ground_y, pos_z, BH_VPF_WAVE_SCALE_LARGE);
                }
                if ((gBhState_0017 & 1U) == 0U) {
                    HudAnd_011(pos_x, ground_y, pos_z, 0, 0x7F, 0, 0xC8U, 0xFFU, 0x50, 0x14U, BH_VPF_SPARK_LIFE_6A, BH_VPF_SPARK_LIFE_53, 0U);
                    HudAnd_011(pos_x, ground_y, pos_z, 0, -0x7F, 0, 0xC8U, 0xFFU, 0x50, 0x14U, 0xFFU, 0xFFU, 0U);
                }
            }
        } else if (bld->health <= 0) {
            VehiclePhysics_172((s32)bld_id);
            if (gBhState_0039 != 2U) {
                if ((bld->flags & BH_VPF_BLD_FLAG_DESTROYED) == 0U) {
                    gBhState_0427 += 1;
                }
                gBhState_0428 += 1;
                TerrainCollision_038(bld->occupant_count);
            }

            if (((buildings[sorted_ids[i]].flags & BH_VPF_BLD_FLAG_ACTIVE) != 0U) && (i < BH_VPF_BLD_SORT_LAST)) {
                s32 shift_idx = i;

                do {
                    u8 next_id = sorted_ids[shift_idx + 1];

                    sorted_ids[shift_idx] = next_id;
                    shift_idx += 1;
                    if ((buildings[next_id].flags & BH_VPF_BLD_FLAG_ACTIVE) == 0U) {
                        break;
                    }
                } while (shift_idx < BH_VPF_BLD_SORT_LAST);
            }

            if (bld->zone_id != -1) {
                void *zones_raw = &gGameData_0364;
                BhVpfEraZoneTable *era_zones = zones_raw;

                era_zones[gBhState_0004 - 1].entries[bld->zone_id].occupant_count_0A -= (s16)bld->occupant_count;
            }

            bld->occupant_count = 0U;
            bld->flags &= ~BH_VPF_BLD_FLAG_ACTIVE;
            i -= 1;
            bld->pos_y = (s16)(PlayerControl_012(bld->pos_x, bld->pos_z) >> BH_VPF_TERRAIN_SHIFT);

            if (gBhState_0004 == BH_VPF_ERA_3) {
                if (btype->model_dl == BhVpf_HostToGuest(gRspSegment_0150)) {
                    WeaponsAnd_087();
                }
            } else if (gBhState_0004 == BH_VPF_ERA_4) {
                if (btype->model_dl == BhVpf_HostToGuest(gRspSegment_0153)) {
                    WeaponsAnd_087();
                }
            } else if (gBhState_0004 == BH_VPF_ERA_5) {
                u32 model_dl = btype->model_dl;

                if (model_dl == BhVpf_HostToGuest(gRspSegment_0161)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_1A);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0158)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_16);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0157)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_18);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0162)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_16);
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_1A);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0155)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_16);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0163)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_17);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0159)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_1A);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0156)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_18);
                } else if (model_dl == BhVpf_HostToGuest(gRspSegment_0160)) {
                    SceneAnd_074(bld->pos_x, bld->pos_y, bld->pos_z, BH_VPF_SCENE_FX_10);
                }
            }
        } else if ((bld->flags & BH_VPF_BLD_FLAG_DESTROYED) != 0U) {
            if (((bld->flags & BH_VPF_BLD_FLAG_CRITICAL) == 0U) && (bld->health < (btype->max_health >> 2))) {
                bld->flags |= BH_VPF_BLD_FLAG_CRITICAL | BH_VPF_BLD_FLAG_BURN_TICK;
                if ((gBhState_0004 < BH_VPF_ERA_5) &&
                    ((gBhState_0004 != BH_VPF_ERA_4) || (bld->type_id != 4U)) &&
                    ((gBhState_0004 != BH_VPF_ERA_3) || (bld->type_id != 2U))) {
                    HudAnd_083(
                        bld->pos_x,
                        (s16)(s32)((f64)bld->pos_y + ((f64)btype->height * BH_VPF_SMOKE_Y_RATIO)),
                        bld->pos_z,
                        BH_VPF_HIT_FLASH_TICKS,
                        BH_VPF_HIT_FLASH_COLOR,
                        BH_VPF_HIT_FLASH_COLOR,
                        (s16)bld_id,
                        0U
                    );
                }
            }
            if ((VehiclePhysics_127(bld_id) != 0) && (((((u32)i * 7U) + gBhState_0017) & 0x1FU) == 0U)) {
                s32 rand_x = Core_Routine_037() & BH_VPF_HALFWORD_MASK;
                s32 rand_y = Core_Routine_037() & BH_VPF_HALFWORD_MASK;
                s32 rand_z = Core_Routine_037() & BH_VPF_HALFWORD_MASK;

                DestructiblesAnd_028(
                    (s16)(((rand_x >> 9) + bld->pos_x) - 0x40),
                    (s16)((bld->pos_y + btype->height) - (rand_y >> 9)),
                    (s16)(((rand_z >> 9) + bld->pos_z) - 0x40),
                    (s16)((Core_Routine_037() + BH_VPF_BURN_SFX_TIMER_LIMIT) >> 9),
                    8, 8, 0x32U, 0xC8U,
                    BH_VPF_DEBRIS_R_GRAY, BH_VPF_DEBRIS_R_GRAY, BH_VPF_DEBRIS_R_GRAY
                );
            }
            if (((bld->flags & BH_VPF_BLD_FLAG_BURN_TICK) != 0U) && (((bld_id + gBhState_0017) % BH_VPF_BURN_DAMAGE_PERIOD) == 0U)) {
                bld->anim_timer = 0U;
                VehiclePhysics_154(bld_id, 1);
            }
        } else if (bld->health < (btype->max_health >> 1)) {
            bld->flags |= BH_VPF_BLD_FLAG_DESTROYED | BH_VPF_BLD_FLAG_DAMAGED_FX;
            if (gBhState_0039 != 2U) {
                gBhState_0427 += 1;
            }
        }

        if (bld->anim_timer == 1U) {
            bld->anim_timer = 0U;
        }
        if (((bld->flags & BH_VPF_BLD_FLAG_DAMAGED_FX) != 0U) && (bld->occupant_count != 0U) &&
            ((gBhState_0017 % BH_VPF_SMOKE_SOUND_PERIOD) == 0U)) {
            TerrainCollision_028(bld_id);
        }

        {
            s16 wave_id = 0;
            f32 wave_scale = 0.0f;

            if ((gBhState_0004 == BH_VPF_ERA_3) && (btype->model_dl == BhVpf_HostToGuest(gRspSegment_0147))) {
                wave_id = BH_VPF_WAVE_ID_32;
                wave_scale = BH_VPF_WAVE_SCALE_SMALL;
            } else if ((gBhState_0004 == BH_VPF_ERA_1) &&
                       (btype->model_dl == BhVpf_HostToGuest(gRspSegment_0137)) &&
                       (BhVpf_TestBitmaskPair(0, BH_VPF_BITMASK_DOOR_13) == 0)) {
                wave_id = BH_VPF_WAVE_ID_175;
                wave_scale = BH_VPF_WAVE_SCALE_SMALL;
            } else if (((gBhState_0004 == BH_VPF_ERA_2) && (btype->model_dl == BhVpf_HostToGuest(gRspSegment_0143))) ||
                       ((gBhState_0004 == BH_VPF_ERA_4) && (btype->model_dl == BhVpf_HostToGuest(gRspSegment_0154))) ||
                       ((gBhState_0004 == BH_VPF_ERA_5) && (btype->model_dl == BhVpf_HostToGuest(gRspSegment_0160)))) {
                wave_id = BH_VPF_WAVE_ID_17F;
                wave_scale = BH_VPF_WAVE_SCALE_MED;
            }

            if (wave_id != 0) {
                void *player_raw = BhVpf_GuestToHost(gBhState_0019);
                const BhVpfPlayerEntity *player = player_raw;
                s32 dx = player->pos_x - bld->pos_x;
                s32 dz = player->pos_z - bld->pos_z;

                if (((dx * dx) + (dz * dz)) < BH_VPF_WAVE_DIST_SQ_LIMIT) {
                    WaveAnd_058(&bld->pos_x, wave_id, bld->pos_x, bld->pos_y, bld->pos_z, wave_scale);
                }
            }
        }
    }
}

void VehiclePhysics_148(s16 bld_idx, s16 *out_x, s16 *out_y, s16 *out_z) {
    s16 door_yaw;
    u8 use_alt = (VehiclePhysics_134(bld_idx) != 0) ? 1U : 0U;

    VehiclePhysics_122((u8)bld_idx, use_alt, out_x, out_y, out_z, &door_yaw);
}

s32 VehiclePhysics_149(s16 bld_idx, s16 *out_x, s16 *out_y, s16 *out_z) {
    s16 door_yaw;
    u8 use_alt = (VehiclePhysics_134(bld_idx) != 0) ? 1U : 0U;

    if (VehiclePhysics_122((u8)bld_idx, use_alt, out_x, out_y, out_z, &door_yaw) == 0) {
        return 0;
    }

    *out_x = (s16)(s32)((f64)*out_x + (-BH_VPF_REVEAL_DIST_OFFSET * ((f64)(f32)sins((u16)door_yaw) / BH_VPF_TRIG_SCALE)));
    *out_z = (s16)(s32)((f64)*out_z + (-BH_VPF_REVEAL_DIST_OFFSET * ((f64)(f32)coss((u16)door_yaw) / BH_VPF_TRIG_SCALE)));
    return 1;
}

s32 VehiclePhysics_150(u8 bld_idx, s32 actor_idx) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    BhVpfBuilding *bld = &buildings[bld_idx];
    void *actors_raw = &gBhState_0007;
    const BhVpfActorSlot *actors = actors_raw;
    const BhVpfActorSlot *actor;
    const BhVpfBuildingType *btypes = BhVpf_GetBuildingTypes();

    if ((bld->flags & BH_VPF_BLD_FLAG_ACTIVE) == 0U) {
        return 0;
    }

    actor = &actors[actor_idx];
    if (actor->active_38 == BH_VPF_ACTOR_INACTIVE) {
        return 0;
    }

    if (actor->kind_24 == 1U) {
        GameLoop_077(actor->event_id_3F);
        WorldGrid_018((u8)actor_idx);
        return 0;
    }

    if (bld->occupant_count < btypes[bld->type_id].max_occupants) {
        WorldGrid_018((u8)actor_idx);
        bld->occupant_count = (u8)(bld->occupant_count + 1U);
        if (bld->zone_id == -1) {
            gArenaWork_0681 += 1;
        } else {
            void *zones_raw = &gGameData_0364;
            BhVpfEraZoneTable *era_zones = zones_raw;

            era_zones[gBhState_0004 - 1].entries[bld->zone_id].occupant_count_0A += 1;
        }
        return 1;
    }

    return 0;
}

/* Evaluates a candidate building against flag masks and updates the closest Chebyshev-distance bucket. */
static void BhVpf_CheckSearchCandidate(
    const BhVpfBuilding *bld,
    u8 bld_idx,
    s32 tile_x,
    s32 tile_z,
    u32 req_mask,
    u16 excl_flags,
    s16 *best_dist,
    u8 *candidates,
    u8 *cand_count
) {
    u32 flags_shifted = bld->flags >> BH_VPF_BLD_FLAG_SHIFT;

    if (((flags_shifted & req_mask) != 0U) && ((flags_shifted & excl_flags) == 0U)) {
        s16 dx = (s16)((bld->pos_x >> BH_VPF_TERRAIN_SHIFT) - tile_x);
        s16 dz = (s16)((bld->pos_z >> BH_VPF_TERRAIN_SHIFT) - tile_z);
        s16 dist = MAX(ABS(dx), ABS(dz));

        if (dist > 0) {
            if (dist < (*best_dist - 1)) {
                *cand_count = 0U;
            }
            if ((dist <= (*best_dist + 1)) && (*cand_count != BH_VPF_SEARCH_CAND_MAX)) {
                candidates[*cand_count] = bld_idx;
                *cand_count = (u8)(*cand_count + 1U);
                *best_dist = dist;
            }
        }
    }
}

s16 VehiclePhysics_151(s16 pos_x, s16 pos_z, s16 max_dist, s32 req_flags, u16 excl_flags) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    s32 tile_x = pos_x >> BH_VPF_TERRAIN_SHIFT;
    s32 tile_z = pos_z >> BH_VPF_TERRAIN_SHIFT;
    s16 best_dist = max_dist;
    u32 req_mask = (u32)(req_flags & BH_VPF_HALFWORD_MASK);
    s32 idx_fwd;
    s32 idx_bwd;
    u8 candidates[BH_VPF_SEARCH_CAND_MAX];
    u8 cand_count = 0U;
    s16 anchor_z_tile;

    idx_fwd = (s32)BhVpf_FindBuildingByZ((s16)((s16)tile_z << BH_VPF_TERRAIN_SHIFT));
    idx_bwd = idx_fwd;
    anchor_z_tile = (s16)(buildings[idx_fwd].pos_z >> BH_VPF_TERRAIN_SHIFT);

    if ((((anchor_z_tile - (s16)tile_z) < best_dist) || (((s16)tile_z - anchor_z_tile) < best_dist)) &&
        ((idx_fwd != BH_VPF_BLD_SORT_LAST) || (idx_bwd != 0))) {
        do {
            const BhVpfBuilding *bld_fwd;
            const BhVpfBuilding *bld_bwd;

            idx_fwd += 1;
            idx_bwd -= 1;

            if (idx_fwd == BH_VPF_BUILDING_CAP) {
                idx_fwd -= 1;
                bld_fwd = &buildings[idx_fwd];
            } else {
                bld_fwd = &buildings[idx_fwd];
                BhVpf_CheckSearchCandidate(
                    bld_fwd, (u8)idx_fwd, tile_x, tile_z, req_mask, excl_flags,
                    &best_dist, candidates, &cand_count
                );
            }

            if (idx_bwd == -1) {
                idx_bwd += 1;
                bld_bwd = &buildings[idx_bwd];
            } else {
                bld_bwd = &buildings[idx_bwd];
                BhVpf_CheckSearchCandidate(
                    bld_bwd, (u8)idx_bwd, tile_x, tile_z, req_mask, excl_flags,
                    &best_dist, candidates, &cand_count
                );
            }

            if ((((bld_fwd->pos_z >> BH_VPF_TERRAIN_SHIFT) - tile_z) >= best_dist) &&
                ((tile_z - (bld_bwd->pos_z >> BH_VPF_TERRAIN_SHIFT)) >= best_dist)) {
                break;
            }
        } while ((idx_fwd != BH_VPF_BLD_SORT_LAST) || (idx_bwd != 0));
    }

    if (cand_count == 0U) {
        return BH_VPF_NONE_S16;
    }
    return (s16)candidates[gBhState_0017 % cand_count];
}

void VehiclePhysics_152(u8 bld_idx, s32 radius) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    BhVpfBuilding *center = &buildings[bld_idx];
    void *end_raw = &gBhState_0203;
    BhVpfBuilding *end_ptr = end_raw;
    s16 min_z = (s16)(center->pos_z - radius);
    s32 min_x = center->pos_x - radius;
    BhVpfBuilding *cur = &buildings[BhVpf_FindBuildingByZ(min_z)];
    s32 span = radius * 2;
    s32 max_z = min_z + span;

    while ((cur < end_ptr) && (cur->pos_z < max_z)) {
        if ((cur->flags & BH_VPF_BLD_FLAG_ACTIVE) != 0U) {
            if ((cur->pos_x >= min_x) && (cur->pos_x < (min_x + span))) {
                cur->flags |= BH_VPF_BLD_FLAG_REVEAL_SUPPRESS;
            }
        }
        cur += 1;
    }
}

void VehiclePhysics_153(s32 bld_idx, s32 allow_destroy) {
    void *init_vec_raw = &gGameData_0284;
    const BhVpfVec3i *init_vec = init_vec_raw;
    BhVpfVec3i local_vec = *init_vec;
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    BhVpfBuilding *bld = &buildings[bld_idx];
    const BhVpfBuildingType *btypes = BhVpf_GetBuildingTypes();
    const BhVpfBuildingType *btype = &btypes[bld->type_id];
    s16 pos_x = bld->pos_x;
    s16 pos_z = bld->pos_z;
    s16 ground_y = (s16)((PlayerControl_012(pos_x, pos_z) >> BH_VPF_TERRAIN_SHIFT) + BH_VPF_BLAST_GROUND_Y_OFF);
    s32 blast_radius = (s32)sqrtf((f32)((btype->half_depth * btype->half_depth) + (btype->half_width * btype->half_width)));
    s32 half_max_hp = btype->max_health / 2;

    (void)local_vec;

    if ((bld->prev_health >= half_max_hp) && (bld->health < half_max_hp)) {
        bld->anim_timer = BH_VPF_COLLAPSE_TIMER_HIT;
        if (VehiclePhysics_127((u8)bld_idx) != 0) {
            if (blast_radius < BH_VPF_BLAST_RADIUS_MID) {
                blast_radius = BH_VPF_BLAST_RADIUS_MID;
            }
            DestructiblesAnd_034(pos_x, ground_y, pos_z, (u16)blast_radius, (u8)((Core_Routine_037() % 4) + 4), NULL);
            WaveAnd_046(pos_x, ground_y, pos_z, BH_VPF_WAVE_SCALE_LARGE);
        }
    }

    if (bld->health <= 0) {
        if (((bld->flags & BH_VPF_BLD_FLAG_INDESTRUCTIBLE) != 0U) && (allow_destroy == 0)) {
            bld->health = 1;
            return;
        }
        if ((bld->flags & BH_VPF_BLD_FLAG_CRITICAL) != 0U) {
            HudAnd_088((u8)bld_idx);
        }
        bld->anim_timer = BH_VPF_COLLAPSE_TIMER_DESTROY;
        if (VehiclePhysics_127((u8)bld_idx) != 0) {
            if (blast_radius < BH_VPF_BLAST_RADIUS_LARGE) {
                blast_radius = BH_VPF_BLAST_RADIUS_LARGE;
            }
            DestructiblesAnd_034(pos_x, ground_y, pos_z, (u16)blast_radius, 0x0CU, NULL);
            DestructiblesAnd_031(pos_x, (s16)(ground_y + BH_VPF_FIRE_RING_Y_OFF), pos_z, BH_VPF_FIRE_RING_RAD, BH_VPF_FIRE_RING_COUNT);
            WaveAnd_046(pos_x, ground_y, pos_z, BH_VPF_WAVE_SCALE_LARGE);
            if (TerrainCollision_117((s8)(pos_x >> BH_VPF_TERRAIN_SHIFT), (s8)(pos_z >> BH_VPF_TERRAIN_SHIFT), BH_VPF_TERRAIN_WATER_FLAG) == 0) {
                DestructiblesAnd_028(pos_x, ground_y, pos_z, (s16)(blast_radius * 2), 5, 0, 0x64U, 0xFFU, 0, 0, 0);
                PlayerControl_017(pos_x, pos_z, (s16)(blast_radius >> BH_VPF_TERRAIN_SHIFT), 0);
            }
        }
    }
}

s32 VehiclePhysics_154(u8 bld_idx, s32 damage) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    BhVpfBuilding *bld = &buildings[bld_idx];
    s8 prev_hp;

    if (bld->anim_timer != 0U) {
        return 0;
    }
    if ((bld->flags & BH_VPF_BLD_FLAG_INDESTRUCTIBLE) != 0U) {
        return 0;
    }
    if (damage <= 0) {
        return 0;
    }

    prev_hp = bld->health;
    bld->prev_health = prev_hp;
    if (prev_hp > 0) {
        if (damage < prev_hp) {
            bld->health = (s8)(prev_hp - damage);
        } else {
            bld->health = 0;
        }
    }

    VehiclePhysics_153((s32)bld_idx, 1);
    if ((bld->health <= 0) && (gArenaWork_0686 == bld->type_id)) {
        gBhState_0208 = 0;
        gBhState_0067 = 0;
    }
    return 1;
}

void VehiclePhysics_155(u8 bld_idx) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    BhVpfBuilding *bld = &buildings[bld_idx];

    if ((bld->health > 0) &&
        ((bld->flags & BH_VPF_BLD_FLAG_ACTIVE) != 0U) &&
        ((bld->flags & BH_VPF_BLD_FLAG_CRITICAL) == 0U)) {
        const BhVpfBuildingType *btypes = BhVpf_GetBuildingTypes();

        HudAnd_083(
            bld->pos_x,
            (s16)(s32)((f64)bld->pos_y + ((f64)btypes[bld->type_id].height * BH_VPF_SMOKE_Y_RATIO)),
            bld->pos_z,
            BH_VPF_HIT_FLASH_TICKS,
            BH_VPF_HIT_FLASH_COLOR,
            BH_VPF_HIT_FLASH_COLOR,
            (s16)bld_idx,
            0U
        );
        bld->health = 1;
        bld->flags |= BH_VPF_BLD_FLAG_CRITICAL;
    }
}

void VehiclePhysics_156(s32 bld_idx) {
    BhVpfBuilding *buildings = BhVpf_GetBuildings();
    BhVpfBuilding *bld = &buildings[(u8)bld_idx];

    bld->health = 0;
    bld->prev_health = 0;
    VehiclePhysics_153((s32)(u8)bld_idx, 1);
}
