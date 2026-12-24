#ifndef CUTSCENE_ACTOR_CHOREOGRAPHY_HELPERS_H
#define CUTSCENE_ACTOR_CHOREOGRAPHY_HELPERS_H

#include "common.h"

/* N64 controller button bitmasks read from gBhState_0092 during debug editing. */
#define BH_CS_BTN_C_RIGHT           0x0001U
#define BH_CS_BTN_C_LEFT            0x0002U
#define BH_CS_BTN_C_DOWN            0x0004U
#define BH_CS_BTN_C_UP              0x0008U
#define BH_CS_BTN_D_RIGHT           0x0100U
#define BH_CS_BTN_D_LEFT            0x0200U
#define BH_CS_BTN_D_DOWN            0x0400U
#define BH_CS_BTN_D_UP              0x0800U
#define BH_CS_BTN_START             0x1000U

/* Object type and instance bitflags used by cutscene choreography helpers. */
#define BH_CS_OBJ_FLAG_HAS_PLATE    0x00000004U
#define BH_CS_OBJ_FLAG_TRACK_COUNT  0x00000008U
#define BH_CS_OBJ_FLAG_WIDE_MARGIN  0x00000010U
#define BH_CS_OBJ_FLAG_ACTIVE_TIMER 0x00000040U
#define BH_CS_OBJ_FLAG_ALT_COUNTER  0x00000080U
#define BH_CS_OBJ_FLAG_REFRESH_GFX  0x20000000U

#define BH_CS_INST_ACTIVE           0x01U
#define BH_CS_INST_KIND_MASK        0x03U
#define BH_CS_INST_SUBTYPE_MASK     0xFCU
#define BH_CS_INST_SUBTYPE_SHIFT    2

/* Cutscene state bitflags in gCsData_0116. */
#define BH_CS_STATE_FLAG_04         0x00000004
#define BH_CS_STATE_FLAG_10         0x00000010
#define BH_CS_STATE_FLAG_100        0x00000100

/* Collision box margins, facing cone limits, and era/powerup constants. */
#define BH_CS_MARGIN_DEFAULT        0x0F
#define BH_CS_MARGIN_WIDE           0x14
#define BH_CS_PLATE_DEPTH_FIXED     0x0F
#define BH_CS_COLL_MARGIN_BASE      1.0f
#define BH_CS_COLL_MARGIN_EXTRA     5.0f
#define BH_CS_HALF_CIRCLE_SCALE     32768.0f
#define BH_CS_HALF_CIRCLE_DEG       180.0
#define BH_CS_ROT_QUADRANT_SHIFT    14

#define BH_CS_QUAD0_MIN_DEG         0x00D3
#define BH_CS_QUAD0_MAX_DEG         0x014A
#define BH_CS_QUAD1_MIN_DEG         0x0079
#define BH_CS_QUAD1_MAX_DEG         0x00F0
#define BH_CS_QUAD2_MIN_DEG         0x001F
#define BH_CS_QUAD2_MAX_DEG         0x0096
#define BH_CS_QUAD3_MIN_DEG         0x012D
#define BH_CS_QUAD3_MAX_DEG         0x003C

#define BH_CS_ITEM_SECONDARY_PICKUP 0x13
#define BH_CS_ITEM_ALIEN_ARTEFACT   0x14
#define BH_CS_ARTEFACT_SLOTS_PER_ERA 3
#define BH_CS_BITMASK_LOW_SHIFT     0x1FU

#define BH_CS_ERA_GREECE            1
#define BH_CS_ERA_JAVA              2
#define BH_CS_TRIGGER_DIRECT_LIMIT  0x0B
#define BH_CS_TRIGGER_GREECE_SKIP   9
#define BH_CS_POWERUP_HEALTH_QUARTER 0x01
#define BH_CS_POWERUP_HEALTH_FULL   0x10
#define BH_CS_SFX_PICKUP            0xC5

/* Cardinal 90-degree rotation quadrants stored in BhCsObjectInstance.rot_quadrant. */
typedef enum BhCsRotQuadrant {
    BH_CS_QUADRANT_0 = 0,
    BH_CS_QUADRANT_1 = 1,
    BH_CS_QUADRANT_2 = 2,
    BH_CS_QUADRANT_3 = 3
} BhCsRotQuadrant;

/* Interactive object kind stored in the low 2 bits of BhCsObjectInstance.flags_2c. */
typedef enum BhCsObjectKind {
    BH_CS_OBJ_KIND_TRIGGER = 1,
    BH_CS_OBJ_KIND_POWERUP = 2,
    BH_CS_OBJ_KIND_SCRIPT  = 3
} BhCsObjectKind;

/* Function-pointer types for external routines whose bh_prototypes.h ABI differs. */
typedef void (*BhCsUpdateObjectFn)(s32 obj_idx, s32 type_id);
typedef s32 (*BhCsBitmaskTestFn)(s32 high_word, s32 bit_index);

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* 0x30-byte placed cutscene/world interactive object instance in gCsData_0169. */
typedef struct BhCsObjectInstance {
    u8 type_id;
    u8 data_01;
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 rot_quadrant;
    u8 data_09[0x23];
    u8 flags_2c;
    u8 data_2d;
    u8 active_flags;
    u8 data_2f;
} BhCsObjectInstance;

/* 0x48-byte object type descriptor table pointed to by gCsData_0121. */
typedef struct BhCsObjectTypeInfo {
    u8 data_00[0x0E];
    s16 gfx_x_offset;
    s16 gfx_y_offset;
    s16 gfx_z_offset;
    u8 data_14[4];
    u16 width;
    u16 depth;
    u8 data_1c[8];
    s16 fov_deg;
    u8 data_26[0x0C];
    s16 plate_offset; /* 0x32: pressure-plate lateral offset */
    s16 plate_width;  /* 0x34: pressure-plate span width */
    s16 sub_x_offset;
    s16 sub_z_offset;
    u8 sub_width;
    u8 sub_depth;
    u8 data_3c[4];
    u32 flags_40;
    u8 data_44[4];
} BhCsObjectTypeInfo;

/* 6-byte per-era room ID list (3 slots) in gCsData_0018 and gCsData_0019. */
typedef struct BhCsArtefactRoomRow {
    s16 room_ids[BH_CS_ARTEFACT_SLOTS_PER_ERA];
} BhCsArtefactRoomRow;

/* 0x0C-byte powerup presentation record in gCsData_0009. */
typedef struct BhCsPowerupInfo {
    u32 segment_addr;
    u8 persistent_flag;
    u8 data_05[7];
} BhCsPowerupInfo;

/* 0x2C-byte per-era trigger dispatch table row in gCsData_0010. */
typedef struct BhCsEraTriggerRow {
    s32 entries[BH_CS_TRIGGER_DIRECT_LIMIT];
} BhCsEraTriggerRow;

/* Slice of the active player/vehicle dynamic work struct referenced by gBhState_0019. */
typedef struct BhCsPlayerView {
    u8 data_00[0x1A];
    u8 type_id;
    u8 data_1b;
    s16 health;
} BhCsPlayerView;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct ActorChoreographyHelpersBhCsVehicleTypeInfo {
    u8 data_00[0x3A];
    u16 max_health;
    u8 data_3c[0x34];
} ActorChoreographyHelpersBhCsVehicleTypeInfo;

#endif /* CUTSCENE_ACTOR_CHOREOGRAPHY_HELPERS_H */
