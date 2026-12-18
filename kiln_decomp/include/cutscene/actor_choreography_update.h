#ifndef CUTSCENE_ACTOR_CHOREOGRAPHY_UPDATE_H
#define CUTSCENE_ACTOR_CHOREOGRAPHY_UPDATE_H

#include "common.h"

/* Era IDs stored in gBhState_0004 for search-table and mission checks. */
enum BhCsEraId {
    BH_CS_ERA_JAVA  = 2,
    BH_CS_ERA_USA   = 3,
    BH_CS_ERA_USSR  = 4,
    BH_CS_ERA_COMET = 5
};

/* Search animation style indices stored in gCsData_0183. */
enum BhCsSearchStyle {
    BH_CS_SEARCH_STYLE_0 = 0,
    BH_CS_SEARCH_STYLE_1 = 1,
    BH_CS_SEARCH_STYLE_2 = 2,
    BH_CS_SEARCH_STYLE_3 = 3,
    BH_CS_SEARCH_STYLE_4 = 4
};

/* Player and companion skeletal animation indices stored in BhCsSkeletalState.anim_id. */
enum BhCsAnimId {
    BH_CS_ANIM_WALK          = 0,
    BH_CS_ANIM_SWIM          = 2,
    BH_CS_ANIM_ACTION_A      = 4,
    BH_CS_ANIM_ACTION_B      = 5,
    BH_CS_ANIM_TURN_A        = 0x0A,
    BH_CS_ANIM_TURN_B        = 0x0B,
    BH_CS_ANIM_MOVE_E        = 0x0E,
    BH_CS_ANIM_MOVE_F        = 0x0F,
    BH_CS_ANIM_INTERACT      = 0x10,
    BH_CS_ANIM_IDLE          = 0x11,
    BH_CS_ANIM_SPECIAL_LIMIT = 0x12,
    BH_CS_ANIM_COMM          = 0x16,
    BH_CS_ANIM_COMPANION_73  = 0x73
};

/* Cutscene choreography state bitmasks in gCsData_0116 and gCsData_0189. */
#define BH_CS_STATE_ACTIVE_IDLE        1U
#define BH_CS_STATE_SEARCH_REQ         0x4
#define BH_CS_STATE_ACTION_ANIM        0x40
#define BH_CS_STATE_DOOR_TURN          0x80
#define BH_CS_STATE_HOLD_END           0x100
#define BH_CS_STATE_DOOR_ENTER         0x800
#define BH_CS_STATE_COMM_DONE          0x1000
#define BH_CS_STATE_DEAD_OR_DOWN       0x4000
#define BH_CS_STATE_SCRIPTED_CS        0x8000
#define BH_CS_STATE_COMM_GESTURE       0x40000
#define BH_CS_STATE_MOVE_IGNORE_MASK   0x4102U

#define BH_CS_FLAG_DEATH_ANIM_DONE     0x10
#define BH_CS_FLAG_SEARCH_TURNING      0x80
#define BH_CS_FLAG_SEARCH_ACTIVE       0x100
#define BH_CS_FLAG_ACTION_FINISHED     0x200

/* Animation definition flags in BhCsAnimDef.flags. */
#define BH_CS_ANIM_FLAG_LOOP           0x1U
#define BH_CS_ANIM_FLAG_CHAIN          0x2U
#define BH_CS_ANIM_FLAG_BLENDED        0x4U
#define BH_CS_ANIM_FLAG_LOCKED         0x8U
#define BH_CS_ANIM_FLAG_LOCOMOTION_LOCK 0x100U

/* Controller input bitmasks in *input_flags and player status flags. */
#define BH_CS_INPUT_MOVE_A             0x1U
#define BH_CS_INPUT_MOVE_B             0x2U
#define BH_CS_INPUT_ALT_ACTION         0x2000U
#define BH_CS_PLAYER_FLAG_HURT         0x2000U

/* Geometry, animation, and math constants. */
#define BH_CS_PART_COUNT               16
#define BH_CS_MODEL_VARIANTS_PER_KIND  13
#define BH_CS_WARP_SCALE_COUNT         6
#define BH_CS_MAX_CAM_STEPS            3
#define BH_CS_HOLD_SCENE_6             6
#define BH_CS_COMPANION_SCENE_ID       7
#define BH_CS_COMET_COMPANION_KIND     4
#define BH_CS_USSR_CHECK_32            0x20
#define BH_CS_FADE_DURATION            0x14
#define BH_CS_MAX_MOVE_SPEED           0xD
#define BH_CS_YAW_KEEP                 0x7D0
#define BH_CS_SFX_FOOTSTEP_A           0x96
#define BH_CS_SFX_FOOTSTEP_B           0x97

