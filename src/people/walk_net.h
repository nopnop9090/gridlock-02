// GRIDLOCK '02 - where people walk
#pragma once
#include <algorithm>
#include <deque>
#include <functional>
#include <vector>

#include "core/math.h"
#include "map/layout.h"
#include "map/blocks.h"

// ---- where people walk ------------------------------------------------------
// Straight stretches of pavement, crosswalks, park paths, the bridge's walkways and the plaza, joined at nodes. Every link exists twice, once for each
// direction. Built once from the map; what stands in the way is seen by the walkers themselves.
struct WalkNet {
  enum Kind { SIDE, CROSS, PATH, DRIVE, PLAZA, DECK, PIER, TOWN };  // DRIVE: the park loop, shared with joggers. DECK: the bridge
  struct Link {
    int a = 0, b = 0, rev = 0;
    vec3 p, d;
    float len = 0, lo = -1, hi = 1;
    int kind = SIDE, nd = -1, ph = 0;
  };  // lo..hi: room to either side, right positive. nd, ph: the signal and the traffic a crosswalk waits for, nd -1 without one
  struct Node {
    vec3 p;
    std::vector<int> out;
  };
  std::vector<Node> node;
  std::vector<Link> link;
  static constexpr float CELL = 40;
  inline static const int CX = 100, CZ = 66;
  std::vector<std::vector<int>> cell;
  struct Corner {
    int n;
    const Poly *pad;
    int id;
  };
  std::vector<Corner> corner;
  std::deque<Poly> own;

  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }  // right hand of a heading
  int add(vec3 p) {
    node.push_back({p, {}});
    return (int)node.size() - 1;
  }
  int join(int a, int b, int kind, float lo, float hi);
  int split(int i, vec3 q);
  int nearest(vec3 p, float maxD, int skip = 0) const;
  void tie(int n, float maxD, int kind, int skip);
  std::vector<int> strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed = false);
  void loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip = nullptr);
  static bool inside(const Poly &p, float x, float z);
  void crossings();
  static int cellOf(vec3 p) {
    int a = std::max(0, std::min(CX - 1, (int)((p.x - MAP_X0) / CELL))), b = std::max(0, std::min(CZ - 1, (int)((p.z - MAP_Z0) / CELL)));
    return b * CX + a;
  }
  void build();
  template <class F>
  void near(vec3 p, float r, F &&fn) const {
    int a0 = (int)((p.x - r - MAP_X0) / CELL), a1 = (int)((p.x + r - MAP_X0) / CELL), b0 = (int)((p.z - r - MAP_Z0) / CELL),
        b1 = (int)((p.z + r - MAP_Z0) / CELL);
    for (int b = std::max(0, b0); b <= std::min(CZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(CX - 1, a1); a++)
        for (int i : cell[b * CX + a]) fn(i);
  }
  int find(vec3 p, float r, float *s = nullptr) const;
};
