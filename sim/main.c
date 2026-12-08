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
#include "bambu.h"
#include "weather.h"
#include "ui_internal.h"

static weather_t wsample;

// Deja correr LVGL ms milisegundos (animaciones)
static void run_ms(int ms)
{
    const uint32_t end = SDL_GetTicks() + ms;
    while (SDL_GetTicks() < end) { lv_timer_handler(); SDL_Delay(5); }
}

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

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return NULL; }
    static char buf[16384];
    *len = fread(buf, 1, sizeof(buf) - 1, f);
    buf[*len] = 0;
    fclose(f);
    return buf;
}

// Trabajo de prueba sobre el informe real de una X2D (sim/fixtures): doble
// cabezal, AMS 2 Pro y AMS HT. Se inventan el trabajo y las temperaturas.
static void synth(printer_state_t *p, long t)
{
    static printer_state_t base;
    static bool loaded;
    if (!loaded) {
        memset(&base, 0, sizeof(base));
        base.chamber = -1; base.active_nozzle = -1;
        size_t n;
        const char *j = read_file("sim/fixtures/x2d_idle.json", &n);
        if (j) bambu_apply_report(&base, j, n);
        strcpy(base.model, "X2D");
        loaded = true;
    }
    *p = base;
    p->state = PRN_RUNNING;
    strcpy(p->name, "Benchy_0.2mm.3mf");
    p->percent = 42 + (int)((t / 20) % 58);
    p->total_layers = 214;
    p->layer = p->total_layers * p->percent / 100;
    p->remaining_min = (100 - p->percent) * 172 / 100;
    p->noz[1].temp = 220; p->noz[1].target = 220;     // izquierdo imprimiendo
    p->noz[0].temp = 140; p->noz[0].target = 0;       // derecho enfriandose
    p->active_nozzle = 1;
    p->nozzle = 220; p->nozzle_target = 220; p->bed = 60; p->bed_target = 60;
    p->chamber = 34;
    p->fan_part = 100; p->fan_aux = 40; p->fan_chamber = 20;
    p->chamber_light = true;
}

// Actualizacion de mentira: «Buscar» encuentra una 9.9.9 y «Instalar» simula la descarga.
static void sim_dl_tick(lv_timer_t *t)
{
    static int pct;
    pct += 5;
    if (pct <= 100) { ui_set_update_status(UPD_DOWNLOADING, NULL, pct); return; }
    ui_set_update_status(UPD_RESTARTING, NULL, 100);
    pct = 0;
    lv_timer_delete(t);
}

static void sim_update(upd_action_t a)
{
    if (a == UPD_ACT_CHECK) ui_set_update_status(UPD_AVAILABLE, "9.9.9", 0);
    else lv_timer_create(sim_dl_tick, 150, NULL);
}

static void on_settings(const settings_t *s)
{
    settings_save(s);
    printf("ajustes guardados (tema %d, idioma %d, ciudad '%s')\n", s->theme, s->lang, s->city);
}

