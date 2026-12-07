#include "ui.h"
#include "i18n.h"
#include "sprites.h"
#include <stdio.h>
#include <string.h>

#define W 480
#define H 480
#define MENU_H 22

static const theme_t *th;
static lv_obj_t *scr, *desk, *menu, *menu_time;
static lv_obj_t *layers[SCREEN_COUNT];
static lv_obj_t *boot_fill;
static lv_timer_t *boot_timer;
static int boot_pct;
static lv_obj_t *l_title, *l_name, *l_model, *l_pct, *l_left, *l_layer, *l_nozzle, *l_bed, *l_ends;
static lv_obj_t *bar_fill;

// ---------------------------------------------------------------- patrones
// Imagen pequena que LVGL repite (tiled): tramado del escritorio, rayas de la
// barra de titulo, relleno de la barra de progreso. Se crean una vez.
static lv_image_dsc_t *pattern(int w, int h, int mode, lv_color_t a, lv_color_t b)
{
    uint32_t *px = lv_malloc((size_t)w * h * 4);
    lv_image_dsc_t *d = lv_malloc(sizeof(*d));
    lv_memzero(d, sizeof(*d));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            bool first;
            switch (mode) {
            case 0: first = ((x + y) & 1) == 0; break;       // tablero 1x1
            case 1: first = (y & 1) == 0; break;             // rayas horizontales
            default: first = ((x + y) % w) < (w / 2); break; // diagonales
            }
            lv_color_t c = first ? a : b;
            px[y * w + x] = 0xFF000000u | ((uint32_t)c.red << 16) | ((uint32_t)c.green << 8) | c.blue;
        }
    d->header.magic = LV_IMAGE_HEADER_MAGIC;
    d->header.cf = LV_COLOR_FORMAT_ARGB8888;
    d->header.w = w; d->header.h = h; d->header.stride = w * 4;
    d->data_size = (uint32_t)w * h * 4;
    d->data = (const uint8_t *)px;
    return d;
}

static void tile(lv_obj_t *o, const lv_image_dsc_t *img)
{
    lv_obj_set_style_bg_image_src(o, img, 0);
    lv_obj_set_style_bg_image_tiled(o, true, 0);
}

// ---------------------------------------------------------------- helpers
static lv_obj_t *plain(lv_obj_t *parent)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, const char *txt, const lv_font_t *f)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, f ? f : th->font, 0);
    lv_obj_set_style_text_color(l, th->ink, 0);
    lv_label_set_text(l, txt);
    return l;
}

static void on_close(lv_event_t *e) { (void)e; ui_show(SCREEN_DESKTOP); }

