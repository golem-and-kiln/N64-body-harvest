#ifndef WORLD_DESTRUCTIBLES_AND_PROPS_LOGIC_H
#define WORLD_DESTRUCTIBLES_AND_PROPS_LOGIC_H

#include "common.h"
#include "types/bh_structs.h"

/* Camera preset and FOV configuration constants (DestructiblesAnd_097 / 100 / 108). */
#define BH_DL_CAMERA_PRESET_COUNT        6
#define BH_DL_DEG_FULL_CIRCLE            360
#define BH_DL_FOV_WIDE_OVERRIDE          0x2260
#define BH_DL_FOV_BASE_OFFSET            0x310
#define BH_DL_CAM_FOV_DEFAULT            0x2D
#define BH_DL_CAM_NEAR_DEFAULT           0x0F
#define BH_DL_CAM_FAR_DEFAULT            0x0500
#define BH_DL_PRESET_VAL_500             0x01F4
#define BH_DL_PRESET_VAL_64              0x0040

/* Debug camera orbit and free-fly controller constants (DestructiblesAnd_098 / 099). */
#define BH_DL_PAD_DEBUG_INDEX            1
#define BH_DL_PAD_BTN_LOG                0x0001U
#define BH_DL_PAD_BTN_DIST_DEC           0x0004U
#define BH_DL_PAD_BTN_DIST_INC           0x0008U
#define BH_DL_PAD_BTN_ROTATE             0x0010U
#define BH_DL_PAD_BTN_LOCKOUT            0x0020U
#define BH_DL_CAM_INIT_Y_OFFSET          0x64
#define BH_DL_CAM_INIT_Z_OFFSET          (-0xC8)
#define BH_DL_CAM_DIST_STEP              5
#define BH_DL_ORBIT_DIST_D               10000.0
#define BH_DL_TRIG_SCALE_D               32768.0

/* Camera projection, culling bounds, and matrix offsets (DestructiblesAnd_101). */
#define BH_DL_PERSP_ASPECT               (4.0f / 3.0f)
#define BH_DL_MTX_PERSP_OFFSET           0x180U
#define BH_DL_MTX_LOOKAT_OFFSET          0x200U
#define BH_DL_WORLD_POS_SCALE            4.0f
#define BH_DL_QUARTER_TURN               0x4000
#define BH_DL_HALFWORD_MASK              0xFFFFU
#define BH_DL_K0_PHYS_MASK               0x1FFFFFFFU
#define BH_DL_TILE_SHIFT                 8
#define BH_DL_CULL_TILE_BIAS             0x0780
#define BH_DL_CULL_TILE_SPAN             0x10

/* Bone-strip display list filter constants (DestructiblesAnd_104). */
#define BH_DL_GFX_OPCODE_SHIFT           24
#define BH_DL_GFX_OP_VTX                 0x04U
#define BH_DL_GFX_OP_TRI2                0xB1U
#define BH_DL_GFX_OP_ENDDL               0xB8U
#define BH_DL_GFX_OP_TRI1                0xBFU
#define BH_DL_STRIP_BONE_CAP             0x0145

/* Shadow texture offscreen render constants (DestructiblesAnd_105 / 106). */
#define BH_DL_SHADOW_OVERRIDE_BASE       5
#define BH_DL_SHADOW_VEHICLE_MAX         0x14
#define BH_DL_SHADOW_LOG_MAX             0x15
#define BH_DL_SHADOW_SKIP_VEHICLE        0x13
#define BH_DL_SHADOW_TEX_STRIDE_SHIFT    10
#define BH_DL_SHADOW_CAM_Z               (-0x2BC)
#define BH_DL_SHADOW_SCALE_NUM           32768.0
#define BH_DL_SHADOW_FOV                 20.0f
#define BH_DL_SHADOW_ASPECT              1.0f
#define BH_DL_SHADOW_NEAR                50.0f
#define BH_DL_SHADOW_FAR                 10000.0f
#define BH_DL_SHADOW_MTX_BYTES           0x40U
#define BH_DL_PART_FLAG_PUSH_MTX         0x0001
#define BH_DL_PART_FLAG_POP_MTX          0x0002
#define BH_DL_PART_FLAG_MIRROR_X         0x0020
#define BH_DL_MIRROR_SCALE_NEG           (-0x100)
#define BH_DL_MIRROR_SCALE_POS           0x100

/* Raymarch fixed-point line-of-sight constants (DestructiblesAnd_107). */
#define BH_DL_LOS_STEP_ONE               0x100

