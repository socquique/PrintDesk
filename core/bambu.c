#include "bambu.h"
#include "cJSON.h"
#include <stdlib.h>
#include <string.h>

// Los numeros a veces llegan como texto ("cooling_fan_speed": "15").
static bool num(const cJSON *o, const char *key, double *out)
{
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(o, key);
    if (cJSON_IsNumber(v)) { *out = v->valuedouble; return true; }
    if (cJSON_IsString(v) && v->valuestring[0]) { *out = atof(v->valuestring); return true; }
    return false;
}

static void copy_str(char *dst, size_t size, const char *src)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = 0;
}

static prn_state_t state_from(const char *s)
{
    if (!strcmp(s, "RUNNING")) return PRN_RUNNING;
    if (!strcmp(s, "PAUSE")) return PRN_PAUSED;
    if (!strcmp(s, "FINISH")) return PRN_FINISHED;
    if (!strcmp(s, "FAILED")) return PRN_FAILED;
    if (!strcmp(s, "PREPARE") || !strcmp(s, "SLICING")) return PRN_PREPARING;
    return PRN_IDLE;   // "IDLE" y cualquier estado nuevo que no conozcamos
}

static int num_or(const cJSON *o, const char *key, int dflt)
{
    double d;
    return num(o, key, &d) ? (int)(d + (d >= 0 ? 0.5 : -0.5)) : dflt;
}

// Ventiladores: la impresora da 0..15
static int fan_pct(const cJSON *p, const char *key, int prev)
{
    double d;
    return num(p, key, &d) ? (int)(d * 100 / 15 + 0.5) : prev;
}

static void parse_tray(prn_tray_t *t, const cJSON *j)
{
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(j, "tray_type");
    if (cJSON_IsString(v)) {
        copy_str(t->type, sizeof(t->type), v->valuestring);
        t->present = v->valuestring[0] != 0;
    }
    v = cJSON_GetObjectItemCaseSensitive(j, "tray_sub_brands");
    if (cJSON_IsString(v)) copy_str(t->name, sizeof(t->name), v->valuestring);
    v = cJSON_GetObjectItemCaseSensitive(j, "tray_color");
    if (cJSON_IsString(v)) t->rgba = (uint32_t)strtoul(v->valuestring, NULL, 16);
    t->remain = num_or(j, "remain", t->remain);
}

