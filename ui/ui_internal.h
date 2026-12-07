// Piezas comunes de la interfaz, compartidas por las pantallas (ui.c) y las
// apps (app_*.c). No es API publica: la usa solo ui/.
#pragma once
#include "lvgl.h"
#include "theme.h"
#include "ui.h"

#define UI_W 480
#define UI_H 480
#define UI_MENU_H 22

extern const theme_t *th;

// Memoria de imagenes generadas (patrones, iconos escalados): se libera toda
// al reconstruir la interfaz (cambio de tema o idioma).
lv_image_dsc_t *ui_keep(lv_image_dsc_t *d);
void ui_free_kept(void);

lv_image_dsc_t *ui_pattern(int w, int h, int mode, lv_color_t a, lv_color_t b);
void ui_tile(lv_obj_t *o, const lv_image_dsc_t *img);
lv_obj_t *ui_plain(lv_obj_t *parent);
lv_obj_t *ui_label(lv_obj_t *parent, const char *txt, const lv_font_t *f);
lv_obj_t *ui_window(lv_obj_t *parent, int x, int y, int w, int h, const char *title,
                    lv_obj_t **title_label);
lv_obj_t *ui_layer(ui_screen_t id);
// Boton clasico (rectangulo redondeado con borde). selected = pulsado/elegido.
lv_obj_t *ui_button(lv_obj_t *parent, const char *txt, lv_event_cb_t cb, void *user);
void ui_button_set_selected(lv_obj_t *btn, bool selected);
int ui_line(void);
// Fondo de escritorio (tramado en 1984, color en Platinum) para tapar lo de debajo.
void ui_desk_bg(lv_obj_t *o);   // grosor de linea del tema: 2 en 1984, 1 en Platinum

// Apps
void app_settings_build(void);
void app_settings_reset(void);
void app_pomodoro_build(void);
void app_weather_build(void);
void app_weather_reset(void);
lv_obj_t *ui_progress_bar(lv_obj_t *parent, int x, int y, int w, int h);   // devuelve el relleno
void ui_menu_set_temp(const char *txt);
