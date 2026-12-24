#ifndef WORLD_WORLD_GRID_AND_SECTORS_STATE_H
#define WORLD_WORLD_GRID_AND_SECTORS_STATE_H

#include "common.h"

/* Actor pool limits, masks, and entity mode sentinels. */
#define BH_WGS_ACTOR_POOL_LIMIT           0xFF
#define BH_WGS_ACTOR_RESET_END_IDX        0xFE
#define BH_WGS_BYTE_MASK                  0xFFU
#define BH_WGS_HALFWORD_MASK              0xFFFF
#define BH_WGS_PHYS_ADDR_MASK             0x1FFFFFFFU
#define BH_WGS_MTX_SIZE_BYTES             0x40
#define BH_WGS_MAX_COLLISION_RECURSION    9
#define BH_WGS_VEHICLE_MODE_TAG           (-2)
#define BH_WGS_ZONE_ANY                   0xFFU
#define BH_WGS_SURFACE_NONE               0xFFU
#define BH_WGS_SLOT_NONE                  (-1)

/* Fixed-point angles, coordinate scales, and trigonometry constants. */
#define BH_WGS_QUARTER_TURN               0x4000
#define BH_WGS_HALF_TURN                  0x8000
#define BH_WGS_RETREAT_OFFSET             0x4800
#define BH_WGS_AVOID_OFFSET               0x800
#define BH_WGS_TURN_TIME_BIAS             0x1E
#define BH_WGS_POS_WORLD_SCALE            4.0f
#define BH_WGS_TRIG_SCALE                 32768.0
#define BH_WGS_WOBBLE_AMPLITUDE           32.0
#define BH_WGS_WOBBLE_ANGLE_SHIFT         13
#define BH_WGS_BOB_AMPLITUDE              4.0
#define BH_WGS_BOB_SCALE_Y                0.25
#define BH_WGS_BOB_ANGLE_SHIFT            10
#define BH_WGS_BOB_DEFAULT_AMP            4.0f
#define BH_WGS_BOB_EXTRA_BASE_RADIUS      0x64
#define BH_WGS_BOB_EXTRA_RADIUS_DIV       50.0
#define BH_WGS_KNOCKBACK_DAMPING          0.95
#define BH_WGS_WOBBLE_DEATH_SCALE         (-0x30)
#define BH_WGS_WOBBLE_TIMER_MULT          8
#define BH_WGS_PHASE20_SCALE_HALF         0.5
#define BH_WGS_AIR_MASS_BLAST_SCALE       1.5

/* Gameplay era, substate, and pause/render mode constants. */
#define BH_WGS_ERA_GREECE                 1
#define BH_WGS_ERA_JAVA                   2
#define BH_WGS_ERA_SPACE_STATION          3
#define BH_WGS_SUBSTATE_CUTSCENE          2U
#define BH_WGS_GAME_MODE_PAUSE            2
#define BH_WGS_GAME_MODE_INTERIOR         3
#define BH_WGS_GAME_MODE_PLAY_ALT         11
#define BH_WGS_ARENA_STATE_6              6
#define BH_WGS_HARVESTER_MIN_TICKS        0x33
#define BH_WGS_CULL_VIEW_RANGE            0x900
#define BH_WGS_CULL_OFFSCREEN_RANGE       0xA00
#define BH_WGS_FALL_GRAVITY_LAND          0x70
#define BH_WGS_FALL_GRAVITY_WATER         0x20
#define BH_WGS_FALL_ROLL_CAP              0x3E80
#define BH_WGS_FALL_ROLL_STEP             0x3E8
#define BH_WGS_WATER_SUBMERGE_OFFSET      0x1E
#define BH_WGS_UNDERWATER_DROP_OFFSET     0x64
#define BH_WGS_GROUND_SNAP_MARGIN         0x32
#define BH_WGS_PLAYER_RAM_TIMER_INIT      0x14
#define BH_WGS_RAM_DAMAGE_DIVISOR         6400
#define BH_WGS_VEH_SURFACE_CHECK_MASK     0x1000U
#define BH_WGS_DEATH_EXPLODE_THRESHOLD_HI 0x96
#define BH_WGS_DEATH_EXPLODE_THRESHOLD_LO 0x64
#define BH_WGS_FLY_DIST_SQ_CUTSCENE       0x27101
#define BH_WGS_FLY_DIST_SQ_NORMAL         0x49DA5
#define BH_WGS_FLY_DAMAGE_CUTSCENE        0x3E8
#define BH_WGS_FLY_DAMAGE_NORMAL          0x50
#define BH_WGS_FLY_DAMAGE_RADIUS          0x100
#define BH_WGS_BOSS_CHECK_INTERVAL_MASK   0xF
#define BH_WGS_COLLISION_PUSH_STEP        (-8)
#define BH_WGS_HARVESTER_ATTACH_ANGLE     (-0x63C0)
#define BH_WGS_ARENA_HIT_FLAG_467         0x1000

