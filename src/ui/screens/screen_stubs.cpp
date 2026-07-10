// Placeholder pages for later phases + a minimal live diagnostics page.
#include "../../core/vehicle_data.h"
#include "../theme.h"
#include "../ui.h"

namespace ui {

static lv_obj_t *makeStub(const char *title, const char *phase) {
  lv_obj_t *scr = lv_obj_create(NULL);
  theme::applyScreen(scr);
  createStatusBar(scr, title);

  lv_obj_t *t = lv_label_create(scr);
  lv_label_set_text(t, title);
  lv_obj_set_style_text_font(t, FONT_LARGE, 0);
  lv_obj_align(t, LV_ALIGN_CENTER, 0, -20);

  lv_obj_t *p = lv_label_create(scr);
  lv_label_set_text(p, phase);
  lv_obj_set_style_text_font(p, FONT_SMALL, 0);
  lv_obj_set_style_text_color(p, theme::textDim(), 0);
  lv_obj_align(p, LV_ALIGN_CENTER, 0, 16);
  return scr;
}

// --- Diagnostics: live raw values, updated from snapshots -------------------

static lv_obj_t *diagBar, *diagText;

static lv_obj_t *createDiag() {
  lv_obj_t *scr = lv_obj_create(NULL);
  theme::applyScreen(scr);
  diagBar = createStatusBar(scr, "DIAGNOSTICS");

  diagText = lv_label_create(scr);
  lv_obj_set_style_text_font(diagText, FONT_SMALL, 0);
  lv_obj_set_width(diagText, LV_PCT(92));
  lv_obj_align(diagText, LV_ALIGN_TOP_MID, 0, 40);
  lv_label_set_text(diagText, "...");
  return scr;
}

static void updateDiag(const VehicleData &d) {
  updateStatusBar(diagBar, d);
  lv_label_set_text_fmt(
      diagText,
      "speed  %.1f km/h\nrpm    %.0f\nbatt   %.2f V\nengine %.1f C\n"
      "amb    %.1f C\ntpms F %.2f bar %.0fC\ntpms R %.2f bar %.0fC\n"
      "gps    %s sats %u\n\nheap   %u KB free\npsram  %u KB free\nup     %lu s",
      d.speedKmh.v, d.rpm.v, d.battVolts.v, d.engineC.v, d.ambientC.v,
      d.tpmsFrontBar.v, d.tpmsFrontC.v, d.tpmsRearBar.v, d.tpmsRearC.v,
      d.gps.fix ? "fix" : "no fix", d.gps.sats, ESP.getFreeHeap() / 1024,
      ESP.getFreePsram() / 1024, millis() / 1000);
}

Screen screenDiag = {"diag", createDiag, updateDiag};
Screen screenGps = {"gps", [] { return makeStub("GPS", "Coming in Phase 5"); },
                    nullptr};
Screen screenTrip = {"trip",
                     [] { return makeStub("Trip", "Coming in Phase 5"); },
                     nullptr};
Screen screenLogs = {"logs",
                     [] { return makeStub("Logs", "Coming in Phase 6"); },
                     nullptr};
Screen screenSettings = {
    "settings", [] { return makeStub("Settings", "Coming in Phase 7"); },
    nullptr};

}  // namespace ui
