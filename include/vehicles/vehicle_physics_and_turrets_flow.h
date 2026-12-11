#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_FLOW_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_FLOW_H

#include "common.h"
#include "types/bh_structs.h"

/* Building pool capacities, sentinels, and search limits. */
#define BH_VPF_BUILDING_CAP             0xFF
#define BH_VPF_BLD_SORT_LAST            0xFE
#define BH_VPF_BLD_TYPE_COUNT           0x20
#define BH_VPF_BLD_TYPE_EMPTY           0x1FU
#define BH_VPF_ATTACH_COUNT             0x20
#define BH_VPF_ANCHOR_COUNT             0x6E
#define BH_VPF_RECENT_TAG_COUNT         8
#define BH_VPF_RING_BUF_LEN             0x10
#define BH_VPF_SEARCH_CAND_MAX          8
#define BH_VPF_NONE_U8                  0xFFU
#define BH_VPF_NONE_S16                 (-1)
#define BH_VPF_NONE_S32                 (-1)

/* Building instance flags (BhVpfBuilding.flags) and state bytes. */
#define BH_VPF_BLD_FLAG_SWAP_EXTENTS    0x00000001U
#define BH_VPF_BLD_FLAG_ROT_MASK        0x00000003U
#define BH_VPF_BLD_FLAG_ACTIVE          0x00001000U
#define BH_VPF_BLD_FLAG_DESTROYED       0x00004000U
#define BH_VPF_BLD_FLAG_CRITICAL        0x00010000U
#define BH_VPF_BLD_FLAG_DAMAGED_FX      0x00020000U
#define BH_VPF_BLD_FLAG_BURN_TICK       0x00200000U
#define BH_VPF_BLD_FLAG_INDESTRUCTIBLE  0x01000000U
#define BH_VPF_BLD_FLAG_PENDING_REVEAL  0x08000000U
#define BH_VPF_BLD_FLAG_REVEAL_SUPPRESS 0x10000000U
#define BH_VPF_BLD_FLAG_SHIFT           12U

#define BH_VPF_BTYPE_FLAG_RENDERED      0x10U
#define BH_VPF_PART_STATE_HIDDEN        0xFFU
#define BH_VPF_PART_STATE_ALT_TEX       0xF0U
#define BH_VPF_BLD_ACTION_NONE          0xFFU
#define BH_VPF_BLD_ACTION_SPECIAL_A     0x0AU
#define BH_VPF_BLD_ACTION_A_Y           0x11

/* Building attachment flags (BhVpfPartArchetype.flags) and hitbox kinds. */
#define BH_VPF_PART_FLAG_HALF_X_POS     0x0001
#define BH_VPF_PART_FLAG_PAIRED         0x0002
#define BH_VPF_PART_FLAG_HAS_FLAP       0x0004
#define BH_VPF_PART_FLAG_FULL_X_NEG     0x0008
#define BH_VPF_PART_FLAG_FLIP_YAW       0x0010
#define BH_VPF_PART_FLAG_CB_ALT         0x0020
#define BH_VPF_PART_FLAG_HALF_X_NEG     0x0040
#define BH_VPF_PART_FLAG_HITBOX_KIND_B  0x0080
#define BH_VPF_PART_HITBOX_KIND_A       0x0AU
#define BH_VPF_PART_HITBOX_KIND_B       0x0BU
#define BH_VPF_PART_SUBTYPE_FLIP        4U
#define BH_VPF_PART_SLIDE_TAG_MASK      0x80

/* Era identifiers, world bitmask indices, and cutscene/game modes. */
typedef enum BhVpfEraId {
    BH_VPF_ERA_1 = 1,
    BH_VPF_ERA_2 = 2,
    BH_VPF_ERA_3 = 3,
    BH_VPF_ERA_4 = 4,
    BH_VPF_ERA_5 = 5
} BhVpfEraId;