/* Actor and archetype type identifiers. */
#define BH_WGS_ACTOR_TYPE_SOLDIER         1U
#define BH_WGS_ACTOR_TYPE_ENERGY_ORB      2U
#define BH_WGS_ACTOR_TYPE_MIN_ROTATING    3
#define BH_WGS_ACTOR_TYPE_EXEMPT_D        0x0DU
#define BH_WGS_ACTOR_TYPE_PAIR_GUARD_9    9U
#define BH_WGS_ACTOR_TYPE_HARVESTER_12    0x12U
#define BH_WGS_ACTOR_TYPE_SPECIAL_16      0x16U
#define BH_WGS_ACTOR_TYPE_LARGE_1A        0x1AU
#define BH_WGS_ACTOR_TYPE_BOSS_MIN        0x1B
#define BH_WGS_ACTOR_TYPE_BOSS_MAX        0x20
#define BH_WGS_ACTOR_TYPE_PHASE_20        0x20U
#define BH_WGS_ACTOR_SUBTYPE_1            1U
#define BH_WGS_ACTOR_SUBTYPE_3            3U
#define BH_WGS_ACTOR_SUBTYPE_4            4U
#define BH_WGS_ACTOR_SUBTYPE_B            0x0BU
#define BH_WGS_ACTOR_SUBTYPE_C            0x0CU
#define BH_WGS_ACTOR_SUBTYPE_10           0x10U
#define BH_WGS_ACTOR_SUBTYPE_13           0x13U
#define BH_WGS_ACTOR_SUBTYPE_14           0x14U
#define BH_WGS_ACTOR_SUBTYPE_1D           0x1DU

/* Soldier LOD distances, animation frames, and gun-draw cycle limits. */
#define BH_WGS_LOD_DIST_0                 550.0f
#define BH_WGS_LOD_DIST_1                 900.0f
#define BH_WGS_LOD_DIST_2                 1300.0f
#define BH_WGS_LOD_DL_ROW_LEN             65
#define BH_WGS_ANIM_FRAME_DEFAULT         0x40
#define BH_WGS_ANIM_GUN_DRAW_LIMIT        0x20U
#define BH_WGS_ANIM_GUN_DRAW_RESET        0x10U
#define BH_WGS_TEX_VARIANT_COUNT          5
#define BH_WGS_WOBBLE_TEX_FRAMES          7U

