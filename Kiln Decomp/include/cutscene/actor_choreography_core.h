#ifndef CUTSCENE_ACTOR_CHOREOGRAPHY_CORE_H
#define CUTSCENE_ACTOR_CHOREOGRAPHY_CORE_H

#include "common.h"

/* Era identifiers stored in gBhState_0004. */
typedef enum BhCsEraId {
    BH_CS_ERA_GREECE  = 1,
    BH_CS_ERA_JAVA    = 2,
    BH_CS_ERA_AMERICA = 3,
    BH_CS_ERA_SIBERIA = 4,
    BH_CS_ERA_COMET   = 5
} BhCsEraId;

/* Stage indices in gBhState_0395 handled by ambient cutscene updates in Siberia. */
typedef enum BhCsSiberiaStage {
    BH_CS_SIBERIA_STAGE_1F = 0x1F,
    BH_CS_SIBERIA_STAGE_20 = 0x20,
    BH_CS_SIBERIA_STAGE_24 = 0x24,
    BH_CS_SIBERIA_STAGE_25 = 0x25,
    BH_CS_SIBERIA_STAGE_2F = 0x2F,
    BH_CS_SIBERIA_STAGE_30 = 0x30,
    BH_CS_SIBERIA_STAGE_31 = 0x31,
    BH_CS_SIBERIA_STAGE_6E = 0x6E
} BhCsSiberiaStage;

/* Trigger orientation modes stored in BhCsTriggerEntry.direction. */
typedef enum BhCsTriggerDir {
    BH_CS_DIR_NORTH = 0,
    BH_CS_DIR_EAST  = 1,
    BH_CS_DIR_SOUTH = 2,
    BH_CS_DIR_WEST  = 3
} BhCsTriggerDir;

/* Object interaction matching modes masked from BhCsObjectEntry.flags_40. */
typedef enum BhCsObjMatchMode {
    BH_CS_MATCH_RADIAL = 0x00000002U,
    BH_CS_MATCH_BOX    = 0x00000004U,
    BH_CS_MATCH_PAD    = 0x01000000U
} BhCsObjMatchMode;

/* Interactive action IDs written to gCsData_0119 during object activation. */
typedef enum BhCsActionId {
    BH_CS_ACTION_0 = 0,
    BH_CS_ACTION_1 = 1,
    BH_CS_ACTION_2 = 2,
    BH_CS_ACTION_3 = 3,
    BH_CS_ACTION_4 = 4,
    BH_CS_ACTION_5 = 5,
    BH_CS_ACTION_7 = 7
} BhCsActionId;

/* Cutscene debug editor modes stored in gCsData_0133. */
typedef enum BhCsDebugMode {
    BH_CS_DBG_NONE          = 0,
    BH_CS_DBG_PAD           = 1,
    BH_CS_DBG_MAIN_BOX_COLL = 2,
    BH_CS_DBG_MODE_3        = 3,
    BH_CS_DBG_MODE_4        = 4,
    BH_CS_DBG_DOOR_WALKTO   = 5,
    BH_CS_DBG_OBJ_WALKTO    = 6
} BhCsDebugMode;

/* Java stage indices and ambient sound/timer constants for Cs_Task_057. */
#define BH_CS_JAVA_STAGE_7E            0x7E
#define BH_CS_JAVA_STAGE_81            0x81
#define BH_CS_JAVA_STAGE_89            0x89
#define BH_CS_JAVA_SFX_PERIOD          4
#define BH_CS_JAVA_SFX_ID              0xB3

#define BH_CS_AMERICA_STAGE_41         0x41
#define BH_CS_BLD53_CLEAR_MASK         0xC3U
#define BH_CS_BLD53_SET_BITS           0x18U

#define BH_CS_SIBERIA_HEAL_STEP        2
#define BH_CS_SIBERIA_DAMAGE_STEP      2
#define BH_CS_SIBERIA_DAMAGE_PERIOD    10
#define BH_CS_SIBERIA_TIMER_PERIOD     20
#define BH_CS_PLAYER_DAMAGE_FLAG       0x2000U

