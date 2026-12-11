#ifndef RENDER_CAMERA_AND_PROJECTION_DISPATCH_H
#define RENDER_CAMERA_AND_PROJECTION_DISPATCH_H

#include "common.h"

/* Actor/part sentinels, limits, and fixed-point math constants. */
#define BH_CAM_DISP_ACTOR_NONE            0xFFU
#define BH_CAM_DISP_PART_NONE             (-1)
#define BH_CAM_DISP_QUARTER_TURN          0x4000
#define BH_CAM_DISP_EIGHTH_TURN           0x2000
#define BH_CAM_DISP_PART_HIDE_BIT         0x8000U
#define BH_CAM_DISP_TRIG_SCALE            32768.0
#define BH_CAM_DISP_IMPULSE_SCALE         0x8000
#define BH_CAM_DISP_KNOCKBACK_MAX         0x1000
#define BH_CAM_DISP_KNOCKBACK_MIN         (-0x1000)

/* Era IDs, actor types, and subtype identifiers checked during damage and death dispatch. */
#define BH_CAM_DISP_ERA_AMERICA           1
#define BH_CAM_DISP_ERA_JAVA              2
#define BH_CAM_DISP_ERA_GREECE            4
#define BH_CAM_DISP_ERA_COMET             5

#define BH_CAM_DISP_TYPE_HUMAN            1U
#define BH_CAM_DISP_TYPE_VEHICLE_2        2U
#define BH_CAM_DISP_TYPE_3                3U
#define BH_CAM_DISP_TYPE_4                4U
#define BH_CAM_DISP_TYPE_6                6U
#define BH_CAM_DISP_TYPE_9                9U
#define BH_CAM_DISP_TYPE_A                0x0AU
#define BH_CAM_DISP_TYPE_D                0x0DU
#define BH_CAM_DISP_TYPE_E                0x0EU
#define BH_CAM_DISP_TYPE_12               0x12U
#define BH_CAM_DISP_TYPE_16               0x16U
#define BH_CAM_DISP_TYPE_19               0x19U
#define BH_CAM_DISP_TYPE_1A               0x1AU
#define BH_CAM_DISP_TYPE_1C               0x1CU
#define BH_CAM_DISP_TYPE_20               0x20U
#define BH_CAM_DISP_TYPE_26               0x26U

#define BH_CAM_DISP_SUBTYPE_1             1U
#define BH_CAM_DISP_SUBTYPE_4             4U
#define BH_CAM_DISP_SUBTYPE_B             0x0BU
#define BH_CAM_DISP_SUBTYPE_C             0x0CU
#define BH_CAM_DISP_SUBTYPE_F             0x0FU
#define BH_CAM_DISP_SUBTYPE_10            0x10U
#define BH_CAM_DISP_SUBTYPE_13            0x13U
#define BH_CAM_DISP_SUBTYPE_14            0x14U
#define BH_CAM_DISP_SUBTYPE_1D            0x1DU

/* Actor status bitflags in BhCamDispActorSlot.flags_20 and state_47. */
#define BH_CAM_DISP_FLAG_80               0x00000080U
#define BH_CAM_DISP_FLAG_ACTIVE_MASK      0x00000600U
#define BH_CAM_DISP_FLAG_EJECT_MASK       0x00000400U
#define BH_CAM_DISP_FLAG_2000             0x00002000U
#define BH_CAM_DISP_FLAG_4000             0x00004000U
#define BH_CAM_DISP_FLAG_CALL_HARV        0x00080000U
#define BH_CAM_DISP_FLAG_DEAD_INIT        0x00100000U
#define BH_CAM_DISP_FLAG_DEAD_MASK        0x00300000U
#define BH_CAM_DISP_FLAG_INVULN           0x00400000U
#define BH_CAM_DISP_FLAG_1000000          0x01000000U
#define BH_CAM_DISP_FLAG_ALLOW_KNOCKBACK  0x40000000U
#define BH_CAM_DISP_FLAG_HIT              0x80000000U

#define BH_CAM_DISP_STATE_HEAVY_KILL      0x20U

/* Archetype bitflags in BhCamDispActorType.flags_54 and player mode bits in gBhState_0210. */
#define BH_CAM_DISP_TYPE_FLAG_NO_KNOCKBACK 0x00004000U
#define BH_CAM_DISP_TYPE_FLAG_KEEP_SPEED   0x00008000U
#define BH_CAM_DISP_CHEAT_HALF_DMG         0x40U
#define BH_CAM_DISP_HALF_SCORE_MASK        0x80U
#define BH_CAM_DISP_VEH_FLAG_MOUNTED       0x1000U

