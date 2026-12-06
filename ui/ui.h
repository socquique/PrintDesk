#pragma once
#include "lvgl.h"
#include "theme.h"
#include "../core/printer.h"

typedef enum { SCREEN_WELCOME = 0, SCREEN_PROGRESS } ui_screen_t;

void ui_init(theme_id_t theme);
void ui_show(ui_screen_t s);
// Se llama cada vez que cambia el estado (o cada segundo). hhmm: hora local.
void ui_update(const printer_state_t *p, int hour, int minute);
