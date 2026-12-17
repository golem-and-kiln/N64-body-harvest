/* Java era cutscene sequences, grid entity triggers, barge bridge-strike event, and sky palette fade tasks. */
#include "game_api.h"
#include "eras/era_java_ops.h"

STATIC_ASSERT(sizeof(BhJavaGridOffset) == 2, "BhJavaGridOffset must be 2 bytes");
STATIC_ASSERT(sizeof(BhJavaBuilding) == 0x18, "BhJavaBuilding must be 0x18 bytes");

/* Launches an era cutscene callback via AlienHarvesters_035 with its full 3-argument signature. */
static void Java_StartCutscene(BhJavaCutsceneFn callback, s16 mode, s32 flag) {
    void *fn_raw = AlienHarvesters_035;
    BhJavaStartCutsceneFn start_fn = fn_raw;

    start_fn(callback, mode, flag);
}

/* Registers a per-frame overlay hook via World_RegisterOverlayHook. */
static void Java_RegisterOverlayHook(BhJavaVoidFn hook_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhJavaRegisterHookFn register_fn = fn_raw;

    (void)register_fn(hook_fn);
}

/* Unregisters a per-frame overlay hook via World_Routine_002. */
static void Java_UnregisterOverlayHook(BhJavaVoidFn hook_fn) {
    void *fn_raw = World_Routine_002;
    BhJavaUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(hook_fn);
}

/* Spawns a blast/shockwave effect via WeaponsAnd_055's full 5-argument signature. */
static void Java_SpawnWeaponBlast(s16 pos_x, s16 pos_y, s16 pos_z, s32 radius, s32 power) {
    void *fn_raw = WeaponsAnd_055;
    BhJavaSpawnBlastFn blast_fn = fn_raw;

    blast_fn(pos_x, pos_y, pos_z, radius, power);
}

/* Emits smoke/debris impact bursts for the Java bridge and barge collision. */
static void Java_EmitBridgeImpactEffects(const BhJavaBuilding *buildings, s16 water_y) {
    s16 low_y = (s16)(water_y + BH_JAVA_BRIDGE_Y_LOW);
    s16 high_y = (s16)(water_y + BH_JAVA_BRIDGE_Y_HIGH);

    DestructiblesAnd_054(
        buildings[BH_JAVA_BLDG_BRIDGE].pos_x,
        low_y,
        buildings[BH_JAVA_BLDG_BRIDGE].pos_z,
        BH_JAVA_SMOKE_RADIUS);
    DestructiblesAnd_034(
        buildings[BH_JAVA_BLDG_BRIDGE].pos_x,
        high_y,
        buildings[BH_JAVA_BLDG_BRIDGE].pos_z,
        BH_JAVA_DEBRIS_RADIUS,
        BH_JAVA_DEBRIS_COUNT_BRIDGE,
        NULL);
    DestructiblesAnd_034(
        buildings[BH_JAVA_BLDG_BARGE].pos_x,
        high_y,
        buildings[BH_JAVA_BLDG_BARGE].pos_z,
        BH_JAVA_DEBRIS_RADIUS,
        BH_JAVA_DEBRIS_COUNT_BARGE,
        NULL);
}

/* Emits a trailing water wake behind the moving Java barge. */
static void Java_EmitBargeWake(const BhJavaBuilding *buildings, s16 step, s16 water_y) {
    s16 wake_x = (s16)((buildings[BH_JAVA_BLDG_BARGE].pos_x - (step * BH_JAVA_BARGE_WAKE_X_STEP)) + BH_JAVA_BARGE_WAKE_X_OFFSET);

    DestructiblesAnd_054(
        wake_x,
        (s16)(water_y + BH_JAVA_BRIDGE_Y_HIGH),
        buildings[BH_JAVA_BLDG_BARGE].pos_z,
        BH_JAVA_SMOKE_RADIUS);
}

/* Advances RNG for a vertical beam burst and spawns the beam at temple/boss coordinates when emit_beam is non-zero. */
static void Java_MaybeSpawnRandomBeamBurst(s32 emit_beam) {
    s16 rand_x = (s16)(Core_Routine_037() >> BH_JAVA_RAND_SHIFT);
    s16 rand_z = (s16)(Core_Routine_037() >> BH_JAVA_RAND_SHIFT);

    if (emit_beam) {
        HudAnd_078(
            BH_JAVA_BEAM_SRC_X,
            BH_JAVA_BEAM_SRC_Y,
            BH_JAVA_BEAM_SRC_Z,
            (s16)(rand_x + BH_JAVA_BEAM_DST_X_BASE),
            BH_JAVA_BEAM_DST_Y,
            (s16)(rand_z + BH_JAVA_BEAM_DST_Z_BASE),
            BH_JAVA_BEAM_PARAM_A);
    }
}

