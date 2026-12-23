// GRIDLOCK '02 - dice
#pragma once
#include <cmath>
#include <cstdint>
#include <string>

#include "core/math.h"

struct Rng {  // xorshift, deterministic per seed
  uint32_t s;
  explicit Rng(uint32_t seed = 1);
  uint32_t next();
  float f() { return (next() & 0xFFFFFF) / 16777216.f; }
  float r(float a, float b) { return a + (b - a) * f(); }
  int i(int n) { return (int)(next() % (uint32_t)n); }
  bool chance(float p) { return f() < p; }
  vec3 dir() {
    float z = r(-1, 1), a = r(0, TAU), q = sqrtf(1 - z * z);
    return {q * cosf(a), z, q * sinf(a)};
  }
};

inline Rng gRng(77);

std::string fmt(const char *f, ...);

inline std::string commas(long v) {
  std::string s = std::to_string(v < 0 ? -v : v);
  for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ",");
  return v < 0 ? "-" + s : s;
}
