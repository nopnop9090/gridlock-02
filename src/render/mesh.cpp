// GRIDLOCK '02 - materials, vertices and the mesh builder
#include "render/mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"

Finish S(vec3 c, Mat m, float r, float e, float p) {
  Finish s;
  s.col = c;
  s.mat = m;
  s.rough = r;
  s.emis = e;
  s.param = p;
  return s;
}

uint32_t MB::vert(vec3 p, vec3 n, vec2 uv) {
  Vtx v;
  v.p = xform(X, p);
  v.n = norm(xdir(X, n));
  v.uv = uv;
  v.c[0] = b8(st.col.x);
  v.c[1] = b8(st.col.y);
  v.c[2] = b8(st.col.z);
  v.c[3] = 255;
  v.m[0] = st.mat;
  v.m[1] = b8(st.rough);
  v.m[2] = b8(st.emis);
  v.m[3] = b8(st.param);
  out->v.push_back(v);
  return (uint32_t)out->v.size() - 1;
}

void MB::tri(uint32_t a, uint32_t b, uint32_t c) {
  out->i.push_back(a);
  out->i.push_back(b);
  out->i.push_back(c);
}

// Counter-clockwise quad seen from outside. UVs default to metres measured along the edges.
void MB::quad(vec3 a, vec3 b, vec3 c, vec3 d) {
  vec3 n = norm(cross(b - a, c - a)), t, w;
  if (fabsf(n.y) > .75f) {
    t = norm(vec3{1, 0, 0} - n * n.x);
    w = cross(t, n);
  } else {
    t = norm(cross(vec3{0, 1, 0}, n));
    w = cross(n, t);
  }
  auto uv = [&](vec3 p) { return vec2{dot(p, t), dot(p, w)}; };
  uint32_t i = vert(a, n, uv(a));
  vert(b, n, uv(b));
  vert(c, n, uv(c));
  vert(d, n, uv(d));
  tri(i, i + 1, i + 2);
  tri(i, i + 2, i + 3);
}

void MB::quadUV(vec3 a, vec3 b, vec3 c, vec3 d, vec4 r) {  // r = u0 v0 u1 v1, a is bottom-left
  vec3 n = norm(cross(b - a, c - a));
  uint32_t i = vert(a, n, {r.x, r.y});
  vert(b, n, {r.z, r.y});
  vert(c, n, {r.z, r.w});
  vert(d, n, {r.x, r.w});
  tri(i, i + 1, i + 2);
  tri(i, i + 2, i + 3);
}

void MB::box(vec3 c, vec3 h, int skip) {  // skip bits: 1=-x 2=+x 4=-y 8=+y 16=-z 32=+z
  vec3 a = c - h, b = c + h;
  if (!(skip & 32)) quad({a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z});
  if (!(skip & 16)) quad({b.x, a.y, a.z}, {a.x, a.y, a.z}, {a.x, b.y, a.z}, {b.x, b.y, a.z});
  if (!(skip & 2)) quad({b.x, a.y, b.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z});
  if (!(skip & 1)) quad({a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}, {a.x, b.y, a.z});
  if (!(skip & 8)) quad({a.x, b.y, b.z}, {b.x, b.y, b.z}, {b.x, b.y, a.z}, {a.x, b.y, a.z});
  if (!(skip & 4)) quad({a.x, a.y, a.z}, {b.x, a.y, a.z}, {b.x, a.y, b.z}, {a.x, a.y, b.z});
}