/* Actor instance flags (BhWgActorSlot.flags_20) and status bits (status_47). */
#define BH_WGS_ACTOR_FLAG_HARVESTER_ID    0x00000007U
#define BH_WGS_ACTOR_FLAG_NO_GROUND_ALIGN 0x00000010U
#define BH_WGS_ACTOR_FLAG_SHOOT_READY     0x00000020U
#define BH_WGS_ACTOR_FLAG_AVOID_MASK      0x000001A0U
#define BH_WGS_ACTOR_FLAG_SLEEPING        0x00000200U
#define BH_WGS_ACTOR_FLAG_ACTIVE_PAIR     0x00000600U
#define BH_WGS_ACTOR_FLAG_DYING_1         0x00004000U
#define BH_WGS_ACTOR_FLAG_ARMED           0x00008000U
#define BH_WGS_ACTOR_FLAG_WALKER_ACTIVE   0x00080000U
#define BH_WGS_ACTOR_FLAG_EXPLODING       0x00100000U
#define BH_WGS_ACTOR_FLAG_FLYING_CHASE    0x01000000U
#define BH_WGS_ACTOR_FLAG_GROUND_SNAP     0x02000000U
#define BH_WGS_ACTOR_FLAG_NO_PLAYER_COL   0x08000000U
#define BH_WGS_ACTOR_FLAG_VISIBLE         0x10000000U
#define BH_WGS_ACTOR_FLAG_FALL_SETTLE     0x20000000U
#define BH_WGS_ACTOR_FLAG_AIRBORNE        0x40000000U
#define BH_WGS_ACTOR_FLAG_REBOUND_MASK    0x40100000U
#define BH_WGS_ACTOR_FLAG_NO_SHADOW_LOCK  0x40040000U
#define BH_WGS_ACTOR_FLAG_DAMAGE_FLASH    0x80000000U

#define BH_WGS_STATUS_CARRIED             0x01U
#define BH_WGS_STATUS_TURN_PENDING        0x02U
#define BH_WGS_STATUS_STEP_BLOCKED        0x04U
#define BH_WGS_STATUS_HIT_PLAYER          0x08U
#define BH_WGS_STATUS_COL_DISABLED        0x80U

/* Actor archetype capability flags (BhWgActorType.flags_54) and shape flags (shape_flags_16). */
#define BH_WGS_TYPE_FLAG_FLYER            0x00000001U
#define BH_WGS_TYPE_FLAG_ACTOR_COL        0x00000004U
#define BH_WGS_TYPE_FLAG_VEHICLE_COL      0x00000008U
#define BH_WGS_TYPE_FLAG_OBJ_COL          0x00000010U
#define BH_WGS_TYPE_FLAG_TERRAIN_WALL     0x00000020U
#define BH_WGS_TYPE_FLAG_DROP_CLAMP       0x00000040U
#define BH_WGS_TYPE_FLAG_WATER_SURFACE    0x00000080U
#define BH_WGS_TYPE_FLAG_HARVESTER_GRAV   0x00000800U
#define BH_WGS_TYPE_FLAG_DYING_MASK_UNUSED 0x00004000U
#define BH_WGS_TYPE_FLAG_ROLL_FALL        0x00008000U
#define BH_WGS_TYPE_FLAG_ZBUFFER          0x00010000U
#define BH_WGS_TYPE_FLAG_NO_BOB           0x00020000U
#define BH_WGS_TYPE_FLAG_HAS_TIMER_FX     0x00040000U
#define BH_WGS_TYPE_FLAG_LOOKAT_REFLECT   0x00200000U
#define BH_WGS_TYPE_FLAG_KEEP_FALL_VEL    0x04000000U
#define BH_WGS_TYPE_FLAG_ALWAYS_ACTIVE    0x08000000U
#define BH_WGS_TYPE_FLAG_WATER_EXEMPT     0x10000080U
#define BH_WGS_TYPE_FLAG_SPECIAL_COLLIDE  0x000000C1U
#define BH_WGS_TYPE_FLAG_WATER_LOCK_PAIR  0x80000001U

#define BH_WGS_SHAPE_MODE_MASK            0x0FU
#define BH_WGS_SHAPE_MODE_ALT_DIST        1U
#define BH_WGS_SHAPE_CENTERED_Y           0x10U

