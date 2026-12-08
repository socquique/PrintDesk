#include "ui_internal.h"
#include "i18n.h"
#include "sprites.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *scr, *menu, *menu_time, *menu_temp, *settings_name;
static char menu_temp_txt[16], menu_batt_txt[24];
static lv_obj_t *menu_batt, *sleep_shield;
static lv_obj_t *layers[SCREEN_COUNT];
static lv_obj_t *boot_fill;
static lv_timer_t *boot_timer;
static int boot_pct;
static lv_image_dsc_t *bar_pattern;      // relleno de las barras de progreso (por tema)

static settings_t g_set;
static ui_screen_t g_screen = SCREEN_BOOT;
static lv_timer_t *auto_timer;
static int auto_count;

// Avance automatico de paginas en Impresora y Tiempo (Ajustes > Pantalla)
void ui_autoplay_touch(void) { auto_count = 0; }
bool ui_autoplay_on(void) { return g_set.autoplay_s != 0; }

static void auto_tick(lv_timer_t *t)
{
    (void)t;
    if (!g_set.autoplay_s || (g_screen != SCREEN_PRINTER && g_screen != SCREEN_WEATHER)) { auto_count = 0; return; }
    if (++auto_count < g_set.autoplay_s) return;
    auto_count = 0;
    lv_obj_t *tv = g_screen == SCREEN_PRINTER ? app_printer_tv() : app_weather_tv();
    if (tv && !ui_pager_paused(tv)) ui_pager_next(tv);
}
static ui_settings_cb_t g_on_change;
static printer_state_t g_last;
static int g_hour, g_min;
static bool g_have_state;

lv_obj_t *ui_progress_bar(lv_obj_t *parent, int x, int y, int w, int h)
{
    if (!bar_pattern) bar_pattern = th->mono ? ui_pattern(2, 2, 0, th->bar_a, th->bar_b)
                                             : ui_pattern(12, 12, 2, th->bar_a, th->bar_b);
    lv_obj_t *bar = ui_plain(parent);
    lv_obj_set_pos(bar, x, y);
    lv_obj_set_size(bar, w, h);
    lv_obj_set_style_bg_color(bar, th->bar_bg, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bar, th->bar_border, 0);
    lv_obj_set_style_border_width(bar, ui_line(), 0);
    lv_obj_set_style_pad_all(bar, 2, 0);
    lv_obj_t *fill = ui_plain(bar);
    lv_obj_set_size(fill, 0, h - 2 * ui_line() - 4);
    ui_tile(fill, bar_pattern);
    if (!th->mono) {
        lv_obj_set_style_border_color(fill, th->bar_border, 0);
        lv_obj_set_style_border_width(fill, 1, 0);
    }
    return fill;
}

// ---------------------------------------------------------------- pantallas
// Hora a la derecha; a su izquierda la temperatura y luego la bateria.
static void menu_relayout(void)
{
    if (!menu_time) return;
    lv_obj_align_to(menu_temp, menu_time, LV_ALIGN_OUT_LEFT_MID, -12, 0);
    lv_obj_t *ref = menu_temp_txt[0] ? menu_temp : menu_time;
    lv_obj_align_to(menu_batt, ref, LV_ALIGN_OUT_LEFT_MID, -12, 0);
}

static void build_menu(void)
{
    lv_obj_t *m = menu = ui_plain(scr);
    lv_obj_set_pos(m, 0, 0);
    lv_obj_set_size(m, UI_W, UI_MENU_H);
    lv_obj_set_style_bg_color(m, th->menu_bg, 0);
    lv_obj_set_style_bg_opa(m, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(m, th->menu_line, 0);
    lv_obj_set_style_border_width(m, ui_line(), 0);
    lv_obj_set_style_border_side(m, LV_BORDER_SIDE_BOTTOM, 0);
    char buf[96];
    snprintf(buf, sizeof(buf), "%s", tr(S_MENU_APP));   // sin «Archivo»: no hacia nada y chocaba con la bateria (Quique)
    lv_obj_t *l = ui_label(m, buf, NULL);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 10, -1);
    menu_time = ui_label(m, "--:--", NULL);
    lv_obj_align(menu_time, LV_ALIGN_RIGHT_MID, -10, -1);
    // Temperatura con Montserrat: unscii no tiene el simbolo de grado.
    menu_temp = ui_label(m, menu_temp_txt, &lv_font_montserrat_16);
    // Bateria: simbolo de pila de Montserrat y porcentaje; oculta sin bateria.
    menu_batt = ui_label(m, menu_batt_txt, &lv_font_montserrat_16);
    menu_relayout();
}

lv_obj_t *ui_layer(ui_screen_t id)
{
    lv_obj_t *l = ui_plain(scr);
    lv_obj_set_pos(l, 0, 0);
    lv_obj_set_size(l, UI_W, UI_H);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
    layers[id] = l;
    return l;
}

