// GRIDLOCK '02 - the East Side: massing, arches, columns, sculpture
#include "world/landmarks/east_parts.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- outlines, wound so that walking along an edge keeps the outside on the right hand of someone facing the wall ----
Poly Kit::East::ngon(float x, float z, float r, int n, float ph) {
  Poly p;
  for (int i = 0; i < n; i++) {
    float a = ph - TAU * i / n;
    p.push_back({x + cosf(a) * r, z + sinf(a) * r});
  }
  return p;
}

// ---- massing ----------------------------------------------------------------
void Kit::East::solidP(const Poly &p, float y0, float y1, int surf) {
  if (!nr) return;
  for (size_t i = 0; i + 2 < p.size(); i += 4) {
    Poly q = {p[0]};
    for (size_t j = i + 1; j < std::min(p.size(), i + 6); j++) q.push_back(p[j]);
    if (q.size() > 2) k.solidPoly(q, y0, y1, surf);
  }
}

void Kit::East::box(vec3 lo, vec3 hi, Finish f, int surf, bool thin, int skip) {
  m.st = f;
  m.bbox(lo, hi, skip);
  if (surf >= 0 && nr) k.solidBox(lo, hi, surf, thin);
}

// One wall. Window materials get whole bays and storeys: v0 is the height above the pavement their grid starts from.
void Kit::East::wall(vec2 a, vec2 b, float y0, float y1, Finish f, int seed, float v0) {
  vec3 p{a.x, y0, a.y}, q{b.x, y0, b.y}, u{0, y1 - y0, 0};
  m.st = f;
  if (f.mat != M_FACADE && f.mat != M_CURTAIN) {
    m.quad(p, q, q + u, p + u);
    return;
  }
  float md = f.mat == M_FACADE ? 3.2f : 1.6f, w = std::max(1.f, roundf(len(q - p) / md)) * md, v = v0 < 0 ? y0 - C : v0, s = (seed % 29 + 1) * 64.f;
  m.quadUV(p, q, q + u, p + u, {s, v, s + w, v + y1 - y0});
}

void Kit::East::prism(const Poly &p, float y0, float y1, Finish f, int seed, float v0, bool solid) {
  walls(p, y0, y1, f, seed, v0);
  lid(p, y1, roofing());
  if (solid) solidP(p, y0, y1);
}

// A string course or cornice of height h standing d off the wall.
void Kit::East::course(const Poly &p, float y, float h, float d, Finish f) {
  for (size_t i = 0; i < p.size(); i++) {
    vec2 a = p[i], b = p[(i + 1) % p.size()];
    MB w = fr(a, b, y);
    w.st = f;
    w.bbox({-d, 0, -.3f}, {len(b - a) + d, h, d}, nr ? 16 : 16 | 3);
  }
}

void Kit::East::cornice(const Poly &p, float y, float h, float d, Finish f, bool dentils) {
  if (!nr) {
    course(p, y, h, d, f);
    return;
  }
  for (size_t i = 0; i < p.size(); i++) {
    vec2 a = p[i], b = p[(i + 1) % p.size()];
    float L = len(b - a);
    MB w = fr(a, b, y);
    w.st = f;
    w.bbox({-d * .3f, 0, 0}, {L + d * .3f, h * .3f, d * .3f}, 16);
    w.bbox({-d * .55f, h * .3f, 0}, {L + d * .55f, h * .55f, d * .55f}, 16);
    w.bbox({-d, h * .55f, -.4f}, {L + d, h * .86f, d}, 16);
    w.bbox({-d * 1.1f, h * .86f, -.4f}, {L + d * 1.1f, h, d * 1.1f}, 16);
    if (dentils) {
      float s = std::max(.7f, h * .5f);
      int n = (int)(L / s);
      for (int j = 0; j < n; j++) w.bbox({(j + .25f) * L / n, h * .3f, d * .5f}, {(j + .75f) * L / n, h * .55f, d * .85f}, 16 | 8);
    }
  }
}

void Kit::East::parapet(const Poly &p, float y, float h, Finish f, float t) {
  for (size_t i = 0; i < p.size(); i++) {
    vec2 a = p[i], b = p[(i + 1) % p.size()];
    MB w = fr(a, b, y);
    w.st = f;
    w.bbox({0, 0, -t}, {len(b - a), h, 0}, 4);
  }
}

// Vertical piers standing off a wall, one per `step`, so that a tall flat wall catches the light.
void Kit::East::ribs(vec2 a, vec2 b, float y0, float y1, float step, float w, float d, Finish f, bool ends) {
  if (!nr) return;
  float L = len(b - a);
  int n = std::max(1, (int)roundf(L / step));
  MB q = fr(a, b, y0);
  q.st = f;
  for (int i = ends ? 0 : 1; i <= n - (ends ? 0 : 1); i++) {
    float x = clampf(L * i / n, w * .5f, L - w * .5f);
    q.bbox({x - w * .5f, 0, 0}, {x + w * .5f, y1 - y0, d}, 16 | 4);
  }
}

void Kit::East::tower(const std::vector<Tier> &t, float y0, Finish f, Finish trim, int seed, float ribStep, float ribW, float ribD, float v0) {
  float y = y0;
  for (size_t i = 0; i < t.size(); i++) {
    float v = v0 < 0 ? -1 : v0 + y - y0;
    prism(t[i].p, y, t[i].y1, f, seed + (int)i * 5, v);
    if (ribStep > 0) ribs(t[i].p, y, t[i].y1 + .6f, ribStep, ribW, ribD, trim);
    if (nr)
      parapet(t[i].p, t[i].y1, 1.1f, trim);
    else
      course(t[i].p, t[i].y1 - .4f, 1.3f, .15f, trim);
    y = t[i].y1;
  }
}