/* Building sub-part animation modes in BhVpfPartArchetype.anim_mode. */
typedef enum BhVpfPartAnimMode {
    BH_VPF_ANIM_YAW_NEG    = 1,
    BH_VPF_ANIM_SLIDE_NEG  = 2,
    BH_VPF_ANIM_TILT_LIFT  = 3,
    BH_VPF_ANIM_ROLL_9304  = 4,
    BH_VPF_ANIM_DOOR_SWING = 5,
    BH_VPF_ANIM_YAW_POS    = 6,
    BH_VPF_ANIM_SLIDE_POS  = 7
} BhVpfPartAnimMode;

/* 90-degree building placement rotation quadrants (flags & 3). */
typedef enum BhVpfRotQuadrant {
    BH_VPF_ROT_0 = 0,
    BH_VPF_ROT_1 = 1,
    BH_VPF_ROT_2 = 2,
    BH_VPF_ROT_3 = 3
} BhVpfRotQuadrant;

#define BH_VPF_SUBSTATE_CAM_3           3
#define BH_VPF_SUBSTATE_CAM_B           0x0B
#define BH_VPF_GAME_MODE_TIME_TRIAL     2U
#define BH_VPF_ARENA_FLAG_UNLOCK_ALL    0x00800000
#define BH_VPF_UNLOCK_FIND_ARG_A        (-0x10)
#define BH_VPF_UNLOCK_FIND_ARG_B        0x4D
#define BH_VPF_CAM_CULL_MARGIN          0x0900
#define BH_VPF_CAM_PRELOAD_Z            0x04B0
#define BH_VPF_HALFWORD_MIN             (-0x8000)
#define BH_VPF_HALFWORD_MASK            0xFFFF
#define BH_VPF_BITMASK_SKIP_RADAR       0x2AU
#define BH_VPF_BITMASK_BRIDGE_READY_A   0x1AU
#define BH_VPF_BITMASK_BRIDGE_READY_B   0x19U
#define BH_VPF_BITMASK_BRIDGE_DONE      0x17U
#define BH_VPF_BITMASK_DOOR_13          0x13U
#define BH_VPF_BITMASK_BOSS_ACTIVE      0x02U
#define BH_VPF_ERA_OP_BRIDGE            0x16
#define BH_VPF_RADAR_ANGLE_90           0x0400

/* Twin turret boss constants (VehiclePhysics_146). */
#define BH_VPF_BOSS_X_MIN               0x5701
#define BH_VPF_BOSS_X_MAX               0x6000
#define BH_VPF_BOSS_Z_MIN               0x5001
#define BH_VPF_BOSS_Z_MAX               0x5B00
#define BH_VPF_BOSS_Z_AIM_CLAMP         0x51A4
#define BH_VPF_BOSS_BLD_TYPE_A          0x5B
#define BH_VPF_BOSS_BLD_TYPE_B          0x5C
#define BH_VPF_TURRET_PAIR_COUNT        2
#define BH_VPF_TURRET_TYPE_12           0x12U
#define BH_VPF_TURRET_OFF_X_LEFT        0x011B
#define BH_VPF_TURRET_OFF_X_RIGHT       (-0x011F)
#define BH_VPF_TURRET_OFF_Y             0x01A8
#define BH_VPF_TURRET_OFF_Z             (-0x01D3)
#define BH_VPF_TURRET_PITCH_INIT        (-0x4000)
#define BH_VPF_TURRET_FLAG_ACTIVE       0x8000U
#define BH_VPF_TURRET_FLAG_CLEAR_BIT0   0xFFFEU
#define BH_VPF_TURRET_STATE_LOW_MASK    0xC0U
#define BH_VPF_TURRET_STATE_LOW_FILL    0x3FU
#define BH_VPF_TURRET_AIM_OFF_LEFT      0x32
#define BH_VPF_TURRET_AIM_OFF_RIGHT     (-0x32)
#define BH_VPF_TURRET_AIM_SPREAD_MASK   0x7F
#define BH_VPF_TURRET_AIM_SPREAD_BIAS   0x3F
#define BH_VPF_TURRET_TIMER_MASK        0x3F
#define BH_VPF_TURRET_TIMER_BIAS        0x3C
#define BH_VPF_TURRET_BURST_MASK        0x1F
#define BH_VPF_TURRET_BURST_BIAS        0x10
#define BH_VPF_TURRET_MOD_MASK          0x03
#define BH_VPF_TURRET_MOD_BIAS          0x09

