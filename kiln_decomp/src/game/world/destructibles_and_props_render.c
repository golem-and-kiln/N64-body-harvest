/* Ambient flock simulation and rendering, F3DEX effects state setup, staggered explosion barrage, and glow quads. */
#include "game_api.h"
#include "world/destructibles_and_props_render.h"

STATIC_ASSERT(sizeof(BhDrndGfxCmd) == 0x08, "BhDrndGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhDrndVtx) == 0x10, "BhDrndVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhDrndFlockBoid) == 0x1C, "BhDrndFlockBoid must be 28 bytes");
STATIC_ASSERT(sizeof(BhDrndFlockLeader) == 0x1C, "BhDrndFlockLeader must be 28 bytes");
STATIC_ASSERT(sizeof(BhDrndFlock) == 0x1EC, "BhDrndFlock must be 492 bytes");

/* Converts a 32-bit guest virtual address into a host void pointer without casts. */
static void *BhDrnd_AddrToPtr(u32 addr) {
    BhDrndAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest address without casts. */
static u32 BhDrnd_PtrToAddr(const void *ptr) {
    BhDrndAddrConv conv = { 0 };

    conv.const_ptr = ptr;
    return (u32)conv.addr;
}

/* Invokes BhWorld_TestBitmaskPair with its two-argument s32 return ABI. */
static s32 BhDrnd_TestBitmaskPair(s32 group_idx, s32 bit_idx) {
    BhDrndAddrConv conv = { 0 };

    conv.void_fn = BhWorld_TestBitmaskPair;
    return conv.bitmask_test_fn(group_idx, bit_idx);
}

/* Appends one 64-bit RSP/RDP display list command to gBhState_0023. */
static void BhDrnd_EmitGfxCmd(u32 w0, u32 w1) {
    void *cmd_raw = BhDrnd_AddrToPtr(gBhState_0023);
    BhDrndGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhDrndGfxCmd);
    cmd->w0 = w0;
    cmd->w1 = w1;
}

/* Clamps a signed 32-bit velocity component symmetrically to [-limit, limit]. */
static s32 BhDrnd_ClampVelocity(s32 vel, s32 limit) {
    if (vel > limit) {
        return limit;
    }
    if (vel < -limit) {
        return -limit;
    }
    return vel;
}

