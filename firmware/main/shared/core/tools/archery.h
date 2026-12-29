#pragma once
#include <optional>

namespace archery::tools {
constexpr bool valid(int mm) { return mm > 0 && mm <= 9999; }
constexpr std::optional<double> amo(int pivotMm) {
  if (!valid(pivotMm)) return {};
  return pivotMm / 25.4 + 1.75;
}
constexpr std::optional<double> estimate(int spanMm) {
  if (!valid(spanMm)) return {};
  return spanMm / 63.5;
}
constexpr std::optional<double> foc(int lengthMm, int balanceMm) {
  if (!valid(lengthMm) || !valid(balanceMm) || balanceMm >= lengthMm) return {};
  return (100.0 * balanceMm - 50.0 * lengthMm) / lengthMm;
}
struct Range {
  int low, high;
  constexpr int compare(double percent) const {
    return percent < low ? -1 : percent > high ? 1 : 0;
  }
};
// Easton tuning guide, p.32: aluminum, A/C/C, A/C/E, hunting.
inline constexpr Range references[] = {{7,9}, {9,11}, {11,16}, {10,15}};
} // namespace archery::tools
