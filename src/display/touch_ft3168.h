// FT3168 capacitive touch (FocalTech FT6x36-register-compatible), polled over
// I2C, registered as an LVGL pointer input device.
#pragma once
#include <Arduino.h>

namespace touch {

// Requires Wire.begin() to have been called already (shared I2C bus).
// Returns false if the controller doesn't ACK.
bool begin();

}  // namespace touch