// Rooftop clutter: lift housings, cooling towers, ducts.
void Kit::East::plant(float x0, float x1, float z0, float z1, float y, int seed) {
  Rng r(seed);
  float w = x1 - x0, d = z1 - z0;
  box({x0 + w * .3f, y, z0 + d * .3f}, {x0 + w * .7f, y + r.r(3, 5.5f), z0 + d * .7f}, S(0x8a8478, M_BRICK, .9f), SF_CONCRETE);
  if (!nr) return;
  for (int i = 0; i < 5; i++) {
    float a = r.r(x0 + 1.6f, x1 - 3.5f), b = r.r(z0 + 1.6f, z1 - 3.5f);
    box({a, y + .5f, b}, {a + r.r(1.2f, 2.6f), y + r.r(1.6f, 2.8f), b + r.r(1.2f, 2.4f)}, S(0x9aa0a0, M_CORRUGATE, .6f));
  }
  m.st = S(0x9aa0a0, M_METAL, .5f, 0, .5f);
  for (int i = 0; i < 3; i++) {
    float a = r.r(x0 + 2, x1 - 2), b = r.r(z0 + 2, z1 - 2);
    m.cyl({a, y, b}, {a, y + 1.1f, b}, .3f, .3f, 10);
    m.cyl({a, y + 1.1f, b}, {a, y + 1.4f, b}, .45f, .45f, 10);
  }
}

// ---- arches -----------------------------------------------------------------
vec2 Kit::East::arcAt(float s, float hw, float rise,
                      bool pointed) {  // the curve of an arch from its left springing (s = 0) to the right one, seen from the middle of the springing line
  if (!pointed) {
    float a = PI * (1 - s);
    return {cosf(a) * hw, sinf(a) * rise};
  }
  float R = (hw * hw + rise * rise) / (2 * hw), am = asinf(std::min(1.f, rise / R)), a = am * (s < .5f ? s * 2 : 2 - s * 2);
  return {(s < .5f ? -1.f : 1.f) * (hw - R + R * cosf(a)), R * sinf(a)};
}

// Wall panel with an arched hole in it and the reveal going t deep.
void Kit::East::arched(MB &w, float x0, float x1, float y0, float y1, Arch a, float t, Finish f, Finish in) {
  int n = nr ? 14 : 6;
  w.st = f;
  w.quad({x0, y0, 0}, {a.cx - a.hw, y0, 0}, {a.cx - a.hw, y1, 0}, {x0, y1, 0});
  w.quad({a.cx + a.hw, y0, 0}, {x1, y0, 0}, {x1, y1, 0}, {a.cx + a.hw, y1, 0});
  if (a.sill > y0) w.quad({a.cx - a.hw, y0, 0}, {a.cx + a.hw, y0, 0}, {a.cx + a.hw, a.sill, 0}, {a.cx - a.hw, a.sill, 0});
  for (int i = 0; i < n; i++) {
    vec2 p = arcAt((float)i / n, a.hw, a.rise, a.pointed), q = arcAt((i + 1.f) / n, a.hw, a.rise, a.pointed);
    w.st = f;
    w.quad({a.cx + p.x, a.spring + p.y, 0}, {a.cx + q.x, a.spring + q.y, 0}, {a.cx + q.x, y1, 0}, {a.cx + p.x, y1, 0});
    if (t > 0) {
      w.st = in;
      w.quad({a.cx + q.x, a.spring + q.y, 0}, {a.cx + p.x, a.spring + p.y, 0}, {a.cx + p.x, a.spring + p.y, -t}, {a.cx + q.x, a.spring + q.y, -t});
    }
  }
  if (t > 0) {
    w.st = in;
    for (float s : {-1.f, 1.f}) {
      float x = a.cx + s * a.hw;
      w.quad({x, a.sill, s < 0 ? -t : 0}, {x, a.sill, s < 0 ? 0 : -t}, {x, a.spring, s < 0 ? 0 : -t}, {x, a.spring, s < 0 ? -t : 0});
    }
    if (a.sill > y0 + .01f) w.quad({a.cx - a.hw, a.sill, 0}, {a.cx + a.hw, a.sill, 0}, {a.cx + a.hw, a.sill, -t}, {a.cx - a.hw, a.sill, -t});
  }
}

// The pane in an arch at depth z. uv spans the opening when given, else metres.
void Kit::East::pane(MB &w, Arch a, float z, Finish f, const vec4 *uv, float u0) {
  int n = nr ? 14 : 6;
  w.st = f;
  float H = a.spring + a.rise - a.sill;
  for (int i = 0; i < n; i++) {
    vec2 p = arcAt((float)i / n, a.hw, a.rise, a.pointed), q = arcAt((i + 1.f) / n, a.hw, a.rise, a.pointed);
    vec3 v[4] = {{a.cx + p.x, a.sill, z}, {a.cx + q.x, a.sill, z}, {a.cx + q.x, a.spring + q.y, z}, {a.cx + p.x, a.spring + p.y, z}};
    uint32_t b = 0;
    for (int j = 0; j < 4; j++) {
      float s = (v[j].x - a.cx + a.hw) / (2 * a.hw), t = (v[j].y - a.sill) / H;
      uint32_t id = w.vert(v[j], {0, 0, 1}, uv ? vec2{lerp(uv->x, uv->z, s), lerp(uv->y, uv->w, t)} : vec2{u0 + v[j].x, v[j].y});
      if (!j) b = id;
    }
    w.tri(b, b + 1, b + 2);
    w.tri(b, b + 2, b + 3);
  }
}

