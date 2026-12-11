#ifndef FRONTEND_FRONTEND_RENDER_DISPATCH_H
#define FRONTEND_FRONTEND_RENDER_DISPATCH_H

#include "common.h"
#include "types/bh_structs.h"

/* Language and sentinel constants referenced by frontend effect dispatch. */
#define BH_FE_DISPATCH_LANG_GERMAN      2
#define BH_FE_DISPATCH_QUAD_NONE        0xFFU
#define BH_FE_DISPATCH_RING_LIST_ID     0x93U
#define BH_FE_DISPATCH_SLOT_COUNT       0x96
#define BH_FE_DISPATCH_SLOT_KIND_MODEL  1U
#define BH_FE_DISPATCH_SLOT_KIND_SPARKS 0x0AU

/* Particle effect type IDs passed to Fe_Task_192. */
#define BH_FE_DISPATCH_FX_TYPE_00       0U
#define BH_FE_DISPATCH_FX_TYPE_0A       0x0AU
#define BH_FE_DISPATCH_FX_TYPE_0C       0x0CU
#define BH_FE_DISPATCH_FX_TYPE_0E       0x0EU
#define BH_FE_DISPATCH_FX_TYPE_0F       0x0FU
#define BH_FE_DISPATCH_FX_TYPE_10       0x10U
#define BH_FE_DISPATCH_FX_TYPE_11       0x11U
#define BH_FE_DISPATCH_FX_0E_SIZE       0x46U

/* Spark, burst, and debris parameters for Fe_Task_216 dispatch cases. */
#define BH_FE_DISPATCH_DEBRIS_A_LIFE    0xA0U
#define BH_FE_DISPATCH_DEBRIS_A_SPEED   0x0F
#define BH_FE_DISPATCH_DEBRIS_A_SCALE   0x32U
#define BH_FE_DISPATCH_DEBRIS_C_LIFE    0xF0U
#define BH_FE_DISPATCH_DEBRIS_C_RGB_R   0xC8U
#define BH_FE_DISPATCH_DEBRIS_C_RGB_G   0xA0U
#define BH_FE_DISPATCH_DEBRIS_C_RGB_B   0x0AU
#define BH_FE_DISPATCH_DEBRIS_F_LIFE    0x8CU
#define BH_FE_DISPATCH_DEBRIS_F_SPEED   0x28
#define BH_FE_DISPATCH_DEBRIS_F_SCALE   0x64U

#define BH_FE_DISPATCH_BURST_AB_SPEED   0x1EU
#define BH_FE_DISPATCH_BURST_A_LIFE     9U
#define BH_FE_DISPATCH_BURST_A_SPREAD   0xFAU
#define BH_FE_DISPATCH_BURST_A_R        0x55U
#define BH_FE_DISPATCH_BURST_B_LIFE     7U
#define BH_FE_DISPATCH_BURST_B_SPREAD   0x8CU
#define BH_FE_DISPATCH_BURST_B_R        0x73U
#define BH_FE_DISPATCH_BURST_B_B        0x0AU
#define BH_FE_DISPATCH_BURST_ALPHA      0xDCU

#define BH_FE_DISPATCH_BURST_C_SPEED    0xFAU
#define BH_FE_DISPATCH_BURST_C_LIFE     0x1DU
#define BH_FE_DISPATCH_BURST_C_SPREAD   0x1EU

#define BH_FE_DISPATCH_SPARK_ALT_G      0x78U
#define BH_FE_DISPATCH_SPARK_ALT_B      0x5AU
#define BH_FE_DISPATCH_SPARK_STD_G      0xE6U
#define BH_FE_DISPATCH_SPARK_STD_B      0x32U

#define BH_FE_DISPATCH_FX142_LIFE_SHORT 0xB4
#define BH_FE_DISPATCH_FX142_LIFE_MID   0x190
#define BH_FE_DISPATCH_FX142_LIFE_LONG  0xD48

/* Camera and RSP/RDP display list constants for Fe_Task_217. */
#define BH_FE_DISPATCH_CAM_FAR_PLANE    2500.0f
#define BH_FE_DISPATCH_CAM_MTX_SCALE    1.0f
#define BH_FE_DISPATCH_MTX_BYTES        0x40
#define BH_FE_DISPATCH_PHYS_MASK        0x1FFFFFFFU

