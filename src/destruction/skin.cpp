// GRIDLOCK '02 - what the surface of the city is made of, for those who hit it
#include "skin.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float CELL = 4, TOP = 46;  // nobody shoots at what is higher up than that
struct Win {
  float w, y0, y1, dep;
};
// The same numbers as WR in scene_1.frag.glsl: half width, sill, head, depth of the reveal of the windows of an M_FACADE
const Win WR[8] = {{.62f, .90f, 2.75f, .15f}, {.74f, .85f, 2.85f, .24f}, {1.34f, .95f, 2.45f, .07f}, {.72f, .72f, 2.92f, .34f},
                   {1.34f, .62f, 3.04f, .50f}, {1.46f, .98f, 3.18f, .06f}, {1.30f, .72f, 3.02f, .20f}, {.70f, .90f, 2.80f, .20f}};
bool glassy(int m) { return m == M_SHOPWIN || m == M_WINDOW || m == M_PANE || m == M_FACADE || m == M_CURTAIN || m == M_SCREEN; }

// Where on the triangle's plane the texture coordinates are q
vec3 place(const Skin::Tri &t, vec2 q) {
  const float det = t.ue.x * t.uf.y - t.ue.y * t.uf.x;
  if (fabsf(det) < 1e-9f) return t.a;
  const float x = q.x - t.u.x, y = q.y - t.u.y, s = (x * t.uf.y - y * t.uf.x) / det, r = (y * t.ue.x - x * t.ue.y) / det;
  return t.a + t.e * s + t.f * r;
}
void sheet(const Skin::Tri &t, vec2 lo, vec2 hi, vec3 n, Pane &o) {
  const vec3 a = place(t, lo), b = place(t, {hi.x, lo.y}), c = place(t, {lo.x, hi.y});
  o.o = (b + c) * .5f;
  o.n = n;
  o.t = norm(cross(vec3{0, 1, 0}, n));
  o.hw = len(b - a) * .5f;
  o.hh = len(c - a) * .5f;
  o.mat = t.mat;
}
}  // namespace

bool glassAt(const Skin::Tri &q, float s, float t, vec3 n, Pane &o) {
  if (!glassy(q.mat)) return false;
  const vec2 uv{q.u.x + q.ue.x * s + q.uf.x * t, q.u.y + q.ue.y * s + q.uf.y * t};
  if (q.mat == M_FACADE) {
    if (fabsf(n.y) > .7f) return false;
    const Win &w = WR[(q.par * 8 + 127) / 255 & 7];
    const float cx = floorf(uv.x / 3.2f) * 3.2f, cy = floorf(uv.y / 3.4f) * 3.4f, x = uv.x - cx - 1.6f, y = uv.y - cy;
    if (fabsf(x) > w.w || y < w.y0 || y > w.y1) return false;
    sheet(q, {cx + 1.6f - w.w, cy + w.y0}, {cx + 1.6f + w.w, cy + w.y1}, n, o);
    return true;
  }
  if (q.mat == M_CURTAIN) {
    if (fabsf(n.y) > .7f) return false;
    const float cx = floorf(uv.x / 1.6f) * 1.6f, cy = floorf(uv.y / 3.9f) * 3.9f, y = uv.y - cy;
    sheet(q, {cx + .04f, cy + (y < .98f ? .06f : 1.02f)}, {cx + 1.56f, cy + (y < .98f ? .95f : 3.87f)}, n, o);
    return true;
  }
  // one quad, one sheet: half of it has the same bounds as the whole
  const vec3 T = fabsf(n.y) > .7f ? vec3{1, 0, 0} : norm(cross(vec3{0, 1, 0}, n)), U = cross(n, T);
  float a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f;
  for (vec3 e : {vec3{0, 0, 0}, q.e, q.f}) {
    const float a = dot(e, T), b = dot(e, U);
    a0 = std::min(a0, a), a1 = std::max(a1, a), b0 = std::min(b0, b), b1 = std::max(b1, b);
  }
  if (q.mat == M_SHOPWIN && a1 - a0 > 2.85f) {  // bars every two metres hold the front of a shop
    const int k = std::max(1, (int)roundf((a1 - a0) / 1.9f));
    const float w = (a1 - a0) / k, x = dot(q.e * s + q.f * t, T) - a0;
    const int i = std::max(0, std::min(k - 1, (int)(x / w)));
    a1 = a0 + w * (i + 1);
    a0 += w * i;
  }
  o.o = q.a + T * ((a0 + a1) * .5f) + U * ((b0 + b1) * .5f);
  o.n = n;
  o.t = T;
  o.hw = (a1 - a0) * .5f;
  o.hh = (b1 - b0) * .5f;
  o.mat = q.mat;
  return true;
}