/* F3DEX RSP/RDP display list commands emitted by WorldGrid_037. */
#define BH_WGS_GFX_MTX_NOPUSH             0x01020040U
#define BH_WGS_GFX_MTX_PUSH               0x01040040U
#define BH_WGS_GFX_MOVEMEM_LOOKAT_X       0x03840010U
#define BH_WGS_GFX_MOVEMEM_LOOKAT_Y       0x03820010U
#define BH_WGS_GFX_MOVEMEM_LIGHT_1        0x03860010U
#define BH_WGS_GFX_MOVEMEM_LIGHT_2        0x03880010U
#define BH_WGS_GFX_DL                     0x06000000U
#define BH_WGS_GFX_CLR_GEOM_MODE          0xB6000000U
#define BH_WGS_GFX_SET_GEOM_MODE          0xB7000000U
#define BH_WGS_GFX_SET_OTHERMODE_L        0xB900031DU
#define BH_WGS_GFX_SET_OTHERMODE_H        0xBA000E02U
#define BH_WGS_GFX_TEXTURE                0xBB000000U
#define BH_WGS_GFX_PRIM_COLOR_0           0xBC00000AU
#define BH_WGS_GFX_PRIM_COLOR_1           0xBC00040AU
#define BH_WGS_GFX_ENV_COLOR_0            0xBC00200AU
#define BH_WGS_GFX_ENV_COLOR_1            0xBC00240AU
#define BH_WGS_GFX_NUM_LIGHTS_1           0xBC000002U
#define BH_WGS_GFX_POP_MTX                0xBD000000U
#define BH_WGS_GFX_RDPLOADSYNC            0xE6000000U
#define BH_WGS_GFX_RDPPIPESYNC            0xE7000000U
#define BH_WGS_GFX_RDPTILESYNC            0xE8000000U
#define BH_WGS_GFX_SETTILESIZE            0xF2000000U
#define BH_WGS_GFX_LOADBLOCK              0xF3000000U
#define BH_WGS_GFX_SETTILE_LOAD           0xF5080040U
#define BH_WGS_GFX_SETTILE_DRAW           0xF5080000U
#define BH_WGS_GFX_SETTILE_ALPHA_LOAD     0xF5100840U
#define BH_WGS_GFX_SETTILE_ALPHA_DRAW     0xF5100800U
#define BH_WGS_GFX_SETCOMBINE_HI          0xFCFFFFFFU
#define BH_WGS_GFX_SETTIMG_CI8_16         0xFD08000FU
#define BH_WGS_GFX_SETTIMG_IA_16          0xFD70000FU

#define BH_WGS_GEOM_LIGHTING              0x00002000U
#define BH_WGS_GEOM_ZBUFFER               0x00020000U
#define BH_WGS_OTHERMODE_H_INIT           0x00008000U
#define BH_WGS_OTHERMODE_L_OPAQUE         0xC8112078U
#define BH_WGS_OTHERMODE_L_XLU            0x005049D8U
#define BH_WGS_COMBINE_LO_STD             0xFFFE7838U
#define BH_WGS_TEXTURE_SCALE_HALF         0x80008000U
#define BH_WGS_NUM_LIGHTS_VAL             0x80000040U
#define BH_WGS_TILE_0_DESC                0x07010040U
#define BH_WGS_TILE_1_DESC                0x01010040U
#define BH_WGS_TILE_2_DESC                0x02010040U
#define BH_WGS_LOADBLOCK_16X16            0x071FF200U
#define BH_WGS_TILESIZE_TILE1             0x0103C03CU
#define BH_WGS_TILESIZE_TILE2             0x0203C03CU

#define BH_WGS_COLOR_WHITE                0xFFFFFFFFU
#define BH_WGS_COLOR_GREY_REFLECT         0x808080FFU
#define BH_WGS_COLOR_FLASH_ENV            0x7F7F7FFFU
#define BH_WGS_COLOR_PHASE20_PRIM         0xE50020FFU
#define BH_WGS_COLOR_PHASE20_ENV          0x7F0010FFU
#define BH_WGS_COLOR_ENERGY_PRIM          0x80E580FFU
#define BH_WGS_COLOR_ENERGY_ENV           0x407F40FFU