/* Building collapse, explosion, smoke, and wave parameters. */
#define BH_VPF_TRIG_SCALE               32768.0
#define BH_VPF_ANGLE_180                0x8000
#define BH_VPF_ANGLE_FULL               0x10000
#define BH_VPF_DOOR_OPEN_STEP           0.05f
#define BH_VPF_DOOR_YAW_SCALE           20000.0
#define BH_VPF_DOOR_SLIDE_SCALE         0.95
#define BH_VPF_DOOR_TILT_SCALE          16384.0f
#define BH_VPF_DOOR_ROLL_SCALE          9304.0f
#define BH_VPF_DOOR_FLAP_SCALE          13600.0f
#define BH_VPF_DOOR_FLAP_Y              0x29
#define BH_VPF_DOOR_FLAP_Z              (-0x0C)
#define BH_VPF_PART_FLAP_Y              0x7A
#define BH_VPF_PART_BASE_Z              (-2)
#define BH_VPF_SCALE_UNIT               0x100
#define BH_VPF_SMOKE_Y_RATIO            0.4
#define BH_VPF_COLLAPSE_TIMER_HIT       0x0A
#define BH_VPF_COLLAPSE_TIMER_DESTROY   0x23
#define BH_VPF_BURN_DAMAGE_PERIOD       80U
#define BH_VPF_SMOKE_SOUND_PERIOD       12U
#define BH_VPF_TERRAIN_SHIFT            8
#define BH_VPF_WAVE_DIST_SQ_LIMIT       0x3D0900
#define BH_VPF_BLAST_RADIUS_MID         0x82
#define BH_VPF_BLAST_RADIUS_LARGE       0xA0
#define BH_VPF_BLAST_GROUND_Y_OFF       0x32
#define BH_VPF_FIRE_RING_Y_OFF          0x0A
#define BH_VPF_FIRE_RING_RAD            0x78
#define BH_VPF_FIRE_RING_COUNT          0x10
#define BH_VPF_TERRAIN_WATER_FLAG       0x1000U
#define BH_VPF_REVEAL_DIST_OFFSET       50.0
#define BH_VPF_BURN_SFX_TIMER_LIMIT     0xFA
#define BH_VPF_ACTOR_INACTIVE           0xFF
#define BH_VPF_HIT_FLASH_TICKS          0xC8
#define BH_VPF_HIT_FLASH_COLOR          0x55
#define BH_VPF_WAVE_SCALE_SMALL         0.2f
#define BH_VPF_WAVE_SCALE_MED           0.6f
#define BH_VPF_WAVE_SCALE_LARGE         3.0f
#define BH_VPF_WAVE_ID_32               0x32
#define BH_VPF_WAVE_ID_175              0x175
#define BH_VPF_WAVE_ID_17F              0x17F
#define BH_VPF_SCENE_FX_10              0x10U
#define BH_VPF_SCENE_FX_16              0x16U
#define BH_VPF_SCENE_FX_17              0x17U
#define BH_VPF_SCENE_FX_18              0x18U
#define BH_VPF_SCENE_FX_1A              0x1AU
#define BH_VPF_DEBRIS_R_GRAY            0xA0
#define BH_VPF_DEBRIS_R_BROWN           0x88
#define BH_VPF_DEBRIS_G_BROWN           0x67
#define BH_VPF_DEBRIS_B_BROWN           0x11
#define BH_VPF_SPARK_LIFE_53            0x53U
#define BH_VPF_SPARK_LIFE_6A            0x6AU

