/* Frontend inventory menu loop and title/intro 3D movie cutscene, camera, and lighting sequencer. */
#include "game_api.h"
#include "frontend/title_and_menus_ops.h"

STATIC_ASSERT(sizeof(TitleAndMenusBhFeOpsGfxCmd) == 8, "BhFeOpsGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeOpsLookAtPair) == 0x20, "BhFeOpsLookAtPair must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhFeOpsEraItemRow) == 0x68, "BhFeOpsEraItemRow must be 0x68 bytes");
STATIC_ASSERT(sizeof(BhFeOpsWindow) == 0x2A, "BhFeOpsWindow must be 0x2A bytes");
STATIC_ASSERT(offsetof(BhFeOpsWindow, focus_state) == 0x1C, "BhFeOpsWindow.focus_state must be at 0x1C");
STATIC_ASSERT(sizeof(BhFeOpsRgbColor) == 3, "BhFeOpsRgbColor must be 3 bytes");
STATIC_ASSERT(sizeof(BhFeOpsLightSlot) == 0x1C, "BhFeOpsLightSlot must be 0x1C bytes");
STATIC_ASSERT(sizeof(BhFeOpsAmbientCtrl) == 0x18, "BhFeOpsAmbientCtrl must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhFeOpsLightAnimDesc) == 0x0C, "BhFeOpsLightAnimDesc must be 0x0C bytes");
STATIC_ASSERT(sizeof(BhFeOpsAnimPart) == 0x40, "BhFeOpsAnimPart must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhFeSceneActorSlot) == 0x2C, "BhFeSceneActorSlot must be 0x2C bytes");
STATIC_ASSERT(sizeof(BhFeCamKeyframe) == 0x18, "BhFeCamKeyframe must be 0x18 bytes");
STATIC_ASSERT(sizeof(BhFeCamTrackHeader) == 8, "BhFeCamTrackHeader must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeCamSnapshot) == 0x20, "BhFeCamSnapshot must be 0x20 bytes");
STATIC_ASSERT(sizeof(BhFeOpsCameraView) == 0x40, "BhFeOpsCameraView must be 0x40 bytes");
STATIC_ASSERT(sizeof(BhFeMovieEvent) == 8, "BhFeMovieEvent must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeMovieClipEntry) == 8, "BhFeMovieClipEntry must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeSlotOverrideEntry) == 8, "BhFeSlotOverrideEntry must be 8 bytes");
STATIC_ASSERT(sizeof(BhFeSegmentPatchEntry) == 8, "BhFeSegmentPatchEntry must be 8 bytes");

/* Converts a 32-bit guest address into a generic pointer without a pointer cast. */
static void *Fe_TitleOpsAddrToPtr(u32 addr) {
    BhFeTitleOpsValConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a generic pointer into a 32-bit guest address word without a pointer cast. */
static u32 Fe_TitleOpsPtrToAddr(const void *ptr) {
    BhFeTitleOpsValConv conv = { 0 };
    void *non_const_raw = NULL;

    bcopy(&ptr, &non_const_raw, sizeof(non_const_raw));
    conv.ptr = non_const_raw;
    return conv.u32_val;
}

/* Appends one 64-bit RSP/RDP command pair to the active display list cursor. */
static void Fe_TitleOpsEmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = Fe_TitleOpsAddrToPtr(gBhState_0023);
    TitleAndMenusBhFeOpsGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(TitleAndMenusBhFeOpsGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Invokes BhWorld_TestBitmaskPair using its two-argument ABI. */
static u8 Fe_TestInventoryBit(s32 group_idx, s32 bit_idx) {
    BhFeTitleOpsFnBridge bridge;

    bridge.raw_void_fn = BhWorld_TestBitmaskPair;
    return (u8)bridge.bitmask_test_fn(group_idx, bit_idx);
}

/* Sets the focus_state field of the window identified by window_id. */
static void Fe_SetWindowFocus(s16 window_id, u8 focus_state) {
    void *win_raw = Fe_Task_003(window_id);
    BhFeOpsWindow *win = win_raw;

    win->focus_state = focus_state;
}

s32 Fe_Task_074(void) {
    void *weapons_raw = &gFeData_0172;
    u8 *weapons_unlocked = weapons_raw;
    void *era_rows_raw = &gFeData_0012;
    const BhFeOpsEraItemRow *era_rows = era_rows_raw;
    void *gadgets_raw = &gBhState_0172;
    const u8 *gadgets_unlocked = gadgets_raw;
    s16 prev_selection = 0;
    s16 exit_timer = BH_FE_INV_EXIT_IDLE;
    s32 bg_ready = 0;
    s16 input_delay = 0;
    s16 slot_idx;

    gBhState_0068 = BH_FE_INV_PAUSE_MODE;
    Fe_Task_009();
    gFeData_0191 = BH_FE_INV_WIN_CONFIRM;
    gFeData_0190 = gFeData_0191;
    gFeData_0049 = 0U;
    Render_Routine_046();
    gFeData_0195 = 0;
    gFeData_0194 = 0;
    gFeData_0196 = 0;

    for (slot_idx = 0; slot_idx < BH_FE_INV_WEAPON_UNLOCK_BITS; slot_idx++) {
        weapons_unlocked[slot_idx] = Fe_TestInventoryBit(slot_idx >> 31, slot_idx);
    }
    weapons_unlocked[BH_FE_INV_WEAPON_SLOT_MULTI_A] = gBhState_0197;
    weapons_unlocked[BH_FE_INV_WEAPON_SLOT_MULTI_B] = (u8)(s8)gBhState_0198;

    for (slot_idx = 0; slot_idx < BH_FE_INV_WEAPON_SLOT_COUNT; slot_idx++) {
        osSyncPrintf("Tesking key %d,  result = %d \n", slot_idx, Fe_TestInventoryBit(slot_idx >> 31, slot_idx));
        if ((weapons_unlocked[slot_idx] != 0U) && (era_rows[gBhState_0004].entries[slot_idx].item_ref != 0)) {
            gFeData_0194 = slot_idx;
            break;
        }
    }

    for (slot_idx = BH_FE_INV_GADGET_SLOT_COUNT - 1; slot_idx >= 0; slot_idx--) {
        if (gadgets_unlocked[slot_idx] != 0U) {
            gFeData_0195 = slot_idx;
            break;
        }
    }

    do {
        Render_Routine_028();
        Core_Routine_054(0U);
        Render_Routine_026(0U, 0U, 0U, 0, BH_FE_INV_SCREEN_H_MAX);
        Comms_Routine_009(0);

        if ((gFeData_0049 >= BH_FE_INV_ANIM_START_TICK) && (gFeData_0049 < BH_FE_INV_TICK_CAP)) {
            Fe_Task_016(
                BH_FE_INV_WIN_FRAME_BASE,
                BH_FE_INV_ANIM_WIN_COUNT,
                (s16)(gFeData_0049 - BH_FE_INV_ANIM_OFFSET_TICKS)
            );
        }

        if ((gFeData_0049 >= BH_FE_INV_INPUT_READY_TICK) && (exit_timer == BH_FE_INV_EXIT_IDLE)) {
            Fe_Task_018(BH_FE_INV_WIN_PANEL, prev_selection);
            Fe_Task_019();

            if (input_delay < BH_FE_INV_INPUT_DELAY_FRAMES) {
                input_delay += 1;
            } else if (Core_Routine_031(0, BH_FE_INV_BTN_ACCEPT_MASK) != 0) {
                prev_selection = (s16)(gFeData_0190 - BH_FE_INV_WIN_PANEL);
                osSyncPrintf(
                    "WindowSelection=%d,  INVENTORY_WINDOW=%d, Done=%d\n",
                    gFeData_0190,
                    (u32)BH_FE_INV_WIN_PANEL,
                    (u32)prev_selection
                );

                if ((u32)prev_selection < BH_FE_INV_WIN_SPAN_MAX) {
                    switch (gFeData_0190) {
                    case BH_FE_INV_WIN_CONFIRM:
                        exit_timer = BH_FE_INV_EXIT_DELAY_FRAMES;
                        osSyncPrintf("*******************InventorySelect=%d, \n", gBhState_0390);
                        break;
                    case BH_FE_INV_WIN_LEFT_TAB:
                        input_delay = 0;
                        Fe_Task_007(BH_FE_INV_WIN_RIGHT_TAB);
                        Fe_Task_007(BH_FE_INV_WIN_CONFIRM);
                        Fe_Task_005(BH_FE_INV_WIN_LEFT_DETAIL);
                        Fe_Task_005(BH_FE_INV_WIN_LEFT_SUB);
                        gFeData_0190 = BH_FE_INV_WIN_LEFT_SUB;
                        Fe_SetWindowFocus(BH_FE_INV_WIN_LEFT_TAB, BH_FE_INV_FOCUS_FADE);
                        Audio_Routine_059(BH_FE_INV_SFX_CONFIRM);
                        break;
                    case BH_FE_INV_WIN_RIGHT_TAB:
                        input_delay = 0;
                        Fe_Task_007(BH_FE_INV_WIN_LEFT_TAB);
                        Fe_Task_007(BH_FE_INV_WIN_CONFIRM);
                        Fe_Task_005(BH_FE_INV_WIN_RIGHT_DETAIL);
                        Fe_Task_005(BH_FE_INV_WIN_RIGHT_SUB);
                        Fe_SetWindowFocus(BH_FE_INV_WIN_RIGHT_TAB, BH_FE_INV_FOCUS_FADE);
                        gFeData_0190 = BH_FE_INV_WIN_RIGHT_SUB;
                        Audio_Routine_059(BH_FE_INV_SFX_CONFIRM);
                        break;
                    case BH_FE_INV_WIN_LEFT_SUB:
                        input_delay = 0;
                        Fe_Task_007(BH_FE_INV_WIN_LEFT_DETAIL);
                        Fe_Task_007(BH_FE_INV_WIN_LEFT_SUB);
                        Fe_Task_005(BH_FE_INV_WIN_RIGHT_TAB);
                        Fe_Task_005(BH_FE_INV_WIN_CONFIRM);
                        gFeData_0190 = BH_FE_INV_WIN_LEFT_TAB;
                        Fe_SetWindowFocus(BH_FE_INV_WIN_LEFT_TAB, BH_FE_INV_FOCUS_ACTIVE);
                        prev_selection = 0;
                        Audio_Routine_059(BH_FE_INV_SFX_CONFIRM);
                        break;
                    case BH_FE_INV_WIN_RIGHT_SUB:
                        input_delay = 0;
                        Fe_Task_007(BH_FE_INV_WIN_RIGHT_DETAIL);
                        Fe_Task_007(BH_FE_INV_WIN_RIGHT_SUB);
                        Fe_Task_005(BH_FE_INV_WIN_LEFT_TAB);
                        Fe_Task_005(BH_FE_INV_WIN_CONFIRM);
                        gFeData_0190 = BH_FE_INV_WIN_RIGHT_TAB;
                        Fe_SetWindowFocus(BH_FE_INV_WIN_RIGHT_TAB, BH_FE_INV_FOCUS_ACTIVE);
                        prev_selection = 0;
                        Audio_Routine_059(BH_FE_INV_SFX_CONFIRM);
                        break;
                    default:
                        break;
                    }
                } else {
                    gFeData_0190 = gFeData_0191;
                }
            }
        }

        if (gFeData_0049 >= BH_FE_INV_ANIM_START_TICK) {
            Fe_Task_029();
        }
        Render_Routine_059();

        if (gFeData_0049 < BH_FE_INV_TICK_CAP) {
            gFeData_0049 += 1U;
        }
        if (exit_timer == BH_FE_INV_EXIT_DELAY_FRAMES) {
            Audio_Routine_059(BH_FE_INV_SFX_CONFIRM);
            Fe_Task_007(BH_FE_INV_WIN_PANEL);
            Fe_Task_007(BH_FE_INV_WIN_LEFT_TAB);
            Fe_Task_007(BH_FE_INV_WIN_RIGHT_TAB);
            Fe_Task_007(BH_FE_INV_WIN_CONFIRM);
        }
        if (exit_timer > 0) {
            exit_timer -= 1;
        }
        if (bg_ready == 0) {
            Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_E, 0U);
            Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_BG_LO);
            bg_ready = Core_Routine_043();
        }

        BhDisplay_FinishFrameList();
    } while (exit_timer != 0);

    Render_Routine_058();
    gBhState_0389 = gFeData_0195;
    osSyncPrintf("INV>>>>WeaponSelect=%d\n", gBhState_0389);
    return 0;
}

void Fe_Task_075(void) {
    Fe_Task_209();
    Fe_Task_086(&gFeData_0223);
    gFeData_0062 = 0U;
    gFeData_0224 = 0U;
    gFeData_0056 = 1U;
    gFeData_0204 = Fe_TitleOpsPtrToAddr(&gFeData_0082);
    gFeData_0205 = Fe_TitleOpsPtrToAddr(&gFeData_0083);
    gFeData_0206 = Fe_TitleOpsPtrToAddr(&gFeData_0084);
    gFeData_0207 = Fe_TitleOpsPtrToAddr(&gFeData_0085);
    gFeData_0208 = Fe_TitleOpsPtrToAddr(&gFeData_0091);
    gFeData_0209 = Fe_TitleOpsPtrToAddr(&gFeData_0086);
    gFeData_0210 = Fe_TitleOpsPtrToAddr(&gFeData_0087);
    gFeData_0211 = Fe_TitleOpsPtrToAddr(&gFeData_0089);
    gFeData_0212 = Fe_TitleOpsPtrToAddr(&gFeData_0090);
    gFeData_0213 = Fe_TitleOpsPtrToAddr(&gFeData_0088);
    gFeData_0214 = Fe_TitleOpsPtrToAddr(&gFeData_0092);
    gFeData_0216 = Fe_TitleOpsPtrToAddr(&gFeData_0094);
    gFeData_0215 = Fe_TitleOpsPtrToAddr(&gFeData_0093);
    gFeData_0217 = Fe_TitleOpsPtrToAddr(&gFeData_0095);
    gFeData_0220 = (u8)BH_FE_SCENE_ACTOR_COUNT;
    gFeData_0226 = (u8)BH_FE_SCENE_LIGHT_COUNT;
}

s32 Fe_Task_076(s32 seq_id) {
    void *actors_raw = Fe_TitleOpsAddrToPtr(gFeData_0205);
    BhFeSceneActorSlot *actors = actors_raw;
    void *part_pool_raw = &gFeData_0230;
    BhFeOpsAnimPart *part_pool = part_pool_raw;
    void *cam_raw = Fe_TitleOpsAddrToPtr(gFeData_0204);
    const BhFeOpsCameraView *cam = cam_raw;
    void *lookats_raw = &gFeData_0203;
    BhFeOpsLookAtPair *lookats = lookats_raw;
    void *dl_ovr_raw = Fe_TitleOpsAddrToPtr(gFeData_0214);
    const BhFeSlotOverrideEntry *dl_overrides = dl_ovr_raw;
    void *vis_ovr_raw = Fe_TitleOpsAddrToPtr(gFeData_0215);
    const BhFeSlotOverrideEntry *vis_overrides = vis_ovr_raw;
    s32 step_done;
    s32 slot_idx;
    s32 lookat_idx = 0;

    if (gFeData_0056 != 0U) {
        switch (seq_id & 0xFF) {
        case BH_FE_MOVIE_SEQ_0:
            Fe_Task_078(&gFeData_0099);
            break;
        case BH_FE_MOVIE_SEQ_1:
            Fe_Task_078(&gFeData_0100);
            break;
        case BH_FE_MOVIE_SEQ_2:
            Fe_Task_078(&gFeData_0101);
            break;
        default:
            break;
        }
    }

    step_done = Fe_Task_077();

    for (slot_idx = 0; slot_idx < (s32)gFeData_0220; slot_idx++) {
        BhFeSceneActorSlot *actor = &actors[slot_idx];

        if (actor->enabled != 0) {
            gFeData_0058 = actor->render_mode;
            Fe_Task_098(
                Fe_TitleOpsAddrToPtr(actor->anim_buf_addr),
                &part_pool[actor->part_base_idx],
                1.0f,
                actor->part_count
            );
            if ((actor->flags & BH_FE_ACTOR_FLAG_EXTRA_FX) != 0U) {
                Fe_Task_107(&gFeData_0063);
            }
        }
    }

    if (gFeData_0059 != 0U) {
        Fe_Task_110();
    }

    if (gFeData_0051 == BH_FE_MOVIE_BG_EMBLEM_LOGO) {
        Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
        Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_PIPE, BH_FE_GFX_PIPELINE_1CYC);
        Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, BH_FE_GFX_RMODE_EMBLEM);
        Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
        Render_Routine_038(gRspSegment_0045, 2, 1, 8, 0, 0xB0, 0x140, 0x40, 1.0f, 1.0f, gRspSegment_0046);
    }

    Fe_Task_111();
    Fe_Task_081();
    Fe_Task_215();
    if (step_done == 0) {
        Fe_Task_079();
    }

    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_RDPPIPESYNC, 0U);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_14, 0U);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETCOMBINE_SCENE_HI, BH_FE_GFX_SETCOMBINE_SCENE_LO);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, BH_FE_GFX_RMODE_OPAQUE);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_6, 0U);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_E, 0U);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_H_13, BH_FE_GFX_H_MASK_TEX_PERSP);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SP_TEXTURE, BH_FE_GFX_TEX_SCALE_HALF);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, BH_FE_GFX_GEOM_ALL);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SET_GEOM, BH_FE_GFX_GEOM_SCENE_INIT);

    if (gFeData_0051 == BH_FE_MOVIE_BG_TITLE_BANNER) {
        Fe_Task_109(0, 0, 0x6EU, 0x78);
    }
    Fe_Task_088(1);

    for (slot_idx = 0; slot_idx < (s32)gFeData_0220; slot_idx++) {
        BhFeSceneActorSlot *actor = &actors[slot_idx];

        if (actor->enabled != 0) {
            if (actor->dl_override_idx != BH_FE_INDEX_NONE) {
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_DL, dl_overrides[actor->dl_override_idx].addr);
            }

            if ((actor->flags & BH_FE_ACTOR_FLAG_PRIM_ALPHA) != 0U) {
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, BH_FE_GFX_RMODE_ALPHA);
                Fe_TitleOpsEmitGfxCmd(
                    BH_FE_GFX_SETPRIMCOLOR,
                    BH_FE_GFX_PRIM_RGB_WHITE | (actor->prim_alpha & 0xFFU)
                );
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETCOMBINE_MODEL_HI, BH_FE_GFX_SETCOMBINE_MODEL_LO);
            } else {
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETOTHERMODE_L_MODE, BH_FE_GFX_RMODE_OPAQUE);
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETCOMBINE_ALT_HI, BH_FE_GFX_SETCOMBINE_ALT_LO);
            }

            if ((actor->flags & BH_FE_ACTOR_FLAG_LIT_OVERRIDE) != 0U) {
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, BH_FE_GFX_GEOM_LIGHTING);
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SETCOMBINE_WHITE_HI, BH_FE_GFX_SETCOMBINE_LIT_LO);
            }

            if ((actor->flags & BH_FE_ACTOR_FLAG_LOOKAT_REFLECT) != 0U) {
                BhFeTitleOpsFnBridge sdk_bridge;
                u32 lookat_addr = Fe_TitleOpsPtrToAddr(&lookats[lookat_idx]);

                /* bh_sdk.h declares guRotateRPY at the binary's guLookAtReflect entry point. */
                sdk_bridge.sdk_rotate_rpy_fn = guRotateRPY;
                sdk_bridge.lookat_reflect_fn(
                    Fe_TitleOpsAddrToPtr((u32)gBhState_0024),
                    &lookats[lookat_idx],
                    cam->eye.x,
                    cam->eye.y,
                    cam->eye.z,
                    (f32)actor->pos_x,
                    (f32)actor->pos_y,
                    (f32)actor->pos_z,
                    0.0f,
                    1.0f,
                    0.0f
                );
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATY, lookat_addr);
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_MOVEMEM_LOOKATX, lookat_addr + BH_FE_LOOKAT_OFFSET_HALF_BYTES);
                lookat_idx = (lookat_idx + 1) & 0xFF;
            }

            if ((actor->flags & BH_FE_ACTOR_FLAG_NO_ZBUFFER) != 0U) {
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_CLEAR_GEOM, BH_FE_GFX_GEOM_ZBUFFER);
            } else {
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SET_GEOM, BH_FE_GFX_GEOM_ZBUFFER);
            }

            if (actor->vis_override_idx != BH_FE_INDEX_NONE) {
                gFeData_0231 = (s32)vis_overrides[actor->vis_override_idx].addr;
            } else {
                gFeData_0231 = 0;
            }

            if ((actor->flags & BH_FE_ACTOR_FLAG_EXTRA_FX) != 0U) {
                Fe_Task_108(&gFeData_0063);
            }
            if (gFeData_0060 != 0U) {
                Fe_Task_112();
            }

            gFeData_0058 = actor->render_mode;
            Fe_Task_093(actor);

            if ((actor->flags & BH_FE_ACTOR_FLAG_LIT_OVERRIDE) != 0U) {
                Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SET_GEOM, BH_FE_GFX_GEOM_LIGHTING);
            }
            if (actor->dl_override_idx != BH_FE_INDEX_NONE) {
                Fe_Task_088(0);
            }
        }
    }

    Fe_Task_214();
    if ((gFeData_0201 == BH_FE_FADE_MODE_IN) || (gFeData_0201 == BH_FE_FADE_MODE_OUT)) {
        Fe_Task_092();
    }
    Fe_Task_217();
    return (s32)gFeData_0062;
}

