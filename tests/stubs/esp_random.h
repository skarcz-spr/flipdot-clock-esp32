#pragma once
#include <cstdint>
#include <random>
inline uint32_t esp_random() {
  static std::mt19937 g(7);
  return g();
}
