#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_OPS_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_OPS_H

#include "common.h"
#include "types/bh_structs.h"

/* Arena limits, pool capacities, and visibility culling constants. */
#define BH_PHYS_VEHICLE_SLOTS               128
#define BH_PHYS_BEAM_TARGET_COUNT           8
#define BH_PHYS_TETHER_NODE_COUNT           12
#define BH_PHYS_TETHER_CHECK_START          10
#define BH_PHYS_MTX_BYTE_SIZE               0x40
#define BH_PHYS_PHYS_ADDR_MASK              0x1FFFFFFFU
#define BH_PHYS_CULL_MARGIN                 0x200
#define BH_PHYS_CAMERA_RANGE_BASE           0x4000
#define BH_PHYS_SINK_FADE_MAX               0x81
#define BH_PHYS_SCALE_UNIT                  0x100
#define BH_PHYS_MODEL_SCALE_REF             256.0
#define BH_PHYS_RADIUS_TO_SCALE             0.125
#define BH_PHYS_DETACH_SENTINEL             (-2)
#define BH_PHYS_BEAM_Y_SENTINEL             (-0x8000)

/* Era IDs, vehicle type IDs, and special part IDs. */
#define BH_PHYS_ERA_1                       1
#define BH_PHYS_ERA_2                       2
#define BH_PHYS_ERA_4                       4
#define BH_PHYS_VTYPE_ON_FOOT               0U
#define BH_PHYS_VTYPE_ERA2_SPECIAL          1U
#define BH_PHYS_VTYPE_06                    0x06U
#define BH_PHYS_VTYPE_0D                    0x0DU
#define BH_PHYS_VTYPE_11                    0x11U
#define BH_PHYS_VTYPE_13                    0x13U

typedef enum BhPhysSpecialPartId {
    BH_PHYS_PART_ERA_OP_18 = 14,
    BH_PHYS_PART_ERA_OP_19 = 15
} BhPhysSpecialPartId;

#define BH_PHYS_ERA_OP_18                   0x18
#define BH_PHYS_ERA_OP_19                   0x19
#define BH_PHYS_TURRET_PART_A               0x85U
#define BH_PHYS_TURRET_PART_B               0x8DU
#define BH_PHYS_DAMAGE_THRESHOLD            0x2619

/* Vehicle slot flags (flags_20), type flags (flags_4C), and part flags. */
#define BH_PHYS_FLAG_MOUNTED                0x0001U
#define BH_PHYS_FLAG_ON_GROUND              0x0002U
#define BH_PHYS_FLAG_ERA4_SKIP_LAST         0x0010U
#define BH_PHYS_FLAG_FLASH_HIT              0x2000U
#define BH_PHYS_FLAG_FLASH_CLEAR_MASK       0xDFFFU
#define BH_PHYS_FLAG_ACTIVE                 0x8000U

#define BH_PHYS_VTYPE_FLAG_SHADOW           0x01000000U
#define BH_PHYS_PART_FLAG_PUSH_MTX          0x0001
#define BH_PHYS_PART_FLAG_POP_COND          0x0002
#define BH_PHYS_PART_FLAG_MIRROR            0x0010
#define BH_PHYS_PART_FLAG_FLIP_X            0x0020
#define BH_PHYS_PART_FLAG_POP_3             0x0040
#define BH_PHYS_PART_FLAG_POP_4             0x0080
#define BH_PHYS_PART_FLAG_POP_5             0x0100
#define BH_PHYS_PART_POP_COUNT_3            3
#define BH_PHYS_PART_POP_COUNT_4            4
#define BH_PHYS_PART_POP_COUNT_5            5

/* Global state flags in gArenaWork_0031, gBhState_0025, and gBhState_0017. */
#define BH_PHYS_ARENA_FLAG_NO_TURRET        0x00010000
#define BH_PHYS_ARENA_FLAG_HIT_FLASH        0x00100000
#define BH_PHYS_ARENA_FLAG_SHIELD_DOWN      0x00800000
#define BH_PHYS_ARENA_MASK_TOP_BIT          0x7FFFFFFF
#define BH_PHYS_CFG_TURRET_ENABLED          0x2000U
#define BH_PHYS_FRAME_FLASH_MASK            3U

/* Fixed-point angles, math constants, and tether spring integration parameters. */
#define BH_PHYS_TRIG_SCALE                  32768.0
#define BH_PHYS_ANGLE_FLIP_180              0x8000U
#define BH_PHYS_YAW_REVERSE_POS             0x4001
#define BH_PHYS_YAW_REVERSE_NEG             (-0x4000)
#define BH_PHYS_TETHER_DAMPING              0.9
#define BH_PHYS_TETHER_GRAVITY              4.0
#define BH_PHYS_TETHER_MID_BLEND            0.5
#define BH_PHYS_TETHER_VEL_STEP             0.1666666667

