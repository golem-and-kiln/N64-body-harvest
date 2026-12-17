#ifndef WORLD_ENTITY_TARGETING_HELPERS_H
#define WORLD_ENTITY_TARGETING_HELPERS_H

#include "common.h"

/* Target kind tags stored in BhTargetRef.kind for dialogue and mission conditions. */
enum BhTargetKind {
    BH_TARGET_KIND_PLAYER     = 0x98,
    BH_TARGET_KIND_BUILDING   = 0x99,
    BH_TARGET_KIND_VEHICLE    = 0x9A,
    BH_TARGET_KIND_CHARACTER  = 0x9B,
    BH_TARGET_KIND_LOCATION   = 0xAD,
    BH_TARGET_KIND_RANDOM_OBJ = 0xAF
};

/* Condition opcodes stored in BhTargetCondition.opcode for debug condition formatting. */
enum BhTargetConditionOpcode {
    BH_TARGET_COND_WITHIN_TILES     = 0x89,
    BH_TARGET_COND_BEYOND_TILES     = 0x8A,
    BH_TARGET_COND_IS_DAMAGED       = 0x8C,
    BH_TARGET_COND_NOT_DAMAGED      = 0x8D,
    BH_TARGET_COND_IS_DESTROYED     = 0x8E,
    BH_TARGET_COND_NOT_DESTROYED    = 0x8F,
    BH_TARGET_COND_IS_INSIDE        = 0x91,
    BH_TARGET_COND_NOT_INSIDE       = 0x92,
    BH_TARGET_COND_MISSION_COMPLETE = 0x95,
    BH_TARGET_COND_MISSION_FAILED   = 0x96,
    BH_TARGET_COND_TIMER_LT         = 0xA6,
    BH_TARGET_COND_TIMER_GT         = 0xA7,
    BH_TARGET_COND_WAVE_MUTATED     = 0xAA,
    BH_TARGET_COND_WAVE_DESTROYED   = 0xAB,
    BH_TARGET_COND_NOT_BURNING      = 0xB1,
    BH_TARGET_COND_NEVER            = 0xB2,
    BH_TARGET_COND_ALWAYS           = 0xB3,
    BH_TARGET_COND_HAS_KEY          = 0xB9,
    BH_TARGET_COND_MISSING_KEY      = 0xBA
};

#define BH_TARGET_TILE_SHIFT_BITS   8
#define BH_TARGET_CHAR_STRIDE_STEP  2
#define BH_TARGET_CHAR_DEAD_FLAG    0x00100000U
#define BH_TARGET_ALIVE_MIN_HP      1

/* Union for converting 32-bit guest pointers into host void pointers without casts. */
typedef union BhTargetHandle {
    uintptr_t addr;
    void *ptr;
} BhTargetHandle;

/* 3-byte entity or map tile target descriptor. */
typedef struct BhTargetRef {
    u8 kind;
    u8 index;
    u8 extra;
} BhTargetRef;

/* 9-byte mission/dialogue condition entry in gBhState_0190. */
typedef struct BhTargetCondition {
    BhTargetRef subject;
    BhTargetRef target;
    u8 param_a;
    u8 param_b;
    u8 opcode;
} BhTargetCondition;

/* 6-byte condition list header linking to gBhState_0190 entries. */
typedef struct BhTargetRule {
    u8 active;
    u8 speaker_id;
    u8 cond_start;
    u8 cond_count;
    u8 dialogue_id;
    u8 delay_seconds;
} BhTargetRule;

/* Shared header slice of active player/entity work pointed to by gBhState_0019. */
typedef struct BhTargetDynamicEntity {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x14];
    u8 type_id;
    u8 data_1B;
    s16 health;
    u16 data_1E;
} BhTargetDynamicEntity;

/* 0x5C-byte vehicle slot entry in gBhState_0011. */
typedef struct BhTargetVehicleSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x14];
    u8 type_id;
    u8 data_1B;
    s16 health;
    u8 data_1E[0x3E];
} BhTargetVehicleSlot;

/* 0x5C-byte vehicle slot slice starting at health (gBhState_0202 = gBhState_0011 + 0x1C). */
typedef struct BhTargetVehicleHealthSlot {
    s16 health;
    u8 data_02[0x5A];
} BhTargetVehicleHealthSlot;

/* 0x50-byte character slot entry in gBhState_0007. */
typedef struct BhTargetCharacterSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 data_06[0x14];
    u8 type_id;
    u8 data_1B;
    s16 health;
    u16 data_1E;
    u32 flags;
    u8 data_24[0x2C];
} BhTargetCharacterSlot;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhTargetBuildingSlot {
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 type_id;
    u8 data_07[8];
    s8 health;
    u32 flags;
    u32 data_14;
} BhTargetBuildingSlot;

/* 0x70-byte vehicle/player archetype table entry in gArenaWork_0101. */
typedef struct BhTargetVehicleTypeInfo {
    u16 max_health;
    u8 data_02[0x6E];
} BhTargetVehicleTypeInfo;

/* 0x68-byte character archetype table entry in gArenaWork_0012. */
typedef struct BhTargetCharacterTypeInfo {
    u16 max_health;
    u8 data_02[0x66];
} BhTargetCharacterTypeInfo;

/* 0x20-byte building archetype table entry in gArenaWork_0019. */
typedef struct BhTargetBuildingTypeInfo {
    s8 max_health;
    u8 data_01[0x1F];
} BhTargetBuildingTypeInfo;

#endif /* WORLD_ENTITY_TARGETING_HELPERS_H */
