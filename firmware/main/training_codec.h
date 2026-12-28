#pragma once
#include "core/training/training.h"
#include <cstddef>
namespace passport {
using namespace archery;
// Leave NVS room for the next transaction and system keys on the 24 KiB partition.
constexpr size_t maxBytes = 4096;
constexpr int maxSessions = 32;
constexpr int maxArrows = 600;
bool encode(const Data& data, std::vector<uint8_t>& bytes);
bool decode(const uint8_t* bytes, size_t length, Data& data);
} // namespace passport
