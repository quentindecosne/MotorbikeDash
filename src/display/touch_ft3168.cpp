#include "touch_ft3168.h"

#include <Wire.h>
#include <lvgl.h>

#include "../core/log.h"
#include "pins.h"

namespace touch {

static const char *TAG = "touch";
#define FT3168_REG_NUM_TOUCHES 0x02

static uint16_t lastX = 0, lastY = 0;
static bool pressed = false;

static void poll() {
  uint8_t buf[5] = {0};
  Wire.beginTransmission(TOUCH_I2C_ADDR);
  Wire.write(FT3168_REG_NUM_TOUCHES);
  Wire.endTransmission(false);
  if (Wire.requestFrom((uint8_t)TOUCH_I2C_ADDR, (uint8_t)5) == 5) {
    for (int i = 0; i < 5; i++) buf[i] = Wire.read();
    if ((buf[0] & 0x0F) > 0) {
      // 1.91 board (landscape): reg 0x03 = Yhi,Ylo,Xhi,Xlo, then Y is flipped.
      uint16_t ty = ((buf[1] & 0x0F) << 8) | buf[2];
      uint16_t tx = ((buf[3] & 0x0F) << 8) | buf[4];
      lastX = tx;
      lastY = (LCD_HEIGHT > ty) ? (LCD_HEIGHT - ty) : 0;
      pressed = true;
      return;
    }
  }
  pressed = false;
}

static void read_cb(lv_indev_t *indev, lv_indev_data_t *data) {
  poll();
  if (pressed) {
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = lastX;
    data->point.y = lastY;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

bool begin() {
  Wire.beginTransmission(TOUCH_I2C_ADDR);
  if (Wire.endTransmission() != 0) {
    LOGE(TAG, "FT3168 not responding at 0x%02X", TOUCH_I2C_ADDR);
    return false;
  }
  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, read_cb);
  LOGI(TAG, "FT3168 ready");
  return true;
}

}  // namespace touch
