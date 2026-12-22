// GRIDLOCK '02 - two wheels: in the air, on pegs, along walls, on its own
#pragma once
#include <cstring>

#include "core/math.h"
#include "core/keys.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "physics/bike.h"

// motorcycles and bicycles, in the bikes module
inline void bikeStep(Vehicle &c, float dt) {
  BikeSim(c, gBikes[c.id], dt).run();
  if (gBikeIn.id == c.id) memset(gBikeIn.in.hit, 0, sizeof gBikeIn.in.hit);
}

int bikeFlags(const Vehicle &c);
void bikeWrite(const Vehicle &c, VehS &o);
VehS bikeSnap(const Vehicle &c);

inline vec3 bikePos(const Vehicle &c) {
  const Bike &b = gBikes[c.id];
  return b.gen == c.gen && b.mode == BM_AIR ? c.cg() - vec3{0, c.s().cgY, 0} : c.p;
}  // and where: the wheels swing round the middle in a flip

inline float bikeHeading(const Vehicle &c) {
  return gBikes[c.id].gen == c.gen ? gBikes[c.id].cam : c.yaw();
}  // where a camera should look: steady through spins and flips
