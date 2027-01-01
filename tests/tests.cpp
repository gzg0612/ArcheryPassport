#include "platform/host/store.h"
#include "ui/model/resume.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace archery;
#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr))                                                               \
      throw std::runtime_error(std::to_string(__LINE__) + " " #expr);          \
  } while (false)
struct Clock : IClock {
  uint64_t now = 0;
  uint64_t ms() const override { return now; }
  int today() const override { return 20260101; }
};
struct Memory : ITrainingStore {
  Data data;
  bool full = false;
  bool load(Data &d) override {
    d = data;
    return true;
  }
  bool save(const Data &d) override {
    if (full)
      return false;
    data = d;
    return true;
  }
};
void run(string name) {
  Memory mem;
  Clock c;
  Training t(mem, c);
  Model m(t, c);
  Plan plan{Bow::Compound, 50, 80, true, 6, 6};
  auto send = [&](std::initializer_list<Key> keys) {
    for (auto k : keys)
      m.input(k);
  };
  auto record = [&](std::initializer_list<int> values) {
    for (int v : values)
      CHECK(t.record(v));
  };
  auto sample = [&]() {
    CHECK(t.start(plan, 0));
    record({11, 10, 10, 9, 9, 8});
    CHECK(t.seal());
    record({9, 9, 0});
  };
  auto shoot = [&](Plan p, int count, int value, int date = 0) {
    CHECK(t.start(p, date));
    for (int j = 0; j < count; j++) {
      CHECK(t.record(value));
      if (t.current().full())
        CHECK(t.seal());
    }
    if (t.active())
      CHECK(t.finish());
  };
  if (name == "S01") {
    Stats s;
    for (int v : {11, 10, 10, 9, 9, 8})
      CHECK(s.add(v));
    CHECK(s.total == 56 && s.tens == 3 && s.xs == 1);
  } else if (name == "S02") {
    Stats s;
    CHECK(s.add(0) && s.add(10) && s.add(9) && !s.add(-1) && !s.add(12) &&
          !s.add(X, false));
    CHECK(s.total == 19 && s.count == 3);
  } else if (name == "ScoreParity") {
    // All arrow values, two full ends and a partial end, then reload.
    CHECK(t.start(plan, 20260101));
    record({X, 10, 9, 8, 7, 6});
    CHECK(t.seal());
    record({5, 4, 3, 2, 1, Miss});
    CHECK(t.seal());
    record({X, Miss});
    CHECK(t.finish());
    Training restored(mem, c);
    auto s = restored.aggregate();
    CHECK(s.count == 14 && s.total == 75 && average(s) == "5.36");
    CHECK(s.tens == 3 && s.xs == 2);
    for (int i = Miss; i <= X; ++i)
      CHECK(s.hits[i] == ((i == Miss || i == X) ? 2 : 1));
  } else if (name == "T01") {
    sample();
    CHECK(t.finish());
    auto s = t.aggregate();
    CHECK(s.total == 74 && s.count == 9 && average(s) == "8.22" &&
          s.hits[0] == 1 && t.best(plan) < 0);
  } else if (name == "T02") {
    shoot(plan, 3, 10);
    shoot(plan, 6, 8);
    CHECK(average(t.aggregate()) == "8.67");
  } else if (name == "T03") {
    sample();
    int r = t.current().revision;
    CHECK(t.correct(8, 8, r) && t.correct(8, 8, r) && !t.correct(8, 2, r) &&
          t.current().revision == r + 1);
    CHECK(t.finish() && t.aggregate().total == 82);
  } else if (name == "T04") {
    shoot(plan, 36, 8);
    auto longer = plan;
    longer.ends = 12;
    shoot(longer, 72, 9);
    CHECK(t.best(plan) == 288 && t.best(longer) == 648);
    for (int i = 0; i < 5; i++) {
      auto p = plan;
      if (i == 0)
        p.face = 40;
      if (i == 1)
        p.x = false;
      if (i == 2)
        p.distance = 18;
      if (i >= 3) {
        p.distance = 30;
        p.type = i == 3 ? Bow::Compound : Bow::Recurve;
      }
      shoot(p, 1, i);
      CHECK(t.trend(p).size() == 1);
    }
    CHECK(t.trend(plan).size() == 2);
    for (int j = 0; j < 12; j++)
      shoot(plan, 1, j);
    CHECK(t.trend(plan).size() == 10 && t.trend(plan).front()->arrows[0] == 2);
  } else if (name == "T05") {
    CHECK(t.start(plan, 0));
    c.now = 1000;
    record({1, 2});
    mem.full = true;
    CHECK(!t.record(3));
    mem.full = false;
    for (int i = 0; i < 3; i++) {
      c.now += 90000;
      Training r(mem, c);
      CHECK(!r.active() && r.current().size() == 2 && r.resume());
      c.now += 1000;
      CHECK(r.pause());
    }
    Training r(mem, c);
    CHECK(r.current().elapsed == 4000 && r.resume() && r.record(3) &&
          r.finish() && r.aggregate().total == 6);
  } else if (name == "T06") {
    shoot(plan, 3, 5);
    CHECK(!t.aggregate(Period::Week).count && t.aggregate().count == 3);
    CHECK(t.annotate(1, c.today(), 2));
    CHECK(t.aggregate(Period::Week).count == 3 &&
          t.aggregate(Period::Month).count == 3);
    CHECK(t.erase(1));
    Training r(mem, c);
    CHECK(r.history().empty());
  } else if (name == "T07") {
    shoot(plan, 0, 0);
    CHECK(!t.aggregate().mean() && t.history().empty());
    shoot(plan, 3, 0);
    CHECK(t.aggregate().mean() == 0);
    mem.full = true;
    CHECK(!t.erase(2) && !t.start(plan, 0) && t.history().size() == 1);
  } else if (name == "T08") {
    sample();
    CHECK(t.pause());
    Memory independent;
    Training other(independent, c);
    CHECK(other.erase(0));
    CHECK(t.resume() && t.finish() && t.aggregate().total == 74 &&
          other.history().empty());
  } else if (name == "T09") {
    shoot(plan, 36, 10);
    shoot(plan, 36, 8);
    CHECK(t.best(plan) == 360 && t.erase(1) && t.best(plan) == 288 &&
          t.trend(plan).size() == 1);
  } else if (name == "T10") {
    for (int d : {18, 30, 50}) {
      plan.distance = d;
      shoot(plan, 36, 9);
    }
    Training r(mem, c);
    for (int d : {18, 30, 50}) {
      plan.distance = d;
      CHECK(r.trend(plan).size() == 1 && r.history(&plan).size() == 1 &&
            r.best(plan) == 324);
    }
  } else if (name == "T11") {
    const int distances[] = {18, 30, 18, 30, 50, 18, 30, 18, 30, 18, 30};
    const int types[] = {0, 0, 1, 1, 1, 2, 2, 3, 3, 4, 4};
    for (int i = 0; i < 11; i++)
      for (int choice = 0; choice < 3; choice++) {
        Memory local;
        Training e(local, c);
        Model ui(e, c);
        ui.input(Ok);
        for (int j = 0; j < i; j++)
          ui.input(Down);
        ui.input(Ok);
        for (int j = 0; j < choice; j++)
          ui.input(Down);
        ui.input(Ok);
        ui.input(Ok);
        CHECK(e.current().plan.distance == distances[i] &&
              int(e.current().plan.type) == types[i]);
        bool indoor = distances[i] == 18;
        int goal = choice == 2 ? 0 : (indoor ? 60 : 72) / (choice + 1);
        CHECK(e.current().plan.target() == goal &&
              e.current().plan.per == (indoor && goal ? 3 : 6));
        for (int j = 1; j <= (goal ? goal : 6); j++) {
          ui.input(Ok);
          if (ui.page() == Review) {
            if (j == goal) {
              ui.input(Undo);
              CHECK(e.current().size() == goal - 1);
              ui.input(Ok);
            }
            ui.input(Ok);
          }
        }
        if (!goal)
          CHECK(e.finish());
        else
          CHECK(ui.page() == Summary && !e.seal() && !e.finish());
        CHECK(e.history().size() == 1 &&
              e.aggregate().total == (goal ? goal : 6) * 10);
      }
    plan.type = Bow::Recurve;
    CHECK(!t.start(plan, 0));
    plan.preset(2);
    CHECK(!t.start(plan, 0));
  } else if (name == "T12") {
    namespace fs = std::filesystem;
    auto path = fs::temp_directory_path() /
                ("ap-bows-" + std::to_string(LocalClock{}.ms()) + ".ap1");
    FileStore file(path);
    {
      std::ofstream legacy(path, std::ios::binary);
      legacy << R"(APTRAIN1 255153829
2 1 100 ARCHERY 1
0 18 40 1 3 20
2 0 0 1 0 0 0 18 40 1 3 20
1 L
1 0 0 1 0 1 1 50 80 1 6 6
1 J
)";
    }
    Training migrated(file, c);
    CHECK(migrated.healthy && migrated.current().plan.type == Bow::Recurve);
    CHECK(migrated.history().size() == 1 &&
          migrated.history()[0]->plan.type == Bow::Compound);
    CHECK(migrated.resume() && migrated.finish());
    {
      std::ifstream input(path);
      string version;
      input >> version;
      CHECK(version == "APTRAIN3");
    }
    for (int i = 0; i < 5; i++) {
      Plan p{Bow(i), 30, 80, true, 6, 1};
      CHECK(migrated.start(p, 0));
      for (int k = 0; k < 6; k++)
        CHECK(migrated.record(i + 1));
      CHECK(migrated.seal());
      p.distance = 50;
      CHECK(p.allowed() == (i == 1));
    }
    Training restored(file, c);
    CHECK(restored.healthy && restored.history().size() == 7);
    for (int i = 0; i < 5; i++) {
      Plan p{Bow(i), 30, 80, true, 6, 1};
      CHECK(restored.history(&p).size() == 1 && restored.trend(p).size() == 1 &&
            restored.best(p) == 6 * (i + 1));
    }
    Model ui(restored, c);
    ui.input(Ok);
    CHECK(ui.index() == 10 && ui.menu().rows[10] == "美猎 30 米");
    fs::remove(path);
    send({Ok, Down, Down, Down, Down, Ok, Ok, Down, Ok, Down, Ok});
    CHECK(m.plan.type == Bow::Traditional && !m.plan.distance &&
          !m.warning.empty());
    send({Down, Ok, Ok, Up, Ok, Down, Ok, Up, Ok});
    CHECK(t.active() && t.current().plan.type == Bow::Barebow &&
          t.current().plan.distance == 30);
  } else if (name == "U02") {
    Buttons b;
    b.press(Up, 0);
    CHECK(b.release(Up, 29) == None);
    b.press(Ok, 100);
    b.press(Ok, 150);
    CHECK(b.tick(749) == None && b.tick(750) == Preview &&
          b.tick(990) == None && b.release(Ok, 991) == None);
    b.press(Down, 1000);
    b.cancel();
    CHECK(b.release(Down, 2000) == None);
    b.press(Down, 2100);
    CHECK(b.release(Down, 2130) == Down);
  } else if (name == "U03") {
    send({Ok, Down, Down, Down, Down, Ok, Down, Ok, Ok, Ok, Ok, Ok, Down, Ok,
          Ok, Down, Ok});
    CHECK(m.page() == Review && t.current().stats().total == 56 &&
          average(t.current().stats()) == "9.33" && !t.current().sealed);
    send({Undo, Ok, Ok, Undo});
    CHECK(t.current().size() == 6 && m.candidate == 10);
  } else if (name == "U04") {
    plan.x = false;
    CHECK(t.start(plan, 0) && !t.record(X));
    m.scoring();
    send({Up, Down, Ok, Up, Ok, Undo});
    CHECK(m.candidate == 10 && t.current().size() == 1);
    send({Undo, Undo});
    CHECK(m.candidate == 9 && !t.current().size());
    CHECK(t.toggleFast());
    send({Ok});
    CHECK(m.candidate == 10);
  } else if (name == "U05") {
    sample();
    m.scoring();
    mem.full = true;
    send({Ok});
    CHECK(!m.warning.empty() && t.current().size() == 9);
    mem.full = false;
    send({Back, Down, Ok, Down, Down, Ok});
    CHECK(t.aggregate().total == 56);
    send({Ok, Down, Down, Ok, Down, Down, Ok, Ok, Up, Ok, Ok});
    CHECK(t.history().size() == 1);
  } else if (name == "U09") {
    for (bool flipped : {false, true}) {
      CHECK(t.orientation(flipped));
      Training reboot(mem, c);
      CHECK(reboot.data().inverted == flipped);
      Model ui(reboot, c);
      Buttons buttons;
      auto press = [&](Key physical, uint64_t duration) {
        buttons.press(physical, 100);
        ui.physicalInput(buttons.tick(100 + duration));
        ui.physicalInput(buttons.release(physical, 100 + duration));
      };
      Key up = flipped ? Down : Up, down = flipped ? Up : Down;
      const auto rows = ui.menu().rows;
      CHECK(rows.back() == "系统设置" && rows.at(3) == "射箭工具");
      const int last = int(rows.size()) - 1;
      press(up, 50);
      CHECK(ui.index() == last);
      press(Ok, 50);
      CHECK(ui.page() == Settings);
      press(down, 700);
      CHECK(ui.page() == Settings);
      press(up, 700);
      CHECK(ui.page() == Home && ui.index() == last);
      press(Ok, 50);
      press(up, 50);
      press(Ok, 50);
      CHECK(ui.page() == Home && ui.index() == last);
      press(down, 50);
      CHECK(ui.index() == 0);
      press(Ok, 50);
      press(Ok, 50);
      CHECK(ui.page() == Goal);
      press(up, 650);
      CHECK(ui.page() == Pick);
      press(up, 650);
      CHECK(ui.page() == Home);
      CHECK(reboot.start(plan, 0));
      ui.scoring();
      press(down, 50);
      CHECK(ui.candidate == 9);
      press(up, 50);
      press(Ok, 50);
      CHECK(reboot.current().stats().total == 10);
      press(Ok, 700);
      CHECK(ui.page() == Review);
      press(down, 700);
      CHECK(ui.page() == Score && reboot.current().size() == 0);
      press(up, 700);
      CHECK(ui.page() == Options);
      press(up, 700);
      CHECK(ui.page() == Score);
      CHECK(reboot.finish(false, true));
    }
    CHECK(t.orientation(false));
    send({Up, Ok, Down, Down, Down});
    mem.full = true;
    m.physicalInput(Ok);
    CHECK(!t.data().inverted && !m.warning.empty());
    mem.full = false;
    m.physicalInput(Ok);
    CHECK(t.data().inverted && m.index() == 3);
    m.physicalInput(Up);
    CHECK(m.index() == 4);
    m.physicalInput(Undo);
    CHECK(m.page() == Home);
    namespace fs = std::filesystem;
    auto path = fs::temp_directory_path() /
                ("ap-direction-" + std::to_string(LocalClock{}.ms()) + ".ap1");
    {
      std::ofstream old(path, std::ios::binary);
      old << R"(APTRAIN2 255153829
2 1 100 ARCHERY 1
0 18 40 1 3 20
2 0 0 1 0 0 0 18 40 1 3 20
1 L
1 0 0 1 0 1 1 50 80 1 6 6
1 J
)";
    }
    FileStore file(path);
    Training old(file, c);
    CHECK(old.healthy && !old.data().inverted);
    CHECK(old.orientation(true));
    Training restored(file, c);
    CHECK(restored.healthy && restored.data().inverted &&
          restored.history().size() == 1 && restored.current().size() == 1);
    // Both old fixed modes are ignored, even when they conflict with rotation.
    {
      std::ofstream(path, std::ios::binary)
          << "APTRAIN3 1109545479\n0 1 100 ARCHERY 0 1 1\n0 18 40 1 3 20\n0 0 "
             "0 0 0 0 0 18 40 1 3 20\n0 \n";
      Training legacy(file, c);
      CHECK(legacy.healthy);
      Model ui(legacy, c);
      ui.physicalInput(Down);
      CHECK(ui.index() + 1 == int(ui.menu().rows.size()));
    }
    {
      std::ofstream(path, std::ios::binary)
          << "APTRAIN3 1425446537\n0 1 100 ARCHERY 0 0 2\n0 18 40 1 3 20\n0 0 "
             "0 0 0 0 0 18 40 1 3 20\n0 \n";
      Training legacy(file, c);
      CHECK(legacy.healthy);
      Model ui(legacy, c);
      ui.physicalInput(Up);
      CHECK(ui.index() + 1 == int(ui.menu().rows.size()));
    }
    fs::remove(path);
  } else if (name == "ArcheryTools") {
    CHECK(!tools::amo(0) && !tools::estimate(10000));
    CHECK(decimal(*tools::amo(667)) == "28.01");
    CHECK(decimal(*tools::estimate(1778)) == "28.00");
    CHECK(!tools::foc(0,1) && !tools::foc(750,750) && !tools::foc(750,0));
    CHECK(!tools::foc(750,751) && tools::foc(750,300) == -10);
    for (auto r : tools::references) {
      CHECK(r.compare(*tools::foc(100,50+r.low)) == 0);
      CHECK(r.compare(*tools::foc(100,50+r.high)) == 0);
      CHECK(r.compare(r.low-0.001) < 0 && r.compare(r.high+0.001) > 0);
    }
    send({Down,Down,Down,Ok,Ok});
    CHECK(m.page()==Calculator && decimal(*m.tool.result())=="28.01");
    send({Ok,Up,Back});
    CHECK(m.tool.mm[0]==667 && m.tool.digit==-1);
    send({Back,Down,Ok});
    CHECK(m.tool.result()==28);
    send({Back,Down,Ok,Up,Ok,Ok,Ok});
    CHECK(m.tool.reference==3 && m.tool.result()==12);
    send({Down,Down,Ok,Ok,Ok,Ok,Down});
    CHECK(m.tool.draft==464 && m.tool.digit==3);
    ResumeState state{};
    CHECK(state.suspend(m));
    Model restored(t,c);
    state.restore(restored);
    restored.input(Ok);
    CHECK(restored.tool.mm[3]==464 && restored.tool.digit==-1);
    CHECK(t.orientation(true));
    restored.physicalInput(Undo);
    CHECK(restored.page()==Tools && restored.index()==2);
    restored.physicalInput(Undo);
    CHECK(restored.page()==Home && restored.index()==3 && t.history().empty());
  } else if (name == "PowerSettings") {
    auto path=std::filesystem::path("test-power-v1.txt");
    PowerFile prefs(path);
    m.attach(prefs);
    send({Up,Ok,Up,Up,Ok});
    CHECK(m.page()==PowerMenu);
    send({Ok,Down,Ok,Down,Ok,Down,Ok});
    Model other(t,c);
    other.attach(prefs);
    auto cfg=other.power.config;
    CHECK(cfg.seconds(0)==0 && cfg.seconds(1)==120 && cfg.seconds(2)==600 && !cfg.alert);
    { std::ofstream file(path); file<<"invalid"; }
    other.attach(prefs);
    CHECK(other.power.config.code()==PowerConfig{}.code());
    std::filesystem::remove(path);
  } else if (name == "Preferences") {
    send({Up, Ok, Down, Ok, Ok, Down, Ok, Preview, Down, Ok});
    Training reboot(mem, c);
    CHECK(reboot.data().nickname == "AB" && reboot.data().brightness == 30);
    CHECK(!t.preferences("", 100) && !t.preferences("TOO-LONG-123456789", 40));
  } else if (name == "HistoryUI") {
    shoot(plan, 6, 9);
    shoot(plan, 3, 8);
    send({Down, Down, Ok, Ok, Ok, Down, Down, Ok, Ok, Down, Ok});
    CHECK(m.filtered && m.page() == Trend && m.index() == 1);
    send({Up, Ok});
    CHECK(m.page() == Detail && m.saved().size() == 6);
    send({Back, Back, Down, Down, Down, Ok, Down, Ok});
    CHECK(m.saved().tag == 1);
    send({Down, Ok, Down, Ok});
    CHECK(t.history().size() == 1 && m.page() == History);
  } else if (name == "Calendar") {
    CHECK(shiftDay(20240228, 1) == 20240229 &&
          shiftDay(20260301, -1) == 20260228 && !dateOK(20250229));
    shoot(plan, 1, 9, 20251228);
    shoot(plan, 2, 10, 20251229);
    shoot(plan, 3, 8, 20260104);
    shoot(plan, 4, 7, 20260105);
    CHECK(t.aggregate(Period::Week).count == 5 &&
          t.aggregate(Period::Month).count == 7);
  } else if (name == "Disk") {
    namespace fs = std::filesystem;
    auto path = fs::temp_directory_path() /
                ("ap-test-" + std::to_string(LocalClock{}.ms()) + ".ap1");
    FileStore file(path);
    Training a(file, c);
    CHECK(a.preferences("TEST", 60) && a.start(plan, 0) && a.record(0) &&
          a.record(11));
    {
      std::ofstream tmp(path.string() + ".tmp");
      tmp << "interrupted";
    }
    Training r(file, c);
    CHECK(r.healthy && r.data().nickname == "TEST" &&
          r.data().brightness == 60 && r.current().stats().total == 10 &&
          r.resume() && r.finish());
    Training h(file, c);
    CHECK(h.aggregate().count == 2 && h.erase(1));
    Training empty(file, c);
    CHECK(empty.history().empty() && empty.healthy);
    {
      std::ofstream out(path, std::ios::app);
      out << "bad";
    }
    Training corrupt(file, c);
    CHECK(!corrupt.healthy && !corrupt.start(plan, 0));
    fs::remove(path);
  } else
    CHECK(false);
}
int main(int argc, char **argv) {
  if (argc != 2)
    return 1;
  try {
    run(argv[1]);
    return 0;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
