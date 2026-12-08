// App Tiempo: cinco paginas que se pasan deslizando.
//   1 Ahora  2 Grafica 24 h  3 Proximas horas  4 Siete dias  5 Detalles  6 Avisos
// Los datos los trae la plataforma (Open-Meteo) por ui_set_weather(). Los avisos
// son propios, calculados con la prevision: no son los oficiales de AEMET.
#include "ui_internal.h"
#include "i18n.h"
#include "sprites.h"
#include <stdio.h>
#include <string.h>

#define WX 16
#define WY 32
#define WW 448
#define WH 436
#define PW (WW - 4)
#define NPAGES 6
#define HOURS_SHOWN 12
#define CH_SMALL_PAD 6       // margen de la linea en la grafica pequena (px)

static weather_t g_wx;
static wx_status_t g_st = WXS_NO_CITY;
static lv_obj_t *tv, *msg;
// 1 Ahora
static lv_obj_t *l_place, *im_now, *l_temp, *l_desc, *l_maxmin, *banner, *l_banner;
static lv_obj_t *n_wind, *n_hum, *n_feels, *n_rain;

// 2 Horas
static lv_obj_t *h_hour[HOURS_SHOWN], *h_img[HOURS_SHOWN], *h_temp[HOURS_SHOWN], *h_rain[HOURS_SHOWN];
// Grafica: lluvia en barras (detras) y temperatura en linea (delante)
typedef struct {
    lv_obj_t *rain, *temp, *tmax, *tmin, *x[5];
    lv_chart_series_t *ser_rain, *ser_temp;
    int cx, cy, cw, ch;      // marco de la grafica en la pagina
    bool small;              // la del resumen: maxima y minima fuera, a la izquierda
} wxchart_t;
static wxchart_t ch_big, ch_now;     // pagina Grafica y resumen de Ahora
// Tira del resumen: icono, grados y lluvia en las horas que marca la grafica de debajo
static const int NOW_IDX[5] = {0, 6, 12, 18, 23};
static lv_obj_t *n_img[5], *n_temp[5], *s_rain[5];
// 3 Semana
static lv_obj_t *d_name[WX_DAYS], *d_img[WX_DAYS], *d_temp[WX_DAYS], *d_rain[WX_DAYS];
// 4 Detalles
static lv_obj_t *k_feels, *k_gust, *k_press, *k_uv, *k_rise, *k_set, *k_rain;
// 5 Avisos
static lv_obj_t *a_row[WX_MAX_ALERTS], *a_box[WX_MAX_ALERTS], *a_txt[WX_MAX_ALERTS], *a_sub[WX_MAX_ALERTS], *a_none, *a_note;
static lv_image_dsc_t *big[7], *mid[7], *small[7];
static lv_image_dsc_t *yellow_pat;

static icon_id_t icon_for(wx_kind_t k)
{
    static const icon_id_t M[7] = {ICON_WX_CLEAR, ICON_WEATHER, ICON_WX_CLOUDY, ICON_WX_FOG,
                                   ICON_WX_RAIN, ICON_WX_SNOW, ICON_WX_STORM};
    return M[k];
}

static const lv_image_dsc_t *img(lv_image_dsc_t **cache, wx_kind_t k, int scale)
{
    if (!cache[k]) cache[k] = ui_keep(sprite_icon(icon_for(k), !th->mono, scale));
    return cache[k];
}

static void alert_text(char *b, size_t n, int i)
{
    const typeof(g_wx.alert[0]) *a = &g_wx.alert[i];
    const char *when = tr(a->day == 0 ? S_TODAY : S_TOMORROW);
    const char *name = tr((str_id_t)(S_WXA_STORM + a->kind));
    switch (a->kind) {
    case WXA_RAIN: snprintf(b, n, "%s %s: %d mm", name, when, a->value); break;
    case WXA_WIND: snprintf(b, n, "%s %s: %d km/h", name, when, a->value); break;
    case WXA_HEAT: case WXA_FROST: snprintf(b, n, "%s %s: %d" DEG, name, when, a->value); break;
    case WXA_UV: snprintf(b, n, "%s %s: %d", name, when, a->value); break;
    default: snprintf(b, n, "%s %s", name, when); break;
    }
}

