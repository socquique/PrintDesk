// Actualizacion del firmware por WiFi (Ajustes > Red): lee el manifest.json del
// instalador web en GitHub Pages, y si trae una version mas nueva descarga por
// HTTPS la imagen solo de app (campo "ota") al hueco OTA libre y reinicia.
// Rollback: el arranque nuevo queda «a prueba» hasta que conecta a la WiFi; si
// se reinicia antes (cuelgue, panico), el gestor de arranque vuelve al anterior.
#include "ota_client.h"
#include "net.h"
#include "ui.h"
#include "version.h"
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_ota_ops.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "bsp/esp-bsp.h"

static const char *TAG = "ota";

#ifndef PRINTDESK_OTA_BASE
#define PRINTDESK_OTA_BASE "https://socquique.github.io/PrintDesk/firmware/"
#endif
#define FIRST_CHECK_S (2 * 60)        // primera comprobacion sola: 2 min tras tener red
#define DAILY_S (24 * 3600)

static TaskHandle_t s_task;
static volatile upd_action_t s_req;
static volatile bool s_has_req;
static char s_new_ver[24], s_ota_file[64];
static upd_state_t s_state = UPD_IDLE;

static void show(upd_state_t st, int pct)
{
    s_state = st;
    if (bsp_display_lock(500)) {
        ui_set_update_status(st, s_new_ver[0] ? s_new_ver : NULL, pct);
        bsp_display_unlock();
    }
}

// Desde la tarea de LVGL (boton): solo avisa a la tarea de OTA.
static void on_ui(upd_action_t a)
{
    if (s_state == UPD_CHECKING || s_state == UPD_DOWNLOADING || s_state == UPD_RESTARTING) return;
    s_req = a;
    s_has_req = true;
    if (s_task) xTaskNotifyGive(s_task);
}

static esp_err_t on_http(esp_http_client_event_t *e)
{
    char *buf = e->user_data;
    if (e->event_id == HTTP_EVENT_ON_DATA) {
        const size_t len = strlen(buf);
        if (len + e->data_len < 2048) {
            memcpy(buf + len, e->data, e->data_len);
            buf[len + e->data_len] = 0;
        }
    }
    return ESP_OK;
}