/* F3DEX / Fast3D display list command words and flags. */
#define BH_VPF_MTX_SIZE_BYTES           0x40
#define BH_VPF_PHYS_ADDR_MASK           0x1FFFFFFFU
#define BH_VPF_GFX_MTX_NOPUSH           0x01000040U
#define BH_VPF_GFX_MTX_LOAD             0x01020040U
#define BH_VPF_GFX_MTX_PUSH             0x01040040U
#define BH_VPF_GFX_DL                   0x06000000U
#define BH_VPF_GFX_CLR_GEOM             0xB6000000U
#define BH_VPF_GFX_SET_GEOM             0xB7000000U
#define BH_VPF_GFX_TEXTURE              0xBB000000U
#define BH_VPF_GFX_TEXTURE_MARKER       0xBB002801U
#define BH_VPF_GFX_POPMTX               0xBD000000U
#define BH_VPF_GFX_ENDDL                0xE8000000U
#define BH_VPF_GFX_SET_PRIMCOLOR        0xFA000000U
#define BH_VPF_GFX_SETOTHERMODE_H       0xBA000E02U
#define BH_VPF_GFX_SETCOMBINE_HI        0xFCFFFFFFU
#define BH_VPF_GFX_SETCOMBINE_SOLID_LO  0xFFFE793CU
#define BH_VPF_GFX_SETCOMBINE_LINE_LO   0xFFFE7838U
#define BH_VPF_GFX_GEOM_CULL_FRONT      0x00001000U
#define BH_VPF_GFX_GEOM_CULL_BACK       0x00002000U
#define BH_VPF_GFX_GEOM_LIGHTING        0x00020000U
#define BH_VPF_GFX_OMH_TEX_PERSP        0x00008000U
#define BH_VPF_GFX_TEX_HALF_SCALE       0x80008000U
#define BH_VPF_GFX_TEX_MARKER_LO        0x00002000U

/* Union for converting between 32-bit guest virtual addresses and host pointers without casts. */
typedef union BhVpfAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    void (*action_fn)(void *building);
} BhVpfAddrConv;

/* Function-pointer adapter for WeaponsAnd_084's 13-argument hitbox registration ABI. */
typedef s32 (*BhVpfRegisterHitboxFn)(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 vel_x,
    s32 vel_y,
    s32 vel_z,
    s16 half_x,
    s16 half_z,
    s16 half_y,
    void (*on_hit)(s16),
    void *unused_cb
);

/* Union for calling functions whose bh_prototypes.h signatures omit arguments or narrow return types. */
typedef union BhVpfFnBridge {
    void (*void_fn)(void);
    s32 (*test_bitmask_fn)(s32 group_idx, u32 bit_idx);
    s8 (*find_bld_s8_fn)(s16 z_coord);
    u8 (*find_bld_u8_fn)(s16 z_coord);
    BhVpfRegisterHitboxFn register_hitbox_fn;
} BhVpfFnBridge;

/* 8-byte RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhVpfGfxCmd {
    u32 word0;                  /* 0x00: Upper command word */
    u32 word1;                  /* 0x04: Lower command word or address */
} BhVpfGfxCmd;

/* 12-byte 32-bit integer vector copied from gGameData_0284. */
typedef struct BhVpfVec3i {
    s32 x;                      /* 0x00: X component */
    s32 y;                      /* 0x04: Y component */
    s32 z;                      /* 0x08: Z component */
} BhVpfVec3i;

/* Leading world position fields of the active player/vehicle struct at gBhState_0019. */
typedef struct BhVpfPlayerEntity {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
} BhVpfPlayerEntity;

/* Camera rig/state slice covering X/Z coordinates at offset 0x18 (gArenaWork_0485 / gBhState_0214). */
typedef struct BhVpfCameraRig {
    u8 data_00[0x18];           /* 0x00..0x17: Leading camera rig fields */
    s16 pos_x;                  /* 0x18: Camera focus X coordinate */
    s16 pos_z;                  /* 0x1A: Camera focus Z coordinate */
} BhVpfCameraRig;