/* Typed function-pointer signatures for indirect archetype callbacks and ABI adapters. */
typedef void (*BhWgActorAiFn)(s32 actor_idx);
typedef void (*BhWgActorHitFn)(s32 actor_idx, s32 damage, s32 hit_kind);

/* Union converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhWgAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    BhWgActorAiFn ai_fn;
    BhWgActorHitFn hit_fn;
} BhWgAddrConv;

/* Union adapting mismatched bh_sdk.h / bh_prototypes.h function signatures without casts. */
typedef union BhWgFnBridge {
    void (*sdk_rotate_rpy_fn)(void *, f32, f32, f32);
    void (*lookat_reflect_fn)(
        void *mtx,
        void *lookat,
        f32 eye_x,
        f32 eye_y,
        f32 eye_z,
        f32 at_x,
        f32 at_y,
        f32 at_z,
        f32 up_x,
        f32 up_y,
        f32 up_z
    );
    void (*wg056_proto_fn)(s32 p0, s16 *p1);
    void (*wg056_u8_fn)(u8 actor_idx);
} BhWgFnBridge;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhWgGfxCmd {
    u32 word0;                  /* 0x00: Upper display list command word */
    u32 word1;                  /* 0x04: Lower command word, address, or color */
} BhWgGfxCmd;

/* 0x12-byte unused LOD scale preset copied from gGameData_0047 in WorldGrid_037. */
typedef struct BhWgLodPreset {
    Vec3s lod_0;                /* 0x00..0x05: Near LOD scale vector */
    Vec3s lod_1;                /* 0x06..0x0B: Mid LOD scale vector */
    Vec3s lod_2;                /* 0x0C..0x11: Far LOD scale vector */
} BhWgLodPreset;

/* 0x20-byte LookAt pair buffer entry in gArenaWork_0224. */
typedef struct BhWgLookAt {
    u8 light_x[0x10];           /* 0x00..0x0F: LookAt X direction light */
    u8 light_y[0x10];           /* 0x10..0x1F: LookAt Y direction light */
} BhWgLookAt;

/* 0x104-byte row of 65 soldier display list addresses per LOD tier in gGameData_0039. */
typedef struct BhWgActorLodDlRow {
    u32 dls[BH_WGS_LOD_DL_ROW_LEN];
} BhWgActorLodDlRow;

/* 0x10-byte articulated part node in gArenaWork_0002. */
typedef struct BhWgPartNode {
    s16 pos_x;                  /* 0x00: Local X offset */
    s16 pos_y;                  /* 0x02: Local Y offset */
    s16 pos_z;                  /* 0x04: Local Z offset */
    u8 data_06[0x0A];           /* 0x06..0x0F: Rotation and hierarchy bytes */
} BhWgPartNode;

/* Leading world position of the player/camera state struct pointed to by gBhState_0214. */
typedef struct BhWgPlayerCamState {
    f32 pos_x;                  /* 0x00: Smoothed camera/player X coordinate */
    f32 pos_y;                  /* 0x04: Smoothed camera/player Y coordinate */
    f32 pos_z;                  /* 0x08: Smoothed camera/player Z coordinate */
} BhWgPlayerCamState;

/* Common leading fields shared by actor (0x50) and vehicle (0x5C) entity records. */
typedef struct BhWgEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing yaw angle */
    s16 roll_08;                /* 0x08: Roll angle */
    s16 tilt_0A;                /* 0x0A: Tilt angle */
    s8 slot_0C;                 /* 0x0C: High byte of part index or vehicle tag */
    s8 mode_tag_0D;             /* 0x0D: -2 for vehicle slots, else actor slot */
    s16 move_yaw;               /* 0x0E: Movement yaw angle */
    s16 pitch_10;               /* 0x10: Vertical velocity / pitch offset */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    u8 data_14[6];              /* 0x14..0x19: Target and ground alignment fields */
    u8 type_id;                 /* 0x1A: Actor or vehicle archetype ID */
    u8 era_zone_1B;             /* 0x1B: Active zone filter index */
    s16 health;                 /* 0x1C: Current hit points */
    s16 slot_1E;                /* 0x1E: Cooldown timer */
    u32 flags_20;               /* 0x20: Entity state and status flags */
} BhWgEntity;