#define BH_CS_COMET_STAGE_1            1
#define BH_CS_COMET_STAGE_2            2
#define BH_CS_COMET_STAGE1_SFX_PERIOD  100
#define BH_CS_COMET_STAGE1_SFX_ID      0xA0
#define BH_CS_COMET_STAGE1_SFX_PITCH   0.1f
#define BH_CS_COMET_STAGE2_SFX_ID      0x184
#define BH_CS_COMET_STAGE2_SFX_PITCH   0.2f

/* World bitmask indices tested or modified in cutscene choreography. */
#define BH_CS_WFLAG_SIBERIA_LOW_HP     0x02
#define BH_CS_WFLAG_JAVA_AMBIENT       0x11
#define BH_CS_WFLAG_COMET_ALERT        0x1E
#define BH_CS_WFLAG_GLOBAL_TRIGGER     0x27
#define BH_CS_WFLAG_SIBERIA_WARMTH     0x37
#define BH_CS_WFLAG_SIBERIA_HEAL       0x38
#define BH_CS_ENTRY_BITMASK_MASK       0x3FU

/* Cutscene global state flags stored in gCsData_0116. */
#define BH_CS_STATE_ACTIVE             1
#define BH_CS_FLAG_INTERACTING         0x00000004
#define BH_CS_FLAG_GIVE_CONTENTS       0x00000020
#define BH_CS_FLAG_GLOBAL_FLAG_SET     0x00000100
#define BH_CS_FLAG_ITEM_GIVEN          0x00000200
#define BH_CS_FLAG_BOOK_OPEN           0x00000400
#define BH_CS_FLAG_ACTION_LOCK         0x00008000

/* Object flags in BhCsObjectEntry.flags_40 and flags_44. */
#define BH_CS_OBJ_FLAG_02              0x00000002U
#define BH_CS_OBJ_FLAG_04              0x00000004U
#define BH_CS_OBJ_FLAG_MATCH_MASK      0x01000006U
#define BH_CS_OBJ_FLAG_ROOM_ITEM       0x00010000U
#define BH_CS_OBJ_FLAG_NO_SEARCH_ALT   0x00800000U
#define BH_CS_OBJ_FLAG_BOOK            0x02000000U
#define BH_CS_OBJ_STATE_INACTIVE       0x00000004U

/* Room item / book lookup constants in Cs_Task_058. */
#define BH_CS_ITEM_SLOT_MASK           0xFCU
#define BH_CS_ITEM_SLOT_SHIFT          2
#define BH_CS_ITEM_SLOT_NONE           3
#define BH_CS_BOOK_INDEX_BIAS          2
#define BH_CS_SEARCH_ACTIVATE_ARG      1

/* Directional bitmask nibble flags for Cs_Task_060 and Cs_Task_062. */
#define BH_CS_PAD_BIT_0                0x01U
#define BH_CS_PAD_BIT_1                0x02U
#define BH_CS_PAD_BIT_2                0x04U
#define BH_CS_PAD_BIT_3                0x08U
#define BH_CS_PAD_PAIR_MASK            0x0AU
#define BH_CS_PAD_SHIFT_BIAS           0x1FU
#define BH_CS_PAD_SHIFT_MASK           0x1FU

/* Special object and building mode constants for Cs_Task_061 and Cs_Task_062. */
#define BH_CS_SPECIAL_OBJ_ID           0x1FU
#define BH_CS_BLD_MODE_SHIFT           2
#define BH_CS_BLD_MODE_MASK            0x0FU
#define BH_CS_BLD_MODE_2               2U
#define BH_CS_BLD_MODE_5               5U
#define BH_CS_BLD_MODE_6               6U
#define BH_CS_BLD_MODE_8               8U
#define BH_CS_BLD_MODE_9               9U
#define BH_CS_BLD_MODE_10              0x0AU

