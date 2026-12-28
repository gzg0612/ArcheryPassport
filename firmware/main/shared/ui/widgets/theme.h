#pragma once
#include "lvgl.h"
extern "C" {
LV_FONT_DECLARE(ap13)
LV_FONT_DECLARE(ap16)
LV_FONT_DECLARE(ap20)
LV_FONT_DECLARE(ap22)
LV_FONT_DECLARE(ap64)
}
namespace theme {
constexpr int bg = 0x101820, fg = 0xf4f7f8, muted = 0xafbfcc, mint = 0x70e4cc,
              warn = 0xffbb66, panel = 0x18242f, slate = 0x273440;
inline int tint(int v) {
  return v < 0    ? slate
         : v == 0 ? 0x485666
         : v >= 9 ? 0xffd54c
         : v >= 7 ? 0xb92436
         : v >= 5 ? 0x1560a8
         : v >= 3 ? 0x111111
                  : fg;
}
} // namespace theme
