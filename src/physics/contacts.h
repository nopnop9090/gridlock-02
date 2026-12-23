// GRIDLOCK '02 - finding contacts
#pragma once
#include <vector>

#include "core/math.h"
#include "world/solids.h"
#include "physics/hulls.h"

struct Contacts {
  std::vector<Hit> hit;
  std::vector<int> near;
  static bool holds(const Solid &s, vec3 p) {
    float u, v;
    return p.y > s.y0 && s.local(p.x, p.z, u, v) && p.y < s.top(u);
  }
  bool wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const;
  void add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb, float grip, int sol = -1, float wide = 1);
  void world(Shell &s);
  void pair(Shell &a, Shell &b);
  bool knock(Shell &s, int id, int from);  // street furniture: true when it gave way
};
