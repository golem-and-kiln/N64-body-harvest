#ifndef AI_ALIEN_HARVESTERS_FLOW_H
#define AI_ALIEN_HARVESTERS_FLOW_H

#include "common.h"

/* Part transform constants for vehicle and harvester sub-parts. */
#define BH_HARVESTER_FLOW_ANGLE_90          0x4000
#define BH_HARVESTER_FLOW_SCALE_UNIFORM_37  0x37
#define BH_HARVESTER_FLOW_WHEEL_PITCH_STEP  0x0D
#define BH_HARVESTER_FLOW_Z_OFFSET_MULT     2
#define BH_HARVESTER_FLOW_FLAG_SKIP_TILT    0x0002U

/* Union for converting 32-bit guest virtual addresses to host pointers without casts. */
typedef union BhHarvesterFlowAddrConv {
    uintptr_t addr;
    void *ptr;
} BhHarvesterFlowAddrConv;

/* Function pointer types for querying terrain slope via AlienHarvesters_090. */
typedef void (*BhHarvesterFlowSlopeVoidFn)(s16 *vehicle_pos, s16 heading, s32 span);
typedef s16 (*BhHarvesterFlowSlopeQueryFn)(s16 *vehicle_pos, s16 heading, s32 span);

/* Typed bridge for AlienHarvesters_090, which tail-calls Core_Routine_035 (s16) in binary. */
typedef union BhHarvesterFlowSlopeBridge {
    BhHarvesterFlowSlopeVoidFn void_fn;
    BhHarvesterFlowSlopeQueryFn query_fn;
} BhHarvesterFlowSlopeBridge;

/* 0x10-byte model part descriptor entry in gGameData_0269. */
typedef struct BhHarvesterFlowModelPart {
    u32 dl_addr;            /* 0x00: Segmented display list address */
    u32 render_fn_addr;     /* 0x04: Guest virtual address of part render callback */
    s16 pos_x;              /* 0x08: Local part X translation */
    s16 pos_y;              /* 0x0A: Local part Y translation */
    s16 pos_z;              /* 0x0C: Local part Z translation */
    s16 flags;              /* 0x0E: Part rendering flags */
} BhHarvesterFlowModelPart;

/* 0x5C-byte active vehicle/player slot pointed to by gBhState_0019. */
typedef struct BhHarvesterFlowPlayerSlot {
    s16 pos_x;              /* 0x00: World X position */
    s16 pos_y;              /* 0x02: World Y position */
    s16 pos_z;              /* 0x04: World Z position */
    s16 yaw;                /* 0x06: Facing yaw angle */
    s16 roll_offset_08;     /* 0x08: Roll bias subtracted/added to lateral slope */
    s16 pitch_offset_0A;    /* 0x0A: Pitch bias subtracted from longitudinal slope */
    u8 data_0C[6];          /* 0x0C..0x11: Intermediate vehicle state fields */
    s16 steer_input_12;     /* 0x12: Signed steering direction/input */
    u8 data_14[6];          /* 0x14..0x19: Intermediate vehicle state fields */
    u8 type_id;             /* 0x1A: Index into 0x70-byte gArenaWork_0017 archetype table */
    u8 data_1B[5];          /* 0x1B..0x1F: Intermediate vehicle state fields */
    u16 flags_20;           /* 0x20: Vehicle slot state bitmask (bit 0x0002 skips slope tilt) */
    s16 wheel_spin_22;      /* 0x22: Wheel/part oscillation factor scaled by step 0x0D */
    u8 data_24[0x38];       /* 0x24..0x5B: Remaining vehicle slot fields */
} BhHarvesterFlowPlayerSlot;

/* 0x70-byte vehicle archetype entry in gArenaWork_0017. */
typedef struct BhHarvesterFlowVehicleType {
    u8 data_00[0x34];       /* 0x00..0x33: Leading vehicle archetype fields */
    s16 slope_span_x;       /* 0x34: Lateral sampling span (gArenaWork_0830 base) */
    s16 slope_span_z;       /* 0x36: Longitudinal sampling span (gArenaWork_0831 base) */
    u8 data_38[0x38];       /* 0x38..0x6F: Remaining vehicle archetype fields */
} BhHarvesterFlowVehicleType;

#endif /* AI_ALIEN_HARVESTERS_FLOW_H */
