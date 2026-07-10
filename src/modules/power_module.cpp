#include "power_module.h"

#include "../core/log.h"
#include "../core/vehicle_data.h"
#include "pins.h"

bool PowerModule::begin() {
  analogReadResolution(12);
  return true;
}

static void powerTask(void *) {
  for (;;) {
    // Average a few samples; x3 divider on PIN_BAT_ADC
    uint32_t raw = 0;
    for (int i = 0; i < 8; i++) raw += analogRead(PIN_BAT_ADC);
    float volts = (raw / 8) * 3.3f / 4096.0f * 3.0f;
#if !USE_MOCK_DATA
    // With mock data active the mock owns battVolts (simulated 12V system);
    // board rail voltage is still logged for diagnostics.
    g_store.write([&](VehicleData &d) { d.battVolts.set(volts, millis()); });
#endif
    LOGI("power", "board rail %.2f V", volts);
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}

void PowerModule::startTask() {
  xTaskCreatePinnedToCore(powerTask, "power", 3072, nullptr, 1, nullptr, 0);
}
