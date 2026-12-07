# PrintDesk — arquitectura (aprobada por Quique el 6-dic-2026)

Monitor de impresora Bambu Lab con interfaz de escritorio retro para la Waveshare ESP32-S3-Touch-LCD-4B (480×480, ST7701 + GT911), en las carcasas «Mini Macintosh» y «Mini G3».

## Decisiones
- **Stack:** ESP-IDF 5.5.x + LVGL 9 + BSP oficial `waveshare/esp32_s3_touch_lcd_4b` (v2.0.0). Se queda en 5.5 (la 6.1 cambia la API del LCD RGB). Simulador SDL de escritorio compartiendo la UI (receta en la skill `esp32-desk-gadget`, `references/stacks.md`).
- **Datos:** MQTT local de Bambu (TLS 8883, usuario `bblp`, código de acceso). Sin nube ni cámara en la v1. Verificar el certificado con la CA de Bambu y CN = nº de serie, con opción de relajarlo. Buffer de recepción grande en PSRAM, JSON con filtro, `pushall` al conectar y cada 60 s imprimiendo. TLS en RAM interna: inicializar antes que nada.
- **Configuración:** portal cautivo `PrintDesk-Setup` (WiFi, IP, serie, código, tema, idioma, zona horaria) + instalador web con ESP Web Tools/Improv + «Panel de control» táctil en pantalla.
- **Temas:** 1984 B/N (Macintosh) y Platinum 1998 (G3), mismos widgets con dos juegos de estilos.
- **Arte:** todo propio (ver `docs/competencia.md`, «riesgo legal»): sin logos, iconos ni fuentes de Apple; tostadoras voladoras con alas de plumas y tostadas, en dibujo propio (el gag es de Berkeley Systems: no copiar sus sprites; Quique pidió que se parezcan a las originales).
- **Licencia del código:** MIT. De BambuHelper (MIT) solo se reutiliza con aviso de copyright (catálogo HMS, prefijos de serie). No copiar código de PrintSphere (FNCL, no comercial).

## Pendiente de verificar con hardware
- Qué exige cada modelo de impresora (Developer Mode / LAN-only) — probar con la impresora de Quique.
- Pines y expansor de la 4B: leer el BSP (la wiki de Waveshare no se pudo abrir).
- Fuente bitmap propia (ChicagoFLF tiene licencia dudosa).

## Hitos
1. Maqueta de pantallas (`maqueta/`) — hecha, pendiente de visto bueno.
2. Pantalla de progreso con datos de prueba en el simulador SDL.
3. Lo mismo en la placa.
4. MQTT real, portal de configuración, salvapantallas, segundo tema.

## Estructura de pantallas (Quique, 7-dic-2026)
Arranque con manzana y barra de carga (~2,5 s) → escritorio con 4 iconos → una ventana por app; la casilla de cierre vuelve al escritorio.
- **Impresora:** monitor Bambu (hecho en el simulador con datos de prueba).
- **Pomodoro**, **Tiempo** (meteo de la localización configurada), **Ajustes** (WiFi, impresora, localización, tema, idioma): de momento «Muy pronto».
- La manzana es una fruta con tallo y hoja, **sin mordisco ni rayas**: no es el logotipo de Apple (marca registrada; con él MakerWorld puede retirar el modelo). Si Quique quiere el logo, solo para su placa, nunca en lo publicado.
