// GRIDLOCK '02 - skins, pens and cuts: what car bodies are drawn with
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/vehicle.h"

// ---- vehicle bodies ---------------------------------------------------------
// A car is cut out of a few smooth master surfaces: a tub (plan outline swept by a height profile), the lid over it (hood and deck)
// and a glasshouse (side sheets, screens, roof). Every panel is a patch of one of them, so neighbours always meet, shut lines are real
// gaps, and the metal has a vertex every 10-15 cm for the soft body to bend.

typedef std::vector<float> Cuts;

typedef std::vector<vec2> Tab;

float spl(const Tab &t, float x);
inline vec2 bez(const vec2 *p, float t) { return p[0] * ((1 - t) * (1 - t)) + p[1] * (2 * t * (1 - t)) + p[2] * (t * t); }

inline Cuts lin(float a, float b, int n) {
  Cuts c;
  for (int i = 0; i <= n; i++) c.push_back(lerp(a, b, (float)i / n));
  return c;
}

Cuts cuts(float a, float b, float step,
          std::initializer_list<float> ex = {});

struct CarDef {
  Tab plan;                             // half outline (x, z) from the middle of the nose round to the middle of the tail
  Tab sh, ctr;                          // height of the shoulder and of the centre line of hood and deck, along x
  Tab side, nose, tail;                 // how far the skin lies inside the outline at each height
  Tab over;                             // how far the flanks wrap over the top before the lid starts, along x
  float y0, yb, yF, yR, rs, ra, flare;  // underside, top of the rocker, tops of the bumpers, shoulder radius, wheel arch radius, lip of the arch
  float overF, overR;                   // the same at nose and tail
  vec2 A[3], C[3];                      // front and rear edge of the side glass sheet, seen from the side: bottom, control point, top
  float roofUp, crown, roofW, bulge, bowF, bowR, bowT,
      edge;  // arch of the roof along and across, its half width, belly of the side glass, bow of the screens and of the roof edges, rounding of the gutters
  float axF, axR, wy;
};

struct BodySkin {
  CarDef d;
  inline static const int N = 320;
  vec2 p[N + 1], n[N + 1], rim[N + 1];
  float L = 0;
  explicit BodySkin(const CarDef &c);
  vec2 at(const vec2 *a, float u) const;
  float ins(float u, float y) const;
  float sh(float u) const { return spl(d.sh, at(p, u).x); }
  float over(float u) const {
    float nx = at(n, u).x, f = smooth(.3f, .8f, nx), r = smooth(.3f, .8f, -nx);
    return spl(d.over, at(p, u).x) * (1 - f - r) + d.overF * f + d.overR * r;
  }
  float wTop(float u) const { return sh(u) - d.rs + d.rs * PI / 2 + over(u); }  // the end of the skin, in the running coordinate of tub()
  vec2 lip(float u, float k) const {
    vec2 o = at(p, u), m = at(n, u);
    return o - m * (ins(u, sh(u) - d.rs) + d.rs + k);
  }
  float uOf(float x) const;
  float rimZ(float x) const;
  float topY(float x, float z) const {
    float b = std::min(1.f, fabsf(z) / std::max(.02f, rimZ(x)));
    return lerp(spl(d.ctr, x), spl(d.sh, x), powf(b, 2.6f));
  }
  vec3 top(float x, float z) const { return {x, topY(x, z), z}; }
  vec3 tub(float u, float w) const;
  vec3 nrm(float u, float w) const;
  vec3 skin(float u, float w, float off) const { return tub(u, w) + nrm(u, w) * off; }
  vec3 side(float x, float w, float off = 0) const {
    float u = uOf(x);
    return off ? skin(u, w, off) : tub(u, w);
  }
  // Side sheet of the glasshouse: s from the front to the rear pillar edge, h from belt to gutter.
  float len0(float h) const { return bez(d.A, h).x - bez(d.C, h).x; }
  vec3 G(float s, float h) const;
  vec3 roof(float s, float b) const;
  vec3 screen(bool rear, float b, float h) const;
  float sX(float x0, float x1, float h) const {
    vec2 a = bez(d.A, h), c = bez(d.C, h);
    return (a.x - lerp(x0, x1, h)) / (a.x - c.x);
  }  // a pillar line leaning from x0 at the belt to x1 at the gutter
  float sA(float w, float h) const { return w / len0(h); }
  float sC(float w, float h) const { return 1 - w / len0(h); }
};

