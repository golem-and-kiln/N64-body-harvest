/* Overview map rendering, stage/zone camera interpolation, hero/vehicle map blips, and minimap radar initialization. */
#include "game_api.h"
#include "render/scene_and_models_core.h"

STATIC_ASSERT(sizeof(BhSceneGfxCmd) == 8, "BhSceneGfxCmd must be 8 bytes");
STATIC_ASSERT(sizeof(BhSceneVtx) == 16, "BhSceneVtx must be 16 bytes");
STATIC_ASSERT(sizeof(BhSceneMapView) == 0x14, "BhSceneMapView must be 20 bytes");
STATIC_ASSERT(sizeof(BhSceneStageDef) == 0x0A, "BhSceneStageDef must be 10 bytes");
STATIC_ASSERT(sizeof(BhSceneEraStages) == 0x32, "BhSceneEraStages must be 50 bytes");
STATIC_ASSERT(sizeof(BhSceneMissionEntry) == 4, "BhSceneMissionEntry must be 4 bytes");
STATIC_ASSERT(sizeof(BhSceneEraZoneEntry) == 0x10, "BhSceneEraZoneEntry must be 16 bytes");
STATIC_ASSERT(sizeof(BhSceneEraZoneTable) == 0x200, "BhSceneEraZoneTable must be 512 bytes");
STATIC_ASSERT(sizeof(BhSceneWallSegment) == 2, "BhSceneWallSegment must be 2 bytes");
STATIC_ASSERT(sizeof(BhSceneWallPoint) == 4, "BhSceneWallPoint must be 4 bytes");
STATIC_ASSERT(sizeof(BhSceneAnimPart) == 0x40, "BhSceneAnimPart must be 64 bytes");
STATIC_ASSERT(sizeof(BhSceneActor) == 0x50, "BhSceneActor must be 80 bytes");
STATIC_ASSERT(sizeof(BhSceneVehicle) == 0x5C, "BhSceneVehicle must be 92 bytes");
STATIC_ASSERT(sizeof(BhSceneRadarSlot) == 0x20, "BhSceneRadarSlot must be 32 bytes");

/* Converts a 32-bit guest virtual address into an opaque host pointer without casts. */
static void *BhScene_ResolveAddr(u32 addr) {
    BhSceneAddrConv conv = { 0 };

    conv.addr = (uintptr_t)addr;
    return conv.ptr;
}

/* Converts a host pointer into a 32-bit guest virtual address without casts. */
static u32 BhScene_ExtractAddr(const void *ptr) {
    BhSceneAddrConv conv = { 0 };

    conv.addr = (uintptr_t)ptr;
    return (u32)conv.addr;
}

/* Converts a host pointer into a masked 29-bit KSEG0 physical address. */
static u32 BhScene_K0PhysAddr(const void *ptr) {
    return BhScene_ExtractAddr(ptr) & BH_SCENE_K0_PHYS_MASK;
}

/* Appends one 64-bit RSP/RDP command to the primary display list cursor. */
static void BhScene_EmitGfxCmd(u32 word0, u32 word1) {
    void *cmd_raw = BhScene_ResolveAddr(gBhState_0023);
    BhSceneGfxCmd *cmd = cmd_raw;

    gBhState_0023 += (u32)sizeof(BhSceneGfxCmd);
    cmd->word0 = word0;
    cmd->word1 = word1;
}

/* Appends a 64-bit RSP/RDP command to both the primary and secondary display lists. */
static void BhScene_EmitDualGfxCmd(u32 word0, u32 word1) {
    void *sec_raw = BhScene_ResolveAddr((u32)gBhState_0266);
    BhSceneGfxCmd *sec_cmd = sec_raw;

    BhScene_EmitGfxCmd(word0, word1);
    gBhState_0266 += (s32)sizeof(BhSceneGfxCmd);
    sec_cmd->word0 = word0;
    sec_cmd->word1 = word1;
}

/* Allocates four contiguous RSP vertices from gBhState_0040. */
static BhSceneVtx *BhScene_AllocQuadVtx(void) {
    void *vtx_raw = BhScene_ResolveAddr(gBhState_0040);
    BhSceneVtx *vtx = vtx_raw;

    gBhState_0040 += (u32)(sizeof(BhSceneVtx) * 4U);
    return vtx;
}

/* Allocates one 64-byte RSP matrix slot from gBhState_0024 and returns its guest address. */
static u32 BhScene_AdvanceMtx(void) {
    u32 phys = (u32)gBhState_0024 & BH_SCENE_K0_PHYS_MASK;

    gBhState_0024 += (s32)BH_SCENE_MTX_BYTES;
    return phys;
}

/* Writes position and texture coordinates for one quad vertex. */
static void BhScene_SetVtxPosTex(BhSceneVtx *vtx, s16 x, s16 y, s16 z, s16 s, s16 t) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = z;
    vtx->s = s;
    vtx->t = t;
}

/* Returns a pointer to the active player vehicle/actor state at gBhState_0019. */
static const BhSceneVehicle *BhScene_GetPlayerEntity(void) {
    return BhScene_ResolveAddr(gBhState_0019);
}

/* Returns a pointer to the actor slot table at gBhState_0007. */
static const BhSceneActor *BhScene_GetActors(void) {
    void *raw = &gBhState_0007;

    return raw;
}

/* Returns a pointer to the vehicle slot table at gBhState_0011. */
static const BhSceneVehicle *BhScene_GetVehicles(void) {
    void *raw = &gBhState_0011;

    return raw;
}

/* Emits the shared CI4 16x16 texture load and tile descriptor sequence. */
static void BhScene_EmitCi4TileSetup(u32 timg_addr) {
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTIMG_CI4, timg_addr);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_CI4_LD, 0x07000000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADSYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADBLOCK, 0x070FF400U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_CI4_DR, 0x00080200U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILESIZE, 0x0007C07CU);
}

/* Emits a 4-bit CI texture setup with no tile offset in SET_TILE. */
static void BhScene_EmitCloudTileSetup(u32 timg_addr) {
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTIMG_CI4, timg_addr);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_CI4_LD, 0x07000000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADSYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADBLOCK, 0x070FF400U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_CI4_DR, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILESIZE, 0x0007C07CU);
}

/* Emits the 8-bit intensity/alpha font-icon texture load for map markers. */
static void BhScene_EmitMarkerIconSetup(void) {
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTIMG_8B, BhScene_ExtractAddr(gRspSegment_0070));
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_8B_LD, 0x07080200U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADSYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADBLOCK, 0x070FF400U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_8B_DR, 0x00080200U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILESIZE, 0x0007C07CU);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE_BLD, 0xFF2DFEFFU);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_XLU_SURF);
}

/* Formats HUD text using the variadic binary convention of Render_Routine_057. */
static BhSceneFmtTextFn BhScene_GetFmtTextFn(void) {
    BhSceneAddrConv conv = { 0 };

    conv.ptr = Render_Routine_057;
    return conv.fmt_text_fn;
}

/* Emits primitive color for an overview zone highlight marker. */
static void BhScene_EmitZonePrimColor(s8 color_type) {
    switch ((BhSceneZoneColorType)color_type) {
    case BH_SCENE_ZONE_COLOR_YELLOW:
        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, 0xFFFF0096U);
        break;
    case BH_SCENE_ZONE_COLOR_WHITE:
        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, 0xFFFFFF96U);
        break;
    case BH_SCENE_ZONE_COLOR_RED:
        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, 0xFF000096U);
        break;
    default:
        break;
    }
}

/* Sets the HUD text color for an overview zone label. */
static void BhScene_SetZoneTextColor(s8 color_type) {
    BhSceneFmtTextFn fmt_text = BhScene_GetFmtTextFn();

    switch ((BhSceneZoneColorType)color_type) {
    case BH_SCENE_ZONE_COLOR_YELLOW:
        fmt_text("%C", 0xFF, 0xFF, 0);
        break;
    case BH_SCENE_ZONE_COLOR_WHITE:
        fmt_text("%C", 0xFF, 0xFF, 0xFF);
        break;
    case BH_SCENE_ZONE_COLOR_RED:
        fmt_text("%C", 0xFF, 0, 0);
        break;
    default:
        break;
    }
}

/* Clamps a signed 16-bit integer to [min_val, max_val]. */
static s16 BhScene_ClampS16(s16 val, s16 min_val, s16 max_val) {
    if (val > max_val) {
        return max_val;
    }
    if (val < min_val) {
        return min_val;
    }
    return val;
}

/* Clamps a floating-point coordinate to [-limit, limit]. */
static f32 BhScene_ClampF32(f32 val, f32 limit) {
    if (val < -limit) {
        return -limit;
    }
    if (val > limit) {
        return limit;
    }
    return val;
}

/* Checks whether a floating-point value lies within [bound_a, bound_b] regardless of bound ordering. */
static s32 BhScene_InRangeF32(f32 val, s16 bound_a, s16 bound_b) {
    s16 lo = (bound_a < bound_b) ? bound_a : bound_b;
    s16 hi = (bound_a < bound_b) ? bound_b : bound_a;

    return ((val >= (f32)lo) && (val <= (f32)hi)) ? 1 : 0;
}

/* Computes a clamped stage coordinate offset along one axis from the player position. */
static f32 BhScene_CalcStagePanCoord(s16 origin, s16 span, s16 player_coord) {
    if (span <= 0) {
        return (f32)origin;
    } else {
        s16 delta = (s16)(player_coord - origin);
        s16 clamped = BhScene_ClampS16(delta, 0, span);

        return (f32)(clamped + origin);
    }
}

/* Draws the centered stage banner box around a label of width label_w. */
static void BhScene_DrawBannerBox(s32 label_w, s32 x_pad) {
    s32 half_w = label_w >> 1;
    s32 center_x = gBhState_0308 / 2;

    Render_Routine_050(
        ((center_x - half_w) + x_pad) * 4,
        (gArenaWork_0247 + BH_SCENE_BANNER_Y_BASE) * 4,
        (center_x + half_w) * 4,
        (gArenaWork_0247 + BH_SCENE_BANNER_Y_BOTTOM) * 4,
        2U
    );
}