/* Linearly interpolates an RGBA5551 color toward the Java dark sky target tint. */
static u16 Java_LerpSkyColor(u16 src_color, s16 remaining) {
    s32 src_r = ((s32)(src_color & BH_JAVA_RGBA5551_R_MASK) >> BH_JAVA_RGBA5551_R_SHIFT) & BH_JAVA_RGBA5551_COMP_MASK;
    s32 src_g = ((s32)(src_color & BH_JAVA_RGBA5551_G_MASK) >> BH_JAVA_RGBA5551_G_SHIFT) & BH_JAVA_RGBA5551_COMP_MASK;
    s32 src_b = ((s32)(src_color & BH_JAVA_RGBA5551_B_MASK) >> BH_JAVA_RGBA5551_B_SHIFT) & BH_JAVA_RGBA5551_COMP_MASK;
    u32 out_r = ((u32)Java_Task_034(src_r, BH_JAVA_FADE_TARGET_R, remaining, BH_JAVA_FADE_DURATION) << BH_JAVA_RGBA5551_R_SHIFT) & BH_JAVA_RGBA5551_FULL_MASK;
    u32 out_g = ((u32)Java_Task_034(src_g, BH_JAVA_FADE_TARGET_G, remaining, BH_JAVA_FADE_DURATION) << BH_JAVA_RGBA5551_G_SHIFT) & BH_JAVA_RGBA5551_FULL_MASK;
    u32 out_b = ((u32)Java_Task_034(src_b, BH_JAVA_FADE_TARGET_B, remaining, BH_JAVA_FADE_DURATION) << BH_JAVA_RGBA5551_B_SHIFT) & BH_JAVA_RGBA5551_FULL_MASK;

    return (u16)((out_r + out_g + out_b) & BH_JAVA_RGBA5551_FULL_MASK);
}

void Java_Task_024(void) {
    Java_StartCutscene(NULL, BH_JAVA_CUTSCENE_MODE_0F, 0);
}

void Java_Task_025(void) {
    void *offsets_raw = &gJavaData_0005;
    const BhJavaGridOffset *offset = offsets_raw;
    void *end_raw = &gJavaData_0006;
    const BhJavaGridOffset *end = end_raw;
    void *bld_raw = &gBhState_0015;
    const BhJavaBuilding *buildings = bld_raw;

    do {
        s16 probe_x = (s16)((s32)((f64)((s32)offset->x * BH_JAVA_GRID_OFFSET_SHIFT) * BH_JAVA_GRID_SCALE_X) + buildings[BH_JAVA_BLDG_ANCHOR].pos_x);
        s16 probe_z = (s16)((s32)((f64)((s32)offset->z * BH_JAVA_GRID_OFFSET_SHIFT) * BH_JAVA_GRID_SCALE_Z) + buildings[BH_JAVA_BLDG_ANCHOR].pos_z);
        u8 target_id = (u8)(BuildingsAnd_057(probe_x, probe_z, -1) & BH_JAVA_ENTITY_NONE);

        if (target_id != BH_JAVA_ENTITY_NONE) {
            WorldGrid_062(target_id, BH_JAVA_GRID_OP_MARK);
        }
        offset++;
    } while (offset != end);
}

void Java_Task_026(void) {
    Java_Task_025();
}

void Java_Task_027(void) {
}

void Java_Task_028(void) {
    Java_RegisterOverlayHook(Java_Task_027);
}

void Java_Task_029(void) {
    Java_UnregisterOverlayHook(Java_Task_027);
}

