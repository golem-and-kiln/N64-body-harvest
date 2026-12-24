/* Siberia boss phase transitions, articulated wing/turret attacks, and projectile handlers. */
#include "game_api.h"
#include "eras/era_siberia_handlers.h"

STATIC_ASSERT(sizeof(EraSiberiaHandlersBhSiberiaActor) == BH_SIBERIA_ACTOR_STRIDE, "BhSiberiaActor must be 0x50 bytes");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, yaw) == 0x06, "BhSiberiaActor.yaw must be at 0x06");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, target_x) == 0x14, "BhSiberiaActor.target_x must be at 0x14");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, type_id) == 0x1A, "BhSiberiaActor.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, flags) == 0x20, "BhSiberiaActor.flags must be at 0x20");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, parent_idx) == 0x25, "BhSiberiaActor.parent_idx must be at 0x25");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, phase_timer) == 0x2C, "BhSiberiaActor.phase_timer must be at 0x2C");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, anim_step) == 0x36, "BhSiberiaActor.anim_step must be at 0x36");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, spawn_count_3c) == 0x3C, "BhSiberiaActor.spawn_count_3c must be at 0x3C");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, contact_flags_47) == 0x47, "BhSiberiaActor.contact_flags_47 must be at 0x47");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, lift_offset_48) == 0x48, "BhSiberiaActor.lift_offset_48 must be at 0x48");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaActor, recoil_offset_4c) == 0x4C, "BhSiberiaActor.recoil_offset_4c must be at 0x4C");
STATIC_ASSERT(sizeof(BhSiberiaAnchorActor) == BH_SIBERIA_ACTOR_STRIDE, "BhSiberiaAnchorActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSiberiaMasterActor) == BH_SIBERIA_ACTOR_STRIDE, "BhSiberiaMasterActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(EraSiberiaHandlersBhSiberiaPartNode) == BH_SIBERIA_PART_STRIDE, "BhSiberiaPartNode must be 0x10 bytes");
STATIC_ASSERT(sizeof(EraSiberiaHandlersBhSiberiaEnemyDef) == BH_SIBERIA_ENEMY_DEF_STRIDE, "BhSiberiaEnemyDef must be 0x68 bytes");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaEnemyDef, max_health) == 0x3A, "BhSiberiaEnemyDef.max_health must be at 0x3A");
STATIC_ASSERT(offsetof(EraSiberiaHandlersBhSiberiaEnemyDef, hover_height) == 0x58, "BhSiberiaEnemyDef.hover_height must be at 0x58");
STATIC_ASSERT(sizeof(BhSiberiaVehicleDef) == 0x70, "BhSiberiaVehicleDef must be 0x70 bytes");

/* Returns the actor array anchored at gBhState_0007. */
static EraSiberiaHandlersBhSiberiaActor *Siberia_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the anchor-actor view of gBhState_0007 for parent coordinate reads. */
static BhSiberiaAnchorActor *Siberia_GetAnchorActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the master-actor view of gBhState_0007 for linked-index reads. */
static BhSiberiaMasterActor *Siberia_GetMasterActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part array anchored at gArenaWork_0002. */
static EraSiberiaHandlersBhSiberiaPartNode *Siberia_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Returns the enemy archetype array anchored at gArenaWork_0010. */
static EraSiberiaHandlersBhSiberiaEnemyDef *Siberia_GetEnemyDefs(void) {
    void *raw = &gArenaWork_0010;

    return raw;
}

/* Returns the player/vehicle archetype array anchored at gArenaWork_0018. */
static const BhSiberiaVehicleDef *Siberia_GetVehicleDefs(void) {
    void *raw = &gArenaWork_0018;

    return raw;
}

/* Returns the active player/vehicle entity pointed to by gBhState_0019. */
static EraSiberiaHandlersBhSiberiaPlayer *Siberia_GetPlayer(void) {
    BhSiberiaAddrConv conv = { 0 };

    conv.addr = (uintptr_t)gBhState_0019;
    return conv.ptr;
}

/* Calls CameraAnd_069 and returns the resolved part transform pointer. */
static void *Siberia_FindNodePtr(u8 actor_idx, s16 part_idx) {
    void *fn_raw = CameraAnd_069;
    BhSiberiaFindNodePtrFn find_fn = fn_raw;

    return find_fn(actor_idx, part_idx);
}

/* Spawns a ground/air shockwave via WeaponsAnd_055's full 5-argument signature. */
static void Siberia_SpawnShockwave(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, s32 extra_arg) {
    void *fn_raw = WeaponsAnd_055;
    BhSiberiaShockwaveFn shock_fn = fn_raw;

    shock_fn(pos_x, pos_y, pos_z, radius, extra_arg);
}

/* Returns non-zero when the player is inside the primary boss phase-shift box. */
static s32 Siberia_PlayerInTriggerBoxA(const EraSiberiaHandlersBhSiberiaPlayer *player) {
    return (player->pos_x >= BH_SIBERIA_TRIGGER_A_X_MIN) &&
           (player->pos_x < BH_SIBERIA_TRIGGER_A_X_MAX) &&
           (player->pos_z >= BH_SIBERIA_TRIGGER_A_Z_MIN) &&
           (player->pos_z < BH_SIBERIA_TRIGGER_A_Z_MAX);
}

/* Returns non-zero when the player is inside the secondary boss phase-shift box. */
static s32 Siberia_PlayerInTriggerBoxB(const EraSiberiaHandlersBhSiberiaPlayer *player) {
    return (player->pos_x >= BH_SIBERIA_TRIGGER_B_X_MIN) &&
           (player->pos_x < BH_SIBERIA_TRIGGER_B_X_MAX) &&
           (player->pos_z >= BH_SIBERIA_TRIGGER_B_Z_MIN) &&
           (player->pos_z < BH_SIBERIA_TRIGGER_B_Z_MAX);
}

/* Returns non-zero when the player is inside the fallback boss phase-shift box. */
static s32 Siberia_PlayerInTriggerBoxC(const EraSiberiaHandlersBhSiberiaPlayer *player) {
    return (player->pos_x >= BH_SIBERIA_TRIGGER_C_X_MIN) &&
           (player->pos_x < BH_SIBERIA_TRIGGER_C_X_MAX) &&
           (player->pos_z >= BH_SIBERIA_TRIGGER_C_Z_MIN) &&
           (player->pos_z < BH_SIBERIA_TRIGGER_C_Z_MAX);
}

/* Evaluates normalized fixed-16 sine in [-1.0, 1.0]. */
static f64 Siberia_SinNorm(u16 angle) {
    return (f64)(f32)sins(angle) / BH_SIBERIA_TRIG_SCALE;
}

/* Evaluates normalized fixed-16 cosine in [-1.0, 1.0]. */
static f64 Siberia_CosNorm(u16 angle) {
    return (f64)(f32)coss(angle) / BH_SIBERIA_TRIG_SCALE;
}

