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
#include "ota_client.h"
#include "power.h"
#include "driver/ledc.h"
#include <time.h>

static const char *TAG = "printdesk";

// Ajustes vigentes para la tarea principal (la UI los cambia desde la tarea de LVGL;
// bambu_tick los lee una vez por segundo y reconecta si cambian).
static settings_t s_cur;

static volatile bool s_asleep;

// Boton PWR (pulsacion corta): apaga la pantalla y la vuelve a encender. Lo
// demas sigue (WiFi, impresora, pomodoro). La larga la atiende el AXP2101 solo.
static void key_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(100));
        static int n;
        if (++n % 20 == 0) power_debug();   // cada 2 s, solo si algo cambia
        if (!power_key_pressed()) continue;
        s_asleep = !s_asleep;
        ESP_LOGI(TAG, "pantalla %s", s_asleep ? "en suspension" : "despierta");
        if (bsp_display_lock(500)) { ui_set_asleep(s_asleep); bsp_display_unlock(); }
        if (s_asleep) {
            // La luz va invertida: nivel alto fijo = apagada. El BSP con 0 % deja
            // 1023/1024 (un pulso por ciclo); aqui el 100 % del ciclo.
            ledc_set_duty(LEDC_LOW_SPEED_MODE, CONFIG_BSP_DISPLAY_BRIGHTNESS_LEDC_CH, 1024);
            ledc_update_duty(LEDC_LOW_SPEED_MODE, CONFIG_BSP_DISPLAY_BRIGHTNESS_LEDC_CH);
        } else {
            bsp_display_brightness_set(s_cur.brightness ? s_cur.brightness : 75);
        }
    }
}

static void on_settings(const settings_t *s)
{
    // Se llama desde la tarea de LVGL (evento de la UI): NVS escribe en ~ms.
    settings_save(s);
    if (s->brightness != s_cur.brightness && !s_asleep) bsp_display_brightness_set(s->brightness);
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

    const bool pmu = power_start();   // el I2C ya lo ha abierto la pantalla
    // Primero la manzana con la barra, y luz solo cuando ya esta pintada (antes
    // se encendia con la pantalla en negro mientras se construian las apps).
    bsp_display_lock(0);
    ui_splash(&set);
    lv_refr_now(NULL);
    bsp_display_unlock();
    bsp_display_brightness_set(set.brightness ? set.brightness : 75);
    bsp_display_lock(0);
    ui_init(&set, on_settings);
    bsp_display_unlock();
    ESP_LOGI(TAG, "interfaz lista. RAM interna libre %u, PSRAM libre %u",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    // La red despues de la pantalla y sus buffers (TLS necesita RAM interna).
    net_start(&set);
    ota_client_start(&s_cur);
    if (pmu) xTaskCreate(key_task, "boton", 3072, NULL, 4, NULL);

    printer_state_t p;
    int batt_shown = -2;
    bool chg_shown = false;
    for (int tick = 0;; tick++) {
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
        // Bateria cada 10 s (y al arrancar)
        int batt = -1;
        bool chg = false;
        if (pmu && tick % 10 == 0) {
            power_t pw;
            power_read(&pw);
            // Con USB el AXP2101 da «bateria conectada» aunque se quite (probado):
            // solo hay porcentaje fiable sin USB, o con USB mientras carga.
            chg = pw.usb;
            batt = !pw.battery ? -1 : !pw.usb || pw.charging ? pw.pct : -1;
            if (tick % 600 == 0) ESP_LOGI(TAG, "bateria: %s %d%% %d mV%s%s", pw.battery ? "si" : "no",
                                          pw.pct, pw.mv, pw.charging ? ", cargando" : "", pw.usb ? ", USB" : "");
        } else {
            batt = batt_shown; chg = chg_shown;
        }
        if (bsp_display_lock(100)) {
            if (batt != batt_shown || chg != chg_shown) { ui_set_battery(batt, chg); batt_shown = batt; chg_shown = chg; }
            ui_update(&p, hh, mm);
            bsp_display_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
