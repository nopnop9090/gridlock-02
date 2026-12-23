// GRIDLOCK '02 - the way to the living: distances over a square of the city around the player, kept up to date a little in every tick
#pragma once

#include <cstdint>
#include <vector>

#include "../core/math.h"

// Cells of one metre. The ground (height, or a wall) is remembered as the square moves along with the player and looked at anew from time to time; from it a
// flood runs outwards from the player, a few cells a tick, into a second set of distances, and the two change places when it is done.
struct ZomNav {
  inline static const int N = 112;  // cells on a side
  static constexpr float FAR = 1e9f;
  struct Cell {
    int x = 1 << 30, z = 0;  // which one, in whole metres; the square wraps around
    float y = 0;             // the floor, or the top of what stands there
    uint8_t wall = 1, car = 0;
  };
  struct Field {
    int x0 = 1 << 30, z0 = 0;
    std::vector<float> d;
    vec3 goal;
    bool ok = false;
  };
  std::vector<Cell> cell;
  Field f[2];
  int shown = 0, scan = 0, fresh = 0;
  std::vector<std::vector<int>> bin;  // cells waiting, by distance in quarters of a metre
  int at = 0;
  size_t inBin = 0;
  bool busy = false;
  float ref = 0;  // about how high the player stands

  void reset();
  void step(vec3 goal, float dt);
  // Which way from p: a direction on the map, or {0,0,0} when the flood never came here. d: metres to go. up: how much higher the next step is.
  vec3 way(vec3 p, float &d, float &up) const;
  bool open(vec3 p) const;  // can somebody stand here, as far as is known

 private:
  void look(int x, int z);
  void begin(vec3 goal);
  void flood(int n);
};
inline ZomNav zomNav;
