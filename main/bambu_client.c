#include "bambu_client.h"
#include "bambu.h"
#include "net.h"
#include <stdio.h>
#include <string.h>
#include "mqtt_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "bambu";

// Los informes completos de las X1/H2 rondan los 40 KB: se reciben enteros.
#define RX_BUF (64 * 1024)
#define PUSHALL_EVERY_S 300      // OpenBambuAPI: no pedir pushall a una P1P mas a menudo

static esp_mqtt_client_handle_t s_cli;
static SemaphoreHandle_t s_mx;
static printer_state_t s_state = {.state = PRN_OFFLINE};
static char s_ip[40], s_serial[24], s_code[16];
static char s_topic_req[64];
static bool s_connected;
static int64_t s_last_pushall;
static char *s_acc;              // mensaje troceado (PSRAM)
static size_t s_acc_len;

static void lock(void) { xSemaphoreTake(s_mx, portMAX_DELAY); }
static void unlock(void) { xSemaphoreGive(s_mx); }

static void pushall(void)
{
    esp_mqtt_client_publish(s_cli, s_topic_req, BAMBU_PUSHALL, 0, 0, 0);
    s_last_pushall = esp_timer_get_time();
}

// Depuracion: vuelca por serie el primer informe completo (para ver los campos
// de cada modelo). Lleva el numero de serie: no guardarlo en el repo.
#ifndef PRINTDESK_DUMP_JSON
#define PRINTDESK_DUMP_JSON 0
#endif

static void handle_json(const char *data, size_t len)
{
#if PRINTDESK_DUMP_JSON
    static int dumped;
    if (dumped < 2 && len > 3000) {
        dumped++;
        printf("\n<<<BAMBU_JSON %u\n", (unsigned)len);
        fwrite(data, 1, len, stdout);
        printf("\n>>>BAMBU_JSON\n");
        fflush(stdout);
    }
#endif
    lock();
    bambu_apply_report(&s_state, data, len);
    unlock();
}

static void on_mqtt(void *arg, esp_event_base_t base, int32_t id, void *ev_data)
{
    esp_mqtt_event_handle_t e = ev_data;
    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED: {
        char topic[64];
        snprintf(topic, sizeof(topic), "device/%s/report", s_serial);
        esp_mqtt_client_subscribe(s_cli, topic, 0);
        ESP_LOGI(TAG, "conectado a la impresora");
        s_connected = true;
        pushall();
        break;
    }
    case MQTT_EVENT_DISCONNECTED:
        if (s_connected) ESP_LOGW(TAG, "desconectado de la impresora");
        s_connected = false;
        lock(); s_state.state = PRN_OFFLINE; unlock();
        break;
    case MQTT_EVENT_DATA:
        if (e->total_data_len == e->data_len) {          // mensaje entero
            handle_json(e->data, e->data_len);
        } else {                                         // trozos: se juntan en PSRAM
            if (e->current_data_offset == 0) {
                free(s_acc);
                s_acc = heap_caps_malloc(e->total_data_len, MALLOC_CAP_SPIRAM);
                s_acc_len = 0;
            }
            if (s_acc && s_acc_len + e->data_len <= (size_t)e->total_data_len) {
                memcpy(s_acc + s_acc_len, e->data, e->data_len);
                s_acc_len += e->data_len;
                if (s_acc_len == (size_t)e->total_data_len) {
                    handle_json(s_acc, s_acc_len);
                    free(s_acc); s_acc = NULL;
                }
            }
        }
        break;
    case MQTT_EVENT_ERROR:
        if (e->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED)
            ESP_LOGE(TAG, "la impresora rechaza la conexion (codigo %d): revisa el codigo de acceso "
                          "o activa el modo LAN/desarrollador", e->error_handle->connect_return_code);
        else
            ESP_LOGE(TAG, "error MQTT tipo %d, esp-tls 0x%x, errno %d", e->error_handle->error_type,
                     e->error_handle->esp_tls_last_esp_err, e->error_handle->esp_transport_sock_errno);
        break;
    default:
        break;
    }
}

static void stop(void)
{
    if (!s_cli) return;
    esp_mqtt_client_destroy(s_cli);
    s_cli = NULL;
    s_connected = false;
    lock(); s_state.state = PRN_OFFLINE; unlock();
}

static void start(void)
{
    char uri[64];
    snprintf(uri, sizeof(uri), "mqtts://%s:8883", s_ip);
    snprintf(s_topic_req, sizeof(s_topic_req), "device/%s/request", s_serial);
    const esp_mqtt_client_config_t cfg = {
        .broker.address.uri = uri,
        // El certificado de la impresora lo firma la CA de Bambu y su CN es el
        // numero de serie. De momento no se comprueba (como BambuHelper en LAN).
        // TODO: incrustar la CA de Bambu y verificar CN = serie.
        .broker.verification.skip_cert_common_name_check = true,
        .credentials.username = "bblp",
        .credentials.authentication.password = s_code,
        .buffer.size = RX_BUF,
        .buffer.out_size = 1024,
        .network.reconnect_timeout_ms = 10000,
        .network.timeout_ms = 10000,
        .session.keepalive = 30,
    };
    s_cli = esp_mqtt_client_init(&cfg);
    esp_mqtt_client_register_event(s_cli, ESP_EVENT_ANY_ID, on_mqtt, NULL);
    esp_mqtt_client_start(s_cli);
    ESP_LOGI(TAG, "conectando con la impresora en %s", s_ip);   // sin codigo ni serie en el log
}

void bambu_tick(const settings_t *s)
{
    if (!s_mx) s_mx = xSemaphoreCreateMutex();
    const bool changed = strcmp(s_ip, s->printer_ip) || strcmp(s_serial, s->serial) || strcmp(s_code, s->access_code);
    if (changed) {
        stop();
        strncpy(s_ip, s->printer_ip, sizeof(s_ip) - 1);
        strncpy(s_serial, s->serial, sizeof(s_serial) - 1);
        strncpy(s_code, s->access_code, sizeof(s_code) - 1);
        lock();
        memset(&s_state, 0, sizeof(s_state));
        s_state.state = PRN_OFFLINE;
        strncpy(s_state.model, bambu_model_from_serial(s_serial), sizeof(s_state.model) - 1);
        unlock();
    }
    const bool ready = s_ip[0] && s_serial[0] && s_code[0] && net_has_ip();
    if (ready && !s_cli) start();
    if (s_connected && esp_timer_get_time() - s_last_pushall > (int64_t)PUSHALL_EVERY_S * 1000000) pushall();
}

void bambu_get_state(printer_state_t *out)
{
    if (!s_mx) { memset(out, 0, sizeof(*out)); out->state = PRN_OFFLINE; return; }
    lock(); *out = s_state; unlock();
}
