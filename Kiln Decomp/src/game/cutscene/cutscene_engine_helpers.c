/* Cutscene engine frame loop, display-list setup, collision map setup, door transition timing, and trigger bitmask helpers. */
#include "game_api.h"
#include "cutscene/cutscene_engine_helpers.h"

STATIC_ASSERT(sizeof(BhCsEngineGfxCmd) == 8, "BhCsEngineGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhCsEngineGridQuad) == 4, "BhCsEngineGridQuad must be 4 bytes");
STATIC_ASSERT(sizeof(BhCsEngineObjectEntry) == 0x48, "BhCsEngineObjectEntry must be 0x48 bytes");
STATIC_ASSERT(sizeof(BhCsEngineTriggerEntry) == 0x30, "BhCsEngineTriggerEntry must be 0x30 bytes");
STATIC_ASSERT(sizeof(BhCsEngineBuildingFlags) == 0x18, "BhCsEngineBuildingFlags must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhCsEngineVehicleType) == 0x70, "BhCsEngineVehicleType must be 0x70 bytes");

/* Converts a 32-bit virtual address integer into an opaque pointer without plain casts. */
static void *Cs_AddrToPtr(u32 addr) {
    BhCsEngineAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into its 32-bit virtual address integer without plain casts. */
static u32 Cs_PtrToAddr(void *ptr) {
    BhCsEngineAddrConv conv = { 0 };

    conv.ptr = ptr;
    return (u32)conv.addr;
}

/* Masks a pointer address to a 29-bit physical RDRAM address for RSP/RDP commands. */
static u32 Cs_K0PhysAddr(void *ptr) {
    return Cs_PtrToAddr(ptr) & BH_CS_ENG_K0_PHYS_MASK;
}

/* Appends one 8-byte display-list command to the active global display-list cursor. */
static void Cs_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = Cs_AddrToPtr(gBhState_0023);
    BhCsEngineGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhCsEngineGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Invokes BhWorld_TestBitmaskPair using its real two-argument signature. */
static s32 Cs_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    void *fn_raw = BhWorld_TestBitmaskPair;
    BhCsEngineBitmaskTestFn test_fn = fn_raw;

    return test_fn(group_idx, bit_idx);
}

u8 Cs_Task_012(void) {
    void *light_raw = &gCsData_0003;
    const u8 *light_bytes = light_raw;

    return light_bytes[0];
}

void Cs_Task_013(void) {
    void *era_raw = &gCsData_0014;
    s32 *era_offsets = era_raw;
    void *entry_raw = &gCsData_0015;
    s32 *entry_offsets = entry_raw;
    s32 total = 0;
    s32 idx = 0;
    s32 start_idx;
    s32 end_idx;

    while (era_offsets[idx] != BH_CS_ENG_SENTINEL_NEG1) {
        s32 count = era_offsets[idx];

        era_offsets[idx] = total;
        total += count;
        idx++;
    }

    total = 0;
    start_idx = era_offsets[gBhState_0004 - 1] * BH_CS_ENG_ERA_BANK_SCALE;
    end_idx = era_offsets[gBhState_0004] * BH_CS_ENG_ERA_BANK_SCALE;
    for (idx = start_idx; idx < end_idx; idx++) {
        s32 size = entry_offsets[idx];

        entry_offsets[idx] = total;
        total += size;
    }
}

void Cs_Task_014(void) {
    void *fb_raw = &gBhState_0269;
    const s32 *frame_buffers = fb_raw;
    s32 active_fb;
    u32 viewport_addr;
    u32 scissor_lr;

    osRecvMesg(&gBhState_0319, &gBhState_0302, BH_CS_ENG_MESG_BLOCK);
    Core_Routine_054(gBhState_0160);

    viewport_addr = Cs_PtrToAddr(gRomAsset_0019);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEMEM_VP, viewport_addr);
    Render_Routine_024();
    Render_Routine_025();

    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SP_DL, Cs_K0PhysAddr(&gBhConst_0180));
    Render_Routine_027();

    active_fb = frame_buffers[gBhConst_0050];
    if ((gCsData_0067 != 0U) && (gCsData_0221 == BH_CS_ENG_CAM_INDOOR_ORBIT)) {
        Cs_Task_015(active_fb, 10, 0, 30);
    } else if ((gBhState_0004 == BH_CS_ENG_ERA_GREECE) || (gBhState_0004 == BH_CS_ENG_ERA_AMERICA)) {
        Cs_Task_015(active_fb, 127, 67, 13);
    } else {
        Cs_Task_015(active_fb, 0, 25, 15);
    }

    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SP_DL, Cs_K0PhysAddr(&gBhConst_0181));
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEMEM_VP, viewport_addr);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_CLEAR_GEOM, BH_CS_ENG_GFX_CLEAR_GEOM_ALL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_GEOM, BH_CS_ENG_GFX_SET_GEOM_CS);

    scissor_lr = ((u32)(((s32)((f32)gBhState_0308 * 4.0f) & 0xFFF) << 12)) |
                 ((u32)((s32)((f32)gBhState_0309 * 4.0f) & 0xFFF));
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_SETSCISSOR, scissor_lr);

    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEWORD_NUML_0, BH_CS_ENG_GFX_NUML_POS);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEWORD_NUML_1, BH_CS_ENG_GFX_NUML_POS);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEWORD_NUML_2, BH_CS_ENG_GFX_NUML_NEG);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEWORD_NUML_3, BH_CS_ENG_GFX_NUML_NEG);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_A, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_B, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_C, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_D, BH_CS_ENG_GFX_SET_OTHR_H_D_VAL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_E, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SP_CLIP_RATIO_HI, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SP_NOP, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_F, BH_CS_ENG_GFX_SET_OTHR_H_F_VAL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_G, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SP_RDOTHER_L, BH_CS_ENG_GFX_SP_RDOTHER_L_VAL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEWORD_SEG, BH_CS_ENG_GFX_MOVEWORD_SEG_VAL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEMEM_L0, Cs_PtrToAddr(&gCsData_0003));
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEMEM_L1, Cs_PtrToAddr(&gCsData_0004));
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_MOVEMEM_L2, Cs_PtrToAddr(&gCsData_0002));
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_F, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_H, BH_CS_ENG_GFX_SET_OTHR_H_H_VAL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_I, BH_CS_ENG_GFX_SET_OTHR_H_I_VAL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_PIPESYNC, 0U);
}

