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
