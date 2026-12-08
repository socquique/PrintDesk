// App Impresora: cuatro paginas que se pasan deslizando.
//   1 Progreso  2 Cabezales  3 Filamento (AMS)  4 Estado
#include "ui_internal.h"
#include "i18n.h"
#include "sprites.h"
#include <stdio.h>
#include <string.h>

#define WX 16
#define WY 32
#define WW 448
#define WH 436
#define PW (WW - 4)          // ancho util de una pagina
#define NPAGES 4

static lv_obj_t *tv, *l_title;
// Progreso
static lv_obj_t *l_name, *l_model, *l_pct, *bar_fill, *l_left, *l_layer, *l_nozzle, *l_bed, *l_ends;
// Cabezales
static lv_obj_t *noz_box[2], *noz_head[2], *noz_temp[2], *noz_type[2], *noz_use[2], *l_bed2, *l_chamber;
// Filamento
static lv_obj_t *ams_row[3], *ams_head[3], *ext_head[3], *sw[3][4], *sw_txt[3][4];
// Estado
static lv_obj_t *l_fan_part, *l_fan_aux, *l_fan_ch, *l_speed, *l_wifi, *l_light, *l_hms;
static lv_image_dsc_t *gray[3];          // tramados para los colores en el tema 1984

// ---------------------------------------------------------------- pagina 1
static void build_progress(lv_obj_t *pg)
{
    lv_obj_t *ic = lv_image_create(pg);
    lv_image_set_src(ic, ui_keep(sprite_icon(ICON_PRINTER, !th->mono, 2)));
    lv_obj_set_pos(ic, 14, 8);
    l_name = ui_label(pg, "-", NULL);
    lv_obj_set_width(l_name, PW - 110);
    lv_label_set_long_mode(l_name, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_pos(l_name, 92, 18);
    l_model = ui_label(pg, "-", NULL);
    lv_obj_set_pos(l_model, 92, 42);

    lv_obj_t *cap = ui_label(pg, tr(S_PROGRESS), NULL);
    lv_obj_set_pos(cap, 20, 96);
    l_pct = ui_label(pg, "0%", th->font_big);
    lv_obj_align(l_pct, LV_ALIGN_TOP_RIGHT, -20, 86);
    bar_fill = ui_progress_bar(pg, 20, 124, PW - 40, 24);

    l_left = ui_kv_row(pg, 20, 166, PW - 40, tr(S_REMAINING), NULL);
    l_layer = ui_kv_row(pg, 20, 192, PW - 40, tr(S_LAYER), NULL);
    l_nozzle = ui_kv_row(pg, 20, 218, PW - 40, tr(S_NOZZLE), &lv_font_montserrat_16);
    l_bed = ui_kv_row(pg, 20, 244, PW - 40, tr(S_BED), &lv_font_montserrat_16);

    lv_obj_t *sep = ui_plain(pg);
    lv_obj_set_pos(sep, 20, 290);
    lv_obj_set_size(sep, PW - 40, ui_line());
    lv_obj_set_style_bg_color(sep, th->ink, 0);
    lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    l_ends = ui_label(pg, "-", NULL);
    lv_obj_set_pos(l_ends, 20, 306);
}

// ---------------------------------------------------------------- pagina 2
static void build_heads(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_PG_HEADS));
    for (int i = 0; i < 2; i++) {
        lv_obj_t *b = noz_box[i] = ui_plain(pg);
        lv_obj_set_size(b, 196, 170);
        lv_obj_set_pos(b, 20 + i * 208, 40);
        lv_obj_set_style_bg_color(b, th->paper, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(b, th->ink, 0);
        lv_obj_set_style_border_width(b, ui_line(), 0);
        noz_head[i] = ui_label(b, "", NULL);
        lv_obj_align(noz_head[i], LV_ALIGN_TOP_MID, 0, 10);
        noz_temp[i] = ui_label(b, "", &lv_font_montserrat_28);
        lv_obj_align(noz_temp[i], LV_ALIGN_TOP_MID, 0, 44);
        noz_type[i] = ui_label(b, "", NULL);
        lv_obj_align(noz_type[i], LV_ALIGN_TOP_MID, 0, 92);
        noz_use[i] = ui_label(b, tr(S_IN_USE), NULL);      // etiqueta invertida
        lv_obj_set_style_bg_color(noz_use[i], th->mono ? th->ink : lv_color_hex(0x5C8FE0), 0);
        lv_obj_set_style_bg_opa(noz_use[i], LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(noz_use[i], lv_color_white(), 0);
        lv_obj_set_style_pad_hor(noz_use[i], 6, 0);
        lv_obj_align(noz_use[i], LV_ALIGN_TOP_MID, 0, 128);
    }
    l_bed2 = ui_kv_row(pg, 20, 236, PW - 40, tr(S_BED), &lv_font_montserrat_16);
    l_chamber = ui_kv_row(pg, 20, 264, PW - 40, tr(S_CHAMBER), &lv_font_montserrat_16);
}

// ---------------------------------------------------------------- pagina 3
static void build_filament(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_FILAMENT));
    for (int r = 0; r < 3; r++) {
        lv_obj_t *row = ams_row[r] = ui_plain(pg);
        lv_obj_set_size(row, PW - 40, 110);
        lv_obj_set_pos(row, 20, 36 + r * 114);
        ams_head[r] = ui_label(row, "", NULL);
        lv_obj_set_pos(ams_head[r], 0, 0);
        ext_head[r] = ui_label(row, tr(S_EXTERNAL), NULL);    // bobina externa junto a un AMS HT
        lv_obj_set_pos(ext_head[r], 200, 0);
        for (int k = 0; k < 4; k++) {
            lv_obj_t *s = sw[r][k] = ui_plain(row);
            lv_obj_set_size(s, 54, 38);
            lv_obj_set_pos(s, k * 100, 22);
            lv_obj_set_style_border_color(s, th->ink, 0);
            lv_obj_set_style_border_width(s, ui_line(), 0);
            lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
            if (!th->mono) lv_obj_set_style_radius(s, 6, 0);
            sw_txt[r][k] = ui_label(row, "", NULL);
            lv_obj_set_pos(sw_txt[r][k], k * 100, 66);
        }
    }
}

