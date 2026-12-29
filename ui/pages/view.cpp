#include "view.h"
using namespace theme;
namespace archery {
constexpr auto center = LV_TEXT_ALIGN_CENTER, right = LV_TEXT_ALIGN_RIGHT;
View::View(lv_obj_t *screen) : root(screen) {
  lv_obj_remove_style_all(root);
  lv_obj_set_style_bg_color(root, lv_color_hex(bg), 0);
  lv_obj_set_style_bg_opa(root, 255, 0);
  lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
  line = lv_line_create(root);
  lv_obj_remove_style_all(line);
  lv_obj_set_style_line_color(line, lv_color_hex(mint), 0);
  lv_obj_set_style_line_width(line, 2, 0);
  lv_obj_set_size(line, 240, 280);
}
void View::box(int x, int y, int w, int h, int color, int radius, bool border) {
  auto &o = boxes.at(rects++);
  if (!o) {
    o = lv_obj_create(root);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(o, 255, 0);
    lv_obj_set_style_border_color(o, lv_color_hex(muted), 0);
  }
  lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radius, 0);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_border_width(o, border ? 1 : 0, 0);
}
void View::text(int x, int cy, int w, const string &s, const lv_font_t *font,
                int color, lv_text_align_t align) {
  auto &o = labels.at(texts++);
  if (!o) {
    o = lv_label_create(root);
    lv_obj_remove_style_all(o);
    lv_label_set_long_mode(o, LV_LABEL_LONG_CLIP);
  }
  lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  lv_point_t size{};
  lv_text_get_size(&size, s.c_str(), font, 0, 0, LV_COORD_MAX,
                   LV_TEXT_FLAG_NONE);
  if (font != &ap64 && size.x > w)
    font = &ap13;
  lv_obj_set_style_text_font(o, font, 0);
  lv_obj_set_style_text_align(o, align, 0);
  lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
  lv_obj_set_pos(o, x, cy - font->line_height / 2);
  lv_obj_set_size(o, w, font->line_height);
  lv_label_set_text(o, s.c_str());
}
void View::ball(int x, int cy, int d, int v) {
  box(x, cy - d / 2, d, d, tint(v), d / 2, v == 3 || v == 4);
  text(x, cy, d, v < 0 ? "-" : value(v), d > 40 ? &ap64 : &ap16,
       v >= 9 || v == 1 || v == 2 ? bg : fg, center);
}
void View::scores(const Session &a, int g, int cy) {
  auto s = a.stats();
  int n = a.plan.per;
  for (int j = 0; j < n; j++) {
    int k = g * n + j;
    ball(124 - 19 * n + 38 * j, cy, 30, k < a.size() ? a.arrows[k] : -1);
  }
  string names[] = {"组分", "累计", "均环"},
         values[] = {number(a.stats(g).total), number(s.total), average(s)};
  for (int j = 0; j < 3; j++) {
    text(j * 80, cy + 39, 80, names[j], &ap13, muted, center);
    text(j * 80, cy + 65, 80, values[j], &ap22, fg, center);
  }
}
void View::chart(const Model &m) {
  auto &p = m.saved().plan;
  auto v = m.t.trend(p);
  auto a = v.at(m.index());
  text(10, 45, 220, "同条件趋势", &ap20);
  text(10, 74, 220, bow(p) + " · " + number(int(v.size())) + " 场", &ap16,
       muted);
  for (int j = 0; j < int(v.size()); ++j) {
    auto s = v[j]->stats();
    int x = v.size() == 1 ? 120 : 20 + 200 * j / (int(v.size()) - 1),
        y = 185 - int(*s.mean() * 9);
    points[j].x = x;
    points[j].y = y;
    int r = j == m.index() ? 6 : 3;
    box(x - r, y - r, r * 2, r * 2, r == 6 ? warn : mint, r);
  }
  if (v.size() > 1) {
    lv_line_set_points(line, points, uint32_t(v.size()));
    lv_obj_remove_flag(line, LV_OBJ_FLAG_HIDDEN);
  }
  text(10, 209, 220,
       dateText(a->date) + "   " + number(a->size()) + " 箭   " +
           average(a->stats()),
       &ap16, mint);
  auto b = m.t.best(p);
  text(10, 249, 220,
       p.ends ? number(p.target()) + " 箭最佳   " +
                    (b < 0 ? "暂无" : number(b) + " 环")
              : "自由练习无轮次纪录");
}
void View::draw(const Model &m) {
  int oldT = texts, oldR = rects;
  texts = rects = 0;
  lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
  auto p = m.page();
  auto &a = m.t.current();
  string tip = "↑ ↓ 选择    确认进入    长按 ↑ 返回", sub;
  if (p != Score && p != Review)
    text(10, 12, 115,
         m.t.data().nickname.size() > 9
             ? m.t.data().nickname.substr(0, 8) + ".."
             : m.t.data().nickname,
         &ap13, mint);
  text(94, 12, 85, m.t.active() ? "本地已保存" : "单机训练", &ap13, mint,
       right);
  const auto &power = m.power;
  string battery = power.soc < 0 ? "--" : (power.charging ? "+" : "") + number(power.soc) + "%";
  text(179, 12, 49, battery, &ap13, power.low() ? warn : mint, right);
  if (p == Calculator) {
    const auto &x = m.tool;
    const bool foc = x.isFoc(), editing = x.digit >= 0;
    const int i = m.index();
    const char *titles[] = {"AMO 拉距", "臂展估算拉距", "箭支 FOC"};
    const char *categories[] = {"铝靶箭", "A/C/C 靶箭", "A/C/E 靶箭", "猎箭"};
    static_assert(std::size(categories) == std::size(tools::references));
    text(10, 46, 220, titles[x.mode], &ap20);
    for (int row = 0; row < (foc ? 3 : 1); ++row) {
      int y = 86 + 38 * row, color = row == i ? bg : fg;
      box(10, y - 17, 220, 34, row == i ? mint : panel, 6);
      text(18, y, 70, row == 2 ? "参考" : row ? "平衡点" :
           foc ? "箭长" : x.mode ? "臂展" : "支点距", &ap16, color);
      if (row == 2) {
        text(90, y, 130, categories[x.reference], &ap16, color, right);
        continue;
      }
      bool active = editing && row == i;
      string digits = number(10000 + (active ? x.draft : x.mm[x.mode + row]));
      for (int j = 0; j < 4; ++j) {
        bool marked = active && j == x.digit;
        int left = 103 + 19 * j;
        if (marked) box(left, y - 14, 18, 28, bg, 4);
        text(left, y, 18, digits.substr(j + 1, 1), &ap20, marked ? mint : color, center);
      }
      text(187, y, 36, "mm", &ap16, color);
    }
    const char *hints[] = {"尾槽底至箭杆末端，不含箭头", "尾槽底至整箭平衡点", "确认切换参考箭种"};
    text(10, foc ? 195 : 132, 220, foc ? hints[i] : x.mode ?
         "双臂平伸，两手中指尖间距" : "满弓时尾槽底至握把支点", &ap13, muted, center);
    auto value = x.result();
    box(10, foc ? 212 : 164, 220, 60, panel, 7);
    if (editing || !value) {
      text(10, foc ? 242 : 194, 220, editing ? "调整中" : "请检查长度",
           &ap16, editing ? muted : warn, center);
    } else if (foc) {
      auto range = tools::references[x.reference];
      int status = range.compare(*value);
      text(16, 242, 108, decimal(*value) + "%", &ap20, status ? warn : mint, center);
      text(125, 229, 99, number(range.low) + "-" + number(range.high) + "%", &ap13, muted, center);
      text(125, 253, 99, status < 0 ? "偏低" : status > 0 ? "偏高" : "范围内",
           &ap16, status ? warn : mint, center);
    } else {
      text(10, 194, 220, (x.mode ? "估算 " : "") + decimal(*value) + " in", &ap20, mint, center);
      text(10, 249, 220, x.mode ? "臂展 / 2.5 / 25.4" : "支点距 / 25.4 + 1.75", &ap13, muted, center);
    }
    tip = editing ? (x.digit == 3 ? "↑ ↓ 调值    确认完成" : "↑ ↓ 调值    确认下一位")
                  : foc ? "↑ ↓ 选择    确认修改" : "确认修改";
    sub = editing ? "长按 ↑ 取消" : "长按 ↑ 返回";
  } else if (p == Score || p == Review) {
    auto &b = a.plan;
    text(10, 40, 115, bow(b));
    text(124, 40, 106,
         "第 " + number(a.sealed / b.per + 1) +
             (b.ends ? "/" + number(b.ends) : "") + " 组",
         &ap16, fg, right);
    if (p == Score) {
      ball(72, 106, 96, m.candidate);
      text(16, 106, 40, "↑", &ap20, muted, center);
      text(184, 106, 40, "↓", &ap20, muted, center);
      tip = "↑ ↓ 调值    确认录箭";
    } else {
      text(10, 99, 220,
           "核对本组 · " + number(a.stats(a.sealed / b.per).total) + " 环",
           &ap20, mint, center);
      tip = !a.full()      ? "确认继续录箭"
            : a.complete() ? "确认完成训练"
                           : "确认封组";
      tip = "↑ 菜单    " + tip;
    }
    text(10, 12, 112,
         number(a.size()) + (b.ends ? " / " + number(b.target()) : "") + " 箭",
         &ap13, mint);
    scores(a, a.sealed / b.per, 180);
    sub = "长按 ↓ 撤销上一箭    长按 ↑ 菜单";
  } else if (p == Summary || p == Detail) {
    auto &s = m.saved();
    auto z = s.stats();
    auto &b = s.plan;
    text(10, 44, 140, p == Summary ? "训练总结" : "训练明细", &ap20);
    text(145, 44, 85, label(s.tag), &ap13, mint, right);
    text(10, 76, 220,
         bow(b) + "   " + number(s.size()) +
             (b.ends ? " / " + number(b.target()) : "") + " 箭");
    text(10, 101, 220,
         "第 " + number(m.group + 1) + " / " + number(s.groups()) + " 组    " +
             (!b.ends        ? "自由练习"
              : s.complete() ? "已完成"
                             : "提前结束"),
         &ap16, muted);
    scores(s, m.group, 134);
    text(10, 232, 220,
         "10   " + decimal(100. * z.tens / z.count) + "%" +
             (b.x ? "     X   " + decimal(100. * z.xs / z.count) + "%" : ""),
         &ap16, mint, center);
    text(10, 260, 220,
         dateText(s.date) + "   " + number(int(s.elapsed / 1000)) + " 秒   " +
             number(b.face) + " cm",
         &ap13, muted, center);
    tip = p == Summary ? "↑ ↓ 翻组    确认回首页"
          : m.stack[m.stack.size() - 2].page == Trend
              ? "↑ ↓ 翻组    确认返回趋势"
              : "↑ ↓ 翻组    确认操作    长按 ↑ 返回";
    if (p == Summary)
      sub = "长按确认添加标签";
  } else if (p == Trend) {
    chart(m);
    tip = "↑ ↓ 选点    确认明细    长按 ↑ 返回";
  } else if (p == Totals) {
    text(10, 45, 220, m.filtered ? "筛选结果" : "全部训练", &ap20);
    string names[] = {"本周", "本月", "累计"};
    Period times[] = {Period::Week, Period::Month, Period::All};
    for (int i = 0; i < 3; i++) {
      auto s = m.t.aggregate(times[i], m.filtered ? &m.filter : nullptr);
      text(10, 83 + 67 * i, 220, names[i], &ap13, mint);
      text(10, 108 + 67 * i, 220,
           number(s.count) + " 箭   " + number(s.total) + " 环   均 " +
               average(s));
    }
    tip = "确认返回";
  } else if (p == Distribution) {
    text(10, 45, 220, "命中分布", &ap20);
    auto s = m.saved().stats();
    for (int j = 0; j <= (m.saved().plan.x ? 11 : 10); j++) {
      int x = 10 + 110 * (j / 6), y = 86 + 34 * (j % 6);
      ball(x, y, 30, j);
      text(x + 40, y, 69, number(s.hits[j]) + " 箭");
    }
    tip = "确认返回";
  } else {
    auto menu = m.menu();
    int n = int(menu.rows.size()), i = m.index();
    text(10, 46, 220, menu.title, &ap20,
         p == Delete || p == Clear || p == Discard ? warn : fg);
    if (n > 5)
      text(178, 46, 52, number(i + 1) + "/" + number(n), &ap13, muted, right);
    int start = std::max(0, i - 4);
    for (int j = start; j < std::min(n, start + 5); ++j) {
      int y = 71 + 41 * (j - start);
      bool focus = j == i;
      if (focus)
        box(10, y, 220, 38, mint, 6);
      text(15, y + 19, 24, number(j + 1), &ap13, focus ? bg : muted, center);
      text(40, y + 19, 170, menu.rows[j], &ap16, focus ? bg : fg);
      if (focus)
        text(212, y + 19, 16, ">", &ap16, bg);
    }
    if (p == Settings && i == 3) {
      tip = "确认翻转    再按恢复";
      sub = m.t.data().inverted ? "上下键已互换    长按 ↑ 返回"
                                : "上下键正常    长按 ↑ 返回";
    }
    if (p == Nickname) {
      tip = "↑ ↓ 选字    确认添加    长按 ↓ 撤销";
      sub = "长按确认保存    长按 ↑ 取消";
    }
    if (p == Home)
      tip = "↑ ↓ 选择    确认进入";
    if (p == Edit || p == Date || p == Change) {
      tip = "↑ ↓ 调整    确认保存    长按 ↑ 取消";
      if (p == Date || (p == Edit && m.field == 5))
        sub = "长按 ↓ 设为日期待补";
    }
  }
  box(0, 280, 240, 40, panel);
  if (p == PowerMenu) tip = "确认切换并保存    长按 ↑ 返回";
  if (power.critical || (power.low() && power.config.alert)) {
    tip = power.critical ? "电量过低，即将休眠" : "电量低，请充电";
    sub.clear();
  }
  if (!m.warning.empty()) {
    tip = m.warning;
    sub.clear();
  }
  text(4, sub.empty() ? 300 : 290, 232, tip, &ap13,
       m.warning.empty() && !power.low() ? muted : warn, center);
  if (!sub.empty())
    text(4, 309, 232, sub, &ap13, mint, center);
  for (int i = texts; i < oldT; i++)
    lv_obj_add_flag(labels[i], LV_OBJ_FLAG_HIDDEN);
  for (int i = rects; i < oldR; i++)
    lv_obj_add_flag(boxes[i], LV_OBJ_FLAG_HIDDEN);
  for (int i = 0; i < texts; i++)
    lv_obj_move_foreground(labels[i]);
}
} // namespace archery