/* 0x18-byte building/structure instance entry in gBhState_0015. */
typedef struct BhVpfBuilding {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    u8 type_id;                 /* 0x06: Building archetype index into gArenaWork_0105 */
    u8 occupant_count;          /* 0x07: Assigned occupant/human count */
    u32 flags;                  /* 0x08: Rotation quadrant and active/damage flags */
    u8 anim_timer;              /* 0x0C: Collapse/damage animation timer */
    u8 scale_0D;                /* 0x0D: Marker/radar scale parameter */
    u8 slot_0E;                 /* 0x0E: Auxiliary building state byte */
    s8 health;                  /* 0x0F: Current structural health */
    s8 prev_health;             /* 0x10: Previous frame health for feedback */
    s8 zone_id;                 /* 0x11: Assigned era zone index, or -1 */
    u8 part_states[6];          /* 0x12..0x17: Per-attachment state bytes */
} BhVpfBuilding;

/* 0x20-byte building archetype entry in gArenaWork_0105. */
typedef struct BhVpfBuildingType {
    u32 model_dl;               /* 0x00: Intact segmented display list */
    u32 destroyed_dl;           /* 0x04: Destroyed segmented display list */
    u8 data_08[0x08];           /* 0x08..0x0F: Intermediate archetype metadata */
    s16 half_width;             /* 0x10: Local X half-extent */
    s16 half_depth;             /* 0x12: Local Z half-extent */
    s16 height;                 /* 0x14: Vertical height */
    u8 data_16[0x02];           /* 0x16..0x17: Intermediate archetype bytes */
    u8 max_occupants;           /* 0x18: Maximum assignable occupants */
    s8 max_health;              /* 0x19: Maximum structural health */
    u8 flags_1A;                /* 0x1A: Runtime visibility/state flags */
    u8 action_id;               /* 0x1B: Action descriptor index in gGameData_0376, or 0xFF */
    u8 data_1C[0x04];           /* 0x1C..0x1F: Trailing archetype bytes */
} BhVpfBuildingType;

/* 0x14-byte building attachment descriptor entry (32 entries ending at gBhState_0473). */
typedef struct BhVpfBuildingAttach {
    s16 off_x;                  /* 0x00: Local X mount offset */
    s16 off_y;                  /* 0x02: Local Y mount offset */
    s16 off_z;                  /* 0x04: Local Z mount offset */
    s16 yaw_step;               /* 0x06: Local 90-degree rotation step (0..3) */
    u8 part_type;               /* 0x08: Index into gGameData_0372 part archetypes */
    u8 data_09[0x03];           /* 0x09..0x0B: Alignment bytes */
    s32 building_type;          /* 0x0C: Owner building type_id */
    u8 color_r;                 /* 0x10: Primitive color red channel */
    u8 color_g;                 /* 0x11: Primitive color green channel */
    u8 color_b;                 /* 0x12: Primitive color blue channel */
    u8 slot_13;                 /* 0x13: Trailing alignment byte */
} BhVpfBuildingAttach;

/* 0x18-byte building attachment archetype entry in gGameData_0372. */
typedef struct BhVpfPartArchetype {
    u32 model_dl;               /* 0x00: Primary segmented display list */
    u32 active_dl;              /* 0x04: Active/open segmented display list */
    u32 overlay_dl;             /* 0x08: Overlay/frame segmented display list */
    u16 half_x;                 /* 0x0C: Hitbox X half-extent */
    u16 half_z;                 /* 0x0E: Hitbox Z half-extent */
    u16 height;                 /* 0x10: Vertical height */
    s16 anim_mode;              /* 0x12: Animation mode (BhVpfPartAnimMode) */
    s16 slot_14;                /* 0x14: Auxiliary part halfword */
    s16 flags;                  /* 0x16: Part behavior bitmask */
} BhVpfPartArchetype;

/* 0x14-byte building action descriptor entry in gGameData_0376. */
typedef struct BhVpfBuildingAction {
    u32 slot_00;                /* 0x00: Leading descriptor word */
    u32 action_fn_addr;         /* 0x04: Guest address of action callback */
    s16 pos_x;                  /* 0x08: Local X mount offset */
    s16 pos_y;                  /* 0x0A: Local Y mount offset */
    s16 pos_z;                  /* 0x0C: Local Z mount offset */
    u8 slot_0E;                 /* 0x0E: Alignment byte */
    u8 param_0F;                /* 0x0F: Action parameter byte (gArenaWork_0667) */
    s32 param_10;               /* 0x10: Action parameter word (gArenaWork_0668) */
} BhVpfBuildingAction;

