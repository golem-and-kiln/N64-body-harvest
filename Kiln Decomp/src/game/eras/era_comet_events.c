/* Comet era attached subsystem initialization, HUD marker setup, and detach-spin update tasks. */
#include "game_api.h"
#include "eras/era_comet_events.h"

STATIC_ASSERT(sizeof(BhCometEventActor) == BH_COMET_ACTOR_STRIDE, "BhCometEventActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCometLinkedActor) == BH_COMET_ACTOR_STRIDE, "BhCometLinkedActor must be 0x50 bytes");
STATIC_ASSERT(sizeof(BhCometPartNode) == BH_COMET_PART_STRIDE, "BhCometPartNode must be 0x10 bytes");

/* Returns the actor table base pointer from gBhState_0007 without pointer casts. */
static BhCometEventActor *BhComet_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the linked-slot view of the actor table from gBhState_0007 without pointer casts. */
static BhCometLinkedActor *BhComet_GetLinkedActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns the articulated part node table from gArenaWork_0002 without pointer casts. */
static BhCometPartNode *BhComet_GetParts(void) {
    void *raw = &gArenaWork_0002;

    return raw;
}

/* Updates an attached comet subsystem actor, initializing its HUD marker and parent link state on first run. */
static void BhComet_UpdateAttachedSubsystem(u8 actor_idx, const BhCometEventConfig *cfg) {
    BhCometEventActor *actors = BhComet_GetActors();
    BhCometLinkedActor *linked = BhComet_GetLinkedActors();
    BhCometPartNode *parts = BhComet_GetParts();
    BhCometEventActor *actor = &actors[actor_idx];
    const Vec3s *offset_ptr = cfg->offset_src;
    Vec3s local_offset = *offset_ptr;
    u8 parent_idx = actor->parent_idx;
    u8 grandparent_idx = actors[parent_idx].parent_idx;
    BhCometLinkedActor *grandparent = &linked[grandparent_idx];
    s8 base_part;
    s8 part_idx;
    u8 hop;

    if ((actor->flags & BH_COMET_FLAG_INITIALIZED) == 0U) {
        if (cfg->clear_link_slot == BH_COMET_LINK_SLOT_2) {
            grandparent->link_2 = BH_COMET_ACTOR_NONE;
        } else {
            grandparent->link_1 = BH_COMET_ACTOR_NONE;
        }
        grandparent->flags &= ~cfg->clear_flag_mask;
        actor->fx_handle = HudAnd_001(
            actor->pos_x,
            actor->pos_y,
            actor->pos_z,
            BH_COMET_HUD_FX_SCALE,
            BH_COMET_HUD_FX_PARAM,
            cfg->hud_r,
            cfg->hud_g,
            cfg->hud_b
        );
        if ((grandparent->flags & BH_COMET_FLAG_LINK_BIT_17) != 0U) {
            actors[grandparent->link_0].flags &= ~BH_COMET_FLAG_LINK0_BIT_22;
        }
        grandparent->flags |= BH_COMET_FLAG_LINK_BIT_17;
    }

    base_part = Comet_Task_075(parent_idx);
    part_idx = parts[base_part].child_idx;
    for (hop = 0U; hop < cfg->sibling_hops; hop++) {
        part_idx = parts[part_idx].sibling_idx;
    }

    if (((actor->flags & BH_COMET_FLAG_DETACHED) == 0U) && (actor->phase_timer >= BH_COMET_ATTACH_MIN_TIMER)) {
        Comet_Task_105(actor_idx, base_part, (s16)part_idx, &local_offset.x);
    }

    if ((cfg->apply_spin != 0U) && ((actor->flags & BH_COMET_FLAG_DETACHED) != 0U)) {
        actor->rot_y = (s16)(actor->rot_y + BH_COMET_SPIN_STEP_ROLL);
        actor->rot_x = (s16)(actor->rot_x + BH_COMET_SPIN_STEP_PITCH);
    }

    Comet_Task_116(actor_idx, (s16)part_idx);
}

void Comet_Task_120(u8 actor_idx, void *unused) {
    static const BhCometEventConfig cfg = {
        &gCometData_0052,
        BH_COMET_LINK_SLOT_2,
        BH_COMET_FLAG_LINK_BIT_16,
        0xF0U,
        0x78U,
        0x00U,
        BH_COMET_SIBLING_HOPS_1,
        1U
    };

    (void)unused;
    BhComet_UpdateAttachedSubsystem(actor_idx, &cfg);
}

void Comet_Task_121(u8 actor_idx, void *unused) {
    static const BhCometEventConfig cfg = {
        &gCometData_0053,
        BH_COMET_LINK_SLOT_1,
        BH_COMET_FLAG_LINK_BIT_15,
        0x4CU,
        0xA9U,
        0xF5U,
        BH_COMET_SIBLING_HOPS_2,
        0U
    };

    (void)unused;
    BhComet_UpdateAttachedSubsystem(actor_idx, &cfg);
}
