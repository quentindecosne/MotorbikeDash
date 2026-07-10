// Screen manager: 6 lazily-created pages with swipe navigation and a shared
// status bar. Only ever call from the UI task — LVGL is not thread-safe.
#pragma once
#include <lvgl.h>

#include "../core/vehicle_data.h"

namespace ui {

enum Page {
  PAGE_DASH = 0,
  PAGE_DIAG,
  PAGE_GPS,
  PAGE_TRIP,
  PAGE_LOGS,
  PAGE_SETTINGS,
  PAGE_COUNT,
};

// Build theme + first screen; call after display and touch are up.
void begin();

// Per-screen hooks implemented in screens/*.cpp
struct Screen {
  const char *name;
  lv_obj_t *(*create)();                    // build widgets, return screen obj
  void (*update)(const VehicleData &data);  // refresh from snapshot (nullable)
};

// Creates the standard top status bar on a screen; returns its container.
lv_obj_t *createStatusBar(lv_obj_t *parent, const char *title);
// Refresh status bar icons from data (call from screen update fns).
void updateStatusBar(lv_obj_t *bar, const VehicleData &d);

// Called at ~10Hz from the UI task with a fresh snapshot.
void update(const VehicleData &data);

}  // namespace ui
