#include "training_codec.h"
#include <cstdio>
#include "ui/model/resume.h"
using namespace passport;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x); return 1; } } while (false)
struct Memory : ITrainingStore {
  bool fail=false;
  std::vector<uint8_t> blob;
  bool load(Data &d) override { return blob.empty() || decode(blob.data(), blob.size(), d); }
  bool save(const Data &d) override {
    if(fail) return false;
    std::vector<uint8_t> bytes;
    if (!encode(d, bytes)) return false;
    blob.swap(bytes);
    return true;
  }
};
struct Timer : IClock {
  uint64_t ms() const override { return 0; }
  int today() const override { return 0; }
};
int main() {
  Memory store;
  Timer timer;
  Training a(store, timer);
  CHECK(a.orientation(true));
  CHECK(a.preferences("T-1", 70));
  Model m(a, timer);
  m.physicalInput(Ok);
  CHECK(m.page() == Pick && m.menu().rows.size() == 12);
  int index = m.index();
  m.physicalInput(Up);
  CHECK(m.index() == (index + 1) % 12);
  Buttons keys;
  keys.press(Down, 5);
  CHECK(keys.tick(654) == None);
  m.physicalInput(keys.tick(655));
  CHECK(m.page() == Home && keys.release(Down, 700) == None);
  Plan p;
  p.type = Bow::Traditional;
  CHECK(a.start(p, 0));
  CHECK(a.record(10) && a.record(9) && a.undo() && a.record(8));
  Power power;
  CHECK(power.target(29999,false)==Power::On);
  CHECK(power.target(30000,false)==Power::Dim);
  CHECK(power.target(60000,false)==Power::Dark);
  CHECK(power.target(300000,true)==Power::On);
  CHECK(power.target(300000,false)==Power::Sleep);
  power.stage=Power::Dark;
  CHECK(power.wake(300000) && !power.wake(300001));
  power.sample(20,3600,false,300001);
  CHECK(!power.low());
  power.sample(5,3500,false,300002);
  CHECK(power.low() && !power.critical);
  power.sample(4,3300,false,300003);
  CHECK(power.target(310002,false)==Power::On);
  CHECK(power.target(310003,false)==Power::Sleep);
  power.sample(-1,-1,false,310004);
  CHECK(!power.low() && !power.critical);
  power.sample(2,3300,true,310005);
  CHECK(!power.critical);
  power.config={2,3,3,false};
  CHECK(power.target(900000,false)==Power::On);
  CHECK(PowerConfig::decode(power.config.code()).code()==power.config.code());
  CHECK(PowerConfig::decode(0xffffffff).code()==PowerConfig{}.code());
  m.scoring();
  m.candidate=7;
  ResumeState resume{};
  store.fail=true;
  CHECK(!resume.suspend(m) && a.active() && m.power.stage==Power::On);
  store.fail=false;
  CHECK(resume.suspend(m) && !a.active());
  Training restored(store,timer);
  Model awake(restored,timer);
  resume.restore(awake);
  CHECK(awake.page()==Score && awake.candidate==7 && restored.active());
  CHECK(restored.current().size()==2 && restored.data().inverted);
  Training b(store, timer);
  CHECK(b.healthy && b.data().inverted && b.data().nickname == "T-1");
  CHECK(b.current().size() == 2 && b.current().plan.type == Bow::Traditional);
  CHECK(b.resume() && b.record(7) && b.seal() && b.finish());
  Training c(store, timer);
  CHECK(c.healthy && c.data().history.size() == 1 && c.current().id == 0);
  CHECK(c.data().history.front().arrows[1] == 8);
  Data d;
  d.sequence = 99;
  for (size_t i = 0; i < store.blob.size(); ++i)
    CHECK(!decode(store.blob.data(), i, d) && d.sequence == 99);
  auto bad = store.blob;
  bad[5] ^= 1;
  CHECK(!decode(bad.data(), bad.size(), d) && d.sequence == 99);
  d = c.data();
  d.history.resize(maxSessions + 1, d.history.front());
  CHECK(!store.save(d));
  d.history.resize(1);
  d.history.front().arrows.resize(maxArrows + 1);
  CHECK(!store.save(d));
  d.history.front().arrows.resize(maxArrows);
  d.history.resize(8, d.history.front());
  CHECK(!store.save(d));
  CHECK(store.load(d) && d.history.size() == 1);
  return 0;
}