// Moulding of width b and depth d round an arch and down its jambs.
void Kit::East::archTrim(MB &w, Arch a, float b, float d, Finish f, bool jambs) {
  if (!nr) return;
  const int n = 14;
  w.st = f;
  for (int i = 0; i < n; i++) {
    vec2 p = arcAt((float)i / n, a.hw, a.rise, a.pointed), q = arcAt((i + 1.f) / n, a.hw, a.rise, a.pointed),
         P = arcAt((float)i / n, a.hw + b, a.rise + b, a.pointed), Q = arcAt((i + 1.f) / n, a.hw + b, a.rise + b, a.pointed);
    auto v = [&](vec2 e, float z) { return vec3{a.cx + e.x, a.spring + e.y, z}; };
    w.quad(v(p, d), v(q, d), v(Q, d), v(P, d));
    w.quad(v(P, d), v(Q, d), v(Q, 0), v(P, 0));
    w.quad(v(q, d), v(p, d), v(p, 0), v(q, 0));
  }
  if (jambs)
    for (float s : {-1.f, 1.f})
      w.bbox({std::min(a.cx + s * a.hw, a.cx + s * (a.hw + b)), a.sill, 0}, {std::max(a.cx + s * a.hw, a.cx + s * (a.hw + b)), a.spring, d}, 16);
}

// ---- classical parts --------------------------------------------------------
void Kit::East::column(vec3 p, float h, float r, Finish f, bool fluted) {
  m.st = f;
  if (!nr) {
    m.cyl(p, p + vec3{0, h, 0}, r, r * .88f, 6, false);
    return;
  }
  m.box(p + vec3{0, r * .2f, 0}, {r * 1.4f, r * .2f, r * 1.4f}, 4);
  m.cyl(p + vec3{0, r * .4f, 0}, p + vec3{0, r * .8f, 0}, r * 1.3f, r * 1.08f, 16, false);
  float y0 = r * .8f, y1 = h - r * 1.5f;
  int seg = fluted ? 24 : 16;
  if (!fluted)
    m.cyl(p + vec3{0, y0, 0}, p + vec3{0, y1, 0}, r, r * .86f, seg, false);
  else {
    for (int i = 0; i < seg; i++) {
      float a = TAU * i / seg, b = TAU * (i + 1) / seg, c = (a + b) * .5f;
      auto v = [&](float t, float q, float y) { return p + vec3{cosf(t) * q, y, sinf(t) * q}; };
      m.quad(v(c, r * .92f, y0), v(a, r, y0), v(a, r * .87f, y1), v(c, r * .80f, y1));
      m.quad(v(b, r, y0), v(c, r * .92f, y0), v(c, r * .80f, y1), v(b, r * .87f, y1));
    }
  }
  m.cyl(p + vec3{0, y1, 0}, p + vec3{0, h - r * .35f, 0}, r * .88f, r * 1.3f, 16, false);
  m.box(p + vec3{0, h - r * .18f, 0}, {r * 1.4f, r * .18f, r * 1.4f});
  if (fluted)
    for (int i = 0; i < 8; i++) {
      float a = TAU * i / 8 + .39f;
      m.ball(p + vec3{cosf(a) * r * 1.12f, h - r * .72f, sinf(a) * r * 1.12f}, {r * .26f, r * .34f, r * .26f}, 6, 4);
    }
}

void Kit::East::balustrade(vec3 a, vec3 b, float h, Finish f, bool solid, const char *name) {
  vec3 d = b - a;
  float L = len(d);
  d = d / L;
  float yaw = atan2f(d.z, d.x);
  MB w = k.mb();
  w.X = mTrans(a) * mQuat(qbasis(d, {0, 1, 0}));
  w.st = f;
  w.bbox({0, h - .16f, -.17f}, {L, h, .17f}, 4);
  w.bbox({0, 0, -.15f}, {L, .14f, .15f}, 4);
  if (nr) {
    int np = std::max(1, (int)(L / 4.2f));
    for (int i = 0; i <= np; i++) {
      float x = clampf(L * i / np, .2f, L - .2f);
      w.bbox({x - .2f, 0, -.2f}, {x + .2f, h + .06f, .2f}, 4);
    }
    int nb = (int)(L / .42f);
    for (int i = 0; i < nb; i++) {
      float x = (i + .5f) * L / nb;
      w.cyl({x, .14f, 0}, {x, h * .45f, 0}, .06f, .10f, 5, false);
      w.cyl({x, h * .45f, 0}, {x, h - .16f, 0}, .10f, .05f, 5, false);
    }
    if (solid) {
      vec3 c = (a + b) * .5f;
      float lo = std::min(a.y, b.y), hi = std::max(a.y, b.y);
      k.solid(SOL_BOX, c, {L * .5f, 0, .18f}, yaw, lo - .1f, hi + h, hi + h, SF_CONCRETE, true);
    }
    if (name) k.rail({a + vec3{0, h, 0}, b + vec3{0, h, 0}}, SF_CONCRETE, name);
  } else {
    w.st = S(f.col * .7f, f.mat, .9f, 0, f.param);
    w.quad({0, .14f, 0}, {L, .14f, 0}, {L, h - .16f, 0}, {0, h - .16f, 0});
  }
}

