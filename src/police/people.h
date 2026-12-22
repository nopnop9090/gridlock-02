// GRIDLOCK '02 - police and gangsters on foot
#pragma once
#include <cmath>

#include "core/math.h"

// ---- police and gangsters: how they act (what they are is in police/police.h) ----
// in the police module: person number slot for drivers to watch out for; returns his radius, 0 when there is nobody
float pilotRisk(int slot, vec3 &p, vec3 &v);

inline vec3 slower(vec3 v, float most) {
  float l = len(v);
  return l > most ? v * (most / l) : v;
}

inline vec3 turned(vec3 d, float a) {
  float c = cosf(a), s = sinf(a);
  return {d.x * c - d.z * s, d.y, d.x * s + d.z * c};
}  // about the vertical, positive to the right