#define BH_CS_ANGLE_180_DEG            0x8000
#define BH_CS_ANGLE_FULL_SCALE_F       32768.0f
#define BH_CS_ANGLE_HALF_CIRCLE_DEG    180.0
#define BH_CS_MOVE_SPEED_DIVISOR       13.0
#define BH_CS_FX_SCALE_END             2000.0f
#define BH_CS_WORLD_ORIGIN_OFFSET      96.0f
#define BH_CS_SHADOW_Y_OFFSET          2.0f
#define BH_CS_ROUND_HALF               0.5
#define BH_CS_FOOTSTEP_PITCH_STEP      0.1
#define BH_CS_FOOTSTEP_PITCH_BASE      0.2

#define BH_CS_FIXED16_INT              0x10000
#define BH_CS_FIXED16_SCALE            65536.0f
#define BH_CS_SCALE_FIXED_ONE          256.0f
#define BH_CS_UNIT_SCALE_S16           0x40
#define BH_CS_SHADOW_HALF_EXTENT       0x14
#define BH_CS_SHADOW_TEX_COORD         0x800
#define BH_CS_SHADOW_VTX_COUNT         4
#define BH_CS_MTX_BYTES                0x40
#define BH_CS_K0_PHYS_MASK             0x1FFFFFFFU
#define BH_CS_U16_MASK                 0xFFFF

/* N64 F3DEX display-list command words emitted for shadow quads and character limbs. */
#define BH_CS_GFX_PIPE_SYNC            0xE7000000U
#define BH_CS_GFX_TILE_SYNC            0xE6000000U
#define BH_CS_GFX_CLEAR_GEOM_MODE      0xB6000000U
#define BH_CS_GFX_SET_GEOM_MODE        0xB7000000U
#define BH_CS_GFX_SET_OTHER_MODE_H     0xBA001402U
#define BH_CS_GFX_SET_OTHER_MODE_H_TEX 0xBA000E02U
#define BH_CS_GFX_SET_OTHER_MODE_L     0xB900031DU
#define BH_CS_GFX_SET_COMBINE_HI       0xFC6218C4U
#define BH_CS_GFX_SET_COMBINE_LO       0xFF33FFFFU
#define BH_CS_GFX_TEXTURE_ON           0xBB000001U
#define BH_CS_GFX_TEXTURE_FULL_SCALE   0x80008000U
#define BH_CS_GFX_SETTIMG_I4           0xFD900000U
#define BH_CS_GFX_SETTILE_LOAD         0xF5900000U
#define BH_CS_GFX_SETTILE_DRAW         0xF5880800U
#define BH_CS_GFX_LOADBLOCK            0xF3000000U
#define BH_CS_GFX_SETTILESIZE          0xF2000000U
#define BH_CS_GFX_VTX_SHADOW           0x0400103FU
#define BH_CS_GFX_TRI1_QUAD            0xB1000204U
#define BH_CS_GFX_MTX_PUSH_MUL         0x01020040U
#define BH_CS_GFX_MTX_NOPUSH_LOAD      0x01000040U
#define BH_CS_GFX_MTX_PUSH_LOAD        0x01040040U
#define BH_CS_GFX_DL                   0x06000000U
#define BH_CS_GFX_SET_PRIM_COLOR       0xF8000000U
#define BH_CS_GFX_SEGMENT_LIGHT_HIT    0xBC000008U
#define BH_CS_GFX_SEGMENT_MTX_BASE     0xBC001C06U
#define BH_CS_GFX_SEGMENT_FX_PTR       0xBC001806U
#define BH_CS_GFX_POPMTX               0xBD000000U

#define BH_CS_SHADOW_GEOM_CLEAR_BITS   0x13000U
#define BH_CS_SHADOW_GEOM_SET_BITS     0x2000U
#define BH_CS_SHADOW_OM_L_XLU          0x5049D8U
#define BH_CS_SHADOW_OM_L_OPAQUE       0x552078U
#define BH_CS_SHADOW_OM_H_RESTORE      0x8000U
#define BH_CS_SHADOW_TILE_LOAD_W1      0x07014050U
#define BH_CS_SHADOW_LOADBLOCK_W1      0x071FF200U
#define BH_CS_SHADOW_TILE_DRAW_W1      0x14050U
#define BH_CS_SHADOW_TILESIZE_W1       0x7C07CU
#define BH_CS_SHADOW_TRI_INDICES       0x406U
#define BH_CS_HURT_PRIM_COLOR          0xFFFFFFFFU
#define BH_CS_HURT_LIGHT_COLOR         0x05000500U
#define BH_CS_NORMAL_LIGHT_COLOR       0x64009D00U

