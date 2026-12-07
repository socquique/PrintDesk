#pragma once
#include "lvgl.h"
#include "theme.h"
#include "../core/printer.h"
#include "../core/settings.h"
#include "../core/weather.h"

// Arranque (manzana + barra) -> escritorio con 4 iconos -> una ventana por app.
typedef enum {
    SCREEN_BOOT = 0, SCREEN_DESKTOP,
    SCREEN_PRINTER, SCREEN_POMODORO, SCREEN_WEATHER, SCREEN_SETTINGS,
    SCREEN_COUNT
} ui_screen_t;

// La plataforma recibe aqui los ajustes cada vez que el usuario cambia algo
// (guardarlos; si cambian WiFi o impresora, reconectar).
typedef void (*ui_settings_cb_t)(const settings_t *s);

void ui_init(const settings_t *s, ui_settings_cb_t on_change);  // empieza en el arranque
void ui_show(ui_screen_t s);
void ui_boot_set_progress(int pct);      // para capturas: congela la barra de carga
void ui_update(const printer_state_t *p, int hour, int minute);

typedef enum { WXS_NO_CITY = 0, WXS_LOADING, WXS_ERROR, WXS_OK } wx_status_t;
void ui_set_weather(const weather_t *w, wx_status_t st);   // tambien pone la temperatura en la barra de menus

// Ajustes (tambien para capturas y pruebas sin pantalla tactil)
const settings_t *ui_settings(void);
void ui_settings_apply(const settings_t *s);   // cambia tema/idioma: reconstruye la interfaz
void ui_settings_tab(int tab);                 // 0 red, 1 impresora, 2 pantalla
void ui_settings_edit(int field);              // abre el teclado para un campo (ver app_settings.c)
void ui_settings_phone(bool show);             // ventana con el QR para configurar desde el movil
void ui_printer_page(int page);                // 0 progreso, 1 cabezales, 2 filamento, 3 estado
void ui_weather_page(int page);                // 0 ahora, 1 grafica, 2 horas, 3 semana, 4 detalles, 5 avisos
