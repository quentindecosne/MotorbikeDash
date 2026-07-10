#include "theme.h"

namespace theme {

void init() {
  lv_display_t *disp = lv_display_get_default();
  lv_theme_default_init(disp, accent(), warn(), true /* dark */, FONT_BODY);
}

void applyScreen(lv_obj_t *scr) {
  lv_obj_set_style_bg_color(scr, bg(), 0);
  lv_obj_set_style_text_color(scr, text(), 0);
  lv_obj_set_style_pad_all(scr, 0, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
}

}  // namespace theme