/* Emits one 2x2 quad of four 16-bit map tiles or objective marker blips. */
void SceneAnd_001(s16 *target_ptr, s16 pos_x, s16 pos_z, f32 scale, s16 mode) {
    BhSceneVtx *vtx = BhScene_AllocQuadVtx();

    if (scale != 0.0f) {
        const BhSceneVehicle *player = BhScene_GetPlayerEntity();
        void *pos_raw = &gBhState_0020;
        Vec3s *model_pos = pos_raw;
        void *rot_raw = &gBhState_0021;
        Vec3s *model_rot = rot_raw;
        f32 scaled = scale * 8.0f;
        s16 half_pos = (s16)(s32)scaled;
        s16 half_neg = (s16)(s32)(-scaled);
        s16 map_x = (s16)(pos_x >> 5);
        s16 map_z = (s16)(pos_z >> 5);

        vtx[0].x = half_neg;
        vtx[0].y = half_neg;
        vtx[0].z = 0;

        vtx[1].x = half_pos;
        vtx[1].y = half_neg;
        vtx[1].z = 0;

        vtx[2].x = half_neg;
        vtx[2].y = half_pos;
        vtx[2].z = 0;

        vtx[3].x = half_pos;
        vtx[3].y = half_pos;
        vtx[3].z = 0;

        if (mode == 4) {
            u16 neg_yaw = (u16)(-player->yaw & 0xFFFF);
            s16 osc = (s16)(s32)((((f64)(f32)sins((u16)gGameData_0099) / BH_SCENE_TRIG_SCALE) *
                                  (f64)((f32)(*target_ptr) / 850.0f)) * 200.0);
            s16 abs_osc = (osc >= 0) ? osc : (s16)(-osc);
            s16 cos_yaw = coss(neg_yaw);
            s16 sin_yaw = sins(neg_yaw);
            f32 reach = (f32)abs_osc + scaled;

            model_pos->x = (s16)(s32)((f64)map_x - ((f64)reach * ((f64)(f32)cos_yaw / BH_SCENE_TRIG_SCALE)));
            model_pos->y = (s16)(s32)((f64)(-map_z) - ((f64)reach * ((f64)(f32)sin_yaw / BH_SCENE_TRIG_SCALE)));
            model_pos->z = 0;

            model_rot->x = 0;
            model_rot->y = (s16)(-BH_SCENE_QUARTER_TURN - player->yaw);
            model_rot->z = 0;

            Render_Routine_003(&model_pos->x, &model_rot->x, NULL, BhScene_ResolveAddr((u32)gBhState_0024));
            gGameData_0099 = (u32)(u16)(gGameData_0099 + 0x300U);
        } else {
            model_pos->x = map_x;
            model_pos->y = (s16)(-map_z);
            model_pos->z = 0;
            Render_Routine_003(&model_pos->x, NULL, NULL, BhScene_ResolveAddr((u32)gBhState_0024));
        }

        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_MV_MUL, BhScene_AdvanceMtx());

        vtx[0].s = 0;
        vtx[0].t = BH_SCENE_MARKER_TEX_MAX;
        vtx[1].s = BH_SCENE_MARKER_TEX_MAX;
        vtx[1].t = BH_SCENE_MARKER_TEX_MAX;
        vtx[2].s = 0;
        vtx[2].t = 0;
        vtx[3].s = BH_SCENE_MARKER_TEX_MAX;
        vtx[3].t = 0;

        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_OPA_DECAL);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_VTX_4, BhScene_K0PhysAddr(vtx));
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_2TRIS, 0x00040206U);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_XLU_ZB);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_POPMTX, 0U);
    }
}

/* Draws the translucent era boundary walls on the overview map and highlights the active sector. */
void SceneAnd_002(s16 pos_x, s16 pos_z) {
    void *segs_raw = &gGameData_0369;
    const BhSceneWallSegment *all_segs = segs_raw;
    const BhSceneWallSegment *era_segs = &all_segs[(u32)(gBhState_0004 - 1) * BH_SCENE_WALL_ERA_STRIDE];
    void *pts_raw = &gGameData_0368;
    const BhSceneWallPoint *all_pts = pts_raw;
    const BhSceneWallPoint *era_pts = &all_pts[(u32)(gBhState_0004 - 1) * BH_SCENE_WALL_PTS_ERA_STRIDE];
    s32 active_group = TerrainCollision_106(pos_x, (s16)(-pos_z));
    s32 wall_idx;

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SET_GEOM, 0x00000205U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_CLEAR_GEOM, 0x00033000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001402U, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE, 0xFFFE793CU);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_XLU_SURF);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_TEXTURE_OFF, 0x80008000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);

    for (wall_idx = 0; wall_idx < BH_SCENE_MAP_WALL_COUNT; wall_idx++) {
        s8 start_idx = era_segs[wall_idx].start_idx;

        if (start_idx != -1) {
            BhSceneVtx *vtx = BhScene_AllocQuadVtx();
            const BhSceneWallPoint *p0 = &era_pts[start_idx];
            const BhSceneWallPoint *p1 = &era_pts[era_segs[wall_idx].end_idx];
            s16 x0 = (s16)(p0->x * 8);
            s16 y0 = (s16)(p0->z * -8);
            s16 x1 = (s16)(p1->x * 8);
            s16 y1 = (s16)(p1->z * -8);
            u8 base_alpha;

            vtx[0].x = x0;
            vtx[0].y = y0;
            vtx[0].z = 0;

            vtx[1].x = x0;
            vtx[1].y = y0;
            vtx[1].z = 0x40;

            vtx[2].x = x1;
            vtx[2].y = y1;
            vtx[2].z = 0;

            vtx[3].x = x1;
            vtx[3].y = y1;
            vtx[3].z = 0x40;

            if ((s16)active_group == (wall_idx >> BH_SCENE_WALL_GROUP_SHIFT)) {
                s32 phase_a = (s32)((s16)gGameData_0100 * 0x10);
                s16 wave_r = (s16)(phase_a % 511);
                s16 wave_b = (s16)((phase_a + 0x200) % 511);
                u8 r_val;
                u8 g_val;
                u8 b_val;
                s32 idx;

                if (wave_r >= 0x100) {
                    wave_r = (s16)(0x1FF - wave_r);
                }
                if (wave_b >= 0x100) {
                    wave_b = (s16)(0x1FF - wave_b);
                }
                r_val = (u8)wave_r;
                g_val = (u8)(0xFF - wave_r);
                b_val = (u8)wave_b;
                base_alpha = 0xFFU;

                for (idx = 0; idx < 4; idx++) {
                    vtx[idx].r = r_val;
                    vtx[idx].g = g_val;
                    vtx[idx].b = b_val;
                }
            } else {
                s32 idx;

                base_alpha = 0x46U;
                for (idx = 0; idx < 4; idx++) {
                    vtx[idx].r = 0x8CU;
                    vtx[idx].g = 0xBEU;
                    vtx[idx].b = 0xFFU;
                }
            }

            vtx[0].a = base_alpha;
            vtx[2].a = base_alpha;
            vtx[1].a = 0U;
            vtx[3].a = 0U;

            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_VTX_4, BhScene_K0PhysAddr(vtx));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_2TRIS, 0x00060204U);
        }
    }

    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_TEXTURE_ON, 0x80008000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SET_GEOM, 0x00002000U);
    gGameData_0100 = (u32)(u16)(gGameData_0100 + 1U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
}

/* Draws the 8x8 terrain map tile grid from the decompressed map texture buffer at gBhState_0328. */
void SceneAnd_003(void) {
    s32 row;
    s32 col;

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_CLEAR_GEOM, 0x00023001U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_XLU_ZB);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE, 0xFFFCF279U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_TEXTURE_ON, 0x80008000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0x00080000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000602U, 0x00000080U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000C02U, 0x00002000U);

    for (row = 0; row < BH_SCENE_MAP_GRID_DIM; row++) {
        s16 y_hi = (s16)(-((row - BH_SCENE_MAP_TILE_ORIGIN_BIAS) << 8));
        s16 y_lo = (s16)(y_hi - BH_SCENE_MAP_TILE_HALF);

        for (col = 0; col < BH_SCENE_MAP_GRID_DIM; col++) {
            BhSceneVtx *vtx = BhScene_AllocQuadVtx();
            s16 x_lo = (s16)((col - BH_SCENE_MAP_TILE_ORIGIN_BIAS) << 8);
            s16 x_hi = (s16)(x_lo + BH_SCENE_MAP_TILE_HALF);
            u32 tile_addr = gBhState_0328 + (u32)(((row * BH_SCENE_MAP_GRID_DIM) + col) << 11);

            BhScene_SetVtxPosTex(&vtx[0], x_lo, y_lo, 0, BH_SCENE_TEX_COORD_MIN, BH_SCENE_TEX_COORD_MAX);
            BhScene_SetVtxPosTex(&vtx[1], x_hi, y_lo, 0, BH_SCENE_TEX_COORD_MAX, BH_SCENE_TEX_COORD_MAX);
            BhScene_SetVtxPosTex(&vtx[2], x_lo, y_hi, 0, BH_SCENE_TEX_COORD_MIN, BH_SCENE_TEX_COORD_MIN);
            BhScene_SetVtxPosTex(&vtx[3], x_hi, y_hi, 0, BH_SCENE_TEX_COORD_MAX, BH_SCENE_TEX_COORD_MIN);

            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTIMG_16B, tile_addr);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_16B_LD, 0x07080200U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADSYNC, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADBLOCK, 0x073FF100U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_16B_DR, 0x00080200U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILESIZE, 0x0007C07CU);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_VTX_4, BhScene_K0PhysAddr(vtx));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_1TRI, 0x00000204U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_1TRI, 0x00040206U);
        }
    }

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
}

