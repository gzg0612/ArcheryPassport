#include "training.h"
namespace archery {
Stats Session::stats(int group) const {
  Stats s;
  int begin = group < 0 ? 0 : group * plan.per;
  for (int i = begin;
       i < (group < 0 ? size() : std::min(size(), begin + plan.per)); ++i)
    s.add(arrows[i]);
  return s;
}
static int monthDays(int y, int m) {
  static constexpr int days[] = {0,  31, 28, 31, 30, 31, 30,
                                 31, 31, 30, 31, 30, 31};
  return days[m] + (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}
bool dateOK(int date) {
  int y = date / 10000, m = date / 100 % 100, d = date % 100;
  return !date || (y >= 1900 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 &&
                   d <= monthDays(y, m));
}
int shiftDay(int date, int days) {
  if (!date || !dateOK(date))
    return 0;
  int y = date / 10000, m = date / 100 % 100, d = date % 100 + days;
  while (d < 1) {
    if (--m == 0) {
      --y;
      m = 12;
    }
    d += monthDays(y, m);
  }
  while (d > monthDays(y, m)) {
    d -= monthDays(y, m);
    if (++m > 12) {
      ++y;
      m = 1;
    }
  }
  int result = y * 10000 + m * 100 + d;
  return dateOK(result) ? result : date;
}
bool Training::commit(Data &next, bool active) {
  if (!healthy)
    return false;
  auto now = clock.ms();
  if (running && next.draft.id)
    next.draft.elapsed += now - since;
  if (!store.save(next))
    return false;
  state = std::move(next);
  since = now;
  running = active;
  return true;
}
bool Training::start(Plan p, int date) {
  if (current().id || !p.allowed() || !dateOK(date))
    return false;
  auto n = state;
  n.last = n.draft.plan = p;
  n.draft.id = ++n.sequence;
  n.draft.date = date;
  return commit(n, true);
}
bool Training::pause() {
  auto n = state;
  return running && commit(n, false);
}
bool Training::resume() {
  auto n = state;
  return !running && current().id && commit(n, true);
}
bool Training::record(int v) {
  auto &a = current();
  if (!running || a.full() || a.complete() || !valid(v, a.plan.x))
    return false;
  auto n = state;
  n.draft.arrows.push_back(static_cast<unsigned char>(v));
  ++n.draft.revision;
  return commit(n, true);
}
bool Training::undo() {
  if (!running || !current().pending())
    return false;
  auto n = state;
  n.draft.arrows.pop_back();
  ++n.draft.revision;
  return commit(n, true);
}
bool Training::correct(int index, int value, int expected) {
  auto &a = current();
  if (!running || index < 0 || index >= a.size() || !valid(value, a.plan.x))
    return false;
  if (a.revision != expected)
    return expected == a.revision - 1 && a.arrows[index] == value;
  auto n = state;
  n.draft.arrows[index] = static_cast<unsigned char>(value);
  ++n.draft.revision;
  return commit(n, true);
}
bool Training::seal() {
  if (!running || !current().full())
    return false;
  if (current().complete())
    return finish();
  auto n = state;
  n.draft.sealed = n.draft.size();
  return commit(n, true);
}
bool Training::finish(bool drop, bool discard) {
  if (!running)
    return false;
  auto n = state;
  auto &a = n.draft;
  if (drop && !a.full())
    a.arrows.resize(a.sealed);
  if (!discard && a.size()) {
    a.elapsed += clock.ms() - since;
    a.sealed = a.size();
    n.history.push_back(std::move(a));
  }
  a = {};
  return commit(n, false);
}
bool Training::preferences(std::string name, int brightness) {
  if (name.empty() || name.size() > 12 ||
      name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-") !=
          std::string::npos ||
      brightness < 30 || brightness > 100)
    return false;
  auto n = state;
  n.nickname = std::move(name);
  n.brightness = brightness;
  return commit(n, running);
}
bool Training::orientation(bool inverted) {
  auto next = state;
  next.inverted = inverted;
  return commit(next, running);
}
bool Training::toggleFast() {
  auto n = state;
  n.fast = !n.fast;
  return commit(n, running);
}
bool Training::erase(int id) {
  auto n = state;
  if (!id) {
    n.history.clear();
    n.draft = {};
    n.last = {};
    return commit(n, false);
  }
  auto &h = n.history;
  auto it =
      std::find_if(h.begin(), h.end(), [=](auto &a) { return a.id == id; });
  if (it == h.end())
    return false;
  h.erase(it);
  return commit(n, running);
}
bool Training::annotate(int id, int date, int tag) {
  if (!dateOK(date) || tag < 0 || tag > 3)
    return false;
  auto n = state;
  for (auto &a : n.history)
    if (a.id == id) {
      a.date = date;
      a.tag = tag;
      return commit(n, running);
    }
  return false;
}
std::vector<const Session *> Training::history(const Plan *p) const {
  std::vector<const Session *> v;
  for (auto &a : state.history)
    if (!p || a.plan.matches(*p))
      v.push_back(&a);
  std::sort(v.begin(), v.end(), [](auto a, auto b) {
    return std::tie(a->date, a->id) > std::tie(b->date, b->id);
  });
  return v;
}
std::vector<const Session *> Training::trend(const Plan &p) const {
  auto v = history(&p);
  if (v.size() > 10)
    v.resize(10);
  std::reverse(v.begin(), v.end());
  return v;
}
int Training::best(const Plan &p) const {
  int bestScore = -1;
  for (auto a : history(&p))
    if (a->complete() && a->plan.per == p.per && a->plan.ends == p.ends)
      bestScore = std::max(bestScore, a->stats().total);
  return bestScore;
}
Stats Training::aggregate(Period period, const Plan *p) const {
  Stats result;
  int today = clock.today(), m = today / 100 % 100, y = today / 10000;
  // Gregorian weekday, Monday = 0
  static constexpr int offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (period != Period::All && (!today || !dateOK(today)))
    return result;
  if (m < 3)
    --y;
  int monday = today && dateOK(today)
                   ? shiftDay(today, -((y + y / 4 - y / 100 + y / 400 +
                                        offsets[m - 1] + today % 100 + 6) %
                                       7))
                   : 0;
  for (auto a : history(p)) {
    if (period == Period::Week &&
        (a->date < monday || a->date > shiftDay(monday, 6)))
      continue;
    if (period == Period::Month && a->date / 100 != today / 100)
      continue;
    for (auto v : a->arrows)
      result.add(v);
  }
  return result;
}
} // namespace archery