// Flight of steps climbing along `yaw` from its foot. hub: hubba ledges down both sides, rl: handrails between them.
void Kit::East::stairs(vec3 foot, float yaw, float w, int n, float rise, float run, Finish f, int hub, int rl) {
  MB q = k.mb();
  q.X = mAt(foot, yaw);
  float L = n * run, H = n * rise;
  vec3 d = yawDir(yaw), s{-d.z, 0, d.x};
  if (!nr) {
    q.st = f;
    q.quad({0, 0, w * .5f}, {0, 0, -w * .5f}, {L, H, -w * .5f}, {L, H, w * .5f});
    for (float e : {-1.f, 1.f}) {
      uint32_t i = q.vert({0, 0, e * w * .5f}, {0, 0, e}, {0, 0});
      q.vert({L, 0, e * w * .5f}, {0, 0, e}, {L, 0});
      q.vert({L, H, e * w * .5f}, {0, 0, e}, {L, H});
      q.tri(i, i + 1, i + 2);
    }
    return;
  }
  for (int i = 0; i < n; i++) {
    float x = i * run, y = (i + 1) * rise;
    q.st = f;
    q.bbox({x, 0, -w * .5f}, {x + run, y - .045f, w * .5f}, 2 | 4 | 8);
    q.st = S(f.col * 1.08f, f.mat, f.rough, 0, 1);
    q.bbox({x - .025f, y - .045f, -w * .5f}, {x + run, y, w * .5f}, 2 | 4);
    vec3 c = foot + d * (x + run * .5f);
    k.solid(SOL_BOX, c, {run * .5f, 0, w * .5f}, yaw, foot.y - .02f, foot.y + y, foot.y + y, SF_CONCRETE);
  }
  if (hub)
    for (float e : {-1.f, 1.f}) hubba(foot + s * (e * (w * .5f + .26f)) - d * .15f, yaw, L + .5f, .40f, H + .42f, .26f, f);
  for (int i = 0; i < rl; i++) {
    vec3 o = foot + s * (rl == 1 ? 0 : lerp(-w * .5f + 1.2f, w * .5f - 1.2f, (float)i / (rl - 1)));
    k.pipeRail(o + d * (L + .25f) + vec3{0, H + .72f, 0}, o - d * .25f + vec3{0, .70f, 0}, .032f, steel(), "Handrail", 1.5f);
  }
}

// Sloped ledge down the side of a flight: from height y0 at the foot to y1 at the top.
void Kit::East::hubba(vec3 foot, float yaw, float L, float y0, float y1, float hw, Finish f) {
  MB q = k.mb();
  q.X = mAt(foot, yaw);
  q.st = f;
  q.quad({0, 0, hw}, {L, 0, hw}, {L, y1, hw}, {0, y0, hw});
  q.quad({L, 0, -hw}, {0, 0, -hw}, {0, y0, -hw}, {L, y1, -hw});
  q.quad({0, 0, -hw}, {0, 0, hw}, {0, y0, hw}, {0, y0, -hw});
  q.quad({L, 0, hw}, {L, 0, -hw}, {L, y1, -hw}, {L, y1, hw});
  q.st = S(f.col * 1.1f, M_STONE, .5f, 0, 1);
  q.quad({-.03f, y0 + .01f, hw + .03f}, {L, y1 + .01f, hw + .03f}, {L, y1 + .01f, -hw - .03f}, {-.03f, y0 + .01f, -hw - .03f});
  if (!nr) return;
  vec3 d = yawDir(yaw), s{-d.z, 0, d.x};
  k.solid(SOL_WEDGE, foot + d * (L * .5f), {L * .5f, 0, hw}, yaw, foot.y - .02f, foot.y + y0, foot.y + y1, SF_CONCRETE, true);
  for (float e : {-1.f, 1.f})
    k.rail({foot + s * (e * hw) + d * L + vec3{0, y1 + .01f, 0}, foot + s * (e * hw) + vec3{0, y0 + .01f, 0}}, SF_CONCRETE, "Hubba Ledge");
}

// Ramp or sloped pavement rising along yaw.
void Kit::East::slope(vec3 foot, float yaw, float L, float w, float h, Finish f, int surf, bool sides) {
  MB q = k.mb();
  q.X = mAt(foot, yaw);
  q.st = f;
  q.quad({0, 0, w * .5f}, {L, h, w * .5f}, {L, h, -w * .5f}, {0, 0, -w * .5f});
  q.st = S(0x9a9082, M_STONE, .85f, 0, 1);
  if (sides)
    for (float e : {-1.f, 1.f}) {
      uint32_t i = q.vert({0, 0, e * w * .5f}, {0, 0, e}, {0, 0});
      q.vert({L, 0, e * w * .5f}, {0, 0, e}, {L, 0});
      q.vert({L, h, e * w * .5f}, {0, 0, e}, {L, h});
      q.tri(i, i + 1, i + 2);
    }
  if (nr) k.solid(SOL_WEDGE, foot + yawDir(yaw) * (L * .5f), {L * .5f, 0, w * .5f}, yaw, foot.y - .02f, foot.y, foot.y + h, surf);
}

void Kit::East::ledge(vec3 lo, vec3 hi, const char *name, unsigned c) {
  if (nr)
    k.ledge(lo, hi, granite(c), SF_CONCRETE, name, S(rgb(c) * 1.3f, M_STONE, .35f, 0, 1), false);
  else
    box(lo, hi, granite(c), -1, false, 4);
}

// Stone trough of clipped hedge or autumn flowers whose rim can be ground.
void Kit::East::bed(vec3 lo, vec3 hi, const char *name, int seed, float flower, float hedge, unsigned c) {
  if (!nr) {
    box(lo, hi, lime(), -1, false, 4);
    box({lo.x + .3f, hi.y, lo.z + .3f}, {hi.x - .3f, hi.y + hedge, hi.z - .3f}, S(flower > .2f ? 0x8a6a2c : 0x3f5426, M_LEAF, .9f, 0, 1), -1, false, 4);
    return;
  }
  k.ledge(lo, hi, S(c, M_STONE, .7f, 0, .7f), SF_CONCRETE, name, S(rgb(c) * 1.12f, M_STONE, .5f, 0, 1), false);
  Rng r(seed);
  m.st = S(0x3b2c20, M_ROOF);
  m.bbox({lo.x + .3f, hi.y - .02f, lo.z + .3f}, {hi.x - .3f, hi.y + .02f, hi.z - .3f}, 4);
  vec3 c2 = (lo + hi) * .5f, h{(hi.x - lo.x) * .5f - .35f, hedge * .5f, (hi.z - lo.z) * .5f - .35f};
  int n = std::min(1300, (int)(h.x * h.z * 84) + 30);
  for (int i = 0; i < n; i++) {
    vec3 p{c2.x + r.r(-h.x, h.x), hi.y + r.r(.02f, hedge), c2.z + r.r(-h.z, h.z)}, nn = norm(r.dir() + vec3{0, 1.3f, 0}), u = norm(cross(nn, r.dir())),
                                                                                   w = cross(nn, u);
    float s = r.r(.070f, .125f);
    static const unsigned fc[] = {0xc8501f, 0xe0a22a, 0x8a2a2a, 0xd8b23a, 0xb06a2a};
    m.st = S(r.chance(flower) ? rgb(fc[(unsigned)(seed + r.i(3)) % 5]) * r.r(.8f, 1.1f) : rgb(0x47632a) * r.r(.7f, 1.25f), M_LEAF);
    m.quadUV(p - u * s - w * s, p + u * s - w * s, p + u * s + w * s, p - u * s + w * s, {0, 0, 1, 1});
  }
}

