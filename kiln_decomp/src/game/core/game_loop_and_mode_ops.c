/* Small game-mode toggle operations, era progression/artifact unlocks, active actor triggers, and debug/cheat helpers. */
#include "game_api.h"
#include "core/game_loop_and_mode_ops.h"

STATIC_ASSERT(offsetof(BhLoopOpsPlayerView, flags_20) == 0x20, "BhLoopOpsPlayerView.flags_20 must be at 0x20");
STATIC_ASSERT(sizeof(BhLoopOpsActorSlot) == 0x50, "BhLoopOpsActorSlot must be 0x50 bytes");
STATIC_ASSERT(offsetof(BhLoopOpsActorSlot, type_id) == 0x1A, "BhLoopOpsActorSlot.type_id must be at 0x1A");
STATIC_ASSERT(offsetof(BhLoopOpsActorSlot, state_24) == 0x24, "BhLoopOpsActorSlot.state_24 must be at 0x24");
STATIC_ASSERT(offsetof(BhLoopOpsActorSlot, slot_26) == 0x26, "BhLoopOpsActorSlot.slot_26 must be at 0x26");

/* Converts a 32-bit guest virtual address integer into an opaque pointer without plain casts. */
static void *GameLoopOps_PtrFromAddr(u32 addr) {
    BhLoopOpsAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

void GameLoop_025(void) {
    const BhLoopOpsPlayerView *player = GameLoopOps_PtrFromAddr(gBhState_0019);

    SceneAnd_074((s16)(player->pos_x + BH_LOOP_OPS_SPAWN_DX_POS),
                 (s16)(player->pos_y - BH_LOOP_OPS_SPAWN_DY_LARGE),
                 player->pos_z,
                 BH_LOOP_OPS_SCENE_EFFECT_15);
    SceneAnd_074((s16)(player->pos_x + BH_LOOP_OPS_SPAWN_DX_POS),
                 (s16)(player->pos_y + BH_LOOP_OPS_SPAWN_DY_LARGE),
                 player->pos_z,
                 BH_LOOP_OPS_SCENE_EFFECT_17);
    SceneAnd_074((s16)(player->pos_x + BH_LOOP_OPS_SPAWN_DX_NEG),
                 (s16)(player->pos_y - BH_LOOP_OPS_SPAWN_DY_SMALL),
                 player->pos_z,
                 BH_LOOP_OPS_SCENE_EFFECT_18);
    SceneAnd_074((s16)(player->pos_x + BH_LOOP_OPS_SPAWN_DX_NEG),
                 (s16)(player->pos_y + BH_LOOP_OPS_SPAWN_DY_SMALL),
                 player->pos_z,
                 BH_LOOP_OPS_SCENE_EFFECT_19);
}

void GameLoop_026(void) {
    gBhState_0210 ^= BH_LOOP_OPS_INFO_FLAG_04;
}

void GameLoop_027(void) {
    gBhState_0161 = BH_LOOP_OPS_MAX_ERA_COMET;
}

void GameLoop_028(void) {
    gArenaWork_0031 ^= BH_LOOP_OPS_ARENA_FLAG_80;
}

void GameLoop_029(void) {
    const BhLoopOpsPlayerView *player = GameLoopOps_PtrFromAddr(gBhState_0019);

    if ((player->flags_20 & BH_LOOP_OPS_PLAYER_FLAG_80) == 0U) {
        DestructiblesAnd_080(BH_LOOP_OPS_DESTRUCT_KIND_2, gArenaWork_0163);
        return;
    }
    DestructiblesAnd_081(BH_LOOP_OPS_DESTRUCT_KIND_2, gArenaWork_0163);
}

void GameLoop_030(void) {
    void *player_raw = GameLoopOps_PtrFromAddr(gBhState_0019);

    WeaponsAnd_053(player_raw, BH_LOOP_OPS_MAX_HEALTH_BONUS);
}

void GameLoop_031(void) {
    const u8 *active_actors = &gArenaWork_0069;
    void *actors_raw = &gBhState_0007;
    BhLoopOpsActorSlot *actors = actors_raw;
    s32 idx;

    for (idx = (s32)gArenaWork_0221; idx < (s32)gArenaWork_0222; idx++) {
        u8 actor_idx = active_actors[idx];
        BhLoopOpsActorSlot *actor = &actors[actor_idx];

        if (actor->type_id == BH_LOOP_OPS_ACTOR_TYPE_19) {
            actor->state_24 = BH_LOOP_OPS_ACTOR_STATE_24;
            CameraAnd_054(actor_idx);
            TerrainCollision_076(actor->pos_x, actor->pos_z);
            actor->slot_26 = BH_LOOP_OPS_ACTOR_SLOT_26;
        }
    }
}

void GameLoop_032(void) {
    gBhState_0210 ^= BH_LOOP_OPS_INFO_FLAG_02;
}

void GameLoop_033(void) {
    s32 shift = (gBhState_0004 * BH_LOOP_OPS_ERA_ARTIFACT_BITS) - BH_LOOP_OPS_ERA_ARTIFACT_BITS;
    s32 era_bits = (s32)gBhState_0167 >> shift;

    if ((era_bits & BH_LOOP_OPS_ARTIFACT_BIT_0) == 0) {
        gBhState_0198++;
    }
    if ((era_bits & BH_LOOP_OPS_ARTIFACT_BIT_1) == 0) {
        gBhState_0198++;
    }
    if ((era_bits & BH_LOOP_OPS_ARTIFACT_BIT_2) == 0) {
        gBhState_0198++;
    }
    gBhState_0167 |= (s16)(BH_LOOP_OPS_ERA_ARTIFACT_MASK << shift);
}

void GameLoop_034(void) {
    gArenaWork_0471 = BH_LOOP_OPS_SCALE_LARGE;
}

void GameLoop_035(void) {
    gArenaWork_0471 = BH_LOOP_OPS_SCALE_SMALL;
}

void GameLoop_036(void) {
    DestructiblesAnd_115();
}
