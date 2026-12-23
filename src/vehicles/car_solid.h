// GRIDLOCK '02 - vehicles as things to bump into, stand on and shoot at
#pragma once
#include <cmath>

#include "core/math.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"

// ---- vehicles as things to bump into, stand on and shoot at -----------------
float bodyTop(int kind, float x);

inline bool carNear(const Vehicle &c, vec3 p, float r) {
  float R = c.s().half.x + r + .6f;
  vec3 d = c.p - p;
  return c.on && fabsf(d.x) < R && fabsf(d.z) < R && fabsf(d.y) < R + 1;
}

inline vec3 carVel(const Vehicle &c, vec3 at) { return c.v + cross(c.w, at - c.cg()); }
float carBall(const Vehicle &c, vec3 at, float r, vec3 &n);
float carRay(const Vehicle &c, vec3 o, vec3 d, float best);
float carsRay(vec3 o, vec3 d, float best, int *who = nullptr, int skip = -1);
float carsGround(vec3 p, float yMax, int *who, int skip = -1);
