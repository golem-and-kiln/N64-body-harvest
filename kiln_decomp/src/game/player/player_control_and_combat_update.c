/* Sky/fog fade transitions, lightning flash and thunder effects, and 3D vector/matrix math helpers. */
#include "game_api.h"
#include "player/player_control_and_combat_update.h"

STATIC_ASSERT(sizeof(BhPlayerUpdatePosView) == 6, "BhPlayerUpdatePosView must be 6 bytes");
STATIC_ASSERT(sizeof(BhPlayerUpdateFogRange) == 4, "BhPlayerUpdateFogRange must be 4 bytes");
STATIC_ASSERT(sizeof(BhPlayerMat3f) == 36, "BhPlayerMat3f must be 36 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without pointer casts. */
static void *BhPlayerUpdate_AddrToPtr(u32 addr) {
    BhPlayerUpdateAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Registers a per-frame overlay task via World_RegisterOverlayHook using its callback ABI. */
static void BhPlayerUpdate_RegisterOverlayTask(BhPlayerOverlayFn task_fn) {
    void *fn_raw = World_RegisterOverlayHook;
    BhPlayerRegisterHookFn register_fn = fn_raw;

    (void)register_fn(task_fn);
}

/* Unregisters a per-frame overlay task via World_Routine_002 using its callback ABI. */
static void BhPlayerUpdate_UnregisterOverlayTask(BhPlayerOverlayFn task_fn) {
    void *fn_raw = World_Routine_002;
    BhPlayerUnregisterHookFn unregister_fn = fn_raw;

    (void)unregister_fn(task_fn);
}

/* Computes the two-stage cosine fade blend factor for a sky/palette fade step. */
static f32 BhPlayerUpdate_ComputeFadeBlend(s16 fade_step) {
    f32 angle_f;
    u16 angle;

    if (fade_step >= BH_FADE_STAGE_THRESHOLD) {
        angle_f = ((f32)(s16)(fade_step - BH_FADE_STAGE2_BASE) / BH_FADE_STAGE2_STEPS) * BH_FADE_HALF_TURN_F;
        angle = (u16)((u32)angle_f & BH_FADE_HALFWORD_MASK);
        return (f32)((1.0 - ((f64)(f32)coss(angle) / BH_FADE_HALF_TURN_D)) / 2.0);
    }

    angle_f = ((f32)fade_step / BH_FADE_STAGE1_STEPS) * BH_FADE_HALF_TURN_F;
    angle = (u16)((u32)angle_f & BH_FADE_HALFWORD_MASK);
    return (f32)((((f64)(f32)coss(angle) / BH_FADE_HALF_TURN_D) + 1.0) / 2.0);
}

/* Scales an 8-bit or 5-bit color channel by the active fade range (50..100% or 25..100%). */
static u8 BhPlayerUpdate_ScaleFadeChannel(u8 channel, f32 blend, u32 half_fade) {
    if (half_fade != 0U) {
        f32 scaled = (f32)((s32)channel >> 1) + ((blend * (f32)channel) / 2.0f);

        return (u8)(u32)scaled;
    }

    {
        f64 scaled = (f64)((s32)channel >> 2) + ((f64)(blend * (f32)channel) * 0.75);

        return (u8)(u32)scaled;
    }
}

/* Packs 5-bit RGB channels into an N64 RGBA5551 color word (alpha bit 0). */
static u16 BhPlayerUpdate_PackRgb555(u8 r, u8 g, u8 b) {
    return (u16)(((u32)r << BH_FADE_RGB555_R_SHIFT) +
                 ((u32)g << BH_FADE_RGB555_G_SHIFT) +
                 ((u32)b << BH_FADE_RGB555_B_SHIFT));
}

/* Computes Euclidean length of a 3D float vector using PlayerControl_057 and sqrtf. */
static f32 BhPlayerUpdate_Vec3Length(const Vec3f *vec) {
    void *vec_raw = NULL;
    f32 sq_len;

    if (vec == NULL) {
        return 0.0f;
    }

    /* Copy via non-const pointer bridge to match void * parameter of PlayerControl_057. */
    {
        Vec3f local_copy = *vec;

        vec_raw = &local_copy;
        sq_len = PlayerControl_057(vec_raw);
    }
    if ((f64)sq_len != 0.0) {
        return sqrtf(sq_len);
    }
    return sq_len;
}

/* Starts a sky/fog fade transition from step 1 with full-range (25..100%) scaling. */
void PlayerControl_049(void) {
    void *fade_timer_raw = &gGameData_0171;
    u8 *fade_timer = fade_timer_raw;

    *fade_timer = 1U;
    gGameData_0172 = 0U;
}

/* Clears the half-range sky/fog fade mode flag so transitions use the full 25..100% curve. */
void PlayerControl_050(void) {
    gGameData_0172 = 0U;
}

/* Updates the active sky/palette/fog fade transition each frame and advances its countdown. */
void PlayerControl_051(void) {
    void *fade_timer_raw = &gGameData_0171;
    u8 *fade_timer = fade_timer_raw;
    void *pal_raw = &gArenaWork_0068;
    u16 *work_pal = pal_raw;
    void *base_r_raw = &gBhConst_0010;
    const u8 *base_r = base_r_raw;
    void *base_g_raw = &gBhConst_0011;
    const u8 *base_g = base_g_raw;
    void *base_b_raw = &gBhConst_0012;
    const u8 *base_b = base_b_raw;
    void *fog_r_raw = &gBhState_0057;
    u8 *fog_r = fog_r_raw;
    void *fog_g_raw = &gBhState_0058;
    u8 *fog_g = fog_g_raw;
    void *fog_b_raw = &gBhState_0147;
    u8 *fog_b = fog_b_raw;
    void *tilemap_raw = &gArenaWork_0088;
    u16 *tilemap = tilemap_raw;
    u8 cur_timer = *fade_timer;
    f32 blend_pal;
    f32 blend_sky;
    u8 r;
    u8 g;
    u8 b;
    u8 top_r;
    u8 top_g;
    u8 top_b;
    u8 bot_r;
    u8 bot_g;
    u8 bot_b;
    s16 idx;
    s16 sky_step;

    if (cur_timer == 0U) {
        return;
    }

    blend_pal = BhPlayerUpdate_ComputeFadeBlend((s16)cur_timer);
    for (idx = 0; idx < BH_FADE_PALETTE_SIZE; idx++) {
        u8 scaled_r;
        u8 scaled_g;
        u8 scaled_b;

        Render_Routine_019((u8)idx, &r, &g, &b);
        scaled_r = BhPlayerUpdate_ScaleFadeChannel(r, blend_pal, gGameData_0172);
        scaled_g = BhPlayerUpdate_ScaleFadeChannel(g, blend_pal, gGameData_0172);
        scaled_b = BhPlayerUpdate_ScaleFadeChannel(b, blend_pal, gGameData_0172);
        work_pal[idx] = BhPlayerUpdate_PackRgb555(scaled_r, scaled_g, scaled_b);
    }

    sky_step = (cur_timer > 0U) ? (s16)(cur_timer - 1U) : (s16)cur_timer;
    blend_sky = BhPlayerUpdate_ComputeFadeBlend(sky_step);

    Render_Routine_019(gArenaWork_0065, &r, &g, &b);
    top_r = BhPlayerUpdate_ScaleFadeChannel(r, blend_sky, gGameData_0172);
    top_g = BhPlayerUpdate_ScaleFadeChannel(g, blend_sky, gGameData_0172);
    top_b = BhPlayerUpdate_ScaleFadeChannel(b, blend_sky, gGameData_0172);

    Render_Routine_019(gArenaWork_0066, &r, &g, &b);
    bot_r = BhPlayerUpdate_ScaleFadeChannel(r, blend_sky, gGameData_0172);
    bot_g = BhPlayerUpdate_ScaleFadeChannel(g, blend_sky, gGameData_0172);
    bot_b = BhPlayerUpdate_ScaleFadeChannel(b, blend_sky, gGameData_0172);

    Render_Routine_018((s32)BhPlayerUpdate_PackRgb555(top_r, top_g, top_b),
                       (s32)BhPlayerUpdate_PackRgb555(bot_r, bot_g, bot_b));
    Render_Routine_021();

    *fog_r = BhPlayerUpdate_ScaleFadeChannel(*base_r, blend_sky, gGameData_0172);
    *fog_g = BhPlayerUpdate_ScaleFadeChannel(*base_g, blend_sky, gGameData_0172);
    *fog_b = BhPlayerUpdate_ScaleFadeChannel(*base_b, blend_sky, gGameData_0172);

    TerrainCollision_120(gArenaWork_0320, gArenaWork_0321, tilemap, 0U);

    if ((*fade_timer != 0U) &&
        (gBhState_0068 == BH_FADE_GAMEPLAY_STATE) &&
        ((gGameData_0172 == 0U) || ((s32)*fade_timer >= BH_FADE_STAGE_THRESHOLD))) {
        *fade_timer = (u8)(*fade_timer - 1U);
        if ((s32)*fade_timer >= BH_FADE_WAVE_STOP_TIMER) {
            WaveAnd_062(BH_FADE_WAVE_ACTOR_ALL, BH_FADE_WAVE_EVENT_ID);
        }
    }
}

/* Per-frame overlay callback driving multi-burst lightning sky/fog flashes and delayed thunder audio. */
void PlayerControl_052(void) {
    void *delay_raw = &gGameData_0173;
    s16 *thunder_delay = delay_raw;
    void *dist_raw = &gGameData_0174;
    const s16 *storm_dist = dist_raw;
    void *end_tick_raw = &gGameData_0194;
    s16 *flash_end_tick = end_tick_raw;
    void *bursts_raw = &gGameData_0195;
    u8 *bursts_remaining = bursts_raw;
    void *base_r_raw = &gBhConst_0010;
    const u8 *base_r = base_r_raw;
    void *base_g_raw = &gBhConst_0011;
    const u8 *base_g = base_g_raw;
    void *base_b_raw = &gBhConst_0012;
    const u8 *base_b = base_b_raw;
    void *fog_r_raw = &gBhState_0057;
    u8 *fog_r = fog_r_raw;
    void *fog_g_raw = &gBhState_0058;
    u8 *fog_g = fog_g_raw;
    void *fog_b_raw = &gBhState_0147;
    u8 *fog_b = fog_b_raw;
    void *tilemap_raw = &gArenaWork_0088;
    u16 *tilemap = tilemap_raw;
    s16 end_tick = *flash_end_tick;

    if (end_tick == BH_LIGHTNING_IDLE_TICK) {
        if (gGameData_0176 != 0U) {
            *bursts_remaining = BH_LIGHTNING_BURST_MIN_COUNT;
        } else {
            *bursts_remaining = (u8)((Core_Routine_037() % 2) + BH_LIGHTNING_BURST_MIN_COUNT);
        }
        *thunder_delay = (s16)(*thunder_delay + BH_LIGHTNING_BURST_TICKS);
        end_tick = *thunder_delay;
        gArenaWork_0334 = gBhConst_0007;
        gGameData_0197 = 1U;
    }

    *flash_end_tick = end_tick;
    if ((s32)(end_tick - BH_LIGHTNING_BURST_TICKS) < (s32)*thunder_delay) {
        s16 elapsed = (s16)(end_tick - *thunder_delay);
        f32 dist_atten = (f32)((f64)*storm_dist * BH_LIGHTNING_DIST_ATTEN_512);
        s32 fog_flash = (s32)(s16)(BH_LIGHTNING_FOG_BASE - (BH_LIGHTNING_FOG_DIST_SCALE * dist_atten)) -
                        ((s32)elapsed * BH_LIGHTNING_FOG_TICK_STEP);
        u8 fog_byte = (fog_flash < 0) ? 0U : (u8)fog_flash;
        s32 sky_flash = (s32)(s16)(BH_LIGHTNING_SKY_BASE - (BH_LIGHTNING_SKY_DIST_SCALE * dist_atten)) -
                        (s32)elapsed;
        u8 sky_ch = (sky_flash < 0) ? 0U : (u8)sky_flash;
        u16 sky_color = BhPlayerUpdate_PackRgb555(sky_ch, sky_ch, sky_ch);
        s32 inv_elapsed = BH_LIGHTNING_BURST_LAST_OFFSET - (s32)elapsed;

        *fog_r = fog_byte;
        *fog_g = fog_byte;
        *fog_b = fog_byte;
        Render_Routine_018((s32)sky_color, (s32)sky_color);

        gBhConst_0007 = (s16)(gArenaWork_0334 -
                              ((s32)((f64)inv_elapsed * (1.0 - (f64)dist_atten)) * BH_LIGHTNING_FOG_NEAR_STEP));
        gGameData_0175 = 1U;
        TerrainCollision_120(gArenaWork_0320, gArenaWork_0321, tilemap, 0U);

        if ((inv_elapsed == BH_LIGHTNING_BURST_LAST_OFFSET) && (*bursts_remaining != 0U)) {
            *bursts_remaining = (u8)(*bursts_remaining - 1U);
        }

        if (*flash_end_tick == (*thunder_delay + BH_LIGHTNING_BURST_LAST_OFFSET)) {
            gGameData_0196 = 1U;
            if (*bursts_remaining != 0U) {
                *thunder_delay = (s16)(*thunder_delay + BH_LIGHTNING_BURST_TICKS);
                *flash_end_tick = (s16)(*thunder_delay - 1);
            }
        } else if ((*bursts_remaining != 0U) && ((Core_Routine_037() % 8) == 0)) {
            *thunder_delay = (s16)(*thunder_delay + BH_LIGHTNING_BURST_TICKS);
            *flash_end_tick = (s16)(*thunder_delay - 1);
        }
    }

    if (((gGameData_0176 != 0U) && (gGameData_0197 != 0U)) ||
        ((gGameData_0176 == 0U) && (*thunder_delay <= 0))) {
        f64 raw_atten = (f64)*storm_dist * BH_LIGHTNING_DIST_ATTEN_256;
        f32 vol_atten = (raw_atten > 1.0) ? 1.0f : (f32)raw_atten;
        s16 pan = WaveAnd_055(BH_LIGHTNING_SFX_PAN_MIN, 0, BH_LIGHTNING_SFX_PAN_MAX);

        gGameData_0197 = 0U;
        if (gBhState_0051 == BH_LIGHTNING_ERA_AUDIO_ALT) {
            f32 sfx_vol = (f32)((BH_LIGHTNING_SFX_VOL_BASE - ((f64)vol_atten * BH_LIGHTNING_SFX_VOL_BASE)) +
                                BH_LIGHTNING_SFX_VOL_MIN);
            f32 sfx_dist = (gGameData_0176 != 0U) ? 0.0f : (f32)((s32)*storm_dist * BH_LIGHTNING_SFX_DIST_MUL);

            Audio_Routine_055(NULL, BH_LIGHTNING_SFX_ID, sfx_dist, pan, sfx_vol);
        } else {
            Audio_Routine_055(NULL, BH_LIGHTNING_SFX_ID, (f32)((s32)*storm_dist * BH_LIGHTNING_SFX_DIST_MUL),
                              pan, BH_LIGHTNING_SFX_VOL_DEFAULT);
        }
    }

    if ((gGameData_0196 != 0U) || (*thunder_delay <= 0)) {
        if (gArenaWork_0331 == BH_LIGHTNING_SKY_MODE_HALF) {
            *fog_r = (u8)((s32)*base_r / 2);
            *fog_g = (u8)((s32)*base_g / 2);
            *fog_b = (u8)((s32)*base_b / 2);
        } else if (gArenaWork_0331 == BH_LIGHTNING_SKY_MODE_DARK) {
            *fog_r = 0U;
            *fog_g = 0U;
            *fog_b = 0U;
        } else {
            *fog_r = *base_r;
            *fog_g = *base_g;
            *fog_b = *base_b;
        }

        gBhConst_0007 = gArenaWork_0334;
        Render_Routine_017();
        gGameData_0196 = 0U;
        gGameData_0175 = 0U;
        TerrainCollision_120(gArenaWork_0320, gArenaWork_0321, tilemap, 0U);
    }

    if (*thunder_delay <= 0) {
        *flash_end_tick = BH_LIGHTNING_IDLE_TICK;
        BhPlayerUpdate_UnregisterOverlayTask(PlayerControl_052);
    }

    if (*thunder_delay != 0) {
        *thunder_delay = (s16)(*thunder_delay - 1);
    }
}

/* Triggers a lightning storm flash/thunder sequence centered at (target_x, target_z) if idle. */
s32 PlayerControl_053(s16 target_x, s16 target_z, s32 instant_flash) {
    void *fade_timer_raw = &gGameData_0171;
    const u8 *fade_timer = fade_timer_raw;
    void *overlay_lock_raw = &gGameData_0170;
    const u8 *overlay_lock = overlay_lock_raw;
    void *delay_raw = &gGameData_0173;
    s16 *thunder_delay = delay_raw;
    void *dist_raw = &gGameData_0174;
    s16 *storm_dist = dist_raw;
    void *player_raw = BhPlayerUpdate_AddrToPtr(gBhState_0019);
    const BhPlayerUpdatePosView *player = player_raw;
    void *fog_table_raw = &gBhConst_0009;
    const BhPlayerUpdateFogRange *fog_table = fog_table_raw;
    s32 dx;
    s32 dz;
    s32 abs_dx;
    s32 abs_dz;

    if ((*thunder_delay != 0) || (*fade_timer != 0U) || (*overlay_lock != 0U)) {
        return 0;
    }

    gGameData_0176 = (u32)instant_flash;
    dx = ((s32)player->pos_x >> BH_LIGHTNING_COORD_SHIFT) - (s32)target_x;
    abs_dx = (-dx < dx) ? dx : -dx;
    dz = ((s32)player->pos_z >> BH_LIGHTNING_COORD_SHIFT) - (s32)target_z;
    abs_dz = (-dz < dz) ? dz : -dz;

    *storm_dist = (s16)sqrtf((f32)((abs_dx * abs_dx) + (abs_dz * abs_dz)));
    *thunder_delay = (instant_flash != 0) ? 0 : (s16)(*storm_dist / 2);

    gBhConst_0007 = fog_table[gBhState_0004 - 1].near_dist;
    BhPlayerUpdate_RegisterOverlayTask(PlayerControl_052);
    return 1;
}

/* Multiplies a 3x3 column-major float matrix by a 3D vector: out = mtx * in. */
void PlayerControl_054(void *mtx_ptr, f32 *vec_in, f32 *vec_out) {
    const BhPlayerMat3f *mtx = mtx_ptr;
    void *in_raw = vec_in;
    const Vec3f *in = in_raw;
    void *out_raw = vec_out;
    Vec3f *out = out_raw;

    out->x = (mtx->m[2][0] * in->z) + ((in->x * mtx->m[0][0]) + (in->y * mtx->m[1][0]));
    out->y = (mtx->m[2][1] * in->z) + ((in->x * mtx->m[0][1]) + (in->y * mtx->m[1][1]));
    out->z = (mtx->m[2][2] * in->z) + ((in->x * mtx->m[0][2]) + (in->y * mtx->m[1][2]));
}

/* Computes the 3D cross product out = vec_a x vec_b. */
void PlayerControl_055(f32 *vec_a, f32 *vec_b, f32 *vec_out) {
    void *a_raw = vec_a;
    const Vec3f *a = a_raw;
    void *b_raw = vec_b;
    const Vec3f *b = b_raw;
    void *out_raw = vec_out;
    Vec3f *out = out_raw;

    out->x = (a->y * b->z) - (a->z * b->y);
    out->y = (a->z * b->x) - (a->x * b->z);
    out->z = (a->x * b->y) - (a->y * b->x);
}

/* Divides each component of a 3D vector by a scalar divisor: out = in / divisor. */
void PlayerControl_056(f32 divisor, f32 *vec_in, f32 *vec_out) {
    void *in_raw = vec_in;
    const Vec3f *in = in_raw;
    void *out_raw = vec_out;
    Vec3f *out = out_raw;

    out->x = in->x / divisor;
    out->y = in->y / divisor;
    out->z = in->z / divisor;
}

/* Returns the squared Euclidean length of a 3D float vector. */
f32 PlayerControl_057(void *vec_ptr) {
    const Vec3f *vec = vec_ptr;

    return (vec->x * vec->x) + (vec->y * vec->y) + (vec->z * vec->z);
}

/* Returns 0.0f to match bh_prototypes.h void ABI; MIPS callers pass a Vec3f * in $a0 to compute length. */
f32 PlayerControl_058(void) {
    return BhPlayerUpdate_Vec3Length(NULL);
}

/* Normalizes a 3D vector into vec_out, copying unchanged when its length is zero. */
void PlayerControl_059(f32 *vec_in, f32 *vec_out) {
    void *in_raw = vec_in;
    const Vec3f *in = in_raw;
    void *out_raw = vec_out;
    Vec3f *out = out_raw;
    f32 length = BhPlayerUpdate_Vec3Length(in);

    if ((f64)length == 0.0) {
        *out = *in;
        return;
    }

    PlayerControl_056(length, vec_in, vec_out);
}

/* Returns the 3D dot product of vec_a and vec_b. */
f32 PlayerControl_060(f32 *vec_a, f32 *vec_b) {
    void *a_raw = vec_a;
    const Vec3f *a = a_raw;
    void *b_raw = vec_b;
    const Vec3f *b = b_raw;

    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}
