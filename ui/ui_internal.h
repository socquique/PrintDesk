// Piezas comunes de la interfaz, compartidas por las pantallas (ui.c) y las
// apps (app_*.c). No es API publica: la usa solo ui/.
#pragma once
#include "lvgl.h"
#include "theme.h"
#include "ui.h"

#define UI_W 480
#define UI_H 480
#define UI_MENU_H 22
#define UI_TITLE_H 30     // barra de titulo de las ventanas (alta para el dedo)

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
// Paginas que se pasan deslizando dentro de una ventana, con puntos abajo.
// Ocupa la ventana bajo la barra de titulo; devuelve el tileview y rellena pages[].
lv_obj_t *ui_pager(lv_obj_t *win, int w, int h, int n, lv_obj_t **pages);
void ui_pager_go(lv_obj_t *tv, int page);
void ui_pager_next(lv_obj_t *tv);            // pagina siguiente; tras la ultima, la primera (sigue hacia delante)
void ui_pager_show(lv_obj_t *tv, int page, bool show); // oculta una pagina (nunca la 0) y su punto
void ui_pager_done(lv_obj_t *tv);           // tras rellenar las paginas (toques)
bool ui_pager_paused(lv_obj_t *tv);         // fija con un toque (no avanza sola)
bool ui_autoplay_on(void);                   // hay avance automatico en Ajustes
void ui_autoplay_touch(void);                // el usuario ha deslizado: reinicia la cuenta
// Fila «clave ... valor» a lo ancho; devuelve la etiqueta del valor.
lv_obj_t *ui_kv_row(lv_obj_t *parent, int x, int y, int w, const char *key, const lv_font_t *val_font);
// Titulo centrado de una pagina
lv_obj_t *ui_page_title(lv_obj_t *page, const char *txt);
#define DEG "\xC2\xB0"   // simbolo de grado en UTF-8 (solo en las fuentes Montserrat)
// Fondo de escritorio (tramado en 1984, color en Platinum) para tapar lo de debajo.
void ui_desk_bg(lv_obj_t *o);   // grosor de linea del tema: 2 en 1984, 1 en Platinum

// Apps
void app_settings_build(void);
void app_settings_reset(void);
bool app_settings_update_ready(void);   // hay version nueva: aviso en el escritorio
void ui_desktop_refresh_badge(void);
void app_pomodoro_build(void);
void app_weather_build(void);
void app_weather_reset(void);
void app_printer_build(void);
void app_printer_update(const printer_state_t *p, int hour, int minute);
void app_printer_reset(void);
lv_obj_t *app_printer_tv(void);
lv_obj_t *app_weather_tv(void);
lv_obj_t *ui_progress_bar(lv_obj_t *parent, int x, int y, int w, int h);   // devuelve el relleno
void ui_menu_set_temp(const char *txt);