/* Updates active ambient flocks in Era 1 and spawns replacement flocks near the player. */
void DestructiblesAnd_085(void) {
    s32 active_flocks = 0;

    if (gBhState_0004 == BH_DRND_ERA_GREECE) {
        void *flock_raw = &gArenaWork_0342;
        BhDrndFlock *last_flock = flock_raw;
        void *player_raw = BhDrnd_AddrToPtr(gBhState_0019);
        const BhDrndPlayerState *player = player_raw;
        s32 flock_idx;

        for (flock_idx = 0; flock_idx < BH_DRND_FLOCK_COUNT; flock_idx++) {
            BhDrndFlock *flock = last_flock - flock_idx;
            s16 count = flock->count;

            if (count != 0) {
                s32 leader_x = flock->leader.pos_x + flock->leader.vel_x;
                s32 leader_z = flock->leader.pos_z + flock->leader.vel_z;
                s32 ground_y;
                s32 water_y;
                s16 prev_timer;
                s32 dist_x;
                s32 dist_z;

                flock->leader.pos_x = leader_x;
                flock->leader.pos_z = leader_z;
                flock->alt_offset += flock->alt_vel;

                ground_y = PlayerControl_012((s16)(leader_x >> 8), (s16)(leader_z >> 8));
                water_y = gArenaWork_0009 << 8;
                if (ground_y < water_y) {
                    ground_y = water_y;
                }
                flock->leader.pos_y = ground_y + flock->alt_offset;

                if (flock->leader.pos_x > BH_DRND_FLOCK_WORLD_MAX) {
                    flock->leader.vel_x = -BH_DRND_FLOCK_LEADER_SPEED;
                    flock->leader.vel_z = 0;
                    flock->heading = (s16)BH_DRND_FLOCK_HEADING_NEG_X;
                }
                if (flock->leader.pos_x < BH_DRND_FLOCK_WORLD_MIN) {
                    flock->leader.vel_x = BH_DRND_FLOCK_LEADER_SPEED;
                    flock->leader.vel_z = 0;
                    flock->heading = BH_DRND_FLOCK_HEADING_POS_X;
                }
                if (flock->leader.pos_z > BH_DRND_FLOCK_WORLD_MAX) {
                    flock->leader.vel_x = 0;
                    flock->leader.vel_z = -BH_DRND_FLOCK_LEADER_SPEED;
                    flock->heading = (s16)BH_DRND_FLOCK_HEADING_NEG_Z;
                }
                if (flock->leader.pos_z < BH_DRND_FLOCK_WORLD_MIN) {
                    flock->leader.vel_x = 0;
                    flock->leader.vel_z = BH_DRND_FLOCK_LEADER_SPEED;
                    flock->heading = BH_DRND_FLOCK_HEADING_POS_Z;
                }

                prev_timer = flock->turn_timer;
                flock->turn_timer = (s16)(prev_timer - 1);
                if (prev_timer <= 0) {
                    s16 new_heading;

                    flock->turn_timer = (s16)(Core_Routine_037() & BH_DRND_FLOCK_TURN_TIMER_MASK);
                    flock->alt_vel = 0;
                    new_heading = (s16)((flock->heading +
                                         (Core_Routine_037() & BH_DRND_FLOCK_TURN_JITTER_MASK)) -
                                        BH_DRND_FLOCK_TURN_JITTER_BIAS);
                    flock->heading = new_heading;
                    flock->leader.vel_x = (s32)(((f64)(f32)coss((u16)new_heading) / BH_DRND_FLOCK_TRIG_SCALE_D) *
                                                BH_DRND_FLOCK_LEADER_SPEED_D);
                    flock->leader.vel_z = (s32)(((f64)(f32)sins((u16)flock->heading) / BH_DRND_FLOCK_TRIG_SCALE_D) *
                                                BH_DRND_FLOCK_LEADER_SPEED_D);
                }

                dist_x = Render_Routine_012((s16)(((flock->leader.pos_x >> 8) - (s32)player->pos_x) >> 8));
                dist_z = Render_Routine_012((s16)(((flock->leader.pos_z >> 8) - (s32)player->pos_z) >> 8));
                if ((dist_x + dist_z) >= BH_DRND_FLOCK_DESPAWN_DIST) {
                    flock->count = 0;
                } else {
                    s32 boid_idx;

                    active_flocks++;
                    for (boid_idx = (s32)count - 1; boid_idx >= 0; boid_idx--) {
                        BhDrndFlockBoid *boid = &flock->boids[boid_idx];
                        s32 accel_x = (boid->pos_x < flock->leader.pos_x) ? BH_DRND_BOID_ACCEL_XZ
                                                                          : -BH_DRND_BOID_ACCEL_XZ;
                        s32 accel_y = (boid->pos_y < flock->leader.pos_y) ? BH_DRND_BOID_ACCEL_Y_UP
                                                                          : -BH_DRND_BOID_ACCEL_Y_DOWN;
                        s32 accel_z = (boid->pos_z < flock->leader.pos_z) ? BH_DRND_BOID_ACCEL_XZ
                                                                          : -BH_DRND_BOID_ACCEL_XZ;
                        s32 next_vx = boid->vel_x + accel_x;
                        s32 next_vy = boid->vel_y + accel_y;
                        s32 next_vz = boid->vel_z + accel_z;

                        boid->pos_x += next_vx;
                        boid->pos_y += next_vy;
                        boid->pos_z += next_vz;
                        boid->wing_phase = (s16)(boid->wing_phase - 1);
                        if (boid->wing_phase < 0) {
                            boid->wing_phase = BH_DRND_BOID_WING_PHASE_MAX;
                        }

                        boid->vel_y = BhDrnd_ClampVelocity(next_vy, BH_DRND_BOID_VEL_Y_MAX);
                        boid->vel_x = BhDrnd_ClampVelocity(next_vx, BH_DRND_BOID_VEL_XZ_MAX);
                        boid->vel_z = BhDrnd_ClampVelocity(next_vz, BH_DRND_BOID_VEL_XZ_MAX);
                    }
                }
            }
        }

        if (((gBhState_0017 & BH_DRND_FRAME_TICK_MASK) == 0U) && (active_flocks < BH_DRND_FLOCK_COUNT)) {
            s16 cos_spawn = coss((u16)Core_Routine_037());
            s16 sin_spawn = sins((u16)Core_Routine_037());
            s16 spawn_x = (s16)(s32)((((f64)(f32)cos_spawn / BH_DRND_FLOCK_TRIG_SCALE_D) *
                                      BH_DRND_FLOCK_SPAWN_RADIUS_D) +
                                     (f64)player->pos_x);
            s16 spawn_z = (s16)(s32)((((f64)(f32)sin_spawn / BH_DRND_FLOCK_TRIG_SCALE_D) *
                                      BH_DRND_FLOCK_SPAWN_RADIUS_D) +
                                     (f64)player->pos_z);
            s16 spawn_count = (s16)((Core_Routine_037() % BH_DRND_FLOCK_MAX_BOIDS) + 1);

            DestructiblesAnd_084(spawn_x, 0, spawn_z, spawn_count);
        }
    }
}