void Java_Task_030(void) {
    void *bld_raw = &gBhState_0015;
    const BhJavaBuilding *buildings = bld_raw;

    if (gJavaData_0030 > 0) {
        gJavaData_0030 = (s16)(gJavaData_0030 - 1);
    }
    if (gJavaData_0030 == 0) {
        VehiclePhysics_156(BH_JAVA_BLDG_BARGE);
        VehiclePhysics_156(BH_JAVA_BLDG_BRIDGE);
        DestructiblesAnd_054(
            buildings[BH_JAVA_BLDG_BRIDGE].pos_x,
            (s16)(gArenaWork_0009 + BH_JAVA_BRIDGE_Y_LOW),
            buildings[BH_JAVA_BLDG_BRIDGE].pos_z,
            BH_JAVA_SMOKE_RADIUS);
        Java_UnregisterOverlayHook(Java_Task_030);
        DestructiblesAnd_034(
            buildings[BH_JAVA_BLDG_BRIDGE].pos_x,
            (s16)(gArenaWork_0009 + BH_JAVA_BRIDGE_Y_HIGH),
            buildings[BH_JAVA_BLDG_BRIDGE].pos_z,
            BH_JAVA_DEBRIS_RADIUS,
            BH_JAVA_DEBRIS_COUNT_BRIDGE,
            NULL);
        DestructiblesAnd_034(
            buildings[BH_JAVA_BLDG_BARGE].pos_x,
            (s16)(gArenaWork_0009 + BH_JAVA_BRIDGE_Y_HIGH),
            buildings[BH_JAVA_BLDG_BARGE].pos_z,
            BH_JAVA_DEBRIS_RADIUS,
            BH_JAVA_DEBRIS_COUNT_BARGE,
            NULL);
    }
    if ((gJavaData_0030 % BH_JAVA_TICK_MOD_5) == 0) {
        Java_EmitBargeWake(buildings, gJavaData_0030, (s16)gArenaWork_0009);
    }
}

void Java_Task_031(void) {
    void *bld_raw = &gBhState_0015;
    BhJavaBuilding *buildings = bld_raw;

    if ((gJavaData_0030 < BH_JAVA_BARGE_MAX_SPEED) && (((u32)gBhState_0017 % BH_JAVA_TICK_MOD_5U) == 0U)) {
        gJavaData_0030 = (s16)(gJavaData_0030 + 1);
    }
    buildings[BH_JAVA_BLDG_BARGE].pos_x = (s16)(buildings[BH_JAVA_BLDG_BARGE].pos_x - gJavaData_0030);
    if (buildings[BH_JAVA_BLDG_BARGE].pos_x < BH_JAVA_BARGE_MIN_X) {
        gJavaData_0030 = BH_JAVA_BARGE_INIT_SPEED;
        Java_UnregisterOverlayHook(Java_Task_031);
        Java_RegisterOverlayHook(Java_Task_030);
    }
}

