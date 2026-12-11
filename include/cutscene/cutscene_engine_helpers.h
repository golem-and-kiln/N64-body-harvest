#ifndef CUTSCENE_CUTSCENE_ENGINE_HELPERS_H
#define CUTSCENE_CUTSCENE_ENGINE_HELPERS_H

#include "common.h"

/* Era identifiers stored in gBhState_0004. */
typedef enum BhCsEngineEraId {
    BH_CS_ENG_ERA_GREECE  = 1,
    BH_CS_ENG_ERA_JAVA    = 2,
    BH_CS_ENG_ERA_AMERICA = 3,
    BH_CS_ENG_ERA_SIBERIA = 4,
    BH_CS_ENG_ERA_COMET   = 5
} BhCsEngineEraId;

/* Cutscene camera modes stored in gCsData_0221. */
typedef enum BhCsEngineCamMode {
    BH_CS_ENG_CAM_INDOOR_ORBIT = 4
} BhCsEngineCamMode;

/* Trigger facing directions stored in BhCsEngineTrigger.direction. */
typedef enum BhCsEngineTriggerDir {
    BH_CS_ENG_DIR_NORTH = 0,
    BH_CS_ENG_DIR_EAST  = 1,
    BH_CS_ENG_DIR_SOUTH = 2,
    BH_CS_ENG_DIR_WEST  = 3
} BhCsEngineTriggerDir;

/* Tile map entry types (low 5 bits) processed by Cs_Task_017. */
typedef enum BhCsEngineMapTileType {
    BH_CS_ENG_TILE_CORNER_NW = 0,
    BH_CS_ENG_TILE_CORNER_SW = 1,
    BH_CS_ENG_TILE_CORNER_SE = 2,
    BH_CS_ENG_TILE_CORNER_NE = 3,
    BH_CS_ENG_TILE_WALL_N_A  = 4,
    BH_CS_ENG_TILE_WALL_W_A  = 5,
    BH_CS_ENG_TILE_WALL_S_A  = 6,
    BH_CS_ENG_TILE_WALL_E_A  = 7,
    BH_CS_ENG_TILE_WALL_N_B  = 8,
    BH_CS_ENG_TILE_WALL_W_B  = 9,
    BH_CS_ENG_TILE_WALL_S_B  = 10,
    BH_CS_ENG_TILE_WALL_E_B  = 11,
    BH_CS_ENG_TILE_NOP_12    = 12,
    BH_CS_ENG_TILE_NOP_13    = 13,
    BH_CS_ENG_TILE_NOP_14    = 14,
    BH_CS_ENG_TILE_NOP_15    = 15,
    BH_CS_ENG_TILE_DOOR_ENTRY = 16,
    BH_CS_ENG_TILE_HALL_NS_A = 20,
    BH_CS_ENG_TILE_HALL_WE_A = 21,
    BH_CS_ENG_TILE_HALL_NS_B = 22,
    BH_CS_ENG_TILE_HALL_WE_B = 23,
    BH_CS_ENG_TILE_SOLID_24  = 24,
    BH_CS_ENG_TILE_SOLID_25  = 25,
    BH_CS_ENG_TILE_SOLID_26  = 26,
    BH_CS_ENG_TILE_SOLID_27  = 27,
    BH_CS_ENG_TILE_WALL_N_C  = 28,
    BH_CS_ENG_TILE_WALL_W_C  = 29,
    BH_CS_ENG_TILE_WALL_S_C  = 30,
    BH_CS_ENG_TILE_WALL_E_C  = 31
} BhCsEngineMapTileType;