void Cs_Task_015(s32 fb_addr, s32 red, s32 green, s32 blue) {
    u32 packed_rgba5551;
    u32 fill_rect_w0;

    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_PIPESYNC, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_A, BH_CS_ENG_GFX_CYC_FILL_VAL);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_SETCIMG_16_W, (u32)fb_addr & BH_CS_ENG_K0_PHYS_MASK);

    packed_rgba5551 = (u32)(((red << 8) & 0xF800) | ((green * 8) & 0x7C0) | ((blue >> 2) & 0x3E) | 1);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_SETFILLCOLOR, (packed_rgba5551 << 16) | packed_rgba5551);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_PIPESYNC, 0U);

    fill_rect_w0 = BH_CS_ENG_GFX_DP_FILLRECT |
                   (((u32)(gBhState_0308 - 1) & 0x3FFU) << 14) |
                   (((u32)gBhState_0309 & 0x3FFU) << 2);
    Cs_EmitGfxCmd(fill_rect_w0, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_SET_OTHR_H_A, 0U);
    Cs_EmitGfxCmd(BH_CS_ENG_GFX_DP_PIPESYNC, 0U);
}

void Cs_Task_016(void) {
    void *stages_raw = &gCsData_0109;
    u8 *stage_bytes = stages_raw;
    void *entries_raw = &gCsData_0169;
    const BhCsEngineTriggerEntry *entries = entries_raw;
    void *objs_raw;
    const BhCsEngineObjectEntry *objects;
    void *actor_raw = &gCsData_0193;
    BhCsEngineActorState *actor = actor_raw;
    s32 i;

    Cs_Task_218();

    gCsData_0117 = 0;
    gCsData_0127 = gBhState_0395;
    gCsData_0133 = 0;
    gCsData_0135 = 0;
    gCsData_0136 = 0;
    gCsData_0137 = 0;
    gCsData_0138 = 0;
    gCsData_0139 = 0;
    gCsData_0140 = 1;
    gCsData_0141 = 0;
    gCsData_0142 = 0;
    gCsData_0147 = 1;
    gCsData_0162 = 0;
    gCsData_0163 = 0;
    gCsData_0120 = 0;
    gCsData_0128 = 0;
    gCsData_0118 = 1;

    World_ClearBitmaskPair(0, 0);
    if (gBhState_0152 == 0) {
        for (i = 0; i < BH_CS_ENG_WFLAG_COUNT_8; i++) {
            s32 flag_idx = i + BH_CS_ENG_WFLAG_BASE_38;

            World_SetBitmaskPair(flag_idx >> 31, flag_idx);
        }
    }

    if ((gCsData_0116 & BH_CS_ENG_FLAG_ROOM_TRANSITION) == 0) {
        Cs_Task_013();
    }

    Cs_Task_008(&stage_bytes[gBhState_0395 * BH_CS_ENG_STAGE_STRIDE]);

    gCsData_0129 = 0;
    gCsFlt_0014 = 0.0f;

    Cs_Task_142();
    Cs_Task_117();
    Cs_Task_095();
    Cs_Task_017();

    if ((gCsData_0116 & BH_CS_ENG_FLAG_ROOM_TRANSITION) != 0) {
        const BhCsEngineTriggerEntry *entry = &entries[gCsData_0131];
        s32 half_depth;

        gCsData_0116 = BH_CS_ENG_STATE_ACTIVE;
        objs_raw = Cs_AddrToPtr(gCsData_0121);
        objects = objs_raw;
        half_depth = (s32)objects[entry->obj_idx].depth / 2;

        switch (entry->direction) {
        case BH_CS_ENG_DIR_NORTH:
            actor->yaw = BH_CS_ENG_YAW_NORTH;
            actor->pos_x = (f32)entry->pos_x;
            actor->pos_z = (f32)(half_depth + entry->pos_z + BH_CS_ENG_DOOR_SPAWN_MARGIN);
            break;

        case BH_CS_ENG_DIR_SOUTH:
            actor->yaw = BH_CS_ENG_YAW_SOUTH;
            actor->pos_x = (f32)entry->pos_x;
            actor->pos_z = (f32)((entry->pos_z - half_depth) - BH_CS_ENG_DOOR_SPAWN_MARGIN);
            break;

        case BH_CS_ENG_DIR_EAST:
            actor->yaw = BH_CS_ENG_YAW_EAST;
            actor->pos_x = (f32)(half_depth + entry->pos_x + BH_CS_ENG_DOOR_SPAWN_MARGIN);
            actor->pos_z = (f32)entry->pos_z;
            break;

        case BH_CS_ENG_DIR_WEST:
            actor->yaw = BH_CS_ENG_YAW_WEST;
            actor->pos_x = (f32)((entry->pos_x - half_depth) - BH_CS_ENG_DOOR_SPAWN_MARGIN);
            actor->pos_z = (f32)entry->pos_z;
            break;

        default:
            break;
        }
        return;
    }

    if (gBhState_0152 == 0) {
        void *door_raw = Cs_AddrToPtr(gCsData_0124);
        const BhCsEngineDoorState *door = door_raw;

        gCsData_0116 = BH_CS_ENG_FLAG_DOOR_ENTER;
        if (door->enter_sfx_id != BH_CS_ENG_SENTINEL_NEG1) {
            Audio_Routine_059((s16)door->enter_sfx_id);
        }
        gCsData_0129 = -(s32)((f32)door->enter_step * door->enter_duration);
        gCsData_0067 = 1U;
        return;
    }

    gCsData_0116 = BH_CS_ENG_STATE_ACTIVE;
    Cs_Task_026();
    gBhState_0152 = 0;
}

