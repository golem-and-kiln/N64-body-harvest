#include "port/settings.h"

#include "cJSON.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define PORT_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define PORT_MKDIR(p) mkdir(p, 0755)
#endif

const char *port_default_rom_path(void) {
    return "R:\\Golem\\roms\\n64\\Body Harvest (U) [!].v64";
}

void port_ensure_dir(const char *dir_path) {
    if (!dir_path || !dir_path[0]) return;
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", dir_path);
    size_t len = strlen(tmp);
    for (size_t i = 0; i < len; i++) {
        if (tmp[i] == '/' || tmp[i] == '\\') {
            if (i == 0) continue;
            if (i == 2 && tmp[1] == ':') continue;
            char ch = tmp[i];
            tmp[i] = '\0';
            PORT_MKDIR(tmp);
            tmp[i] = ch;
        }
    }
    PORT_MKDIR(tmp);
}

void port_settings_default(BhPortSettings *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->version = BH_SETTINGS_VERSION;
    snprintf(out->rom_path, sizeof(out->rom_path), "%s", port_default_rom_path());
    out->fast_forward_speed = 3.0f;
    out->pause_while_open = true;

    snprintf(out->video.graphics_api, sizeof(out->video.graphics_api), "%s", "vulkan");
    out->video.display_mode = 1; /* Borderless */
    out->video.widescreen = true;
    out->video.enhanced_visuals = true;
    out->video.native_res = true; /* Desktop Native default */
    out->video.width = 0;
    out->video.height = 0;
    out->video.internal_scale = 4;
    out->video.vsync = true;
    out->video.fps_cap = 60;
    out->video.msaa = 1;
    out->video.texture_filter = 0;
    out->video.sharpen = 0.25f;
    out->video.fov = 60.0f;

    out->audio.master_volume = 80;
    out->audio.mute = false;

    BhControls_InitDefaultConfig(&out->controls);
}

static char *read_whole_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz <= 0 || sz > 1024 * 1024) { fclose(f); return NULL; }
    rewind(f);
    char *buf = (char *)malloc((size_t)sz + 1u);
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[n] = '\0';
    return buf;
}

