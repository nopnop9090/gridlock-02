// GRIDLOCK '02 - names of the sounds, filters and noise
#include "audio/synth.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"

Svf &Svf::set(float f, float q, float sr) {
  float g = tanf(PI * std::min(f, sr * .45f) / sr);
  k = 1 / q;
  a1 = 1 / (1 + g * (g + k));
  a2 = g * a1;
  a3 = g * a2;
  return *this;
}

float Svf::bp(float x) {
  float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
  s1 = 2 * v1 - s1;
  s2 = 2 * v2 - s2;
  return v1 * k;
}

float Svf::hp(float x) {
  float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
  s1 = 2 * v1 - s1;
  s2 = 2 * v2 - s2;
  return x - k * v1 - v2;
}

float Hiss::operator()() {
  s ^= s << 13;
  s ^= s >> 17;
  s ^= s << 5;
  return (int32_t)s * 4.6566e-10f;
}