s32 Fe_Task_077(void) {
    void *events_raw = Fe_TitleOpsAddrToPtr((u32)gFeData_0219);
    const BhFeMovieEvent *events = events_raw;
    const BhFeMovieEvent *ev = &events[gFeData_0221];
    void *actors_raw = Fe_TitleOpsAddrToPtr(gFeData_0205);
    BhFeSceneActorSlot *actors = actors_raw;
    void *clips_raw = Fe_TitleOpsAddrToPtr(gFeData_0206);
    const BhFeMovieClipEntry *clips = clips_raw;
    void *light_setup_raw = Fe_TitleOpsAddrToPtr(gFeData_0207);
    u8 *light_setups = light_setup_raw;
    void *cam_tracks_raw = Fe_TitleOpsAddrToPtr(gFeData_0209);
    const u32 *cam_tracks = cam_tracks_raw;
    void *cam_snaps_raw = Fe_TitleOpsAddrToPtr(gFeData_0210);
    BhFeCamSnapshot *cam_snaps = cam_snaps_raw;
    void *lights_raw = Fe_TitleOpsAddrToPtr(gFeData_0211);
    BhFeOpsLightSlot *lights = lights_raw;
    void *palette_raw = Fe_TitleOpsAddrToPtr(gFeData_0212);
    const BhFeOpsRgbColor *palette = palette_raw;
    void *light_anims_raw = Fe_TitleOpsAddrToPtr(gFeData_0213);
    const u32 *light_anims = light_anims_raw;
    void *dl_ovr_raw = Fe_TitleOpsAddrToPtr(gFeData_0214);
    const BhFeSlotOverrideEntry *dl_overrides = dl_ovr_raw;
    void *vis_ovr_raw = Fe_TitleOpsAddrToPtr(gFeData_0215);
    const BhFeSlotOverrideEntry *vis_overrides = vis_ovr_raw;
    void *aspects_raw = Fe_TitleOpsAddrToPtr(gFeData_0216);
    const f32 *aspect_table = aspects_raw;
    void *seg_patches_raw = Fe_TitleOpsAddrToPtr(gFeData_0217);
    const BhFeSegmentPatchEntry *seg_patches = seg_patches_raw;
    void *part_pool_raw = &gFeData_0230;
    BhFeOpsAnimPart *part_pool = part_pool_raw;
    void *amb_color_raw = &gFeData_0225;
    BhFeOpsRgbColor *amb_color = amb_color_raw;
    void *amb_ctrl_raw = &gFeData_0236;
    BhFeOpsAmbientCtrl *amb_ctrl = amb_ctrl_raw;
    void *fade_cur_raw = &gFeData_0228;
    BhFeOpsRgbColor *fade_cur = fade_cur_raw;
    void *fade_tgt_raw = &gFeData_0229;
    BhFeOpsRgbColor *fade_tgt = fade_tgt_raw;
    void *anim_ptrs_raw = &gFeData_0237;
    u32 *anim_ptrs = anim_ptrs_raw;
    s32 stop_frame = 0;

    while (gFeData_0050 == ev->frame) {
        u8 op = ev->op;

        switch (op) {
        case BH_FE_EV_LOAD_ANIM_CLIP: {
            const BhFeMovieClipEntry *clip = &clips[ev->param];
            BhFeSceneActorSlot *actor = &actors[clip->slot_idx];
            BhFeTitleOpsValConv conv = { 0 };
            u32 *anim_data;
            void *anim_buf = NULL;
            s32 free_slot = 0;

            conv.addr = (uintptr_t)clip->anim_data_addr;
            anim_data = conv.ptr;
            while ((free_slot < BH_FE_ANIM_BUFFER_COUNT) && (anim_ptrs[free_slot] != 0U)) {
                free_slot++;
            }
            Fe_Task_100(*anim_data);
            if (free_slot < BH_FE_ANIM_BUFFER_COUNT) {
                anim_buf = Fe_TitleOpsAddrToPtr(anim_ptrs[free_slot]);
            }
            actor->anim_buf_addr = Fe_TitleOpsPtrToAddr(anim_buf);
            actor->render_mode = clip->render_mode;
            Fe_Task_095(
                anim_buf,
                &part_pool[actor->part_base_idx],
                anim_data,
                1,
                actor->part_count
            );
            break;
        }
        case BH_FE_EV_START_CAM_TRACK:
            gFeData_0055 = 1U;
            Fe_Task_083(Fe_TitleOpsAddrToPtr(cam_tracks[ev->param]));
            break;
        case BH_FE_EV_SET_FADE_MODE:
            if ((ev->param == BH_FE_FADE_MODE_IN) || (ev->param == BH_FE_FADE_MODE_OUT)) {
                Fe_Task_091((s32)ev->param);
            }
            gFeData_0201 = ev->param;
            break;
        case BH_FE_EV_SET_BG_MODE:
            gFeData_0051 = ev->param;
            break;
        case BH_FE_EV_ENABLE_ACTOR:
            if ((gBhConst_0029 != 2U) || (ev->param != 0x13U)) {
                BhFeSceneActorSlot *actor = &actors[ev->param];
                BhFeTitleOpsValConv conv = { 0 };

                actor->dl_override_idx = (u8)BH_FE_INDEX_NONE;
                actor->render_mode = (u8)BH_FE_INDEX_NONE;
                actor->vis_override_idx = (u8)BH_FE_INDEX_NONE;
                actor->enabled = 1;
                conv.addr = (uintptr_t)actor->init_offsets_addr;
                Fe_Task_104(&part_pool[gFeData_0224], conv.ptr, actor->part_count);
                Fe_Task_101((s32)actor->anim_buf_addr);
                actor->part_base_idx = gFeData_0224;
                gFeData_0224 = (u8)(gFeData_0224 + actor->part_count);
            }
            break;
        case BH_FE_EV_DISABLE_ACTOR:
            if ((gBhConst_0029 != 2U) || (ev->param != 0x13U)) {
                BhFeSceneActorSlot *actor = &actors[ev->param];

                Fe_Task_101((s32)actor->anim_buf_addr);
                actor->enabled = 0;
            }
            break;
        case BH_FE_EV_RESET_SCENE: {
            u8 i;

            gFeFlt_0035 = 1.0f;
            gFeData_0050 = 0U;
            gFeData_0055 = 0U;
            Fe_Task_099();
            gFeData_0240 = Fe_TitleOpsPtrToAddr(&gFeData_0239);
            gFeData_0224 = 0U;

            for (i = 0U; (s32)i < (s32)gFeData_0220; i++) {
                actors[i].enabled = 0;
            }
            gFeData_0201 = (u8)BH_FE_FADE_MODE_NONE;
            for (i = 0U; (s32)i < (s32)gFeData_0226; i++) {
                lights[i].enabled = 0;
            }
            gFeFlt_0034 = BH_FE_CAM_DEFAULT_ASPECT;
            gFeFlt_0033 = 0.0f;
            break;
        }
        case BH_FE_EV_END_MOVIE:
            gFeData_0062 = 1U;
            stop_frame = 1;
            break;
        case BH_FE_EV_SET_CAM_SNAPSHOT:
            gFeData_0055 = 0U;
            Fe_Task_082(&cam_snaps[ev->param]);
            break;
        case BH_FE_EV_SET_AMBIENT_COLOR: {
            const BhFeOpsRgbColor *src = &palette[ev->param];

            *amb_color = *src;
            amb_ctrl->color = *src;
            break;
        }
        case BH_FE_EV_ENABLE_LIGHT:
            lights[ev->param].enabled = 1;
            break;
        case BH_FE_EV_DISABLE_LIGHT:
            lights[ev->param].enabled = 0;
            break;
        case BH_FE_EV_START_LIGHT_ANIM: {
            void *desc_raw = Fe_TitleOpsAddrToPtr(light_anims[ev->param]);
            BhFeOpsLightAnimDesc *desc = desc_raw;

            if (desc->light_idx == BH_FE_INDEX_NONE) {
                Fe_Task_090(amb_ctrl, desc);
            } else {
                Fe_Task_090(&lights[desc->light_idx], desc);
            }
            break;
        }
        case BH_FE_EV_NEXT_SCENE: {
            void *scene_table_raw = Fe_TitleOpsAddrToPtr(gFeData_0218);
            const u32 *scene_table = scene_table_raw;

            Fe_Task_209();
            gFeData_0222 += 1;
            gFeData_0219 = (s32)scene_table[gFeData_0222];
            gFeData_0221 = 0;
            gFeData_0050 = 0U;
            break;
        }
        case BH_FE_EV_SETUP_ACTOR_TRANSFORM:
            Fe_Task_096(&light_setups[ev->param * BH_FE_ANIM_FRAME_BYTES]);
            break;
        case BH_FE_EV_DISABLE_ALL_LIGHTS: {
            s32 i;

            for (i = 0; i < (s32)gFeData_0226; i++) {
                lights[i].enabled = 0;
            }
            break;
        }
        case BH_FE_EV_SET_FADE_COLOR_BOTH:
            *fade_cur = palette[ev->param];
            *fade_tgt = *fade_cur;
            break;
        case BH_FE_EV_SET_FADE_ALPHA_STEP:
            gFeData_0052 = ev->param;
            break;
        case BH_FE_EV_SET_ACTOR_DL_OVR:
            actors[dl_overrides[ev->param].slot_idx].dl_override_idx = ev->param;
            break;
        case BH_FE_EV_SET_ACTOR_DL_OVR_21:
            actors[ev->param].dl_override_idx = (u8)BH_FE_DL_OVERRIDE_FIXED;
            break;
        case BH_FE_EV_SET_NEAR_PLANE:
            gFeFlt_0035 = (f32)ev->param;
            break;
        case BH_FE_EV_SET_ACTOR_VIS_OVR:
            actors[vis_overrides[ev->param].slot_idx].vis_override_idx = ev->param;
            break;
        case BH_FE_EV_SET_ASPECT_RATIO:
            gFeFlt_0034 = aspect_table[ev->param];
            break;
        case BH_FE_EV_DISPATCH_FX_SCRIPT:
            Fe_Task_216(ev->param);
            break;
        case BH_FE_EV_SET_FADE_COLOR_TGT:
            *fade_tgt = palette[ev->param];
            break;
        case BH_FE_EV_SET_FADE_RGB_STEP:
            gFeData_0053 = ev->param;
            break;
        case BH_FE_EV_SET_CAM_MIN_SCALE:
            gFeFlt_0033 = BH_FE_CAM_MIN_SCALE;
            break;
        case BH_FE_EV_SET_POST_FLAG:
            gFeData_0064 = 1U;
            break;
        case BH_FE_EV_SET_SEGMENT_PATCH: {
            const BhFeSegmentPatchEntry *patch = &seg_patches[ev->param];

            if (patch->seg_idx != BH_FE_SEG_PATCH_ALT_ID) {
                gFeData_0235 = patch->seg_idx;
                gFeData_0234 = patch->offset_word;
            } else {
                gFeData_0232 = patch->offset_word;
                gFeData_0233 = patch->seg_idx;
            }
            break;
        }
        case BH_FE_EV_ENABLE_EXTRA_FX:
            gFeData_0059 = 1U;
            break;
        case BH_FE_EV_DISABLE_EXTRA_FX:
            gFeData_0059 = 0U;
            break;
        case BH_FE_EV_SET_CAM_Y_OFFSET:
            gFeFlt_0036 = (f32)ev->param;
            break;
        case BH_FE_EV_SET_OVERLAY_FX_MODE:
            gFeData_0060 = ev->param;
            gFeFlt_0032 = 0.0f;
            break;
        default:
            osSyncPrintf("INVALID MOVIE EVENT!!!!!\n");
            break;
        }

        if ((stop_frame == 0) && (op != BH_FE_EV_NEXT_SCENE)) {
            gFeData_0221 += 1;
        }
        if (stop_frame != 0) {
            break;
        }
        events_raw = Fe_TitleOpsAddrToPtr((u32)gFeData_0219);
        events = events_raw;
        ev = &events[gFeData_0221];
    }

    return stop_frame;
}