// true si la consulta salio bien (haya o no version nueva).
static bool check(bool *newer)
{
    static char body[2048];
    body[0] = 0;
    esp_http_client_config_t c = {
        .url = PRINTDESK_OTA_BASE "manifest.json",
        .event_handler = on_http,
        .user_data = body,
        .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t h = esp_http_client_init(&c);
    const esp_err_t err = esp_http_client_perform(h);
    const int status = esp_http_client_get_status_code(h);
    esp_http_client_cleanup(h);
    if (err != ESP_OK || status != 200) {
        ESP_LOGW(TAG, "manifest: %s, HTTP %d", esp_err_to_name(err), status);
        return false;
    }
    char ver[24], file[64];
    if (!version_parse_manifest(body, ver, sizeof(ver), file, sizeof(file))) {
        ESP_LOGW(TAG, "manifest sin version");
        return false;
    }
    const char *cur = esp_app_get_description()->version;
    *newer = version_cmp(ver, cur) > 0;
    if (*newer && !file[0]) {     // publicada sin imagen OTA: solo por USB o el instalador web
        ESP_LOGW(TAG, "la %s no trae imagen OTA", ver);
        return false;
    }
    ESP_LOGI(TAG, "instalada %s, publicada %s%s", cur, ver, *newer ? ": hay nueva" : "");
    if (*newer) {
        snprintf(s_new_ver, sizeof(s_new_ver), "%s", ver);
        snprintf(s_ota_file, sizeof(s_ota_file), "%s", file);
    }
    return true;
}

static void install(void)
{
    char url[160];
    snprintf(url, sizeof(url), PRINTDESK_OTA_BASE "%s", s_ota_file);
    ESP_LOGI(TAG, "descargando %s", url);
    show(UPD_DOWNLOADING, 0);
    esp_http_client_config_t hc = {
        .url = url,
        .timeout_ms = 15000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .keep_alive_enable = true,
        .buffer_size = 4096,
    };
    esp_https_ota_config_t oc = {.http_config = &hc};
    esp_https_ota_handle_t h = NULL;
    esp_err_t err = esp_https_ota_begin(&oc, &h);
    if (err != ESP_OK) goto fail;

    esp_app_desc_t desc;
    err = esp_https_ota_get_img_desc(h, &desc);
    if (err != ESP_OK) goto fail_abort;
    if (strcmp(desc.project_name, esp_app_get_description()->project_name)) {
        ESP_LOGE(TAG, "la imagen es de otro proyecto (%s)", desc.project_name);
        err = ESP_ERR_INVALID_VERSION;
        goto fail_abort;
    }
    const int size = esp_https_ota_get_image_size(h);
    int last = -1;
    while ((err = esp_https_ota_perform(h)) == ESP_ERR_HTTPS_OTA_IN_PROGRESS) {
        const int pct = size > 0 ? (int)(100LL * esp_https_ota_get_image_len_read(h) / size) : 0;
        if (pct / 5 != last / 5) { last = pct; show(UPD_DOWNLOADING, pct); }
    }
    if (err != ESP_OK || !esp_https_ota_is_complete_data_received(h)) goto fail_abort;
    err = esp_https_ota_finish(h);   // comprueba la imagen y la marca para el proximo arranque
    if (err != ESP_OK) goto fail;
    ESP_LOGI(TAG, "%s instalada, reiniciando", desc.version);
    show(UPD_RESTARTING, 100);
    vTaskDelay(pdMS_TO_TICKS(1500));
    esp_restart();

fail_abort:
    esp_https_ota_abort(h);
fail:
    ESP_LOGE(TAG, "actualizacion fallida: %s", esp_err_to_name(err));
    show(UPD_ERROR, 0);
}

// El firmware nuevo se da por bueno al conectar a la WiFi (o enseguida si no
// hay red configurada: no hay con que probarlo).
static void confirm_if_pending(const settings_t *s)
{
    static bool done;
    if (done) return;
    esp_ota_img_states_t st;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) != ESP_OK
        || st != ESP_OTA_IMG_PENDING_VERIFY) { done = true; return; }
    if (!net_has_ip() && s->ssid[0]) return;
    esp_ota_mark_app_valid_cancel_rollback();
    ESP_LOGI(TAG, "firmware nuevo confirmado");
    done = true;
}

static void task(void *arg)
{
    const settings_t *s = arg;
    int64_t next_auto = -1;          // -1: esperando a tener red
    for (;;) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(30 * 1000));
        confirm_if_pending(s);
        const int64_t now = esp_timer_get_time() / 1000000;
        if (next_auto < 0 && net_has_ip()) next_auto = now + FIRST_CHECK_S;

        if (s_has_req) {
            s_has_req = false;
            if (!net_has_ip()) { show(UPD_NO_NET, 0); continue; }
            if (s_req == UPD_ACT_INSTALL && s_ota_file[0]) { install(); continue; }
            show(UPD_CHECKING, 0);
            bool newer = false;
            if (!check(&newer)) show(UPD_ERROR, 0);
            else show(newer ? UPD_AVAILABLE : UPD_LATEST, 0);
            next_auto = now + DAILY_S;
        } else if (next_auto >= 0 && now >= next_auto && net_has_ip()) {
            // Comprobacion diaria en silencio: solo se ve si hay version nueva.
            bool newer = false;
            if (check(&newer) && newer && s_state != UPD_AVAILABLE) show(UPD_AVAILABLE, 0);
            next_auto = now + DAILY_S;
        }
    }
}

void ota_client_start(const settings_t *live)
{
    if (bsp_display_lock(0)) {
        ui_set_update_handler(esp_app_get_description()->version, on_ui);
        bsp_display_unlock();
    }
    // TLS necesita la pila en RAM interna
    xTaskCreate(task, "ota", 8192, (void *)live, 3, &s_task);
}
