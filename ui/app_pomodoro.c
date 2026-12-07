// App Pomodoro: 25/5 min con descanso largo cada 4. El reloj vive fuera de la
// ventana (sigue contando con ella cerrada y tras cambiar de tema); al acabar
// una fase se abre la ventana para avisar.
#include "ui_internal.h"
#include "i18n.h"
#include "sprites.h"
#include "../core/pomodoro.h"
#include <stdio.h>

#define WX 24
#define WY 40
#define WW 432
#define WH 420
#define BAR_W (WW - 64 - 2 * 2)

static pomodoro_t pomo;
static bool pomo_ready;
static lv_timer_t *timer;
static lv_obj_t *l_phase, *l_time, *fill, *l_done, *b_start, *tomatoes[8];
static lv_image_dsc_t *tomato_img;

static void refresh(void)
{
    if (!l_time) return;
    char b[32];
    snprintf(b, sizeof(b), "%02d:%02d", pomo.remaining_s / 60, pomo.remaining_s % 60);
    lv_label_set_text(l_time, b);
    lv_label_set_text(l_phase, tr(pomo.phase == POMO_WORK ? S_POMO_WORK
                                  : pomo.phase == POMO_BREAK ? S_POMO_BREAK : S_POMO_LONG));
    const int len = pomo_phase_len(pomo.phase);
    const int inner = BAR_W - 2 * ui_line() - 4;
    lv_obj_set_width(fill, inner * (len - pomo.remaining_s) / len);
    lv_label_set_text(lv_obj_get_child(b_start, 0), tr(pomo.running ? S_PAUSE : S_START));
    for (int i = 0; i < 8; i++) {
        if (i < pomo.done) lv_obj_remove_flag(tomatoes[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(tomatoes[i], LV_OBJ_FLAG_HIDDEN);
    }
    snprintf(b, sizeof(b), "%s %d", tr(S_POMO_TODAY), pomo.done);
    lv_label_set_text(l_done, b);
}

static void on_tick(lv_timer_t *t)
{
    (void)t;
    if (pomo_tick(&pomo, 1)) ui_show(SCREEN_POMODORO);   // fin de fase: aviso
    refresh();
}

static void on_start(lv_event_t *e) { (void)e; pomo_toggle(&pomo); refresh(); }
static void on_reset(lv_event_t *e) { (void)e; pomo_reset(&pomo); refresh(); }
static void on_skip(lv_event_t *e) { (void)e; pomo_skip(&pomo); refresh(); }

void app_pomodoro_build(void)
{
    if (!pomo_ready) { pomo_init(&pomo); pomo_ready = true; }
    if (!timer) timer = lv_timer_create(on_tick, 1000, NULL);   // uno solo, sobrevive a las reconstrucciones

    lv_obj_t *lay = ui_layer(SCREEN_POMODORO);
    lv_obj_t *w = ui_window(lay, WX, WY, WW, WH, tr(S_APP_POMODORO), NULL);

    lv_obj_t *im = lv_image_create(w);
    lv_image_set_src(im, ui_keep(sprite_icon(ICON_POMODORO, !th->mono, 3)));
    lv_obj_align(im, LV_ALIGN_TOP_MID, 0, UI_TITLE_H + 6);
    l_phase = ui_label(w, "", NULL);
    lv_obj_align(l_phase, LV_ALIGN_TOP_MID, 0, 138);
    l_time = ui_label(w, "25:00", &lv_font_montserrat_48);
    lv_obj_align(l_time, LV_ALIGN_TOP_MID, 0, 162);
    fill = ui_progress_bar(w, 30, 226, BAR_W, 20);

    // Un tomatito por pomodoro terminado (hasta 8)
    tomato_img = ui_keep(sprite_icon(ICON_POMODORO, !th->mono, 1));
    lv_obj_t *row = ui_plain(w);
    lv_obj_set_size(row, 8 * 36, 34);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 258);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 4, 0);
    for (int i = 0; i < 8; i++) {
        tomatoes[i] = lv_image_create(row);
        lv_image_set_src(tomatoes[i], tomato_img);
    }
    l_done = ui_label(w, "", NULL);
    lv_obj_align(l_done, LV_ALIGN_TOP_LEFT, 30, 298);

    lv_obj_t *btns = ui_plain(w);
    lv_obj_set_size(btns, WW - 40, 80);
    lv_obj_align(btns, LV_ALIGN_BOTTOM_MID, 0, -12);
    lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_row(btns, 10, 0);
    lv_obj_set_flex_align(btns, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    b_start = ui_button(btns, tr(S_START), on_start, NULL);
    ui_button(btns, tr(S_RESET), on_reset, NULL);
    ui_button(btns, tr(S_SKIP), on_skip, NULL);
    refresh();
}