void Fe_Task_078(void *seq_ptr) {
    const u32 *seq_header = seq_ptr;
    void *scene_table_raw;
    const u32 *scene_table;
    void *actors_raw = Fe_TitleOpsAddrToPtr(gFeData_0205);
    BhFeSceneActorSlot *actors = actors_raw;
    void *fade_cur_raw = &gFeData_0228;
    BhFeOpsRgbColor *fade_cur = fade_cur_raw;
    void *amb_color_raw = &gFeData_0225;
    BhFeOpsRgbColor *amb_color = amb_color_raw;
    void *anim_ptrs_raw = &gFeData_0237;
    u32 *anim_ptrs = anim_ptrs_raw;
    s32 i;

    gFeData_0050 = 0U;
    gFeData_0222 = 0;
    gFeData_0221 = 0;
    gFeData_0224 = 0U;
    gFeData_0201 = (u8)BH_FE_FADE_MODE_NONE;
    gFeData_0055 = 0U;
    gFeData_0218 = *seq_header;
    scene_table_raw = Fe_TitleOpsAddrToPtr(gFeData_0218);
    scene_table = scene_table_raw;
    gFeData_0219 = (s32)scene_table[gFeData_0222];

    for (i = 0; i < (s32)gFeData_0220; i++) {
        actors[i].enabled = 0;
        actors[i].anim_buf_addr = 0U;
    }

    fade_cur->r = 0U;
    fade_cur->g = 0U;
    fade_cur->b = 0U;
    gFeData_0052 = BH_FE_FADE_SPEED_DEFAULT;
    Fe_Task_080();

    amb_color->r = 0U;
    amb_color->g = 0U;
    amb_color->b = 0U;
    gFeData_0056 = 0U;

    for (i = 0; i < BH_FE_ANIM_BUFFER_COUNT; i++) {
        anim_ptrs[i] = 0U;
    }

    gFeData_0240 = Fe_TitleOpsPtrToAddr(&gFeData_0239);
    gFeData_0232 = 0;
    gFeData_0234 = 0;
    gFeData_0059 = 0U;
    gFeFlt_0036 = 0.0f;
    gFeData_0060 = 0U;
    gFeFlt_0032 = 0.0f;
    gFeData_0051 = 0U;
}