/* 0x0C-byte building anchor override entry (110 entries ending at gBhState_0480). */
typedef struct BhVpfBuildingAnchor {
    s32 building_type;          /* 0x00: Matching building type_id */
    s16 off_x;                  /* 0x04: Anchor X offset */
    s16 off_z;                  /* 0x06: Anchor Z offset */
    s32 slot_08;                /* 0x08: Trailing descriptor word */
} BhVpfBuildingAnchor;

/* 0x08-byte door/trigger entry in gGameData_0374 returned by VehiclePhysics_129. */
typedef struct BhVpfDoorEntry {
    s16 id_00;                  /* 0x00: Door/trigger identifier */
    s16 slot_02;                /* 0x02: Auxiliary halfword */
    u8 state_04;                /* 0x04: Current door state */
    u8 data_05[0x03];           /* 0x05..0x07: Trailing bytes */
} BhVpfDoorEntry;

/* 0x10-byte era zone entry and 0x200-byte per-era table in gGameData_0364. */
typedef struct BhVpfEraZoneEntry {
    u8 data_00[0x0A];           /* 0x00..0x09: Zone coordinates and bounds */
    s16 occupant_count_0A;      /* 0x0A: Active occupant count in this zone */
    s16 kill_count_0C;          /* 0x0C: Enemies killed in this zone */
    u8 data_0E[0x02];           /* 0x0E..0x0F: Trailing zone bytes */
} BhVpfEraZoneEntry;

typedef struct BhVpfEraZoneTable {
    BhVpfEraZoneEntry entries[0x20]; /* 0x000..0x1FF: 32 zones per era */
} BhVpfEraZoneTable;

/* 0x50-byte dynamic actor slot entry in gBhState_0007. */
typedef struct BhVpfActorSlot {
    u8 data_00[0x24];           /* 0x00..0x23: Transform and motion fields */
    u8 kind_24;                 /* 0x24: Actor subtype (1 triggers event dispatch) */
    u8 data_25[0x13];           /* 0x25..0x37: Intermediate actor fields */
    s16 active_38;              /* 0x38: Sentinel 0xFF when inactive */
    u8 data_3A[0x05];           /* 0x3A..0x3E: Intermediate actor bytes */
    u8 event_id_3F;             /* 0x3F: Event ID passed to GameLoop_077 */
    u8 data_40[0x10];           /* 0x40..0x4F: Trailing actor fields */
} BhVpfActorSlot;

/* 0x5C-byte dynamic turret/vehicle slot entry anchored at gBhState_0460. */
typedef struct BhVpfTurretSlot {
    s16 pos_x;                  /* 0x00: World X coordinate */
    s16 pos_y;                  /* 0x02: World Y coordinate */
    s16 pos_z;                  /* 0x04: World Z coordinate */
    s16 yaw;                    /* 0x06: Facing yaw angle */
    u8 data_08[0x06];           /* 0x08..0x0D: Intermediate orientation fields */
    s16 move_yaw;               /* 0x0E: Movement/aim yaw angle */
    u8 data_10[0x0A];           /* 0x10..0x19: Intermediate motion fields */
    u8 type_id;                 /* 0x1A: Archetype ID (0x12 for twin boss turrets) */
    u8 data_1B[0x05];           /* 0x1B..0x1F: Intermediate fields */
    u16 flags_20;               /* 0x20: Active/status flags */
    u8 data_22[0x24];           /* 0x22..0x45: Intermediate runtime fields */
    u8 state_46;                /* 0x46: Low-6-bit turret state field */
    u8 data_47[0x15];           /* 0x47..0x5B: Trailing turret fields */
} BhVpfTurretSlot;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_FLOW_H */
