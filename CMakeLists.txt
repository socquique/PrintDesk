# Firmware PrintDesk para la Waveshare ESP32-S3-Touch-LCD-4B.
#   source ~/esp/esp-idf/export.sh && idf.py build flash monitor
cmake_minimum_required(VERSION 3.16)
set(PROJECT_VER "0.3.5")   # subir en cada publicacion (lo lee el instalador web)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(printdesk)
