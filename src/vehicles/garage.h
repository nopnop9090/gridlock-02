// GRIDLOCK '02 - every vehicle there is
#pragma once
#include <cstdint>
#include <cstdio>
#include <functional>

#include "core/math.h"
#include "core/random.h"
#include "render/view.h"
#include "people/skeleton.h"
#include "vehicles/vehicle.h"

struct Snap;

Skel driverSkel(const VehS &o);

struct Garage {
  Vehicle v[VEH_MAX];
  Rng r{808};
  uint32_t gens = 0;
  void init();
  int spawn(int kind, vec3 p, float yaw, VehMode m = VM_PARKED, vec3 col = {-1, 0, 0});
  void remove(int i) {
    if (i >= 0) v[i].on = false;
  }
  vec3 paintFor(int kind);
  int nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok = nullptr) const;
  void step(float dt);
  void write(Snap &s) const;
  void solve(float dt);
  void people(float dt);
  void explode(int i, int by = -1);
  void hurt(int i, vec3 p, vec3 dir, float amount, int by = -1);
  void draw(const Snap &s, const View &v);  // in vehicles/car_draw.cpp
};

inline Garage cars;