// ---- street level of a tower ------------------------------------------------
// Glass front with metal frame, doors and a canopy: height h along a..b.
void Kit::East::lobby(vec2 a, vec2 b, float y, float h, Finish frame, int seed, bool canopy) {
  float L = len(b - a);
  MB w = fr(a, b, y);
  if (!nr) {
    w.st = curtain(0x3a3630, 1);
    w.quadUV({0, 0, .05f}, {L, 0, .05f}, {L, h, .05f}, {0, h, .05f}, {0, 0, L, h});
    w.st = frame;
    w.bbox({0, h - .4f, 0}, {L, h, .3f}, 16);
    return;
  }
  const float D = 5.5f, H = h - .5f;
  w.st = S(0xb8b0a0, M_STONE, .25f, .03f, .9f);
  w.quad({0, .03f, 0}, {L, .03f, 0}, {L, .03f, -D}, {0, .03f, -D});
  w.st = S(seed & 1 ? 0xa8845a : 0xc4b89e, M_STONE, .4f, .06f, 1);
  w.quad({0, 0, -D}, {L, 0, -D}, {L, H, -D}, {0, H, -D});
  w.quad({0, 0, -D}, {0, 0, 0}, {0, H, 0}, {0, H, -D});
  w.quad({L, 0, 0}, {L, 0, -D}, {L, H, -D}, {L, H, 0});
  w.st = S(0xe8e0cc, M_PLAIN, .8f, .08f);
  w.quad({0, H, 0}, {L, H, 0}, {L, H, -D}, {0, H, -D});  // a marble hall with lifts, a desk and hanging lamps behind the glass
  int nl = std::max(2, (int)(L / 4.4f));
  for (int i = 0; i < nl; i++) {
    float x = L * (i + .5f) / nl;
    decal(w, {x - 1.0f, .03f, -D + .05f}, {2.0f, 0, 0}, {0, 2.8f, 0}, tEntry, .05f);
    w.st = lit(0xffe2b0, .30f);
    w.box({x, H - .5f, -2.6f}, {.5f, .10f, .5f});
    w.st = frame;
    w.cyl({x, H - .4f, -2.6f}, {x, H, -2.6f}, .02f, .02f, 4, false);
    if (i & 1) {
      w.st = S(0x5a4630, M_STONE, .4f, .02f, 1);
      w.bbox({x - 1.2f, 0, -3.9f}, {x + 1.2f, 1.1f, -3.2f}, 4);
    }
  }
  MB pn(&k.glass);
  pn.X = w.X;
  pn.st = S(0x6a7c78, M_PANE, .08f);
  pn.quad({0, .1f, .08f}, {L, .1f, .08f}, {L, H, .08f}, {0, H, .08f});
  w.st = frame;
  int n = std::max(2, (int)roundf(L / 2.1f));
  for (int i = 0; i <= n; i++) {
    float x = clampf(L * i / n, .06f, L - .06f);
    w.bbox({x - .05f, 0, .05f}, {x + .05f, h, .2f}, 16 | 12);
  }
  w.bbox({0, 2.5f, .05f}, {L, 2.62f, .16f}, 16 | 3);
  w.bbox({0, h - .5f, 0}, {L, h, .4f}, 16);
  w.bbox({0, 0, .05f}, {L, .16f, .12f}, 16 | 3);
  float cx = L * .5f;
  for (int i = -1; i <= 1; i++) {
    vec3 c{cx + i * 2.6f, 0, .55f};
    w.st = frame;
    w.cyl(c + vec3{0, 2.35f, 0}, c + vec3{0, 2.6f, 0}, 1.02f, 1.02f, 18);
    for (int j = 0; j < 4; j++) {
      float t = PI * j / 4 + .4f;
      vec3 e{cosf(t) * .95f, 0, sinf(t) * .95f};
      w.quad(c - e + vec3{0, .1f, 0}, c + e + vec3{0, .1f, 0}, c + e + vec3{0, .2f, 0}, c - e + vec3{0, .2f, 0});
    }
    MB g(&k.glass);
    g.X = w.X;
    g.st = S(0x6a7c78, M_PANE, .08f);
    for (int j = 0; j < 10; j++) {
      float t0 = TAU * j / 10, t1 = TAU * (j + 1) / 10;
      if (j == 2 || j == 7) continue;
      g.quad(c + vec3{cosf(t0), .1f, sinf(t0)}, c + vec3{cosf(t1), .1f, sinf(t1)}, c + vec3{cosf(t1), 2.35f, sinf(t1)},
             c + vec3{cosf(t0), 2.35f, sinf(t0)});
    }
  }
  if (canopy) {
    w.st = frame;
    w.bbox({cx - 4.6f, 3.0f, .1f}, {cx + 4.6f, 3.3f, 3.6f});
    w.st = lit(0xffe2b0, .25f);
    for (int i = 0; i < 5; i++) w.box({cx - 3.6f + i * 1.8f, 2.98f, 1.8f}, {.3f, .02f, .3f});
  }
}

