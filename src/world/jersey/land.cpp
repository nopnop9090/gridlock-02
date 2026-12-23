// GRIDLOCK '02 - New Jersey: the land, the cliff, the quarry

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/river/bridge.h"

// ---- New Jersey: the land ---------------------------------------------------
// Smooth-shaded patch of the land itself. nx, nz: cells. skip leaves cells out; tint picks the finish from height and slope.
void Kit::ground_mesh(float x0, float x1, float z0, float z1, int nx, int nz, const std::function<float(float, float)> &h,
                      const std::function<Finish(vec3, vec3)> &tint, const std::function<bool(float, float)> &skip) {
  MB m = mb();
  uint32_t b = (uint32_t)mesh.v.size();
  float dx = (x1 - x0) / nx, dz = (z1 - z0) / nz;
  std::vector<float> g((nx + 1) * (nz + 1));
  for (int j = 0; j <= nz; j++)
    for (int i = 0; i <= nx; i++) g[j * (nx + 1) + i] = h(x0 + i * dx, z0 + j * dz);
  auto G = [&](int i, int j) { return g[std::max(0, std::min(nz, j)) * (nx + 1) + std::max(0, std::min(nx, i))]; };
  for (int j = 0; j <= nz; j++)
    for (int i = 0; i <= nx; i++) {
      vec3 p{x0 + i * dx, G(i, j), z0 + j * dz},
          n = norm(vec3{(G(i - 1, j) - G(i + 1, j)) / (dx * (i > 0 && i < nx ? 2 : 1)), 1, (G(i, j - 1) - G(i, j + 1)) / (dz * (j > 0 && j < nz ? 2 : 1))});
      m.st = tint(p, n);
      m.vert(p, n, fabsf(n.y) > .6f ? vec2{p.x, p.z} : vec2{p.z, p.y});
    }
  for (int j = 0; j < nz; j++)
    for (int i = 0; i < nx; i++) {
      if (skip && skip(x0 + (i + .5f) * dx, z0 + (j + .5f) * dz)) continue;
      uint32_t k = b + j * (nx + 1) + i, w = nx + 1;
      m.tri(k, k + w + 1, k + 1);
      m.tri(k, k + w, k + w + 1);
    }
}

Finish Kit::earth(vec3 p, vec3 n) {
  float q = landNoise(p.x * .11f, p.z * .11f);
  return n.y < .70f   ? S(rgb(0x6e6258) * (.8f + .4f * q), M_ROCK, .95f)
         : n.y < .86f ? S(rgb(0x7a7048) * (.8f + .4f * q), M_GRASS, .95f)
                      : S(rgb(0x687a40) * (.82f + .36f * q), M_GRASS, .95f);
}

Finish Kit::dirt(vec3 p, vec3 n) {
  float q = landNoise(p.x * .15f, p.z * .15f), w = landNoise(p.x * .9f, p.z * .9f);
  int i = (int)(p.x - PIT_X0), j = (int)(p.z - PIT_Z0);
  float r = i >= 0 && j >= 0 && i < NjLand::PX && j < NjLand::PZ ? njLand().rut[j * NjLand::PX + i] : 99;
  if (r < 5.2f && n.y > .5f) return S(lerp(rgb(0x5c4026), rgb(0x7c5a36), smooth(2.6f, 5.2f, r)) * (.86f + .2f * w + .1f * q), M_ROOF, .9f);
  return n.y < .62f && r > 20 ? S(rgb(0x8a7462) * (.75f + .5f * q), M_ROCK, .95f) : S(rgb(0x9e8565) * (.70f + .3f * q + .12f * w), M_ROOF, .95f);
}  // bare rock only on the walls of the pit, not on banked earth beside the track

void Kit::grass(float x0, float x1, float z0, float z1, float y, unsigned c) {
  if (x1 - x0 < .05f || z1 - z0 < .05f) return;
  MB m = mb();
  m.st = S(c, M_GRASS, .95f);
  for (float x = x0; x < x1 - .01f; x += 45)
    for (float z = z0; z < z1 - .01f; z += 45) {
      float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
      m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
    }
}

// Level ground cut to the tile, in pieces small enough for exact depth.
void Kit::floor_(const Rect &t, const Rect &r, float y, Finish f) {
  MB m = mb();
  m.st = f;
  float x0 = std::max(r.x0, t.x0), x1 = std::min(r.x1, t.x1), z0 = std::max(r.z0, t.z0), z1 = std::min(r.z1, t.z1);
  for (float x = x0; x < x1 - .01f; x += 45)
    for (float z = z0; z < z1 - .01f; z += 45) {
      float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
      m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
    }
}

