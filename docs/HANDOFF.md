# PrintDesk — estado para seguir (7-dic-2026)

**Qué hay:** firmware ESP-IDF 5.5.2 + LVGL 9.5 para la Waveshare ESP32-S3-Touch-LCD-4B, grabado y funcionando en la placa de Quique. Simulador SDL con la misma UI (`sim/`). Ver `docs/ARQUITECTURA.md` (decisiones) y `docs/competencia.md`.

- Arranque con manzana → escritorio con 4 apps. **Impresora** (datos reales por MQTT local, probado con la X2D), **Ajustes** (Red / Impresora / Pantalla, teclado en pantalla, tema e idioma en vivo, NVS). **Pomodoro** y **Tiempo**: «Muy pronto».
- Iconos de PixelLab (color + 1 bit) en `assets/icons/`, convertidos con `tools/icons2c.py`.

**Comandos**
- Simulador: `./scripts/setup_sim.sh` (una vez), `cmake -S sim -B sim/build && cmake --build sim/build -j`, `sim/build/printdesk_sim --theme platinum --lang es` (o `--shots dir`).
- Placa: `source ~/esp/esp-idf/export.sh && idf.py -p /dev/cu.usbmodem5CF70412111 build flash`.
- Prueba del parser: ver cabecera de `sim/test_bambu.c`.

**Pendiente (orden sugerido)**
1. Pomodoro y Tiempo (Open-Meteo con la ciudad de Ajustes; zona horaria hoy fija a España en `main/net.c`).
2. Salvapantallas de tostadoras (Quique quiere que se parezcan a las originales, con dibujo propio) cuando la impresora está parada.
3. Portal web para configurar desde el móvil (AP `PrintDesk-Setup`, 192.168.4.1): el QR ya está en la UI.
4. Fuente bitmap propia con acentos (hoy castellano sin tildes) y número grande del % en estilo retro.
5. Seguridad: incrustar la CA de Bambu y verificar CN = serie; quitar el TLS inseguro.
6. Log periódico del estado (sin secretos) para depurar; carrera menor al copiar `s_cur` entre tareas en `main/main.c`.
7. Publicar: instalador web (ESP Web Tools), ficha de MakerWorld. Siempre con permiso de Quique.

**Secretos:** la clave WiFi y el código de acceso viven solo en la NVS de la placa. Nunca en el repo, el chat ni el log.
