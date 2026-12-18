#ifndef VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_CORE_H
#define VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_CORE_H

#include "common.h"

/* Game loop mode and arena state bitmasks checked during vehicle part updates. */
#define BH_VEH_GAME_STATE_PLAYING       1
#define BH_VEH_FLAG_BEACON_ACTIVE       0x00000400U
#define BH_VEH_FLAG_BEACON_ALT_COLOR    0x40000000U
#define BH_VEH_FLAG_PLUME_EXTRA_BURST   0x02000000U

/* Part animation, scale, and fixed-point angle constants. */
#define BH_VEH_SPIN_MULT                0x03E8U
#define BH_VEH_SPIN_MASK                0x1FFFU
#define BH_VEH_OSCILLATE_AMP            (-0x0A28)
#define BH_VEH_OSCILLATE_SHIFT          11
#define BH_VEH_ANGLE_U16_MASK           0xFFFFU
#define BH_VEH_ANGLE_90                 0x4000U
#define BH_VEH_PART_SCALE_3A1           0x03A1
#define BH_VEH_TRIG_SCALE               32768.0
#define BH_VEH_DIR_BYTE_SCALE           127.0f

/* Local-space matrix probe coordinates and mount offsets. */
#define BH_VEH_BEACON_LOCAL_X           160.0f
#define BH_VEH_BEACON_LOCAL_Y           134.0f
#define BH_VEH_BEACON_LOCAL_Z           (-10.0f)
#define BH_VEH_BASIS_PROBE_LEN          4096.0f
#define BH_VEH_MOUNT_LOCAL_Y            (-34.0f)

/* Particle spurt and audio parameters emitted by VehiclePhysics_002. */
#define BH_VEH_SPARK_VEL_Y              (-10)
#define BH_VEH_SPARK_SPEED              0x1EU
#define BH_VEH_SPARK_SCALE              5U
#define BH_VEH_SPARK_BURST              2U
#define BH_VEH_SPARK_SPREAD             5U
#define BH_VEH_SPARK_R_PRIMARY          0xC8U
#define BH_VEH_SPARK_G_PRIMARY          0x46U
#define BH_VEH_SPARK_B_PRIMARY          0x1EU
#define BH_VEH_SPARK_R_ALT              0x1EU
#define BH_VEH_SPARK_G_ALT              0xC8U
#define BH_VEH_SPARK_B_ALT              0x46U

#define BH_VEH_PLUME_VEL_Y              0x50
#define BH_VEH_PLUME_SPEED              0x78U
#define BH_VEH_PLUME_SCALE              6U
#define BH_VEH_PLUME_BURST_A            4U
#define BH_VEH_PLUME_BURST_B            0x14U
#define BH_VEH_PLUME_SPREAD             0x64U
#define BH_VEH_ALPHA_FULL               0xFFU

#define BH_VEH_SFX_BEACON_A             0x00AB
#define BH_VEH_SFX_BEACON_B             0x00D4

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhVehAddrConv {
    uintptr_t addr;
    void *ptr;
} BhVehAddrConv;

/*
 * Union bridge for mismatched libultra declarations in bh_sdk.h:
 * - guMtxCatL maps to the binary's 7-arg point-transform helper.
 * - guAlign maps to the binary's 3-arg matrix concatenation helper.
 */
typedef union BhVehSdkBridge {
    void (*sdk_mtx_cat_fn)(void *m, void *n, void *res);
    void (*mtx_xfm_fn)(void *mtx, f32 x, f32 y, f32 z, f32 *out_x, f32 *out_y, f32 *out_z);
    void (*sdk_align_fn)(void *m, f32 a, f32 x, f32 y, f32 z);
    void (*mtx_cat_fn)(void *res, void *m, void *n);
} BhVehSdkBridge;

/* 0x10-byte model part descriptor entry in gGameData_0269. */
typedef struct BhVehModelPart {
    u32 dl_addr;            /* 0x00: Segmented display list address */
    u32 render_fn_addr;     /* 0x04: Guest virtual address of part render callback */
    s16 pos_x;              /* 0x08: Local part X translation */
    s16 pos_y;              /* 0x0A: Local part Y translation */
    s16 pos_z;              /* 0x0C: Local part Z translation */
    s16 flags;              /* 0x0E: Part rendering flags */
} BhVehModelPart;

/* Leading fields of the active player/vehicle slot pointed to by gBhState_0019. */
typedef struct BhVehPlayerSlot {
    s16 pos_x;              /* 0x00: World X position */
    s16 pos_y;              /* 0x02: World Y position */
    s16 pos_z;              /* 0x04: World Z position */
    s16 yaw;                /* 0x06: Facing yaw angle */
    u8 data_08[6];          /* 0x08..0x0D: Intermediate vehicle state fields */
    s16 pitch_0E;           /* 0x0E: Orientation pitch angle */
} BhVehPlayerSlot;

#endif /* VEHICLES_VEHICLE_PHYSICS_AND_TURRETS_CORE_H */
