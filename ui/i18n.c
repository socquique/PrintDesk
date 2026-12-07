#include "i18n.h"
#include <string.h>
// TODO: las fuentes de LVGL solo llevan ASCII; hasta tener la fuente propia
// con acentos, el castellano va sin ellos (regla de oro 7 de esp32-desk-gadget).
static const char *T[LANG_COUNT][S_COUNT] = {
    [LANG_EN] = {"PrintDesk", "File", "View", "Special",
        "Welcome", "Bienvenido - Benvingut", "Looking for printer...",
        "Printing", "Paused", "Finished", "Failed", "Idle", "Offline",
        "Progress", "Time left", "Layer", "Nozzle", "Bed", "Ends at",
        "Starting up...", "Printer", "Pomodoro", "Weather", "Settings", "Coming soon",
        "Network", "Printer", "Display",
        "Wi-Fi network", "Password", "Set up from phone", "No keyboard? Use your phone.",
        "1. Scan to join", "2. Open 192.168.4.1",
        "Printer IP", "Serial number", "Access code", "Code and serial number are on the printer screen (network / LAN).",
        "Theme", "Language", "City (weather)", "Screen saver", "(empty)", "Close",
        "Focus", "Break", "Long break", "Start", "Pause", "Reset", "Skip", "Today:",
        "Clear", "Partly cloudy", "Cloudy", "Fog", "Rain", "Snow", "Storm",
        "Set your city in\nSettings > Display.", "Loading...", "No connection", "Wind", "Humidity",
        "Nozzles", "Left", "Right", "In use", "Chamber", "Filament", "External", "Status",
        "Part fan", "Aux fan", "Chamber fan", "Speed", "Silent", "Standard", "Sport", "Ludicrous",
        "Wi-Fi", "Light", "on", "off", "Alerts", "None", "empty",
        "Next hours", "7 days", "Details", "Alerts", "Feels like", "Gusts", "Pressure", "UV index",
        "Sunrise", "Sunset", "Rain today", "No alerts", "From the forecast\n(not official)", "Max / min",
        "Storms", "Heavy rain", "Strong gusts", "Heat", "Frost", "Snow", "Very high UV",
        "today", "tomorrow", "alerts", "Next 24 hours", "Temperature", "Rain %", "yellow", "orange", "red", "Official warnings\nSource: AEMET", "Brightness", "Auto-advance pages", "No",
        "Check for update", "Install", "Looks for a newer firmware online.", "Checking...", "You have the latest version.", "New version available:\n",
        "Downloading... keep it plugged in.", "Done. Restarting...", "Update failed. Try again later.", "No Wi-Fi: set it up in the Network tab.",
        "Checks once a day. If a new version fails, it goes back by itself.", "Try again",
        "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"},
    [LANG_ES] = {"PrintDesk", "Archivo", "Ver", "Especial",
        "Bienvenido", "Welcome - Benvingut", "Buscando impresora...",
        "Imprimiendo", "En pausa", "Terminado", "Fallo", "En reposo", "Sin conexion",
        "Progreso", "Quedan", "Capa", "Boquilla", "Cama", "Termina a las",
        "Arrancando...", "Impresora", "Pomodoro", "Tiempo", "Ajustes", "Muy pronto",
        "Red", "Impresora", "Pantalla",
        "Red Wi-Fi", "Contrasena", "Desde el movil", "Mas comodo desde el movil.",
        "1. Escanea para conectar", "2. Abre 192.168.4.1",
        "IP de la impresora", "Numero de serie", "Codigo de acceso", "El codigo y el numero de serie estan en la pantalla de la impresora (red / LAN).",
        "Tema", "Idioma", "Ciudad (tiempo)", "Salvapantallas", "(vacio)", "Cerrar",
        "Concentracion", "Descanso", "Descanso largo", "Empezar", "Pausa", "Reiniciar", "Saltar", "Hoy:",
        "Despejado", "Poco nuboso", "Nublado", "Niebla", "Lluvia", "Nieve", "Tormenta",
        "Pon tu ciudad en\nAjustes > Pantalla.", "Cargando...", "Sin conexion", "Viento", "Humedad",
        "Cabezales", "Izquierdo", "Derecho", "En uso", "Camara", "Filamento", "Externa", "Estado",
        "Ventilador pieza", "Auxiliar", "Ventilador camara", "Velocidad", "Silencioso", "Normal", "Deportivo", "A tope",
        "WiFi", "Luz", "encendida", "apagada", "Avisos", "Ninguno", "vacia",
        "Proximas horas", "7 dias", "Detalles", "Avisos", "Sensacion", "Rachas", "Presion", "Indice UV",
        "Amanecer", "Atardecer", "Lluvia hoy", "Sin avisos", "Segun la prevision\n(no son oficiales)", "Max / min",
        "Tormentas", "Lluvia fuerte", "Rachas fuertes", "Calor", "Heladas", "Nieve", "UV muy alto",
        "hoy", "manana", "avisos", "Proximas 24 horas", "Temperatura", "Lluvia %", "amarillo", "naranja", "rojo", "Avisos oficiales\nFuente: AEMET", "Brillo", "Pasar paginas solo", "No",
        "Buscar actualizacion", "Instalar", "Busca en internet un firmware mas nuevo.", "Buscando...", "Tienes la ultima version.", "Hay una version nueva:\n",
        "Descargando... no la desenchufes.", "Listo. Reiniciando...", "No se pudo actualizar. Prueba mas tarde.", "Sin WiFi: ponla en la pestana Red.",
        "Lo mira solo cada dia. Si falla, vuelve a la anterior.", "Reintentar",
        "Lun", "Mar", "Mie", "Jue", "Vie", "Sab", "Dom"},
};
static lang_t g_lang = LANG_EN;
void i18n_set_lang(lang_t l) { if (l < LANG_COUNT) g_lang = l; }
lang_t i18n_lang_from_code(const char *c) { return (c && !strcmp(c, "es")) ? LANG_ES : LANG_EN; }
const char *tr(str_id_t id) { return T[g_lang][id]; }
lang_t i18n_lang(void) { return g_lang; }
