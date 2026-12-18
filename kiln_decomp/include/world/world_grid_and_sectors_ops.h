#ifndef WORLD_WORLD_GRID_AND_SECTORS_OPS_H
#define WORLD_WORLD_GRID_AND_SECTORS_OPS_H

#include "common.h"

/* Actor, active-list, and articulated part pool capacities and sentinels. */
#define BH_WG_OPS_MAX_ACTIVE_ACTORS     0x40U
#define BH_WG_OPS_ACTOR_POOL_LIMIT      0xFFU
#define BH_WG_OPS_ACTOR_INVALID         0xFFU
#define BH_WG_OPS_PART_POOL_CAPACITY    0x78
#define BH_WG_OPS_PART_NONE             (-1)
#define BH_WG_OPS_HARVESTER_NONE        (-1)
#define BH_WG_OPS_ZONE_NONE             0xFFU
#define BH_WG_OPS_LIGHT_SLOT_NONE       (-5)
#define BH_WG_OPS_LIGHT_DEFAULT_RADIUS  (-0x3C)

/* Era IDs, debug menu flags, and actor type identifiers. */
#define BH_WG_OPS_ERA_GREECE            1
#define BH_WG_OPS_ERA_SPACE_STATION     3
#define BH_WG_OPS_GAME_SUBSTATE_2       2
#define BH_WG_OPS_DEBUG_KEY_FLAG        0x10

#define BH_WG_OPS_ACTOR_TYPE_HUMAN      1U
#define BH_WG_OPS_ACTOR_TYPE_VEHICLE    2U
#define BH_WG_OPS_ACTOR_TYPE_MIN_ENEMY  3U
#define BH_WG_OPS_ACTOR_TYPE_ERA3_A     8U
#define BH_WG_OPS_ACTOR_TYPE_ERA3_B     9U
#define BH_WG_OPS_ACTOR_TYPE_BOSS_MIN   0x18U
#define BH_WG_OPS_ACTOR_TYPE_KING_DRONE 0x19U
#define BH_WG_OPS_ACTOR_TYPE_SPECIAL_1A 0x1AU
#define BH_WG_OPS_ACTOR_TYPE_BOSS_1B    0x1BU
#define BH_WG_OPS_ACTOR_TYPE_BOSS_MAX   0x20U
#define BH_WG_OPS_ACTOR_TYPE_SPECIAL_20 0x20U
#define BH_WG_OPS_ACTOR_TYPE_EXTRA_MIN  0x21U
#define BH_WG_OPS_ACTOR_TYPE_ERA1_SKIP  0x22U

#define BH_WG_OPS_SUBTYPE_1             1U
#define BH_WG_OPS_SUBTYPE_EXEMPT_13     0x13U
#define BH_WG_OPS_SUBTYPE_1D            0x1DU

/* Actor placement and screen-wrap recovery constants in WorldGrid_027. */
#define BH_WG_OPS_WRAP_STEP             0x100
#define BH_WG_OPS_WRAP_HALF_SPAN_SCALE  18
#define BH_WG_OPS_WRAP_HALF_MUL         0.5
#define BH_WG_OPS_WRAP_MAX_RETRIES      10

/* Actor instance status flags in BhWgOpsActorSlot.flags_20. */
#define BH_WG_OPS_FLAG_HARVESTER_MASK   0x00000007U
#define BH_WG_OPS_FLAG_TARGET_OBJ       0x00000020U
#define BH_WG_OPS_FLAG_AWAY             0x00000040U
#define BH_WG_OPS_FLAG_TARGET_VEHICLE   0x00000080U
#define BH_WG_OPS_FLAG_TARGET_PT        0x00000100U
#define BH_WG_OPS_FLAG_ACTIVE_A         0x00000200U
#define BH_WG_OPS_FLAG_ACTIVE_MASK      0x00000600U
#define BH_WG_OPS_FLAG_LOCKED_1000      0x00001000U
#define BH_WG_OPS_FLAG_BIT_14           0x00004000U
#define BH_WG_OPS_FLAG_BIT_15           0x00008000U
#define BH_WG_OPS_FLAG_WALKER_ACTIVE    0x00080000U
#define BH_WG_OPS_FLAG_DEBRIS_ON_FREE   0x00100000U
#define BH_WG_OPS_FLAG_INVINCIBLE       0x00400000U
#define BH_WG_OPS_FLAG_PLAYER           0x08000000U
#define BH_WG_OPS_FLAG_DESPAWN_CHECK    0x10000000U
#define BH_WG_OPS_FLAG_FALL             0x40000000U
#define BH_WG_OPS_FLAG_BIT_31           0x80000000U