/* Applies radial knockback, damage, dust burst, and impact sound against the player. */
static void Siberia_PushAndDamagePlayer(
    u8 actor_idx,
    const EraSiberiaHandlersBhSiberiaActor *actor,
    EraSiberiaHandlersBhSiberiaPlayer *player,
    s16 damage,
    s16 push_yaw,
    s16 push_dist,
    f32 push_speed,
    u8 dust_scale
) {
    u16 push_angle = (u16)((actor->yaw + BH_SIBERIA_QUARTER_TURN) & BH_SIBERIA_FULL_ANGLE_MASK);
    f32 dir_x = (f32)Siberia_SinNorm(push_angle);
    f32 dir_z = (f32)(-Siberia_CosNorm(push_angle));

    VehiclePhysics_035(&player->pos_x, (u16)push_yaw, push_dist, push_speed);
    WeaponsAnd_046(&player->pos_x, damage, actor->pos_x, actor->pos_z);
    DestructiblesAnd_034(player->pos_x, player->pos_y, player->pos_z, 0x64U, 0U, NULL);
    HudAnd_011(
        player->pos_x,
        player->pos_y,
        player->pos_z,
        (s8)(s32)(dir_x * BH_SIBERIA_PUSH_VEL_SCALE),
        0x50,
        (s8)(s32)(dir_z * BH_SIBERIA_PUSH_VEL_SCALE),
        dust_scale,
        0xFFU,
        0x28U,
        0x14U,
        0xFFU,
        0xFFU,
        0xC8U
    );
    WaveAnd_062(actor_idx, BH_SIBERIA_SFX_PUSH_258);
}

s32 Siberia_Task_072(u8 actor_idx, u16 max_angle_diff) {
    const EraSiberiaHandlersBhSiberiaActor *actor = &Siberia_GetActors()[actor_idx];
    const EraSiberiaHandlersBhSiberiaPlayer *player = Siberia_GetPlayer();
    f32 dx = (f32)(player->pos_x - actor->pos_x);
    f32 dz = (f32)(player->pos_z - actor->pos_z);
    s16 target_yaw = Core_Routine_035(dx, dz);
    s32 signed_delta = (s32)target_yaw - (s32)actor->yaw;
    s32 angle_delta;

    if ((-BH_SIBERIA_HALF_TURN - signed_delta) < (signed_delta + BH_SIBERIA_HALF_TURN)) {
        angle_delta = signed_delta + BH_SIBERIA_HALF_TURN;
    } else {
        angle_delta = -BH_SIBERIA_HALF_TURN - signed_delta;
    }

    return (angle_delta < (s32)max_angle_diff) ? 1 : 0;
}

void Siberia_Task_073(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actors = Siberia_GetActors();
    const EraSiberiaHandlersBhSiberiaActor *actor = &actors[actor_idx];
    u8 type_id = actor->type_id;
    u8 spawned_idx = WorldGrid_016(type_id);
    EraSiberiaHandlersBhSiberiaActor *spawned = &actors[spawned_idx];
    EraSiberiaHandlersBhSiberiaEnemyDef *actor_type = &Siberia_GetEnemyDefs()[type_id];

    spawned->spawn_x_2e = BH_SIBERIA_HOME_X;
    spawned->spawn_z_32 = BH_SIBERIA_HOME_Z;
    spawned->flags |= BH_SIBERIA_FLAG_AIRBORNE_8000;
    spawned->target_x = BH_SIBERIA_HOME_X;
    spawned->target_z = BH_SIBERIA_HOME_Z;
    spawned->pos_x = spawned->spawn_x_2e;
    spawned->pos_z = spawned->spawn_z_32;
    spawned->lift_offset_48 = -0x20;
    spawned->health = actor->health;
    spawned->pos_y = (s16)(PlayerControl_012(BH_SIBERIA_HOME_X, BH_SIBERIA_HOME_Z) >>
                           (actor_type->hover_height + 8));
    spawned->step_state_26 = 0U;
    spawned->flags &= ~BH_SIBERIA_FLAG_TARGET_PLAYER;
    actor_type->flags_54 |= BH_SIBERIA_DEF_FLAG_ACTIVE_PAIR;
    WorldGrid_018(actor_idx);
    WorldGrid_025((s32)spawned_idx);
}