// A sign that stands free above a roof: printed in front, grey sheet metal behind.
void Kit::board(vec3 a, vec3 r, vec3 u, vec4 uv, float emis) {
  sign(a, r, u, uv, emis);
  vec3 n = norm(cross(r, u)) * .1f;
  MB m = mb();
  m.st = S(0x7c8084, M_METAL, .5f);
  m.quad(a + r - n, a - n, a + u - n, a + r + u - n);
  m.quad(a + u, a + r + u, a + r + u - n, a + u - n);
  m.quad(a - n, a, a + u, a + u - n);
  m.quad(a + r, a + r - n, a + r + u - n, a + r + u);
}

// The part of a rectangle inside the tile, as a pavement slab with solid and kerb. bed: an inner rectangle with a ground of its own.
void Kit::slabIn(const Rect &t, float x0, float x1, float z0, float z1, float y, Finish top, bool fine, const Rect *bed, Finish soil) {
  float a = std::max(x0, t.x0), b = std::min(x1, t.x1), c = std::max(z0, t.z0), d = std::min(z1, t.z1);
  if (b - a < .01f || d - c < .01f) return;
  MB m = mb();
  float lo = y - .1f, hi = y + CURB;
  if (bed) {
    const Rect &q = *bed;
    floor_(t, q, hi, soil);
    floor_(t, {x0, x1, z0, q.z0}, hi, top);
    floor_(t, {x0, x1, q.z1, z1}, hi, top);
    floor_(t, {x0, q.x0, q.z0, q.z1}, hi, top);
    floor_(t, {q.x1, x1, q.z0, q.z1}, hi, top);
  } else
    floor_(t, {x0, x1, z0, z1}, hi, top);
  m.st = S(0xa8a296, M_STONE, .8f, 0, 1);
  if (a == x0) m.quad({a, lo, c}, {a, lo, d}, {a, hi, d}, {a, hi, c});
  if (b == x1) m.quad({b, lo, d}, {b, lo, c}, {b, hi, c}, {b, hi, d});
  if (c == z0) m.quad({b, lo, c}, {a, lo, c}, {a, hi, c}, {b, hi, c});
  if (d == z1) m.quad({a, lo, d}, {b, lo, d}, {b, hi, d}, {a, hi, d});
  if (fine) solidBox({a, y - .5f, c}, {b, hi, d}, SF_CONCRETE);
}

// Asphalt with paint. A straight road along x or z on level ground, cut to the tile. gaps: junctions along it, where no lines are drawn.
void Kit::street_(const Rect &t, vec3 a, vec3 b, float hw, const std::vector<float> &gaps, bool fine) {
  bool ew = fabsf(b.x - a.x) > fabsf(b.z - a.z);
  float lo = ew ? std::min(a.x, b.x) : std::min(a.z, b.z), hi = ew ? std::max(a.x, b.x) : std::max(a.z, b.z), c = ew ? a.z : a.x, y = a.y,
        t0 = std::max(lo, ew ? t.x0 : t.z0), t1 = std::min(hi, ew ? t.x1 : t.z1), s0 = std::max(c - hw, ew ? t.z0 : t.x0),
        s1 = std::min(c + hw, ew ? t.z1 : t.x1);
  if (t1 - t0 < .01f || s1 - s0 < .01f) return;
  MB m = mb();
  m.st = S(0x434345, M_ASPHALT, .9f);
  if (ew)
    m.quad({t0, y, s1}, {t1, y, s1}, {t1, y, s0}, {t0, y, s0});
  else
    m.quad({s0, y, t1}, {s1, y, t1}, {s1, y, t0}, {s0, y, t0});
  if (!fine || c < (ew ? t.z0 : t.x0) || c >= (ew ? t.z1 : t.x1)) return;
  auto ln = [&](float o, float q0, float q1, float w, unsigned col) {
    if (q1 - q0 < .05f) return;
    if (ew)
      line(q0, c + o, q1, c + o, w, col, y + .012f);
    else
      line(c + o, q0, c + o, q1, w, col, y + .012f);
  };
  std::vector<float> g = gaps;
  std::sort(g.begin(), g.end());
  float from = lo;
  g.push_back(1e9f);
  for (float q : g) {
    float e = std::min(hi, q - hw - 5.2f), s = std::max(from, t0), f = std::min(e, t1);
    if (hw < 10) {
      ln(-.14f, s, f, .1f, 0xd8a81c);
      ln(.14f, s, f, .1f, 0xd8a81c);
      ln(-hw + .35f, s, f, .09f, 0xe0dccf);
      ln(hw - .35f, s, f, .09f, 0xe0dccf);
    }
    if (q > 1e8f) break;
    for (float sd : {-1.f, 1.f}) {
      float zc = q + sd * (hw + 2.4f);
      if (zc < t0 || zc >= t1 || zc < lo || zc > hi) continue;
      for (float o = -hw + .6f; o < hw; o += 1.15f)
        if (ew)
          line(zc - 1.4f, c + o, zc + 1.4f, c + o, .5f, 0xe0dccf, y + .012f);
        else
          line(c + o, zc - 1.4f, c + o, zc + 1.4f, .5f, 0xe0dccf, y + .012f);
      float st = zc + sd * 2.2f, side = ew ? sd : -sd;
      float u0 = side > 0 ? .3f : -hw + .4f, u1 = side > 0 ? hw - .4f : -.3f;
      if (ew)
        line(st, c + u0, st, c + u1, .35f, 0xe0dccf, y + .012f);
      else
        line(c + u0, st, c + u1, st, .35f, 0xe0dccf, y + .012f);
    }
    from = q + hw + 5.2f;
  }
}

