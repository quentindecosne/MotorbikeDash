// Placeholders for later phases. Each returns true from begin() and will grow
// its own task + hardware driver when its phase lands:
//   TempModule    — Phase 2: DS18B20 (OneWire) + I2C ambient sensor
//   BleModule     — Phase 3/4: NimBLE central; TPMS adv scanning + OBD client
//   GpsModule     — Phase 5: UART1 on header pins 44/43, TinyGPSPlus
//   StorageModule — Phase 6: SD_MMC 1-bit CSV trip logs
//   SettingsModule— Phase 7: NVS Preferences
#pragma once
#include "module.h"

#define STUB_MODULE(cls, tag)                        \
  class cls : public Module {                        \
   public:                                           \
    const char *name() const override { return tag; } \
    bool begin() override { return true; }           \
  };

STUB_MODULE(TempModule, "temp")
STUB_MODULE(BleModule, "ble")
STUB_MODULE(GpsModule, "gps")
STUB_MODULE(StorageModule, "storage")
STUB_MODULE(SettingsModule, "settings")

#undef STUB_MODULE
