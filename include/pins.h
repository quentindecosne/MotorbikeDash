// MotoDash pin map — single source of truth.
// Board: Waveshare ESP32-S3-Touch-AMOLED-1.91 (536x240 landscape, SH8601).
// Verified against the Waveshare official Arduino demo
// (waveshareteam/ESP32-S3-AMOLED-1.91, 03_LVGL_V8_Test + 02_I2C_QMI8658).
#pragma once

// --- AMOLED (SH8601 over QSPI) ---
#define PIN_LCD_CS 6
#define PIN_LCD_SCK 47   // PCLK
#define PIN_LCD_D0 18
#define PIN_LCD_D1 7
#define PIN_LCD_D2 48
#define PIN_LCD_D3 5
#define PIN_LCD_RST 17
// Full 536x240 panel, no window offset on this board.
#define LCD_COL_OFFSET1 0
#define LCD_ROW_OFFSET1 0
#define LCD_COL_OFFSET2 0
#define LCD_ROW_OFFSET2 0
#define LCD_WIDTH 536   // landscape
#define LCD_HEIGHT 240

// --- I2C bus (touch FT3168 @0x38, IMU QMI8658) ---
#define PIN_I2C_SDA 40
#define PIN_I2C_SCL 39
#define TOUCH_I2C_ADDR 0x38

// --- microSD (SDMMC 1-bit mode) — verify against 04_SD_Card demo before Phase 6 ---
// (pins TBD from the 1.91 SD demo)

// --- Power ---
#define PIN_BAT_ADC 4 // ADC battery divider — verify factor against 01_ADC_Test demo

// --- Buttons ---
#define PIN_BTN_BOOT 0 // usable as user button after boot

// --- Phase 5 GPS UART / Phase 2 DS18B20 ---
// Spare exposed header GPIOs on this board are TBD — resolve from the schematic
// PDF on the Waveshare wiki before wiring external sensors.