// Jersey-side fittings: a wooden pole with cross-arm, transformer and street lamp; wires run to the next one.
void Kit::utility(vec3 p, float yaw, bool lampOn, int seed) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x5a4632, M_WOOD, .9f, 0, .8f);
  m.cyl({0, -.3f, 0}, {0, 9.4f, 0}, .17f, .12f, 8);
  m.box({0, 8.6f, 0}, {.06f, .07f, 1.15f});
  m.box({0, 7.7f, 0}, {.05f, .06f, .8f});
  m.st = S(0x8a9a94, M_PLAIN, .4f);
  for (float z : {-1.0f, -.45f, .45f, 1.0f}) m.cyl({0, 8.66f, z}, {0, 8.84f, z}, .04f, .03f, 6);
  if (seed % 4 == 0) {
    m.st = S(0x7a8284, M_METAL, .5f);
    m.cyl({.32f, 6.4f, 0}, {.32f, 7.4f, 0}, .24f, .24f, 12);
  }
  if (lampOn) {
    m.st = S(0x8a9092, M_METAL, .5f);
    m.tube({{0, 6.9f, 0}, {.8f, 7.6f, 0}, {1.9f, 7.8f, 0}}, .035f, 6);
    m.box({2.2f, 7.8f, 0}, {.36f, .07f, .15f});
    m.st = S(0xffd8a0, M_GLOW, .5f, .5f);
    m.box({2.24f, 7.72f, 0}, {.26f, .02f, .1f});
    emit.push_back({6, xform(m.X, {2.24f, 7.7f, 0})});
  }
  solid(SOL_CYL, p, {.17f, 0, .17f}, 0, p.y - .3f, p.y + 9, p.y + 9, SF_WOOD, true);
}

void Kit::poleLine(const Rect &t, vec3 a, vec3 b, float yaw, int seed, const std::vector<float> &gaps) {
  vec3 d = norm(b - a);
  float L = len(b - a), step = 31;
  int n = (int)(L / step);
  vec3 r = yawDir(yaw), s{-r.z, 0, r.x};
  for (int i = 0; i < n; i++) {
    vec3 p = a + d * ((i + .5f) * L / n), q = p + d * (L / n);
    if (!t.has(p.x, p.z)) continue;
    float c = fabsf(d.x) > .5f ? p.x : p.z;
    bool hit = false;
    for (float g : gaps) hit |= fabsf(c - g) < 9;
    if (!hit)
      utility(p, yaw, i % 2 == 0, seed + i);
    else
      continue;
    if (i + 1 < n) {
      float c2 = fabsf(d.x) > .5f ? q.x : q.z;
      bool h2 = false;
      for (float g : gaps) h2 |= fabsf(c2 - g) < 9;
      if (h2) q = q + d * (L / n);
      for (float z : {-1.f, -.45f, .45f, 1.f}) wire(sag(p + s * z + vec3{0, 8.84f, 0}, q + s * z + vec3{0, 8.84f, 0}, .5f, 6), .012f);
      wire(sag(p + vec3{0, 6.6f, 0}, q + vec3{0, 6.6f, 0}, .55f, 6), .03f);
    }
  }
}