// Campos de los modelos nuevos (formato visto en una X2D, dic-2026): doble
// cabezal en device.extruder, camara en device.ctc, AMS con humedad en %.
static void parse_extended(printer_state_t *st, const cJSON *p)
{
    const cJSON *dev = cJSON_GetObjectItemCaseSensitive(p, "device");
    const cJSON *ext = cJSON_GetObjectItemCaseSensitive(dev, "extruder");
    const cJSON *info = cJSON_GetObjectItemCaseSensitive(ext, "info");
    if (cJSON_IsArray(info)) {
        int n = 0;
        const cJSON *e;
        cJSON_ArrayForEach(e, info) {
            const int id = num_or(e, "id", n);
            if (id < 0 || id >= PRN_MAX_NOZZLES) continue;
            double t;
            // temp va empaquetada: objetivo en los 16 bits altos, actual en los bajos.
            // TODO verificar el objetivo con la X2D imprimiendo.
            if (num(e, "temp", &t)) {
                const uint32_t packed = (uint32_t)t;
                st->noz[id].temp = (int)(packed & 0xFFFF);
                st->noz[id].target = (int)(packed >> 16);
            }
            n++;
        }
        if (n > st->nozzle_count) st->nozzle_count = n;
    }
    double d;
    if (num(ext, "state", &d)) st->active_nozzle = ((int)d >> 4) & 0xF;   // ha-bambulab; sin verificar
    const cJSON *noz = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(dev, "nozzle"), "info");
    const cJSON *e;
    cJSON_ArrayForEach(e, noz) {
        const int id = num_or(e, "id", -1);
        if (id < 0 || id >= PRN_MAX_NOZZLES) continue;
        double dia;
        if (num(e, "diameter", &dia)) st->noz[id].diameter = (float)dia;
        const cJSON *ty = cJSON_GetObjectItemCaseSensitive(e, "type");
        if (cJSON_IsString(ty)) copy_str(st->noz[id].type, sizeof(st->noz[id].type), ty->valuestring);
    }
    const cJSON *ctc = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(dev, "ctc"), "info");
    if (num(ctc, "temp", &d)) st->chamber = (int)(d + 0.5);
    else if (num(p, "chamber_temper", &d)) st->chamber = (int)(d + 0.5);

    // Un solo cabezal (X1, P1, A1): se rellena con los campos clasicos.
    if (st->nozzle_count <= 1) {
        st->nozzle_count = 1;
        st->noz[0].temp = st->nozzle;
        st->noz[0].target = st->nozzle_target;
        const cJSON *ty = cJSON_GetObjectItemCaseSensitive(p, "nozzle_type");
        if (cJSON_IsString(ty)) copy_str(st->noz[0].type, sizeof(st->noz[0].type), ty->valuestring);
        if (num(p, "nozzle_diameter", &d)) st->noz[0].diameter = (float)d;
    } else if (st->active_nozzle >= 0 && st->active_nozzle < st->nozzle_count) {
        st->nozzle = st->noz[st->active_nozzle].temp;          // la ventana principal muestra el activo
        st->nozzle_target = st->noz[st->active_nozzle].target;
    }

    // AMS
    const cJSON *ams = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(p, "ams"), "ams");
    if (cJSON_IsArray(ams)) {
        int i = 0;
        const cJSON *a;
        cJSON_ArrayForEach(a, ams) {
            if (i >= PRN_MAX_AMS) break;
            prn_ams_t *u = &st->ams[i];
            u->present = true;
            const int id = num_or(a, "id", i);
            if (id != u->id) memset(u->tray, 0, sizeof(u->tray));
            u->id = id;
            u->humidity = num_or(a, "humidity_raw", u->humidity);
            u->temp = num_or(a, "temp", u->temp);
            const cJSON *trays = cJSON_GetObjectItemCaseSensitive(a, "tray");
            if (cJSON_IsArray(trays)) {
                u->slots = cJSON_GetArraySize(trays);
                if (u->slots > PRN_AMS_SLOTS) u->slots = PRN_AMS_SLOTS;
                const cJSON *t;
                cJSON_ArrayForEach(t, trays) {
                    const int slot = num_or(t, "id", -1);
                    if (slot >= 0 && slot < PRN_AMS_SLOTS) parse_tray(&u->tray[slot], t);
                }
            }
            i++;
        }
        for (; i < PRN_MAX_AMS; i++) st->ams[i].present = false;
    }
    // Bobina externa: vt_tray (modelos de un cabezal) o vir_slot id 255/254
    const cJSON *vt = cJSON_GetObjectItemCaseSensitive(p, "vt_tray");
    if (cJSON_IsObject(vt)) parse_tray(&st->ext, vt);
    const cJSON *vs = cJSON_GetObjectItemCaseSensitive(p, "vir_slot");
    cJSON_ArrayForEach(e, vs) {
        const cJSON *ty = cJSON_GetObjectItemCaseSensitive(e, "tray_type");
        if (cJSON_IsString(ty) && ty->valuestring[0]) { parse_tray(&st->ext, e); break; }
    }

    st->fan_part = fan_pct(p, "cooling_fan_speed", st->fan_part);
    st->fan_aux = fan_pct(p, "big_fan1_speed", st->fan_aux);
    st->fan_chamber = fan_pct(p, "big_fan2_speed", st->fan_chamber);
    st->speed_level = num_or(p, "spd_lvl", st->speed_level);
    const cJSON *w = cJSON_GetObjectItemCaseSensitive(p, "wifi_signal");
    if (cJSON_IsString(w)) st->wifi_dbm = atoi(w->valuestring);
    const cJSON *lights = cJSON_GetObjectItemCaseSensitive(p, "lights_report");
    cJSON_ArrayForEach(e, lights) {
        const cJSON *node = cJSON_GetObjectItemCaseSensitive(e, "node");
        const cJSON *mode = cJSON_GetObjectItemCaseSensitive(e, "mode");
        if (cJSON_IsString(node) && cJSON_IsString(mode) && !strcmp(node->valuestring, "chamber_light"))
            st->chamber_light = strcmp(mode->valuestring, "off") != 0;
    }
    const cJSON *hms = cJSON_GetObjectItemCaseSensitive(p, "hms");
    if (cJSON_IsArray(hms)) st->hms_count = cJSON_GetArraySize(hms);
}