void Cs_Task_017(void) {
    void *grid_raw = &gCsData_0112;
    u8 *grid = grid_raw;
    void *cur_raw = &gCsData_0114;
    void *end_raw = &gCsData_0115;
    BhCsEngineGridQuad *cur = cur_raw;
    BhCsEngineGridQuad *end = end_raw;
    void *map_raw = &gCsData_0176;
    const u8 *map_data = map_raw;
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsEngineDoorState *door = door_raw;
    void *actor_raw = &gCsData_0193;
    BhCsEngineActorState *actor = actor_raw;
    s32 cols = gCsData_0110;
    s32 rows = gCsData_0111;
    s32 stride = cols + BH_CS_ENG_GRID_PAD;
    s32 row;
    s32 col;

    gCsData_0126 = 0;
    grid[0] = BH_CS_ENG_TILE_EMPTY;
    gCsData_0113 = (s8)BH_CS_ENG_TILE_EMPTY;
    while (cur < end) {
        cur->b0 = BH_CS_ENG_TILE_EMPTY;
        cur->b1 = BH_CS_ENG_TILE_EMPTY;
        cur->b2 = BH_CS_ENG_TILE_EMPTY;
        cur->b3 = BH_CS_ENG_TILE_EMPTY;
        cur++;
    }

    for (row = 0; row < rows; row++) {
        for (col = 0; col < cols; col++) {
            u8 raw_entry = map_data[(row * cols) + col];
            u8 tile_type;

            if (raw_entry == BH_CS_ENG_TILE_EMPTY) {
                continue;
            }

            tile_type = (u8)(raw_entry & BH_CS_ENG_TILE_TYPE_MASK);
            switch (tile_type) {
            case BH_CS_ENG_TILE_HALL_NS_A:
            case BH_CS_ENG_TILE_HALL_NS_B:
                grid[(stride * (row + 2)) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                grid[(stride * row) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_HALL_WE_A:
            case BH_CS_ENG_TILE_HALL_WE_B:
                grid[(stride * (row + 1)) + col] = BH_CS_ENG_GRID_CELL_BLOCKED;
                grid[(stride * (row + 1)) + col + 2] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_CORNER_NW:
                grid[(stride * (row + 1)) + col] = BH_CS_ENG_GRID_CELL_BLOCKED;
                grid[(stride * row) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_CORNER_SW:
                grid[(stride * (row + 1)) + col] = BH_CS_ENG_GRID_CELL_BLOCKED;
                grid[(stride * (row + 2)) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_CORNER_SE:
                grid[(stride * (row + 1)) + col + 2] = BH_CS_ENG_GRID_CELL_BLOCKED;
                grid[(stride * (row + 2)) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_CORNER_NE:
                grid[(stride * (row + 1)) + col + 2] = BH_CS_ENG_GRID_CELL_BLOCKED;
                grid[(stride * row) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_SOLID_24:
            case BH_CS_ENG_TILE_SOLID_25:
            case BH_CS_ENG_TILE_SOLID_26:
            case BH_CS_ENG_TILE_SOLID_27:
                grid[(stride * (row + 1)) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_DOOR_ENTRY: {
                s32 door_x = col * BH_CS_ENG_TILE_WORLD_SIZE;

                actor->pos_x = (f32)(door_x + door->start_x + BH_CS_ENG_TILE_WORLD_SIZE);
                grid[(stride * row) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                gCsData_0125 = door_x;
                gCsData_0126 = 1;
                break;
            }

            case BH_CS_ENG_TILE_WALL_N_A:
            case BH_CS_ENG_TILE_WALL_N_B:
            case BH_CS_ENG_TILE_WALL_N_C:
                grid[(stride * row) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_WALL_W_A:
            case BH_CS_ENG_TILE_WALL_W_B:
            case BH_CS_ENG_TILE_WALL_W_C:
                grid[(stride * (row + 1)) + col] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_WALL_S_A:
            case BH_CS_ENG_TILE_WALL_S_B:
            case BH_CS_ENG_TILE_WALL_S_C:
                grid[(stride * (row + 2)) + col + 1] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_WALL_E_A:
            case BH_CS_ENG_TILE_WALL_E_B:
            case BH_CS_ENG_TILE_WALL_E_C:
                grid[(stride * (row + 1)) + col + 2] = BH_CS_ENG_GRID_CELL_BLOCKED;
                break;

            case BH_CS_ENG_TILE_NOP_12:
            case BH_CS_ENG_TILE_NOP_13:
            case BH_CS_ENG_TILE_NOP_14:
            case BH_CS_ENG_TILE_NOP_15:
                break;

            default:
                osSyncPrintf("ERROR: inSetUpCollMap(): Invalid MapEntry %d\n", tile_type);
                break;
            }
        }
    }
}

void Cs_Task_018(void) {
    void *door_raw = Cs_AddrToPtr(gCsData_0124);
    const BhCsEngineDoorState *door = door_raw;

    if ((gCsData_0116 & BH_CS_ENG_FLAG_DOOR_ENTER) != 0) {
        if (gCsFlt_0014 == door->enter_duration) {
            gCsData_0116 = BH_CS_ENG_STATE_ACTIVE;
            if (door->enter_sfx_id != BH_CS_ENG_SENTINEL_NEG1) {
                Audio_Routine_059((s16)door->enter_end_sfx_id);
            }
            gCsFlt_0014 = 0.0f;
            osSyncPrintf("Enter Finished\n");
            return;
        }
        gCsData_0129 += door->enter_step;
        gCsFlt_0014 += 1.0f;
        return;
    }

    if ((gCsData_0116 & BH_CS_ENG_FLAG_DOOR_EXIT) != 0) {
        f32 timer = gCsFlt_0014;

        if (timer == door->exit_duration) {
            gCsData_0116 = BH_CS_ENG_FLAG_EXIT_DONE;
            osSyncPrintf("Exit Finished\n");
            gBhState_0307 = BH_CS_ENG_POST_EXIT_STATE;
            return;
        }
        if (timer == 0.0f) {
            Audio_Routine_059((s16)door->enter_sfx_id);
        }
        gCsFlt_0014 = timer + 1.0f;
        gCsData_0129 += door->exit_step;
    }
}

void Cs_Task_019(void) {
    void *visited_raw = &gBhState_0154;
    s32 *visited_mask = visited_raw;
    void *vtypes_raw = &gArenaWork_0101;
    const BhCsEngineVehicleType *vehicle_types = vtypes_raw;

    if (gBhState_0395 == BH_CS_ENG_STAGE_NONE) {
        return;
    }

    Cs_Task_223();
    Audio_Routine_038();
    Loader_LoadEraBank((u8)gBhState_0004, &gCsData_0108);
    gCsData_0246 = Loader_LoadAnimationBanks(&gCsData_0109, &gCsData_0243, &gCsData_0245,
                                             &gCsData_0247, (u8)gBhState_0004, &gCsData_0244);
    gCsData_0116 = BH_CS_ENG_STATE_ACTIVE;
    Cs_Task_016();
    Core_Routine_053(gBhState_0160);

    do {
        s32 state_flags;
        s32 fade_started;

        Core_Routine_030(0x1000);
        Core_Routine_030(0x8000);
        if (gBhState_0137 == BH_CS_ENG_SENTINEL_NEG1) {
            Core_Routine_030(0x800);
            Core_Routine_030(0x200);
            Core_Routine_030(0x100);
        }

        gCsData_0164 = 0;
        gCsData_0165 = 0;
        Cs_Task_014();

        state_flags = gCsData_0116;
        if ((state_flags & BH_CS_ENG_FLAG_UPDATE_SKIP) == 0) {
            Cs_Task_021();
            state_flags = gCsData_0116;
        }
        if ((state_flags & BH_CS_ENG_FLAG_SCRIPT_4000) != 0) {
            Cs_Task_097();
            Cs_Task_056();
            Cs_Task_057();
            Cs_Task_011();
            Cs_Task_220();
        }

        Cs_Task_118();
        Cs_Task_043();
        Cs_Task_098();
        Cs_Task_042();
        Cs_Task_219();
        Cs_Task_144();
        Cs_Task_234();
        Render_Routine_059();
        Render_Routine_037();
        BhDisplay_FinishFrameList();

        if ((gCsData_0116 & BH_CS_ENG_FLAG_PAUSE_TICK) == 0) {
            gCsData_0117 += 1;
        }

        if ((gCsData_0116 == BH_CS_ENG_STATE_ACTIVE) && (gCsData_0168 == BH_CS_ENG_HEAL_ROOM_STATE)) {
            void *player_raw = Cs_AddrToPtr(gBhState_0019);
            BhCsEnginePlayerVehicle *player = player_raw;
            u16 max_hp;

            player->health = (s16)(player->health + BH_CS_ENG_HEAL_STEP);
            max_hp = vehicle_types[player->type_id].max_health;
            if ((s32)max_hp < (s32)player->health) {
                player->health = (s16)max_hp;
            }
        }

        fade_started = gCsData_0162;
        if ((fade_started == 0) && ((gCsData_0116 & BH_CS_ENG_FLAG_FADE_MASK) != 0)) {
            Render_Routine_035(0, 0, 0, BH_CS_ENG_FADE_FRAMES);
            gCsData_0162 = 1;
            fade_started = 1;
        }
        if (fade_started != 0) {
            gCsData_0163 = Render_Routine_036();
        }

        if ((gCsData_0163 != 0) && ((gCsData_0116 & BH_CS_ENG_FLAG_ROOM_TRANSITION) != 0)) {
            visited_mask[gCsData_0127 / BH_CS_ENG_VISITED_BITS_PER_WORD] |=
                1 << (gCsData_0127 % BH_CS_ENG_VISITED_BITS_PER_WORD);
            Cs_Task_023();
            Cs_Task_096();
            Cs_Task_113();
            gBhState_0395 = (s32)gCsData_0132;
            Cs_Task_028();
            Cs_Task_022();
            Cs_Task_016();
            BhDisplay_ClearDefaultTask();
            BhDisplay_ClearDefaultTask();
        }

        if (gBhState_0067 == 0) {
            if (gBhState_0211 != 0) {
                gBhState_0211 -= 1;
            } else {
                gCsData_0116 |= BH_CS_ENG_FLAG_TIMEOUT_20000;
            }
        }
    } while ((gCsData_0163 == 0) && ((gCsData_0116 & BH_CS_ENG_FLAG_LOOP_EXIT_MASK) == 0));

    visited_mask[gCsData_0127 / BH_CS_ENG_VISITED_BITS_PER_WORD] |=
        1 << (gCsData_0127 % BH_CS_ENG_VISITED_BITS_PER_WORD);
    Cs_Task_028();
    Cs_Task_023();

    gBhState_0396 = 0;
    if (gCsData_0120 != 0) {
        Cs_Task_027();
        gBhState_0396 = 1;
    }

    if ((gCsData_0116 & BH_CS_ENG_FLAG_LOOP_EXIT_MASK) == 0) {
        BhDisplay_ClearDefaultTask();
        BhDisplay_ClearDefaultTask();
        BhDisplay_ClearDefaultTask();
        BhDisplay_ClearDefaultTask();
    } else {
        Render_Routine_028();
        BhDisplay_FinishFrameList();
        Render_Routine_028();
        BhDisplay_FinishFrameList();
        Render_Routine_028();
        BhDisplay_FinishFrameList();
    }

    Cs_Task_096();
    Cs_Task_113();
    Audio_Routine_037();

    if ((gCsData_0116 & BH_CS_ENG_FLAG_ABORT_2000) != 0) {
        gBhState_0396 = 1;
        gBhState_0068 = 0;
        return;
    }
    if ((gCsData_0116 & BH_CS_ENG_FLAG_ABORT_80000) != 0) {
        gBhState_0396 = 1;
        gBhState_0068 = BH_CS_ENG_EXIT_MODE_80000;
        return;
    }
    if ((gCsData_0116 & BH_CS_ENG_FLAG_SCRIPT_4000) != 0) {
        gBhState_0068 = BH_CS_ENG_EXIT_MODE_TIMEOUT;
        return;
    }
    if ((gCsData_0116 & BH_CS_ENG_FLAG_TIMEOUT_20000) != 0) {
        gBhState_0068 = BH_CS_ENG_EXIT_MODE_TIMEOUT;
        return;
    }

    if ((gBhState_0004 == BH_CS_ENG_ERA_SIBERIA) && (Cs_TestBitmaskPair(0, 1) != 0)) {
        World_SetBitmaskPair(0, 1);
    }
    gBhState_0068 = BH_CS_ENG_EXIT_MODE_DONE;
    gBhState_0307 = BH_CS_ENG_POST_EXIT_STATE;
}

s32 Cs_Task_020(void) {
    void *bld_raw = &gBhState_0016;
    const BhCsEngineBuildingFlags *buildings = bld_raw;
    u32 bld_mode;

    switch (gBhState_0004) {
    case BH_CS_ENG_ERA_JAVA:
        if (gCsData_0168 == BH_CS_ENG_ROOM_STATE_1) {
            bld_mode = (buildings[gBhState_0204].flags_00 >> BH_CS_ENG_BLD_MODE_SHIFT) & BH_CS_ENG_BLD_MODE_MASK;
            if (bld_mode == BH_CS_ENG_BLD_MODE_5) {
                return 1;
            }
        }
        return 0;

    case BH_CS_ENG_ERA_SIBERIA:
        if (gCsData_0168 == BH_CS_ENG_ROOM_STATE_1) {
            bld_mode = (buildings[gBhState_0204].flags_00 >> BH_CS_ENG_BLD_MODE_SHIFT) & BH_CS_ENG_BLD_MODE_MASK;
            if (bld_mode == BH_CS_ENG_BLD_MODE_8) {
                return 1;
            }
        }
        if (gCsData_0168 == BH_CS_ENG_ROOM_STATE_2) {
            bld_mode = (buildings[gBhState_0204].flags_00 >> BH_CS_ENG_BLD_MODE_SHIFT) & BH_CS_ENG_BLD_MODE_MASK;
            if ((bld_mode == BH_CS_ENG_BLD_MODE_10) || (bld_mode == BH_CS_ENG_BLD_MODE_6)) {
                return 1;
            }
        }
        return 0;

    case BH_CS_ENG_ERA_COMET:
        return 1;

    case BH_CS_ENG_ERA_GREECE:
    case BH_CS_ENG_ERA_AMERICA:
    default:
        return 0;
    }
}

void Cs_Task_021(void) {
    Comms_Routine_005();
    Cs_Task_018();
    Cs_Task_097();

    if (((gCsData_0116 & BH_CS_ENG_FLAG_NO_LIGHT_ALT) != 0) || (Cs_Task_020() != 0)) {
        Cs_Task_114();
    } else {
        Cs_Task_115();
    }

    Cs_Task_062();
    Cs_Task_056();
    Cs_Task_057();
    Cs_Task_024();
    Cs_Task_011();
    Cs_Task_065();
    Cs_Task_220();
}

void Cs_Task_022(void) {
    void *entries_raw = &gCsData_0169;
    BhCsEngineTriggerEntry *entries = entries_raw;
    s32 idx;

    for (idx = 0; idx < gCsData_0161; idx++) {
        BhCsEngineTriggerEntry *entry = &entries[idx];
        void *objs_raw = Cs_AddrToPtr(gCsData_0121);
        const BhCsEngineObjectEntry *objects = objs_raw;
        u8 obj_idx = entry->obj_idx;
        u8 flags_2e = entry->flags_2E;
        u32 obj_flags_40 = objects[obj_idx].flags_40;

        if ((((flags_2e & BH_CS_ENG_ENTRY_FLAG_2E_BIT0) != 0U) ||
             ((obj_flags_40 & BH_CS_ENG_OBJ_F40_AUTO_FIRE) != 0U)) &&
            ((obj_flags_40 & BH_CS_ENG_OBJ_F40_ACTIVATE) != 0U)) {
            entry->flags_2E = (u8)(flags_2e & ~BH_CS_ENG_ENTRY_FLAG_2E_BIT0);
            Cs_Task_054(idx, obj_idx);
        }
    }
}

void Cs_Task_023(void) {
    void *entries_raw = &gCsData_0169;
    BhCsEngineTriggerEntry *entries = entries_raw;
    void *objs_raw;
    const BhCsEngineObjectEntry *objects;
    void *stage_bits_raw = &gBhState_0153;
    s16 *stage_bits = stage_bits_raw;
    s16 *stage_mask;
    s32 idx;

    if (gCsData_0161 <= 0) {
        return;
    }

    objs_raw = Cs_AddrToPtr(gCsData_0121);
    objects = objs_raw;
    stage_mask = &stage_bits[gBhState_0395];

    for (idx = 0; idx < gCsData_0161; idx++) {
        BhCsEngineTriggerEntry *entry = &entries[idx];

        if ((objects[entry->obj_idx].flags_44 & BH_CS_ENG_OBJ_F44_CLEAR_BIT0) != 0U) {
            entry->flags_2E = (u8)(entry->flags_2E & ~BH_CS_ENG_ENTRY_FLAG_2E_BIT0);
        }
        if ((entry->flags_2E & BH_CS_ENG_ENTRY_FLAG_2E_BIT0) != 0U) {
            *stage_mask = (s16)((s32)*stage_mask | (1 << idx));
        } else {
            *stage_mask = (s16)((s32)*stage_mask & ~(1 << idx));
        }
    }
}
