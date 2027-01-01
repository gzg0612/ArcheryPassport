#pragma once
#include <fcntl.h>
#include <filesystem>
#include <sys/file.h>
#include <unistd.h>

// Keep the same inode across launches. Closing the descriptor releases the lock.
class TrainingLock {
  int fd = -1;

public:
  TrainingLock() = default;
  TrainingLock(const TrainingLock &) = delete;
  TrainingLock &operator=(const TrainingLock &) = delete;
  bool acquire(const std::filesystem::path &folder) {
    fd = open((folder / "training.lock").c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    return fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0;
  }
  ~TrainingLock() {
    if (fd >= 0)
      close(fd);
  }
};
