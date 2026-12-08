# PrintDesk — estado para seguir (7-dic-2026)

**Qué hay:** firmware ESP-IDF 5.5.2 + LVGL 9.5 para la Waveshare ESP32-S3-Touch-LCD-4B, grabado y funcionando en la placa de Quique. Simulador SDL con la misma UI (`sim/`). Ver `docs/ARQUITECTURA.md` (decisiones) y `docs/competencia.md`.

- Arranque con manzana → escritorio con 4 apps, todas hechas:
  - **Impresora:** datos reales por MQTT local, probado con la X2D. Cuatro páginas deslizables: Progreso, Cabezales (doble cabezal), Filamento (AMS 2 Pro, AMS HT, externa; en 1984 los colores van en tramado), Estado (ventiladores, velocidad, WiFi, luz, avisos HMS). Muestra real anonimizada en `sim/fixtures/x2d_idle.json`. **Sin verificar** con la impresora imprimiendo: el objetivo de temperatura de cada cabezal (16 bits altos de `extruder.info[].temp`) y qué cabezal está en uso (`extruder.state >> 4`).
  - **Pomodoro:** 25/5 y descanso largo cada 4; sigue contando con la ventana cerrada y la abre al acabar cada fase. Sin sonido todavía.
  - **Tiempo:** Open-Meteo con la ciudad de Ajustes, refresco cada 15 min; temperatura también en la barra de menús. Probado en la placa con Denia. Cinco páginas: Ahora, Próximas horas, 7 días, Detalles, Avisos. Los avisos son **propios** (umbrales sobre la previsión, hoy y mañana), no los oficiales: MeteoAlarm/AEMET da todo España en 1,5 MB, demasiado para la placa sin un servidor intermedio.
  - **Ajustes:** Red / Impresora / Pantalla, teclado en pantalla, tema e idioma en vivo, NVS.
- Iconos de PixelLab (color + 1 bit) en `assets/icons/`, convertidos con `tools/icons2c.py`.

**Comandos**
- Simulador: `./scripts/setup_sim.sh` (una vez), `cmake -S sim -B sim/build && cmake --build sim/build -j`, `sim/build/printdesk_sim --theme platinum --lang es` (o `--shots dir`).
- Placa: `source ~/esp/esp-idf/export.sh && idf.py -p /dev/cu.usbmodem5CF70412111 build flash`.
- Pruebas de la lógica: cabeceras de `sim/test_bambu.c` y `sim/test_core.c`.
- Python de sistema para `tools/` (PIL): no el del entorno de ESP-IDF.

**Memoria:** LVGL reserva en PSRAM (`main/lv_mem_psram.c`, `CONFIG_LV_USE_CUSTOM_MALLOC`); la RAM interna queda para TLS (~210 KB libres). Depurar informes de la impresora: `PRINTDESK_DUMP_JSON 1` en `main/bambu_client.c` (vuelca por serie; lleva el nº de serie, no guardarlo en git sin anonimizar).

**Pendiente (orden sugerido)**
1. Zona horaria: hoy fija a España en `main/net.c` (Open-Meteo devuelve la de la ciudad: usarla). Sonido al acabar un pomodoro (la placa tiene altavoz, ES8311).
2. Comprobar el doble cabezal imprimiendo (ver arriba). Avisos oficiales vía un pequeño servidor si Quique lo quiere.
3. Salvapantallas de tostadoras (Quique quiere que se parezcan a las originales, con dibujo propio) cuando la impresora está parada.
4. Portal web para configurar desde el móvil (AP `PrintDesk-Setup`, 192.168.4.1): el QR ya está en la UI.
5. Fuente bitmap propia con acentos (hoy castellano sin tildes) y número grande del % en estilo retro.
6. Seguridad: incrustar la CA de Bambu y verificar CN = serie; quitar el TLS inseguro.
7. Log periódico del estado (sin secretos) para depurar; carrera menor al copiar `s_cur` entre tareas en `main/main.c`.
8. Publicar: instalador web (ESP Web Tools), ficha de MakerWorld. Siempre con permiso de Quique.

**Secretos:** la clave WiFi y el código de acceso viven solo en la NVS de la placa. Nunca en el repo, el chat ni el log.

## Publicado (7-dic-2026)
- Repo público https://github.com/socquique/PrintDesk (PolyForm NC). Instalador web https://socquique.github.io/PrintDesk/ desde la rama `gh-pages` (worktree en `~/proyectos/PrintDesk-pages`; binario fusionado `idf.py merge-bin -o <ruta absoluta>`; subir `PROJECT_VER` en `CMakeLists.txt` y el `manifest.json` en cada versión). v0.1.0 comprobada byte a byte.
- MakerWorld: las dos fichas (3760574 Mac, 3760562 G3) llevan el bloque «Firmware: PrintDesk» y la etiqueta «bambu lab monitor»; el G3, 5 fotos con PrintDesk. Faltan fotos del Mac con el firmware.
- Afiliados: solo en el README, con enlaces de BÚSQUEDA con tag (no se pudieron verificar ASIN: Amazon bloqueado en los navegadores). Cambiar por ASIN exactos cuando Quique pase los enlaces de sus pedidos.

