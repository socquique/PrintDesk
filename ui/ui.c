#include "ui_internal.h"
#include "i18n.h"
#include "sprites.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *scr, *menu, *menu_time;
static lv_obj_t *layers[SCREEN_COUNT];
static lv_obj_t *boot_fill;
static lv_timer_t *boot_timer;
static int boot_pct;
static lv_obj_t *l_title, *l_name, *l_model, *l_pct, *l_left, *l_layer, *l_nozzle, *l_bed, *l_ends;
static lv_obj_t *bar_fill;
static lv_image_dsc_t *bar_pattern;      // relleno de las barras de progreso (por tema)

static settings_t g_set;
static ui_settings_cb_t g_on_change;
static printer_state_t g_last;
static int g_hour, g_min;
static bool g_have_state;

// ---------------------------------------------------------------- piezas
static lv_obj_t *row(lv_obj_t *parent, int y, const char *key, lv_obj_t **val)
{
    lv_obj_t *r = ui_plain(parent);
    lv_obj_set_pos(r, 16, y);
    lv_obj_set_size(r, 432 - 32 - 2 * th->border, 20);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_label(r, key, NULL);
    *val = ui_label(r, "-", NULL);
    return r;
}

static lv_obj_t *progress_bar(lv_obj_t *parent, int x, int y, int w, int h)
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
    snprintf(buf, sizeof(buf), "%s  %s  %s", tr(S_MENU_APP), tr(S_MENU_FILE), tr(S_MENU_VIEW));
    lv_obj_t *l = ui_label(m, buf, NULL);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 10, -1);
    menu_time = ui_label(m, "--:--", NULL);
    lv_obj_align(menu_time, LV_ALIGN_RIGHT_MID, -10, -1);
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
    boot_fill = progress_bar(c, 30, 196, 280 - 60 - 2 * th->border, 18);
}

static void on_icon(lv_event_t *e)
{
    ui_show((ui_screen_t)(intptr_t)lv_event_get_user_data(e));
}

// Icono del escritorio: dibujo + nombre en una etiqueta con fondo (como en el
// Finder). Toda la caja es pulsable.
static void desk_icon(lv_obj_t *parent, int cx, int cy, icon_id_t icon, str_id_t name, ui_screen_t target)
{
    lv_obj_t *box = ui_plain(parent);
    lv_obj_set_size(box, 170, 110);
    lv_obj_set_pos(box, cx - 85, cy - 55);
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
}

static void build_desktop(void)
{
    lv_obj_t *l = ui_layer(SCREEN_DESKTOP);
    desk_icon(l, 130, 145, ICON_PRINTER, S_APP_PRINTER, SCREEN_PRINTER);
    desk_icon(l, 350, 145, ICON_POMODORO, S_APP_POMODORO, SCREEN_POMODORO);
    desk_icon(l, 130, 330, ICON_WEATHER, S_APP_WEATHER, SCREEN_WEATHER);
    desk_icon(l, 350, 330, ICON_SETTINGS, S_APP_SETTINGS, SCREEN_SETTINGS);
}

// Apps aun sin hacer: ventana con su icono y «Muy pronto».
static void build_placeholder(ui_screen_t id, icon_id_t icon, str_id_t name)
{
    lv_obj_t *l = ui_layer(id);
    lv_obj_t *c = ui_window(l, 40, 60, 400, 360, tr(name), NULL);
    lv_obj_t *im = lv_image_create(c);
    lv_image_set_src(im, ui_keep(sprite_icon(icon, !th->mono, 3)));
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, 70);
    lv_obj_t *t = ui_label(c, tr(S_SOON), NULL);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 200);
}