bool port_settings_load(const char *path, BhPortSettings *out) {
    if (!out) return false;
    port_settings_default(out);
    if (!path || !path[0]) return false;

    char *raw = read_whole_file(path);
    if (!raw) return false;

    cJSON *root = cJSON_Parse(raw);
    free(raw);
    if (!root) return false;

    cJSON *ver = cJSON_GetObjectItemCaseSensitive(root, "version");
    if (cJSON_IsNumber(ver)) out->version = ver->valueint;

    cJSON *rom = cJSON_GetObjectItemCaseSensitive(root, "rom_path");
    if (cJSON_IsString(rom) && rom->valuestring && rom->valuestring[0]) {
        snprintf(out->rom_path, sizeof(out->rom_path), "%s", rom->valuestring);
    }

    cJSON *ffs = cJSON_GetObjectItemCaseSensitive(root, "fast_forward_speed");
    if (cJSON_IsNumber(ffs)) {
        out->fast_forward_speed = (float)ffs->valuedouble;
        if (out->fast_forward_speed < 1.5f) out->fast_forward_speed = 1.5f;
        if (out->fast_forward_speed > 6.0f) out->fast_forward_speed = 6.0f;
    }
    cJSON *pwo = cJSON_GetObjectItemCaseSensitive(root, "pause_while_open");
    if (cJSON_IsBool(pwo)) {
        out->pause_while_open = cJSON_IsTrue(pwo) != 0;
    }

    cJSON *disp = cJSON_GetObjectItemCaseSensitive(root, "display");
    if (cJSON_IsObject(disp)) {
        cJSON *api = cJSON_GetObjectItemCaseSensitive(disp, "api");
        if (cJSON_IsString(api) && api->valuestring) {
            snprintf(out->video.graphics_api, sizeof(out->video.graphics_api), "%s", api->valuestring);
        }
        cJSON *dm = cJSON_GetObjectItemCaseSensitive(disp, "display_mode");
        if (cJSON_IsString(dm) && dm->valuestring) {
            if (strcmp(dm->valuestring, "windowed") == 0) out->video.display_mode = 0;
            else if (strcmp(dm->valuestring, "fullscreen") == 0) out->video.display_mode = 2;
            else out->video.display_mode = 1;
        } else if (cJSON_IsNumber(dm)) {
            out->video.display_mode = dm->valueint;
        }
        cJSON *ws = cJSON_GetObjectItemCaseSensitive(disp, "widescreen");
        if (cJSON_IsBool(ws)) out->video.widescreen = cJSON_IsTrue(ws) != 0;
        cJSON *ev = cJSON_GetObjectItemCaseSensitive(disp, "enhanced_visuals");
        if (cJSON_IsBool(ev)) out->video.enhanced_visuals = cJSON_IsTrue(ev) != 0;

        cJSON *rw = cJSON_GetObjectItemCaseSensitive(disp, "render_width");
        cJSON *rh = cJSON_GetObjectItemCaseSensitive(disp, "render_height");
        if (cJSON_IsNumber(rw) && cJSON_IsNumber(rh)) {
            out->video.width = rw->valueint;
            out->video.height = rh->valueint;
            out->video.native_res = (out->video.width <= 0 || out->video.height <= 0);
        }
        cJSON *nr = cJSON_GetObjectItemCaseSensitive(disp, "native_res");
        if (cJSON_IsBool(nr)) out->video.native_res = cJSON_IsTrue(nr) != 0;
        if (out->video.native_res) {
            out->video.width = 0;
            out->video.height = 0;
        }

        cJSON *is = cJSON_GetObjectItemCaseSensitive(disp, "internal_scale");
        if (cJSON_IsNumber(is)) {
            out->video.internal_scale = is->valueint;
            if (out->video.internal_scale < 1) out->video.internal_scale = 1;
            if (out->video.internal_scale > 4) out->video.internal_scale = 4;
        }
        cJSON *vs = cJSON_GetObjectItemCaseSensitive(disp, "vsync");
        if (cJSON_IsBool(vs)) out->video.vsync = cJSON_IsTrue(vs) != 0;
        cJSON *fr = cJSON_GetObjectItemCaseSensitive(disp, "frame_rate");
        if (cJSON_IsNumber(fr)) out->video.fps_cap = fr->valueint;
        cJSON *msaa = cJSON_GetObjectItemCaseSensitive(disp, "native_msaa");
        if (cJSON_IsNumber(msaa)) out->video.msaa = msaa->valueint;
        cJSON *sc = cJSON_GetObjectItemCaseSensitive(disp, "scaling");
        if (cJSON_IsString(sc) && sc->valuestring) {
            out->video.texture_filter = (strcmp(sc->valuestring, "sharp") == 0) ? 1 : 0;
        }
        cJSON *sh = cJSON_GetObjectItemCaseSensitive(disp, "sharpen");
        if (cJSON_IsNumber(sh)) out->video.sharpen = (float)sh->valuedouble;
        cJSON *fv = cJSON_GetObjectItemCaseSensitive(disp, "fov");
        if (cJSON_IsNumber(fv)) {
            float f = (float)fv->valuedouble;
            if (f < 45.0f) f = 45.0f;
            if (f > 90.0f) f = 90.0f;
            out->video.fov = f;
        }
    }

    cJSON *aud = cJSON_GetObjectItemCaseSensitive(root, "audio");
    if (cJSON_IsObject(aud)) {
        cJSON *vol = cJSON_GetObjectItemCaseSensitive(aud, "volume");
        if (cJSON_IsNumber(vol)) {
            out->audio.master_volume = vol->valueint;
            if (out->audio.master_volume < 0) out->audio.master_volume = 0;
            if (out->audio.master_volume > 100) out->audio.master_volume = 100;
        }
        cJSON *mu = cJSON_GetObjectItemCaseSensitive(aud, "mute");
        if (cJSON_IsBool(mu)) out->audio.mute = cJSON_IsTrue(mu) != 0;
    }

    cJSON *ctl = cJSON_GetObjectItemCaseSensitive(root, "controls");
    if (cJSON_IsObject(ctl)) {
        cJSON *prof = cJSON_GetObjectItemCaseSensitive(ctl, "profile");
        cJSON *jclassic = cJSON_GetObjectItemCaseSensitive(ctl, "classic_controls");
        cJSON *jcustom = cJSON_GetObjectItemCaseSensitive(ctl, "custom_controls");
        if (cJSON_IsBool(jclassic)) {
            out->controls.classic_controls = cJSON_IsTrue(jclassic) != 0;
        } else {
            out->controls.classic_controls = false;
        }
        if (cJSON_IsBool(jcustom)) {
            out->controls.custom_controls = cJSON_IsTrue(jcustom) != 0;
        } else if (cJSON_IsString(prof) && prof->valuestring &&
                   BhControls_ParseProfile(prof->valuestring) == BH_PROFILE_CUSTOM) {
            out->controls.custom_controls = true;
        } else {
            out->controls.custom_controls = false;
        }
        snprintf(out->controls.profile_name, sizeof(out->controls.profile_name), "%s",
                 out->controls.custom_controls ? "Custom" : "Auto");
        cJSON *iapi = cJSON_GetObjectItemCaseSensitive(ctl, "input_api");
        if (cJSON_IsString(iapi) && iapi->valuestring) {
            snprintf(out->controls.input_api, sizeof(out->controls.input_api), "%s", iapi->valuestring);
        }
        cJSON *rmb = cJSON_GetObjectItemCaseSensitive(ctl, "rumble");
        if (cJSON_IsBool(rmb)) out->controls.rumble_enabled = cJSON_IsTrue(rmb) != 0;
        cJSON *dz = cJSON_GetObjectItemCaseSensitive(ctl, "deadzone");
        if (cJSON_IsNumber(dz)) out->controls.stick_deadzone = (float)dz->valuedouble;
        cJSON *szl = cJSON_GetObjectItemCaseSensitive(ctl, "swap_z_and_l");
        if (cJSON_IsBool(szl)) out->controls.swap_z_and_l = cJSON_IsTrue(szl) != 0;
        cJSON *sld = cJSON_GetObjectItemCaseSensitive(ctl, "swap_left_stick_and_dpad");
        if (cJSON_IsBool(sld)) out->controls.swap_left_stick_and_dpad = cJSON_IsTrue(sld) != 0;
        cJSON *cst = cJSON_GetObjectItemCaseSensitive(ctl, "c_stick_threshold");
        if (cJSON_IsNumber(cst)) out->controls.c_stick_threshold = (float)cst->valuedouble;
        cJSON *tt = cJSON_GetObjectItemCaseSensitive(ctl, "trigger_threshold");
        if (cJSON_IsNumber(tt)) out->controls.trigger_threshold = (float)tt->valuedouble;
        cJSON *tss = cJSON_GetObjectItemCaseSensitive(ctl, "twin_stick_sensitivity");
        if (!cJSON_IsNumber(tss)) tss = cJSON_GetObjectItemCaseSensitive(ctl, "stick_sensitivity");
        if (cJSON_IsNumber(tss)) out->controls.twin_stick_sensitivity = (float)tss->valuedouble;
        cJSON *ms = cJSON_GetObjectItemCaseSensitive(ctl, "mouse_sensitivity");
        if (cJSON_IsNumber(ms)) out->controls.mouse_sensitivity = (float)ms->valuedouble;
        cJSON *ilx = cJSON_GetObjectItemCaseSensitive(ctl, "invert_look_x");
        if (!cJSON_IsBool(ilx)) ilx = cJSON_GetObjectItemCaseSensitive(ctl, "invert_x");
        if (cJSON_IsBool(ilx)) out->controls.invert_look_x = cJSON_IsTrue(ilx) != 0;
        cJSON *ily = cJSON_GetObjectItemCaseSensitive(ctl, "invert_look_y");
        if (!cJSON_IsBool(ily)) ily = cJSON_GetObjectItemCaseSensitive(ctl, "invert_y");
        if (cJSON_IsBool(ily)) out->controls.invert_look_y = cJSON_IsTrue(ily) != 0;

        cJSON *cbs = cJSON_GetObjectItemCaseSensitive(ctl, "custom_bindings");
        if (cJSON_IsArray(cbs)) {
            int n = cJSON_GetArraySize(cbs);
            for (int i = 0; i < n; i++) {
                cJSON *item = cJSON_GetArrayItem(cbs, i);
                if (!cJSON_IsObject(item)) continue;
                cJSON *act = cJSON_GetObjectItemCaseSensitive(item, "action");
                cJSON *tp  = cJSON_GetObjectItemCaseSensitive(item, "type");
                cJSON *idx = cJSON_GetObjectItemCaseSensitive(item, "index");
                cJSON *dir = cJSON_GetObjectItemCaseSensitive(item, "dir");
                if (!cJSON_IsString(act) || !cJSON_IsString(tp)) continue;
                for (int k = 0; k < BH_KB_COUNT; k++) {
                    if (strcmp(act->valuestring, BhControls_GetN64ActionName(k)) == 0) {
                        out->controls.custom_bindings[k].source_type = BhControls_ParseBindSourceType(tp->valuestring);
                        out->controls.custom_bindings[k].index = (int16_t)(cJSON_IsNumber(idx) ? idx->valueint : 0);
                        out->controls.custom_bindings[k].direction = (int8_t)(cJSON_IsNumber(dir) ? dir->valueint : 0);
                        break;
                    }
                }
            }
        }
    }

    cJSON_Delete(root);
    return true;
}