/* Union bridging 32-bit addresses and host pointers without plain pointer casts. */
typedef union BhCsAddrConv {
    uintptr_t addr;
    void *ptr;
} BhCsAddrConv;

/* Function pointer types matching real binary ABIs for prototype-mismatched callees. */
typedef s32 (*BhCsBitmaskTestFn)(s32 group_idx, s32 bit_idx);
typedef void *(*BhCsAllocClipFn)(void);
typedef u32 (*BhCsResolveSegAddrFn)(u32 seg_addr);

/* Raw 8-byte RSP/RDP display-list command. */
typedef struct BhCsGfxCmd {
    u32 w0;                 /* 0x00: Primary command word */
    u32 w1;                 /* 0x04: Secondary parameter/address word */
} BhCsGfxCmd;

/* 16-byte N64 textured RSP vertex entry. */
typedef struct BhCsVtx {
    s16 x;                  /* 0x00: Object-space X coordinate */
    s16 y;                  /* 0x02: Object-space Y coordinate */
    s16 z;                  /* 0x04: Object-space Z coordinate */
    u16 flag;               /* 0x06: Unused flag halfword */
    s16 s;                  /* 0x08: Texture S coordinate */
    s16 t;                  /* 0x0A: Texture T coordinate */
    u8 r;                   /* 0x0C: Vertex red component */
    u8 g;                   /* 0x0D: Vertex green component */
    u8 b;                   /* 0x0E: Vertex blue component */
    u8 a;                   /* 0x0F: Vertex alpha component */
} BhCsVtx;

/* 6-byte signed-short position vector for scripted cutscene keyframes. */
typedef struct BhCsVec3s {
    s16 x;                  /* 0x00: X coordinate */
    s16 y;                  /* 0x02: Y coordinate */
    s16 z;                  /* 0x04: Z coordinate */
} BhCsVec3s;

/* 4-byte per-part track header inside an animation clip. */
typedef struct BhCsAnimTrack {
    u16 start_index;        /* 0x00: Starting keyframe index */
    u16 frame_count;        /* 0x02: Keyframe count in track */
} BhCsAnimTrack;

/* 14-byte skeletal keyframe target. */
typedef struct BhCsAnimKeyframe {
    s16 pos_x;              /* 0x00: Target X translation */
    s16 pos_y;              /* 0x02: Target Y translation */
    s16 pos_z;              /* 0x04: Target Z translation */
    s16 rot_x;              /* 0x06: Target X rotation */
    s16 rot_y;              /* 0x08: Target Y rotation */
    s16 rot_z;              /* 0x0A: Target Z rotation */
    u16 duration;           /* 0x0C: Keyframe duration */
} BhCsAnimKeyframe;

/* Skeletal animation clip buffer allocated by Render_Routine_064 (0xE58 bytes). */
typedef struct BhCsAnimClip {
    u32 slot_00[2];                         /* 0x0000: Prefix words */
    s32 total_keyframes;                    /* 0x0008: Total streamed keyframes */
    BhCsAnimTrack tracks[BH_CS_PART_COUNT]; /* 0x000C: Per-part keyframe ranges */
    u32 slot_4c;                            /* 0x004C: Trailing header word */
    BhCsAnimKeyframe keyframes[256];        /* 0x0050: Keyframe table */
    s32 asset_id;                           /* 0x0E50: Active ROM asset ID (0 when finished) */
    u32 slot_e54;                           /* 0x0E54: Trailing alignment word */
} BhCsAnimClip;