void Siberia_Task_074(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actor = &Siberia_GetActors()[actor_idx];
    EraSiberiaHandlersBhSiberiaPartNode *parts = Siberia_GetParts();
    EraSiberiaHandlersBhSiberiaPlayer *player = Siberia_GetPlayer();
    u8 type_id = actor->type_id;
    EraSiberiaHandlersBhSiberiaEnemyDef *actor_type = &Siberia_GetEnemyDefs()[type_id];
    EraSiberiaHandlersBhSiberiaPartNode *root_child = &parts[actor->root_part_idx];
    s16 sub_part_sib = (s16)parts[root_child->child_idx].sibling_idx;
    s32 dist = CameraAnd_012(&player->pos_x, &actor->pos_x);
    s32 ground_y = PlayerControl_012(actor->pos_x, actor->pos_z) >> 8;
    s32 engage_range = BH_SIBERIA_DIST_190;

    if ((actor->sub_mode_24 == 0U) &&
        ((actor->flags & (BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_AIRBORNE_8000)) == 0U) &&
        ((actor->health < ((s32)actor_type->max_health / 4)) ||
         (Siberia_PlayerInTriggerBoxA(player) != 0))) {
        actor->flags |= BH_SIBERIA_FLAG_DIVE_4000;
        actor->step_state_26 = 0U;
    }

    if ((player->type_id != 0U) && (actor->speed > 0)) {
        engage_range = ((actor->flags & BH_SIBERIA_FLAG_AIRBORNE_8000) != 0U)
                           ? BH_SIBERIA_DIST_5DC
                           : BH_SIBERIA_DIST_3E8;
    }

    if ((actor->flags & BH_SIBERIA_FLAG_AIRBORNE_8000) != 0U) {
        if (actor->lift_offset_48 < 0) {
            actor->lift_offset_48 = (s16)(actor->lift_offset_48 + 0x10);
            Siberia_Task_071(actor_idx);
            if (dist < BH_SIBERIA_DIST_7D0) {
                WaveAnd_045((f32)((BH_SIBERIA_DIST_7D0 - dist) / 1000), 1, 1, 1);
            }
            actor->spawn_x_2e = BH_SIBERIA_HOME_X;
            actor->spawn_z_32 = BH_SIBERIA_HOME_Z;
            actor->pos_x = actor->spawn_x_2e;
            actor->pos_z = actor->spawn_z_32;
            AlienHarvesters_050((s8)(actor->flags & BH_SIBERIA_FLAG_COLOR_MASK), actor->pos_x, actor->pos_z);
        } else {
            actor->lift_offset_48 = 0;
            actor_type->target_speed = ((player->type_id == 0U) && (dist < BH_SIBERIA_DIST_5DC)) ? 0x200 : 0x480;

            if (Siberia_PlayerInTriggerBoxB(player) != 0) {
                actor->flags = (actor->flags | BH_SIBERIA_FLAG_DIVE_4000) & ~BH_SIBERIA_FLAG_AIRBORNE_8000;
                actor->step_state_26 = 0U;
                actor->sub_mode_24 = 1U;
            } else {
                if (((actor->contact_flags_47 & BH_SIBERIA_CONTACT_WALL) != 0U) &&
                    (actor->mode_timer_34 > 0)) {
                    actor->mode_timer_34 = 1;
                    actor->angle_2a = actor->base_yaw;
                }

                if (actor->step_state_26 != 0U) {
                    if ((WorldGrid_059(actor_idx, BH_SIBERIA_DIST_C8) != 0) ||
                        (Siberia_Task_072(actor_idx, BH_SIBERIA_SIGHT_RANGE_800) != 0)) {
                        actor->step_state_26 = 0U;
                        actor->target_x = BH_SIBERIA_HOME_X;
                        actor->target_z = BH_SIBERIA_HOME_Z;
                        actor->phase_timer = 0x50;
                    } else {
                        WorldGrid_057(actor_idx);
                    }
                } else {
                    if ((actor->phase_timer == 0) &&
                        (((actor->flags & BH_SIBERIA_FLAG_ODD_TICK_HIGH) != 0U) ||
                         (dist < BH_SIBERIA_DIST_802))) {
                        if ((WorldGrid_059(actor_idx, BH_SIBERIA_DIST_C8) != 0) ||
                            (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_800) == 0)) {
                            actor->step_state_26 = 1U;
                            actor->target_x = BH_SIBERIA_CHARGE_X;
                            actor->target_z = BH_SIBERIA_HOME_Z;
                            WaveAnd_062(actor_idx, BH_SIBERIA_SFX_ROAR);
                        }
                    } else if (WorldGrid_059(actor_idx, BH_SIBERIA_DIST_C8) != 0) {
                        actor->speed = 0;
                        WorldGrid_061((s32)actor_idx, BH_SIBERIA_CHARGE_X, BH_SIBERIA_HOME_Z);
                        actor->angle_2a = actor->yaw;
                        actor->base_yaw = actor->yaw;
                    } else {
                        WorldGrid_057(actor_idx);
                    }

                    if (actor->phase_timer != 0) {
                        actor->phase_timer = (s16)(actor->phase_timer - 1);
                    }
                }

                if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_MASK) == 0U) {
                    if ((dist < engage_range) && (gBhState_0067 != 0)) {
                        actor->flags |= BH_SIBERIA_FLAG_ATTACK_2000;
                    } else {
                        actor->flags |= BH_SIBERIA_FLAG_ATTACK_1000;
                    }
                    actor->anim_step = 0U;
                }
            }
        }
        actor->pos_y = (s16)(actor->lift_offset_48 + ground_y + actor_type->hover_height);
    } else if ((actor->flags & BH_SIBERIA_FLAG_DIVE_4000) != 0U) {
        actor->flags |= BH_SIBERIA_FLAG_AIR_FX_400000;
        actor_type->flags_54 &= ~BH_SIBERIA_DEF_FLAG_ACTIVE_PAIR;
        if (actor->step_state_26 == 0U) {
            actor->anim_step = 0U;
            actor->flags |= BH_SIBERIA_FLAG_DIVE_ACTIVE;
            AlienHarvesters_055((s8)(actor->flags & BH_SIBERIA_FLAG_COLOR_MASK));
        }
        AlienHarvesters_050((s8)(actor->flags & BH_SIBERIA_FLAG_COLOR_MASK), actor->pos_x, actor->pos_z);

        if (actor->step_state_26 < 0x10U) {
            f32 bob = (f32)Siberia_SinNorm((u16)(actor->step_state_26 * BH_SIBERIA_DIVE_BOB_FREQ));

            actor->lift_offset_48 = (bob > 0.0f) ? (s16)(s32)(bob * 400.0f) : (s16)(s32)(bob * 600.0f);
            root_child->rot_y = (u16)(root_child->rot_y + BH_SIBERIA_PART_SPIN_STEP);
        } else {
            actor->flags &= ~BH_SIBERIA_FLAG_DIVE_ACTIVE;
            actor->lift_offset_48 = (s16)(actor->lift_offset_48 - 0x10);
            Siberia_Task_071(actor_idx);
            if (dist < BH_SIBERIA_DIST_7D0) {
                WaveAnd_045((f32)((BH_SIBERIA_DIST_7D0 - dist) / 1000), 1, 1, 1);
            }
            Siberia_Task_070(actor_idx, sub_part_sib);
        }

        actor->step_state_26 = (u8)(actor->step_state_26 + 1U);
        actor->pos_y = (s16)(actor->lift_offset_48 + ground_y + actor_type->hover_height);
        if (actor->step_state_26 >= 0x39U) {
            if (actor->sub_mode_24 == 1U) {
                WorldGrid_018(actor_idx);
            } else {
                Siberia_Task_073(actor_idx);
            }
        }
    } else {
        void *roar_raw = &gSiberiaData_0033;
        s16 *roar_timer = roar_raw;

        actor_type->target_speed = ((player->type_id == 0U) && (dist < BH_SIBERIA_DIST_5DC)) ? 0x200 : 0x300;
        if (((*roar_timer == -1) && (dist < BH_SIBERIA_DIST_5DC)) ||
            (((Core_Routine_037() % 100) == 0) && (dist >= BH_SIBERIA_DIST_1F5) && (*roar_timer == 0))) {
            WaveAnd_062(actor_idx, BH_SIBERIA_SFX_ROAR);
            *roar_timer = 0x32;
        }
        if (*roar_timer > 0) {
            *roar_timer = (s16)(*roar_timer - 1);
        }

        if (dist >= BH_SIBERIA_DIST_2BC) {
            actor->hit_flag_3d = 0;
        }

        if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_MASK) == 0U) {
            if ((dist < engage_range) && (actor->hit_flag_3d == 0) && (gBhState_0067 != 0)) {
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_2000;
            } else {
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_1000;
            }
            actor->anim_step = 0U;
        }

        if (actor->hit_flag_3d != 0) {
            CameraAnd_049(actor_idx, -BH_SIBERIA_DIST_190);
        } else {
            CameraAnd_050(actor_idx, BH_SIBERIA_DIST_C8, BH_SIBERIA_DIST_C8);
        }
    }

    if (Siberia_Task_069(actor_idx) != 0) {
        actor->hit_flag_3d = 1;
    }
    Siberia_Task_068(actor_idx);
    if (actor->cooldown_timer != 0) {
        actor->cooldown_timer = (s16)(actor->cooldown_timer - 1);
    }
}

void Siberia_Task_075(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actor = &Siberia_GetActors()[actor_idx];
    EraSiberiaHandlersBhSiberiaPlayer *player = Siberia_GetPlayer();
    s32 dist = CameraAnd_012(&player->pos_x, &actor->pos_x);

    if (((actor->flags & (BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_AIRBORNE_8000)) == 0U) &&
        (Siberia_PlayerInTriggerBoxA(player) != 0)) {
        actor->flags |= BH_SIBERIA_FLAG_DIVE_4000;
        actor->step_state_26 = 0x38U;
    } else {
        CameraAnd_047(actor_idx);
    }

    if ((actor->flags & BH_SIBERIA_FLAG_AIRBORNE_8000) != 0U) {
        if (Siberia_PlayerInTriggerBoxC(player) != 0) {
            actor->flags = (actor->flags | BH_SIBERIA_FLAG_DIVE_4000) & ~BH_SIBERIA_FLAG_AIRBORNE_8000;
            actor->step_state_26 = 0U;
            actor->sub_mode_24 = 1U;
            return;
        }

        if (actor->lift_offset_48 < 0) {
            actor->lift_offset_48 = (s16)(actor->lift_offset_48 + 0x10);
            if (dist < BH_SIBERIA_DIST_7D0) {
                WaveAnd_045((f32)((BH_SIBERIA_DIST_7D0 - dist) / 1000), 1, 1, 1);
            }
        } else {
            actor->lift_offset_48 = 0;
        }
    } else if ((actor->flags & BH_SIBERIA_FLAG_DIVE_4000) != 0U) {
        if (actor->sub_mode_24 == 1U) {
            WorldGrid_018(actor_idx);
            return;
        }
        Siberia_Task_073(actor_idx);
    }
}

