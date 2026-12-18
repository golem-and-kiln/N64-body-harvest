/* Player and vehicle weapon loadout, ammo initialization, weapon wheel filtering, and vehicle mount/dismount handlers. */
#include "game_api.h"
#include "ai/wave_and_boss_ai_handlers.h"

STATIC_ASSERT(sizeof(BhWavePlayerActorView) == 0x1C, "BhWavePlayerActorView must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhWaveVehicleWeaponSpec) == 0x70, "BhWaveVehicleWeaponSpec must be 0x70 bytes");
STATIC_ASSERT(offsetof(BhWaveVehicleWeaponSpec, primary_weapon_id) == 0x1C, "primary_weapon_id must be at 0x1C");
STATIC_ASSERT(offsetof(BhWaveVehicleWeaponSpec, secondary_weapon_id) == 0x28, "secondary_weapon_id must be at 0x28");
STATIC_ASSERT(offsetof(BhWaveVehicleWeaponSpec, flags) == 0x4C, "flags must be at 0x4C");
STATIC_ASSERT(sizeof(BhWaveWheelSlot) == 4, "BhWaveWheelSlot must be 4 bytes");

/* Converts a 32-bit guest virtual address into a generic pointer without pointer casts. */
static void *WaveAnd_AddrToPtr(u32 addr) {
    BhWaveHandlersAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Invokes BhWorld_TestBitmaskPair with its real two-argument ABI. */
static s32 WaveAnd_TestWorldBitmask(s32 high_word, u32 bit_index) {
    BhWaveHandlersFnBridge bridge;

    bridge.void_fn = BhWorld_TestBitmaskPair;
    return bridge.bitmask_test_fn(high_word, bit_index);
}

/* Appends an inventory slot index to the active weapon wheel table at gArenaWork_0786. */
static void WaveAnd_AppendWheelSlot(u8 inv_slot) {
    void *wheel_raw = &gArenaWork_0786;
    BhWaveWheelSlot *wheel = wheel_raw;

    wheel[gArenaWork_0788].inv_slot = inv_slot;
    gArenaWork_0788 += 1;
}

s32 WaveAnd_073(s32 weapon_id) {
    void *slots_raw = &gBhState_0172;
    const u8 *weapon_slots = slots_raw;
    s32 i;

    if (weapon_id == BH_WAVE_WEAPON_DEFAULT) {
        return 0;
    }

    for (i = 0; i < BH_WAVE_INV_SLOT_COUNT; i++) {
        if (weapon_id == (s32)weapon_slots[i]) {
            return i + 1;
        }
    }

    return 0;
}

void WaveAnd_074(void) {
    s32 weapon_id;

    for (weapon_id = BH_WAVE_WEAPON_PLAYER_MIN; weapon_id < BH_WAVE_WEAPON_VEH_PRIMARY; weapon_id++) {
        if (WaveAnd_073(weapon_id) != 0) {
            gArenaWork_0796 |= (s32)(1U << (u32)weapon_id);
            WaveAnd_072(weapon_id);
        }
    }

    gArenaWork_0792 = -1;
}

void WaveAnd_075(void) {
    void *ammo_raw = &gBhState_0175;
    s16 *ammo = ammo_raw;
    s16 weapon_id;

    for (weapon_id = BH_WAVE_WEAPON_PLAYER_MIN; weapon_id < BH_WAVE_WEAPON_VEH_PRIMARY; weapon_id++) {
        s32 weapon_bit = (s32)(1U << (u32)weapon_id);

        if ((gArenaWork_0796 & weapon_bit) != 0) {
            WaveAnd_071((s32)weapon_id, 0);
            gArenaWork_0796 &= ~weapon_bit;
        }
    }

    if (gBhState_0004 == BH_WAVE_ERA_5) {
        ammo[3] = BH_WAVE_ERA5_RESTORE_AMMO_W3;
        ammo[4] = BH_WAVE_ERA5_RESTORE_AMMO_W4;
        ammo[6] = BH_WAVE_ERA5_RESTORE_AMMO_W6;
    }
}

void WaveAnd_076(void) {
    void *weapon_ids_raw = &gBhConst_0197;
    const s32 *weapon_ids = weapon_ids_raw;
    void *sprites_raw = &gBhConst_0190;
    s32 *sprite_table = sprites_raw;
    s32 primary_weapon = weapon_ids[BH_WAVE_SLOT_IDX_11];
    s32 secondary_weapon = weapon_ids[BH_WAVE_SLOT_IDX_12];
    s32 i;

    sprite_table[BH_WAVE_SLOT_IDX_11] = BH_WAVE_SPRITE_FALLBACK_PRIMARY;
    sprite_table[BH_WAVE_SLOT_IDX_12] = BH_WAVE_SPRITE_FALLBACK_SECONDARY;

    for (i = BH_WAVE_WEAPON_SPRITE_START; i < BH_WAVE_WEAPON_SPRITE_END; i++) {
        if (primary_weapon == weapon_ids[i]) {
            sprite_table[BH_WAVE_SLOT_IDX_11] = sprite_table[i];
        }
        if (secondary_weapon == weapon_ids[i]) {
            sprite_table[BH_WAVE_SLOT_IDX_12] = sprite_table[i];
        }
    }
}

void WaveAnd_077(s32 vehicle_type) {
    void *specs_raw = &gArenaWork_0017;
    BhWaveVehicleWeaponSpec *vehicle_specs = specs_raw;
    BhWaveVehicleWeaponSpec *vtype = &vehicle_specs[vehicle_type];

    WaveAnd_072(BH_WAVE_WEAPON_VEH_PRIMARY);
    WaveAnd_072(BH_WAVE_WEAPON_VEH_SECONDARY);
    WaveAnd_072(0x0D);
    WaveAnd_072(0x0E);
    WaveAnd_072(0x10);
    WaveAnd_072(0x11);
    WaveAnd_072(0x0F);

    WaveAnd_075();
    WaveAnd_084();

    if ((vtype->flags & BH_WAVE_VEH_FLAG_KEEP_WHEEL) == 0U) {
        gArenaWork_0789 = gArenaWork_0791;
    }

    WaveAnd_090();
    DestructiblesAnd_114((s32)gBhState_0389);
    vtype->primary_weapon_id = gBhConst_0201;
    gArenaWork_0793 = 0;
    gArenaWork_0795 = 0;
}

void WaveAnd_078(void) {
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWavePlayerActorView *player = player_raw;
    void *specs_raw = &gArenaWork_0017;
    const BhWaveVehicleWeaponSpec *vehicle_specs = specs_raw;
    void *weapon_ids_raw = &gBhConst_0197;
    s32 *weapon_ids = weapon_ids_raw;
    u8 vehicle_type = player->vehicle_type;

    gArenaWork_0791 = gArenaWork_0789;
    weapon_ids[BH_WAVE_SLOT_IDX_11] = vehicle_specs[vehicle_type].primary_weapon_id;
    weapon_ids[BH_WAVE_SLOT_IDX_12] = vehicle_specs[vehicle_type].secondary_weapon_id;

    if (vehicle_type == BH_WAVE_VEH_TYPE_SPECIAL_19) {
        WaveAnd_074();
        WaveAnd_071(0x0D, BH_WAVE_AMMO_UNLIMITED);
        WaveAnd_071(0x0E, 0);
        WaveAnd_071(0x10, 0);
        WaveAnd_071(0x11, 0);
        WaveAnd_071(0x0F, 0);
        WaveAnd_084();
    } else {
        const BhWaveVehicleWeaponSpec *vtype = &vehicle_specs[vehicle_type];

        if ((vtype->flags & BH_WAVE_VEH_FLAG_KEEP_WHEEL) == 0U) {
            /* Retail debug log stub (stripped printf in ROM). */
            osSyncPrintf("Give vehicle its weapon %d\n", vtype->primary_weapon_id);
            WaveAnd_074();

            if (gBhConst_0201 != 0) {
                WaveAnd_071(BH_WAVE_WEAPON_VEH_PRIMARY, BH_WAVE_AMMO_UNLIMITED);
                if ((gBhConst_0202 != 0) &&
                    ((gBhState_0004 != BH_WAVE_ERA_1) || (player->vehicle_type != BH_WAVE_VEH_TYPE_8))) {
                    WaveAnd_071(BH_WAVE_WEAPON_VEH_SECONDARY, BH_WAVE_AMMO_UNLIMITED);
                }
                if ((gBhState_0004 == BH_WAVE_ERA_1) &&
                    (player->vehicle_type == BH_WAVE_VEH_TYPE_6) &&
                    (WaveAnd_TestWorldBitmask(0, 1U) == 0)) {
                    gBhState_0422 = 0;
                }
            }

            WaveAnd_084();
            WaveAnd_076();
        }
    }

    WaveAnd_090();
    gArenaWork_0793 = 0;
    gArenaWork_0795 = 0;
}

s16 WaveAnd_079(u8 wheel_slot) {
    void *wheel_raw = &gArenaWork_0786;
    const BhWaveWheelSlot *wheel = wheel_raw;
    void *slots_raw = &gBhState_0172;
    const u8 *weapon_slots = slots_raw;
    void *ammo_raw = &gBhState_0175;
    const s16 *ammo = ammo_raw;
    u8 inv_slot = wheel[wheel_slot].inv_slot;
    u8 weapon_id = weapon_slots[inv_slot];

    return ammo[weapon_id];
}

void WaveAnd_080(void) {
    void *ammo_raw = &gBhState_0175;
    s16 *ammo = ammo_raw;
    void *weapon_ids_raw = &gBhConst_0197;
    s32 *weapon_ids = weapon_ids_raw;
    s32 i;

    if (gBhState_0026 == 0) {
        for (i = 0; i < BH_WAVE_AMMO_SLOT_COUNT; i++) {
            ammo[i] = 0;
        }
    }

    ammo[2] = BH_WAVE_AMMO_UNLIMITED;
    ammo[8] = BH_WAVE_AMMO_UNLIMITED;
    ammo[11] = BH_WAVE_AMMO_UNLIMITED;
    ammo[12] = BH_WAVE_AMMO_UNLIMITED;
    ammo[13] = BH_WAVE_AMMO_UNLIMITED;

    if (gBhState_0004 == BH_WAVE_ERA_5) {
        WaveAnd_071(3, BH_WAVE_ERA5_AMMO_W3);
        WaveAnd_071(5, BH_WAVE_ERA5_AMMO_W5);
        WaveAnd_071(6, BH_WAVE_ERA5_AMMO_W6);

        if ((gBhState_0210 & BH_WAVE_INIT_FLAG_EXTRA_ITEMS) != 0U) {
            SceneAnd_076(0x15U);
            SceneAnd_076(0x15U);
            SceneAnd_076(0x19U);
            SceneAnd_076(0x19U);
            SceneAnd_076(0x17U);
            SceneAnd_076(0x18U);
        }
    }

    if ((gBhState_0210 & BH_WAVE_INIT_FLAG_ALT_WEAPONS) != 0U) {
        weapon_ids[BH_WAVE_SLOT_IDX_2] = 0x0D;
        weapon_ids[BH_WAVE_SLOT_IDX_3] = 0x0F;
        weapon_ids[BH_WAVE_SLOT_IDX_4] = 0x0B;
        weapon_ids[BH_WAVE_SLOT_IDX_5] = 0x6D;
        weapon_ids[BH_WAVE_SLOT_IDX_6] = 0x66;
        weapon_ids[BH_WAVE_SLOT_IDX_9] = 0x1D;
    } else {
        weapon_ids[BH_WAVE_SLOT_IDX_2] = 1;
        weapon_ids[BH_WAVE_SLOT_IDX_3] = 2;
        weapon_ids[BH_WAVE_SLOT_IDX_4] = 3;
        weapon_ids[BH_WAVE_SLOT_IDX_5] = 4;
        weapon_ids[BH_WAVE_SLOT_IDX_6] = 0x29;
        weapon_ids[BH_WAVE_SLOT_IDX_9] = 0x14;
    }

    /* Retail debug log stub (stripped printf in ROM). */
    osSyncPrintf("Initialise Ammunition\n");
}

void WaveAnd_081(void) {
    gArenaWork_0795 = 0;
    gArenaWork_0794 = 0;
    gArenaWork_0793 = 0;
    gArenaWork_0792 = -1;
    gArenaWork_0828 = 1;
    gArenaWork_0789 = 0;
    gBhState_0390 = 0;
    gBhState_0389 = 1;
    gArenaWork_0796 = 0;

    switch ((BhWaveEraId)gBhState_0004) {
    case BH_WAVE_ERA_1:
        gBhConst_0200 = BH_WAVE_ERA_WEAPON_1;
        break;
    case BH_WAVE_ERA_2:
        gBhConst_0200 = BH_WAVE_ERA_WEAPON_2;
        break;
    case BH_WAVE_ERA_3:
        gBhConst_0200 = BH_WAVE_ERA_WEAPON_3;
        break;
    case BH_WAVE_ERA_4:
        gBhConst_0200 = BH_WAVE_ERA_WEAPON_4;
        break;
    default:
        gBhConst_0200 = BH_WAVE_ERA_WEAPON_NONE;
        break;
    }
}

void WaveAnd_082(void) {
    void *slots_raw = &gBhState_0172;
    const u8 *weapon_slots = slots_raw;
    s32 i;

    gArenaWork_0788 = 0;
    for (i = 0; i < BH_WAVE_INV_SLOT_COUNT; i++) {
        if ((s32)weapon_slots[i] >= BH_WAVE_WEAPON_PLAYER_MIN) {
            WaveAnd_AppendWheelSlot((u8)i);
        }
    }
}

void WaveAnd_083(void) {
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWavePlayerActorView *player = player_raw;
    void *slots_raw = &gBhState_0172;
    const u8 *weapon_slots = slots_raw;
    void *specs_raw = &gArenaWork_0017;
    const BhWaveVehicleWeaponSpec *vehicle_specs = specs_raw;
    u8 vehicle_type = player->vehicle_type;
    s32 i;

    gArenaWork_0788 = 0;
    if (vehicle_type == BH_WAVE_VEH_TYPE_SPECIAL_19) {
        for (i = 0; i < BH_WAVE_INV_SLOT_COUNT; i++) {
            if ((s32)weapon_slots[i] >= BH_WAVE_WEAPON_SPECIAL_MIN) {
                WaveAnd_AppendWheelSlot((u8)i);
            }
        }
        vehicle_type = player->vehicle_type;
    }

    if ((vehicle_specs[vehicle_type].flags & BH_WAVE_VEH_FLAG_KEEP_WHEEL) != 0U) {
        for (i = 0; i < BH_WAVE_INV_SLOT_COUNT; i++) {
            s32 weapon_id = (s32)weapon_slots[i];

            if ((weapon_id >= BH_WAVE_WEAPON_PLAYER_MIN) && (weapon_id < BH_WAVE_WEAPON_PLAYER_MAX)) {
                WaveAnd_AppendWheelSlot((u8)i);
            }
        }
    } else {
        for (i = 0; i < BH_WAVE_INV_SLOT_COUNT; i++) {
            u8 weapon_id = weapon_slots[i];

            if ((weapon_id == BH_WAVE_WEAPON_VEH_PRIMARY) || (weapon_id == BH_WAVE_WEAPON_VEH_SECONDARY)) {
                WaveAnd_AppendWheelSlot((u8)i);
            }
        }
    }
}

void WaveAnd_084(void) {
    void *player_raw = WaveAnd_AddrToPtr(gBhState_0019);
    const BhWavePlayerActorView *player = player_raw;

    if (player->vehicle_type == BH_WAVE_VEH_TYPE_ON_FOOT) {
        WaveAnd_082();
    } else {
        WaveAnd_083();
    }
    WaveAnd_090();
}
