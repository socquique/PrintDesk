#include "version.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"

// Numero hasta el siguiente punto; lo que sigue sin punto («-dirty») se ignora.
static long part(const char **p)
{
    char *end;
    const long v = strtol(*p, &end, 10);
    if (*end == '.') *p = end + 1;
    else *p = end + strlen(end);   // fin: las partes que falten valen 0
    return v;
}

int version_cmp(const char *a, const char *b)
{
    if (!a) a = "";
    if (!b) b = "";
    if (*a == 'v') a++;
    if (*b == 'v') b++;
    for (int i = 0; i < 3; i++) {
        const long x = part(&a), y = part(&b);
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}

bool version_parse_manifest(const char *json, char *ver, size_t ver_sz, char *ota, size_t ota_sz)
{
    cJSON *root = cJSON_Parse(json);
    if (!root) return false;
    const cJSON *v = cJSON_GetObjectItem(root, "version");
    const cJSON *o = cJSON_GetObjectItem(root, "ota");
    const bool ok = cJSON_IsString(v) && v->valuestring[0] && strlen(v->valuestring) < ver_sz;
    if (ok) snprintf(ver, ver_sz, "%s", v->valuestring);
    // Solo un nombre de fichero junto al manifest: nada de rutas ni otros servidores.
    ota[0] = 0;
    if (ok && cJSON_IsString(o) && o->valuestring[0] && !strchr(o->valuestring, '/')
        && !strchr(o->valuestring, '\\') && !strstr(o->valuestring, "..") && strlen(o->valuestring) < ota_sz)
        snprintf(ota, ota_sz, "%s", o->valuestring);
    cJSON_Delete(root);
    return ok;
}