/* Renders all active ambient flocks in Era 1 as two-triangle winged billboard sprites. */
void DestructiblesAnd_086(s16 unused_p0, s16 unused_p1, s16 *unused_p2) {
    (void)unused_p0;
    (void)unused_p1;
    (void)unused_p2;

    if ((gBhState_0004 == BH_DRND_ERA_GREECE) && (gBhState_0039 != BH_DRND_SUBMODE_SKIP_RENDER)) {
        void *flock_raw = &gArenaWork_0342;
        const BhDrndFlock *last_flock = flock_raw;
        void *wing_tbl_raw = &gGameData_0205;
        const s32 *wing_y_table = wing_tbl_raw;
        s32 flock_idx;

        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_TILESYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADSYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_CLEAR_GEOM, BH_DRND_GFX_GEOM_FLOCK_CLEAR);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14, BH_DRND_GFX_CYC_1CYCLE);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_TEXTURE, BH_DRND_GFX_SP_TEXTURE_ON);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_SET_GEOM, BH_DRND_GFX_GEOM_FLOCK_SET);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETCOMBINE_W0, BH_DRND_GFX_DP_SETCOMBINE_FLOCK);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_L, BH_DRND_GFX_RM_XLU_SURF);

        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTIMG_TLUT, BhDrnd_PtrToAddr(gRspSegment_0107));
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTILE_LOAD_TLUT, BH_DRND_GFX_DP_SETTILE_TLUT_W1);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADSYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADTLUT, BH_DRND_GFX_DP_LOADTLUT_16);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);

        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTILE_DRAW_FLOCK, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTILESIZE, BH_DRND_GFX_DP_SETTILESIZE_FLOCK);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTIMG_CI4, BhDrnd_PtrToAddr(gRspSegment_0108));
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_TILESYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTILE_LOAD_CI4, BH_DRND_GFX_DP_SETTILE_TLUT_W1);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADSYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADBLOCK, BH_DRND_GFX_DP_LOADBLOCK_FLOCK);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);

        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14_Z, BH_DRND_GFX_ZS_PRIM);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_TILESYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADSYNC, 0U);

        for (flock_idx = 0; flock_idx < BH_DRND_FLOCK_COUNT; flock_idx++) {
            const BhDrndFlock *flock = last_flock - flock_idx;
            s16 count = flock->count;

            if (count != 0) {
                s32 boid_idx;

                for (boid_idx = (s32)count - 1; boid_idx >= 0; boid_idx--) {
                    const BhDrndFlockBoid *boid = &flock->boids[boid_idx];
                    s16 wing_phase = boid->wing_phase;
                    s16 bx = (s16)(boid->pos_x >> 8);
                    s16 by = (s16)((wing_y_table[wing_phase] + boid->pos_y) >> 8);
                    s16 bz = (s16)(boid->pos_z >> 8);
                    s16 heading = Core_Routine_035((f32)boid->vel_z, (f32)boid->vel_x);
                    u16 wing_angle = (u16)(-heading);
                    s16 wing_step;
                    f64 wing_span;
                    s16 wing_dx;
                    s16 wing_dz;
                    s16 top_y;
                    u32 vtx_addr;
                    void *vtx_raw;
                    BhDrndVtx *vtx;
                    s32 vi;

                    if ((wing_phase >= BH_DRND_BOID_WING_MID_MAX) ||
                        (wing_phase < BH_DRND_BOID_WING_MID_MIN)) {
                        wing_step = wing_phase & 3;
                        if (wing_step == 3) {
                            wing_step = 1;
                        }
                    } else {
                        wing_step = 2;
                    }

                    wing_span = (f64)((s16)(wing_step * BH_DRND_BOID_WING_STEP_UNIT) + BH_DRND_BOID_WING_STEP_UNIT);
                    wing_dx = (s16)(s32)(((f64)(f32)coss(wing_angle) / BH_DRND_FLOCK_TRIG_SCALE_D) * wing_span);
                    wing_dz = (s16)(s32)(((f64)(f32)sins(wing_angle) / BH_DRND_FLOCK_TRIG_SCALE_D) * wing_span);
                    top_y = (s16)(by + BH_DRND_BOID_HEAD_Y_OFFSET);

                    vtx_addr = gBhState_0040;
                    vtx_raw = BhDrnd_AddrToPtr(vtx_addr);
                    vtx = vtx_raw;
                    gBhState_0040 += (u32)(BH_DRND_BOID_VTX_COUNT * sizeof(BhDrndVtx));

                    vtx[0].x = bx;
                    vtx[0].y = by;
                    vtx[0].z = bz;
                    vtx[0].s = BH_DRND_BOID_TC_MAX;
                    vtx[0].t = BH_DRND_BOID_TC_MID;

                    vtx[1].x = bx;
                    vtx[1].y = top_y;
                    vtx[1].z = bz;
                    vtx[1].s = BH_DRND_BOID_TC_MAX;
                    vtx[1].t = 0;

                    vtx[2].x = (s16)(bx + wing_dx);
                    vtx[2].y = top_y;
                    vtx[2].z = (s16)(bz + wing_dz);
                    vtx[2].s = 0;
                    vtx[2].t = BH_DRND_BOID_TC_MID;

                    vtx[3].x = (s16)(bx - wing_dx);
                    vtx[3].y = top_y;
                    vtx[3].z = (s16)(bz - wing_dz);
                    vtx[3].s = BH_DRND_BOID_TC_MAX;
                    vtx[3].t = 0;

                    vtx[4].x = (s16)(bx + (boid->vel_x >> 7));
                    vtx[4].y = (s16)(by + (boid->vel_y >> 7) + BH_DRND_BOID_HEAD_Y_OFFSET);
                    vtx[4].z = (s16)(bz + (boid->vel_z >> 7));
                    vtx[4].s = 0;
                    vtx[4].t = BH_DRND_BOID_TC_MID;

                    vtx[5].x = vtx[4].x;
                    vtx[5].y = vtx[4].y;
                    vtx[5].z = vtx[4].z;
                    vtx[5].s = 0;
                    vtx[5].t = 0;

                    for (vi = 0; vi < BH_DRND_BOID_VTX_COUNT; vi++) {
                        vtx[vi].flag = 0U;
                        vtx[vi].r = 0U;
                        vtx[vi].g = 0U;
                        vtx[vi].b = 0U;
                        vtx[vi].a = BH_DRND_BOID_ALPHA;
                    }

                    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_VTX_6, vtx_addr & BH_DRND_K0_PHYS_MASK);
                    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_TRI1, BH_DRND_GFX_TRI1_014);
                    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_TRI1, BH_DRND_GFX_TRI1_235);
                }
            }
        }

        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_TILESYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETCOMBINE_END_W0, BH_DRND_GFX_DP_SETCOMBINE_END_W1);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_L, BH_DRND_GFX_RM_OPA_SURF);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14_Z, 0U);
        BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14, BH_DRND_GFX_CYC_COPY_OR_MASK);
    }
}