// Ventana clasica: sombra, borde, barra de titulo con rayas y casilla de cierre.
// Devuelve el area de contenido.
static lv_obj_t *window(lv_obj_t *parent, int x, int y, int w, int h, const char *title,
                        lv_obj_t **title_label)
{
    static lv_image_dsc_t *stripes;
    if (!stripes) stripes = pattern(1, 2, 1, th->stripe_a, th->stripe_b);

    lv_obj_t *sh = plain(parent);                 // sombra
    lv_obj_set_pos(sh, x + 3, y + 3);
    lv_obj_set_size(sh, w, h);
    if (th->mono) {
        lv_obj_set_style_bg_color(sh, th->ink, 0);
        lv_obj_set_style_bg_opa(sh, LV_OPA_COVER, 0);
    } else {
        lv_obj_set_style_shadow_width(sh, 12, 0);
        lv_obj_set_style_shadow_opa(sh, LV_OPA_50, 0);
        lv_obj_set_style_shadow_color(sh, lv_color_black(), 0);
        lv_obj_set_style_shadow_offset_x(sh, 2, 0);
        lv_obj_set_style_shadow_offset_y(sh, 4, 0);
        lv_obj_set_style_bg_color(sh, th->win_bg, 0);
        lv_obj_set_style_bg_opa(sh, LV_OPA_COVER, 0);
    }

    lv_obj_t *win = plain(parent);
    lv_obj_set_pos(win, x, y);
    lv_obj_set_size(win, w, h);
    lv_obj_set_style_bg_color(win, th->win_bg, 0);
    lv_obj_set_style_bg_opa(win, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(win, th->win_border, 0);
    lv_obj_set_style_border_width(win, th->border, 0);

    if (title) {
        const int tb_h = 22;
        lv_obj_t *tb = plain(win);
        lv_obj_set_pos(tb, 0, 0);
        lv_obj_set_size(tb, w - 2 * th->border, tb_h);
        lv_obj_set_style_border_color(tb, th->win_border, 0);
        lv_obj_set_style_border_width(tb, th->border > 1 ? 2 : 1, 0);
        lv_obj_set_style_border_side(tb, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_t *st = plain(tb);                 // franja rayada
        lv_obj_set_pos(st, 24, 4);
        lv_obj_set_size(st, w - 2 * th->border - 32, tb_h - 9);
        lv_obj_set_style_bg_opa(st, LV_OPA_TRANSP, 0);
        tile(st, stripes);
        lv_obj_t *cb = plain(tb);                 // casilla de cierre
        lv_obj_set_pos(cb, 6, 4);
        lv_obj_set_size(cb, 13, 13);
        lv_obj_set_style_bg_color(cb, th->paper, 0);
        lv_obj_set_style_bg_opa(cb, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(cb, th->win_border, 0);
        lv_obj_set_style_border_width(cb, th->border > 1 ? 2 : 1, 0);
        lv_obj_add_flag(cb, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_ext_click_area(cb, 10);    // dedo, no raton
        lv_obj_add_event_cb(cb, on_close, LV_EVENT_CLICKED, NULL);
        lv_obj_t *tl = label(tb, title, NULL);
        lv_obj_set_style_bg_color(tl, th->title_bg, 0);
        lv_obj_set_style_bg_opa(tl, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_hor(tl, 8, 0);
        lv_obj_align(tl, LV_ALIGN_CENTER, 0, -1);
        if (title_label) *title_label = tl;
    }
    return win;
}

static lv_obj_t *row(lv_obj_t *parent, int y, const char *key, lv_obj_t **val)
{
    lv_obj_t *r = plain(parent);
    lv_obj_set_pos(r, 16, y);
    lv_obj_set_size(r, 432 - 32 - 2 * th->border, 20);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    label(r, key, NULL);
    *val = label(r, "-", NULL);
    return r;
}

// ---------------------------------------------------------------- pantallas
static void build_menu(void)
{
    lv_obj_t *m = menu = plain(scr);
    lv_obj_set_pos(m, 0, 0);
    lv_obj_set_size(m, W, MENU_H);
    lv_obj_set_style_bg_color(m, th->menu_bg, 0);
    lv_obj_set_style_bg_opa(m, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(m, th->menu_line, 0);
    lv_obj_set_style_border_width(m, th->border > 1 ? 2 : 1, 0);
    lv_obj_set_style_border_side(m, LV_BORDER_SIDE_BOTTOM, 0);
    char buf[96];
    snprintf(buf, sizeof(buf), "%s  %s  %s", tr(S_MENU_APP), tr(S_MENU_FILE), tr(S_MENU_VIEW));
    lv_obj_t *l = label(m, buf, NULL);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 10, -1);
    menu_time = label(m, "10:42", NULL);
    lv_obj_align(menu_time, LV_ALIGN_RIGHT_MID, -10, -1);
}

static lv_obj_t *layer(ui_screen_t id)
{
    lv_obj_t *l = plain(scr);
    lv_obj_set_pos(l, 0, 0);
    lv_obj_set_size(l, W, H);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
    layers[id] = l;
    return l;
}

static void boot_tick(lv_timer_t *t)
{
    (void)t;
    boot_pct += 4;                       // ~2,5 s a 100 ms por paso
    ui_boot_set_progress(boot_pct);
    if (boot_pct >= 100) {
        lv_timer_delete(boot_timer);
        boot_timer = NULL;
        ui_show(SCREEN_DESKTOP);
    }
}

static void build_boot(void)
{
    lv_obj_t *l = layer(SCREEN_BOOT);
    lv_obj_t *c = window(l, 100, 110, 280, 250, NULL, NULL);
    lv_obj_t *im = lv_image_create(c);
    lv_image_set_src(im, sprite_icon(ICON_APPLE, !th->mono, 3));
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, 16);
    lv_obj_t *t = label(c, "PrintDesk", NULL);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 130);
    lv_obj_t *s2 = label(c, tr(S_STARTING), NULL);
    lv_obj_align(s2, LV_ALIGN_TOP_MID, 0, 158);

    static lv_image_dsc_t *fill;
    lv_obj_t *bar = plain(c);
    lv_obj_set_pos(bar, 30, 196);
    lv_obj_set_size(bar, 280 - 60 - 2 * th->border, 18);
    lv_obj_set_style_bg_color(bar, th->bar_bg, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bar, th->bar_border, 0);
    lv_obj_set_style_border_width(bar, th->border > 1 ? 2 : 1, 0);
    lv_obj_set_style_pad_all(bar, 2, 0);
    boot_fill = plain(bar);
    lv_obj_set_size(boot_fill, 0, 18 - 2 * (th->border > 1 ? 2 : 1) - 4);
    if (!fill) fill = th->mono ? pattern(2, 2, 0, th->bar_a, th->bar_b)
                               : pattern(12, 12, 2, th->bar_a, th->bar_b);
    tile(boot_fill, fill);
}

static void on_icon(lv_event_t *e)
{
    ui_show((ui_screen_t)(intptr_t)lv_event_get_user_data(e));
}

// Icono del escritorio: dibujo + nombre en una etiqueta con fondo (como en el
// Finder). Toda la caja es pulsable.
static void desk_icon(lv_obj_t *parent, int cx, int cy, icon_id_t icon, str_id_t name, ui_screen_t target)
{
    lv_obj_t *box = plain(parent);
    lv_obj_set_size(box, 170, 110);
    lv_obj_set_pos(box, cx - 85, cy - 55);
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(box, on_icon, LV_EVENT_CLICKED, (void *)(intptr_t)target);
    lv_obj_t *im = lv_image_create(box);
    lv_image_set_src(im, sprite_icon(icon, !th->mono, 2));
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_t *t = label(box, tr(name), NULL);
    lv_obj_set_style_bg_color(t, th->mono ? th->paper : th->desk_a, 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    if (!th->mono) lv_obj_set_style_text_color(t, lv_color_white(), 0);
    lv_obj_set_style_pad_hor(t, 4, 0);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 72);
}

static void build_desktop(void)
{
    lv_obj_t *l = layer(SCREEN_DESKTOP);
    desk_icon(l, 130, 145, ICON_PRINTER, S_APP_PRINTER, SCREEN_PRINTER);
    desk_icon(l, 350, 145, ICON_POMODORO, S_APP_POMODORO, SCREEN_POMODORO);
    desk_icon(l, 130, 330, ICON_WEATHER, S_APP_WEATHER, SCREEN_WEATHER);
    desk_icon(l, 350, 330, ICON_SETTINGS, S_APP_SETTINGS, SCREEN_SETTINGS);
}

// Apps aun sin hacer: ventana con su icono y «Muy pronto».
static void build_placeholder(ui_screen_t id, icon_id_t icon, str_id_t name)
{
    lv_obj_t *l = layer(id);
    lv_obj_t *c = window(l, 40, 60, 400, 360, tr(name), NULL);
    lv_obj_t *im = lv_image_create(c);
    lv_image_set_src(im, sprite_icon(icon, !th->mono, 3));
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, 70);
    lv_obj_t *t = label(c, tr(S_SOON), NULL);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 200);
}

static void build_progress(void)
{
    static lv_image_dsc_t *fill;
    lv_obj_t *lay = layer(SCREEN_PRINTER);
    lv_obj_t *c = window(lay, 24, 48, 432, 300, tr(S_PRINTING), &l_title);
    lv_obj_t *ic = lv_image_create(c);
    lv_image_set_src(ic, sprite_document(3));
    lv_obj_set_pos(ic, 12, 34);
    l_name = label(c, "-", NULL);
    lv_obj_set_pos(l_name, 70, 44);
    l_model = label(c, "-", NULL);
    lv_obj_set_pos(l_model, 70, 66);

    lv_obj_t *cap = label(c, tr(S_PROGRESS), NULL);
    lv_obj_set_pos(cap, 16, 106);
    l_pct = label(c, "0%", th->font_big);
    lv_obj_align(l_pct, LV_ALIGN_TOP_RIGHT, -16, 96);

    lv_obj_t *bar = plain(c);                       // barra de progreso
    lv_obj_set_pos(bar, 16, 136);
    lv_obj_set_size(bar, 432 - 32 - 2 * th->border, 24);
    lv_obj_set_style_bg_color(bar, th->bar_bg, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bar, th->bar_border, 0);
    lv_obj_set_style_border_width(bar, th->border > 1 ? 2 : 1, 0);
    lv_obj_set_style_pad_all(bar, 2, 0);
    bar_fill = plain(bar);
    lv_obj_set_pos(bar_fill, 0, 0);
    lv_obj_set_size(bar_fill, 0, 24 - 2 * (th->border > 1 ? 2 : 1) - 4);
    if (!fill) fill = th->mono ? pattern(2, 2, 0, th->bar_a, th->bar_b)
                               : pattern(12, 12, 2, th->bar_a, th->bar_b);
    tile(bar_fill, fill);
    lv_obj_set_style_bg_opa(bar_fill, LV_OPA_TRANSP, 0);
    if (!th->mono) {
        lv_obj_set_style_border_color(bar_fill, th->bar_border, 0);
        lv_obj_set_style_border_width(bar_fill, 1, 0);
    }

    row(c, 180, tr(S_REMAINING), &l_left);
    row(c, 204, tr(S_LAYER), &l_layer);
    row(c, 228, tr(S_NOZZLE), &l_nozzle);
    row(c, 252, tr(S_BED), &l_bed);

    lv_obj_t *info = window(lay, 24, 362, 432, 92, NULL, NULL);
    l_ends = label(info, "-", NULL);
    lv_obj_align(l_ends, LV_ALIGN_LEFT_MID, 12, 0);
}

// ---------------------------------------------------------------- API
void ui_init(theme_id_t id)
{
    th = theme_get(id);
    scr = lv_screen_active();
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(scr, th->desk_a, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    if (th->mono) {                                 // escritorio con tramado
        desk = plain(scr);
        lv_obj_set_pos(desk, 0, 0);       // tambien bajo la barra de menus (oculta al arrancar)
        lv_obj_set_size(desk, W, H);
        lv_obj_set_style_bg_opa(desk, LV_OPA_TRANSP, 0);
        tile(desk, pattern(2, 2, 0, th->desk_a, th->desk_b));
    }
    build_boot();
    build_desktop();
    build_progress();
    build_placeholder(SCREEN_POMODORO, ICON_POMODORO, S_APP_POMODORO);
    build_placeholder(SCREEN_WEATHER, ICON_WEATHER, S_APP_WEATHER);
    build_placeholder(SCREEN_SETTINGS, ICON_SETTINGS, S_APP_SETTINGS);
    build_menu();      // la barra de menus va encima de todo
    ui_show(SCREEN_BOOT);
    boot_timer = lv_timer_create(boot_tick, 100, NULL);
}

void ui_boot_set_progress(int pct)
{
    if (pct > 100) pct = 100;
    boot_pct = pct;
    const int b = th->border > 1 ? 2 : 1;
    lv_obj_set_width(boot_fill, (280 - 60 - 2 * th->border - 2 * b - 4) * pct / 100);
}

void ui_show(ui_screen_t s)
{
    if (s != SCREEN_BOOT && boot_timer) { lv_timer_delete(boot_timer); boot_timer = NULL; }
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
    char b[96];
    snprintf(b, sizeof(b), "%02d:%02d", hour, minute);
    lv_label_set_text(menu_time, b);

    const str_id_t st = p->state == PRN_PAUSED ? S_PAUSED : p->state == PRN_FINISHED ? S_FINISHED
                      : p->state == PRN_FAILED ? S_FAILED : p->state == PRN_IDLE ? S_IDLE
                      : p->state == PRN_OFFLINE ? S_OFFLINE : S_PRINTING;
    lv_label_set_text(l_title, tr(st));
    lv_label_set_text(l_name, p->name);
    snprintf(b, sizeof(b), "Bambu Lab %s", p->model);
    lv_label_set_text(l_model, b);
    snprintf(b, sizeof(b), "%d%%", p->percent);
    lv_label_set_text(l_pct, b);
    const int inner = 432 - 32 - 2 * th->border - 2 * (th->border > 1 ? 2 : 1) - 4;
    lv_obj_set_width(bar_fill, inner * p->percent / 100);
    snprintf(b, sizeof(b), "%d h %02d min", p->remaining_min / 60, p->remaining_min % 60);
    lv_label_set_text(l_left, b);
    snprintf(b, sizeof(b), "%d / %d", p->layer, p->total_layers);
    lv_label_set_text(l_layer, b);
    snprintf(b, sizeof(b), "%d / %d C", p->nozzle, p->nozzle_target);
    lv_label_set_text(l_nozzle, b);
    snprintf(b, sizeof(b), "%d / %d C", p->bed, p->bed_target);
    lv_label_set_text(l_bed, b);
    const int end = (hour * 60 + minute + p->remaining_min) % (24 * 60);
    snprintf(b, sizeof(b), "%s %02d:%02d", tr(S_ENDS_AT), end / 60, end % 60);
    lv_label_set_text(l_ends, b);
}
