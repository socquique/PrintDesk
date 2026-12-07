# La interfaz y la logica son las mismas que compila el simulador (ui/, core/).
idf_component_register(
    SRCS "main.c" "settings_nvs.c"
         "../core/settings.c"
         "../ui/ui.c" "../ui/widgets.c" "../ui/app_settings.c" "../ui/theme.c"
         "../ui/i18n.c" "../ui/sprites.c" "../ui/icons_data.c"
    INCLUDE_DIRS "." "../ui" "../core"
    REQUIRES nvs_flash esp_timer
)