#define BH_CS_ROOM_STATE_0             0U
#define BH_CS_ROOM_STATE_1             1U
#define BH_CS_ROOM_STATE_2             2U
#define BH_CS_ROOM_STATE_3             3U
#define BH_CS_ROOM_STATE_4             4U
#define BH_CS_ROOM_STATE_5             5U

#define BH_CS_OBJ_ID_3                 3U
#define BH_CS_OBJ_ID_4                 4U
#define BH_CS_OBJ_ID_9                 9U
#define BH_CS_OBJ_ID_12                12U
#define BH_CS_OBJ_ID_21                0x15U
#define BH_CS_OBJ_ID_25                0x19U
#define BH_CS_OBJ_ID_27                0x1BU

/* Angle conversion and radial search constants in Cs_Task_062. */
#define BH_CS_BTN_ACTION_MASK          0x8000
#define BH_CS_DEG_HALF_CIRCLE          180.0
#define BH_CS_FIXED16_HALF_CIRCLE      32768.0
#define BH_CS_RADIAL_ANGLE_WINDOW      0x5555
#define BH_CS_ENTRY_FLAG_2E_BIT0       0x01U

/* Debug input bitmasks for Cs_Task_065..Cs_Task_068. */
#define BH_CS_DBG_BTN_NEXT_OBJ         0x0020U
#define BH_CS_DBG_BTN_PREV_OBJ         0x0010U
#define BH_CS_DBG_BTN_CYCLE_MODE       0x8000U
#define BH_CS_DBG_BTN_DPAD_RIGHT       0x0200U
#define BH_CS_DBG_BTN_DPAD_LEFT        0x0100U
#define BH_CS_DBG_BTN_DPAD_UP          0x0800U
#define BH_CS_DBG_BTN_DPAD_DOWN        0x0400U
#define BH_CS_DBG_STEP_COUNT           4