void Fe_Task_079(void) {
    gFeData_0050 += 1U;
}

void Fe_Task_080(void) {
}

void Fe_Task_081(void) {
    void *cam_raw = Fe_TitleOpsAddrToPtr(gFeData_0204);
    BhFeOpsCameraView *cam = cam_raw;
    BhFeTitleOpsFnBridge sdk_bridge;
    u16 persp_norm;

    Core_Routine_030(0x20);
    if (gFeData_0055 != 0U) {
        Fe_Task_084();
        Fe_Task_085(&cam->eye, &cam->at, &cam->up, cam->yaw, (u16)cam->pitch, (u16)cam->roll, cam->dist);
    }

    if ((cam->at.x == cam->eye.x) && (cam->at.z == cam->eye.z)) {
        osSyncPrintf("ERROR: guLookAt is going to CRASH.\n");
    }

    /* bh_sdk.h swaps guRotate/guPerspective relative to the binary libultra addresses. */
    sdk_bridge.sdk_rotate_fn = guRotate;
    sdk_bridge.persp_fn(
        Fe_TitleOpsAddrToPtr((u32)gBhState_0024),
        &persp_norm,
        (f32)cam->fov_y,
        gFeFlt_0034,
        gFeFlt_0035,
        BH_FE_CAM_DEFAULT_FAR_PLANE,
        BH_FE_CAM_DEFAULT_MTX_SCALE
    );
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_SP_PERSPNORM, (u32)persp_norm);
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_MTX_PROJ_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    sdk_bridge.sdk_persp_fn = guPerspective;
    sdk_bridge.lookat_fn(
        Fe_TitleOpsAddrToPtr((u32)gBhState_0024),
        cam->eye.x,
        cam->eye.y,
        cam->eye.z,
        cam->at.x + gFeFlt_0036,
        cam->at.y + gFeFlt_0036,
        cam->at.z,
        cam->up.x,
        cam->up.y,
        cam->up.z
    );
    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_MTX_MV_LOAD, (u32)gBhState_0024 & BH_FE_PHYS_ADDR_MASK);
    gBhState_0024 += BH_FE_MTX_SIZE_BYTES;

    Fe_TitleOpsEmitGfxCmd(BH_FE_GFX_MTX_MV_MUL, Fe_TitleOpsPtrToAddr(&gFeData_0061));
    Fe_Task_130(gBhState_0024 - BH_FE_MTX_SIZE_BYTES);
    Fe_Task_131(&cam->eye, &cam->at);
}

