#pragma once
#include <algorithm>
#include <array>
#include <optional>
namespace archery {
constexpr int Miss = 0, X = 11;
inline bool valid(int v, bool x = true) {
  return v >= Miss && v <= (x ? X : 10);
}
struct Stats {
  int count = 0, total = 0, tens = 0, xs = 0;
  std::array<int, 12> hits{};
  bool add(int v, bool x = true) {
    if (!valid(v, x))
      return false;
    ++count;
    total += std::min(v, 10);
    tens += v >= 10;
    xs += v == X;
    ++hits[v];
    return true;
  }
  std::optional<double> mean() const {
    if (!count)
      return {};
    return double(total) / count;
  }
};
} // namespace archery