bool Skin::one(const Tri &q, vec3 o, vec3 d, SkinHit &h) {
  const vec3 P = cross(d, q.f);
  const float det = dot(q.e, P);
  if (fabsf(det) < 1e-9f) return false;
  const float inv = 1 / det;
  const vec3 T = o - q.a;
  const float s = dot(T, P) * inv;
  if (s < -1e-4f || s > 1.0001f) return false;
  const vec3 Q = cross(T, q.e);
  const float r = dot(d, Q) * inv;
  if (r < -1e-4f || s + r > 1.0001f) return false;
  const float t = dot(q.f, Q) * inv;
  if (t < 1e-3f || t >= h.t) return false;
  h.t = t;
  h.p = o + d * t;
  h.n = norm(cross(q.e, q.f));
  if (dot(h.n, d) > 0) h.n = -h.n;
  h.mat = q.mat;
  h.par = q.par / 255.f;
  h.col = {q.c[0] / 255.f, q.c[1] / 255.f, q.c[2] / 255.f};
  h.glass = glassAt(q, s, r, h.n, h.pane);
  return true;
}

void Skin::add(std::vector<Tri> &to, const Mesh &m, float small) {
  for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
    const Vtx &a = m.v[m.i[k]], &b = m.v[m.i[k + 1]], &c = m.v[m.i[k + 2]];
    const uint8_t w = a.m[0];
    if (w == M_LEAF || w == M_GLOW || w == M_PAINT || w == M_WATER || w == M_RIVER || w == M_CARPAINT) continue;
    Tri t;
    t.a = a.p, t.e = b.p - a.p, t.f = c.p - a.p;
    if (std::min(a.p.y, std::min(b.p.y, c.p.y)) > TOP) continue;
    if (std::max(sqlen(t.e), std::max(sqlen(t.f), sqlen(t.f - t.e))) < small * small) continue;
    t.u = a.uv, t.ue = b.uv - a.uv, t.uf = c.uv - a.uv;
    for (int j = 0; j < 3; j++) t.c[j] = a.c[j];
    t.mat = w;
    t.par = a.m[3];
    to.push_back(t);
  }
}

void Skin::build(const Mesh &solid, const Mesh &glass, float X0, float Z0, float X1, float Z1) {
  tri.clear();
  add(tri, solid, .30f);
  add(tri, glass, .30f);
  tri.shrink_to_fit();
  x0 = X0 - 8, z0 = Z0 - 8;
  nx = std::max(1, (int)ceilf((X1 - X0 + 16) / CELL));
  nz = std::max(1, (int)ceilf((Z1 - Z0 + 16) / CELL));
  auto cells = [&](const Tri &t, auto &&fn) {
    const vec3 b = t.a + t.e, c = t.a + t.f;
    const int a0 = std::max(0, std::min(nx - 1, (int)((std::min({t.a.x, b.x, c.x}) - x0) / CELL))),
              a1 = std::max(0, std::min(nx - 1, (int)((std::max({t.a.x, b.x, c.x}) - x0) / CELL))),
              b0 = std::max(0, std::min(nz - 1, (int)((std::min({t.a.z, b.z, c.z}) - z0) / CELL))),
              b1 = std::max(0, std::min(nz - 1, (int)((std::max({t.a.z, b.z, c.z}) - z0) / CELL)));
    for (int j = b0; j <= b1; j++)
      for (int i = a0; i <= a1; i++) fn(j * nx + i);
  };
  at.assign((size_t)nx * nz + 1, 0);
  for (const Tri &t : tri) cells(t, [&](int c) { at[c + 1]++; });
  for (size_t i = 1; i < at.size(); i++) at[i] += at[i - 1];
  ix.resize(at.back());
  std::vector<uint32_t> w(at.begin(), at.end() - 1);
  for (size_t k = 0; k < tri.size(); k++) cells(tri[k], [&](int c) { ix[w[c]++] = (uint32_t)k; });
}

