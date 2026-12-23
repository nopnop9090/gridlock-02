// GRIDLOCK '02 - traffic: how they drive
#pragma once
#include <algorithm>
#include <cmath>

#include "vehicles/specs.h"
#include "traffic/traffic.h"

// ---- how they drive ---------------------------------------------------------
inline float swing(const Traffic::Agent &a) {
  return 3 + 1.5f * (VEH[a.kind].axF - VEH[a.kind].axR);
}  // clear road needed in front to get round something

inline float follow(float gap, float vl, float v, float A, float T, float s0) {  // the braking half of the intelligent driver model
  if (gap < .05f) return -8;
  const float s = s0 + std::max(0.f, v * T + v * (v - vl) / (2 * sqrtf(A * 2.6f)));
  return std::max(-8.f, A * (1 - (s / gap) * (s / gap)));
}
