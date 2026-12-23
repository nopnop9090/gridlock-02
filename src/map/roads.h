// GRIDLOCK '02 - roads, lanes, crossings and signals
#pragma once
#include <cmath>
#include <vector>

#include "core/math.h"
#include "map/layout.h"
#include "map/blocks.h"

// ---- roads, lanes and signals -----------------------------------------------
enum RoadKind { RK_AVENUE, RK_STREET, RK_BROADWAY, RK_BRIDGE, RK_JERSEY };

struct Road {
  const char *name;
  RoadKind kind;
  std::vector<vec3> p;
  float hw;
  std::vector<float> fwd, back;
  float spd;
  int n0, n1;
};  // one stretch between two junctions. fwd/back: lane offsets from the centre line, measured to the right of each lane's own heading, inner lane first

struct Lane {
  std::vector<vec3> p;
  std::vector<float> d;
  float len = 0, spd = 12;
  int road = -1, idx = 0, n0 = -1, n1 = -1, phase = 0, left = -1, right = -1, turn = 0;
  bool link = false;
  std::vector<int> next;
};  // link: a path across a junction. turn: -1 left, 0 straight, 1 right, 2 U

struct Junction {
  vec3 p;
  float rx = 8, rz = 6, off = 0;
  bool signal = false;
  std::vector<int> in, out;
};

enum Signal { SG_GREEN, SG_YELLOW, SG_RED };

struct RoadMap {
  std::vector<Junction> node;
  std::vector<Road> road;
  std::vector<Lane> lane;
  std::vector<Block> block;
  int grid[AV_N][ST_HI + 1], join = -1;  // join: where the ramps meet the bridge
  std::vector<std::vector<int>> bin;
  static constexpr float BIN = 48;
  inline static const int BX = 82, BZ = 54;  // lanes hashed by where they pass

  static void seal(Lane &l);
  vec3 at(int id, float s, vec3 *dir = nullptr) const;
  static int binOf(float x, float z) {
    int a = (int)floorf((x - MAP_X0) / BIN), b = (int)floorf((z - MAP_Z0) / BIN);
    return a < 0 || b < 0 || a >= BX || b >= BZ ? -1 : b * BX + a;
  }
  int nearest(vec3 p, float *s = nullptr, vec3 dir = {0, 0, 0}, bool links = false, float maxD = 30) const;
  void around(vec3 p, float r, std::vector<int> &out, bool links = false) const;

  // ---- signals: a 44 s cycle, avenues first, set off along each avenue the way it runs, so a platoon can ride the greens ----
  static constexpr float CYCLE = 44, G_AV = 22, G_ST = 14, YEL = 3, ALLRED = 1;
  Signal light(int nd, int phase, float t) const;
  // May people cross in front of traffic of this phase, and will they make it? (the other phase has the green)
  bool walk(int nd, int phase, float t, float need = 7) const {
    return light(nd, phase, t) == SG_RED && light(nd, 1 - phase, t) == SG_GREEN && light(nd, 1 - phase, t + need) != SG_RED;
  }

  int addNode(vec3 p, float rx, float rz, bool sig);
  void addRoad(const char *name, RoadKind k, std::vector<vec3> p, float hw, std::vector<float> fwd, std::vector<float> back, float spd, int a, int b);
  std::vector<vec3> route(vec3 a, vec3 b, vec3 heading = {0, 0, 0}) const;
  void link(int a, int b, int nd, int turn);
  void connect();
  void build();
  const Block *blockAt(float x, float z) const;
  // Street name under a point, for the HUD.
  const char *nameAt(vec3 p) const {
    int l = nearest(p, nullptr, {0, 0, 0}, false, 26);
    return l < 0 ? "" : road[lane[l].road].name;
  }
};

inline RoadMap gMap;