void Siberia_Task_076(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actor = &Siberia_GetActors()[actor_idx];
    EraSiberiaHandlersBhSiberiaPartNode *parts = Siberia_GetParts();
    const EraSiberiaHandlersBhSiberiaEnemyDef *enemy_defs = Siberia_GetEnemyDefs();
    s16 root_part;
    s8 part_a;
    s8 part_a_sib;
    s8 part_a_child;
    s8 part_a_sib_sib;
    s8 part_d;
    s8 part_e;
    s8 part_f;
    s8 part_g;
    EraSiberiaHandlersBhSiberiaPartNode *p_a;
    EraSiberiaHandlersBhSiberiaPartNode *p_a_sib;
    EraSiberiaHandlersBhSiberiaPartNode *p_a_sib_sib;
    EraSiberiaHandlersBhSiberiaPartNode *p_d;
    EraSiberiaHandlersBhSiberiaPartNode *p_e;
    EraSiberiaHandlersBhSiberiaPartNode *p_f;
    s16 part_ids[BH_SIBERIA_PART_CHAIN_076_LEN];
    u8 step;
    s32 world_x;
    s32 world_y;
    s32 world_z;

    if ((actor->flags & BH_SIBERIA_FLAG_DEAD) == 0U) {
        actor->phase_timer = 0xBB8;
        actor->anim_step = 0U;
        return;
    }

    root_part = actor->root_part_idx;
    part_a = parts[root_part].child_idx;
    p_a = &parts[part_a];
    part_a_sib = p_a->sibling_idx;
    part_a_child = p_a->child_idx;
    p_a_sib = &parts[part_a_sib];
    part_a_sib_sib = p_a_sib->sibling_idx;
    p_a_sib_sib = &parts[part_a_sib_sib];
    part_d = p_a_sib_sib->child_idx;
    p_d = &parts[part_d];
    part_e = p_a_sib_sib->sibling_idx;
    p_e = &parts[part_e];
    part_f = p_e->child_idx;
    p_f = &parts[part_f];
    part_g = p_f->child_idx;

    part_ids[0] = root_part;
    part_ids[1] = (s16)part_a;
    part_ids[2] = (s16)part_a_child;
    part_ids[3] = (s16)parts[part_a_child].child_idx;
    part_ids[4] = (s16)part_a_sib;
    part_ids[5] = (s16)p_a_sib->child_idx;
    part_ids[6] = (s16)part_a_sib_sib;
    part_ids[7] = (s16)part_d;
    part_ids[8] = (s16)p_d->child_idx;
    part_ids[9] = (s16)part_e;
    part_ids[10] = (s16)part_f;
    part_ids[11] = (s16)part_g;
    part_ids[12] = (s16)part_g;

    step = (u8)WorldGrid_075(actor_idx, 0xCU, 8, part_ids, &gSiberiaData_0034);
    if (actor->anim_step < 3U) {
        CameraAnd_049(actor_idx, -BH_SIBERIA_DIST_C8);
    } else {
        actor->speed = 0;
    }

    if (step == 3U) {
        u16 exhaust_angle = (u16)((actor->yaw + BH_SIBERIA_QUARTER_TURN) & BH_SIBERIA_FULL_ANGLE_MASK);
        f32 vel_x = (f32)(Siberia_SinNorm(exhaust_angle) * BH_SIBERIA_DEBRIS_VEL_SCALE);
        f32 vel_z = (f32)(Siberia_CosNorm(exhaust_angle) * -BH_SIBERIA_DEBRIS_VEL_SCALE);
        s16 fx_handle;

        WeaponsAnd_070(&actor->pos_x, p_a->pos_x, p_a->pos_y, p_a->pos_z, &world_x, &world_y, &world_z);
        DestructiblesAnd_035((s16)world_x, (s16)world_y, (s16)world_z, 0x64U, 0U);
        fx_handle = HudAnd_018(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            0x40,
            -8,
            (u16)enemy_defs[actor->type_id].explosion_scale,
            Siberia_FindNodePtr(actor_idx, (s16)part_a),
            1U
        );
        HudAnd_020((BH_SIBERIA_QUARTER_TURN - actor->yaw) & BH_SIBERIA_FULL_ANGLE_MASK, 0, 0, fx_handle);
        HudAnd_022(0, 0, 0, fx_handle);
        HudAnd_021((s8)(s32)vel_x, 5, (s8)(s32)vel_z, fx_handle);
        CameraAnd_065((s16)part_a);
    }

    if ((actor->anim_step >= 3U) && (((s16)actor->phase_timer % 6) == 0) && ((gBhConst_0001 & 3) != 0)) {
        u16 spark_angle = (u16)((actor->yaw + BH_SIBERIA_QUARTER_TURN) & BH_SIBERIA_FULL_ANGLE_MASK);
        f32 dir_x = (f32)Siberia_SinNorm(spark_angle);
        f32 dir_z = (f32)(-Siberia_CosNorm(spark_angle));

        WeaponsAnd_070(
            &actor->pos_x,
            p_a->pos_x,
            (s16)(p_a->pos_y - BH_SIBERIA_HALF_TURN),
            p_a->pos_z,
            &world_x,
            &world_y,
            &world_z
        );
        HudAnd_033(
            (s16)world_x,
            (s16)world_y,
            (s16)world_z,
            (s8)(s32)(dir_x * 128.0f),
            0,
            (s8)(s32)(dir_z * 128.0f),
            0x28U,
            0xAU,
            0x14U,
            0x32U,
            0U,
            (u8)(0xB4 - (Core_Routine_037() % 80)),
            0x32U,
            0xFFU
        );
    }

    if (actor->anim_step >= 7U) {
        s32 delta_a = ((gBhState_0017 & 1U) != 0U) ? BH_SIBERIA_WING_ALT_DELTA_A : -BH_SIBERIA_WING_ALT_DELTA_A;
        s32 delta_b = ((gBhState_0017 & 1U) != 0U) ? BH_SIBERIA_WING_ALT_DELTA_B : -BH_SIBERIA_WING_ALT_DELTA_B;

        p_a_sib_sib->rot_y = (u16)(p_a_sib_sib->rot_y + delta_a);
        p_d->rot_y = (u16)(p_d->rot_y + delta_b);
        p_e->rot_y = (u16)(p_e->rot_y - delta_a);
        p_f->rot_y = (u16)(p_f->rot_y - delta_b);
    }

    if (step == 8U) {
        actor->phase_timer = 0;
        DestructiblesAnd_035(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            (u16)(enemy_defs[actor->type_id].explosion_scale >> 1),
            0U
        );
    }
}