// ---- cliff and bank ---------------------------------------------------------
// Upright basalt columns in front of the brink: six-sided posts whose tops step down toward the river.
void Kit::columns(const Rect &t, bool fine) {
  float z0 = std::max(t.z0, -1500.f), z1 = std::min(t.z1, 1200.f);
  const float step = fine ? 2.3f : 3.9f;
  for (float z = floorf(z0 / step) * step; z < z1; z += step) {
    if (z < z0) continue;
    if (cliffFace(z) < 6) continue;
    int rows = fine ? 3 : 1;
    for (int k = 0; k < rows; k++) {
      uint32_t hs = (uint32_t)((int)(z * 13.7f) * 7919 + k * 104729);
      Rng r((int)(hs & 0x7fffffff));
      float zc = z + r.r(-.5f, .5f), xb = brink(zc), x = xb + .7f + k * 1.55f + r.r(-.3f, .5f), base = terrainY(x + 1.6f, zc) - 1.5f;
      if (fabsf(zc - BR_Z) < 15 && x > BR_X2 - 6) continue;
      float drop = k == 0 ? r.r(.06f, 1.1f) : k == 1 ? r.r(1.5f, 9) : r.r(8, 18), top = NJ_Y - drop - (r.chance(.10f) ? r.r(1, 5) : 0);
      if (top < base + 1.4f) continue;
      if (hitsRoad(x, zc, 1.9f)) continue;
      float R0 = (fine ? 1.35f : 2.3f) * r.r(.85f, 1.15f), a0 = r.r(0, 1), sh = r.r(.72f, 1.12f);
      vec3 c = rgb(r.chance(.25f) ? 0x7a6250 : 0x6f665e) * sh;
      MB m = mb();
      const int N = fine ? 6 : 4;
      Poly p;
      for (int i = 0; i < N; i++) {
        float a = a0 + TAU * i / N;
        p.push_back({x + cosf(a) * R0, zc + sinf(a) * R0});
      }
      for (int i = 0; i < N; i++) {
        vec2 u = p[i], v = p[(i + 1) % N];
        float mx = (u.x + v.x) * .5f - x;
        if (mx < -R0 * .5f) continue;
        m.st = S(c * (.9f + .2f * r.f()), M_ROCK, .95f);
        m.quad({v.x, base, v.y}, {u.x, base, u.y}, {u.x, top, u.y}, {v.x, top, v.y});
      }
      m.st = k == 0 && r.chance(.8f) ? S(0x687a40, M_GRASS, .95f) : S(c * 1.12f, M_ROCK, .95f);
      uint32_t i0 = 0;
      for (int i = 0; i < N; i++) {
        vec2 u = p[N - 1 - i];
        uint32_t v = m.vert({u.x, top, u.y}, {0, 1, 0}, {u.x, u.y});
        if (!i) i0 = v;
      }
      for (int i = 1; i + 1 < N; i++) m.tri(i0, i0 + i, i0 + i + 1);
      if (fine) solidPoly(p, base, top, SF_CONCRETE);
    }
  }
}

bool Kit::hitsRoad(float x, float z, float r) {
  if (z < -90 || z > 240) return false;
  static const Way w(cliffRoad());
  return w.dist({x, 0, z}) < NJ_HW + r;
}

