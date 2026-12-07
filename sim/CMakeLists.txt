# Simulador de escritorio (SDL2): la MISMA UI que el firmware, con datos de prueba.
#   ./scripts/setup_sim.sh          (una vez: descarga LVGL)
#   cmake -S sim -B sim/build -DCMAKE_BUILD_TYPE=Release && cmake --build sim/build -j
#   sim/build/printdesk_sim --theme platinum --screen progress
cmake_minimum_required(VERSION 3.16)
project(printdesk_sim C)
set(CMAKE_C_STANDARD 11)
set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(LV_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE STRING "" FORCE)
set(LV_CONF_BUILD_DISABLE_EXAMPLES ON)
set(LV_CONF_BUILD_DISABLE_DEMOS ON)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/vendor/lvgl lvgl)
find_package(SDL2 REQUIRED)
target_include_directories(lvgl PUBLIC ${SDL2_INCLUDE_DIRS})
target_link_libraries(lvgl PUBLIC SDL2::SDL2)
add_executable(printdesk_sim main.c settings_sim.c ${ROOT}/core/settings.c ${ROOT}/ui/ui.c ${ROOT}/ui/widgets.c ${ROOT}/ui/app_settings.c ${ROOT}/ui/app_pomodoro.c ${ROOT}/ui/app_weather.c ${ROOT}/ui/app_printer.c ${ROOT}/core/bambu.c ${ROOT}/core/pomodoro.c ${ROOT}/core/weather.c ${ROOT}/core/aemet.c $ENV{IDF_PATH}/components/json/cJSON/cJSON.c ${ROOT}/ui/theme.c ${ROOT}/ui/i18n.c ${ROOT}/ui/sprites.c ${ROOT}/ui/icons_data.c)
target_include_directories(printdesk_sim PRIVATE ${ROOT}/ui ${ROOT}/core $ENV{IDF_PATH}/components/json/cJSON)
target_link_libraries(printdesk_sim lvgl m)

# La misma version que el firmware (PROJECT_VER del CMakeLists.txt de la raiz)
file(STRINGS ${ROOT}/CMakeLists.txt PD_VER_LINE REGEX "set\\(PROJECT_VER")
string(REGEX MATCH "\"([^\"]+)\"" _ "${PD_VER_LINE}")
target_compile_definitions(printdesk_sim PRIVATE PRINTDESK_VERSION="${CMAKE_MATCH_1}")
