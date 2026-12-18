/* Actor damage knockback, death/kill-counter dispatch, articulated part display-list lookup, and debris FX helpers. */
#include "game_api.h"
#include "render/camera_and_projection_dispatch.h"

STATIC_ASSERT(sizeof(BhCamDispActorSlot) == 0x50, "BhCamDispActorSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCamDispActorType) == 0x68, "BhCamDispActorType must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhCamDispWaveEntry) == 0x14, "BhCamDispWaveEntry must be 0x14 bytes");
STATIC_ASSERT(sizeof(BhCamDispPartNode) == 0x10, "BhCamDispPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCamDispPartAux) == 0x10, "BhCamDispPartAux must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCamDispKeyframe) == 0x10, "BhCamDispKeyframe must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCamDispGfxCmd) == 8, "BhCamDispGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCamDispEraZoneEntry) == 0x10, "BhCamDispEraZoneEntry must be 0x10 bytes");
STATIC_ASSERT(sizeof(BhCamDispEraZoneTable) == 0x200, "BhCamDispEraZoneTable must be 0x200 bytes");
STATIC_ASSERT(offsetof(BhCamDispActorSlot, type_id) == 0x1A, "type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhCamDispActorSlot, wave_idx_3E) == 0x3E, "wave_idx_3E must be at 0x3E");
STATIC_ASSERT(offsetof(BhCamDispActorSlot, knockback_x_42) == 0x42, "knockback_x_42 must be at 0x42");
STATIC_ASSERT(offsetof(BhCamDispActorType, debris_id_0C) == 0x0C, "debris_id_0C must be at 0x0C");
STATIC_ASSERT(offsetof(BhCamDispActorType, mass_3A) == 0x3A, "mass_3A must be at 0x3A");
STATIC_ASSERT(offsetof(BhCamDispActorType, death_cb_addr_5C) == 0x5C, "death_cb_addr_5C must be at 0x5C");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *CamDisp_AddrToPtr(u32 addr) {
    BhCamDispAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Reinterprets an arbitrary pointer as s16 * via void * without plain casts. */
static s16 *CamDisp_AsS16Ptr(void *ptr) {
    return ptr;
}

/* Returns the base pointer to the 0x50-byte actor slot table at gBhState_0007. */
static BhCamDispActorSlot *CamDisp_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x68-byte actor archetype table at gArenaWork_0010. */
static const BhCamDispActorType *CamDisp_GetActorTypes(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the base pointer to the 0x14-byte level wave table at gArenaWork_0096. */
static BhCamDispWaveEntry *CamDisp_GetWaves(void) {
    void *raw = &gArenaWork_0096;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static BhCamDispPartNode *CamDisp_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the base pointer to the 0x10-byte auxiliary part table at gArenaWork_0227. */
static const BhCamDispPartAux *CamDisp_GetPartAux(void) {
    void *raw = &gArenaWork_0227;

    return raw;
}

/* Calls BhWorld_TestBitmaskPair with its real 2-arg signature despite void(void) in bh_prototypes.h. */
static s32 CamDisp_TestBitmaskPair(s32 group_idx, u32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCamDispBitmaskTestFn fn = fn_raw;

    return fn(group_idx, bit_idx);
}

/* Calls Audio_Routine_001 with its real pointer return despite void return in bh_prototypes.h. */
static void *CamDisp_ResolveSegmentPtr(u32 seg_addr) {
    void *fn_raw = Audio_Routine_001;
    BhCamDispSegToVirtFn fn = fn_raw;

    return fn(seg_addr);
}

/* Invokes a death callback stored as a 32-bit guest function address in BhCamDispActorType. */
static void CamDisp_InvokeDeathCallback(u32 fn_addr, u8 actor_idx) {
    BhCamDispAddrConv conv = { 0 };

    conv.addr = (uintptr_t)fn_addr;
    conv.death_fn(actor_idx);
}

/* Spawns randomized smoke/debris particles for a dying or burning human actor. */
static s16 *CamDisp_SpawnDeathSmoke(const BhCamDispActorSlot *actor) {
    u16 rand_x = (u16)(s16)Core_Routine_037();
    u16 rand_y = (u16)(s16)Core_Routine_037();
    u16 rand_z = (u16)(s16)Core_Routine_037();

    return HudAnd_033(
        actor->pos_x,
        actor->pos_y,
        actor->pos_z,
        (s8)(((s32)rand_x % 50) - 0x19),
        0x50,
        (s8)(((s32)rand_y % 50) - 0x19),
        0x19U,
        5U,
        (u8)(((s32)rand_z % 8) + 0x0C),
        (u8)((Core_Routine_037() % 35) + 0x69),
        0U,
        0xFFU,
        0U,
        0xFFU
    );
}

/* Resolves the segmented display-list address for an articulated part on an actor. */
static s32 CamDisp_FindPartDisplayList(u8 actor_idx, s16 part_idx) {
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    const BhCamDispActorType *actor_types = CamDisp_GetActorTypes();
    const BhCamDispPartNode *parts = CamDisp_GetParts();
    BhCamDispActorSlot *actor = &actors[actor_idx];
    u32 model_seg = actor_types[actor->type_id].model_seg_00;
    s8 root_child = parts[actor->root_part_idx].child_idx;
    void *cmd_stream = CamDisp_ResolveSegmentPtr(model_seg);
    void *cursor_slot_raw = &cmd_stream;
    s32 *cursor_slot = cursor_slot_raw;

    return CameraAnd_068(cursor_slot, part_idx, (s16)root_child);
}

/* Clamps a knockback impulse component to [-0x1000, 0x1000]. */
static s16 CamDisp_ClampKnockback(s32 value) {
    if (value >= BH_CAM_DISP_KNOCKBACK_MAX + 1) {
        return BH_CAM_DISP_KNOCKBACK_MAX;
    }
    if (value < BH_CAM_DISP_KNOCKBACK_MIN) {
        return BH_CAM_DISP_KNOCKBACK_MIN;
    }
    return (s16)value;
}

void CameraAnd_061(s16 skip_actor_idx) {
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    s32 actor_idx = 0;

    do {
        if ((s32)skip_actor_idx != actor_idx) {
            BhCamDispActorSlot *actor = &actors[actor_idx];
            u8 type_id = actor->type_id;

            if (type_id == BH_CAM_DISP_TYPE_HUMAN) {
                WorldGrid_018((u8)actor_idx);
            } else if (type_id != 0U) {
                CameraAnd_064(&actor->pos_x);
            }
        }
        actor_idx += 1;
    } while (actor_idx != (s32)BH_CAM_DISP_ACTOR_NONE);
}

s32 CameraAnd_062(void) {
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    void *active_raw = &gArenaWork_0069;
    const u8 *active_indices = active_raw;
    s32 idx = (s32)gArenaWork_0221;
    s32 end_idx = (s32)gArenaWork_0222;

    while (idx < end_idx) {
        u8 actor_idx = active_indices[idx];
        BhCamDispActorSlot *actor = &actors[actor_idx];

        idx = (s32)(s16)(idx + 1);
        if ((actor->type_id == BH_CAM_DISP_TYPE_19) &&
            ((s32)actor->subtype_24 >= ((s32)gBhState_0423 - 2))) {
            return 1;
        }
    }

    return 0;
}

s32 CameraAnd_063(s16 *actor_ptr, s16 damage, s16 hit_yaw) {
    void *actor_raw = actor_ptr;
    BhCamDispActorSlot *actor = actor_raw;
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    const BhCamDispActorType *actor_types = CamDisp_GetActorTypes();
    const BhCamDispActorType *orig_type;
    u8 era_zone = actor->era_zone_1B;
    u8 orig_type_id = actor->type_id;
    u8 cur_type_id = orig_type_id;
    u16 cur_mass;

    if ((gBhState_0051 != (s32)era_zone) && (era_zone != BH_CAM_DISP_ACTOR_NONE)) {
        return 0;
    }

    if ((gBhState_0453 != 0) || (gBhState_0004 == BH_CAM_DISP_ERA_COMET)) {
        damage = (s16)(damage >> 1);
    }

    if ((gBhState_0210 & BH_CAM_DISP_CHEAT_HALF_DMG) != 0U) {
        damage = (s16)(s32)((f32)damage * gBhConstFlt_0047);
    }

    if (((actor->flags_20 & BH_CAM_DISP_FLAG_INVULN) != 0U) ||
        (actor_raw == CamDisp_AddrToPtr((u32)gGameData_0012))) {
        damage = 0;
    }

    if (gGameData_0036 != 0U) {
        damage = (s16)(damage * 10);
    }

    if (damage == 0) {
        return 0;
    }

    if (orig_type_id == BH_CAM_DISP_TYPE_HUMAN) {
        u8 subtype = actor->subtype_24;

        if (subtype == BH_CAM_DISP_SUBTYPE_13) {
            return 0;
        }
        if ((subtype != BH_CAM_DISP_SUBTYPE_1) && (subtype != BH_CAM_DISP_SUBTYPE_1D)) {
            DestructiblesAnd_047(
                actor->pos_x,
                (s16)((Core_Routine_037() % 30) + actor->pos_y + 0x1E),
                actor->pos_z,
                damage
            );
            cur_type_id = actor->type_id;
        }
    }

    actor->flags_20 |= BH_CAM_DISP_FLAG_HIT;
    if (cur_type_id == BH_CAM_DISP_TYPE_12) {
        gArenaWork_0478 = (s16)((hit_yaw - actor->heading_yaw) + BH_CAM_DISP_EIGHTH_TURN);
        cur_type_id = actor->type_id;
    }

    cur_mass = actor_types[cur_type_id].mass_3A;
    orig_type = &actor_types[orig_type_id];

    if (((orig_type->flags_54 & BH_CAM_DISP_TYPE_FLAG_NO_KNOCKBACK) == 0U) ||
        ((actor->flags_20 & BH_CAM_DISP_FLAG_ALLOW_KNOCKBACK) != 0U)) {
        f64 impulse = (f64)(((s32)damage * BH_CAM_DISP_IMPULSE_SCALE) / (s32)cur_mass);
        u16 rel_angle = (u16)((hit_yaw - actor->heading_yaw) & 0xFFFF);
        s32 next_kx = (s32)((f64)actor->knockback_x_42 +
                            (impulse * ((f64)(f32)coss(rel_angle) / BH_CAM_DISP_TRIG_SCALE)));
        s32 next_kz = (s32)((f64)actor->knockback_z_44 +
                            (impulse * ((f64)(f32)sins(rel_angle) / BH_CAM_DISP_TRIG_SCALE)));

        actor->knockback_x_42 = CamDisp_ClampKnockback(next_kx);
        actor->knockback_z_44 = CamDisp_ClampKnockback(next_kz);
    }

    if (actor->health <= 0) {
        return 0;
    }

    actor->health = (s16)(actor->health - damage);
    if (actor->health > 0) {
        if ((orig_type_id >= 2U) &&
            ((actor->flags_20 & BH_CAM_DISP_FLAG_ACTIVE_MASK) != 0U) &&
            (actor->hit_flash_timer_37 == 0U)) {
            actor->hit_flash_timer_37 = BH_CAM_DISP_HIT_FLASH_TICKS;
        }
        return 0;
    }

    if (((orig_type_id == BH_CAM_DISP_TYPE_12) && (gBhState_0004 != BH_CAM_DISP_ERA_COMET)) ||
        ((gBhState_0004 == BH_CAM_DISP_ERA_COMET) && (orig_type_id == BH_CAM_DISP_TYPE_26))) {
        if (actor->health < BH_CAM_DISP_MIN_CLAMP_HP) {
            actor->health = BH_CAM_DISP_MIN_CLAMP_HP;
        }
        return 0;
    }

    if ((actor->flags_20 & BH_CAM_DISP_FLAG_DEAD_MASK) == 0U) {
        s16 score = orig_type->score_14;

        if (score != 0) {
            void *pstate_raw = CamDisp_AddrToPtr(gBhState_0214);
            BhCamDispPlayerState *pstate = pstate_raw;
            s16 award = ((gBhState_0210 & BH_CAM_DISP_HALF_SCORE_MASK) != 0U) ? (s16)(score >> 1) : score;

            pstate->score_30 += (s32)award;
            HudAnd_063(actor->pos_x, actor->pos_y, actor->pos_z, award);
        }

        if (orig_type_id == BH_CAM_DISP_TYPE_HUMAN) {
            actor->slot_26 = 0U;
        }

        if ((orig_type_id == BH_CAM_DISP_TYPE_3) ||
            (orig_type_id == BH_CAM_DISP_TYPE_6) ||
            (orig_type_id == BH_CAM_DISP_TYPE_4)) {
            u8 parent_idx = actor->parent_idx_25;

            if ((parent_idx != BH_CAM_DISP_ACTOR_NONE) &&
                (actors[parent_idx].type_id == BH_CAM_DISP_TYPE_19)) {
                TerrainCollision_080(
                    parent_idx,
                    (s8)orig_type_id,
                    BH_CAM_DISP_SCORE_BASE - (gBhState_0004 * BH_CAM_DISP_ERA_STEP)
                );
            }
        }

        if ((orig_type_id == BH_CAM_DISP_TYPE_D) ||
            (orig_type_id == BH_CAM_DISP_TYPE_E) ||
            (orig_type_id == BH_CAM_DISP_TYPE_4) ||
            (orig_type_id == BH_CAM_DISP_TYPE_16)) {
            actor->move_yaw = hit_yaw;
        }

        if (((gBhState_0004 == BH_CAM_DISP_ERA_AMERICA) && (orig_type_id == BH_CAM_DISP_TYPE_9)) ||
            ((gBhState_0004 == BH_CAM_DISP_ERA_JAVA) && (orig_type_id == BH_CAM_DISP_TYPE_26))) {
            actor->flags_20 |= BH_CAM_DISP_FLAG_4000;
        }

        if (((orig_type_id == BH_CAM_DISP_TYPE_E) ||
             (orig_type_id == BH_CAM_DISP_TYPE_D) ||
             (orig_type_id == BH_CAM_DISP_TYPE_4)) &&
            ((s32)orig_type->mass_3A < (s32)damage)) {
            actor->state_47 |= BH_CAM_DISP_STATE_HEAVY_KILL;
        }

        CameraAnd_064(actor_ptr);
    }

    return 1;
}

void CameraAnd_064(s16 *actor_ptr) {
    void *actor_raw = actor_ptr;
    BhCamDispActorSlot *actor = actor_raw;
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    const BhCamDispActorType *actor_types = CamDisp_GetActorTypes();
    BhCamDispWaveEntry *waves = CamDisp_GetWaves();
    s32 actor_idx;
    u8 type_id;

    if ((actor->flags_20 & BH_CAM_DISP_FLAG_DEAD_MASK) != 0U) {
        return;
    }

    type_id = actor->type_id;
    actor->timer_2C = 0x14;

    if ((type_id >= BH_CAM_DISP_TYPE_3) && (type_id != BH_CAM_DISP_TYPE_20)) {
        u8 wave_idx = actor->wave_idx_3E;

        if (wave_idx != BH_CAM_DISP_ACTOR_NONE) {
            waves[wave_idx].remaining_10 -= 1U;
            if ((waves[wave_idx].remaining_10 == 0U) && (gBhState_0039 != 2U)) {
                TerrainCollision_065((s32)wave_idx);
            }
        }
    }

    if ((type_id == BH_CAM_DISP_TYPE_VEHICLE_2) && ((actor->flags_20 & BH_CAM_DISP_FLAG_2000) != 0U)) {
        if ((actor->flags_20 & BH_CAM_DISP_FLAG_4000) != 0U) {
            BhCamDispActorSlot *parent = &actors[actor->parent_idx_25];

            if (((parent->flags_20 & BH_CAM_DISP_FLAG_DEAD_MASK) == 0U) &&
                (parent->type_id == BH_CAM_DISP_TYPE_19)) {
                actor->health = BH_CAM_DISP_MIN_CLAMP_HP;
                return;
            }
        }

        actor_idx = (s32)(actor - actors);
        if (gBhState_0432 == actor_idx) {
            void *pveh_raw = CamDisp_AddrToPtr(gBhState_0019);
            BhCamDispPlayerVehicle *pveh = pveh_raw;

            pveh->flags_20 &= (u16)(~BH_CAM_DISP_VEH_FLAG_MOUNTED);
            actor->flags_20 &= ~BH_CAM_DISP_FLAG_EJECT_MASK;
            if (VehiclePhysics_101(CamDisp_AsS16Ptr(pveh_raw), 1) != NULL) {
                pveh->flags_20 |= BH_CAM_DISP_VEH_FLAG_MOUNTED;
                actor->health = BH_CAM_DISP_MIN_CLAMP_HP;
                actor->flags_20 |= BH_CAM_DISP_FLAG_EJECT_MASK;
                return;
            }
            actor->flags_20 |= BH_CAM_DISP_FLAG_EJECT_MASK;
            gBhState_0432 = -1;
            gBhState_0431 = 0;
            VehiclePhysics_035(CamDisp_AsS16Ptr(pveh_raw), (u16)Core_Routine_037(), 0x3000, 20.0f);
        } else {
            BhCamDispActorSlot *child = &actors[actor->subtype_24];
            u8 child_subtype = child->subtype_24;

            if (child_subtype == BH_CAM_DISP_SUBTYPE_1D) {
                child->subtype_24 = BH_CAM_DISP_SUBTYPE_1;
                child->slot_48 = 0x30;
            } else if (child_subtype == BH_CAM_DISP_SUBTYPE_4) {
                child->subtype_24 = BH_CAM_DISP_SUBTYPE_14;
                child->slot_48 = 0xA0;
            } else {
                child->subtype_24 = 0U;
                child->slot_48 = 0x40;
            }

            if ((child->flags_20 & BH_CAM_DISP_FLAG_DEAD_INIT) == 0U) {
                child->flags_20 |= (BH_CAM_DISP_FLAG_ALLOW_KNOCKBACK | BH_CAM_DISP_FLAG_4000);
                child->move_yaw = (s16)Core_Routine_037();
                child->speed_fixed = (s16)(Core_Routine_037() >> 6);
                child->pitch_10 = (s16)((Core_Routine_037() >> 8) + 0x200);
                child->timer_2C = 0x64;
            }
        }
    }

    if ((type_id == BH_CAM_DISP_TYPE_HUMAN) &&
        ((actor->subtype_24 == BH_CAM_DISP_SUBTYPE_1) || (actor->subtype_24 == BH_CAM_DISP_SUBTYPE_1D)) &&
        (CamDisp_TestBitmaskPair(0, BH_CAM_DISP_BITMASK_B) == 0) &&
        (CamDisp_TestBitmaskPair(0, BH_CAM_DISP_BITMASK_C) == 0)) {
        actor->health = BH_CAM_DISP_MIN_CLAMP_HP;
        actor->flags_20 |= BH_CAM_DISP_FLAG_4000;
        actor->timer_2C = (s16)((Core_Routine_037() % 40) + 0x3C);
        if ((gBhConst_0001 & 3) == 3) {
            CamDisp_SpawnDeathSmoke(actor);
        }
        return;
    }

    if ((type_id == BH_CAM_DISP_TYPE_A) && ((actor->flags_20 & BH_CAM_DISP_FLAG_2000) != 0U)) {
        gBhState_0430 -= 1;
        if (gBhState_0430 == 0) {
            GameLoop_076(actor->event_id_3F);
        }
    }

    if ((type_id == BH_CAM_DISP_TYPE_1C) && (gBhState_0004 == BH_CAM_DISP_ERA_GREECE)) {
        actor->timer_2C = 0x50;
    }

    if ((actor_types[type_id].flags_54 & BH_CAM_DISP_TYPE_FLAG_KEEP_SPEED) == 0U) {
        actor->speed_fixed = 0;
    }

    actor_idx = (s32)(actor - actors);
    if ((actor->state_47 & BH_CAM_DISP_STATE_HEAVY_KILL) != 0U) {
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            actor_types[type_id].debris_id_0C,
            0U
        );
        actor->timer_2C = 1;
    } else if (actor_types[type_id].death_cb_addr_5C != 0U) {
        CamDisp_InvokeDeathCallback(actor_types[type_id].death_cb_addr_5C, (u8)(actor_idx & 0xFF));
    } else {
        CameraAnd_076((u8)(actor_idx & 0xFF), 0x28, 0, 2);
    }

    if (((actor->flags_20 & BH_CAM_DISP_FLAG_CALL_HARV) != 0U) &&
        ((actor->flags_20 & BH_CAM_DISP_FLAG_ACTIVE_MASK) != 0U)) {
        AlienHarvesters_051((u8)(actor->flags_20 & 7U), 0, actor->move_yaw, actor->heading_yaw, 0U);
    }

    actor->flags_20 |= BH_CAM_DISP_FLAG_DEAD_INIT;
    if ((actor->flags_20 & BH_CAM_DISP_FLAG_1000000) != 0U) {
        u8 parent_idx = actor->parent_idx_25;

        if (actors[parent_idx].type_id == BH_CAM_DISP_TYPE_1A) {
            SceneAnd_052(parent_idx);
        }
    }
}

void CameraAnd_065(s16 part_idx) {
    BhCamDispPartNode *parts = CamDisp_GetParts();

    parts[part_idx].pos_y = (s16)((u16)parts[part_idx].pos_y + BH_CAM_DISP_PART_HIDE_BIT);
}

void CameraAnd_066(u8 actor_idx, s16 part_idx, s16 off_x, s16 off_y, s16 off_z, s8 vel_x, s8 vel_y, s8 vel_z) {
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    BhCamDispActorSlot *actor = &actors[actor_idx];
    const BhCamDispActorType *actor_types = CamDisp_GetActorTypes();
    s32 world_x = 0;
    s32 world_y = 0;
    s32 world_z = 0;
    void *part_dl;
    s16 fx_handle;

    WeaponsAnd_070(&actor->pos_x, off_x, off_y, off_z, &world_x, &world_y, &world_z);
    DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x50U, 0U);
    part_dl = CamDisp_AddrToPtr((u32)CamDisp_FindPartDisplayList(actor_idx, part_idx));
    fx_handle = HudAnd_018(
        (s16)world_x,
        (s16)world_y,
        (s16)world_z,
        0x40,
        -8,
        actor_types[actor->type_id].debris_id_0C,
        part_dl,
        1U
    );
    HudAnd_020((s32)((BH_CAM_DISP_QUARTER_TURN - (u16)actor->heading_yaw) & 0xFFFFU), 0, 0, fx_handle);
    HudAnd_021(vel_x, vel_y, vel_z, fx_handle);
    CameraAnd_065(part_idx);
}

s32 CameraAnd_067(s32 actor_idx) {
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    const BhCamDispActorType *actor_types = CamDisp_GetActorTypes();
    u8 type_id = actors[actor_idx & 0xFF].type_id;
    u32 model_seg = actor_types[type_id].model_seg_00;
    void *hdr_raw;
    const BhCamDispModelHeader *hdr;

    if ((model_seg >> 24) == BH_CAM_DISP_SEG_CODE_MAIN) {
        hdr_raw = Core_Routine_056((s32)model_seg);
    } else {
        hdr_raw = Core_Routine_055((s32)model_seg);
    }
    hdr = hdr_raw;
    return hdr->radius_04;
}

s32 CameraAnd_068(s32 *cursor_slot, s16 target_part, s16 part_idx) {
    void *slot_raw = cursor_slot;
    BhCamDispGfxCmd **cursor_ptr = slot_raw;
    const BhCamDispPartNode *parts = CamDisp_GetParts();
    s16 cur_part = part_idx;
    s32 depth = 0;
    s32 found_addr = 0;

    while (cur_part != BH_CAM_DISP_PART_NONE) {
        BhCamDispGfxCmd *cmd;
        BhCamDispGfxCmd *next_cmd;

        do {
            cmd = *cursor_ptr;
            next_cmd = cmd + 1;
            if (cmd->op == BH_CAM_DL_OP_MTX) {
                depth += 1;
            } else if (cmd->op == BH_CAM_DL_OP_POPMTX) {
                depth -= 1;
            }
            *cursor_ptr = next_cmd;
        } while ((depth != 1) || (next_cmd->op != BH_CAM_DL_OP_DL));

        if (cur_part == target_part) {
            found_addr = next_cmd->arg_04;
        } else {
            s8 child_idx = parts[cur_part].child_idx;

            if (child_idx != BH_CAM_DISP_PART_NONE) {
                found_addr = CameraAnd_068(cursor_slot, target_part, (s16)child_idx);
            }
        }

        if (found_addr != 0) {
            return found_addr;
        }

        cur_part = (s16)parts[cur_part].sibling_idx;
    }

    do {
        BhCamDispGfxCmd *cmd = *cursor_ptr;

        if (cmd->op == BH_CAM_DL_OP_MTX) {
            depth += 1;
        } else if (cmd->op == BH_CAM_DL_OP_POPMTX) {
            depth -= 1;
        }
        *cursor_ptr = cmd + 1;
    } while (depth != 0);

    return 0;
}

void CameraAnd_069(u8 actor_idx, s16 part_idx) {
    (void)CamDisp_FindPartDisplayList(actor_idx, part_idx);
}

void CameraAnd_070(u8 actor_idx, u32 interval, s32 spread) {
    if (((gBhState_0017 + (u32)actor_idx) % interval) == (u32)(Core_Routine_037() % (s32)interval)) {
        u16 rand_x = (u16)(s16)Core_Routine_037();
        u16 rand_y = (u16)(s16)Core_Routine_037();
        u16 rand_z = (u16)(s16)Core_Routine_037();
        BhCamDispActorSlot *actors = CamDisp_GetActors();
        const BhCamDispActorSlot *actor = &actors[actor_idx];
        s32 half_spread = spread / 2;

        DestructiblesAnd_028(
            (s16)((((s32)rand_x % spread) + (s32)actor->pos_x) - half_spread),
            (s16)(((s32)rand_y >> 10) + (s32)actor->pos_y),
            (s16)((((s32)rand_z % spread) + (s32)actor->pos_z) - half_spread),
            (s16)((Core_Routine_037() + BH_CAM_DISP_SMOKE_LIFE_BIAS) >> 11),
            8,
            8,
            0x32U,
            0xC8U,
            0x64U,
            0x64U,
            0x64U
        );
    }
}

void CameraAnd_071(
    s32 unused_arg,
    s16 part_idx,
    s16 angle_min,
    s16 angle_max,
    s16 base_angle,
    s16 tilt_base,
    s16 tilt_range,
    s32 dur_min,
    s32 dur_max
) {
    const BhCamDispPartNode *parts = CamDisp_GetParts();
    const BhCamDispPartAux *part_aux = CamDisp_GetPartAux();
    void *default_kf_raw = &gGameData_0056;
    const BhCamDispKeyframe *default_kf = default_kf_raw;
    BhCamDispKeyframe keyframe = *default_kf;

    (void)unused_arg;

    if (parts[part_idx].anim_active_0E == 0) {
        s16 rand_offset = (s16)((Core_Routine_037() % (s32)(angle_max - angle_min)) + angle_min);

        if (base_angle < part_aux[part_idx].angle_threshold_00) {
            rand_offset = (s16)(-rand_offset);
        }
        keyframe.rot_z_06 = (s16)(rand_offset + base_angle);
        keyframe.rot_y_0A = (s16)((Core_Routine_037() % (s32)tilt_range) + tilt_base);
        keyframe.duration_0E = (s16)dur_min;
        if (dur_min != dur_max) {
            keyframe.duration_0E = (s16)(keyframe.duration_0E + (Core_Routine_037() % (dur_max - dur_min)));
        }
        WorldGrid_072((u8)part_idx, &keyframe);
    }
    WorldGrid_074(part_idx);
}

s16 *CameraAnd_072(u8 actor_idx) {
    BhCamDispActorSlot *actors = CamDisp_GetActors();
    BhCamDispActorSlot *actor = &actors[actor_idx];
    u32 flags = actor->flags_20;

    if ((flags & BH_CAM_DISP_FLAG_DEAD_INIT) == 0U) {
        if ((flags & BH_CAM_DISP_FLAG_ACTIVE_MASK) != 0U) {
            u8 subtype = actor->subtype_24;

            if ((subtype == BH_CAM_DISP_SUBTYPE_1) || (subtype == BH_CAM_DISP_SUBTYPE_1D)) {
                if ((gBhConst_0001 & 3) != 0) {
                    CamDisp_SpawnDeathSmoke(actor);
                }
                WaveAnd_062(actor_idx, BH_CAM_DISP_SFX_HUMAN_DEATH);
            } else {
                if ((gBhConst_0001 & 3) == 3) {
                    DestructiblesAnd_047(actor->pos_x, actor->pos_y, actor->pos_z, 0xC8);
                }
                if ((subtype == BH_CAM_DISP_SUBTYPE_14) ||
                    (subtype == BH_CAM_DISP_SUBTYPE_B) ||
                    (subtype == BH_CAM_DISP_SUBTYPE_C) ||
                    (subtype == BH_CAM_DISP_SUBTYPE_4)) {
                    WaveAnd_062(actor_idx, BH_CAM_DISP_SFX_LARGE_DEATH);
                } else {
                    WaveAnd_062(actor_idx, BH_CAM_DISP_SFX_SMALL_DEATH);
                }
            }
        }

        if ((actor->flags_20 & BH_CAM_DISP_FLAG_80) != 0U) {
            gArenaWork_0684 -= 1;
        }

        if (actor->zone_group_3D != -1) {
            void *era_zones_raw = &gGameData_0364;
            BhCamDispEraZoneTable *era_zones = era_zones_raw;
            s32 era_idx = gBhState_0004 - 1;

            era_zones[era_idx].entries[actor->zone_group_3D].kill_count_0C += 1;
        } else {
            gArenaWork_0682 += 1;
        }

        if (gBhState_0039 != 2U) {
            u8 subtype = actor->subtype_24;

            if ((subtype != BH_CAM_DISP_SUBTYPE_1) && (subtype != BH_CAM_DISP_SUBTYPE_1D)) {
                if ((subtype == BH_CAM_DISP_SUBTYPE_14) ||
                    (subtype == BH_CAM_DISP_SUBTYPE_B) ||
                    (subtype == BH_CAM_DISP_SUBTYPE_C) ||
                    (subtype == BH_CAM_DISP_SUBTYPE_4)) {
                    gBhState_0006 -= 1;
                }
                TerrainCollision_038(1U);
            }
        }

        if ((actor->subtype_24 == BH_CAM_DISP_SUBTYPE_F) ||
            (actor->subtype_24 == BH_CAM_DISP_SUBTYPE_10)) {
            gArenaWork_0206 -= 1;
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            osSyncPrintf("Rioter %d Dead\n", (s32)gArenaWork_0206);
        }

        actor->timer_2C = BH_CAM_DISP_CORPSE_TIMER;
        return NULL;
    }

    if ((actor->timer_2C == 1) && ((flags & BH_CAM_DISP_FLAG_ACTIVE_MASK) != 0U)) {
        u8 subtype = actor->subtype_24;

        if (((subtype == BH_CAM_DISP_SUBTYPE_1) || (subtype == BH_CAM_DISP_SUBTYPE_1D)) &&
            ((gBhConst_0001 & 3) != 0)) {
            return CamDisp_SpawnDeathSmoke(actor);
        }
        if ((gBhConst_0001 & 3) == 3) {
            DestructiblesAnd_047(actor->pos_x, actor->pos_y, actor->pos_z, 0xC8);
        }
    }

    return NULL;
}