/* Era-2 boss shield hitbox registration parameters for WeaponsAnd_084. */
#define BH_PHYS_BOSS_SHIELD_KIND_MAIN       2U
#define BH_PHYS_BOSS_SHIELD_KIND_AUX        7U
#define BH_PHYS_BOSS_HITBOX_ID_0            0x7FFFU
#define BH_PHYS_BOSS_HITBOX_ID_1            0x7FFEU
#define BH_PHYS_BOSS_HITBOX_ID_2            0x7FFDU
#define BH_PHYS_BOSS_HITBOX_ID_3            0x7FFCU
#define BH_PHYS_BOSS_HITBOX_ID_4            0x7FFBU
#define BH_PHYS_BOSS_HITBOX_ID_5            0x7FFAU
#define BH_PHYS_BOSS_HITBOX_ID_6            0x7FF9U
#define BH_PHYS_BOSS_MAIN_OFF_X             0x0B
#define BH_PHYS_BOSS_MAIN_OFF_Y             0x39
#define BH_PHYS_BOSS_MAIN_SZ_X              0x5D
#define BH_PHYS_BOSS_MAIN_SZ_Z              0x19
#define BH_PHYS_BOSS_WING_OFF_X_POS         0x67
#define BH_PHYS_BOSS_WING_OFF_X_NEG         (-0x4F)
#define BH_PHYS_BOSS_WING_OFF_Y             0x69
#define BH_PHYS_BOSS_WING_SZ_X              0x15
#define BH_PHYS_BOSS_WING_SZ_Y              0x89
#define BH_PHYS_BOSS_WING_SZ_Z              0x3F
#define BH_PHYS_BOSS_POD_OFF_X_POS          0x47
#define BH_PHYS_BOSS_POD_OFF_X_NEG          (-0x32)
#define BH_PHYS_BOSS_POD_OFF_Z_POS          0x95
#define BH_PHYS_BOSS_POD_OFF_Z_NEG          (-0x98)
#define BH_PHYS_BOSS_POD_SZ_Y               0x14
#define BH_PHYS_BOSS_POD_SZ_Z               0x40

/* F3DEX / RDP display list command words and vertex colors. */
#define BH_PHYS_GFX_MTX_MODEL_NOPUSH        0x01000040U
#define BH_PHYS_GFX_MTX_MODEL_LOAD          0x01020040U
#define BH_PHYS_GFX_MTX_MODEL_PUSH          0x01040040U
#define BH_PHYS_GFX_MOVEMEM_LOOKATY         0x03840010U
#define BH_PHYS_GFX_MOVEMEM_LOOKATX         0x03820010U
#define BH_PHYS_GFX_VTX_LINE_PAIR           0x0400081FU
#define BH_PHYS_GFX_DL                      0x06000000U
#define BH_PHYS_GFX_LINE3D_W0               0xB5000000U
#define BH_PHYS_GFX_LINE_VERT_01            0x00000200U
#define BH_PHYS_GFX_CLEAR_GEOM              0xB6000000U
#define BH_PHYS_GFX_SET_GEOM                0xB7000000U
#define BH_PHYS_GFX_SETOTHERMODE_L           0xB900031DU
#define BH_PHYS_GFX_SETOTHERMODE_H_0E       0xBA000E02U
#define BH_PHYS_GFX_SETOTHERMODE_H_14       0xBA001402U
#define BH_PHYS_GFX_SETPRIMCOLOR_0          0xBC00000AU
#define BH_PHYS_GFX_SETPRIMCOLOR_4          0xBC00040AU
#define BH_PHYS_GFX_SETPRIMCOLOR_20         0xBC00200AU
#define BH_PHYS_GFX_SETPRIMCOLOR_24         0xBC00240AU
#define BH_PHYS_GFX_POPMTX                  0xBD000000U
#define BH_PHYS_GFX_RDPPIPESYNC             0xE7000000U
#define BH_PHYS_GFX_SETCOMBINE_LINE_HI      0xFCFFFFFFU
#define BH_PHYS_GFX_SETCOMBINE_LINE_LO      0xFFFE7838U