// Writes patches of a surface into a mesh, with normals taken from the surface itself so that panels shade as one.
struct Pen {
  MB m;
  float hy = .7f;
  bool in = false;
  explicit Pen(Mesh *o) : m(o) {}
  // f(u, v) over a grid of cuts. rim: edges that turn inwards as a dark flange (1 first u, 2 last u, 4 first v, 8 last v). skip(i, j) leaves holes.
  template <class F>
  void grid(const Cuts &U, const Cuts &V, F f, int rim = 0, const std::function<bool(int, int)> &skip = nullptr, float depth = .022f) {
    int nu = (int)U.size() - 1, nv = (int)V.size() - 1;
    if (nu < 1 || nv < 1) return;
    Mesh &o = *m.out;
    uint32_t b = (uint32_t)o.v.size();
    float eu = std::max(1e-4f, fabsf(U[nu] - U[0]) * .004f) * sgn(U[nu] - U[0]), ev = std::max(1e-4f, fabsf(V[nv] - V[0]) * .004f) * sgn(V[nv] - V[0]);
    std::vector<vec3> P, Nn;
    float vote = 0;
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        vec3 q = f(U[i], V[j]), a = f(U[i] + eu, V[j]) - f(U[i] - eu, V[j]), c = f(U[i], V[j] + ev) - f(U[i], V[j] - ev), n = cross(a, c);
        if (len(n) < 1e-12f) {
          float mu = lerp(U[i], (U[0] + U[nu]) * .5f, .05f), mv = lerp(V[j], (V[0] + V[nv]) * .5f, .05f);
          n = cross(f(mu + eu, mv) - f(mu - eu, mv), f(mu, mv + ev) - f(mu, mv - ev));
        }
        n = norm(n);
        P.push_back(q);
        Nn.push_back(n);
        vote += dot(n, q - vec3{q.x * .8f, hy, 0});
      }
    bool fl = (vote < 0) != in;
    float su = 0;
    for (int j = 0; j <= nv; j++) {
      su = 0;
      for (int i = 0; i <= nu; i++) {
        int k = j * (nu + 1) + i;
        if (i) su += len(P[k] - P[k - 1]);
        m.vert(P[k], fl ? -Nn[k] : Nn[k], {su, P[k].y});
      }
    }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++)
        if (!skip || !skip(i, j)) {
          uint32_t k = b + j * (nu + 1) + i;
          if (fl) {
            m.tri(k, k + nu + 2, k + 1);
            m.tri(k, k + nu + 1, k + nu + 2);
          } else {
            m.tri(k, k + 1, k + nu + 2);
            m.tri(k, k + nu + 2, k + nu + 1);
          }
        }
    if (rim) {
      Finish keep = m.st;
      m.st = S(keep.col * .16f, keep.mat == M_CARPAINT ? M_CARPAINT : M_PLAIN, .8f);
      for (int e = 0; e < 4; e++) {
        if (!(rim >> e & 1)) continue;
        int c = e < 2 ? nv : nu;
        auto id = [&](int k) { return e == 0 ? k * (nu + 1) : e == 1 ? k * (nu + 1) + nu : e == 2 ? k : nv * (nu + 1) + k; };
        uint32_t r = (uint32_t)o.v.size();
        vec3 ctr = P[(nv / 2) * (nu + 1) + nu / 2];
        for (int k = 0; k <= c; k++) {
          vec3 q = P[id(k)], n = fl ? -Nn[id(k)] : Nn[id(k)], w = norm(q - ctr);
          m.vert(q, w, {0, 0});
          m.vert(q - n * depth, w, {0, 0});
        }
        for (int k = 0; k < c; k++) {
          m.tri(r + k * 2, r + k * 2 + 2, r + k * 2 + 3);
          m.tri(r + k * 2, r + k * 2 + 3, r + k * 2 + 1);
        }
      }
      m.st = keep;
    }
  }
  template <class F>
  void patch(int nu, int nv, F f, int rim = 0) {
    grid(lin(0, 1, nu), lin(0, 1, nv), f, rim);
  }
  // Four walls and a floor sunk into a surface; f(u, v, depth) with depth in metres below the skin.
  template <class F>
  void recess(float u0, float u1, float v0, float v1, float dep, F f, int nu = 3, bool floor = true) {
    bool k = in;
    in = !in;
    for (int e = 0; e < 4; e++) {
      bool h = e < 2;
      grid(lin(0, 1, h ? nu : 1), lin(0, 1, 1),
           [&](float a, float t) { return h ? f(lerp(u0, u1, a), e ? v1 : v0, t * dep) : f(e == 3 ? u1 : u0, lerp(v0, v1, a), t * dep); });
    }
    in = k;
    if (floor) grid(lin(u0, u1, nu), lin(v0, v1, 1), [&](float u, float v) { return f(u, v, dep); });
  }
  void turn(vec3 o, vec3 ax, const Tab &pr, int seg, float a0 = 0, float a1 = TAU);
  void turnFlat(vec3 c, vec3 a, vec3 b, int seg = 16);
  void bar(vec3 a, vec3 b, float w, float h, vec3 up = {0, 1, 0});
};

void addMesh(Mesh &o, const Mesh &a, bool mirror = false);

enum CarLit {
  LT_HEAD_L,
  LT_HEAD_R,
  LT_TAIL,
  LT_BRAKE,
  LT_IND_L,
  LT_IND_R,
  LT_REV,
  LT_ROOF,
  LT_RED,
  LT_BLUE,
  LT_N
};                 // meshes that glow, drawn over the lamps while they are on

struct CarModel {  // everything one kind of vehicle is made of, at one level of detail, in body axes
  Mesh body, part[VP_N], pane[VP_N], dpane[4], guts, lit[LT_N], livery[4];
  vec3 pivot[VP_N];
  mat4 plate[2];
  int plateOn[2] = {-1, -1};
  vec3 helm, head{2.4f, .65f, .7f}, tail{-2.5f, .75f, .7f};
  float helmR = .185f, helmTilt = .42f, floorY = .27f, roofY = 1.4f;  // plateOn: the part each plate is screwed to
};

struct Ln {
  int k;
  float a, b;
};  // a pillar edge: 0 = a metres behind the front edge, 1 = a metres before the rear edge, 2 = at x = a on the belt leaning to b at the gutter

struct Win {
  Ln f, r;
  int door;
};  // a side window between two edges; door 0 front, 1 rear, -1 fixed
