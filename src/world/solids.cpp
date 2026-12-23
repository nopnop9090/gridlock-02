// GRIDLOCK '02 - what can be bumped into, stood on and ground along
#include "world/solids.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/math.h"

float Solid::edge(float u, float v,
                  vec2 *n) const {  // poly only: signed distance to the outline, negative inside, and the outward normal of the nearest side
  float d = -1e9f;
  for (int i = 0; i < np; i++) {
    vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), o{e.y, -e.x};
    float q = (u - a.x) * o.x + (v - a.y) * o.y;
    if (q > d) {
      d = q;
      if (n) *n = o;
    }
  }
  return d;
}

bool Solid::local(float x, float z, float &u, float &v, float pad) const {
  float dx = x - cx, dz = z - cz;
  if (t == SOL_POLY) {
    u = dx;
    v = dz;
    return fabsf(dx) <= hx + pad && fabsf(dz) <= hz + pad && edge(u, v) <= pad;
  }
  u = dx * cs + dz * sn;
  v = -dx * sn + dz * cs;
  if (t == SOL_CYL) return u * u + v * v <= (hx + pad) * (hx + pad);
  return fabsf(u) <= hx + pad && fabsf(v) <= hz + pad;
}

float Solid::top(float u, float *slope) const {
  if (t == SOL_BOX || t == SOL_CYL || t == SOL_POLY) {
    if (slope) *slope = 0;
    return yb;
  }
  float s = clampf(u + hx, 0, 2 * hx), H = yb - ya;
  if (t == SOL_WEDGE) {
    if (slope) *slope = H / (2 * hx);
    return ya + H * s / (2 * hx);
  }
  float q = sqrtf(std::max(R * R - s * s, 1e-4f));
  if (slope) *slope = s / q;
  return ya + R - q;
}

// Pushes a circle at (x, z) out of the footprint. Returns false when it does not touch.
bool Solid::push(float x, float z, float r, vec2 &w) const {
  float u, v;
  if (!local(x, z, u, v, r)) return false;
  vec2 p{0, 0};
  if (t == SOL_POLY) {
    vec2 n;
    float d = edge(u, v, &n);
    w = n * (r - d);
    return true;
  }
  if (t == SOL_CYL) {
    float l = sqrtf(u * u + v * v);
    if (l < 1e-4f)
      p = {r + hx, 0};
    else {
      float k = (hx + r - l) / l;
      p = {u * k, v * k};
    }
  } else {
    float cu = clampf(u, -hx, hx), cv = clampf(v, -hz, hz), du = u - cu, dv = v - cv, l = sqrtf(du * du + dv * dv);
    if (l > 1e-5f) {
      if (l >= r) return false;
      float k = (r - l) / l;
      p = {du * k, dv * k};
    } else {
      float px = hx - fabsf(u), pz = hz - fabsf(v);
      if (t != SOL_BOX) px = u > 0 ? px : 1e9f;
      if (px < pz)
        p = {sgn(u) * (px + r), 0};
      else
        p = {0, sgn(v) * (pz + r)};
    }  // centre is inside: leave through the nearest face
  }
  w = {p.x * cs - p.y * sn, p.x * sn + p.y * cs};
  return true;
}

// Entry distance of a ray, or best when it misses.
float Solid::hit(vec3 o, vec3 d, float best) const {
  float ox = o.x - cx, oz = o.z - cz, t0 = 0, t1 = best;
  auto slab = [&](float p, float q, float a, float b) {
    if (fabsf(q) < 1e-6f) {
      if (p < a || p > b) t1 = -1;
      return;
    }
    float x = (a - p) / q, y = (b - p) / q;
    if (x > y) std::swap(x, y);
    t0 = std::max(t0, x);
    t1 = std::min(t1, y);
  };
  slab(o.y, d.y, y0, std::max(ya, yb));
  if (t == SOL_POLY) {
    for (int i = 0; i < np && t0 <= t1; i++) {
      vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), n{e.y, -e.x};
      float p = (ox - a.x) * n.x + (oz - a.y) * n.y, q = d.x * n.x + d.z * n.y;
      if (fabsf(q) < 1e-7f) {
        if (p > 0) return best;
      } else if (q < 0)
        t0 = std::max(t0, -p / q);
      else
        t1 = std::min(t1, -p / q);
    }
    return t0 <= t1 && t0 < best ? t0 : best;
  }
  float u = ox * cs + oz * sn, v = -ox * sn + oz * cs, du = d.x * cs + d.z * sn, dv = -d.x * sn + d.z * cs, h = t == SOL_CYL ? hx : hz;
  slab(u, du, -hx, hx);
  slab(v, dv, -h, h);
  if (t0 > t1 || t0 >= best) return best;
  if (t == SOL_WEDGE || t == SOL_QUARTER) {
    for (int i = 0; i <= 12; i++) {
      float q = lerp(t0, t1, i / 12.f);
      if (o.y + d.y * q < top(u + du * q) - .02f) return std::min(best, q);
    }
    return best;
  }
  return t0;
}

void Rail::finish() {
  if (closed) p.push_back(p[0]);
  d.assign(p.size(), 0);
  for (size_t i = 1; i < p.size(); i++) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
  total = d.back();
}

vec3 Rail::at(float s, vec3 *dir) const {
  if (closed) {
    s = fmodf(s, total);
    if (s < 0) s += total;
  } else
    s = clampf(s, 0, total);
  size_t i = 1;
  while (i + 1 < p.size() && d[i] < s) i++;
  vec3 v = p[i] - p[i - 1];
  float L = d[i] - d[i - 1];
  if (dir) *dir = norm(v);
  return p[i - 1] + v * (L > 0 ? (s - d[i - 1]) / L : 0);
}
