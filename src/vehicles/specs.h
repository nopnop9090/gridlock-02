// GRIDLOCK '02 - kinds of vehicle and their figures
// Cars, trucks, motorcycles and bicycles share one description, one state
// and one pool. Bodies are soft: a lattice of nodes bends when they hit.
#pragma once

#include "core/math.h"

enum VehKind {
  VK_CAB,
  VK_SEDAN,
  VK_COMPACT,
  VK_SPORT,
  VK_MUSCLE,
  VK_SUV,
  VK_LIMO,
  VK_POLICE,
  VK_VAN,
  VK_TRUCK,
  VK_BUS,
  VK_SPORTBIKE,
  VK_CHOPPER,
  VK_SCOOTER,
  VK_BMX,
  VK_N
};

enum VehClass { VC_CAR, VC_MOTO, VC_BICYCLE };

struct VehSpec {
  const char *name;
  VehClass cls;
  vec3 half;
  float cy;                               // half: length, height, width halves of the body box; cy: height of its middle above the road
  float wheelR, wheelW, axF, axR, track;  // axle positions along x, half track
  float mass, power, vmax, grip, brake, steer, cgY,
      drive;  // kg, kW, m/s, tyre friction, brake g, max steer angle, centre of gravity, share of drive on the front axle
  int seats;
  vec3 seat, door;
  int value;  // seat: driver's hips; door: where a person stands to get in (left side is -z). value in dollars
};

extern const VehSpec VEH[VK_N];