// A row of shops along a..b with party piers between them; far away just dark glass under a coloured band.
void Kit::East::shopRow(vec2 a, vec2 b, float y, float h, unsigned trim, int seed, int open) {  // open: 1 another row turns the corner at a, 2 at b
  float L = len(b - a);
  MB w = fr(a, b, y);
  Rng r(seed);
  int n = std::max(1, (int)roundf(L / 7.2f));
  if (!nr) {
    for (int i = 0; i < n; i++) {
      w.st = S(0x23272a, M_PLAIN, .3f);
      float x0 = L * i / n, x1 = L * (i + 1) / n;
      w.quad({x0, 0, 0}, {x1, 0, 0}, {x1, 3.05f, 0}, {x0, 3.05f, 0});
      w.st = S(shops()[(seed + i * 5) % shops().size()].bg, M_PLAIN, .6f);
      w.quad({x0, 3.05f, .05f}, {x1, 3.05f, .05f}, {x1, 4, .05f}, {x0, 4, .05f});
    }
    w.st = S(trim, M_STONE, .8f, 0, .5f);
    w.quad({0, 4, 0}, {L, 4, 0}, {L, h, 0}, {0, h, 0});
    return;
  }
  for (int i = 0; i < n; i++)
    k.storefront(w, L * i / n, L / n, (seed + i * 5) % (int)shops().size(), h, trim, r, false, (i ? 0 : open & 1) | (i < n - 1 ? 0 : open & 2));
  m.st = S(trim, M_STONE, .8f, 0, .5f);
  w.st = m.st;
  w.bbox({0, h - .12f, -.35f}, {L, h + .1f, .2f}, 16);
}

// ---- sculpture --------------------------------------------------------------
void Kit::East::figure(vec3 at, float yaw, float s, Finish f, const Pose &o, bool robe) {
  MB q = k.mb();
  q.X = mAt(at, yaw);
  q.st = f;
  int sg = nr ? 9 : 5;
  auto P = [&](vec3 v) { return v * s; };
  auto limb = [&](vec3 a, vec3 b, float r0, float r1) {
    q.cyl(P(a), P(b), r0 * s, r1 * s, sg, false);
    if (nr) q.ball(P(b), {r1 * s, r1 * s, r1 * s}, sg, 5);
  };
  vec3 z{0, 0, 1};
  vec3 up = norm(o.chest - o.hip);
  limb(o.hip - up * .08f, o.hip + (o.chest - o.hip) * .55f, .16f, .15f);
  limb(o.hip + (o.chest - o.hip) * .5f, o.chest + up * .06f, .15f, .20f);
  for (float e : {-1.f, 1.f}) {
    vec3 sh = o.chest + up * .05f + z * (e * .21f), el = e < 0 ? o.le : o.re, ha = e < 0 ? o.lh : o.rh, hp = o.hip + z * (e * .10f),
         kn = e < 0 ? o.lk : o.rk, ft = e < 0 ? o.lf : o.rf;
    limb(sh, el, .075f, .055f);
    limb(el, ha, .055f, .040f);
    limb(hp, kn, .11f, .07f);
    limb(kn, ft, .07f, .045f);
    if (nr) q.ball(P(ft + vec3{.07f, 0, 0}), {.13f * s, .04f * s, .05f * s}, 7, 4);
  }
  limb(o.chest + up * .10f, lerp(o.chest + up * .1f, o.head, .6f), .065f, .06f);
  q.ball(P(o.head), {.115f * s, .15f * s, .105f * s}, sg + 2, nr ? 7 : 4);
  if (robe) {
    vec3 a = o.hip + up * .1f, b = (o.lf + o.rf) * .5f;
    q.cyl(P(a), P(lerp(a, b, .55f)), .19f * s, .24f * s, sg + 3, false);
    q.cyl(P(lerp(a, b, .55f)), P(b), .24f * s, .34f * s, sg + 3, false);
  }
}

// Horse at a walk, forward +x.
void Kit::East::horse(vec3 at, float yaw, float s, Finish f) {
  MB q = k.mb();
  q.X = mAt(at, yaw);
  vec3 c = f.col;
  auto R = [&](vec3 p, float a, float b, vec3 ax = {0, 1, 0}) { return Ring{p * s, ax * (a * s), vec3{0, 0, 1} * (b * s), c, f.mat, f.rough}; };
  int sg = nr ? 12 : 6;
  q.st = f;
  Ring body[] = {R({-.85f, 1.35f, 0}, .10f, .08f), R({-.70f, 1.36f, 0}, .30f, .26f), R({-.3f, 1.30f, 0}, .33f, .29f),
                 R({.2f, 1.30f, 0}, .31f, .27f),   R({.55f, 1.36f, 0}, .33f, .24f),  R({.74f, 1.42f, 0}, .20f, .15f)};
  q.loft(body, 6, sg);
  vec3 na = norm(vec3{-.6f, .8f, 0});
  Ring neck[] = {R({.52f, 1.45f, 0}, .27f, .16f, na), R({.78f, 1.80f, 0}, .19f, .11f, na), R({.94f, 2.06f, 0}, .13f, .08f, na)};
  q.loft(neck, 3, sg);
  vec3 ha = norm(vec3{.45f, .9f, 0});
  Ring head[] = {R({.86f, 2.14f, 0}, .13f, .09f, ha), R({1.05f, 2.02f, 0}, .13f, .09f, ha), R({1.32f, 1.80f, 0}, .07f, .06f, ha)};
  q.loft(head, 3, sg);
  auto leg = [&](vec3 a, vec3 b, vec3 d) {
    q.st = f;
    q.cyl(a * s, b * s, .12f * s, .06f * s, nr ? 8 : 4, false);
    q.cyl(b * s, d * s, .055f * s, .045f * s, nr ? 8 : 4, false);
    q.cyl(d * s, (d + vec3{.05f, -.08f, 0}) * s, .05f * s, .07f * s, nr ? 8 : 4);
  };
  leg({.5f, 1.15f, -.13f}, {.78f, .86f, -.13f}, {.66f, .50f, -.13f});
  leg({.45f, 1.15f, .13f}, {.48f, .62f, .13f}, {.46f, .09f, .13f});
  leg({-.62f, 1.2f, -.14f}, {-.55f, .66f, -.14f}, {-.68f, .09f, -.14f});
  leg({-.6f, 1.2f, .14f}, {-.82f, .68f, .14f}, {-1.0f, .10f, .14f});
  q.cyl(vec3{-.86f, 1.45f, 0} * s, vec3{-1.12f, .95f, 0} * s, .07f * s, .03f * s, 6);
}