static void boot_tick(lv_timer_t *t)
{
    (void)t;
    boot_pct += 4;                       // ~2,5 s a 100 ms por paso
    ui_boot_set_progress(boot_pct);
    if (boot_pct >= 100) ui_show(SCREEN_DESKTOP);
}

static void build_boot(void)
{
    lv_obj_t *l = ui_layer(SCREEN_BOOT);
    lv_obj_t *c = ui_window(l, 100, 110, 280, 250, NULL, NULL);
    lv_obj_t *im = lv_image_create(c);
    lv_image_set_src(im, ui_keep(sprite_icon(ICON_APPLE, !th->mono, 3)));
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, 16);
    lv_obj_t *t = ui_label(c, "PrintDesk", NULL);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 130);
    lv_obj_t *s2 = ui_label(c, tr(S_STARTING), NULL);
    lv_obj_align(s2, LV_ALIGN_TOP_MID, 0, 158);
    boot_fill = ui_progress_bar(c, 30, 196, 280 - 60 - 2 * th->border, 18);
}

static void on_icon(lv_event_t *e)
{
    ui_show((ui_screen_t)(intptr_t)lv_event_get_user_data(e));
}

// Icono del escritorio: dibujo + nombre en una etiqueta con fondo (como en el
// Finder). Toda la caja es pulsable.
static lv_obj_t *desk_icon(lv_obj_t *parent, int cx, int cy, icon_id_t icon, str_id_t name, ui_screen_t target)
{
    lv_obj_t *box = ui_plain(parent);
    lv_obj_set_size(box, 210, 110);   // cabe «Settings (1)»
    lv_obj_set_pos(box, cx - 105, cy - 55);
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(box, on_icon, LV_EVENT_CLICKED, (void *)(intptr_t)target);
    lv_obj_t *im = lv_image_create(box);
    lv_image_set_src(im, ui_keep(sprite_icon(icon, !th->mono, 2)));
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_t *t = ui_label(box, tr(name), NULL);
    lv_obj_set_style_bg_color(t, th->mono ? th->paper : th->desk_a, 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    if (!th->mono) lv_obj_set_style_text_color(t, lv_color_white(), 0);
    lv_obj_set_style_pad_hor(t, 4, 0);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 72);
    return t;
}

// «Ajustes (1)» en el escritorio mientras haya una version nueva por instalar.
void ui_desktop_refresh_badge(void)
{
    if (!settings_name) return;
    if (app_settings_update_ready()) lv_label_set_text_fmt(settings_name, "%s (1)", tr(S_APP_SETTINGS));
    else lv_label_set_text(settings_name, tr(S_APP_SETTINGS));
}

static void build_desktop(void)
{
    lv_obj_t *l = ui_layer(SCREEN_DESKTOP);
    desk_icon(l, 130, 145, ICON_PRINTER, S_APP_PRINTER, SCREEN_PRINTER);
    desk_icon(l, 350, 145, ICON_POMODORO, S_APP_POMODORO, SCREEN_POMODORO);
    desk_icon(l, 130, 330, ICON_WEATHER, S_APP_WEATHER, SCREEN_WEATHER);
    settings_name = desk_icon(l, 350, 330, ICON_SETTINGS, S_APP_SETTINGS, SCREEN_SETTINGS);
    ui_desktop_refresh_badge();
}

// Fondo y pantalla de arranque con el tema y el idioma de g_set.
static void build_base(void)
{
    th = theme_get((theme_id_t)g_set.theme);
    i18n_set_lang((lang_t)g_set.lang);
    scr = lv_screen_active();
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, th->desk_a, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_image_src(scr, NULL, 0);
    if (th->mono) {                       // escritorio con tramado, tambien bajo la barra de menus
        lv_obj_t *desk = ui_plain(scr);
        lv_obj_set_size(desk, UI_W, UI_H);
        ui_desk_bg(desk);
    }
    build_boot();
}

// El resto: escritorio, apps y barra de menus.
static void build_rest(void)
{
    build_desktop();
    app_printer_build();
    app_pomodoro_build();
    app_weather_build();
    app_settings_build();
    build_menu();      // la barra de menus va encima de todo
    if (g_have_state) ui_update(&g_last, g_hour, g_min);
}

static void build_all(void) { build_base(); build_rest(); }
static bool g_splashed;

// ---------------------------------------------------------------- API
void ui_splash(const settings_t *s)
{
    g_set = *s;
    build_base();
    ui_boot_set_progress(0);
    g_splashed = true;
}

void ui_init(const settings_t *s, ui_settings_cb_t on_change)
{
    g_set = *s;
    g_on_change = on_change;
    if (!g_splashed) build_base();
    build_rest();
    ui_show(SCREEN_BOOT);
    boot_pct = 0;
    boot_timer = lv_timer_create(boot_tick, 100, NULL);
    if (!auto_timer) auto_timer = lv_timer_create(auto_tick, 1000, NULL);
}