## Avisos oficiales (investigado 7-dic-2026)
- **España: AEMET RSS por provincia o zona, sin clave, ~3 KB.** Base `https://www.aemet.es/documentos_d/eltiempo/prediccion/avisos/rss/`: provincia `CAP_AFAP{CCAA}{prov}_RSS.xml` (Alicante = `CAP_AFAP7703`), zona `CAP_AFAZ{CCAA}{prov}{zona}_RSS.xml` (Litoral sur de Alicante = `CAP_AFAZ770303`). Nivel y fenómeno van en el texto de title/description; cada item enlaza a un CAP 1.2. Reutilización libre con «Fuente: AEMET» (nota legal).
- MeteoAlarm: feed por país de megas (Alemania 7,6 MB): inviable sin servidor. Bright Sky (`api.brightsky.dev/alerts?lat=&lon=`) solo Alemania. NWS de EE. UU. sin verificar.
- **Hecho en 0.2.0:** si la ciudad está en España, avisos oficiales de AEMET de su provincia (`core/aemet.c`: tabla de 59 feeds, nombre de provincia del geocoding de Open-Meteo, isla más cercana en Baleares/Canarias; se juntan repetidos y se quitan los pasados). Fuera de España, los propios. «Ciudad, CC» fuerza el país (`countryCode`).

## Versión publicada: 0.2.0 (7-dic-2026)
Avisos AEMET, brillo y «Pasar páginas solo» en Ajustes, salvapantallas retirado (Quique). Pila de LVGL a 16 KB (con 7 KB se desbordaba al rehacer la interfaz). NVS acepta el blob corto de 0.1.0: campos nuevos de `settings_t` siempre al final.