bool bambu_apply_report(printer_state_t *st, const char *json, size_t len)
{
    cJSON *root = cJSON_ParseWithLength(json, len);
    if (!root) return false;
    const cJSON *p = cJSON_GetObjectItemCaseSensitive(root, "print");
    if (!cJSON_IsObject(p)) { cJSON_Delete(root); return false; }

    const cJSON *v = cJSON_GetObjectItemCaseSensitive(p, "gcode_state");
    if (cJSON_IsString(v)) st->state = state_from(v->valuestring);
    else if (st->state == PRN_OFFLINE) st->state = PRN_IDLE;   // primer delta sin estado

    v = cJSON_GetObjectItemCaseSensitive(p, "subtask_name");
    if (cJSON_IsString(v) && v->valuestring[0]) {
        copy_str(st->name, sizeof(st->name), v->valuestring);
    } else {
        v = cJSON_GetObjectItemCaseSensitive(p, "gcode_file");
        if (cJSON_IsString(v) && v->valuestring[0] && !st->name[0]) {
            const char *slash = strrchr(v->valuestring, '/');
            copy_str(st->name, sizeof(st->name), slash ? slash + 1 : v->valuestring);
        }
    }

    double d;
    if (num(p, "mc_percent", &d)) st->percent = (int)d;
    if (num(p, "mc_remaining_time", &d)) st->remaining_min = (int)d;
    if (num(p, "layer_num", &d)) st->layer = (int)d;
    if (num(p, "total_layer_num", &d)) st->total_layers = (int)d;
    if (num(p, "nozzle_temper", &d)) st->nozzle = (int)(d + 0.5);
    if (num(p, "nozzle_target_temper", &d)) st->nozzle_target = (int)(d + 0.5);
    if (num(p, "bed_temper", &d)) st->bed = (int)(d + 0.5);
    if (num(p, "bed_target_temper", &d)) st->bed_target = (int)(d + 0.5);

    parse_extended(st, p);

    if (st->percent < 0) st->percent = 0;
    if (st->percent > 100) st->percent = 100;
    cJSON_Delete(root);
    return true;
}

// Prefijos sacados de BambuHelper (MIT, (c) 2026 Rafal Stolarek), src/bambu_mqtt.cpp.
// Los de A1/P1 son los conocidos de la comunidad; sin verificar en todas las unidades.
static const struct { const char *prefix, *model; } MODELS[] = {
    {"00M", "X1C"}, {"00W", "X1"}, {"03W", "X1E"},
    {"20P", "X2D"}, {"22E", "P2S"},
    {"093", "H2S"}, {"094", "H2D"}, {"239", "H2D Pro"}, {"31B", "H2C"}, {"32X", "H3C"},
    {"01S", "P1P"}, {"01P", "P1S"}, {"030", "A1 mini"}, {"039", "A1"},
};

const char *bambu_model_from_serial(const char *serial)
{
    for (size_t i = 0; i < sizeof(MODELS) / sizeof(MODELS[0]); i++)
        if (serial && !strncmp(serial, MODELS[i].prefix, strlen(MODELS[i].prefix))) return MODELS[i].model;
    return "";
}