/* Draws billboarded map border / fog sprites facing the map camera. */
void SceneAnd_004(s16 cam_yaw, s16 cam_pitch) {
    void *row0_raw = &gGameData_0097;
    const u32 *row0_textures = row0_raw;
    void *rown_raw = &gGameData_0098;
    const u32 *rown_textures = rown_raw;
    Vec3s rot;
    s32 row;

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_CLEAR_GEOM, 0x00023001U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_XLU_SURF);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE_TXT, 0xFF2FFFFFU);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_TEXTURE_ON, 0x80008000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0x00080000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000602U, 0x00000080U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000C02U, 0x00002000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, 0xFF000078U);

    rot.x = 0;
    rot.y = (s16)(cam_yaw + BH_SCENE_QUARTER_TURN);
    rot.z = cam_pitch;

    for (row = 0; row < BH_SCENE_CLOUD_ROW_COUNT; row++) {
        s32 col_count = (row == 0) ? BH_SCENE_CLOUD_ROW0_COLS : 1;
        s32 start_col = (row == 0) ? -4 : -5;
        s16 pos_y = (s16)(((4 - row) << 8) + 0x80);
        s32 col;

        for (col = 0; col < col_count; col++) {
            Vec3s pos;
            BhSceneVtx *vtx;
            u32 timg_addr;

            pos.x = (s16)(((start_col + col) << 8) + 0x80);
            pos.y = pos_y;
            pos.z = 0x32;

            Render_Routine_003(&pos.x, &rot, NULL, BhScene_ResolveAddr((u32)gBhState_0024));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_MV_MUL, BhScene_AdvanceMtx());

            vtx = BhScene_AllocQuadVtx();
            BhScene_SetVtxPosTex(&vtx[0], -BH_SCENE_CLOUD_HALF_EXTENT, -BH_SCENE_CLOUD_HALF_EXTENT, 0,
                                 BH_SCENE_TEX_COORD_MIN, BH_SCENE_TEX_COORD_MAX);
            BhScene_SetVtxPosTex(&vtx[1], BH_SCENE_CLOUD_HALF_EXTENT, -BH_SCENE_CLOUD_HALF_EXTENT, 0,
                                 BH_SCENE_TEX_COORD_MAX, BH_SCENE_TEX_COORD_MAX);
            BhScene_SetVtxPosTex(&vtx[2], -BH_SCENE_CLOUD_HALF_EXTENT, BH_SCENE_CLOUD_HALF_EXTENT, 0,
                                 BH_SCENE_TEX_COORD_MIN, BH_SCENE_TEX_COORD_MIN);
            BhScene_SetVtxPosTex(&vtx[3], BH_SCENE_CLOUD_HALF_EXTENT, BH_SCENE_CLOUD_HALF_EXTENT, 0,
                                 BH_SCENE_TEX_COORD_MAX, BH_SCENE_TEX_COORD_MIN);

            if (row == 0) {
                timg_addr = row0_textures[col] & BH_SCENE_K0_PHYS_MASK;
            } else {
                timg_addr = rown_textures[row] & BH_SCENE_K0_PHYS_MASK;
            }
            BhScene_EmitCloudTileSetup(timg_addr);

            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_VTX_4, BhScene_K0PhysAddr(vtx));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_1TRI, 0x00000204U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_1TRI, 0x00040206U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_POPMTX, 0U);
        }
    }

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
}

/* Renders the articulated player hero model onto the overview map. */
void SceneAnd_005(void) {
    void *parts_raw = &gArenaWork_0463;
    const BhSceneAnimPart *parts = parts_raw;
    void *init_raw = &gGameData_0090;
    s16 *init_offsets = init_raw;
    s32 root_pos[3];
    u16 root_rot[3];
    Vec3s model_scale;

    Render_Routine_066(parts_raw, init_offsets, BH_SCENE_HERO_MODEL_PARTS);

    root_pos[0] = 0;
    root_pos[1] = (s32)(parts[0].pos_y * BH_SCENE_FIXED16_ONE);
    root_pos[2] = 0;
    root_rot[0] = (u16)(parts[0].rot_y * 8);
    root_rot[1] = (u16)(parts[0].rot_z * 8);
    root_rot[2] = (u16)(parts[0].rot_x * 8);

    Render_Routine_067(root_pos, root_rot, NULL, BhScene_ResolveAddr((u32)gBhState_0024));
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_MV_PUSH, BhScene_AdvanceMtx());
    BhScene_EmitGfxCmd(
        BH_SCENE_GFX_SP_SEG_BASE_06,
        BhScene_ExtractAddr(Core_Routine_056((s32)BhScene_ExtractAddr(gRspSegment_0055)))
    );
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SEG_BASE_07, (u32)gBhState_0024 & BH_SCENE_K0_PHYS_MASK);

    Render_Routine_068((s32)BhScene_ExtractAddr(parts_raw), BH_SCENE_HERO_MODEL_PARTS);

    model_scale.x = 0x100;
    model_scale.y = 0x100;
    model_scale.z = 0x100;
    Render_Routine_003(NULL, NULL, &model_scale.x, BhScene_ResolveAddr((u32)gBhState_0024));
    gBhState_0024 += (s32)BH_SCENE_MTX_BYTES;

    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_DL, BhScene_K0PhysAddr(gRspSegment_0021));
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0U);
}

/* Sets up lighting and renders a vehicle model on the overview map unless suppressed in Java. */
void SceneAnd_006(s16 vehicle_idx, s16 pos_x, s16 pos_z, s16 pos_y, s16 yaw) {
    const BhSceneVehicle *vehicles = BhScene_GetVehicles();
    u8 vehicle_type = vehicles[vehicle_idx].type_id;

    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MOVEMEM_L2, BhScene_ExtractAddr(&gArenaWork_0624));
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MOVEMEM_L1, BhScene_ExtractAddr(&gArenaWork_0625));
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SET_GEOM, 0x00002000U);

    if ((gBhState_0004 != 2) || (vehicle_type != BH_SCENE_TYPE_BOMB_12)) {
        VehiclePhysics_029((s16)vehicle_type, pos_x, pos_z, pos_y, 0, BH_SCENE_QUARTER_TURN, yaw);
    }
}

/* Interpolates between two map camera views using shortest-arc 16-bit yaw wrapping. */
void SceneAnd_007(s16 *from_ptr, s16 *to_ptr, s16 *out_ptr, f32 alpha) {
    void *from_raw = from_ptr;
    const BhSceneMapView *from = from_raw;
    void *to_raw = to_ptr;
    const BhSceneMapView *to = to_raw;
    void *out_raw = out_ptr;
    BhSceneMapView *out = out_raw;
    s32 yaw_diff = (s32)to->yaw - (s32)from->yaw;
    s32 abs_yaw_diff = (yaw_diff >= 0) ? yaw_diff : -yaw_diff;

    out->dist = (s16)((s32)from->dist + (s32)((f32)((s32)to->dist - (s32)from->dist) * alpha));

    if (abs_yaw_diff >= BH_SCENE_ANGLE_WRAP_THRESH) {
        if (from->yaw < to->yaw) {
            out->yaw = (s16)((s32)from->yaw - (s32)((f32)(((s32)from->yaw - (s32)to->yaw) + 0xFFFF) * alpha));
        } else {
            out->yaw = (s16)((s32)from->yaw + (s32)((f32)(yaw_diff + 0xFFFF) * alpha));
        }
    } else {
        out->yaw = (s16)((s32)from->yaw + (s32)((f32)yaw_diff * alpha));
    }

    out->pitch = (s16)((s32)from->pitch + (s32)((f32)((s32)to->pitch - (s32)from->pitch) * alpha));
    out->target_x = from->target_x + ((to->target_x - from->target_x) * alpha);
    out->target_z = from->target_z + ((to->target_z - from->target_z) * alpha);
    out->target_y = from->target_y + ((to->target_y - from->target_y) * alpha);
}

/* Computes spherical camera eye coordinates and pushes perspective + look-at matrices to both DLs. */
void SceneAnd_008(s16 *view_ptr) {
    void *view_raw = view_ptr;
    const BhSceneMapView *view = view_raw;
    u16 persp_norm = 0U;
    s16 trig_val;
    u32 mtx_phys;

    trig_val = coss((u16)view->yaw);
    gBhConstFlt_0085 = (f32)((((f64)(f32)sins((u16)view->pitch) / BH_SCENE_TRIG_SCALE) *
                              ((f64)(f32)trig_val / BH_SCENE_TRIG_SCALE) * (f64)view->dist) +
                             (f64)view->target_x);

    trig_val = sins((u16)view->yaw);
    gBhConstFlt_0086 = (f32)((((f64)(f32)sins((u16)view->pitch) / BH_SCENE_TRIG_SCALE) *
                              ((f64)(f32)trig_val / BH_SCENE_TRIG_SCALE) * (f64)view->dist) +
                             (f64)view->target_z);

    gBhConstFlt_0087 = (f32)(((f64)(f32)coss((u16)view->pitch) / BH_SCENE_TRIG_SCALE) * (f64)view->dist);

    guPerspective(BhScene_ResolveAddr((u32)gBhState_0024), &persp_norm, (f32)gArenaWork_0153, 1.0f, 25.0f, 2000.0f, 1.0f);

    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_PERSPNORM, BhScene_ExtractAddr(&persp_norm));
    mtx_phys = BhScene_AdvanceMtx();
    BhScene_EmitDualGfxCmd(BH_SCENE_GFX_SP_MTX_PROJ_PUSH, mtx_phys);

    guLookAt(BhScene_ResolveAddr((u32)gBhState_0024),
             gBhConstFlt_0085, gBhConstFlt_0086, gBhConstFlt_0087,
             view->target_x, view->target_z, view->target_y,
             0.0f, 0.0f, 1.0f);

    mtx_phys = BhScene_AdvanceMtx();
    BhScene_EmitDualGfxCmd(BH_SCENE_GFX_SP_MTX_PROJ_LOAD, mtx_phys);
    BhScene_EmitDualGfxCmd(BH_SCENE_GFX_SP_MTX_MV_LOAD, BhScene_K0PhysAddr(&gBhConst_0179));
}