void Kit::East::flag(vec3 p, float h, vec4 uv, float yaw, float w) {  // pole with a cloth caught in the wind
  m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
  m.cyl(p, p + vec3{0, h, 0}, nr ? .06f : .09f, .035f, nr ? 8 : 4, false);
  if (nr) {
    m.st = gold();
    m.ball(p + vec3{0, h + .08f, 0}, {.11f, .11f, .11f}, 8, 5);
  }
  vec3 d = yawDir(yaw), s{-d.z, 0, d.x};
  float fh = w * .62f;
  m.st = S({1, 1, 1}, M_SIGN, .8f);
  patch(
      m, nr ? 9 : 2, nr ? 2 : 1,
      [&](float u, float v) {
        return p + vec3{0, h - fh * (1 - v) - .1f - .22f * u * u * w, 0} + d * (u * w * .96f + .04f) + s * (.13f * sinf(u * 8 + p.x + p.z) * u);
      },
      uv);
}

// Four-sided street clock, lantern post, bollards.
void Kit::East::lantern(vec3 p, float h) {  // park lamp post: fluted iron with a glass bell
  m.st = S(0x1f2a26, M_METAL, .5f, 0, .2f);
  if (!nr) {
    m.cyl(p, p + vec3{0, h - .5f, 0}, .09f, .06f, 3, false);
    m.st = lit(0xffe6b8, .35f);
    m.cyl(p + vec3{0, h - .5f, 0}, p + vec3{0, h, 0}, .13f, .19f, 4, false);
    return;
  }
  const int sg = 8;
  m.cyl(p, p + vec3{0, .55f, 0}, .19f, .12f, sg, false);
  m.cyl(p + vec3{0, .55f, 0}, p + vec3{0, h - .65f, 0}, .065f, .05f, sg, false);
  m.cyl(p + vec3{0, h - .65f, 0}, p + vec3{0, h - .5f, 0}, .06f, .15f, sg, false);
  m.st = lit(0xffe6b8, .35f);
  m.cyl(p + vec3{0, h - .5f, 0}, p + vec3{0, h - .08f, 0}, .13f, .19f, sg, false);
  m.st = S(0x1f2a26, M_METAL, .5f, 0, .2f);
  m.cyl(p + vec3{0, h - .08f, 0}, p + vec3{0, h + .12f, 0}, .22f, .06f, sg);
  k.solid(SOL_CYL, p, {.1f, 0, .1f}, 0, p.y - .3f, p.y + h, p.y + h, SF_METAL, true);
  k.emit.push_back({5, p + vec3{0, h - .3f, 0}});
}

// Basin of water with a rim that grinds. Water is solid: it is ankle deep.
void Kit::East::pool(vec3 lo, vec3 hi, const char *name, unsigned c, float rim) {
  box({lo.x, lo.y, lo.z}, {hi.x, hi.y, lo.z + rim}, granite(c), SF_CONCRETE, true, 4);
  box({lo.x, lo.y, hi.z - rim}, {hi.x, hi.y, hi.z}, granite(c), SF_CONCRETE, true, 4);
  box({lo.x, lo.y, lo.z + rim}, {lo.x + rim, hi.y, hi.z - rim}, granite(c), SF_CONCRETE, true, 4);
  box({hi.x - rim, lo.y, lo.z + rim}, {hi.x, hi.y, hi.z - rim}, granite(c), SF_CONCRETE, true, 4);
  m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
  float y = hi.y - .1f;
  m.quad({lo.x + rim, y, hi.z - rim}, {hi.x - rim, y, hi.z - rim}, {hi.x - rim, y, lo.z + rim}, {lo.x + rim, y, lo.z + rim});
  if (nr)
    for (auto &e : {std::pair<vec3, vec3>{{lo.x, hi.y, lo.z}, {hi.x, hi.y, lo.z}},
                    {{lo.x, hi.y, hi.z}, {hi.x, hi.y, hi.z}},
                    {{lo.x, hi.y, lo.z}, {lo.x, hi.y, hi.z}},
                    {{hi.x, hi.y, lo.z}, {hi.x, hi.y, hi.z}}})
      k.rail({e.first, e.second}, SF_CONCRETE, name);
}

void Kit::East::cyl(vec3 a, float h, float r0, float r1, int seg, Finish f, int surf, bool caps) {
  m.st = f;
  m.cyl(a, a + vec3{0, h, 0}, r0, r1, nr ? seg : std::max(6, seg / 3), caps);
  if (surf >= 0 && nr) k.solid(SOL_CYL, a, {std::max(r0, r1), 0, std::max(r0, r1)}, 0, a.y - .05f, a.y + h, a.y + h, surf, h < 1.2f);
}

