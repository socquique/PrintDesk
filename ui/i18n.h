#pragma once
typedef enum { LANG_EN = 0, LANG_ES, LANG_COUNT } lang_t;
typedef enum {
    S_MENU_APP, S_MENU_FILE, S_MENU_VIEW, S_MENU_SPECIAL,
    S_WELCOME, S_WELCOME_SUB, S_SEARCHING,
    S_PRINTING, S_PAUSED, S_FINISHED, S_FAILED, S_IDLE, S_OFFLINE,
    S_PROGRESS, S_REMAINING, S_LAYER, S_NOZZLE, S_BED, S_ENDS_AT,
    S_STARTING, S_APP_PRINTER, S_APP_POMODORO, S_APP_WEATHER, S_APP_SETTINGS, S_SOON,
    S_COUNT
} str_id_t;
void i18n_set_lang(lang_t l);
lang_t i18n_lang_from_code(const char *code);
const char *tr(str_id_t id);