static void build_progress(void)
{
    lv_obj_t *lay = ui_layer(SCREEN_PRINTER);
    lv_obj_t *c = ui_window(lay, 24, 48, 432, 300, tr(S_PRINTING), &l_title);
    lv_obj_t *ic = lv_image_create(c);
    lv_image_set_src(ic, ui_keep(sprite_document(3)));
    lv_obj_set_pos(ic, 12, 34);
    l_name = ui_label(c, "-", NULL);
    lv_obj_set_pos(l_name, 70, 44);
    l_model = ui_label(c, "-", NULL);
    lv_obj_set_pos(l_model, 70, 66);

    lv_obj_t *cap = ui_label(c, tr(S_PROGRESS), NULL);
    lv_obj_set_pos(cap, 16, 106);
    l_pct = ui_label(c, "0%", th->font_big);
    lv_obj_align(l_pct, LV_ALIGN_TOP_RIGHT, -16, 96);
    bar_fill = progress_bar(c, 16, 136, 432 - 32 - 2 * th->border, 24);

    row(c, 180, tr(S_REMAINING), &l_left);
    row(c, 204, tr(S_LAYER), &l_layer);
    row(c, 228, tr(S_NOZZLE), &l_nozzle);
    row(c, 252, tr(S_BED), &l_bed);

    lv_obj_t *info = ui_window(lay, 24, 362, 432, 92, NULL, NULL);
    l_ends = ui_label(info, "-", NULL);
    lv_obj_align(l_ends, LV_ALIGN_LEFT_MID, 12, 0);
}

// Crea toda la interfaz con el tema y el idioma de g_set.
static void build_all(void)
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
    build_desktop();
    build_progress();
    build_placeholder(SCREEN_POMODORO, ICON_POMODORO, S_APP_POMODORO);
    build_placeholder(SCREEN_WEATHER, ICON_WEATHER, S_APP_WEATHER);
    app_settings_build();
    build_menu();      // la barra de menus va encima de todo
    if (g_have_state) ui_update(&g_last, g_hour, g_min);
}

// ---------------------------------------------------------------- API
void ui_init(const settings_t *s, ui_settings_cb_t on_change)
{
    g_set = *s;
    g_on_change = on_change;
    build_all();
    ui_show(SCREEN_BOOT);
    boot_pct = 0;
    boot_timer = lv_timer_create(boot_tick, 100, NULL);
}

const settings_t *ui_settings(void) { return &g_set; }

// Guarda y, si cambia el aspecto, rehace la interfaz y vuelve a Ajustes.
static settings_t g_pending;
static void rebuild_async(void *p)
{
    (void)p;
    lv_obj_clean(lv_screen_active());
    ui_free_kept();
    bar_pattern = NULL;
    app_settings_reset();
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

    const str_id_t st = p->state == PRN_PAUSED ? S_PAUSED : p->state == PRN_FINISHED ? S_FINISHED
                      : p->state == PRN_FAILED ? S_FAILED : p->state == PRN_IDLE ? S_IDLE
                      : p->state == PRN_OFFLINE ? S_OFFLINE : S_PRINTING;
    lv_label_set_text(l_title, tr(st));
    lv_label_set_text(l_name, p->name[0] ? p->name : "-");
    snprintf(b, sizeof(b), "Bambu Lab %s", p->model);
    lv_label_set_text(l_model, b);
    snprintf(b, sizeof(b), "%d%%", p->percent);
    lv_label_set_text(l_pct, b);
    const int inner = 432 - 32 - 2 * th->border - 2 * ui_line() - 4;
    lv_obj_set_width(bar_fill, inner * p->percent / 100);
    snprintf(b, sizeof(b), "%d h %02d min", p->remaining_min / 60, p->remaining_min % 60);
    lv_label_set_text(l_left, b);
    snprintf(b, sizeof(b), "%d / %d", p->layer, p->total_layers);
    lv_label_set_text(l_layer, b);
    snprintf(b, sizeof(b), "%d / %d C", p->nozzle, p->nozzle_target);
    lv_label_set_text(l_nozzle, b);
    snprintf(b, sizeof(b), "%d / %d C", p->bed, p->bed_target);
    lv_label_set_text(l_bed, b);
    if (hour >= 0 && (p->state == PRN_RUNNING || p->state == PRN_PAUSED)) {
        const int end = (hour * 60 + minute + p->remaining_min) % (24 * 60);
        snprintf(b, sizeof(b), "%s %02d:%02d", tr(S_ENDS_AT), end / 60, end % 60);
        lv_label_set_text(l_ends, b);
    } else {
        lv_label_set_text(l_ends, tr(st));
    }
}