/* Updates map camera state, pan/zoom controls, stage transitions, and zone/entity blips. */
static void BhScene_UpdateMapControls(
    BhSceneMapView **cur_view_ptr,
    BhSceneMapView *overview_view,
    BhSceneMapView *player_view,
    BhSceneMapView *gen_view,
    BhSceneMapView *interp_view,
    BhSceneMapView *interp_from,
    BhSceneMapView **interp_to_ptr,
    BhSceneMapView stage_views[BH_SCENE_ERA_STAGE_COUNT],
    const BhSceneEraStages *era_tables,
    const u8 *era_mission_base,
    const BhSceneMissionEntry *missions,
    BhSceneEraZoneEntry **cur_zone_ptr,
    s32 *center_on_player,
    s32 *map_flags
) {
    BhSceneMapView *cur_view = *cur_view_ptr;

    if (cur_view == interp_view) {
        SceneAnd_007(&interp_from->dist, &(*interp_to_ptr)->dist, &interp_view->dist,
                     (f32)((f64)(f32)sins((u16)(gArenaWork_0245 & 0xFFFF)) / BH_SCENE_TRIG_SCALE));
        gArenaWork_0245 = (s16)(gArenaWork_0245 + BH_SCENE_INTERP_STEP);

        if (gArenaWork_0245 >= BH_SCENE_INTERP_DONE) {
            cur_view = *interp_to_ptr;
            *cur_view_ptr = cur_view;
            if (*interp_to_ptr == overview_view) {
                *center_on_player = 0;
            }
        }

        if (gArenaWork_0243 == (u8)BH_SCENE_CAM_GENERATOR) {
            Audio_Routine_051((s32)gArenaWork_0249,
                              (s16)(s32)((f64)((f32)gArenaWork_0245 / 16384.0f) * 500.0), 0x40);
        } else if (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER) {
            Audio_Routine_051((s32)gArenaWork_0249,
                              (s16)(s32)((1.0 - (f64)((f32)gArenaWork_0245 / 16384.0f)) * 500.0), 0x40);
        }
        return;
    }

    Audio_Routine_066(gArenaWork_0249);

    if ((Core_Routine_031(0, BH_SCENE_BTN_NEXT_STAGE) != 0) && (gBhState_0004 < 5)) {
        *interp_from = *cur_view;
        gArenaWork_0248 = 0;
        gArenaWork_0244 = gArenaWork_0243;
        gArenaWork_0246 += 1;
        *cur_view_ptr = interp_view;
        cur_view = interp_view;
        *cur_zone_ptr = NULL;
        *center_on_player = 1;
        gArenaWork_0245 = 0;
        Audio_Routine_059(0x3C);

        if ((gArenaWork_0246 == BH_SCENE_ERA_STAGE_COUNT) ||
            (era_tables[gBhState_0004 - 1].stages[gArenaWork_0246].yaw == 0)) {
            gArenaWork_0246 = -1;
            *interp_to_ptr = overview_view;
            gArenaWork_0243 = (u8)BH_SCENE_CAM_OVERVIEW;
        } else {
            *interp_to_ptr = &stage_views[gArenaWork_0246];
            gArenaWork_0243 = (u8)BH_SCENE_CAM_STAGE;
        }
    }

    if ((gBhState_0025 & BH_SCENE_BTN_WARP) == 0U) {
        if ((gArenaWork_0243 == (u8)BH_SCENE_CAM_OVERVIEW) ||
            (gArenaWork_0243 == (u8)BH_SCENE_CAM_STAGE)) {
            s32 stick_scale = (s32)cur_view->dist * 2;
            f32 dx = (f32)((f64)((s32)gBhState_0091 * stick_scale) / 4000.0);
            f32 dz = (f32)((f64)((s32)gBhState_0387 * stick_scale) / 4000.0);
            f32 cos_yaw = (f32)((f64)(f32)coss((u16)cur_view->yaw) / BH_SCENE_TRIG_SCALE);
            f32 sin_yaw = (f32)((f64)(f32)sins((u16)cur_view->yaw) / BH_SCENE_TRIG_SCALE);
            f32 next_x = cur_view->target_x - ((sin_yaw * dx) - (cos_yaw * dz));
            f32 next_z = cur_view->target_z + ((cos_yaw * dx) - (sin_yaw * dz));

            if (gArenaWork_0243 == (u8)BH_SCENE_CAM_OVERVIEW) {
                cur_view->target_x = next_x;
                cur_view->target_z = next_z;
                if ((*center_on_player == 1) &&
                    ((gBhState_0091 < -1) || (gBhState_0091 >= 2) ||
                     (gBhState_0387 < -1) || (gBhState_0387 >= 2))) {
                    *center_on_player = 0;
                }
            } else {
                const BhSceneStageDef *stage = &era_tables[gBhState_0004 - 1].stages[gArenaWork_0246];
                s16 x_end = (s16)(stage->center_x + stage->span_x);
                s16 z_end = (s16)(stage->center_z + stage->span_z);

                if ((BhScene_InRangeF32(cur_view->target_x, stage->center_x, x_end) != 0) &&
                    (BhScene_InRangeF32(cur_view->target_z, stage->center_z, z_end) != 0)) {
                    if (BhScene_InRangeF32(next_x, stage->center_x, x_end) != 0) {
                        cur_view->target_x = next_x;
                    }
                    if (BhScene_InRangeF32(next_z, stage->center_z, z_end) != 0) {
                        cur_view->target_z = next_z;
                    }
                }
            }
        }
    }

    if ((gArenaWork_0243 != (u8)BH_SCENE_CAM_STAGE) &&
        (gArenaWork_0243 != (u8)BH_SCENE_CAM_GENERATOR)) {
        if ((gBhState_0025 & BH_SCENE_BTN_ZOOM_IN) != 0U) {
            cur_view->dist = (s16)(cur_view->dist - BH_SCENE_ZOOM_STEP);
        }
        if ((gBhState_0025 & BH_SCENE_BTN_ZOOM_OUT) != 0U) {
            cur_view->dist = (s16)(cur_view->dist + BH_SCENE_ZOOM_STEP);
        }
    }

    cur_view->target_x = BhScene_ClampF32(cur_view->target_x, BH_SCENE_MAP_BOUND_LIMIT);
    cur_view->target_z = BhScene_ClampF32(cur_view->target_z, BH_SCENE_MAP_BOUND_LIMIT);

    if (cur_view == overview_view) {
        cur_view->dist = BhScene_ClampS16(cur_view->dist, BH_SCENE_MAP_DIST_MIN, BH_SCENE_MAP_DIST_MAX);
    }
    if (cur_view == player_view) {
        cur_view->dist = BhScene_ClampS16(cur_view->dist, BH_SCENE_PLAYER_DIST_MIN, BH_SCENE_PLAYER_DIST_MAX);
    }

    if ((Core_Routine_031(0, BH_SCENE_BTN_TOGGLE_VIEW) != 0) &&
        (gArenaWork_0243 != (u8)BH_SCENE_CAM_STAGE)) {
        gArenaWork_0244 = gArenaWork_0243;
        if (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER) {
            gArenaWork_0243 = (u8)BH_SCENE_CAM_GENERATOR;
        } else if (gArenaWork_0243 == (u8)BH_SCENE_CAM_OVERVIEW) {
            gArenaWork_0243 = (u8)BH_SCENE_CAM_PLAYER;
        } else {
            gArenaWork_0243 = (u8)BH_SCENE_CAM_OVERVIEW;
        }

        Audio_Routine_059(0xC3);
        *interp_from = *cur_view;
        *cur_view_ptr = interp_view;
        gArenaWork_0245 = 0;

        if (gArenaWork_0243 == (u8)BH_SCENE_CAM_OVERVIEW) {
            *interp_to_ptr = overview_view;
            *center_on_player = 1;
            *cur_zone_ptr = NULL;
            Comms_Routine_025();
            gArenaWork_0248 = 1;
            gGameData_0104 = 0U;
            gBhState_0169 = 0;
        } else if (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER) {
            *interp_to_ptr = player_view;
            Comms_Routine_025();
            gArenaWork_0248 = 0;
            gGameData_0104 = BhScene_ExtractAddr(*cur_zone_ptr);
            *cur_zone_ptr = NULL;
            gBhConstFlt_0089 = gBhConstFlt_0088;
            gBhConstFlt_0088 = 0.0f;
            gBhState_0169 = 0;
        } else {
            s32 mission_idx = ((s32)era_mission_base[gBhState_0004] + (s32)gBhState_0005) & 0xFF;

            *interp_to_ptr = gen_view;
            gArenaWork_0248 = 0;
            gGameData_0104 = BhScene_ExtractAddr(*cur_zone_ptr);
            gBhConstFlt_0089 = gBhConstFlt_0088;
            *cur_zone_ptr = NULL;
            gBhConstFlt_0088 = 0.0f;
            Comms_Routine_027((u16)missions[mission_idx].msg_id);
            gBhState_0169 = 1;
        }
    }

    if ((Core_Routine_031(0, BH_SCENE_BTN_WARP) != 0) &&
        ((*map_flags & BH_SCENE_FLAG_TELEPORT_READY) != 0) &&
        (gArenaWork_0243 == (u8)BH_SCENE_CAM_OVERVIEW)) {
        if ((*map_flags & BH_SCENE_FLAG_WARP_ACTIVE) != 0) {
            gArenaWork_0239 = BH_SCENE_WARP_DIST_DISABLED;
            *map_flags &= ~BH_SCENE_FLAG_WARP_ACTIVE;
        } else {
            gArenaWork_0239 = (s32)(s16)(s32)(*cur_view_ptr)->target_x << 7;
            gArenaWork_0241 = (s32)(s16)(s32)(-(*cur_view_ptr)->target_z) << 7;
            *map_flags |= BH_SCENE_FLAG_WARP_ACTIVE;
        }
        Audio_Routine_059(0x14F);
    }
}