/* Vehicle status flags in BhWgOpsVehicleSlot.flags_20. */
#define BH_WG_OPS_VEH_FLAG_AIRBORNE     0x0002U
#define BH_WG_OPS_VEH_FLAG_HALF_BRIDGE  0x0004U
#define BH_WG_OPS_VEH_FLAG_UNDER_BRIDGE 0x0008U
#define BH_WG_OPS_VEH_FLAG_ON_BRIDGE    0x0800U

/* Actor archetype capability flags in BhWgOpsActorType.flags_54. */
#define BH_WG_OPS_TYPE_CHECK_OTHERS     0x0000003EU
#define BH_WG_OPS_TYPE_WOBBLE_ROT       0x00000080U
#define BH_WG_OPS_TYPE_UNIFORM_SQUASH   0x00004000U
#define BH_WG_OPS_TYPE_DYNAMIC_LIGHTS   0x02000000U

/* RSP/RDP display list, matrix, shadow, and trig constants in WorldGrid_031..035. */
#define BH_WG_OPS_MTX_STRIDE            0x40
#define BH_WG_OPS_K0_PHYS_MASK          0x1FFFFFFFU
#define BH_WG_OPS_ANGLE_QUARTER_TURN    0x4000
#define BH_WG_OPS_TRIG_SCALE_D          32768.0
#define BH_WG_OPS_WOBBLE_AMPLITUDE_D    512.0
#define BH_WG_OPS_WOBBLE_SHIFT          11
#define BH_WG_OPS_WOBBLE_PHASE_OFFSET   0x0CU
#define BH_WG_OPS_SPIN_RATE_DIV         64

#define BH_WG_OPS_PULSE_PEAK_TICKS      15
#define BH_WG_OPS_PULSE_MAX_TICKS       20
#define BH_WG_OPS_PULSE_RISE_DIV        15.0f
#define BH_WG_OPS_PULSE_FALL_DIV        5.0f
#define BH_WG_OPS_PULSE_ANGLE_STEP      0x4000
#define BH_WG_OPS_PULSE_ALPHA_MAX       128.0f
#define BH_WG_OPS_PULSE_RADIUS_MUL      10
#define BH_WG_OPS_PULSE_TYPE1A_MUL      1.5
#define BH_WG_OPS_PULSE_TEX_SLOTS       7U
#define BH_WG_OPS_PULSE_TEX_SHIFT       8

#define BH_WG_OPS_SHADOW_HEIGHT_BIAS    0x4B0
#define BH_WG_OPS_SHADOW_HEIGHT_DIV     600.0f
#define BH_WG_OPS_SHADOW_PARAM_A_F      256.0f
#define BH_WG_OPS_SHADOW_PARAM_B_F      800.0f
#define BH_WG_OPS_SHADOW_PARAM_A_DEF    0x100
#define BH_WG_OPS_SHADOW_PARAM_B_DEF    0x320

#define BH_WG_OPS_GFX_MTX_NOPUSH_LOAD   0x01000040U
#define BH_WG_OPS_GFX_MTX_PUSH_LOAD     0x01020040U
#define BH_WG_OPS_GFX_DL                0x06000000U
#define BH_WG_OPS_GFX_SETTEXTURE_ON     0xBB000001U
#define BH_WG_OPS_GFX_TEX_SCALE_HALF    0x10001000U
#define BH_WG_OPS_GFX_SETOTHERMODE_L    0xB900031DU
#define BH_WG_OPS_GFX_SETOTHERMODE_H    0xBA000E02U
#define BH_WG_OPS_GFX_POPMTX            0xBD000000U
#define BH_WG_OPS_GFX_MOVEWORD_SEG7     0xBC001C06U
#define BH_WG_OPS_GFX_RDPLOADSYNC       0xE6000000U
#define BH_WG_OPS_GFX_RDPPIPESYNC       0xE7000000U
#define BH_WG_OPS_GFX_SETTILESIZE       0xF2000000U
#define BH_WG_OPS_GFX_LOADBLOCK         0xF3000000U
#define BH_WG_OPS_GFX_SETTILE_LOAD      0xF5700000U
#define BH_WG_OPS_GFX_SETTILE_DRAW      0xF5680400U
#define BH_WG_OPS_GFX_SETPRIMCOLOR      0xFA000000U
#define BH_WG_OPS_GFX_SETCOMBINE        0xFC119623U
#define BH_WG_OPS_GFX_SETCOMBINE_RESET  0xFCFFFFFFU
#define BH_WG_OPS_GFX_SETTIMG_CI        0xFD700000U