static bool official(void) { return g_wx.aemet_code > 0 && g_wx.official_ok; }

static const char *level_word(int l) { return tr(l >= 3 ? S_LVL_RED : l == 2 ? S_LVL_ORANGE : S_LVL_YELLOW); }

static const char *phen(const aemet_alert_t *a)
{
    return i18n_lang() == LANG_EN ? aemet_phen_en(a->phen) : a->phen;
}

// "07/12 08:00-11:59" o "07/12 08:00 - 08/12 11:59"
static void span(char *b, size_t n, long long s, long long e)
{
    const int sd = (int)(s / 10000 % 100), sm = (int)(s / 1000000 % 100), sh = (int)(s / 100 % 100), smin = (int)(s % 100);
    const int ed = (int)(e / 10000 % 100), em = (int)(e / 1000000 % 100), eh = (int)(e / 100 % 100), emin = (int)(e % 100);
    if (!s || !e) { b[0] = 0; return; }
    if (sd == ed && sm == em) snprintf(b, n, "%02d/%02d %02d:%02d-%02d:%02d", sd, sm, sh, smin, eh, emin);
    else snprintf(b, n, "%02d/%02d %02d:%02d - %02d/%02d %02d:%02d", sd, sm, sh, smin, ed, em, eh, emin);
}

static void level_box(lv_obj_t *box, int level)
{
    if (th->mono) {                     // naranja y rojo: negro; amarillo: tramado
        lv_obj_set_style_bg_color(box, level >= 2 ? th->ink : th->paper, 0);
        lv_obj_set_style_bg_image_src(box, level >= 2 ? NULL : yellow_pat, 0);
        lv_obj_set_style_bg_image_tiled(box, true, 0);
    } else {
        lv_obj_set_style_bg_color(box, lv_color_hex(level >= 3 ? 0xD0342C : level == 2 ? 0xF08A24 : 0xF5C518), 0);
    }
}