s32 Java_Task_032(void) {
    void *bld_raw = &gBhState_0015;
    BhJavaBuilding *buildings = bld_raw;
    s16 phase = gArenaWork_0007;
    s16 step;

    switch (phase) {
    case BH_JAVA_BRIDGE_PHASE_ACCEL:
        if (((u32)gBhState_0017 % BH_JAVA_TICK_MOD_5U) == 0U) {
            gJavaData_0030 = (s16)(gJavaData_0030 + 2);
        }
        buildings[BH_JAVA_BLDG_BARGE].pos_x = (s16)(buildings[BH_JAVA_BLDG_BARGE].pos_x - gJavaData_0030);
        step = gArenaWork_0049;
        gArenaWork_0049 = (s16)(step + 1);
        if (step >= BH_JAVA_BRIDGE_PHASE0_FRAMES) {
            gArenaWork_0007 = (s16)(phase + 1);
            phase = gArenaWork_0007;
            gArenaWork_0049 = 0;
        }
        break;

    case BH_JAVA_BRIDGE_PHASE_CRUISE:
        buildings[BH_JAVA_BLDG_BARGE].pos_x = (s16)(buildings[BH_JAVA_BLDG_BARGE].pos_x - gJavaData_0030);
        step = gArenaWork_0049;
        gArenaWork_0049 = (s16)(step + 1);
        if (step >= BH_JAVA_BRIDGE_PHASE1_FRAMES) {
            gArenaWork_0007 = (s16)(phase + 1);
            phase = gArenaWork_0007;
            gArenaWork_0049 = 0;
        }
        break;

    case BH_JAVA_BRIDGE_PHASE_ALIGN:
        buildings[BH_JAVA_BLDG_BARGE].pos_x = BH_JAVA_BARGE_ALIGN_X;
        step = gArenaWork_0049;
        gArenaWork_0049 = (s16)(step + 1);
        if (step >= BH_JAVA_BRIDGE_PHASE2_FRAMES) {
            gArenaWork_0007 = (s16)(phase + 1);
            phase = gArenaWork_0007;
            gArenaWork_0049 = 0;
        }
        break;

    case BH_JAVA_BRIDGE_PHASE_APPROACH:
        step = gArenaWork_0049;
        buildings[BH_JAVA_BLDG_BARGE].pos_x = (s16)(buildings[BH_JAVA_BLDG_BARGE].pos_x - gJavaData_0030);
        if (step == BH_JAVA_BRIDGE_PHASE3_HIT_TICK) {
            DestructiblesAnd_034(
                (s16)(buildings[BH_JAVA_BLDG_BRIDGE].pos_x + BH_JAVA_BRIDGE_HIT_X_OFFSET),
                (s16)(gArenaWork_0009 + BH_JAVA_BRIDGE_Y_HIGH),
                buildings[BH_JAVA_BLDG_BRIDGE].pos_z,
                BH_JAVA_DEBRIS_RADIUS,
                BH_JAVA_DEBRIS_COUNT_BRIDGE,
                NULL);
            phase = gArenaWork_0007;
        }
        gArenaWork_0049 = (s16)(step + 1);
        if (step >= BH_JAVA_BRIDGE_PHASE3_FRAMES) {
            gArenaWork_0007 = (s16)(phase + 1);
            phase = gArenaWork_0007;
            gArenaWork_0049 = 0;
        }
        break;

    case BH_JAVA_BRIDGE_PHASE_IMPACT:
        {
            void *cam_id_raw = &gJavaData_0001;
            const u8 *cam_id = cam_id_raw;

            osSyncPrintf("4:%d\n", (s32)gArenaWork_0049);
            if (*cam_id != BH_JAVA_ENTITY_NONE) {
                CameraAnd_054(*cam_id);
            }
            step = gArenaWork_0049;
            if (step == 1) {
                Java_SpawnWeaponBlast(
                    BH_JAVA_WEAPON_BLAST_X,
                    BH_JAVA_WEAPON_BLAST_Y,
                    BH_JAVA_WEAPON_BLAST_Z,
                    BH_JAVA_WEAPON_BLAST_RADIUS,
                    BH_JAVA_WEAPON_BLAST_POWER);
                Java_EmitBridgeImpactEffects(buildings, (s16)gArenaWork_0009);
            }
            if ((step % BH_JAVA_TICK_MOD_5) == 0) {
                Java_EmitBargeWake(buildings, step, (s16)gArenaWork_0009);
            }
            step = gArenaWork_0049;
            gArenaWork_0049 = (s16)(step + 1);
            if (step >= BH_JAVA_BRIDGE_PHASE4_FRAMES) {
                gArenaWork_0049 = 0;
                gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
            }
            phase = gArenaWork_0007;
        }
        break;

    case BH_JAVA_BRIDGE_PHASE_COLLAPSE:
        osSyncPrintf("5:%d\n", (s32)gArenaWork_0049);
        step = gArenaWork_0049;
        if (step == 1) {
            s16 high_y = (s16)(gArenaWork_0009 + BH_JAVA_BRIDGE_Y_HIGH);

            VehiclePhysics_156(BH_JAVA_BLDG_BARGE);
            DestructiblesAnd_034(
                buildings[BH_JAVA_BLDG_BRIDGE].pos_x,
                high_y,
                buildings[BH_JAVA_BLDG_BRIDGE].pos_z,
                BH_JAVA_DEBRIS_RADIUS,
                BH_JAVA_DEBRIS_COUNT_BRIDGE,
                NULL);
            DestructiblesAnd_034(
                buildings[BH_JAVA_BLDG_BARGE].pos_x,
                high_y,
                buildings[BH_JAVA_BLDG_BARGE].pos_z,
                BH_JAVA_DEBRIS_RADIUS,
                BH_JAVA_DEBRIS_COUNT_BARGE,
                NULL);
        }
        if (gArenaWork_0049 == BH_JAVA_BRIDGE_PHASE5_SINK) {
            VehiclePhysics_156(BH_JAVA_BLDG_BRIDGE);
        }
        step = gArenaWork_0049;
        gArenaWork_0049 = (s16)(step + 1);
        if (step >= BH_JAVA_BRIDGE_PHASE5_FRAMES) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        phase = gArenaWork_0007;
        break;

    case BH_JAVA_BRIDGE_PHASE_DONE:
        return 1;

    default:
        break;
    }

    if (phase < BH_JAVA_BRIDGE_PHASE_IMPACT) {
        s16 pan_angle = WaveAnd_055(
            buildings[BH_JAVA_BLDG_BARGE].pos_x,
            buildings[BH_JAVA_BLDG_BARGE].pos_y,
            buildings[BH_JAVA_BLDG_BARGE].pos_z);
        f32 dist = (f32)(s16)((s16)WaveAnd_054(
            buildings[BH_JAVA_BLDG_BARGE].pos_x,
            buildings[BH_JAVA_BLDG_BARGE].pos_y,
            buildings[BH_JAVA_BLDG_BARGE].pos_z) / BH_JAVA_AUDIO_DIST_DIVISOR);

        Audio_Routine_055(NULL, BH_JAVA_SFX_BARGE_ENGINE, dist, pan_angle, -1.0f);
    }

    return 0;
}

