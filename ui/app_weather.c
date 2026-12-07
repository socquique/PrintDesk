// App Tiempo: cinco paginas que se pasan deslizando.
//   1 Ahora  2 Proximas horas  3 Siete dias  4 Detalles  5 Avisos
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
#define NPAGES 5

static weather_t g_wx;
static wx_status_t g_st = WXS_NO_CITY;
static lv_obj_t *tv, *msg;
// 1 Ahora
static lv_obj_t *l_place, *im_now, *l_temp, *l_desc, *l_maxmin, *l_extra, *banner, *l_banner;
// 2 Horas
static lv_obj_t *h_hour[WX_HOURS], *h_img[WX_HOURS], *h_temp[WX_HOURS], *h_rain[WX_HOURS];
// 3 Semana
static lv_obj_t *d_name[WX_DAYS], *d_img[WX_DAYS], *d_temp[WX_DAYS], *d_rain[WX_DAYS];
// 4 Detalles
static lv_obj_t *k_feels, *k_gust, *k_press, *k_uv, *k_rise, *k_set, *k_rain;
// 5 Avisos
static lv_obj_t *a_row[WX_MAX_ALERTS], *a_box[WX_MAX_ALERTS], *a_txt[WX_MAX_ALERTS], *a_none;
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

static void show(lv_obj_t *o, bool v)
{
    if (v) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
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
    lv_image_set_src(im_now, img(big, g_wx.kind, 3));
    snprintf(b, sizeof(b), "%d" DEG, g_wx.temp);
    lv_label_set_text(l_temp, b);
    lv_label_set_text(l_desc, tr((str_id_t)(S_WX_CLEAR + g_wx.kind)));
    snprintf(b, sizeof(b), "%d" DEG " / %d" DEG, g_wx.day[0].tmax, g_wx.day[0].tmin);
    lv_label_set_text(l_maxmin, b);
    snprintf(b, sizeof(b), "%s %d km/h\n%s %d%%", tr(S_WX_WIND), g_wx.wind_kmh, tr(S_WX_HUM), g_wx.humidity);
    lv_label_set_text(l_extra, b);
    show(banner, g_wx.nalerts > 0);
    if (g_wx.nalerts > 0) {
        char first[64];
        alert_text(first, sizeof(first), 0);
        if (g_wx.nalerts > 1) snprintf(b, sizeof(b), "! %s (+%d)", first, g_wx.nalerts - 1);
        else snprintf(b, sizeof(b), "! %s", first);
        lv_label_set_text(l_banner, b);
    }
    // 2 Horas
    for (int i = 0; i < WX_HOURS; i++) {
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
    // 5 Avisos
    show(a_none, g_wx.nalerts == 0);
    for (int i = 0; i < WX_MAX_ALERTS; i++) {
        show(a_row[i], i < g_wx.nalerts);
        if (i >= g_wx.nalerts) continue;
        alert_text(b, sizeof(b), i);
        lv_label_set_text(a_txt[i], b);
        const bool orange = g_wx.alert[i].level >= 2;
        if (th->mono) {                     // naranja: negro; amarillo: tramado
            lv_obj_set_style_bg_color(a_box[i], orange ? th->ink : th->paper, 0);
            lv_obj_set_style_bg_image_src(a_box[i], orange ? NULL : yellow_pat, 0);
            lv_obj_set_style_bg_image_tiled(a_box[i], true, 0);
        } else {
            lv_obj_set_style_bg_color(a_box[i], lv_color_hex(orange ? 0xF08A24 : 0xF5C518), 0);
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

static void build_now(lv_obj_t *pg)
{
    l_place = ui_label(pg, "", NULL);
    lv_obj_align(l_place, LV_ALIGN_TOP_MID, 0, 8);
    im_now = lv_image_create(pg);
    lv_obj_set_pos(im_now, 36, 40);
    l_temp = ui_label(pg, "", &lv_font_montserrat_48);
    lv_obj_set_pos(l_temp, 170, 40);
    l_desc = ui_label(pg, "", NULL);
    lv_obj_set_pos(l_desc, 170, 98);
    l_maxmin = ui_label(pg, "", &lv_font_montserrat_16);
    lv_obj_set_pos(l_maxmin, 170, 120);
    l_extra = ui_label(pg, "", NULL);
    lv_obj_set_style_text_line_space(l_extra, 4, 0);
    lv_obj_set_pos(l_extra, 36, 160);
    // Aviso destacado (caja invertida)
    banner = ui_plain(pg);
    lv_obj_set_size(banner, PW - 48, 64);
    lv_obj_set_pos(banner, 24, 230);
    lv_obj_set_style_bg_color(banner, th->mono ? th->ink : lv_color_hex(0xF5C518), 0);
    lv_obj_set_style_bg_opa(banner, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(banner, th->ink, 0);
    lv_obj_set_style_border_width(banner, ui_line(), 0);
    lv_obj_set_style_pad_all(banner, 8, 0);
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
    for (int i = 0; i < WX_HOURS; i++) {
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
        lv_obj_set_size(r, PW - 40, 50);
        lv_obj_set_pos(r, 20, 40 + i * 52);
        a_box[i] = ui_plain(r);
        lv_obj_set_size(a_box[i], 24, 24);
        lv_obj_align(a_box[i], LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_set_style_bg_opa(a_box[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(a_box[i], th->ink, 0);
        lv_obj_set_style_border_width(a_box[i], ui_line(), 0);
        a_txt[i] = ui_label(r, "", NULL);
        lv_obj_set_width(a_txt[i], PW - 80);
        lv_label_set_long_mode(a_txt[i], LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_line_space(a_txt[i], 3, 0);
        lv_obj_align(a_txt[i], LV_ALIGN_LEFT_MID, 36, 0);
    }
    lv_obj_t *note = ui_label(pg, tr(S_WX_ALERTS_NOTE), NULL);
    lv_obj_set_style_text_align(note, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(note, 4, 0);
    lv_obj_align(note, LV_ALIGN_BOTTOM_MID, 0, -14);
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
    build_hours(pages[1]);
    build_week(pages[2]);
    build_details(pages[3]);
    build_alerts(pages[4]);
    refresh();
}

void ui_weather_page(int page) { if (tv) ui_pager_go(tv, page); }

void app_weather_reset(void)
{
    tv = msg = NULL;
    yellow_pat = NULL;
    memset(big, 0, sizeof(big));        // ui_free_kept ya libero la memoria
    memset(mid, 0, sizeof(mid));
    memset(small, 0, sizeof(small));
}
