// Base for hardware/service modules. Real modules spawn a FreeRTOS task in
// startTask() that writes into g_store; stubs just succeed in begin().
#pragma once
#include <Arduino.h>

class Module {
 public:
  virtual ~Module() = default;
  virtual const char *name() const = 0;
  virtual bool begin() = 0;
  virtual void startTask() {}
};
