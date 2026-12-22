// GRIDLOCK '02 - what can be bumped into, stood on and ground along
// The city is cut into tiles. Worker threads build a tile's mesh, solids,
// grindable edges and props with a Kit; the World keeps the tiles around
// the player loaded and answers every question about the ground and walls.
#pragma once
#include <cmath>
#include <vector>

#include "core/math.h"

enum Surf { SF_ASPHALT, SF_CONCRETE, SF_WOOD, SF_METAL, SF_BRICK, SF_GRASS, SF_DIRT, SF_WATER };
enum SolidType { SOL_BOX, SOL_WEDGE, SOL_QUARTER, SOL_CYL, SOL_POLY };

struct Solid {
  SolidType t;
  float cx, cz, hx, hz, cs, sn, y0, ya, yb, R;
  int surf;
  bool thin;
  int prop = -1, np = 0;
  vec2 pt[6];  // wedge/quarter rise along local +x from ya to yb. poly: convex outline pt[0..np) around (cx, cz), wound so the inside is on the left of each
               // edge in (x, z). prop: index into World::prop, or -1
  float edge(float u, float v,
             vec2 *n = nullptr) const;
  bool local(float x, float z, float &u, float &v, float pad = 0) const;
  float top(float u, float *slope = nullptr) const;
  vec2 reach() const {
    return t == SOL_CYL ? vec2{hx, hx} : t == SOL_POLY ? vec2{hx, hz} : vec2{fabsf(cs) * hx + fabsf(sn) * hz, fabsf(sn) * hx + fabsf(cs) * hz};
  }  // half extents on the map
  bool push(float x, float z, float r, vec2 &w) const;
  float hit(vec3 o, vec3 d, float best) const;
};

struct Rail {
  std::vector<vec3> p;
  std::vector<float> d;
  bool closed = false;
  int surf = SF_METAL;
  const char *name = nullptr;
  float total = 0;
  int side = 0;
  float in = .3f;  // side: which side (+1 right of p0->p1) has a top surface; in: how far onto it the edge still catches a board
  void finish();
  vec3 at(float s, vec3 *dir = nullptr) const;
};

struct Ground {
  float y;
  vec3 n;
  int surf;
  int id;
};  // id: solid index, or -1 for the land itself

struct Emitter {
  int kind;
  vec3 p;
};  // 0 hydrant, 1 fountain, 2 steam, 3 food cart smoke, 4 plain fountain plume, 5 lantern, 6 street lamp bulb

struct Shop {
  const char *name, *sub;
  unsigned bg, fg, trim;
  const char *font;
  int awning;
  const char *neon;
  unsigned neonCol;
};