/* Loads the base identity modelview matrix for underwater effects rendering. */
void DestructiblesAnd_087(void) {
    u32 base_mtx_phys = BhDrnd_PtrToAddr(&gBhConst_0179) & BH_DRND_K0_PHYS_MASK;

    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_MTX_MV_LOAD, base_mtx_phys);
}

/* Loads the base modelview matrix and renders water-surface particles, flocks, HUD markers, and props. */
void DestructiblesAnd_088(void) {
    u32 base_mtx_phys = BhDrnd_PtrToAddr(&gBhConst_0179) & BH_DRND_K0_PHYS_MASK;

    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_MTX_MV_LOAD, base_mtx_phys);
    DestructiblesAnd_013();
    DestructiblesAnd_086(0, 0, NULL);
    HudAnd_069();
    DestructiblesAnd_078();
}

/* Updates per-frame weather, ambient flocks, explosion barrages, and active world props. */
void DestructiblesAnd_089(void) {
    if ((gBhState_0004 == BH_DRND_ERA_JAVA) && (BhDrnd_TestBitmaskPair(0, BH_DRND_BIT_WEATHER_SKIP) == 0)) {
        DestructiblesAnd_063();
    } else if (gBhState_0004 == BH_DRND_ERA_SIBERIA) {
        DestructiblesAnd_063();
    }

    DestructiblesAnd_055();
    if (gBhState_0483 == BH_DRND_RENDER_ABORT) {
        DestructiblesAnd_085();
    }
    DestructiblesAnd_079();
    DestructiblesAnd_073();
}

