#include "weather_client.h"
#include "weather.h"
#include "net.h"
#include "ui.h"
#include <string.h>
#include <time.h>
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "bsp/esp-bsp.h"

static const char *TAG = "tiempo";
#define REFRESH_S (15 * 60)
#define RETRY_S 60

typedef struct { char *buf; size_t len, cap; } body_t;

static esp_err_t on_http(esp_http_client_event_t *e)
{
    body_t *b = e->user_data;
    if (e->event_id == HTTP_EVENT_ON_DATA && b->len + e->data_len < b->cap) {
        memcpy(b->buf + b->len, e->data, e->data_len);
        b->len += e->data_len;
        b->buf[b->len] = 0;
    }
    return ESP_OK;
}

static bool get(const char *url, body_t *b)
{
    b->len = 0;
    esp_http_client_config_t c = {
        .url = url,
        .event_handler = on_http,
        .user_data = b,
        .timeout_ms = 8000,
        .crt_bundle_attach = esp_crt_bundle_attach,   // Open-Meteo si se verifica
    };
    esp_http_client_handle_t h = esp_http_client_init(&c);
    esp_err_t err = esp_http_client_perform(h);
    const int status = esp_http_client_get_status_code(h);
    esp_http_client_cleanup(h);
    if (err != ESP_OK || status != 200) {
        ESP_LOGW(TAG, "peticion fallida: %s, HTTP %d", esp_err_to_name(err), status);
        return false;
    }
    return true;
}

static void show(const weather_t *w, wx_status_t st)
{
    if (bsp_display_lock(200)) { ui_set_weather(w, st); bsp_display_unlock(); }
}

void weather_client_tick(const settings_t *s)
{
    static char city[48], lang;
    static weather_t w;
    static bool geo_ok;
    static int64_t next_us;
    static wx_status_t shown = (wx_status_t)-1;
    static char buf[8 * 1024];
    body_t body = {.buf = buf, .cap = sizeof(buf)};

    if (strcmp(city, s->city) || lang != (char)s->lang) {     // ciudad o idioma nuevos
        strncpy(city, s->city, sizeof(city) - 1);
        lang = (char)s->lang;
        geo_ok = false;
        memset(&w, 0, sizeof(w));
        next_us = 0;
    }
    if (!city[0]) {
        if (shown != WXS_NO_CITY) { show(NULL, WXS_NO_CITY); shown = WXS_NO_CITY; }
        return;
    }
    if (!net_has_ip() || esp_timer_get_time() < next_us) return;
    if (!w.valid && shown != WXS_LOADING) { show(NULL, WXS_LOADING); shown = WXS_LOADING; }

    char url[640];   // la de la prevision ronda los 450 caracteres
    if (!geo_ok) {
        weather_geo_url(url, sizeof(url), city, lang ? "es" : "en");
        geo_ok = get(url, &body) && weather_parse_geo(&w, body.buf, body.len);
        if (!geo_ok) {
            ESP_LOGW(TAG, "no encuentro la ciudad");
            show(NULL, WXS_ERROR); shown = WXS_ERROR;
            next_us = esp_timer_get_time() + (int64_t)RETRY_S * 1000000;
            return;
        }
        ESP_LOGI(TAG, "ciudad: %s (%.2f, %.2f), avisos AEMET: %d", w.place, w.lat, w.lon, w.aemet_code);
    }
    weather_forecast_url(url, sizeof(url), &w);
    if (get(url, &body) && weather_parse_forecast(&w, body.buf, body.len)) {
        ESP_LOGI(TAG, "%d C, codigo %d", w.temp, w.kind);
        // Avisos oficiales de AEMET (solo Espana). Si fallan, se quedan los ultimos leidos.
        if (w.aemet_code) {
            aemet_url(url, sizeof(url), w.aemet_code);
            if (get(url, &body)) {
                time_t t = time(NULL);
                struct tm tm;
                localtime_r(&t, &tm);
                const long long now = (((tm.tm_year + 1900) * 100LL + tm.tm_mon + 1) * 100 + tm.tm_mday) * 10000
                                      + tm.tm_hour * 100 + tm.tm_min;
                w.nofficial = aemet_parse(body.buf, body.len, now, w.official, AEMET_MAX);
                w.official_ok = true;
                ESP_LOGI(TAG, "AEMET %d: %d avisos", w.aemet_code, w.nofficial);
            }
        }
        show(&w, WXS_OK); shown = WXS_OK;
        next_us = esp_timer_get_time() + (int64_t)REFRESH_S * 1000000;
    } else {
        if (!w.valid) { show(NULL, WXS_ERROR); shown = WXS_ERROR; }   // si ya habia datos, se conservan
        next_us = esp_timer_get_time() + (int64_t)RETRY_S * 1000000;
    }
}
