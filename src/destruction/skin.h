// GRIDLOCK '02 - what the surface of the city is made of, for those who hit it
// The solids of the World are rough boxes; the picture is a baked mesh that is thrown away once the graphics card has it. A Skin keeps the triangles near the
// ground of one tile with their material, so that a bullet knows whether it met brick, a shop window or the glass between two bars.
#pragma once
#include <cstdint>
#include <vector>

#include "../core/math.h"
#include "../render/mesh.h"

inline float sqlen(vec3 a) { return dot(a, a); }

struct Pane {  // one sheet of glass. o: middle; t: along; half sizes along t and up
  vec3 o, n, t;
  float hw = 0, hh = 0;
  int mat = 0;
};

struct SkinHit {
  float t = 1e9f;
  vec3 p, n;       // n points back to where the ray came from
  int mat = -1;    // a Mat
  float par = 0;   // its parameter
  vec3 col;        // linear-ish 0..1 as in the mesh
  bool glass = false;
  Pane pane;       // valid with glass
};

struct Skin {
  struct Tri {
    vec3 a, e, f;
    vec2 u, ue, uf;
    uint8_t c[3], mat, par;
  };
  std::vector<Tri> tri;
  std::vector<uint32_t> at, ix;  // cells of 4 m: at[c]..at[c + 1] in ix
  float x0 = 0, z0 = 0;
  int nx = 0, nz = 0;
  void build(const Mesh &solid, const Mesh &glass, float x0, float z0, float x1, float z1);  // on any thread
  bool ray(vec3 o, vec3 d, float range, SkinHit &h) const;                                    // improves h; true if it did
  void panes(vec3 p, float r, std::vector<Pane> &out) const;                                 // all glass within r
  static bool one(const Tri &q, vec3 o, vec3 d, SkinHit &h);
  static void add(std::vector<Tri> &to, const Mesh &m, float small);
};
bool glassAt(const Skin::Tri &q, float s, float t, vec3 n, Pane &out);  // is the triangle glass at a + e s + f t, and which pane is it
