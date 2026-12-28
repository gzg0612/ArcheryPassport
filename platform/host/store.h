#pragma once
#include "core/training/training.h"
#include <filesystem>
#include "ui/model/power.h"
namespace archery {
struct PowerFile : PowerStore {
  std::filesystem::path path;
  explicit PowerFile(std::filesystem::path p) : path(std::move(p)) {}
  uint32_t readPower() override;
  bool writePower(uint32_t) override;
};
struct LocalClock : IClock {
  uint64_t ms() const override;
  int today() const override;
};
struct FileStore : ITrainingStore {
  std::filesystem::path path;
  explicit FileStore(std::filesystem::path file) : path(std::move(file)) {}
  int remainingKB() const override;
  bool load(Data &) override;
  bool save(const Data &) override;
};
} // namespace archery
