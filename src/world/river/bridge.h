// GRIDLOCK '02 - the Hudson Bridge and its interchange
#pragma once
#include <vector>

#include "core/math.h"
#include "world/kit.h"

// ---- the river, the bridge and New Jersey -----------------------------------
// A line through the world with distances and sideways vectors; roads, railings and cables are swept along it.
struct Kit::Way {
  std::vector<vec3> p, s;
  std::vector<float> d;
  float len_ = 0;  // s: unit vector to the right of travel, stretched on the outside of bends so that offsets stay parallel
  explicit Way(std::vector<vec3> q);
  vec3 at(float q, vec3 *dir = nullptr) const;
  vec3 off(size_t i, float o, float y = 0) const { return p[i] + s[i] * o + vec3{0, y, 0}; }
  float dist(vec3 q, float *y = nullptr) const;
};
