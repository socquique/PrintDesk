#include "theme.h"

#define C(h) LV_COLOR_MAKE(((h) >> 16) & 0xFF, ((h) >> 8) & 0xFF, (h) & 0xFF)

static theme_t T84 = {
    .id = THEME_1984, .mono = true,
    .ink = C(0x000000), .paper = C(0xFFFFFF),
    .menu_bg = C(0xFFFFFF), .menu_line = C(0x000000),
    .win_bg = C(0xFFFFFF), .win_border = C(0x000000), .title_bg = C(0xFFFFFF),
    .stripe_a = C(0x000000), .stripe_b = C(0xFFFFFF),
    .bar_bg = C(0xFFFFFF), .bar_a = C(0x000000), .bar_b = C(0xFFFFFF), .bar_border = C(0x000000),
    .desk_a = C(0x000000), .desk_b = C(0xFFFFFF),
    .border = 2,
};
static theme_t TPL = {
    .id = THEME_PLATINUM, .mono = false,
    .ink = C(0x000000), .paper = C(0xFFFFFF),
    .menu_bg = C(0xE4E4E4), .menu_line = C(0x555555),
    .win_bg = C(0xDDDDDD), .win_border = C(0x333333), .title_bg = C(0xD4D4D4),
    .stripe_a = C(0xFFFFFF), .stripe_b = C(0xC4C4C4),
    .bar_bg = C(0xF5F5F5), .bar_a = C(0x5C8FE0), .bar_b = C(0x9CC0F5), .bar_border = C(0x2A56A8),
    .desk_a = C(0x6B4FA0), .desk_b = C(0x6B4FA0),
    .border = 1,
};

const theme_t *theme_get(theme_id_t id)
{
    theme_t *t = (id == THEME_PLATINUM ? &TPL : &T84);
    t->font = &lv_font_unscii_16;
    t->font_big = &lv_font_montserrat_28;
    return t;
}