/* Draws the active zone/stage banner text and background panel. */
static void BhScene_DrawZoneOrStageHud(
    const BhSceneEraStages *era_tables,
    BhSceneEraZoneEntry *cur_zone
) {
    BhSceneFmtTextFn fmt_text = BhScene_GetFmtTextFn();
    BhSceneEraZoneEntry *prev_zone = BhScene_ResolveAddr(gGameData_0104);
    s16 next_slide;

    if (gArenaWork_0248 == 1) {
        next_slide = (s16)(gArenaWork_0247 - BH_SCENE_BANNER_SLIDE_STEP);
        if (next_slide < 0) {
            next_slide = 0;
        }
    } else {
        next_slide = (s16)(gArenaWork_0247 + BH_SCENE_BANNER_SLIDE_STEP);
        if (next_slide > BH_SCENE_BANNER_SLIDE_MAX) {
            next_slide = BH_SCENE_BANNER_SLIDE_MAX;
        }
    }

    if ((gArenaWork_0248 == 0) && (next_slide == BH_SCENE_BANNER_SLIDE_MAX) &&
        ((gArenaWork_0243 == (u8)BH_SCENE_CAM_STAGE) ||
         (gArenaWork_0244 == (u8)BH_SCENE_CAM_STAGE))) {
        gArenaWork_0248 = 1;
    }

    gArenaWork_0247 = next_slide;
    fmt_text("%Y", (s32)next_slide * 4);

    if (((gArenaWork_0244 == (u8)BH_SCENE_CAM_STAGE) || (gArenaWork_0248 != 0)) &&
        ((gArenaWork_0243 == (u8)BH_SCENE_CAM_STAGE) ||
         ((gArenaWork_0244 == (u8)BH_SCENE_CAM_STAGE) && (gArenaWork_0248 == 0)))) {
        fmt_text("%C%a", 0, 0xFF, 0xE1, 0xFF);
        if (gArenaWork_0246 == -1) {
            fmt_text("%@%s", 0x80, 8, "Generator Stage");
        } else if (gArenaWork_0248 == 1) {
            if ((gArenaWork_0246 == (BH_SCENE_ERA_STAGE_COUNT - 1)) ||
                (era_tables[gBhState_0004 - 1].stages[gArenaWork_0246 + 1].yaw == 0)) {
                fmt_text("%@%s", 0x80, 8, "Generator Stage");
            } else {
                fmt_text("%@%s%d", 0x80, 8, "Stage ", (s32)gArenaWork_0246 + 1);
            }
        } else {
            fmt_text("%@%s%d", 0x80, 8, "Stage ", (s32)gArenaWork_0246);
        }
    } else if ((prev_zone != NULL) &&
               ((gBhConstFlt_0089 > 0.0f) || (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER))) {
        BhScene_SetZoneTextColor(prev_zone->color_type);
        if (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER) {
            fmt_text("%a", 0xFF);
        } else {
            fmt_text("%a", (s32)(gBhConstFlt_0089 * 255.0f));
        }
        fmt_text("%@%s", 0x80, 8, BhScene_ResolveAddr(prev_zone->name_addr));
    } else if (cur_zone != NULL) {
        BhScene_SetZoneTextColor(cur_zone->color_type);
        fmt_text("%a", (s32)(gBhConstFlt_0088 * 255.0f));
        fmt_text("%@%s", 0x80, 8, BhScene_ResolveAddr(cur_zone->name_addr));
    }
}

/* Draws the active zone/stage banner backdrop panel after scene rendering. */
static void BhScene_DrawZoneOrStagePanel(
    const BhSceneEraStages *era_tables,
    BhSceneEraZoneEntry *cur_zone
) {
    BhSceneEraZoneEntry *prev_zone = BhScene_ResolveAddr(gGameData_0104);

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, 0xA000A0AAU);

    if (((gArenaWork_0244 == (u8)BH_SCENE_CAM_STAGE) || (gArenaWork_0248 != 0)) &&
        ((gArenaWork_0243 == (u8)BH_SCENE_CAM_STAGE) ||
         ((gArenaWork_0244 == (u8)BH_SCENE_CAM_STAGE) && (gArenaWork_0248 == 0)))) {
        s32 label_w;

        if (gArenaWork_0246 == -1) {
            label_w = Render_Routine_054("Generator Stage", 0);
        } else if (gArenaWork_0248 == 1) {
            if ((gArenaWork_0246 == (BH_SCENE_ERA_STAGE_COUNT - 1)) ||
                (era_tables[gBhState_0004 - 1].stages[gArenaWork_0246 + 1].yaw == 0)) {
                label_w = Render_Routine_054("Generator Stage", 0);
            } else {
                label_w = Render_Routine_054("Stage 2", 0);
            }
        } else {
            label_w = Render_Routine_054("Stage 2", 0);
        }
        BhScene_DrawBannerBox(label_w + 0x20, 0);
    } else {
        s32 prev_w = (prev_zone != NULL) ? (Render_Routine_054(BhScene_ResolveAddr(prev_zone->name_addr), 0) + 0x20) : 0;
        s32 cur_w = (cur_zone != NULL) ? (Render_Routine_054(BhScene_ResolveAddr(cur_zone->name_addr), 0) + 0x20) : 0;

        if (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER) {
            cur_w = prev_w;
        }

        if ((gBhConstFlt_0089 > 0.0f) || (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER)) {
            if ((prev_w < cur_w) || (cur_w == 0)) {
                prev_w += (s32)((1.0 - (f64)gBhConstFlt_0089) * (f64)(f32)(cur_w - prev_w));
            }
            if ((prev_zone != NULL) && (prev_w > 0)) {
                BhScene_DrawBannerBox(prev_w, -5);
            }
        } else {
            if (cur_w < prev_w) {
                cur_w += (s32)((1.0 - (f64)gBhConstFlt_0088) * (f64)(f32)(prev_w - cur_w));
            }
            if ((cur_zone != NULL) && (cur_w > 0)) {
                BhScene_DrawBannerBox(cur_w, -5);
            }
        }
    }
}

