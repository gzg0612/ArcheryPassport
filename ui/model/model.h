#pragma once
#include "power.h"
#include "core/tools/archery.h"
#include "core/training/training.h"
namespace archery {
enum Key { Up, Down, Ok, Back, Undo, Preview, None };
struct Buttons {
  Key held = None;
  uint64_t start = 0;
  bool fired = false;
  void press(Key k, uint64_t now) {
    if (held == None) {
      held = k;
      start = now;
      fired = false;
    }
  }
  Key tick(uint64_t now) {
    if (held != None && !fired && now - start >= 650) {
      fired = true;
      return Key(held + 3);
    }
    return None;
  }
  Key release(Key k, uint64_t now) {
    if (k != held || k == None)
      return None;
    auto event = tick(now);
    if (!fired && now - start >= 30)
      event = k;
    cancel();
    return event;
  }
  void cancel() {
    held = None;
    fired = false;
  }
};
enum Page {
  Home,
  Pick,
  Goal,
  Setup,
  Edit,
  Score,
  Review,
  Options,
  End,
  Discard,
  SelectArrow,
  Change,
  Summary,
  History,
  Detail,
  Actions,
  Tag,
  Date,
  Delete,
  Trend,
  Distribution,
  Settings,
  Clear,
  Offline,
  Filter,
  Totals,
  PowerMenu,
  Nickname,
  Tools,
  Calculator
};
struct Frame {
  Page page;
  int index;
};
struct Menu {
  std::string title;
  std::vector<std::string> rows;
};
using std::string;
inline string number(int i) { return std::to_string(i); }
string value(int);
string bow(const Plan &);
string dateText(int);
string decimal(double);
string average(Stats);
string label(int);
struct ToolState {
  int mm[4] = {667, 1778, 750, 465};
  int mode = 0, reference = 0, digit = -1, draft = 0;
  bool isFoc() const { return mode == 2; }
  std::optional<double> result() const {
    if (isFoc()) return tools::foc(mm[2], mm[3]);
    return mode ? tools::estimate(mm[1]) : tools::amo(mm[0]);
  }
};
struct Model {
  ToolState tool;
  Power power;
  PowerStore *prefs = nullptr;
  void attach(PowerStore &store) {
    prefs = &store;
    power.config = PowerConfig::decode(store.readPower());
    power.wake(clock.ms());
  }
  static constexpr const char *sleepError = "休眠失败";
  bool checkpoint() {
    if (!t.healthy || (t.active() && !save(t.pause()))) return false;
    power.stage = Power::Sleep;
    return true;
  }
  void restoreTraining(bool running) {
    if (running && !save(t.resume())) home();
  }
  Training &t;
  IClock &clock;
  std::vector<Frame> stack{{Home, 0}};
  Plan plan, filter;
  int date = 0, candidate = 10, field = 0, edit = 0, id = 0, group = 0,
      arrow = 0, selected = 0;
  bool filtered = false;
  string warning, nick;
  Model(Training &engine, IClock &c) : t(engine), clock(c) {
    if (!t.healthy)
      warning = "存档异常，已禁止写入";
  }
  Page page() const { return stack.back().page; }
  int index() const { return stack.back().index; }
  void push(Page p, int i = 0) { stack.push_back({p, i}); }
  void pop() {
    if (stack.size() > 1)
      stack.pop_back();
  }
  void home(int i = 0) { stack = {{Home, i}}; }
  void physicalInput(Key);
  void input(Key);
  Menu menu() const;
  const Session &saved() const;
  string editText() const;
  bool save(bool ok) {
    if (!ok)
      warning = "保存失败，请检查空间后重试";
    return ok;
  }
  void scoring();
  void finished();
};
} // namespace archery
