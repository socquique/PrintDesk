// Simulador de escritorio: ventana SDL 480x480 con la UI real y datos de prueba.
//   printdesk_sim [--theme 84|platinum] [--screen boot|desktop|printer|weather|settings] [--lang en|es]
//                 [--warp N] [--shots dir]   (vuelca BMP de cada pantalla y sale)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lvgl.h"
#include <SDL2/SDL.h>
#include "ui.h"
#include "i18n.h"
#include "settings.h"

static void save_bmp(const char *path, const lv_draw_buf_t *buf)
{
    const uint32_t w = buf->header.w, h = buf->header.h, img = w * h * 4, off = 54;
    uint8_t hdr[54] = {0};
    hdr[0] = 'B'; hdr[1] = 'M';
    uint32_t fs = off + img, ih = 40; int32_t nh = -(int32_t)h; uint16_t pl = 1, bpp = 32;
    memcpy(hdr + 2, &fs, 4); memcpy(hdr + 10, &off, 4); memcpy(hdr + 14, &ih, 4);
    memcpy(hdr + 18, &w, 4); memcpy(hdr + 22, &nh, 4); memcpy(hdr + 26, &pl, 2);
    memcpy(hdr + 28, &bpp, 2); memcpy(hdr + 34, &img, 4);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return; }
    fwrite(hdr, 1, 54, f);
    for (uint32_t y = 0; y < h; y++) fwrite(buf->data + y * buf->header.stride, 1, w * 4, f);
    fclose(f);
    printf("captura: %s\n", path);
}

static void shot(const char *dir, const char *name)
{
    lv_timer_handler(); lv_timer_handler();
    lv_draw_buf_t *snap = lv_snapshot_take(lv_screen_active(), LV_COLOR_FORMAT_XRGB8888);
    if (!snap) { fprintf(stderr, "snapshot fallo\n"); return; }
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.bmp", dir, name);
    save_bmp(path, snap);
    lv_draw_buf_destroy(snap);
}

// Un trabajo de impresion que avanza con el reloj virtual.
static void synth(printer_state_t *p, long t)
{
    memset(p, 0, sizeof(*p));
    p->state = PRN_RUNNING;
    strcpy(p->name, "Benchy_0.2mm.3mf");
    strcpy(p->model, "X1C");
    p->percent = 42 + (int)((t / 20) % 58);
    p->total_layers = 214;
    p->layer = p->total_layers * p->percent / 100;
    p->remaining_min = (100 - p->percent) * 172 / 100;
    p->nozzle = 220; p->nozzle_target = 220; p->bed = 60; p->bed_target = 60;
}

static void on_settings(const settings_t *s)
{
    settings_save(s);
    printf("ajustes guardados (tema %d, idioma %d, ciudad '%s')\n", s->theme, s->lang, s->city);
}

int main(int argc, char **argv)
{
    int theme = -1, lang = -1; ui_screen_t screen = SCREEN_BOOT;
    const char *shots = NULL; int warp = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--theme") && i + 1 < argc) theme = !strcmp(argv[++i], "platinum") ? THEME_PLATINUM : THEME_1984;
        else if (!strcmp(argv[i], "--screen") && i + 1 < argc) {
            const char *v = argv[++i];
            screen = !strcmp(v, "desktop") ? SCREEN_DESKTOP : !strcmp(v, "printer") ? SCREEN_PRINTER
                   : !strcmp(v, "weather") ? SCREEN_WEATHER : !strcmp(v, "settings") ? SCREEN_SETTINGS : SCREEN_BOOT;
        }
        else if (!strcmp(argv[i], "--lang") && i + 1 < argc) lang = i18n_lang_from_code(argv[++i]);
        else if (!strcmp(argv[i], "--warp") && i + 1 < argc) warp = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) shots = argv[++i];
        else { fprintf(stderr, "uso: %s [--theme 84|platinum] [--screen boot|desktop|printer|weather|settings] [--lang en|es] [--warp N] [--shots dir]\n", argv[0]); return 1; }
    }
    lv_init();
    lv_tick_set_cb(SDL_GetTicks);
    lv_display_t *d = lv_sdl_window_create(480, 480);
    lv_sdl_window_set_title(d, "PrintDesk - sim");
    lv_sdl_mouse_create();
    settings_t set;
    if (shots) {                       // capturas: datos de ejemplo, sin tocar el fichero
        settings_defaults(&set);
        strcpy(set.ssid, "MiCasa_5G"); strcpy(set.wifi_pass, "x");
        strcpy(set.printer_ip, "192.168.1.57"); strcpy(set.serial, "00M00A123456789");
        strcpy(set.access_code, "x"); strcpy(set.city, "Valencia");
    } else {
        settings_load(&set);
    }
    if (theme >= 0) set.theme = (uint8_t)theme;
    if (lang >= 0) set.lang = (uint8_t)lang;
    ui_init(&set, shots ? NULL : on_settings);

    printer_state_t p;
    synth(&p, 0);
    ui_update(&p, 10, 42);

    // Tiempo de ejemplo (el mismo JSON que sim/test_core.c)
    {
        weather_t w; memset(&w, 0, sizeof(w));
        strcpy(w.place, set.city[0] ? set.city : "Valencia");
        const char *fc = "{\"current\":{\"temperature_2m\":14.6,\"relative_humidity_2m\":61,\"weather_code\":2,"
            "\"wind_speed_10m\":12.3},\"daily\":{\"time\":[\"2026-12-07\",\"2026-12-08\",\"2026-12-09\",\"2026-12-10\"],"
            "\"weather_code\":[2,61,0,95],\"temperature_2m_max\":[17.1,15,18.4,13],\"temperature_2m_min\":[8,9.6,7,6]}}";
        weather_parse_forecast(&w, fc, strlen(fc));
        ui_set_weather(&w, WXS_OK);
    }

    if (shots) {
        ui_boot_set_progress(60); shot(shots, "1_boot");
        ui_show(SCREEN_DESKTOP);  shot(shots, "2_desktop");
        ui_show(SCREEN_PRINTER);  shot(shots, "3_printer");
        ui_show(SCREEN_WEATHER);  shot(shots, "4_weather");
        ui_show(SCREEN_POMODORO); shot(shots, "4b_pomodoro");
        ui_show(SCREEN_SETTINGS);
        ui_settings_tab(0);       shot(shots, "5_ajustes_red");
        ui_settings_tab(1);       shot(shots, "6_ajustes_impresora");
        ui_settings_tab(2);       shot(shots, "7_ajustes_pantalla");
        ui_settings_tab(0);
        ui_settings_edit(0);      shot(shots, "8_teclado");
        ui_settings_edit(-1);     // cierra el editor
        ui_settings_phone(true);  shot(shots, "9_movil");
        // Cambio de tema en vivo: debe reconstruir y volver a Ajustes > Pantalla.
        settings_t s2 = *ui_settings();
        s2.theme = s2.theme ? 0 : 1;
        ui_settings_apply(&s2);
        for (int k = 0; k < 5; k++) lv_timer_handler();
        shot(shots, "10_tema_cambiado");
        return 0;
    }
    if (screen != SCREEN_BOOT) ui_show(screen);
    long last = -1;
    for (;;) {
        uint32_t ms = lv_timer_handler();
        SDL_Delay(ms == LV_NO_TIMER_READY || ms > 20 ? 20 : ms);
        long t = (long)((uint64_t)SDL_GetTicks() * warp / 1000);
        if (t != last) { last = t; synth(&p, t); ui_update(&p, 10 + (int)(t / 3600) % 14, 42 + (int)(t / 60) % 18); }
    }
}
