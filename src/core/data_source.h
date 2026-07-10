// Minimal interface for anything that feeds the DataStore.
#pragma once
#include <Arduino.h>

struct IDataSource {
  virtual ~IDataSource() = default;
  virtual bool begin() = 0;
  virtual void poll(uint32_t now) = 0;  // called periodically from a task
};
