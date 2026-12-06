// Dos temas con los mismos widgets: 1984 (blanco y negro) y Platinum 1998.
#pragma once
#include "lvgl.h"
#include <stdbool.h>

typedef enum { THEME_1984 = 0, THEME_PLATINUM } theme_id_t;

typedef struct {
    theme_id_t id;
    bool mono;
    lv_color_t ink, paper;          // texto / fondo de ventana
    lv_color_t menu_bg, menu_line;
    lv_color_t win_bg, win_border;
    lv_color_t title_bg;            // fondo de la etiqueta del titulo
    lv_color_t stripe_a, stripe_b;  // rayas de la barra de titulo
    lv_color_t bar_bg, bar_a, bar_b, bar_border;
    lv_color_t desk_a, desk_b;      // escritorio (1984: tramado; Platinum: color liso)
    int border;                     // grosor del borde de ventana
    const lv_font_t *font, *font_big;
} theme_t;

const theme_t *theme_get(theme_id_t id);
