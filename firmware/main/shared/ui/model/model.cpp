#include "model.h"
#include <cstdio>
namespace archery {
string value(int v) { return v == 0 ? "M" : v == 11 ? "X" : number(v); }
static constexpr const char *names[] = {"反曲弓", "复合弓", "传统弓", "光弓",
                                        "美猎"};
static constexpr const char *shortNames[] = {"反", "复", "传", "光", "美"};
static constexpr int bowCount = int(Bow::Count);
static_assert(std::size(names) == bowCount &&
              std::size(shortNames) == bowCount);
static const Plan presets[] = {
    {Bow::Recurve, 18},         {Bow::Recurve, 30, 80},  {Bow::Compound, 18},
    {Bow::Compound, 30, 80},    {Bow::Compound, 50, 80}, {Bow::Traditional, 18},
    {Bow::Traditional, 30, 80}, {Bow::Barebow, 18},      {Bow::Barebow, 30, 80},
    {Bow::American, 18},        {Bow::American, 30, 80}};
static constexpr int presetCount = int(std::size(presets));
string bow(const Plan &p) {
  return string(names[int(p.type)]) + " " + number(p.distance) + " 米";
}
string dateText(int d) {
  if (!d)
    return "日期待补";
  auto s = number(d);
  return s.substr(0, 4) + "-" + s.substr(4, 2) + "-" + s.substr(6);
}
string decimal(double v) {
  char b[32];
  std::snprintf(b, sizeof b, "%.2f", v);
  return b;
}
string average(Stats s) { return s.count ? decimal(*s.mean()) : "-"; }
string label(int i) {
  static const char *tags[] = {"无标签", "撒放", "靠位", "瞄准"};
  return tags[i];
}
static Plan preset(int i) {
  Plan p = presets[i];
  p.preset(0);
  return p;
}
static string condition(const Plan &p) {
  return shortNames[int(p.type)] + number(p.distance) + "m / " +
         number(p.face) + "cm / " + (p.x ? "含X" : "无X");
}
const Session &Model::saved() const {
  for (auto &s : t.data().history)
    if (s.id == id)
      return s;
  return t.current();
}
string Model::editText() const {
  if (page() == Date || field == 5)
    return dateText(edit);
  if (field == 1)
    return names[edit];
  if (field == 4)
    return edit ? "含 X" : "无 X";
  if (field == 7 && !edit)
    return "自由练习";
  return number(edit);
}
struct HomeItem {
  Page target;
  const char *title;
};
static constexpr HomeItem homeItems[] = {
    {Pick, "个人训练"}, {Offline, "多人比赛"}, {History, "历史记录"},
    {Tools, "射箭工具"}, {Settings, "系统设置"}};
static_assert(homeItems[std::size(homeItems) - 1].target == Settings,
              "Insert new home items before Settings");

Menu Model::menu() const {
  auto &a = t.current();
  switch (page()) {
  case Home: {
    Menu m{"射箭助手", {}};
    m.rows.reserve(std::size(homeItems));
    for (const auto &item : homeItems)
      m.rows.emplace_back(item.target == Pick && a.id ? "继续训练" : item.title);
    return m;
  }
  case Tools:
    return {"射箭工具", {"AMO 拉距", "臂展估算拉距", "箭支 FOC"}};
  case Pick: {
    Menu m{"选择训练预设", {}};
    for (int i = 0; i < presetCount; i++)
      m.rows.push_back(bow(preset(i)));
    m.rows.push_back("自定义");
    if (t.data().sequence)
      m.rows.push_back("复用上次参数");
    return m;
  }
  case Goal: {
    Menu m{bow(plan), {}};
    for (int i = 0; i < 2; i++) {
      auto p = plan;
      p.preset(i);
      m.rows.push_back(number(p.target()) + " 箭 · " + number(p.ends) +
                       " 组 × " + number(p.per) + " 箭");
    }
    m.rows.push_back("自由练习 · 每组 6 箭");
    return m;
  }
  case Setup:
    return {
        "确认训练参数",
        {"开始 · " + (plan.ends ? number(plan.ends) + " 组 × " +
                                      number(plan.per) + " 箭"
                                : string("自由练习")),
         "弓种  " + string(names[int(plan.type)]),
         "距离  " + (plan.distance ? number(plan.distance) + " 米" : "请重选"),
         "靶面  " + number(plan.face) + " cm",
         plan.x ? "计分  含 X" : "计分  无 X", "日期  " + dateText(date),
         "每组  " + number(plan.per) + " 箭",
         "目标  " + (plan.ends ? number(plan.ends) + " 组" : "自由练习")}};
  case Edit:
    return {"修改参数", {editText()}};
  case Date:
    return {"修改训练日期", {editText()}};
  case Options:
    return {
        "训练菜单",
        {"继续记分", "结束训练", "暂停并回首页", "更正已录箭", "放弃本次训练"}};
  case End:
    return {"已录 " + number(a.size()) + " 箭",
            a.pending() && !a.full()
                ? std::vector<string>{"继续记分", "保留尾组并结束",
                                      "放弃尾组并结束"}
                : std::vector<string>{"继续记分", "保存并结束"}};
  case Discard:
    return {"放弃本次训练？", {"取消", "确认放弃"}};
  case SelectArrow: {
    Menu m{"选择要更正的箭", {}};
    for (int j = 0; j < a.size(); ++j)
      m.rows.push_back(number(j / a.plan.per + 1) + " 组  " +
                       number(j % a.plan.per + 1) + " 箭    " +
                       value(a.arrows[j]));
    return m;
  }
  case Change:
    return {"更正第 " + number(arrow / a.plan.per + 1) + " 组",
            {"第 " + number(arrow % a.plan.per + 1) + " 箭   " +
             value(a.arrows[arrow]) + " > " + value(edit)}};
  case History: {
    Menu m{"历史记录", {}};
    if (t.data().history.empty())
      return {"暂无训练记录", {a.id ? "继续训练" : "开始训练"}};
    m.rows = {filtered ? "清除筛选" : "按训练条件筛选", "训练量与均环"};
    for (auto s : t.history(filtered ? &filter : nullptr))
      m.rows.push_back(
          dateText(s->date) + "  " + shortNames[int(s->plan.type)] +
          number(s->plan.distance) + "m  " + number(s->size()) + "箭");
    return m;
  }
  case Filter: {
    Menu m{"选择同条件训练", {}};
    for (auto s : t.history()) {
      auto c = condition(s->plan);
      if (std::find(m.rows.begin(), m.rows.end(), c) == m.rows.end())
        m.rows.push_back(c);
    }
    return m;
  }
  case Actions:
    return {"场次操作",
            {"返回明细", "同条件趋势与最佳", "命中分布", "修改日期", "训练标签",
             "删除本场"}};
  case Tag:
    return {"训练标签", {label(0), label(1), label(2), label(3)}};
  case Delete:
    return {dateText(saved().date) + " · " + number(saved().size()) + " 箭",
            {"取消", "确认删除本场"}};
  case Nickname:
    return {"设置昵称",
            {nick + "[" +
             string(1, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-"[edit]) + "]"}};
  case Settings: {
    return {"系统设置",
            {t.data().fast ? "快速记分    开启" : "快速记分    关闭",
             "昵称  " + t.data().nickname,
             "亮度  " + number(t.data().brightness) + "%",
             t.data().inverted ? "界面方向  上下颠倒" : "界面方向  正向",
             "剩余  " + number(t.remainingKB()) + " KB", "清空训练数据",
             "电源管理", "返回首页"}};
  }
  case PowerMenu: {
    auto duration = [&](int i) -> string {
      int s = power.config.seconds(i);
      if (!s) return "关闭";
      return i == 2 ? number(s/60)+" 分钟" : number(s)+" 秒";
    };
    return {"电源管理", {"自动降亮  "+duration(0), "自动息屏  "+duration(1),
             "深度休眠  "+duration(2), power.config.alert ? "低电提醒  开启" : "低电提醒  关闭",
             power.mv<0 ? "电压  --" : "电压  "+number(power.mv)+" mV", "返回"}};
  }
  case Clear:
    return {"清空历史和草稿？", {"取消", "确认清空"}};
  case Offline:
    return {"多人比赛", {"暂未开放，返回首页"}};
  default:
    return {};
  }
}
void Model::scoring() {
  home();
  push(t.current().full() ? Review : Score);
}
void Model::finished() {
  home();
  auto &h = t.data().history;
  if (!h.empty() && h.back().id == t.data().sequence) {
    id = h.back().id;
    group = h.back().groups() - 1;
    push(Summary);
  }
}
void Model::physicalInput(Key k) {
  if (t.data().inverted) {
    switch (k) {
    case Up:
      k = Down;
      break;
    case Down:
      k = Up;
      break;
    case Back:
      k = Undo;
      break;
    case Undo:
      k = Back;
      break;
    default:
      break;
    }
  }
  input(k);
}
void Model::input(Key k) {
  if (k == None)
    return;
  if (!t.healthy)
    return;
  warning.clear();
  auto p = page();
  int i = index();
  auto &a = t.current();
  int step = k == Up ? 1 : -1;
  if (p == Score || p == Review) {
    if (k == Back || (p == Review && k == Up)) {
      push(Options);
      return;
    }
    if (k == Undo || (p == Review && k == Down)) {
      if (a.pending()) {
        int v = a.arrows.back();
        if (save(t.undo())) {
          candidate = v;
          scoring();
        }
      }
      return;
    }
    if (k == Preview) {
      if (a.pending())
        stack.back().page = Review;
      return;
    }
    if (p == Review) {
      if (k == Ok) {
        if (!a.full())
          scoring();
        else if (save(t.seal())) {
          candidate = 10;
          if (t.active())
            scoring();
          else
            finished();
        }
      }
      return;
    }
    if (k == Ok) {
      if (save(t.record(candidate))) {
        if (!t.data().fast)
          candidate = 10;
        scoring();
      }
    } else
      candidate = std::clamp(candidate + step, 0, a.plan.x ? 11 : 10);
    return;
  }
  if (p == Calculator) {
    auto &x = tool;
    if (k == Back) {
      if (x.digit >= 0) x.digit = -1;
      else pop();
    } else if (k == Ok) {
      if (i == 2) {
        x.reference = (x.reference + 1) % std::size(tools::references);
      } else if (x.digit < 0) {
        x.draft = x.mm[x.mode + i];
        x.digit = 0;
      } else if (++x.digit == 4) {
        x.mm[x.mode + i] = x.draft;
        x.digit = -1;
      }
    } else if (k == Up || k == Down) {
      if (x.digit >= 0) {
        constexpr int places[] = {1000, 100, 10, 1};
        int place = places[x.digit], old = x.draft / place % 10;
        x.draft += ((old + step + 10) % 10 - old) * place;
      } else if (x.isFoc()) {
        stack.back().index = (i + 3 - step) % 3;
      }
    }
    return;
  }
  if (k == Back) {
    if (p == Trend) {
      id = selected;
      group = 0;
    }
    pop();
    return;
  }
  if (p == Nickname) {
    if (k == Preview) {
      if (!nick.empty() && save(t.preferences(nick, t.data().brightness)))
        pop();
      else if (nick.empty())
        warning = "请先确认字符";
    } else if (k == Undo) {
      if (!nick.empty())
        nick.pop_back();
    } else if (k == Ok) {
      if (nick.size() < 12)
        nick += "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-"[edit];
    } else
      edit = (edit + 37 - step) % 37;
    return;
  }
  if (p == Summary && k == Preview) {
    push(Tag, saved().tag);
    return;
  }
  if (p == Edit || p == Date) {
    if (k == Undo || k == Preview) {
      if (p == Date || field == 5)
        edit = 0;
      return;
    }
    if (k != Ok) {
      if (p == Date || field == 5)
        edit = edit ? shiftDay(edit, step) : clock.today();
      else if (field == 1)
        edit = (edit + bowCount - step) % bowCount;
      else if (field == 4)
        edit = !edit;
      else
        edit = std::clamp(edit + step, field == 7 ? 0 : 1,
                          field == 3   ? 200
                          : field == 6 ? 6
                                       : 100);
      return;
    }
    if (p == Date) {
      if (save(t.annotate(id, edit, saved().tag)))
        pop();
      return;
    }
    switch (field) {
    case 1:
      plan.type = Bow(edit);
      if (plan.type != Bow::Compound && plan.distance == 50) {
        plan.distance = 0;
        warning = "50 米仅限复合弓，请重选距离";
      }
      break;
    case 2:
      if (plan.type != Bow::Compound && edit == 50) {
        warning = "50 米仅限复合弓";
        return;
      }
      plan.distance = edit;
      break;
    case 3:
      plan.face = edit;
      break;
    case 4:
      plan.x = edit != 0;
      break;
    case 5:
      date = edit;
      break;
    case 6:
      if (!plan.ends && edit != 6) {
        warning = "自由练习每组 6 箭";
        return;
      }
      plan.per = edit;
      break;
    case 7:
      plan.ends = edit;
      if (!edit)
        plan.per = 6;
      break;
    }
    pop();
    return;
  }
  if (k == Undo || k == Preview)
    return;
  if (p == Change) {
    if (k != Ok) {
      edit = std::clamp(edit + step, 0, a.plan.x ? 11 : 10);
      return;
    }
    if (save(t.correct(arrow, edit, a.revision))) {
      if (t.data().fast && arrow == t.current().size() - 1 &&
          t.current().pending())
        candidate = edit;
      scoring();
    }
    return;
  }
  if (p == Summary || p == Detail) {
    if (k == Ok) {
      if (p == Summary)
        home();
      else if (stack[stack.size() - 2].page == Trend)
        pop();
      else
        push(Actions);
    } else
      group = std::clamp(group - step, 0, saved().groups() - 1);
    return;
  }
  if (p == Totals || p == Distribution) {
    if (k == Ok)
      pop();
    return;
  }
  if (p == Trend) {
    auto v = t.trend(saved().plan);
    if (k == Ok) {
      id = v[i]->id;
      group = 0;
      push(Detail);
    } else
      stack.back().index = std::clamp(i - step, 0, int(v.size()) - 1);
    return;
  }
  if (k != Ok) {
    int n = int(menu().rows.size());
    if (n)
      stack.back().index = (i + n - step) % n;
    return;
  }
  switch (p) {
  case Home: {
    const Page target = homeItems[i].target;
    if (target == Pick) {
      if (a.id) {
        if (save(t.resume())) {
          candidate = t.data().fast && t.current().pending()
                          ? t.current().arrows.back()
                          : 10;
          scoring();
        }
      } else {
        int pick = presetCount;
        for (int j = 0; j < presetCount; j++) {
          auto b = preset(j);
          if (b.type == t.data().last.type &&
              b.distance == t.data().last.distance)
            pick = j;
        }
        push(Pick, pick);
      }
    } else {
      if (target == History) filtered = false;
      push(target);
    }
    break;
  }
  case Tools:
    tool.mode = i;
    push(Calculator);
    break;
  case Pick:
    date = clock.today();
    plan = i < presetCount ? preset(i) : t.data().last;
    push(i < presetCount ? Goal : Setup);
    break;
  case Goal:
    plan.preset(i);
    push(Setup);
    break;
  case Setup: {
    if (!i) {
      if (!plan.allowed()) {
        warning = "请检查距离与组数";
        break;
      }
      if (save(t.start(plan, date))) {
        candidate = 10;
        scoring();
      }
      break;
    }
    int values[] = {
        0,         int(plan.type), plan.distance ? plan.distance : 30,
        plan.face, plan.x,         date,
        plan.per,  plan.ends};
    field = i;
    edit = values[i];
    push(Edit);
    break;
  }
  case Options:
    if (!i)
      scoring();
    else if (i == 1)
      push(End);
    else if (i == 2) {
      if (save(t.pause()))
        home();
    } else if (i == 3) {
      if (!a.size())
        warning = "尚未录箭";
      else
        push(SelectArrow, a.size() - 1);
    } else
      push(Discard);
    break;
  case SelectArrow:
    arrow = i;
    edit = a.arrows[i];
    push(Change);
    break;
  case End:
    if (!i)
      scoring();
    else if (save(t.finish(i == 2)))
      finished();
    break;
  case Discard:
    if (!i)
      pop();
    else if (save(t.finish(false, true)))
      home();
    break;
  case Settings:
    if (!i)
      save(t.toggleFast());
    else if (i == 1) {
      nick.clear();
      edit = 0;
      push(Nickname);
    } else if (i == 2)
      save(t.preferences(t.data().nickname, t.data().brightness == 100
                                                ? 30
                                                : t.data().brightness + 10));
    else if (i == 3)
      save(t.orientation(!t.data().inverted));
    else if (i == 5)
      push(Clear);
    else if (i == 6)
      push(PowerMenu);
    else if (i == 7)
      pop();
    break;
  case PowerMenu:
    if (i < 4) {
      auto next = power.config;
      next.cycle(i);
      if (!prefs || save(prefs->writePower(next.code()))) power.config = next;
    } else if (i == 5) pop();
    break;
  case Clear:
    if (!i)
      pop();
    else if (save(t.erase(0)))
      home();
    break;
  case Offline:
    pop();
    break;
  case History:
    if (t.data().history.empty()) {
      home();
      input(Ok);
    } else if (!i) {
      if (filtered)
        filtered = false;
      else
        push(Filter);
    } else if (i == 1)
      push(Totals);
    else {
      id = t.history(filtered ? &filter : nullptr)[i - 2]->id;
      group = 0;
      push(Detail);
    }
    break;
  case Filter: {
    auto key = menu().rows[i];
    for (auto s : t.history())
      if (condition(s->plan) == key) {
        filter = s->plan;
        filtered = true;
        break;
      }
    pop();
    break;
  }
  case Actions:
    if (!i)
      pop();
    else if (i == 1) {
      selected = id;
      push(Trend, int(t.trend(saved().plan).size()) - 1);
    } else if (i == 2)
      push(Distribution);
    else if (i == 3) {
      edit = saved().date;
      push(Date);
    } else if (i == 4)
      push(Tag, saved().tag);
    else
      push(Delete);
    break;
  case Tag:
    if (save(t.annotate(id, saved().date, i)))
      pop();
    break;
  case Delete:
    if (!i)
      pop();
    else if (save(t.erase(id))) {
      home(2);
      filtered = false;
      push(History);
    }
    break;
  default:
    break;
  }
}
} // namespace archery
