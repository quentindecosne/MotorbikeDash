// MotoDash visual language: pure-black AMOLED background, high contrast,
// glanceable. Colors and fonts used across all screens.
#pragma once
#include <lvgl.h>

namespace theme {

// Palette
static inline lv_color_t bg() { return lv_color_hex(0x000000); }
static inline lv_color_t text() { return lv_color_hex(0xFFFFFF); }
static inline lv_color_t textDim() { return lv_color_hex(0x9A9A9A); }
static inline lv_color_t accent() { return lv_color_hex(0x00E0FF); }
static inline lv_color_t warn() { return lv_color_hex(0xFFB020); }
static inline lv_color_t alert() { return lv_color_hex(0xFF3B30); }
static inline lv_color_t stale() { return lv_color_hex(0x666666); }
static inline lv_color_t tile() { return lv_color_hex(0x151515); }

// Fonts (enabled in lv_conf.h)
#define FONT_SMALL (&lv_font_montserrat_14)
#define FONT_BODY (&lv_font_montserrat_16)
#define FONT_MED (&lv_font_montserrat_20)
#define FONT_LARGE (&lv_font_montserrat_28)
#define FONT_HUGE (&lv_font_montserrat_48)

// Alert thresholds
constexpr float ENGINE_WARN_C = 100.0f;
constexpr float ENGINE_ALERT_C = 105.0f;
constexpr float BATT_LOW_V = 12.0f;
constexpr float TPMS_LOW_BAR = 2.0f;

// Apply global theme; call once after display::begin().
void init();

// Style a screen root: black bg, no scroll, no padding.
void applyScreen(lv_obj_t *scr);

}  // namespace theme
