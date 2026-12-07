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

// ------------------------------------------------------------ iconos 32x32
// Dibujados con PixelLab (assets/icons), convertidos por tools/icons2c.py.
extern const uint32_t *const ICON_DATA[ICON_COUNT][2];

lv_image_dsc_t *sprite_icon(icon_id_t id, bool color, int scale)
{
    const uint32_t *src = ICON_DATA[id][color ? 1 : 0];
    const int W = 32 * scale;
    uint32_t *px = lv_malloc((size_t)W * W * 4);
    for (int y = 0; y < W; y++)
        for (int x = 0; x < W; x++)
            px[y * W + x] = src[(y / scale) * 32 + x / scale];
    lv_image_dsc_t *d = lv_malloc(sizeof(*d));
    lv_memzero(d, sizeof(*d));
    d->header.magic = LV_IMAGE_HEADER_MAGIC;
    d->header.cf = LV_COLOR_FORMAT_ARGB8888;
    d->header.w = W; d->header.h = W; d->header.stride = W * 4;
    d->data_size = (uint32_t)W * W * 4;
    d->data = (const uint8_t *)px;
    return d;
}
