#pragma once
#include <cstdint>
struct IClock {
  virtual ~IClock() = default;
  virtual uint64_t ms() const = 0;
  virtual int today() const = 0;
};