/* Per-part runtime skeletal interpolation state (0x40 bytes). */
typedef struct BhCsAnimPart {
    s16 rot_x;              /* 0x00: Current X rotation */
    s16 rot_y;              /* 0x02: Current Y rotation */
    s16 rot_z;              /* 0x04: Current Z rotation */
    s16 slot_06;            /* 0x06: Alignment slot */
    f32 pos_x;              /* 0x08: Current X translation */
    f32 pos_y;              /* 0x0C: Current Y translation */
    f32 pos_z;              /* 0x10: Current Z translation */
    s32 frame_count;        /* 0x14: Total keyframes in current track */
    s32 frame_index;        /* 0x18: Current keyframe index */
    f32 elapsed_time;       /* 0x1C: Elapsed time in current keyframe */
    f32 keyframe_end_time;  /* 0x20: End time of current keyframe */
    BhCsAnimKeyframe target;/* 0x24: Active target keyframe */
    s16 prev_rot_x;         /* 0x32: Cached previous X rotation */
    s16 prev_rot_y;         /* 0x34: Cached previous Y rotation */
    s16 prev_rot_z;         /* 0x36: Cached previous Z rotation */
    s16 prev_pos_x;         /* 0x38: Cached previous X translation */
    s16 prev_pos_y;         /* 0x3A: Cached previous Y translation */
    s16 prev_pos_z;         /* 0x3C: Cached previous Z translation */
    s16 slot_3e;            /* 0x3E: Alignment slot */
} BhCsAnimPart;

/* Full skeletal actor instance for player (gCsData_0196) and companion (gCsData_0195), 0x428 bytes. */
typedef struct BhCsSkeletalState {
    BhCsAnimPart parts[BH_CS_PART_COUNT]; /* 0x000: 16 skeletal part states */
    u32 slot_400;                         /* 0x400: Reserved word */
    u32 clip_a_addr;                      /* 0x404: Primary animation clip 32-bit address */
    u32 clip_b_addr;                      /* 0x408: Secondary blend clip 32-bit address */
    s32 anim_id;                          /* 0x40C: Active animation ID */
    f32 anim_dt;                          /* 0x410: Animation playback time step */
    f32 slot_414;                         /* 0x414: Cleared auxiliary float */
    f32 slot_418;                         /* 0x418: Cleared auxiliary float */
    u8 slot_41c[9];                       /* 0x41C: Unreferenced bytes */
    u8 variant_id;                        /* 0x425: Model variant index */
    u8 actor_kind;                        /* 0x426: Zero-based character kind index */
    u8 slot_427;                          /* 0x427: Trailing alignment byte */
} BhCsSkeletalState;

/* Cutscene actor position/heading record (arg0 and gCsData_0193). */
typedef struct BhCsActor {
    u8 slot_00[0x0E];       /* 0x00: Leading actor fields */
    s16 yaw;                /* 0x0E: Actor heading angle (16-bit binary angle) */
    u8 slot_10[0x3C];       /* 0x10: Intermediate actor fields */
    f32 pos_x;              /* 0x4C: World X coordinate */
    f32 pos_y;              /* 0x50: World Y coordinate */
    f32 pos_z;              /* 0x54: World Z coordinate */
} BhCsActor;

/* Global player state fields read/cleared during cutscene rendering (gBhState_0019). */
typedef struct BhCsPlayerWork {
    u8 slot_00[0x1C];       /* 0x00: Leading player fields */
    s16 health;             /* 0x1C: Current player health */
    u16 slot_1e;            /* 0x1E: Intermediate halfword */
    u16 status_flags;       /* 0x20: Player status bitmask */
} BhCsPlayerWork;

/* Active player vehicle reference block (gBhState_0011). */
typedef struct BhCsPlayerVehicleRef {
    u8 slot_00[0x1A];       /* 0x00: Leading vehicle ref fields */
    u8 vehicle_type;        /* 0x1A: Index into vehicle info table */
    u8 slot_1b;             /* 0x1B: Alignment byte */
    s16 fuel_or_timer;      /* 0x1C: Swim/vehicle counter */
} BhCsPlayerVehicleRef;

/* Vehicle table entry at gArenaWork_0101 (0x70-byte stride). */
typedef struct BhCsVehicleInfo {
    u16 limit_00;           /* 0x00: Threshold compared shifted >> 2 against fuel_or_timer */
    u8 slot_02[0x6E];       /* 0x02: Remaining entry bytes */
} BhCsVehicleInfo;

/* 52-byte (0x34) animation table entry at gCsData_0025. */
typedef struct BhCsAnimDef {
    s32 rom_offset;         /* 0x00: Animation asset ROM offset */
    u32 flags;              /* 0x04: Playback and locomotion lock flags */
    s32 next_anim_id;       /* 0x08: Next animation ID or advance flag */
    s32 blend_anim_id;      /* 0x0C: Secondary animation ID for blended playback */
    s32 turn_deg;           /* 0x10: Yaw delta in degrees applied on clip finish */
    u8 slot_14[0x0C];       /* 0x14: Auxiliary parameters */
    char name[0x14];        /* 0x20: Debug animation name string */
} BhCsAnimDef;