void Fe_Task_082(void *snap_ptr) {
    if (gFeData_0057 == 0U) {
        const BhFeCamSnapshot *snap = snap_ptr;
        void *cam_raw = Fe_TitleOpsAddrToPtr(gFeData_0204);
        BhFeOpsCameraView *cam = cam_raw;

        cam->eye = snap->eye;
        cam->at = snap->at;
        cam->roll = snap->roll;
        cam->fov_y = (s16)(snap->fov_y - BH_FE_CAM_FOV_ADJUST);
        cam->dist = snap->dist;
    }
}

void Fe_Task_083(void *track_ptr) {
    const BhFeCamTrackHeader *track = track_ptr;
    void *cam_raw = Fe_TitleOpsAddrToPtr(gFeData_0204);
    BhFeOpsCameraView *cam = cam_raw;

    cam->kf_index = 0;
    if (track->keyframes_addr != 0U) {
        void *kf_raw = Fe_TitleOpsAddrToPtr(track->keyframes_addr);
        const BhFeCamKeyframe *first_kf = kf_raw;

        cam->track_addr = Fe_TitleOpsPtrToAddr(track_ptr);
        cam->kf_addr = track->keyframes_addr;
        cam->kf_timer = first_kf->duration;
        return;
    }

    cam->track_addr = 0U;
}

