#include "platform/host/store.h"
#include <iomanip>
#include <iostream>
using namespace archery;
int main() {
  LocalClock clock;
  FileStore store("demo.ap1");
  {
    Training t(store, clock);
    if (t.current().id ||
        !t.start({Bow::Compound, 50, 80, true, 6, 6}, clock.today()))
      return 1;
    for (int v : {11, 10, 10, 9, 9, 8})
      if (!t.record(v))
        return 2;
    if (!t.seal())
      return 3;
  }
  Training resumed(store, clock);
  if (!resumed.resume())
    return 4;
  for (int v : {9, 9, 0})
    if (!resumed.record(v))
      return 5;
  if (!resumed.finish())
    return 6;
  auto s = resumed.aggregate();
  std::cout << resumed.history().size() << " sessions, " << s.count
            << " arrows, " << s.total << " points, mean " << std::fixed
            << std::setprecision(2) << *s.mean() << "\n";
}
