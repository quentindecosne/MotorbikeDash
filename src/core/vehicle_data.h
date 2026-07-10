// Shared vehicle data model. Sensor tasks write, UI task reads snapshots.
#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <functional>

// A value plus the millis() timestamp of its last update (0 = never set).
struct TimedF {
  float v = 0;
  uint32_t t = 0;

  void set(float value, uint32_t now) {
    v = value;
    t = now;
  }
  bool stale(uint32_t now, uint32_t maxAgeMs) const {
    return t == 0 || now - t > maxAgeMs;
  }
};

// Staleness thresholds per data class (ms).
constexpr uint32_t STALE_FAST_MS = 2000;   // speed, RPM
constexpr uint32_t STALE_TEMP_MS = 15000;  // temperatures, voltage
constexpr uint32_t STALE_TPMS_MS = 30000;  // TPMS broadcasts every few seconds

struct VehicleData {
  TimedF speedKmh;
  TimedF rpm;
  TimedF battVolts;
  TimedF engineC;   // DS18B20 / OBD coolant
  TimedF ambientC;  // I2C sensor
  TimedF tpmsFrontBar, tpmsFrontC;
  TimedF tpmsRearBar, tpmsRearC;

  struct {
    bool fix = false;
    uint8_t sats = 0;
    double lat = 0, lon = 0;
    float altitudeM = 0;
    float headingDeg = 0;
    uint32_t t = 0;
  } gps;

  struct {
    bool ble = false;
    bool sd = false;
    bool logging = false;
    bool wifi = false;
  } status;
};

// Global store: short mutex-guarded writes, whole-struct snapshot reads.
class DataStore {
 public:
  void begin() { mtx_ = xSemaphoreCreateMutex(); }

  void write(const std::function<void(VehicleData &)> &fn) {
    xSemaphoreTake(mtx_, portMAX_DELAY);
    fn(d_);
    xSemaphoreGive(mtx_);
  }

  VehicleData snapshot() {
    xSemaphoreTake(mtx_, portMAX_DELAY);
    VehicleData copy = d_;
    xSemaphoreGive(mtx_);
    return copy;
  }

 private:
  VehicleData d_;
  SemaphoreHandle_t mtx_ = nullptr;
};

extern DataStore g_store;
