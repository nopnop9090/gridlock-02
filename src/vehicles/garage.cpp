// GRIDLOCK '02 - every vehicle there is
#include "vehicles/garage.h"

#include <algorithm>
#include <cmath>
#include <functional>

#include "core/math.h"
#include "core/random.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_art.h"

// Joints of a car's driver in the world, from the snapshot alone.
Skel driverSkel(const VehS &o) {
  Skel k = CarArt::sit(carArt.info[o.kind], VEH[o.kind].seat, o.steer * 3, false);
  vec3 push{0, 0, 0};
  if (o.dent >= 0) push = latticeAt(VEH[o.kind], gDents.d[o.dent].d, VEH[o.kind].seat);
  for (auto &j : k.j) j = o.p + qrot(o.q, j + push);
  return k;
}

void Garage::init() {
  gDents.init();
  for (int i = 0; i < VEH_MAX; i++) v[i].id = i;
  carArt.init();
}

int Garage::spawn(int kind, vec3 p, float yaw, VehMode m, vec3 col) {  // returns the index, or -1 when the pool is full
  for (int i = 0; i < VEH_MAX; i++)
    if (!v[i].on) {
      Vehicle n;
      n.on = true;
      n.id = i;
      n.kind = kind;
      n.gen = ++gens;
      n.p = p;
      n.q = qaxis({0, 1, 0}, -yaw);
      n.mode = m;
      n.col = col.x < 0 ? paintFor(kind) : col;
      n.engine = m != VM_PARKED;
      v[i] = n;
      return i;
    }
  return -1;
}

vec3 Garage::paintFor(int kind) {
  static const unsigned c[] = {0x23402f, 0xa9aeb2, 0x1b2436, 0xd8d6cc, 0x15161a, 0x7a1f24, 0x3c5a7a, 0x8a7a5a, 0x4a2a4a, 0x2a5a6a},
                        hot[] = {0xd8201a, 0xf2b01a, 0x1a4fd8, 0x101214, 0xf0f0ec, 0xf0641a, 0x1a9a4a};
  if (kind == VK_CAB) return rgb(0xf2b21a);
  if (kind == VK_POLICE || kind == VK_BUS) return rgb(0xeef0f2);
  if (kind == VK_LIMO) return rgb(0x0c0d10);
  if (kind == VK_SPORT || kind == VK_MUSCLE || kind >= VK_SPORTBIKE) return rgb(hot[r.i(7)]);
  return rgb(c[r.i(10)]);
}

int Garage::nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok) const {  // by the distance to the body box
  int b = -1;
  float bd = maxD;
  for (auto &c : v)
    if (c.on && (!ok || ok(c))) {
      vec3 l = c.local(p), h = c.s().half;
      float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
      if (d < bd) {
        bd = d;
        b = c.id;
      }
    }
  return b;
}