/* Damage, FX, sound, and timer constants. */
#define BH_CAM_DISP_HIT_FLASH_TICKS       8U
#define BH_CAM_DISP_MIN_CLAMP_HP          0x0A
#define BH_CAM_DISP_SCORE_BASE            0x2BC
#define BH_CAM_DISP_ERA_STEP              0x46
#define BH_CAM_DISP_SMOKE_LIFE_BIAS       0x12C
#define BH_CAM_DISP_CORPSE_TIMER          0xFA0
#define BH_CAM_DISP_BITMASK_B             0x0BU
#define BH_CAM_DISP_BITMASK_C             0x0CU
#define BH_CAM_DISP_SFX_HUMAN_DEATH       0x194
#define BH_CAM_DISP_SFX_SMALL_DEATH       0x263
#define BH_CAM_DISP_SFX_LARGE_DEATH       0x274
#define BH_CAM_DISP_SEG_CODE_MAIN         1U

/* F3DEX display-list opcodes traversed by CameraAnd_068. */
#define BH_CAM_DL_OP_MTX                  1
#define BH_CAM_DL_OP_DL                   6
#define BH_CAM_DL_OP_POPMTX               (-0x43)

/* Typed function-pointer bridges for incomplete prototypes in bh_prototypes.h. */
typedef void (*BhCamDispActorDeathFn)(u8 actor_idx);
typedef s32 (*BhCamDispBitmaskTestFn)(s32 group_idx, u32 bit_idx);
typedef void *(*BhCamDispSegToVirtFn)(u32 seg_addr);

/* Union converting 32-bit guest addresses to host pointers without plain casts. */
typedef union BhCamDispAddrConv {
    uintptr_t addr;
    void *ptr;
    BhCamDispActorDeathFn death_fn;
} BhCamDispAddrConv;

/* 0x50-byte dynamic actor slot entry anchored at gBhState_0007. */
typedef struct BhCamDispActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    u8 data_08[4];              /* 0x08..0x0B: Intermediate orientation fields */
    s16 root_part_idx;          /* 0x0C: Root index in gArenaWork_0002 part table */
    s16 move_yaw;               /* 0x0E: Movement / knockback heading angle */
    s16 pitch_10;               /* 0x10: Vertical velocity / pitch offset */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[6];              /* 0x14..0x19: Target coordinates */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010 */
    u8 era_zone_1B;             /* 0x1B: Active zone/era filter index, or 0xFF if global */
    s16 health;                 /* 0x1C: Current hit points */
    s16 slot_1E;                /* 0x1E: Cooldown timer */
    u32 flags_20;               /* 0x20: Actor status and death bitmask */
    u8 subtype_24;              /* 0x24: Actor subtype or linked slot index */
    u8 parent_idx_25;           /* 0x25: Linked parent actor index */
    u8 slot_26;                 /* 0x26: Sub-state / transition index */
    u8 data_27[5];              /* 0x27..0x2B: Intermediate navigation fields */
    s16 timer_2C;               /* 0x2C: Sequence / corpse decay timer */
    u8 data_2E[9];              /* 0x2E..0x36: Intermediate actor fields */
    u8 hit_flash_timer_37;      /* 0x37: Hit flash countdown timer */
    u8 data_38[5];              /* 0x38..0x3C: Intermediate actor fields */
    s8 zone_group_3D;           /* 0x3D: Era zone group index, or -1 if none */
    u8 wave_idx_3E;             /* 0x3E: Spawn wave index in gArenaWork_0096, or 0xFF */
    u8 event_id_3F;             /* 0x3F: Event ID dispatched to GameLoop_076 */
    u8 data_40[2];              /* 0x40..0x41: Intermediate actor bytes */
    s16 knockback_x_42;         /* 0x42: Knockback X impulse accumulator */
    s16 knockback_z_44;         /* 0x44: Knockback Z impulse accumulator */
    u8 slot_46;                 /* 0x46: Reserved state byte */
    u8 state_47;                /* 0x47: Damage/death state bitflags */
    s16 slot_48;                /* 0x48: Spawned child timer/state value */
    u8 data_4A[6];              /* 0x4A..0x4F: Trailing actor fields */
} BhCamDispActorSlot;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct BhCamDispActorType {
    u32 model_seg_00;           /* 0x00: Segmented model/display-list base address */
    u8 data_04[8];              /* 0x04..0x0B: Leading archetype parameters */
    u16 debris_id_0C;           /* 0x0C: Debris / radius value (aligns with gArenaWork_0011) */
    u8 data_0E[6];              /* 0x0E..0x13: Intermediate archetype fields */
    s16 score_14;               /* 0x14: Kill score award */
    u8 data_16[0x24];           /* 0x16..0x39: Intermediate archetype fields */
    u16 mass_3A;                /* 0x3A: Knockback resistance / damage threshold */
    u8 data_3C[0x18];           /* 0x3C..0x53: Intermediate archetype fields */
    u32 flags_54;               /* 0x54: Archetype behavior capability flags */
    u8 data_58[4];              /* 0x58..0x5B: Intermediate archetype fields */
    u32 death_cb_addr_5C;       /* 0x5C: Guest address of custom death callback (or 0) */
    u8 data_60[8];              /* 0x60..0x67: Trailing archetype fields */
} BhCamDispActorType;

