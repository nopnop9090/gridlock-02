// GRIDLOCK '02 - bending metal
#pragma once
#include <cstdint>

#include "core/math.h"
#include "vehicles/vehicle.h"
#include "physics/hulls.h"

// ---- bending ----------------------------------------------------------------
float nodeNoise(uint32_t gen, int n, int ch);

inline vec3 clampNode(const Hull &h, int n, vec3 d) {
  return {clampf(d.x, h.lo[n].x, h.hi[n].x), clampf(d.y, h.lo[n].y, h.hi[n].y), clampf(d.z, h.lo[n].z, h.hi[n].z)};
}

float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full);
void bendStep(Vehicle &c, vec3 kick, float dt);