// Hipped roof over a rectangle, with an optional flat deck of half size (fx, fz) on top.
void Kit::East::hip(float x0, float x1, float z0, float z1, float y0, float y1, float in, Finish f, float inz) {
  if (inz < 0) inz = in;
  vec3 a[4] = {{x0, y0, z1}, {x1, y0, z1}, {x1, y0, z0}, {x0, y0, z0}},
       b[4] = {{x0 + in, y1, z1 - inz}, {x1 - in, y1, z1 - inz}, {x1 - in, y1, z0 + inz}, {x0 + in, y1, z0 + inz}};
  m.st = f;
  for (int i = 0; i < 4; i++) {
    int j = (i + 1) & 3;
    m.quad(a[i], a[j], b[j], b[i]);
  }
  if (x1 - x0 > 2 * in + .1f && z1 - z0 > 2 * inz + .1f) m.quad(b[0], b[1], b[2], b[3]);
}

void Kit::East::cone(const Poly &p, float y0, vec3 top, Finish f) {
  m.st = f;
  for (size_t i = 0; i < p.size(); i++) {
    vec3 a{p[i].x, y0, p[i].y}, b{p[(i + 1) % p.size()].x, y0, p[(i + 1) % p.size()].y}, n = norm(cross(b - a, top - a));
    uint32_t v = m.vert(a, n, {0, 0});
    m.vert(b, n, {len(b - a), 0});
    m.vert(top, n, {len(b - a) * .5f, len(top - a)});
    m.tri(v, v + 1, v + 2);
  }
}

// ---- ground -----------------------------------------------------------------
// Roadway halves, sidewalks and kerb furniture of one of our blocks. The city builder's own street helpers do the paving, so the two always match.
void Kit::East::street(const Block &b, bool trees) {
  k.roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  k.walks(b, nr);
  if (!nr) return;
  Rng r(b.id + 91);
  auto side = [&](vec2 p, vec2 q, vec2 in, float yaw) {
    float L = len(q - p);
    vec2 d = norm(q - p);
    int i = 0;
    for (float s = 9; s < L - 8; s += 12.5f, i++) {
      vec2 e = p + d * s + in * .6f;
      bool no = false;
      for (vec4 &q : keep) no |= e.x > q.x && e.x < q.y && e.y > q.z && e.y < q.w;
      if (no) continue;
      if (i % 2 == 0)
        k.prop(PR_LAMP, {e.x, C, e.y}, yaw);
      else if (trees)
        k.prop(PR_TREE_A + r.i(3), {e.x + in.x * .6f, C, e.y + in.y * .6f}, r.r(0, 6));
      vec2 g = e + d * 3.4f;
      int q2 = r.i(9);
      if (s < L - 14) {
        if (q2 == 0) k.prop(PR_HYDRANT, {g.x, C, g.y}, yaw);
        if (q2 == 1) k.prop(PR_TRASH, {g.x, C, g.y});
        if (q2 == 2) k.prop(PR_MAILBOX, {g.x, C, g.y}, yaw + PI);
        if (q2 == 3)
          for (int j = 0; j < 3; j++) k.prop(PR_NEWSBOX, {g.x + d.x * j * .56f, C, g.y + d.y * j * .56f}, yaw + PI);
        if (q2 == 4) k.prop(PR_PHONE, {g.x, C, g.y}, yaw);
      }
    }
  };
  side({b.x0, b.z1}, {b.x1, b.z1}, {0, -1}, PI / 2);
  side({b.x0, b.z0}, {b.x1, b.z0}, {0, 1}, -PI / 2);
  side({b.x0, b.z0}, {b.x0, b.z1}, {1, 0}, PI);
  side({b.x1, b.z0}, {b.x1, b.z1}, {-1, 0}, 0);
}

void Kit::East::wheelRamp(vec3 p, float yaw, float L, float w, float h) {
  if (nr)
    k.kicker(p.x, p.z, yaw, L * .5f, w * .5f, h, p.y);
  else
    slope(p - yawDir(yaw) * (L * .5f), yaw, L, w, h, S(0xc49a62, M_PLY, .55f));
}

// An ordinary mid-block building: shops at the pavement, window walls above, cornice or parapet, roof clutter. shopSides: bit 0 south, 1 east, 2 north, 3
// west.
void Kit::East::plain(float x0, float x1, float z0, float z1, float h, unsigned col, int style, unsigned trim, int seed, int shopSides, float setAt,
                      float setBy) {
  Poly p = rc(x0, x1, z0, z1);
  const float g = 5.1f;
  for (int i = 0; i < 4; i++) {
    vec2 a = p[i], b = p[(i + 1) & 3];
    if (shopSides >> i & 1)
      shopRow(a, b, C, g, trim, seed * 7 + i, (shopSides >> ((i + 3) & 3) & 1) | (shopSides >> ((i + 1) & 3) & 1) * 2);
    else
      wall(a, b, C, C + g, S(col, style == 7 || style == 0 ? M_BRICK : M_STONE, .9f, 0, .6f));
  }
  solidP(p, 0, C + g);
  float y1 = setAt > 0 ? C + g + roundf((setAt - g) / 3.4f) * 3.4f : C + g + roundf((h - g) / 3.4f) * 3.4f, v0 = 6.8f;
  Finish f = face(col, style), t = S(trim, M_STONE, .8f, 0, .5f);
  std::vector<Tier> ts = {{p, y1}};
  if (setAt > 0) ts.push_back({rc(x0 + setBy, x1 - setBy, z0 + setBy, z1 - setBy), C + g + roundf((h - g) / 3.4f) * 3.4f});
  tower(ts, C + g, f, t, seed, style == 3 ? 6.4f : 0, .7f, .3f, v0);
  if (style < 2 || style == 7) cornice(ts[0].p, ts[0].y1 - 1.0f, 1.4f, .7f, t);
  const Tier &q = ts.back();
  plant(q.p[0].x, q.p[1].x, q.p[2].y, q.p[0].y, q.y1, seed);
  if (nr && style < 2) k.waterTower({lerp(x0, x1, .8f), q.y1, lerp(z0, z1, .3f)}, .9f);
}