#define BH_PHYS_GFX_GEOM_CULL_FRONT         0x00001000U
#define BH_PHYS_GFX_GEOM_CULL_BACK          0x00002000U
#define BH_PHYS_GFX_GEOM_CULL_BOTH          0x00003000U
#define BH_PHYS_GFX_GEOM_SHADE              0x00010000U
#define BH_PHYS_GFX_GEOM_LIGHTING           0x00020000U
#define BH_PHYS_GFX_RMODE_LINE_PASS         0xC8112058U
#define BH_PHYS_GFX_RMODE_TRN_Z             0xC8112078U
#define BH_PHYS_GFX_RMODE_OPA_Z             0x005049D8U
#define BH_PHYS_GFX_OMH_TEX_PERSP           0x00008000U
#define BH_PHYS_GFX_OMH_CYCLE_2             0x00100000U
#define BH_PHYS_GFX_PRIM_WHITE              0xFFFFFFFFU
#define BH_PHYS_GFX_PRIM_SHADOW_GRAY        0x808080FFU

#define BH_PHYS_BEAM_VTX_R                  0x8EU
#define BH_PHYS_BEAM_VTX_G                  0x63U
#define BH_PHYS_BEAM_VTX_B                  0x3CU
#define BH_PHYS_BEAM_VTX_A                  0xFFU
#define BH_PHYS_SHADOW_SCALE_VAL            0x37
#define BH_PHYS_FLASH_RGB_WHITE             0xFF

/* Union for converting between guest 32-bit addresses, function pointers, and typed pointers. */
typedef union BhPhysAddrConv {
    uintptr_t addr;
    void *ptr;
    const void *const_ptr;
    s16 *s16_ptr;
    s32 *s32_ptr;
    void (*part_fn)(s32 part_idx);
    void (*part_u8_fn)(u8 part_idx);
    void (*void_fn)(void);
} BhPhysAddrConv;

/* Bridge between bh_sdk.h's guRotateRPY symbol and binary guLookAtReflect. */
typedef void (*BhPhysRotateRpySdkFn)(void *m, f32 r, f32 p, f32 h);
typedef void (*BhPhysLookAtReflectFn)(
    void *m,
    void *lookat,
    f32 x_eye,
    f32 y_eye,
    f32 z_eye,
    f32 x_at,
    f32 y_at,
    f32 z_at,
    f32 x_up,
    f32 y_up,
    f32 z_up
);

typedef union BhPhysLookAtReflectBridge {
    BhPhysRotateRpySdkFn sdk_rotate_rpy_fn;
    BhPhysLookAtReflectFn lookat_reflect_fn;
} BhPhysLookAtReflectBridge;

/* Bridge for WeaponsAnd_084's real 13-argument hitbox registration ABI. */
typedef void (*BhPhysWeaponsVoidFn)(void);
typedef s32 (*BhPhysRegisterHitboxFn)(
    u8 kind,
    u16 hitbox_id,
    s16 pos_x,
    s16 pos_y,
    s16 pos_z,
    s32 param_5,
    s32 param_6,
    s32 param_7,
    s16 size_x,
    s16 size_y,
    s16 size_z,
    void (*hit_cb)(s16 arg0, s16 arg1),
    void (*destroy_cb)(s32 arg0, s16 arg1)
);

typedef union BhPhysWeaponsBridge {
    BhPhysWeaponsVoidFn void_fn;
    BhPhysRegisterHitboxFn register_hitbox_fn;
} BhPhysWeaponsBridge;

/* 3-axis signed 16-bit integer vector (0x06 bytes). */
typedef struct BhPhysVec3s {
    s16 x;
    s16 y;
    s16 z;
} BhPhysVec3s;

/* 3-axis floating-point vector (0x0C bytes). */
typedef struct BhPhysVec3f {
    f32 x;
    f32 y;
    f32 z;
} BhPhysVec3f;

/* 64-byte fixed-point RSP matrix block (4x4 32-bit words). */
typedef struct BhPhysMtxBytes {
    u32 words[16];
} BhPhysMtxBytes;

/* 8-byte RSP/RDP display list command pair. */
typedef struct BhPhysGfxCmd {
    u32 w0;
    u32 w1;
} BhPhysGfxCmd;

/* 16-byte N64 vertex record written to gBhState_0040. */
typedef struct BhPhysVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} BhPhysVtx;

/* 8-byte tractor/beam target coordinate record in gArenaWork_0519..0521. */
typedef struct BhPhysBeamTarget {
    s16 x;          /* 0x00: World X */
    s16 ground_y;   /* 0x02: Ground elevation Y */
    s16 z;          /* 0x04: World Z */
    s16 y;          /* 0x06: Entity Y (sentinel -0x8000 when inactive) */
} BhPhysBeamTarget;