void Kit::bank(const Rect &t, bool fine) {
  if (t.x1 < NjLand::CX0 || t.x0 > NJ_SHORE) return;
  const float xa = NjLand::CX0, xb = -1308, z0 = t.z0, z1 = t.z1;
  auto H = [](float x, float z) {
    float y = terrainY(std::min(x, -1306.1f), z);
    return hitsRoad(x, z, .6f) ? y - .14f : y;
  };
  const float g0 = NjLand::CZ0 + 2 * floorf((z0 - NjLand::CZ0) * .5f), g1 = NjLand::CZ0 + 2 * ceilf((z1 - NjLand::CZ0) * .5f);
  ground_mesh(
      xa, xb, fine ? g0 : z0, fine ? g1 : z1, fine ? 39 : 13, fine ? (int)roundf((g1 - g0) * .5f) : 15,
      [&](float x, float z) {
        if (x < NJ_TOP + 1 && fabsf(z - BR_Z) < BR_OUT + .3f) return std::min(H(x, z), NJ_Y - .08f);
        return x < NjLand::CX0 + .5f ? NJ_Y : H(x, z);
      },
      earth);
  columns(t, fine);  // under the end of the bridge road
  {
    MB m = mb();
    const float st = fine ? 2.f : 9.f;
    for (float z = std::max(fine ? g0 : z0, -90.f); z < std::min(z1, 240.f) - .01f; z += st) {
      float a = terrainY(-1308.02f, z), b = terrainY(-1308.02f, z + st);
      if (std::max(a, b) < NJ_LOW + .15f) continue;
      m.st = S(0x8a7e70, M_STONE, .95f, 0, .7f);
      m.quad({-1308, NJ_LOW - .2f, z + st}, {-1308, NJ_LOW - .2f, z}, {-1308, a + .05f, z}, {-1308, b + .05f, z + st});
      if (fine) solidBox({-1308.5f, NJ_LOW - 1, z}, {-1308, std::max(a, b) + .05f, z + st}, SF_CONCRETE);
    }
  }  // retaining wall behind River Road
  // cliff road and its walls
  if (t.meets(-1430, -1290, -60, 230)) {
    Way w(cliffRoad());
    size_t n = w.p.size() - 1;
    const Finish st = S(0x8a7e70, M_STONE, .95f, 0, .7f), cp = S(0xa89c8a, M_STONE, .85f, 0, 1);
    std::vector<vec3> rl[2];
    auto flush = [&](int e) {
      if (rl[e].size() > 1) rail(rl[e], SF_CONCRETE, "Cliff Road Wall");
      rl[e].clear();
    };
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
      if (!t.has(c.x, c.z) || c.x < NJ_AV[0] + NJ_HW || c.x > RIVER_RD - NJ_HW + .5f) {
        flush(0);
        flush(1);
        continue;
      }
      ribbon(w, i, i + 1, -NJ_HW, NJ_HW, .006f, S(0x434345, M_ASPHALT, .9f));
      if (c.x < NjLand::CX0) continue;
      for (int e = 0; e < 2; e++) {
        float s = e ? 1 : -1;
        vec3 q0 = w.off(i, s * (NJ_HW + .55f)), q1 = w.off(i + 1, s * (NJ_HW + .55f)), out = c + (w.s[i] + w.s[i + 1]) * (.5f * s * (NJ_HW + 4.5f));
        float y = terrainY(out.x, out.z);
        if (c.x > -1312 && fabsf(c.z + 40) < 14) {
          if (fine) flush(e);
          continue;
        }
        bool up = y > c.y + 1.2f, dn = y < c.y - .5f;
        float h = up ? std::min(y - c.y + .4f, 3.2f) : dn || w.s[i].y != 0 ? .85f : .3f;
        Way g({q0, q1});
        wall(g, 0, 1, 0, .5f, -1.2f, h, st, cp);
        if (!fine) continue;
        slope(q0, q1, .25f, 1.2f, h, SF_CONCRETE, h < 1, .05f);
        if (h < 1) {
          if (rl[e].empty()) rl[e].push_back(q0 + vec3{0, h + .01f, 0});
          rl[e].push_back(q1 + vec3{0, h + .01f, 0});
        } else
          flush(e);
      }
    }
    flush(0);
    flush(1);
    if (fine) {
      auto in = [&](float s) {
        vec3 c = w.at(s);
        return t.has(c.x, c.z) && c.x > NJ_AV[0] + 12 && c.x < RIVER_RD - 12;
      };
      for (float s = 10; s < w.len_ - 12; s += 6)
        if (in(s) && in(s + 6)) {
          for (float o : {-.14f, .14f}) stripe(w, s, s + 6, o, .1f, 0xd8a81c);
          for (float o : {-6.1f, 6.1f}) stripe(w, s, s + 6, o, .09f, 0xe0dccf);
        }
      for (float s = 46; s < w.len_ - 30; s += 34)
        if (in(s)) {
          vec3 d, c = w.at(s, &d);
          vec3 r = norm(vec3{-d.z, 0, d.x});
          vec3 q = c + r * (NJ_HW + .55f);
          prop(PR_LAMP, {q.x, c.y - .1f, q.z}, atan2f(-r.z, -r.x));
        }
      for (float s : {w.len_ * .30f, w.len_ * .55f})
        if (in(s)) {
          vec3 d, c = w.at(s, &d), r = norm(vec3{-d.z, 0, d.x}), q = c + r * (NJ_HW + .2f);
          MB m = mb();
          m.st = S(0x9aa0a2, M_METAL, .5f);
          m.cyl(q, q + vec3{0, 2.2f, 0}, .035f, .035f, 6);
          vec3 f = norm(flat(d));
          decal(m, q + vec3{0, 2.0f, 0} - f * .06f - r * .55f, r * 1.1f, {0, 1.1f, 0}, tRoad[0]);
        }
    }
  }
  // low bank: river road, its verges and the bulkhead
  float sz0 = z0, sz1 = z1;
  const float R = RIVER_RD;
  MB m = mb();
  auto strip_ = [&](float x0, float x1, float a, float b, Finish f, float y) {
    a = std::max(a, sz0);
    b = std::min(b, sz1);
    if (b - a < .01f) return;
    m.st = f;
    m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
  };
  const float ZN = -1000, ZS = 560;
  const Finish gr = S(0x687a40, M_GRASS, .95f), pv = S(0xaca496, M_SIDEWALK, .9f);
  street_(t, {R, NJ_LOW, ZN - 7}, {R, NJ_LOW, ZS + 7}, NJ_HW, {-40, ZS}, fine);
  strip_(-1308, NJ_SHORE, -3000, ZN - 7, gr, NJ_LOW);
  strip_(-1308, NJ_SHORE, ZS + 7, 3000, gr, NJ_LOW);
  strip_(-1308, R - NJ_HW, ZN - 7, ZS + 7, gr, NJ_LOW);
  strip_(R + NJ_HW, NJ_SHORE, ZN - 7, YARD_Z0, gr, NJ_LOW - .01f);
  strip_(R + NJ_HW, NJ_SHORE, YARD_Z0, ZS + 7, S(0x4c4c4e, M_ASPHALT, .95f), NJ_LOW);
  slabIn(t, R + NJ_HW, R + NJ_HW + 2.6f, ZN + 8, ZS - 7, NJ_LOW, pv, fine);
  m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
  if (!onFill(NJ_SHORE + 1, (z0 + z1) * .5f)) {
    float a = z0, b = z1;
    if (a < YARD_Z0 && b > YARD_Z0) b = YARD_Z0;
    m.quad({NJ_SHORE, RIVERBED, b}, {NJ_SHORE, RIVERBED, a}, {NJ_SHORE, NJ_LOW, a}, {NJ_SHORE, NJ_LOW, b});
    if (fine) solidBox({NJ_SHORE - 1.2f, RIVERBED, a}, {NJ_SHORE, NJ_LOW, b}, SF_CONCRETE);
  }
  const vec3 rd{R + 6.5f, NJ_LOW, ZN - 6};
  if (t.has(rd.x, rd.z)) {  // the road's northern end: a turning circle, a rail to sit on and a view of the bridge from below
    m.st = S(0x434345, M_ASPHALT, .9f);
    int n = fine ? 32 : 12;
    for (int i = 0; i < n; i++) {
      float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
      m.quad(rd + yawDir(a) * 13 + vec3{0, .012f, 0}, rd + vec3{0, .012f, 0}, rd + vec3{0, .012f, 0}, rd + yawDir(b) * 13 + vec3{0, .012f, 0});
    }
    if (fine) {
      std::vector<vec3> g;
      for (int i = 0; i <= 16; i++) g.push_back(rd + yawDir(-PI * .82f + PI * .98f * i / 16) * 13.3f);
      Way w(g);
      wall(w, 0, w.p.size() - 1, 0, .2f, -.2f, .42f, S(0x6a5238, M_WOOD, .9f), S(0x7a6248, M_WOOD, .9f));
      for (size_t i = 0; i + 1 < g.size(); i++) slope(g[i], g[i + 1], .1f, .2f, .42f, SF_WOOD, true, .02f);
      for (vec3 &v : g) v.y += .43f;
      rail(g, SF_WOOD, "Dead End Timber");
      prop(PR_BENCH, rd + vec3{8, 0, -15.5f}, -PI / 2);
      prop(PR_LAMP, rd + vec3{0, 0, -14.4f}, PI / 2);
      prop(PR_TRASH, rd + vec3{11, 0, -13.5f}, 0);
      decal(m, {R - 9.2f, NJ_LOW + 2.1f, ZN + 14}, {1.0f, 0, 0}, {0, 1.0f, 0}, tRoad[0]);
      m.st = S(0x9aa0a2, M_METAL, .5f);
      m.cyl({R - 8.7f, NJ_LOW, ZN + 13.9f}, {R - 8.7f, NJ_LOW + 2.2f, ZN + 13.9f}, .035f, .035f, 6);
    }
  }
  for (int i = 0; i < 46; i += fine ? 1 : 3) {
    Rng q(i * 977 + (int)z0 * 5 + 7);
    float x = q.r(-1368, -1313), z = q.r(z0, z1), y = terrainY(x, z);
    if (hitsRoad(x, z, 3.2f) || (y > 12 && terrainN(x, z).y < .5f) || fabsf(z - BR_Z) < 18) continue;
    if (q.chance(.6f))
      grove(x, y - .3f, z, q.r(5, 9), fall(q), i + (int)z, fine);
    else if (fine)
      foliage(m, {x, y + .4f, z}, {1.1f, .6f, 1.1f}, 26, q, .26f);
  }
  if (!fine) {
    for (float z = z0 + 20; z < z1; z += 32)
      if (z > ZN + 24 && z < ZS - 14 && fabsf(z + 26) > 12) {
        Rng q((int)z);
        grove(R - NJ_HW - 2.2f, NJ_LOW, z, 7.5f, fall(q), (int)z & 1023, false);
      }
    return;
  }
  Rng r((int)z0 * 3 + 11);
  for (float z = z0; z < z1; z += 1.5f) {
    if (z > YARD_Z0 - 1 && z < YARD_Z1) continue;
    float s = r.r(.5f, 1.2f);
    m.st = S(rgb(0x7a7268) * r.r(.7f, 1.15f), M_ROCK, .95f);
    m.ball({NJ_SHORE + r.r(.2f, 1.8f), WATER_Y + r.r(-.5f, .9f), z}, {s, s * .7f, s}, 6, 4);
  }  // riprap
  for (float z = ceilf(z0 / 60) * 60; z < z1; z += 60)
    if (z < YARD_Z0 - 4 || z > YARD_Z1 + 4) ladder({NJ_SHORE + 1.6f, WATER_Y, z + 13}, 0, NJ_LOW - WATER_Y);
  for (float z = z0 + 6; z < z1; z += 32)
    if (z > ZN + 10 && z < ZS - 14 && fabsf(z + 40) > 12) {
      prop(PR_LAMP, {R + NJ_HW + .5f, NJ_LOW, z}, PI);
      if (z > ZN + 24) grove(R - NJ_HW - 2.2f, NJ_LOW, z + 14, r.r(6, 9), fall(r), (int)(z * 7) & 1023, true);
    }
}

