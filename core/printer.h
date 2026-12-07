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

#define PRN_MAX_NOZZLES 2
#define PRN_MAX_AMS 4
#define PRN_AMS_SLOTS 4

typedef struct {
    bool present;
    char type[12];          // "PLA"
    char name[24];          // "PLA Matte"
    uint32_t rgba;          // 0xRRGGBBAA
    int remain;             // % (-1 = no se sabe)
} prn_tray_t;

typedef struct {
    bool present;
    int id;                 // 0..3 AMS normal, 128.. AMS HT
    int humidity;           // %
    int temp;               // C
    int slots;              // 4 (AMS) o 1 (AMS HT)
    prn_tray_t tray[PRN_AMS_SLOTS];
} prn_ams_t;

typedef struct {
    prn_state_t state;
    char name[64];          // nombre del trabajo (subtask_name)
    char model[24];         // "X1C", "A1 mini"...
    int percent;            // 0..100
    int remaining_min;      // minutos restantes
    int layer, total_layers;
    int nozzle, nozzle_target;      // cabezal principal (o el activo)
    int bed, bed_target;

    // Doble cabezal (H2D, X2D): device.extruder.info[]
    int nozzle_count;               // 1 o 2
    int active_nozzle;              // indice en noz[], -1 si no se sabe
    struct { int temp, target; float diameter; char type[8]; } noz[PRN_MAX_NOZZLES];
    int chamber;                    // C, -1 si no hay sensor

    prn_ams_t ams[PRN_MAX_AMS];
    prn_tray_t ext;                 // bobina externa
    int fan_part, fan_aux, fan_chamber;   // %
    int speed_level;                // 1 silencioso, 2 normal, 3 deportivo, 4 a tope
    int wifi_dbm;                   // 0 si no se sabe
    bool chamber_light;
    int hms_count;                  // avisos de la impresora activos
} printer_state_t;
