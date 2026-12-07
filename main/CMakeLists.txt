# La interfaz y la logica son las mismas que compila el simulador (ui/, core/).
idf_component_register(
    SRCS "main.c" "lv_mem_psram.c" "settings_nvs.c" "net.c" "bambu_client.c" "weather_client.c" "ota_client.c" "power.c"
         "../core/settings.c" "../core/bambu.c" "../core/pomodoro.c" "../core/weather.c" "../core/aemet.c" "../core/version.c"
         "../ui/ui.c" "../ui/widgets.c" "../ui/app_settings.c" "../ui/app_pomodoro.c" "../ui/app_weather.c" "../ui/app_printer.c" "../ui/theme.c"
         "../ui/i18n.c" "../ui/sprites.c" "../ui/icons_data.c"
    INCLUDE_DIRS "." "../ui" "../core"
    WHOLE_ARCHIVE   # lv_mem_psram.c lo llama LVGL, que se enlaza despues
    REQUIRES nvs_flash esp_timer esp_wifi esp_netif mqtt json esp_http_client mbedtls esp_https_ota app_update esp_driver_ledc
)
