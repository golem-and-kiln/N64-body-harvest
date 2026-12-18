/* World pickup/powerup simulation, delayed reward queuing, and articulated sub-actor attachment/flag propagation. */
#include "game_api.h"
#include "render/scene_and_models_handlers.h"

STATIC_ASSERT(sizeof(BhSceneHandlersPickupSlot) == 0x12, "BhSceneHandlersPickupSlot must be 0x12 bytes");
STATIC_ASSERT(sizeof(BhSceneHandlersVehicleSlot) == 0x5C, "BhSceneHandlersVehicleSlot must be 0x5C bytes");
STATIC_ASSERT(sizeof(BhSceneHandlersVehicleType) == 0x70, "BhSceneHandlersVehicleType must be 0x70 bytes");
STATIC_ASSERT(sizeof(BhSceneHandlersPlayerStats) == 0x44, "BhSceneHandlersPlayerStats must be 0x44 bytes");
STATIC_ASSERT(sizeof(BhSceneHandlersActor) == 0x50, "BhSceneHandlersActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSceneHandlersClusterSlot) == 0x50, "BhSceneHandlersClusterSlot must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhSceneHandlersPartNode) == 0x10, "BhSceneHandlersPartNode must be 0x10 bytes");
STATIC_ASSERT(offsetof(BhSceneHandlersPickupSlot, kind_0C) == 0x0C, "PickupSlot.kind_0C must be at 0x0C");
STATIC_ASSERT(offsetof(BhSceneHandlersPickupSlot, unit_idx_10) == 0x10, "PickupSlot.unit_idx_10 must be at 0x10");
STATIC_ASSERT(offsetof(BhSceneHandlersVehicleSlot, type_id) == 0x1A, "VehicleSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhSceneHandlersVehicleSlot, health_1C) == 0x1C, "VehicleSlot.health_1C must be at 0x1C");
STATIC_ASSERT(offsetof(BhSceneHandlersVehicleType, radius_0C) == 0x0C, "VehicleType.radius_0C must be at 0x0C");
STATIC_ASSERT(offsetof(BhSceneHandlersVehicleType, max_health_3A) == 0x3A, "VehicleType.max_health_3A must be at 0x3A");
STATIC_ASSERT(offsetof(BhSceneHandlersPlayerStats, vehicle_slot_35) == 0x35, "PlayerStats.vehicle_slot_35 must be at 0x35");
STATIC_ASSERT(offsetof(BhSceneHandlersActor, flags_20) == 0x20, "Actor.flags_20 must be at 0x20");
STATIC_ASSERT(offsetof(BhSceneHandlersActor, spawner_idx_25) == 0x25, "Actor.spawner_idx_25 must be at 0x25");
STATIC_ASSERT(offsetof(BhSceneHandlersActor, anim_step_36) == 0x36, "Actor.anim_step_36 must be at 0x36");
STATIC_ASSERT(offsetof(BhSceneHandlersPartNode, rot) == 0x06, "PartNode.rot must be at 0x06");

/* Converts a 32-bit guest virtual address into an opaque host pointer without plain casts. */
static void *BhSceneHandlers_AddrToPtr(u32 addr) {
    BhSceneHandlersAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Returns the tail pointer of the 15-entry pickup slot table at gArenaWork_0290. */
static BhSceneHandlersPickupSlot *BhSceneHandlers_GetPickupTail(void) {
    void *raw = &gArenaWork_0290;

    return raw;
}

/* Returns the base pointer to the 0x5C-byte vehicle slot table at gBhState_0011. */
static BhSceneHandlersVehicleSlot *BhSceneHandlers_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Returns the base pointer to the 0x70-byte vehicle archetype table at gArenaWork_0017. */
static const BhSceneHandlersVehicleType *BhSceneHandlers_GetVehicleTypes(void) {
    void *raw = &gArenaWork_0017;

    return raw;
}

/* Returns the base pointer to the 0x50-byte actor slot table at gBhState_0007. */
static BhSceneHandlersActor *BhSceneHandlers_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the base pointer to the 0x10-byte articulated part table at gArenaWork_0002. */
static BhSceneHandlersPartNode *BhSceneHandlers_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Sets or clears status flag bits on an actor and all active siblings in its parent cluster. */
static void BhSceneHandlers_PropagateClusterFlags(s32 actor_idx, u32 flag_mask, s32 clear) {
    BhSceneHandlersActor *actors = BhSceneHandlers_GetActors();
    BhSceneHandlersActor *actor = &actors[actor_idx & (s32)BH_SCENE_HANDLERS_MASK_U8];
    void *cluster_raw = &actors[actor->spawner_idx_25];
    const BhSceneHandlersClusterSlot *cluster = cluster_raw;
    s32 i;

    if (clear != 0) {
        actor->flags_20 &= ~flag_mask;
    } else {
        actor->flags_20 |= flag_mask;
    }

    for (i = 0; i < BH_SCENE_HANDLERS_CLUSTER_SIZE; i++) {
        BhSceneHandlersActor *sibling = &actors[cluster->child_indices[i]];

        if (sibling->type_id != 0U) {
            if (clear != 0) {
                sibling->flags_20 &= ~flag_mask;
            } else {
                sibling->flags_20 |= flag_mask;
            }
        }
    }
}

/* Clamps a signed 16-bit velocity component to [-BH_SCENE_HANDLERS_VEL_LIMIT, +BH_SCENE_HANDLERS_VEL_LIMIT]. */
static s16 BhSceneHandlers_ClampVel(s16 vel) {
    if (vel < -BH_SCENE_HANDLERS_VEL_LIMIT) {
        return -BH_SCENE_HANDLERS_VEL_LIMIT;
    }
    if (vel > BH_SCENE_HANDLERS_VEL_LIMIT) {
        return BH_SCENE_HANDLERS_VEL_LIMIT;
    }
    return vel;
}

/* Restores quarter or full health on a vehicle slot, returning 1 if any health was added. */
static s32 BhSceneHandlers_HealVehicleSlot(
    BhSceneHandlersVehicleSlot *slot,
    const BhSceneHandlersVehicleType *vehicle_types,
    u32 pickup_id
) {
    u16 max_health = vehicle_types[slot->type_id].max_health_3A;

    if ((s32)slot->health_1C >= (s32)max_health) {
        return 0;
    }

    if (pickup_id == (u32)BH_SCENE_PICKUP_HEALTH_QUARTER) {
        slot->health_1C = (s16)(slot->health_1C + ((s32)max_health / 4));
        if ((s32)slot->health_1C > (s32)max_health) {
            slot->health_1C = (s16)max_health;
        }
    } else {
        slot->health_1C = (s16)max_health;
    }

    return 1;
}

/* Advances active pickup physics, attracts nearby drops toward the player, and ticks down shield timers. */
void SceneAnd_073(void) {
    BhSceneHandlersPickupSlot *slot = BhSceneHandlers_GetPickupTail();
    const BhSceneHandlersVehicleType *vehicle_types = BhSceneHandlers_GetVehicleTypes();
    s32 remaining = BH_SCENE_HANDLERS_PICKUP_COUNT;

    do {
        if (slot->kind_0C != BH_SCENE_HANDLERS_SLOT_EMPTY) {
            s16 ground_top = 0;
            s16 ground_mid = 0;
            s16 ground_high = 0;
            s16 floor_y;
            const BhSceneHandlersVehicleSlot *player;
            f32 dx;
            f32 dz;
            f32 dist;
            s16 pull_margin;
            s16 timer;
            u8 alpha;
            s32 variant;

            slot->pos_x = (s16)(slot->pos_x + slot->vel_x);
            slot->pos_z = (s16)(slot->pos_z + slot->vel_z);
            slot->pos_y = (s16)(slot->pos_y + slot->vel_y);

            AlienHarvesters_083(slot->pos_x, slot->pos_z, &ground_top, &ground_mid, &ground_high);
            floor_y = (ground_high < ground_top) ? ground_top : ground_high;

            if (((gBhState_0004 != BH_SCENE_HANDLERS_ERA_GREECE) ||
                 (gBhState_0051 != BH_SCENE_HANDLERS_STAGE_ALT_WATER)) &&
                ((s32)floor_y < gArenaWork_0009)) {
                floor_y = (s16)gArenaWork_0009;
            }

            if (slot->pos_y < floor_y) {
                slot->pos_y = floor_y;
                slot->vel_y = 0;

                if (gArenaWork_0009 < (s32)floor_y) {
                    if (ground_top < ground_high) {
                        slot->vel_x = (s16)((slot->vel_x + (Core_Routine_037() & BH_SCENE_HANDLERS_RAND_NIBBLE)) -
                                            BH_SCENE_HANDLERS_RAND_VEL_BIAS);
                        slot->vel_z = (s16)((slot->vel_z + (Core_Routine_037() & BH_SCENE_HANDLERS_RAND_NIBBLE)) -
                                            BH_SCENE_HANDLERS_RAND_VEL_BIAS);
                    } else {
                        slot->vel_x = (s16)((slot->vel_x + floor_y) -
                                            AlienHarvesters_088((s16)(slot->pos_x + BH_SCENE_HANDLERS_SLOPE_STEP),
                                                                slot->pos_z));
                        slot->vel_z = (s16)((slot->vel_z + floor_y) -
                                            AlienHarvesters_088(slot->pos_x,
                                                                (s16)(slot->pos_z + BH_SCENE_HANDLERS_SLOPE_STEP)));
                    }

                    slot->vel_x = BhSceneHandlers_ClampVel(slot->vel_x);
                    slot->vel_z = BhSceneHandlers_ClampVel(slot->vel_z);
                }
            } else {
                slot->vel_x = (s16)(slot->vel_x - (slot->vel_x >> 2));
                if (gArenaWork_0009 < (s32)slot->pos_y) {
                    slot->vel_y = (s16)(slot->vel_y - BH_SCENE_HANDLERS_GRAVITY_STEP);
                }
                slot->vel_z = (s16)(slot->vel_z - (slot->vel_z >> 2));
            }

            player = BhSceneHandlers_AddrToPtr(gBhState_0019);
            dx = (f32)(player->pos_x - slot->pos_x);
            dz = (f32)(player->pos_z - slot->pos_z);
            dist = sqrtf((dx * dx) + (dz * dz));

            pull_margin = (player->type_id == 0U)
                              ? BH_SCENE_HANDLERS_MAGNET_ON_FOOT
                              : BH_SCENE_HANDLERS_MAGNET_VEHICLE;

            if ((dist < (f32)(vehicle_types[player->type_id].radius_0C + pull_margin)) &&
                (dist > 0.0f) &&
                (floor_y == slot->pos_y)) {
                if ((s32)player->pos_y == (PlayerControl_012(player->pos_x, player->pos_z) >> 8)) {
                    f32 pull_speed = (f32)(s16)(((s32)(vehicle_types[player->type_id].radius_0C + pull_margin) -
                                                 (s16)(s32)dist) >>
                                                2);

                    slot->vel_x = (s16)(s32)((pull_speed * dx) / dist);
                    slot->vel_z = (s16)(s32)((pull_speed * dz) / dist);
                }
            }

            timer = slot->timer_0E;
            alpha = BH_SCENE_HANDLERS_ALPHA_DEFAULT;
            if (timer < BH_SCENE_HANDLERS_FADE_TICKS) {
                alpha = (u8)((timer * 4) & BH_SCENE_HANDLERS_MASK_U8);
            }
            variant = (timer < BH_SCENE_HANDLERS_BLINK_TICKS) ? ((timer / BH_SCENE_HANDLERS_BLINK_DIV) + 1) : 0;

            HudAnd_037((s16)(slot->pos_x >> 2),
                       (s16)(slot->pos_y >> 2),
                       (s16)(slot->pos_z >> 2),
                       alpha,
                       slot->unit_idx_10,
                       variant);

            if (slot->kind_0C != BH_SCENE_PICKUP_PERSISTENT) {
                s16 prev_timer = slot->timer_0E;

                slot->timer_0E = (s16)(prev_timer - 1);
                if (prev_timer == 0) {
                    HudAnd_040(slot->unit_idx_10);
                    slot->kind_0C = BH_SCENE_HANDLERS_SLOT_EMPTY;
                }
            }
        }

        slot--;
        remaining--;
    } while (remaining != 0);

    if (gArenaWork_0291 != 0) {
        gArenaWork_0291--;
    }

    if (gArenaWork_0292 != 0) {
        gArenaWork_0292--;
        if (gArenaWork_0292 == 0) {
            const BhSceneHandlersPlayerStats *stats = BhSceneHandlers_AddrToPtr(gBhState_0214);

            DestructiblesAnd_081(BH_SCENE_HANDLERS_SHIELD_OBJ_KIND, stats->vehicle_slot_35);
        }
    }
}

/* Allocates and spawns a pickup or persistent marker with randomized scatter velocity. */
void SceneAnd_074(s16 pos_x, s16 pos_y, s16 pos_z, s32 kind) {
    void *slot_raw = SceneAnd_059();
    BhSceneHandlersPickupSlot *slot = slot_raw;

    if (slot == NULL) {
        if (kind != BH_SCENE_PICKUP_PERSISTENT) {
            return;
        }
        slot_raw = &gArenaWork_0289;
        slot = slot_raw;
    }

    if (kind != BH_SCENE_PICKUP_PERSISTENT) {
        slot->unit_idx_10 = HudAnd_036((s16)(pos_x >> 2), (s16)(pos_y >> 2), (s16)(pos_z >> 2), (u8)kind);
        if (slot->unit_idx_10 == BH_SCENE_HANDLERS_UNIT_ALLOC_FAIL) {
            slot->kind_0C = BH_SCENE_HANDLERS_SLOT_EMPTY;
            return;
        }
    }

    if ((s32)pos_y < gArenaWork_0009) {
        slot->pos_y = pos_y;
        slot->vel_y = BH_SCENE_HANDLERS_SPAWN_UNDERWATER;
    } else {
        slot->pos_y = (s16)((pos_y - (Core_Routine_037() % BH_SCENE_HANDLERS_SPAWN_POS_MOD)) +
                            BH_SCENE_HANDLERS_SPAWN_POS_BIAS);
        slot->vel_y = (s16)((Core_Routine_037() % BH_SCENE_HANDLERS_SPAWN_VEL_Y_MOD) +
                            BH_SCENE_HANDLERS_SPAWN_VEL_Y_BASE);
    }

    slot->pos_x = (s16)((pos_x - (Core_Routine_037() % BH_SCENE_HANDLERS_SPAWN_POS_MOD)) +
                        BH_SCENE_HANDLERS_SPAWN_POS_BIAS);
    slot->pos_z = (s16)((pos_z - (Core_Routine_037() % BH_SCENE_HANDLERS_SPAWN_POS_MOD)) +
                        BH_SCENE_HANDLERS_SPAWN_POS_BIAS);
    slot->vel_x = (s16)(BH_SCENE_HANDLERS_SPAWN_VEL_XZ_MAX -
                        (Core_Routine_037() % BH_SCENE_HANDLERS_SPAWN_VEL_XZ_MOD));
    slot->vel_z = (s16)(BH_SCENE_HANDLERS_SPAWN_VEL_XZ_MAX -
                        (Core_Routine_037() % BH_SCENE_HANDLERS_SPAWN_VEL_XZ_MOD));
    slot->kind_0C = (s16)kind;
    slot->timer_0E = (s16)((Core_Routine_037() & BH_SCENE_HANDLERS_SPAWN_LIFE_MASK) +
                           BH_SCENE_HANDLERS_SPAWN_LIFE_BASE);
}

/* Rolls a random pickup drop weighted by the player's current inventory slots. */
void SceneAnd_075(s16 pos_x, s16 pos_y, s16 pos_z) {
    s16 roll = (s16)(Core_Routine_037() % BH_SCENE_HANDLERS_DROP_ROLL_MOD);
    s16 start_rand = (s16)Core_Routine_037();

    if (roll < BH_SCENE_HANDLERS_DROP_INV_THRESH) {
        const u8 *inventory = &gBhState_0172;
        u8 start_slot = (u8)(start_rand % BH_SCENE_HANDLERS_INV_SLOT_COUNT);
        s32 checked;

        for (checked = 0; checked < BH_SCENE_HANDLERS_INV_SLOT_COUNT; checked++) {
            u8 slot_idx = (u8)((checked + (s32)start_slot) & BH_SCENE_HANDLERS_MASK_U8);
            u8 item_id;

            if (slot_idx >= BH_SCENE_HANDLERS_INV_SLOT_COUNT) {
                slot_idx = (u8)((slot_idx - BH_SCENE_HANDLERS_INV_SLOT_COUNT) & BH_SCENE_HANDLERS_MASK_U8);
            }

            item_id = inventory[slot_idx];
            if (item_id == BH_SCENE_HANDLERS_INV_ITEM_3) {
                SceneAnd_074(pos_x, pos_y, pos_z, BH_SCENE_PICKUP_WPN_3_5);
                return;
            }
            if (item_id == BH_SCENE_HANDLERS_INV_ITEM_6) {
                SceneAnd_074(pos_x, pos_y, pos_z, BH_SCENE_PICKUP_WPN_6_3);
                return;
            }
            if (item_id == BH_SCENE_HANDLERS_INV_ITEM_5) {
                SceneAnd_074(pos_x, pos_y, pos_z, BH_SCENE_PICKUP_WPN_5_50);
                return;
            }
            if (item_id == BH_SCENE_HANDLERS_INV_ITEM_4) {
                SceneAnd_074(pos_x, pos_y, pos_z, BH_SCENE_PICKUP_HEALTH_QUARTER);
                return;
            }
            if (item_id == BH_SCENE_HANDLERS_INV_ITEM_10) {
                SceneAnd_074(pos_x, pos_y, pos_z, BH_SCENE_PICKUP_WPN_10_25);
                return;
            }
        }
    }

    if (roll < BH_SCENE_HANDLERS_DROP_HEAL_THRESH) {
        SceneAnd_074(pos_x, pos_y, pos_z, BH_SCENE_PICKUP_HEALTH_QUARTER);
    } else if (roll < BH_SCENE_HANDLERS_DROP_FULL_THRESH) {
        SceneAnd_074(pos_x, pos_y, pos_z, BH_SCENE_PICKUP_HEALTH_FULL);
    }
}

/* Applies a collected pickup or powerup effect to the player, vehicle, or inventory. */
s32 SceneAnd_076(u32 pickup_id) {
    s32 granted = 0;

    switch ((BhSceneHandlersPickupKind)pickup_id) {
    case BH_SCENE_PICKUP_WPN_9_UNLIM:
        granted = WaveAnd_071(9, BH_SCENE_HANDLERS_AMMO_UNLIMITED);
        break;
    case BH_SCENE_PICKUP_HEALTH_QUARTER:
    case BH_SCENE_PICKUP_HEALTH_FULL: {
        BhSceneHandlersVehicleSlot *vehicles = BhSceneHandlers_GetVehicles();

        if (vehicles[0].health_1C != 0) {
            const BhSceneHandlersVehicleType *vehicle_types = BhSceneHandlers_GetVehicleTypes();
            BhSceneHandlersVehicleSlot *player = BhSceneHandlers_AddrToPtr(gBhState_0019);

            granted = BhSceneHandlers_HealVehicleSlot(player, vehicle_types, pickup_id);
            if (granted == 0) {
                granted = BhSceneHandlers_HealVehicleSlot(&vehicles[0], vehicle_types, pickup_id);
            }
        }
        break;
    }
    case BH_SCENE_PICKUP_WPN_1_UNLIM:
        granted = WaveAnd_071(1, BH_SCENE_HANDLERS_AMMO_UNLIMITED);
        break;
    case BH_SCENE_PICKUP_WPN_2_UNLIM:
        granted = WaveAnd_071(2, BH_SCENE_HANDLERS_AMMO_UNLIMITED);
        break;
    case BH_SCENE_PICKUP_WPN_3_ERA:
        if ((gBhState_0004 == BH_SCENE_HANDLERS_ERA_GREECE) &&
            (gBhState_0051 == BH_SCENE_HANDLERS_STAGE_ZERO)) {
            granted = WaveAnd_071(3, 0);
        } else {
            granted = WaveAnd_071(3, 0x0A);
        }
        break;
    case BH_SCENE_PICKUP_WPN_4_10:
        granted = WaveAnd_071(4, 0x0A);
        break;
    case BH_SCENE_PICKUP_WPN_5_100:
        granted = WaveAnd_071(5, 0x64);
        break;
    case BH_SCENE_PICKUP_WPN_6_5:
        granted = WaveAnd_071(6, 5);
        break;
    case BH_SCENE_PICKUP_WPN_7_3:
        granted = WaveAnd_071(7, 3);
        break;
    case BH_SCENE_PICKUP_SHIELD: {
        const BhSceneHandlersPlayerStats *stats = BhSceneHandlers_AddrToPtr(gBhState_0214);

        if (DestructiblesAnd_083(BH_SCENE_HANDLERS_SHIELD_OBJ_KIND, stats->vehicle_slot_35) != 0) {
            gArenaWork_0292 += BH_SCENE_HANDLERS_SHIELD_DURATION;
        } else {
            gArenaWork_0292 = BH_SCENE_HANDLERS_SHIELD_DURATION;
            DestructiblesAnd_080(BH_SCENE_HANDLERS_SHIELD_OBJ_KIND, stats->vehicle_slot_35);
        }
        granted = 1;
        break;
    }
    case BH_SCENE_PICKUP_WPN_3_5:
        granted = WaveAnd_070(3, 5);
        break;
    case BH_SCENE_PICKUP_WPN_3_20:
        granted = WaveAnd_070(3, 0x14);
        break;
    case BH_SCENE_PICKUP_WPN_6_3:
        granted = WaveAnd_070(6, 3);
        break;
    case BH_SCENE_PICKUP_WPN_6_10:
        granted = WaveAnd_070(6, 0x0A);
        break;
    case BH_SCENE_PICKUP_WPN_10_25:
        granted = WaveAnd_070(0x0A, 0x19);
        break;
    case BH_SCENE_PICKUP_WPN_5_50:
        granted = WaveAnd_070(5, 0x32);
        break;
    case BH_SCENE_PICKUP_WPN_4_20:
        granted = WaveAnd_070(4, 0x14);
        break;
    case BH_SCENE_PICKUP_CRYSTAL_TRIO:
        gBhState_0197++;
        if (gBhState_0197 == BH_SCENE_HANDLERS_CRYSTAL_GOAL) {
            s32 result = WaveAnd_071(0x0A, 0x32);

            DestructiblesAnd_001();
            Comms_Routine_041(BH_SCENE_HANDLERS_CRYSTAL_COMMS_ID);
            granted = result;
        }
        break;
    case BH_SCENE_PICKUP_BONUS_TICK:
        gBhState_0198++;
        break;
    case BH_SCENE_PICKUP_WPN_14_20:
        granted = WaveAnd_070(0x0E, 0x14);
        break;
    case BH_SCENE_PICKUP_WPN_14_10:
        granted = WaveAnd_070(0x0E, 0x0A);
        break;
    case BH_SCENE_PICKUP_WPN_16_3:
        granted = WaveAnd_070(0x10, 3);
        break;
    case BH_SCENE_PICKUP_WPN_17_5:
        granted = WaveAnd_070(0x11, 5);
        break;
    case BH_SCENE_PICKUP_WPN_15_30:
        granted = WaveAnd_070(0x0F, 0x1E);
        break;
    case BH_SCENE_PICKUP_WPN_15_15:
        granted = WaveAnd_070(0x0F, 0x0F);
        break;
    case BH_SCENE_PICKUP_WPN_3_2:
        granted = WaveAnd_070(3, 2);
        break;
    default:
        break;
    }

    if (granted != 0) {
        WaveAnd_064((s16)pickup_id);
    }

    return granted;
}

/* Grants any delayed powerups queued backwards from gBhState_0156. */
s32 SceneAnd_077(void) {
    s16 *queue_slot = &gBhState_0156;
    s32 remaining = BH_SCENE_HANDLERS_PICKUP_COUNT;
    s32 last_remaining;

    do {
        s16 powerup_id = *queue_slot;

        if (powerup_id != BH_SCENE_HANDLERS_SLOT_EMPTY) {
            /* Retail debug log stub (BhDebug_NoOpStub is a stripped printf in ROM). */
            SceneAnd_076((u32)powerup_id);
        }
        last_remaining = remaining;
        queue_slot--;
        remaining--;
    } while (remaining != 0);

    return last_remaining;
}

/* Marks all 15 pickup slots backwards from gArenaWork_0290 as empty. */
s32 SceneAnd_078(void) {
    BhSceneHandlersPickupSlot *slot = BhSceneHandlers_GetPickupTail();
    s32 remaining = BH_SCENE_HANDLERS_PICKUP_COUNT;
    s32 last_remaining;

    do {
        last_remaining = remaining;
        slot->kind_0C = BH_SCENE_HANDLERS_SLOT_EMPTY;
        slot--;
        remaining--;
    } while (remaining != 0);

    return last_remaining;
}

/* Clears the targeted camera/actor reference global when an actor has all flags in flag_mask set. */
void SceneAnd_079(s32 actor_idx, s32 flag_mask) {
    const BhSceneHandlersActor *actors = BhSceneHandlers_GetActors();
    const BhSceneHandlersActor *actor = &actors[actor_idx & (s32)BH_SCENE_HANDLERS_MASK_U8];

    if ((s32)(actor->flags_20 & (u32)flag_mask) == flag_mask) {
        gGameData_0012 = 0;
    }
}

/* Rotates a local vector by an articulated part's orientation and translates it by the part's local position. */
void SceneAnd_080(s8 part_idx, s16 *local_pos, s32 *out_pos) {
    BhSceneHandlersPartNode *part = &BhSceneHandlers_GetParts()[part_idx];

    Render_Routine_008(local_pos, out_pos, &part->rot);
    out_pos[0] += (s32)part->pos_x;
    out_pos[1] += (s32)part->pos_y;
    out_pos[2] += (s32)part->pos_z;
}

/* Positions and orients a child actor at a local offset from its parent cluster anchor. */
void SceneAnd_081(s32 actor_idx, s16 off_x, s16 off_y, s16 off_z) {
    BhSceneHandlersActor *actors = BhSceneHandlers_GetActors();
    BhSceneHandlersActor *actor = &actors[actor_idx & (s32)BH_SCENE_HANDLERS_MASK_U8];
    BhSceneHandlersActor *parent = &actors[actor->spawner_idx_25];
    u16 parent_yaw;
    u16 parent_roll;
    u16 parent_tilt;
    f64 cos_tilt;
    f64 sin_tilt;
    f64 cos_roll;
    f64 sin_roll;
    f64 cos_yaw;
    f64 sin_yaw;
    s16 y1;
    s16 z1;
    s16 x2;

    if ((parent->flags_20 & BH_SCENE_HANDLERS_ACTOR_FLAG_DEAD) != 0U) {
        CameraAnd_064(&actor->pos_x);
    }

    parent_yaw = (u16)parent->heading_yaw;
    parent_roll = (u16)parent->roll_08;
    parent_tilt = (u16)parent->tilt_0A;

    actor->pos_x = parent->pos_x;
    actor->pos_y = parent->pos_y;
    actor->pos_z = parent->pos_z;
    actor->heading_yaw = parent->heading_yaw;
    actor->tilt_0A = parent->tilt_0A;
    actor->roll_08 = parent->roll_08;
    actor->move_yaw = parent->move_yaw;

    cos_tilt = (f64)(f32)coss(parent_tilt) / BH_SCENE_HANDLERS_TRIG_SCALE;
    sin_tilt = (f64)(f32)sins(parent_tilt) / BH_SCENE_HANDLERS_TRIG_SCALE;
    y1 = (s16)(s32)(((f64)off_y * cos_tilt) - (sin_tilt * (f64)off_z));
    z1 = (s16)(s32)((cos_tilt * (f64)off_z) + ((f64)off_z * sin_tilt));

    cos_roll = (f64)(f32)coss(parent_roll) / BH_SCENE_HANDLERS_TRIG_SCALE;
    sin_roll = (f64)(f32)sins(parent_roll) / BH_SCENE_HANDLERS_TRIG_SCALE;
    x2 = (s16)(s32)(((f64)off_x * cos_roll) - (sin_roll * (f64)y1));
    actor->pos_y = (s16)(actor->pos_y + (s32)((cos_roll * (f64)y1) + ((f64)off_x * sin_roll)));

    cos_yaw = (f64)(f32)coss(parent_yaw) / BH_SCENE_HANDLERS_TRIG_SCALE;
    sin_yaw = (f64)(f32)sins(parent_yaw) / BH_SCENE_HANDLERS_TRIG_SCALE;
    actor->pos_x = (s16)(s32)((f64)actor->pos_x + (((f64)x2 * sin_yaw) + ((f64)z1 * cos_yaw)));
    actor->pos_z = (s16)(s32)((f64)actor->pos_z + (((f64)(-x2) * cos_yaw) + ((f64)z1 * sin_yaw)));
}

/* Sets status flag bits on an actor and all active sibling actors in its parent cluster. */
void SceneAnd_082(s32 actor_idx, s32 flag_mask) {
    BhSceneHandlers_PropagateClusterFlags(actor_idx, (u32)flag_mask, 0);
}

/* Clears status flag bits on an actor and all active sibling actors in its parent cluster. */
void SceneAnd_083(s32 actor_idx, s32 flag_mask) {
    BhSceneHandlers_PropagateClusterFlags(actor_idx, (u32)flag_mask, 1);
}

/* Drives a 4-part articulated keyframe sequence for an actor and resets anim_step_36 on completion. */
void SceneAnd_084(s32 actor_idx, void *keyframes) {
    u8 idx_u8 = (u8)(actor_idx & (s32)BH_SCENE_HANDLERS_MASK_U8);
    BhSceneHandlersActor *actor = &BhSceneHandlers_GetActors()[idx_u8];
    const BhSceneHandlersPartNode *parts = BhSceneHandlers_GetParts();
    s8 root_child = parts[actor->part_root].child_idx;
    s8 sibling = parts[root_child].sibling_idx;
    s16 part_ids[BH_SCENE_HANDLERS_GRID_PART_COUNT];

    part_ids[0] = (s16)root_child;
    part_ids[1] = (s16)parts[root_child].child_idx;
    part_ids[2] = (s16)sibling;
    part_ids[3] = (s16)parts[sibling].child_idx;

    if (WorldGrid_075(idx_u8, BH_SCENE_HANDLERS_GRID_PART_COUNT, BH_SCENE_HANDLERS_GRID_END_STEP, part_ids, keyframes) ==
        BH_SCENE_HANDLERS_GRID_END_STEP) {
        actor->anim_step_36 = 0U;
    }
}