s32 Fe_Task_084(void) {
    void *cam_raw = Fe_TitleOpsAddrToPtr(gFeData_0204);
    BhFeOpsCameraView *cam = cam_raw;

    if (cam->track_addr != 0U) {
        void *kf_raw = Fe_TitleOpsAddrToPtr(cam->kf_addr);
        const BhFeCamKeyframe *kf = kf_raw;

        if (cam->kf_timer <= 0) {
            void *track_raw = Fe_TitleOpsAddrToPtr(cam->track_addr);
            const BhFeCamTrackHeader *track = track_raw;
            s32 next_index;

            cam->pitch = kf->pitch;
            cam->yaw = kf->yaw;
            cam->roll = kf->roll;
            cam->at.x = (f32)kf->at_x;
            cam->at.y = (f32)kf->at_y;
            cam->at.z = (f32)kf->at_z;
            cam->dist = kf->dist;

            next_index = cam->kf_index + 1;
            cam->kf_index = next_index;
            if (next_index == track->keyframe_count) {
                cam->track_addr = 0U;
            } else {
                void *kf_array_raw = Fe_TitleOpsAddrToPtr(track->keyframes_addr);
                const BhFeCamKeyframe *kf_array = kf_array_raw;
                const BhFeCamKeyframe *next_kf = &kf_array[next_index];

                cam->kf_addr = Fe_TitleOpsPtrToAddr(&kf_array[next_index]);
                cam->kf_timer = next_kf->duration;
            }
        } else {
            f32 inv_t = 1.0f / (f32)cam->kf_timer;

            gFeFlt_0034 += (kf->aspect - gFeFlt_0034) * inv_t;
            cam->at.x += ((f32)kf->at_x - cam->at.x) * inv_t;
            cam->at.y += ((f32)kf->at_y - cam->at.y) * inv_t;
            cam->at.z += ((f32)kf->at_z - cam->at.z) * inv_t;
            cam->pitch = (s16)(s32)(((f32)(kf->pitch - cam->pitch) * inv_t) + (f32)cam->pitch);
            cam->yaw = (s16)(s32)(((f32)(kf->yaw - cam->yaw) * inv_t) + (f32)cam->yaw);
            cam->roll = (s16)(s32)(((f32)(kf->roll - cam->roll) * inv_t) + (f32)cam->roll);
            cam->dist = (s16)(s32)((f32)cam->dist + ((f32)(kf->dist - cam->dist) * inv_t));
        }

        cam->kf_timer -= 1;
        return 1;
    }

    return 0;
}