const settings_t *ui_settings(void) { return &g_set; }

// Guarda y, si cambia el aspecto, rehace la interfaz y vuelve a Ajustes.
static settings_t g_pending;
static void rebuild_async(void *p)
{
    (void)p;
    lv_obj_clean(lv_screen_active());
    settings_name = menu_time = menu_temp = menu_batt = NULL;
    ui_free_kept();
    bar_pattern = NULL;
    app_settings_reset();
    app_weather_reset();
    app_printer_reset();
    g_set = g_pending;
    build_all();
    ui_show(SCREEN_SETTINGS);
    ui_settings_tab(2);
}

void ui_settings_apply(const settings_t *s)
{
    const bool look = s->theme != g_set.theme || s->lang != g_set.lang;
    if (g_on_change) g_on_change(s);
    if (!look) { g_set = *s; return; }
    // No se puede borrar el objeto que esta atendiendo el evento: se hace luego.
    g_pending = *s;
    lv_async_call(rebuild_async, NULL);
}

void ui_boot_set_progress(int pct)
{
    if (pct > 100) pct = 100;
    boot_pct = pct;
    lv_obj_set_width(boot_fill, (280 - 60 - 2 * th->border - 2 * ui_line() - 4) * pct / 100);
}

void ui_show(ui_screen_t s)
{
    if (s != SCREEN_BOOT && boot_timer) { lv_timer_delete(boot_timer); boot_timer = NULL; }
    g_screen = s;
    auto_count = 0;
    if (s != SCREEN_SETTINGS) {       // al salir de Ajustes se cierran teclado y QR
        ui_settings_edit(-1);
        ui_settings_phone(false);
    }
    for (int i = 0; i < SCREEN_COUNT; i++) {
        if (i == (int)s) lv_obj_remove_flag(layers[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(layers[i], LV_OBJ_FLAG_HIDDEN);
    }
    // En el arranque no hay barra de menus, como en los Mac de verdad.
    if (s == SCREEN_BOOT) lv_obj_add_flag(menu, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(menu, LV_OBJ_FLAG_HIDDEN);
}

void ui_update(const printer_state_t *p, int hour, int minute)
{
    g_last = *p; g_hour = hour; g_min = minute; g_have_state = true;
    char b[96];
    if (hour < 0) lv_label_set_text(menu_time, "--:--");
    else { snprintf(b, sizeof(b), "%02d:%02d", hour, minute); lv_label_set_text(menu_time, b); }

    app_printer_update(p, hour, minute);
}

void ui_menu_set_temp(const char *txt)
{
    snprintf(menu_temp_txt, sizeof(menu_temp_txt), "%s", txt);
    if (!menu_temp) return;
    lv_label_set_text(menu_temp, menu_temp_txt);
    menu_relayout();
}

void ui_set_battery(int pct, bool external)
{
    if (pct < 0) {
        // Con USB y sin carga en curso no se sabe si hay bateria: solo el rayo.
        snprintf(menu_batt_txt, sizeof(menu_batt_txt), "%s", external ? LV_SYMBOL_CHARGE : "");
    } else {
        if (pct > 100) pct = 100;
        const char *sym = external ? LV_SYMBOL_CHARGE
                        : pct >= 90 ? LV_SYMBOL_BATTERY_FULL : pct >= 65 ? LV_SYMBOL_BATTERY_3
                        : pct >= 40 ? LV_SYMBOL_BATTERY_2 : pct >= 15 ? LV_SYMBOL_BATTERY_1 : LV_SYMBOL_BATTERY_EMPTY;
        snprintf(menu_batt_txt, sizeof(menu_batt_txt), "%s %d%%", sym, pct);
    }
    if (!menu_batt) return;
    lv_label_set_text(menu_batt, menu_batt_txt);
    menu_relayout();
}

// Suspension: la plataforma apaga la retroiluminacion; aqui un escudo negro
// encima de todo tapa la imagen y se traga los toques.
void ui_set_asleep(bool asleep)
{
    if (asleep && !sleep_shield) {
        sleep_shield = lv_obj_create(lv_layer_top());
        lv_obj_remove_style_all(sleep_shield);
        lv_obj_set_size(sleep_shield, UI_W, UI_H);
        // Negro opaco: aunque la retroiluminacion deje algo de luz, no se ve nada.
        lv_obj_set_style_bg_color(sleep_shield, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(sleep_shield, LV_OPA_COVER, 0);
        lv_obj_add_flag(sleep_shield, LV_OBJ_FLAG_CLICKABLE);
    } else if (!asleep && sleep_shield) {
        lv_obj_delete(sleep_shield);
        sleep_shield = NULL;
    }
}