/* N64 KSEG0-to-physical mask and F3DEX display list command words. */
#define BH_CS_ENG_K0_PHYS_MASK         0x1FFFFFFFU
#define BH_CS_ENG_GFX_MOVEMEM_VP       0x03800010U
#define BH_CS_ENG_GFX_MOVEMEM_L0       0x03860010U
#define BH_CS_ENG_GFX_MOVEMEM_L1       0x03880010U
#define BH_CS_ENG_GFX_MOVEMEM_L2       0x038A0010U
#define BH_CS_ENG_GFX_SP_DL            0x06000000U
#define BH_CS_ENG_GFX_CLEAR_GEOM       0xB6000000U
#define BH_CS_ENG_GFX_CLEAR_GEOM_ALL   0xFFFFFFFFU
#define BH_CS_ENG_GFX_SET_GEOM         0xB7000000U
#define BH_CS_ENG_GFX_SET_GEOM_CS      0x00022205U
#define BH_CS_ENG_GFX_SP_CLIP_RATIO_HI 0xB9000002U
#define BH_CS_ENG_GFX_SP_RDOTHER_L     0xB900031DU
#define BH_CS_ENG_GFX_SP_RDOTHER_L_VAL 0x005049D8U
#define BH_CS_ENG_GFX_SET_OTHR_H_A     0xBA001402U
#define BH_CS_ENG_GFX_SET_OTHR_H_B     0xBA001001U
#define BH_CS_ENG_GFX_SET_OTHR_H_C     0xBA001102U
#define BH_CS_ENG_GFX_SET_OTHR_H_D     0xBA000903U
#define BH_CS_ENG_GFX_SET_OTHR_H_D_VAL 0x00000C00U
#define BH_CS_ENG_GFX_SET_OTHR_H_E     0xBA000801U
#define BH_CS_ENG_GFX_SET_OTHR_H_F     0xBA000602U
#define BH_CS_ENG_GFX_SET_OTHR_H_F_VAL 0x000000C0U
#define BH_CS_ENG_GFX_SET_OTHR_H_G     0xBA001701U
#define BH_CS_ENG_GFX_SET_OTHR_H_H     0xBA000C02U
#define BH_CS_ENG_GFX_SET_OTHR_H_H_VAL 0x00002000U
#define BH_CS_ENG_GFX_SET_OTHR_H_I     0xBA001301U
#define BH_CS_ENG_GFX_SET_OTHR_H_I_VAL 0x00080000U
#define BH_CS_ENG_GFX_CYC_FILL_VAL     0x00300000U
#define BH_CS_ENG_GFX_MOVEWORD_NUML_0  0xBC000404U
#define BH_CS_ENG_GFX_MOVEWORD_NUML_1  0xBC000C04U
#define BH_CS_ENG_GFX_MOVEWORD_NUML_2  0xBC001404U
#define BH_CS_ENG_GFX_MOVEWORD_NUML_3  0xBC001C04U
#define BH_CS_ENG_GFX_MOVEWORD_SEG     0xBC000002U
#define BH_CS_ENG_GFX_MOVEWORD_SEG_VAL 0x80000060U
#define BH_CS_ENG_GFX_NUML_POS         6U
#define BH_CS_ENG_GFX_NUML_NEG         0x0000FFFAU
#define BH_CS_ENG_GFX_SP_NOP           0xC0000000U
#define BH_CS_ENG_GFX_DP_PIPESYNC      0xE7000000U
#define BH_CS_ENG_GFX_DP_SETSCISSOR    0xED000000U
#define BH_CS_ENG_GFX_DP_FILLRECT      0xF6000000U
#define BH_CS_ENG_GFX_DP_SETFILLCOLOR  0xF7000000U
#define BH_CS_ENG_GFX_DP_SETCIMG_16_W  0xFF10013FU

/* Cutscene state bitflags in gCsData_0116. */
#define BH_CS_ENG_STATE_ACTIVE         0x00000001
#define BH_CS_ENG_FLAG_PAUSE_TICK      0x00000002
#define BH_CS_ENG_FLAG_NO_LIGHT_ALT    0x00000008
#define BH_CS_ENG_FLAG_DOOR_ENTER      0x00000040
#define BH_CS_ENG_FLAG_DOOR_EXIT       0x00000080
#define BH_CS_ENG_FLAG_EXIT_DONE       0x00000100
#define BH_CS_ENG_FLAG_ROOM_TRANSITION 0x00000200
#define BH_CS_ENG_FLAG_FADE_MASK       0x00000300
#define BH_CS_ENG_FLAG_ABORT_2000      0x00002000
#define BH_CS_ENG_FLAG_SCRIPT_4000     0x00004000
#define BH_CS_ENG_FLAG_UPDATE_SKIP     0x00004002
#define BH_CS_ENG_FLAG_TIMEOUT_20000   0x00020000
#define BH_CS_ENG_FLAG_ABORT_80000     0x00080000
#define BH_CS_ENG_FLAG_LOOP_EXIT_MASK  0x000A2000

