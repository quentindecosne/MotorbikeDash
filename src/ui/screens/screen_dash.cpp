// Main dashboard for 536x240 landscape:
//  [ status bar .......................................... ]
//  [ SPEED ]      [ RPM arc ]      [ engine ][ ambient ]
//  [ km/h  ]      [  value  ]      [ tpms F ][ tpms R  ]
//  [ volts ]      [ gps line ...............             ]
#include "../../core/vehicle_data.h"
#include "../theme.h"
#include "../ui.h"

namespace ui {

static lv_obj_t *statusBar;
static lv_obj_t *speedVal, *voltVal;
static lv_obj_t *rpmArc, *rpmVal;
static lv_obj_t *tileVals[4];  // engine, ambient, tpms front, tpms rear
static lv_obj_t *gpsLine;

static constexpr int RPM_MAX = 10000;

static void setValue(lv_obj_t *label, const TimedF &f, uint32_t now,
                     uint32_t maxAge, const char *fmt, lv_color_t color) {
  if (f.stale(now, maxAge)) {
    lv_label_set_text(label, "--");
    lv_obj_set_style_text_color(label, theme::stale(), 0);
  } else {
    lv_label_set_text_fmt(label, fmt, f.v);
    lv_obj_set_style_text_color(label, color, 0);
  }
}

// Small stat tile at absolute (x,y) with fixed size.
static lv_obj_t *makeTile(lv_obj_t *parent, const char *caption, int x, int y,
                          int w, int h) {
  lv_obj_t *tile = lv_obj_create(parent);
  lv_obj_set_size(tile, w, h);
  lv_obj_set_pos(tile, x, y);
  lv_obj_set_style_bg_color(tile, theme::tile(), 0);
  lv_obj_set_style_border_width(tile, 0, 0);
  lv_obj_set_style_radius(tile, 8, 0);
  lv_obj_set_style_pad_all(tile, 6, 0);
  lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *cap = lv_label_create(tile);
  lv_label_set_text(cap, caption);
  lv_obj_set_style_text_font(cap, FONT_SMALL, 0);
  lv_obj_set_style_text_color(cap, theme::textDim(), 0);
  lv_obj_align(cap, LV_ALIGN_TOP_LEFT, 0, 0);

  lv_obj_t *val = lv_label_create(tile);
  lv_label_set_text(val, "--");
  lv_obj_set_style_text_font(val, FONT_MED, 0);
  lv_obj_align(val, LV_ALIGN_BOTTOM_LEFT, 0, 0);
  return val;
}

static lv_obj_t *createDash() {
  lv_obj_t *scr = lv_obj_create(NULL);
  theme::applyScreen(scr);

  statusBar = createStatusBar(scr, "MOTODASH");

  // --- Speed column (left, x 0..190) ---
  speedVal = lv_label_create(scr);
  lv_label_set_text(speedVal, "0");
  lv_obj_set_style_text_font(speedVal, FONT_HUGE, 0);
  lv_obj_set_style_text_align(speedVal, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(speedVal, LV_ALIGN_TOP_LEFT, 30, 60);

  lv_obj_t *speedUnit = lv_label_create(scr);
  lv_label_set_text(speedUnit, "km/h");
  lv_obj_set_style_text_font(speedUnit, FONT_SMALL, 0);
  lv_obj_set_style_text_color(speedUnit, theme::textDim(), 0);
  lv_obj_align(speedUnit, LV_ALIGN_TOP_LEFT, 78, 130);

  voltVal = lv_label_create(scr);
  lv_label_set_text(voltVal, "--");
  lv_obj_set_style_text_font(voltVal, FONT_MED, 0);
  lv_obj_align(voltVal, LV_ALIGN_TOP_LEFT, 55, 170);

  // --- RPM column (center, x 190..360) ---
  rpmArc = lv_arc_create(scr);
  lv_obj_set_size(rpmArc, 150, 150);
  lv_obj_align(rpmArc, LV_ALIGN_TOP_MID, 4, 50);
  lv_arc_set_rotation(rpmArc, 135);
  lv_arc_set_bg_angles(rpmArc, 0, 270);
  lv_arc_set_range(rpmArc, 0, RPM_MAX);
  lv_arc_set_value(rpmArc, 0);
  lv_obj_remove_style(rpmArc, NULL, LV_PART_KNOB);
  lv_obj_clear_flag(rpmArc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(rpmArc, 11, LV_PART_MAIN);
  lv_obj_set_style_arc_width(rpmArc, 11, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(rpmArc, theme::tile(), LV_PART_MAIN);
  lv_obj_set_style_arc_color(rpmArc, theme::accent(), LV_PART_INDICATOR);

  rpmVal = lv_label_create(scr);
  lv_label_set_text(rpmVal, "--");
  lv_obj_set_style_text_font(rpmVal, FONT_LARGE, 0);
  lv_obj_align_to(rpmVal, rpmArc, LV_ALIGN_CENTER, 0, -6);

  lv_obj_t *rpmCap = lv_label_create(scr);
  lv_label_set_text(rpmCap, "rpm");
  lv_obj_set_style_text_font(rpmCap, FONT_SMALL, 0);
  lv_obj_set_style_text_color(rpmCap, theme::textDim(), 0);
  lv_obj_align_to(rpmCap, rpmArc, LV_ALIGN_CENTER, 0, 20);

  // --- Tiles column (right, x 362..528) ---
  const int tw = 80, th = 66;
  tileVals[0] = makeTile(scr, "ENGINE", 362, 30, tw, th);
  tileVals[1] = makeTile(scr, "AMBIENT", 362 + tw + 6, 30, tw, th);
  tileVals[2] = makeTile(scr, "TPMS F", 362, 30 + th + 6, tw, th);
  tileVals[3] = makeTile(scr, "TPMS R", 362 + tw + 6, 30 + th + 6, tw, th);

  // --- GPS line (bottom right) ---
  gpsLine = lv_label_create(scr);
  lv_label_set_text(gpsLine, LV_SYMBOL_GPS " no fix");
  lv_obj_set_style_text_font(gpsLine, FONT_SMALL, 0);
  lv_obj_set_style_text_color(gpsLine, theme::textDim(), 0);
  lv_obj_align(gpsLine, LV_ALIGN_BOTTOM_RIGHT, -8, -6);

  return scr;
}

static void updateDash(const VehicleData &d) {
  uint32_t now = millis();
  updateStatusBar(statusBar, d);

  if (d.speedKmh.stale(now, STALE_FAST_MS)) {
    lv_label_set_text(speedVal, "--");
    lv_obj_set_style_text_color(speedVal, theme::stale(), 0);
  } else {
    lv_label_set_text_fmt(speedVal, "%d", (int)lroundf(d.speedKmh.v));
    lv_obj_set_style_text_color(speedVal, theme::text(), 0);
  }

  if (d.rpm.stale(now, STALE_FAST_MS)) {
    lv_arc_set_value(rpmArc, 0);
    lv_label_set_text(rpmVal, "--");
    lv_obj_set_style_text_color(rpmVal, theme::stale(), 0);
  } else {
    lv_arc_set_value(rpmArc, (int)d.rpm.v);
    lv_label_set_text_fmt(rpmVal, "%d", (int)(d.rpm.v / 100) * 100);
    lv_obj_set_style_text_color(rpmVal, theme::text(), 0);
  }

  setValue(voltVal, d.battVolts, now, STALE_TEMP_MS, "%.1f V",
           d.battVolts.v < theme::BATT_LOW_V ? theme::alert() : theme::text());

  lv_color_t engineColor = d.engineC.v >= theme::ENGINE_ALERT_C ? theme::alert()
                           : d.engineC.v >= theme::ENGINE_WARN_C
                               ? theme::warn()
                               : theme::text();
  setValue(tileVals[0], d.engineC, now, STALE_TEMP_MS, "%.0f°", engineColor);
  setValue(tileVals[1], d.ambientC, now, STALE_TEMP_MS, "%.0f°", theme::text());
  setValue(tileVals[2], d.tpmsFrontBar, now, STALE_TPMS_MS, "%.2f",
           d.tpmsFrontBar.v < theme::TPMS_LOW_BAR ? theme::alert()
                                                  : theme::text());
  setValue(tileVals[3], d.tpmsRearBar, now, STALE_TPMS_MS, "%.2f",
           d.tpmsRearBar.v < theme::TPMS_LOW_BAR ? theme::alert()
                                                 : theme::text());

  if (d.gps.fix) {
    lv_label_set_text_fmt(gpsLine, LV_SYMBOL_GPS " %u sats", d.gps.sats);
    lv_obj_set_style_text_color(gpsLine, theme::textDim(), 0);
  } else {
    lv_label_set_text(gpsLine, LV_SYMBOL_GPS " no fix");
    lv_obj_set_style_text_color(gpsLine, theme::stale(), 0);
  }
}

Screen screenDash = {"dash", createDash, updateDash};

}  // namespace ui