void MB::roundBox(vec3 c, vec3 h, float r) {  // box with chamfered edges; catches highlights
  r = std::min(r, std::min(h.x, std::min(h.y, h.z)) * .98f);
  vec3 q = h - vec3{r, r, r};
  for (int ax = 0; ax < 3; ax++)
    for (int s = -1; s <= 1; s += 2) {
      vec3 n{ax == 0 ? (float)s : 0, ax == 1 ? (float)s : 0, ax == 2 ? (float)s : 0};
      vec3 u = ax == 0 ? vec3{0, 1, 0} : ax == 1 ? vec3{0, 0, 1} : vec3{1, 0, 0}, w = cross(n, u);
      vec3 o = c + n * (ax == 0 ? h.x : ax == 1 ? h.y : h.z), U = u * fabsf(dot(u, q)), W = w * fabsf(dot(w, q));
      quad(o - U - W, o + U - W, o + U + W, o - U + W);
    }
  for (int e = 0; e < 12; e++) {
    int ax = e / 4, a1 = (ax + 1) % 3, a2 = (ax + 2) % 3;
    float s1 = e & 1 ? 1 : -1, s2 = e & 2 ? 1 : -1;
    auto v = [&](int k, float f) { return vec3{k == 0 ? f : 0, k == 1 ? f : 0, k == 2 ? f : 0}; };
    auto g = [&](vec3 t, int k) { return k == 0 ? t.x : k == 1 ? t.y : t.z; };
    vec3 L = v(ax, g(q, ax)), A = c + v(a1, s1 * g(h, a1)) + v(a2, s2 * g(q, a2)), B = c + v(a1, s1 * g(q, a1)) + v(a2, s2 * g(h, a2));
    vec3 n = v(a1, s1) + v(a2, s2);
    if (dot(cross(L * 2.f, B - A), n) > 0)
      quad(A - L, A + L, B + L, B - L);
    else
      quad(A + L, A - L, B - L, B + L);
  }
  for (int k = 0; k < 8; k++) {
    float sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1, sz = k & 4 ? 1 : -1;
    vec3 A = c + vec3{sx * h.x, sy * q.y, sz * q.z}, B = c + vec3{sx * q.x, sy * h.y, sz * q.z}, C = c + vec3{sx * q.x, sy * q.y, sz * h.z},
         n = norm(vec3{sx, sy, sz});
    uint32_t i = vert(A, n, {0, 0});
    vert(B, n, {0, 0});
    vert(C, n, {0, 0});
    tri(i, i + 1, i + 2);
  }
}

void MB::cyl(vec3 a, vec3 b, float r0, float r1, int seg, bool caps) {
  vec3 d = norm(b - a), u = fabsf(d.y) < .9f ? norm(cross(d, vec3{0, 1, 0})) : norm(cross(d, vec3{1, 0, 0})), w = cross(d, u);
  float L = len(b - a), sl = L > 1e-5f ? (r0 - r1) / L : 0;
  uint32_t base = 0;
  for (int i = 0; i <= seg; i++) {
    float t = TAU * i / seg;
    vec3 n = u * cosf(t) + w * sinf(t);
    uint32_t k = vert(a + n * r0, n + d * sl, {t * r0, 0});
    vert(b + n * r1, n + d * sl, {t * r0, L});
    if (!i) base = k;
  }
  for (int i = 0; i < seg; i++) {
    uint32_t k = base + i * 2;
    tri(k, k + 2, k + 3);
    tri(k, k + 3, k + 1);
  }
  if (caps)
    for (int e = 0; e < 2; e++) {
      vec3 c = e ? b : a, n = e ? d : -d;
      float r = e ? r1 : r0;
      if (r < 1e-4f) continue;
      uint32_t m = vert(c, n, {0, 0});
      for (int i = 0; i <= seg; i++) {
        float t = TAU * i / seg;
        vec3 q = u * cosf(t) + w * sinf(t);
        vert(c + q * r, n, {cosf(t) * r, sinf(t) * r});
      }
      for (int i = 0; i < seg; i++) tri(m, m + 1 + i + (e ? 0 : 1), m + 1 + i + (e ? 1 : 0));
    }
}

void MB::ball(vec3 c, vec3 r, int seg, int ring) {
  uint32_t base = (uint32_t)out->v.size();
  for (int j = 0; j <= ring; j++)
    for (int i = 0; i <= seg; i++) {
      float a = PI * j / ring - PI / 2, t = TAU * i / seg;
      vec3 n{cosf(a) * cosf(t), sinf(a), cosf(a) * sinf(t)};
      vert(c + n * r, {n.x / r.x, n.y / r.y, n.z / r.z}, {t * r.x, a * r.y});
    }
  for (int j = 0; j < ring; j++)
    for (int i = 0; i < seg; i++) {
      uint32_t k = base + j * (seg + 1) + i;
      tri(k, k + seg + 1, k + seg + 2);
      tri(k, k + seg + 2, k + 1);
    }
}