#define BH_WG_OPS_GFX_PULSE_SETTILE_W1  0x07010040U
#define BH_WG_OPS_GFX_PULSE_LOADBLK_W1  0x0707F400U
#define BH_WG_OPS_GFX_PULSE_DRAW_W1     0x00010040U
#define BH_WG_OPS_GFX_PULSE_TILESIZE_W1 0x0003C03CU
#define BH_WG_OPS_GFX_PULSE_COMBINE_W1  0xFF2FFFFFU
#define BH_WG_OPS_GFX_PULSE_OMODE_L_W1  0x004049D8U
#define BH_WG_OPS_GFX_PULSE_PRIM_RGB    0xC8C8FF00U
#define BH_WG_OPS_GFX_PULSE_COMB_RST_W1 0xFFFE7838U
#define BH_WG_OPS_GFX_PULSE_OMODE_H_RST 0x00008000U

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhWgOpsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhWgOpsAddrConv;

/* Real signed $v0 zone-query signature for WeaponsAnd_001 (-1 when outside zones). */
typedef s32 (*BhWgOpsZoneQueryFn)(s16 pos_x, s16 pos_z, s16 *out_y);

/* 8-byte N64 RSP/RDP Gfx display list command. */
typedef struct BhWgOpsGfxCmd {
    u32 w0;                     /* 0x00: Opcode and control bits */
    u32 w1;                     /* 0x04: Payload word or segmented address */
} BhWgOpsGfxCmd;

/* 8-byte entry in the string lookup table at gBhConst_0137. */
typedef struct BhWgOpsNameEntry {
    u32 text_addr;              /* 0x00: Guest virtual address of label string */
    u32 slot_04;                /* 0x04: Trailing metadata word */
} BhWgOpsNameEntry;

/* 0x70-byte vehicle name index stride anchored at gArenaWork_0826. */
typedef struct BhWgOpsVehNameEntry {
    u32 name_idx;               /* 0x00: Index into gBhConst_0137 string table */
    u8 data_04[0x6C];           /* 0x04..0x6F: Remaining archetype bytes */
} BhWgOpsVehNameEntry;

/* 0x68-byte actor name pointer stride anchored at gArenaWork_0812. */
typedef struct BhWgOpsActorNameEntry {
    u32 name_addr;              /* 0x00: Guest virtual address of actor type name string */
    u8 data_04[0x64];           /* 0x04..0x67: Remaining archetype bytes */
} BhWgOpsActorNameEntry;

/* 0x5C-byte player/vehicle entity slot in gBhState_0011 (pointed to by gBhState_0019). */
typedef struct BhWgOpsVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 rot_x;                  /* 0x06: Pitch orientation */
    s16 rot_y;                  /* 0x08: Yaw orientation */
    s16 rot_z;                  /* 0x0A: Roll orientation */
    s16 slot_0C;                /* 0x0C: Mode / attachment slot */
    s16 move_yaw;               /* 0x0E: Movement direction angle */
    s16 pitch_10;               /* 0x10: Elevation / vertical motion */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[6];              /* 0x14..0x19: Intermediate fields */
    u8 type_id;                 /* 0x1A: Index into 0x70-byte vehicle archetype table */
    u8 slot_1B;                 /* 0x1B: Auxiliary byte */
    s16 health;                 /* 0x1C: Current hull hit points */
    u8 data_1E[2];              /* 0x1E..0x1F: Intermediate fields */
    u16 flags_20;               /* 0x20: Airborne and bridge status flags */
    u8 data_22[0x0E];           /* 0x22..0x2F: Intermediate state bytes */
    f32 vel_x;                  /* 0x30: Velocity increment X */
    f32 vel_y;                  /* 0x34: Velocity increment Y */
    f32 vel_z;                  /* 0x38: Velocity increment Z */
    u8 data_3C[0x20];           /* 0x3C..0x5B: Trailing vehicle state bytes */
} BhWgOpsVehicleSlot;

