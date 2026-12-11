#ifndef CORE_GAME_LOOP_AND_MODE_OPS_H
#define CORE_GAME_LOOP_AND_MODE_OPS_H

#include "common.h"

/* Scene effect dispatch IDs and offset bounds used around the active player in GameLoop_025. */
typedef enum BhLoopOpsSceneEffect {
    BH_LOOP_OPS_SCENE_EFFECT_15 = 0x15,
    BH_LOOP_OPS_SCENE_EFFECT_17 = 0x17,
    BH_LOOP_OPS_SCENE_EFFECT_18 = 0x18,
    BH_LOOP_OPS_SCENE_EFFECT_19 = 0x19
} BhLoopOpsSceneEffect;

#define BH_LOOP_OPS_SPAWN_DX_POS       0x64
#define BH_LOOP_OPS_SPAWN_DX_NEG       (-0xC8)
#define BH_LOOP_OPS_SPAWN_DY_LARGE     0xFA
#define BH_LOOP_OPS_SPAWN_DY_SMALL     0xC8

/* State toggles, progression unlocks, and player/destructible flags. */
#define BH_LOOP_OPS_INFO_FLAG_02       0x02U
#define BH_LOOP_OPS_INFO_FLAG_04       0x04U
#define BH_LOOP_OPS_MAX_ERA_COMET      5
#define BH_LOOP_OPS_ARENA_FLAG_80      0x80
#define BH_LOOP_OPS_PLAYER_FLAG_80     0x0080U
#define BH_LOOP_OPS_DESTRUCT_KIND_2    2
#define BH_LOOP_OPS_MAX_HEALTH_BONUS   0x7FFF

/* Active actor scan constants used by GameLoop_031. */
#define BH_LOOP_OPS_ACTOR_TYPE_19      0x19U
#define BH_LOOP_OPS_ACTOR_STATE_24     6U
#define BH_LOOP_OPS_ACTOR_SLOT_26      4U

/* Per-era artifact bitmask constants used by GameLoop_033. */
#define BH_LOOP_OPS_ERA_ARTIFACT_BITS  3
#define BH_LOOP_OPS_ARTIFACT_BIT_0     0x1
#define BH_LOOP_OPS_ARTIFACT_BIT_1     0x2
#define BH_LOOP_OPS_ARTIFACT_BIT_2     0x4
#define BH_LOOP_OPS_ERA_ARTIFACT_MASK  0x7

/* Scale parameter presets assigned to gArenaWork_0471 in GameLoop_034 and GameLoop_035. */
#define BH_LOOP_OPS_SCALE_LARGE        0x68
#define BH_LOOP_OPS_SCALE_SMALL        0x22

/* Union for converting 32-bit guest addresses to pointers without plain pointer casts. */
typedef union BhLoopOpsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhLoopOpsAddrConv;

/* Leading fields of the active player/vehicle state pointed to by gBhState_0019. */
typedef struct BhLoopOpsPlayerView {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 data_06[0x1A];       /* 0x06..0x1F: Intermediate player/vehicle fields */
    u16 flags_20;           /* 0x20: Active status bitflags */
} BhLoopOpsPlayerView;

/* 0x50-byte actor slot entry in gBhState_0007. */
typedef struct BhLoopOpsActorSlot {
    s16 pos_x;              /* 0x00: World X coordinate */
    s16 pos_y;              /* 0x02: World Y coordinate */
    s16 pos_z;              /* 0x04: World Z coordinate */
    u8 data_06[0x14];       /* 0x06..0x19: Intermediate actor fields */
    u8 type_id;             /* 0x1A: Actor archetype index */
    u8 data_1B[0x09];       /* 0x1B..0x23: Intermediate actor bytes */
    u8 state_24;            /* 0x24: Actor substate byte set to 6 on activation */
    u8 slot_25;             /* 0x25: Intermediate actor byte */
    u8 slot_26;             /* 0x26: Actor state/flag byte set to 4 on activation */
    u8 data_27[0x29];       /* 0x27..0x4F: Trailing actor bytes */
} BhLoopOpsActorSlot;

#endif /* CORE_GAME_LOOP_AND_MODE_OPS_H */