/* 0x14-byte level wave record anchored at gArenaWork_0096. */
typedef struct BhCamDispWaveEntry {
    u8 data_00[0x10];           /* 0x00..0x0F: Wave spawn metadata */
    u8 remaining_10;            /* 0x10: Remaining alive actors in wave */
    u8 data_11[3];              /* 0x11..0x13: Trailing wave bytes */
} BhCamDispWaveEntry;

/* 0x10-byte articulated part node anchored at gArenaWork_0002. */
typedef struct BhCamDispPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset / hide flag bit */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u8 data_06[6];              /* 0x06..0x0B: Joint orientation fields */
    s8 child_idx;               /* 0x0C: First child part index, or -1 (gArenaWork_0005) */
    s8 sibling_idx;             /* 0x0D: Next sibling part index, or -1 */
    s16 anim_active_0E;         /* 0x0E: Nonzero while keyframe animation is active (gArenaWork_0045) */
} BhCamDispPartNode;

/* 0x10-byte auxiliary part threshold entry anchored at gArenaWork_0227. */
typedef struct BhCamDispPartAux {
    s16 angle_threshold_00;     /* 0x00: Angle sign threshold for random swing */
    u8 data_02[0x0E];           /* 0x02..0x0F: Remaining auxiliary part fields */
} BhCamDispPartAux;

/* 0x10-byte part animation keyframe payload passed to WorldGrid_072. */
typedef struct BhCamDispKeyframe {
    u16 slot_00;                /* 0x00: Initial keyframe field */
    u16 slot_02;                /* 0x02: Initial keyframe field */
    s16 slot_04;                /* 0x04: Initial keyframe field */
    s16 rot_z_06;               /* 0x06: Target Z swing angle */
    s16 slot_08;                /* 0x08: Target X tilt angle */
    s16 rot_y_0A;               /* 0x0A: Target Y tilt angle */
    s16 slot_0C;                /* 0x0C: Intermediate keyframe field */
    s16 duration_0E;            /* 0x0E: Keyframe duration ticks */
} BhCamDispKeyframe;

/* 8-byte F3DEX display-list command inspected during hierarchical part traversal. */
typedef struct BhCamDispGfxCmd {
    s8 op;                      /* 0x00: Display-list command opcode */
    u8 data_01[3];              /* 0x01..0x03: Command payload bytes */
    s32 arg_04;                 /* 0x04: Command second word (segmented address) */
} BhCamDispGfxCmd;

/* Model header returned by Core_Routine_055 / Core_Routine_056. */
typedef struct BhCamDispModelHeader {
    u32 header_00;              /* 0x00: Model header word */
    s32 radius_04;              /* 0x04: Bounding / metric word returned by CameraAnd_067 */
} BhCamDispModelHeader;

/* Player state slice pointed to by gBhState_0214. */
typedef struct BhCamDispPlayerState {
    u8 data_00[0x30];           /* 0x00..0x2F: Leading player state fields */
    s32 score_30;               /* 0x30: Player score accumulator */
} BhCamDispPlayerState;

/* Player/vehicle entity slice pointed to by gBhState_0019. */
typedef struct BhCamDispPlayerVehicle {
    u8 data_00[0x20];           /* 0x00..0x1F: Transform and header bytes */
    u16 flags_20;               /* 0x20: Vehicle status flags */
} BhCamDispPlayerVehicle;

/* 0x10-byte era zone kill-count entry inside gGameData_0364 (0x200 bytes per era). */
typedef struct BhCamDispEraZoneEntry {
    u8 data_00[0x0C];           /* 0x00..0x0B: Zone coordinates and bounds */
    s16 kill_count_0C;          /* 0x0C: Enemies killed in this zone */
    u8 data_0E[2];              /* 0x0E..0x0F: Trailing zone bytes */
} BhCamDispEraZoneEntry;

typedef struct BhCamDispEraZoneTable {
    BhCamDispEraZoneEntry entries[0x20]; /* 0x000..0x1FF: 32 zones per era */
} BhCamDispEraZoneTable;

#endif /* RENDER_CAMERA_AND_PROJECTION_DISPATCH_H */