// A leafy crown to look at from afar: three upright pictures of one crossing each other and one lying flat, shaded like a ball. e: half sizes.
void MB::crown(vec3 c, vec3 e, vec3 col, float turn) {
  Finish keep = st;
  st = S(col, M_LEAF, .9f, 0, .5f);
  for (int k = 0; k < 4; k++) {
    float a = turn + k * PI / 3;
    vec3 u = vec3{cosf(a), 0, sinf(a)} * (e.x * 1.22f), w = k < 3 ? vec3{0, e.y * 1.18f, 0} : vec3{-sinf(a), 0, cosf(a)} * (e.z * 1.22f),
         o = k < 3 ? c : c + vec3{0, e.y * .22f, 0};
    uint32_t v = (uint32_t)out->v.size();
    for (int i = 0; i < 4; i++) {
      float x = i == 1 || i == 2 ? 1.f : -1.f, y = i > 1 ? 1.f : -1.f;
      vert(o + u * x + w * y, u * (x / e.x) + w * (y / (k < 3 ? e.y : e.z)) + vec3{0, k < 3 ? .3f : 1.4f, 0}, {k + (x + 1) * .5f, (y + 1) * .5f});
    }
    tri(v, v + 1, v + 2);
    tri(v, v + 2, v + 3);
  }
  st = keep;
}

// Smooth surface through a list of elliptical rings; the workhorse behind people, cars and cloth.
void MB::loft(const Ring *rg, int n, int seg, bool caps, float pw) {
  uint32_t base = (uint32_t)out->v.size();
  Finish keep = st;
  std::vector<vec3> P(n * (seg + 1));
  for (int j = 0; j < n; j++)
    for (int i = 0; i <= seg; i++) {
      float t = TAU * (i % seg) / seg, c = cosf(t), s = sinf(t);
      if (pw != 1.f) {
        c = sgn(c) * powf(fabsf(c), pw);
        s = sgn(s) * powf(fabsf(s), pw);
      }
      P[j * (seg + 1) + i] = rg[j].c + rg[j].a * c + rg[j].b * s;
    }
  for (int j = 0; j < n; j++) {
    st.col = rg[j].col;
    st.mat = rg[j].mat;
    st.rough = rg[j].rough;
    for (int i = 0; i <= seg; i++) {
      int ip = (i + 1) % seg, im = (i + seg - 1) % seg, jp = std::min(j + 1, n - 1), jm = std::max(j - 1, 0);
      vec3 q = P[j * (seg + 1) + i], du = P[j * (seg + 1) + ip] - P[j * (seg + 1) + im], dv = P[jp * (seg + 1) + i] - P[jm * (seg + 1) + i];
      vec3 nn = cross(du, dv);
      vec3 rad = q - rg[j].c;
      if (len(nn) < 1e-9f) nn = rad;
      if (dot(nn, rad) < 0 && len(rad) > 1e-5f) nn = -nn;
      vert(q, nn, {(float)i / seg, (float)j / std::max(1, n - 1)});
    }
  }
  for (int j = 0; j + 1 < n; j++)
    for (int i = 0; i < seg; i++) {
      uint32_t k = base + j * (seg + 1) + i;
      tri(k, k + seg + 1, k + seg + 2);
      tri(k, k + seg + 2, k + 1);
    }
  if (caps)
    for (int e = 0; e < 2; e++) {
      int j = e ? n - 1 : 0;
      st.col = rg[j].col;
      st.mat = rg[j].mat;
      st.rough = rg[j].rough;
      vec3 nn = norm(rg[j].c - rg[e ? n - 2 : 1].c);
      uint32_t m = vert(rg[j].c, nn, {0, 0});
      for (int i = 0; i <= seg; i++) vert(P[j * (seg + 1) + i], nn, {0, 0});
      for (int i = 0; i < seg; i++) tri(m, m + 1 + i, m + 2 + i);
    }
  st = keep;
}