/* Draws nearby highlightable vehicles, human/actor markers, and objective icons on the map. */
static void BhScene_DrawMapEntitiesAndVehicles(
    BhSceneMapView *cur_view,
    const BhSceneMapView *overview_view,
    const BhSceneMapView *interp_view,
    s32 fade_ticks,
    s32 warp_active,
    s32 pulse_counter,
    f32 hero_scale
) {
    const BhSceneVehicle *player = BhScene_GetPlayerEntity();
    const BhSceneActor *actors = BhScene_GetActors();
    const BhSceneVehicle *vehicles = BhScene_GetVehicles();
    void *active_veh_raw = &gArenaWork_0535;
    const u8 *active_veh_indices = active_veh_raw;
    void *sector_raw = &gArenaWork_0089;
    const u8 *sector_map = sector_raw;
    void *obj_indices_raw = &gArenaWork_0069;
    const u8 *obj_indices = obj_indices_raw;
    s32 idx;
    u8 pulse_alpha;
    s32 nearest_dist_sq;
    s32 nearest_veh_idx;
    f32 fade_in;
    f32 fade_out;

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE, 0xFFFE793CU);

    for (idx = BH_SCENE_ACTOR_SLOT_COUNT - 1; idx >= 0; idx--) {
        u8 actor_type = actors[idx].type_id;

        if (((s32)actor_type >= 2) && (actors[idx].health > 0) &&
            (actor_type != BH_SCENE_TYPE_SKIP_1A) && (actor_type != BH_SCENE_TYPE_SKIP_18)) {
            BuildingsAnd_089(actors[idx].pos_x, actors[idx].pos_z, 0xE6, 0x0F, 0x0FU);
        }
    }

    for (idx = (s32)gArenaWork_0543 - 1; idx >= 0; idx--) {
        const BhSceneVehicle *veh = &vehicles[active_veh_indices[idx]];

        if ((veh != player) && ((gBhState_0004 != 1) || (veh->type_id != BH_SCENE_TYPE_BOMB_12))) {
            BuildingsAnd_089(veh->pos_x, veh->pos_z, 0x0F, 0xE6, 0x0FU);
        }
    }

    if (fade_ticks < BH_SCENE_MAP_REVEAL_CUTOFF) {
        u8 glow_rgb = (u8)((s32)(((f64)(f32)coss((u16)gGameData_0108) / BH_SCENE_TRIG_SCALE + 1.0) * 128.0) & 0xFF);
        u32 glow_prim = ((u32)glow_rgb << 16) | 0xFF0000FFU | ((u32)glow_rgb << 8);
        u8 obj_idx;

        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, glow_prim);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0U);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE_TXT, 0xFF2FFFFFU);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_XLU_ZB);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L0, 0U);

        gGameData_0108 = (u32)(u16)(gGameData_0108 + 0x800U);

        for (obj_idx = gArenaWork_0221; obj_idx < gArenaWork_0222; obj_idx++) {
            const BhSceneActor *obj_actor = &actors[obj_indices[obj_idx]];

            if ((obj_actor->flags_20 & BH_SCENE_ACTOR_DEAD_MASK) == 0U) {
                switch ((BhSceneObjectiveActorType)obj_actor->type_id) {
                case BH_SCENE_OBJECTIVE_TYPE_19:
                case BH_SCENE_OBJECTIVE_TYPE_1A:
                    BhScene_EmitCi4TileSetup(BhScene_ExtractAddr(gRspSegment_0099));
                    SceneAnd_001(NULL, obj_actor->pos_x, obj_actor->pos_z, 4.0f, 1);
                    break;
                case BH_SCENE_OBJECTIVE_TYPE_18:
                    BhScene_EmitCi4TileSetup(BhScene_ExtractAddr(gRspSegment_0100));
                    SceneAnd_001(NULL, obj_actor->pos_x, obj_actor->pos_z, 4.0f, 1);
                    break;
                default:
                    break;
                }
            }
        }
    }

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE, 0xFFFE793CU);
    pulse_alpha = (u8)((pulse_counter / 40) & 0xFF);
    BuildingsAnd_089(player->pos_x, player->pos_z, (s32)pulse_alpha, (s32)pulse_alpha, pulse_alpha);
    if (warp_active != 0) {
        BuildingsAnd_089(gArenaWork_0240, gArenaWork_0242, (s32)pulse_alpha, 0, pulse_alpha);
    }

    if (fade_ticks >= BH_SCENE_MAP_REVEAL_CUTOFF) {
        return;
    }

    nearest_dist_sq = 0x7FFFFFFF;
    nearest_veh_idx = -1;
    if ((cur_view == overview_view) && (cur_view->dist < BH_SCENE_PLAYER_DIST_MAX) &&
        (gArenaWork_0543 >= 2)) {
        for (idx = (s32)gArenaWork_0543 - 1; idx >= 1; idx--) {
            u8 veh_idx = active_veh_indices[idx];
            const BhSceneVehicle *veh = &vehicles[veh_idx];
            s32 tile_z = ((veh->pos_z >> 8) + 0x80) >> 2;
            s32 tile_x = ((veh->pos_x >> 8) + 0x80) >> 2;

            if ((sector_map[(tile_z << 6) + tile_x] & BH_SCENE_SECTOR_ACTIVE_MASK) != 0U) {
                f32 dz = (f32)(veh->pos_z >> 7) + cur_view->target_z;
                f32 dx = (f32)(veh->pos_x >> 7) - cur_view->target_x;
                s32 dist_sq = (s32)((dz * dz) + (dx * dx));

                if ((veh != player) && (dist_sq < nearest_dist_sq) &&
                    ((gBhState_0004 != 1) || (veh->type_id != BH_SCENE_TYPE_BOMB_12))) {
                    nearest_dist_sq = dist_sq;
                    nearest_veh_idx = (s32)veh_idx;
                }
            }
        }
    }

    if (nearest_veh_idx != (s32)gGameData_0107) {
        gGameData_0105 = gGameData_0107;
        gBhConstFlt_0091 = gBhConstFlt_0090;
        gBhConstFlt_0090 = 0.0f;
    }

    fade_in = gBhConstFlt_0090;
    fade_out = gBhConstFlt_0091;
    if ((cur_view->dist >= BH_SCENE_PLAYER_DIST_MAX) && (nearest_veh_idx != -1)) {
        gGameData_0105 = (u32)nearest_veh_idx;
        fade_out = gBhConstFlt_0090;
        nearest_veh_idx = -1;
    }

    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SET_GEOM, 0x00010205U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_CLEAR_GEOM, 0x00023000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001402U, 0x00100000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_LINE);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0x00080000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETFOGCOLOR, 0x000000FFU);
    BhScene_EmitGfxCmd(0xBC000008U, 0x1900E800U);
    BhScene_EmitGfxCmd(0xBC00000AU, 0xFFFFFFFFU);
    BhScene_EmitGfxCmd(0xBC00040AU, 0xFFFFFFFFU);
    BhScene_EmitGfxCmd(0xBC00200AU, 0x808080FFU);
    BhScene_EmitGfxCmd(0xBC00240AU, 0x808080FFU);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0x00008000U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L0, 0U);
    BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);

    gGameData_0107 = (u32)nearest_veh_idx;
    gBhConstFlt_0090 = fade_in;
    gBhConstFlt_0091 = fade_out;

    if (nearest_veh_idx != -1) {
        f64 next_in = (f64)fade_in + 0.1;
        f32 clamped_in = (next_in > 1.0) ? 1.0f : (f32)next_in;
        s16 scale_fp = (s16)(s32)((f64)clamped_in * 256.0);
        Vec3s veh_scale;

        gBhConstFlt_0090 = clamped_in;
        veh_scale.x = scale_fp;
        veh_scale.y = scale_fp;
        veh_scale.z = scale_fp;
        Render_Routine_003(NULL, NULL, &veh_scale.x, BhScene_ResolveAddr((u32)gBhState_0024));
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_PROJ_LOAD, BhScene_AdvanceMtx());

        if ((f64)clamped_in >= 0.1) {
            const BhSceneVehicle *veh = &vehicles[nearest_veh_idx];

            SceneAnd_006(
                (s16)nearest_veh_idx,
                (s16)(s32)((f32)(veh->pos_x >> 5) / clamped_in),
                (s16)(s32)((f32)(-veh->pos_z >> 5) / clamped_in),
                0,
                (s16)(BH_SCENE_QUARTER_TURN - veh->yaw)
            );
        }
        SceneAnd_008(&cur_view->dist);
    }

    if ((s32)gGameData_0105 != -1) {
        f64 cur_out = (f64)gBhConstFlt_0091;
        f32 next_out = (cur_out < 0.1) ? 0.0f : (f32)(cur_out - 0.1);

        gBhConstFlt_0091 = next_out;
        if ((f64)next_out >= 0.1) {
            s16 scale_fp = (s16)(s32)((f64)next_out * 256.0);
            Vec3s veh_scale;
            const BhSceneVehicle *veh = &vehicles[(s32)gGameData_0105];

            veh_scale.x = scale_fp;
            veh_scale.y = scale_fp;
            veh_scale.z = scale_fp;
            Render_Routine_003(NULL, NULL, &veh_scale.x, BhScene_ResolveAddr((u32)gBhState_0024));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_PROJ_LOAD, BhScene_AdvanceMtx());
            SceneAnd_006(
                (s16)gGameData_0105,
                (s16)(s32)((f32)(veh->pos_x >> 5) / next_out),
                (s16)(s32)((f32)(-veh->pos_z >> 5) / next_out),
                0,
                (s16)(BH_SCENE_QUARTER_TURN - veh->yaw)
            );
            SceneAnd_008(&cur_view->dist);
        }
    }

    if (cur_view->dist >= BH_SCENE_PLAYER_DIST_MAX) {
        f64 cur_arrow = (f64)gBhConstFlt_0092;

        gBhConstFlt_0092 = (cur_arrow < 0.1) ? 0.0f : (f32)(cur_arrow - 0.1);
    } else {
        f64 next_arrow = (f64)gBhConstFlt_0092 + 0.1;

        gBhConstFlt_0092 = (next_arrow > 1.0) ? 1.0f : (f32)next_arrow;
    }

    if ((gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER) ||
        (gArenaWork_0244 == (u8)BH_SCENE_CAM_PLAYER)) {
        f32 active_scale = hero_scale;

        if (cur_view == interp_view) {
            if (gArenaWork_0243 == (u8)BH_SCENE_CAM_PLAYER) {
                active_scale = (gArenaWork_0245 >= 0x2001) ? ((f32)(gArenaWork_0245 - 0x2000) / 8192.0f) : 0.0f;
            } else {
                active_scale = (gArenaWork_0245 < 0x2000) ? ((f32)(0x2000 - gArenaWork_0245) / 8192.0f) : 0.0f;
            }
        } else {
            active_scale = 1.0f;
        }

        if (player->type_id == BH_SCENE_TYPE_ON_FOOT) {
            void *hero_rot_raw = &gGameData_0101;
            const Vec3s *base_rot = hero_rot_raw;
            Vec3s hero_pos;
            Vec3s hero_rot = *base_rot;
            Vec3s hero_tilt;
            Vec3s hero_scale_v;
            s16 scale_s16 = (s16)(s32)(12.0f * active_scale);

            hero_pos.x = (s16)(player->pos_x >> 7);
            hero_pos.y = (s16)(-player->pos_z >> 7);
            hero_pos.z = (s16)(s32)(7.0f * active_scale);

            hero_tilt.x = (s16)(BH_SCENE_QUARTER_TURN - player->yaw);
            hero_tilt.y = 0;
            hero_tilt.z = 0;

            hero_scale_v.x = scale_s16;
            hero_scale_v.y = scale_s16;
            hero_scale_v.z = scale_s16;

            Render_Routine_003(&hero_pos.x, &hero_rot, NULL, BhScene_ResolveAddr((u32)gBhState_0024));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_MV_LOAD, BhScene_AdvanceMtx());
            Render_Routine_003(NULL, &hero_tilt, &hero_scale_v.x, BhScene_ResolveAddr((u32)gBhState_0024));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_MV_PUSH, BhScene_AdvanceMtx());
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SET_GEOM, 0x00020000U);

            if ((active_scale > 0.0f) && ((cur_view == interp_view) || (cur_view != overview_view))) {
                SceneAnd_005();
            }
        } else {
            s16 scale_s16 = (s16)(s32)((f64)active_scale * 256.0);
            Vec3s veh_scale;

            veh_scale.x = scale_s16;
            veh_scale.y = scale_s16;
            veh_scale.z = scale_s16;
            Render_Routine_003(NULL, NULL, &veh_scale.x, BhScene_ResolveAddr((u32)gBhState_0024));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_PROJ_LOAD, BhScene_AdvanceMtx());

            if (active_scale > 0.0f) {
                s32 player_veh_idx = (s32)((BhScene_ExtractAddr(player) -
                                            BhScene_ExtractAddr(vehicles)) /
                                           (u32)sizeof(BhSceneVehicle));

                SceneAnd_006(
                    (s16)player_veh_idx,
                    (s16)(s32)((f32)(player->pos_x >> 5) / active_scale),
                    (s16)(s32)((f32)(-player->pos_z >> 5) / active_scale),
                    0,
                    (s16)(BH_SCENE_QUARTER_TURN - player->yaw)
                );
            }
        }
    }
}