void Siberia_Task_077(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actor = &Siberia_GetActors()[actor_idx];
    BhSiberiaAnchorActor *parent = &Siberia_GetAnchorActors()[actor->parent_idx];
    const EraSiberiaHandlersBhSiberiaPartNode *parts = Siberia_GetParts();
    EraSiberiaHandlersBhSiberiaEnemyDef *enemy_defs = Siberia_GetEnemyDefs();
    const BhSiberiaVehicleDef *vehicles = Siberia_GetVehicleDefs();
    EraSiberiaHandlersBhSiberiaPlayer *player = Siberia_GetPlayer();
    s8 part_a_idx = parts[parts[actor->root_part_idx].child_idx].child_idx;
    const EraSiberiaHandlersBhSiberiaPartNode *part_a = &parts[part_a_idx];
    s8 part_b_idx = part_a->sibling_idx;
    EraSiberiaHandlersBhSiberiaEnemyDef *actor_type = &enemy_defs[actor->type_id];
    EraSiberiaHandlersBhSiberiaEnemyDef *boss_def = &enemy_defs[BH_SIBERIA_BOSS_ARCHETYPE_IDX];
    void *phase_mode_raw = &gSiberiaData_0040;
    u8 *phase_mode = phase_mode_raw;
    s16 prev_timer;

    boss_def->turn_rate_42 = 0x400;
    boss_def->speed_step = 0x400;
    if (actor_type->hover_height >= 0xC9) {
        actor_type->hover_height = (s16)(actor_type->hover_height - 0x0A);
    } else {
        boss_def->hover_height = (s16)(s32)((Siberia_SinNorm((u16)(gBhState_0017 * BH_SIBERIA_BOB_FREQ)) * 6.0) + 200.0);
    }

    prev_timer = actor->phase_timer;
    actor->phase_timer = (s16)(prev_timer - 1);
    if (prev_timer == 0) {
        if (*phase_mode == 0U) {
            *phase_mode = 1U;
            actor->phase_timer = 0x64;
        } else {
            *phase_mode = 0U;
            actor->phase_timer = (s16)((Core_Routine_037() % 200) + 0x64);
        }
    }

    if (*phase_mode == 0U) {
        s32 dx_half;
        s32 dz_half;
        s32 dist;

        boss_def->target_speed = 0xA00;
        actor->target_x = parent->anchor_x_24;
        actor->flags &= ~BH_SIBERIA_FLAG_TARGET_PLAYER;
        actor->target_z = parent->anchor_z_26;
        dx_half = ABS(actor->pos_x - parent->anchor_x_24) >> 1;
        dz_half = ABS(actor->pos_z - parent->anchor_z_26) >> 1;
        dist = (s32)sqrtf((f32)((dx_half * dx_half) + (dz_half * dz_half))) * 2;
        if (dist >= 0x7D1) {
            actor->flags = (actor->flags | BH_SIBERIA_FLAG_CHASE) & ~(BH_SIBERIA_FLAG_HOLD | BH_SIBERIA_FLAG_CLOSE_MOVE);
        } else if (dist >= 0x641) {
            actor->flags = (actor->flags | BH_SIBERIA_FLAG_HOLD) & ~(BH_SIBERIA_FLAG_CHASE | BH_SIBERIA_FLAG_CLOSE_MOVE);
        } else {
            actor->flags = (actor->flags | BH_SIBERIA_FLAG_CHASE | BH_SIBERIA_FLAG_CLOSE_MOVE) & ~BH_SIBERIA_FLAG_HOLD;
        }
    } else if (*phase_mode == 1U) {
        boss_def->target_speed = 0x640;
        actor->flags = (actor->flags | BH_SIBERIA_FLAG_TARGET_PLAYER | BH_SIBERIA_FLAG_CHASE) &
                       ~(BH_SIBERIA_FLAG_HOLD | BH_SIBERIA_FLAG_CLOSE_MOVE);
    }

    WorldGrid_058(actor_idx);

    if ((actor_type->hover_height < 0xDC) &&
        (CameraAnd_012(&player->pos_x, &actor->pos_x) < (vehicles[player->type_id].hit_radius + 0x1F4)) &&
        (CameraAnd_014(actor_idx, BH_SIBERIA_DIST_7D0) != 0)) {
        f32 push_speed = (player->type_id == BH_SIBERIA_PLAYER_VEH_MECH)
                             ? BH_SIBERIA_PUSH_SPEED_MECH
                             : BH_SIBERIA_PUSH_SPEED_FOOT;

        Siberia_PushAndDamagePlayer(actor_idx, actor, player, BH_SIBERIA_DIST_C8, actor->angle_2a, 0, push_speed, 0x64U);
        if ((parent->flags_20 & BH_SIBERIA_FLAG_ATTACK_1000) == 0U) {
            parent->flags_20 |= BH_SIBERIA_FLAG_ATTACK_1000;
            actor->step_state_26 = 0U;
            WorldGrid_072((u8)part_a_idx, &gSiberiaData_0037);
            WorldGrid_072((u8)part_b_idx, &gSiberiaData_0037);
        }
    }

    if (((parent->flags_20 & BH_SIBERIA_FLAG_ATTACK_1000) != 0U) && (part_a->state_0e == 0)) {
        if (actor->step_state_26 == 0U) {
            WorldGrid_072((u8)part_a_idx, &gSiberiaData_0038);
            WorldGrid_072((u8)part_b_idx, &gSiberiaData_0039);
            actor->step_state_26 = (u8)(actor->step_state_26 + 1U);
            return;
        }
        parent->flags_20 &= ~BH_SIBERIA_FLAG_ATTACK_1000;
    }
}

void Siberia_Task_078(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actor = &Siberia_GetActors()[actor_idx];
    EraSiberiaHandlersBhSiberiaPartNode *parts = Siberia_GetParts();
    const EraSiberiaHandlersBhSiberiaEnemyDef *enemy_defs = Siberia_GetEnemyDefs();
    EraSiberiaHandlersBhSiberiaPlayer *player = Siberia_GetPlayer();
    u8 type_id = actor->type_id;
    s16 ground_y;

    if ((gBhState_0017 & 1U) != 0U) {
        actor->flags |= BH_SIBERIA_FLAG_ODD_TICK_HIGH;
    }

    if (actor->burst_timer_3a != 0) {
        BuildingsAnd_027(actor_idx, (actor->burst_timer_3a >= 0x29) ? 0x32 : 0x1F4, BH_SIBERIA_DIST_3E8);
    } else {
        WorldGrid_057(actor_idx);
    }

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_1000) != 0U) {
        EraSiberiaHandlersBhSiberiaPartNode *part = &parts[parts[actor->root_part_idx].child_idx];

        WaveAnd_062(actor_idx, BH_SIBERIA_SFX_EXPLODE_25);
        actor->yaw = actor->base_yaw;
        if (part->rot_x >= 0x7D1U) {
            part->rot_x = (u16)(part->rot_x - BH_SIBERIA_ARM_HEAT_STEP);
            parts[part->sibling_idx].rot_x = (u16)(parts[part->sibling_idx].rot_x + BH_SIBERIA_ARM_HEAT_STEP);
        }

        WeaponsAnd_001(actor->pos_x, actor->pos_z, &ground_y);
        if (((actor->contact_flags_47 & BH_SIBERIA_CONTACT_COLLIDE_MASK) != 0U) ||
            ((actor->pos_y - enemy_defs[type_id].explosion_scale) < ground_y)) {
            if (actor->child_actor_3f != BH_SIBERIA_ACTOR_NONE) {
                GameLoop_077(actor->child_actor_3f);
            }
            CameraAnd_064(&actor->pos_x);
            Siberia_SpawnShockwave(actor->pos_x, actor->pos_y, actor->pos_z, BH_SIBERIA_DIST_3E8, 0x100);
        }
    } else {
        if ((actor->flags & BH_SIBERIA_FLAG_HOLD) != 0U) {
            s16 bld_val = (s16)BuildingsAnd_025(actor_idx, 0x1F4, 4);

            BuildingsAnd_026(actor_idx, bld_val);
        } else {
            BuildingsAnd_028(actor_idx);
        }
        BuildingsAnd_030(actor_idx);
        BuildingsAnd_060(actor_idx);

        if ((actor->burst_timer_3a == 0) &&
            (actor->cooldown_timer == 0) &&
            (CameraAnd_013(&player->pos_x, &actor->pos_x) < BH_SIBERIA_DIST_3E8)) {
            CameraAnd_046(actor_idx, 0, 0x40U);
            actor->cooldown_timer = (s16)((Core_Routine_037() % 7) + 5);
        }
    }

    if (actor->burst_timer_3a != 0) {
        actor->burst_timer_3a = (s16)(actor->burst_timer_3a - 1);
    }
    if (actor->cooldown_timer != 0) {
        actor->cooldown_timer = (s16)(actor->cooldown_timer - 1);
    }
}

