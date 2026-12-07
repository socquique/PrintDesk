#pragma once
#include "lvgl.h"
#include "theme.h"
#include "../core/printer.h"

// Arranque (manzana + barra) -> escritorio con 4 iconos -> una ventana por app.
typedef enum {
    SCREEN_BOOT = 0, SCREEN_DESKTOP,
    SCREEN_PRINTER, SCREEN_POMODORO, SCREEN_WEATHER, SCREEN_SETTINGS,
    SCREEN_COUNT
} ui_screen_t;

void ui_init(theme_id_t theme);          // empieza en el arranque y pasa solo al escritorio
void ui_show(ui_screen_t s);
void ui_boot_set_progress(int pct);      // para capturas: congela la barra de carga
void ui_update(const printer_state_t *p, int hour, int minute);
