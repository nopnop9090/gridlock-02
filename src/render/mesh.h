// GRIDLOCK '02 - materials, vertices and the mesh builder
// One vertex format, one "uber" material shader with procedural surfaces.
// Frame: sun shadow cascades -> mirrored scene (puddles, water) -> HDR MSAA
// scene -> ambient occlusion, bloom, sun shafts -> grade (or VHS look).
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"

enum Mat : uint8_t {
  M_PLAIN,
  M_BRICK,
  M_ASPHALT,
  M_SIDEWALK,
  M_WINDOW,
  M_SHOPWIN,
  M_SIGN,
  M_METAL,
  M_WOOD,
  M_PLY,
  M_WATER,
  M_CLOTH,
  M_LEAF,
  M_FENCE,
  M_STONE,
  M_PAVER,
  M_GLOW,
  M_CARPAINT,
  M_SKIN,
  M_PAINT,
  M_ROOF,
  M_CORRUGATE,
  M_PANE,
  M_RUBBER,
  M_GRIP,
  M_GRASS,
  M_ROCK,
  M_RIVER,
  M_CURTAIN,
  M_FACADE,
  M_SCREEN  // see the renderer notes: M_FACADE and M_CURTAIN draw a whole wall of windows on one quad, M_SCREEN is a moving video billboard
};

inline const int LX = 7, LY = 3, LZ = 4, LN = LX * LY * LZ;  // soft-body lattice: nodes along the length, height and width of a vehicle

struct Vtx {
  vec3 p, n;
  vec2 uv;
  uint8_t c[4];
  uint8_t m[4];
};  // m = material, roughness, emissive, parameter

struct Finish {
  vec3 col{.8f, .8f, .8f};
  Mat mat = M_PLAIN;
  float rough = .7f, emis = 0, param = 0;
};

struct Mesh {
  std::vector<Vtx> v;
  std::vector<uint32_t> i;
  void clear() {
    v.clear();
    i.clear();
  }
};

struct Ring {
  vec3 c, a, b;
  vec3 col;
  Mat mat = M_CLOTH;
  float rough = .85f;
};  // ellipse cross-section used by lofts

Finish S(vec3 c, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0);
inline Finish S(unsigned h, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0) { return S(rgb(h), m, r, e, p); }

struct MB {  // mesh builder: writes into a Mesh through a transform
  Mesh *out;
  mat4 X;
  Finish st;
  explicit MB(Mesh *m) : out(m) {}
  static uint8_t b8(float f) { return (uint8_t)(sat(f) * 255.f + .5f); }
  uint32_t vert(vec3 p, vec3 n, vec2 uv);
  void tri(uint32_t a, uint32_t b, uint32_t c);
  void quad(vec3 a, vec3 b, vec3 c, vec3 d);
  void quadUV(vec3 a, vec3 b, vec3 c, vec3 d, vec4 r);
  void box(vec3 c, vec3 h, int skip = 0);
  void bbox(vec3 lo, vec3 hi, int skip = 0) { box((lo + hi) * .5f, (hi - lo) * .5f, skip); }
  void roundBox(vec3 c, vec3 h, float r);
  void cyl(vec3 a, vec3 b, float r0, float r1, int seg = 12, bool caps = true);
  void tube(const std::vector<vec3> &p, float r, int seg = 8) {
    for (size_t i = 0; i + 1 < p.size(); i++) cyl(p[i], p[i + 1], r, r, seg, false);
    for (auto &q : p) ball(q, {r, r, r}, seg, 4);
  }
  void ball(vec3 c, vec3 r, int seg = 14, int ring = 9);
  void crown(vec3 c, vec3 e, vec3 col, float turn = 0);
  void loft(const Ring *rg, int n, int seg = 12, bool caps = true, float pw = 1.f);
};