/* Main interactive 3D world-map screen loop (camera modes, stage pan, zone info, and warp). */
void SceneAnd_009(s16 unused_arg) {
    const BhSceneVehicle *player = BhScene_GetPlayerEntity();
    void *era_tables_raw = &gGameData_0093;
    const BhSceneEraStages *era_tables = era_tables_raw;
    const BhSceneEraStages *cur_era = &era_tables[gBhState_0004 - 1];
    const BhSceneStageDef *cur_stage = &cur_era->stages[gBhState_0051];
    void *mission_base_raw = &gGameData_0094;
    const u8 *era_mission_base = mission_base_raw;
    void *missions_raw = &gGameData_0095;
    const BhSceneMissionEntry *missions = missions_raw;
    void *zone_counts_raw = &gGameData_0362;
    const s8 *zone_counts = zone_counts_raw;
    void *zone_tables_raw = &gGameData_0364;
    BhSceneEraZoneTable *zone_tables = zone_tables_raw;
    void *fb_raw = &gBhState_0269;
    BhSceneFbPair *fb_pair = fb_raw;
    BhSceneAddrConv copy_bridge = { 0 };
    BhSceneMapView overview_view = { 0 };
    BhSceneMapView player_view = { 0 };
    BhSceneMapView gen_view;
    BhSceneMapView interp_view = { 0 };
    BhSceneMapView interp_from = { 0 };
    BhSceneMapView stage_views[BH_SCENE_ERA_STAGE_COUNT];
    BhSceneMapView *cur_view = &player_view;
    BhSceneMapView *interp_to = NULL;
    BhSceneEraZoneEntry *cur_zone = NULL;
    s32 fade_ticks = BH_SCENE_MAP_FADE_FRAMES;
    s32 frame_ticks = 0;
    s32 pulse_counter = 0;
    s32 center_on_player = 1;
    s32 has_border_clear = 0;
    s32 map_flags = 0;
    f32 hero_scale = 0.0f;
    s32 stage_idx;

    (void)unused_arg;
    copy_bridge.ptr = BhMemory_CopyFramebufferWords;

    gBhState_0445 = 0;
    gArenaWork_0238 = -1;

    if (gArenaWork_0239 != BH_SCENE_WARP_DIST_DISABLED) {
        map_flags = BH_SCENE_FLAG_WARP_ACTIVE;
    }

    overview_view.dist = BH_SCENE_OVERVIEW_DIST_INIT;
    overview_view.yaw = (s16)(-BH_SCENE_QUARTER_TURN);
    overview_view.pitch = cur_stage->yaw;
    overview_view.target_x = BhScene_CalcStagePanCoord(cur_stage->center_x, cur_stage->span_x, (s16)(player->pos_x >> 7));
    overview_view.target_z = BhScene_CalcStagePanCoord(cur_stage->center_z, cur_stage->span_z, (s16)(-player->pos_z >> 7));
    overview_view.target_y = 0.0f;

    player_view.dist = BH_SCENE_PLAYER_DIST_MIN;
    player_view.yaw = (s16)(BH_SCENE_HALF_TURN - player->yaw);
    player_view.pitch = BH_SCENE_PLAYER_VIEW_FAR;
    player_view.target_x = (f32)(s16)(player->pos_x >> 7);
    player_view.target_z = (f32)(s16)(-player->pos_z >> 7);
    player_view.target_y = 0.0f;

    gen_view = overview_view;
    gen_view.dist = BH_SCENE_GEN_VIEW_DIST;

    for (stage_idx = 0; stage_idx < BH_SCENE_ERA_STAGE_COUNT; stage_idx++) {
        stage_views[stage_idx].dist = BH_SCENE_OVERVIEW_DIST_INIT;
        stage_views[stage_idx].yaw = (s16)(-BH_SCENE_QUARTER_TURN);
        stage_views[stage_idx].pitch = cur_era->stages[stage_idx].yaw;
        stage_views[stage_idx].slot_06 = 0;
        stage_views[stage_idx].target_x = (f32)cur_era->stages[stage_idx].center_x;
        stage_views[stage_idx].target_z = (f32)cur_era->stages[stage_idx].center_z;
        stage_views[stage_idx].target_y = 0.0f;
    }

    gBhConstFlt_0085 = 0.0f;
    gBhConstFlt_0086 = overview_view.target_z - (f32)overview_view.pitch;
    gBhConstFlt_0087 = (f32)overview_view.pitch;
    gArenaWork_0244 = (u8)BH_SCENE_CAM_PLAYER;
    gArenaWork_0243 = (u8)BH_SCENE_CAM_PLAYER;
    gBhConstFlt_0092 = 0.0f;
    gArenaWork_0246 = -1;
    gBhConstFlt_0089 = 0.0f;
    gBhConstFlt_0088 = 0.0f;
    gArenaWork_0248 = 1;
    gArenaWork_0245 = BH_SCENE_INTERP_DONE;
    gArenaWork_0247 = 0;

    BhDisplay_FinishFrameList();
    Render_Routine_028();
    BuildingsAnd_090();
    BhDisplay_FinishFrameList();
    Render_Routine_028();

    copy_bridge.copy_fb_fn(
        BhScene_ResolveAddr(fb_pair->buffers[gBhConst_0050]),
        BhScene_ResolveAddr(fb_pair->buffers[1U - gBhConst_0050])
    );

    BhDisplay_FinishFrameList();
    Core_Routine_040(gBhState_0308, gBhState_0309);
    Render_Routine_047();
    Core_Routine_041(0);
    Render_Routine_058();

    if (gArenaWork_0238 != 0x18) {
        map_flags |= 1;
    }

    while (1) {
        if (fade_ticks == 1) {
            gBhState_0209 = 1U;
            gArenaWork_0243 = (u8)BH_SCENE_CAM_GENERATOR;
            gBhState_0169 = 1;
            gArenaWork_0245 = 0;
            interp_from = player_view;
            interp_view = player_view;
            interp_to = &gen_view;
            cur_view = &interp_view;
            Comms_Routine_027((u16)missions[((s32)era_mission_base[gBhState_0004] + (s32)gBhState_0005) & 0xFF].msg_id);
        }

        if (fade_ticks == 0) {
            Render_Routine_058();
            BhScene_UpdateMapControls(
                &cur_view,
                &overview_view,
                &player_view,
                &gen_view,
                &interp_view,
                &interp_from,
                &interp_to,
                stage_views,
                era_tables,
                era_mission_base,
                missions,
                &cur_zone,
                &center_on_player,
                &map_flags
            );
        }

        Render_Routine_028();

        if (fade_ticks < BH_SCENE_MAP_REVEAL_CUTOFF) {
            u32 texrect_cmd = ((((u32)(gBhState_0308 - 1) & 0x3FFU) << 14) |
                               BH_SCENE_GFX_DP_TEXRECT |
                               (((u32)(gBhState_0309 - 1) & 0x3FFU) * 4U));

            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_DL, BhScene_K0PhysAddr(&gBhConst_0180));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001402U, 0x00300000U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCIMG_16B, BhScene_ExtractAddr(gRomAsset_0007));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETFILLCOLOR, 0xFFFCFFFCU);
            BhScene_EmitGfxCmd(texrect_cmd, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001402U, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETZIMG, BhScene_ExtractAddr(gRomAsset_0007));
        }

        BuildingsAnd_088((s32)fb_pair->buffers[gBhConst_0050], 0x28, 0x0F, 0x1A);
        SceneAnd_008(&cur_view->dist);

        if (frame_ticks >= 0x10) {
            if (frame_ticks < 0x20) {
                void *scale_raw = &gBhState_0022;
                Vec3s *grid_scale = scale_raw;
                s16 scale_step = (s16)((frame_ticks - 0x10) * 0x10);

                grid_scale->x = scale_step;
                grid_scale->y = scale_step;
                grid_scale->z = scale_step;
                Render_Routine_003(NULL, NULL, &grid_scale->x, BhScene_ResolveAddr((u32)gBhState_0024));
                BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_MTX_MV_PUSH, BhScene_AdvanceMtx());
            }
            SceneAnd_003();
        }

        if ((frame_ticks >= 0x20) && (frame_ticks < 0x61)) {
            s32 reveal_idx = frame_ticks - 0x20;
            s32 tile_row = reveal_idx >> 3;
            s32 tile_col = reveal_idx & 7;
            s32 sub;

            for (sub = 7; sub >= 0; sub--) {
                void *px_raw = BhScene_ResolveAddr(
                    gBhState_0328 + (u32)(sub << 14) + (u32)(tile_row << 11) + (u32)(tile_col * 8)
                );
                u16 *px = px_raw;

                px[0] |= 0x7800U;
                px[1] |= 0x7800U;
                px[2] |= 0x7800U;
                px[3] |= 0x7800U;
            }

            for (sub = 7; sub >= 0; sub--) {
                void *px_raw = BhScene_ResolveAddr(
                    gBhState_0328 + (u32)(sub << 11) + (u32)(tile_row << 14) + (u32)(tile_col << 8)
                );
                u16 *px = px_raw;

                px[0x00] |= 0x7800U;
                px[0x20] |= 0x7800U;
                px[0x40] |= 0x7800U;
                px[0x60] |= 0x7800U;
            }
        }

        if ((fade_ticks == 0) && (cur_view == &overview_view) && (center_on_player == 0)) {
            s32 best_dist = BH_SCENE_ZONE_SEARCH_MAX_DIST;
            s32 count = (s32)zone_counts[gBhState_0004];
            s32 z_idx;

            for (z_idx = 0; z_idx < count; z_idx++) {
                BhSceneEraZoneEntry *zone = &zone_tables[gBhState_0004 - 1].entries[z_idx];
                s32 dx = (s32)((f32)zone->map_x - (cur_view->target_x / 2.0f));
                s32 dz = (s32)((f32)zone->map_z + (cur_view->target_z / 2.0f));
                s32 abs_dx = (dx >= 0) ? dx : -dx;
                s32 abs_dz = (dz >= 0) ? dz : -dz;
                s32 max_d = (abs_dz < abs_dx) ? abs_dx : abs_dz;

                if (max_d < best_dist) {
                    best_dist = max_d;
                    cur_zone = zone;
                }
            }

            if (BhScene_ExtractAddr(cur_zone) != gGameData_0103) {
                gGameData_0104 = gGameData_0103;
                gBhConstFlt_0089 = gBhConstFlt_0088;
                gBhConstFlt_0088 = 0.0f;
            }
            gGameData_0103 = BhScene_ExtractAddr(cur_zone);
        }

        if (fade_ticks == 0) {
            BhScene_DrawZoneOrStageHud(era_tables, cur_zone);
        }

        if (fade_ticks < BH_SCENE_MAP_REVEAL_CUTOFF) {
            SceneAnd_004(cur_view->yaw, cur_view->pitch);
        }

        if (fade_ticks == 0) {
            map_flags |= BH_SCENE_FLAG_TELEPORT_READY;
            if ((cur_zone != NULL) || (gGameData_0104 != 0U)) {
                BhScene_EmitMarkerIconSetup();

                if (cur_zone != NULL) {
                    if (gBhConstFlt_0089 == 0.0f) {
                        f64 next_alpha = (f64)gBhConstFlt_0088 + 0.1;

                        gBhConstFlt_0088 = (next_alpha < 1.0) ? (f32)next_alpha : 1.0f;
                    }
                    if ((f64)gBhConstFlt_0088 == 0.5) {
                        Audio_Routine_059(0x91);
                    }
                    BhScene_EmitZonePrimColor(cur_zone->color_type);
                    SceneAnd_001(
                        NULL,
                        (s16)(cur_zone->map_x << 8),
                        (s16)(cur_zone->map_z << 8),
                        (f32)cur_zone->radius * gBhConstFlt_0088,
                        1
                    );
                }

                if ((gGameData_0104 != 0U) && (gBhConstFlt_0089 > 0.0f)) {
                    BhSceneEraZoneEntry *prev_zone = BhScene_ResolveAddr(gGameData_0104);
                    f64 cur_alpha = (f64)gBhConstFlt_0089;

                    gBhConstFlt_0089 = (cur_alpha > 0.1) ? (f32)(cur_alpha - 0.1) : 0.0f;
                    BhScene_EmitZonePrimColor(prev_zone->color_type);
                    SceneAnd_001(
                        NULL,
                        (s16)(prev_zone->map_x << 8),
                        (s16)(prev_zone->map_z << 8),
                        (f32)prev_zone->radius * gBhConstFlt_0089,
                        1
                    );
                }
            }
        }

        BhScene_DrawMapEntitiesAndVehicles(
            cur_view,
            &overview_view,
            &interp_view,
            fade_ticks,
            map_flags & BH_SCENE_FLAG_WARP_ACTIVE,
            pulse_counter,
            hero_scale
        );

        if (fade_ticks < BH_SCENE_MAP_REVEAL_CUTOFF) {
            SceneAnd_008(&cur_view->dist);
            SceneAnd_002((s16)((s32)cur_view->target_x << 7), (s16)((s32)cur_view->target_z << 7));

            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTIMG_16B, BhScene_ExtractAddr(gRspSegment_0098));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_TILESYNC, 0U);
            BhScene_EmitGfxCmd(0xF5000100U, 0x07000000U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADSYNC, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADTLUT, 0x0703C000U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);

            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTIMG_4B, BhScene_ExtractAddr(gRspSegment_0097));
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_4B_LD, 0x07080200U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADSYNC, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_LOADBLOCK, 0x070FF400U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILE_4B_DR, 0x00080200U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETTILESIZE, 0x0007C07CU);

            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0x00008000U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001301U, 0x00080000U);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE_TXT, 0xFF2FFFFFU);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, 0xFFFFFFFFU);
            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_L, BH_SCENE_GFX_MODE_XLU_ZB);

            if (gArenaWork_0243 != (u8)BH_SCENE_CAM_GENERATOR) {
                SceneAnd_001(&cur_view->dist, player->pos_x, player->pos_z,
                             (f32)((f64)cur_view->dist * 0.02), 4);
            }

            BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0U);
        }

        if (gArenaWork_0243 == (u8)BH_SCENE_CAM_GENERATOR) {
            s32 mission_idx = ((s32)era_mission_base[gBhState_0004] + (s32)gBhState_0005) & 0xFF;
            const BhSceneMissionEntry *mission = &missions[mission_idx];

            BhScene_EmitMarkerIconSetup();
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETPRIMCOLOR, 0x80FFFFC8U);
            SceneAnd_001(&cur_view->dist, (s16)(mission->pos_x << 8), (s16)(mission->pos_z << 8),
                         (f32)mission->marker_size, 1);
            gen_view.target_x = (f32)(mission->pos_x * 2);
            gen_view.target_z = (f32)((mission->pos_z * -2) - 0x2E);
        }

        if (fade_ticks == 0) {
            BhScene_DrawZoneOrStagePanel(era_tables, cur_zone);
        }

        pulse_counter += 0x190;
        BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00000E02U, 0U);
        BhScene_EmitGfxCmd(BH_SCENE_GFX_SP_SETOTHERMODE_H | 0x00001402U, 0U);

        if (has_border_clear == 0) {
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_SETCOMBINE, 0xFFFCF279U);
            has_border_clear = Core_Routine_043();
        }

        Comms_Routine_024(0x1E, 0x1E, 0x64);

        if ((cur_view == &gen_view) && (Comms_Routine_021() != 0)) {
            gBhState_0231 = 0x7F;
            gBhState_0224 = 0x7F;
            gBhState_0233 = 0xC8;
            gBhState_0226 = 0xC8;
            gBhState_0235 = 0xDC;
            gBhState_0228 = 0xDC;
            gBhState_0230 = 0;
            gBhState_0237 = 0xFF;
            BhScene_EmitGfxCmd(BH_SCENE_GFX_DP_PIPESYNC, 0U);
            Comms_Routine_020();
        }

        Render_Routine_059();
        BhDisplay_FinishFrameList();

        if (fade_ticks != 0) {
            fade_ticks -= 1;
        }
        frame_ticks += 1;
        gBhState_0212 += 1;

        if (Core_Routine_031(0, BH_SCENE_BTN_EXIT_MASK) != 0) {
            break;
        }
    }

    if (gArenaWork_0243 == (u8)BH_SCENE_CAM_GENERATOR) {
        Comms_Routine_026();
    }

    gArenaWork_0259 = 0;
    Render_Routine_058();
    BhDisplay_ClearDefaultTask();
    BhDisplay_ClearDefaultTask();

    if ((gBhState_0039 == 2U) && (gBhState_0004 != 5)) {
        Loader_VerifyModelBudget(6U);
    } else {
        Loader_VerifyModelBudget(gBhState_0160);
    }

    Render_Routine_028();
    gBhState_0209 = 0U;
    gBhState_0068 = 1;
    Audio_Routine_026();
}