/* Cutscene initialization, collision map, and frame constants. */
#define BH_CS_ENG_MESG_BLOCK           1
#define BH_CS_ENG_STAGE_NONE           0xFF
#define BH_CS_ENG_STAGE_STRIDE         0x100
#define BH_CS_ENG_SENTINEL_NEG1        (-1)
#define BH_CS_ENG_ERA_BANK_SCALE       8
#define BH_CS_ENG_TILE_EMPTY           0xFFU
#define BH_CS_ENG_TILE_TYPE_MASK       0x1FU
#define BH_CS_ENG_TILE_WORLD_SIZE      0x60
#define BH_CS_ENG_GRID_PAD             2
#define BH_CS_ENG_GRID_CELL_BLOCKED    1U
#define BH_CS_ENG_DOOR_SPAWN_MARGIN    15
#define BH_CS_ENG_YAW_NORTH            0x4000
#define BH_CS_ENG_YAW_EAST             0
#define BH_CS_ENG_YAW_SOUTH            (-0x4000)
#define BH_CS_ENG_YAW_WEST             (-0x8000)
#define BH_CS_ENG_WFLAG_BASE_38        0x38
#define BH_CS_ENG_WFLAG_COUNT_8        8
#define BH_CS_ENG_FADE_FRAMES          0xC8
#define BH_CS_ENG_VISITED_BITS_PER_WORD 32
#define BH_CS_ENG_POST_EXIT_STATE      7
#define BH_CS_ENG_HEAL_ROOM_STATE      5U
#define BH_CS_ENG_HEAL_STEP            2
#define BH_CS_ENG_EXIT_MODE_DONE       1
#define BH_CS_ENG_EXIT_MODE_TIMEOUT    0x0C
#define BH_CS_ENG_EXIT_MODE_80000      0x10

/* Object flags and building mode masks. */
#define BH_CS_ENG_OBJ_F40_ACTIVATE     0x20000000U
#define BH_CS_ENG_OBJ_F40_AUTO_FIRE    0x40000000U
#define BH_CS_ENG_OBJ_F44_CLEAR_BIT0   0x00000002U
#define BH_CS_ENG_ENTRY_FLAG_2E_BIT0   0x01U
#define BH_CS_ENG_BLD_MODE_SHIFT       2U
#define BH_CS_ENG_BLD_MODE_MASK        0x0FU
#define BH_CS_ENG_BLD_MODE_5           5U
#define BH_CS_ENG_BLD_MODE_6           6U
#define BH_CS_ENG_BLD_MODE_8           8U
#define BH_CS_ENG_BLD_MODE_10          0x0AU
#define BH_CS_ENG_ROOM_STATE_1         1U
#define BH_CS_ENG_ROOM_STATE_2         2U

/* Typed function-pointer adapter for BhWorld_TestBitmaskPair (declared void(void) in bh_prototypes.h). */
typedef s32 (*BhCsEngineBitmaskTestFn)(s32 group_idx, s32 bit_idx);

/* Union for converting between 32-bit N64 virtual addresses and host pointers without casts. */
typedef union BhCsEngineAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsEngineAddrConv;

/* 8-byte RSP/RDP display list command pair written to gBhState_0023. */
typedef struct BhCsEngineGfxCmd {
    u32 w0;
    u32 w1;
} BhCsEngineGfxCmd;

/* 4-byte chunk used to clear the cutscene collision grid to 0xFF. */
typedef struct BhCsEngineGridQuad {
    u8 b0;
    u8 b1;
    u8 b2;
    u8 b3;
} BhCsEngineGridQuad;

