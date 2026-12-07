#include "net.h"
#include <string.h>
#include <time.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_log.h"

static const char *TAG = "net";
static char s_ssid[33], s_pass[65];
static volatile bool s_ip;
static bool s_started;

// TODO: zona horaria segun la ciudad de Ajustes. De momento, la peninsular.
#define TZ_SPAIN "CET-1CEST,M3.5.0,M10.5.0/3"

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        if (s_ssid[0]) esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        s_ip = false;
        const wifi_event_sta_disconnected_t *d = data;
        ESP_LOGW(TAG, "desconectado (motivo %d), reintento", d->reason);
        if (s_ssid[0]) esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *e = data;
        ESP_LOGI(TAG, "IP " IPSTR, IP2STR(&e->ip_info.ip));
        s_ip = true;
    }
}

static void set_config(void)
{
    wifi_config_t wc = {0};
    strncpy((char *)wc.sta.ssid, s_ssid, sizeof(wc.sta.ssid));
    strncpy((char *)wc.sta.password, s_pass, sizeof(wc.sta.password));
    wc.sta.threshold.authmode = s_pass[0] ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN;
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
}

void net_start(const settings_t *s)
{
    strncpy(s_ssid, s->ssid, sizeof(s_ssid) - 1);
    strncpy(s_pass, s->wifi_pass, sizeof(s_pass) - 1);
    setenv("TZ", TZ_SPAIN, 1);
    tzset();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));   // la clave ya vive en nuestros ajustes
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    set_config();
    ESP_ERROR_CHECK(esp_wifi_start());
    s_started = true;

    esp_sntp_config_t sc = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    esp_netif_sntp_init(&sc);
    if (!s_ssid[0]) ESP_LOGI(TAG, "sin red configurada: ponla en Ajustes > Red");
}

void net_apply(const settings_t *s)
{
    if (!s_started) return;
    if (!strcmp(s_ssid, s->ssid) && !strcmp(s_pass, s->wifi_pass)) return;
    strncpy(s_ssid, s->ssid, sizeof(s_ssid) - 1); s_ssid[sizeof(s_ssid) - 1] = 0;
    strncpy(s_pass, s->wifi_pass, sizeof(s_pass) - 1); s_pass[sizeof(s_pass) - 1] = 0;
    ESP_LOGI(TAG, "red cambiada, reconectando");
    esp_wifi_disconnect();
    set_config();
    if (s_ssid[0]) esp_wifi_connect();
}

bool net_has_ip(void) { return s_ip; }

bool net_time_ok(void)
{
    return time(NULL) > 1767225600;   // posterior a 1-ene-2026: el SNTP ya respondio
}