#define BH_FE_DISPATCH_GFX_MTX_MV_LOAD  0x01010040U
#define BH_FE_DISPATCH_GFX_MTX_MV_MUL   0x01020040U
#define BH_FE_DISPATCH_GFX_MTX_PROJ_LD  0x01030040U
#define BH_FE_DISPATCH_GFX_LOAD_UCODE   0xAF0007FFU
#define BH_FE_DISPATCH_GFX_RDPHALF_1    0xB4000000U
#define BH_FE_DISPATCH_GFX_CLEAR_GEOM   0xB6000000U
#define BH_FE_DISPATCH_GFX_SET_GEOM     0xB7000000U
#define BH_FE_DISPATCH_GFX_OTHERMODE_L  0xB900031DU
#define BH_FE_DISPATCH_GFX_OTHERMODE_H  0xBA001402U
#define BH_FE_DISPATCH_GFX_PERSPNORM    0xBC00000EU
#define BH_FE_DISPATCH_GFX_RDPPIPESYNC  0xE7000000U
#define BH_FE_DISPATCH_GFX_SETCOMBINE_H 0xFCFFFFFFU
#define BH_FE_DISPATCH_GFX_SETCOMBINE_L 0xFFFE793CU
#define BH_FE_DISPATCH_GFX_GEOM_BITS    0x00000205U
#define BH_FE_DISPATCH_GFX_RMODE_BITS   0x00507858U
#define BH_FE_DISPATCH_GFX_ALL_BITS     0xFFFFFFFFU

/* Dispatch opcodes stored in BhFeDispatchEntry.op (Fe_Task_216). */
typedef enum BhFeDispatchOp {
    BH_FE_OP_START_TRAIL        = 0,
    BH_FE_OP_STOP_TRAIL         = 1,
    BH_FE_OP_SPAWN_DEBRIS_A     = 2,
    BH_FE_OP_SET_OVERLAY_QUADS  = 3,
    BH_FE_OP_SPAWN_BURST_A      = 4,
    BH_FE_OP_SPAWN_BURST_B      = 5,
    BH_FE_OP_CLEAR_RINGS        = 6,
    BH_FE_OP_SPAWN_SPARK        = 7,
    BH_FE_OP_SPAWN_EXPLOSION    = 8,
    BH_FE_OP_SPAWN_COLORED_FX   = 9,
    BH_FE_OP_SPAWN_DEBRIS_B     = 10,
    BH_FE_OP_CLEAR_OVERLAY_QUAD = 11,
    BH_FE_OP_SPAWN_FX_0A        = 12,
    BH_FE_OP_SPAWN_FX_0C        = 13,
    BH_FE_OP_SPAWN_DEBRIS_C     = 14,
    BH_FE_OP_SET_ALT_SPARK_MODE = 15,
    BH_FE_OP_CLR_ALT_SPARK_MODE = 16,
    BH_FE_OP_SPAWN_FX_0E        = 17,
    BH_FE_OP_SPAWN_BEAM         = 18,
    BH_FE_OP_SPAWN_BURST_C      = 19,
    BH_FE_OP_SPAWN_FX_0F        = 20,
    BH_FE_OP_SPAWN_FX_10        = 21,
    BH_FE_OP_ENABLE_MODE_0247_A = 22,
    BH_FE_OP_DISABLE_MODE_0247  = 23,
    BH_FE_OP_SPAWN_FX_11        = 24,
    BH_FE_OP_RESET_FX_STATE     = 25,
    BH_FE_OP_SPAWN_DEBRIS_D     = 26,
    BH_FE_OP_ENABLE_MODE_0247_B = 27,
    BH_FE_OP_SPAWN_DEBRIS_E     = 28,
    BH_FE_OP_SPAWN_DEBRIS_F     = 29
} BhFeDispatchOp;

/* Sub-modes for BH_FE_OP_SPAWN_EXPLOSION selected by param_0A.word. */
typedef enum BhFeExplosionMode {
    BH_FE_EXPLOSION_DEFAULT     = 0,
    BH_FE_EXPLOSION_VARIANT_A   = 1,
    BH_FE_EXPLOSION_ALT_FLAG    = 2,
    BH_FE_EXPLOSION_VARIANT_B   = 3
} BhFeExplosionMode;

/* Cast-free union for converting guest addresses and pointers. */
typedef union BhFeDispatchConv {
    uintptr_t addr;
    void *ptr;
} BhFeDispatchConv;

