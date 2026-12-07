#include "weather.h"
#include "cJSON.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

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
    char enc[96], cc[3] = "";
    size_t clen = strlen(city);
    const char *comma = strrchr(city, ',');
    if (comma) {                                   // «Ciudad, CC»
        const char *c = comma + 1;
        while (*c == ' ') c++;
        if (strlen(c) == 2 && isalpha((unsigned char)c[0]) && isalpha((unsigned char)c[1])) {
            cc[0] = (char)toupper((unsigned char)c[0]); cc[1] = (char)toupper((unsigned char)c[1]); cc[2] = 0;
            clen = (size_t)(comma - city);
            while (clen && city[clen - 1] == ' ') clen--;
        }
    }
    size_t j = 0;
    for (size_t i = 0; i < clen && city[i] && j + 4 < sizeof(enc); i++) {
        const unsigned char ch = (unsigned char)city[i];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '.')
            enc[j++] = (char)ch;
        else j += (size_t)snprintf(enc + j, sizeof(enc) - j, "%%%02X", ch);
    }
    enc[j] = 0;
    snprintf(out, size, "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=%s&format=json%s%s",
             enc, lang, cc[0] ? "&countryCode=" : "", cc);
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
        const cJSON *v = cJSON_GetObjectItemCaseSensitive(r, "country_code");
        snprintf(w->cc, sizeof(w->cc), "%s", cJSON_IsString(v) ? v->valuestring : "");
        v = cJSON_GetObjectItemCaseSensitive(r, "admin1");
        snprintf(w->admin1, sizeof(w->admin1), "%s", cJSON_IsString(v) ? v->valuestring : "");
        v = cJSON_GetObjectItemCaseSensitive(r, "admin2");
        snprintf(w->admin2, sizeof(w->admin2), "%s", cJSON_IsString(v) ? v->valuestring : "");
        w->aemet_code = aemet_code_for(w->cc, w->admin1, w->admin2, w->lat, w->lon);
    }
    cJSON_Delete(root);
    return ok;
}