/* 0x50-byte dynamic actor slot in gBhState_0007..gBhState_0443. */
typedef struct WorldGridAndBhWgActorSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 heading_yaw;            /* 0x06: Facing heading angle */
    s16 roll_08;                /* 0x08: Roll / lean angle */
    s16 tilt_0A;                /* 0x0A: Tilt angle */
    s16 root_part_idx;          /* 0x0C: Root index in gArenaWork_0002 part pool */
    s16 move_yaw;               /* 0x0E: Movement heading angle */
    s16 pitch_10;               /* 0x10: Vertical velocity / pitch */
    s16 speed_fixed;            /* 0x12: Signed forward speed */
    s16 slot_14;                /* 0x14: Target X / auxiliary word */
    s16 ground_y_16;            /* 0x16: Cached terrain contact Y */
    s16 slot_18;                /* 0x18: Target Z / auxiliary word */
    u8 type_id;                 /* 0x1A: Archetype index into gArenaWork_0010 */
    u8 era_zone_1B;             /* 0x1B: Active zone filter, or 0xFF if always active */
    s16 health;                 /* 0x1C: Current hit points */
    s16 slot_1E;                /* 0x1E: Cooldown / aux halfword */
    u32 flags_20;               /* 0x20: Actor runtime flags */
    u8 subtype_24;              /* 0x24: Subtype / soldier variant selector */
    u8 linked_idx_25;           /* 0x25: Linked parent/partner actor index */
    u8 anim_phase_26;           /* 0x26: Animation or phase counter */
    u8 data_27[3];              /* 0x27..0x29: Auxiliary state bytes */
    s16 target_yaw_2A;          /* 0x2A: Desired steering yaw */
    s16 state_timer_2C;         /* 0x2C: Sequence / explode countdown timer */
    s16 prev_x_2E;              /* 0x2E: Previous frame X coordinate */
    s16 prev_y_30;              /* 0x30: Previous frame Y coordinate */
    s16 prev_z_32;              /* 0x32: Previous frame Z coordinate */
    s16 turn_timer_34;          /* 0x34: Avoidance turn cooldown timer */
    u8 gun_anim_36;             /* 0x36: Soldier gun-draw animation tick */
    u8 hit_flash_37;            /* 0x37: Hit flash timer */
    u8 data_38[0x0A];           /* 0x38..0x41: Auxiliary navigation fields */
    s16 knockback_x_42;         /* 0x42: Decaying X knockback velocity */
    s16 knockback_z_44;         /* 0x44: Decaying Z knockback velocity */
    u8 slot_46;                 /* 0x46: Auxiliary byte */
    u8 status_47;               /* 0x47: Contact / carry / collision status bits */
    s16 timer_48;               /* 0x48: Harvester / player impact flash timer */
    s16 slot_4A;                /* 0x4A: Trailing auxiliary halfword */
    s16 bob_offset_4C;          /* 0x4C: Sinusoidal vertical bob offset */
    s16 slot_4E;                /* 0x4E: Trailing auxiliary halfword */
} WorldGridAndBhWgActorSlot;

/* Shared leading collision-shape prefix (0x3A bytes) of actor and vehicle archetypes. */
typedef struct BhWgColliderProps {
    u8 data_00[8];              /* 0x00..0x07: Leading archetype fields */
    s32 col_group_08;           /* 0x08: Saved collision group word */
    s16 radius_0C;              /* 0x0C: Horizontal bounding radius */
    u8 data_0E[8];              /* 0x0E..0x15: Intermediate archetype fields */
    u8 shape_flags_16;          /* 0x16: Low nibble = dist check mode, 0x10 = centered Y */
    u8 data_17[0x21];           /* 0x17..0x37: Intermediate archetype fields */
    s16 height_38;              /* 0x38: Vertical bounding height */
    s16 slot_3A;                /* 0x3A: Alignment halfword */
} BhWgColliderProps;