/* F3DEX / RDP display list command words used by camera, shadow, and matte passes. */
#define BH_DL_GFX_MTX_MV_NOPUSH          0x01000040U
#define BH_DL_GFX_MTX_PROJ_MUL           0x01010040U
#define BH_DL_GFX_MTX_PROJ_LOAD          0x01030040U
#define BH_DL_GFX_MTX_MV_PUSH            0x01040040U
#define BH_DL_GFX_MTX_6_LOAD             0x01060040U
#define BH_DL_GFX_SEGMENT_0              0x03800010U
#define BH_DL_GFX_DL                     0x06000000U
#define BH_DL_GFX_CLR_GEOM               0xB6000000U
#define BH_DL_GFX_SET_GEOM               0xB7000000U
#define BH_DL_GFX_SETOTHERMODE_L         0xB900031DU
#define BH_DL_GFX_SETOTHERMODE_H_14      0xBA001402U
#define BH_DL_GFX_SETOTHERMODE_H_0C      0xBA000C02U
#define BH_DL_GFX_TEXTURE                0xBB000000U
#define BH_DL_GFX_TEXTURE_ON             0xBB000001U
#define BH_DL_GFX_PERSPNORM              0xBC00000EU
#define BH_DL_GFX_SETCONVERT_K0          0xBC000404U
#define BH_DL_GFX_SETCONVERT_K1          0xBC000C04U
#define BH_DL_GFX_SETCONVERT_K2          0xBC001404U
#define BH_DL_GFX_SETCONVERT_K3          0xBC001C04U
#define BH_DL_GFX_POPMTX                 0xBD000000U
#define BH_DL_GFX_RDPPIPESYNC            0xE7000000U
#define BH_DL_GFX_SETSCISSOR             0xED000000U
#define BH_DL_GFX_FILLRECT_32X32         0xF607C07CU
#define BH_DL_GFX_SETFILLCOLOR           0xF7000000U
#define BH_DL_GFX_SETBLENDCOLOR          0xF9000000U
#define BH_DL_GFX_SETPRIMCOLOR           0xFA000000U
#define BH_DL_GFX_SETCOMBINE_SOLID_HI    0xFCFFFFFFU
#define BH_DL_GFX_SETCOMBINE_SOLID_LO    0xFFFDF6FBU
#define BH_DL_GFX_SETCIMG_32B_8B         0xFF68001FU

#define BH_DL_GFX_GEOM_ALL               0xFFFFFFFFU
#define BH_DL_GFX_GEOM_ZBUF_CULL         0x00000204U
#define BH_DL_GFX_GEOM_SHADE_CULL        0x00003000U
#define BH_DL_GFX_GEOM_LIGHT_Z           0x00002000U
#define BH_DL_GFX_GEOM_CULL_BACK         0x00001000U
#define BH_DL_GFX_GEOM_FOG               0x00010000U
#define BH_DL_GFX_GEOM_LIGHTING          0x00020000U
#define BH_DL_GFX_GEOM_ZBUF_SHADE        0x00020001U
#define BH_DL_GFX_GEOM_SHADOW_PASS       0x00030001U
#define BH_DL_GFX_SCISSOR_32X32          0x00080080U
#define BH_DL_GFX_OMH_FILL_MODE          0x00300000U
#define BH_DL_GFX_OML_SHADOW_OPA         0x00552048U
#define BH_DL_GFX_OML_SHADOW_DECAL       0xC41041C8U
#define BH_DL_GFX_PRIM_SHADOW_GRAY       0x090909FFU
#define BH_DL_GFX_PRIM_ALPHA_64          0x00000040U
#define BH_DL_GFX_BLEND_ALPHA_150        0x00000096U
#define BH_DL_GFX_TEX_HALF_SCALE         0x80008000U

/* Debug/gameplay camera status modes stored in gArenaWork_0444 (DestructiblesAnd_101). */
typedef enum BhDlCameraStatus {
    BH_DL_CAM_STATUS_GAMEPLAY = 0,
    BH_DL_CAM_STATUS_INIT     = 1,
    BH_DL_CAM_STATUS_FREE     = 2,
    BH_DL_CAM_STATUS_ACTIVE   = 3,
    BH_DL_CAM_STATUS_ORBIT    = 4
} BhDlCameraStatus;

/* Bone-strip destination buffer mode selectors (DestructiblesAnd_104). */
typedef enum BhDlStripMode {
    BH_DL_STRIP_MODE_APPEND    = 0,
    BH_DL_STRIP_MODE_PRIMARY   = 1,
    BH_DL_STRIP_MODE_SECONDARY = 2
} BhDlStripMode;

/* 64-bit RSP/RDP display list command pair. */
typedef struct BhDlGfxCmd {
    u32 word0; /* 0x00: Upper display list word */
    u32 word1; /* 0x04: Lower display list word */
} BhDlGfxCmd;

/* 6-byte controller state entry matching N64 OSContPad layout at gBhState_0025. */
typedef struct BhDlControllerPad {
    u16 button;      /* 0x00: Active controller button bitmask */
    s8 stick_x;      /* 0x02: Analog stick horizontal axis */
    s8 stick_y;      /* 0x03: Analog stick vertical axis */
    u8 err_no;       /* 0x04: Controller status error byte */
    u8 status_byte;  /* 0x05: Pad metadata byte */
} BhDlControllerPad;

