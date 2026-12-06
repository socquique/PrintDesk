#!/bin/sh
# Descarga LVGL (misma serie que Monitor SEN66) para el simulador de escritorio.
set -e
cd "$(dirname "$0")/../sim"
[ -d vendor/lvgl ] && { echo "LVGL ya esta en sim/vendor/lvgl"; exit 0; }
mkdir -p vendor
git clone --depth 1 --branch v9.5.0 https://github.com/lvgl/lvgl.git vendor/lvgl