void Siberia_Task_079(u8 actor_idx) {
    u8 spawned_idx = WorldGrid_016(BH_SIBERIA_SPAWN_PROJ_ARCHETYPE);

    if (spawned_idx != BH_SIBERIA_ACTOR_NONE) {
        EraSiberiaHandlersBhSiberiaActor *actors = Siberia_GetActors();
        EraSiberiaHandlersBhSiberiaActor *actor = &actors[actor_idx];
        EraSiberiaHandlersBhSiberiaActor *spawned = &actors[spawned_idx];
        const EraSiberiaHandlersBhSiberiaPlayer *player = Siberia_GetPlayer();
        u16 yaw_angle = (u16)actor->yaw;
        s32 world_x;
        s32 world_y;
        s32 world_z;

        WeaponsAnd_070(&actor->pos_x, -0x0F, -0x6E, -0x1E, &world_x, &world_y, &world_z);
        spawned->pos_x = (s16)world_x;
        spawned->pos_y = (s16)world_y;
        spawned->pos_z = (s16)world_z;
        spawned->roll_0a = 0xFA0;
        spawned->base_yaw = actor->yaw;
        spawned->yaw = actor->yaw;
        spawned->speed = (s16)(gArenaWork_0074 * 3);
        spawned->flags |= BH_SIBERIA_FLAG_PROJ_ACTIVE;
        spawned->parent_idx = actor_idx;
        actor->spawn_count_3c = (s8)(actor->spawn_count_3c + 1);
        spawned->burst_timer_3a = 0x32;
        spawned->target_x = (s16)(s32)((Siberia_CosNorm(yaw_angle) * BH_SIBERIA_PART_RAY_SCALE) + (f64)actor->pos_x);
        spawned->target_y = player->pos_y;
        spawned->target_z = (s16)(s32)((Siberia_SinNorm(yaw_angle) * BH_SIBERIA_PART_RAY_SCALE) + (f64)actor->pos_z);
    }
}

void Siberia_Task_080(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actors = Siberia_GetActors();
    EraSiberiaHandlersBhSiberiaActor *actor = &actors[actor_idx];
    EraSiberiaHandlersBhSiberiaActor *parent = &actors[actor->parent_idx];
    EraSiberiaHandlersBhSiberiaPartNode *parts = Siberia_GetParts();
    s8 part_c_idx = parts[parts[actor->root_part_idx].child_idx].child_idx;
    EraSiberiaHandlersBhSiberiaPartNode *part_c = &parts[part_c_idx];
    s8 part_d_idx = part_c->child_idx;
    s8 part_d_sib_idx = parts[part_d_idx].sibling_idx;

    if ((parent->flags & BH_SIBERIA_FLAG_AIRBORNE_8000) != 0U) {
        s16 lift = actor->lift_offset_48;

        if (lift != 0) {
            if (lift >= 0xA1) {
                u16 rot_z = part_c->rot_z;
                u16 spin_angle = (u16)(((0xC8 - lift) << 14) / 40);

                actor->recoil_offset_4c = (s16)(s32)(Siberia_SinNorm(spin_angle) * 10.0);
                if (rot_z != 0U) {
                    if (rot_z < (u16)BH_SIBERIA_HALF_TURN) {
                        u16 next_rot = (u16)(rot_z - BH_SIBERIA_WING_TURN_STEP);

                        part_c->rot_z = (next_rot >= 0x8001U) ? 0U : next_rot;
                    } else {
                        u16 next_rot = (u16)(rot_z + BH_SIBERIA_WING_TURN_STEP);

                        part_c->rot_z = (next_rot < (u16)BH_SIBERIA_HALF_TURN) ? 0U : next_rot;
                    }
                }
                if (actor->lift_offset_48 == 0xC8) {
                    WorldGrid_072((u8)part_d_idx, &gSiberiaData_0038);
                    WorldGrid_072((u8)part_d_sib_idx, &gSiberiaData_0039);
                }
            } else if (lift < 0x29) {
                u16 spin_angle = (u16)((lift << 14) / 40);

                actor->recoil_offset_4c = (s16)(s32)(-Siberia_SinNorm(spin_angle) * 10.0);
            } else {
                s32 phase = (0xA0 - lift) % 20;
                u16 aim_angle = (u16)((actor->yaw + BH_SIBERIA_QUARTER_TURN) & BH_SIBERIA_FULL_ANGLE_MASK);
                f32 dir_x = (f32)Siberia_SinNorm(aim_angle);
                f32 dir_z = (f32)(-Siberia_CosNorm(aim_angle));
                s32 world_x;
                s32 world_y;
                s32 world_z;

                WeaponsAnd_070(&actor->pos_x, -0x0F, -0x6E, -0x1E, &world_x, &world_y, &world_z);
                if ((phase % 8) == 0) {
                    DestructiblesAnd_028(
                        (s16)(s32)((f32)world_x + (dir_x * 500.0f)),
                        (s16)world_y,
                        (s16)(s32)((f32)world_z + (dir_z * 500.0f)),
                        0x50,
                        0x0C,
                        0x0C,
                        0x1EU,
                        0x3CU,
                        0xF0U,
                        0xC8U,
                        0x14U
                    );
                }
                if (phase == 0) {
                    WorldGrid_072((u8)part_d_idx, &gSiberiaData_0037);
                    WorldGrid_072((u8)part_d_sib_idx, &gSiberiaData_0037);
                    Siberia_Task_079(actor_idx);
                    actor->recoil_offset_4c = (s16)(actor->recoil_offset_4c - 3);
                    HudAnd_033(
                        (s16)(s32)((f32)world_x + (dir_x * 400.0f)),
                        (s16)world_y,
                        (s16)(s32)((f32)world_z + (dir_z * 400.0f)),
                        (s8)(s32)(BH_SIBERIA_PUSH_VEL_SCALE * dir_x),
                        -0x1E,
                        (s8)(s32)(BH_SIBERIA_PUSH_VEL_SCALE * dir_z),
                        0xFFU,
                        6U,
                        0x10U,
                        0x28U,
                        0xF0U,
                        0xC8U,
                        0x14U,
                        0xFFU
                    );
                    WaveAnd_062(actor_idx, 1);
                }
                if (((phase + 4) % 20) == 0) {
                    WorldGrid_072((u8)part_d_idx, &gSiberiaData_0038);
                    WorldGrid_072((u8)part_d_sib_idx, &gSiberiaData_0039);
                }
            }
            actor->lift_offset_48 = (s16)(actor->lift_offset_48 - 1);
        } else {
            parent->flags &= ~BH_SIBERIA_FLAG_AIRBORNE_8000;
            actor->recoil_offset_4c = 0;
        }
    } else {
        WorldGrid_072((u8)part_d_idx, &gSiberiaData_0037);
        WorldGrid_072((u8)part_d_sib_idx, &gSiberiaData_0037);
    }

    if (actor->lift_offset_48 != 0) {
        actor->lift_offset_48 = (s16)(actor->lift_offset_48 - 1);
    }
}

