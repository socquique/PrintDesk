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
    printf("test_core: todo OK\n");
    return 0;
}
