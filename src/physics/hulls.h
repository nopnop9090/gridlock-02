// GRIDLOCK '02 - shells and hulls of vehicles
// Rigid bodies on four sprung wheels, wrapped in a lattice of nodes that
// bends. A contact is a point with a depth: while the metal can still give
// it only resists with the force the sheet yields at and the lattice takes
// the depth; once it has folded up the contact turns hard. That is what
// makes a crash take time and stop a car over half a metre of crumple.
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"

inline const float CAR_G = 11.5f;  // a little more than real, so that cars feel planted and fall quickly

// How each car drives, on top of its VehSpec.
struct Feel {
  float front, rear, lean, turn, hand, spin;
  int gears;
  float red, pull;
};  // tyre grip front and rear, share of cornering force that rolls the body, steering quickness, handbrake turn, wheelspin the engine may cause, gears, red
    // line, extra pull for the heavy ones

extern const Feel FEEL[VK_SPORTBIKE];

// What a kind of vehicle is like from outside: where its skin is, how far each node may move and what it takes to bend it.
struct Hull {
  vec3 rest[LN], shape[LN], lo[LN], hi[LN], invI;
  float give[LN], top[LX], tuck, yield, R, low;
  int skin[LN],
      n = 0;  // rest: lattice nodes, shape: the same nodes pulled in to the real outline (bonnet, roof, sloping glass). lo, hi: limits of displacement
  void make(int kind);
};

struct Hulls {
  Hull h[VK_N];
  Hulls() {
    for (int k = 0; k < VK_N; k++) h[k].make(k);
  }
  const Hull &operator[](int k) const { return h[k]; }
};

inline const Hulls gHull;

// The links of the lattice: along each axis and across every face of its cells.
struct Links {
  struct L {
    uint8_t a, b;
    float k;
  };
  std::vector<L> l;
  Links();
};

inline const Links gLinks;

// A vehicle as the collision code sees it during one tick: axes, mass and its skin in the world, bent as it is now.
struct Shell {
  Vehicle *c = nullptr;
  const Hull *h = nullptr;
  vec3 X, Y, Z, O, G, lo, hi, P[LN], i0, i1, i2, v0;
  float im = 0, work = 0, bang = 0, slide = 0;
  vec3 at, away, l0, l1, slideP, slideV, move;
  int foe = -1;
  bool deep = false;  // work: energy lost to metal per kilogram; bang: hardest closing speed this tick, at: where, away: which way is out of the other body
                      // there, l0, l1: corners of the touching part, body frame, foe: against which vehicle
  void pose(Vehicle &v);
  void fix() {
    im = 0;
    i0 = i1 = i2 = {0, 0, 0};
  }  // stands like a rock
  void set(Vehicle &v);
  vec3 world(vec3 l) const { return O + X * l.x + Y * l.y + Z * l.z; }
  vec3 turnIn(vec3 a) const { return {dot(a, X), dot(a, Y), dot(a, Z)}; }
  vec3 local(vec3 p) const { return turnIn(p - O); }
  float roof(float x) const;
  vec3 vel(vec3 p) const { return c->v + cross(c->w, p - G); }
  vec3 spin(vec3 t) const { return {dot(i0, t), dot(i1, t), dot(i2, t)}; }
  void push(vec3 p, vec3 J) {
    c->v += J * im;
    c->w += spin(cross(p - G, J));
  }  // an impulse at a point
  float easy(vec3 p, vec3 n) const {
    vec3 r = cross(p - G, n);
    return im + dot(r, spin(r));
  }  // how easily that point moves along n, 1/kg
  bool inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth, bool sides = false, float over = 0, float under = 0) const;
};

// One contact. n points towards a. b is null when a touches the world.
struct Hit {
  Shell *a, *b;
  vec3 p, n;
  float depth;
  int na = -1, nb = -1, sol = -1;
  float grip = .25f, wide = 1;
  bool soft = false;
  float cap = 1e18f, e = 0, mn = 0, mt = 0, jn = 0, jt = 0, v0 = 0, vt = 0, left = 0, part = 1, mid = 0;
  bool level = false;
  vec3 t, an, bn, at, bt, ian, ibn, iat, ibt;
};  // na, nb: the lattice node that touches, -1 when the point lies between nodes; wide: how many nodes' worth of metal resists; left: depth the metal could
    // not take; part: a's share of the crumple; level: two upright cars push each other, mid: half way up the height they share
