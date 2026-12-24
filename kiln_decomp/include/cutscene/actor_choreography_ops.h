#ifndef CUTSCENE_ACTOR_CHOREOGRAPHY_OPS_H
#define CUTSCENE_ACTOR_CHOREOGRAPHY_OPS_H

#include "common.h"
#include "types/bh_structs.h"

/* Interior/cutscene grid, switch, and prop collision constants */
#define BH_CS_TILE_SIZE              96
#define BH_CS_TILE_EMPTY             0xFFU
#define BH_CS_WORLD_ORIGIN_OFFSET    96

#define BH_CS_PROP_TYPE_1E           0x1EU
#define BH_CS_PROP_TYPE_1F           0x1FU

#define BH_CS_PROP_STATE_OPEN        0x01U
#define BH_CS_PROP_STATE_CHANGED     0x02U

#define BH_CS_PROP_TYPE_FLAG_SOLID     0x00000020U
#define BH_CS_PROP_TYPE_FLAG_NO_OFFSET 0x00000100U
#define BH_CS_PROP_TYPE_FLAG_TOGGLE    0x00008000U
#define BH_CS_PROP_TYPE_FLAG_EXTENDED  0x00400000U

#define BH_CS_FLAG_0004              0x00000004
#define BH_CS_FLAG_0008              0x00000008
#define BH_CS_FLAG_0020              0x00000020
#define BH_CS_FLAG_0100              0x00000100
#define BH_CS_FLAG_0400              0x00000400
#define BH_CS_FLAG_8000              0x00008000
#define BH_CS_FLAG_10000             0x00010000

#define BH_CS_AREA_4                 4
#define BH_CS_AREA_5                 5
#define BH_CS_SUBAREA_20             0x20
#define BH_CS_PUZZLE_BIT_START       0x38
#define BH_CS_PUZZLE_BIT_END         0x3C
#define BH_CS_SWITCH_BIT_BASE        0x38
#define BH_CS_SWITCH_CLEAR_COUNT     4

#define BH_CS_SFX_LOCKED_PROP        0xD1
#define BH_CS_CAMERA_STEP_COUNT      7
#define BH_CS_CAMERA_TARGET_Y        0x4B
#define BH_CS_PROP_HEIGHT_LIMIT      60.0f

/* Switch operation codes packed in upper 3 bits of BhCsProp.switch_spec */
typedef enum BhCsSwitchOp {
    BH_CS_SWITCH_OP_CLEAR = 0,
    BH_CS_SWITCH_OP_SET = 1,
    BH_CS_SWITCH_OP_SYNC = 2,
    BH_CS_SWITCH_OP_CLEAR_ONCE = 3,
    BH_CS_SWITCH_OP_SET_ONCE = 4
} BhCsSwitchOp;

/* 90-degree facing quadrants for interior prop extensions */
typedef enum BhCsFacingDir {
    BH_CS_FACING_0 = 0,
    BH_CS_FACING_1 = 1,
    BH_CS_FACING_2 = 2,
    BH_CS_FACING_3 = 3
} BhCsFacingDir;

/* Collision contact side returned by swept AABB edge tests */
typedef enum BhCsHitSide {
    BH_CS_HIT_SIDE_NONE = 0,
    BH_CS_HIT_SIDE_POS_X = 1,
    BH_CS_HIT_SIDE_NEG_X = 2,
    BH_CS_HIT_SIDE_NEG_Z = 3,
    BH_CS_HIT_SIDE_POS_Z = 4
} BhCsHitSide;

/* Interior prop instance record (0x30 bytes per entry at gCsData_0169) */
typedef struct BhCsProp {
    u8 type_id;
    u8 slot_01;
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 facing;
    u8 data_09[0x17];
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    u8 switch_spec;
    u8 bitmask_ref;
    u8 state_flags;
    u8 slot_2f;
} BhCsProp;

/* Interior prop definition record (0x48 bytes per entry pointed to by gCsData_0121) */
typedef struct BhCsPropType {
    u8 data_00[0x36];
    s16 ext_offset_x;
    s16 ext_offset_z;
    u8 ext_size_x;
    u8 ext_size_z;
    u8 data_3c[4];
    u32 flags;
    u32 extra_flags;
} BhCsPropType;

/* Interior actor/player work structure at gCsData_0193 */
typedef struct ActorChoreographyOpsBhCsActorState {
    u8 data_00[0x4C];
    Vec3f position;
} ActorChoreographyOpsBhCsActorState;

/* Swept-circle vs AABB collision query result (0x20 bytes at gCsData_0186) */
typedef struct BhCsCollisionHit {
    Vec3f resolved_pos;
    s8 cell_x;
    s8 cell_z;
    u8 hit_side;
    u8 slot_0f;
    f32 best_dist_sq;
    u8 prop_type;
    u8 slot_15[3];
    s32 hit_prop;
    s32 hit_tile;
} BhCsCollisionHit;

/* Switch-clear actor entry table at gCsData_0005 */
typedef struct BhCsSwitchClearEntry {
    s16 slot_00;
    s16 actor_id;
} BhCsSwitchClearEntry;

/* Union for converting 32-bit guest virtual addresses to pointers without casts */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* Real two-argument ABI for BhWorld_TestBitmaskPair */
typedef s32 (*BhCsBitmaskTestFn)(s32 high_word, s32 bit_index);

#endif /* CUTSCENE_ACTOR_CHOREOGRAPHY_OPS_H */
