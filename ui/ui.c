#include "ui.h"
#include "i18n.h"
#include "sprites.h"
#include <stdio.h>
#include <string.h>

#define W 480
#define H 480
#define MENU_H 22

static const theme_t *th;
static lv_obj_t *scr, *desk, *menu_time;
static lv_obj_t *welcome_win, *progress_win, *info_win;
static lv_obj_t *l_title, *l_name, *l_model, *l_pct, *l_left, *l_layer, *l_nozzle, *l_bed, *l_ends;
static lv_obj_t *bar_fill;
static lv_obj_t *l_status_lbl;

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
    lv_obj_t *m = plain(scr);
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

static void build_welcome(void)
{
    welcome_win = window(scr, 60, 76, 360, 300, th->mono ? NULL : tr(S_WELCOME), NULL);
    lv_obj_t *c = welcome_win;
    lv_image_dsc_t *icon = sprite_happy_desktop(!th->mono, 7);
    lv_obj_t *im = lv_image_create(c);
    lv_image_set_src(im, icon);
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, th->mono ? 30 : 46);
    lv_obj_t *t = label(c, tr(S_WELCOME), th->font_big);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, th->mono ? 160 : 176);
    lv_obj_t *s = label(c, tr(S_WELCOME_SUB), NULL);
    lv_obj_align(s, LV_ALIGN_TOP_MID, 0, th->mono ? 200 : 214);
    lv_obj_t *q = label(c, tr(S_SEARCHING), NULL);
    lv_obj_align(q, LV_ALIGN_TOP_MID, 0, th->mono ? 244 : 254);
}

static void build_progress(void)
{
    static lv_image_dsc_t *fill;
    progress_win = window(scr, 24, 48, 432, 300, tr(S_PRINTING), &l_title);
    lv_obj_t *c = progress_win;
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

    lv_obj_t *dummy;
    row(c, 180, tr(S_REMAINING), &l_left);
    row(c, 204, tr(S_LAYER), &l_layer);
    row(c, 228, tr(S_NOZZLE), &l_nozzle);
    row(c, 252, tr(S_BED), &l_bed);
    (void)dummy;

    info_win = window(scr, 24, 362, 432, 92, NULL, NULL);
    l_ends = label(info_win, "-", NULL);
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
        lv_obj_set_pos(desk, 0, MENU_H);
        lv_obj_set_size(desk, W, H - MENU_H);
        lv_obj_set_style_bg_opa(desk, LV_OPA_TRANSP, 0);
        tile(desk, pattern(2, 2, 0, th->desk_a, th->desk_b));
    }
    build_welcome();
    build_progress();
    build_menu();      // la barra de menus va encima de todo
    ui_show(SCREEN_WELCOME);
}

void ui_show(ui_screen_t s)
{
    const bool w = (s == SCREEN_WELCOME);
    if (w) lv_obj_remove_flag(welcome_win, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(welcome_win, LV_OBJ_FLAG_HIDDEN);
    // Sombras: se ocultan junto a su ventana (la sombra es el hermano anterior).
    lv_obj_t *wsh = lv_obj_get_child(scr, lv_obj_get_index(welcome_win) - 1);
    lv_obj_t *psh = lv_obj_get_child(scr, lv_obj_get_index(progress_win) - 1);
    lv_obj_t *ish = lv_obj_get_child(scr, lv_obj_get_index(info_win) - 1);
    if (w) lv_obj_remove_flag(wsh, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(wsh, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *pw[] = {progress_win, psh, info_win, ish};
    for (int i = 0; i < 4; i++) {
        if (w) lv_obj_add_flag(pw[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(pw[i], LV_OBJ_FLAG_HIDDEN);
    }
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
