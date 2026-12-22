// GRIDLOCK '02 - columns of light and painted signs
// Pick-ups, lost tapes, stunt jumps, the spray shops, the surplus stall
// and the safehouse, and the light that marks a spot in the street.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "render/view.h"
#include "world/solids.h"
#include "world/world.h"
#include "render/fx.h"

struct Keys {
  bool act = false, retry = false, ok = false;
};  // E, T and Return, pressed since the last tick

inline Keys gKeys;
inline float len2(vec3 a) { return dot(a, a); }

inline mat4 mScale(float k) {
  mat4 m;
  m.m[0] = m.m[5] = m.m[10] = k;
  return m;
}

inline bool near2(vec3 a, vec3 b, float r, float h = 3) { return len2(flat(a - b)) < r * r && fabsf(a.y - b.y) < h; }

inline vec3 onLand(vec3 p) {
  p.y = W.ground(p.x, p.z, p.y + .02f).y;
  return p;
}  // p.y comes in as the highest ground to stand on

struct Beacon {
  vec3 p;
  float r;
  vec3 col;
  bool arrow;
};

struct Beacons {
  static constexpr float TAG = 777;
  std::vector<Beacon> list;
  void add(vec3 p, float r, unsigned col, bool arrow = true) { list.push_back({p, r, rgb(col), arrow}); }  // emptied before every tick
  // The light itself is additive, so it goes through the particles: put in for one frame, taken out at the start of the next.
  void clear() const {
    auto &ps = fx.ps;
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Particle &p) { return p.rot == TAG; }), ps.end());
  }
  void draw(MB &b, const View &v, float t) const;
};

// ---- a column of light over a ring on the ground, and an arrow that can be seen from far away ----
inline Beacons beacons;

// ---- painted signs of our own -----------------------------------------------
inline vec4 tSpraySign, tSurplus, tTapeLabel, tWanted, tLottSign, tMotors;
void paintPlaces();