/* Typed function-pointer adapter for BhWorld_TestBitmaskPair (incomplete signature in bh_prototypes.h). */
typedef s32 (*BhCsBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* Union for converting 32-bit guest virtual addresses to host pointers without pointer casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 0x18-byte building slot entry in gBhState_0015. */
typedef struct BhCsBuildingSlot {
    u8 data_00[0x08];       /* 0x00..0x07: Position and building type header */
    u32 flags_08;           /* 0x08: Building state and room mode bitfield */
    u8 data_0C[0x0C];       /* 0x0C..0x17: Remaining building state fields */
} BhCsBuildingSlot;

/* Byte-offset view into gBhState_0015 for building 53's room status byte at +0x503. */
typedef struct BhCsBuildingByteView {
    u8 data_00[0x503];      /* 0x000..0x502: Preceding building table entries */
    u8 state_503;           /* 0x503: Building 53 status byte updated in America stage 0x41 */
} BhCsBuildingByteView;

/* Active player/vehicle work slice pointed to by gBhState_0019. */
typedef struct BhCsPlayerVehicle {
    u8 data_00[0x1A];       /* 0x00..0x19: Transform and velocity fields */
    u8 type_id;             /* 0x1A: Vehicle/player archetype index */
    u8 slot_1B;             /* 0x1B: Reserved subtype byte */
    s16 health;             /* 0x1C: Current hit points */
    s16 slot_1E;            /* 0x1E: Reserved cooldown field */
    u16 flags_20;           /* 0x20: Lower status bitmask */
} BhCsPlayerVehicle;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0101. */
typedef struct BhCsVehicleTypeInfo {
    u16 max_health;         /* 0x00: Maximum vehicle hit points */
    u8 data_02[0x6E];       /* 0x02..0x6F: Remaining archetype parameters */
} BhCsVehicleTypeInfo;

/* 0x48-byte cutscene object descriptor entry in the array at gCsData_0121. */
typedef struct BhCsObjectEntry {
    u8 data_00[0x08];       /* 0x00..0x07: Leading object descriptor fields */
    s16 walk_to_x_off;      /* 0x08: Debug walk-to X offset */
    s16 walk_to_z_off;      /* 0x0A: Debug walk-to Z offset */
    u8 data_0C[0x0C];       /* 0x0C..0x17: Intermediate object attributes */
    u16 width;              /* 0x18: Main box collision width */
    u16 depth;              /* 0x1A: Main box collision depth */
    u8 data_1C[0x20];       /* 0x1C..0x3B: Runtime object attributes */
    u8 dir_mask_3C;         /* 0x3C: Pad interaction direction bitmask */
    u8 data_3D[3];          /* 0x3D..0x3F: Alignment bytes */
    u32 flags_40;           /* 0x40: Primary object interaction/behavior flags */
    u32 flags_44;           /* 0x44: Secondary object state flags */
} BhCsObjectEntry;

/* 0x30-byte trigger placement entry anchored at gCsData_0169. */
typedef struct BhCsTriggerEntry {
    u8 obj_idx;             /* 0x00: Referenced BhCsObjectEntry index */
    u8 slot_01;             /* 0x01: Reserved byte */
    s16 pos_x;              /* 0x02: Room X position */
    s16 slot_04;            /* 0x04: Room Y position or reserved halfword */
    s16 pos_z;              /* 0x06: Room Z position */
    u8 direction;           /* 0x08: Trigger facing mode (BhCsTriggerDir) */
    u8 data_09[0x23];       /* 0x09..0x2B: Intermediate trigger parameters */
    u8 flags_2C;            /* 0x2C: Item slot and trigger flags */
    u8 bitmask_idx_2D;      /* 0x2D: World bitmask index (low 6 bits) */
    u8 flags_2E;            /* 0x2E: Search/activation flags */
    u8 slot_2F;             /* 0x2F: Trailing alignment byte */
} BhCsTriggerEntry;

/* 2-byte room item content pair stored inside BhCsRoomData. */
typedef struct BhCsContentPair {
    u8 item_b;              /* 0x00: Value copied to gCsData_0132 */
    u8 item_a;              /* 0x01: Value copied to gCsData_0131 */
} BhCsContentPair;

/* Room script header pointed to by gCsData_0130. */
typedef struct BhCsRoomData {
    u8 data_00[0xE9];       /* 0x00..0xE8: Preceding room configuration data */
    BhCsContentPair items[4]; /* 0xE9..0xF0: Item contents indexed by trigger slot */
} BhCsRoomData;

/* Cutscene door/room walk-to state block pointed to by gCsData_0124. */
typedef struct BhCsDoorState {
    s32 mode_00;            /* 0x00: Door/cutscene mode word */
    s32 walk_to_x;          /* 0x04: Debug walk-to X position */
    s32 walk_to_z;          /* 0x08: Debug walk-to Z position */
} BhCsDoorState;

/* Cutscene player/actor state block anchored at gCsData_0193. */
typedef struct BhCsActorState {
    u8 data_00[0x0E];       /* 0x00..0x0D: Leading actor state fields */
    s16 yaw;                /* 0x0E: Actor facing yaw (16-bit angle) */
    u8 data_10[0x3C];       /* 0x10..0x4B: Intermediate actor fields */
    f32 pos_x;              /* 0x4C: Actor room X position */
    f32 pos_y;              /* 0x50: Actor room Y position */
    f32 pos_z;              /* 0x54: Actor room Z position */
} BhCsActorState;

/* Debug button-to-delta entry for Cs_Task_066..Cs_Task_068. */
typedef struct BhCsDebugStep {
    u16 mask;               /* Controller button mask */
    s16 dx;                 /* X / width delta */
    s16 dz;                 /* Z / depth delta */
    s16 slot_06;            /* Alignment halfword */
} BhCsDebugStep;

#endif /* CUTSCENE_ACTOR_CHOREOGRAPHY_CORE_H */