static void show(lv_obj_t *o, bool v)
{
    if (v) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void chart_fill(wxchart_t *c)
{
    char b[16];
    int tmin = 99, tmax = -99, imin = 0, imax = 0;
    for (int i = 0; i < WX_HOURS; i++) {
        if (g_wx.hour[i].temp < tmin) { tmin = g_wx.hour[i].temp; imin = i; }
        if (g_wx.hour[i].temp > tmax) { tmax = g_wx.hour[i].temp; imax = i; }
    }
    // Margen arriba y abajo para que quepan las etiquetas de maxima y minima
    // (en la pequena no caben dentro: van fuera y la linea llega de borde a borde)
    const int span = tmax - tmin < 4 ? 4 : tmax - tmin, pad = c->small ? 0 : span * 2 / 5 + 1;
    const int lo = tmin - pad, hi = tmin + span + pad;
    lv_chart_set_axis_range(c->temp, LV_CHART_AXIS_PRIMARY_Y, lo, hi);
    for (int i = 0; i < WX_HOURS; i++) {
        lv_chart_set_series_value_by_id(c->temp, c->ser_temp, (uint32_t)i, g_wx.hour[i].temp);
        lv_chart_set_series_value_by_id(c->rain, c->ser_rain, (uint32_t)i, g_wx.hour[i].rain_prob);
    }
    lv_chart_refresh(c->temp);
    lv_chart_refresh(c->rain);
    // Maxima encima de su punto y minima debajo del suyo
    snprintf(b, sizeof(b), "%d" DEG, tmax);  lv_label_set_text(c->tmax, b);
    snprintf(b, sizeof(b), "%d" DEG, tmin);  lv_label_set_text(c->tmin, b);
    lv_obj_t *lab[2] = {c->tmax, c->tmin};
    const int idx[2] = {imax, imin}, val[2] = {tmax, tmin};
    for (int k = 0; k < 2; k++) {
        lv_obj_update_layout(lab[k]);
        const int lw = lv_obj_get_width(lab[k]), lh = lv_obj_get_height(lab[k]);
        const int px = c->cx + idx[k] * (c->cw - 1) / (WX_HOURS - 1);
        const int pv = c->small ? CH_SMALL_PAD : 0, ih = c->ch - 2 * pv;
        const int py = c->cy + pv + ih - 1 - (val[k] - lo) * (ih - 1) / (hi - lo);
        if (c->small) {             // a la izquierda del marco, a la altura de su punto
            lv_obj_set_pos(lab[k], c->cx - lw - 4, py - lh / 2);
            continue;
        }
        int lx = px - lw / 2;
        if (lx < c->cx + 2) lx = c->cx + 2;
        if (lx > c->cx + c->cw - lw - 2) lx = c->cx + c->cw - lw - 2;
        lv_obj_set_pos(lab[k], lx, k == 0 ? py - lh - 3 : py + 4);
    }
    for (int k = 0; k < 5; k++) {
        const int h = g_wx.hour[k * 6 < WX_HOURS ? k * 6 : WX_HOURS - 1].hour;
        const bool end = k == 4 && c != &ch_now;   // la grande marca el final; la pequena, la hora de su columna
        snprintf(b, sizeof(b), "%02dh", h < 0 ? 0 : (end ? (h + 1) % 24 : h));
        lv_label_set_text(c->x[k], b);
    }
}

static void refresh(void)
{
    if (!tv) return;
    const bool ok = g_st == WXS_OK && g_wx.valid;
    show(tv, ok);
    show(msg, !ok);
    if (!ok) {
        lv_label_set_text(msg, tr(g_st == WXS_NO_CITY ? S_WX_NO_CITY : g_st == WXS_LOADING ? S_WX_LOADING : S_WX_ERROR));
        return;
    }
    char b[96];
    // 1 Ahora
    lv_label_set_text(l_place, g_wx.place);
    lv_image_set_src(im_now, img(mid, g_wx.kind, 2));
    snprintf(b, sizeof(b), "%d" DEG, g_wx.temp);
    lv_label_set_text(l_temp, b);
    lv_label_set_text(l_desc, tr((str_id_t)(S_WX_CLEAR + g_wx.kind)));
    snprintf(b, sizeof(b), "%d" DEG " / %d" DEG, g_wx.day[0].tmax, g_wx.day[0].tmin);
    lv_label_set_text(l_maxmin, b);
    snprintf(b, sizeof(b), "%d km/h", g_wx.wind_kmh);        lv_label_set_text(n_wind, b);
    snprintf(b, sizeof(b), "%d%%", g_wx.humidity);           lv_label_set_text(n_hum, b);
    snprintf(b, sizeof(b), "%d" DEG, g_wx.feels);            lv_label_set_text(n_feels, b);
    snprintf(b, sizeof(b), "%d%%", g_wx.day[0].rain_prob);   lv_label_set_text(n_rain, b);
    chart_fill(&ch_now);
    for (int i = 0; i < 5; i++) {
        const int k = NOW_IDX[i];
        lv_image_set_src(n_img[i], img(small, g_wx.hour[k].kind, 1));
        snprintf(b, sizeof(b), "%d" DEG, g_wx.hour[k].temp);       lv_label_set_text(n_temp[i], b);
        snprintf(b, sizeof(b), "%d%%", g_wx.hour[k].rain_prob);    lv_label_set_text(s_rain[i], b);
    }
    if (official()) {
        show(banner, g_wx.nofficial > 0);
        if (g_wx.nofficial > 0) {
            const aemet_alert_t *a = &g_wx.official[0];
            if (g_wx.nofficial > 1) snprintf(b, sizeof(b), "! AEMET: %s, %s (+%d)", phen(a), level_word(a->level), g_wx.nofficial - 1);
            else snprintf(b, sizeof(b), "! AEMET: %s, %s\n%s", phen(a), level_word(a->level), a->zone);
            lv_label_set_text(l_banner, b);
            lv_obj_set_style_bg_color(banner, th->mono ? th->ink : lv_color_hex(a->level >= 3 ? 0xD0342C : a->level == 2 ? 0xF08A24 : 0xF5C518), 0);
        }
    } else {
    show(banner, g_wx.nalerts > 0);
    if (!th->mono) lv_obj_set_style_bg_color(banner, lv_color_hex(0xF5C518), 0);
    if (g_wx.nalerts > 0) {
        char first[64];
        alert_text(first, sizeof(first), 0);
        if (g_wx.nalerts > 1) snprintf(b, sizeof(b), "! %s (+%d)", first, g_wx.nalerts - 1);
        else snprintf(b, sizeof(b), "! %s", first);
        lv_label_set_text(l_banner, b);
    }
    }
    // 2 Grafica
    chart_fill(&ch_big);
    // 3 Horas
    for (int i = 0; i < HOURS_SHOWN; i++) {
        snprintf(b, sizeof(b), "%02dh", g_wx.hour[i].hour < 0 ? 0 : g_wx.hour[i].hour);
        lv_label_set_text(h_hour[i], b);
        lv_image_set_src(h_img[i], img(small, g_wx.hour[i].kind, 1));
        snprintf(b, sizeof(b), "%d" DEG, g_wx.hour[i].temp);
        lv_label_set_text(h_temp[i], b);
        snprintf(b, sizeof(b), "%d%%", g_wx.hour[i].rain_prob);
        lv_label_set_text(h_rain[i], b);
    }
    // 3 Semana
    for (int i = 0; i < WX_DAYS; i++) {
        lv_label_set_text(d_name[i], tr(i == 0 ? S_TODAY : (str_id_t)(S_DAY_MON + g_wx.day[i].weekday)));
        lv_image_set_src(d_img[i], img(small, g_wx.day[i].kind, 1));
        snprintf(b, sizeof(b), "%d" DEG " / %d" DEG, g_wx.day[i].tmax, g_wx.day[i].tmin);
        lv_label_set_text(d_temp[i], b);
        snprintf(b, sizeof(b), "%d%%  %d mm", g_wx.day[i].rain_prob, g_wx.day[i].rain_mm);
        lv_label_set_text(d_rain[i], b);
    }
    // 4 Detalles
    snprintf(b, sizeof(b), "%d" DEG, g_wx.feels);          lv_label_set_text(k_feels, b);
    snprintf(b, sizeof(b), "%d km/h", g_wx.gust_kmh);       lv_label_set_text(k_gust, b);
    snprintf(b, sizeof(b), "%d hPa", g_wx.pressure);        lv_label_set_text(k_press, b);
    snprintf(b, sizeof(b), "%d", g_wx.day[0].uv);           lv_label_set_text(k_uv, b);
    const int sr = g_wx.day[0].sunrise, ss = g_wx.day[0].sunset;
    snprintf(b, sizeof(b), "%02d:%02d", sr / 60, sr % 60);  lv_label_set_text(k_rise, b);
    snprintf(b, sizeof(b), "%02d:%02d", ss / 60, ss % 60);  lv_label_set_text(k_set, b);
    snprintf(b, sizeof(b), "%d mm", g_wx.day[0].rain_mm);   lv_label_set_text(k_rain, b);
    // 6 Avisos: oficiales (AEMET) si la ciudad esta en Espana; si no, los propios
    const bool off = official();
    const int na = off ? g_wx.nofficial : g_wx.nalerts;
    lv_label_set_text(a_note, tr(off ? S_WX_SRC_AEMET : S_WX_ALERTS_NOTE));
    show(a_none, na == 0);
    if (tv) ui_pager_show(tv, 5, na > 0);     // sin avisos, la pagina no sale
    for (int i = 0; i < WX_MAX_ALERTS; i++) {
        show(a_row[i], i < na);
        if (i >= na) continue;
        if (off) {
            const aemet_alert_t *x = &g_wx.official[i];
            snprintf(b, sizeof(b), "%s - %s", phen(x), level_word(x->level));
            lv_label_set_text(a_txt[i], b);
            char t[48];
            span(t, sizeof(t), x->start, x->end);
            snprintf(b, sizeof(b), "%s  %s", x->zone, t);
            lv_label_set_text(a_sub[i], b);
            level_box(a_box[i], x->level);
        } else {
            alert_text(b, sizeof(b), i);
            lv_label_set_text(a_txt[i], b);
            lv_label_set_text(a_sub[i], "");
            level_box(a_box[i], g_wx.alert[i].level);
        }
    }
}

void ui_set_weather(const weather_t *w, wx_status_t st)
{
    if (w) g_wx = *w;
    g_st = st;
    char t[16] = "";
    if (st == WXS_OK && g_wx.valid) snprintf(t, sizeof(t), "%d" DEG, g_wx.temp);
    ui_menu_set_temp(t);
    refresh();
}

// Resumen compacto: ahora (icono, grados, cielo, max/min), cuatro datos en dos
// columnas, las proximas 12 horas cada 2 y el aviso mas importante.
static void chart_build(wxchart_t *c, lv_obj_t *pg, int x, int y, int w, int h, bool small_);

static void build_now(lv_obj_t *pg)
{
    l_place = ui_label(pg, "", NULL);
    lv_obj_align(l_place, LV_ALIGN_TOP_MID, 0, 6);
    im_now = lv_image_create(pg);
    lv_obj_set_pos(im_now, 24, 34);
    l_temp = ui_label(pg, "", &lv_font_montserrat_48);
    lv_obj_set_pos(l_temp, 104, 34);
    l_desc = ui_label(pg, "", NULL);
    lv_obj_set_pos(l_desc, 210, 42);
    l_maxmin = ui_label(pg, "", &lv_font_montserrat_16);
    lv_obj_set_pos(l_maxmin, 210, 66);
    // Datos en dos columnas
    // (la izquierda, mas ancha: «Feels like» son 10 letras de 16 px)
    const int x0 = 24, w0 = 212, x1 = 244, w1 = PW - x1;
    n_wind  = ui_kv_row(pg, x0, 112, w0, tr(S_WX_WIND), &lv_font_montserrat_16);
    n_hum   = ui_kv_row(pg, x1, 112, w1, tr(S_WX_HUM), &lv_font_montserrat_16);
    n_feels = ui_kv_row(pg, x0, 140, w0, tr(S_WX_FEELS), &lv_font_montserrat_16);
    n_rain  = ui_kv_row(pg, x1, 140, w1, tr(S_WX_LEG_RAIN), &lv_font_montserrat_16);
    lv_obj_t *rows[4] = {n_wind, n_hum, n_feels, n_rain};
    for (int i = 0; i < 4; i++) {       // valor justo detras de su nombre
        lv_obj_t *r = lv_obj_get_parent(rows[i]);
        lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(r, 8, 0);
    }
    lv_obj_t *sep = ui_plain(pg);
    lv_obj_set_size(sep, PW - 48, ui_line());
    lv_obj_set_pos(sep, 24, 176);
    lv_obj_set_style_bg_color(sep, th->ink, 0);
    lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    // Tira de 5 horas encima de la grafica de 24 h (en pequeno, la de la pagina Grafica)
    const int gx = 52, gw = PW - 104;
    for (int i = 0; i < 5; i++) {
        lv_obj_t *c = ui_plain(pg);
        lv_obj_set_size(c, 76, 54);
        lv_obj_set_pos(c, gx + NOW_IDX[i] * (gw - 1) / (WX_HOURS - 1) - 38, 180);
        n_img[i] = lv_image_create(c);
        lv_obj_align(n_img[i], LV_ALIGN_TOP_MID, 0, 0);
        // grados y lluvia en una linea: «13° 38%»
        lv_obj_t *ln = ui_plain(c);
        lv_obj_set_size(ln, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_align(ln, LV_ALIGN_TOP_MID, 0, 34);
        lv_obj_set_flex_flow(ln, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(ln, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
        lv_obj_set_style_pad_column(ln, 4, 0);
        n_temp[i] = ui_label(ln, "", &lv_font_montserrat_16);
        s_rain[i] = ui_label(ln, "", &lv_font_montserrat_14);
    }
    chart_build(&ch_now, pg, gx, 238, gw, 62, true);
    // Aviso destacado (caja invertida)
    banner = ui_plain(pg);
    lv_obj_set_size(banner, PW - 48, 50);
    lv_obj_set_pos(banner, 24, 326);
    lv_obj_set_style_bg_color(banner, th->mono ? th->ink : lv_color_hex(0xF5C518), 0);
    lv_obj_set_style_bg_opa(banner, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(banner, th->ink, 0);
    lv_obj_set_style_border_width(banner, ui_line(), 0);
    lv_obj_set_style_pad_all(banner, 5, 0);
    l_banner = ui_label(banner, "", NULL);
    lv_obj_set_width(l_banner, PW - 70);
    lv_label_set_long_mode(l_banner, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_line_space(l_banner, 4, 0);
    if (th->mono) lv_obj_set_style_text_color(l_banner, th->paper, 0);
    lv_obj_center(l_banner);
}

static void build_hours(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_WX_HOURS));
    const int cw = (PW - 20) / 6;
    for (int i = 0; i < HOURS_SHOWN; i++) {
        lv_obj_t *c = ui_plain(pg);
        lv_obj_set_size(c, cw, 150);
        lv_obj_set_pos(c, 10 + (i % 6) * cw, 36 + (i / 6) * 160);
        h_hour[i] = ui_label(c, "", NULL);
        lv_obj_align(h_hour[i], LV_ALIGN_TOP_MID, 0, 0);
        h_img[i] = lv_image_create(c);
        lv_obj_align(h_img[i], LV_ALIGN_TOP_MID, 0, 22);
        h_temp[i] = ui_label(c, "", &lv_font_montserrat_16);
        lv_obj_align(h_temp[i], LV_ALIGN_TOP_MID, 0, 60);
        h_rain[i] = ui_label(c, "", &lv_font_montserrat_14);
        lv_obj_align(h_rain[i], LV_ALIGN_TOP_MID, 0, 84);
    }
}

#define CH_X 52
#define CH_Y 44
#define CH_W (PW - 104)
#define CH_H 220

static lv_obj_t *chart(lv_obj_t *pg, lv_chart_type_t type, int x, int y, int w, int h)
{
    lv_obj_t *c = lv_chart_create(pg);
    lv_obj_set_pos(c, x, y);
    lv_obj_set_size(c, w, h);
    lv_chart_set_type(c, type);
    lv_chart_set_point_count(c, WX_HOURS);
    lv_obj_set_style_bg_opa(c, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(c, 0, 0);
    lv_obj_set_style_radius(c, 0, 0);
    lv_obj_set_style_pad_all(c, 0, 0);
    lv_chart_set_div_line_count(c, 0, 0);
    return c;
}

// Lluvia en barras (detras, con el marco y las guias) y temperatura en linea
// (delante). small: guias mas espaciadas, linea mas fina y horas en letra pequena.
static void chart_build(wxchart_t *c, lv_obj_t *pg, int x, int y, int w, int h, bool small_)
{
    c->cx = x; c->cy = y; c->cw = w; c->ch = h; c->small = small_;
    // Marco con lineas de guia (en la de atras)
    c->rain = chart(pg, LV_CHART_TYPE_BAR, x, y, w, h);
    lv_obj_set_style_border_color(c->rain, th->ink, 0);
    lv_obj_set_style_border_width(c->rain, ui_line(), 0);
    lv_chart_set_div_line_count(c->rain, small_ ? 3 : 5, 5);
    lv_obj_set_style_line_color(c->rain, th->mono ? th->ink : lv_color_hex(0xB8B8B8), LV_PART_MAIN);
    lv_obj_set_style_line_opa(c->rain, th->mono ? LV_OPA_40 : LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_line_dash_width(c->rain, 2, LV_PART_MAIN);
    lv_obj_set_style_line_dash_gap(c->rain, 3, LV_PART_MAIN);
    lv_chart_set_axis_range(c->rain, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_obj_set_style_pad_column(c->rain, small_ ? 1 : 2, 0);
    c->ser_rain = lv_chart_add_series(c->rain, th->mono ? lv_color_hex(0x888888) : lv_color_hex(0x9CC0F5),
                                   LV_CHART_AXIS_PRIMARY_Y);
    // En 1984 las barras van huecas, con borde: un relleno gris no existe en 1 bit
    if (th->mono) {
        lv_obj_set_style_bg_opa(c->rain, LV_OPA_TRANSP, LV_PART_ITEMS);
        lv_obj_set_style_border_color(c->rain, th->ink, LV_PART_ITEMS);
        lv_obj_set_style_border_width(c->rain, 1, LV_PART_ITEMS);
    }
    c->temp = chart(pg, LV_CHART_TYPE_LINE, x, y, w, h);
    c->ser_temp = lv_chart_add_series(c->temp, th->mono ? th->ink : lv_color_hex(0xC0392B), LV_CHART_AXIS_PRIMARY_Y);
    lv_obj_set_style_line_width(c->temp, small_ ? 2 : 3, LV_PART_ITEMS);
    // Margen para que la linea no vaya pegada al marco en la maxima y la minima
    if (small_) lv_obj_set_style_pad_ver(c->temp, CH_SMALL_PAD, 0);
    lv_obj_set_style_width(c->temp, 0, LV_PART_INDICATOR);     // sin puntos
    lv_obj_set_style_height(c->temp, 0, LV_PART_INDICATOR);

    // Maxima y minima junto a sus puntos, con fondo para que la linea no las tape
    c->tmax = ui_label(pg, "", small_ ? &lv_font_montserrat_14 : &lv_font_montserrat_16);
    c->tmin = ui_label(pg, "", small_ ? &lv_font_montserrat_14 : &lv_font_montserrat_16);
    lv_obj_t *mm[2] = {c->tmax, c->tmin};
    for (int k = 0; k < 2; k++) {
        lv_obj_set_style_bg_color(mm[k], th->paper, 0);
        lv_obj_set_style_bg_opa(mm[k], LV_OPA_COVER, 0);
        lv_obj_set_style_pad_hor(mm[k], 2, 0);
    }
    lv_obj_t *r100 = ui_label(pg, "100%", &lv_font_montserrat_14);
    lv_obj_align_to(r100, c->rain, LV_ALIGN_OUT_RIGHT_TOP, 4, 0);
    for (int k = 0; k < 5; k++) {
        c->x[k] = ui_label(pg, "", small_ ? &lv_font_montserrat_14 : NULL);
        if (small_) {   // centrada en su hora, igual que la columna de la tira de encima
            lv_obj_set_pos(c->x[k], x + NOW_IDX[k] * (w - 1) / (WX_HOURS - 1), y + h + 2);
            lv_obj_set_style_translate_x(c->x[k], lv_pct(-50), 0);
        } else {
            lv_obj_set_pos(c->x[k], x + k * w / 4 - 22, y + h + 6);
        }
    }
}

static void build_chart(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_WX_CHART));
    chart_build(&ch_big, pg, CH_X, CH_Y, CH_W, CH_H, false);

    // Leyenda
    lv_obj_t *lg = ui_plain(pg);
    lv_obj_set_size(lg, PW - 40, 24);
    lv_obj_set_pos(lg, 20, CH_Y + CH_H + 36);
    lv_obj_set_flex_flow(lg, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(lg, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(lg, 8, 0);
    lv_obj_t *k1 = ui_plain(lg);
    lv_obj_set_size(k1, 22, 3);
    lv_obj_set_style_bg_color(k1, th->mono ? th->ink : lv_color_hex(0xC0392B), 0);
    lv_obj_set_style_bg_opa(k1, LV_OPA_COVER, 0);
    ui_label(lg, tr(S_WX_LEG_TEMP), NULL);
    lv_obj_t *gap = ui_plain(lg);
    lv_obj_set_size(gap, 10, 1);
    lv_obj_t *k2 = ui_plain(lg);
    lv_obj_set_size(k2, 12, 16);
    lv_obj_set_style_bg_color(k2, lv_color_hex(0x9CC0F5), 0);
    lv_obj_set_style_bg_opa(k2, th->mono ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(k2, th->ink, 0);
    lv_obj_set_style_border_width(k2, th->mono ? 1 : 0, 0);
    ui_label(lg, tr(S_WX_LEG_RAIN), NULL);
}

static void build_week(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_WX_WEEK));
    for (int i = 0; i < WX_DAYS; i++) {
        const int y = 32 + i * 46;
        d_name[i] = ui_label(pg, "", NULL);
        lv_obj_set_pos(d_name[i], 20, y + 10);
        d_img[i] = lv_image_create(pg);
        lv_obj_set_pos(d_img[i], 100, y + 2);
        d_temp[i] = ui_label(pg, "", &lv_font_montserrat_16);
        lv_obj_set_pos(d_temp[i], 160, y + 10);
        d_rain[i] = ui_label(pg, "", &lv_font_montserrat_14);
        lv_obj_set_pos(d_rain[i], 300, y + 12);
    }
}

static void build_details(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_WX_DETAILS));
    const int x = 30, w = PW - 60;
    const lv_font_t *f = &lv_font_montserrat_16;
    k_feels = ui_kv_row(pg, x, 44, w, tr(S_WX_FEELS), f);
    k_gust = ui_kv_row(pg, x, 76, w, tr(S_WX_GUSTS), f);
    k_press = ui_kv_row(pg, x, 108, w, tr(S_WX_PRESSURE), f);
    k_uv = ui_kv_row(pg, x, 140, w, tr(S_WX_UV), f);
    k_rise = ui_kv_row(pg, x, 184, w, tr(S_WX_SUNRISE), f);
    k_set = ui_kv_row(pg, x, 216, w, tr(S_WX_SUNSET), f);
    k_rain = ui_kv_row(pg, x, 260, w, tr(S_WX_RAIN_TODAY), f);
}

static void build_alerts(lv_obj_t *pg)
{
    ui_page_title(pg, tr(S_WX_ALERTS));
    a_none = ui_label(pg, tr(S_WX_NO_ALERTS), NULL);
    lv_obj_align(a_none, LV_ALIGN_TOP_MID, 0, 120);
    for (int i = 0; i < WX_MAX_ALERTS; i++) {
        lv_obj_t *r = a_row[i] = ui_plain(pg);
        lv_obj_set_size(r, PW - 40, 48);
        lv_obj_set_pos(r, 20, 36 + i * 50);
        a_box[i] = ui_plain(r);
        lv_obj_set_size(a_box[i], 24, 24);
        lv_obj_set_pos(a_box[i], 0, 6);
        lv_obj_set_style_bg_opa(a_box[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(a_box[i], th->ink, 0);
        lv_obj_set_style_border_width(a_box[i], ui_line(), 0);
        a_txt[i] = ui_label(r, "", NULL);
        lv_obj_set_width(a_txt[i], PW - 80);
        lv_label_set_long_mode(a_txt[i], LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_pos(a_txt[i], 36, 4);
        a_sub[i] = ui_label(r, "", &lv_font_montserrat_14);
        lv_obj_set_width(a_sub[i], PW - 80);
        lv_label_set_long_mode(a_sub[i], LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_pos(a_sub[i], 36, 26);
    }
    a_note = ui_label(pg, tr(S_WX_ALERTS_NOTE), NULL);
    lv_obj_set_style_text_align(a_note, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(a_note, 4, 0);
    lv_obj_align(a_note, LV_ALIGN_BOTTOM_MID, 0, -8);
}

void app_weather_build(void)
{
    lv_obj_t *lay = ui_layer(SCREEN_WEATHER);
    lv_obj_t *w = ui_window(lay, WX, WY, WW, WH, tr(S_APP_WEATHER), NULL);
    msg = ui_label(w, "", NULL);
    lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(msg, 5, 0);
    lv_obj_align(msg, LV_ALIGN_CENTER, 0, 0);
    lv_obj_t *pages[NPAGES];
    tv = ui_pager(w, WW, WH, NPAGES, pages);
    if (th->mono) yellow_pat = ui_pattern(2, 2, 0, th->ink, th->paper);
    build_now(pages[0]);
    build_chart(pages[1]);
    build_hours(pages[2]);
    build_week(pages[3]);
    build_details(pages[4]);
    build_alerts(pages[5]);
    ui_pager_done(tv);
    refresh();
}

void ui_weather_page(int page) { if (tv) ui_pager_go(tv, page); }
lv_obj_t *app_weather_tv(void) { return (tv && !lv_obj_has_flag(tv, LV_OBJ_FLAG_HIDDEN)) ? tv : NULL; }

void app_weather_reset(void)
{
    tv = msg = a_note = NULL;
    yellow_pat = NULL;
    memset(big, 0, sizeof(big));        // ui_free_kept ya libero la memoria
    memset(mid, 0, sizeof(mid));
    memset(small, 0, sizeof(small));
}
