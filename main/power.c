// Lectura de la bateria con el AXP2101 de la Waveshare ESP32-S3-Touch-LCD-4B.
// Registros segun XPowersLib (MIT), la que usan los ejemplos de Waveshare.
#include "power.h"
#include <string.h>
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "bsp/esp-bsp.h"

static const char *TAG = "energia";
#define AXP_ADDR 0x34
#define REG_STATUS1 0x00        // bit5 VBUS bueno, bit3 bateria conectada
#define REG_STATUS2 0x01        // bits 6:5 = 01 cargando
#define REG_GAUGE_CTRL 0x18     // bit3 indicador de carga
#define REG_ADC_CTRL 0x30       // bit0 tension de la bateria
#define REG_VBAT_H 0x34
#define REG_BAT_DET 0x68        // bit0 deteccion de bateria
#define REG_BAT_PCT 0xA4
#define REG_INTEN2 0x41         // bit3 pulsacion corta del boton PWR
#define REG_INTSTS2 0x49        // idem, estado: se borra escribiendo un 1
#define PKEY_SHORT (1 << 3)

static i2c_master_dev_handle_t s_dev;

static bool rd(uint8_t reg, uint8_t *v, size_t n)
{
    return i2c_master_transmit_receive(s_dev, &reg, 1, v, n, 50) == ESP_OK;
}

static bool set_bit(uint8_t reg, int bit)
{
    uint8_t v;
    if (!rd(reg, &v, 1)) return false;
    if (v & (1 << bit)) return true;
    const uint8_t w[2] = {reg, (uint8_t)(v | (1 << bit))};
    return i2c_master_transmit(s_dev, w, 2, 50) == ESP_OK;
}

bool power_start(void)
{
    i2c_master_bus_handle_t bus = bsp_i2c_get_handle();
    if (!bus || i2c_master_probe(bus, AXP_ADDR, 50) != ESP_OK) {
        ESP_LOGW(TAG, "no encuentro el AXP2101");
        return false;
    }
    const i2c_device_config_t dc = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = AXP_ADDR, .scl_speed_hz = 400000};
    if (i2c_master_bus_add_device(bus, &dc, &s_dev) != ESP_OK) return false;
    const bool ok = set_bit(REG_BAT_DET, 0) && set_bit(REG_ADC_CTRL, 0) && set_bit(REG_GAUGE_CTRL, 3)
                    && set_bit(REG_INTEN2, 3);
    power_key_pressed();   // olvida pulsaciones de antes de arrancar
    ESP_LOGI(TAG, "AXP2101 %s", ok ? "listo" : "sin configurar");
    return ok;
}

void power_read(power_t *p)
{
    *p = (power_t){.pct = -1};
    uint8_t st[2], v[2], pct;
    if (!s_dev || !rd(REG_STATUS1, st, 2)) return;
    p->ok = true;
    p->usb = st[0] & (1 << 5);
    p->battery = st[0] & (1 << 3);
    p->charging = ((st[1] >> 5) & 3) == 1;
    if (!p->battery) return;
    if (rd(REG_VBAT_H, v, 2)) p->mv = ((v[0] & 0x1F) << 8) | v[1];
    if (rd(REG_BAT_PCT, &pct, 1) && pct <= 100) p->pct = pct;
}

bool power_key_pressed(void)
{
    uint8_t st;
    if (!s_dev || !rd(REG_INTSTS2, &st, 1) || !(st & PKEY_SHORT)) return false;
    const uint8_t w[2] = {REG_INTSTS2, PKEY_SHORT};
    i2c_master_transmit(s_dev, w, 2, 50);
    return true;
}

void power_debug(void)
{
    static const uint8_t R[] = {0x00, 0x01, 0x18, 0x30, 0x34, 0x35, 0x41, 0x49, 0x68, 0xA4};
    static uint8_t last[sizeof(R)];
    static bool have;
    uint8_t v[sizeof(R)];
    if (!s_dev) return;
    for (size_t i = 0; i < sizeof(R); i++) if (!rd(R[i], &v[i], 1)) return;
    // La tension cambia de continuo: solo cuenta si se mueve mas de ~50 mV.
    const int mv = ((v[4] & 0x1F) << 8) | v[5], lmv = ((last[4] & 0x1F) << 8) | last[5];
    bool changed = !have;
    for (size_t i = 0; i < sizeof(R); i++) if (i != 4 && i != 5 && v[i] != last[i]) changed = true;
    if (mv - lmv > 50 || lmv - mv > 50) changed = true;
    if (!changed) return;
    memcpy(last, v, sizeof(v));
    have = true;
    ESP_LOGI(TAG, "AXP 00=%02X 01=%02X 18=%02X 30=%02X 41=%02X 49=%02X 68=%02X A4=%u%% bat=%d mV",
             v[0], v[1], v[2], v[3], v[6], v[7], v[8], v[9], mv);
}
