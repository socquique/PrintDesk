// PrintDesk en la Waveshare ESP32-S3-Touch-LCD-4B.
// Hito actual: la misma interfaz que el simulador, con datos de prueba de la
// impresora. Siguiente: WiFi, hora por SNTP y MQTT local de Bambu.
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

static const char *TAG = "printdesk";

static void on_settings(const settings_t *s)
{
    // Se llama desde la tarea de LVGL (evento de la UI): NVS escribe en ~ms.
    settings_save(s);
}

// Trabajo de impresion de prueba que avanza con el tiempo (igual que el simulador).
static void synth(printer_state_t *p, long t)
{
    memset(p, 0, sizeof(*p));
    p->state = PRN_RUNNING;
    strcpy(p->name, "Benchy_0.2mm.3mf");
    strcpy(p->model, "X1C");
    p->percent = 42 + (int)((t / 20) % 58);
    p->total_layers = 214;
    p->layer = p->total_layers * p->percent / 100;
    p->remaining_min = (100 - p->percent) * 172 / 100;
    p->nozzle = 220; p->nozzle_target = 220; p->bed = 60; p->bed_target = 60;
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

    lv_display_t *disp = bsp_display_start();
    if (!disp) { ESP_LOGE(TAG, "no arranca la pantalla"); return; }
    bsp_display_brightness_set(80);

    bsp_display_lock(0);
    ui_init(&set, on_settings);
    bsp_display_unlock();
    ESP_LOGI(TAG, "interfaz lista. RAM interna libre %u, PSRAM libre %u",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    printer_state_t p;
    for (;;) {
        const long t = (long)(esp_timer_get_time() / 1000000);
        synth(&p, t);
        if (bsp_display_lock(100)) {
            ui_update(&p, 10 + (int)(t / 3600) % 14, (42 + (int)(t / 60)) % 60);
            bsp_display_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
