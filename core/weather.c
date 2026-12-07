#include "weather.h"
#include "cJSON.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// Codigos WMO de Open-Meteo agrupados en los 7 iconos que tenemos.
wx_kind_t weather_kind_from_wmo(int c)
{
    if (c == 0) return WX_CLEAR;
    if (c <= 2) return WX_PARTLY;
    if (c == 3) return WX_CLOUDY;
    if (c == 45 || c == 48) return WX_FOG;
    if ((c >= 71 && c <= 77) || c == 85 || c == 86) return WX_SNOW;
    if (c >= 95) return WX_STORM;
    return WX_RAIN;    // llovizna (51-57), lluvia (61-67), chubascos (80-82)
}

void weather_geo_url(char *out, size_t size, const char *city, const char *lang)
{
    char enc[96];
    size_t j = 0;
    for (size_t i = 0; city[i] && j + 4 < sizeof(enc); i++) {
        const unsigned char ch = (unsigned char)city[i];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '.')
            enc[j++] = (char)ch;
        else j += (size_t)snprintf(enc + j, sizeof(enc) - j, "%%%02X", ch);
    }
    enc[j] = 0;
    snprintf(out, size, "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=%s&format=json",
             enc, lang);
}

bool weather_parse_geo(weather_t *w, const char *json, size_t len)
{
    cJSON *root = cJSON_ParseWithLength(json, len);
    if (!root) return false;
    const cJSON *r = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(root, "results"), 0);
    const cJSON *lat = cJSON_GetObjectItemCaseSensitive(r, "latitude");
    const cJSON *lon = cJSON_GetObjectItemCaseSensitive(r, "longitude");
    const cJSON *name = cJSON_GetObjectItemCaseSensitive(r, "name");
    const bool ok = cJSON_IsNumber(lat) && cJSON_IsNumber(lon);
    if (ok) {
        w->lat = lat->valuedouble;
        w->lon = lon->valuedouble;
        snprintf(w->place, sizeof(w->place), "%s", cJSON_IsString(name) ? name->valuestring : "");
    }
    cJSON_Delete(root);
    return ok;
}

void weather_forecast_url(char *out, size_t size, const weather_t *w)
{
    snprintf(out, size,
             "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
             "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m"
             "&daily=weather_code,temperature_2m_max,temperature_2m_min"
             "&timezone=auto&forecast_days=%d",
             w->lat, w->lon, WX_DAYS);
}

// Dia de la semana de "AAAA-MM-DD" (0 = lunes), por la congruencia de Zeller.
static int weekday(const char *iso)
{
    int y, m, d;
    if (sscanf(iso, "%d-%d-%d", &y, &m, &d) != 3) return 0;
    if (m < 3) { m += 12; y--; }
    const int h = (d + 13 * (m + 1) / 5 + y + y / 4 - y / 100 + y / 400) % 7;   // 0 = sabado
    return (h + 5) % 7;
}

static double numat(const cJSON *arr, int i)
{
    const cJSON *v = cJSON_GetArrayItem(arr, i);
    return cJSON_IsNumber(v) ? v->valuedouble : 0;
}

bool weather_parse_forecast(weather_t *w, const char *json, size_t len)
{
    cJSON *root = cJSON_ParseWithLength(json, len);
    if (!root) return false;
    const cJSON *cur = cJSON_GetObjectItemCaseSensitive(root, "current");
    const cJSON *daily = cJSON_GetObjectItemCaseSensitive(root, "daily");
    const cJSON *t = cJSON_GetObjectItemCaseSensitive(cur, "temperature_2m");
    if (!cJSON_IsNumber(t) || !cJSON_IsObject(daily)) { cJSON_Delete(root); return false; }
    w->temp = (int)lround(t->valuedouble);
    const cJSON *v = cJSON_GetObjectItemCaseSensitive(cur, "relative_humidity_2m");
    w->humidity = cJSON_IsNumber(v) ? (int)lround(v->valuedouble) : 0;
    v = cJSON_GetObjectItemCaseSensitive(cur, "wind_speed_10m");
    w->wind_kmh = cJSON_IsNumber(v) ? (int)lround(v->valuedouble) : 0;
    v = cJSON_GetObjectItemCaseSensitive(cur, "weather_code");
    w->kind = weather_kind_from_wmo(cJSON_IsNumber(v) ? v->valueint : 0);

    const cJSON *times = cJSON_GetObjectItemCaseSensitive(daily, "time");
    const cJSON *codes = cJSON_GetObjectItemCaseSensitive(daily, "weather_code");
    const cJSON *tmax = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_max");
    const cJSON *tmin = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_min");
    for (int i = 0; i < WX_DAYS; i++) {
        const cJSON *ts = cJSON_GetArrayItem(times, i);
        w->day[i].weekday = cJSON_IsString(ts) ? weekday(ts->valuestring) : 0;
        w->day[i].kind = weather_kind_from_wmo((int)numat(codes, i));
        w->day[i].tmax = (int)lround(numat(tmax, i));
        w->day[i].tmin = (int)lround(numat(tmin, i));
    }
    w->valid = true;
    cJSON_Delete(root);
    return true;
}
