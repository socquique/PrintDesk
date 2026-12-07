// Pruebas de la logica pura (Pomodoro y tiempo):
//   cc -I core -I $IDF_PATH/components/json/cJSON sim/test_core.c core/pomodoro.c core/weather.c core/aemet.c core/version.c \
//      $IDF_PATH/components/json/cJSON/cJSON.c -lm -o /tmp/test_core && /tmp/test_core
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "pomodoro.h"
#include "weather.h"
#include "aemet.h"
#include "version.h"

int main(void)
{
    // Versiones y manifest del instalador
    assert(version_cmp("0.2.0", "0.3.0") < 0 && version_cmp("0.10.0", "0.9.9") > 0);
    assert(version_cmp("0.3", "0.3.0") == 0 && version_cmp("v1.0.0", "1.0.0") == 0);
    assert(version_cmp("0.3.0-dirty", "0.3.0") == 0 && version_cmp("1.0.0", "0.99.99") > 0);
    {
        char v[24], o[64];
        assert(version_parse_manifest("{\"name\":\"PrintDesk\",\"version\":\"0.3.0\",\"ota\":\"printdesk-0.3.0-app.bin\",\"builds\":[]}",
                                      v, sizeof(v), o, sizeof(o)));
        assert(!strcmp(v, "0.3.0") && !strcmp(o, "printdesk-0.3.0-app.bin"));
        assert(version_parse_manifest("{\"version\":\"0.2.0\",\"builds\":[]}", v, sizeof(v), o, sizeof(o)) && !o[0]);   // 0.2.0: sin OTA
        assert(version_parse_manifest("{\"version\":\"9.0.0\",\"ota\":\"https://otro.com/x.bin\"}", v, sizeof(v), o, sizeof(o)) && !o[0]);
        assert(!version_parse_manifest("{\"ota\":\"x.bin\"}", v, sizeof(v), o, sizeof(o)));
        assert(!version_parse_manifest("no es json", v, sizeof(v), o, sizeof(o)));
    }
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
    weather_geo_url(url, sizeof(url), "Mahon, es", "es");
    assert(strstr(url, "name=Mahon&") && strstr(url, "&countryCode=ES"));
    const char *geo = "{\"results\":[{\"name\":\"Valencia\",\"latitude\":39.47,\"longitude\":-0.377,"
        "\"country_code\":\"ES\",\"admin1\":\"Comunidad Valenciana\",\"admin2\":\"Provincia de Valencia\"}]}";
    assert(weather_parse_geo(&w, geo, strlen(geo)) && !strcmp(w.place, "Valencia") && w.aemet_code == 7746);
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
    // AEMET: provincia a partir del geocoding (valores reales de Open-Meteo)
    assert(aemet_code_for("ES", "Comunidad Valenciana", "Provincia de Alicante", 38.84, 0.11) == 7703);
    assert(aemet_code_for("ES", "Comunidad Autonoma de Madrid", "Provincia de Madrid", 40.42, -3.7) == 7228);
    assert(aemet_code_for("ES", "Comunidad Autonoma del Pais Vasco", "Bizkaia", 43.26, -2.93) == 7548);
    assert(aemet_code_for("ES", "Comunidad Aut\xC3\xB3noma de Galicia", "Provincia de La Coru\xC3\xB1" "a", 43.37, -8.4) == 7115);
    assert(aemet_code_for("ES", "Principado de Asturias", "Provincia de Asturias", 43.36, -5.84) == 6333);
    assert(aemet_code_for("ES", "Ciudad Aut\xC3\xB3noma de Ceuta", "Ciudad Aut\xC3\xB3noma de Ceuta", 35.89, -5.32) == 7851);
    assert(aemet_code_for("ES", "Comunidad Aut\xC3\xB3noma de las Islas Baleares", "Provincia de las Islas Baleares", 39.57, 2.65) == 6454);
    assert(aemet_code_for("ES", "Comunidad Aut\xC3\xB3noma de las Islas Baleares", "Provincia de las Islas Baleares", 38.91, 1.43) == 6453);
    assert(aemet_code_for("ES", "Comunidad Aut\xC3\xB3noma de Canarias", "Provincia de Santa Cruz de Tenerife", 27.81, -17.92) == 6595);
    assert(aemet_code_for("ES", "Comunidad Aut\xC3\xB3noma de La Rioja", "Provincia de La Rioja", 42.47, -2.45) == 7626);
    assert(aemet_code_for("FR", "Occitanie", "Herault", 43.6, 3.9) == 0);

    // AEMET: feeds reales del 7-dic-2026 (Alicante y Valencia con avisos, Madrid sin)
    static char x[8192];
    aemet_alert_t al[AEMET_MAX];
    f = fopen("sim/fixtures/aemet_7703.xml", "rb"); assert(f);
    size_t xn = fread(x, 1, sizeof(x), f); fclose(f);
    int na = aemet_parse(x, xn, 0, al, AEMET_MAX);
    assert(na == 3 || na == 2);
    assert(al[0].level == 1 && !strcmp(al[0].phen, "Lluvias") && strstr(al[0].zone, "Alicante"));
    assert(al[0].start == 202612070800LL && al[0].end == 202612071159LL);
    assert(aemet_parse(x, xn, 202612080000LL, al, AEMET_MAX) == 0);      // ya pasados
    f = fopen("sim/fixtures/aemet_7746.xml", "rb"); assert(f);
    xn = fread(x, 1, sizeof(x), f); fclose(f);
    na = aemet_parse(x, xn, 0, al, AEMET_MAX);
    assert(na == 2);                          // 4 avisos, 2 zonas: se juntan los repetidos
    f = fopen("sim/fixtures/aemet_7228.xml", "rb"); assert(f);
    xn = fread(x, 1, sizeof(x), f); fclose(f);
    assert(aemet_parse(x, xn, 0, al, AEMET_MAX) == 0);
    char ascii[32];
    aemet_ascii(ascii, sizeof(ascii), "Precipitaci\xC3\xB3n Ma\xC3\xB1" "ana", 25);
    assert(!strcmp(ascii, "Precipitacion Manana"));
    assert(!strcmp(aemet_phen_en("Tormentas"), "Storms"));
    printf("test_core: todo OK\n");
    return 0;
}