/* 0x5C-byte dynamic vehicle/actor slot in gBhState_0011. */
typedef struct BhPhysVehicleSlot {
    s16 pos_x;           /* 0x00: World X position */
    s16 pos_y;           /* 0x02: World Y position */
    s16 pos_z;           /* 0x04: World Z position */
    s16 yaw;             /* 0x06: Hull facing yaw */
    u8 data_08[4];       /* 0x08..0x0B: Intermediate orientation fields */
    s16 slot_0C;         /* 0x0C: Detach/reset state (-2 for floating speed mode) */
    s16 move_yaw;        /* 0x0E: Velocity heading yaw */
    s16 pitch_10;        /* 0x10: Velocity pitch angle */
    s16 speed_fixed;     /* 0x12: Integer forward speed */
    u8 data_14[6];       /* 0x14..0x19: Intermediate motion fields */
    u8 type_id;          /* 0x1A: Index into 0x70-byte gArenaWork_0017 table */
    u8 slot_1B;          /* 0x1B: Reserved slot byte */
    s16 health;          /* 0x1C: Current hull integrity */
    s16 fade_timer_1E;   /* 0x1E: Sinking/visibility fade counter */
    u16 flags_20;        /* 0x20: Active, grounded, flash, and mount flags */
    u8 data_22[0x0E];    /* 0x22..0x2F: Intermediate vehicle state bytes */
    f32 vel_x;           /* 0x30: Linear X velocity */
    f32 vel_y;           /* 0x34: Linear Y velocity */
    f32 vel_z;           /* 0x38: Linear Z velocity */
    u8 data_3C[0x1C];    /* 0x3C..0x57: Intermediate vehicle timers and state */
    f32 world_speed;     /* 0x58: Floating-point linear speed */
} BhPhysVehicleSlot;

/* 0x70-byte vehicle archetype descriptor in gArenaWork_0017. */
typedef struct BhPhysVehicleType {
    u32 body_dl_addr;    /* 0x00: Primary body segmented display list */
    u8 data_04[0x08];    /* 0x04..0x0B: Leading archetype bytes */
    u16 cull_radius;     /* 0x0C: Visibility culling radius (gArenaWork_0018) */
    u8 data_0E[0x3E];    /* 0x0E..0x4B: Intermediate archetype fields */
    u32 flags_4C;        /* 0x4C: Rendering feature flags (bit 0x01000000 = shadow) */
    u8 data_50[0x03];    /* 0x50..0x52: Intermediate archetype bytes */
    u8 first_part_idx;   /* 0x53: Starting index into gGameData_0269 part table */
    u8 part_count;       /* 0x54: Number of articulated sub-parts */
    u8 data_55[0x09];    /* 0x55..0x5D: Intermediate archetype bytes */
    s8 shadow_off_x;     /* 0x5E: Signed shadow X offset (scaled x2) */
    s8 shadow_off_y;     /* 0x5F: Signed shadow Y offset (scaled x2) */
    s8 shadow_off_z;     /* 0x60: Signed shadow Z offset (scaled x2) */
    u8 data_61[0x02];    /* 0x61..0x62: Intermediate archetype bytes */
    u8 turret_part_a;    /* 0x63: Primary mounted turret part index */
    u8 turret_part_b;    /* 0x64: Secondary mounted turret part index */
    u8 data_65[0x0B];    /* 0x65..0x6F: Trailing archetype bytes */
} BhPhysVehicleType;

/* 0x10-byte vehicle sub-part / turret descriptor in gGameData_0269. */
typedef struct BhPhysModelPart {
    u32 dl_addr;         /* 0x00: Segmented display list address */
    u32 render_fn_addr;  /* 0x04: Part transform callback address */
    s16 pos_x;           /* 0x08: Local X translation */
    s16 pos_y;           /* 0x0A: Local Y translation */
    s16 pos_z;           /* 0x0C: Local Z translation */
    s16 flags;           /* 0x0E: Matrix push/pop and symmetry flags */
} BhPhysModelPart;

/* 0x18-byte grapple tether chain node in gArenaWork_0650. */
typedef struct BhPhysTetherNode {
    f32 pos_x;           /* 0x00: Node world X */
    f32 pos_y;           /* 0x04: Node world Y */
    f32 pos_z;           /* 0x08: Node world Z */
    f32 vel_x;           /* 0x0C: Node X velocity */
    f32 vel_y;           /* 0x10: Node Y velocity */
    f32 vel_z;           /* 0x14: Node Z velocity */
} BhPhysTetherNode;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_OPS_H */
