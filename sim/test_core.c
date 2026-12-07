// Pruebas de la logica pura (Pomodoro y tiempo):
//   cc -I core -I $IDF_PATH/components/json/cJSON sim/test_core.c core/pomodoro.c core/weather.c \
//      $IDF_PATH/components/json/cJSON/cJSON.c -lm -o /tmp/test_core && /tmp/test_core
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "pomodoro.h"
#include "weather.h"

int main(void)
{
    pomodoro_t p;
    pomo_init(&p);
    assert(!pomo_tick(&p, 60) && p.remaining_s == POMO_WORK_S);   // parado: no avanza
    pomo_toggle(&p);
    assert(!pomo_tick(&p, POMO_WORK_S - 1) && p.remaining_s == 1);
    assert(pomo_tick(&p, 1) && p.phase == POMO_BREAK && p.done == 1 && p.running);
    for (int i = 0; i < 3; i++) { pomo_skip(&p); pomo_skip(&p); }   // 3 pomodoros mas
    assert(p.done == 4 && p.phase == POMO_LONG_BREAK && p.remaining_s == POMO_LONG_S);
    pomo_reset(&p);
    assert(!p.running && p.remaining_s == POMO_LONG_S);

    weather_t w; memset(&w, 0, sizeof(w));
    char url[256];
    weather_geo_url(url, sizeof(url), "La Vall d'Uixo", "es");
    assert(strstr(url, "name=La%20Vall%20d%27Uixo&"));
    const char *geo = "{\"results\":[{\"name\":\"Valencia\",\"latitude\":39.47,\"longitude\":-0.377}]}";
    assert(weather_parse_geo(&w, geo, strlen(geo)) && !strcmp(w.place, "Valencia"));
    assert(!weather_parse_geo(&w, "{\"generationtime_ms\":0.1}", 24));
    const char *fc = "{\"current\":{\"temperature_2m\":14.6,\"relative_humidity_2m\":61,\"weather_code\":2,"
        "\"wind_speed_10m\":12.3},\"daily\":{\"time\":[\"2026-12-07\",\"2026-12-08\",\"2026-12-09\",\"2026-12-10\"],"
        "\"weather_code\":[2,61,0,95],\"temperature_2m_max\":[17.1,15,18.4,13],\"temperature_2m_min\":[8,9.6,7,6]}}";
    assert(weather_parse_forecast(&w, fc, strlen(fc)));
    assert(w.valid && w.temp == 15 && w.humidity == 61 && w.wind_kmh == 12 && w.kind == WX_PARTLY);
    assert(w.day[0].weekday == 0);            // 7-dic-2026 es lunes
    assert(w.day[1].kind == WX_RAIN && w.day[2].kind == WX_CLEAR && w.day[3].kind == WX_STORM);
    assert(w.day[2].tmax == 18 && w.day[1].tmin == 10);
    assert(weather_kind_from_wmo(45) == WX_FOG && weather_kind_from_wmo(73) == WX_SNOW);
    assert(w.nalerts == 0);

    // Avisos propios: tormenta hoy y rachas de 85 km/h manana (naranja)
    const char *bad = "{\"current\":{\"temperature_2m\":20},\"daily\":{\"time\":[\"2026-12-07\",\"2026-12-08\"],"
        "\"weather_code\":[95,3],\"temperature_2m_max\":[22,20],\"temperature_2m_min\":[12,11],"
        "\"wind_gusts_10m_max\":[40,85],\"precipitation_sum\":[25,0]}}";
    weather_t b; memset(&b, 0, sizeof(b));
    assert(weather_parse_forecast(&b, bad, strlen(bad)));
    assert(b.nalerts == 3);
    assert(b.alert[0].kind == WXA_STORM && b.alert[0].day == 0);
    assert(b.alert[1].kind == WXA_RAIN && b.alert[1].value == 25 && b.alert[1].level == 1);
    assert(b.alert[2].kind == WXA_WIND && b.alert[2].day == 1 && b.alert[2].level == 2);

    // Respuesta real de Open-Meteo (Denia, 7-dic-2026)
    FILE *f = fopen("sim/fixtures/openmeteo_forecast.json", "rb");
    assert(f);
    static char buf[8192];
    const size_t n = fread(buf, 1, sizeof(buf), f);
    fclose(f);
    weather_t r; memset(&r, 0, sizeof(r));
    assert(weather_parse_forecast(&r, buf, n));
    assert(r.hour[0].hour >= 0 && r.hour[11].hour >= 0);
    assert(r.day[0].sunrise > 6 * 60 && r.day[0].sunset > 16 * 60 && r.day[6].tmax != 0);
    assert(r.pressure > 950 && r.pressure < 1060);
    printf("real: %d C (sens. %d), rachas %d, %d avisos, sale %02d:%02d\n", r.temp, r.feels, r.gust_kmh,
           r.nalerts, r.day[0].sunrise / 60, r.day[0].sunrise % 60);
    printf("test_core: todo OK\n");
    return 0;
}
