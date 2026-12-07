#pragma once
#include <stdbool.h>
// Gestor de energia AXP2101 de la placa (I2C 0x34): bateria y carga. Solo lee;
// no toca las tensiones. Llamar despues de arrancar la pantalla (abre el I2C).
typedef struct {
    bool ok;            // hay AXP2101
    bool battery;       // bateria conectada
    bool charging;
    bool usb;           // alimentada por USB
    int pct;            // 0-100 (indicador de carga del AXP2101)
    int mv;             // tension de la bateria
} power_t;

bool power_start(void);
void power_read(power_t *p);
// Pulsacion corta del boton PWR desde la ultima llamada (y la borra).
bool power_key_pressed(void);
// Depuracion: registra en el log los registros del AXP2101 cuando cambian.
void power_debug(void);
