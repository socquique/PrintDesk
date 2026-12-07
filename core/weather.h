// Tiempo de Open-Meteo (gratis, sin clave): busqueda de la ciudad y prevision.
// C puro + cJSON: la plataforma hace la peticion HTTP y pasa aqui el JSON.
#pragma once
#include <stdbool.h>
#include <stddef.h>

typedef enum { WX_CLEAR = 0, WX_PARTLY, WX_CLOUDY, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM } wx_kind_t;

#define WX_DAYS 4
typedef struct {
    bool valid;
    char place[48];          // nombre que devuelve la busqueda
    double lat, lon;
    int temp;                // grados C, redondeado
    int humidity;            // %
    int wind_kmh;
    wx_kind_t kind;
    struct { int weekday; int tmax, tmin; wx_kind_t kind; } day[WX_DAYS];   // weekday 0 = lunes
} weather_t;

// URL de la busqueda de la ciudad (nombre con espacios ya codificados).
void weather_geo_url(char *out, size_t size, const char *city, const char *lang);
// Lee la busqueda: rellena place/lat/lon. false si no encuentra la ciudad.
bool weather_parse_geo(weather_t *w, const char *json, size_t len);
// URL de la prevision para w->lat/lon.
void weather_forecast_url(char *out, size_t size, const weather_t *w);
// Lee la prevision: actual + WX_DAYS dias.
bool weather_parse_forecast(weather_t *w, const char *json, size_t len);
wx_kind_t weather_kind_from_wmo(int code);
