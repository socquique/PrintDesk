#include "settings.h"
#include <string.h>
void settings_defaults(settings_t *s)
{
    memset(s, 0, sizeof(*s));
    s->theme = 0;
    s->lang = 0;
    s->saver_min = 5;
}