/* Advances the staggered explosion barrage timer and spawns randomized explosions within its target zone. */
void DestructiblesAnd_090(void) {
    if (gArenaWork_0422 != 0U) {
        if (gArenaWork_0428 == 1U) {
            void *player_raw = BhDrnd_AddrToPtr(gBhState_0019);
            const BhDrndPlayerState *player = player_raw;

            gArenaWork_0425 = player->pos_x;
            gArenaWork_0426 = player->pos_z;
        }

        gArenaWork_0424 = (u8)(gArenaWork_0424 - 1U);
        if (gArenaWork_0424 == 0U) {
            u16 rand_x = (u16)(s16)Core_Routine_037();
            s32 ground_y = PlayerControl_012(gArenaWork_0425, gArenaWork_0426);
            u16 rand_z = (u16)(s16)Core_Routine_037();
            s32 span = (s32)gArenaWork_0427 * 2;
            s16 spawn_x = (s16)((((s32)rand_x % span) + (s32)gArenaWork_0425) - (s32)gArenaWork_0427);
            s16 spawn_y = (s16)((ground_y >> 8) + BH_DRND_BARRAGE_Y_OFFSET);
            s16 spawn_z = (s16)((((s32)rand_z % span) + (s32)gArenaWork_0426) - (s32)gArenaWork_0427);
            u16 radius = (u16)((Core_Routine_037() % BH_DRND_BARRAGE_RAD_MOD) + BH_DRND_BARRAGE_RAD_BASE);

            DestructiblesAnd_034(spawn_x, spawn_y, spawn_z, radius, 0U, NULL);
            gArenaWork_0424 = gArenaWork_0423;
            gArenaWork_0422 = (u8)(gArenaWork_0422 - 1U);
        }
    }
}

/* Schedules a staggered sequence of random explosions around (center_x, center_z) over a duration. */
void DestructiblesAnd_091(s16 center_x, s16 center_z, s16 half_span, s32 count, u8 duration, u8 follow_player) {
    u8 clamped_count = (u8)((u32)count & BH_DRND_BYTE_MASK);
    u8 interval_div = clamped_count;
    u8 interval;

    gArenaWork_0422 = clamped_count;
    if (duration < clamped_count) {
        interval_div = duration;
    }
    interval = (u8)((s32)duration / (s32)interval_div);
    gArenaWork_0423 = interval;
    gArenaWork_0424 = interval;
    gArenaWork_0425 = center_x;
    gArenaWork_0426 = center_z;
    gArenaWork_0427 = half_span;
    gArenaWork_0428 = follow_player;
}

/* Spawns era-appropriate wheel dust or impact smoke at a ground contact point. */
void DestructiblesAnd_092(s16 pos_x, s16 pos_z, s16 intensity) {
    if ((gBhState_0004 == BH_DRND_ERA_GREECE) || (gBhState_0004 == BH_DRND_ERA_AMERICA)) {
        DestructiblesAnd_029(pos_x, (s16)(PlayerControl_012(pos_x, pos_z) >> 8), pos_z, intensity);
        return;
    }

    if (gBhState_0004 == BH_DRND_ERA_JAVA) {
        HudAnd_029(
            pos_x,
            pos_z,
            BH_DRND_DUST_SCALE,
            BH_DRND_DUST_R,
            BH_DRND_DUST_G,
            BH_DRND_DUST_B,
            (u8)((intensity / BH_DRND_DUST_ALPHA_DIV) + BH_DRND_DUST_ALPHA_BASE)
        );
    }
}

