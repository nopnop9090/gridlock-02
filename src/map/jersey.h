// GRIDLOCK '02 - the lie of the land in New Jersey
#pragma once
#include <vector>

#include "core/math.h"
#include "map/layout.h"

const Course &njCourse();

inline const std::vector<vec3> NJ_TRACK = [] {
  std::vector<vec3> o;
  for (vec2 g : njCourse().gate) {
    float y = 0, d = 1e9f;
    for (auto &q : njCourse().p) {
      float e = len(vec2{q.x, q.z} - g);
      if (e < d) {
        d = e;
        y = q.y;
      }
    }
    o.push_back({g.x, PIT_Y + .1f + y, g.y});
  }
  return o;
}();  // gates of the motocross course, in order, start line first; it is a closed lap

// Jersey land that is not simply flat, on two grids: the cliff strip every 2 m and the quarry every metre. Meshes use the same points and diagonals, so wheels
// meet what the eye sees.
struct NjLand {
  static constexpr float CX0 = -1386, CZ0 = -1500;
  inline static const int CX = 41, CZ = 1351, PX = 233, PZ = 309;
  std::vector<float> cliff, pit, rut;  // rut: distance from the middle of the dirt track
  static float tri(const std::vector<float> &g, int nx, int nz, float u, float v);
  float cliffY(float x, float z) const { return tri(cliff, CX, CZ, (x - CX0) * .5f, (z - CZ0) * .5f); }
  float pitY(float x, float z) const { return tri(pit, PX, PZ, x - PIT_X0, z - PIT_Z0); }
  static float talus(float x, float z);
  NjLand();
};

inline const NjLand &njLand() {
  static const NjLand l;
  return l;
}

float njY(float x, float z);
float parkHill(float x, float z);

// Height of the land itself (no kerbs, decks or buildings).
inline float terrainY(float x, float z) {
  if (x >= SHORE_W && x <= SHORE_E) return inPark(x, z) ? parkHill(x, z) : 0;
  return x > SHORE_E ? RIVERBED : njY(x, z);
}

inline bool terrainFlat(float x, float z) { return x >= SHORE_W && x <= SHORE_E ? !inPark(x, z) : x < NjLand::CX0 && !inPit(x, z); }

inline vec3 terrainN(float x, float z) {
  if (terrainFlat(x, z)) return {0, 1, 0};
  const float e = .4f;
  return norm(vec3{terrainY(x - e, z) - terrainY(x + e, z), 2 * e, terrainY(x, z - e) - terrainY(x, z + e)});
}

inline float waterY(float x, float z) {
  return inRiver(x) ? WATER_Y : len(vec2{x, z} - POND) < POND_R + 6 && inPark(x, z) ? POND_Y : -1e9f;
}  // surface height, or far below when there is none
