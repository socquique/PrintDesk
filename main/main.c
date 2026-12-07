// PrintDesk en la Waveshare ESP32-S3-Touch-LCD-4B: la misma interfaz que el
// simulador, con WiFi, hora por SNTP y el estado real de la impresora Bambu por
// MQTT local.
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"
#include "bsp/esp-bsp.h"
#include "ui.h"
#include "settings.h"
#include "net.h"
#include "bambu_client.h"
#include "weather_client.h"
#include <time.h>

static const char *TAG = "printdesk";

// Ajustes vigentes para la tarea principal (la UI los cambia desde la tarea de LVGL;
// bambu_tick los lee una vez por segundo y reconecta si cambian).
static settings_t s_cur;

static void on_settings(const settings_t *s)
{
    // Se llama desde la tarea de LVGL (evento de la UI): NVS escribe en ~ms.
    settings_save(s);
    if (s->brightness != s_cur.brightness) bsp_display_brightness_set(s->brightness);
    s_cur = *s;
    net_apply(s);
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    settings_t set;
    settings_load(&set);
    s_cur = set;

    // La tarea de LVGL rehace toda la interfaz al cambiar tema o idioma (y guarda
    // en NVS desde los eventos): con los 7 KB por defecto se desbordaba.
    bsp_display_cfg_t dcfg = {.lvgl_port_cfg = ESP_LVGL_PORT_INIT_CONFIG()};
    dcfg.lvgl_port_cfg.task_stack = 16 * 1024;
    lv_display_t *disp = bsp_display_start_with_config(&dcfg);
    if (!disp) { ESP_LOGE(TAG, "no arranca la pantalla"); return; }
    bsp_display_brightness_set(set.brightness ? set.brightness : 75);

    bsp_display_lock(0);
    ui_init(&set, on_settings);
    bsp_display_unlock();
    ESP_LOGI(TAG, "interfaz lista. RAM interna libre %u, PSRAM libre %u",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    // La red despues de la pantalla y sus buffers (TLS necesita RAM interna).
    net_start(&set);

    printer_state_t p;
    for (;;) {
        bambu_tick(&s_cur);
        bambu_get_state(&p);
        weather_client_tick(&s_cur);
        int hh = -1, mm = -1;
        if (net_time_ok()) {
            time_t now = time(NULL);
            struct tm tm;
            localtime_r(&now, &tm);
            hh = tm.tm_hour; mm = tm.tm_min;
        }
        if (bsp_display_lock(100)) {
            ui_update(&p, hh, mm);
            bsp_display_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
