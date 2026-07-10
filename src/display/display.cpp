#include "display.h"

#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <lvgl.h>

#include "../core/log.h"
#include "pins.h"
#include "sh8601/esp_lcd_sh8601.h"

namespace display {

static const char *TAG = "display";
#define LCD_HOST SPI2_HOST
#define LCD_BITS_PER_PIXEL 16
#define BUF_LINES 60  // partial buffer height

static esp_lcd_panel_io_handle_t io_handle = nullptr;
static esp_lcd_panel_handle_t panel = nullptr;
static lv_display_t *disp = nullptr;

// Waveshare 1.91 SH8601 init: MADCTL 0xF0 (landscape), RGB565, 536x240 window.
static const sh8601_lcd_init_cmd_t init_cmds[] = {
    {0x11, (uint8_t[]){0x00}, 0, 120},
    {0x36, (uint8_t[]){0xF0}, 1, 0},
    {0x3A, (uint8_t[]){0x55}, 1, 0},                     // 16-bit RGB565
    {0x2A, (uint8_t[]){0x00, 0x00, 0x02, 0x17}, 4, 0},   // cols 0..535
    {0x2B, (uint8_t[]){0x00, 0x00, 0x00, 0xEF}, 4, 0},   // rows 0..239
    {0x51, (uint8_t[]){0x00}, 1, 10},
    {0x29, (uint8_t[]){0x00}, 0, 10},                    // display on
    {0x51, (uint8_t[]){0xFF}, 1, 0},                     // brightness
};

// SH8601 addresses columns/rows in pairs: x1/y1 even, x2/y2 odd.
static void rounder_cb(lv_event_t *e) {
  lv_area_t *area = (lv_area_t *)lv_event_get_param(e);
  area->x1 &= ~1;
  area->y1 &= ~1;
  area->x2 |= 1;
  area->y2 |= 1;
}

static bool on_flush_done(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *,
                          void *) {
  if (disp) lv_display_flush_ready(disp);  // signal LVGL when DMA completes
  return false;
}

static void flush_cb(lv_display_t *d, const lv_area_t *area, uint8_t *px_map) {
  esp_lcd_panel_draw_bitmap(panel, area->x1, area->y1, area->x2 + 1,
                            area->y2 + 1, px_map);
  // lv_display_flush_ready is called from on_flush_done (DMA complete).
}

bool begin() {
  const spi_bus_config_t buscfg = SH8601_PANEL_BUS_QSPI_CONFIG(
      PIN_LCD_SCK, PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3,
      LCD_WIDTH * BUF_LINES * LCD_BITS_PER_PIXEL / 8);
  if (spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO) != ESP_OK) {
    LOGE(TAG, "spi_bus_initialize failed");
    return false;
  }

  const esp_lcd_panel_io_spi_config_t io_config =
      SH8601_PANEL_IO_QSPI_CONFIG(PIN_LCD_CS, on_flush_done, nullptr);
  sh8601_vendor_config_t vendor_config = {
      .init_cmds = init_cmds,
      .init_cmds_size = sizeof(init_cmds) / sizeof(init_cmds[0]),
      .flags = {.use_qspi_interface = 1},
  };
  if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config,
                               &io_handle) != ESP_OK) {
    LOGE(TAG, "panel_io_spi failed");
    return false;
  }

  const esp_lcd_panel_dev_config_t panel_config = {
      .reset_gpio_num = PIN_LCD_RST,
      .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
      .bits_per_pixel = LCD_BITS_PER_PIXEL,
      .vendor_config = &vendor_config,
  };
  if (esp_lcd_new_panel_sh8601(io_handle, &panel_config, &panel) != ESP_OK) {
    LOGE(TAG, "new_panel_sh8601 failed");
    return false;
  }
  esp_lcd_panel_reset(panel);
  esp_lcd_panel_init(panel);
  // Landscape orientation comes from MADCTL 0xF0 in the init sequence; this
  // panel doesn't support swap_xy, so only mirror is applied here.
  esp_lcd_panel_mirror(panel, true, false);
  esp_lcd_panel_disp_on_off(panel, true);

  // LVGL
  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });

  // RGB565 = 2 bytes/pixel (note: sizeof(lv_color_t) is 3 in LVGL v9).
  // Buffers live in PSRAM; the ESP32-S3 GDMA can read PSRAM for the panel.
  size_t bufBytes = LCD_WIDTH * BUF_LINES * 2;
  void *buf1 = heap_caps_aligned_alloc(64, bufBytes, MALLOC_CAP_SPIRAM);
  void *buf2 = heap_caps_aligned_alloc(64, bufBytes, MALLOC_CAP_SPIRAM);
  if (!buf1 || !buf2) {
    LOGE(TAG, "draw buffer alloc failed (%u bytes each)", bufBytes);
    return false;
  }

  disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
  lv_display_set_flush_cb(disp, flush_cb);
  lv_display_set_buffers(disp, buf1, buf2, bufBytes,
                         LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_add_event_cb(disp, rounder_cb, LV_EVENT_INVALIDATE_AREA, NULL);

  LOGI(TAG, "SH8601 panel + LVGL ready (%dx%d, 2x%u byte buffers)", LCD_WIDTH,
       LCD_HEIGHT, (unsigned)bufBytes);
  return true;
}

void setBrightness(uint8_t level) {
  uint8_t p = level;
  esp_lcd_panel_io_tx_param(io_handle, 0x51, &p, 1);
}

// --- Diagnostics: fill the panel with a solid color via esp_lcd directly ---
static void fillSolid(uint16_t color) {
  static uint16_t *line = nullptr;
  if (!line)
    line = (uint16_t *)heap_caps_malloc(LCD_WIDTH * 2, MALLOC_CAP_DMA);
  for (int x = 0; x < LCD_WIDTH; x++) line[x] = color;
  for (int y = 0; y < LCD_HEIGHT; y++)
    esp_lcd_panel_draw_bitmap(panel, 0, y, LCD_WIDTH, y + 1, line);
}

void diagColor(int which) {
  const uint16_t c[] = {0xF800 /*red*/, 0x07E0 /*green*/, 0x001F /*blue*/};
  fillSolid(c[which % 3]);
}

void selfTest() {
  fillSolid(0xF800);
  delay(300);
  fillSolid(0x07E0);
  delay(300);
  fillSolid(0x001F);
  delay(300);
  fillSolid(0x0000);
}

}  // namespace display