/* Union bridging bh_sdk.h guRotate/guPerspective declarations to binary libultra functions. */
typedef union BhFeDispatchSdkBridge {
    void (*sdk_rotate_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*sdk_persp_fn)(void *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near_z, f32 far_z, f32 scale);
    void (*lookat_fn)(void *m, f32 x_eye, f32 y_eye, f32 z_eye, f32 x_at, f32 y_at, f32 z_at, f32 x_up, f32 y_up, f32 z_up);
} BhFeDispatchSdkBridge;

/* 64-bit RSP/RDP display list command pair emitted into gBhState_0023. */
typedef struct BhFeDispatchGfxCmd {
    u32 word0;
    u32 word1;
} BhFeDispatchGfxCmd;

/* Scripted frontend effect event table entry in gFeData_0118 (0x10 bytes). */
typedef struct BhFeDispatchEntry {
    u8 op;                  /* 0x00: Dispatch opcode (BhFeDispatchOp). */
    u8 trail_id;            /* 0x01: Trail group ID saved by BH_FE_OP_START_TRAIL. */
    s16 x;                  /* 0x02: World/effect X position. */
    s16 y;                  /* 0x04: World/effect Y position. */
    s16 z;                  /* 0x06: World/effect Z position. */
    union {
        s16 word;           /* 0x08: Signed 16-bit parameter (index, velocity X, size). */
        u16 uword;          /* 0x08: Unsigned 16-bit parameter (explosion power). */
        struct {
            u8 hi_08;       /* 0x08: Upper byte when 0x08..0x09 is split by byte. */
            s8 dir_x;       /* 0x09: Signed X direction/velocity byte. */
        } bytes;
    } param_08;
    union {
        s16 word;           /* 0x0A: Signed 16-bit parameter (velocity Y or mode). */
        struct {
            u8 hi_0A;       /* 0x0A: Upper byte of 0x0A..0x0B pair. */
            u8 val;         /* 0x0B: Trail stop flag or red color channel. */
        } bytes;
    } param_0A;
    union {
        s16 word;           /* 0x0C: Signed 16-bit parameter (velocity Z or target Z). */
        struct {
            u8 hi_0C;       /* 0x0C: Upper byte of 0x0C..0x0D pair. */
            u8 val;         /* 0x0D: Green color channel. */
        } bytes;
    } param_0C;
    union {
        s16 word;           /* 0x0E: Signed 16-bit parameter (color index, life, or count). */
        struct {
            u8 hi_0E;       /* 0x0E: Upper byte of 0x0E..0x0F pair. */
            u8 val;         /* 0x0F: Blue color channel. */
        } bytes;
    } param_0E;
} BhFeDispatchEntry;

/* Frontend camera/view descriptor referenced by guest pointer gFeData_0204. */
typedef struct BhFeCameraView {
    u32 state_00;           /* 0x00: Camera header word 0. */
    u32 state_04;           /* 0x04: Camera header word 1. */
    u32 state_08;           /* 0x08: Camera header word 2. */
    u32 state_0C;           /* 0x0C: Camera header word 3. */
    Vec3f eye;              /* 0x10: Camera eye position. */
    Vec3f at;               /* 0x1C: Camera look-at target position. */
    Vec3f up;               /* 0x28: Camera up vector. */
    s16 param_34;           /* 0x34: Camera auxiliary parameter at 0x34. */
    s16 param_36;           /* 0x36: Camera auxiliary parameter at 0x36. */
    s16 param_38;           /* 0x38: Camera auxiliary parameter at 0x38. */
    s16 fov_y;              /* 0x3A: Vertical field-of-view angle in degrees. */
    s16 param_3C;           /* 0x3C: Camera auxiliary parameter at 0x3C. */
    s16 slot_3E;            /* 0x3E: Trailing halfword alignment slot. */
} BhFeCameraView;

/* Effect emitter slot descriptor in the 150-entry table at gFeData_0272 (0x0C bytes). */
typedef struct BhFeDispatchSlot {
    u8 kind;                /* 0x00: Emitter slot kind (1 = model/particle list, 10 = sparks). */
    u8 slot_01;             /* 0x01: Reserved slot byte. */
    s16 param_02;           /* 0x02: Per-slot configuration parameter. */
    u8 node_count;          /* 0x04: Active linked node count. */
    u8 slot_05;             /* 0x05: Reserved alignment byte. */
    s16 head_node;          /* 0x06: Head node index. */
    s16 tail_node;          /* 0x08: Tail node index. */
    s16 slot_0A;            /* 0x0A: Trailing halfword field. */
} BhFeDispatchSlot;

#endif /* FRONTEND_FRONTEND_RENDER_DISPATCH_H */