/* Clears the 32 radar contact slots and resets minimap/radar HUD state. */
void SceneAnd_010(void) {
    void *slots_raw = &gArenaWork_0276;
    BhSceneRadarSlot *slots_tail = slots_raw;
    s32 slot_idx;

    gArenaWork_0274 = 0U;
    gArenaWork_0263 = 0;
    gArenaWork_0261 = 0;
    gArenaWork_0262 = 0x40;
    gBhConstFlt_0093 = 160.0f;
    gBhConstFlt_0094 = 250.0f;
    gBhConstFlt_0095 = 160.0f;
    gBhConstFlt_0096 = 250.0f;
    gArenaWork_0266 = 0x80;
    gArenaWork_0267 = 0;
    gArenaWork_0269 = 0x80;
    gArenaWork_0268 = 0;

    gArenaWork_0253 = 0;
    gArenaWork_0252 = 0;
    gArenaWork_0022 = 0;
    gArenaWork_0251 = 0;
    gArenaWork_0071 = 0;

    gArenaWork_0257 = 0;
    gArenaWork_0256 = 0;
    gArenaWork_0255 = 0;
    gArenaWork_0254 = 0;

    for (slot_idx = 0; slot_idx < BH_SCENE_RADAR_SLOT_COUNT; slot_idx++) {
        s32 word_idx;

        for (word_idx = BH_SCENE_RADAR_SLOT_WORDS - 1; word_idx >= 0; word_idx--) {
            slots_tail[-slot_idx].words[word_idx] = 0U;
        }
    }

    gArenaWork_0277 = 0U;
    gArenaWork_0270 = 0U;
    gArenaWork_0271 = 0U;
    gArenaWork_0272 = (u32)gBhState_0180;
    gArenaWork_0273 = -1;
    WaveAnd_081();
}

/* Returns 1 if minimap texel (x, y) lies inside the circular radar mask (inner or outer). */
s32 SceneAnd_011(s16 x, s16 y, s32 inner_flag) {
    s32 dx = (s32)x - BH_SCENE_MINIMAP_CENTER;
    s32 dy = (s32)y - BH_SCENE_MINIMAP_CENTER;

    if ((x >= 0) && (dx < BH_SCENE_MINIMAP_HALF_SPAN) &&
        (dy >= -BH_SCENE_MINIMAP_HALF_SPAN) && (dy < BH_SCENE_MINIMAP_HALF_SPAN)) {
        s32 radius_sq = (inner_flag != 0) ? BH_SCENE_MINIMAP_INNER_SQ : BH_SCENE_MINIMAP_RADIUS_SQ;

        if (((dx * dx) + (dy * dy)) < radius_sq) {
            return 1;
        }
    }
    return 0;
}

/* Writes a 4-bit palette nibble into the circular minimap buffer at (x, y) when visible. */
s32 SceneAnd_012(s32 x, s32 y, u8 nibble) {
    if (SceneAnd_011((s16)x, (s16)y, 0) != 0) {
        if (gArenaWork_0261 == 0) {
            void *buf_raw = &gArenaWork_0264;
            u8 *minimap_buf = buf_raw;
            u8 *cell = &minimap_buf[(y * BH_SCENE_MINIMAP_ROW_STRIDE) + (x >> 1)];

            if ((x & 1) != 0) {
                *cell = (u8)((*cell & 0xF0U) | nibble);
            } else {
                *cell = (u8)((*cell & 0x0FU) | (u8)(nibble << 4));
            }
        }
        return 1;
    }
    return 0;
}
