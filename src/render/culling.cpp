// GRIDLOCK '02 - what can be seen: frustum and occlusion
#include "render/culling.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include "core/math.h"
#include "render/mesh.h"

Cull::Cull(const mat4 &a, bool persp) : n(persp ? 5 : 4) {  // shadow volumes only use the four sides (casters may sit nearer the sun)
  const float *m = a.m;
  for (int i = 0; i < n; i++) {
    int r = i / 2;
    float s = i & 1 ? -1.f : 1.f;
    vec4 q{m[3] + s * m[r], m[7] + s * m[4 + r], m[11] + s * m[8 + r], m[15] + s * m[12 + r]};
    float l = 1 / len(vec3{q.x, q.y, q.z});
    p[i] = {q.x * l, q.y * l, q.z * l, q.w * l};
  }
}

bool Cull::out(vec3 c, vec3 h) const {
  for (int i = 0; i < n; i++) {
    const vec4 &q = p[i];
    if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -(fabsf(q.x) * h.x + fabsf(q.y) * h.y + fabsf(q.z) * h.z)) return true;
  }
  return false;
}

bool Cull::out(vec3 c, float r) const {
  for (int i = 0; i < n; i++) {
    const vec4 &q = p[i];
    if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -r) return true;
  }
  return false;
}

void Veil::begin(const mat4 &vp) {
  M = vp;
  z.assign(VW * VH, 0.f);
  lo.assign(VW / BK * (VH / BK), 0.f);
}

void Veil::wall(const vec3 *p) {
  vec4 a[3] = {clip(p[0]), clip(p[1]), clip(p[2])};
  vec3 q[4];
  int n = 0;
  const float N = .4f;
  for (int i = 0; i < 3; i++) {
    const vec4 &u = a[i], &v = a[(i + 1) % 3];
    if (u.w > N) q[n++] = pixel(u);
    if ((u.w > N) != (v.w > N)) {
      float t = (N - u.w) / (v.w - u.w);
      q[n++] = pixel({lerp(u.x, v.x, t), lerp(u.y, v.y, t), 0, N});
    }
  }
  for (int k = 2; k < n; k++) {
    vec3 A = q[0], B = q[k - 1], C = q[k];
    float ar = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
    if (fabsf(ar) < .5f) continue;
    if (ar < 0) {
      std::swap(B, C);
      ar = -ar;
    }
    float gx = ((B.z - A.z) * (C.y - A.y) - (C.z - A.z) * (B.y - A.y)) / ar, gy = ((C.z - A.z) * (B.x - A.x) - (B.z - A.z) * (C.x - A.x)) / ar,
          z0 = A.z - gx * A.x - gy * A.y - .5f * (fabsf(gx) + fabsf(gy));
    int y0 = std::max(0, (int)std::min({A.y, B.y, C.y})), y1 = std::min(VH - 1, (int)std::max({A.y, B.y, C.y}));
    const vec3 *e[4] = {&A, &B, &C, &A};
    for (int y = y0; y <= y1; y++) {
      float cy = y + .5f, l = 0, r = VW;
      for (int i = 0; i < 3; i++) {
        float dx = e[i + 1]->x - e[i]->x, dy = e[i + 1]->y - e[i]->y, f = dx * (cy - e[i]->y) + dy * e[i]->x;
        if (dy > 1e-6f)
          r = std::min(r, f / dy);
        else if (dy < -1e-6f)
          l = std::max(l, f / dy);
        else if (f < 0)
          r = -1;
      }
      float *o = &z[y * VW], v = z0 + gy * cy + gx * .5f;
      for (int x = std::max(0, (int)ceilf(l - .5f)), xe = std::min(VW - 1, (int)floorf(r - .5f)); x <= xe; x++) o[x] = std::max(o[x], v + gx * x);
    }
  }
}

void Veil::finish() {
  for (int b = 0; b < VH / BK; b++)
    for (int a = 0; a < VW / BK; a++) {
      float m = 1e9f;
      for (int y = 0; y < BK; y++)
        for (int x = 0; x < BK; x++) m = std::min(m, z[(b * BK + y) * VW + a * BK + x]);
      lo[b * (VW / BK) + a] = m;
    }
}

bool Veil::hides(vec3 c, vec3 h) const {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, zn = 0;
  for (int i = 0; i < 8; i++) {
    vec4 q = clip({c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)});
    if (q.w < .3f) return false;
    vec3 s = pixel(q);
    x0 = std::min(x0, s.x);
    x1 = std::max(x1, s.x);
    y0 = std::min(y0, s.y);
    y1 = std::max(y1, s.y);
    zn = std::max(zn, s.z);
  }
  int a0 = std::max(0, (int)floorf(x0) - 1), a1 = std::min(VW - 1, (int)floorf(x1) + 1), b0 = std::max(0, (int)floorf(y0) - 1),
      b1 = std::min(VH - 1, (int)floorf(y1) + 1);
  zn *= 1.002f;  // a pixel of margin, so nothing peeps past the edge of a wall
  for (int b = b0 / BK; b <= b1 / BK; b++)
    for (int a = a0 / BK; a <= a1 / BK; a++) {
      if (lo[b * (VW / BK) + a] > zn) continue;
      for (int y = std::max(b0, b * BK), ye = std::min(b1, b * BK + BK - 1); y <= ye; y++)
        for (int x = std::max(a0, a * BK), xe = std::min(a1, a * BK + BK - 1); x <= xe; x++)
          if (z[y * VW + x] <= zn) return false;
    }
  return true;
}

Fam famOf(uint8_t m) {
  switch (m) {
    case M_ASPHALT:
    case M_PAINT:
    case M_SIDEWALK:
    case M_PAVER:
      return FM_GROUND;
    case M_BRICK:
    case M_STONE:
    case M_WINDOW:
    case M_FACADE:
    case M_CURTAIN:
      return FM_WALL;
    case M_SHOPWIN:
    case M_WATER:
    case M_RIVER:
    case M_SCREEN:
    case M_GRASS:
    case M_ROCK:
      return FM_RICH;
    case M_SIGN:
    case M_LEAF:
    case M_FENCE:
      return FM_CUT;
    case M_PANE:
      return FM_PANE;
    default:
      return FM_BASE;
  }
}
