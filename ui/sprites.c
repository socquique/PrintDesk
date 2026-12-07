#include "sprites.h"
#include <string.h>

lv_image_dsc_t *sprite_make(const char *const *rows, int w, int h,
                            const sprite_pal_t *pal, int npal, int scale)
{
    const int W = w * scale, H = h * scale;
    uint32_t *px = lv_malloc((size_t)W * H * 4);
    lv_image_dsc_t *d = lv_malloc(sizeof(*d));
    lv_memzero(d, sizeof(*d));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint32_t c = 0;
            for (int i = 0; i < npal; i++)
                if (pal[i].key == rows[y][x]) c = pal[i].argb;
            for (int dy = 0; dy < scale; dy++)
                for (int dx = 0; dx < scale; dx++)
                    px[(y * scale + dy) * W + x * scale + dx] = c;
        }
    d->header.magic = LV_IMAGE_HEADER_MAGIC;
    d->header.cf = LV_COLOR_FORMAT_ARGB8888;
    d->header.w = W; d->header.h = H;
    d->header.stride = W * 4;
    d->data_size = (uint32_t)W * H * 4;
    d->data = (const uint8_t *)px;
    return d;
}

// 16x16. '#'=contorno, 'w'=carcasa, 's'=pantalla, 'e'=ojos y boca
static const char *HAPPY[16] = {
    "................",
    "..############..",
    ".#wwwwwwwwwwww#.",
    ".#w##########w#.",
    ".#w#ssssssss#w#.",
    ".#w#ssessess#w#.",
    ".#w#seseeses#w#.",
    ".#w#sesssses#w#.",
    ".#w#sseeeess#w#.",
    ".#w#ssssssss#w#.",
    ".#w##########w#.",
    ".#wwwwwwwwwwww#.",
    ".#w####wwwwwwww#",
    ".#wwwwwwwwwwww#.",
    "..############..",
    "...##########...",
};

lv_image_dsc_t *sprite_happy_desktop(bool color, int scale)
{
    const sprite_pal_t pal[] = {
        {'#', 0xFF000000}, {'e', 0xFF000000},
        {'w', color ? 0xFFE6E1F2 : 0xFFFFFFFF},
        {'s', color ? 0xFF9FD4F5 : 0xFFFFFFFF},
    };
    return sprite_make(HAPPY, 16, 16, pal, 4, scale);
}

static const char *DOC[16] = {
    "................",
    "..#######.......",
    "..#wwwww##......",
    "..#wwwww#w#.....",
    "..#wwwww####....",
    "..#wwwwwwww#....",
    "..#w#####ww#....",
    "..#wwwwwwww#....",
    "..#w#####ww#....",
    "..#wwwwwwww#....",
    "..#w###wwww#....",
    "..#wwwwwwww#....",
    "..#wwwwwwww#....",
    "..###########...",
    "................",
    "................",
};
lv_image_dsc_t *sprite_document(int scale)
{
    const sprite_pal_t pal[] = {{'#', 0xFF000000}, {'w', 0xFFFFFFFF}};
    return sprite_make(DOC, 16, 16, pal, 2, scale);
}

// ------------------------------------------------------------ iconos 16x16
static const char *APPLE[16] = {
    "................",
    ".......s..ll....",
    ".......s.lll....",
    ".......sll......",
    "...####.####....",
    "..#rrrr#rrrr#...",
    ".#rhrrrrrrrrr#..",
    ".#rhrrrrrrrrr#..",
    ".#rrrrrrrrrrr#..",
    ".#rrrrrrrrrrr#..",
    ".#rrrrrrrrrrr#..",
    "..#rrrrrrrrr#...",
    "..#rrrrrrrrr#...",
    "...#rrr#rrr#....",
    "....###.###.....",
    "................",
};
static const char *PRINTER[16] = {
    "................",
    ".##############.",
    ".#wwwwwwwwwwww#.",
    ".#w##########w#.",
    ".#wwwww##wwwww#.",
    ".#wwwww##wwwww#.",
    ".#wwwww#wwwwww#.",
    ".#wwwwwooowwww#.",
    ".#wwwwooooowww#.",
    ".#wwwwooooowww#.",
    ".#w##########w#.",
    ".#wwwwwwwwwwww#.",
    ".##############.",
    "..##........##..",
    "................",
    "................",
};
static const char *TOMATO[16] = {
    "................",
    ".......l........",
    ".....l.l.l......",
    "....##lll##.....",
    "..##rrlllrr##...",
    ".#rrrrrlrrrrr#..",
    "#rhrrrrrrrrrrr#.",
    "#rhrrrrrrrrrrr#.",
    "#rrrrrrrrrrrrr#.",
    "#rrrrrrrrrrrrr#.",
    "#rrrrrrrrrrrrr#.",
    ".#rrrrrrrrrrr#..",
    "..##rrrrrrr##...",
    "....#######.....",
    "................",
    "................",
};
static const char *WEATHER[16] = {
    "................",
    "....y..y..y.....",
    ".....yyyyy......",
    "..y.yyyyyyy.y...",
    "....yyyyyyy.....",
    "...yyyy####.....",
    "..y.yy#cccc#....",
    ".....#cccccc##..",
    "...###cccccccc#.",
    "..#cccccccccccc#",
    "..#cccccccccccc#",
    "...############.",
    "................",
    "................",
    "................",
    "................",
};
static const char *SETTINGS[16] = {
    "................",
    ".##############.",
    ".#wwwwwwwwwwww#.",
    ".#ww#www#www#w#.",
    ".#w###ww#www#w#.",
    ".#ww#www#w###w#.",
    ".#ww#www#www#w#.",
    ".#ww#ww###ww#w#.",
    ".#ww#www#www#w#.",
    ".#ww#www#www#w#.",
    ".#wwwwwwwwwwww#.",
    ".##############.",
    "......####......",
    "................",
    "................",
    "................",
};

lv_image_dsc_t *sprite_icon(icon_id_t id, bool color, int scale)
{
    // En el tema 1984 todo es blanco y negro: los rellenos van en blanco y el
    // sol y la hoja en negro, como en los iconos de 1 bit.
    const uint32_t K = 0xFF000000, Wh = 0xFFFFFFFF;
    const sprite_pal_t pal[] = {
        {'#', K},
        {'w', color ? 0xFFEDEDED : Wh},
        {'r', color ? 0xFFD9342B : Wh},
        {'h', color ? 0xFFF7A29A : K},
        {'l', color ? 0xFF3E9B3E : K},
        {'s', color ? 0xFF6B4423 : K},
        {'o', color ? 0xFFF08A24 : K},
        {'y', color ? 0xFFF5C518 : K},
        {'c', Wh},
    };
    const char *const *rows = id == ICON_APPLE ? APPLE : id == ICON_PRINTER ? PRINTER
                            : id == ICON_POMODORO ? TOMATO : id == ICON_WEATHER ? WEATHER : SETTINGS;
    return sprite_make(rows, 16, 16, pal, (int)(sizeof(pal) / sizeof(pal[0])), scale);
}
