// Ajustes del usuario. C puro: el firmware los guarda en NVS y el simulador en
// un fichero de texto (sim/settings_sim.c). Los secretos (clave WiFi, codigo de
// acceso) solo viven aqui y en NVS: nunca en el repo ni en el log.
#pragma once
#include <stdint.h>

typedef struct {
    char ssid[33];
    char wifi_pass[65];
    char printer_ip[40];
    char serial[24];
    char access_code[16];
    char city[48];          // localidad para el tiempo
    uint8_t theme;          // theme_id_t
    uint8_t lang;           // lang_t
    uint8_t saver_min;      // salvapantallas: 1, 5 o 15 min
    // Anadidos en 0.2.0: siempre AL FINAL (NVS acepta el blob corto de 0.1.0)
    uint8_t brightness;     // % de la retroiluminacion: 25, 50, 75 o 100
    uint8_t autoplay_s;     // paginas de Impresora y Tiempo: 0 = no, 5, 10 o 20 s
} settings_t;

void settings_defaults(settings_t *s);
// Implementadas por la plataforma (firmware: NVS; simulador: fichero).
void settings_load(settings_t *s);
void settings_save(const settings_t *s);