// Woods on level ground, with clearings full of brambles.
void Kit::woods(const Rect &t, float x0, float x1, float z0, float z1, float y, float gap, bool fine) {
  if (!t.meets(x0, x1, z0, z1)) return;
  float k = fine ? gap : gap * 1.35f;
  for (float x = x0; x < x1; x += k)
    for (float z = z0; z < z1; z += k) {
      Rng r((int)(x * 31) * 1009 + (int)(z * 17));
      float a = x + r.r(0, k), b = z + r.r(0, k);
      const float wild = landNoise(a * .035f + 7, b * .035f);
      if (!t.has(a, b) || a >= x1 || b >= z1 || inPit(a, b)) continue;
      if (wild < .36f) {
        if (fine) {
          MB m = mb();
          foliage(m, {a, y + .5f, b}, {1.5f, .7f, 1.5f}, 30, r, .24f, .1f);
        }
        continue;
      }
      grove(a, y, b, r.r(5.5f, 9) + wild * 6, fall(r), (int)(a * 3 + b * 5) & 4095, fine);
    }
}

// ---- the quarry with its dirt track -----------------------------------------
void Kit::quarry(const Rect &t, bool fine) {
  float a = std::max(t.x0, PIT_X0), b = std::min(t.x1, PIT_X1), c = std::max(t.z0, PIT_Z0), d = std::min(t.z1, PIT_Z1);
  if (b - a < .5f || d - c < .5f) return;
  float g = fine ? 1.f : 6.f;
  ground_mesh(
      a, b, c, d, std::max(1, (int)roundf((b - a) / g)), std::max(1, (int)roundf((d - c) / g)),
      [](float x, float z) { return njLand().pitY(std::min(x, PIT_X1 - .01f), std::min(z, PIT_Z1 - .01f)); }, dirt);
  if (!fine) return;
  Rng r((int)(a + c * 7));
  MB m = mb();
  const auto &C = njCourse();
  auto nearTrack = [&](float x, float z) {
    float q = 1e9f;
    for (size_t i = 0; i < C.p.size(); i += 4) q = std::min(q, (C.p[i].x - x) * (C.p[i].x - x) + (C.p[i].z - z) * (C.p[i].z - z));
    return sqrtf(q);
  };
  auto Y = [](float x, float z) { return terrainY(x, z); };
  for (size_t i = 0; i < C.gate.size(); i++) {
    vec2 q = C.gate[i];
    if (!t.has(q.x, q.y)) continue;
    size_t k = 0;
    float bd = 1e9f;
    for (size_t j = 0; j < C.p.size(); j++) {
      float e = len(vec2{C.p[j].x, C.p[j].z} - q);
      if (e < bd) {
        bd = e;
        k = j;
      }
    }
    vec3 f = norm(flat(C.p[(k + 2) % C.p.size()] - C.p[k])), s{-f.z, 0, f.x};
    for (float o : {-5.2f, 5.2f}) {
      vec3 p = C.p[k] + s * o;
      p.y = Y(p.x, p.z);
      m.st = S(i ? 0xe8b01a : 0xd8301f, M_PLAIN, .5f);
      m.cyl(p, p + vec3{0, i ? 1.6f : 5.f, 0}, i ? .16f : .1f, i ? .10f : .1f, 10);
      if (!i) solid(SOL_CYL, p, {.1f, 0, .1f}, 0, p.y, p.y + 5, p.y + 5, SF_METAL, true);
    }
    if (!i) {
      vec3 A = C.p[k] - s * 5.2f, B = C.p[k] + s * 5.2f;
      A.y = B.y = PIT_Y + 4.0f;
      roadSignBoard(A, B - A, 1.3f, tRoad[1], .08f);
      roadSignBoard(B + f * .1f, A - B, 1.3f, tRoad[1], .08f);
      m.st = S(0xf0ece2, M_PAINT, .8f);
      for (int u = 0; u < 8; u++)
        for (int v = 0; v < 2; v++)
          if ((u + v) & 1) {
            vec3 o = C.p[k] - s * 4 + s * (float)u + f * (float)v;
            o.y = PIT_Y + .13f;
            m.quad(o, o + s, o + s + f, o + f);
          }
    }
  }
  // tyre walls on the outside of the bends, hay bales, spectators' bank, a start hut and machines
  for (size_t i = 0; i + 40 < C.p.size(); i += 30) {
    vec3 u = norm(flat(C.p[i + 6] - C.p[i])), v = norm(flat(C.p[i + 30] - C.p[i + 24]));
    float tn = cross(u, v).y;
    if (fabsf(tn) < .35f) continue;
    vec3 q = C.p[i + 15], o = norm(vec3{-u.z, 0, u.x} + vec3{-v.z, 0, v.x}) * (tn > 0 ? 9.4f : -9.4f) + q;
    if (!t.has(o.x, o.z) || nearTrack(o.x, o.z) < 7) continue;
    o.y = Y(o.x, o.z);
    float yaw = r.r(0, 3);
    m.X = mAt(o, yaw);
    for (int k = 0; k < 5; k++)
      for (int h = 0; h < 2; h++) {
        m.st = S(h ? 0x1c1c1e : 0x242426, M_RUBBER, .95f);
        m.cyl({(k - 2) * .66f, h * .26f, 0}, {(k - 2) * .66f, h * .26f + .25f, 0}, .33f, .33f, 12);
      }
    m.X = mat4();
    solid(SOL_BOX, o, {1.65f, 0, .34f}, yaw, o.y, o.y + .5f, o.y + .5f, SF_DIRT, true);
  }
  for (int i = 0; i < 90; i++) {
    float x = r.r(a, b), z = r.r(c, d), y = Y(x, z);
    vec3 n = terrainN(x, z);
    if (nearTrack(x, z) < 6.5f || fabsf(x - (PIT_X0 + 12)) < 8) continue;
    float s = r.r(.3f, 1.3f);
    if (n.y > .8f && r.chance(.3f)) {
      foliage(m, {x, y + .3f, z}, {.8f, .5f, .8f}, 20, r, .22f);
      continue;
    }
    m.st = S(rgb(0x8a7462) * r.r(.7f, 1.1f), M_ROCK, .95f);
    m.ball({x, y + s * .2f, z}, {s, s * .7f, s * r.r(.7f, 1.2f)}, 7, 5);
    if (s > .7f) solid(SOL_CYL, {x, 0, z}, {s * .75f, 0, s * .75f}, 0, y - 1, y + s * .7f, y + s * .7f, SF_CONCRETE, true);
  }
  if (t.has(-1700, 556)) digger({-1700, Y(-1700, 556), 556}, .7f);
  if (t.has(-1660, 740)) digger({-1628, Y(-1628, 742), 742}, 3.6f);
}

