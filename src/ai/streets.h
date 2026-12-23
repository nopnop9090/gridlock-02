// GRIDLOCK '02 - the road network as a driver sees it
// Anyone chasing, fleeing or racing in a VM_SIM vehicle has a Pilot, which
// works the same pedals as the player. Ordinary traffic runs on rails.
#pragma once
#include <vector>

#include "core/math.h"
#include "world/world.h"

// Is every tile under a point built, so that a wheel finds the road there? Beyond the loaded city there are no decks, kerbs or walls.
inline bool tileReady(vec3 p) {
  for (auto &t : W.tile)
    if (t->kind != TK_WATER && t->state != Tile::LIVE && p.x >= t->x0 && p.x <= t->x1 && p.z >= t->z0 && p.z <= t->z1) return false;
  return true;
}

bool unseen(vec3 p, float near = 45);

// The road network for people who ignore one-way signs: every stretch can be driven both ways. A leg is 2 * road + direction, 0 along the points of the road
// and 1 against them.
struct Streets {
  struct Way {
    std::vector<vec3> p;
    std::vector<float> d;
    float hw, spd, len;
    int n0, n1;
    bool law[2], split;
  };
  std::vector<Way> way;
  std::vector<std::vector<int>> out;
  std::vector<float> best;
  std::vector<int> from;  // law: which directions are legal; split: a median runs down the middle
  void init();
  vec3 at(int leg, float s, vec3 *dir = nullptr) const;
  int end(int leg) const { return leg & 1 ? way[leg >> 1].n0 : way[leg >> 1].n1; }
  int nearest(vec3 p, float &s) const;
  bool find(vec3 a, vec3 head, vec3 b, std::vector<int> &leg, float &s0, float &s1, float turn = 4.5f);
  int tail = 0;
};

inline Streets streets;