void weather_forecast_url(char *out, size_t size, const weather_t *w)
{
    snprintf(out, size,
             "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f"
             "&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,"
             "wind_speed_10m,wind_gusts_10m,pressure_msl"
             "&hourly=temperature_2m,precipitation_probability,weather_code&forecast_hours=%d"
             "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum,"
             "precipitation_probability_max,wind_gusts_10m_max,uv_index_max,sunrise,sunset"
             "&timezone=auto&forecast_days=%d",
             w->lat, w->lon, WX_HOURS, WX_DAYS);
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

// "2026-12-07T08:12" -> minutos desde medianoche
static int hhmm(const cJSON *arr, int i)
{
    const cJSON *v = cJSON_GetArrayItem(arr, i);
    int h, m;
    if (!cJSON_IsString(v)) return -1;
    const char *t = strchr(v->valuestring, 'T');
    if (!t || sscanf(t + 1, "%d:%d", &h, &m) != 2) return -1;
    return h * 60 + m;
}

static void add_alert(weather_t *w, wx_alert_kind_t k, int day, int value, int level)
{
    if (w->nalerts < WX_MAX_ALERTS)
        w->alert[w->nalerts++] = (typeof(w->alert[0])){k, day, value, level};
}

// Umbrales orientativos (inspirados en los de AEMET para la costa mediterranea;
// no son avisos oficiales). Solo hoy y manana.
static void compute_alerts(weather_t *w)
{
    w->nalerts = 0;
    for (int d = 0; d < 2; d++) {
        const typeof(w->day[0]) *x = &w->day[d];
        if (x->kind == WX_STORM) add_alert(w, WXA_STORM, d, 0, 1);
        if (x->rain_mm >= 20) add_alert(w, WXA_RAIN, d, x->rain_mm, x->rain_mm >= 40 ? 2 : 1);
        if (x->gust >= 60) add_alert(w, WXA_WIND, d, x->gust, x->gust >= 80 ? 2 : 1);
        if (x->tmax >= 35) add_alert(w, WXA_HEAT, d, x->tmax, x->tmax >= 39 ? 2 : 1);
        if (x->tmin <= 0) add_alert(w, WXA_FROST, d, x->tmin, x->tmin <= -4 ? 2 : 1);
        if (x->kind == WX_SNOW) add_alert(w, WXA_SNOW, d, 0, 1);
        if (x->uv >= 8) add_alert(w, WXA_UV, d, x->uv, x->uv >= 11 ? 2 : 1);
    }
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
    v = cJSON_GetObjectItemCaseSensitive(cur, "apparent_temperature");
    w->feels = cJSON_IsNumber(v) ? (int)lround(v->valuedouble) : w->temp;
    v = cJSON_GetObjectItemCaseSensitive(cur, "wind_gusts_10m");
    w->gust_kmh = cJSON_IsNumber(v) ? (int)lround(v->valuedouble) : 0;
    v = cJSON_GetObjectItemCaseSensitive(cur, "pressure_msl");
    w->pressure = cJSON_IsNumber(v) ? (int)lround(v->valuedouble) : 0;

    const cJSON *hourly = cJSON_GetObjectItemCaseSensitive(root, "hourly");
    const cJSON *ht = cJSON_GetObjectItemCaseSensitive(hourly, "time");
    const cJSON *htemp = cJSON_GetObjectItemCaseSensitive(hourly, "temperature_2m");
    const cJSON *hprob = cJSON_GetObjectItemCaseSensitive(hourly, "precipitation_probability");
    const cJSON *hcode = cJSON_GetObjectItemCaseSensitive(hourly, "weather_code");
    for (int i = 0; i < WX_HOURS; i++) {
        const int m = hhmm(ht, i);
        w->hour[i].hour = m >= 0 ? m / 60 : -1;
        w->hour[i].temp = (int)lround(numat(htemp, i));
        w->hour[i].rain_prob = (int)lround(numat(hprob, i));
        w->hour[i].kind = weather_kind_from_wmo((int)numat(hcode, i));
    }

    const cJSON *times = cJSON_GetObjectItemCaseSensitive(daily, "time");
    const cJSON *codes = cJSON_GetObjectItemCaseSensitive(daily, "weather_code");
    const cJSON *tmax = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_max");
    const cJSON *tmin = cJSON_GetObjectItemCaseSensitive(daily, "temperature_2m_min");
    const cJSON *rsum = cJSON_GetObjectItemCaseSensitive(daily, "precipitation_sum");
    const cJSON *rprob = cJSON_GetObjectItemCaseSensitive(daily, "precipitation_probability_max");
    const cJSON *gmax = cJSON_GetObjectItemCaseSensitive(daily, "wind_gusts_10m_max");
    const cJSON *uv = cJSON_GetObjectItemCaseSensitive(daily, "uv_index_max");
    const cJSON *sr = cJSON_GetObjectItemCaseSensitive(daily, "sunrise");
    const cJSON *ss = cJSON_GetObjectItemCaseSensitive(daily, "sunset");
    for (int i = 0; i < WX_DAYS; i++) {
        w->day[i].rain_mm = (int)lround(numat(rsum, i));
        w->day[i].rain_prob = (int)lround(numat(rprob, i));
        w->day[i].gust = (int)lround(numat(gmax, i));
        w->day[i].uv = (int)lround(numat(uv, i));
        w->day[i].sunrise = hhmm(sr, i);
        w->day[i].sunset = hhmm(ss, i);
        const cJSON *ts = cJSON_GetArrayItem(times, i);
        w->day[i].weekday = cJSON_IsString(ts) ? weekday(ts->valuestring) : 0;
        w->day[i].kind = weather_kind_from_wmo((int)numat(codes, i));
        w->day[i].tmax = (int)lround(numat(tmax, i));
        w->day[i].tmin = (int)lround(numat(tmin, i));
    }
    compute_alerts(w);
    w->valid = true;
    cJSON_Delete(root);
    return true;
}
