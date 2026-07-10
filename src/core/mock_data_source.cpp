#include "mock_data_source.h"

#include "vehicle_data.h"

static float frand(float lo, float hi) {
  return lo + (hi - lo) * (esp_random() / (float)UINT32_MAX);
}

bool MockDataSource::begin() {
  rideT_ = millis();
  return true;
}

void MockDataSource::stepRide(uint32_t now, float dt) {
  uint32_t inState = now - rideT_;
  switch (ride_) {
    case Ride::Stopped:
      speed_ = 0;
      if (inState > 4000) {
        ride_ = Ride::Accelerate;
        targetSpeed_ = frand(80, 118);
        rideT_ = now;
      }
      break;
    case Ride::Accelerate:
      speed_ += (targetSpeed_ - speed_) * 0.6f * dt;  // eased ramp-up
      if (speed_ > targetSpeed_ - 3) {
        ride_ = Ride::Cruise;
        rideT_ = now;
      }
      break;
    case Ride::Cruise:
      speed_ = targetSpeed_ + 6.0f * sinf(now / 3500.0f);
      if (inState > 25000) {
        ride_ = Ride::Brake;
        rideT_ = now;
      }
      break;
    case Ride::Brake:
      speed_ -= 35.0f * dt;
      if (speed_ <= 0) {
        speed_ = 0;
        ride_ = Ride::Stopped;
        coolantSpikeDone_ = false;  // spike coolant once per ride loop
        rideT_ = now;
      }
      break;
  }
}

void MockDataSource::poll(uint32_t now) {
  static uint32_t last = 0;
  float dt = last ? (now - last) / 1000.0f : 0.1f;
  last = now;

  stepRide(now, dt);

  bool moving = speed_ > 1;
  // RPM from speed through a crude gear ratio, idle otherwise
  float rpm;
  if (!moving) {
    rpm = 1200 + frand(-50, 50);
  } else {
    float ratio = speed_ < 30 ? 90 : speed_ < 60 ? 65 : speed_ < 90 ? 52 : 45;
    rpm = speed_ * ratio + frand(-100, 100);
  }

  // Coolant: first-order ramp to 88C, one 106C spike per loop to test alerts
  float coolantTarget = ride_ == Ride::Cruise && !coolantSpikeDone_ &&
                                (now - rideT_) > 15000
                            ? 106.0f
                            : 88.0f;
  if (coolant_ > 104.0f) coolantSpikeDone_ = true;
  coolant_ += (coolantTarget - coolant_) * dt / 20.0f;

  float battery = (moving ? 14.1f : 12.6f) + 0.15f * sinf(now / 9000.0f);

  g_store.write([&](VehicleData &d) {
    d.speedKmh.set(speed_, now);
    d.rpm.set(rpm, now);
    d.battVolts.set(battery, now);
    d.engineC.set(coolant_, now);
    d.ambientC.set(21.0f + 0.4f * sinf(now / 30000.0f), now);
    d.status.ble = true;
    d.status.sd = (now / 20000) % 2 == 0;  // slow toggle to exercise icons
    d.status.logging = moving;
  });

  // TPMS: broadcast cadence ~5s; one 40s dropout per minute on the front
  bool frontSilent = (now % 100000) > 60000 && (now % 100000) < 100000 &&
                     (now / 100000) % 2 == 1;
  if (now - lastTpms_ > 5000) {
    lastTpms_ = now;
    g_store.write([&](VehicleData &d) {
      if (!frontSilent) {
        d.tpmsFrontBar.set(2.50f + frand(-0.05f, 0.05f), now);
        d.tpmsFrontC.set(28 + frand(-1, 1), now);
      }
      d.tpmsRearBar.set(2.90f + frand(-0.05f, 0.05f), now);
      d.tpmsRearC.set(31 + frand(-1, 1), now);
    });
  }

  // GPS: fix toggles every 45s, satellites ramp up while fixed
  if (now - lastGpsToggle_ > 45000) {
    lastGpsToggle_ = now;
    gpsFix_ = !gpsFix_;
  }
  g_store.write([&](VehicleData &d) {
    d.gps.fix = gpsFix_;
    d.gps.sats = gpsFix_ ? min(9ul, 3 + (now - lastGpsToggle_) / 6000ul) : 0;
    d.gps.lat = 48.8566 + speed_ * 1e-6;
    d.gps.lon = 2.3522;
    d.gps.altitudeM = 35;
    d.gps.headingDeg = fmodf(now / 500.0f, 360.0f);
    d.gps.t = now;
  });
}
