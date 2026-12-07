// Sprites de pixel art propios: se dibujan con texto y se pre-escalan una vez
// al arrancar (nada de escalar en cada fotograma: regla 1 de rendimiento).
#pragma once
#include "lvgl.h"

typedef struct { char key; uint32_t argb; } sprite_pal_t;

// rows: h cadenas de w caracteres; '.' = transparente.
lv_image_dsc_t *sprite_make(const char *const *rows, int w, int h,
                            const sprite_pal_t *pal, int npal, int scale);

// Icono propio de bienvenida: ordenador de sobremesa sonriente.
lv_image_dsc_t *sprite_happy_desktop(bool color, int scale);

// Manzana de fruta (con tallo y hoja, sin mordisco: no es el logotipo de Apple)
// e iconos de las aplicaciones del escritorio.
typedef enum { ICON_APPLE = 0, ICON_PRINTER, ICON_POMODORO, ICON_WEATHER, ICON_SETTINGS } icon_id_t;
lv_image_dsc_t *sprite_icon(icon_id_t id, bool color, int scale);
// Icono de documento para la ventana de progreso.
lv_image_dsc_t *sprite_document(int scale);
