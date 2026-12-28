#pragma once
#include "core/scoring/score.h"
#include "ports/platform.h"
#include <string>
#include <tuple>
#include <utility>
#include <vector>
namespace archery {
enum class Bow {
  Recurve = 0,
  Compound = 1,
  Traditional = 2,
  Barebow = 3,
  American = 4,
  Count
};
struct Plan {
  Bow type = Bow::Recurve;
  int distance = 18, face = 40;
  bool x = true;
  int per = 3, ends = 20;
  int target() const { return per * ends; }
  bool allowed() const {
    return distance >= 1 && distance <= 100 && type >= Bow::Recurve &&
           type < Bow::Count && (type == Bow::Compound || distance != 50) &&
           face >= 1 && face <= 200 && per >= 1 && per <= 6 && ends >= 0 &&
           ends <= 100 && (ends || per == 6);
  }
  bool matches(const Plan &p) const {
    return std::tie(type, distance, face, x) ==
           std::tie(p.type, p.distance, p.face, p.x);
  }
  void preset(int choice) {
    per = distance == 18 && choice != 2 ? 3 : 6;
    ends = choice == 2 ? 0 : (distance == 18 ? 20 : 12) / (choice + 1);
  }
};
struct Session {
  int id = 0, date = 0, tag = 0, revision = 0;
  uint64_t elapsed = 0;
  Plan plan;
  std::vector<unsigned char> arrows;
  int sealed = 0;
  int size() const { return int(arrows.size()); }
  int pending() const { return size() - sealed; }
  bool full() const { return pending() == plan.per; }
  bool complete() const { return size() > 0 && size() == plan.target(); }
  int groups() const { return (size() + plan.per - 1) / plan.per; }
  Stats stats(int group = -1) const;
};
struct Data {
  bool inverted = false;
  int sequence = 0;
  bool fast = true;
  int brightness = 100;
  std::string nickname = "ARCHERY";
  Plan last;
  Session draft;
  std::vector<Session> history;
};
struct ITrainingStore {
  virtual ~ITrainingStore() = default;
  virtual int remainingKB() const { return -1; }
  virtual bool load(Data &) = 0;
  virtual bool save(const Data &) = 0;
};
bool dateOK(int date);
int shiftDay(int date, int days);
enum class Period { All, Week, Month };
class Training {
  ITrainingStore &store;
  IClock &clock;
  Data state;
  bool running = false;
  uint64_t since = 0;
  bool commit(Data &, bool active);

public:
  bool healthy;
  Training(ITrainingStore &s, IClock &c)
      : store(s), clock(c), healthy(s.load(state)) {}
  const Data &data() const { return state; }
  const Session &current() const { return state.draft; }
  bool active() const { return running; }
  bool start(Plan, int date);
  bool pause();
  bool resume();
  bool record(int);
  bool undo();
  bool correct(int index, int value, int expectedRevision);
  bool seal();
  bool finish(bool dropTail = false, bool discard = false);
  bool erase(int id);
  bool annotate(int id, int date, int tag);
  bool orientation(bool inverted);
  bool toggleFast();
  int remainingKB() const { return store.remainingKB(); }
  bool preferences(std::string nickname, int brightness);
  std::vector<const Session *> history(const Plan *filter = nullptr) const;
  std::vector<const Session *> trend(const Plan &) const;
  int best(const Plan &) const;
  Stats aggregate(Period period = Period::All,
                  const Plan *filter = nullptr) const;
};
} // namespace archery
