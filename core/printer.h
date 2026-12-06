// Estado de la impresora: lo rellena el cliente MQTT (firmware) o los datos
// de prueba (simulador). C puro, sin LVGL ni ESP-IDF.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PRN_OFFLINE = 0,   // sin conexion con la impresora
    PRN_IDLE,          // conectada, sin trabajo
    PRN_PREPARING,     // calentando / nivelando
    PRN_RUNNING,
    PRN_PAUSED,
    PRN_FINISHED,
    PRN_FAILED,
} prn_state_t;

typedef struct {
    prn_state_t state;
    char name[64];       // nombre del trabajo (subtask_name)
    char model[24];      // "X1C", "A1 mini"...
    int percent;         // 0..100
    int remaining_min;   // minutos restantes
    int layer, total_layers;
    int nozzle, nozzle_target;
    int bed, bed_target;
} printer_state_t;