bool port_settings_save(const char *path, const BhPortSettings *in) {
    if (!path || !path[0] || !in) return false;

    cJSON *root = cJSON_CreateObject();
    if (!root) return false;

    cJSON_AddNumberToObject(root, "version", BH_SETTINGS_VERSION);
    cJSON_AddStringToObject(root, "rom_path", in->rom_path);
    cJSON_AddNumberToObject(root, "fast_forward_speed", in->fast_forward_speed);
    cJSON_AddBoolToObject(root, "pause_while_open", in->pause_while_open);

    cJSON *disp = cJSON_AddObjectToObject(root, "display");
    cJSON_AddStringToObject(disp, "api", in->video.graphics_api);
    const char *dm_str = (in->video.display_mode == 0) ? "windowed"
                       : (in->video.display_mode == 2) ? "fullscreen" : "borderless";
    cJSON_AddStringToObject(disp, "display_mode", dm_str);
    cJSON_AddBoolToObject(disp, "fullscreen", in->video.display_mode != 0);
    cJSON_AddBoolToObject(disp, "widescreen", in->video.widescreen);
    cJSON_AddBoolToObject(disp, "enhanced_visuals", in->video.enhanced_visuals);
    cJSON_AddBoolToObject(disp, "native_res", in->video.native_res);
    cJSON_AddNumberToObject(disp, "render_width", in->video.native_res ? 0 : in->video.width);
    cJSON_AddNumberToObject(disp, "render_height", in->video.native_res ? 0 : in->video.height);
    cJSON_AddNumberToObject(disp, "window_width", in->video.native_res ? 0 : in->video.width);
    cJSON_AddNumberToObject(disp, "window_height", in->video.native_res ? 0 : in->video.height);
    cJSON_AddNumberToObject(disp, "internal_scale", in->video.internal_scale);
    cJSON_AddBoolToObject(disp, "vsync", in->video.vsync);
    cJSON_AddNumberToObject(disp, "frame_rate", in->video.fps_cap);
    cJSON_AddNumberToObject(disp, "native_msaa", in->video.msaa);
    cJSON_AddStringToObject(disp, "scaling", (in->video.texture_filter == 1) ? "sharp" : "smooth");
    cJSON_AddNumberToObject(disp, "sharpen", in->video.sharpen);
    cJSON_AddNumberToObject(disp, "fov", (double)((int)(in->video.fov * 10.0f + 0.5f)) / 10.0);

    cJSON *aud = cJSON_AddObjectToObject(root, "audio");
    cJSON_AddNumberToObject(aud, "volume", in->audio.master_volume);
    cJSON_AddBoolToObject(aud, "mute", in->audio.mute);

    cJSON *ctl = cJSON_AddObjectToObject(root, "controls");
    cJSON_AddStringToObject(ctl, "profile", in->controls.custom_controls ? "Custom" : "Auto");
    cJSON_AddBoolToObject(ctl, "classic_controls", in->controls.classic_controls);
    cJSON_AddBoolToObject(ctl, "custom_controls", in->controls.custom_controls);
    cJSON_AddStringToObject(ctl, "input_api", in->controls.input_api);
    cJSON_AddBoolToObject(ctl, "rumble", in->controls.rumble_enabled);
    cJSON_AddNumberToObject(ctl, "deadzone", in->controls.stick_deadzone);
    cJSON_AddBoolToObject(ctl, "swap_z_and_l", in->controls.swap_z_and_l);
    cJSON_AddBoolToObject(ctl, "swap_left_stick_and_dpad", in->controls.swap_left_stick_and_dpad);
    cJSON_AddNumberToObject(ctl, "c_stick_threshold", in->controls.c_stick_threshold);
    cJSON_AddNumberToObject(ctl, "trigger_threshold", in->controls.trigger_threshold);
    cJSON_AddNumberToObject(ctl, "twin_stick_sensitivity", in->controls.twin_stick_sensitivity);
    cJSON_AddNumberToObject(ctl, "mouse_sensitivity", in->controls.mouse_sensitivity);
    cJSON_AddBoolToObject(ctl, "invert_look_x", in->controls.invert_look_x);
    cJSON_AddBoolToObject(ctl, "invert_look_y", in->controls.invert_look_y);

    cJSON *cbs = cJSON_AddArrayToObject(ctl, "custom_bindings");
    for (int k = 0; k < BH_KB_COUNT; k++) {
        cJSON *item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "action", BhControls_GetN64ActionName(k));
        cJSON_AddStringToObject(item, "type", BhControls_BindSourceTypeToStr(in->controls.custom_bindings[k].source_type));
        cJSON_AddNumberToObject(item, "index", in->controls.custom_bindings[k].index);
        cJSON_AddNumberToObject(item, "dir", in->controls.custom_bindings[k].direction);
        cJSON_AddItemToArray(cbs, item);
    }

    char *printed = cJSON_Print(root);
    cJSON_Delete(root);
    if (!printed) return false;

    FILE *f = fopen(path, "wb");
    if (!f) {
        cJSON_free(printed);
        return false;
    }
    size_t len = strlen(printed);
    bool ok = (fwrite(printed, 1, len, f) == len);
    fclose(f);
    cJSON_free(printed);
    return ok;
}
