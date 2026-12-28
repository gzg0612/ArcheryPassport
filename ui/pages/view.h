#pragma once
#include "ui/model/model.h"
#include "ui/widgets/theme.h"
#include <array>
namespace archery {
class View {
  std::array<lv_obj_t *, 48> labels{}, boxes{};
  int texts = 0, rects = 0;
  lv_obj_t *root;
  lv_obj_t *line = nullptr;
  lv_point_precise_t points[10]{};
  void box(int x, int y, int w, int h, int color, int radius = 0,
           bool border = false);
  void text(int x, int cy, int w, const string &, const lv_font_t *font = &ap16,
            int color = theme::fg, lv_text_align_t align = LV_TEXT_ALIGN_LEFT);
  void ball(int x, int cy, int d, int v);
  void scores(const Session &, int g, int cy);
  void chart(const Model &);

public:
  explicit View(lv_obj_t *);
  void draw(const Model &);
};
} // namespace archery