int main(int argc, char **argv)
{
    int theme = -1, lang = -1; ui_screen_t screen = SCREEN_BOOT;
    const char *shots = NULL; int warp = 1; bool own_alerts = false;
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
        else if (!strcmp(argv[i], "--own-alerts")) own_alerts = true;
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
        strcpy(set.access_code, "x"); strcpy(set.city, "Valencia"); set.autoplay_s = 10;
    } else {
        settings_load(&set);
    }
    if (theme >= 0) set.theme = (uint8_t)theme;
    if (lang >= 0) set.lang = (uint8_t)lang;
    ui_init(&set, shots ? NULL : on_settings);
    ui_set_update_handler(PRINTDESK_VERSION, sim_update);
    ui_set_battery(76, false);   // solo bateria

    printer_state_t p;
    synth(&p, 0);
    ui_update(&p, 10, 42);

    // Tiempo de ejemplo (el mismo JSON que sim/test_core.c)
    {
        weather_t w; memset(&w, 0, sizeof(w));
        strcpy(w.place, set.city[0] ? set.city : "Denia");
        size_t n;
        const char *fc = read_file("sim/fixtures/openmeteo_forecast.json", &n);
        if (fc) weather_parse_forecast(&w, fc, n);
        // Avisos oficiales de ejemplo: feed real de AEMET para Alicante (7-dic-2026).
        // Con --own-alerts se ven los propios (ciudad fuera de Espana).
        if (!own_alerts) {
            w.aemet_code = 7703;
            const char *rss = read_file("sim/fixtures/aemet_7703.xml", &n);
            if (rss) { w.nofficial = aemet_parse(rss, n, 0, w.official, AEMET_MAX); w.official_ok = true; }
        } else {
            w.alert[0] = (typeof(w.alert[0])){WXA_STORM, 0, 0, 1};
            w.alert[1] = (typeof(w.alert[0])){WXA_WIND, 1, 85, 2};
            w.nalerts = 2;
        }
        ui_set_weather(&w, WXS_OK);
        wsample = w;
    }

    if (shots) {
        ui_boot_set_progress(60); shot(shots, "1_boot");
        ui_show(SCREEN_DESKTOP);  shot(shots, "2_desktop");
        ui_show(SCREEN_PRINTER);
        for (int k = 0; k < 4; k++) { char nm[32]; ui_printer_page(k); snprintf(nm, sizeof(nm), "3_printer_%d", k); shot(shots, nm); }
        ui_printer_page(0);
        ui_show(SCREEN_WEATHER);
        for (int k = 0; k < 6; k++) { char nm[32]; ui_weather_page(k); snprintf(nm, sizeof(nm), "4_weather_%d", k); shot(shots, nm); }
        // Carrusel: de la ultima a la primera hacia delante (con y sin avisos)
        for (int na = 1; na >= 0; na--) {
            weather_t w = wsample;
            if (!na) w.nofficial = w.nalerts = 0;
            ui_set_weather(&w, WXS_OK);
            ui_weather_page(na ? 5 : 4);
            char nm[48];
            snprintf(nm, sizeof(nm), "4c_carrusel_%s_0", na ? "avisos" : "sin"); shot(shots, nm);
            ui_pager_next(app_weather_tv());
            run_ms(150);
            snprintf(nm, sizeof(nm), "4c_carrusel_%s_1", na ? "avisos" : "sin"); shot(shots, nm);
            run_ms(1200);
            snprintf(nm, sizeof(nm), "4c_carrusel_%s_2", na ? "avisos" : "sin"); shot(shots, nm);
            ui_pager_next(app_weather_tv()); run_ms(1200);
            snprintf(nm, sizeof(nm), "4c_carrusel_%s_3", na ? "avisos" : "sin"); shot(shots, nm);
        }
        ui_set_weather(&wsample, WXS_OK);
        ui_weather_page(0);
        // Toque: fija la pagina (marca de pausa); otro toque pasa a la siguiente
        lv_obj_send_event(app_weather_tv(), LV_EVENT_SHORT_CLICKED, NULL); shot(shots, "4d_toque_fija");
        lv_obj_send_event(app_weather_tv(), LV_EVENT_SHORT_CLICKED, NULL); run_ms(1200); shot(shots, "4d_toque_avanza");
        ui_weather_page(0);
        ui_show(SCREEN_POMODORO); shot(shots, "4b_pomodoro");
        ui_show(SCREEN_SETTINGS);
        ui_settings_tab(0);       shot(shots, "5_ajustes_red");
        ui_settings_tab(1);       shot(shots, "6_ajustes_impresora");
        ui_settings_tab(2);       shot(shots, "7_ajustes_pantalla");
        ui_settings_tab(0);       shot(shots, "7b_sistema");
        ui_set_update_status(UPD_AVAILABLE, "0.3.1", 0);       shot(shots, "7c_sistema_nueva");
        ui_set_update_status(UPD_DOWNLOADING, NULL, 40);       shot(shots, "7d_sistema_descarga");
        ui_set_update_status(UPD_ERROR, NULL, 0);              shot(shots, "7e_sistema_error");
        ui_set_update_status(UPD_AVAILABLE, "0.3.1", 0);
        ui_show(SCREEN_DESKTOP);  shot(shots, "7f_escritorio_aviso");
        ui_set_update_status(UPD_IDLE, NULL, 0);
        ui_show(SCREEN_SETTINGS);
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