bool Skin::ray(vec3 o, vec3 d, float range, SkinHit &h) const {
  if (tri.empty()) return false;
  h.t = std::min(h.t, range);
  // the part of the ray above this tile's cells
  float a = 0, b = h.t;
  auto slab = [&](float p, float v, float lo, float hi) {
    if (fabsf(v) < 1e-7f) return p >= lo && p <= hi;
    float s = (lo - p) / v, t = (hi - p) / v;
    if (s > t) std::swap(s, t);
    a = std::max(a, s), b = std::min(b, t);
    return a <= b;
  };
  if (!slab(o.x, d.x, x0, x0 + nx * CELL) || !slab(o.z, d.z, z0, z0 + nz * CELL)) return false;
  const float gx = (o.x + d.x * a - x0) / CELL, gz = (o.z + d.z * a - z0) / CELL;
  int i = std::max(0, std::min(nx - 1, (int)gx)), j = std::max(0, std::min(nz - 1, (int)gz));
  const float dx = fabsf(d.x) > 1e-7f ? CELL / fabsf(d.x) : 1e9f, dz = fabsf(d.z) > 1e-7f ? CELL / fabsf(d.z) : 1e9f;
  float tx = a + (d.x > 0 ? i + 1 - gx : gx - i) * dx, tz = a + (d.z > 0 ? j + 1 - gz : gz - j) * dz;
  bool any = false;
  for (int guard = 0; guard < 400; guard++) {
    const int c = j * nx + i;
    for (uint32_t k = at[c]; k < at[c + 1]; k++) any |= one(tri[ix[k]], o, d, h);
    if (std::min(tx, tz) > std::min(b, h.t)) break;
    if (tx < tz)
      i += d.x > 0 ? 1 : -1, tx += dx;
    else
      j += d.z > 0 ? 1 : -1, tz += dz;
    if (i < 0 || j < 0 || i >= nx || j >= nz) break;
  }
  return any;
}

void Skin::panes(vec3 p, float r, std::vector<Pane> &out) const {
  const int a0 = std::max(0, (int)((p.x - r - x0) / CELL)), a1 = std::min(nx - 1, (int)((p.x + r - x0) / CELL)),
            b0 = std::max(0, (int)((p.z - r - z0) / CELL)), b1 = std::min(nz - 1, (int)((p.z + r - z0) / CELL));
  auto put = [&](const Pane &q) {
    const vec3 e = p - q.o;
    const float x = std::max(0.f, fabsf(dot(e, q.t)) - q.hw), y = std::max(0.f, fabsf(dot(e, cross(q.n, q.t))) - q.hh), z = dot(e, q.n);
    if (x * x + y * y + z * z > r * r) return;
    for (const Pane &o : out)
      if (sqlen(o.o - q.o) < .01f && fabsf(o.hw - q.hw) < .05f) return;
    if (out.size() < 400) out.push_back(q);
  };
  for (int j = b0; j <= b1; j++)
    for (int i = a0; i <= a1; i++)
      for (uint32_t k = at[j * nx + i]; k < at[j * nx + i + 1]; k++) {
        const Tri &q = tri[ix[k]];
        if (!glassy(q.mat)) continue;
        vec3 n = norm(cross(q.e, q.f));
        const float h = dot(p - q.a, n);
        if (fabsf(h) > r) continue;
        if (h < 0) n = -n;
        if (q.mat != M_FACADE && q.mat != M_CURTAIN && q.mat != M_SHOPWIN) {
          Pane o;
          if (glassAt(q, .3f, .3f, n, o)) put(o);
          continue;
        }
        // a whole wall of them: feel for one every half metre around the foot of the perpendicular
        const vec3 f = p - n * fabsf(h), T = norm(cross(vec3{0, 1, 0}, n));
        if (fabsf(n.y) > .7f) continue;
        const float e = sqrtf(std::max(0.f, r * r - h * h));
        const vec3 P = cross(n, q.f);
        const float det = dot(q.e, P);
        if (fabsf(det) < 1e-9f) continue;
        // only as far as this triangle goes, on the same raster
        const vec3 c0 = q.a - f, c1 = c0 + q.e, c2 = c0 + q.f;
        const float u0 = dot(c0, T), u1 = dot(c1, T), u2 = dot(c2, T);
        auto from = [&](float lo, float step) { return lo <= -e ? -e : -e + ceilf((lo + e) / step) * step; };
        const float yTo = std::min(e, std::max({c0.y, c1.y, c2.y})), xTo = std::min(e, std::max({u0, u1, u2})), x0_ = from(std::min({u0, u1, u2}), .5f);
        for (float y = from(std::min({c0.y, c1.y, c2.y}), .7f); y <= yTo; y += .7f)
          for (float x = x0_; x <= xTo; x += .5f) {
            const vec3 v = f + T * x + vec3{0, y, 0} - q.a;
            const float s = dot(v, P) / det, t = dot(n, cross(v, q.e)) / det;
            Pane o;
            if (s >= 0 && t >= 0 && s + t <= 1 && glassAt(q, s, t, n, o)) put(o);
          }
      }
}