/* Configures RSP/RDP pipeline state for translucent textured 3D effects. */
void DestructiblesAnd_093(void) {
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14, BH_DRND_GFX_CYC_1CYCLE);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_CLEAR_GEOM, BH_DRND_GFX_GEOM_FX_CLEAR);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_SET_GEOM, BH_DRND_GFX_GEOM_FX_SET_ON);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_TEXTURE, BH_DRND_GFX_SP_TEXTURE_ON);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H12, BH_DRND_GFX_TF_BILERP);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H06, 0U);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H19, BH_DRND_GFX_ALPHA_DITHER_VAL);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_L, BH_DRND_GFX_RM_XLU_SURF);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14_Z, 0U);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
}

/* Restores RSP/RDP pipeline state after translucent textured 3D effects. */
void DestructiblesAnd_094(void) {
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14, BH_DRND_GFX_CYC_COPY_OR_MASK);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETCOMBINE_W0, BH_DRND_GFX_DP_SETCOMBINE_FX_OFF);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_L, BH_DRND_GFX_RM_OPA_SURF);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETOTHERMODE_H14_Z, BH_DRND_GFX_ZS_PRIM);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_SP_SET_GEOM, BH_DRND_GFX_GEOM_FX_SET_OFF);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
}

/* Renders a randomized 32x32 IA8 glow billboard at the given world position. */
void DestructiblesAnd_095(s16 pos_x, s16 pos_y, s16 pos_z) {
    s32 tex_slice = Core_Routine_037() % BH_DRND_GLOW_TEX_SLICE_COUNT;
    u32 tex_phys = BhDrnd_PtrToAddr(&gRspSegment_0066[tex_slice << BH_DRND_GLOW_TEX_STRIDE_SHIFT]) &
                   BH_DRND_K0_PHYS_MASK;

    DestructiblesAnd_093();
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETCOMBINE_GLOW_W0, BH_DRND_GFX_DP_SETCOMBINE_GLOW_W1);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTIMG_IA8, tex_phys);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTILE_LOAD_IA8, BH_DRND_GFX_DP_SETTILE_IA8_W1);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADSYNC, 0U);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_LOADBLOCK, BH_DRND_GFX_DP_LOADBLOCK_32_IA8);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTILE_DRAW_32, BH_DRND_GFX_DP_SETTILE_DRAW_W1);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_SETTILESIZE, BH_DRND_GFX_DP_SETTILESIZE_32);
    BhDrnd_EmitGfxCmd(BH_DRND_GFX_DP_PIPESYNC, 0U);

    gArenaWork_0359 = BH_DRND_GLOW_TEX_DIM;
    gArenaWork_0360 = BH_DRND_GLOW_TEX_DIM;
    gBhConstFlt_0103 = (f32)pos_x;
    gBhConstFlt_0104 = (f32)pos_y;
    gBhConstFlt_0105 = (f32)pos_z;
    gArenaWork_0357 = BhDrnd_PtrToAddr(&gArenaWork_0348);
    gBhConstFlt_0106 = BH_DRND_GLOW_QUAD_SCALE;
    gArenaWork_0358 = BH_DRND_GLOW_ALPHA;
    DestructiblesAnd_006();
    DestructiblesAnd_094();
}

/* Turns the player toward target on foot, or updates the quantized 8-direction relative bearing in a vehicle. */
void DestructiblesAnd_096(void *target_raw) {
    const BhDrndTargetPos *target = target_raw;
    void *player_raw = BhDrnd_AddrToPtr(gBhState_0019);
    BhDrndPlayerState *player = player_raw;
    s16 dx = (s16)(target->pos_x - player->pos_x);
    s16 dz = (s16)(target->pos_z - player->pos_z);
    s16 bearing = Core_Routine_035((f32)dx, (f32)dz);

    if (player->vehicle_id == 0U) {
        player->yaw = bearing;
        return;
    }
    gArenaWork_0146 = (s16)(((bearing - player->yaw) + BH_DRND_TARGET_OCTANT_BIAS) >> BH_DRND_TARGET_OCTANT_SHIFT);
}