## Siguiente (pedido por Quique, 7-dic-2026): red y actualizaciones
Hacer con Opus, en este orden:
1. **Panel web en la placa** (`http://printdesk.local` + IP): ajustes (WiFi, impresora, ciudad, tema, idioma, brillo, avance) y **subida de `.bin` por la red** (OTA manual). Protegido con un PIN que se muestra en la pantalla. Reutilizar lo de `~/proyectos/Monitor SEN66` (servidor web, mDNS, OTA).
2. **Configuración inicial desde el móvil**: punto de acceso `PrintDesk-Setup` + portal cautivo en 192.168.4.1 con el mismo panel; volver a mostrar el botón «Desde el móvil» (`PRINTDESK_PHONE_SETUP` en `ui/app_settings.c`, el QR ya está hecho).
3. **«Buscar actualización»** en Ajustes + comprobación diaria: leer `firmware/manifest.json` de GitHub Pages, descargar por HTTPS la **imagen solo de app** (publicarla junto a la fusionada del instalador; no confundirlas), barra de progreso retro, y rollback automático (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`, marcar válida tras arrancar y conectar). La tabla de particiones ya tiene ota_0/ota_1.
Probar con una 0.2.1 de prueba. Publicar solo con el OK de Quique.

## 0.3.0 (publicada el 7-dic-2026): actualizacion por WiFi y bateria
- **Ajustes > Red > Firmware:** version, «Buscar actualizacion» → «Instalar X», barra de descarga, reinicio. Comprobacion sola 2 min despues de tener red y luego cada 24 h; si hay nueva, el icono del escritorio pasa a «Ajustes (1)». Una cuarta pestana no cabe con la fuente de 16 px por letra.
- `main/ota_client.c`: lee `https://socquique.github.io/PrintDesk/firmware/manifest.json` (`version` + campo nuevo **`ota`** = nombre de la imagen **solo de app**, `build/printdesk.bin`, junto al manifest). Sin `ota` o con una ruta en vez de un nombre, no actualiza. Comparacion en `core/version.c` (pruebas en `sim/test_core.c`).
- **Rollback** (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`): la version nueva arranca a prueba y se confirma al conectar a la WiFi (o enseguida si no hay red configurada). El gestor de arranque no se actualiza por OTA: solo lo trae el USB o el instalador web. Las placas con 0.1.0/0.2.0 no tienen OTA: pasan a la 0.3.0 por el instalador web una vez.
- **Probado en la placa:** una 0.3.0 de prueba (servidor HTTP local) encontro una 0.3.1, la descargo en 23 s, reinicio en ota_1 y la confirmo al tener IP. Luego grabada la 0.3.0 final por USB.
- **Bateria:** AXP2101 por I2C (0x34, mismo bus que el tactil; `main/power.c`, solo lee registros). En la barra de menus: sin USB, pila y %; con USB cargando, rayo y %; con USB sin cargar, solo el rayo. **Probado con Quique:** con USB, quitar la bateria no cambia ningun registro (REG00 bit3 sigue a 1, REG01 = 0x14 «carga terminada», ~4,2 V en el conector), asi que una bateria llena y ninguna bateria son iguales; al enchufar el USB con la bateria puesta pasa a cargar (REG01 = 0x33). `power_debug()` registra los registros en el log cuando cambian (cada 2 s).
- **Publicada asi (repetir en cada version):** en `gh-pages`, `firmware/printdesk-0.3.0.bin` (fusionada, para el instalador) + `firmware/printdesk-0.3.0-app.bin` (`build/printdesk.bin`, para la OTA) + `manifest.json` con `"version": "0.3.0"`, `"ota": "printdesk-0.3.0-app.bin"` y `builds` apuntando a la fusionada. La primera OTA real contra GitHub sera la 0.3.1: probarla en la placa de Quique antes de anunciarla.
- Botones del canto: **BOOT** (GPIO0) pone el chip en modo de grabacion si se pulsa al arrancar; despues es un boton libre. **PWR** va al AXP2101: pulsacion larga enciende/apaga con bateria; **la corta suspende y despierta la pantalla** (`key_task` en `main/main.c`, sondea REG 0x49 bit 3 cada 100 ms): PWM fijo al 100 % (la luz va invertida: alto = apagada; el 0 % del BSP deja un pulso) y un escudo negro opaco en `lv_layer_top` que tapa la imagen y se traga los toques; lo demas sigue funcionando.
- Barra de menus sin «Archivo» (Quique: no hacia nada y chocaba con la bateria).
- Arranque: la manzana se pinta antes de construir las apps y la luz se enciende despues (`ui_splash`): imagen a los 2,6 s del encendido en vez de 3,3. Lo que queda es hardware: 0,9 s de chip y PSRAM, ~1,6 s de pantalla y tactil (600 ms de esperas de reinicio del GT911 y ~250 ms del ST7701 en el BSP/componentes gestionados; no tocar ahi).

## 0.3.1 (8-dic-2026): primera OTA real
- Tiempo: sin avisos no sale la pagina de Avisos (`ui_pager_show`, la oculta con su punto). El carrusel pasa de la ultima pagina a la primera hacia delante: la primera se coloca un momento detras de la ultima y al llegar vuelve a su sitio (`ui_pager_next`/`pager_unwrap` en `ui/widgets.c`). Vale tambien para Impresora.
- Quique la instalo desde Ajustes > Red (0.3.0 -> 0.3.1): primera OTA real contra GitHub, bien (8-dic-2026).

## 0.3.2 (8-dic-2026): toque en las paginas
- Toque en una pagina (Impresora y Tiempo): con avance automatico, el primero la deja fija (marca ‖ junto a los puntos) y el siguiente pasa de pagina y vuelve a avanzar sola; sin avance automatico, cada toque pasa de pagina (`on_tap` en `ui/widgets.c`; `ui_pager_done` hace que los toques de cualquier hijo lleguen al tileview).
- **Camara de la impresora: descartada (Quique, 8-dic-2026).** La X2D (como X1/H2/P2S) da RTSPS H.264 ~1080p en el puerto 322 y el ESP32-S3 no lo puede descodificar (PrintSphere/BambuSphere tampoco la muestran en esos modelos). Solo seria posible con un go2rtc en un ordenador o Home Assistant que la convierta en JPEG (`/api/frame.jpeg`).

## 0.3.3 (8-dic-2026): resumen del Tiempo
- Pagina Ahora compacta: icono mediano, grados, cielo y max/min; viento, humedad, sensacion y lluvia en dos columnas (valor junto a su nombre: la letra retro es de ~17 px); tira de 5 horas (icono, grados, lluvia) alineada con las horas de una grafica de 24 h pequena; aviso debajo.
- Graficas (`wxchart_t`, `chart_build`/`chart_fill`): la grande lleva la maxima y la minima reales junto a sus puntos (margen arriba y abajo para que quepan); la pequena, fuera a la izquierda a su altura.
- **Fallo de la 0.3.2 y 0.3.3 (arreglado en 0.3.4):** al pulsar una grafica, su VALUE_CHANGED subia (EVENT_BUBBLE de `ui_pager_done`) hasta `on_page`, que lo trataba como el tileview: se colgaba recorriendo la grafica como si fuera el pager, y la pantalla dejaba de responder. `on_page` ahora ignora eventos que no son del propio tileview. Prueba: `./sim/build/printdesk_sim --shots <dir> --touch-test` (dedo virtual: desliza en varias alturas, sobre las graficas, durante el paso de la ultima a la primera, y toque para fijar/avanzar).

## 0.3.5 (8-dic-2026): resumen del Tiempo reorganizado
- Ahora: datos arriba, tira de 5 dias (nombre, icono, max / min), grafica de 24 h de 58 px con margen de 6 px para que la linea no toque el marco (`CH_SMALL_PAD`), y aviso en una linea (Montserrat 14, puntos si no cabe).
