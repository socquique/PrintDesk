#include "i18n.h"
#include <string.h>
// TODO: las fuentes de LVGL solo llevan ASCII; hasta tener la fuente propia
// con acentos, el castellano va sin ellos (regla de oro 7 de esp32-desk-gadget).
static const char *T[LANG_COUNT][S_COUNT] = {
    [LANG_EN] = {"PrintDesk", "File", "View", "Special",
        "Welcome", "Bienvenido - Benvingut", "Looking for printer...",
        "Printing", "Paused", "Finished", "Failed", "Idle", "Offline",
        "Progress", "Time left", "Layer", "Nozzle", "Bed", "Ends at",
        "Starting up...", "Printer", "Pomodoro", "Weather", "Settings", "Coming soon"},
    [LANG_ES] = {"PrintDesk", "Archivo", "Ver", "Especial",
        "Bienvenido", "Welcome - Benvingut", "Buscando impresora...",
        "Imprimiendo", "En pausa", "Terminado", "Fallo", "En reposo", "Sin conexion",
        "Progreso", "Quedan", "Capa", "Boquilla", "Cama", "Termina a las",
        "Arrancando...", "Impresora", "Pomodoro", "Tiempo", "Ajustes", "Muy pronto"},
};
static lang_t g_lang = LANG_EN;
void i18n_set_lang(lang_t l) { if (l < LANG_COUNT) g_lang = l; }
lang_t i18n_lang_from_code(const char *c) { return (c && !strcmp(c, "es")) ? LANG_ES : LANG_EN; }
const char *tr(str_id_t id) { return T[g_lang][id]; }