void Java_Task_033(void) {
    gJavaData_0030 = 0;
    Audio_SetMusicTrack(BH_JAVA_MUSIC_TRACK_BOSS);
    Java_StartCutscene(Java_Task_032, BH_JAVA_CUTSCENE_MODE_0D, 0);
}

s32 Java_Task_034(s32 start_val, s32 end_val, s16 remaining, s16 duration) {
    return (s32)(((duration - remaining) * start_val) + (end_val * remaining)) / duration;
}

s32 Java_Task_035(void) {
    s16 step;

    switch (gArenaWork_0007) {
    case BH_JAVA_FADE_PHASE_FLASH:
        DestructiblesAnd_061(BH_JAVA_FLASH_ALPHA_BASE - ((s32)gArenaWork_0049 * BH_JAVA_FLASH_ALPHA_STEP));
        step = gArenaWork_0049;
        gArenaWork_0049 = (s16)(step + 1);
        if (step >= BH_JAVA_FLASH_FRAMES) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;

    case BH_JAVA_FADE_PHASE_BEAMS:
        step = gArenaWork_0049;
        Java_MaybeSpawnRandomBeamBurst((step % BH_JAVA_BEAM_MOD_PHASE1) == 0);
        step = gArenaWork_0049;
        gArenaWork_0049 = (s16)(step + 1);
        if (step >= BH_JAVA_BEAM_FRAMES) {
            gArenaWork_0049 = 0;
            gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
        }
        return 0;

    case BH_JAVA_FADE_PHASE_PALETTE:
        {
            void *src_cmap_raw = &gArenaWork_0067;
            const u16 *src_cmap = src_cmap_raw;
            void *work_pal_raw = &gArenaWork_0068;
            u16 *work_pal = work_pal_raw;
            s16 remaining;
            s16 idx;
            u16 sky_top;
            u16 sky_bottom;

            step = gArenaWork_0049;
            Java_MaybeSpawnRandomBeamBurst((step < BH_JAVA_BEAM_CUTOFF_FRAMES) && ((step % BH_JAVA_BEAM_MOD_PHASE2) == 0));
            step = gArenaWork_0049;
            remaining = (s16)(BH_JAVA_FADE_DURATION - step);
            for (idx = 0; idx < BH_JAVA_PALETTE_SIZE; idx++) {
                work_pal[idx] = Java_LerpSkyColor(src_cmap[idx], remaining);
            }
            if (remaining > 0) {
                remaining = (s16)((BH_JAVA_FADE_DURATION - 1) - gArenaWork_0049);
            }
            sky_top = Java_LerpSkyColor(src_cmap[gArenaWork_0065], remaining);
            sky_bottom = Java_LerpSkyColor(src_cmap[gArenaWork_0066], remaining);
            Render_Routine_018((s32)sky_top, (s32)sky_bottom);
            Render_Routine_021();

            step = gArenaWork_0049;
            gArenaWork_0049 = (s16)(step + 1);
            if (step >= BH_JAVA_FADE_FRAMES) {
                gArenaWork_0049 = 0;
                gArenaWork_0007 = (s16)(gArenaWork_0007 + 1);
            }
        }
        return 0;

    case BH_JAVA_FADE_PHASE_DONE:
        World_ClearBitmaskPair(0, BH_JAVA_CLEAR_BIT_DONE);
        return 1;

    default:
        return 0;
    }
}