void Kit::digger(vec3 p, float yaw) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x24262a, M_RUBBER, .9f);
  for (float z : {-1.25f, 1.25f}) m.roundBox({0, .5f, z}, {2.1f, .5f, .38f}, .3f);
  m.st = S(0xe0a21c, M_CARPAINT, .5f);
  m.box({-.5f, 1.7f, 0}, {1.9f, .7f, 1.3f});
  m.box({.8f, 2.5f, -.75f}, {.75f, .85f, .55f});
  m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
  m.box({.82f, 2.7f, -.75f}, {.77f, .5f, .57f});
  m.st = S(0xe0a21c, M_CARPAINT, .5f);
  strut(m, {1.2f, 1.9f, .4f}, {4.4f, 5.0f, .4f}, .4f, .6f, true);
  strut(m, {4.4f, 5.0f, .4f}, {6.4f, 2.2f, .4f}, .32f, .42f, true);
  m.st = S(0x55585a, M_METAL, .6f);
  plate(m, {6.0f, 1.2f, 1.1f}, {7.2f, 1.6f, 1.1f}, {7.2f, 1.6f, -.3f}, {6.0f, 1.2f, -.3f}, .7f);
  solid(SOL_BOX, p, {2.4f, 0, 1.6f}, yaw, p.y, p.y + 2.4f, p.y + 2.4f, SF_METAL);
}
