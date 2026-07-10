#include "ui.h"

#include "../core/log.h"
#include "theme.h"

namespace ui {

static const char *TAG = "ui";

// Screen registry — implemented in screens/*.cpp
extern Screen screenDash, screenDiag, screenGps, screenTrip, screenLogs,
    screenSettings;

static Screen *screens[PAGE_COUNT] = {&screenDash, &screenDiag, &screenGps,
                                      &screenTrip, &screenLogs,
                                      &screenSettings};
static lv_obj_t *objs[PAGE_COUNT] = {nullptr};
static int current = PAGE_DASH;

static void gesture_cb(lv_event_t *e);

static lv_obj_t *ensureScreen(int page) {
  if (!objs[page]) {
    objs[page] = screens[page]->create();
    theme::applyScreen(objs[page]);
    lv_obj_add_event_cb(objs[page], gesture_cb, LV_EVENT_GESTURE, NULL);
    LOGI(TAG, "created screen %s", screens[page]->name);
  }
  return objs[page];
}

static void loadPage(int page, lv_screen_load_anim_t anim) {
  page = constrain(page, 0, PAGE_COUNT - 1);  // clamp, no wrap
  if (page == current && lv_screen_active() == objs[page]) return;
  current = page;
  lv_screen_load_anim(ensureScreen(page), anim, 200, 0, false);
}

static void gesture_cb(lv_event_t *e) {
  lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
  // Instant page switch: a full-screen slide animation over the partial
  // double-buffered flush shows tearing on this panel, and glanceable use
  // doesn't need the transition.
  if (dir == LV_DIR_LEFT) {
    loadPage(current + 1, LV_SCR_LOAD_ANIM_NONE);
  } else if (dir == LV_DIR_RIGHT) {
    loadPage(current - 1, LV_SCR_LOAD_ANIM_NONE);
  }
}

// --- Status bar -------------------------------------------------------------
// Children by index: 0=title, 1=BLE, 2=GPS, 3=SD, 4=logging

lv_obj_t *createStatusBar(lv_obj_t *parent, const char *title) {
  lv_obj_t *bar = lv_obj_create(parent);
  lv_obj_set_size(bar, LV_PCT(100), 26);
  lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_bg_color(bar, theme::bg(), 0);
  lv_obj_set_style_border_width(bar, 0, 0);
  lv_obj_set_style_radius(bar, 0, 0);
  lv_obj_set_style_pad_hor(bar, 8, 0);
  lv_obj_set_style_pad_ver(bar, 2, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(bar, 10, 0);

  lv_obj_t *t = lv_label_create(bar);
  lv_label_set_text(t, title);
  lv_obj_set_style_text_font(t, FONT_SMALL, 0);
  lv_obj_set_style_text_color(t, theme::textDim(), 0);
  lv_obj_set_flex_grow(t, 1);

  const char *icons[] = {LV_SYMBOL_BLUETOOTH, LV_SYMBOL_GPS, LV_SYMBOL_SD_CARD,
                         LV_SYMBOL_DOWNLOAD};
  for (const char *icon : icons) {
    lv_obj_t *l = lv_label_create(bar);
    lv_label_set_text(l, icon);
    lv_obj_set_style_text_font(l, FONT_SMALL, 0);
    lv_obj_set_style_text_color(l, theme::stale(), 0);
  }
  return bar;
}

void updateStatusBar(lv_obj_t *bar, const VehicleData &d) {
  bool states[] = {d.status.ble, d.gps.fix, d.status.sd, d.status.logging};
  for (int i = 0; i < 4; i++) {
    lv_obj_t *icon = lv_obj_get_child(bar, i + 1);
    lv_obj_set_style_text_color(
        icon, states[i] ? theme::accent() : theme::stale(), 0);
  }
}

// --- Lifecycle ----------------------------------------------------------------

void begin() {
  theme::init();
  current = PAGE_DASH;
  lv_screen_load(ensureScreen(PAGE_DASH));
}

void update(const VehicleData &data) {
  if (objs[current] && screens[current]->update) {
    screens[current]->update(data);
  }
}

}  // namespace ui
