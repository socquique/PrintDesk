# PrintDesk

**A Bambu Lab printer monitor with a retro desktop, for the Waveshare ESP32-S3-Touch-LCD-4B.**
Made to live inside two printable cases: a tiny 1984-style computer and a translucent 1998-style one.

<p align="center">
  <img src="docs/fotos/g3_escritorio.jpg" width="300" alt="PrintDesk in the translucent case">
  <img src="docs/fotos/g3_arranque.jpg" width="300" alt="Boot screen">
</p>

## What it does

- **Printer** — live status of your Bambu Lab printer over **local MQTT** (no cloud, no account): job, progress, layers, time left and finish time. Swipe for more pages: **both nozzles** on dual-nozzle printers (X2D, H2D), **AMS** units with filament colour, type, remaining % and humidity, the external spool, fans, speed mode, Wi-Fi signal, chamber light and HMS alerts.
- **Weather** — current conditions, a **24-hour chart** (temperature and chance of rain), next hours, 7 days and details (feels like, gusts, pressure, UV, sunrise/sunset). Data by [Open-Meteo](https://open-meteo.com/), free and without an API key. **Alerts**: in Spain, the **official AEMET warnings** for your province (Source: AEMET); elsewhere, simple alerts worked out from the forecast (not official). Type `City, CC` (e.g. `Mahon, ES`) if your city name exists in several countries.
- **Pomodoro** — 25/5 focus timer with a long break every four; it keeps counting with the window closed and pops up when a phase ends.
- **Settings on the device** — Wi-Fi, printer, city, theme, language, brightness and auto-advancing pages (the Printer and Weather pages can turn by themselves every 5, 10 or 20 s), with an on-screen keyboard. Everything is stored on the board.
- **Updates over Wi-Fi** — **Settings → Network → Check for update** (it also checks by itself once a day). If a new version fails to start, the device goes back to the previous one on its own. Boards on 0.1.0 or 0.2.0 need the web installer once to get 0.3.0.
- **Battery** — level in the menu bar when running on the optional battery (a bolt when on USB). The short press of the side **PWR** button turns the screen off and on; a long press powers the board off on battery.
- **Two themes**: black-and-white **1984** and **Platinum 1998**. English and Spanish.

| Desktop | Printer | Nozzles | Filament |
|---|---|---|---|
| ![](docs/img/platinum_2_desktop.png) | ![](docs/img/platinum_3_printer_0.png) | ![](docs/img/platinum_3_printer_1.png) | ![](docs/img/platinum_3_printer_2.png) |
| **Weather** | **24 h chart** | **Pomodoro** | **1984 theme** |
| ![](docs/img/platinum_4_weather_0.png) | ![](docs/img/platinum_4_weather_1.png) | ![](docs/img/platinum_4b_pomodoro.png) | ![](docs/img/84_2_desktop.png) |
| **Settings** | **Update available** | **Updating over Wi-Fi** | **1984 settings** |
| ![](docs/img/platinum_5_ajustes_red.png) | ![](docs/img/platinum_5b_update.png) | ![](docs/img/platinum_5c_downloading.png) | ![](docs/img/84_5_ajustes_red.png) |

## Hardware

- **Waveshare ESP32-S3-Touch-LCD-4B** — 4" 480×480 touch screen, ESP32-S3 with 16 MB flash and 8 MB PSRAM. [Waveshare store](https://www.waveshare.com/esp32-s3-touch-lcd-4b.htm) · Amazon: [.com](https://www.amazon.com/s?k=ESP32-S3-Touch-LCD-4B&tag=capsuleradar-20) · [.es](https://www.amazon.es/dp/B0FL7DVW44?tag=capsuleradar-21) · [.de](https://www.amazon.de/s?k=ESP32-S3-Touch-LCD-4B&tag=capsulerada03-21) · [.co.uk](https://www.amazon.co.uk/s?k=ESP32-S3-Touch-LCD-4B&tag=capsulerada0d-21) · [.it](https://www.amazon.it/s?k=ESP32-S3-Touch-LCD-4B&tag=capsulerada08-21) · [.fr](https://www.amazon.fr/s?k=ESP32-S3-Touch-LCD-4B&tag=capsulerada0e-21) · [.co.jp](https://www.amazon.co.jp/s?k=ESP32-S3-Touch-LCD-4B&tag=capsuleradar-22) · [.ca](https://www.amazon.ca/s?k=ESP32-S3-Touch-LCD-4B&tag=capsulerada09-20). Make sure it is the **4B** (not the "4" or the "4.3B").
- **Optional battery** — EEMB LP603449, 3.7 V 1100 mAh LiPo with a **PH2.0** plug, the one the cases are designed for: [.com](https://www.amazon.com/s?k=EEMB+603449+1100mAh+PH2.0&tag=capsuleradar-20) · [.es](https://www.amazon.es/dp/B08FD39Y5R?tag=capsuleradar-21) · [.de](https://www.amazon.de/s?k=EEMB+603449+1100mAh+PH2.0&tag=capsulerada03-21) · [.co.uk](https://www.amazon.co.uk/s?k=EEMB+603449+1100mAh+PH2.0&tag=capsulerada0d-21) · [.it](https://www.amazon.it/s?k=EEMB+603449+1100mAh+PH2.0&tag=capsulerada08-21) · [.fr](https://www.amazon.fr/s?k=EEMB+603449+1100mAh+PH2.0&tag=capsulerada0e-21). **Check the plug polarity against the board before connecting it**: LiPo cables don't follow a standard.
- **Cases** on MakerWorld: [Retro 1984 Computer Case](https://makerworld.com/en/models/3760574-retro-1984-computer-case-for-4in-esp32-lcd) and [Retro Translucent Computer Case](https://makerworld.com/en/models/3760562-retro-translucent-computer-case-for-4in-esp32-lcd).

<sub>Amazon links are affiliate links; as an Amazon Associate I earn from qualifying purchases.</sub>

## Printer requirements

PrintDesk talks to the printer on your local network (MQTT over TLS on port 8883) with the printer's **IP address, serial number and access code**, all shown on the printer's screen (network / LAN settings). It only reads; it never sends commands.

Tested with a **Bambu Lab X2D** on current firmware **without** LAN-only mode or Developer mode, so the cloud and Bambu Handy keep working. Other models use the same protocol; if yours refuses the connection, turning on LAN-only mode (and Developer mode where it exists) usually fixes it.

## Install

The easiest way is the **[web installer](https://socquique.github.io/PrintDesk/)** (Chrome or Edge on a computer, USB-C data cable). Then on the device: **Settings → Network** for your Wi-Fi, **Settings → Printer** for the printer, **Settings → Display** for your city.

### Build it yourself

ESP-IDF 5.5:

```bash
git clone https://github.com/socquique/PrintDesk
cd PrintDesk
idf.py build flash monitor
```

### Desktop simulator

The same UI runs on your computer with SDL2, using a real X2D report and a real Open-Meteo forecast as sample data:

```bash
./scripts/setup_sim.sh                      # downloads LVGL 9.5 once
cmake -S sim -B sim/build && cmake --build sim/build -j
sim/build/printdesk_sim --theme platinum --lang en
```

## Known limitations

- Setting up from your phone (captive portal) isn't there yet: use the on-screen keyboard.
- The printer's TLS certificate is not verified yet (local network only).
- The time zone is fixed to Central European Time for now.
- On dual-nozzle printers, the target temperature of each nozzle and which one is active come from a format that has only been checked with the printer idle.
- Outside Spain, weather alerts are computed from the forecast, **not official warnings**.

## Credits and licence

Firmware © 2026 Quique Tortosa, under the [PolyForm Noncommercial License 1.0.0](LICENSE): free for personal and non-commercial use. Third-party parts and their licences are listed in [NOTICE.md](NOTICE.md).

This is an unofficial project, not affiliated with or endorsed by Bambu Lab or Apple. All icons and artwork are original.
