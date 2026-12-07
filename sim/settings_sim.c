// Ajustes del simulador: fichero clave=valor (por defecto
// sim/printdesk_settings.txt, ignorado por git; otro con PRINTDESK_SETTINGS).
#include "settings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *path(void)
{
    const char *p = getenv("PRINTDESK_SETTINGS");
    return p ? p : "sim/printdesk_settings.txt";
}

#define STR_FIELDS(X) X(ssid) X(wifi_pass) X(printer_ip) X(serial) X(access_code) X(city)

void settings_load(settings_t *s)
{
    settings_defaults(s);
    FILE *f = fopen(path(), "r");
    if (!f) return;
    char line[160];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        const char *k = line, *v = eq + 1;
#define LOAD(n) if (!strcmp(k, #n)) { strncpy(s->n, v, sizeof(s->n) - 1); continue; }
        STR_FIELDS(LOAD)
        if (!strcmp(k, "theme")) s->theme = (uint8_t)atoi(v);
        else if (!strcmp(k, "lang")) s->lang = (uint8_t)atoi(v);
        else if (!strcmp(k, "saver_min")) s->saver_min = (uint8_t)atoi(v);
        else if (!strcmp(k, "brightness")) s->brightness = (uint8_t)atoi(v);
        else if (!strcmp(k, "autoplay_s")) s->autoplay_s = (uint8_t)atoi(v);
    }
    fclose(f);
}

void settings_save(const settings_t *s)
{
    FILE *f = fopen(path(), "w");
    if (!f) { perror(path()); return; }
#define SAVE(n) fprintf(f, #n "=%s\n", s->n);
    STR_FIELDS(SAVE)
    fprintf(f, "theme=%d\nlang=%d\nsaver_min=%d\nbrightness=%d\nautoplay_s=%d\n", s->theme, s->lang,
            s->saver_min, s->brightness, s->autoplay_s);
    fclose(f);
}
