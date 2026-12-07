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

// Solo la pantalla de arranque, para pintarla cuanto antes (luego ui_init).
void ui_splash(const settings_t *s);
void ui_init(const settings_t *s, ui_settings_cb_t on_change);  // empieza en el arranque
void ui_show(ui_screen_t s);
void ui_boot_set_progress(int pct);      // para capturas: congela la barra de carga
void ui_update(const printer_state_t *p, int hour, int minute);

typedef enum { WXS_NO_CITY = 0, WXS_LOADING, WXS_ERROR, WXS_OK } wx_status_t;
void ui_set_weather(const weather_t *w, wx_status_t st);   // tambien pone la temperatura en la barra de menus

// Energia en la barra de menus. external = alimentada por USB (rayo en vez de pila).
// pct < 0: sin porcentaje (solo el rayo si external; nada si no).
void ui_set_battery(int pct, bool external);

// Pantalla en suspension (boton PWR): mientras dura, los toques no hacen nada.
void ui_set_asleep(bool asleep);

// Ajustes (tambien para capturas y pruebas sin pantalla tactil)
const settings_t *ui_settings(void);
void ui_settings_apply(const settings_t *s);   // cambia tema/idioma: reconstruye la interfaz
void ui_settings_tab(int tab);                 // 0 red (y firmware), 1 impresora, 2 pantalla
void ui_settings_edit(int field);              // abre el teclado para un campo (ver app_settings.c)
void ui_settings_phone(bool show);             // ventana con el QR para configurar desde el movil
void ui_printer_page(int page);                // 0 progreso, 1 cabezales, 2 filamento, 3 estado
void ui_weather_page(int page);                // 0 ahora, 1 grafica, 2 horas, 3 semana, 4 detalles, 5 avisos

// Actualizacion del firmware (Ajustes > Red). La plataforma da la version
// actual y atiende los botones; luego informa del estado. Sin manejador (el
// simulador sin red), el boton no hace nada.
typedef enum {
    UPD_IDLE = 0, UPD_CHECKING, UPD_LATEST, UPD_AVAILABLE, UPD_DOWNLOADING,
    UPD_RESTARTING, UPD_ERROR, UPD_NO_NET
} upd_state_t;
typedef enum { UPD_ACT_CHECK = 0, UPD_ACT_INSTALL } upd_action_t;
typedef void (*ui_update_cb_t)(upd_action_t a);   // se llama desde la tarea de LVGL: no bloquear
void ui_set_update_handler(const char *version, ui_update_cb_t cb);
void ui_set_update_status(upd_state_t st, const char *new_version, int pct);   // pct: 0-100 al descargar
