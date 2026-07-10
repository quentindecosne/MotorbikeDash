// Animated fake ride data behind the same DataStore API real sensors use.
// Exercises digit-width changes, warning thresholds and staleness UI.
#pragma once
#include "data_source.h"

class MockDataSource : public IDataSource {
 public:
  bool begin() override;
  void poll(uint32_t now) override;

 private:
  enum class Ride { Stopped, Accelerate, Cruise, Brake };
  Ride ride_ = Ride::Stopped;
  uint32_t rideT_ = 0;       // millis() of last ride-state change
  float speed_ = 0;          // km/h
  float targetSpeed_ = 0;
  float coolant_ = 20.0f;
  bool coolantSpikeDone_ = false;
  uint32_t lastTpms_ = 0;
  uint32_t lastGpsToggle_ = 0;
  bool gpsFix_ = false;

  void stepRide(uint32_t now, float dt);
};
