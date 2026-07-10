// AMOLED (CO5300/QSPI) bring-up and LVGL display binding.
#pragma once
#include <Arduino.h>

namespace display {

// Init panel + LVGL display. Returns false if the panel doesn't respond.
bool begin();

// Panel brightness 0-255 (CO5300 register 0x51).
void setBrightness(uint8_t level);

// Quick RGB test pattern used during bring-up (blocks ~1.5s).
void selfTest();

// Fill the whole panel with a solid color (0=red, 1=green, 2=blue). Bypasses
// LVGL; used by the DISPLAY_DIAG bisection path.
void diagColor(int which);

}  // namespace display
