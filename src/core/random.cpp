// GRIDLOCK '02 - dice
#include "core/random.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <string>

Rng::Rng(uint32_t seed) : s(seed * 2654435761u + 0x9E3779B9u) {
  if (!s) s = 1;
  next();
  next();
}

uint32_t Rng::next() {
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return s;
}

std::string fmt(const char *f, ...) {
  char b[512];
  va_list a;
  va_start(a, f);
  vsnprintf(b, sizeof b, f, a);
  va_end(a);
  return b;
}
