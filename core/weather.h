// Tiempo de Open-Meteo (gratis, sin clave): busqueda de la ciudad y prevision.
// C puro + cJSON: la plataforma hace la peticion HTTP y pasa aqui el JSON.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "aemet.h"

typedef enum { WX_CLEAR = 0, WX_PARTLY, WX_CLOUDY, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM } wx_kind_t;

#define WX_DAYS 7
#define WX_HOURS 24          // la pagina de horas ensena 12; la grafica, las 24
#define WX_MAX_ALERTS 6

// Avisos propios calculados con la prevision (NO son los oficiales de AEMET).
typedef enum { WXA_STORM = 0, WXA_RAIN, WXA_WIND, WXA_HEAT, WXA_FROST, WXA_SNOW, WXA_UV } wx_alert_kind_t;

typedef struct {
    bool valid;
    char place[48];          // nombre que devuelve la busqueda
    char cc[3];              // pais ("ES")
    char admin1[48], admin2[48];
    double lat, lon;
    int temp;                // grados C, redondeado
    int feels;               // sensacion termica
    int humidity;            // %
    int wind_kmh, gust_kmh;
    int pressure;            // hPa
    wx_kind_t kind;
    struct { int weekday; int tmax, tmin; wx_kind_t kind; int rain_prob; int rain_mm; int gust; int uv;
             int sunrise, sunset; /* minutos desde medianoche */ } day[WX_DAYS];   // weekday 0 = lunes
    struct { int hour; int temp; int rain_prob; wx_kind_t kind; } hour[WX_HOURS];
    int nalerts;
    struct { wx_alert_kind_t kind; int day; int value; int level; /* 1 amarillo, 2 naranja */ } alert[WX_MAX_ALERTS];
    // Avisos oficiales (Espana: AEMET). aemet_code 0 = fuera de Espana o sin provincia.
    int aemet_code;
    bool official_ok;        // se han podido leer
    int nofficial;
    aemet_alert_t official[AEMET_MAX];
} weather_t;

// URL de la busqueda de la ciudad. Admite «Ciudad, CC» (codigo de pais ISO de
// dos letras) para desempatar: «Mahon, ES».
void weather_geo_url(char *out, size_t size, const char *city, const char *lang);
// Lee la busqueda: rellena place/lat/lon. false si no encuentra la ciudad.
bool weather_parse_geo(weather_t *w, const char *json, size_t len);
// URL de la prevision para w->lat/lon.
void weather_forecast_url(char *out, size_t size, const weather_t *w);
// Lee la prevision: actual + WX_DAYS dias.
bool weather_parse_forecast(weather_t *w, const char *json, size_t len);
wx_kind_t weather_kind_from_wmo(int code);