/* Cutscene door/room transition configuration pointed to by gCsData_0124. */
typedef struct BhCsEngineDoorState {
    s32 mode_00;            /* 0x00: Door/cutscene mode */
    s32 walk_to_x;          /* 0x04: Walk-to X coordinate */
    s32 walk_to_z;          /* 0x08: Walk-to Z coordinate */
    u32 slot_0C;            /* 0x0C: Room/door parameter */
    f32 enter_duration;     /* 0x10: Enter transition frame count */
    f32 exit_duration;      /* 0x14: Exit transition frame count */
    s32 base_x;             /* 0x18: Base X coordinate */
    s32 base_z;             /* 0x1C: Base Z coordinate */
    s32 enter_step;         /* 0x20: Per-frame enter offset step */
    s32 exit_step;          /* 0x24: Per-frame exit offset step */
    s16 start_x;            /* 0x28: Room origin X offset */
    s16 start_z;            /* 0x2A: Room origin Z offset */
    u32 model_data;         /* 0x2C: Optional door model pointer */
    s32 enter_sfx_id;       /* 0x30: Door enter/exit SFX ID (-1 if none) */
    s32 enter_end_sfx_id;   /* 0x34: Door enter-finish SFX ID (-1 if none) */
} BhCsEngineDoorState;

/* Cutscene player/actor state record anchored at gCsData_0193. */
typedef struct BhCsEngineActorState {
    u8 data_00[0x0E];       /* 0x00..0x0D: Leading actor state bytes */
    s16 yaw;                /* 0x0E: Actor facing yaw (16-bit fixed angle) */
    u8 data_10[0x3C];       /* 0x10..0x4B: Intermediate actor fields */
    f32 pos_x;              /* 0x4C: Room X position */
    f32 pos_y;              /* 0x50: Room Y position */
    f32 pos_z;              /* 0x54: Room Z position */
} BhCsEngineActorState;

/* 0x48-byte cutscene object descriptor entry in the array at gCsData_0121. */
typedef struct BhCsEngineObjectEntry {
    u8 data_00[0x1A];       /* 0x00..0x19: Leading object descriptor fields */
    u16 depth;              /* 0x1A: Object depth extent */
    u8 data_1C[0x24];       /* 0x1C..0x3F: Intermediate object attributes */
    u32 flags_40;           /* 0x40: Primary object behavior bitfield */
    u32 flags_44;           /* 0x44: Secondary object state bitfield */
} BhCsEngineObjectEntry;

/* 0x30-byte trigger placement entry anchored at gCsData_0169. */
typedef struct BhCsEngineTriggerEntry {
    u8 obj_idx;             /* 0x00: Index into BhCsEngineObjectEntry table */
    u8 slot_01;             /* 0x01: Reserved byte */
    s16 pos_x;              /* 0x02: Room X position */
    s16 slot_04;            /* 0x04: Room Y position or reserved halfword */
    s16 pos_z;              /* 0x06: Room Z position */
    u8 direction;           /* 0x08: Trigger facing direction (BhCsEngineTriggerDir) */
    u8 data_09[0x25];       /* 0x09..0x2D: Intermediate trigger fields */
    u8 flags_2E;            /* 0x2E: Trigger active/search flags */
    u8 slot_2F;             /* 0x2F: Alignment byte */
} BhCsEngineTriggerEntry;

/* 0x18-byte building flags slice anchored at gBhState_0016 (offset +0x08 of building slot). */
typedef struct BhCsEngineBuildingFlags {
    u32 flags_00;           /* 0x00: Building state and room mode bitfield */
    u8 data_04[0x14];       /* 0x04..0x17: Remaining building slot bytes */
} BhCsEngineBuildingFlags;

/* Active player/vehicle work slice pointed to by gBhState_0019. */
typedef struct BhCsEnginePlayerVehicle {
    u8 data_00[0x1A];       /* 0x00..0x19: Transform and velocity fields */
    u8 type_id;             /* 0x1A: Vehicle/player archetype index */
    u8 slot_1B;             /* 0x1B: Reserved subtype byte */
    s16 health;             /* 0x1C: Current hit points */
} BhCsEnginePlayerVehicle;

/* 0x70-byte vehicle archetype entry anchored at gArenaWork_0101. */
typedef struct BhCsEngineVehicleType {
    u16 max_health;         /* 0x00: Maximum vehicle hit points */
    u8 data_02[0x6E];       /* 0x02..0x6F: Remaining archetype parameters */
} BhCsEngineVehicleType;

#endif /* CUTSCENE_CUTSCENE_ENGINE_HELPERS_H */