/* Active player/vehicle view pointed to by gBhState_0019. */
typedef struct BhDlPlayerView {
    s16 pos_x;       /* 0x00: World X position */
    s16 pos_y;       /* 0x02: World Y position */
    s16 pos_z;       /* 0x04: World Z position */
    s16 vehicle_yaw; /* 0x06: Active vehicle yaw angle */
    s16 pitch_08;    /* 0x08: Pitch orientation angle */
    s16 roll_0A;     /* 0x0A: Roll/yaw orientation angle */
    s16 slot_0C;     /* 0x0C: Intermediate halfword */
    s16 yaw;         /* 0x0E: Player facing yaw angle */
    u8 data_10[10];  /* 0x10..0x19: Intermediate vehicle state fields */
    u8 vehicle_id;   /* 0x1A: Mounted vehicle type index (0 on foot) */
} BhDlPlayerView;

/* Player/camera control record pointed to by gBhState_0214 and gArenaWork_0485. */
typedef struct BhDlPlayerState {
    f32 pos_x;       /* 0x00: Smoothed world X position */
    f32 pos_y;       /* 0x04: Smoothed world Y position */
    f32 pos_z;       /* 0x08: Smoothed world Z position */
    u8 data_0C[0x30];/* 0x0C..0x3B: Intermediate control fields */
    s16 slot_3C;     /* 0x3C: Culling window X anchor */
    s16 slot_3E;     /* 0x3E: Culling window Z anchor */
} BhDlPlayerState;

/* 0x70-byte vehicle archetype specification table entry at gArenaWork_0017. */
typedef struct BhDlVehicleType {
    u32 dl_addr;         /* 0x00: Segmented display list address */
    u8 data_04[0x14];    /* 0x04..0x17: Leading vehicle parameters */
    s32 name_idx_18;     /* 0x18: Index into gBhConst_0137 name pointer table */
    u8 data_1C[0x37];    /* 0x1C..0x52: Intermediate archetype bytes */
    u8 first_part_idx;   /* 0x53: First articulated part index in gGameData_0269 */
    u8 part_count;       /* 0x54: Number of articulated sub-parts */
    u8 data_55[0x0E];    /* 0x55..0x62: Intermediate archetype bytes */
    u8 skip_part_a;      /* 0x63: Excluded sub-part index A during shadow pass */
    u8 skip_part_b;      /* 0x64: Excluded sub-part index B during shadow pass */
    u8 shadow_bias_65;   /* 0x65: Shadow frustum bias byte */
    u8 data_66[0x06];    /* 0x66..0x6B: Intermediate shadow/physics bytes */
    u8 shadow_extent_x;  /* 0x6C: Shadow horizontal half-extent */
    u8 shadow_extent_z;  /* 0x6D: Shadow depth half-extent */
    u8 data_6E[0x02];    /* 0x6E..0x6F: Trailing archetype alignment bytes */
} BhDlVehicleType;

/* 0x10-byte articulated model part descriptor entry in gGameData_0269. */
typedef struct BhDlModelPart {
    u32 dl_addr;         /* 0x00: Segmented display list address */
    u32 render_fn_addr;  /* 0x04: Guest virtual address of part render callback */
    s16 pos_x;           /* 0x08: Local part X offset */
    s16 pos_y;           /* 0x0A: Local part Y offset */
    s16 pos_z;           /* 0x0C: Local part Z offset */
    s16 flags;           /* 0x0E: Part matrix/mirror flags */
} BhDlModelPart;

/* 8-byte vehicle name table entry at gBhConst_0137. */
typedef struct BhDlVehicleNameEntry {
    u32 name_addr;       /* 0x00: Guest virtual address of vehicle name string */
    u32 slot_04;         /* 0x04: Trailing table entry metadata word */
} BhDlVehicleNameEntry;

/* Cast-free union for converting guest addresses and adapting ABI-mismatched SDK/game functions. */
typedef union BhDlAddrConv {
    uintptr_t addr;
    void *ptr;
    void (*void_fn)(void);
    void (*seg_to_virt_proto)(u32);
    void *(*seg_to_virt_fn)(u32);
    void (*part_render_fn)(u8);
    void (*sdk_rotate_fn)(void *, f32, f32, f32, f32);
    void (*persp_fn)(void *, u16 *, f32, f32, f32, f32, f32);
    void (*sdk_persp_fn)(void *, u16 *, f32, f32, f32, f32, f32);
    void (*lookat_fn)(void *, f32, f32, f32, f32, f32, f32, f32, f32, f32);
} BhDlAddrConv;

#endif /* WORLD_DESTRUCTIBLES_AND_PROPS_LOGIC_H */
