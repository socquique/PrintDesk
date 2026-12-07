#include "ui_internal.h"

const theme_t *th;

// ---------------------------------------------------------------- memoria
#define MAX_KEPT 64
static lv_image_dsc_t *kept[MAX_KEPT];
static int nkept;
static lv_image_dsc_t *stripes;      // rayas de la barra de titulo (por tema)
static lv_image_dsc_t *desk_dither;  // tramado del escritorio de 1984

lv_image_dsc_t *ui_keep(lv_image_dsc_t *d)
{
    if (nkept < MAX_KEPT) kept[nkept++] = d;
    else LV_LOG_WARN("ui_keep: tabla llena, se pierde memoria");
    return d;
}

void ui_free_kept(void)
{
    for (int i = 0; i < nkept; i++) {
        lv_free((void *)kept[i]->data);
        lv_free(kept[i]);
    }
    nkept = 0;
    stripes = NULL;
    desk_dither = NULL;
}

// ---------------------------------------------------------------- patrones
// Imagen pequena que LVGL repite (tiled): tramado del escritorio, rayas de la
// barra de titulo, relleno de la barra de progreso.
lv_image_dsc_t *ui_pattern(int w, int h, int mode, lv_color_t a, lv_color_t b)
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
    return ui_keep(d);
}

void ui_tile(lv_obj_t *o, const lv_image_dsc_t *img)
{
    lv_obj_set_style_bg_image_src(o, img, 0);
    lv_obj_set_style_bg_image_tiled(o, true, 0);
}

int ui_line(void) { return th->border > 1 ? 2 : 1; }

// ---------------------------------------------------------------- helpers
lv_obj_t *ui_plain(lv_obj_t *parent)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

lv_obj_t *ui_label(lv_obj_t *parent, const char *txt, const lv_font_t *f)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, f ? f : th->font, 0);
    lv_obj_set_style_text_color(l, th->ink, 0);
    lv_label_set_text(l, txt);
    return l;
}

static void on_close(lv_event_t *e) { (void)e; ui_show(SCREEN_DESKTOP); }

// Ventana clasica: sombra, borde, barra de titulo con rayas y casilla de cierre
// (vuelve al escritorio). Devuelve la ventana; el contenido empieza en y=22.
lv_obj_t *ui_window(lv_obj_t *parent, int x, int y, int w, int h, const char *title,
                    lv_obj_t **title_label)
{
    if (!stripes) stripes = ui_pattern(1, 2, 1, th->stripe_a, th->stripe_b);

    lv_obj_t *sh = ui_plain(parent);                 // sombra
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

    lv_obj_t *win = ui_plain(parent);
    lv_obj_set_pos(win, x, y);
    lv_obj_set_size(win, w, h);
    lv_obj_set_style_bg_color(win, th->win_bg, 0);
    lv_obj_set_style_bg_opa(win, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(win, th->win_border, 0);
    lv_obj_set_style_border_width(win, th->border, 0);

    if (title) {
        const int tb_h = 22;
        lv_obj_t *tb = ui_plain(win);
        lv_obj_set_pos(tb, 0, 0);
        lv_obj_set_size(tb, w - 2 * th->border, tb_h);
        lv_obj_set_style_border_color(tb, th->win_border, 0);
        lv_obj_set_style_border_width(tb, ui_line(), 0);
        lv_obj_set_style_border_side(tb, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_t *st = ui_plain(tb);                 // franja rayada
        lv_obj_set_pos(st, 24, 4);
        lv_obj_set_size(st, w - 2 * th->border - 32, tb_h - 9);
        lv_obj_set_style_bg_opa(st, LV_OPA_TRANSP, 0);
        ui_tile(st, stripes);
        lv_obj_t *cb = ui_plain(tb);                 // casilla de cierre
        lv_obj_set_pos(cb, 6, 4);
        lv_obj_set_size(cb, 13, 13);
        lv_obj_set_style_bg_color(cb, th->paper, 0);
        lv_obj_set_style_bg_opa(cb, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(cb, th->win_border, 0);
        lv_obj_set_style_border_width(cb, ui_line(), 0);
        // Zona tactil para cerrar: la casilla se ve pequena (como en el Mac),
        // pero se pulsa toda la esquina izquierda de la barra (dedo, no raton).
        lv_obj_t *hit = ui_plain(win);
        lv_obj_set_pos(hit, 0, 0);
        lv_obj_set_size(hit, 64, 30);
        lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(hit, on_close, LV_EVENT_CLICKED, NULL);
        lv_obj_t *tl = ui_label(tb, title, NULL);
        lv_obj_set_style_bg_color(tl, th->title_bg, 0);
        lv_obj_set_style_bg_opa(tl, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_hor(tl, 8, 0);
        lv_obj_align(tl, LV_ALIGN_CENTER, 0, -1);
        if (title_label) *title_label = tl;
    }
    return win;
}

lv_obj_t *ui_button(lv_obj_t *parent, const char *txt, lv_event_cb_t cb, void *user)
{
    lv_obj_t *b = ui_plain(parent);
    lv_obj_set_size(b, LV_SIZE_CONTENT, 30);
    lv_obj_set_style_pad_hor(b, 8, 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_border_color(b, th->win_border, 0);
    lv_obj_set_style_border_width(b, ui_line(), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    if (!th->mono) {
        lv_obj_set_style_bg_color(b, lv_color_hex(0xF4F4F4), 0);
        lv_obj_set_style_bg_grad_color(b, lv_color_hex(0xBBBBBB), 0);
        lv_obj_set_style_bg_grad_dir(b, LV_GRAD_DIR_VER, 0);
    } else {
        lv_obj_set_style_bg_color(b, th->paper, 0);
    }
    // Pulsado: invertido (como en 1984) o azul (Platinum)
    lv_obj_set_style_bg_color(b, th->mono ? th->ink : lv_color_hex(0x5C8FE0), LV_STATE_PRESSED);
    lv_obj_set_style_bg_grad_dir(b, LV_GRAD_DIR_NONE, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(b, th->mono ? th->ink : lv_color_hex(0x5C8FE0), LV_STATE_CHECKED);
    lv_obj_set_style_bg_grad_dir(b, LV_GRAD_DIR_NONE, LV_STATE_CHECKED);
    // El color del texto lo hereda la etiqueta del boton, asi cambia con su estado.
    lv_obj_set_style_text_color(b, th->ink, 0);
    lv_obj_set_style_text_color(b, th->mono ? th->paper : lv_color_white(), LV_STATE_PRESSED);
    lv_obj_set_style_text_color(b, th->mono ? th->paper : lv_color_white(), LV_STATE_CHECKED);
    lv_obj_t *l = ui_label(b, txt, NULL);
    lv_obj_remove_local_style_prop(l, LV_STYLE_TEXT_COLOR, 0);
    lv_obj_center(l);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(b, 4);
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
    return b;
}

void ui_button_set_selected(lv_obj_t *btn, bool sel)
{
    if (sel) lv_obj_add_state(btn, LV_STATE_CHECKED);
    else lv_obj_remove_state(btn, LV_STATE_CHECKED);
}

void ui_desk_bg(lv_obj_t *o)
{
    lv_obj_set_style_bg_color(o, th->desk_a, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    if (th->mono) {
        if (!desk_dither) desk_dither = ui_pattern(2, 2, 0, th->desk_a, th->desk_b);
        ui_tile(o, desk_dither);
    }
}
