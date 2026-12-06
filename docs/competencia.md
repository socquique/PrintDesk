# Informe de competencia: monitor Bambu con interfaz de Mac clásico (Waveshare 4B)

Fecha: 6-dic-2026. Hecho con búsquedas web + lectura de repos. Lo no verificado va marcado.

## Conclusión
**No he encontrado a nadie que haga un monitor Bambu con interfaz de Mac clásico (ventanas, barra de título rayada, barra de menús) en pantalla a color de 480×480.** Hay tres vecinos:
- **Tinytosh** (MakerWorld 2270326, @hitsarau, 4.747 descargas, 351 reseñas, desde ene-2026): carcasa «ordenador de 1984 encogido» con OLED de 0,96" y ESP32-C3. Desde la v1.0.6 (may-2026) tiene una pantalla Bambu (autodescubrimiento, MQTT, estados parada/activa). Es el rival de *carcasa*, pero la interfaz es de 1 bit y 128×64, sin ventanas ni estética Mac OS. No pude leer su licencia ni el repo (la página de MakerWorld solo se abre desde el navegador de la app).
- **Cydintosh** (likeablob y rcarmo, MIT): emula un Macintosh Plus de verdad (umac + Musashi) en la CYD. Necesita ROM de Apple y disco de sistema que el usuario aporta. No habla con Bambu. Existe también una versión para ESP32-S3 800×480 con System 6 + After Dark.
- **Phosphor** (melihkoray, GPL-3.0, Waveshare 3.49 de 640×172): reloj/radio/juegos con estilos VFD, C64, Amiga y 2600. Ni Mac ni Bambu. Valores fijos de resolución.
- Otro: «PrintpooP», pantalla pixel retro para la A1 (2,4"), y un homenaje al Mac en 3,5" 480×320 (MakerWorld 845355): sin confirmar que tengan Bambu ni interfaz Mac.

## Monitores Bambu existentes
| Proyecto | Licencia | Stack | Placas | Notas |
|---|---|---|---|---|
| **BambuHelper** (Keralots) | **MIT** | Arduino + PlatformIO + LovyanGFX | muchas; **la 4B 480×480 no**; sí 2.8C 480×480 redonda | 537★, v3.9.3 (26-nov-2026). LAN por MQTT TLS + nube. Flasheo web con Improv-Serial. Catálogo HMS por modelo. Portal HTTP sin contraseña. |
| **PrintSphere** (cptkirki) | **FNCL v1.1, solo no comercial** | ESP-IDF 5.5.4 + LVGL 9.5.0 | AMOLED 1.75 y LCD 2.8C; **la 4B no** | 329★, v1.7.9. Híbrido nube+local, cámara JPEG, anillo de progreso. **No reutilizar código** (licencia). |
| **Bamboard** | MIT (insignia de su web; sin ver el repo) | ESP32-S3 + pantalla 4,3" | — | Cliente delgado de un servidor propio (Bambuddy). Su web daba 404 al leerla. |
| **Circle Bambu Monitor** | no leído | ESP32-C3 + GC9A01 1,28" | — | Datos vía Home Assistant. MakerWorld bloquea la lectura automática. |
| **ESP32-TUX**, OpenNextion, BambuSphere, BambuLED | no leídos | — | — | Existen en MakerWorld; sin estética retro según las fichas. |

Todos son modernos/planos: arcos, anillos, tarjetas. Ninguno tiene ventanas.

## Qué se puede copiar o reutilizar
- **BambuHelper (MIT)**: ideas y, con aviso de copyright, el **catálogo de mensajes HMS por modelo** y la **detección de modelo por prefijo del número de serie** (22E P2S, 093 H2S, 094 H2D, 239 H2D Pro, 31B H2C, 20P X2D, 32X H3C, 00M X1C, 00W X1, 03W X1E; según su código). Su estrategia de buffer MQTT: recepción propia con buffer grande (el H2 manda ~38 KB cada 2 s), lectura no bloqueante, JSON con filtro, guardia de heap.
- **PrintSphere**: solo como *lección* (no copiar código): ventana de 2 ms tras el unlock de LVGL, campos V2 de AMS (`vt_tray`, `vir_slot`, `tray_tar==254`), `pushall` cada 60 s imprimiendo.
- **Flasheo**: ESP Web Tools + Improv-Serial para WiFi por USB (ya lo usa Quique en sus gadgets).

## Protocolo Bambu LAN (OpenBambuAPI, leído)
- `mqtts://IP:8883`, usuario `bblp`, contraseña = código de acceso. Topics `device/<SERIE>/report` y `/request`.
- Pedir todo: `{"pushing":{"sequence_id":"0","command":"pushall","version":1,"push_target":1}}`. X1 manda el objeto completo; P1/A1 mandan deltas. Doc: no lanzar pushall en P1P con menos de 5 min.
- El certificado **no es autofirmado**: lo emite la «BBL CA» de Bambu y el CN es el número de serie. Se puede verificar con la CA embebida (BambuHelper usa `setInsecure()` en LAN).
- Campos de `print`: `gcode_state`, `mc_percent`, `mc_remaining_time`, `layer_num`, `total_layer_num`, `subtask_name`, `gcode_file`, `nozzle_temper`, `nozzle_target_temper`, `bed_temper`, `bed_target_temper`, `chamber_temper`, ventiladores, `hms[]`, `ams`.
- **Sin verificar**: qué exige hoy Bambu (Developer Mode / LAN-only / autorización) según modelo y firmware. Solo la afirmación de BambuHelper: H2C/H2D/H2S conectan por LAN sin cambiar nada; P2S figura como «solo nube» en su README. **Hay que comprobarlo con la impresora de Quique** antes de prometerlo en la ficha.

## Placa y herramientas
- Wiki de Waveshare 4B: 403, sin verificar. Componente BSP oficial `waveshare/esp32_s3_touch_lcd_4b` v2.0.0 en el registro de Espressif (0 ejemplos). Hay que leer sus pines y el expansor en el propio componente.
- ESP-IDF: última v6.1.1; v5.5.6 sigue mantenida. v6.1 cambia la API del LCD RGB. LVGL 9.6.0 es la última.

## Fuentes y arte (riesgo legal)
- **ChicagoFLF**: fuentes contradictorias (dominio público según Font Library; «uso personal» según agregadores). No usarla sin ver la licencia en el archivo original.
- **Tostadoras voladoras**: son de Berkeley Systems (After Dark). Arte propio con otro diseño, o cambiar a algo propio (carretes de filamento con alas).
- «Happy Mac», Chicago, Geneva, el icono de papelera, el reloj de espera: son de Apple. Hacer iconos propios con la misma idea general, sin copiar píxeles.
- Un emulador con ROM/System de Apple (Cydintosh) queda descartado: no se puede distribuir y no enseña datos propios.

## No encontrado / no leído
Repo y licencia de Tinytosh, ESP32-TUX, Circle y Bamboard; wiki de la 4B; búsquedas dentro de MakerWorld solo vía búsqueda web general.