// ---------------------------------------------------------------- pagina 4
static void build_status(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_STATUS));
    const int x = 20, w = PW - 40;
    l_fan_part = ui_kv_row(pg, x, 40, w, tr(S_FAN_PART), NULL);
    l_fan_aux = ui_kv_row(pg, x, 68, w, tr(S_FAN_AUX), NULL);
    l_fan_ch = ui_kv_row(pg, x, 96, w, tr(S_FAN_CHAMBER), NULL);
    l_speed = ui_kv_row(pg, x, 136, w, tr(S_SPEED), NULL);
    l_wifi = ui_kv_row(pg, x, 164, w, tr(S_WIFI), NULL);
    l_light = ui_kv_row(pg, x, 192, w, tr(S_LIGHT), NULL);
    l_hms = ui_kv_row(pg, x, 232, w, tr(S_HMS), NULL);
}

void app_printer_build(void)
{
    lv_obj_t *lay = ui_layer(SCREEN_PRINTER);
    lv_obj_t *w = ui_window(lay, WX, WY, WW, WH, tr(S_PRINTING), &l_title);
    lv_obj_t *pages[NPAGES];
    tv = ui_pager(w, WW, WH, NPAGES, pages);
    build_progress(pages[0]);
    build_heads(pages[1]);
    build_filament(pages[2]);
    build_status(pages[3]);
    ui_pager_done(tv);
    if (th->mono) {
        gray[0] = ui_pattern(2, 2, 0, th->ink, th->ink);       // oscuro
        gray[1] = ui_pattern(2, 2, 0, th->ink, th->paper);     // medio
        gray[2] = NULL;                                       // claro: blanco
    }
}

void app_printer_reset(void) { tv = NULL; memset(gray, 0, sizeof(gray)); }

void ui_printer_page(int page) { if (tv) ui_pager_go(tv, page); }
lv_obj_t *app_printer_tv(void) { return tv; }