/* 16-byte (0x10) companion/NPC character model variant entry at gCsData_0022. */
typedef struct BhCsModelVariant {
    u32 display_list_addr;     /* 0x00: Segmented/RAM display-list pointer */
    u32 bone_init_offsets_addr;/* 0x04: Rest-pose bone translation table address */
    s32 default_anim_id;       /* 0x08: Idle/loop animation index */
    u8 part_count;             /* 0x0C: Number of articulated parts */
    u8 slot_0d[3];             /* 0x0D: Alignment bytes */
} BhCsModelVariant;

/* 13-variant row (0xD0 bytes) per character kind in gCsData_0022. */
typedef struct BhCsModelRow {
    BhCsModelVariant variants[BH_CS_MODEL_VARIANTS_PER_KIND];
} BhCsModelRow;

/* Scripted cutscene actor track header pointed to by BhCsCutsceneEntry.track_hdr_addr. */
typedef struct BhCsTrackHeader {
    BhCsVec3s positions[3];    /* 0x00: Starting positions indexed by track step */
    u16 slot_12;               /* 0x12: Alignment halfword */
    s32 yaws[3];               /* 0x14: Actor yaw angles in degrees (2000 = keep) */
    s32 anim_ids[3];           /* 0x20: Player animation IDs per track step */
    s32 screen_fx_id;          /* 0x2C: Effect index stored to gCsData_0191 */
    s16 fx_start_frame;        /* 0x30: First frame where screen_fx_id is active */
    s16 fx_end_frame;          /* 0x32: Last frame where screen_fx_id is active */
    f32 initial_fx_scale;      /* 0x34: Initial gCsFlt_0015 value */
    s16 fx_step_start_frame;   /* 0x38: Frame to start stepping gCsFlt_0015 */
    s16 slot_3a;               /* 0x3A: Alignment halfword */
    u32 fx_scale_steps_addr;   /* 0x3C: Address of scale step array terminated by 2000.0f */
} BhCsTrackHeader;

/* 4-byte camera cut shot metadata entry inside BhCsCamData. */
typedef struct BhCsCamShotMeta {
    s16 slot_00;            /* 0x00: Leading halfword */
    s16 param_02;           /* 0x02: Third argument passed to Cs_Task_139 */
} BhCsCamShotMeta;

/* Scripted cutscene camera timing block pointed to by BhCsCutsceneEntry.cam_frames_addr. */
typedef struct BhCsCamData {
    u8 slot_00[0x3C];         /* 0x00: Camera track header data */
    s32 step_frames[3];       /* 0x3C: Frame thresholds triggering Cs_Task_139 */
    BhCsCamShotMeta shots[3]; /* 0x48: Per-cut shot parameters */
    s32 fade_frames[4];       /* 0x54: Frame thresholds triggering screen fade */
} BhCsCamData;

/* 28-byte (0x1C) scripted cutscene descriptor at gCsData_0027. */
typedef struct BhCsCutsceneEntry {
    s32 total_frames;         /* 0x00: Cutscene end frame */
    s32 event_frame;          /* 0x04: Frame triggering Cs_Task_082 */
    s32 audio_frame;          /* 0x08: Frame triggering Audio_Routine_059 */
    u16 slot_0c;              /* 0x0C: Alignment halfword */
    s16 audio_sfx_id;         /* 0x0E: Sound effect ID played at audio_frame */
    u32 slot_10;              /* 0x10: Reserved word */
    u32 track_hdr_addr;       /* 0x14: Actor track header 32-bit address */
    u32 cam_frames_addr;      /* 0x18: Camera path/cut timing 32-bit address */
} BhCsCutsceneEntry;

void Cs_Task_105(void *actor_ptr);
void Cs_Task_106(f32 *skel_ptr, s32 anim_id, s32 force_advance, f32 blend, s32 part_count);
void Cs_Task_107(f32 *skel_ptr, s32 anim_id, s32 blend_anim_id, f32 blend);
void Cs_Task_108(void *actor_ptr, f32 *skel_ptr, f32 blend);
void Cs_Task_109(void *actor_ptr, u16 *input_flags);
void Cs_Task_110(void *actor_ptr);
void Cs_Task_111(void *actor_ptr);
void Cs_Task_112(u8 actor_kind_one_based, u8 variant_id);
void Cs_Task_113(void);
void Cs_Task_114(void);
void Cs_Task_115(void);
void Cs_Task_116(s16 pos_x, s16 pos_y, s16 pos_z, s16 yaw);

#endif /* CUTSCENE_ACTOR_CHOREOGRAPHY_UPDATE_H */
