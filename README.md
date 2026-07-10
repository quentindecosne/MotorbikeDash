# MotoDash

A motorcycle dashboard built on an ESP32-S3 with a high-quality AMOLED display,
showing real-time bike data from multiple sensors. Designed to be modular,
reliable, and expandable for long-term use on a bike.

## Hardware

**Waveshare ESP32-S3-Touch-AMOLED-1.91**

- ESP32-S3R8 — dual-core LX7 @ 240 MHz, Wi-Fi + BLE 5
- 16 MB flash, 8 MB octal PSRAM
- 1.91" AMOLED, **536×240 landscape**, SH8601 controller over QSPI
- FT3168 capacitive touch (I²C)
- QMI8658 6-axis IMU (I²C), microSD slot, LiPo charging

### Pin map (`include/pins.h`)

| Function | Pins |
|---|---|
| Display (SH8601 QSPI) | CS 6, SCK 47, D0–D3 = 18/7/48/5, RST 17 |
| I²C (touch 0x38, IMU 0x6B) | SDA 40, SCL 39 |
| Battery ADC | GPIO 4 |

## What works today (Phase 1)

- SH8601 AMOLED bring-up via the vendored `esp_lcd_sh8601` driver + LVGL 9
- FT3168 touch with swipe navigation between 6 pages
- Main dashboard: speed, RPM arc, battery voltage, engine/ambient temps,
  front/rear TPMS tiles, GPS status, and BLE/GPS/SD/logging status icons
- A **mock data source** that animates a plausible ride (acceleration, cruise,
  braking, coolant warm-up, TPMS with staleness) so the UI is fully testable
  before real sensors are wired in
- Live diagnostics page (raw values, heap/PSRAM, uptime)

Later phases (temperature sensors, BLE TPMS, BLE OBD, GPS, SD logging, settings,
Wi-Fi config, LTE, OTA/cloud) slot into the existing module skeleton without
restructuring — each stub module already exposes the same `begin()`/`startTask()`
interface the real ones will fill in.

## Building & flashing

Uses [PlatformIO](https://platformio.org/) with the
[pioarduino](https://github.com/pioarduino/platform-espressif32) platform fork
(arduino-esp32 core 3.x, required for the SH8601 QSPI path).

```bash
pio run                 # build
pio run -t upload       # flash over USB-C
pio device monitor      # serial console (115200, over native USB-CDC)
```

The board enumerates as a USB-Serial/JTAG device. If the very first flash over
factory firmware fails to connect, put it in download mode manually: **hold
BOOT, tap RST, release BOOT**, then flash. After MotoDash firmware is installed,
uploads reset into download mode automatically.

## Architecture

Single, simple pattern — a shared data model plus a mutex, no queues or HAL:

- **`core/vehicle_data.h`** — `VehicleData` holds every field with a freshness
  timestamp; `DataStore` guards it with a mutex (`write(lambda)` / `snapshot()`).
  Sensor tasks write; the UI reads a snapshot each frame and dims values that
  have gone stale.
- **`core/mock_data_source`** — fake ride generator behind the same store API
  real sensors will use (compile-time `USE_MOCK_DATA` switch).
- **`display/`** — `esp_lcd_sh8601` panel init + LVGL glue; polled FT3168 touch.
- **`ui/`** — dark theme, a screen manager with swipe navigation, a shared
  status bar, and one file per screen under `ui/screens/`.
- **`modules/`** — `power` (real battery ADC) plus stubs for temp, BLE, GPS,
  storage, and settings. Each is a class with `begin()` and an optional
  FreeRTOS `startTask()`.

**Threading rule:** only the UI task ever calls LVGL (it isn't thread-safe);
every other task only touches the `DataStore`.

## Layout

```
platformio.ini
include/            lv_conf.h, pins.h
src/
  main.cpp          init modules, spawn tasks
  core/             vehicle_data, data_source, mock_data_source, log
  display/          display (esp_lcd + LVGL), touch_ft3168, sh8601/ (vendored driver)
  ui/               theme, ui (screen manager), screens/
  modules/          power (real) + temp/ble/gps/storage/settings stubs
```

## Roadmap

Phase 1 (display + UI + mock data) ✅ · 
then temperature sensors · dual BLE TPMS ·
BLE OBD · 
GPS · 
SD logging · 
settings/touch · 
Wi-Fi config · 
LTE · 
OTA + cloud.
