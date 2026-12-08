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
        const int tb_h = UI_TITLE_H;
        lv_obj_t *tb = ui_plain(win);
        lv_obj_set_pos(tb, 0, 0);
        lv_obj_set_size(tb, w - 2 * th->border, tb_h);
        lv_obj_set_style_border_color(tb, th->win_border, 0);
        lv_obj_set_style_border_width(tb, ui_line(), 0);
        lv_obj_set_style_border_side(tb, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_t *st = ui_plain(tb);                 // franja rayada
        lv_obj_set_pos(st, 36, 6);
        lv_obj_set_size(st, w - 2 * th->border - 44, tb_h - 13);
        lv_obj_set_style_bg_opa(st, LV_OPA_TRANSP, 0);
        ui_tile(st, stripes);
        lv_obj_t *cb = ui_plain(tb);                 // casilla de cierre
        lv_obj_set_pos(cb, 8, 4);
        lv_obj_set_size(cb, 20, 20);
        lv_obj_set_style_bg_color(cb, th->paper, 0);
        lv_obj_set_style_bg_opa(cb, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(cb, th->win_border, 0);
        lv_obj_set_style_border_width(cb, ui_line(), 0);
        // Zona tactil para cerrar: la casilla se ve pequena (como en el Mac),
        // pero se pulsa toda la esquina izquierda de la barra (dedo, no raton).
        lv_obj_t *hit = ui_plain(win);
        lv_obj_set_pos(hit, 0, 0);
        lv_obj_set_size(hit, 90, 44);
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

// ---------------------------------------------------------------- paginas
static int pager_cur(lv_obj_t *tv)
{
    lv_obj_t *act = lv_tileview_get_tile_active(tv);
    return act ? (int)lv_obj_get_index(act) : 0;
}

static void pager_dots(lv_obj_t *tv)
{
    lv_obj_t *dots = lv_obj_get_user_data(tv);
    const int cur = pager_cur(tv);
    for (uint32_t i = 0; i < lv_obj_get_child_count(dots); i++) {
        lv_obj_t *d = lv_obj_get_child(dots, (int32_t)i);
        lv_obj_set_style_bg_opa(d, (int)i == cur ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
}

// Para pasar de la ultima a la primera como si fuera la siguiente, la primera
// se pone un momento detras de la ultima; al llegar vuelve a su sitio sin que se note.
static void pager_unwrap(lv_obj_t *tv)
{
    lv_obj_t *t0 = lv_obj_get_child(tv, 0);
    if (lv_obj_get_x(t0) == 0 || lv_tileview_get_tile_active(tv) != t0) return;
    lv_obj_set_pos(t0, 0, 0);
    lv_obj_update_layout(tv);
    lv_obj_scroll_to_x(tv, 0, LV_ANIM_OFF);
}

// Toque en una pagina: con avance automatico, el primero la deja fija (marca de
// pausa junto a los puntos) y el siguiente pasa de pagina y vuelve a avanzar solo.
// Sin avance automatico, cada toque pasa de pagina. Deslizar no cuenta como toque.
static void bubble_all(lv_obj_t *o)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(o); i++) {
        lv_obj_t *c = lv_obj_get_child(o, (int32_t)i);
        lv_obj_add_flag(c, LV_OBJ_FLAG_EVENT_BUBBLE);
        bubble_all(c);
    }
}

// Llamar cuando las paginas ya tienen su contenido: los toques en cualquier
// parte de una pagina llegan al tileview.
void ui_pager_done(lv_obj_t *tv) { bubble_all(tv); }

bool ui_pager_paused(lv_obj_t *tv) { return lv_obj_has_flag(tv, LV_OBJ_FLAG_USER_1); }

static void on_tap(lv_event_t *e)
{
    lv_obj_t *tv = lv_event_get_current_target(e);
    lv_obj_t *mark = lv_obj_get_user_data(lv_obj_get_user_data(tv));
    ui_autoplay_touch();
    if (ui_autoplay_on() && !ui_pager_paused(tv)) {
        lv_obj_add_flag(tv, LV_OBJ_FLAG_USER_1);
        lv_obj_remove_flag(mark, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_remove_flag(tv, LV_OBJ_FLAG_USER_1);
    lv_obj_add_flag(mark, LV_OBJ_FLAG_HIDDEN);
    ui_pager_next(tv);
}

static void on_page(lv_event_t *e)
{
    // Solo el cambio de pagina del propio tileview: los hijos suben sus eventos
    // (ui_pager_done) y una grafica manda VALUE_CHANGED al pulsarla.
    lv_obj_t *tv = lv_event_get_current_target(e);
    if (lv_event_get_target(e) != tv) return;
    pager_unwrap(tv);
    pager_dots(tv);
    ui_autoplay_touch();
}

lv_obj_t *ui_pager(lv_obj_t *win, int w, int h, int n, lv_obj_t **pages)
{
    const int dots_h = 22;
    lv_obj_t *tv = lv_tileview_create(win);
    lv_obj_set_pos(tv, 0, UI_TITLE_H);
    lv_obj_set_size(tv, w - 2 * th->border, h - UI_TITLE_H - 2 * th->border - dots_h);
    lv_obj_set_style_bg_opa(tv, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(tv, LV_SCROLLBAR_MODE_OFF);
    for (int i = 0; i < n; i++) {
        pages[i] = lv_tileview_add_tile(tv, (uint8_t)i, 0, LV_DIR_HOR);
        lv_obj_set_style_bg_opa(pages[i], LV_OPA_TRANSP, 0);
        lv_obj_set_scrollbar_mode(pages[i], LV_SCROLLBAR_MODE_OFF);
    }
    // Puntos: uno por pagina, relleno el actual (como un indicador de 1998)
    lv_obj_t *dots = ui_plain(win);
    lv_obj_set_size(dots, LV_SIZE_CONTENT, 12);
    lv_obj_align(dots, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_flex_flow(dots, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(dots, 8, 0);
    for (int i = 0; i < n; i++) {
        lv_obj_t *d = ui_plain(dots);
        lv_obj_set_size(d, 10, 10);
        lv_obj_set_style_border_color(d, th->ink, 0);
        lv_obj_set_style_border_width(d, ui_line(), 0);
        lv_obj_set_style_bg_color(d, th->ink, 0);
        if (!th->mono) lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    }
    // Marca de pausa (dos barras) a la derecha de los puntos
    lv_obj_t *mark = ui_plain(win);
    lv_obj_set_size(mark, 10, 12);
    lv_obj_update_layout(dots);
    lv_obj_align_to(mark, dots, LV_ALIGN_OUT_RIGHT_MID, 12, 0);
    for (int i = 0; i < 2; i++) {
        lv_obj_t *b = ui_plain(mark);
        lv_obj_set_size(b, 3, 12);
        lv_obj_set_pos(b, i * 6, 0);
        lv_obj_set_style_bg_color(b, th->ink, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    }
    lv_obj_add_flag(mark, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_user_data(dots, mark);
    lv_obj_set_user_data(tv, dots);
    lv_obj_add_event_cb(tv, on_page, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(tv, on_tap, LV_EVENT_SHORT_CLICKED, NULL);
    pager_dots(tv);
    return tv;
}

void ui_pager_go(lv_obj_t *tv, int page)
{
    lv_obj_t *t = lv_obj_get_child(tv, page);
    if (!t || lv_obj_has_flag(t, LV_OBJ_FLAG_HIDDEN)) return;
    lv_obj_t *t0 = lv_obj_get_child(tv, 0);
    if (lv_obj_get_x(t0) != 0) { lv_obj_set_pos(t0, 0, 0); lv_obj_update_layout(tv); }
    lv_tileview_set_tile(tv, t, LV_ANIM_OFF);
    pager_dots(tv);
}

void ui_pager_show(lv_obj_t *tv, int page, bool show)
{
    lv_obj_t *t = lv_obj_get_child(tv, page);
    lv_obj_t *d = lv_obj_get_child(lv_obj_get_user_data(tv), page);
    if (!t || page == 0 || lv_obj_has_flag(t, LV_OBJ_FLAG_HIDDEN) == !show) return;
    if (show) { lv_obj_remove_flag(t, LV_OBJ_FLAG_HIDDEN); lv_obj_remove_flag(d, LV_OBJ_FLAG_HIDDEN); }
    else { lv_obj_add_flag(t, LV_OBJ_FLAG_HIDDEN); lv_obj_add_flag(d, LV_OBJ_FLAG_HIDDEN); }
    lv_obj_t *dots = lv_obj_get_user_data(tv);
    lv_obj_update_layout(dots);
    lv_obj_align_to(lv_obj_get_user_data(dots), dots, LV_ALIGN_OUT_RIGHT_MID, 12, 0);
    if (show) return;
    if (lv_tileview_get_tile_active(tv) == t) ui_pager_go(tv, 0);
}

lv_obj_t *ui_kv_row(lv_obj_t *parent, int x, int y, int w, const char *key, const lv_font_t *val_font)
{
    lv_obj_t *r = ui_plain(parent);
    lv_obj_set_pos(r, x, y);
    lv_obj_set_size(r, w, 24);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_label(r, key, NULL);
    return ui_label(r, "-", val_font);
}

lv_obj_t *ui_page_title(lv_obj_t *page, const char *txt)
{
    lv_obj_t *l = ui_label(page, txt, NULL);
    lv_obj_set_style_text_decor(l, LV_TEXT_DECOR_UNDERLINE, 0);
    lv_obj_align(l, LV_ALIGN_TOP_MID, 0, 6);
    return l;
}

void ui_pager_next(lv_obj_t *tv)
{
    const int n = (int)lv_obj_get_child_count(tv), cur = pager_cur(tv);
    for (int i = cur + 1; i < n; i++) {
        lv_obj_t *t = lv_obj_get_child(tv, i);
        if (lv_obj_has_flag(t, LV_OBJ_FLAG_HIDDEN)) continue;
        lv_tileview_set_tile(tv, t, LV_ANIM_ON);
        return;
    }
    if (cur == 0) return;                       // solo hay una pagina visible
    lv_obj_t *t0 = lv_obj_get_child(tv, 0);
    lv_obj_set_pos(t0, lv_pct((cur + 1) * 100), 0);
    lv_obj_update_layout(tv);
    lv_tileview_set_tile(tv, t0, LV_ANIM_ON);
}
