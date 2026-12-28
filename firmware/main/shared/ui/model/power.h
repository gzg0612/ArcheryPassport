#pragma once
#include <cstdint>
namespace archery {
struct PowerStore {
  virtual ~PowerStore() = default;
  virtual uint32_t readPower() = 0;
  virtual bool writePower(uint32_t) = 0;
};
struct PowerConfig {
  int dim = 1, off = 1, sleep = 1;
  bool alert = true;
  int seconds(int i) const {
    static constexpr int times[][4] = {{15,30,0,0},{30,60,120,0},{180,300,600,0}};
    return times[i][i == 0 ? dim : i == 1 ? off : sleep];
  }
  void cycle(int i) {
    if (!i) dim = (dim+1)%3;
    if (i==1) off = (off+1)%4;
    if (i==2) sleep = (sleep+1)%4;
    if (i==3) alert = !alert;
  }
  uint32_t code() const {
    return 0x41500100u | dim | (off<<2) | (sleep<<4) | (alert<<6);
  }
  static PowerConfig decode(uint32_t v) {
    if ((v & ~127u)!=0x41500100u || (v&3)==3) return {};
    return {int(v&3), int(v>>2&3), int(v>>4&3), bool(v&64)};
  }
};
struct Power {
  enum Stage { On, Dim, Dark, Sleep };
  Stage stage = On;
  PowerConfig config;
  int soc = -1, mv = -1;
  bool charging = false, critical = false;
  uint64_t last = 0, lowSince = 0;
  bool low() const { return !charging && soc>=0 && soc<20; }
  bool sample(int percent,int voltage,bool plugged,uint64_t now) {
    bool changed = soc!=percent || mv!=voltage || charging!=plugged;
    soc = percent>=0 && percent<=100 ? percent : -1;
    mv = voltage;
    charging = plugged;
    bool danger = low() && soc<5;
    if (danger && !critical) lowSince = now;
    critical = danger;
    return changed;
  }
  bool wake(uint64_t now) {
    bool consume = stage >= Dark;
    if (stage == Sleep) lowSince = now;
    stage = On;
    last = now;
    return consume;
  }
  Stage target(uint64_t now,bool busy) const {
    if (stage==Sleep) return Sleep;
    if (busy || now<last) return On;
    auto due = [&](int i){
      int s=config.seconds(i);
      return s && now-last>=uint64_t(s)*1000;
    };
    if (due(2) || (critical && now>=lowSince && now-lowSince>=10000)) return Sleep;
    if (due(1)) return Dark;
    return due(0) ? Dim : On;
  }
  int light(int normal) const { return stage==On ? normal : stage==Dim ? 20 : 0; }
};
} // namespace archery
