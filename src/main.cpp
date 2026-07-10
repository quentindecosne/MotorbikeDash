// MotoDash — motorcycle dashboard on Waveshare ESP32-S3-Touch-AMOLED-1.64.
// Threading rule: only uiTask calls LVGL; every other task writes to g_store.
#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>

#include "core/log.h"
#include "pins.h"
#include "core/mock_data_source.h"
#include "core/vehicle_data.h"
#include "display/display.h"
#include "display/touch_ft3168.h"
#include "modules/power_module.h"
#include "modules/stub_modules.h"
#include "ui/ui.h"

static const char *TAG = "main";

static PowerModule powerModule;
static TempModule tempModule;
static BleModule bleModule;
static GpsModule gpsModule;
static StorageModule storageModule;
static SettingsModule settingsModule;
static Module *modules[] = {&powerModule,   &tempModule, &bleModule,
                            &gpsModule,     &storageModule,
                            &settingsModule};

#if USE_MOCK_DATA
static MockDataSource mockSource;

static void mockTask(void *) {
  for (;;) {
    mockSource.poll(millis());
    vTaskDelay(pdMS_TO_TICKS(100));  // 10 Hz
  }
}
#endif

static void uiTask(void *) {
  uint32_t lastUpdate = 0;
  for (;;) {
    uint32_t wait = lv_timer_handler();
    uint32_t now = millis();
    if (now - lastUpdate >= 100) {  // refresh widget values at 10 Hz
      lastUpdate = now;
      ui::update(g_store.snapshot());
    }
    vTaskDelay(pdMS_TO_TICKS(constrain(wait, 1u, 10u)));
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  LOGI(TAG, "MotoDash boot | PSRAM %u KB | flash %u MB",
       ESP.getPsramSize() / 1024, ESP.getFlashChipSize() / 1024 / 1024);

  g_store.begin();

#ifdef I2C_DIAG
  // Minimal I2C-only probe: no display code, low speed, explicit pullups.
  pinMode(PIN_I2C_SDA, INPUT_PULLUP);
  pinMode(PIN_I2C_SCL, INPUT_PULLUP);
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  for (;;) {
    int found = 0;
    for (uint8_t a = 1; a < 127; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) {
        LOGI(TAG, "I2C device @ 0x%02X", a);
        found++;
      }
    }
    LOGI(TAG, "I2C scan: %d device(s) on SDA=%d SCL=%d", found, PIN_I2C_SDA,
         PIN_I2C_SCL);
    delay(2000);
  }
#endif

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);

  if (!display::begin()) {
    LOGE(TAG, "display init failed, halting");
    for (;;) delay(1000);
  }
#ifdef DISPLAY_DIAG
  // Scan I2C to tell board-power failure from a display-only QSPI issue.
  LOGI(TAG, "DISPLAY_DIAG: scanning I2C on %d/%d...", PIN_I2C_SDA, PIN_I2C_SCL);
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) LOGI(TAG, "  I2C device @ 0x%02X", a);
  }
  LOGI(TAG, "DISPLAY_DIAG: I2C scan done; looping solid colors");
  for (;;) {
    display::diagColor(0);
    delay(1000);
    display::diagColor(1);
    delay(1000);
    display::diagColor(2);
    delay(1000);
  }
#endif
  display::selfTest();  // visual bring-up check: R/G/B/W/black
  touch::begin();       // non-fatal if absent

  for (Module *m : modules) {
    if (!m->begin()) {
      LOGE(TAG, "module %s failed to init", m->name());
    }
  }

  ui::begin();

  for (Module *m : modules) m->startTask();
#if USE_MOCK_DATA
  mockSource.begin();
  xTaskCreatePinnedToCore(mockTask, "mock", 4096, nullptr, 1, nullptr, 0);
  LOGI(TAG, "mock data source running");
#endif
  xTaskCreatePinnedToCore(uiTask, "ui", 8192, nullptr, 2, nullptr, 1);

  LOGI(TAG, "setup complete");
}

void loop() {
  // Heartbeat for soak testing; all real work happens in tasks.
  LOGI(TAG, "up %lus | heap %u KB | psram %u KB", millis() / 1000,
       ESP.getFreeHeap() / 1024, ESP.getFreePsram() / 1024);
  vTaskDelay(pdMS_TO_TICKS(30000));
}