// ---------------------------------------------------------------- datos
static void set_swatch(lv_obj_t *s, uint32_t rgba, bool present)
{
    const uint8_t r = rgba >> 24, g = (rgba >> 16) & 0xFF, b = (rgba >> 8) & 0xFF;
    if (!present) {                                   // hueco vacio: con trama en diagonal
        lv_obj_set_style_bg_color(s, th->win_bg, 0);
        lv_obj_set_style_bg_image_src(s, NULL, 0);
        lv_obj_set_style_border_opa(s, LV_OPA_50, 0);
        return;
    }
    lv_obj_set_style_border_opa(s, LV_OPA_COVER, 0);
    if (!th->mono) {
        lv_obj_set_style_bg_color(s, lv_color_make(r, g, b), 0);
        return;
    }
    // 1984: tres tonos de tramado segun la luminosidad del color
    const int lum = (r * 299 + g * 587 + b * 114) / 1000;
    const lv_image_dsc_t *pat = lum < 70 ? gray[0] : lum < 180 ? gray[1] : NULL;
    lv_obj_set_style_bg_color(s, th->paper, 0);
    lv_obj_set_style_bg_image_src(s, pat, 0);
    lv_obj_set_style_bg_image_tiled(s, true, 0);
}

static void show(lv_obj_t *o, bool v)
{
    if (v) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

void app_printer_update(const printer_state_t *p, int hour, int minute)
{
    if (!tv) return;
    char b[96];
    const str_id_t st = p->state == PRN_PAUSED ? S_PAUSED : p->state == PRN_FINISHED ? S_FINISHED
                      : p->state == PRN_FAILED ? S_FAILED : p->state == PRN_IDLE ? S_IDLE
                      : p->state == PRN_OFFLINE ? S_OFFLINE : S_PRINTING;
    lv_label_set_text(l_title, tr(st));

    // 1 Progreso
    lv_label_set_text(l_name, p->name[0] ? p->name : "-");
    snprintf(b, sizeof(b), "Bambu Lab %s", p->model);
    lv_label_set_text(l_model, b);
    snprintf(b, sizeof(b), "%d%%", p->percent);
    lv_label_set_text(l_pct, b);
    lv_obj_set_width(bar_fill, (PW - 40 - 2 * ui_line() - 4) * p->percent / 100);
    snprintf(b, sizeof(b), "%d h %02d min", p->remaining_min / 60, p->remaining_min % 60);
    lv_label_set_text(l_left, b);
    snprintf(b, sizeof(b), "%d / %d", p->layer, p->total_layers);
    lv_label_set_text(l_layer, b);
    snprintf(b, sizeof(b), "%d" DEG " / %d" DEG, p->nozzle, p->nozzle_target);
    lv_label_set_text(l_nozzle, b);
    snprintf(b, sizeof(b), "%d" DEG " / %d" DEG, p->bed, p->bed_target);
    lv_label_set_text(l_bed, b);
    lv_label_set_text(l_bed2, b);
    if (hour >= 0 && (p->state == PRN_RUNNING || p->state == PRN_PAUSED)) {
        const int end = (hour * 60 + minute + p->remaining_min) % (24 * 60);
        snprintf(b, sizeof(b), "%s %02d:%02d", tr(S_ENDS_AT), end / 60, end % 60);
        lv_label_set_text(l_ends, b);
    } else {
        lv_label_set_text(l_ends, tr(st));
    }

    // 2 Cabezales. En los de doble cabezal el 0 es el derecho y el 1 el izquierdo:
    // se dibujan izquierdo-derecho, como se ven en la impresora.
    const bool dual = p->nozzle_count >= 2;
    for (int col = 0; col < 2; col++) {
        const int id = dual ? 1 - col : 0;
        show(noz_box[col], dual || col == 0);
        if (!dual && col == 1) continue;
        lv_label_set_text(noz_head[col], tr(dual ? (col == 0 ? S_NOZ_LEFT : S_NOZ_RIGHT) : S_NOZZLE));
        snprintf(b, sizeof(b), "%d" DEG " / %d" DEG, p->noz[id].temp, p->noz[id].target);
        lv_label_set_text(noz_temp[col], b);
        if (p->noz[id].diameter > 0) snprintf(b, sizeof(b), "%.1f %s", p->noz[id].diameter, p->noz[id].type);
        else snprintf(b, sizeof(b), "%s", p->noz[id].type);
        lv_label_set_text(noz_type[col], b);
        show(noz_use[col], dual && p->active_nozzle == id);
    }
    if (p->chamber >= 0) snprintf(b, sizeof(b), "%d" DEG, p->chamber);
    else snprintf(b, sizeof(b), "-");
    lv_label_set_text(l_chamber, b);

    // 3 Filamento: hasta 3 filas. La bobina externa se pone a la derecha de un
    // AMS de un solo hueco (AMS HT); si no lo hay, en su propia fila.
    int r = 0;
    bool ext_done = !p->ext.present;
    for (int a = 0; a < PRN_MAX_AMS && r < 3; a++) {
        const prn_ams_t *u = &p->ams[a];
        if (!u->present) continue;
        if (u->id >= 128) snprintf(b, sizeof(b), "AMS HT  %d%%", u->humidity);   // corto: a su derecha va «Externa»
        else snprintf(b, sizeof(b), "AMS %d  %d%%  %d C", u->id + 1, u->humidity, u->temp);
        lv_label_set_text(ams_head[r], b);
        for (int k = 0; k < 4; k++) {
            const bool vis = k < u->slots;
            show(sw[r][k], vis);
            show(sw_txt[r][k], vis);
            if (!vis) continue;
            const prn_tray_t *t = &u->tray[k];
            set_swatch(sw[r][k], t->rgba, t->present);
            if (!t->present) snprintf(b, sizeof(b), "%s", tr(S_SLOT_EMPTY));
            else if (t->remain >= 0) snprintf(b, sizeof(b), "%s\n%d%%", t->type, t->remain);
            else snprintf(b, sizeof(b), "%s", t->type);
            lv_label_set_text(sw_txt[r][k], b);
        }
        const bool ext_here = !ext_done && u->slots == 1;
        show(ext_head[r], ext_here);
        if (ext_here) {
            set_swatch(sw[r][2], p->ext.rgba, true);
            lv_label_set_text(sw_txt[r][2], p->ext.type);
            show(sw[r][2], true); show(sw_txt[r][2], true);
            ext_done = true;
        }
        show(ams_row[r], true);
        r++;
    }
    if (!ext_done && r < 3) {
        lv_label_set_text(ams_head[r], tr(S_EXTERNAL));
        show(ext_head[r], false);
        set_swatch(sw[r][0], p->ext.rgba, true);
        lv_label_set_text(sw_txt[r][0], p->ext.type);
        show(sw[r][0], true); show(sw_txt[r][0], true);
        for (int k = 1; k < 4; k++) { show(sw[r][k], false); show(sw_txt[r][k], false); }
        show(ams_row[r], true);
        r++;
    }
    for (; r < 3; r++) show(ams_row[r], false);

    // 4 Estado
    snprintf(b, sizeof(b), "%d%%", p->fan_part);    lv_label_set_text(l_fan_part, b);
    snprintf(b, sizeof(b), "%d%%", p->fan_aux);     lv_label_set_text(l_fan_aux, b);
    snprintf(b, sizeof(b), "%d%%", p->fan_chamber); lv_label_set_text(l_fan_ch, b);
    lv_label_set_text(l_speed, p->speed_level >= 1 && p->speed_level <= 4
                                   ? tr((str_id_t)(S_SPEED_1 + p->speed_level - 1)) : "-");
    if (p->wifi_dbm) snprintf(b, sizeof(b), "%d dBm", p->wifi_dbm); else snprintf(b, sizeof(b), "-");
    lv_label_set_text(l_wifi, b);
    lv_label_set_text(l_light, tr(p->chamber_light ? S_ON : S_OFF));
    if (p->hms_count) snprintf(b, sizeof(b), "%d", p->hms_count); else snprintf(b, sizeof(b), "%s", tr(S_NONE));
    lv_label_set_text(l_hms, b);
}
