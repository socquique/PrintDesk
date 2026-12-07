// App Tiempo: ahora (icono, temperatura, viento, humedad) y 4 dias. Los datos
// los trae la plataforma (Open-Meteo) y llegan por ui_set_weather().
#include "ui_internal.h"
#include "i18n.h"
#include "sprites.h"
#include <stdio.h>
#include <string.h>

#define WX 24
#define WY 40
#define WW 432
#define WH 420

static weather_t g_wx;
static wx_status_t g_st = WXS_NO_CITY;
static lv_obj_t *now_box, *msg, *l_place, *im_now, *l_temp, *l_desc, *l_extra;
static lv_obj_t *col_day[WX_DAYS], *col_img[WX_DAYS], *col_t[WX_DAYS];
static lv_image_dsc_t *big[7], *small[7];   // iconos por wx_kind_t, escalados una vez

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

static void refresh(void)
{
    if (!now_box) return;
    if (g_st != WXS_OK || !g_wx.valid) {
        lv_obj_add_flag(now_box, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(msg, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(msg, tr(g_st == WXS_NO_CITY ? S_WX_NO_CITY : g_st == WXS_LOADING ? S_WX_LOADING : S_WX_ERROR));
        return;
    }
    lv_obj_remove_flag(now_box, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(msg, LV_OBJ_FLAG_HIDDEN);
    char b[64];
    lv_label_set_text(l_place, g_wx.place);
    lv_image_set_src(im_now, img(big, g_wx.kind, 3));
    snprintf(b, sizeof(b), "%d\xC2\xB0", g_wx.temp);            // grado en UTF-8
    lv_label_set_text(l_temp, b);
    lv_label_set_text(l_desc, tr((str_id_t)(S_WX_CLEAR + g_wx.kind)));
    snprintf(b, sizeof(b), "%s %d km/h\n%s %d%%", tr(S_WX_WIND), g_wx.wind_kmh, tr(S_WX_HUM), g_wx.humidity);
    lv_label_set_text(l_extra, b);
    for (int i = 0; i < WX_DAYS; i++) {
        lv_label_set_text(col_day[i], tr((str_id_t)(S_DAY_MON + g_wx.day[i].weekday)));
        lv_image_set_src(col_img[i], img(small, g_wx.day[i].kind, 2));
        snprintf(b, sizeof(b), "%d\xC2\xB0/%d\xC2\xB0", g_wx.day[i].tmax, g_wx.day[i].tmin);
        lv_label_set_text(col_t[i], b);
    }
}

void ui_set_weather(const weather_t *w, wx_status_t st)
{
    if (w) g_wx = *w;
    g_st = st;
    char t[16] = "";
    if (st == WXS_OK && g_wx.valid) snprintf(t, sizeof(t), "%d\xC2\xB0", g_wx.temp);
    ui_menu_set_temp(t);
    refresh();
}

void app_weather_build(void)
{
    lv_obj_t *lay = ui_layer(SCREEN_WEATHER);
    lv_obj_t *w = ui_window(lay, WX, WY, WW, WH, tr(S_APP_WEATHER), NULL);

    msg = ui_label(w, "", NULL);
    lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(msg, 5, 0);
    lv_obj_align(msg, LV_ALIGN_CENTER, 0, 0);

    now_box = ui_plain(w);
    lv_obj_set_size(now_box, WW - 2 * th->border, WH - 24);
    lv_obj_set_pos(now_box, 0, 22);
    l_place = ui_label(now_box, "", NULL);
    lv_obj_align(l_place, LV_ALIGN_TOP_MID, 0, 10);
    im_now = lv_image_create(now_box);
    lv_obj_set_pos(im_now, 36, 40);
    l_temp = ui_label(now_box, "", &lv_font_montserrat_48);
    lv_obj_set_pos(l_temp, 170, 44);
    l_desc = ui_label(now_box, "", NULL);
    lv_obj_set_pos(l_desc, 170, 104);
    l_extra = ui_label(now_box, "", NULL);
    lv_obj_set_style_text_line_space(l_extra, 4, 0);
    lv_obj_set_pos(l_extra, 36, 150);

    // Separador y prevision de 4 dias
    lv_obj_t *sep = ui_plain(now_box);
    lv_obj_set_pos(sep, 20, 204);
    lv_obj_set_size(sep, WW - 44, ui_line());
    lv_obj_set_style_bg_color(sep, th->ink, 0);
    lv_obj_set_style_bg_opa(sep, LV_OPA_COVER, 0);
    const int cw = (WW - 40) / WX_DAYS;
    for (int i = 0; i < WX_DAYS; i++) {
        lv_obj_t *c = ui_plain(now_box);
        lv_obj_set_pos(c, 20 + i * cw, 216);
        lv_obj_set_size(c, cw, 150);
        col_day[i] = ui_label(c, "", NULL);
        lv_obj_align(col_day[i], LV_ALIGN_TOP_MID, 0, 0);
        col_img[i] = lv_image_create(c);
        lv_obj_align(col_img[i], LV_ALIGN_TOP_MID, 0, 24);
        col_t[i] = ui_label(c, "", &lv_font_montserrat_16);
        lv_obj_align(col_t[i], LV_ALIGN_TOP_MID, 0, 96);
    }
    refresh();
}

void app_weather_reset(void)
{
    now_box = msg = NULL;
    memset(big, 0, sizeof(big));       // ui_free_kept ya libero la memoria
    memset(small, 0, sizeof(small));
}