void Siberia_Task_081(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actors = Siberia_GetActors();
    EraSiberiaHandlersBhSiberiaActor *actor = &actors[actor_idx];
    EraSiberiaHandlersBhSiberiaActor *parent = &actors[actor->parent_idx];
    const EraSiberiaHandlersBhSiberiaPartNode *parts = Siberia_GetParts();
    EraSiberiaHandlersBhSiberiaEnemyDef *boss_def = &Siberia_GetEnemyDefs()[BH_SIBERIA_BOSS_ARCHETYPE_IDX];
    s8 part_a;
    s8 part_b;
    s8 part_c;
    s8 part_d;
    s8 part_e;

    if ((parent->flags & BH_SIBERIA_FLAG_INACTIVE_10000) != 0U) {
        return;
    }

    WaveAnd_062(
        actor_idx,
        (actor->speed != 0) ? BH_SIBERIA_SFX_BOSS_MOVE : BH_SIBERIA_SFX_BOSS_IDLE
    );
    SceneAnd_079((s32)actor_idx, 0x7000);

    if ((gGameData_0011 != BH_SIBERIA_STAGE_QUEST_VAL) && (gGameData_0012 == 0)) {
        actor->speed = 0;
        actor->flags = (actor->flags & ~BH_SIBERIA_FLAG_ENGAGED_40000) |
                       BH_SIBERIA_FLAG_TARGET_PLAYER |
                       BH_SIBERIA_FLAG_CHASE |
                       BH_SIBERIA_FLAG_CLOSE_MOVE;
        gGameData_0011 = BH_SIBERIA_STAGE_QUEST_VAL;
        actor->base_yaw = actor->yaw;
    }

    part_a = parts[actor->root_part_idx].child_idx;
    part_b = parts[part_a].child_idx;
    part_d = parts[parts[parts[part_a].sibling_idx].sibling_idx].sibling_idx;
    part_c = parts[part_b].sibling_idx;
    part_e = parts[part_d].sibling_idx;

    if ((parent->flags & (BH_SIBERIA_FLAG_ATTACK_2000 | BH_SIBERIA_FLAG_AIRBORNE_8000)) == 0U) {
        CameraAnd_037(actor_idx, (s16)part_a, BH_SIBERIA_SIGHT_RANGE_2000);
    }

    if (gGameData_0011 == BH_SIBERIA_STAGE_QUEST_VAL) {
        Siberia_Task_077(actor_idx);
    } else {
        gArenaWork_0076 = (s16)(s32)((Siberia_SinNorm((u16)(gBhState_0017 * BH_SIBERIA_BOB_FREQ)) * 6.0) + 500.0);

        if (((Core_Routine_037() % 100) == 0) &&
            ((parent->flags & BH_SIBERIA_FLAG_AIRBORNE_8000) == 0U) &&
            (actor->spawn_count_3c < 0x0C)) {
            parent->flags |= BH_SIBERIA_FLAG_AIRBORNE_8000;
            actor->lift_offset_48 = BH_SIBERIA_DIST_C8;
        }

        if ((parent->flags & BH_SIBERIA_FLAG_DIVE_4000) != 0U) {
            boss_def->target_speed = 0xA00;
            boss_def->speed_step = 0x400;
            actor->flags |= BH_SIBERIA_FLAG_CHARGING;
            WorldGrid_057(actor_idx);
            if (actor->phase_timer != 0) {
                actor->phase_timer = (s16)(actor->phase_timer - 1);
            } else if (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_800) == 0) {
                parent->flags &= ~BH_SIBERIA_FLAG_DIVE_4000;
                gArenaWork_0041 = 0x1C0;
                gArenaWork_0062 = 0x10;
                actor->flags &= ~BH_SIBERIA_FLAG_CHARGING;
                actor->phase_timer = (s16)((Core_Routine_037() % 100) + 0x32);
            }
        } else if ((actor->flags & (BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_ATTACK_2000)) !=
                   (BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_ATTACK_2000)) {
            CameraAnd_050(actor_idx, 0x4B0, BH_SIBERIA_DIST_5DC);
            if ((CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_800) != 0) &&
                ((Core_Routine_037() % 300) == 0) &&
                ((actor->flags & BH_SIBERIA_FLAG_AIRBORNE_8000) == 0U)) {
                parent->flags |= BH_SIBERIA_FLAG_DIVE_4000;
                actor->phase_timer = 0x28;
            }
        } else {
            gArenaWork_0075 = 0xFA;
            CameraAnd_050(actor_idx, 0x12C, 0x1F4);
            if ((CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_800) != 0) &&
                ((Core_Routine_037() % 200) == 0)) {
                parent->flags |= BH_SIBERIA_FLAG_DIVE_4000;
                actor->phase_timer = 0x28;
            }
            if (actor->phase_timer != 0) {
                actor->phase_timer = (s16)(actor->phase_timer - 1);
            } else if ((CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_800) != 0) &&
                       ((Core_Routine_037() % 50) == 0)) {
                parent->flags |= BH_SIBERIA_FLAG_DIVE_4000;
                actor->phase_timer = 0x28;
            }
        }

        Siberia_Task_080(actor_idx);
    }

    BuildingsAnd_029(actor_idx, (s16)part_e, (s16)part_d);
    WorldGrid_074((s16)part_b);
    WorldGrid_074((s16)part_c);

    if (SceneAnd_089(actor_idx) != 0) {
        actor->flags &= ~BH_SIBERIA_FLAG_CHARGING;
        parent->flags &= ~BH_SIBERIA_FLAG_DIVE_4000;
        boss_def->target_speed = 0x1C0;
        boss_def->speed_step = 0x10;
    }
}