/* 0x68-byte actor archetype descriptor anchored at gArenaWork_0010. */
typedef struct BhWgActorType {
    u8 data_00[8];              /* 0x00..0x07: Leading archetype fields */
    s32 col_group_08;           /* 0x08: Collision group word */
    s16 radius_0C;              /* 0x0C: Horizontal bounding radius */
    u8 data_0E[8];              /* 0x0E..0x15: Intermediate archetype fields */
    u8 shape_flags_16;          /* 0x16: Collision shape mode bits */
    u8 slot_17;                 /* 0x17: Alignment byte */
    u32 name_ptr_18;            /* 0x18: Guest debug string pointer */
    u8 data_1C[0x1C];           /* 0x1C..0x37: Intermediate archetype fields */
    s16 height_38;              /* 0x38: Vertical bounding height */
    u8 data_3A[6];              /* 0x3A..0x3F: Intermediate archetype fields */
    s16 air_speed_40;           /* 0x40: Airborne chase forward speed */
    s16 turn_rate_42;           /* 0x42: Angular turn speed divisor */
    u32 slot_44;                /* 0x44: Part template pointer */
    u32 ai_fn_48;               /* 0x48: Guest pointer to active per-frame AI callback */
    u32 ai_fn_4C;               /* 0x4C: Guest pointer to throttled sector AI callback */
    u8 data_50[2];              /* 0x50..0x51: Harvester attachment metadata */
    u8 ram_damage_52;           /* 0x52: Wall/prop ramming damage multiplier */
    u8 slot_53;                 /* 0x53: Alignment byte */
    u32 flags_54;               /* 0x54: Archetype capability and collision bitmask */
    s16 ground_offset_58;       /* 0x58: Vertical ground clearance offset */
    u8 data_5A[2];              /* 0x5A..0x5B: Intermediate archetype fields */
    u32 hit_fn_5C;              /* 0x5C: Guest pointer to exploding/impact callback */
    u8 data_60[8];              /* 0x60..0x67: Trailing archetype fields */
} BhWgActorType;

/* 0x70-byte vehicle archetype descriptor anchored at gArenaWork_0017. */
typedef struct BhWgVehicleType {
    u8 data_00[8];              /* 0x00..0x07: Leading archetype fields */
    s32 col_group_08;           /* 0x08: Collision group word */
    s16 radius_0C;              /* 0x0C: Horizontal bounding radius */
    u8 data_0E[8];              /* 0x0E..0x15: Intermediate archetype fields */
    u8 shape_flags_16;          /* 0x16: Collision shape mode bits */
    u8 data_17[0x21];           /* 0x17..0x37: Intermediate archetype fields */
    s16 height_38;              /* 0x38: Vertical bounding height */
    u8 data_3A[0x36];           /* 0x3A..0x6F: Trailing archetype fields */
} BhWgVehicleType;

/* 0x5C-byte dynamic vehicle slot anchored at gBhState_0011. */
typedef struct BhWgVehicleSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 data_06[7];              /* 0x06..0x0C: Orientation and status bytes */
    s8 mode_tag_0D;             /* 0x0D: Vehicle mode tag (-2) */
    u8 data_0E[0x0C];           /* 0x0E..0x19: Velocity and orientation fields */
    u8 type_id;                 /* 0x1A: Vehicle archetype index into gArenaWork_0017 */
    u8 data_1B[0x41];           /* 0x1B..0x5B: Remaining vehicle runtime state */
} BhWgVehicleSlot;

#endif /* WORLD_WORLD_GRID_AND_SECTORS_STATE_H */
