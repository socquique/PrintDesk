// Ajustes en NVS: un solo blob con version. Los secretos no salen nunca al log.
#include "settings.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>
#include <stddef.h>

#define NS "printdesk"
#define KEY "settings"
#define VERSION 1
static const char *TAG = "settings";

typedef struct { uint8_t version; settings_t s; } blob_t;

void settings_load(settings_t *s)
{
    settings_defaults(s);
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) { ESP_LOGI(TAG, "sin ajustes guardados"); return; }
    blob_t b;
    size_t len = sizeof(b);
    const size_t head = offsetof(blob_t, s);
    // Un blob mas corto es de una version anterior con menos campos (se anaden
    // siempre al final): se copia lo que hay y el resto queda de fabrica.
    if (nvs_get_blob(h, KEY, &b, &len) == ESP_OK && len > head && len <= sizeof(b) && b.version == VERSION) {
        memcpy(s, &b.s, len - head);
        ESP_LOGI(TAG, "ajustes cargados (tema %d, idioma %d)", s->theme, s->lang);
    } else {
        ESP_LOGW(TAG, "ajustes de otra version: se usan los de fabrica");
    }
    nvs_close(h);
}

void settings_save(const settings_t *s)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    blob_t b = {.version = VERSION, .s = *s};
    esp_err_t err = nvs_set_blob(h, KEY, &b, sizeof(b));
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    ESP_LOGI(TAG, "ajustes guardados: %s", esp_err_to_name(err));
}