void Siberia_Task_082(u8 actor_idx) {
    EraSiberiaHandlersBhSiberiaActor *actors = Siberia_GetActors();
    EraSiberiaHandlersBhSiberiaActor *actor = &actors[actor_idx];
    EraSiberiaHandlersBhSiberiaActor *parent = &actors[actor->parent_idx];
    BhSiberiaMasterActor *grandparent = &Siberia_GetMasterActors()[parent->parent_idx];
    const EraSiberiaHandlersBhSiberiaPartNode *parts = Siberia_GetParts();
    EraSiberiaHandlersBhSiberiaEnemyDef *enemy_defs = Siberia_GetEnemyDefs();
    EraSiberiaHandlersBhSiberiaPlayer *player = Siberia_GetPlayer();

    SceneAnd_081((s32)actor_idx, -0x0B, 0xB6, -0x12B);
    if ((parent->flags & (BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_ATTACK_2000)) ==
        (BH_SIBERIA_FLAG_DIVE_4000 | BH_SIBERIA_FLAG_ATTACK_2000)) {
        actors[grandparent->linked_idx_00].flags &= ~BH_SIBERIA_FLAG_AIR_FX_400000;
    }

    if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_1000) != 0U) {
        s16 root_part = actor->root_part_idx;
        s8 child_part = parts[root_part].child_idx;
        s16 part_ids[BH_SIBERIA_PART_CHAIN_082_LEN];
        s8 step;

        if ((actor->flags & BH_SIBERIA_FLAG_ATTACK_2000) != 0U) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_2000;
            Siberia_PushAndDamagePlayer(
                actor_idx,
                actor,
                player,
                BH_SIBERIA_DIST_3E8,
                actor->yaw,
                0xFA0,
                BH_SIBERIA_PUSH_SPEED_BEAM,
                0x96U
            );
            player->shake_x_22 = (s16)(BH_SIBERIA_DIST_3E8 - (Core_Routine_037() % 2000));
            player->shake_y_24 = (s16)(BH_SIBERIA_DIST_3E8 - (Core_Routine_037() % 2000));
            player->shake_z_26 = (s16)(BH_SIBERIA_DIST_3E8 - (Core_Routine_037() % 2000));
        }

        part_ids[0] = (s16)child_part;
        part_ids[1] = root_part;
        part_ids[2] = (s16)child_part;
        step = WorldGrid_075(actor_idx, 2U, 3, part_ids, &gSiberiaData_0036);
        if ((u8)step == 3U) {
            actor->flags &= ~BH_SIBERIA_FLAG_ATTACK_1000;
        } else if (step == 1) {
            WaveAnd_062(actor_idx, BH_SIBERIA_SFX_LASER);
        }

        if ((CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_200) != 0) &&
            ((actor->anim_step == 2U) || (step == 2) ||
             ((grandparent->flags_20 & BH_SIBERIA_FLAG_DIVE_4000) != 0U))) {
            u16 base_angle = parts[actor->root_part_idx].rot_y;
            const EraSiberiaHandlersBhSiberiaPartNode *part = &parts[part_ids[2]];
            EraSiberiaHandlersBhSiberiaEnemyDef *actor_type = &enemy_defs[actor->type_id];
            s32 part_y = (s32)part->pos_y;
            s32 part_z = (s32)part->pos_z;
            f64 cos_base = Siberia_CosNorm(base_angle);
            f64 sin_base = Siberia_SinNorm(base_angle);
            u16 combined_angle = (u16)((base_angle + part->rot_y) & BH_SIBERIA_FULL_ANGLE_MASK);
            f64 sin_comb = Siberia_SinNorm(combined_angle);
            f64 cos_comb = Siberia_CosNorm(combined_angle);

            actor_type->fire_off_x_2c = part->pos_x;
            actor_type->fire_off_y_2e = (s16)(s32)(((f64)part_y * cos_base) - (sin_base * (f64)part_z));
            actor_type->fire_off_z_30 = (s16)(s32)((cos_base * (f64)part_z) + ((f64)part_y * sin_base));
            actor_type->fire_off_y_2e = (s16)(s32)((f64)actor_type->fire_off_y_2e +
                ((-BH_SIBERIA_PART_OFFSET_SCALE * cos_comb) - (BH_SIBERIA_PART_RAY_SCALE * sin_comb)));
            actor_type->fire_off_z_30 = (s16)(s32)((f64)actor_type->fire_off_z_30 +
                ((-BH_SIBERIA_PART_OFFSET_SCALE * sin_comb) + (BH_SIBERIA_PART_RAY_SCALE * cos_comb)));

            if (CameraAnd_053(actor_idx, 0x3C, 1U) != 0) {
                actor->flags |= BH_SIBERIA_FLAG_ATTACK_2000;
            }
        }
    } else if (CameraAnd_014(actor_idx, BH_SIBERIA_SIGHT_RANGE_200) != 0) {
        u32 gp_dive = grandparent->flags_20 & BH_SIBERIA_FLAG_DIVE_4000;
        s32 dx = actor->pos_x - player->pos_x;
        s32 dz = actor->pos_z - player->pos_z;
        s32 dist_sq = (dx * dx) + (dz * dz);

        if (((gp_dive == 0U) && (dist_sq >= BH_SIBERIA_PROJ_DIST_SQ_MIN_A) && (dist_sq < BH_SIBERIA_PROJ_DIST_SQ_MAX_A)) ||
            ((gp_dive != 0U) && (dist_sq >= BH_SIBERIA_PROJ_DIST_SQ_MIN_B) && (dist_sq < BH_SIBERIA_PROJ_DIST_SQ_MAX_B))) {
            const EraSiberiaHandlersBhSiberiaPartNode *part = &parts[parts[actor->root_part_idx].child_idx];
            EraSiberiaHandlersBhSiberiaEnemyDef *actor_type = &enemy_defs[actor->type_id];
            f64 cos_d0 = Siberia_CosNorm(BH_SIBERIA_ANGLE_FIXED_D000);
            f64 sin_d0 = Siberia_SinNorm(BH_SIBERIA_ANGLE_FIXED_D000);
            s32 world_x = (s32)part->pos_x;
            s32 world_y = (s32)part->pos_y;
            s32 world_z = (s32)part->pos_z;
            void *pitch_raw = &gSiberiaData_0035;
            s16 *pitch_out = pitch_raw;

            actor->flags |= BH_SIBERIA_FLAG_ATTACK_1000;
            actor->anim_step = 0U;
            actor_type->aim_off_x_20 = (s16)world_x;
            actor_type->aim_off_y_22 = (s16)(s32)(((f64)world_y * cos_d0) - (sin_d0 * (f64)world_z));
            actor_type->aim_off_z_24 = (s16)(s32)((cos_d0 * (f64)world_z) + ((f64)world_y * sin_d0));
            WeaponsAnd_071(&actor->pos_x, 0, &world_x, &world_y, &world_z);
            *pitch_out = (s16)(BH_SIBERIA_AIM_PITCH_BASE -
                               Core_Routine_033((f32)((player->pos_y - world_y) + BH_SIBERIA_DIST_C8) / 1000.0f));
        }
    } else if (((actor->flags & BH_SIBERIA_FLAG_ODD_TICK_HIGH) != 0U) &&
               ((parent->flags & BH_SIBERIA_FLAG_AIRBORNE_8000) == 0U)) {
        if ((Core_Routine_037() % 10) == 0) {
            grandparent->flags_20 |= BH_SIBERIA_FLAG_DIVE_4000;
            parent->phase_timer = 0x28;
        }
    }
}

void Siberia_Task_083(s32 actor_idx) {
    SceneAnd_081(actor_idx & 0xFF, -0x0B, 0xB6, -0x12B);
}