/* 0x50-byte dynamic actor slot in gBhState_0007. */
typedef struct BhWgOpsActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Heading pitch/yaw angle */
    s16 rot_y_08;               /* 0x08: Primary Y rotation */
    s16 rot_z_0A;               /* 0x0A: Primary Z rotation */
    s16 root_part_idx;          /* 0x0C: Root index in gArenaWork_0002 part pool, or -1 */
    s16 move_yaw;               /* 0x0E: Movement direction angle */
    s16 y_vel_10;               /* 0x10: Vertical velocity */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    s16 target_x_14;            /* 0x14: Target X coordinate */
    s16 target_y_16;            /* 0x16: Target Y coordinate */
    s16 target_z_18;            /* 0x18: Target Z coordinate */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010, or 0 if free */
    u8 era_zone_1B;             /* 0x1B: Active stage/era zone filter, or 0xFF */
    s16 health;                 /* 0x1C: Current hit points */
    s16 weapons_timer_1E;       /* 0x1E: Weapons counter */
    u32 flags_20;               /* 0x20: Actor status bitmask */
    u8 subtype_24;              /* 0x24: Subtype or human variant */
    u8 linked_idx_25;           /* 0x25: Linked extra/partner actor slot index */
    u8 data_26[2];              /* 0x26..0x27: Intermediate bytes */
    s8 col_tile_x_28;           /* 0x28: Last collision tile X */
    s8 col_tile_z_29;           /* 0x29: Last collision tile Z */
    s16 desired_yaw_2A;         /* 0x2A: Desired heading direction */
    s16 counter_2C;             /* 0x2C: General state counter */
    s16 home_x_2E;              /* 0x2E: Home/spawn X coordinate */
    s16 slot_30;                /* 0x30: Intermediate halfword */
    s16 home_z_32;              /* 0x32: Home/spawn Z coordinate */
    s16 coll_timer_34;          /* 0x34: Collision cooldown counter */
    u8 anim_timer_36;           /* 0x36: Animation timer byte */
    u8 hit_timer_37;            /* 0x37: Hit flash timer byte */
    s16 target_id_38;           /* 0x38: Target entity index */
    s16 wait_timer_3A;          /* 0x3A: Wait timer */
    s8 light_id_3C;             /* 0x3C: Primary dynamic light ID, or -5 */
    s8 light_id_3D;             /* 0x3D: Secondary dynamic light ID, or -5 */
    u8 wave_idx_3E;             /* 0x3E: Spawn wave index */
    u8 slot_3F;                 /* 0x3F: Auxiliary byte */
    s16 water_timer_40;         /* 0x40: Water timer */
    s16 rot_z_42;               /* 0x42: Secondary Z rotation offset */
    s16 rot_y_44;               /* 0x44: Secondary Y rotation offset */
    u8 slot_46;                 /* 0x46: Auxiliary byte */
    u8 col_flags_47;            /* 0x47: Collision flags byte */
    s16 timer_48;               /* 0x48: Subtype preset / shield pulse phase */
    s16 slot_4A;                /* 0x4A: Auxiliary halfword */
    s16 squash_4C;              /* 0x4C: Vertical squash/stretch render scale offset */
    s16 slot_4E;                /* 0x4E: Trailing halfword */
} BhWgOpsActorSlot;

/* 0x50-byte linked parameter view for King Drone / Boss extra actor slots (0x19 / 0x1B). */
typedef struct BhWgOpsBossExtraSlot {
    u8 data_00[0x10];           /* 0x00..0x0F: Leading bytes */
    s32 counter1_10;            /* 0x10: Extra parameter counter 1 */
    s32 counter2_14;            /* 0x14: Extra parameter counter 2 */
    u8 data_18[3];              /* 0x18..0x1A: Intermediate bytes */
    u8 human_id_1B;             /* 0x1B: Associated human index */
    u8 data_1C[2];              /* 0x1C..0x1D: Intermediate bytes */
    u8 hcu_id_1E;               /* 0x1E: Associated HCU index */
    u8 data_1F;                 /* 0x1F: Alignment byte */
    u32 flags_20;               /* 0x20: Extra status flags */
    u8 data_24[0x2C];           /* 0x24..0x4F: Trailing bytes */
} BhWgOpsBossExtraSlot;

/* 0x68-byte actor archetype record anchored at gArenaWork_0010. */
typedef struct BhWgOpsActorType {
    u32 dl_addr_00;             /* 0x00: Segmented display list address */
    u8 data_04[8];              /* 0x04..0x0B: Intermediate archetype fields */
    s16 col_radius_0C;          /* 0x0C: Collision / shield-pulse radius (gArenaWork_0011) */
    u8 data_0E[0x36];           /* 0x0E..0x43: Intermediate archetype fields */
    u32 part_tree_addr_44;      /* 0x44: Guest pointer to articulated part template tree */
    u8 data_48[8];              /* 0x48..0x4F: Intermediate archetype fields */
    s8 harvester_slot_50;       /* 0x50: Harvester attachment slot ID, or -1 if none */
    u8 data_51[3];              /* 0x51..0x53: Alignment bytes */
    u32 flags_54;               /* 0x54: Archetype capability bitmask (gArenaWork_0038) */
    u8 data_58[0x10];           /* 0x58..0x67: Trailing archetype fields */
} BhWgOpsActorType;

/* 0x10-byte articulated part node in gArenaWork_0002 and part template trees. */
typedef struct BhWgOpsPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    s16 rot_x;                  /* 0x06: Local X rotation */
    s16 rot_y;                  /* 0x08: Local Y rotation */
    s16 rot_z;                  /* 0x0A: Local Z rotation */
    s8 child_idx;               /* 0x0C: First child part index/offset, or -1 */
    s8 sibling_idx;             /* 0x0D: Next sibling part index/offset, or -1 */
    s16 anim_active_0E;         /* 0x0E: Active animation flag */
} BhWgOpsPartNode;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_OPS_H */