void Fe_Task_085(void *eye_ptr, void *at_ptr, void *up_ptr, s16 yaw, u16 pitch, u16 roll, s16 dist) {
    Vec3f *eye = eye_ptr;
    const Vec3f *at = at_ptr;
    Vec3f *up = up_ptr;
    u16 yaw_u = (u16)yaw;
    f32 sin_yaw = (f32)((f64)sins(yaw_u) / BH_FE_TRIG_HALF_SCALE);
    f32 cos_yaw = (f32)((f64)coss(yaw_u) / BH_FE_TRIG_HALF_SCALE);
    f32 sin_pitch = (f32)((f64)sins(pitch) / BH_FE_TRIG_HALF_SCALE);
    f32 cos_pitch = (f32)((f64)coss(pitch) / BH_FE_TRIG_HALF_SCALE);
    f32 sin_roll = (f32)((f64)sins(roll) / BH_FE_TRIG_HALF_SCALE);
    f32 cos_roll = (f32)((f64)coss(roll) / BH_FE_TRIG_HALF_SCALE);
    Vec3f dir;
    f32 orig_x;
    f32 rot_y;
    f32 rot_z;
    f32 scale;

    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 1.0f;
    *eye = dir;

    orig_x = eye->x;
    rot_y = (eye->y * cos_pitch) - (eye->z * sin_pitch);
    rot_z = (eye->y * sin_pitch) + (eye->z * cos_pitch);
    eye->x = (rot_z * sin_yaw) + (orig_x * cos_yaw);
    eye->y = rot_y;
    eye->z = (rot_z * cos_yaw) - (orig_x * sin_yaw);

    up->x = 0.0f - (1.0f * sin_roll);
    up->y = cos_roll;
    up->z = 0.0f;

    scale = (f32)(-dist);
    eye->x = (eye->x * scale) + at->x;
    eye->y = (eye->y * scale) + at->y;
    eye->z = (eye->z * scale) + at->z;
}
